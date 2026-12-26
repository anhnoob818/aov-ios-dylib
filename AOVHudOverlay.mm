#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#import <os/lock.h>
#include "AOVOffsets.h"
#include <atomic>
#include <cmath>
#include <unordered_map>

struct OverlayConfig {
    bool enabled = true;
    bool showHitbox = true;
    bool showSkillDots = true;
    bool showHeroName = true;
    bool showTopBar = true;
    bool showMinimapRadar = true;   // Chấm Radar xuyên sương mù trên Minimap (100% chỉ đọc)
    bool showOffscreenArrow = true; // Mũi tên chỉ hướng + khoảng cách ở viền màn hình
    bool showEspLine = false;
    bool showAimMarker = true;
    bool hideOnCapture = false;
};

struct VelocityTrack {
    Vec3f lastPos;
    Vec3f smoothVel;
    CFTimeInterval lastTs = 0.0;
};

struct HudFrameSnapshot {
    bool inMatch = false;
    bool hasLocalScreenPt = false;
    Vec2f localScreenPt = {0.0f, 0.0f};
    int aliveCnt = 0;
    int deadCnt = 0;
    std::vector<EnemyHeroEntity> enemies;
};

static OverlayConfig gCfg;

@interface HudRenderView : UIView
- (void)requestAsyncUpdate;
- (void)handleMemoryWarningPause;
- (void)clearAndHideImmediate;
@end

@implementation HudRenderView {
    UnityRvaBridge _bridge;
    BOOL _rvaReady;
    dispatch_queue_t _readQueue;
    std::atomic<bool> _isReading;
    os_unfair_lock _snapLock;
    HudFrameSnapshot _snap;
    std::unordered_map<uintptr_t, VelocityTrack> _velTracks;

    // Trạng thái giảm tải ở sảnh & chống văng Jetsam
    int _emptyStreak;
    CFTimeInterval _lastIdlePollTs;
    CFTimeInterval _memPauseUntilTs;

    // Cache toàn bộ đối tượng UIKit 1 lần duy nhất -> 0 cấp phát bộ nhớ mỗi khung hình
    NSDictionary* _attrTopAlive;
    NSDictionary* _attrTopDead;
    NSDictionary* _attrSpell;
    NSDictionary* _attrRatio;
    NSDictionary* _attrNameVis;
    NSDictionary* _attrNameFog;
    NSDictionary* _attrCd;
    NSDictionary* _attrMiniTag;
    NSDictionary* _attrArrowVis;
    NSDictionary* _attrArrowFog;

    UIColor* _colTopAliveBg;
    UIColor* _colTopFogBg;
    UIColor* _colTopDeadBg;
    UIColor* _colRatioBg;
    UIColor* _colHbVisFill;
    UIColor* _colHbVisStroke;
    UIColor* _colHbFogFill;
    UIColor* _colHbFogStroke;
    UIColor* _colLineVis;
    UIColor* _colLineFog;
    UIColor* _colCdBg;
    UIColor* _colArrowBg;
    UIColor* _colMiniVis;
    UIColor* _colMiniFog;
}

- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.backgroundColor = [UIColor clearColor];
        self.opaque = NO;
        self.userInteractionEnabled = NO;
        // Giảm 9 lần RAM backing store trên màn @3x để tránh iOS Jetsam
        self.contentScaleFactor = 1.0;
        // Ẩn mặc định ngoài trận để iOS giải phóng 100% RAM backing store (0 byte ở sảnh & màn tải)
        self.hidden = YES;

        _snapLock = OS_UNFAIR_LOCK_INIT;
        _isReading.store(false);
        _emptyStreak = 0;
        _lastIdlePollTs = 0.0;
        _memPauseUntilTs = 0.0;

        dispatch_queue_attr_t qAttr = dispatch_queue_attr_make_with_qos_class(
            DISPATCH_QUEUE_SERIAL, QOS_CLASS_UTILITY, 0
        );
        _readQueue = dispatch_queue_create("com.aov.hud.memreader", qAttr);
        _rvaReady = _bridge.init() ? YES : NO;

        [self initCachedStyles];
    }
    return self;
}

- (void)initCachedStyles {
    _attrTopAlive = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:8.5],
        NSForegroundColorAttributeName: [UIColor whiteColor]
    };
    _attrTopDead = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:8.5],
        NSForegroundColorAttributeName: [UIColor systemRedColor]
    };
    _attrSpell = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:7.0],
        NSForegroundColorAttributeName: [UIColor yellowColor]
    };
    _attrRatio = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:11.0],
        NSForegroundColorAttributeName: [UIColor whiteColor]
    };
    _attrNameVis = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:11.0],
        NSForegroundColorAttributeName: [UIColor colorWithRed:0.25 green:1.0 blue:0.35 alpha:1.0],
        NSStrokeColorAttributeName: [UIColor blackColor],
        NSStrokeWidthAttributeName: @(-3.0)
    };
    _attrNameFog = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:11.0],
        NSForegroundColorAttributeName: [UIColor colorWithRed:1.0 green:0.75 blue:0.15 alpha:1.0],
        NSStrokeColorAttributeName: [UIColor blackColor],
        NSStrokeWidthAttributeName: @(-3.0)
    };
    _attrCd = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:9.0],
        NSForegroundColorAttributeName: [UIColor yellowColor]
    };
    _attrMiniTag = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:7.5],
        NSForegroundColorAttributeName: [UIColor whiteColor],
        NSStrokeColorAttributeName: [UIColor blackColor],
        NSStrokeWidthAttributeName: @(-2.5)
    };
    _attrArrowVis = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:8.5],
        NSForegroundColorAttributeName: [UIColor colorWithRed:0.30 green:1.0 blue:0.45 alpha:1.0]
    };
    _attrArrowFog = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:8.5],
        NSForegroundColorAttributeName: [UIColor colorWithRed:1.0 green:0.72 blue:0.15 alpha:1.0]
    };

    _colTopAliveBg = [UIColor colorWithRed:0.12 green:0.15 blue:0.20 alpha:0.88];
    _colTopFogBg   = [UIColor colorWithRed:0.30 green:0.15 blue:0.05 alpha:0.90];
    _colTopDeadBg  = [UIColor colorWithWhite:0.08 alpha:0.85];
    _colRatioBg    = [UIColor colorWithRed:0.65 green:0.10 blue:0.10 alpha:0.92];
    _colHbVisFill  = [UIColor colorWithRed:0.10 green:0.85 blue:0.45 alpha:0.16];
    _colHbVisStroke= [UIColor colorWithRed:0.20 green:1.00 blue:0.45 alpha:0.90];
    _colHbFogFill  = [UIColor colorWithRed:1.00 green:0.55 blue:0.10 alpha:0.22];
    _colHbFogStroke= [UIColor colorWithRed:1.00 green:0.65 blue:0.15 alpha:0.95];
    _colLineVis    = [UIColor colorWithRed:1.00 green:0.90 blue:0.20 alpha:0.55];
    _colLineFog    = [UIColor colorWithRed:1.00 green:0.55 blue:0.15 alpha:0.70];
    _colCdBg       = [UIColor colorWithWhite:0.08 alpha:0.92];
    _colArrowBg    = [UIColor colorWithWhite:0.05 alpha:0.82];
    _colMiniVis    = [UIColor colorWithRed:1.00 green:0.20 blue:0.20 alpha:0.95];
    _colMiniFog    = [UIColor colorWithRed:1.00 green:0.60 blue:0.05 alpha:0.98];
}

- (void)handleMemoryWarningPause {
    _memPauseUntilTs = CACurrentMediaTime() + 4.0;
    [self clearAndHideImmediate];
    dispatch_async(_readQueue, ^{
        self->_velTracks.clear();
        self->_bridge.resetMatchCaches();
    });
}

- (void)clearAndHideImmediate {
    os_unfair_lock_lock(&_snapLock);
    _snap.inMatch = false;
    _snap.enemies.clear();
    _snap.aliveCnt = 0;
    _snap.deadCnt = 0;
    os_unfair_lock_unlock(&_snapLock);
    if (!self.hidden) {
        self.hidden = YES;
    }
}

- (Vec3f)updateVelocityBgForActor:(uintptr_t)actorPtr pos:(const Vec3f&)pos now:(CFTimeInterval)now {
    auto it = _velTracks.find(actorPtr);
    if (it == _velTracks.end()) {
        _velTracks[actorPtr] = {pos, {0.0f, 0.0f, 0.0f}, now};
        return {0.0f, 0.0f, 0.0f};
    }

    double dt = now - it->second.lastTs;
    if (dt < 0.005) return it->second.smoothVel;
    if (dt > 0.6) {
        it->second.lastPos = pos;
        it->second.smoothVel = {0.0f, 0.0f, 0.0f};
        it->second.lastTs = now;
        return it->second.smoothVel;
    }

    float rawVx = (pos.x - it->second.lastPos.x) / static_cast<float>(dt);
    float rawVy = (pos.y - it->second.lastPos.y) / static_cast<float>(dt);
    float rawVz = (pos.z - it->second.lastPos.z) / static_cast<float>(dt);

    const float alpha = 0.45f;
    it->second.smoothVel.x = alpha * rawVx + (1.0f - alpha) * it->second.smoothVel.x;
    it->second.smoothVel.y = alpha * rawVy + (1.0f - alpha) * it->second.smoothVel.y;
    it->second.smoothVel.z = alpha * rawVz + (1.0f - alpha) * it->second.smoothVel.z;
    it->second.lastPos = pos;
    it->second.lastTs = now;
    return it->second.smoothVel;
}

// Chạy từ CADisplayLink (Main Thread): KHÔNG gọi bất kỳ syscall đọc bộ nhớ nào tại đây!
- (void)requestAsyncUpdate {
    CFTimeInterval now = CACurrentMediaTime();
    if (!gCfg.enabled || now < _memPauseUntilTs) {
        [self clearAndHideImmediate];
        return;
    }

    CGFloat w = self.bounds.size.width;
    CGFloat h = self.bounds.size.height;
    if (w < 10 || h < 10) return;

    // Khi đang ở sảnh / tải trận, chỉ kiểm tra 1 lần/giây để CPU & RAM gần bằng 0
    if (self.hidden && (now - _lastIdlePollTs) < 1.0) {
        return;
    }

    bool expected = false;
    if (!_isReading.compare_exchange_strong(expected, true)) {
        return; // Luồng nền đang đọc, bỏ qua khung này để không bao giờ dồn hàng đợi
    }
    if (self.hidden) {
        _lastIdlePollTs = now;
    }

    float uiW = static_cast<float>(w);
    float uiH = static_cast<float>(h);
    OverlayConfig cfgCopy = gCfg;

    __weak HudRenderView* weakSelf = self;
    dispatch_async(_readQueue, ^{
        @autoreleasepool {
            HudRenderView* strongSelf = weakSelf;
            if (!strongSelf) return;

            HudFrameSnapshot nextSnap;
            [strongSelf buildSnapshotInBackground:&nextSnap uiW:uiW uiH:uiH now:now cfg:cfgCopy];

            os_unfair_lock_lock(&strongSelf->_snapLock);
            strongSelf->_snap = std::move(nextSnap);
            bool shouldShow = strongSelf->_snap.inMatch && !strongSelf->_snap.enemies.empty();
            os_unfair_lock_unlock(&strongSelf->_snapLock);

            strongSelf->_isReading.store(false);

            dispatch_async(dispatch_get_main_queue(), ^{
                HudRenderView* uiSelf = weakSelf;
                if (!uiSelf) return;
                if (shouldShow && gCfg.enabled) {
                    if (uiSelf.hidden) {
                        uiSelf.hidden = NO;
                    }
                    [uiSelf setNeedsDisplay];
                } else if (!uiSelf.hidden) {
                    uiSelf.hidden = YES; // Giải phóng backing store ngay khi rời trận
                }
            });
        }
    });
}

// Chạy 100% trên luồng nền QOS_CLASS_UTILITY — không bao giờ làm đứng/treo game
- (void)buildSnapshotInBackground:(HudFrameSnapshot*)outSnap
                              uiW:(float)uiW
                              uiH:(float)uiH
                              now:(CFTimeInterval)now
                              cfg:(OverlayConfig)cfg {
    if (!_rvaReady) {
        _rvaReady = _bridge.init() ? YES : NO;
        if (!_rvaReady) return;
    }

    if (!_bridge.isRuntimeSafe()) {
        if (++_emptyStreak == 2) {
            _velTracks.clear();
            _bridge.resetMatchCaches();
        }
        return;
    }

    std::vector<uintptr_t> heroes = _bridge.readHeroActors();
    if (heroes.empty()) {
        if (++_emptyStreak == 2) {
            _velTracks.clear();
            _bridge.resetMatchCaches();
        }
        return;
    }
    _emptyStreak = 0;

    // 1. Lấy Camera chính trận đấu & ma trận ViewProjection 4x4 (Proj * View) — 100% chỉ đọc
    uintptr_t nativeCam = _bridge.findMainCameraNativePtr(now);
    if (!nativeCam) return;

    Mat4f vpMatrix;
    if (!_bridge.readCameraViewProj(nativeCam, vpMatrix)) {
        return;
    }

    // 2. Đọc tham số Minimap gốc (tự khớp độ phân giải & cả phe Xanh/Đỏ)
    MinimapTransformInfo mmInfo;
    if (cfg.showMinimapRadar) {
        _bridge.readMinimapTransform(mmInfo);
    }

    // 3. Lấy tướng bản thân (phe & vị trí thật)
    uintptr_t localActor = _bridge.getLocalActorPtr();
    int localCamp = -1;
    Vec3f casterPos = {0.0f, 0.0f, 0.0f};
    bool hasLocalWorld = false;
    if (SafeMemory::isValidPtr(localActor)) {
        EnemyHeroEntity localEnt;
        if (_bridge.readActorState(localActor, localCamp, localEnt)) {
            casterPos = localEnt.worldPos;
            hasLocalWorld = true;
            Vec2f lpt;
            bool lFront = false;
            if (UnityRvaBridge::projectWorldToUI(vpMatrix, casterPos, uiW, uiH, lpt, lFront) && lFront) {
                outSnap->localScreenPt = lpt;
                outSnap->hasLocalScreenPt = true;
            }
        }
    }

    outSnap->inMatch = true;
    outSnap->enemies.reserve(5);

    int enemyIdx = 0;
    for (uintptr_t actorPtr : heroes) {
        if (actorPtr == localActor) continue;
        if (enemyIdx >= 8) break;

        int camp = -1;
        EnemyHeroEntity e;
        e.slotIndex = enemyIdx;
        if (!_bridge.readActorState(actorPtr, camp, e)) continue;
        if (localCamp != -1 && camp == localCamp) continue;

        e.worldVel = [self updateVelocityBgForActor:actorPtr pos:e.worldPos now:now];
        if (hasLocalWorld) {
            e.distToLocal = __builtin_hypotf(e.worldPos.x - casterPos.x, e.worldPos.z - casterPos.z);
        }

        if (e.isAlive) outSnap->aliveCnt++; else outSnap->deadCnt++;

        // Chiếu 3D -> 2D màn hình (giữ cả hướng cho mục tiêu ngoài khung nhìn để vẽ mũi tên)
        bool inFront = false;
        Vec2f screenPt = {0.0f, 0.0f};
        bool projOk = UnityRvaBridge::projectWorldToUI(vpMatrix, e.worldPos, uiW, uiH, screenPt, inFront);
        e.screenPt = screenPt;
        e.inFront = inFront;
        e.onScreen = projOk && inFront &&
                     screenPt.x >= -30.0f && screenPt.x <= (uiW + 30.0f) &&
                     screenPt.y >= -30.0f && screenPt.y <= (uiH + 30.0f);

        // Chiếu 3D -> tọa độ pixel thật trên Minimap gốc
        if (mmInfo.valid && e.isAlive) {
            Vec2f mmPt;
            if (UnityRvaBridge::projectWorldToMinimapUI(mmInfo, e.worldPos, uiW, uiH, mmPt)) {
                e.minimapPt = mmPt;
                e.hasMinimapPt = true;
            }
        }

        // Tính điểm chặn đầu Auto-Aim
        if (cfg.showAimMarker && e.onScreen && e.isAlive && hasLocalWorld) {
            Vec3f interceptWorld;
            if (predictSkillshotIntercept(casterPos, e, 16.0f, 0.22f, 12.0f, interceptWorld)) {
                Vec2f aimPt;
                bool aimFront = false;
                if (UnityRvaBridge::projectWorldToUI(vpMatrix, interceptWorld, uiW, uiH, aimPt, aimFront) && aimFront) {
                    e.aimPt = aimPt;
                    e.hasAim = true;
                }
            }
        }

        outSnap->enemies.push_back(std::move(e));
        enemyIdx++;
    }
}

- (void)drawRect:(CGRect)rect {
    if (!gCfg.enabled) return;
    if (gCfg.hideOnCapture && [UIScreen mainScreen].isCaptured) return;

    HudFrameSnapshot snap;
    os_unfair_lock_lock(&_snapLock);
    snap = _snap;
    os_unfair_lock_unlock(&_snapLock);

    if (!snap.inMatch || snap.enemies.empty()) return;

    CGContextRef ctx = UIGraphicsGetCurrentContext();
    if (!ctx) return;

    @autoreleasepool {
        CGFloat W = rect.size.width;
        CGFloat H = rect.size.height;

        // 1. Thanh 5 tướng địch trên cùng + chấm xanh Ult + Phép bổ trợ + Sống|Chết
        if (gCfg.showTopBar) {
            CGFloat startX = W * 0.37;
            CGFloat barY = 26.0;
            CGFloat stepX = 36.0;
            for (size_t i = 0; i < snap.enemies.size() && i < 5; ++i) {
                const auto& e = snap.enemies[i];
                CGFloat cx = startX + i * stepX;
                CGRect av = CGRectMake(cx - 13, barY - 13, 26, 26);

                UIColor* fillCol = e.isAlive ? (e.isVisible ? _colTopAliveBg : _colTopFogBg) : _colTopDeadBg;
                CGContextSetFillColorWithColor(ctx, fillCol.CGColor);
                CGContextFillEllipseInRect(ctx, av);

                UIColor* strokeCol = e.isAlive ? (e.isVisible ? [UIColor orangeColor] : [UIColor systemYellowColor]) : [UIColor darkGrayColor];
                CGContextSetStrokeColorWithColor(ctx, strokeCol.CGColor);
                CGContextSetLineWidth(ctx, 1.6);
                CGContextStrokeEllipseInRect(ctx, av);

                NSString* fullNm = [NSString stringWithUTF8String:e.heroName.c_str()] ?: @"Ene";
                NSString* shortNm = (fullNm.length > 3) ? [fullNm substringToIndex:3] : fullNm;
                NSDictionary* avAttrs = e.isAlive ? _attrTopAlive : _attrTopDead;
                CGSize asz = [shortNm sizeWithAttributes:avAttrs];
                [shortNm drawAtPoint:CGPointMake(cx - asz.width * 0.5, barY - asz.height * 0.5) withAttributes:avAttrs];

                BOOL ultReady = (e.skills[2].remainingSec <= 0.1f);
                CGContextSetFillColorWithColor(ctx, (ultReady ? [UIColor systemGreenColor] : [UIColor systemRedColor]).CGColor);
                CGContextFillEllipseInRect(ctx, CGRectMake(cx - 4.5, barY - 19, 9, 9));

                BOOL spReady = (e.skills[3].remainingSec <= 0.1f);
                CGContextSetFillColorWithColor(ctx, (spReady ? [UIColor purpleColor] : [UIColor darkGrayColor]).CGColor);
                CGContextFillEllipseInRect(ctx, CGRectMake(cx - 7.5, barY + 10, 15, 15));
                NSString* spTxt = spReady
                    ? ([NSString stringWithUTF8String:e.spellShort.c_str()] ?: @"TB")
                    : [NSString stringWithFormat:@"%d", (int)ceilf(e.skills[3].remainingSec)];
                CGSize ssz = [spTxt sizeWithAttributes:_attrSpell];
                [spTxt drawAtPoint:CGPointMake(cx - ssz.width * 0.5, barY + 17.5 - ssz.height * 0.5) withAttributes:_attrSpell];
            }

            CGRect bRect = CGRectMake(startX + 5 * stepX - 4, barY - 10, 34, 20);
            [_colRatioBg setFill];
            [[UIBezierPath bezierPathWithRoundedRect:bRect cornerRadius:5] fill];
            NSString* ratio = [NSString stringWithFormat:@"%d|%d", snap.aliveCnt, snap.deadCnt];
            CGSize rsz = [ratio sizeWithAttributes:_attrRatio];
            [ratio drawAtPoint:CGPointMake(CGRectGetMidX(bRect) - rsz.width * 0.5, CGRectGetMidY(bRect) - rsz.height * 0.5) withAttributes:_attrRatio];
        }

        // 2. RADAR MINIMAP XUYÊN SƯƠNG MÙ: Vẽ thẳng vị trí 5 tướng địch lên Minimap gốc (kể cả khi mất tầm nhìn)
        if (gCfg.showMinimapRadar) {
            for (const auto& e : snap.enemies) {
                if (!e.isAlive || !e.hasMinimapPt) continue;
                CGFloat mx = e.minimapPt.x;
                CGFloat my = e.minimapPt.y;
                BOOL inFog = !e.isVisible;
                CGFloat r = inFog ? 6.0 : 4.5;

                // Vòng sáng định vị rõ trên minimap khi địch không có tầm nhìn
                if (inFog) {
                    CGContextSetStrokeColorWithColor(ctx, [UIColor systemYellowColor].CGColor);
                    CGContextSetLineWidth(ctx, 1.5);
                    CGContextStrokeEllipseInRect(ctx, CGRectMake(mx - r - 2.0, my - r - 2.0, (r + 2.0) * 2.0, (r + 2.0) * 2.0));
                }

                CGContextSetFillColorWithColor(ctx, (inFog ? _colMiniFog : _colMiniVis).CGColor);
                CGContextFillEllipseInRect(ctx, CGRectMake(mx - r, my - r, r * 2.0, r * 2.0));
                CGContextSetStrokeColorWithColor(ctx, [UIColor whiteColor].CGColor);
                CGContextSetLineWidth(ctx, 1.0);
                CGContextStrokeEllipseInRect(ctx, CGRectMake(mx - r, my - r, r * 2.0, r * 2.0));

                // Hiện tên 3 ký tự cạnh chấm khi địch đang ẩn trong sương mù
                if (inFog) {
                    NSString* fullNm = [NSString stringWithUTF8String:e.heroName.c_str()] ?: @"E";
                    NSString* tag = (fullNm.length > 3) ? [fullNm substringToIndex:3] : fullNm;
                    CGSize tsz = [tag sizeWithAttributes:_attrMiniTag];
                    [tag drawAtPoint:CGPointMake(mx - tsz.width * 0.5, my - r - tsz.height - 1.0) withAttributes:_attrMiniTag];
                }
            }
        }

        // 3. Vẽ Hitbox + Tên + 4 chấm CD + Mũi tên chỉ hướng cho địch ngoài khung nhìn
        CGPoint myPt = snap.hasLocalScreenPt ? CGPointMake(snap.localScreenPt.x, snap.localScreenPt.y) : CGPointMake(W * 0.5, H * 0.5);
        CGFloat cx = W * 0.5;
        CGFloat cy = H * 0.5;

        for (const auto& e : snap.enemies) {
            if (!e.isAlive) continue;
            BOOL inFog = !e.isVisible;

            if (e.onScreen) {
                CGPoint p = CGPointMake(e.screenPt.x, e.screenPt.y);

                if (gCfg.showEspLine) {
                    CGContextSetStrokeColorWithColor(ctx, (inFog ? _colLineFog : _colLineVis).CGColor);
                    CGContextSetLineWidth(ctx, 1.3);
                    CGContextMoveToPoint(ctx, myPt.x, myPt.y);
                    CGContextAddLineToPoint(ctx, p.x, p.y);
                    CGContextStrokePath(ctx);
                }

                if (gCfg.showHitbox) {
                    CGFloat rx = MAX(18.0, e.hitboxRadius);
                    CGFloat ry = rx * 0.58;
                    CGRect hb = CGRectMake(p.x - rx, p.y - ry, rx * 2.0, ry * 2.0);
                    CGContextSetFillColorWithColor(ctx, (inFog ? _colHbFogFill : _colHbVisFill).CGColor);
                    CGContextFillEllipseInRect(ctx, hb);
                    CGContextSetStrokeColorWithColor(ctx, (inFog ? _colHbFogStroke : _colHbVisStroke).CGColor);
                    CGContextSetLineWidth(ctx, 1.8);
                    CGContextStrokeEllipseInRect(ctx, hb);
                }

                if (gCfg.showHeroName) {
                    NSString* rawNm = [NSString stringWithUTF8String:e.heroName.c_str()] ?: @"Enemy";
                    NSString* nm = inFog ? [NSString stringWithFormat:@"%@ [SM]", rawNm] : rawNm;
                    NSDictionary* attrs = inFog ? _attrNameFog : _attrNameVis;
                    CGSize sz = [nm sizeWithAttributes:attrs];
                    [nm drawAtPoint:CGPointMake(p.x - sz.width * 0.5, p.y - 44.0) withAttributes:attrs];
                }

                if (gCfg.showSkillDots) {
                    CGFloat dotX = p.x + 28.0;
                    CGFloat startY = p.y - 48.0;
                    for (int k = 0; k < 4; ++k) {
                        float rem = e.skills[k].remainingSec;
                        BOOL ready = (rem <= 0.1f);
                        CGFloat dcy = startY + k * 14.5;
                        CGRect dr = CGRectMake(dotX - 6.5, dcy - 6.5, 13.0, 13.0);
                        UIColor* col = ready ? (k == 3 ? [UIColor orangeColor] : [UIColor systemGreenColor]) : _colCdBg;
                        CGContextSetFillColorWithColor(ctx, col.CGColor);
                        CGContextFillEllipseInRect(ctx, dr);
                        CGContextSetStrokeColorWithColor(ctx, [UIColor whiteColor].CGColor);
                        CGContextSetLineWidth(ctx, 1.0);
                        CGContextStrokeEllipseInRect(ctx, dr);
                        if (!ready) {
                            NSString* cd = [NSString stringWithFormat:@"%d", (int)ceilf(rem)];
                            CGSize csz = [cd sizeWithAttributes:_attrCd];
                            [cd drawAtPoint:CGPointMake(dotX - csz.width * 0.5, dcy - csz.height * 0.5) withAttributes:_attrCd];
                        }
                    }
                }

                if (gCfg.showAimMarker && e.hasAim) {
                    CGPoint ap = CGPointMake(e.aimPt.x, e.aimPt.y);
                    CGContextSetStrokeColorWithColor(ctx, [UIColor cyanColor].CGColor);
                    CGContextSetLineWidth(ctx, 1.6);
                    CGContextStrokeEllipseInRect(ctx, CGRectMake(ap.x - 8, ap.y - 8, 16, 16));
                    CGContextMoveToPoint(ctx, ap.x - 10, ap.y);
                    CGContextAddLineToPoint(ctx, ap.x + 10, ap.y);
                    CGContextMoveToPoint(ctx, ap.x, ap.y - 10);
                    CGContextAddLineToPoint(ctx, ap.x, ap.y + 10);
                    CGContextStrokePath(ctx);
                }
            } else if (gCfg.showOffscreenArrow) {
                // Mũi tên chỉ hướng + khoảng cách ở viền màn hình cho địch ngoài khung nhìn (kể cả không có tầm nhìn)
                CGFloat dx = e.screenPt.x - cx;
                CGFloat dy = e.screenPt.y - cy;
                CGFloat len = hypot(dx, dy);
                if (len < 1.0) continue;
                CGFloat ux = dx / len;
                CGFloat uy = dy / len;

                // Cắt tia lên hình chữ nhật an toàn cách viền màn hình
                CGFloat padX = 56.0;
                CGFloat padY = 44.0;
                CGFloat halfW = MAX(40.0, cx - padX);
                CGFloat halfH = MAX(40.0, cy - padY);
                CGFloat tx = (fabs(ux) > 1e-4) ? (halfW / fabs(ux)) : 1e9;
                CGFloat ty = (fabs(uy) > 1e-4) ? (halfH / fabs(uy)) : 1e9;
                CGFloat t = MIN(tx, ty);
                CGFloat ax = cx + ux * t;
                CGFloat ay = cy + uy * t;

                // Vẽ tam giác chỉ hướng
                CGFloat tipX = ax + ux * 10.0;
                CGFloat tipY = ay + uy * 10.0;
                CGFloat perpX = -uy * 6.0;
                CGFloat perpY = ux * 6.0;
                CGFloat baseX = ax - ux * 4.0;
                CGFloat baseY = ay - uy * 4.0;

                UIColor* arrCol = inFog ? _colHbFogStroke : _colHbVisStroke;
                CGContextSetFillColorWithColor(ctx, arrCol.CGColor);
                CGContextBeginPath(ctx);
                CGContextMoveToPoint(ctx, tipX, tipY);
                CGContextAddLineToPoint(ctx, baseX + perpX, baseY + perpY);
                CGContextAddLineToPoint(ctx, baseX - perpX, baseY - perpY);
                CGContextClosePath(ctx);
                CGContextFillPath(ctx);

                // Nhãn tên ngắn + khoảng cách (m) ngay cạnh mũi tên
                NSString* fullNm = [NSString stringWithUTF8String:e.heroName.c_str()] ?: @"Ene";
                NSString* shortNm = (fullNm.length > 3) ? [fullNm substringToIndex:3] : fullNm;
                int distM = (int)roundf(e.distToLocal);
                NSString* lbl = (distM > 0 && distM < 300)
                    ? [NSString stringWithFormat:@"%@ %dm", shortNm, distM]
                    : shortNm;
                NSDictionary* lAttr = inFog ? _attrArrowFog : _attrArrowVis;
                CGSize lsz = [lbl sizeWithAttributes:lAttr];
                CGFloat bx = ax - ux * 18.0 - lsz.width * 0.5;
                CGFloat by = ay - uy * 14.0 - lsz.height * 0.5;
                CGRect pill = CGRectMake(bx - 3.0, by - 1.5, lsz.width + 6.0, lsz.height + 3.0);
                [_colArrowBg setFill];
                [[UIBezierPath bezierPathWithRoundedRect:pill cornerRadius:4.0] fill];
                [lbl drawAtPoint:CGPointMake(bx, by) withAttributes:lAttr];
            }
        }
    }
}
@end

@interface HudOverlayHost : NSObject
+ (instancetype)shared;
- (void)start;
@end

@implementation HudOverlayHost {
    UIWindow* _win;
    HudRenderView* _canvas;
    UIView* _panel;
    UIButton* _btn;
    CADisplayLink* _link;
    BOOL _observersAdded;
}

+ (instancetype)shared {
    static HudOverlayHost* inst = nil;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ inst = [HudOverlayHost new]; });
    return inst;
}

- (UIWindowScene*)activeWindowScene {
    for (UIScene* scene in [UIApplication sharedApplication].connectedScenes) {
        if ([scene isKindOfClass:[UIWindowScene class]] &&
            scene.activationState == UISceneActivationStateForegroundActive) {
            return (UIWindowScene*)scene;
        }
    }
    for (UIScene* scene in [UIApplication sharedApplication].connectedScenes) {
        if ([scene isKindOfClass:[UIWindowScene class]]) {
            return (UIWindowScene*)scene;
        }
    }
    return nil;
}

- (void)registerLifecycleObservers {
    if (_observersAdded) return;
    _observersAdded = YES;
    NSNotificationCenter* nc = [NSNotificationCenter defaultCenter];
    [nc addObserver:self selector:@selector(onMemoryWarning)
               name:UIApplicationDidReceiveMemoryWarningNotification object:nil];
    [nc addObserver:self selector:@selector(onAppPause)
               name:UIApplicationWillResignActiveNotification object:nil];
    [nc addObserver:self selector:@selector(onAppPause)
               name:UIApplicationDidEnterBackgroundNotification object:nil];
    [nc addObserver:self selector:@selector(onAppResume)
               name:UIApplicationDidBecomeActiveNotification object:nil];
}

- (void)onMemoryWarning {
    [_canvas handleMemoryWarningPause];
}

- (void)onAppPause {
    _link.paused = YES;
    [_canvas clearAndHideImmediate];
}

- (void)onAppResume {
    _link.paused = NO;
}

- (void)setupOverlayWhenReady {
    UIWindowScene* scene = [self activeWindowScene];
    if (!scene) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(2 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            [self setupOverlayWhenReady];
        });
        return;
    }

    [self registerLifecycleObservers];

    CGRect bounds = scene.coordinateSpace.bounds;
    _win = [[UIWindow alloc] initWithWindowScene:scene];
    _win.frame = bounds;
    _win.windowLevel = UIWindowLevelAlert + 100;
    _win.backgroundColor = [UIColor clearColor];
    _win.userInteractionEnabled = NO;

    UIViewController* vc = [UIViewController new];
    vc.view.backgroundColor = [UIColor clearColor];
    vc.view.userInteractionEnabled = NO;
    _win.rootViewController = vc;

    _canvas = [[HudRenderView alloc] initWithFrame:bounds];
    _canvas.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [vc.view addSubview:_canvas];
    _win.hidden = NO;

    [self attachMenuToScene:scene];
    _link = [CADisplayLink displayLinkWithTarget:self selector:@selector(onTick)];
    // 20 FPS siêu nhẹ (tiết kiệm CPU/GPU & RAM commit, mượt cho MOBA Radar + Hitbox)
    _link.preferredFramesPerSecond = 20;
    [_link addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
}

- (void)start {
    // Đợi 7 giây cho UnityFramework khởi tạo ổn định hoàn toàn rồi mới gắn lớp phủ
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(7 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        [self setupOverlayWhenReady];
    });
}

- (void)attachMenuToScene:(UIWindowScene*)scene {
    UIWindow* hostWin = nil;
    for (UIWindow* w in scene.windows) {
        if (w != _win && !w.hidden) {
            hostWin = w;
            if (w.isKeyWindow) break;
        }
    }
    if (!hostWin) return;

    // Đặt nút HUD ở cạnh trái phía dưới Minimap để KHÔNG che Minimap Radar
    CGFloat safeLeft = MAX(56.0, hostWin.safeAreaInsets.left + 8.0);
    CGFloat btnY = MAX(185.0, hostWin.bounds.size.height * 0.48);

    _btn = [UIButton buttonWithType:UIButtonTypeCustom];
    _btn.frame = CGRectMake(safeLeft, btnY, 36, 36);
    _btn.layer.cornerRadius = 18;
    _btn.backgroundColor = [UIColor colorWithRed:0.78 green:0.08 blue:0.12 alpha:0.90];
    [_btn setTitle:@"HUD" forState:UIControlStateNormal];
    _btn.titleLabel.font = [UIFont boldSystemFontOfSize:9.5];
    [_btn addTarget:self action:@selector(togglePanel) forControlEvents:UIControlEventTouchUpInside];
    [_btn addGestureRecognizer:[[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(dragBtn:)]];
    [hostWin addSubview:_btn];

    CGFloat panelH = 282.0;
    CGFloat panelY = MAX(24.0, (hostWin.bounds.size.height - panelH) * 0.5);
    _panel = [[UIView alloc] initWithFrame:CGRectMake(safeLeft + 44.0, panelY, 226, panelH)];
    _panel.backgroundColor = [UIColor colorWithRed:0.07 green:0.09 blue:0.13 alpha:0.94];
    _panel.layer.cornerRadius = 12;
    _panel.layer.borderColor = [UIColor colorWithWhite:1.0 alpha:0.16].CGColor;
    _panel.layer.borderWidth = 1.0;
    _panel.hidden = YES;

    NSArray* items = @[
        @"Radar Minimap",
        @"Mui Ten Vien",
        @"Hitbox + Ten",
        @"4 Cham CD",
        @"Top 5 (S|C)",
        @"ESP Line",
        @"Auto-Aim",
        @"An Quay MH"
    ];
    BOOL defaults[8] = {
        gCfg.showMinimapRadar,
        gCfg.showOffscreenArrow,
        gCfg.showHitbox,
        gCfg.showSkillDots,
        gCfg.showTopBar,
        gCfg.showEspLine,
        gCfg.showAimMarker,
        gCfg.hideOnCapture
    };
    for (NSInteger i = 0; i < (NSInteger)items.count; ++i) {
        CGFloat y = 10 + i * 30;
        UILabel* l = [[UILabel alloc] initWithFrame:CGRectMake(12, y, 140, 22)];
        l.text = items[i];
        l.textColor = [UIColor whiteColor];
        l.font = [UIFont systemFontOfSize:11.5];
        [_panel addSubview:l];

        UISwitch* s = [UISwitch new];
        s.transform = CGAffineTransformMakeScale(0.62, 0.62);
        s.center = CGPointMake(190, y + 11);
        s.tag = i;
        s.on = defaults[i];
        [s addTarget:self action:@selector(onSwitch:) forControlEvents:UIControlEventValueChanged];
        [_panel addSubview:s];
    }

    // Nhãn xác nhận bản đọc thuần 100% (không nạp ký hiệu vm_write)
    CGFloat modeY = 10 + 8 * 30 + 6;
    UILabel* modeLabel = [[UILabel alloc] initWithFrame:CGRectMake(12, modeY, 204, 18)];
    modeLabel.text = @"100% Doc Thuan (Khong Ghi RAM)";
    modeLabel.textColor = [UIColor colorWithRed:0.35 green:0.95 blue:0.65 alpha:1.0];
    modeLabel.font = [UIFont boldSystemFontOfSize:10.5];
    [_panel addSubview:modeLabel];

    [hostWin addSubview:_panel];
}

- (void)onSwitch:(UISwitch*)s {
    if (s.tag == 0) gCfg.showMinimapRadar = s.isOn;
    else if (s.tag == 1) gCfg.showOffscreenArrow = s.isOn;
    else if (s.tag == 2) { gCfg.showHitbox = s.isOn; gCfg.showHeroName = s.isOn; }
    else if (s.tag == 3) gCfg.showSkillDots = s.isOn;
    else if (s.tag == 4) gCfg.showTopBar = s.isOn;
    else if (s.tag == 5) gCfg.showEspLine = s.isOn;
    else if (s.tag == 6) gCfg.showAimMarker = s.isOn;
    else if (s.tag == 7) gCfg.hideOnCapture = s.isOn;
}

- (void)togglePanel { _panel.hidden = !_panel.hidden; }
- (void)dragBtn:(UIPanGestureRecognizer*)p { _btn.center = [p locationInView:_btn.superview]; }

- (void)onTick {
    if (_win.windowScene) {
        CGRect b = _win.windowScene.coordinateSpace.bounds;
        if (!CGRectEqualToRect(_win.frame, b)) {
            _win.frame = b;
            _canvas.frame = b;
        }
    }
    [_canvas requestAsyncUpdate];
}
@end

__attribute__((constructor))
static void DylibMainEntry(void) {
    [[HudOverlayHost shared] start];
}

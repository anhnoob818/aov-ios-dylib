#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#include "AOVOffsets.h"
#include <cmath>
#include <unordered_map>

struct OverlayConfig {
    bool enabled = true;
    bool showHitbox = true;
    bool showSkillDots = true;
    bool showHeroName = true;
    bool showTopBar = true;
    bool showEspLine = false;
    bool showAimMarker = true;
    bool hideOnCapture = true;
};

struct VelocityTrack {
    Vec3f lastPos;
    Vec3f smoothVel;
    CFTimeInterval lastTs = 0.0;
};

static OverlayConfig gCfg;

@interface HudRenderView : UIView
- (void)tickAndRender;
@end

@implementation HudRenderView {
    UnityRvaBridge _bridge;
    BOOL _rvaReady;
    std::unordered_map<uintptr_t, VelocityTrack> _velTracks;
    std::vector<EnemyHeroEntity> _enemies;
    std::vector<Vec2f> _screenPts;
    std::vector<bool> _onScreen;
    std::vector<Vec2f> _aimPts;
    std::vector<bool> _hasAim;
    int _aliveCnt;
    int _deadCnt;
}

- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.backgroundColor = [UIColor clearColor];
        self.opaque = NO;
        self.userInteractionEnabled = NO;
        _rvaReady = _bridge.init() ? YES : NO;
    }
    return self;
}

- (Vec3f)updateVelocityForActor:(uintptr_t)actorPtr pos:(const Vec3f&)pos now:(CFTimeInterval)now {
    auto it = _velTracks.find(actorPtr);
    if (it == _velTracks.end()) {
        _velTracks[actorPtr] = {pos, {0.0f, 0.0f, 0.0f}, now};
        return {0.0f, 0.0f, 0.0f};
    }

    double dt = now - it->second.lastTs;
    if (dt < 0.005) {
        return it->second.smoothVel;
    }
    if (dt > 0.5) {
        it->second.lastPos = pos;
        it->second.smoothVel = {0.0f, 0.0f, 0.0f};
        it->second.lastTs = now;
        return it->second.smoothVel;
    }

    float rawVx = (pos.x - it->second.lastPos.x) / static_cast<float>(dt);
    float rawVy = (pos.y - it->second.lastPos.y) / static_cast<float>(dt);
    float rawVz = (pos.z - it->second.lastPos.z) / static_cast<float>(dt);

    // Lọc mượt EMA tránh giật điểm chặn đầu khi địch đổi hướng đột ngột
    const float alpha = 0.45f;
    it->second.smoothVel.x = alpha * rawVx + (1.0f - alpha) * it->second.smoothVel.x;
    it->second.smoothVel.y = alpha * rawVy + (1.0f - alpha) * it->second.smoothVel.y;
    it->second.smoothVel.z = alpha * rawVz + (1.0f - alpha) * it->second.smoothVel.z;
    it->second.lastPos = pos;
    it->second.lastTs = now;
    return it->second.smoothVel;
}

- (void)tickAndRender {
    _enemies.clear();
    _screenPts.clear();
    _onScreen.clear();
    _aimPts.clear();
    _hasAim.clear();
    _aliveCnt = 0;
    _deadCnt = 0;

    CGFloat w = self.bounds.size.width;
    CGFloat h = self.bounds.size.height;
    if (w < 10 || h < 10) return;

    CFTimeInterval now = CACurrentMediaTime();

    if (_rvaReady) {
        // 1. Lấy Camera chính trực tiếp bằng RVA Camera.get_main
        void* mainCam = _bridge.getMainCamera();
        if (!mainCam) {
            [self setNeedsDisplay];
            return;
        }

        // 2. Lấy tướng của bản thân (phe & vị trí) để lọc địch và tính Auto-Aim
        uintptr_t localActor = _bridge.getLocalActorPtr();
        int localCamp = -1;
        Vec3f casterPos = {0.0f, 0.0f, 0.0f};
        if (SafeMemory::isValidPtr(localActor)) {
            EnemyHeroEntity localEnt;
            if (_bridge.readActorState(localActor, localCamp, localEnt)) {
                casterPos = localEnt.worldPos;
            }
        }

        // 3. Đọc danh sách HeroActors từ GameObjMgr.GetInstance()
        std::vector<uintptr_t> heroes = _bridge.readHeroActors();
        float scale = (float)[UIScreen mainScreen].scale;
        float uiH = (float)h;
        int enemyIdx = 0;

        for (uintptr_t actorPtr : heroes) {
            if (actorPtr == localActor) continue;

            int camp = -1;
            EnemyHeroEntity e;
            e.slotIndex = enemyIdx;
            if (!_bridge.readActorState(actorPtr, camp, e)) continue;

            // Lọc bỏ đồng đội nếu đã biết phe của tướng bản thân
            if (localCamp != -1 && camp == localCamp) continue;

            e.worldVel = [self updateVelocityForActor:actorPtr pos:e.worldPos now:now];

            if (e.isAlive) _aliveCnt++; else _deadCnt++;

            Vec2f screenPt = {0.0f, 0.0f};
            bool visibleOnScreen = _bridge.worldToScreenUI(mainCam, e.worldPos, scale, uiH, screenPt);

            Vec2f aimScreenPt = {0.0f, 0.0f};
            bool hasAimPt = false;
            if (visibleOnScreen && e.isAlive && e.isVisible && SafeMemory::isValidPtr(localActor)) {
                Vec3f interceptWorld;
                // Thông số mặc định cho chiêu định hướng (tốc độ 16 đơn vị/s, delay 0.22s, tầm 12 đơn vị)
                if (predictSkillshotIntercept(casterPos, e, 16.0f, 0.22f, 12.0f, interceptWorld)) {
                    hasAimPt = _bridge.worldToScreenUI(mainCam, interceptWorld, scale, uiH, aimScreenPt);
                }
            }

            _enemies.push_back(e);
            _screenPts.push_back(screenPt);
            _onScreen.push_back(visibleOnScreen);
            _aimPts.push_back(aimScreenPt);
            _hasAim.push_back(hasAimPt);
            enemyIdx++;
        }
    } else {
        // Chế độ xem trước UI khi các hằng số trong AOVRva vẫn là 0x0
        const char* names[5] = {"Laville", "Chaugnar", "Maloch", "Krixi", "Nakroth"};
        const char* spells[5] = {"TB", "TT", "BP", "TB", "TT"};
        for (int i = 0; i < 5; ++i) {
            EnemyHeroEntity e;
            e.slotIndex = i;
            e.heroName = names[i];
            e.spellShort = spells[i];
            e.isAlive = (i < 3);
            e.isVisible = e.isAlive;
            e.hitboxRadius = 24.0f;
            e.skills[0].remainingSec = (i == 0) ? fmodf(3.0f - fmodf(now, 3.0f), 3.0f) : 0.0f;
            e.skills[1].remainingSec = (i == 0) ? fmodf(7.0f - fmodf(now, 7.0f), 7.0f) : ((i == 2) ? 4.0f : 0.0f);
            e.skills[2].remainingSec = (i == 2) ? 2.0f : 0.0f;
            e.skills[3].remainingSec = (i == 1) ? 42.0f : 0.0f;
            e.skills[3].isSpell = true;
            _enemies.push_back(e);
            if (e.isAlive) _aliveCnt++; else _deadCnt++;

            float sx = (float)(w * (0.20 + i * 0.11) + sin(now + i) * 18.0);
            float sy = (float)(h * (0.36 + (i % 2) * 0.09) + cos(now + i) * 10.0);
            _screenPts.push_back({sx, sy});
            _onScreen.push_back(true);
            _aimPts.push_back({sx + 26.0f, sy - 8.0f});
            _hasAim.push_back(e.isAlive);
        }
    }

    [self setNeedsDisplay];
}

- (void)drawRect:(CGRect)rect {
    if (!gCfg.enabled) return;
    if (gCfg.hideOnCapture && [UIScreen mainScreen].isCaptured) return;

    CGContextRef ctx = UIGraphicsGetCurrentContext();
    if (!ctx) return;
    CGFloat W = rect.size.width;
    CGFloat H = rect.size.height;

    // 1. Thanh 5 tướng địch trên cùng + chấm xanh Ult + huy hiệu Phép bổ trợ + badge Sống|Chết (3|2)
    if (gCfg.showTopBar && !_enemies.empty()) {
        CGFloat startX = W * 0.37;
        CGFloat barY = 26.0;
        CGFloat stepX = 34.0;
        for (size_t i = 0; i < _enemies.size() && i < 5; ++i) {
            const auto& e = _enemies[i];
            CGFloat cx = startX + i * stepX;
            CGRect av = CGRectMake(cx - 13, barY - 13, 26, 26);
            CGContextSetFillColorWithColor(ctx, (e.isAlive ? [UIColor colorWithRed:0.12 green:0.15 blue:0.20 alpha:0.88] : [UIColor colorWithWhite:0.08 alpha:0.85]).CGColor);
            CGContextFillEllipseInRect(ctx, av);
            CGContextSetStrokeColorWithColor(ctx, (e.isAlive ? [UIColor orangeColor] : [UIColor darkGrayColor]).CGColor);
            CGContextSetLineWidth(ctx, 1.6);
            CGContextStrokeEllipseInRect(ctx, av);

            NSString* shortNm = [NSString stringWithUTF8String:e.heroName.substr(0, 3).c_str()];
            NSDictionary* avAttrs = @{
                NSFontAttributeName: [UIFont boldSystemFontOfSize:8.5],
                NSForegroundColorAttributeName: e.isAlive ? [UIColor whiteColor] : [UIColor systemRedColor]
            };
            CGSize asz = [shortNm sizeWithAttributes:avAttrs];
            [shortNm drawAtPoint:CGPointMake(cx - asz.width * 0.5, barY - asz.height * 0.5) withAttributes:avAttrs];

            BOOL ultReady = (e.skills[2].remainingSec <= 0.1f);
            CGContextSetFillColorWithColor(ctx, (ultReady ? [UIColor systemGreenColor] : [UIColor systemRedColor]).CGColor);
            CGContextFillEllipseInRect(ctx, CGRectMake(cx - 4.5, barY - 19, 9, 9));

            BOOL spReady = (e.skills[3].remainingSec <= 0.1f);
            CGContextSetFillColorWithColor(ctx, (spReady ? [UIColor purpleColor] : [UIColor darkGrayColor]).CGColor);
            CGContextFillEllipseInRect(ctx, CGRectMake(cx - 7.5, barY + 10, 15, 15));
            NSString* spTxt = spReady ? [NSString stringWithUTF8String:e.spellShort.c_str()] : [NSString stringWithFormat:@"%d", (int)ceilf(e.skills[3].remainingSec)];
            NSDictionary* spAttrs = @{
                NSFontAttributeName: [UIFont boldSystemFontOfSize:7.0],
                NSForegroundColorAttributeName: [UIColor yellowColor]
            };
            CGSize ssz = [spTxt sizeWithAttributes:spAttrs];
            [spTxt drawAtPoint:CGPointMake(cx - ssz.width * 0.5, barY + 17.5 - ssz.height * 0.5) withAttributes:spAttrs];
        }

        CGRect bRect = CGRectMake(startX + 5 * stepX - 6, barY - 10, 34, 20);
        [[UIColor colorWithRed:0.65 green:0.10 blue:0.10 alpha:0.92] setFill];
        [[UIBezierPath bezierPathWithRoundedRect:bRect cornerRadius:5] fill];
        NSString* ratio = [NSString stringWithFormat:@"%d|%d", _aliveCnt, _deadCnt];
        NSDictionary* rAttrs = @{NSFontAttributeName: [UIFont boldSystemFontOfSize:11], NSForegroundColorAttributeName: [UIColor whiteColor]};
        CGSize rsz = [ratio sizeWithAttributes:rAttrs];
        [ratio drawAtPoint:CGPointMake(CGRectGetMidX(bRect) - rsz.width * 0.5, CGRectGetMidY(bRect) - rsz.height * 0.5) withAttributes:rAttrs];
    }

    // 2. Vẽ trực tiếp lên từng tướng địch: Hitbox + Tên xanh + 4 chấm hồi chiêu dọc + Điểm Auto-Aim
    CGPoint myPt = CGPointMake(W * 0.5, H * 0.5);
    for (size_t i = 0; i < _enemies.size() && i < _screenPts.size(); ++i) {
        const auto& e = _enemies[i];
        if (!e.isAlive || !e.isVisible || !_onScreen[i]) continue;
        CGPoint p = CGPointMake(_screenPts[i].x, _screenPts[i].y);

        if (gCfg.showEspLine) {
            CGContextSetStrokeColorWithColor(ctx, [UIColor colorWithRed:1.0 green:0.9 blue:0.2 alpha:0.55].CGColor);
            CGContextSetLineWidth(ctx, 1.3);
            CGContextMoveToPoint(ctx, myPt.x, myPt.y);
            CGContextAddLineToPoint(ctx, p.x, p.y);
            CGContextStrokePath(ctx);
        }

        if (gCfg.showHitbox) {
            CGFloat rx = MAX(18.0, e.hitboxRadius);
            CGFloat ry = rx * 0.58;
            CGRect hb = CGRectMake(p.x - rx, p.y - ry, rx * 2.0, ry * 2.0);
            CGContextSetFillColorWithColor(ctx, [UIColor colorWithRed:0.1 green:0.85 blue:0.45 alpha:0.16].CGColor);
            CGContextFillEllipseInRect(ctx, hb);
            CGContextSetStrokeColorWithColor(ctx, [UIColor colorWithRed:0.2 green:1.0 blue:0.45 alpha:0.9].CGColor);
            CGContextSetLineWidth(ctx, 1.8);
            CGContextStrokeEllipseInRect(ctx, hb);
        }

        if (gCfg.showHeroName) {
            NSString* nm = [NSString stringWithUTF8String:e.heroName.c_str()];
            NSDictionary* attrs = @{
                NSFontAttributeName: [UIFont boldSystemFontOfSize:11.0],
                NSForegroundColorAttributeName: [UIColor colorWithRed:0.25 green:1.0 blue:0.35 alpha:1.0],
                NSStrokeColorAttributeName: [UIColor blackColor],
                NSStrokeWidthAttributeName: @(-3.0)
            };
            CGSize sz = [nm sizeWithAttributes:attrs];
            [nm drawAtPoint:CGPointMake(p.x - sz.width * 0.5, p.y - 44.0) withAttributes:attrs];
        }

        if (gCfg.showSkillDots) {
            CGFloat dotX = p.x + 28.0;
            CGFloat startY = p.y - 48.0;
            for (int k = 0; k < 4; ++k) {
                float rem = e.skills[k].remainingSec;
                BOOL ready = (rem <= 0.1f);
                CGFloat cy = startY + k * 14.5;
                CGRect dr = CGRectMake(dotX - 6.5, cy - 6.5, 13.0, 13.0);
                UIColor* col = ready ? (k == 3 ? [UIColor orangeColor] : [UIColor systemGreenColor]) : [UIColor colorWithWhite:0.08 alpha:0.92];
                CGContextSetFillColorWithColor(ctx, col.CGColor);
                CGContextFillEllipseInRect(ctx, dr);
                CGContextSetStrokeColorWithColor(ctx, [UIColor whiteColor].CGColor);
                CGContextSetLineWidth(ctx, 1.0);
                CGContextStrokeEllipseInRect(ctx, dr);
                if (!ready) {
                    NSString* cd = [NSString stringWithFormat:@"%d", (int)ceilf(rem)];
                    NSDictionary* cAttrs = @{NSFontAttributeName: [UIFont boldSystemFontOfSize:9.0], NSForegroundColorAttributeName: [UIColor yellowColor]};
                    CGSize csz = [cd sizeWithAttributes:cAttrs];
                    [cd drawAtPoint:CGPointMake(dotX - csz.width * 0.5, cy - csz.height * 0.5) withAttributes:cAttrs];
                }
            }
        }

        if (gCfg.showAimMarker && i < _hasAim.size() && _hasAim[i]) {
            CGPoint ap = CGPointMake(_aimPts[i].x, _aimPts[i].y);
            CGContextSetStrokeColorWithColor(ctx, [UIColor cyanColor].CGColor);
            CGContextSetLineWidth(ctx, 1.6);
            CGContextStrokeEllipseInRect(ctx, CGRectMake(ap.x - 8, ap.y - 8, 16, 16));
            CGContextMoveToPoint(ctx, ap.x - 10, ap.y);
            CGContextAddLineToPoint(ctx, ap.x + 10, ap.y);
            CGContextMoveToPoint(ctx, ap.x, ap.y - 10);
            CGContextAddLineToPoint(ctx, ap.x, ap.y + 10);
            CGContextStrokePath(ctx);
        }
    }

    if (!_rvaReady) {
        NSString* hint = @"DEMO UI — DIEN RVA TU dump.cs VAO AOVRva TRONG AOVOffsets.h";
        NSDictionary* hAttrs = @{
            NSFontAttributeName: [UIFont boldSystemFontOfSize:9.0],
            NSForegroundColorAttributeName: [UIColor colorWithWhite:1.0 alpha:0.45]
        };
        CGSize hsz = [hint sizeWithAttributes:hAttrs];
        [hint drawAtPoint:CGPointMake((W - hsz.width) * 0.5, H - 18.0) withAttributes:hAttrs];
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
}

+ (instancetype)shared {
    static HudOverlayHost* inst = nil;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ inst = [HudOverlayHost new]; });
    return inst;
}

- (void)start {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(3 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        CGRect bounds = [UIScreen mainScreen].bounds;
        _win = [[UIWindow alloc] initWithFrame:bounds];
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

        [self attachMenu];
        _link = [CADisplayLink displayLinkWithTarget:self selector:@selector(onTick)];
        _link.preferredFramesPerSecond = 60;
        [_link addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
    });
}

- (void)attachMenu {
    UIWindow* hostWin = [UIApplication sharedApplication].windows.firstObject;
    if (!hostWin) return;

    _btn = [UIButton buttonWithType:UIButtonTypeCustom];
    _btn.frame = CGRectMake(18, 22, 38, 38);
    _btn.layer.cornerRadius = 19;
    _btn.backgroundColor = [UIColor colorWithRed:0.78 green:0.08 blue:0.12 alpha:0.92];
    [_btn setTitle:@"HUD" forState:UIControlStateNormal];
    _btn.titleLabel.font = [UIFont boldSystemFontOfSize:10];
    [_btn addTarget:self action:@selector(togglePanel) forControlEvents:UIControlEventTouchUpInside];
    [_btn addGestureRecognizer:[[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(dragBtn:)]];
    [hostWin addSubview:_btn];

    _panel = [[UIView alloc] initWithFrame:CGRectMake(18, 68, 200, 220)];
    _panel.backgroundColor = [UIColor colorWithRed:0.07 green:0.09 blue:0.13 alpha:0.93];
    _panel.layer.cornerRadius = 12;
    _panel.hidden = YES;

    NSArray* items = @[@"Hitbox", @"4 Cham CD", @"Top 5 (3|2)", @"ESP Line", @"Auto-Aim", @"An Quay MH"];
    for (NSInteger i = 0; i < (NSInteger)items.count; ++i) {
        CGFloat y = 16 + i * 32;
        UILabel* l = [[UILabel alloc] initWithFrame:CGRectMake(12, y, 120, 24)];
        l.text = items[i];
        l.textColor = [UIColor whiteColor];
        l.font = [UIFont systemFontOfSize:12];
        [_panel addSubview:l];

        UISwitch* s = [UISwitch new];
        s.transform = CGAffineTransformMakeScale(0.65, 0.65);
        s.center = CGPointMake(166, y + 12);
        s.tag = i;
        s.on = (i != 3);
        [s addTarget:self action:@selector(onSwitch:) forControlEvents:UIControlEventValueChanged];
        [_panel addSubview:s];
    }
    [hostWin addSubview:_panel];
}

- (void)onSwitch:(UISwitch*)s {
    if (s.tag == 0) gCfg.showHitbox = s.isOn;
    else if (s.tag == 1) gCfg.showSkillDots = s.isOn;
    else if (s.tag == 2) gCfg.showTopBar = s.isOn;
    else if (s.tag == 3) gCfg.showEspLine = s.isOn;
    else if (s.tag == 4) gCfg.showAimMarker = s.isOn;
    else if (s.tag == 5) gCfg.hideOnCapture = s.isOn;
}

- (void)togglePanel { _panel.hidden = !_panel.hidden; }
- (void)dragBtn:(UIPanGestureRecognizer*)p { _btn.center = [p locationInView:_btn.superview]; }

- (void)onTick {
    CGRect b = [UIScreen mainScreen].bounds;
    if (!CGRectEqualToRect(_win.frame, b)) {
        _win.frame = b;
        _canvas.frame = b;
    }
    [_canvas tickAndRender];
}
@end

__attribute__((constructor))
static void DylibMainEntry(void) {
    [[HudOverlayHost shared] start];
}

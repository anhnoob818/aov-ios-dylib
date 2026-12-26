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
    bool clearFog = true;         // Tắt lớp sương mù & vẫn hiển thị địch khi ẩn tầm nhìn
    float camZoomScale = 1.25f;   // Tăng tầm nhìn (1.00x = mặc định, tới 1.65x)
    bool hideOnCapture = false;   // Mặc định TẮT để dễ kiểm tra khi quay màn hình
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
    Vec2f _localScreenPt;
    BOOL _hasLocalScreenPt;
    int _aliveCnt;
    int _deadCnt;
    BOOL _hadContent;
}

- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.backgroundColor = [UIColor clearColor];
        self.opaque = NO;
        self.userInteractionEnabled = NO;
        // Giảm 9 lần RAM backing store trên màn @3x để tránh iOS Jetsam văng game
        self.contentScaleFactor = 1.0;
        _rvaReady = _bridge.init() ? YES : NO;
        _hadContent = NO;
        _hasLocalScreenPt = NO;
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
    _hasLocalScreenPt = NO;

    CGFloat w = self.bounds.size.width;
    CGFloat h = self.bounds.size.height;
    if (w < 10 || h < 10) return;

    if (!gCfg.enabled) {
        if (_hadContent) {
            _hadContent = NO;
            [self setNeedsDisplay];
        }
        return;
    }

    if (!_rvaReady) {
        _rvaReady = _bridge.init() ? YES : NO;
    }

    CFTimeInterval now = CACurrentMediaTime();

    if (_rvaReady) {
        // 1. Chỉ xử lý khi KyriosFramework đã khởi tạo và trong trận có tướng (0 lần gọi hàm game)
        if (!_bridge.isRuntimeSafe()) {
            if (_hadContent) {
                _hadContent = NO;
                [self setNeedsDisplay];
            }
            return;
        }

        std::vector<uintptr_t> heroes = _bridge.readHeroActors();
        if (heroes.empty()) {
            if (_hadContent) {
                _hadContent = NO;
                [self setNeedsDisplay];
            }
            return;
        }

        // 2. Lấy MainCamera trận đấu (CameraSystem.m_mainCamera -> TagManager)
        uintptr_t nativeCam = _bridge.findMainCameraNativePtr();
        if (!nativeCam) {
            if (_hadContent) {
                _hadContent = NO;
                [self setNeedsDisplay];
            }
            return;
        }

        // 3. Áp dụng Tăng tầm nhìn (Cam Xa) & Xóa lớp tối sương mù trước khi tính ma trận chiếu
        _bridge.applyCameraZoom(nativeCam, gCfg.camZoomScale);
        _bridge.applyClearFogEffect(gCfg.clearFog);

        // 4. Tính ma trận ViewProjection 4x4 trực tiếp từ Projection (+0xC0) * View (+0x80) mỗi khung hình
        Mat4f vpMatrix;
        if (!_bridge.readCameraViewProj(nativeCam, vpMatrix)) {
            if (_hadContent) {
                _hadContent = NO;
                [self setNeedsDisplay];
            }
            return;
        }

        float uiW = (float)w;
        float uiH = (float)h;

        // 5. Lấy tướng bản thân (phe & vị trí thật từ Transform) để lọc địch, vẽ ESP Line và tính Auto-Aim
        uintptr_t localActor = _bridge.getLocalActorPtr();
        int localCamp = -1;
        Vec3f casterPos = {0.0f, 0.0f, 0.0f};
        if (SafeMemory::isValidPtr(localActor)) {
            EnemyHeroEntity localEnt;
            if (_bridge.readActorState(localActor, localCamp, localEnt)) {
                casterPos = localEnt.worldPos;
                Vec2f lpt;
                if (UnityRvaBridge::projectWorldToUI(vpMatrix, casterPos, uiW, uiH, lpt)) {
                    _localScreenPt = lpt;
                    _hasLocalScreenPt = YES;
                }
            }
        }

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
            bool visibleOnScreen = UnityRvaBridge::projectWorldToUI(vpMatrix, e.worldPos, uiW, uiH, screenPt);

            Vec2f aimScreenPt = {0.0f, 0.0f};
            bool hasAimPt = false;
            if (visibleOnScreen && e.isAlive && (e.isVisible || gCfg.clearFog) && SafeMemory::isValidPtr(localActor)) {
                Vec3f interceptWorld;
                if (predictSkillshotIntercept(casterPos, e, 16.0f, 0.22f, 12.0f, interceptWorld)) {
                    hasAimPt = UnityRvaBridge::projectWorldToUI(vpMatrix, interceptWorld, uiW, uiH, aimScreenPt);
                }
            }

            _enemies.push_back(e);
            _screenPts.push_back(screenPt);
            _onScreen.push_back(visibleOnScreen);
            _aimPts.push_back(aimScreenPt);
            _hasAim.push_back(hasAimPt);
            enemyIdx++;
        }
    }

    if (!_enemies.empty()) {
        _hadContent = YES;
        [self setNeedsDisplay];
    } else if (_hadContent) {
        _hadContent = NO;
        [self setNeedsDisplay];
    }
}

- (void)drawRect:(CGRect)rect {
    if (!gCfg.enabled) return;
    if (gCfg.hideOnCapture && [UIScreen mainScreen].isCaptured) return;

    CGContextRef ctx = UIGraphicsGetCurrentContext();
    if (!ctx) return;
    CGFloat W = rect.size.width;
    CGFloat H = rect.size.height;

    // 1. Thanh 5 tướng địch trên cùng + chấm xanh Ult + huy hiệu Phép bổ trợ + badge Sống|Chết
    if (gCfg.showTopBar && !_enemies.empty()) {
        CGFloat startX = W * 0.37;
        CGFloat barY = 26.0;
        CGFloat stepX = 36.0;
        for (size_t i = 0; i < _enemies.size() && i < 5; ++i) {
            const auto& e = _enemies[i];
            CGFloat cx = startX + i * stepX;
            CGRect av = CGRectMake(cx - 13, barY - 13, 26, 26);
            UIColor* fillCol = e.isAlive
                ? (e.isVisible ? [UIColor colorWithRed:0.12 green:0.15 blue:0.20 alpha:0.88]
                               : [UIColor colorWithRed:0.28 green:0.14 blue:0.06 alpha:0.90])
                : [UIColor colorWithWhite:0.08 alpha:0.85];
            CGContextSetFillColorWithColor(ctx, fillCol.CGColor);
            CGContextFillEllipseInRect(ctx, av);

            UIColor* strokeCol = e.isAlive
                ? (e.isVisible ? [UIColor orangeColor] : [UIColor systemYellowColor])
                : [UIColor darkGrayColor];
            CGContextSetStrokeColorWithColor(ctx, strokeCol.CGColor);
            CGContextSetLineWidth(ctx, 1.6);
            CGContextStrokeEllipseInRect(ctx, av);

            NSString* fullNm = [NSString stringWithUTF8String:e.heroName.c_str()] ?: @"Ene";
            NSString* shortNm = (fullNm.length > 3) ? [fullNm substringToIndex:3] : fullNm;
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

        CGRect bRect = CGRectMake(startX + 5 * stepX - 4, barY - 10, 34, 20);
        [[UIColor colorWithRed:0.65 green:0.10 blue:0.10 alpha:0.92] setFill];
        [[UIBezierPath bezierPathWithRoundedRect:bRect cornerRadius:5] fill];
        NSString* ratio = [NSString stringWithFormat:@"%d|%d", _aliveCnt, _deadCnt];
        NSDictionary* rAttrs = @{NSFontAttributeName: [UIFont boldSystemFontOfSize:11], NSForegroundColorAttributeName: [UIColor whiteColor]};
        CGSize rsz = [ratio sizeWithAttributes:rAttrs];
        [ratio drawAtPoint:CGPointMake(CGRectGetMidX(bRect) - rsz.width * 0.5, CGRectGetMidY(bRect) - rsz.height * 0.5) withAttributes:rAttrs];
    }

    // 2. Vẽ trực tiếp lên từng tướng địch: Hitbox bám chân + Tên + 4 chấm hồi chiêu + Điểm Auto-Aim
    CGPoint myPt = _hasLocalScreenPt ? CGPointMake(_localScreenPt.x, _localScreenPt.y) : CGPointMake(W * 0.5, H * 0.5);
    for (size_t i = 0; i < _enemies.size() && i < _screenPts.size(); ++i) {
        const auto& e = _enemies[i];
        if (!e.isAlive || !_onScreen[i]) continue;
        if (!e.isVisible && !gCfg.clearFog) continue;

        CGPoint p = CGPointMake(_screenPts[i].x, _screenPts[i].y);
        // Bỏ qua điểm văng quá xa khung nhìn
        if (p.x < -120 || p.x > W + 120 || p.y < -120 || p.y > H + 120) continue;

        BOOL inFog = !e.isVisible;

        if (gCfg.showEspLine) {
            UIColor* lineCol = inFog
                ? [UIColor colorWithRed:1.0 green:0.55 blue:0.15 alpha:0.65]
                : [UIColor colorWithRed:1.0 green:0.90 blue:0.20 alpha:0.55];
            CGContextSetStrokeColorWithColor(ctx, lineCol.CGColor);
            CGContextSetLineWidth(ctx, 1.3);
            CGContextMoveToPoint(ctx, myPt.x, myPt.y);
            CGContextAddLineToPoint(ctx, p.x, p.y);
            CGContextStrokePath(ctx);
        }

        if (gCfg.showHitbox) {
            CGFloat rx = MAX(18.0, e.hitboxRadius);
            CGFloat ry = rx * 0.58;
            CGRect hb = CGRectMake(p.x - rx, p.y - ry, rx * 2.0, ry * 2.0);
            UIColor* hbFill = inFog
                ? [UIColor colorWithRed:1.0 green:0.55 blue:0.10 alpha:0.22]
                : [UIColor colorWithRed:0.1 green:0.85 blue:0.45 alpha:0.16];
            UIColor* hbStroke = inFog
                ? [UIColor colorWithRed:1.0 green:0.65 blue:0.15 alpha:0.95]
                : [UIColor colorWithRed:0.2 green:1.0 blue:0.45 alpha:0.90];
            CGContextSetFillColorWithColor(ctx, hbFill.CGColor);
            CGContextFillEllipseInRect(ctx, hb);
            CGContextSetStrokeColorWithColor(ctx, hbStroke.CGColor);
            CGContextSetLineWidth(ctx, 1.8);
            CGContextStrokeEllipseInRect(ctx, hb);
        }

        if (gCfg.showHeroName) {
            NSString* rawNm = [NSString stringWithUTF8String:e.heroName.c_str()] ?: @"Enemy";
            NSString* nm = inFog ? [NSString stringWithFormat:@"%@ [SM]", rawNm] : rawNm;
            UIColor* nameCol = inFog
                ? [UIColor colorWithRed:1.0 green:0.75 blue:0.20 alpha:1.0]
                : [UIColor colorWithRed:0.25 green:1.0 blue:0.35 alpha:1.0];
            NSDictionary* attrs = @{
                NSFontAttributeName: [UIFont boldSystemFontOfSize:11.0],
                NSForegroundColorAttributeName: nameCol,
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
    UILabel* _camValLabel;
    CADisplayLink* _link;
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

- (void)setupOverlayWhenReady {
    UIWindowScene* scene = [self activeWindowScene];
    if (!scene) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(2 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            [self setupOverlayWhenReady];
        });
        return;
    }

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
    _link.preferredFramesPerSecond = 30;
    [_link addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
}

- (void)start {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(6 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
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

    // Tránh Dynamic Island / tai thỏ bên trái trên iPhone 15 Pro Max khi xoay ngang
    CGFloat safeLeft = MAX(58.0, hostWin.safeAreaInsets.left + 8.0);

    _btn = [UIButton buttonWithType:UIButtonTypeCustom];
    _btn.frame = CGRectMake(safeLeft, 18, 38, 38);
    _btn.layer.cornerRadius = 19;
    _btn.backgroundColor = [UIColor colorWithRed:0.78 green:0.08 blue:0.12 alpha:0.92];
    [_btn setTitle:@"HUD" forState:UIControlStateNormal];
    _btn.titleLabel.font = [UIFont boldSystemFontOfSize:10];
    [_btn addTarget:self action:@selector(togglePanel) forControlEvents:UIControlEventTouchUpInside];
    [_btn addGestureRecognizer:[[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(dragBtn:)]];
    [hostWin addSubview:_btn];

    _panel = [[UIView alloc] initWithFrame:CGRectMake(safeLeft, 62, 224, 290)];
    _panel.backgroundColor = [UIColor colorWithRed:0.07 green:0.09 blue:0.13 alpha:0.94];
    _panel.layer.cornerRadius = 12;
    _panel.layer.borderColor = [UIColor colorWithWhite:1.0 alpha:0.16].CGColor;
    _panel.layer.borderWidth = 1.0;
    _panel.hidden = YES;

    NSArray* items = @[
        @"Hitbox",
        @"4 Cham CD",
        @"Top 5 (S|C)",
        @"ESP Line",
        @"Auto-Aim",
        @"Xoa Suong Mu",
        @"An Quay MH"
    ];
    BOOL defaults[7] = {
        gCfg.showHitbox,
        gCfg.showSkillDots,
        gCfg.showTopBar,
        gCfg.showEspLine,
        gCfg.showAimMarker,
        gCfg.clearFog,
        gCfg.hideOnCapture
    };
    for (NSInteger i = 0; i < (NSInteger)items.count; ++i) {
        CGFloat y = 12 + i * 31;
        UILabel* l = [[UILabel alloc] initWithFrame:CGRectMake(12, y, 136, 24)];
        l.text = items[i];
        l.textColor = [UIColor whiteColor];
        l.font = [UIFont systemFontOfSize:12];
        [_panel addSubview:l];

        UISwitch* s = [UISwitch new];
        s.transform = CGAffineTransformMakeScale(0.65, 0.65);
        s.center = CGPointMake(188, y + 12);
        s.tag = i;
        s.on = defaults[i];
        [s addTarget:self action:@selector(onSwitch:) forControlEvents:UIControlEventValueChanged];
        [_panel addSubview:s];
    }

    // Thanh chỉnh Tăng Tầm Nhìn (Cam Xa) ngay trong panel: 1.00x -> 1.65x
    CGFloat camY = 12 + 7 * 31 + 4;
    _camValLabel = [[UILabel alloc] initWithFrame:CGRectMake(12, camY, 200, 18)];
    _camValLabel.text = [NSString stringWithFormat:@"Cam Xa (Tam Nhin): %.2fx", gCfg.camZoomScale];
    _camValLabel.textColor = [UIColor colorWithRed:0.35 green:0.90 blue:1.0 alpha:1.0];
    _camValLabel.font = [UIFont boldSystemFontOfSize:11];
    [_panel addSubview:_camValLabel];

    UISlider* camSlider = [[UISlider alloc] initWithFrame:CGRectMake(12, camY + 20, 200, 26)];
    camSlider.minimumValue = 1.00f;
    camSlider.maximumValue = 1.65f;
    camSlider.value = gCfg.camZoomScale;
    camSlider.minimumTrackTintColor = [UIColor systemCyanColor];
    [camSlider addTarget:self action:@selector(onCamSlider:) forControlEvents:UIControlEventValueChanged];
    [_panel addSubview:camSlider];

    [hostWin addSubview:_panel];
}

- (void)onSwitch:(UISwitch*)s {
    if (s.tag == 0) gCfg.showHitbox = s.isOn;
    else if (s.tag == 1) gCfg.showSkillDots = s.isOn;
    else if (s.tag == 2) gCfg.showTopBar = s.isOn;
    else if (s.tag == 3) gCfg.showEspLine = s.isOn;
    else if (s.tag == 4) gCfg.showAimMarker = s.isOn;
    else if (s.tag == 5) gCfg.clearFog = s.isOn;
    else if (s.tag == 6) gCfg.hideOnCapture = s.isOn;
}

- (void)onCamSlider:(UISlider*)slider {
    gCfg.camZoomScale = slider.value;
    _camValLabel.text = [NSString stringWithFormat:@"Cam Xa (Tam Nhin): %.2fx", gCfg.camZoomScale];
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
    [_canvas tickAndRender];
}
@end

__attribute__((constructor))
static void DylibMainEntry(void) {
    [[HudOverlayHost shared] start];
}

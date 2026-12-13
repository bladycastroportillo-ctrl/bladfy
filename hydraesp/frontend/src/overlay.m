#import "overlay.h"
#include "hydra_math.h"

static UIView *g_overlay = nil;
static CAShapeLayer *g_green = nil;
static CAShapeLayer *g_yellow = nil;
static CAShapeLayer *g_red = nil;
static CAShapeLayer *g_bar_bg = nil;
static CAShapeLayer *g_bar_fg = nil;

static CGFloat g_w = 0.0f;
static CGFloat g_h = 0.0f;

void overlay_clear(void)
{
    if (!g_overlay)
        return;

    dispatch_async(dispatch_get_main_queue(), ^{
        g_green.path = NULL;
        g_yellow.path = NULL;
        g_red.path = NULL;
        g_bar_bg.path = NULL;
        g_bar_fg.path = NULL;
    });
}

void overlay_create(UIWindow *window)
{
    if (g_overlay || !window)
        return;

    CGRect bounds = [UIScreen mainScreen].bounds;
    g_w = MAX(bounds.size.width, bounds.size.height);
    g_h = MIN(bounds.size.width, bounds.size.height);

    /*
     * Secure UITextField: its internal container is excluded from
     * screen recordings, so anything drawn inside disappears from
     * captures too.
     */
    UITextField *secure = [[UITextField alloc] initWithFrame:CGRectMake(0, 0, g_w, g_h)];
    secure.userInteractionEnabled = NO;
    secure.backgroundColor = [UIColor clearColor];
#if HIDE_OVERLAY_FROM_CAPTURE
    secure.secureTextEntry = YES;
#endif

    UIView *container = secure.subviews.firstObject ?: secure;

    g_overlay = [[UIView alloc] initWithFrame:CGRectMake(0, 0, g_w, g_h)];
    g_overlay.backgroundColor = [UIColor clearColor];
    g_overlay.userInteractionEnabled = NO;
    g_overlay.center = CGPointMake(bounds.size.width / 2.0f, bounds.size.height / 2.0f);
    g_overlay.transform = CGAffineTransformMakeRotation(OVERLAY_ROTATION);

    g_green = [CAShapeLayer layer];
    g_yellow = [CAShapeLayer layer];
    g_red = [CAShapeLayer layer];
    g_bar_bg = [CAShapeLayer layer];
    g_bar_fg = [CAShapeLayer layer];

    for (CAShapeLayer *l in @[g_green, g_yellow, g_red, g_bar_bg, g_bar_fg]) {
        l.frame = g_overlay.bounds;
        l.fillColor = [UIColor clearColor].CGColor;
        l.strokeColor = [UIColor clearColor].CGColor;
        l.lineWidth = ESP_LINE_WIDTH;
        [g_overlay.layer addSublayer:l];
    }

    [container addSubview:g_overlay];
    [window addSubview:secure];
}

void overlay_update(const net_packet_t *pkt)
{
    if (!g_overlay || !pkt || pkt->count == 0)
        return;

    CGMutablePathRef green = CGPathCreateMutable();
    CGMutablePathRef yellow = CGPathCreateMutable();
    CGMutablePathRef red = CGPathCreateMutable();
    CGMutablePathRef bars_bg = CGPathCreateMutable();
    CGMutablePathRef bars_fg = CGPathCreateMutable();

    for (int i = 0; i < pkt->count; i++) {
        const net_player_t *p = &pkt->players[i];

        vec3_t head = p->pos;
        vec3_t feet = p->pos;
        head.z += 75.0f;
        feet.z -= 75.0f;

        vec2_t sh, sf;
        if (!hydra_world_to_screen(pkt->cam_loc, pkt->cam_rot, head, pkt->fov, g_w, g_h, &sh))
            continue;
        if (!hydra_world_to_screen(pkt->cam_loc, pkt->cam_rot, feet, pkt->fov, g_w, g_h, &sf))
            continue;

        CGFloat x1 = sh.x, y1 = sh.y;
        CGFloat x2 = sf.x, y2 = sf.y;

        if (y2 < y1) {
            CGFloat t = y1; y1 = y2; y2 = t;
        }

        CGFloat bh = y2 - y1;
        if (bh < 4.0f || bh > g_h)
            continue;

        CGFloat bw = bh * 0.45f;
        CGFloat cx = (x1 + x2) * 0.5f;

#if MIRROR_X
        cx = g_w - cx;
#endif

        CGRect box = CGRectMake(cx - bw * 0.5f, y1, bw, bh);

        float pct = 0.0f;
        if (p->max_health > 0.0f)
            pct = (p->health / p->max_health) * 100.0f;

        CGMutablePathRef target = (pct > 70.0f) ? green : (pct > 35.0f ? yellow : red);
        CGPathAddRect(target, NULL, box);

#if DRAW_HEALTH_BAR
        CGFloat bar_w = bw;
        CGFloat bar_h = 3.0f;
        CGRect bar = CGRectMake(cx - bar_w * 0.5f, y1 - bar_h - 3.0f, bar_w, bar_h);
        CGPathAddRect(bars_bg, NULL, bar);
        if (pct > 0.0f) {
            CGRect fill = bar;
            fill.size.width = bar_w * (pct / 100.0f);
            CGPathAddRect(bars_fg, NULL, fill);
        }
#endif
    }

    dispatch_async(dispatch_get_main_queue(), ^{
        g_green.path = green;
        g_yellow.path = yellow;
        g_red.path = red;
        g_bar_bg.path = bars_bg;
        g_bar_fg.path = bars_fg;

        g_green.strokeColor = [UIColor colorWithRed:0.2f green:1.0f blue:0.3f alpha:1.0f].CGColor;
        g_yellow.strokeColor = [UIColor colorWithRed:1.0f green:0.85f blue:0.2f alpha:1.0f].CGColor;
        g_red.strokeColor = [UIColor colorWithRed:1.0f green:0.25f blue:0.2f alpha:1.0f].CGColor;
        g_bar_bg.strokeColor = [UIColor colorWithWhite:0.0f alpha:0.6f].CGColor;
        g_bar_fg.strokeColor = [UIColor clearColor].CGColor;
        g_bar_fg.fillColor = [UIColor colorWithRed:0.2f green:1.0f blue:0.3f alpha:0.9f].CGColor;

        CGPathRelease(green);
        CGPathRelease(yellow);
        CGPathRelease(red);
        CGPathRelease(bars_bg);
        CGPathRelease(bars_fg);
    });
}

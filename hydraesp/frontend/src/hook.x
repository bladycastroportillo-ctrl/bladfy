#import "pch.h"
#import "overlay.h"
#import "network.h"

static bool g_started = false;

static void hydra_boot(UIWindow *window)
{
    if (!window || g_started)
        return;
    g_started = true;

    dispatch_async(dispatch_get_main_queue(), ^{
        overlay_create(window);
    });

    dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_HIGH, 0), ^{
        network_start();
    });
}

%hook UIWindow

- (instancetype)initWithFrame:(CGRect)frame
{
    self = %orig;
    hydra_boot(self);
    return self;
}

- (instancetype)initWithWindowScene:(UIWindowScene *)scene
{
    self = %orig;
    hydra_boot(self);
    return self;
}

%end

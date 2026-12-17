/* Local keyboard monitor (main thread) for live EN <-> Tiếng Việt toggle (F10 / Cmd+Shift+V). */
#import <Cocoa/Cocoa.h>

extern void dvi_on_toggle_hotkey(void);
static id g_dvi_key_monitor = nil;

void dvi_install_hotkey_monitor(void) {
    dispatch_async(dispatch_get_main_queue(), ^{
        if (g_dvi_key_monitor) return;
        g_dvi_key_monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
                                                                  handler:^NSEvent *(NSEvent *event) {
            if (!event || [event isARepeat]) return event;
            NSEventModifierFlags mods = [event modifierFlags] & NSEventModifierFlagDeviceIndependentFlagsMask;
            bool cmd   = (mods & NSEventModifierFlagCommand) != 0;
            bool shift = (mods & NSEventModifierFlagShift) != 0;
            bool opt   = (mods & NSEventModifierFlagOption) != 0;
            bool ctrl  = (mods & NSEventModifierFlagControl) != 0;
            unsigned short kc = [event keyCode];

            /* F10 (0x6D) without modifiers, OR Cmd+Shift+V (0x09) */
            if ((!cmd && !opt && !ctrl && kc == 0x6D) ||
                (cmd && shift && !opt && !ctrl && kc == 0x09)) {
                dvi_on_toggle_hotkey();
                return nil;
            }
            return event;
        }];
    });
}

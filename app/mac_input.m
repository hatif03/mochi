// macOS hold-to-talk (Control+Option), clipboard, and paste for Mochi.
#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>
#import <Carbon/Carbon.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

static CFMachPortRef tb_tap;
static CFRunLoopSourceRef tb_tap_src;
static volatile int tb_ctrl;
static volatile int tb_opt;
static volatile int tb_hold;
static volatile int tb_escape;
static volatile int tb_hold_edge;

static int tb_mod_down(CGEventFlags f, CGEventFlags bit) { return (f & bit) ? 1 : 0; }

static CGEventRef tb_tap_cb(CGEventTapProxy proxy, CGEventType type, CGEventRef event, void *info) {
    (void)proxy; (void)info;
    if (type == kCGEventTapDisabledByTimeout || type == kCGEventTapDisabledByUserInput) {
        if (tb_tap) CGEventTapEnable(tb_tap, true);
        return event;
    }
    CGEventFlags flags = CGEventGetFlags(event);
    tb_ctrl = tb_mod_down(flags, kCGEventFlagMaskControl);
    tb_opt = tb_mod_down(flags, kCGEventFlagMaskAlternate);
    if (type == kCGEventKeyDown) {
        CGKeyCode key = (CGKeyCode)CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode);
        if (key == kVK_Escape) tb_escape = 1;
    }
    int both = tb_ctrl && tb_opt;
    if (both && !tb_hold) { tb_hold = 1; tb_hold_edge = 1; }
    else if (!both && tb_hold) { tb_hold = 0; tb_hold_edge = 2; }
    return event;
}

int32_t ms_hook_start(void) {
    if (tb_tap) return 0;
    tb_ctrl = tb_opt = tb_hold = tb_escape = tb_hold_edge = 0;
    CGEventMask mask = CGEventMaskBit(kCGEventFlagsChanged) | CGEventMaskBit(kCGEventKeyDown) | CGEventMaskBit(kCGEventKeyUp);
    tb_tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap, kCGEventTapOptionListenOnly, mask, tb_tap_cb, NULL);
    if (!tb_tap) return -1;
    tb_tap_src = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, tb_tap, 0);
    CFRunLoopAddSource(CFRunLoopGetMain(), tb_tap_src, kCFRunLoopCommonModes);
    CGEventTapEnable(tb_tap, true);
    return 0;
}

int32_t ms_hook_stop(void) {
    if (tb_tap) {
        CGEventTapEnable(tb_tap, false);
        if (tb_tap_src) {
            CFRunLoopRemoveSource(CFRunLoopGetMain(), tb_tap_src, kCFRunLoopCommonModes);
            CFRelease(tb_tap_src);
            tb_tap_src = NULL;
        }
        CFRelease(tb_tap);
        tb_tap = NULL;
    }
    return 0;
}

int32_t ms_hook_poll(void) {
    if (tb_escape) { tb_escape = 0; return 3; }
    int edge = tb_hold_edge;
    tb_hold_edge = 0;
    if (edge == 1) return 1;
    if (edge == 2) return 2;
    if (tb_hold) return 4;
    return 0;
}

int32_t ms_clipboard_set(const uint8_t *s, size_t n) {
    @autoreleasepool {
        NSString *text = [[NSString alloc] initWithBytes:s length:n encoding:NSUTF8StringEncoding];
        if (!text) return -1;
        NSPasteboard *pb = [NSPasteboard generalPasteboard];
        [pb clearContents];
        return [pb setString:text forType:NSPasteboardTypeString] ? 0 : -1;
    }
}

uint64_t ms_clipboard_get(uint8_t *dst, size_t len) {
    @autoreleasepool {
        NSString *text = [[NSPasteboard generalPasteboard] stringForType:NSPasteboardTypeString];
        if (!text) return 0;
        const char *u = text.UTF8String;
        if (!u) return 0;
        size_t n = strlen(u);
        if (n > len) n = len;
        memcpy(dst, u, n);
        return n;
    }
}

static void tb_wait_mods(void) {
    for (int i = 0; i < 100; i++) {
        CGEventFlags f = CGEventSourceFlagsState(kCGEventSourceStateCombinedSessionState);
        if (!(f & (kCGEventFlagMaskControl | kCGEventFlagMaskAlternate | kCGEventFlagMaskCommand | kCGEventFlagMaskShift))) return;
        usleep(20000);
    }
}

uint64_t ms_foreground_app(uint8_t *dst, size_t len) {
    @autoreleasepool {
        NSRunningApplication *app = [[NSWorkspace sharedWorkspace] frontmostApplication];
        NSString *name = app.localizedName ?: @"";
        const char *u = name.UTF8String;
        if (!u) return 0;
        size_t n = strlen(u);
        if (n > len) n = len;
        memcpy(dst, u, n);
        for (size_t i = 0; i < n; i++) {
            if (dst[i] >= 'A' && dst[i] <= 'Z') dst[i] = (uint8_t)(dst[i] - 'A' + 'a');
        }
        return n;
    }
}

int32_t ms_paste(void) {
    tb_wait_mods();
    CGEventSourceRef src = CGEventSourceCreate(kCGEventSourceStateHIDSystemState);
    CGEventRef down = CGEventCreateKeyboardEvent(src, (CGKeyCode)kVK_ANSI_V, true);
    CGEventRef up = CGEventCreateKeyboardEvent(src, (CGKeyCode)kVK_ANSI_V, false);
    if (!down || !up) {
        if (down) CFRelease(down);
        if (up) CFRelease(up);
        if (src) CFRelease(src);
        return -1;
    }
    CGEventSetFlags(down, kCGEventFlagMaskCommand);
    CGEventSetFlags(up, kCGEventFlagMaskCommand);
    CGEventPost(kCGHIDEventTap, down);
    usleep(50000);
    CGEventPost(kCGHIDEventTap, up);
    CFRelease(down);
    CFRelease(up);
    if (src) CFRelease(src);
    usleep(50000);
    return 0;
}

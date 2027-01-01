// macOS talk keys, hands-free, paste-last hotkeys, clipboard paste, start at login.
#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>
#import <Carbon/Carbon.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <mach-o/dyld.h>
#include <os/lock.h>

static CFMachPortRef tb_tap;
static CFRunLoopSourceRef tb_tap_src;

// Talk keys: 0 Control+Option (default), 1 fn (set the Globe key to "Do Nothing"), 2 Right Command.
static volatile int tb_preset;
static volatile int tb_active;    // a dictation session is running
static int tb_locked;             // hands-free: keep listening after the keys are released
static int tb_combo;
static int tb_fn;
static int tb_eat_space, tb_eat_v, tb_eat_c;

#define TB_RCMD 0x00000010ULL     // NX_DEVICERCMDKEYMASK

// Poll codes: 1 start, 2 end, 3 cancel (Esc), 4 still listening, 5 paste last, 6 hands-free on,
// 7 copy last, 8 quiet cancel (another shortcut was pressed with the talk keys).
static os_unfair_lock tb_q_lock = OS_UNFAIR_LOCK_INIT;
static int32_t tb_q[32];
static int tb_q_head, tb_q_len;

static void tb_q_push(int32_t ev) {
    os_unfair_lock_lock(&tb_q_lock);
    if (tb_q_len < 32) {
        tb_q[(tb_q_head + tb_q_len) % 32] = ev;
        tb_q_len++;
    }
    os_unfair_lock_unlock(&tb_q_lock);
}

static int32_t tb_q_pop(void) {
    int32_t ev = 0;
    os_unfair_lock_lock(&tb_q_lock);
    if (tb_q_len > 0) {
        ev = tb_q[tb_q_head];
        tb_q_head = (tb_q_head + 1) % 32;
        tb_q_len--;
    }
    os_unfair_lock_unlock(&tb_q_lock);
    return ev;
}

static int tb_combo_now(CGEventFlags f) {
    switch (tb_preset) {
    case 1: return tb_fn;
    case 2: return (f & TB_RCMD) ? 1 : 0;
    default: return (f & kCGEventFlagMaskControl) && (f & kCGEventFlagMaskAlternate);
    }
}

static CGEventRef tb_tap_cb(CGEventTapProxy proxy, CGEventType type, CGEventRef event, void *info) {
    (void)proxy; (void)info;
    if (type == kCGEventTapDisabledByTimeout || type == kCGEventTapDisabledByUserInput) {
        if (tb_tap) CGEventTapEnable(tb_tap, true);
        return event;
    }
    CGEventFlags flags = CGEventGetFlags(event);
    if (type == kCGEventFlagsChanged) tb_fn = (flags & kCGEventFlagMaskSecondaryFn) ? 1 : 0;
    int combo = tb_combo_now(flags);
    if (combo && !tb_combo) {
        tb_combo = 1;
        if (!tb_active) { tb_active = 1; tb_locked = 0; tb_q_push(1); }
        else if (tb_locked) { tb_active = 0; tb_locked = 0; tb_q_push(2); }
    } else if (!combo && tb_combo) {
        tb_combo = 0;
        if (tb_active && !tb_locked) { tb_active = 0; tb_q_push(2); }
    }
    if (type != kCGEventKeyDown && type != kCGEventKeyUp) return event;
    int down = type == kCGEventKeyDown;
    CGKeyCode key = (CGKeyCode)CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode);
    int eat = 0;
    int ctrl_cmd = (flags & kCGEventFlagMaskControl) && (flags & kCGEventFlagMaskCommand);
    if (key == kVK_Space) {
        if (down && tb_combo && tb_active && !tb_locked) { tb_locked = 1; tb_eat_space = 1; tb_q_push(6); eat = 1; }
        else if (tb_eat_space) { eat = 1; if (!down) tb_eat_space = 0; }
    } else if (key == kVK_Escape) {
        if (down && tb_active) { tb_active = 0; tb_locked = 0; tb_q_push(3); }
    } else if (key == kVK_ANSI_V && (ctrl_cmd || tb_eat_v)) {
        if (down && !tb_eat_v) { tb_eat_v = 1; tb_q_push(5); }
        eat = 1;
        if (!down) tb_eat_v = 0;
    } else if (key == kVK_ANSI_C && (ctrl_cmd || tb_eat_c)) {
        if (down && !tb_eat_c) { tb_eat_c = 1; tb_q_push(7); }
        eat = 1;
        if (!down) tb_eat_c = 0;
    } else if (down && tb_active && !tb_locked && tb_combo) {
        tb_active = 0;
        tb_q_push(8);
    }
    return eat ? NULL : event;
}

int32_t ms_hook_start(void) {
    if (tb_tap) return 0;
    tb_active = 0;
    tb_locked = tb_combo = tb_fn = 0;
    tb_eat_space = tb_eat_v = tb_eat_c = 0;
    tb_q_head = tb_q_len = 0;
    CGEventMask mask = CGEventMaskBit(kCGEventFlagsChanged) | CGEventMaskBit(kCGEventKeyDown) | CGEventMaskBit(kCGEventKeyUp);
    // An active tap can swallow the hands-free Space; it needs Accessibility. Fall back to listening.
    tb_tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap, kCGEventTapOptionDefault, mask, tb_tap_cb, NULL);
    if (!tb_tap) tb_tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap, kCGEventTapOptionListenOnly, mask, tb_tap_cb, NULL);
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

int32_t ms_hook_config(int32_t preset) {
    tb_preset = (preset < 0 || preset > 2) ? 0 : preset;
    return 0;
}

int32_t ms_hook_reset(void) {
    tb_active = 0;
    tb_locked = 0;
    return 0;
}

int32_t ms_hook_poll(void) {
    int32_t ev = tb_q_pop();
    if (ev) return ev;
    return tb_active ? 4 : 0;
}

uint64_t ms_exe_path(uint8_t *dst, size_t len) {
    char buf[4096];
    uint32_t n = sizeof(buf);
    if (_NSGetExecutablePath(buf, &n) != 0) return 0;
    char real[PATH_MAX];
    const char *p = realpath(buf, real) ? real : buf;
    size_t k = strlen(p);
    if (k > len) k = len;
    memcpy(dst, p, k);
    return k;
}

static NSString *tb_agent_path(void) {
    return [NSHomeDirectory() stringByAppendingPathComponent:@"Library/LaunchAgents/dev.mochi.app.plist"];
}

// Start at login with a per-user LaunchAgent.
int32_t ms_autostart(int32_t on, const uint8_t *path, size_t n) {
    @autoreleasepool {
        NSString *plist = tb_agent_path();
        if (!on) {
            [[NSFileManager defaultManager] removeItemAtPath:plist error:nil];
            return 0;
        }
        NSString *exe = [[NSString alloc] initWithBytes:path length:n encoding:NSUTF8StringEncoding];
        if (!exe) return -1;
        NSDictionary *d = @{ @"Label": @"dev.mochi.app", @"ProgramArguments": @[exe], @"RunAtLoad": @YES };
        [[NSFileManager defaultManager] createDirectoryAtPath:[plist stringByDeletingLastPathComponent] withIntermediateDirectories:YES attributes:nil error:nil];
        return [d writeToFile:plist atomically:YES] ? 0 : -1;
    }
}

int32_t ms_autostart_on(void) {
    @autoreleasepool {
        return [[NSFileManager defaultManager] fileExistsAtPath:tb_agent_path()] ? 1 : 0;
    }
}

// Text on the pasteboard. `transient` adds the nspasteboard.org marker that clipboard managers skip:
// a dictation sits there only for the paste, and the old clipboard comes back right after.
// http://nspasteboard.org
int32_t ms_clipboard_set(const uint8_t *s, size_t n, int32_t transient) {
    @autoreleasepool {
        NSString *text = [[NSString alloc] initWithBytes:s length:n encoding:NSUTF8StringEncoding];
        if (!text) return -1;
        NSPasteboard *pb = [NSPasteboard generalPasteboard];
        [pb clearContents];
        if (![pb setString:text forType:NSPasteboardTypeString]) return -1;
        if (transient) [pb setData:[NSData data] forType:@"org.nspasteboard.TransientType"];
        return 0;
    }
}

// Shows a folder in Finder. Only a directory: nothing here can start a program.
int32_t ms_open_folder(const uint8_t *s, size_t n) {
    @autoreleasepool {
        NSString *p = [[NSString alloc] initWithBytes:s length:n encoding:NSUTF8StringEncoding];
        BOOL dir = NO;
        if (!p || ![[NSFileManager defaultManager] fileExistsAtPath:p isDirectory:&dir] || !dir) return -1;
        return [[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:p isDirectory:YES]] ? 0 : -1;
    }
}

// Opens a fixed System Settings pane: 0 microphone privacy, 1 sound input.
int32_t ms_open_settings(int32_t which) {
    @autoreleasepool {
        NSString *u = which == 0 ? @"x-apple.systempreferences:com.apple.preference.security?Privacy_Microphone"
                                 : @"x-apple.systempreferences:com.apple.preference.sound?input";
        return [[NSWorkspace sharedWorkspace] openURL:[NSURL URLWithString:u]] ? 0 : -1;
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

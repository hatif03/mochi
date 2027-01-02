// macOS talk keys, hands-free, paste-last hotkeys, menu bar item, cues, clipboard paste, start at login.
#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>
#import <Carbon/Carbon.h>
#import <Security/Security.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <mach-o/dyld.h>
#include <os/lock.h>
#include <time.h>

static CFMachPortRef tb_tap;
static CFRunLoopSourceRef tb_tap_src;

// Talk keys: 0 Control+Option (default), 1 fn (set the Globe key to "Do Nothing"), 2 Right Command.
static volatile int tb_preset;
static volatile int tb_active;    // a dictation session is running
static int tb_locked;             // hands-free: keep listening after the keys are released
static int tb_combo;
static int tb_fn;
static int tb_eat_space, tb_eat_v, tb_eat_c, tb_eat_esc;
static uint64_t tb_down_at;       // ms when the talk keys last went down
static int tb_tapped;             // ... and were let go again within 300 ms

#define TB_RCMD 0x00000010ULL     // NX_DEVICERCMDKEYMASK

// Poll codes: 1 start, 2 end, 3 cancel (Esc), 4 still listening, 5 paste last, 6 hands-free on,
// 7 copy last, 8 quiet cancel (another shortcut was pressed with the talk keys), 9 open Mochi,
// 10 quit, 11 hide or show the bar (the last three from the menu bar item).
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

static uint64_t tb_now_ms(void) { return clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 1000000ULL; }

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
        uint64_t now = tb_now_ms();
        // A second press within half a second of a short tap starts hands-free, as in Wispr Flow.
        int twice = tb_tapped && now - tb_down_at < 500;
        tb_down_at = now;
        tb_tapped = 0;
        if (!tb_active) { tb_active = 1; tb_locked = twice; tb_q_push(1); if (twice) tb_q_push(6); }
        else if (tb_locked) { tb_active = 0; tb_locked = 0; tb_q_push(2); }
    } else if (!combo && tb_combo) {
        tb_combo = 0;
        tb_tapped = tb_now_ms() - tb_down_at < 300;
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
        // Esc that cancels a dictation is Mochi's: the app under it never sees that press.
        if (down && tb_active) { tb_active = 0; tb_locked = 0; tb_q_push(3); tb_eat_esc = 1; }
        if (tb_eat_esc) { eat = 1; if (!down) tb_eat_esc = 0; }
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
    tb_eat_space = tb_eat_v = tb_eat_c = tb_eat_esc = 0;
    tb_tapped = 0;
    tb_down_at = 0;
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

// A hands-free session the app started (a click on the bar): the talk keys stop it and Esc
// cancels it, as if it had been started from the keyboard.
int32_t ms_hook_lock(void) {
    tb_active = 1;
    tb_locked = 1;
    return 0;
}

// ---- menu bar item --------------------------------------------------------------------------
// Created on the main thread (the app's loop runs there). Menu picks become poll codes.

@interface TBTrayTarget : NSObject
@end

@implementation TBTrayTarget
- (void)open:(id)sender { (void)sender; [NSApp activateIgnoringOtherApps:YES]; tb_q_push(9); }
- (void)copyLast:(id)sender { (void)sender; tb_q_push(7); }
- (void)bar:(id)sender { (void)sender; tb_q_push(11); }
- (void)quit:(id)sender { (void)sender; tb_q_push(10); }
@end

static NSStatusItem *tb_item;
static TBTrayTarget *tb_target;
static NSMenuItem *tb_bar_item;

static NSMenuItem *tb_menu_add(NSMenu *m, NSString *title, SEL action) {
    NSMenuItem *it = [m addItemWithTitle:title action:action keyEquivalent:@""];
    it.target = tb_target;
    return it;
}

int32_t ms_tray_start(void) {
    @autoreleasepool {
        if (tb_item) return 0;
        tb_target = [TBTrayTarget new];
        tb_item = [[NSStatusBar systemStatusBar] statusItemWithLength:NSSquareStatusItemLength];
        if (!tb_item) return -1;
        NSImage *img = [NSImage imageWithSystemSymbolName:@"waveform" accessibilityDescription:@"Mochi"];
        if (img) { img.template = YES; tb_item.button.image = img; } else { tb_item.button.title = @"Mochi"; }
        NSMenu *m = [NSMenu new];
        tb_menu_add(m, @"Open Mochi", @selector(open:));
        tb_menu_add(m, @"Copy Last Transcript", @selector(copyLast:));
        [m addItem:[NSMenuItem separatorItem]];
        tb_bar_item = tb_menu_add(m, @"Hide the Mochi Bar for 1 Hour", @selector(bar:));
        [m addItem:[NSMenuItem separatorItem]];
        tb_menu_add(m, @"Quit Mochi", @selector(quit:));
        tb_item.menu = m;
        return 0;
    }
}

int32_t ms_tray_stop(void) {
    @autoreleasepool {
        if (tb_item) [[NSStatusBar systemStatusBar] removeStatusItem:tb_item];
        tb_item = nil;
        tb_bar_item = nil;
        return 0;
    }
}

// The same menu at the pointer: a right-click on the bar.
int32_t ms_tray_menu(void) {
    @autoreleasepool {
        if (!tb_item) return -1;
        [tb_item.menu popUpMenuPositioningItem:nil atLocation:[NSEvent mouseLocation] inView:nil];
        return 0;
    }
}

// Whether the bar is hidden right now, so the menu can offer the opposite.
int32_t ms_tray_state(int32_t bar_hidden) {
    @autoreleasepool {
        if (tb_bar_item) tb_bar_item.title = bar_hidden ? @"Show the Mochi Bar" : @"Hide the Mochi Bar for 1 Hour";
        return 0;
    }
}

// kind 0: listening started, 1: stopped. System sounds, quiet.
int32_t ms_cue(int32_t kind) {
    @autoreleasepool {
        NSSound *snd = [NSSound soundNamed:(kind == 0 ? @"Tink" : @"Pop")];
        if (!snd) return -1;
        [snd stop];
        snd.volume = 0.35f;
        return [snd play] ? 0 : -1;
    }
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

// Start at login with a per-user LaunchAgent, with --background: the bar and the menu bar item come
// up, the window does not.
int32_t ms_autostart(int32_t on, const uint8_t *path, size_t n) {
    @autoreleasepool {
        NSString *plist = tb_agent_path();
        if (!on) {
            [[NSFileManager defaultManager] removeItemAtPath:plist error:nil];
            return 0;
        }
        NSString *exe = [[NSString alloc] initWithBytes:path length:n encoding:NSUTF8StringEncoding];
        if (!exe) return -1;
        NSDictionary *d = @{ @"Label": @"dev.mochi.app", @"ProgramArguments": @[exe, @"--background"], @"RunAtLoad": @YES };
        [[NSFileManager defaultManager] createDirectoryAtPath:[plist stringByDeletingLastPathComponent] withIntermediateDirectories:YES attributes:nil error:nil];
        return [d writeToFile:plist atomically:YES] ? 0 : -1;
    }
}

// Agents from before --background open the window at log-in. Rewrite only an agent in that old
// form that starts this very program: another copy's agent is left alone.
int32_t ms_autostart_upgrade(const uint8_t *path, size_t n) {
    @autoreleasepool {
        NSDictionary *d = [NSDictionary dictionaryWithContentsOfFile:tb_agent_path()];
        NSString *exe = [[NSString alloc] initWithBytes:path length:n encoding:NSUTF8StringEncoding];
        if (!d || !exe) return 0;
        NSArray *args = d[@"ProgramArguments"];
        if (![args isKindOfClass:[NSArray class]] || args.count != 1 || ![args[0] isEqual:exe]) return 0;
        return ms_autostart(1, path, n);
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

// ---- the pasteboard around a paste ----
// What the pasteboard held before a paste, to put back after it: every item, with the data of each
// of its types (text, rich text, images, copied files). A type whose data is only promised, as a
// file promise, gives none and is left out.
static NSArray<NSPasteboardItem *> *tb_clip = nil;

// Saves the pasteboard, replacing an earlier save. Returns how many items it kept.
int32_t ms_clip_save(void) {
    @autoreleasepool {
        NSMutableArray<NSPasteboardItem *> *items = [NSMutableArray array];
        for (NSPasteboardItem *it in [NSPasteboard generalPasteboard].pasteboardItems) {
            NSPasteboardItem *copy = [[NSPasteboardItem alloc] init];
            for (NSPasteboardType t in it.types) {
                NSData *d = [it dataForType:t];
                if (d) [copy setData:d forType:t];
            }
            if (copy.types.count > 0) [items addObject:copy];
        }
        tb_clip = items;
        return (int32_t)items.count;
    }
}

// Puts the saved pasteboard back, with the transient marker when `transient` (the user copied it
// once already; a clipboard manager needs it only once), and forgets it.
int32_t ms_clip_restore(int32_t transient) {
    @autoreleasepool {
        if (!tb_clip) return -1;
        NSArray<NSPasteboardItem *> *items = tb_clip;
        tb_clip = nil;
        NSPasteboard *pb = [NSPasteboard generalPasteboard];
        [pb clearContents];
        if (items.count == 0) return 0;
        if (transient) [items[0] setData:[NSData data] forType:@"org.nspasteboard.TransientType"];
        return [pb writeObjects:items] ? 0 : -1;
    }
}

// Forgets the saved pasteboard: the user copied something new after the paste.
int32_t ms_clip_forget(void) {
    tb_clip = nil;
    return 0;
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

// The AI formatting key, in the login Keychain. `path` names the item, so a test copy of Mochi
// with its own models folder never reads or replaces the installed copy's key.
static NSDictionary *tb_key_query(const uint8_t *path, size_t pn) {
    NSString *acct = [[NSString alloc] initWithBytes:path length:pn encoding:NSUTF8StringEncoding];
    return @{ (__bridge id)kSecClass: (__bridge id)kSecClassGenericPassword,
              (__bridge id)kSecAttrService: @"Mochi AI key",
              (__bridge id)kSecAttrAccount: acct ? acct : @"" };
}

int32_t ms_secret_put(const uint8_t *path, size_t pn, const uint8_t *src, size_t n) {
    @autoreleasepool {
        NSDictionary *q = tb_key_query(path, pn);
        SecItemDelete((__bridge CFDictionaryRef)q);
        NSMutableDictionary *add = [q mutableCopy];
        add[(__bridge id)kSecValueData] = [NSData dataWithBytes:src length:n];
        add[(__bridge id)kSecAttrAccessible] = (__bridge id)kSecAttrAccessibleAfterFirstUnlockThisDeviceOnly;
        return SecItemAdd((__bridge CFDictionaryRef)add, NULL) == errSecSuccess ? 0 : -1;
    }
}

uint64_t ms_secret_get(const uint8_t *path, size_t pn, uint8_t *dst, size_t len) {
    @autoreleasepool {
        NSMutableDictionary *q = [tb_key_query(path, pn) mutableCopy];
        q[(__bridge id)kSecReturnData] = @YES;
        q[(__bridge id)kSecMatchLimit] = (__bridge id)kSecMatchLimitOne;
        CFTypeRef out = NULL;
        if (SecItemCopyMatching((__bridge CFDictionaryRef)q, &out) != errSecSuccess || !out) return UINT64_MAX;
        NSData *d = (__bridge_transfer NSData *)out;
        if (d.length > len) return UINT64_MAX;
        memcpy(dst, d.bytes, d.length);
        return d.length;
    }
}

int32_t ms_secret_del(const uint8_t *path, size_t pn) {
    @autoreleasepool {
        OSStatus st = SecItemDelete((__bridge CFDictionaryRef)tb_key_query(path, pn));
        return st == errSecSuccess || st == errSecItemNotFound ? 0 : -1;
    }
}

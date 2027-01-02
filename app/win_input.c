// Windows talk keys, hands-free, paste-last hotkeys, tray icon, cues, clipboard paste, start at sign-in.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <mmsystem.h>
#include <wtsapi32.h>
#include <wincrypt.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

static int tb_utf8_to_wide(const uint8_t *s, size_t n, wchar_t **out, size_t *out_n);

static HHOOK tb_hook;
static HANDLE tb_hook_thread;
static DWORD tb_hook_tid;

// Talk keys: 0 Ctrl+Win (default), 1 Right Ctrl, 2 Caps Lock (swallowed so it never toggles).
static volatile LONG tb_preset;
static volatile LONG tb_active;   // a dictation session is running
static int tb_locked;             // hands-free: keep listening after the keys are released
static int tb_combo;              // talk keys currently down
static int k_lctrl, k_rctrl, k_lwin, k_rwin, k_lalt, k_ralt, k_lshift, k_rshift, k_caps;
static int tb_eat_space, tb_eat_z, tb_eat_x, tb_eat_esc;
static int tb_after_stop;         // a hands-free session was just stopped with the talk keys
static ULONGLONG tb_down_at;      // when the talk keys last went down
static int tb_tapped;             // ... and were let go again within 300 ms

#define TB_WM_MASK (WM_APP + 7)
#define TB_WM_REHOOK (WM_APP + 8)

// Poll codes: 1 start, 2 end, 3 cancel (Esc), 4 still listening, 5 paste last, 6 hands-free on,
// 7 copy last, 8 quiet cancel (another shortcut was pressed with the talk keys, or the screen
// locked), 9 open Mochi (tray), 10 quit (tray), 11 hide or show the bar (tray).
static CRITICAL_SECTION tb_q_lock;
static int tb_q_ready;
static int32_t tb_q[32];
static int tb_q_head, tb_q_len;

static void tb_q_push(int32_t ev) {
    EnterCriticalSection(&tb_q_lock);
    if (tb_q_len < 32) {
        tb_q[(tb_q_head + tb_q_len) % 32] = ev;
        tb_q_len++;
    }
    LeaveCriticalSection(&tb_q_lock);
}

static int32_t tb_q_pop(void) {
    int32_t ev = 0;
    if (!tb_q_ready) return 0;
    EnterCriticalSection(&tb_q_lock);
    if (tb_q_len > 0) {
        ev = tb_q[tb_q_head];
        tb_q_head = (tb_q_head + 1) % 32;
        tb_q_len--;
    }
    LeaveCriticalSection(&tb_q_lock);
    return ev;
}

static int tb_combo_now(void) {
    switch (tb_preset) {
    case 1: return k_rctrl;
    case 2: return k_caps;
    default: return (k_lctrl || k_rctrl) && (k_lwin || k_rwin);
    }
}

static int tb_is_modifier(DWORD vk) {
    switch (vk) {
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
    case VK_LWIN: case VK_RWIN:
    case VK_MENU: case VK_LMENU: case VK_RMENU:
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
    case VK_CAPITAL:
        return 1;
    }
    return 0;
}

static LRESULT CALLBACK tb_ll_key(int code, WPARAM wp, LPARAM lp) {
    if (code != HC_ACTION) return CallNextHookEx(tb_hook, code, wp, lp);
    KBDLLHOOKSTRUCT *k = (KBDLLHOOKSTRUCT *)lp;
    if (k->flags & LLKHF_INJECTED) return CallNextHookEx(tb_hook, code, wp, lp);
    int down = (wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN);
    int up = (wp == WM_KEYUP || wp == WM_SYSKEYUP);
    if (!down && !up) return CallNextHookEx(tb_hook, code, wp, lp);
    DWORD vk = k->vkCode;
    int eat = 0;
    switch (vk) {
    case VK_CONTROL: case VK_LCONTROL: k_lctrl = down; break;
    case VK_RCONTROL: k_rctrl = down; break;
    case VK_LWIN: k_lwin = down; break;
    case VK_RWIN: k_rwin = down; break;
    case VK_MENU: case VK_LMENU: k_lalt = down; break;
    case VK_RMENU: k_ralt = down; break;
    case VK_SHIFT: case VK_LSHIFT: k_lshift = down; break;
    case VK_RSHIFT: k_rshift = down; break;
    case VK_CAPITAL: k_caps = down; if (tb_preset == 2) eat = 1; break;
    }
    int combo = tb_combo_now();
    int ctrl_win = (k_lctrl || k_rctrl) && (k_lwin || k_rwin);
    if (combo && !tb_combo) {
        tb_combo = 1;
        ULONGLONG now = GetTickCount64();
        // A second press within half a second of a short tap starts hands-free, as in Wispr Flow.
        int twice = tb_tapped && now - tb_down_at < 500;
        tb_down_at = now;
        tb_tapped = 0;
        if (!tb_active) {
            InterlockedExchange(&tb_active, 1);
            tb_locked = twice;
            tb_q_push(1);
            if (twice) tb_q_push(6);
        } else if (tb_locked) {
            InterlockedExchange(&tb_active, 0);
            tb_locked = 0;
            tb_after_stop = 1;
            tb_q_push(2);
        }
        // Tap an unassigned key while Win is down so releasing Win does not open Start.
        if (tb_preset == 0 && tb_hook_tid) PostThreadMessageA(tb_hook_tid, TB_WM_MASK, 0, 0);
    } else if (!combo && tb_combo) {
        tb_combo = 0;
        tb_after_stop = 0;
        tb_tapped = GetTickCount64() - tb_down_at < 300;
        if (tb_active && !tb_locked) {
            InterlockedExchange(&tb_active, 0);
            tb_q_push(2);
        }
    }
    if (vk == VK_SPACE) {
        if (down && tb_combo && tb_active && !tb_locked) {
            tb_locked = 1;
            tb_eat_space = 1;
            tb_q_push(6);
            eat = 1;
        } else if (down && ctrl_win && !tb_eat_space && (tb_preset != 0 || tb_after_stop)) {
            // Ctrl + Win + Space is the hands-free shortcut whatever the talk key is: it starts a
            // session that keeps listening, and stops one. With Ctrl + Win as the talk key the press
            // has already stopped it; only the Space is left to swallow.
            if (tb_after_stop) {
                tb_after_stop = 0;
            } else if (!tb_active) {
                InterlockedExchange(&tb_active, 1);
                tb_locked = 1;
                tb_q_push(1);
                tb_q_push(6);
            } else if (tb_locked) {
                InterlockedExchange(&tb_active, 0);
                tb_locked = 0;
                tb_q_push(2);
            }
            tb_eat_space = 1;
            eat = 1;
            if (tb_hook_tid) PostThreadMessageA(tb_hook_tid, TB_WM_MASK, 0, 0);
        } else if (tb_eat_space) {
            eat = 1;
            if (up) tb_eat_space = 0;
        }
    } else if (vk == VK_ESCAPE) {
        // Esc that cancels a dictation is Mochi's: the app under it never sees that press.
        if (down && tb_active) {
            InterlockedExchange(&tb_active, 0);
            tb_locked = 0;
            tb_q_push(3);
            tb_eat_esc = 1;
        }
        if (tb_eat_esc) {
            eat = 1;
            if (up) tb_eat_esc = 0;
        }
    } else if (down && tb_active && !tb_locked && tb_combo && !tb_is_modifier(vk)) {
        // Ctrl+Win+D and friends belong to Windows: drop this session quietly.
        InterlockedExchange(&tb_active, 0);
        tb_q_push(8);
    }
    int alt = k_lalt || k_ralt;
    int shift = k_lshift || k_rshift;
    if (vk == 'Z') {
        if (down && alt && shift && !tb_eat_z) { tb_eat_z = 1; tb_q_push(5); }
        if (tb_eat_z) { eat = 1; if (up) tb_eat_z = 0; }
    }
    if (vk == 'X') {
        if (down && alt && shift && !tb_eat_x) { tb_eat_x = 1; tb_q_push(7); }
        if (tb_eat_x) { eat = 1; if (up) tb_eat_x = 0; }
    }
    if (eat) return 1;
    return CallNextHookEx(tb_hook, code, wp, lp);
}

static void tb_send_vk(WORD vk, int up);

static void tb_keys_up(void) {
    k_lctrl = k_rctrl = k_lwin = k_rwin = k_lalt = k_ralt = k_lshift = k_rshift = k_caps = 0;
    tb_combo = tb_after_stop = tb_tapped = 0;
    tb_eat_space = tb_eat_z = tb_eat_x = tb_eat_esc = 0;
}

static DWORD WINAPI tb_hook_main(LPVOID unused) {
    (void)unused;
    tb_hook_tid = GetCurrentThreadId();
    tb_hook = SetWindowsHookExA(WH_KEYBOARD_LL, tb_ll_key, GetModuleHandleA(NULL), 0);
    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (msg.hwnd == NULL && msg.message == TB_WM_MASK) {
            tb_send_vk(0xE8, 0);
            tb_send_vk(0xE8, 1);
            continue;
        }
        // After sleep or the lock screen: Windows may have dropped the hook, and key-ups made on the
        // secure desktop never arrived, so a held Win would otherwise turn a later Ctrl into a dictation.
        if (msg.hwnd == NULL && msg.message == TB_WM_REHOOK) {
            if (tb_hook) UnhookWindowsHookEx(tb_hook);
            tb_keys_up();
            tb_hook = SetWindowsHookExA(WH_KEYBOARD_LL, tb_ll_key, GetModuleHandleA(NULL), 0);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    if (tb_hook) {
        UnhookWindowsHookEx(tb_hook);
        tb_hook = NULL;
    }
    return 0;
}

int32_t ms_hook_start(void) {
    if (tb_hook_thread) return 0;
    if (!tb_q_ready) { InitializeCriticalSection(&tb_q_lock); tb_q_ready = 1; }
    tb_active = 0;
    tb_locked = tb_combo = 0;
    tb_q_head = tb_q_len = 0;
    tb_keys_up();
    tb_down_at = 0;
    tb_hook_thread = CreateThread(NULL, 0, tb_hook_main, NULL, 0, NULL);
    return tb_hook_thread ? 0 : -1;
}

int32_t ms_hook_stop(void) {
    if (tb_hook_tid) PostThreadMessageA(tb_hook_tid, WM_QUIT, 0, 0);
    if (tb_hook_thread) {
        WaitForSingleObject(tb_hook_thread, 2000);
        CloseHandle(tb_hook_thread);
        tb_hook_thread = NULL;
        tb_hook_tid = 0;
    }
    return 0;
}

int32_t ms_hook_config(int32_t preset) {
    if (preset < 0 || preset > 2) preset = 0;
    InterlockedExchange(&tb_preset, preset);
    return 0;
}

// End the running session from the app (hands-free time limit, stop button).
int32_t ms_hook_reset(void) {
    InterlockedExchange(&tb_active, 0);
    tb_locked = 0;
    return 0;
}

// A hands-free session the app started (a click on the bar): the talk keys or the hands-free
// shortcut stop it and Esc cancels it, as if it had been started from the keyboard.
int32_t ms_hook_lock(void) {
    InterlockedExchange(&tb_active, 1);
    tb_locked = 1;
    return 0;
}

// ---- tray icon ------------------------------------------------------------------------------
// A hidden window on its own thread owns the notification-area icon, and also hears about
// sleep, wake and the lock screen. Clicks become poll codes for the app.

#define TB_WM_TRAY (WM_APP + 20)
static HANDLE tb_tray_thread;
static HWND tb_tray_hwnd;
static UINT tb_wm_taskbar;
static volatile LONG tb_bar_hidden;

static HICON tb_tray_icon(void) {
    // Icon group 1 is the one the packager embeds; a dev build has none.
    HICON i = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON,
                                GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    return i ? i : LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION);
}

static void tb_tray_add(HWND h) {
    NOTIFYICONDATAW nd;
    memset(&nd, 0, sizeof(nd));
    nd.cbSize = sizeof(nd);
    nd.hWnd = h;
    nd.uID = 1;
    nd.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nd.uCallbackMessage = TB_WM_TRAY;
    nd.hIcon = tb_tray_icon();
    lstrcpynW(nd.szTip, L"Mochi", 64);
    Shell_NotifyIconW(NIM_ADD, &nd);
}

static void tb_tray_remove(HWND h) {
    NOTIFYICONDATAW nd;
    memset(&nd, 0, sizeof(nd));
    nd.cbSize = sizeof(nd);
    nd.hWnd = h;
    nd.uID = 1;
    Shell_NotifyIconW(NIM_DELETE, &nd);
}

// Brings Mochi's window forward when it is already showing behind other windows; a hidden one
// is shown by the app, which then comes to the front by itself.
static BOOL CALLBACK tb_raise_one(HWND h, LPARAM lp) {
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || h == (HWND)lp || !IsWindowVisible(h)) return TRUE;
    if (GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) return TRUE;  // the bar
    if (IsIconic(h)) ShowWindow(h, SW_RESTORE);
    SetForegroundWindow(h);
    return FALSE;
}

static void tb_open(HWND h) {
    tb_q_push(9);
    EnumWindows(tb_raise_one, (LPARAM)h);
}

static void tb_tray_menu(HWND h) {
    POINT p;
    GetCursorPos(&p);
    HMENU m = CreatePopupMenu();
    if (!m) return;
    AppendMenuW(m, MF_STRING, 1, L"Open Mochi");
    AppendMenuW(m, MF_STRING, 2, L"Copy last transcript\tAlt+Shift+X");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, 3, tb_bar_hidden ? L"Show the Mochi bar" : L"Hide the Mochi bar for 1 hour");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, 4, L"Quit Mochi");
    SetMenuDefaultItem(m, 1, FALSE);
    // The documented dance for tray menus: own the foreground so the menu closes on an outside click.
    SetForegroundWindow(h);
    int cmd = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, p.x, p.y, 0, h, NULL);
    PostMessageW(h, WM_NULL, 0, 0);
    DestroyMenu(m);
    if (cmd == 1) tb_open(h);
    else if (cmd == 2) tb_q_push(7);
    else if (cmd == 3) tb_q_push(11);
    else if (cmd == 4) tb_q_push(10);
}

static void tb_rehook(void) {
    if (tb_hook_tid) PostThreadMessageA(tb_hook_tid, TB_WM_REHOOK, 0, 0);
}

static LRESULT CALLBACK tb_tray_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == TB_WM_TRAY) {
        if (lp == WM_LBUTTONUP) tb_open(h);
        else if (lp == WM_RBUTTONUP) tb_tray_menu(h);
        return 0;
    }
    if (tb_wm_taskbar && msg == tb_wm_taskbar) { tb_tray_add(h); return 0; }  // Explorer restarted
    if (msg == WM_WTSSESSION_CHANGE) {
        if (wp == WTS_SESSION_LOCK && tb_active) {
            // Nothing is recorded behind the lock screen.
            InterlockedExchange(&tb_active, 0);
            tb_locked = 0;
            tb_q_push(8);
        }
        if (wp == WTS_SESSION_UNLOCK || wp == WTS_SESSION_LOGON) tb_rehook();
        return 0;
    }
    if (msg == WM_POWERBROADCAST) {
        if (wp == PBT_APMRESUMEAUTOMATIC || wp == PBT_APMRESUMESUSPEND) tb_rehook();
        return TRUE;
    }
    if (msg == WM_DESTROY) {
        tb_tray_remove(h);
        WTSUnRegisterSessionNotification(h);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static DWORD WINAPI tb_tray_main(LPVOID unused) {
    (void)unused;
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = tb_tray_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"MochiTray";
    RegisterClassExW(&wc);
    tb_wm_taskbar = RegisterWindowMessageW(L"TaskbarCreated");
    HWND h = CreateWindowExW(WS_EX_TOOLWINDOW, L"MochiTray", L"Mochi", WS_POPUP, 0, 0, 0, 0, NULL, NULL, wc.hInstance, NULL);
    if (!h) return 1;
    tb_tray_hwnd = h;
    tb_tray_add(h);
    WTSRegisterSessionNotification(h, NOTIFY_FOR_THIS_SESSION);
    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    tb_tray_hwnd = NULL;
    return 0;
}

int32_t ms_tray_start(void) {
    if (tb_tray_thread) return 0;
    if (!tb_q_ready) { InitializeCriticalSection(&tb_q_lock); tb_q_ready = 1; }
    tb_tray_thread = CreateThread(NULL, 0, tb_tray_main, NULL, 0, NULL);
    return tb_tray_thread ? 0 : -1;
}

int32_t ms_tray_stop(void) {
    if (tb_tray_hwnd) PostMessageW(tb_tray_hwnd, WM_CLOSE, 0, 0);
    if (tb_tray_thread) {
        WaitForSingleObject(tb_tray_thread, 2000);
        CloseHandle(tb_tray_thread);
        tb_tray_thread = NULL;
    }
    return 0;
}

// The tray menu at the pointer: a right-click on the bar.
int32_t ms_tray_menu(void) {
    if (!tb_tray_hwnd) return -1;
    PostMessageW(tb_tray_hwnd, TB_WM_TRAY, 0, WM_RBUTTONUP);
    return 0;
}

// Whether the bar is hidden right now, so the tray menu can offer the opposite.
int32_t ms_tray_state(int32_t bar_hidden) {
    InterlockedExchange(&tb_bar_hidden, bar_hidden ? 1 : 0);
    return 0;
}

// ---- cues -----------------------------------------------------------------------------------
// Two soft 70 ms tones, made in memory once: rising when the microphone is live, falling when
// Mochi stops listening. No sound files ship with the app.

static BYTE *tb_cue_wav[2];

static BYTE *tb_make_cue(int rising) {
    const int rate = 22050, n = rate * 7 / 100;
    BYTE *b = (BYTE *)malloc(44 + (size_t)n * 2);
    if (!b) return NULL;
    DWORD data = (DWORD)n * 2, riff = 36 + data, fmt = 16, rate_u = (DWORD)rate, bps = (DWORD)rate * 2;
    WORD pcm = 1, ch = 1, align = 2, bits = 16;
    memcpy(b, "RIFF", 4); memcpy(b + 4, &riff, 4); memcpy(b + 8, "WAVEfmt ", 8);
    memcpy(b + 16, &fmt, 4); memcpy(b + 20, &pcm, 2); memcpy(b + 22, &ch, 2); memcpy(b + 24, &rate_u, 4);
    memcpy(b + 28, &bps, 4); memcpy(b + 32, &align, 2); memcpy(b + 34, &bits, 2);
    memcpy(b + 36, "data", 4); memcpy(b + 40, &data, 4);
    double phase = 0.0;
    for (int i = 0; i < n; i++) {
        double t = (double)i / n;
        double f = rising ? 660.0 + 330.0 * t : 990.0 - 330.0 * t;
        phase += 2.0 * 3.14159265358979 * f / rate;
        double fade = t < 0.15 ? t / 0.15 : (t > 0.6 ? (1.0 - t) / 0.4 : 1.0);
        short v = (short)(sin(phase) * fade * 0.16 * 32767.0);
        memcpy(b + 44 + 2 * i, &v, 2);
    }
    return b;
}

// kind 0: listening started, 1: stopped.
int32_t ms_cue(int32_t kind) {
    if (kind < 0 || kind > 1) return -1;
    if (!tb_cue_wav[kind]) tb_cue_wav[kind] = tb_make_cue(kind == 0);
    if (!tb_cue_wav[kind]) return -1;
    return PlaySoundW((LPCWSTR)tb_cue_wav[kind], NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT) ? 0 : -1;
}

int32_t ms_hook_poll(void) {
    int32_t ev = tb_q_pop();
    if (ev) return ev;
    return tb_active ? 4 : 0;
}

uint64_t ms_exe_path(uint8_t *dst, size_t len) {
    wchar_t w[2048];
    DWORD n = GetModuleFileNameW(NULL, w, 2048);
    if (n == 0 || n >= 2048) return 0;
    int u = WideCharToMultiByte(CP_UTF8, 0, w, (int)n, (char *)dst, (int)len, NULL, NULL);
    return u > 0 ? (uint64_t)u : 0;
}

// Start at sign-in: HKCU\Software\Microsoft\Windows\CurrentVersion\Run\Mochi, started with
// --background so it comes up as the bar and the tray icon, without the window.
int32_t ms_autostart(int32_t on, const uint8_t *path, size_t n) {
    const wchar_t *key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    if (!on) {
        LSTATUS r = RegDeleteKeyValueW(HKEY_CURRENT_USER, key, L"Mochi");
        return (r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND) ? 0 : -1;
    }
    wchar_t *w = NULL;
    size_t wn = 0;
    if (tb_utf8_to_wide(path, n, &w, &wn) != 0) return -1;
    const wchar_t *flag = L" --background";
    size_t fn = wcslen(flag);
    wchar_t *q = (wchar_t *)malloc((wn + fn + 3) * sizeof(wchar_t));
    if (!q) { free(w); return -1; }
    q[0] = L'"';
    memcpy(q + 1, w, wn * sizeof(wchar_t));
    q[wn + 1] = L'"';
    memcpy(q + wn + 2, flag, fn * sizeof(wchar_t));
    q[wn + 2 + fn] = 0;
    LSTATUS r = RegSetKeyValueW(HKEY_CURRENT_USER, key, L"Mochi", REG_SZ, q, (DWORD)((wn + fn + 3) * sizeof(wchar_t)));
    free(q);
    free(w);
    return r == ERROR_SUCCESS ? 0 : -1;
}

// Entries from before --background start the window at sign-in. Rewrite only an entry in that
// old form that starts this very program: another copy's entry is left alone.
int32_t ms_autostart_upgrade(const uint8_t *path, size_t n) {
    wchar_t buf[2048];
    DWORD sz = sizeof(buf);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"Mochi", RRF_RT_REG_SZ, NULL, buf, &sz) != ERROR_SUCCESS) return 0;
    wchar_t *w = NULL;
    size_t wn = 0;
    if (tb_utf8_to_wide(path, n, &w, &wn) != 0) return -1;
    int old = wcslen(buf) == wn + 2 && buf[0] == L'"' && buf[wn + 1] == L'"' &&
              CompareStringOrdinal(buf + 1, (int)wn, w, (int)wn, TRUE) == CSTR_EQUAL;
    free(w);
    return old ? ms_autostart(1, path, n) : 0;
}

int32_t ms_autostart_on(void) {
    wchar_t buf[2048];
    DWORD sz = sizeof(buf);
    LSTATUS r = RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"Mochi", RRF_RT_REG_SZ, NULL, buf, &sz);
    return r == ERROR_SUCCESS ? 1 : 0;
}

static int tb_utf8_to_wide(const uint8_t *s, size_t n, wchar_t **out, size_t *out_n) {
    int wlen = MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, NULL, 0);
    if (wlen <= 0) return -1;
    wchar_t *w = (wchar_t *)malloc(((size_t)wlen + 1) * sizeof(wchar_t));
    if (!w) return -1;
    MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, w, wlen);
    w[wlen] = 0;
    *out = w;
    *out_n = (size_t)wlen;
    return 0;
}

// One DWORD in a registered clipboard format, for the history and cloud markers below.
static void tb_clip_dword(const wchar_t *name, DWORD v) {
    UINT f = RegisterClipboardFormatW(name);
    if (!f) return;
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, sizeof(DWORD));
    if (!h) return;
    *(DWORD *)GlobalLock(h) = v;
    GlobalUnlock(h);
    if (!SetClipboardData(f, h)) GlobalFree(h);
}

// Text on the clipboard. `transient` marks it so Windows keeps it out of clipboard history (Win+V),
// the cloud clipboard and clipboard monitors: a dictation sits there only for the paste, and the
// old clipboard comes back right after.
// https://learn.microsoft.com/windows/win32/dataxchg/clipboard-formats#cloud-clipboard-and-clipboard-history-formats
int32_t ms_clipboard_set(const uint8_t *s, size_t n, int32_t transient) {
    wchar_t *w = NULL;
    size_t wn = 0;
    if (tb_utf8_to_wide(s, n, &w, &wn) != 0) return -1;
    if (!OpenClipboard(NULL)) { free(w); return -1; }
    EmptyClipboard();
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (wn + 1) * sizeof(wchar_t));
    if (!h) { CloseClipboard(); free(w); return -1; }
    memcpy(GlobalLock(h), w, (wn + 1) * sizeof(wchar_t));
    GlobalUnlock(h);
    free(w);
    if (!SetClipboardData(CF_UNICODETEXT, h)) { GlobalFree(h); CloseClipboard(); return -1; }
    if (transient) {
        tb_clip_dword(L"ExcludeClipboardContentFromMonitorProcessing", 0);
        tb_clip_dword(L"CanIncludeInClipboardHistory", 0);
        tb_clip_dword(L"CanUploadToCloudClipboard", 0);
    }
    CloseClipboard();
    return 0;
}

// Shows a folder in Explorer. Only a directory: nothing here can start a program.
int32_t ms_open_folder(const uint8_t *s, size_t n) {
    wchar_t *w = NULL;
    size_t wn = 0;
    if (tb_utf8_to_wide(s, n, &w, &wn) != 0) return -1;
    DWORD a = GetFileAttributesW(w);
    int ok = a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
    if (ok) ok = (INT_PTR)ShellExecuteW(NULL, L"open", w, NULL, NULL, SW_SHOWNORMAL) > 32;
    free(w);
    return ok ? 0 : -1;
}

// Opens a fixed Settings page: 0 microphone privacy, 1 sound input.
int32_t ms_open_settings(int32_t which) {
    const wchar_t *uri = which == 0 ? L"ms-settings:privacy-microphone" : L"ms-settings:sound";
    return (INT_PTR)ShellExecuteW(NULL, L"open", uri, NULL, NULL, SW_SHOWNORMAL) > 32 ? 0 : -1;
}

uint64_t ms_clipboard_get(uint8_t *dst, size_t len) {
    if (!OpenClipboard(NULL)) return 0;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    if (!h) { CloseClipboard(); return 0; }
    wchar_t *w = (wchar_t *)GlobalLock(h);
    if (!w) { CloseClipboard(); return 0; }
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    uint64_t wrote = 0;
    if (n > 1) {
        int need = n - 1;
        int copy = need < (int)len ? need : (int)len;
        WideCharToMultiByte(CP_UTF8, 0, w, -1, (char *)dst, copy, NULL, NULL);
        wrote = (uint64_t)copy;
    }
    GlobalUnlock(h);
    CloseClipboard();
    return wrote;
}

// ---- the clipboard around a paste ----
// What the clipboard held before a paste, to put back after it: every format that is a block of
// memory (text, rich text, HTML, images as DIBs, copied files, an app's own formats) and enhanced
// metafiles. Skipped: bitmaps, palettes, old metafiles and the 8-bit text formats, which Windows
// makes again from the Unicode text, DIB or metafile kept here; private and GDI-object formats,
// which are not memory the clipboard can hand over; and OLE's own two, which point at the old
// owner.
typedef struct { UINT fmt; HANDLE h; } tb_clip_item;
static tb_clip_item *tb_clip = NULL;
static int tb_clip_n = -1;  // -1: nothing saved

static void tb_clip_drop(void) {
    for (int i = 0; i < tb_clip_n; i++) {
        if (!tb_clip[i].h) continue;
        if (tb_clip[i].fmt == CF_ENHMETAFILE) DeleteEnhMetaFile((HENHMETAFILE)tb_clip[i].h);
        else GlobalFree(tb_clip[i].h);
    }
    free(tb_clip);
    tb_clip = NULL;
    tb_clip_n = -1;
}

static int tb_clip_skip(UINT f) {
    switch (f) {
    case CF_BITMAP: case CF_PALETTE: case CF_METAFILEPICT: case CF_OWNERDISPLAY: case CF_DSPBITMAP:
    case CF_DSPMETAFILEPICT: case CF_DSPENHMETAFILE: case CF_TEXT: case CF_OEMTEXT:
        return 1;
    }
    if ((f >= CF_PRIVATEFIRST && f <= CF_PRIVATELAST) || (f >= CF_GDIOBJFIRST && f <= CF_GDIOBJLAST)) return 1;
    wchar_t name[32];
    if (f >= 0xC000 && GetClipboardFormatNameW(f, name, 32) > 0)
        return wcscmp(name, L"DataObject") == 0 || wcscmp(name, L"Ole Private Data") == 0;
    return 0;
}

static HANDLE tb_clip_copy(UINT f, HANDLE h) {
    if (f == CF_ENHMETAFILE) return CopyEnhMetaFileW((HENHMETAFILE)h, NULL);
    SIZE_T n = GlobalSize(h);
    void *src = n ? GlobalLock(h) : NULL;
    if (!src) return NULL;
    HGLOBAL copy = GlobalAlloc(GMEM_MOVEABLE, n);
    void *dst = copy ? GlobalLock(copy) : NULL;
    if (dst) { memcpy(dst, src, n); GlobalUnlock(copy); }
    else if (copy) { GlobalFree(copy); copy = NULL; }
    GlobalUnlock(h);
    return copy;
}

// Saves the clipboard, replacing an earlier save. Returns how many formats it kept, or -1 when the
// clipboard could not be opened.
int32_t ms_clip_save(void) {
    tb_clip_drop();
    if (!OpenClipboard(NULL)) return -1;
    int cap = 0;
    for (UINT f = EnumClipboardFormats(0); f; f = EnumClipboardFormats(f)) cap++;
    tb_clip = (tb_clip_item *)calloc(cap ? (size_t)cap : 1, sizeof *tb_clip);
    if (!tb_clip) { CloseClipboard(); return -1; }
    tb_clip_n = 0;
    for (UINT f = EnumClipboardFormats(0); f && tb_clip_n < cap; f = EnumClipboardFormats(f)) {
        if (tb_clip_skip(f)) continue;
        HANDLE h = GetClipboardData(f);
        HANDLE copy = h ? tb_clip_copy(f, h) : NULL;
        if (copy) { tb_clip[tb_clip_n].fmt = f; tb_clip[tb_clip_n].h = copy; tb_clip_n++; }
    }
    CloseClipboard();
    return tb_clip_n;
}

// Puts the saved clipboard back, with the markers of ms_clipboard_set when `transient` (the user
// copied it once already; history needs it only once), and forgets it.
int32_t ms_clip_restore(int32_t transient) {
    if (tb_clip_n < 0) return -1;
    if (!OpenClipboard(NULL)) { tb_clip_drop(); return -1; }
    EmptyClipboard();
    for (int i = 0; i < tb_clip_n; i++) {
        if (SetClipboardData(tb_clip[i].fmt, tb_clip[i].h)) tb_clip[i].h = NULL;  // the clipboard owns it now
    }
    if (transient) {
        tb_clip_dword(L"ExcludeClipboardContentFromMonitorProcessing", 0);
        tb_clip_dword(L"CanIncludeInClipboardHistory", 0);
        tb_clip_dword(L"CanUploadToCloudClipboard", 0);
    }
    CloseClipboard();
    tb_clip_drop();
    return 0;
}

// Forgets the saved clipboard: the user copied something new after the paste.
int32_t ms_clip_forget(void) {
    tb_clip_drop();
    return 0;
}

static void tb_send_vk(WORD vk, int up) {
    INPUT in;
    memset(&in, 0, sizeof(in));
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
    SendInput(1, &in, sizeof(INPUT));
}

static int tb_mod_held(void) {
    return (GetAsyncKeyState(VK_CONTROL) & 0x8000) || (GetAsyncKeyState(VK_SHIFT) & 0x8000) ||
           (GetAsyncKeyState(VK_MENU) & 0x8000) || (GetAsyncKeyState(VK_LWIN) & 0x8000) ||
           (GetAsyncKeyState(VK_RWIN) & 0x8000);
}

static void tb_wait_mods(void) {
    for (int i = 0; i < 100; i++) {
        if (!tb_mod_held()) return;
        Sleep(20);
    }
}

uint64_t ms_foreground_app(uint8_t *dst, size_t len) {
    HWND w = GetForegroundWindow();
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return 0;
    wchar_t path[MAX_PATH];
    DWORD n = MAX_PATH;
    uint64_t wrote = 0;
    if (QueryFullProcessImageNameW(h, 0, path, &n)) {
        wchar_t *base = path;
        for (DWORD i = 0; i < n; i++) {
            if (path[i] == L'\\' || path[i] == L'/') base = path + i + 1;
        }
        int u = WideCharToMultiByte(CP_UTF8, 0, base, -1, NULL, 0, NULL, NULL);
        if (u > 1) {
            int copy = (u - 1) < (int)len ? (u - 1) : (int)len;
            WideCharToMultiByte(CP_UTF8, 0, base, -1, (char *)dst, copy, NULL, NULL);
            wrote = (uint64_t)copy;
            for (uint64_t i = 0; i < wrote; i++) {
                if (dst[i] >= 'A' && dst[i] <= 'Z') dst[i] = (uint8_t)(dst[i] - 'A' + 'a');
            }
            if (wrote > 4 && dst[wrote - 4] == '.' && dst[wrote - 3] == 'e' && dst[wrote - 2] == 'x' && dst[wrote - 1] == 'e') {
                wrote -= 4;
            }
        }
    }
    CloseHandle(h);
    return wrote;
}

int32_t ms_paste(void) {
    tb_wait_mods();
    uint8_t app[64];
    uint64_t n = ms_foreground_app(app, sizeof(app));
    int shift_insert = 0;
    if (n == 4 && memcmp(app, "code", 4) == 0) shift_insert = 1;
    if (n == 6 && memcmp(app, "cursor", 6) == 0) shift_insert = 1;
    if (n == 8 && memcmp(app, "windsurf", 8) == 0) shift_insert = 1;
    if (shift_insert) {
        tb_send_vk(VK_SHIFT, 0);
        tb_send_vk(VK_INSERT, 0);
        Sleep(50);
        tb_send_vk(VK_INSERT, 1);
        tb_send_vk(VK_SHIFT, 1);
    } else {
        tb_send_vk(VK_CONTROL, 0);
        tb_send_vk('V', 0);
        Sleep(50);
        tb_send_vk('V', 1);
        tb_send_vk(VK_CONTROL, 1);
    }
    Sleep(50);
    return 0;
}

// The AI formatting key, sealed with DPAPI for this Windows account and kept in the file at
// `path` (written to `path.tmp`, then swapped in). A copied file opens on no other account or PC.
static const char tb_key_salt[] = "Mochi AI key";

int32_t ms_secret_put(const uint8_t *path, size_t pn, const uint8_t *src, size_t n) {
    wchar_t *w = NULL, *tmp = NULL;
    size_t wn = 0;
    if (tb_utf8_to_wide(path, pn, &w, &wn) != 0) return -1;
    DATA_BLOB in = { (DWORD)n, (BYTE *)src }, salt = { sizeof(tb_key_salt) - 1, (BYTE *)tb_key_salt }, out = { 0, NULL };
    int ok = CryptProtectData(&in, L"Mochi AI key", &salt, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &out);
    if (ok) {
        tmp = (wchar_t *)malloc((wn + 5) * sizeof(wchar_t));
        ok = tmp != NULL;
    }
    if (ok) {
        memcpy(tmp, w, wn * sizeof(wchar_t));
        memcpy(tmp + wn, L".tmp", 5 * sizeof(wchar_t));
        HANDLE h = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        DWORD put = 0;
        ok = h != INVALID_HANDLE_VALUE && WriteFile(h, out.pbData, out.cbData, &put, NULL) && put == out.cbData;
        if (h != INVALID_HANDLE_VALUE) ok = CloseHandle(h) && ok;
        ok = ok && MoveFileExW(tmp, w, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        if (!ok) DeleteFileW(tmp);
    }
    if (out.pbData) LocalFree(out.pbData);
    free(tmp);
    free(w);
    return ok ? 0 : -1;
}

// The key in `path`, unsealed into `dst`; UINT64_MAX when there is none or it will not open here.
uint64_t ms_secret_get(const uint8_t *path, size_t pn, uint8_t *dst, size_t len) {
    wchar_t *w = NULL;
    size_t wn = 0;
    if (tb_utf8_to_wide(path, pn, &w, &wn) != 0) return UINT64_MAX;
    HANDLE h = CreateFileW(w, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    free(w);
    if (h == INVALID_HANDLE_VALUE) return UINT64_MAX;
    BYTE sealed[8192];
    DWORD got = 0;
    int ok = ReadFile(h, sealed, sizeof(sealed), &got, NULL) && got > 0 && got < sizeof(sealed);
    CloseHandle(h);
    if (!ok) return UINT64_MAX;
    DATA_BLOB in = { got, sealed }, salt = { sizeof(tb_key_salt) - 1, (BYTE *)tb_key_salt }, out = { 0, NULL };
    if (!CryptUnprotectData(&in, NULL, &salt, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &out)) return UINT64_MAX;
    uint64_t n = out.cbData <= len ? out.cbData : UINT64_MAX;
    if (n != UINT64_MAX) memcpy(dst, out.pbData, out.cbData);
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
    return n;
}

int32_t ms_secret_del(const uint8_t *path, size_t pn) {
    wchar_t *w = NULL;
    size_t wn = 0;
    if (tb_utf8_to_wide(path, pn, &w, &wn) != 0) return -1;
    int ok = DeleteFileW(w) || GetLastError() == ERROR_FILE_NOT_FOUND;
    free(w);
    return ok ? 0 : -1;
}

// Windows talk keys, hands-free, paste-last hotkeys, clipboard paste, start at sign-in.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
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
static int tb_eat_space, tb_eat_z, tb_eat_x;

#define TB_WM_MASK (WM_APP + 7)

// Poll codes: 1 start, 2 end, 3 cancel (Esc), 4 still listening, 5 paste last, 6 hands-free on,
// 7 copy last, 8 quiet cancel (another shortcut was pressed with the talk keys).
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
    if (combo && !tb_combo) {
        tb_combo = 1;
        if (!tb_active) {
            InterlockedExchange(&tb_active, 1);
            tb_locked = 0;
            tb_q_push(1);
        } else if (tb_locked) {
            InterlockedExchange(&tb_active, 0);
            tb_locked = 0;
            tb_q_push(2);
        }
        // Tap an unassigned key while Win is down so releasing Win does not open Start.
        if (tb_preset == 0 && tb_hook_tid) PostThreadMessageA(tb_hook_tid, TB_WM_MASK, 0, 0);
    } else if (!combo && tb_combo) {
        tb_combo = 0;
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
        } else if (tb_eat_space) {
            eat = 1;
            if (up) tb_eat_space = 0;
        }
    } else if (vk == VK_ESCAPE) {
        if (down && tb_active) {
            InterlockedExchange(&tb_active, 0);
            tb_locked = 0;
            tb_q_push(3);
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
    k_lctrl = k_rctrl = k_lwin = k_rwin = k_lalt = k_ralt = k_lshift = k_rshift = k_caps = 0;
    tb_eat_space = tb_eat_z = tb_eat_x = 0;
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

// Start at sign-in: HKCU\Software\Microsoft\Windows\CurrentVersion\Run\Mochi.
int32_t ms_autostart(int32_t on, const uint8_t *path, size_t n) {
    const wchar_t *key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    if (!on) {
        LSTATUS r = RegDeleteKeyValueW(HKEY_CURRENT_USER, key, L"Mochi");
        return (r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND) ? 0 : -1;
    }
    wchar_t *w = NULL;
    size_t wn = 0;
    if (tb_utf8_to_wide(path, n, &w, &wn) != 0) return -1;
    wchar_t *q = (wchar_t *)malloc((wn + 3) * sizeof(wchar_t));
    if (!q) { free(w); return -1; }
    q[0] = L'"';
    memcpy(q + 1, w, wn * sizeof(wchar_t));
    q[wn + 1] = L'"';
    q[wn + 2] = 0;
    LSTATUS r = RegSetKeyValueW(HKEY_CURRENT_USER, key, L"Mochi", REG_SZ, q, (DWORD)((wn + 3) * sizeof(wchar_t)));
    free(q);
    free(w);
    return r == ERROR_SUCCESS ? 0 : -1;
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

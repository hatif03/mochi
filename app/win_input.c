// Windows hold-to-talk hook and clipboard paste for Mochi.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

static HHOOK tb_hook;
static HANDLE tb_hook_thread;
static DWORD tb_hook_tid;
static volatile LONG tb_ctrl;
static volatile LONG tb_win;
static volatile LONG tb_hold;
static volatile LONG tb_escape;
static volatile LONG tb_hold_edge; // 1 start, 2 end

static LRESULT CALLBACK tb_ll_key(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
        KBDLLHOOKSTRUCT *k = (KBDLLHOOKSTRUCT *)lp;
        int down = (wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN);
        int up = (wp == WM_KEYUP || wp == WM_SYSKEYUP);
        if (k->vkCode == VK_CONTROL || k->vkCode == VK_LCONTROL || k->vkCode == VK_RCONTROL) {
            if (down) InterlockedExchange(&tb_ctrl, 1);
            if (up) InterlockedExchange(&tb_ctrl, 0);
        }
        if (k->vkCode == VK_LWIN || k->vkCode == VK_RWIN) {
            if (down) InterlockedExchange(&tb_win, 1);
            if (up) InterlockedExchange(&tb_win, 0);
        }
        if (k->vkCode == VK_ESCAPE && down) InterlockedExchange(&tb_escape, 1);
        int both = tb_ctrl && tb_win;
        if (both && !tb_hold) {
            InterlockedExchange(&tb_hold, 1);
            InterlockedExchange(&tb_hold_edge, 1);
        } else if (!both && tb_hold) {
            InterlockedExchange(&tb_hold, 0);
            InterlockedExchange(&tb_hold_edge, 2);
        }
    }
    return CallNextHookEx(tb_hook, code, wp, lp);
}

static DWORD WINAPI tb_hook_main(LPVOID unused) {
    (void)unused;
    tb_hook_tid = GetCurrentThreadId();
    tb_hook = SetWindowsHookExA(WH_KEYBOARD_LL, tb_ll_key, GetModuleHandleA(NULL), 0);
    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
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
    tb_ctrl = tb_win = tb_hold = tb_escape = tb_hold_edge = 0;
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

// 0 none, 1 hold started, 2 hold ended, 3 escape, 4 still holding
int32_t ms_hook_poll(void) {
    if (InterlockedExchange(&tb_escape, 0)) return 3;
    LONG edge = InterlockedExchange(&tb_hold_edge, 0);
    if (edge == 1) return 1;
    if (edge == 2) return 2;
    if (tb_hold) return 4;
    return 0;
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

int32_t ms_clipboard_set(const uint8_t *s, size_t n) {
    wchar_t *w = NULL;
    size_t wn = 0;
    if (tb_utf8_to_wide(s, n, &w, &wn) != 0) return -1;
    if (!OpenClipboard(NULL)) { free(w); return -1; }
    EmptyClipboard();
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (wn + 1) * sizeof(wchar_t));
    if (!h) { CloseClipboard(); free(w); return -1; }
    memcpy(GlobalLock(h), w, (wn + 1) * sizeof(wchar_t));
    GlobalUnlock(h);
    SetClipboardData(CF_UNICODETEXT, h);
    CloseClipboard();
    free(w);
    return 0;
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

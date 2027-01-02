// Checks that the clipboard comes back whole after a paste (app/win_input.c: ms_clip_save,
// ms_clipboard_set, ms_clip_restore, ms_clip_forget): text, HTML, an image, copied files, an app's
// own binary format and a vector image. It runs on a window station of its own, which has its own
// clipboard, so the user's clipboard is never read or written; it stops before writing anything if
// it cannot show that.
// usage (from the repo root):
//   clang -O1 -I app scripts/clip_check_win.c app/win_input.c -o clip_check.exe -lole32 -lwinmm
//     -luser32 -ladvapi32 -lshell32 -lwtsapi32 -lcrypt32 -lgdi32
//   clip_check.exe
#include <windows.h>
#include <shlobj.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int32_t ms_clip_save(void);
int32_t ms_clip_restore(int32_t transient);
int32_t ms_clip_forget(void);
int32_t ms_clipboard_set(const uint8_t *s, size_t n, int32_t transient);

static int fails = 0;
static void check(int ok, const char *what) {
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) fails++;
}

static void put(UINT f, const void *p, SIZE_T n) {
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, n);
    memcpy(GlobalLock(h), p, n);
    GlobalUnlock(h);
    if (!SetClipboardData(f, h)) { GlobalFree(h); check(0, "test data goes on the clipboard"); }
}

// Whether format `f` holds `p[0..n)`. A block may come back larger: GlobalAlloc rounds up.
static int holds(UINT f, const void *p, SIZE_T n) {
    HANDLE h = GetClipboardData(f);
    if (!h) return 0;
    SIZE_T m = GlobalSize(h);
    void *q = GlobalLock(h);
    int ok = q && m >= n && memcmp(q, p, n) == 0;
    if (q) GlobalUnlock(h);
    return ok;
}

static DWORD dword_of(UINT f) {
    HANDLE h = GetClipboardData(f);
    DWORD *p = h ? (DWORD *)GlobalLock(h) : NULL;
    DWORD v = p ? *p : 0xFFFFFFFF;
    if (p) GlobalUnlock(h);
    return v;
}

static double ms_since(LARGE_INTEGER t0) {
    LARGE_INTEGER t1, hz;
    QueryPerformanceCounter(&t1);
    QueryPerformanceFrequency(&hz);
    return (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)hz.QuadPart;
}

int main(void) {
    DWORD user_seq = GetClipboardSequenceNumber();
    HWINSTA home = GetProcessWindowStation();
    HWINSTA ws = CreateWindowStationW(NULL, 0, WINSTA_ALL_ACCESS, NULL);
    if (!ws || !SetProcessWindowStation(ws)) { printf("cannot make a window station (%lu): stopping\n", GetLastError()); return 2; }
    HDESK desk = CreateDesktopW(L"clipcheck", NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!desk || !SetThreadDesktop(desk)) { printf("cannot make a desktop (%lu): stopping\n", GetLastError()); return 2; }
    if (user_seq != 0 && GetClipboardSequenceNumber() == user_seq) { printf("the clipboard here may be the user's: stopping before writing\n"); return 2; }

    UINT html = RegisterClipboardFormatW(L"HTML Format");
    UINT own = RegisterClipboardFormatW(L"Mochi Check Binary");
    UINT history = RegisterClipboardFormatW(L"CanIncludeInClipboardHistory");
    const wchar_t text[] = L"what the user copied, with ünïcödé";
    const char page[] = "Version:0.9\r\n<b>bold</b> and <i>italic</i>";
    const uint8_t bin[] = { 0, 1, 2, 0, 255, 254, 0, 7 };
    struct { BITMAPINFOHEADER h; DWORD px[4]; } dib = { { sizeof(BITMAPINFOHEADER), 2, 2, 1, 32, BI_RGB, 16, 0, 0, 0, 0 }, { 0xFF0000, 0xFF00, 0xFF, 0xFFFFFF } };
    struct { DROPFILES d; wchar_t files[32]; } drop = { { sizeof(DROPFILES), { 0, 0 }, FALSE, TRUE }, L"C:\\check\\a.txt\0C:\\check\\b.png\0" };
    HDC dc = CreateEnhMetaFileW(NULL, NULL, NULL, NULL);
    Rectangle(dc, 0, 0, 40, 20);
    Ellipse(dc, 5, 5, 30, 15);
    HENHMETAFILE emf = CloseEnhMetaFile(dc);
    UINT emf_n = GetEnhMetaFileBits(emf, 0, NULL);
    uint8_t *emf_bits = (uint8_t *)malloc(emf_n);
    GetEnhMetaFileBits(emf, emf_n, emf_bits);

    // 1. Everything comes back after a paste.
    OpenClipboard(NULL);
    EmptyClipboard();
    put(CF_UNICODETEXT, text, sizeof text);
    put(html, page, sizeof page);
    put(own, bin, sizeof bin);
    put(CF_DIB, &dib, sizeof dib);
    put(CF_HDROP, &drop, sizeof drop);
    SetClipboardData(CF_ENHMETAFILE, emf);
    CloseClipboard();
    int kept = ms_clip_save();
    printf("saved %d formats\n", kept);
    check(kept >= 6, "the save keeps every format");
    const char dictated[] = "dictated text ";
    check(ms_clipboard_set((const uint8_t *)dictated, strlen(dictated), 1) == 0, "the paste's text goes on");
    OpenClipboard(NULL);
    check(holds(CF_UNICODETEXT, L"dictated text ", sizeof(L"dictated text ")), "the clipboard holds the paste's text");
    check(!IsClipboardFormatAvailable(html) && !IsClipboardFormatAvailable(CF_DIB), "and nothing else of the user's");
    CloseClipboard();
    check(ms_clip_restore(1) == 0, "the restore runs");
    OpenClipboard(NULL);
    check(holds(CF_UNICODETEXT, text, sizeof text), "text comes back");
    check(holds(html, page, sizeof page), "HTML comes back");
    check(holds(own, bin, sizeof bin), "an app's own binary format comes back");
    check(holds(CF_DIB, &dib, sizeof dib), "the image comes back");
    check(holds(CF_HDROP, &drop, sizeof drop), "copied files come back");
    HENHMETAFILE back = (HENHMETAFILE)GetClipboardData(CF_ENHMETAFILE);
    UINT back_n = back ? GetEnhMetaFileBits(back, 0, NULL) : 0;
    uint8_t *back_bits = (uint8_t *)malloc(back_n ? back_n : 1);
    if (back) GetEnhMetaFileBits(back, back_n, back_bits);
    check(back_n == emf_n && memcmp(back_bits, emf_bits, emf_n) == 0, "the vector image comes back");
    check(IsClipboardFormatAvailable(CF_BITMAP), "Windows still offers the image as a bitmap");
    check(dword_of(history) == 0, "the restore is kept out of clipboard history");
    CloseClipboard();
    check(ms_clip_restore(1) == -1, "a second restore has nothing to put back");

    // 2. Something copied after the paste is left alone.
    ms_clip_save();
    ms_clipboard_set((const uint8_t *)"second ", 7, 1);
    ms_clip_forget();
    OpenClipboard(NULL);
    check(holds(CF_UNICODETEXT, L"second ", sizeof(L"second ")), "forget leaves the clipboard as it is");
    CloseClipboard();
    check(ms_clip_restore(1) == -1, "and drops the save");

    // 3. An empty clipboard comes back empty.
    OpenClipboard(NULL);
    EmptyClipboard();
    CloseClipboard();
    check(ms_clip_save() == 0, "an empty clipboard saves nothing");
    ms_clipboard_set((const uint8_t *)"x ", 2, 1);
    check(ms_clip_restore(1) == 0, "the restore runs");
    OpenClipboard(NULL);
    check(!IsClipboardFormatAvailable(CF_UNICODETEXT), "and leaves no text");
    CloseClipboard();

    // 4. The cost for a 3840x2160 screenshot.
    size_t px = 3840u * 2160u, big_n = sizeof(BITMAPINFOHEADER) + px * 4;
    uint8_t *big = (uint8_t *)malloc(big_n);
    BITMAPINFOHEADER bh = { sizeof(BITMAPINFOHEADER), 3840, 2160, 1, 32, BI_RGB, (DWORD)(px * 4), 0, 0, 0, 0 };
    memcpy(big, &bh, sizeof bh);
    for (size_t i = sizeof bh; i < big_n; i++) big[i] = (uint8_t)(i * 31);
    OpenClipboard(NULL);
    EmptyClipboard();
    put(CF_DIB, big, big_n);
    CloseClipboard();
    LARGE_INTEGER t0;
    QueryPerformanceCounter(&t0);
    int big_kept = ms_clip_save();
    double save_ms = ms_since(t0);
    ms_clipboard_set((const uint8_t *)dictated, strlen(dictated), 1);
    QueryPerformanceCounter(&t0);
    ms_clip_restore(1);
    double restore_ms = ms_since(t0);
    OpenClipboard(NULL);
    check(holds(CF_DIB, big, big_n), "a 33 MB image comes back");
    CloseClipboard();
    printf("3840x2160 screenshot (%zu bytes): save %.1f ms (%d formats), restore %.1f ms\n", big_n, save_ms, big_kept, restore_ms);

    SetProcessWindowStation(home);
    DWORD after = GetClipboardSequenceNumber();
    check(after == user_seq, "the user's clipboard was not touched (its sequence number did not move)");
    printf("%s: %d failed\n", fails ? "FAILED" : "passed", fails);
    return fails ? 1 : 0;
}

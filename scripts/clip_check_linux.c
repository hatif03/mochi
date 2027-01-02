// Checks that the clipboard comes back after a paste (app/linux_input.c: ms_clip_save,
// ms_clipboard_set, ms_clip_restore, ms_clip_forget), on X11 with xclip. It uses the clipboard of
// the display it runs on, so it runs only where CI is set, under its own X server:
//   cc -O1 -I app scripts/clip_check_linux.c app/linux_input.c -o clip_check -lpthread -ldl -lm
//   CI=1 xvfb-run -a ./clip_check
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int32_t ms_clip_save(void);
int32_t ms_clip_restore(int32_t transient);
int32_t ms_clip_forget(void);
int32_t ms_clipboard_set(const uint8_t *s, size_t n, int32_t transient);

static int fails = 0;
static void check(int ok, const char *what) {
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) fails++;
}

// Puts `n` bytes of type `type` on the clipboard with xclip, as another program would.
static void put(const char *type, const void *p, size_t n) {
    char cmd[128];
    snprintf(cmd, sizeof cmd, "xclip -selection clipboard -t %s -i", type);
    FILE *f = popen(cmd, "w");
    if (!f || fwrite(p, 1, n, f) != n || pclose(f) != 0) check(0, "test data goes on the clipboard");
    usleep(200000);  // xclip's child takes the selection
}

// Whether the clipboard's `type` holds exactly `p[0..n)`.
static int holds(const char *type, const void *p, size_t n) {
    usleep(200000);
    char cmd[128];
    snprintf(cmd, sizeof cmd, "xclip -selection clipboard -t %s -o", type);
    FILE *f = popen(cmd, "r");
    if (!f) return 0;
    uint8_t buf[4096];
    size_t got = fread(buf, 1, sizeof buf, f);
    pclose(f);
    return got == n && memcmp(buf, p, n) == 0;
}

int main(void) {
    if (!getenv("CI") || !getenv("DISPLAY")) { printf("uses this display's clipboard: run it under xvfb-run with CI set\n"); return 2; }
    unsetenv("WAYLAND_DISPLAY");

    const uint8_t png[] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n', 0, 0, 0, 13, 'I', 'H', 'D', 'R', 0, 255, 7 };
    put("image/png", png, sizeof png);
    check(ms_clip_save() == 1, "the save keeps the image");
    const char dictated[] = "dictated text ";
    check(ms_clipboard_set((const uint8_t *)dictated, strlen(dictated), 1) == 0, "the paste's text goes on");
    check(holds("UTF8_STRING", dictated, strlen(dictated)), "the clipboard holds the paste's text");
    check(ms_clip_restore(1) == 0, "the restore runs");
    check(holds("image/png", png, sizeof png), "the image comes back, byte for byte");
    check(ms_clip_restore(1) == -1, "a second restore has nothing to put back");

    const char text[] = "what the user copied, with ünïcödé";
    put("UTF8_STRING", text, strlen(text));
    check(ms_clip_save() == 1, "the save keeps the text");
    ms_clipboard_set((const uint8_t *)dictated, strlen(dictated), 1);
    check(ms_clip_restore(1) == 0, "the restore runs");
    check(holds("UTF8_STRING", text, strlen(text)), "the text comes back");

    const char uris[] = "file:///tmp/check-a.txt\r\nfile:///tmp/check-b.png\r\n";
    put("text/uri-list", uris, strlen(uris));
    check(ms_clip_save() == 1, "the save keeps copied files");
    ms_clipboard_set((const uint8_t *)dictated, strlen(dictated), 1);
    check(ms_clip_restore(1) == 0, "the restore runs");
    check(holds("text/uri-list", uris, strlen(uris)), "the copied files come back");

    ms_clip_save();
    ms_clipboard_set((const uint8_t *)"second ", 7, 1);
    ms_clip_forget();
    check(holds("UTF8_STRING", "second ", 7), "forget leaves the clipboard as it is");
    check(ms_clip_restore(1) == -1, "and drops the save");

    printf("%s: %d failed\n", fails ? "FAILED" : "passed", fails);
    return fails ? 1 : 0;
}

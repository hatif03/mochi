// Checks that the pasteboard comes back after a paste (app/mac_input.m: ms_clip_save,
// ms_clipboard_set, ms_clip_restore, ms_clip_forget): text, HTML, an image, a copied file, two
// items. It uses the general pasteboard, so it runs only where CI is set:
//   clang -fobjc-arc -O1 -I app scripts/clip_check_mac.m app/mac_input.m -o clip_check
//     -framework AppKit -framework AVFoundation -framework ApplicationServices -framework Carbon
//     -framework Security
//   CI=1 ./clip_check
#import <AppKit/AppKit.h>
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

int main(void) {
    @autoreleasepool {
        if (!getenv("CI")) { printf("uses the general pasteboard: run it only where CI is set\n"); return 2; }
        NSPasteboard *pb = [NSPasteboard generalPasteboard];
        NSData *html = [@"<b>bold</b> and <i>italic</i>" dataUsingEncoding:NSUTF8StringEncoding];
        const uint8_t bytes[] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n', 0, 0, 0, 13, 0, 255, 7 };
        NSData *png = [NSData dataWithBytes:bytes length:sizeof bytes];
        NSPasteboardItem *a = [[NSPasteboardItem alloc] init];
        [a setString:@"what the user copied, with ünïcödé" forType:NSPasteboardTypeString];
        [a setData:html forType:NSPasteboardTypeHTML];
        [a setData:png forType:NSPasteboardTypePNG];
        NSPasteboardItem *b = [[NSPasteboardItem alloc] init];
        [b setString:@"file:///tmp/check-a.txt" forType:NSPasteboardTypeFileURL];
        [pb clearContents];
        check([pb writeObjects:@[ a, b ]], "test data goes on the pasteboard");

        check(ms_clip_save() == 2, "the save keeps both items");
        const char dictated[] = "dictated text ";
        check(ms_clipboard_set((const uint8_t *)dictated, strlen(dictated), 1) == 0, "the paste's text goes on");
        check([[pb stringForType:NSPasteboardTypeString] isEqual:@"dictated text "], "the pasteboard holds the paste's text");
        check([pb dataForType:NSPasteboardTypeHTML] == nil, "and nothing else of the user's");
        check(ms_clip_restore(1) == 0, "the restore runs");
        NSArray<NSPasteboardItem *> *items = pb.pasteboardItems;
        check(items.count == 2, "both items come back");
        if (items.count == 2) {
            check([[items[0] stringForType:NSPasteboardTypeString] isEqual:@"what the user copied, with ünïcödé"], "text comes back");
            check([[items[0] dataForType:NSPasteboardTypeHTML] isEqual:html], "HTML comes back");
            check([[items[0] dataForType:NSPasteboardTypePNG] isEqual:png], "the image comes back");
            check([[items[1] stringForType:NSPasteboardTypeFileURL] isEqual:@"file:///tmp/check-a.txt"], "the copied file comes back");
            check([items[0] dataForType:@"org.nspasteboard.TransientType"] != nil, "the restore is marked for clipboard managers to skip");
        }
        check(ms_clip_restore(1) == -1, "a second restore has nothing to put back");

        ms_clip_save();
        ms_clipboard_set((const uint8_t *)"second ", 7, 1);
        ms_clip_forget();
        check([[pb stringForType:NSPasteboardTypeString] isEqual:@"second "], "forget leaves the pasteboard as it is");
        check(ms_clip_restore(1) == -1, "and drops the save");

        [pb clearContents];
        check(ms_clip_save() == 0, "an empty pasteboard saves nothing");
        ms_clipboard_set((const uint8_t *)"x ", 2, 1);
        check(ms_clip_restore(1) == 0, "the restore runs");
        check(pb.pasteboardItems.count == 0, "and leaves it empty");

        printf("%s: %d failed\n", fails ? "FAILED" : "passed", fails);
        return fails ? 1 : 0;
    }
}

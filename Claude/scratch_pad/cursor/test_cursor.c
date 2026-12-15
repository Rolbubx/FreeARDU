#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "bitmaps/bmp.h"
#include "cursor/cursor.h"
#include "drivers/mouse/mouse.h"
#include "framebuffer/framebufferapi.h"
#include "bitmaps/cursor.h"

#define W 320
#define H 240
static uint32_t fb[H][W];
static int flushes = 0;
static mouse_event_t queue[8];
static int qn = 0, qi = 0;
static int fails = 0;

#define CHECK(cond, msg) do { if (cond) printf("ok   %s\n", msg); else { printf("FAIL %s (line %d)\n", msg, __LINE__); fails++; } } while (0)

/* ---- stubs: uGUI draw, display, mouse ---- */
void UG_DrawPixel(int16_t x, int16_t y, uint32_t c) {
    if (x >= 0 && y >= 0 && x < W && y < H) fb[y][x] = c;
}
int display_get_width(void) { return W; }
int display_get_height(void) { return H; }
int display_get_pixel(int x, int y, unsigned int *c) {
    if (x < 0 || y < 0 || x >= W || y >= H) return -1;
    *c = fb[y][x]; return 0;
}
int display_put_pixel_raw(int x, int y, unsigned int c) {
    if (x < 0 || y < 0 || x >= W || y >= H) return -1;
    fb[y][x] = c; return 0;
}
int display_flush(void) { flushes++; return 0; }
bool mouse_read(mouse_event_t *e) {
    if (qi >= qn) return false;
    *e = queue[qi++]; return true;
}

static void fill_pattern(void) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            fb[y][x] = (uint32_t)((x * 7 + y * 13) & 0xFFFFFF);
}
static void push(int dx, int dy) {
    queue[qn++] = (mouse_event_t){ (int16_t)dx, (int16_t)dy, 0 };
}
static void reset_queue(void) { qn = 0; qi = 0; }
static void snapshot(uint32_t *dst) { memcpy(dst, fb, sizeof(fb)); }
static uint32_t before[H][W], after[H][W];

int main(void) {
    fill_pattern();
    cursor_init();
    int cx, cy;
    cursor_get_position(&cx, &cy);
    CHECK(cx == (W - 12) / 2 && cy == (H - 19) / 2, "cursor_init centres the 12x19 sprite");

    /* transparency: magenta pixels show the background, outline is drawn */
    snapshot(&before[0][0]);
    cursor_show();
    int black = 0, white = 0, keyed_bad = 0, bg_ok = 0;
    for (int r = 0; r < 19; r++) for (int c = 0; c < 12; c++) {
        uint32_t px = fb[cy + r][cx + c];
        uint32_t bg = before[cy + r][cx + c];
        if (px == 0x000000) black++;
        else if (px == 0xFFFFFF) white++;
        else if (px == bg) bg_ok++;
        else keyed_bad++;
    }
    CHECK(black > 0 && white > 0, "sprite outline (black) and fill (white) are drawn");
    CHECK(keyed_bad == 0, "every other pixel is either the sprite or the untouched background");
    CHECK(bg_ok > 0, "magenta (transparent) pixels leave the background visible");
    CHECK(fb[cy + 0][cx + 0] == 0x000000, "tip pixel is black");

    /* hide restores exactly */
    cursor_hide();
    snapshot(&after[0][0]);
    CHECK(memcmp(before, after, sizeof(before)) == 0, "cursor_hide restores the background exactly");

    /* show again, hide: idempotent */
    cursor_show(); cursor_show(); cursor_hide(); cursor_hide();
    snapshot(&after[0][0]);
    CHECK(memcmp(before, after, sizeof(before)) == 0, "double show/hide keeps the background intact");

    /* movement: no event means no move and no flush */
    reset_queue();
    int f0 = flushes;
    cursor_poll();
    cursor_get_position(&cx, &cy);
    CHECK(flushes == f0, "poll without events does not flush");

    /* movement: two events are summed, background left intact */
    fill_pattern(); snapshot(&before[0][0]);
    cursor_show();
    reset_queue(); push(10, 5); push(-3, 2);
    f0 = flushes;
    cursor_poll();
    int nx, ny; cursor_get_position(&nx, &ny);
    CHECK(nx == cx + 7 && ny == cy + 7, "two movement events are summed into the position");
    CHECK(flushes == f0 + 1, "a move flushes the display once");
    cursor_hide();
    snapshot(&after[0][0]);
    CHECK(memcmp(before, after, sizeof(before)) == 0, "after a move, hiding restores the original background");

    /* clamp to screen edges */
    cursor_show();
    reset_queue(); push(10000, 10000);
    cursor_poll();
    cursor_get_position(&nx, &ny);
    CHECK(nx == W - 12 && ny == H - 19, "position clamps to the bottom-right corner");
    reset_queue(); push(-10000, -10000);
    cursor_poll();
    cursor_get_position(&nx, &ny);
    CHECK(nx == 0 && ny == 0, "position clamps to the top-left corner");
    cursor_hide();

    /* plain bmp_draw still draws every pixel (magenta included) */
    fill_pattern();
    bmp_draw(0, 0, cursor_bmp, cursor_bmp_len);
    CHECK(fb[0][0] == 0x000000 || fb[0][0] == 0xFF00FF, "bmp_draw without key draws the sprite");
    int magenta = 0;
    for (int r = 0; r < 19; r++) for (int c = 0; c < 12; c++) if (fb[r][c] == 0xFF00FF) magenta++;
    CHECK(magenta > 0, "bmp_draw without key draws magenta pixels (no transparency)");

    printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails);
    return fails ? 1 : 0;
}

#include "cursor.h"
#include "../bitmaps/bmp.h"
#include "../bitmaps/cursor.h"
#include "../drivers/mouse/mouse.h"
#include "../framebuffer/framebufferapi.h"
#include <stdbool.h>
#include <stdint.h>

#define CURSOR_KEY_COLOR 0xFF00FFu
#define CURSOR_MAX_PIXELS (32 * 32)   // largest sprite the save buffer can hold

static int pos_x = 0;      // top-left corner of the sprite
static int pos_y = 0;
static int sprite_w = 0;
static int sprite_h = 0;
static bool visible = false;
static uint32_t saved[CURSOR_MAX_PIXELS];

static int load_size(void) {
    bmp_info_t info;
    if (bmp_info(cursor_bmp, cursor_bmp_len, &info) != BMP_OK) return -1;
    if (info.width * info.height > CURSOR_MAX_PIXELS) return -1;
    sprite_w = (int)info.width;
    sprite_h = (int)info.height;
    return 0;
}

void cursor_init(void) {
    if (load_size() != 0) return;
    int sw = display_get_width();
    int sh = display_get_height();
    pos_x = sw > sprite_w ? (sw - sprite_w) / 2 : 0;
    pos_y = sh > sprite_h ? (sh - sprite_h) / 2 : 0;
    visible = false;
}

void cursor_show(void) {
    if (visible || sprite_w == 0) return;

    for (int row = 0; row < sprite_h; row++) {
        for (int col = 0; col < sprite_w; col++) {
            unsigned int c = 0;
            display_get_pixel(pos_x + col, pos_y + row, &c);
            saved[row * sprite_w + col] = c;
        }
    }
    bmp_draw_keyed((UG_S16)pos_x, (UG_S16)pos_y, cursor_bmp, cursor_bmp_len, CURSOR_KEY_COLOR);
    visible = true;
}

void cursor_hide(void) {
    if (!visible) return;

    for (int row = 0; row < sprite_h; row++) {
        for (int col = 0; col < sprite_w; col++) {
            display_put_pixel_raw(pos_x + col, pos_y + row, saved[row * sprite_w + col]);
        }
    }
    visible = false;
}

void cursor_get_position(int *x, int *y) {
    if (x) *x = pos_x;
    if (y) *y = pos_y;
}

static int clamp(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void cursor_move_by(int dx, int dy) {
    if (sprite_w == 0 || (dx == 0 && dy == 0)) return;

    int sw = display_get_width();
    int sh = display_get_height();

    cursor_hide();
    pos_x = clamp(pos_x + dx, 0, sw - sprite_w);
    pos_y = clamp(pos_y + dy, 0, sh - sprite_h);
    cursor_show();
    display_flush();
}

void cursor_poll(void) {
    mouse_event_t e;
    int dx = 0, dy = 0;

    while (mouse_read(&e)) {
        dx += e.dx;
        dy += e.dy;
    }
    cursor_move_by(dx, dy);
}

#include "clockui.h"
#include "../clock/clock.h"
#include "../cursor/cursor.h"
#include "../drivers/mouse/mouse.h"
#include "../drivers/keyboard/keyboard.h"
#include "../framebuffer/framebufferapi.h"
#include "../thirdparty/ugui/ugui.h"
#include "../uart/uartputchar.h"
#include <stdbool.h>
#include <stdint.h>

// ---------------------------------------------------------------- palette
#define COL_BG      0x0F1B2D
#define COL_PANEL   0x1B2B44
#define COL_BORDER  0x3C5378
#define COL_FIELD   0x0B1422
#define COL_BTN     0x2F4A75
#define COL_BTN_HOT 0x4A6FA8
#define COL_TEXT    0xFFFFFF
#define COL_DIM     0x9FB0C8
#define COL_FOCUS   0xFFC857
#define COL_OK      0x2E8B57
#define COL_OK_HOT  0x3DB371

// ---------------------------------------------------------------- state
static const int16_t tz_list[] = {
    -720, -660, -600, -570, -540, -480, -420, -360, -300, -240, -210, -180,
    -120, -60, 0, 60, 120, 180, 210, 240, 270, 300, 330, 345, 360, 390, 420,
    480, 525, 540, 570, 600, 630, 660, 720, 765, 780, 840
};
#define TZ_COUNT ((int)(sizeof(tz_list) / sizeof(tz_list[0])))

enum { F_TZ, F_HOUR, F_MIN, F_OK, F_COUNT };

enum { B_NONE = -1, B_TZ_L, B_TZ_R, B_H_M, B_H_P, B_M_M, B_M_P, B_OK, B_COUNT };

typedef struct { int16_t x, y, w, h; } rect_t;

static int tz_idx, hour, minute, focus;

// ---------------------------------------------------------------- layout
// Designed for 320x240; centred on bigger screens.
static int ox, oy;

static rect_t btn_rect(int id) {
    switch (id) {
        case B_TZ_L: return (rect_t){ 30, 78, 28, 28};
        case B_TZ_R: return (rect_t){262, 78, 28, 28};
        case B_H_M:  return (rect_t){ 30, 138, 28, 36};
        case B_H_P:  return (rect_t){126, 138, 28, 36};
        case B_M_M:  return (rect_t){166, 138, 28, 36};
        case B_M_P:  return (rect_t){262, 138, 28, 36};
        default:     return (rect_t){110, 186, 100, 28};   // B_OK
    }
}
static const rect_t tz_box   = { 62,  78, 196, 28};
static const rect_t hour_box = { 58, 138,  64, 36};
static const rect_t min_box  = {198, 138,  60, 36};

static bool inside(rect_t r, int x, int y) {
    x -= ox; y -= oy;
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

static int button_at(int x, int y) {
    for (int i = 0; i < B_COUNT; i++)
        if (inside(btn_rect(i), x, y)) return i;
    return B_NONE;
}

// ---------------------------------------------------------------- drawing
static void box(rect_t r, uint32_t fill, uint32_t border) {
    UG_FillFrame((UG_S16)(ox + r.x), (UG_S16)(oy + r.y),
                 (UG_S16)(ox + r.x + r.w - 1), (UG_S16)(oy + r.y + r.h - 1), fill);
    UG_DrawFrame((UG_S16)(ox + r.x), (UG_S16)(oy + r.y),
                 (UG_S16)(ox + r.x + r.w - 1), (UG_S16)(oy + r.y + r.h - 1), border);
}

// Text centred in a rectangle (or horizontally on the panel when r.w == 0)
static void text_in(rect_t r, const UG_FONT *font, uint32_t fg, uint32_t bg, const char *s) {
    int len = 0;
    while (s[len]) len++;
    int w = len * (font->char_width + 1) - 1;
    UG_FontSelect(font);
    UG_SetForecolor(fg);
    UG_SetBackcolor(bg);
    UG_PutString((UG_S16)(ox + r.x + (r.w - w) / 2),
                 (UG_S16)(oy + r.y + (r.h - font->char_height) / 2), (char*)s);
}

static void label(int x, int y, const char *s) {
    UG_FontSelect(&FONT_8X12);
    UG_SetForecolor(COL_DIM);
    UG_SetBackcolor(COL_PANEL);
    UG_PutString((UG_S16)(ox + x), (UG_S16)(oy + y), (char*)s);
}

static void fmt_tz(char *out, int min) {
    int a = min < 0 ? -min : min;
    out[0] = 'U'; out[1] = 'T'; out[2] = 'C';
    out[3] = min < 0 ? '-' : '+';
    out[4] = (char)('0' + a / 600); out[5] = (char)('0' + (a / 60) % 10);
    out[6] = ':';
    out[7] = (char)('0' + (a % 60) / 10); out[8] = (char)('0' + a % 10);
    out[9] = '\0';
}

static void fmt_2d(char *out, int v) {
    out[0] = (char)('0' + v / 10); out[1] = (char)('0' + v % 10); out[2] = '\0';
}

static void draw_button(int id, const char *txt, int hover, bool ok_style) {
    rect_t r = btn_rect(id);
    bool hot = (hover == id);
    uint32_t fill = ok_style ? (hot ? COL_OK_HOT : COL_OK) : (hot ? COL_BTN_HOT : COL_BTN);
    box(r, fill, COL_BORDER);
    text_in(r, &FONT_8X12, COL_TEXT, fill, txt);
}

static void draw_field(rect_t r, bool focused, const UG_FONT *font, const char *txt) {
    box(r, COL_FIELD, focused ? COL_FOCUS : COL_BORDER);
    if (focused)   // second ring so the focus is obvious
        UG_DrawFrame((UG_S16)(ox + r.x + 1), (UG_S16)(oy + r.y + 1),
                     (UG_S16)(ox + r.x + r.w - 2), (UG_S16)(oy + r.y + r.h - 2), COL_FOCUS);
    text_in(r, font, COL_TEXT, COL_FIELD, txt);
}

static void draw_ui(int hover) {
    int sw = display_get_width(), sh = display_get_height();
    ox = (sw - 320) / 2; if (ox < 0) ox = 0;
    oy = (sh - 240) / 2; if (oy < 0) oy = 0;

    UG_FillScreen(COL_BG);
    box((rect_t){10, 8, 300, 224}, COL_PANEL, COL_BORDER);

    text_in((rect_t){10, 16, 300, 14}, &FONT_8X12, COL_TEXT, COL_PANEL, "Welcome to FreeARDU");
    text_in((rect_t){10, 34, 300, 14}, &FONT_8X12, COL_DIM, COL_PANEL, "Set your timezone and time");
    UG_DrawLine((UG_S16)(ox + 20), (UG_S16)(oy + 54), (UG_S16)(ox + 299), (UG_S16)(oy + 54), COL_BORDER);

    char tz[10], hh[3], mm[3];
    fmt_tz(tz, tz_list[tz_idx]);
    fmt_2d(hh, hour);
    fmt_2d(mm, minute);

    label(30, 62, "Timezone");
    draw_button(B_TZ_L, "<", hover, false);
    draw_field(tz_box, focus == F_TZ, &FONT_8X12, tz);
    draw_button(B_TZ_R, ">", hover, false);

    label(30, 122, "Hour");
    label(198, 122, "Minute");
    draw_button(B_H_M, "-", hover, false);
    draw_field(hour_box, focus == F_HOUR, &FONT_16X26, hh);
    draw_button(B_H_P, "+", hover, false);
    text_in((rect_t){154, 138, 12, 36}, &FONT_16X26, COL_TEXT, COL_PANEL, ":");
    draw_button(B_M_M, "-5", hover, false);
    draw_field(min_box, focus == F_MIN, &FONT_16X26, mm);
    draw_button(B_M_P, "+5", hover, false);

    {   // OK button, with a focus ring when selected by keyboard
        rect_t r = btn_rect(B_OK);
        draw_button(B_OK, "OK", hover, true);
        if (focus == F_OK)
            UG_DrawFrame((UG_S16)(ox + r.x - 2), (UG_S16)(oy + r.y - 2),
                         (UG_S16)(ox + r.x + r.w + 1), (UG_S16)(oy + r.y + r.h + 1), COL_FOCUS);
    }

    text_in((rect_t){10, 218, 300, 10}, &FONT_5X8, COL_DIM, COL_PANEL,
            "Mouse or arrows / Enter");
}

// ---------------------------------------------------------------- logic
static int wrap(int v, int lo, int hi) {   // lo..hi inclusive
    int n = hi - lo + 1;
    v = (v - lo) % n;
    if (v < 0) v += n;
    return v + lo;
}

static void change(int field, int delta) {
    switch (field) {
        case F_TZ:   tz_idx = wrap(tz_idx + delta, 0, TZ_COUNT - 1); break;
        case F_HOUR: hour   = wrap(hour + delta, 0, 23); break;
        case F_MIN:  minute = wrap(minute + delta, 0, 59); break;
    }
}

// Returns true when OK was pressed
static bool press_button(int id) {
    switch (id) {
        case B_TZ_L: focus = F_TZ;   change(F_TZ, -1); break;
        case B_TZ_R: focus = F_TZ;   change(F_TZ, +1); break;
        case B_H_M:  focus = F_HOUR; change(F_HOUR, -1); break;
        case B_H_P:  focus = F_HOUR; change(F_HOUR, +1); break;
        case B_M_M:  focus = F_MIN;  change(F_MIN, -5); break;
        case B_M_P:  focus = F_MIN;  change(F_MIN, +5); break;
        case B_OK:   return true;
    }
    return false;
}

typedef enum { K_NONE, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_ENTER } nav_t;

static nav_t nav_from_char(char c) {
    switch (c) {
        case 'w': case 'W': return K_UP;
        case 's': case 'S': return K_DOWN;
        case 'a': case 'A': return K_LEFT;
        case 'd': case 'D': return K_RIGHT;
        case '\r': case '\n': return K_ENTER;
    }
    return K_NONE;
}

static nav_t nav_from_key(uint8_t k) {
    switch (k) {
        case KEY_UP:    return K_UP;
        case KEY_DOWN:  return K_DOWN;
        case KEY_TAB:   return K_DOWN;
        case KEY_LEFT:  return K_LEFT;
        case KEY_RIGHT: return K_RIGHT;
        case KEY_ENTER: return K_ENTER;
    }
    return K_NONE;
}

// Returns true when the user confirmed
static bool handle_nav(nav_t n) {
    switch (n) {
        case K_UP:    focus = wrap(focus - 1, 0, F_COUNT - 1); break;
        case K_DOWN:  focus = wrap(focus + 1, 0, F_COUNT - 1); break;
        case K_LEFT:  if (focus != F_OK) change(focus, -1); break;
        case K_RIGHT: if (focus != F_OK) change(focus, +1); break;
        case K_ENTER: if (focus == F_OK) return true; focus = wrap(focus + 1, 0, F_COUNT - 1); break;
        default: break;
    }
    return false;
}

static void redraw(int hover) {
    cursor_hide();
    draw_ui(hover);
    cursor_show();
    display_flush();
}

void clockui_run(void) {
    // Defaults: UTC, midnight-ish values the user adjusts
    tz_idx = 0;
    for (int i = 0; i < TZ_COUNT; i++) if (tz_list[i] == 0) tz_idx = i;
    hour = 12; minute = 0; focus = F_TZ;

    cursor_init();
    int hover = B_NONE;
    bool left_was_down = false, done = false;

    redraw(hover);

    while (!done) {
        bool dirty = false;

        // Mouse: move the cursor, click on buttons
        mouse_event_t e;
        int dx = 0, dy = 0;
        bool click = false;
        while (mouse_read(&e)) {
            dx += e.dx; dy += e.dy;
            bool down = (e.buttons & MOUSE_BUTTON_LEFT) != 0;
            if (down && !left_was_down) click = true;
            left_was_down = down;
        }
        if (dx || dy) {
            cursor_move_by(dx, dy);
            int cx, cy;
            cursor_get_position(&cx, &cy);
            int h = button_at(cx, cy);
            if (h != hover) { hover = h; dirty = true; }
        }
        if (click && hover != B_NONE) {
            done = press_button(hover);
            dirty = true;
        }

        // Keyboard (PS/2)
        key_event_t k;
        while (keyboard_read(&k)) {
            if (!k.pressed) continue;
            nav_t n = nav_from_key(k.key);
            if (n != K_NONE) { done = handle_nav(n) || done; dirty = true; }
        }

        // UART keys (simulation / serial terminal)
        while (uart_data_available()) {
            nav_t n = nav_from_char(uart_getc());
            if (n != K_NONE) { done = handle_nav(n) || done; dirty = true; }
        }

        if (dirty && !done) redraw(hover);
    }

    clock_set((uint8_t)hour, (uint8_t)minute, tz_list[tz_idx]);
    cursor_hide();
}

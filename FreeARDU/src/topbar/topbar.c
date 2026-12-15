#include "topbar.h"
#include "../clock/clock.h"
#include "../cursor/cursor.h"
#include "../framebuffer/framebufferapi.h"
#include "../thirdparty/ugui/ugui.h"

#define BAR_COLOR  C_GRAY
#define TEXT_COLOR C_WHITE

static int shown_minute = -1;
static int bar_drawn = 0;

static void put_2d(char *s, unsigned v) {
    s[0] = (char)('0' + (v / 10) % 10);
    s[1] = (char)('0' + v % 10);
}

void topbar_draw(void) {
    int w = display_get_width();
    if (w <= 0) return;

    clock_time_t t = clock_now();
    char tm[6];
    put_2d(tm, t.hour); tm[2] = ':'; put_2d(tm + 3, t.minute); tm[5] = '\0';

    cursor_hide();   // restores the pixels under the cursor before we paint over them
    UG_FillFrame(0, 0, (UG_S16)(w - 1), (UG_S16)(TOPBAR_HEIGHT - 1), BAR_COLOR);
    UG_FontSelect(&FONT_5X8);
    UG_SetForecolor(TEXT_COLOR);
    UG_SetBackcolor(BAR_COLOR);
    UG_PutString(6, 3, (char*)"FreeARDU");
    UG_PutString((UG_S16)((w - (5 * 6 - 1)) / 2), 3, tm);
    cursor_show();
    display_flush();

    shown_minute = t.minute;
    bar_drawn = 1;
}

void topbar_update(void) {
    if (!bar_drawn) return;
    clock_time_t t = clock_now();
    if (t.minute != shown_minute) topbar_draw();
}

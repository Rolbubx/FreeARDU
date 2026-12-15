#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "drivers/driver.h"
#include "drivers/hooks.h"
#include "drivers/pin/pin.h"
#include "drivers/display/display.h"

void wire_reset(void); int wire_samples(void); int wire_byte(int i, bool *dc);

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } else printf("ok   %s\n", #c); } while (0)

static int order[8], order_n;
static int a_started, b_started;
static int a_startup(driver_t *s) { (void)s; a_started++; order[order_n++] = 1; return 0; }
static void a_shutdown(driver_t *s) { (void)s; order[order_n++] = -1; }
static int b_startup(driver_t *s) { (void)s; b_started++; order[order_n++] = 2; return 0; }
static void b_shutdown(driver_t *s) { (void)s; order[order_n++] = -2; }
static int bad_startup(driver_t *s) { (void)s; return -7; }

static const int pins_shared[] = {5};
static const int pins_mine[]   = {6, 7};
static driver_t drv_a = {"a", pins_mine, 2, a_startup, a_shutdown, NULL, DRIVER_STATE_STOPPED};
static driver_t drv_b = {"b", NULL, 0, b_startup, b_shutdown, NULL, DRIVER_STATE_STOPPED};
static driver_t drv_conflict = {"c", pins_mine, 2, b_startup, b_shutdown, NULL, DRIVER_STATE_STOPPED};
static driver_t drv_bad = {"bad", pins_shared, 1, bad_startup, NULL, NULL, DRIVER_STATE_STOPPED};

static int startup_hook_calls, shutdown_hook_calls;
static const char *last_hook_name;
static void on_start(const driver_t *d) { startup_hook_calls++; last_hook_name = d->name; }
static void on_stop(const driver_t *d)  { shutdown_hook_calls++; (void)d; if (order_n >= 0) order[order_n++] = 99; }
static uint32_t tint(int16_t x, int16_t y, uint32_t c) { (void)y; return x == 3 ? (c | 0xFF0000u) : c; }
static uint32_t invert(int16_t x, int16_t y, uint32_t c) { (void)x; (void)y; return c ^ 0x00FFFFFFu; }

int main(void) {
    driver_register(&pin_driver);
    driver_register(&drv_a);
    driver_register(&drv_b);
    driver_register(&drv_bad);

    CHECK(hook_on_startup(on_start) == 0);
    CHECK(hook_on_shutdown(on_stop) == 0);
    CHECK(hook_on_draw(tint) == 0);
    CHECK(hook_on_draw(invert) == 0);

    int failed = driver_start_all();
    CHECK(failed == 1);                                    // only "bad" fails
    CHECK(drv_bad.state == DRIVER_STATE_FAILED);
    CHECK(pin_owner(5) == NULL);                           // bad's claim released
    CHECK(drv_a.state == DRIVER_STATE_RUNNING && drv_b.state == DRIVER_STATE_RUNNING);
    CHECK(pin_owner(6) && strcmp(pin_owner(6), "a") == 0);
    CHECK(startup_hook_calls == 3 && strcmp(last_hook_name, "b") == 0);
    CHECK(driver_start(&drv_a) == 0 && a_started == 1);    // idempotent

    CHECK(driver_start(&drv_conflict) == -2);              // pins 6,7 owned by a
    CHECK(drv_conflict.state == DRIVER_STATE_FAILED);
    CHECK(pin_owner(6) && strcmp(pin_owner(6), "a") == 0); // not stolen

    // draw hook chain: tint then invert; x==3 gets red bit set before invert
    CHECK(hooks_apply_draw(3, 0, 0x000000u) == (0xFF0000u ^ 0xFFFFFFu));
    CHECK(hooks_apply_draw(4, 0, 0x000000u) == 0xFFFFFFu);

    order_n = 0; shutdown_hook_calls = 0;
    driver_stop_all();
    // reverse order: b stops, then a; shutdown hooks fire before each shutdown
    CHECK(shutdown_hook_calls == 3);  // b, a and the pin driver itself
    CHECK(order[0] == 99 && order[1] == -2 && order[2] == 99 && order[3] == -1 && order[4] == 99);
    CHECK(pin_owner(6) == NULL && pin_owner(7) == NULL);
    CHECK(drv_a.state == DRIVER_STATE_STOPPED);

    // ILI9341 driver: claims its 5 pins and releases them on shutdown
    ScreenDetectionResult scr;
    memset(&scr, 0, sizeof scr);
    scr.type = SCREEN_SPI_DISPLAY; scr.sckPin = 13; scr.mosiPin = 11; scr.csPin = 10; scr.dcPin = 9; scr.resetPin = 8;
    CHECK(ili9341_ops.init(&scr) == 0);
    CHECK(pin_owner(13) && strcmp(pin_owner(13), "ili9341") == 0);
    CHECK(pin_owner(8) && strcmp(pin_owner(8), "ili9341") == 0);
    ili9341_ops.begin_frame(320, 240);
    ili9341_ops.write_pixel(0xF800);
    ili9341_ops.end_frame();
    ili9341_ops.shutdown();
    CHECK(pin_owner(13) == NULL && pin_owner(8) == NULL);

    // ILI9341 wire protocol: first byte is SWRESET (0x01) with D/C low;
    // the frame's RAMWR (0x2C) must go out with D/C low too.
    ScreenDetectionResult scr2 = scr;
    wire_reset();
    CHECK(ili9341_ops.init(&scr2) == 0);
    bool dc;
    CHECK(wire_byte(0, &dc) == 0x01 && dc == false);
    wire_reset();
    ili9341_ops.begin_frame(320, 240);
    int n = wire_samples();
    CHECK(wire_byte(n - 8, &dc) == 0x2C && dc == false);
    wire_reset();
    ili9341_ops.write_pixel(0xF800);
    CHECK(wire_byte(0, &dc) == 0xF8 && dc == true && wire_byte(8, &dc) == 0x00);
    ili9341_ops.end_frame();
    ili9341_ops.shutdown();
    CHECK(pin_owner(13) == NULL);

    // ST7789: same pins, own owner name, same frame protocol
    wire_reset();
    CHECK(st7789_ops.init(&scr) == 0);
    CHECK(pin_owner(13) && strcmp(pin_owner(13), "st7789") == 0);
    CHECK(wire_byte(0, &dc) == 0x01 && dc == false);
    CHECK(pin_claim(13, "other") == -2);                  // pins are taken
    wire_reset();
    st7789_ops.begin_frame(240, 240);
    n = wire_samples();
    CHECK(wire_byte(n - 8, &dc) == 0x2C && dc == false);
    st7789_ops.write_pixel(0x07E0);
    st7789_ops.end_frame();
    st7789_ops.shutdown();
    CHECK(pin_owner(13) == NULL && pin_owner(8) == NULL);

    // missing wiring is refused
    ScreenDetectionResult bad_scr = scr; bad_scr.csPin = -1;
    CHECK(ili9341_ops.init(&bad_scr) != 0);
    CHECK(pin_owner(13) == NULL);

    printf("\n%s (%d failure%s)\n", fails ? "FAILED" : "ALL PASSED", fails, fails == 1 ? "" : "s");
    return fails != 0;
}

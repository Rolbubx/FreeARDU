#include "framebuffer.h"
#include "framebufferapi.h"
#include "../infos/infos.h"
#include "../drivers/drivers.h"
#include "../drivers/hooks.h"
#include "../drivers/display/display.h"
#include <stdint.h>
#include <stddef.h>

#define MAX_FRAMEBUFFER_WIDTH 320
#define MAX_FRAMEBUFFER_HEIGHT 240

struct Pixel {
    uint8_t r, g, b;
};

static Pixel pixels[MAX_FRAMEBUFFER_HEIGHT][MAX_FRAMEBUFFER_WIDTH];

// Controller chosen for the detected screen; NULL when there is no hardware
static const display_ops_t *active_ops = NULL;

DisplayDriver::DisplayDriver() : initialized(false), width(0), height(0) {}

void DisplayDriver::drawPixelCallback(UG_S16 x, UG_S16 y, UG_COLOR c) {
    if (x >= 0 && y >= 0 && x < display.getWidth() && y < display.getHeight()) {
        // Draw hooks can change the colour before it reaches the buffer
        c = hooks_apply_draw(x, y, (uint32_t)c);
        pixels[(unsigned int)y][(unsigned int)x] = {
            (uint8_t)((c >> 16) & 0xFF),
            (uint8_t)((c >> 8) & 0xFF),
            (uint8_t)(c & 0xFF)
        };
    }
}

int DisplayDriver::init() {
    return driver_start(&display_driver);
}

void DisplayDriver::detectSize() {
    if (screenInfo.width > 0 && screenInfo.height > 0) {
        width = screenInfo.width;
        height = screenInfo.height;
    } else {
        width = 320;
        height = 240;
    }
}

int DisplayDriver::startHardware() {
#if FREEARDU_DISPLAY_SIM
    // Simulation: no detection, the size comes from the config
    screenInfo.type = SCREEN_UNKNOWN;
    screenInfo.canDraw = true;
    screenInfo.width = FREEARDU_DISPLAY_WIDTH;
    screenInfo.height = FREEARDU_DISPLAY_HEIGHT;
    width = FREEARDU_DISPLAY_WIDTH;
    height = FREEARDU_DISPLAY_HEIGHT;
    active_ops = &sim_ops;
    if (active_ops->init(&screenInfo) != 0) {
        active_ops = NULL;
        return -3;
    }
#else
    screenInfo = DETECT_SCRN();

    if (!screenInfo.canDraw && screenInfo.type != SCREEN_NONE) {
        return -1;
    }

    detectSize();

    if (width <= 0 || height <= 0 || width > MAX_FRAMEBUFFER_WIDTH || height > MAX_FRAMEBUFFER_HEIGHT) {
        return -2;
    }

    active_ops = NULL;
    if (screenInfo.type == SCREEN_SPI_DISPLAY) {
#if FREEARDU_SPI_CONTROLLER == 2
        active_ops = &st7789_ops;
#else
        active_ops = &ili9341_ops;
#endif
        if (active_ops->init(&screenInfo) != 0) {
            active_ops = NULL;
            return -3;
        }
    }
#endif

    UG_Init(&gui, drawPixelCallback, (UG_S16)width, (UG_S16)height);
    UG_FontSelect(&FONT_5X8);
    UG_SetForecolor(C_WHITE);
    UG_SetBackcolor(C_BLACK);
    UG_FillScreen(C_BLACK);
    initialized = true;

    return 0;
}

void DisplayDriver::stopHardware() {
    if (active_ops) {
        active_ops->shutdown();
        active_ops = NULL;
    }
    initialized = false;
}

int DisplayDriver::flush() {
    if (!initialized) return -1;

    if (!active_ops) {
        // Parallel panels have no driver yet
        return screenInfo.type == SCREEN_PARALLEL_DISPLAY ? -1 : 0;
    }

    active_ops->begin_frame((uint16_t)width, (uint16_t)height);
    for (unsigned int y = 0; y < height; y++) {
        for (unsigned int x = 0; x < width; x++) {
            Pixel p = pixels[y][x];
            uint16_t color565 = (uint16_t)(((p.r & 0xF8) << 8) | ((p.g & 0xFC) << 3) | (p.b >> 3));
            active_ops->write_pixel(color565);
        }
    }
    active_ops->end_frame();
    return 0;
}

// ============================================================
// Driver entry for the display (see drivers/drivers.h)
// ============================================================

static int display_driver_startup(driver_t *self) {
    (void)self;
    return display.startHardware();
}

static void display_driver_shutdown(driver_t *self) {
    (void)self;
    display.stopHardware();
}

extern "C" {
driver_t display_driver = {
    "display", NULL, 0,
    display_driver_startup, display_driver_shutdown,
    NULL, DRIVER_STATE_STOPPED
};
}

DisplayDriver display;

extern "C" int display_init(void) {
    return display.init();
}

extern "C" int display_flush(void) {
    return display.flush();
}

extern "C" int display_get_width(void) {
    return display.getWidth();
}

extern "C" int display_get_height(void) {
    return display.getHeight();
}

// ============================================================
// Raw pixel access for the C API (see framebufferapi.h)
// ============================================================

extern "C" int display_get_pixel(int x, int y, unsigned int *color) {
    if (!color || x < 0 || y < 0 || x >= display.getWidth() || y >= display.getHeight()) return -1;
    Pixel p = pixels[y][x];
    *color = ((unsigned int)p.r << 16) | ((unsigned int)p.g << 8) | (unsigned int)p.b;
    return 0;
}

extern "C" int display_put_pixel_raw(int x, int y, unsigned int color) {
    if (x < 0 || y < 0 || x >= display.getWidth() || y >= display.getHeight()) return -1;
    pixels[y][x] = { (uint8_t)((color >> 16) & 0xFF), (uint8_t)((color >> 8) & 0xFF), (uint8_t)(color & 0xFF) };
    return 0;
}

#ifndef FREEARDU_DISPLAY_DRIVER_H
#define FREEARDU_DISPLAY_DRIVER_H

#include <stdint.h>
#include "../../displaydetector/displaydetector.h"

#ifdef __cplusplus
extern "C" {
#endif

// Interface every display controller driver implements.
// The framebuffer picks an implementation from the detected screen type and
// streams whole frames through it, so it never touches the controller directly.
typedef struct display_ops {
    const char *name;

    // Claims the controller's pins and initialises the panel.
    // Returns 0 on success.
    int  (*init)(const ScreenDetectionResult *screen);

    // Releases the pins and puts the panel in a safe state.
    void (*shutdown)(void);

    // Opens a full-frame write of width x height pixels. Returns 0 on success.
    int  (*begin_frame)(uint16_t width, uint16_t height);

    // Sends one pixel in RGB565 format, in row-major order.
    void (*write_pixel)(uint16_t rgb565);

    // Closes the frame write.
    void (*end_frame)(void);
} display_ops_t;

// Built-in controllers
extern const display_ops_t ili9341_ops;   // ILI9341-compatible SPI TFT
extern const display_ops_t st7789_ops;    // ST7789 SPI TFT
extern const display_ops_t sim_ops;       // host window via UART (Renode)

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_DISPLAY_DRIVER_H

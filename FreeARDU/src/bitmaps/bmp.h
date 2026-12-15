#ifndef FREEARDU_BMP_H
#define FREEARDU_BMP_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "../thirdparty/ugui/ugui.h"

#ifdef __cplusplus
extern "C" {
#endif

// Uncompressed Windows BMP (BITMAPINFOHEADER) at 24 or 32 bits per pixel.
// The file is read from memory (e.g. a const array made by tools/bmp2c.py).
// The image is drawn pixel by pixel with UG_DrawPixel, so draw hooks apply.

#define BMP_OK                 0
#define BMP_ERR_FORMAT        -1   // not a BMP, or truncated
#define BMP_ERR_UNSUPPORTED   -2   // compressed, palette, or other bit depth

typedef struct {
    uint32_t width;
    uint32_t height;
    uint16_t bpp;        // 24 or 32
    bool     top_down;   // rows stored top to bottom
    uint32_t stride;     // bytes per row, padded to 4
    uint32_t offset;     // start of pixel data
} bmp_info_t;

// Reads and checks the header. Returns BMP_OK or an error code.
int bmp_info(const uint8_t *data, size_t size, bmp_info_t *info);

// Colour values are 0xRRGGBB, so this value can never be a real colour key.
#define BMP_NO_COLOR_KEY 0xFFFFFFFFu

// Draws the image with its top-left corner at (x, y). Returns BMP_OK or an error code.
int bmp_draw(UG_S16 x, UG_S16 y, const uint8_t *data, size_t size);

// Same as bmp_draw, but pixels whose colour equals `key` are skipped, so the
// background shows through. Pass BMP_NO_COLOR_KEY to draw every pixel.
int bmp_draw_keyed(UG_S16 x, UG_S16 y, const uint8_t *data, size_t size, uint32_t key);

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_BMP_H

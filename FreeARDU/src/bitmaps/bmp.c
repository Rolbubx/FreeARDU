#include "bmp.h"

static uint32_t rd16(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}

static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int bmp_info(const uint8_t *data, size_t size, bmp_info_t *info) {
    if (data == NULL || info == NULL || size < 54) return BMP_ERR_FORMAT;
    if (data[0] != 'B' || data[1] != 'M') return BMP_ERR_FORMAT;

    uint32_t offset = rd32(data + 10);
    uint32_t dib_size = rd32(data + 14);
    int32_t  w = (int32_t)rd32(data + 18);
    int32_t  h = (int32_t)rd32(data + 22);
    uint32_t planes = rd16(data + 26);
    uint32_t bpp = rd16(data + 28);
    uint32_t compression = rd32(data + 30);

    if (dib_size < 40) return BMP_ERR_FORMAT;
    if (w <= 0 || h == 0) return BMP_ERR_FORMAT;
    if (planes != 1) return BMP_ERR_FORMAT;
    if (bpp != 24 && bpp != 32) return BMP_ERR_UNSUPPORTED;
    if (compression != 0) return BMP_ERR_UNSUPPORTED;   // BI_RGB only

    uint32_t height = (uint32_t)(h < 0 ? -h : h);
    uint32_t stride = (((uint32_t)w * (bpp / 8)) + 3u) & ~3u;

    // Every row must be inside the buffer
    if (offset > size) return BMP_ERR_FORMAT;
    if (height > (size - offset) / stride) return BMP_ERR_FORMAT;

    info->width = (uint32_t)w;
    info->height = height;
    info->bpp = (uint16_t)bpp;
    info->top_down = h < 0;
    info->stride = stride;
    info->offset = offset;
    return BMP_OK;
}

int bmp_draw(UG_S16 x, UG_S16 y, const uint8_t *data, size_t size) {
    return bmp_draw_keyed(x, y, data, size, BMP_NO_COLOR_KEY);
}

int bmp_draw_keyed(UG_S16 x, UG_S16 y, const uint8_t *data, size_t size, uint32_t key) {
    bmp_info_t info;
    int rc = bmp_info(data, size, &info);
    if (rc != BMP_OK) return rc;

    uint32_t bytes = info.bpp / 8;
    for (uint32_t row = 0; row < info.height; row++) {
        // BMP is bottom-up unless the height is negative
        uint32_t src_row = info.top_down ? row : (info.height - 1u - row);
        const uint8_t *line = data + info.offset + src_row * info.stride;

        for (uint32_t col = 0; col < info.width; col++) {
            const uint8_t *px = line + col * bytes;   // stored as B, G, R (, A)
            UG_COLOR c = ((UG_COLOR)px[2] << 16) | ((UG_COLOR)px[1] << 8) | (UG_COLOR)px[0];
            if (key != BMP_NO_COLOR_KEY && c == key) continue;   // transparent
            UG_DrawPixel((UG_S16)(x + col), (UG_S16)(y + row), c);
        }
    }
    return BMP_OK;
}

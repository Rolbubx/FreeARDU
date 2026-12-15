#ifndef FREEARDU_FRAMEBUFFER_API_H
#define FREEARDU_FRAMEBUFFER_API_H

#ifdef __cplusplus
extern "C" {
#endif

int display_init(void);
int display_flush(void);
int display_get_width(void);
int display_get_height(void);

// Raw access to the pixel buffer, without draw hooks (for save/restore).
// Colours are 0xRRGGBB. get returns 0 on success, -1 when (x, y) is outside.
int display_get_pixel(int x, int y, unsigned int *color);
int display_put_pixel_raw(int x, int y, unsigned int color);

#ifdef __cplusplus
}
#endif

#endif

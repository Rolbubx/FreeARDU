#ifndef FREEARDU_HOOKS_H
#define FREEARDU_HOOKS_H

#include <stdint.h>
#include "driver.h"

#ifdef __cplusplus
extern "C" {
#endif

// Maximum number of hooks per event
#define HOOK_MAX_PER_EVENT 8

// Called after a driver has started / just before it stops.
typedef void (*hook_lifecycle_fn)(const driver_t *drv);

// Called for every pixel drawn (one uGUI draw call per pixel).
// Receives the position and colour (0xRRGGBB) and returns the colour to
// actually store. Hooks run in registration order, each receiving the
// colour returned by the previous one.
typedef uint32_t (*hook_draw_fn)(int16_t x, int16_t y, uint32_t color);

// Registration. Return 0 on success, negative if the list is full.
int hook_on_startup(hook_lifecycle_fn fn);
int hook_on_shutdown(hook_lifecycle_fn fn);
int hook_on_draw(hook_draw_fn fn);

// Used by the drivers and the framebuffer.
void     hooks_fire_startup(const driver_t *drv);
void     hooks_fire_shutdown(const driver_t *drv);
uint32_t hooks_apply_draw(int16_t x, int16_t y, uint32_t color);

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_HOOKS_H

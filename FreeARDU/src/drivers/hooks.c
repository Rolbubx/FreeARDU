#include "hooks.h"

static hook_lifecycle_fn startup_hooks[HOOK_MAX_PER_EVENT];
static hook_lifecycle_fn shutdown_hooks[HOOK_MAX_PER_EVENT];
static hook_draw_fn draw_hooks[HOOK_MAX_PER_EVENT];
static size_t startup_count, shutdown_count, draw_count;

int hook_on_startup(hook_lifecycle_fn fn) {
    if (!fn || startup_count >= HOOK_MAX_PER_EVENT) return -1;
    startup_hooks[startup_count++] = fn;
    return 0;
}

int hook_on_shutdown(hook_lifecycle_fn fn) {
    if (!fn || shutdown_count >= HOOK_MAX_PER_EVENT) return -1;
    shutdown_hooks[shutdown_count++] = fn;
    return 0;
}

int hook_on_draw(hook_draw_fn fn) {
    if (!fn || draw_count >= HOOK_MAX_PER_EVENT) return -1;
    draw_hooks[draw_count++] = fn;
    return 0;
}

void hooks_fire_startup(const driver_t *drv) {
    for (size_t i = 0; i < startup_count; i++) startup_hooks[i](drv);
}

void hooks_fire_shutdown(const driver_t *drv) {
    for (size_t i = 0; i < shutdown_count; i++) shutdown_hooks[i](drv);
}

uint32_t hooks_apply_draw(int16_t x, int16_t y, uint32_t color) {
    for (size_t i = 0; i < draw_count; i++) color = draw_hooks[i](x, y, color);
    return color;
}

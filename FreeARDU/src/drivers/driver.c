#include "driver.h"
#include "hooks.h"
#include "pin/pin.h"

static driver_t *registry[DRIVER_MAX_REGISTERED];
static size_t registry_count;

static int streq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static void release_pins(driver_t *drv, size_t count) {
    for (size_t i = 0; i < count; i++) {
        pin_release(drv->pins[i], drv->name);
    }
}

int driver_register(driver_t *drv) {
    if (!drv || !drv->name || !drv->startup) return -1;

    for (size_t i = 0; i < registry_count; i++) {
        if (registry[i] == drv) return 0;   // already registered
    }
    if (registry_count >= DRIVER_MAX_REGISTERED) return -2;

    registry[registry_count++] = drv;
    return 0;
}

driver_t *driver_find(const char *name) {
    for (size_t i = 0; i < registry_count; i++) {
        if (streq(registry[i]->name, name)) return registry[i];
    }
    return NULL;
}

int driver_start(driver_t *drv) {
    if (!drv || !drv->name) return -1;
    if (drv->state == DRIVER_STATE_RUNNING) return 0;

    size_t claimed = 0;
    for (; claimed < drv->pin_count; claimed++) {
        if (pin_claim(drv->pins[claimed], drv->name) != 0) {
            release_pins(drv, claimed);
            drv->state = DRIVER_STATE_FAILED;
            return -2;
        }
    }

    int rc = drv->startup ? drv->startup(drv) : 0;
    if (rc != 0) {
        release_pins(drv, drv->pin_count);
        drv->state = DRIVER_STATE_FAILED;
        return rc;
    }

    drv->state = DRIVER_STATE_RUNNING;
    hooks_fire_startup(drv);
    return 0;
}

void driver_stop(driver_t *drv) {
    if (!drv || drv->state != DRIVER_STATE_RUNNING) return;

    // Shutdown hooks run while the driver is still up, so they can talk to it
    hooks_fire_shutdown(drv);
    if (drv->shutdown) drv->shutdown(drv);
    release_pins(drv, drv->pin_count);
    drv->state = DRIVER_STATE_STOPPED;
}

int driver_start_all(void) {
    int failed = 0;
    for (size_t i = 0; i < registry_count; i++) {
        if (driver_start(registry[i]) != 0) failed++;
    }
    return failed;
}

void driver_stop_all(void) {
    for (size_t i = registry_count; i > 0; i--) {
        driver_stop(registry[i - 1]);
    }
}

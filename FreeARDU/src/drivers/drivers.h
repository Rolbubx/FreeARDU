#ifndef FREEARDU_DRIVERS_H
#define FREEARDU_DRIVERS_H

#include "driver.h"

#ifdef __cplusplus
extern "C" {
#endif

// Registers the built-in drivers (pin first, then display).
// Call once at boot, before driver_start_all().
void drivers_init(void);

// Display driver, defined in framebuffer.cpp
extern driver_t display_driver;

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_DRIVERS_H

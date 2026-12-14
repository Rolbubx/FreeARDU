#ifndef FREEARDU_DRIVER_H
#define FREEARDU_DRIVER_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Maximum number of drivers that can be registered with the system
#define DRIVER_MAX_REGISTERED 8

typedef enum {
    DRIVER_STATE_STOPPED = 0,
    DRIVER_STATE_RUNNING,
    DRIVER_STATE_FAILED
} driver_state_t;

typedef struct driver driver_t;

// A driver is a named unit of hardware control with a startup and shutdown
// entry point. Drivers never run on their own: they only act when called,
// either by the system (start/stop) or by another part of the program.
struct driver {
    const char *name;

    // Pins this driver needs. They are claimed through the pin driver before
    // startup() runs, and released after shutdown(). Can be NULL when 0.
    const int *pins;
    size_t pin_count;

    // Returns 0 on success, a negative value on failure.
    int  (*startup)(driver_t *self);
    void (*shutdown)(driver_t *self);

    void *priv;                 // free for the driver's own use
    driver_state_t state;
};

// Adds a driver to the system registry (used by driver_start_all / stop_all).
int  driver_register(driver_t *drv);

// Claims the driver's pins, runs startup and fires the startup hooks.
// Idempotent: returns 0 immediately if the driver is already running.
int  driver_start(driver_t *drv);

// Fires the shutdown hooks, runs shutdown and releases the driver's pins.
void driver_stop(driver_t *drv);

// Starts all registered drivers in registration order.
// Returns the number of drivers that failed to start.
int  driver_start_all(void);

// Stops all registered drivers in reverse registration order.
void driver_stop_all(void);

driver_t *driver_find(const char *name);

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_DRIVER_H

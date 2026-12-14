#ifndef FREEARDU_PIN_DRIVER_H
#define FREEARDU_PIN_DRIVER_H

#include <stdbool.h>
#include "../driver.h"

#ifdef __cplusplus
extern "C" {
#endif

// The pin driver is the only part of the system that talks to GPIO.
// Other drivers claim the pins they use, then read and write them through
// these calls. A claim stops two drivers from driving the same pin.

extern driver_t pin_driver;   // startup initialises the GPIO subsystem

// Claim a pin for an owner (driver name). 0 on success, -1 invalid pin,
// -2 already claimed by another owner.
int  pin_claim(int pin, const char *owner);

// Release a pin, only if it is owned by `owner`.
void pin_release(int pin, const char *owner);

// Owner name of a pin, or NULL if unclaimed or invalid.
const char *pin_owner(int pin);

// Configure as output with an initial level (pin must be claimed first).
int  pin_set_output(int pin, bool initial_high);

// Switch a claimed pin to input (used for open-drain lines such as PS/2).
int  pin_set_input(int pin);

// Drive an output pin (any pin, claimed or not).
void pin_write(int pin, bool high);

// Read the current level of a pin.
bool pin_read(int pin);

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_PIN_DRIVER_H

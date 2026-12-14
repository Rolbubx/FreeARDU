#ifndef FREEARDU_MOUSE_H
#define FREEARDU_MOUSE_H

#include <stdint.h>
#include <stdbool.h>
#include "../driver.h"

#ifdef __cplusplus
extern "C" {
#endif

// PS/2 mouse (3-byte packets, stream mode). The driver enables data
// reporting when it starts.

#define MOUSE_BUTTON_LEFT   0x01
#define MOUSE_BUTTON_RIGHT  0x02
#define MOUSE_BUTTON_MIDDLE 0x04

typedef struct {
    int16_t dx;         // right is positive
    int16_t dy;         // down is positive (screen coordinates)
    uint8_t buttons;    // MOUSE_BUTTON_* bits
} mouse_event_t;

extern driver_t mouse_driver;   // claims the CLK and DATA pins, enables reporting

// Feed one bit per falling CLK edge
void mouse_clock_bit(bool data_bit);

// Call from the GPIO interrupt on the falling edge of CLK
void mouse_on_clock_falling(void);

// Read the next movement packet. Returns true if one was available.
bool mouse_read(mouse_event_t *event);
int  mouse_pending(void);
void mouse_reset(void);

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_MOUSE_H

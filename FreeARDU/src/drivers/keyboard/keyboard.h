#ifndef FREEARDU_KEYBOARD_H
#define FREEARDU_KEYBOARD_H

#include <stdint.h>
#include <stdbool.h>
#include "../driver.h"

#ifdef __cplusplus
extern "C" {
#endif

// PS/2 keyboard (scan code set 2). The keyboard drives CLK and DATA; the
// driver samples DATA on each falling CLK edge.

// Special keys (printable keys use their ASCII code)
#define KEY_BACKSPACE  0x08
#define KEY_TAB        0x09
#define KEY_ENTER      0x0D
#define KEY_ESC        0x1B
#define KEY_UP         0x80
#define KEY_DOWN       0x81
#define KEY_LEFT       0x82
#define KEY_RIGHT      0x83

typedef struct {
    uint8_t key;        // ASCII or a KEY_* code
    bool    pressed;    // true on press, false on release
} key_event_t;

extern driver_t keyboard_driver;   // claims the CLK and DATA pins

// Feed one bit per falling CLK edge
void keyboard_clock_bit(bool data_bit);

// Call from the GPIO interrupt on the falling edge of CLK: samples DATA
void keyboard_on_clock_falling(void);

// Read the next event. Returns true if one was available.
bool keyboard_read(key_event_t *event);

// Number of events waiting
int keyboard_pending(void);

// Drops pending events and resets the frame decoder
void keyboard_reset(void);

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_KEYBOARD_H

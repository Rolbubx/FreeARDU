#include "keyboard.h"
#include "../pin/pin.h"
#include "../../infos/infos.h"
#include <stddef.h>

#define EVENT_QUEUE_SIZE 16

// ------------------------------------------------------------------
// Event queue (ring buffer, drops the newest event when full)
// ------------------------------------------------------------------
static key_event_t queue[EVENT_QUEUE_SIZE];
static volatile int q_head, q_tail, q_count;

static void push_event(uint8_t key, bool pressed) {
    if (q_count >= EVENT_QUEUE_SIZE) return;
    queue[q_tail].key = key;
    queue[q_tail].pressed = pressed;
    q_tail = (q_tail + 1) % EVENT_QUEUE_SIZE;
    q_count++;
}

bool keyboard_read(key_event_t *event) {
    if (q_count == 0 || event == NULL) return false;
    *event = queue[q_head];
    q_head = (q_head + 1) % EVENT_QUEUE_SIZE;
    q_count--;
    return true;
}

int keyboard_pending(void) {
    return q_count;
}

// ------------------------------------------------------------------
// Scan code set 2 decoding
// ------------------------------------------------------------------
#define SC_EXTENDED 0xE0
#define SC_BREAK    0xF0

// Make code -> ASCII for the main block. 0 = not mapped.
static uint8_t make_to_ascii(uint8_t sc) {
    switch (sc) {
        case 0x1C: return 'a'; case 0x32: return 'b'; case 0x21: return 'c';
        case 0x23: return 'd'; case 0x24: return 'e'; case 0x2B: return 'f';
        case 0x34: return 'g'; case 0x33: return 'h'; case 0x43: return 'i';
        case 0x3B: return 'j'; case 0x42: return 'k'; case 0x4B: return 'l';
        case 0x3A: return 'm'; case 0x31: return 'n'; case 0x44: return 'o';
        case 0x4D: return 'p'; case 0x15: return 'q'; case 0x2D: return 'r';
        case 0x1B: return 's'; case 0x2C: return 't'; case 0x3C: return 'u';
        case 0x2A: return 'v'; case 0x1D: return 'w'; case 0x22: return 'x';
        case 0x35: return 'y'; case 0x1A: return 'z';
        case 0x45: return '0'; case 0x16: return '1'; case 0x1E: return '2';
        case 0x26: return '3'; case 0x25: return '4'; case 0x2E: return '5';
        case 0x36: return '6'; case 0x3D: return '7'; case 0x3E: return '8';
        case 0x46: return '9';
        case 0x29: return ' ';
        case 0x5A: return KEY_ENTER;
        case 0x66: return KEY_BACKSPACE;
        case 0x0D: return KEY_TAB;
        case 0x76: return KEY_ESC;
        default:   return 0;
    }
}

// Extended (E0 xx) codes for the arrow keys
static uint8_t extended_to_key(uint8_t sc) {
    switch (sc) {
        case 0x75: return KEY_UP;
        case 0x72: return KEY_DOWN;
        case 0x6B: return KEY_LEFT;
        case 0x74: return KEY_RIGHT;
        default:   return 0;
    }
}

static bool shift_down;
static bool next_is_break;
static bool next_is_extended;

static void handle_scancode(uint8_t sc) {
    if (sc == SC_BREAK) { next_is_break = true; return; }
    if (sc == SC_EXTENDED) { next_is_extended = true; return; }

    bool pressed = !next_is_break;
    bool extended = next_is_extended;
    next_is_break = false;
    next_is_extended = false;

    if (!extended && (sc == 0x12 || sc == 0x59)) {   // left / right shift
        shift_down = pressed;
        return;
    }

    uint8_t key = extended ? extended_to_key(sc) : make_to_ascii(sc);
    if (key == 0) return;

    // Letters follow shift (digits and symbols are not mapped yet)
    if (key >= 'a' && key <= 'z' && shift_down) key = (uint8_t)(key - 'a' + 'A');

    push_event(key, pressed);
}

// ------------------------------------------------------------------
// Frame decoding: 11 bits per byte = start(0), 8 data bits LSB first,
// odd parity, stop(1). Bits arrive on falling CLK edges.
// ------------------------------------------------------------------
static uint16_t frame;
static uint8_t  frame_bits;

static void frame_complete(uint16_t f) {
    bool start = (f & 1u) == 0;
    bool stop = (f >> 10) & 1u;
    uint8_t byte = (uint8_t)((f >> 1) & 0xFF);
    bool parity = (f >> 9) & 1u;

    // Odd parity: data bits plus parity bit must contain an odd number of ones
    uint8_t ones = 0;
    for (uint8_t i = 0; i < 8; i++) ones += (byte >> i) & 1u;
    bool parity_ok = ((ones + (parity ? 1 : 0)) & 1u) == 1u;

    if (!start || !stop || !parity_ok) return;   // corrupt frame, dropped
    handle_scancode(byte);
}

void keyboard_clock_bit(bool data_bit) {
    frame |= (uint16_t)((data_bit ? 1u : 0u) << frame_bits);
    frame_bits++;
    if (frame_bits == 11) {
        frame_complete(frame);
        frame = 0;
        frame_bits = 0;
    }
}

void keyboard_on_clock_falling(void) {
    keyboard_clock_bit(pin_read(FREEARDU_KBD_DATA_PIN));
}

void keyboard_reset(void) {
    q_head = q_tail = q_count = 0;
    frame = 0;
    frame_bits = 0;
    shift_down = false;
    next_is_break = false;
    next_is_extended = false;
}

// ------------------------------------------------------------------
// Driver: claims CLK and DATA through the pin driver
// ------------------------------------------------------------------
static const int keyboard_pins[] = { FREEARDU_KBD_CLK_PIN, FREEARDU_KBD_DATA_PIN };

static int keyboard_startup(driver_t *self) {
    (void)self;
    keyboard_reset();
    return 0;
}

static void keyboard_shutdown(driver_t *self) {
    (void)self;
    keyboard_reset();
}

driver_t keyboard_driver = {
    "keyboard", keyboard_pins, 2,
    keyboard_startup, keyboard_shutdown,
    NULL, DRIVER_STATE_STOPPED
};

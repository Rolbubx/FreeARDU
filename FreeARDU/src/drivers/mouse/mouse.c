#include "mouse.h"
#include "../pin/pin.h"
#include "../ps2/ps2.h"
#include "../../infos/infos.h"
#include <stddef.h>

#define MOUSE_QUEUE_SIZE 16
#define MOUSE_CMD_ENABLE 0xF4

#define PKT_LEFT      0x01
#define PKT_RIGHT     0x02
#define PKT_MIDDLE    0x04
#define PKT_ALWAYS_1  0x08   // always set in the first byte: used to resync
#define PKT_X_SIGN    0x10
#define PKT_Y_SIGN    0x20
#define PKT_X_OVF     0x40
#define PKT_Y_OVF     0x80

#define PS2_ACK       0xFA
#define PS2_BAT_OK    0xAA

static mouse_event_t queue[MOUSE_QUEUE_SIZE];
static volatile int q_head, q_tail, q_count;

static void push_event(mouse_event_t e) {
    if (q_count >= MOUSE_QUEUE_SIZE) return;
    queue[q_tail] = e;
    q_tail = (q_tail + 1) % MOUSE_QUEUE_SIZE;
    q_count++;
}

bool mouse_read(mouse_event_t *event) {
    if (q_count == 0 || event == NULL) return false;
    *event = queue[q_head];
    q_head = (q_head + 1) % MOUSE_QUEUE_SIZE;
    q_count--;
    return true;
}

int mouse_pending(void) {
    return q_count;
}

static ps2_rx_t rx;
static uint8_t packet[3];
static uint8_t packet_len;

static void decode_packet(void) {
    uint8_t flags = packet[0];
    if (flags & (PKT_X_OVF | PKT_Y_OVF)) return;   // overflowed movement: unreliable, drop

    int16_t dx = packet[1];
    int16_t dy = packet[2];
    if (flags & PKT_X_SIGN) dx -= 256;
    if (flags & PKT_Y_SIGN) dy -= 256;

    mouse_event_t e;
    e.dx = dx;
    e.dy = (int16_t)-dy;                      // PS/2 y is up-positive
    e.buttons = (uint8_t)(flags & (PKT_LEFT | PKT_RIGHT | PKT_MIDDLE));
    push_event(e);
}

static void on_byte(uint8_t b) {
    if (packet_len == 0) {
        // Command responses are not movement data
        if (b == PS2_ACK || b == PS2_BAT_OK) return;
        // First byte must have bit 3 set; otherwise we are out of sync
        if ((b & PKT_ALWAYS_1) == 0) return;
    }
    packet[packet_len++] = b;
    if (packet_len == 3) {
        packet_len = 0;
        decode_packet();
    }
}

void mouse_clock_bit(bool data_bit) {
    uint8_t byte;
    if (ps2_rx_feed(&rx, data_bit, &byte)) {
        on_byte(byte);
    }
}

void mouse_on_clock_falling(void) {
    mouse_clock_bit(pin_read(FREEARDU_MOUSE_DATA_PIN));
}

void mouse_reset(void) {
    q_head = q_tail = q_count = 0;
    ps2_rx_reset(&rx);
    packet_len = 0;
}

static const int mouse_pins[] = { FREEARDU_MOUSE_CLK_PIN, FREEARDU_MOUSE_DATA_PIN };

static int mouse_startup(driver_t *self) {
    (void)self;
    mouse_reset();
    // Enable data reporting; the device starts sending packets after this
    if (ps2_host_send(FREEARDU_MOUSE_CLK_PIN, FREEARDU_MOUSE_DATA_PIN, MOUSE_CMD_ENABLE) != 0) {
        return -1;
    }
    return 0;
}

static void mouse_shutdown(driver_t *self) {
    (void)self;
    mouse_reset();
}

driver_t mouse_driver = {
    "mouse", mouse_pins, 2,
    mouse_startup, mouse_shutdown,
    NULL, DRIVER_STATE_STOPPED
};

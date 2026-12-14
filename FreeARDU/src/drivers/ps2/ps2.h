#ifndef FREEARDU_PS2_H
#define FREEARDU_PS2_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Shared PS/2 protocol: 11-bit frames (start 0, 8 data bits LSB first,
// odd parity, stop 1). Used by the keyboard and the mouse drivers.

// ---- Receiving (device -> host), fed one bit per falling CLK edge
typedef struct {
    uint16_t frame;
    uint8_t  bits;
} ps2_rx_t;

// Returns true when a complete, valid byte was received; the byte goes to *out.
// Frames with a wrong start/stop bit or parity are dropped.
bool ps2_rx_feed(ps2_rx_t *rx, bool data_bit, uint8_t *out);
void ps2_rx_reset(ps2_rx_t *rx);

// ---- Sending (host -> device)
// Builds the 11 bits to send for one byte (bit 0 first).
uint16_t ps2_tx_frame(uint8_t byte);

// Sends one byte to the device on CLK/DATA (pins claimed by the caller).
// Returns 0 when the device acknowledged the frame, negative on timeout.
int ps2_host_send(int clk_pin, int data_pin, uint8_t byte);

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_PS2_H

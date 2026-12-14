#include "ps2.h"
#include "../pin/pin.h"

// Loop count for the busy waits (rough, same calibration as the display code)
#define PS2_WAIT_LIMIT   2000000U
#define PS2_INHIBIT_LOOPS 20000U     // about 100 us or more: clock held low

void ps2_rx_reset(ps2_rx_t *rx) {
    rx->frame = 0;
    rx->bits = 0;
}

bool ps2_rx_feed(ps2_rx_t *rx, bool data_bit, uint8_t *out) {
    rx->frame |= (uint16_t)((data_bit ? 1u : 0u) << rx->bits);
    rx->bits++;
    if (rx->bits < 11) return false;

    uint16_t f = rx->frame;
    ps2_rx_reset(rx);

    bool start_ok = (f & 1u) == 0;
    bool stop_ok = ((f >> 10) & 1u) == 1;
    uint8_t byte = (uint8_t)((f >> 1) & 0xFF);
    bool parity = (f >> 9) & 1u;

    uint8_t ones = 0;
    for (uint8_t i = 0; i < 8; i++) ones += (byte >> i) & 1u;
    bool parity_ok = ((ones + (parity ? 1u : 0u)) & 1u) == 1u;   // odd total

    if (!start_ok || !stop_ok || !parity_ok) return false;
    *out = byte;
    return true;
}

uint16_t ps2_tx_frame(uint8_t byte) {
    uint16_t f = 0;                       // start bit = 0 (bit 0)
    uint8_t ones = 0;
    for (uint8_t i = 0; i < 8; i++) {
        uint8_t bit = (byte >> i) & 1u;
        f |= (uint16_t)bit << (i + 1);
        ones += bit;
    }
    uint8_t parity = (ones % 2 == 0) ? 1u : 0u;   // makes the total odd
    f |= (uint16_t)parity << 9;
    f |= (uint16_t)1u << 10;                      // stop bit
    return f;
}

static void busy(uint32_t loops) {
    for (volatile uint32_t i = 0; i < loops; i++) { }
}

// Waits until the pin reads `level`. Returns false on timeout.
static bool wait_level(int pin, bool level) {
    for (uint32_t i = 0; i < PS2_WAIT_LIMIT; i++) {
        if (pin_read(pin) == level) return true;
    }
    return false;
}

int ps2_host_send(int clk_pin, int data_pin, uint8_t byte) {
    // 1. Inhibit: hold CLK low so the device does not send
    pin_set_output(clk_pin, false);
    busy(PS2_INHIBIT_LOOPS);

    // 2. Request to send: DATA low, then release CLK
    pin_set_output(data_pin, false);
    pin_set_input(clk_pin);

    // 3. The device pulls CLK low and generates the clock for the frame
    if (!wait_level(clk_pin, false)) return -1;
    pin_set_output(data_pin, false);

    uint16_t frame = ps2_tx_frame(byte);
    for (uint8_t i = 0; i < 11; i++) {
        // Data changes while CLK is low; the device samples it on the rising edge
        pin_write(data_pin, (frame >> i) & 1u);
        if (!wait_level(clk_pin, true)) return -2;
        if (!wait_level(clk_pin, false)) return -3;
    }

    // 4. Device acknowledge bit: device pulls DATA low, clock pulse, then release
    pin_set_input(data_pin);
    if (!wait_level(clk_pin, true)) return -4;
    if (!wait_level(clk_pin, false)) return -5;
    if (!wait_level(clk_pin, true)) return -6;
    return 0;
}

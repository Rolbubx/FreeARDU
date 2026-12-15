#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "drivers/driver.h"
#include "drivers/pin/pin.h"
#include "drivers/ps2/ps2.h"
#include "drivers/mouse/mouse.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } else printf("ok   %s\n", #c); } while (0)

// Device -> host byte, with correct framing
static void send_byte(uint8_t b) {
    uint16_t f = ps2_tx_frame(b);
    for (int i = 0; i < 11; i++) mouse_clock_bit((f >> i) & 1u);
}
static void packet(uint8_t a, uint8_t b, uint8_t c) { send_byte(a); send_byte(b); send_byte(c); }

static bool next(mouse_event_t *e) { return mouse_read(e); }

int main(void) {
    // ---- shared PS/2 framing
    for (int b = 0; b < 256; b++) {
        ps2_rx_t rx; ps2_rx_reset(&rx);
        uint8_t out = 0; bool got = false;
        uint16_t f = ps2_tx_frame((uint8_t)b);
        for (int i = 0; i < 11; i++) got = ps2_rx_feed(&rx, (f >> i) & 1u, &out);
        if (!got || out != b) { printf("FAIL roundtrip byte %02X\n", b); fails++; break; }
    }
    CHECK(true);   // roundtrip for all 256 bytes (failure printed above)
    {
        uint16_t f = ps2_tx_frame(0xF4);   // 1111 0100 -> 5 ones: parity bit 0
        CHECK(((f >> 0) & 1) == 0 && ((f >> 9) & 1) == 0 && ((f >> 10) & 1) == 1);
        CHECK(((f >> 1) & 0xFF) == 0xF4);
    }
    {
        ps2_rx_t rx; ps2_rx_reset(&rx); uint8_t o; bool g = false;
        uint16_t f = ps2_tx_frame(0x1C) ^ (1u << 9);   // wrong parity
        for (int i = 0; i < 11; i++) g = ps2_rx_feed(&rx, (f >> i) & 1u, &o);
        CHECK(!g);
    }

    // ---- mouse packets
    mouse_reset();
    mouse_event_t e;
    packet(0x29, 0x05, 0xFD);                 // left button, Y sign, dx +5, dy -3 (PS/2 up-positive)
    CHECK(next(&e) && e.dx == 5 && e.dy == 3 && e.buttons == MOUSE_BUTTON_LEFT);

    packet(0x18, 0xFB, 0x00);                 // x sign + dx byte 0xFB = -5, no buttons
    CHECK(next(&e) && e.dx == -5 && e.dy == 0 && e.buttons == 0);

    packet(0x0E, 0x00, 0x04);                 // middle + right buttons, dy +4 PS/2 -> up on screen = -4
    CHECK(next(&e) && e.buttons == (MOUSE_BUTTON_MIDDLE|MOUSE_BUTTON_RIGHT) && e.dy == -4);

    packet(0x48, 0x01, 0x01);                 // x overflow: packet dropped
    CHECK(!next(&e));

    send_byte(0x01); send_byte(0x02); send_byte(0x03);   // no bit 3 in first byte: out of sync, dropped
    CHECK(!next(&e));
    packet(0x08, 0x01, 0x00);                 // a good packet afterwards
    CHECK(next(&e) && e.dx == 1);

    send_byte(0xFA);                          // ACK mixed in between packets: ignored
    packet(0x08, 0x02, 0x00);
    CHECK(next(&e) && e.dx == 2 && mouse_pending() == 0);

    // queue drops when full
    for (int i = 0; i < 20; i++) packet(0x08, 0x01, 0x00);
    CHECK(mouse_pending() == 16);
    mouse_reset();

    // ---- driver: pins are claimed; with no device the enable command times out
    driver_register(&pin_driver);
    driver_register(&mouse_driver);
    CHECK(driver_start(&mouse_driver) != 0);            // no device answers
    CHECK(mouse_driver.state == DRIVER_STATE_FAILED);
    CHECK(pin_owner(16) == NULL && pin_owner(17) == NULL);   // claims released on failure

    printf("\n%s (%d failure%s)\n", fails ? "FAILED" : "ALL PASSED", fails, fails == 1 ? "" : "s");
    return fails != 0;
}

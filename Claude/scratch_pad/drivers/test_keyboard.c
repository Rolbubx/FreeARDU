#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "drivers/driver.h"
#include "drivers/pin/pin.h"
#include "drivers/keyboard/keyboard.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } else printf("ok   %s\n", #c); } while (0)

// Sends one byte as a PS/2 frame: start, 8 data LSB first, odd parity, stop
static void send_byte(uint8_t b, bool flip_parity) {
    int ones = 0;
    keyboard_clock_bit(false);                 // start
    for (int i = 0; i < 8; i++) { bool bit = (b >> i) & 1; ones += bit; keyboard_clock_bit(bit); }
    bool parity = ((ones % 2) == 0);           // makes the total odd
    if (flip_parity) parity = !parity;
    keyboard_clock_bit(parity);
    keyboard_clock_bit(true);                  // stop
}
static void press(uint8_t sc)   { send_byte(sc, false); }
static void release(uint8_t sc) { send_byte(0xF0, false); send_byte(sc, false); }

static bool next(uint8_t *key, bool *pressed) {
    key_event_t e;
    if (!keyboard_read(&e)) return false;
    *key = e.key; *pressed = e.pressed; return true;
}

int main(void) {
    keyboard_reset();
    uint8_t k; bool p;

    press(0x1C); release(0x1C);                       // 'a'
    CHECK(next(&k,&p) && k=='a' && p);
    CHECK(next(&k,&p) && k=='a' && !p);
    CHECK(!keyboard_read(&(key_event_t){0}));

    press(0x12); press(0x1C); release(0x1C); release(0x12);   // shift + a
    CHECK(next(&k,&p) && k=='A' && p);
    CHECK(next(&k,&p) && k=='A' && !p);
    press(0x1C); CHECK(next(&k,&p) && k=='a');        // shift is released again

    send_byte(0x1C, true); send_byte(0x1C, false);   // first frame bad parity, dropped
    CHECK(keyboard_pending() == 1);                   // only the good one remains
    keyboard_read(&(key_event_t){0});

    // Extended arrow: E0 75 = up
    send_byte(0xE0, false); press(0x75);
    CHECK(next(&k,&p) && k==KEY_UP && p);

    // Enter, backspace, space, escape
    press(0x5A); press(0x66); press(0x29); press(0x76);
    CHECK(next(&k,&p) && k==KEY_ENTER);
    CHECK(next(&k,&p) && k==KEY_BACKSPACE);
    CHECK(next(&k,&p) && k==' ');
    CHECK(next(&k,&p) && k==KEY_ESC);

    // Unmapped code is ignored, queue drops events when full
    press(0x01);
    CHECK(keyboard_pending() == 0);
    for (int i = 0; i < 20; i++) press(0x32);          // 'b' x20, queue holds 16
    CHECK(keyboard_pending() == 16);
    keyboard_reset();
    CHECK(keyboard_pending() == 0);

    // Driver claims its CLK and DATA pins through the pin driver
    driver_register(&pin_driver);
    driver_register(&keyboard_driver);
    CHECK(driver_start(&keyboard_driver) == 0);
    CHECK(pin_owner(14) && strcmp(pin_owner(14), "keyboard") == 0);
    CHECK(pin_owner(15) && strcmp(pin_owner(15), "keyboard") == 0);
    driver_stop(&keyboard_driver);
    CHECK(pin_owner(14) == NULL && pin_owner(15) == NULL);

    printf("\n%s (%d failure%s)\n", fails ? "FAILED" : "ALL PASSED", fails, fails == 1 ? "" : "s");
    return fails != 0;
}

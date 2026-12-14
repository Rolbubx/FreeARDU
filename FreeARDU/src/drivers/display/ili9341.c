#include "display.h"
#include "../pin/pin.h"
#include <stdint.h>
#include <stddef.h>

#define ILI9341_OWNER "ili9341"

static struct {
    int sck, mosi, cs, dc, rst;
} pins;

static void delay_cycles(uint32_t cycles) {
    while (cycles-- != 0) {
        __asm__ volatile ("nop");
    }
}

static void spi_byte(uint8_t value) {
    for (uint8_t bit = 0x80; bit != 0; bit >>= 1) {
        pin_write(pins.mosi, (value & bit) != 0);
        pin_write(pins.sck, true);
        pin_write(pins.sck, false);
    }
}

static void write_command(uint8_t command) {
    pin_write(pins.cs, false);
    pin_write(pins.dc, false);
    spi_byte(command);
    pin_write(pins.cs, true);
}

static void write_data(uint8_t data) {
    pin_write(pins.cs, false);
    pin_write(pins.dc, true);
    spi_byte(data);
    pin_write(pins.cs, true);
}

static void init_panel(void) {
    write_command(0x01);                       // software reset
    delay_cycles(1200000);
    write_command(0x11);                       // sleep out
    delay_cycles(1200000);
    write_command(0x3A); write_data(0x55);     // pixel format: RGB565
    write_command(0x36); write_data(0x48);     // memory access control
    write_command(0xB1); write_data(0x00); write_data(0x1B);
    write_command(0xC0); write_data(0x23);
    write_command(0xC1); write_data(0x10);
    write_command(0xC5); write_data(0x3E); write_data(0x28);
    write_command(0xC7); write_data(0x86);
    write_command(0xE0);
    const uint8_t positive[] = {0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1, 0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00};
    for (size_t i = 0; i < sizeof(positive); i++) write_data(positive[i]);
    write_command(0xE1);
    const uint8_t negative[] = {0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1, 0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F};
    for (size_t i = 0; i < sizeof(negative); i++) write_data(negative[i]);
    write_command(0x29);                       // display on
    delay_cycles(1200000);
}

static int claim(int pin) {
    return pin_claim(pin, ILI9341_OWNER) == 0 ? 0 : -1;
}

static void release_all(void) {
    pin_release(pins.sck, ILI9341_OWNER);
    pin_release(pins.mosi, ILI9341_OWNER);
    pin_release(pins.cs, ILI9341_OWNER);
    pin_release(pins.dc, ILI9341_OWNER);
    pin_release(pins.rst, ILI9341_OWNER);
}

static int ili9341_init(const ScreenDetectionResult *screen) {
    pins.sck  = screen->sckPin;
    pins.mosi = screen->mosiPin;
    pins.cs   = screen->csPin;
    pins.dc   = screen->dcPin;
    pins.rst  = screen->resetPin;

    if (pins.sck < 0 || pins.mosi < 0 || pins.cs < 0 || pins.dc < 0 || pins.rst < 0) {
        return -1;   // detection did not give a full SPI wiring
    }

    if (claim(pins.sck) || claim(pins.mosi) || claim(pins.cs) || claim(pins.dc) || claim(pins.rst)) {
        release_all();
        return -2;
    }

    pin_set_output(pins.cs, true);
    pin_set_output(pins.dc, true);
    pin_set_output(pins.rst, true);
    pin_set_output(pins.sck, false);
    pin_set_output(pins.mosi, false);

    // Hardware reset pulse
    pin_write(pins.rst, false);
    delay_cycles(200000);
    pin_write(pins.rst, true);
    delay_cycles(1200000);

    init_panel();
    return 0;
}

static void ili9341_shutdown(void) {
    pin_write(pins.cs, true);
    release_all();
}

static int ili9341_begin_frame(uint16_t width, uint16_t height) {
    write_command(0x2A);                       // column address set
    write_data(0x00); write_data(0x00);
    write_data((uint8_t)((width - 1) >> 8)); write_data((uint8_t)(width - 1));

    write_command(0x2B);                       // row address set
    write_data(0x00); write_data(0x00);
    write_data((uint8_t)((height - 1) >> 8)); write_data((uint8_t)(height - 1));

    // Memory write: command byte with D/C low, then pixel data with D/C high
    pin_write(pins.cs, false);
    pin_write(pins.dc, false);
    spi_byte(0x2C);
    pin_write(pins.dc, true);
    return 0;
}

static void ili9341_write_pixel(uint16_t rgb565) {
    spi_byte((uint8_t)(rgb565 >> 8));
    spi_byte((uint8_t)rgb565);
}

static void ili9341_end_frame(void) {
    pin_write(pins.cs, true);
}

const display_ops_t ili9341_ops = {
    "ili9341",
    ili9341_init,
    ili9341_shutdown,
    ili9341_begin_frame,
    ili9341_write_pixel,
    ili9341_end_frame
};

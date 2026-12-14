#include "spi_tft.h"
#include "../pin/pin.h"
#include <stddef.h>

// Rough calibration for the bare-metal busy wait (same scale as before)
#define SPI_TFT_CYCLES_PER_MS 200000U

static struct {
    const char *owner;
    int sck, mosi, cs, dc, rst;
} tft;

static void delay_cycles(uint32_t cycles) {
    while (cycles-- != 0) {
        __asm__ volatile ("nop");
    }
}

static int claim(int pin) {
    return pin_claim(pin, tft.owner) == 0 ? 0 : -1;
}

static void release_all(void) {
    if (!tft.owner) return;
    pin_release(tft.sck, tft.owner);
    pin_release(tft.mosi, tft.owner);
    pin_release(tft.cs, tft.owner);
    pin_release(tft.dc, tft.owner);
    pin_release(tft.rst, tft.owner);
    tft.owner = NULL;
}

static void spi_byte(uint8_t value) {
    for (uint8_t bit = 0x80; bit != 0; bit >>= 1) {
        pin_write(tft.mosi, (value & bit) != 0);
        pin_write(tft.sck, true);
        pin_write(tft.sck, false);
    }
}

int spi_tft_open(const char *owner, const ScreenDetectionResult *screen) {
    if (tft.owner) return -3;
    if (screen->sckPin < 0 || screen->mosiPin < 0 || screen->csPin < 0 ||
        screen->dcPin < 0 || screen->resetPin < 0) {
        return -1;   // detection did not give a full SPI wiring
    }

    tft.owner = owner;
    tft.sck  = screen->sckPin;
    tft.mosi = screen->mosiPin;
    tft.cs   = screen->csPin;
    tft.dc   = screen->dcPin;
    tft.rst  = screen->resetPin;

    if (claim(tft.sck) || claim(tft.mosi) || claim(tft.cs) || claim(tft.dc) || claim(tft.rst)) {
        release_all();
        return -2;
    }

    pin_set_output(tft.cs, true);
    pin_set_output(tft.dc, true);
    pin_set_output(tft.rst, true);
    pin_set_output(tft.sck, false);
    pin_set_output(tft.mosi, false);
    return 0;
}

void spi_tft_close(void) {
    if (!tft.owner) return;
    pin_write(tft.cs, true);
    release_all();
}

void spi_tft_hw_reset(void) {
    pin_write(tft.rst, false);
    delay_cycles(200000);
    pin_write(tft.rst, true);
    delay_cycles(1200000);
}

void spi_tft_delay_ms(uint32_t ms) {
    delay_cycles(ms * SPI_TFT_CYCLES_PER_MS);
}

void spi_tft_command(uint8_t cmd) {
    pin_write(tft.cs, false);
    pin_write(tft.dc, false);
    spi_byte(cmd);
    pin_write(tft.cs, true);
}

void spi_tft_data(uint8_t value) {
    pin_write(tft.cs, false);
    pin_write(tft.dc, true);
    spi_byte(value);
    pin_write(tft.cs, true);
}

void spi_tft_begin_ram(uint16_t width, uint16_t height, uint16_t x_off, uint16_t y_off) {
    uint16_t x1 = (uint16_t)(x_off + width - 1);
    uint16_t y1 = (uint16_t)(y_off + height - 1);

    spi_tft_command(0x2A);                         // column address set
    spi_tft_data((uint8_t)(x_off >> 8)); spi_tft_data((uint8_t)x_off);
    spi_tft_data((uint8_t)(x1 >> 8));    spi_tft_data((uint8_t)x1);

    spi_tft_command(0x2B);                         // row address set
    spi_tft_data((uint8_t)(y_off >> 8)); spi_tft_data((uint8_t)y_off);
    spi_tft_data((uint8_t)(y1 >> 8));    spi_tft_data((uint8_t)y1);

    // Memory write: command byte with D/C low, then pixel data with D/C high
    pin_write(tft.cs, false);
    pin_write(tft.dc, false);
    spi_byte(0x2C);
    pin_write(tft.dc, true);
}

void spi_tft_write_pixel(uint16_t rgb565) {
    spi_byte((uint8_t)(rgb565 >> 8));
    spi_byte((uint8_t)rgb565);
}

void spi_tft_end_ram(void) {
    pin_write(tft.cs, true);
}

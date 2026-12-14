#include "display.h"
#include "spi_tft.h"
#include <stdint.h>
#include <stddef.h>

#define ILI9341_OWNER "ili9341"

static void init_panel(void) {
    spi_tft_command(0x01);                     // software reset
    spi_tft_delay_ms(120);
    spi_tft_command(0x11);                     // sleep out
    spi_tft_delay_ms(120);
    spi_tft_command(0x3A); spi_tft_data(0x55); // pixel format: RGB565
    spi_tft_command(0x36); spi_tft_data(0x48); // memory access control
    spi_tft_command(0xB1); spi_tft_data(0x00); spi_tft_data(0x1B);
    spi_tft_command(0xC0); spi_tft_data(0x23);
    spi_tft_command(0xC1); spi_tft_data(0x10);
    spi_tft_command(0xC5); spi_tft_data(0x3E); spi_tft_data(0x28);
    spi_tft_command(0xC7); spi_tft_data(0x86);
    spi_tft_command(0xE0);
    const uint8_t positive[] = {0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1, 0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00};
    for (size_t i = 0; i < sizeof(positive); i++) spi_tft_data(positive[i]);
    spi_tft_command(0xE1);
    const uint8_t negative[] = {0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1, 0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F};
    for (size_t i = 0; i < sizeof(negative); i++) spi_tft_data(negative[i]);
    spi_tft_command(0x29);                     // display on
    spi_tft_delay_ms(120);
}

static int ili9341_init(const ScreenDetectionResult *screen) {
    if (spi_tft_open(ILI9341_OWNER, screen) != 0) return -1;
    spi_tft_hw_reset();
    init_panel();
    return 0;
}

static void ili9341_shutdown(void) {
    spi_tft_close();
}

static int ili9341_begin_frame(uint16_t width, uint16_t height) {
    spi_tft_begin_ram(width, height, 0, 0);
    return 0;
}

const display_ops_t ili9341_ops = {
    "ili9341",
    ili9341_init,
    ili9341_shutdown,
    ili9341_begin_frame,
    spi_tft_write_pixel,
    spi_tft_end_ram
};

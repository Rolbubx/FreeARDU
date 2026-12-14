#include "display.h"
#include "spi_tft.h"
#include "../../infos/infos.h"
#include <stdint.h>
#include <stddef.h>

#define ST7789_OWNER "st7789"

static void init_panel(void) {
    spi_tft_command(0x01);                     // software reset
    spi_tft_delay_ms(150);
    spi_tft_command(0x11);                     // sleep out
    spi_tft_delay_ms(120);
    spi_tft_command(0x3A); spi_tft_data(0x55); // pixel format: RGB565
    spi_tft_delay_ms(10);
    spi_tft_command(0x36); spi_tft_data(FREEARDU_ST7789_MADCTL);
    spi_tft_command(0xB2);                     // porch setting
    spi_tft_data(0x0C); spi_tft_data(0x0C); spi_tft_data(0x00); spi_tft_data(0x33); spi_tft_data(0x33);
    spi_tft_command(0xB7); spi_tft_data(0x35); // gate control
    spi_tft_command(0xBB); spi_tft_data(0x19); // VCOM
    spi_tft_command(0xC0); spi_tft_data(0x2C); // LCM control
    spi_tft_command(0xC2); spi_tft_data(0x01); // VDV/VRH enable
    spi_tft_command(0xC3); spi_tft_data(0x12); // VRH set
    spi_tft_command(0xC4); spi_tft_data(0x20); // VDV set
    spi_tft_command(0xC6); spi_tft_data(0x0F); // frame rate
    spi_tft_command(0xD0); spi_tft_data(0xA4); spi_tft_data(0xA1); // power control
    spi_tft_command(0xE0);                     // positive gamma
    const uint8_t positive[] = {0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23};
    for (size_t i = 0; i < sizeof(positive); i++) spi_tft_data(positive[i]);
    spi_tft_command(0xE1);                     // negative gamma
    const uint8_t negative[] = {0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23};
    for (size_t i = 0; i < sizeof(negative); i++) spi_tft_data(negative[i]);
    spi_tft_command(0x21);                     // display inversion on (most ST7789 panels need it)
    spi_tft_command(0x13);                     // normal display mode
    spi_tft_command(0x29);                     // display on
    spi_tft_delay_ms(100);
}

static int st7789_init(const ScreenDetectionResult *screen) {
    if (spi_tft_open(ST7789_OWNER, screen) != 0) return -1;
    spi_tft_hw_reset();
    init_panel();
    return 0;
}

static void st7789_shutdown(void) {
    spi_tft_close();
}

static int st7789_begin_frame(uint16_t width, uint16_t height) {
    spi_tft_begin_ram(width, height, FREEARDU_ST7789_X_OFFSET, FREEARDU_ST7789_Y_OFFSET);
    return 0;
}

const display_ops_t st7789_ops = {
    "st7789",
    st7789_init,
    st7789_shutdown,
    st7789_begin_frame,
    spi_tft_write_pixel,
    spi_tft_end_ram
};

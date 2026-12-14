#ifndef FREEARDU_SPI_TFT_H
#define FREEARDU_SPI_TFT_H

#include <stdint.h>
#include "../../displaydetector/displaydetector.h"

#ifdef __cplusplus
extern "C" {
#endif

// Shared bit-banged SPI layer for TFT controllers that use the common
// CASET (0x2A) / RASET (0x2B) / RAMWR (0x2C) frame protocol, such as the
// ILI9341 and ST7789. Only one SPI TFT is open at a time.

// Claims SCK/MOSI/CS/DC/RST for `owner` and configures them as outputs.
// Returns 0 on success, -1 if the detected wiring is incomplete, -2 if a
// pin is already claimed by someone else, -3 if a TFT is already open.
int  spi_tft_open(const char *owner, const ScreenDetectionResult *screen);

// Puts CS high and releases the pins.
void spi_tft_close(void);

// Hardware reset pulse on RST.
void spi_tft_hw_reset(void);

// Approximate busy wait, for controller reset and sleep timings.
void spi_tft_delay_ms(uint32_t ms);

// Commands and data (CS is driven per transfer)
void spi_tft_command(uint8_t cmd);
void spi_tft_data(uint8_t value);

// Opens a w x h memory write at (x_off, y_off) and leaves CS low ready for
// pixel data. Pair with spi_tft_write_pixel() and spi_tft_end_ram().
void spi_tft_begin_ram(uint16_t width, uint16_t height, uint16_t x_off, uint16_t y_off);
void spi_tft_write_pixel(uint16_t rgb565);
void spi_tft_end_ram(void);

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_SPI_TFT_H

//
// In this script, you need to define everything that you need (your pins ect)
//

#ifndef FREEARDU_INFOS_H
#define FREEARDU_INFOS_H

#include <stdbool.h>

/*
 * Set to true before the kernel enters its terminal stopping path.
 * A stopping hook may be registered through memory.h.
 */
#ifdef __cplusplus
extern "C" {
#endif
extern volatile bool isKernelStopping;
#ifdef __cplusplus
}
#endif

// Enable or disable printing pixels to UART when no screen is detected
#define FREEARDU_PIXEL_DEBUG_UART true

// A passive GPIO scan cannot reliably identify a display. Configure the
// controller and wiring explicitly instead.
// 0: no display, 1: SPI TFT, 2: parallel TFT
#define FREEARDU_FORCE_SCREEN_TYPE 0

// Simulation mode (set by the mimxrt1060_evk_sim PlatformIO env): no screen
// detection, frames are sent over the UART to tools/sim_window.py
#ifndef FREEARDU_DISPLAY_SIM
#define FREEARDU_DISPLAY_SIM 0
#endif

// Controller used when a SPI TFT is detected:
// 1: ILI9341 (320x240), 2: ST7789 (set the size below to the panel's size)
#define FREEARDU_SPI_CONTROLLER 1

// PS/2 keyboard wiring (GPIO2 pins 14 and 15, free on the EVK header)
#define FREEARDU_KBD_CLK_PIN  14
#define FREEARDU_KBD_DATA_PIN 15

// PS/2 mouse wiring (GPIO1 pins 16 and 17)
// PS/2 lines are open-drain: the board needs pull-ups (about 4.7 kOhm) to 3.3 V
#define FREEARDU_MOUSE_CLK_PIN  16
#define FREEARDU_MOUSE_DATA_PIN 17

// Display size. ILI9341 defaults to 320x240.
#define FREEARDU_DISPLAY_WIDTH  320
#define FREEARDU_DISPLAY_HEIGHT 240

// ST7789 only: memory access control value (0x00 = default orientation) and
// the window offset of the panel inside the controller RAM. Many 240x240 and
// 135x240 modules need a non-zero offset.
#define FREEARDU_ST7789_MADCTL   0x00
#define FREEARDU_ST7789_X_OFFSET 0
#define FREEARDU_ST7789_Y_OFFSET 0

// Hardware Pin Definitions (i.MX RT1060 LPSPI4)
#define LPSPI4_SCK_PIN  13
#define LPSPI4_MOSI_PIN 11
#define LPSPI4_MISO_PIN 12
#define LPSPI4_CS_PIN   10
#define LPSPI4_DC_PIN   9
#define LPSPI4_RST_PIN  8

// version



#define VERSION         "1.0.2"
#define ChangeLog       " Updated Infos.h to include version and build date information."
#define BUILD_DATE      __DATE__


#define TO_STRING(x)    #x
#define STRINGIFY(x)    TO_STRING(x)
#define VERSION_COMPILE STRINGIFY(__GNUC__)


#define END VERSION ChangeLog BUILD_DATE " (GCC " VERSION_COMPILE ")"


#endif //FREEARDU_INFOS_H

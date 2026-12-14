#include "display.h"
#include "../../uart/uartputchar.h"
#include <stdint.h>

// Simulation display (Renode). Each flushed frame goes out over the UART as:
//   "FRAM" | width (u16 LE) | height (u16 LE) | width*height RGB565 pixels
// tools/sim_window.py reads these and shows them in a window on the host.
// Any other UART text is skipped by the host script.

static int sim_init(const ScreenDetectionResult *screen) {
    (void)screen;
    return 0;
}

static void sim_shutdown(void) {
}

static int sim_begin_frame(uint16_t width, uint16_t height) {
    uart_putc('F'); uart_putc('R'); uart_putc('A'); uart_putc('M');
    uart_putc((char)(width & 0xFF));  uart_putc((char)(width >> 8));
    uart_putc((char)(height & 0xFF)); uart_putc((char)(height >> 8));
    return 0;
}

static void sim_write_pixel(uint16_t rgb565) {
    uart_putc((char)(rgb565 >> 8));
    uart_putc((char)rgb565);
}

static void sim_end_frame(void) {
}

const display_ops_t sim_ops = {
    "sim",
    sim_init,
    sim_shutdown,
    sim_begin_frame,
    sim_write_pixel,
    sim_end_frame
};

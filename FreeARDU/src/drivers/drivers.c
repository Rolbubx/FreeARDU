#include "drivers.h"
#include "pin/pin.h"
#include "keyboard/keyboard.h"
#include "mouse/mouse.h"

void drivers_init(void) {
    driver_register(&pin_driver);
    driver_register(&display_driver);
    driver_register(&keyboard_driver);
    driver_register(&mouse_driver);
}

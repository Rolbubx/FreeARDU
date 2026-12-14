#include "drivers.h"
#include "pin/pin.h"

void drivers_init(void) {
    driver_register(&pin_driver);
    driver_register(&display_driver);
}

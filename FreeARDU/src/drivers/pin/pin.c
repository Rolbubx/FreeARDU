#include "pin.h"
#include "../../hardware/gpiobaremetal.h"
#include <stddef.h>

#define PIN_MAX GPIO_PIN_COUNT

static const char *owners[PIN_MAX];

static int streq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static int valid(int pin) {
    return pin >= 0 && pin < PIN_MAX;
}

static int pin_driver_startup(driver_t *self) {
    (void)self;
    gpio_init();
    return 0;
}

static void pin_driver_shutdown(driver_t *self) {
    (void)self;
    for (int i = 0; i < PIN_MAX; i++) owners[i] = NULL;
}

driver_t pin_driver = {
    "pin", NULL, 0,
    pin_driver_startup, pin_driver_shutdown,
    NULL, DRIVER_STATE_STOPPED
};

int pin_claim(int pin, const char *owner) {
    if (!valid(pin) || !owner) return -1;
    if (owners[pin] != NULL && !streq(owners[pin], owner)) return -2;
    owners[pin] = owner;
    return 0;
}

void pin_release(int pin, const char *owner) {
    if (!valid(pin) || !owner) return;
    if (owners[pin] && streq(owners[pin], owner)) owners[pin] = NULL;
}

const char *pin_owner(int pin) {
    return valid(pin) ? owners[pin] : NULL;
}

int pin_set_output(int pin, bool initial_high) {
    if (!valid(pin) || owners[pin] == NULL) return -1;
    gpio_configure_output(pin, initial_high);
    return 0;
}

int pin_set_input(int pin) {
    if (!valid(pin) || owners[pin] == NULL) return -1;
    gpio_configure_input(pin);
    return 0;
}

void pin_write(int pin, bool high) {
    gpio_write(pin, high);
}

bool pin_read(int pin) {
    return gpio_read(pin);
}

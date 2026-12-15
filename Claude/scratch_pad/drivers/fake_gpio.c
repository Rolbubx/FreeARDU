#include <stdio.h>
#include <stdbool.h>
#include "hardware/gpiobaremetal.h"
// Fake GPIO: keeps the level of each pin and records what the wire shows on
// every SCK rising edge (MOSI bit and D/C level), for a fixed test wiring.
#define T_SCK 13
#define T_MOSI 11
#define T_DC 9
static bool level[GPIO_PIN_COUNT];
static int writes;
#define MAX_SAMPLES 4096
static struct { bool mosi, dc; } samples[MAX_SAMPLES];
static int sample_count;
void gpio_init(void) { }
void gpio_configure_output(int pin, bool h) { level[pin] = h; }
void gpio_configure_input(int pin) { (void)pin; }
void gpio_write(int pin, bool high) {
    level[pin] = high; writes++;
    if (pin == T_SCK && high && sample_count < MAX_SAMPLES) {
        samples[sample_count].mosi = level[T_MOSI];
        samples[sample_count].dc = level[T_DC];
        sample_count++;
    }
}
bool gpio_read(int pin) { return level[pin]; }
int gpio_pin_count(void) { return GPIO_PIN_COUNT; }
int wire_samples(void) { return sample_count; }
void wire_reset(void) { sample_count = 0; }
// Byte made of the samples starting at index i; returns it and sets *dc
int wire_byte(int i, bool *dc) {
    int v = 0; *dc = samples[i].dc;
    for (int b = 0; b < 8; b++) v = (v << 1) | (samples[i + b].mosi ? 1 : 0);
    return v;
}

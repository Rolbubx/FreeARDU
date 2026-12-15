#ifndef FREEARDU_CLOCK_H
#define FREEARDU_CLOCK_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Software clock: local time + timezone (UTC offset in minutes), kept
// running from the DWT cycle counter.

typedef struct {
    uint8_t hour, minute, second;
} clock_time_t;

// cpu_hz: cycles per second of the DWT counter
void clock_init(uint32_t cpu_hz);

// Sets the local time and the UTC offset in minutes (e.g. +60 = UTC+1)
void clock_set(uint8_t hour, uint8_t minute, int16_t utc_offset_min);

// Must be called at least every few seconds (the 32-bit cycle counter wraps)
void clock_update(void);

bool         clock_is_set(void);
int16_t      clock_get_offset(void);
clock_time_t clock_now(void);                 // local time
clock_time_t clock_now_utc(void);

// Parses "UTC+2", "+2", "-5", "+5:30", "0"... Returns false if invalid.
bool clock_parse_offset(const char *s, int16_t *out_min);
// Parses "HH:MM" or "HH:MM:SS". Returns false if invalid.
bool clock_parse_time(const char *s, clock_time_t *out);

#ifdef __cplusplus
}
#endif

#endif

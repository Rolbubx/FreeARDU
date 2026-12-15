#include "clock.h"

#define DWT_CYCCNT (*(volatile unsigned int*)0xE0001004)

static uint32_t cyc_per_sec = 600000000u;
static uint32_t last_cyc;
static uint32_t sub_cycles;          // cycles not yet turned into a second
static uint32_t local_secs;          // seconds since local midnight
static int16_t  offset_min;
static bool     is_set;

void clock_init(uint32_t cpu_hz) {
    cyc_per_sec = cpu_hz ? cpu_hz : 1;
    last_cyc = DWT_CYCCNT;
    sub_cycles = 0;
}

void clock_update(void) {
    uint32_t now = DWT_CYCCNT;
    uint32_t d = now - last_cyc;     // wrap-safe
    last_cyc = now;
    sub_cycles += d;
    while (sub_cycles >= cyc_per_sec) {
        sub_cycles -= cyc_per_sec;
        local_secs = (local_secs + 1) % 86400u;
    }
}

void clock_set(uint8_t h, uint8_t m, int16_t off) {
    clock_update();
    local_secs = ((uint32_t)h * 3600u + (uint32_t)m * 60u) % 86400u;
    sub_cycles = 0;
    offset_min = off;
    is_set = true;
}

bool clock_is_set(void) { return is_set; }
int16_t clock_get_offset(void) { return offset_min; }

static clock_time_t to_time(uint32_t s) {
    clock_time_t t;
    t.hour = (uint8_t)(s / 3600u);
    t.minute = (uint8_t)((s / 60u) % 60u);
    t.second = (uint8_t)(s % 60u);
    return t;
}

clock_time_t clock_now(void) {
    clock_update();
    return to_time(local_secs);
}

clock_time_t clock_now_utc(void) {
    clock_update();
    int32_t s = (int32_t)local_secs - (int32_t)offset_min * 60;
    s %= 86400;
    if (s < 0) s += 86400;
    return to_time((uint32_t)s);
}

static bool read_num(const char **p, int *out, int max_digits) {
    int n = 0, digits = 0;
    while (**p >= '0' && **p <= '9' && digits < max_digits) {
        n = n * 10 + (**p - '0');
        (*p)++; digits++;
    }
    *out = n;
    return digits > 0;
}

bool clock_parse_offset(const char *s, int16_t *out_min) {
    while (*s == ' ') s++;
    if ((s[0] == 'U' || s[0] == 'u') && (s[1] == 'T' || s[1] == 't') &&
        (s[2] == 'C' || s[2] == 'c')) s += 3;
    else if ((s[0] == 'G' || s[0] == 'g') && (s[1] == 'M' || s[1] == 'm') &&
             (s[2] == 'T' || s[2] == 't')) s += 3;
    int sign = 1;
    if (*s == '+') s++;
    else if (*s == '-') { sign = -1; s++; }
    int h, m = 0;
    if (!read_num(&s, &h, 2)) {
        // bare "UTC" / "GMT" means offset 0
        *out_min = 0;
        return *s == '\0';
    }
    if (*s == ':') {
        s++;
        if (!read_num(&s, &m, 2)) return false;
    }
    if (*s != '\0' || m > 59) return false;
    int total = h * 60 + m;
    if (total > 14 * 60) return false;
    *out_min = (int16_t)(sign * total);
    return true;
}

bool clock_parse_time(const char *s, clock_time_t *out) {
    while (*s == ' ') s++;
    int h, m, sec = 0;
    if (!read_num(&s, &h, 2) || *s != ':') return false;
    s++;
    if (!read_num(&s, &m, 2)) return false;
    if (*s == ':') {
        s++;
        if (!read_num(&s, &sec, 2)) return false;
    }
    if (*s != '\0' || h > 23 || m > 59 || sec > 59) return false;
    out->hour = (uint8_t)h; out->minute = (uint8_t)m; out->second = (uint8_t)sec;
    return true;
}

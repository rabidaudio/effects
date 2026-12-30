// Audio samples are 24 bits, which we operate on as fixed point 8q24 (8 bits integer, 24 bits fractional).
// We treat audio signals as signed -1 to 1, but the additional 8 bits of resolution allow for storing
// things like pi, which is useful for trig, etc.

#pragma once

#include <stddef.h> // IWYU pragma: export
#include <stdint.h>

// define a no-op sscanf
typedef uint32_t ssize_t;
int sscanf(const char *__restrict, const char *__restrict, ...);

#define FPT_BITS 32
#define FPT_WBITS 8
#include "fptc-lib/src/fptc.h" // IWYU pragma: export

typedef fpt fp8q24_t;

static inline
fp8q24_t fpt_clamp(fp8q24_t value, fp8q24_t min, fp8q24_t max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static inline
int32_t s24_to_s32(uint32_t val) {
    return (int32_t)(((val & 0x00FFFFFF) ^ 0x00800000) - 0x00800000);
}

// to convert a raw, signed 24 bit sample into fp8q24_t, we first must
// expand the signed value to signed 32 and then re-cast
static inline
fp8q24_t sample_to_fpt(uint32_t value) {
    return (fp8q24_t) s24_to_s32(value);
}

// to convert fp8q24_t to a signed 24 bit sample, simply clamp to +/- 1
static inline
uint32_t fpt_to_sample(fp8q24_t value) {
    value = fpt_clamp(value, FPT_MINUS_ONE, FPT_ONE);
    return (uint32_t)value & 0x00FFFFFF;
}

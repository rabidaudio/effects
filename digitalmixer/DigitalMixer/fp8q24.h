// Audio samples are 24 bits, which we operate on as fixed point 8q24 (8 bits integer, 24 bits fractional).
// We treat audio signals as signed -1 to 1, but the additional 8 bits of resolution allow for storing
// things like pi, which is useful for trig, etc.

#pragma once

#include <stdint.h>

#define FPT_BITS 32
#define FPT_WBITS 8
#include "fptc-lib/src/fptc.h"

typedef fpt fp8q24_t;

static inline
fp8q24_t fpt_clamp(fp8q24_t value, fp8q24_t min, fp8q24_t max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

int32_t convert24to32(uint32_t val) {
    val &= 0x00FFFFFF;
    return (int32_t)((val ^ 0x00800000) - 0x00800000);
}

static inline
fp8q24_t sample_to_fpt(uint32_t val) {
    return (fp8q24_t) convert24to32(val);
}

static inline
uint32_t fpt_to_sample(fp8q24_t val) {
    val = fpt_clamp(val, FPT_MINUS_ONE, FPT_ONE);
    return (uint32_t)val & 0x00FFFFFF;
}

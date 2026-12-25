#pragma once

#include "fp8q24.h"

enum FilterType {
    LOW_PASS,
    HIGH_PASS
};

// An efficent 8q24 2nd order IIR filter with adjustable Q and cutoff.
class SecondOrderFilter {
    private:
    FilterType type_;
    fp8q24_t q_;
    fp8q24_t cutoff_;
    // coefficents
    fp8q24_t b0_, b1_, b2_;
    fp8q24_t a0_, a1_, a2_;
    // second order delay line
    fp8q24_t z0_, z1_;
    
    public:
    
    SecondOrderFilter() {
        type_ = LOW_PASS; // default filter type
        setQ(fl2fpt(0.707)); // default Q
        setCutoff(fl2fpt(1000f/48000f)); // default cutoff
        reset();
    }

    SecondOrderFilter(FilterType type, fp8q24_t q, fp8q24_t cutoff) {
        type_ = type;
        setQ(q);
        setCutoff(cutoff);
        reset();
    }

    void setFilterType(FilterType type) {
        type_ = type;
        computeCoefficents();
    }

    void setQ(fp8q24_t q) {
        q_ = q == 0 ? 1 : q; // ensure nonzero
        computeCoefficents();
    }
    
    // NOTE: cutoff is proportional to sample rate, e.g. 100hz/44.1khz 
    void setCutoff(fp8q24_t cutoff) {
        // limit cutoff to > DC and < sampleRate/2
        fp8q24_t minCutoff = 1; // ensure non-zero cutoff
        fp8q24_t maxCutoff = FPT_ONE_HALF; // ensure the cutoff is less than the Nyquist frequency
        cutoff_ = fpt_clamp(cutoff, minCutoff, maxCutoff);
        computeCoefficents();
    }
    
    fp8q24_t process(fp8q24_t x) {
        const fp8q24_t y = fpt_mult(b0_, x) + z0_;
        z0_ = fpt_mult(b1_, x) - fpt_mult(a1_, y) + z1_;
        z1_ = fpt_mult(b2_, x) - fpt_mult(a2_, y);
        return y;
    }
    
    void reset() {
        z0_ = 0;
        z1_ = 0;
    }

    private:
    void computeCoefficents() {
        fp8q24_t omega = FPT_TWO_PI * cutoff_; // w_c=2*pi*f_c
        fp8q24_t alpha = fpt_div(fpt_sin(omega), fpt_mul(FPT_TWO, q_)); // a = sin(w_c) / (2 * Q)
        
        a0_ = FPT_ONE + alpha;
        a1_ = fpt_mult((FPT_ZERO-FPT_TWO), fpt_div(fpt_cos(omega), a0_)); // -2 * cos(w_c) / a0
        a2_ = fpt_div(FPT_ONE-alpha, a0_); // (1 - alpha) / a0
        if (type_ == LOW_PASS) {
            b0_ = fpt_div(FPT_ONE - fpt_cos(omega), fpt_mul(FPT_TWO, a0_)); // (1 - cos(w_c)) / (2 * a0)
            b1_ = fpt_div(FPT_ONE - fpt_cos(omega), a0_); // (1 - cos(w_c)) / a0
            b2_ = b0_;
        } else { // high pass
            b0_ = fpt_div(FPT_ONE + fpt_cos(omega), fpt_mul(FPT_TWO, a0_)); // (1 + cos(w_c)) / (2 * a0)
            b1_ = fpt_mult(FPT_MINUS_ONE, fpt_div(FPT_ONE + fpt_cos(omega), a0_)); // -(1 + cos(w_c)) / a0
            b2_ = b0_;
        }
    }
};
#pragma once

#include "fp8q24.h"

enum FilterType {
    LOW_PASS,
    HIGH_PASS
};

// An efficent 8q24 2nd order IIR filter with adjustable Q and cutoff.
// Uses Direct Form-II Transposed.
// https://ccrma.stanford.edu/~jos/filters/Transposed_Direct_Forms.html
class SecondOrderFilter {
    private:
    FilterType type_;
    fp8q24_t q_;
    fp8q24_t cutoff_;
    // coefficents
    fp8q24_t b0_, b1_, b2_;
    fp8q24_t a1_, a2_;
    // second order delay line
    fp8q24_t z1_, z2_;
    
    public:
    
    SecondOrderFilter() {
        type_ = LOW_PASS; // default filter type
        q_ = fl2fpt(0.707);  // default Q
        cutoff_ = fl2fpt(1000.0f/48000.0f); // default cutoff
        reset();
        computeCoefficents();
    }

    SecondOrderFilter(FilterType type, fp8q24_t q, fp8q24_t cutoff) {
        type_ = type;
        q_ = q;
        cutoff_ = cutoff;
        reset();
        computeCoefficents();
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
        fp8q24_t maxCutoff = FPT_ONE_HALF - 1; // ensure the cutoff is less than the Nyquist frequency
        cutoff_ = fpt_clamp(cutoff, minCutoff, maxCutoff);
        computeCoefficents();
    }
    
    fp8q24_t process(fp8q24_t x) {
        const fp8q24_t y = fpt_mul(b0_, x) + z1_;
        z1_ = fpt_mul(b1_, x) - fpt_mul(a1_, y) + z2_;
        z2_ = fpt_mul(b2_, x) - fpt_mul(a2_, y);
        return y;
    }
    
    void reset() {
        z1_ = 0;
        z2_ = 0;
    }

    private:
    void computeCoefficents() {
        fp8q24_t omega = fpt_mul(FPT_TWO_PI, cutoff_); // w_c=2*pi*f_c
        fp8q24_t alpha = q_ == FPT_TWO ? omega : fpt_div(fpt_sin(omega), fpt_mul(FPT_TWO, q_)); // a = sin(w_c) / (2 * Q)
        
        fp8q24_t a0_ = FPT_ONE + alpha;
        fp8q24_t cosW = fpt_cos(omega);
        fp8q24_t inva0 = fpt_div(FPT_ONE, a0_);
        a1_ = fpt_mul((FPT_ZERO-FPT_TWO), fpt_mul(cosW, inva0)); // -2 * cos(w_c) / a0
        a2_ = fpt_mul(FPT_ONE-alpha, inva0); // (1 - alpha) / a0
        if (type_ == LOW_PASS) {
            fp8q24_t oneminuscosw = FPT_ONE - cosW;
            b0_ = fpt_mul(fpt_mul(oneminuscosw, FPT_ONE_HALF), inva0); // (1 - cos(w_c)) / (2 * a0)
            b1_ = fpt_mul(oneminuscosw, inva0); // (1 - cos(w_c)) / a0
            b2_ = b0_;
        } else { // high pass
            fp8q24_t onepluscosw = FPT_ONE + cosW;
            b0_ = fpt_mul(fpt_mul(FPT_ONE_HALF, onepluscosw), inva0); // (1 + cos(w_c)) / (2 * a0)
            b1_ = -(fpt_mul(onepluscosw, inva0)); // -(1 + cos(w_c)) / a0
            b2_ = b0_;
        }
    }
};

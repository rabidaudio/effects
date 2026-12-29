#pragma once

#include "fp8q24.h"

template <unsigned int DELAY_SAMPLES>
class DelayLine {
    private:
        fp8q24_t buf_[DELAY_SAMPLES];
        unsigned int idx_ = 0;
    
    public:

        void setup() {
            idx_ = 0;
            for (int i = 0; i < DELAY_SAMPLES; i++) {
                buf_[i] = 0;
            }
        }

        fp8q24_t process(fp8q24_t in) {
            if (DELAY_SAMPLES == 0) return in;

            fp8q24_t out = buf_[idx_];
            buf_[idx_] = in;
            idx_++;
            if (idx_ >= DELAY_SAMPLES) idx_ = 0;
            return out;
        }
};

#pragma once

#include "fp8q24.h"
#include "LinkwitzRileyFilter.h"

enum class Mode { BYPASS, NORMAL, TONE };
enum class ToneMode { HIGHPASS_WET, LOWPASS_WET };

#define BLOCK_SIZE 16 // TODO

class Mixer {
    private:
        fp8u24_t mix_ = FPT_ONE;
        bool inverted_ = false;
        Mode mode_ = BYPASS;
        ToneMode toneMode_ = HIGHPASS_WET;
        fp8u24_t cutoff_;

        // TODO: 4th order instead?
        LinkwitzRileyFilter lr_;
        // TODO: is this right??
        DelayLine<2*BLOCK_SIZE> delay_;
    public:

    void setMix(fp8u24_t mix) {
        mix_ = mix;
    }

    void setInverted(bool inverted) {
        inverted_ = inverted;
    }

    void setMode(Mode mode) {
        mode_ = mode;
    }

    void setCutoff(fp8u24_t cutoff) {
        lr_.setCutoff(cutoff);
    }

    void setToneMode(ToneMode tm) {
        toneMode_ = tm;
    }

    void setup() {
        setToneMode(toneMode_);
    }

    void processBlock(fp8u24_t* in, fp8u24_t* send, fp8u24_t* recv, fp8u24_t* out, size_t len) {
        fp8u24_t wet, dry;
        for (size_t i = 0; i < len; i++) {
            switch (mode_) {
                case NORMAL:
                    wet = in[i];
                    dry = in[i];
                    break;
                case TONE:
                    fp8u24_t low = lr_.processLow(in[i]);
                    fp8u24_t high = lr_.processHigh(in[i]);
                    if (toneMode_ == HIGHPASS_WET) {
                        wet = high;
                        dry = low;
                    } else {
                        wet = low;
                        dry = high;
                    }
                    break;
                case BYPASS:
                    dry = in[i];
                    wet = 0;
                    break;
            }
            
            // send the wet to send
            send[i] = wet;
            // send the dry through the delay line
            dry = delay_.process(dry);
            
            // mix the dry and the return
            fp8u24_t r = mode_ == BYPASS ? 0 : recv[i]; // read from recv
            if (inverted_) {
                r = -(r); // invert if phase inversion enabled
            }
            out[i] = fpt_mul(in[i], FP_ONE-mix_) + fpt_mul(r, mix_);
        }
    }

    void cleanup() {

    }
};

#pragma once

#include "fp8q24.h"
#inclide "SecondOrderFilter.h"

enum class Mode { BYPASS, NORMAL, TONE };
enum class ToneMode { HIGHPASS_WET, LOWPASS_WET };


class Mixer {
    private:
        fp8u24_t mix_ = FPT_ONE;
        bool inverted_ = false;
        Mode mode_ = BYPASS;
        ToneMode toneMode_ = HIGHPASS_WET;
        fp8u24_t cutoff_;

        SecondOrderFilter hp_;
        SecondOrderFilter lp_;
        SecondOrderFilter* wetf_;
        SecondOrderFilter* dryf_;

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
        lp_.setCutoff(cutoff);
        hp_.setCutoff(cutoff);
    }

    void setToneMode(ToneMode tm) {
        toneMode_ = tm;
        if (tm == HIGHPASS_WET) {
            wetf_ = &hp_;
            dryf_ = &lp_;
        } else {
            wetf_ = &lp_;
            dryf_ = &hp_;
        }
    }

    void setup() {
        lp_.setFilterType(LOW_PASS);
        hp_.setFilterType(HIGH_PASS);
        // LR filters have a Q=0.5 at the same cutoff for an even magnitude when summed
        hp_.setQ(FPT_ONE_HALF);
        lp_.setQ(FPT_ONE_HALF);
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
                    wet = wetf_->process(in[i]);
                    dry = dryf_->process(in[i]);
                    break;
                case BYPASS:
                    dry = in[i];
                    wet = 0;
                    break;
            }
            
            // send the wet to send
            send[i] = wet;
            
            // mix the delayed and the return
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
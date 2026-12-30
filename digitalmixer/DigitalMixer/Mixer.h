#pragma once

#include "fp8q24.h"
#include "LinkwitzRileyFilter.h"

#define USE_DELAY_LINE 1
#define USE_LR4 0

#if USE_DELAY_LINE

#ifndef AUDIO_BLOCK_SIZE
#define AUDIO_BLOCK_SIZE 512
#endif

#include "DelayLine.h"
#endif // USE_DELAY_LINE

enum class Mode { BYPASS = 1, NORMAL = 2, TONE = 3 };
enum class ToneMode { HIGHPASS_WET = 1, LOWPASS_WET = 2 };

class Mixer {
    private:
        fp8q24_t mix_ = FPT_ONE;
        fp8q24_t vol_ = FPT_ONE;
        bool inverted_ = false;
        Mode mode_ = Mode::BYPASS;
        ToneMode toneMode_ = ToneMode::HIGHPASS_WET;
        fp8q24_t cutoff_;

#if USE_LR4
        LR4Filter lr_;
#else
        LR2Filter lr_;
#endif
    
#if USE_DELAY_LINE
        // TODO: is this right??
        DelayLine<2*AUDIO_BLOCK_SIZE> delay_;
#endif
    public:

    void setMix(fp8q24_t mix) {
        mix_ = mix;
    }

    void setInverted(bool inverted) {
        inverted_ = inverted;
    }

    void setMode(Mode mode) {
        mode_ = mode;
    }

    void setCutoff(fp8q24_t cutoff) {
        lr_.setCutoff(cutoff);
    }

    void setToneMode(ToneMode tm) {
        toneMode_ = tm;
    }
    
    void setVolume(fp8q24_t vol) {
        vol_ = vol;
    }

    void setup() {
        setToneMode(toneMode_);
    }

    void processBlock(fp8q24_t* in, fp8q24_t* send, fp8q24_t* recv, fp8q24_t* out, size_t len) {
        fp8q24_t wet, dry;
        for (size_t i = 0; i < len; i++) {
            switch (mode_) {
                case Mode::NORMAL:
                    wet = in[i];
                    dry = in[i];
                    break;
                case Mode::BYPASS:
                    dry = in[i];
                    wet = 0;
                    break;
                case Mode::TONE:
                    fp8q24_t low = lr_.processLow(in[i]);
                    fp8q24_t high = lr_.processHigh(in[i]);
                    if (toneMode_ == ToneMode::HIGHPASS_WET) {
                        wet = high;
                        dry = low;
                    } else {
                        wet = low;
                        dry = high;
                    }
                    break;
            }
            
            // send the wet to send
            send[i] = wet;
            // send the dry through the delay line
#if USE_DELAY_LINE
            dry = delay_.process(dry);
#endif
            
            // mix the dry and the return
            fp8q24_t r = mode_ == Mode::BYPASS ? 0 : recv[i]; // read from recv
            if (inverted_) {
                r = -(r); // invert if phase inversion enabled
            }
            // TODO: make more efficent
            out[i] = fpt_mul(vol_, fpt_mul(dry, FPT_ONE-mix_) + fpt_mul(r, mix_));
        }
    }

    void cleanup() {

    }
};

/*
  ==============================================================================

    DSP.h
    Created: 22 Dec 2026 9:18:52am
    Author:  Julien

  ==============================================================================
*/

#pragma once

#include <cmath>

class DSP {
    public:
    
        virtual void prepare(double sampleRate, int samplesPerBlock) {};
    
        virtual void processBlock(const float* inbuf, float* sendbuf, const float* recvbuf, float* outbuf, const int len) = 0;
    
        virtual void cleanup() {};
        
        virtual ~DSP() = default;
};

class DelayLine {
    private:
    float* buf_;
    float* blockBuf_;
    unsigned int bufLen_;
    unsigned int blockSize_;
    unsigned int index_ = 0;
    
    public:
    void prepare(int blockSize, int delaySize);
    void release();
    void push(float s);
    float pop();
    float peek();
    
    void pushAll(const float* src, int len);
    const float* popAll(int len);
};

// transfer function (b0 + b1*z^-1 b2*z^-2) / (1 + a1*z^-1 + a2*z^-2)
// https://en.wikipedia.org/wiki/Digital_filter#Direct_form_II

#define PI 3.14159265358979323846

class SecondOrderFilter {
    private:
    float sampleRate_;
    float cutoffHz_;
    float q_;
    bool lowPass_; // set to false for high-pass
    // coefficents
    float b0_, b1_, b2_;
    float a0_, a1_, a2_;
    // second order delay line
    float z0_, z1_;
    
    void computeCoefficents() {
        float omega = 2 * PI * cutoffHz_ / sampleRate_; // w_c=2*pi*f_c
        float alpha = std::sin(omega) / (2.0 * q_); // a = sin(w_c) / (2 * Q)
        
        a0_ = 1.0 + alpha;
        a1_ = -2.0 * cos(omega) / a0_;
        a2_ = (1.0-alpha) / a0_;
        if (lowPass_) {
            b0_ = (1.0 - cos(omega)) / (2.0 * a0_);
            b1_ = (1.0 - cos(omega)) / (1.0 * a0_);
            b2_ = b0_;
        } else { // high pass
            b0_ = (1.0 + cos(omega)) / (2.0 * a0_);
            b1_ = -1 * (1.0 + cos(omega)) / (1.0 * a0_);
            b2_ = b0_;
        }
    }
    
    public:
    SecondOrderFilter(bool lowPass, float q, float cutoffHz) {
        sampleRate_ = 44100.0;
        lowPass_ = lowPass;
        q_ = q;
        setCutoff(cutoffHz);
        reset();
    }
    
    void setSampleRate(double sampleRate) {
        sampleRate_ = sampleRate;
        computeCoefficents();
    }
    
    void setCutoff(float cutoffHz) {
        // limit cutoff to > DC and < sampleRate/2
        float minCutoff = 1e-6;
        float maxCutoff = 0.499 * sampleRate_;
        if (cutoffHz < minCutoff) {
            cutoffHz_ = minCutoff;
        } else if (cutoffHz > maxCutoff) {
            cutoffHz_ = maxCutoff;
        } else {
            cutoffHz_ = cutoffHz;
        }
        computeCoefficents();
    }
    
    float process(float x) {
        const float y = b0_ * x + z0_;
        z0_ = b1_ * x - a1_ * y + z1_;
        z1_ = b2_ * x - a2_ * y;
        return y;
    }
    
    void reset() {
        z0_ = 0.0;
        z1_ = 0.0;
    }
};

enum DelayComputerState { INITIALIZING, MEASURING, MEASURED };

class DelayComputer : public DSP {
    private:
    DelayComputerState state_ = INITIALIZING;
    unsigned int counter_ = 0;
    unsigned int initialDelaySamples_ = 512;
    unsigned int maxDelaySamples_ = 4410; // 100ms at 44.1khz
    float noiseFloor_ = 0;
    unsigned int measuredDelay_ = 0;
    
    public:
    void prepare(double sampleRate, double delaySec, double maxDelay) {
        initialDelaySamples_ = (unsigned int) (delaySec*sampleRate);
        maxDelaySamples_ = (unsigned int) (maxDelay*sampleRate);
        state_ = INITIALIZING;
        counter_ = initialDelaySamples_;
    }
    
    void processBlock(const float* inbuf, float* sendbuf,const float* recvbuf, float* outbuf, const int len) override;
   
    bool isMeasured() {
        return state_ == MEASURED;
    }
    
    unsigned int getMeasuredDelay() {
        return measuredDelay_;
    }
};

enum class Mode { MODE_BYPASS = 1, MODE_NORMAL = 2, MODE_TONE = 3 };

enum ToneMixerDirection {
    HIGH_PASS_WET = 1,
    LOW_PASS_WET = 2
};

class App : public DSP {
    private:
    DelayComputer delayComputer_ = DelayComputer();
    DelayLine delayLine_;
    
    // common params
    float mix_ = 0.5;
    bool invert_ = false;
    Mode mode_ = Mode::MODE_BYPASS;
    
    // tone mode params
    float cutoffHz_ = 100.0;
    SecondOrderFilter lp_, hp_;
    ToneMixerDirection toneDirection_ = HIGH_PASS_WET;
    SecondOrderFilter* wetfilter_;
    SecondOrderFilter* dryfilter_;
    
    public:
    
    // our filters are 2nd order Linkwitz-Riley filters, thus Q=0.5
    // https://en.wikipedia.org/wiki/Linkwitz%E2%80%93Riley_filter
    App() : lp_(true, 0.5, 100.0), hp_(false, 0.5, 100.0) {}
    
    void prepare(double sampleRate, int samplesPerBlock) override;
    
    void processBlock(const float* inbuf, float* sendbuf,const float* recvbuf, float* outbuf, const int len) override;
    
    void cleanup() override;
    
    void setMix(float mix) {
        mix_ = mix;
    }
    
    float getMix() {
        return mix_;
    }
    
    void setInvert(bool invert) {
        invert_ = invert;
    }
    
    bool getInvert() {
        return invert_;
    }
    
    void setMode(Mode mode) {
        mode_ = mode;
    }
    
    Mode getMode() {
        return mode_;
    }
    
    void setCutoff(float cutoffHz) {
        cutoffHz_ = cutoffHz;
        lp_.setCutoff(cutoffHz);
        hp_.setCutoff(cutoffHz);
    }
    
    bool getCutoff() {
        return cutoffHz_;
    }
    
    void setToneDirection(ToneMixerDirection dir) {
        toneDirection_ = dir;
        switch (toneDirection_) {
            case HIGH_PASS_WET:
                wetfilter_ = &hp_;
                dryfilter_ = &lp_;
                break;
            case LOW_PASS_WET:
                wetfilter_ = &lp_;
                dryfilter_ = &hp_;
        }
    }
    
    ToneMixerDirection getToneDirection() {
        return toneDirection_;
    }
};

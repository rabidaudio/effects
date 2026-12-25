/*
  ==============================================================================

    DSP.cpp
    Created: 22 Dec 2026 9:18:52am
    Author:  Julien

  ==============================================================================
*/

#include "DSP.h"

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <cstring>

void DelayComputer::processBlock(const float* inbuf, float* sendbuf, const float* recvbuf, float* outbuf, const int len) {
    for (int i = 0; i < len; i++) {
        outbuf[i] = 0; // mute output
        // we need to switch inside the loop because the state could change within the block
        switch (state_) {
            case MEASURED:
                sendbuf[i] = 0;
                break;
            case INITIALIZING:
                if (--counter_ == 0) {
                    // measure noise floor
                    float noise = abs(recvbuf[i]);
                    if (noise > noiseFloor_) {
                        noiseFloor_ = noise;
                    }
                    
                    sendbuf[i] = 1.0; // send an impulse
                    state_ = MEASURING;
                    counter_ = 0;
                } else {
                    sendbuf[i] = 0; // waiting
                }
                break;
            case MEASURING:
                sendbuf[i] = 0;
                // wait for a signal to exceed half max value from the floor
                // TODO: this may need tuning
                float threshold = ((1.0 - noiseFloor_) / 2.0) + noiseFloor_;
                float signal = abs(recvbuf[i]);
                counter_++;
                if (signal > threshold) {
                    measuredDelay_ = counter_;
                    state_ = MEASURED;
                } else if (counter_ >= maxDelaySamples_) {
                    // give up on measuring, just use the block size
                    measuredDelay_ = len;
                    state_ = MEASURED;
                }
                break;
        }
    }
}

void DelayLine::prepare(int blockSize, int delaySize) {
    bufLen_ = delaySize;
    buf_ = (float*) malloc(delaySize*sizeof(float));
    assert(buf_ != NULL);
    blockSize_ = blockSize;
    blockBuf_ = (float*) malloc(blockSize*sizeof(float));
    assert(blockBuf_ != NULL);
    index_ = 0;
}

void DelayLine::push(float s) {
    buf_[index_++] = s;
    if (index_ >= bufLen_) {
        index_ = 0;
    }
}

float DelayLine::pop() {
    float v = buf_[index_];
    if (++index_ >= bufLen_) {
        index_ = 0;
    }
    return v;
}

float DelayLine::peek() {
    return buf_[index_];
}

void DelayLine::pushAll(const float* src, int len) {
    assert(len <= blockSize_);
    if (len <= 0) return;
    unsigned int remainingSpace = bufLen_ - index_;

    // copy into remaining space
    unsigned int n = len < remainingSpace ? len : remainingSpace;
    memcpy(buf_ + index_, src, n);
    index_ += n;
    if (index_ >= bufLen_) {
        index_ = 0;
    }
    // copy what's left
    return pushAll(src + n, len - n);
}

const float* DelayLine::popAll(int len) {
    assert(len <= blockSize_);
    unsigned int remainingSpace = bufLen_ - index_;
    
    // if the requested length is contiguous in buf, just return it
    if (len <= remainingSpace) {
        float* p = buf_ + index_;
        index_ += len;
        return p;
    }
    // otherwise, we'll copy this next block into blockBuf_ and return that instead
    memcpy(blockBuf_, buf_ + index_, remainingSpace);
    index_ = 0;
    unsigned int rem = len - remainingSpace;
    memcpy(blockBuf_ + remainingSpace, buf_ + index_, rem);
    index_ += rem;
    return blockBuf_;
}

void DelayLine::release() {
    if (buf_ != NULL)
        free(buf_);
    if (blockBuf_ != NULL)
        free(blockBuf_);
}


void App::prepare(double sampleRate, int samplesPerBlock) {
    delayComputer_.prepare(sampleRate, sampleRate * (double)samplesPerBlock, 100.0 /*ms*/);
    hp_.setSampleRate(sampleRate);
    lp_.setSampleRate(sampleRate);
    hp_.setCutoff(cutoffHz_);
    lp_.setCutoff(cutoffHz_);
    setToneDirection(toneDirection_);
    delayLine_.prepare(samplesPerBlock, 2*samplesPerBlock);
}

//#include <iostream>
//#include <random>
//
//float getRandomFloat(float min, float max) {
//    // Seed the generator once using hardware entropy
//    static std::random_device rd;
//    static std::mt19937 gen(rd());
//    
//    // Define the range [min, max)
//    std::uniform_real_distribution<float> dist(min, max);
//    return dist(gen);
//}

void App::processBlock(const float* inbuf, float* sendbuf, const float* recvbuf, float* outbuf, const int len) {
    const bool useDelayLine = false;
    
//    if (useDelayLine) {
//        // delay processing for a bit while we determine the delay
//        if (!delayComputer_.isMeasured()) {
//            delayComputer_.processBlock(inbuf, sendbuf, recvbuf, outbuf, len);
//            if (delayComputer_.isMeasured()) {
//                // if it just finished this block, set up the delay line
//                delayLine_.prepare(len, delayComputer_.getMeasuredDelay());
//            }
//            return;
//        }
//    }
    
    // otherwise run implementation
    float wet, dry;
    for (int i = 0; i < len; i++) {
        
        switch (mode_) {
            case Mode::MODE_NORMAL:
                wet = inbuf[i];
                dry = inbuf[i];
                break;
            case Mode::MODE_TONE:
                wet = wetfilter_->process(inbuf[i]);
                dry = dryfilter_->process(inbuf[i]);
                break;
            case Mode::MODE_BYPASS:
                dry = inbuf[i];
                wet = 0.0;
                break;
        }
        
        // send the dry into the delay
        float delayedIn;
        
        if (useDelayLine) {
            delayLine_.push(dry);
            delayedIn = delayLine_.pop(); // read in (delayed)
        } else {
            delayedIn = inbuf[i];
        }
        
        // send the wet to send
        sendbuf[i] = wet;
        
        // mix the delayed and the return
        float recv = 0;
        if (mode_ != Mode::MODE_BYPASS) {
            recv = recvbuf[i]; // read from recv
            if (invert_) {
                recv = -1*recv; // invert if phase inversion enabled
            }
        }
        outbuf[i] = delayedIn*(1.0-mix_) + recv*mix_;
    }
}

void App::cleanup() {
    delayLine_.release();
}

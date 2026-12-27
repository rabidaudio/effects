#include "fp8q24.h"

#define SAMPLE_RATE 48000 // Hz

fp8q24_t mixer_adc_to_fpt(uint32_t adcSample) {
    // convert 12-bit adc to a cutoff frequency representing 10Hz to 10kHz
    // this is 3 decades
    // here floating point is okay because reading the controls and updating
    // the settings is much lower priority than the audio and will be interrupted
    float decade = (float)adcSample * 3.0 / (float) 4095;
    float freq = pow(10, decade);
    float ratio = freq / (float) SAMPLE_RATE;
    return fl2fpt(ratio);
}

int main(){
    // configure clocks
        // internal RC or external crystal -> PPL1
        // PPL1 -> 160MHz (max 200MHz)
        // System clock: PPL1
        // REFO1: PPL1 scaled to 24.576MHz (used to drive Codec at 48KHz sample rate)
        // Fast and Normal peripherals are automatically 1/2 and 1/4 system clock,
        // puting SPI at 80MHz
    // configure pin mappings
        // unlock
        // map inputs to peripherals
        // map peripherals to outputs
        // re-lock
    // configure hardware
        // SPI1, SPI2 in Audio Mode, I2S, Client, 24bit
        // ADC TBD
        // GPIOs TBD
        // Timer?
    // configure DMA
        // incoming
            // Peripheral to memory
            // Fixed to Block
            // 4*BLOCK_SIZE bytes per trigger
            // 1 byte per count
            // continuous?
        // outgoing
            // Memory to peripheral
            // Block to fixed
            
        // use Null Data Write mode?
        // ping pong mode?
        // Bit Manipulation -- automatic fp conversion?
            // {[DMABUF XOR DMAINV] AND ~DMACLR} OR DMASET
        // 13.5.4 Cascaded Operation (SPI Duplex Servicing) ?
        // DMA completion interrupt:
            // run audio processing code
            
    // enable codec
    // configure codec (via SPI3)
        // Codec master mode, 512 fs
        // 24bit I2S
        // oversampling
        // inversion (doesn't need to be done in software....)
        // de-emphasis @ 48khz mode

    // DMA: load audio data in to registers of given block size (16? ~.3ms, 64? ~1ms),
    // interrupt handler when full to run audio process block

    // timer to trigger ADC and GPIO reads
    // Alternatively: read at start of process block (with DMA configured to load from ADC)

    // TODO: how to avoid partial writes when reconfiguring params? ping pong of config values?

    while(1) {
        
    }

    return 0;
}

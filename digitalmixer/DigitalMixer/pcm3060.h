#pragma once

#include <xc.h>

// handle resets
// differential output
// CSEL2=1 (use same clock for ADC and DAC)
// M/S 2 = 0b010 (master mode @ 512fs)
// FMT2 = 0b00 (I2S)
// DMF = 0b01 (48khz deemph)
// DMC=1 (enable demph)
// CSEL1=0 (use same clock for ADC and DAC)
// M/S 1 = 0b010 (master mode @ 512fs)
// FMT1 = 0b00 (I2S)

#define AUDIO_MODE_SLAVE 0b000
#define AUDIO_MODE_MASTER_768 0b001
#define AUDIO_MODE_MASTER_512 0b010
#define AUDIO_MODE_MASTER_384 0b011
#define AUDIO_MODE_MASTER_256 0b100
#define AUDIO_MODE_MASTER_192 0b101
#define AUDIO_MODE_MASTER_128 0b110

#define AUDIO_FMT_I2S 0b00
#define AUDIO_FMT_24L 0b01
#define AUDIO_FMT_24R 0b10
#define AUDIO_FMT_16R 0b11

#define DEEMPH_FREQ_44_1 0b00
#define DEEMPH_FREQ_48 0b01
#define DEEMPH_FREQ_32 0b11

// This class configures the PCM3060 via 3-wire SPI.
// Writes are blocking. Configuration changes outside of
// attenuation/mute should not be set after enable is called.
// https://www.ti.com/lit/ds/symlink/pcm3060.pdf
class PCM3060 {
    private:
        uint8_t reg40_ = 0;
        uint8_t reg43_ = 0;
        uint8_t reg44_ = 0;
        uint8_t reg45_ = 0;
        uint8_t reg48_ = 0;
        uint8_t reg49_ = 0;

    public:

    void configureDAC(
        uint8_t mode, uint8_t fmt, bool altClk,
        bool extraOversample, bool inverted,
        bool softFilter, uint8_t deemphFreq, bool deemphEnabled
    ) {
        reg43_ = (altClk << 7) |
            (mode << 4) |
            (fmt << 0);
        reg44_ = (extraOversample << 6) |
            (inverted << 2);
        reg45_ = (softFilter << 7) |
            (deemphFreq << 5) |
            (deemphEnabled << 4);
        setRegister(0x43, reg43_);
        setRegister(0x44, reg44_);
        setRegister(0x45, reg45_);
    }

    void configureADC(
        uint8_t mode, uint8_t fmt, bool altClk,
        bool bypassHPF, bool inverted
    ) {
        reg48_ = (altClk << 7) |
            (mode << 4) |
            (fmt << 0);
        reg49_ = (bypassHPF << 3) |
            (inverted << 2);
        setRegister(0x48, reg48_);
        setRegister(0x49, reg49_);
    }

    // set ADPSV=0 and DAPSV=0 (disable power mode), beginning normal operation
    void enable() {
        uint8_t data = (1 << 7) | /* keep the mode as previously configured */
            (0 << 6) | /* reset the system, restarting the clocks */
            (0 << 5) | /* start adc */
            (0 << 4) | /* start dac */
            reg40_;
        setRegister(0x40, data);
    }

    void disable() {
        uint8_t data = (1 << 7) | /* keep the mode as previously configured */
            (0 << 6) | /* reset the system, restarting the clocks */
            (1 << 5) | /* stop adc */
            (1 << 4) | /* stop dac */
            reg40_;
        setRegister(0x40, data);
    }

    // 255=0db, steps down in 0.5db increments. mute <=54
    void setDACAttenuationLeft(uint8_t level) {
        setRegister(0x41, level);
    }

    void setDACAttenuationRight(uint8_t level) {
        setRegister(0x42, level);
    }

    // 255=+20db, 215=unity
    void setADCAttenuationLeft(uint8_t level) {
        setRegister(0x46, level);
    }

    void setADCAttenuationRight(uint8_t level) {
        setRegister(0x47, level);
    }

    void setMuting(bool muteADCL, bool muteADCR, bool muteDACL, bool muteDACR) {
        setRegister(0x49, reg49_ | (muteADCL << 1) | (muteADCR << 0));
        setRegister(0x44, reg44_ | (muteDACL << 1) | (muteDACR << 0));
    }

    void muteAll() {
        setMuting(true, true, true, true);
    }

    void unmuteAll() {
        setMuting(false, false, false, false);
    }

    private:
    void setRegister(uint8_t reg, uint8_t value) {
        // 16 bit words. 0b0 + 7bit address + 8bit data
        uint16_t data = ((uint16_t)(reg & 0x7F) << 8) | (uint16_t) value;
        while (SPI2STATbits.SPIBUSY); // wait for SPI ready
        SPI2BUF = data; // write 
        while (SPI2STATbits.SPITBF); // wait for transmit to complete
    }
};

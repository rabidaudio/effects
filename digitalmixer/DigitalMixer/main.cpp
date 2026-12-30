#include <xc.h>      // dsPIC33AK128MC102 device registers
#include <stdint.h>  // uint32_t

#include <math.h>

#include "fp8q24.h"

#define SAMPLE_RATE 48000 // Hz
#define AUDIO_BLOCK_SIZE 32

#define EXTERNAL_OSC 0

// NOTE: could pre-compute for 16k...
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

void configureClocks();
void configurePins();

int main() {
    configureClocks();
    configurePins();

    // configure hardware
        // SPI1, SPI2
            // Audio Mode, I2S, Client, 24bit
        // ADC
            // AD1CON -- set up ADC1
            // AD1CHxCON -- configure channel, map to pin
            // disble ADC2
        // Timer?
    // configure pin mappings (PPS is for digital only)
        // unlock
        // map inputs to peripherals
            // pin# -> periph bit (RPINRx)
            // RPINR10: SPI1
            // RPINR11: SPI2
            // RPINR15: SPI3
        // map peripherals to outputs
            // periph num -> pin bit (RPORx)
            // REFO -- refclk01
            // PWMx LED control ?
            // SPI
        // re-lock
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

void configureClocks() {
    // internal RC or external crystal -> PPL1
    // PPL1 -> 160MHz (max 200MHz)
    // System clock: PPL1
    // REFO1: PPL1 scaled to 24.576MHz (used to drive Codec at 48KHz sample rate)
    // Fast and Normal peripherals are automatically 1/2 and 1/4 system clock,
    // puting SPI at 80MHz

#ifdef EXTERNAL_OSC
    OSCCFGbits.POSCMD = 0; // external osc mode = EC
    OSCCTRLbits.POSCEN = 0b01; // enable external crystal
    OSCCFGbits.POSCIOFNC = 0; // free up OSCO to be GPIO
    
    // wait for external clock ready
    while (!OSCCTRLbits.POSCRDY);
#else
    OSCCTRLbits.FRCEN = 1; // internal 8MHz RC
    OSCCFGbits.POSCMD = 0b11; // external osc = disabled
    OSCCTRLbits.POSCEN = 0; // POSCEN for crystal
#endif // EXTERNAL_OSC

    OSCCTRLbits.BFRCEN = 1; // enable backup RC
    OSCCTRLbits.PLL1EN = 1; // enable PLL1

    //Enable PLL clock generator
    PLL1CONbits.ON = 1;
    // PLL1CONbits.OE = 0; // not exposed for some reason....
    PLL1CONbits.SIDL = 0; // keep operating in idle (since used for system clock)
    //configure backup oscillator in case of failure
    PLL1CONbits.BOSC = 0b0010; // backup clock source = BFRC
    PLL1CONbits.FSCMEN = 1; //enable fail safe
    //configure PLL values
    PLL1DIVbits.PLLFBDIV = 100; //Feedback Divider
    PLL1DIVbits.PLLPRE = 1; //Reference Clock Divider
    PLL1DIVbits.POSTDIV1 = 5; //Post Divider #1
    PLL1DIVbits.POSTDIV2 = 1; //Post Divider #2
    // PLL Fout = Fin*FBDIV / (PLLPRE * POSTDIV1 * POSTDIV2)
    // PLL Fout = 8M*100/(1*5*1) =160MHz
    // Update and wait until complete: Input and Feedback Divider
    PLL1CONbits.PLLSWEN = 1;
    while (PLL1CONbits.PLLSWEN == 1);
    // Update and wait until complete: PLL Output Divider
    PLL1CONbits.FOUTSWEN = 1;
    while (PLL1CONbits.FOUTSWEN);
    //select clock switching clock source
#ifdef EXTERNAL_OSC
    PLL1CONbits.NOSC = 3; // clock source = POSC - Primary crystal oscillator (4-32 MHz)
#else
    PLL1CONbits.NOSC = 1; // clock source = FRC - Internal 8 MHz RC oscillator
#endif // EXTERNAL_OSC
    // Update and wait until complete: clock switch
    PLL1CONbits.OSWEN = 1;
    while (PLL1CONbits.OSWEN);
    // wait for PLL1 ready
    while (!(OSCCTRLbits.PLL1RDY && PLL1CONbits.CLKRDY));

    // Set CLK1 (system clock) to use PPL1
    CLK1CONbits.ON = 1;
    CLK1CONbits.OE = 1; // TODO: should output be enabled?
    CLK1CONbits.BOSC = 2; // backup oscilator: BFRC
    CLK1CONbits.FSCMEN = 1; //enable fail safe
    CLK1DIVbits.INTDIV = 0; // no prescaler
    CLK1DIVbits.FRACDIV = 0; // no fractional divide
    // Fdiv = Fin / 2*(INTDIV+(FRCDIV/512))
    // Update and wait until complete: divide factors
    CLK1CONbits.DIVSWEN = 1;
    while (CLK1CONbits.DIVSWEN);
    
    //enable clock switching
    CLK1CONbits.NOSC = 5; // clock source: PLL
    // Update and wait until complete: clock switch
    CLK1CONbits.OSWEN = 1;
    while (CLK1CONbits.OSWEN);
    // wait for clock ready
    while(!CLK1CONbits.CLKRDY);

    // Set CLK12 (REFO1) to 512*audio_sample_rate (48kHz) = 24.576MHz
    CLK12CONbits.ON = 1;
    CLK12CONbits.OE = 1; // will send to codec
    CLK12DIVbits.INTDIV = 0; // no prescaler
    CLK12DIVbits.FRACDIV = 0; // no fractional divide
    // Fdiv = Fin / 2*(INTDIV+(FRCDIV/512))
    //      = 160M / (2*(3 + (131/512))) => 24.5710857828 (e=0.02%)
    // Update and wait until complete: divide factors
    CLK12CONbits.DIVSWEN = 1;
    while (CLK12CONbits.DIVSWEN);

    while(!CLK12CONbits.CLKRDY); // wait for clock ready
}

void configurePins() {
    // TRISx input or output
    // ANSELx analog or digital
        // 4 analog inputs, use AD1AN0, AD1AN1, AD1AN4, AD1AN5
            // mix, effect, vol, expr

    // It is recommended to make the pin an output and drive to zero (TRISx = 0,LATx = 0) prior to
    // making the I/O pin an input (TRISx = 1); this will help in discharging the parasitic capacitance internal
    // to the I/O pin.
    TRISA = 0;
    LATA = 0;
    TRISB = 0;
    LATB = 0;
    ANSELA = 0;
    ANSELB = 0;

    // Analog pins
    // mix=AD1AN0=RA2
    TRISAbits.TRISA2 = 1; // input
    ANSELAbits.ANSELA2 = 1; // analog
    // effect=AD1AN1=RA4
    TRISAbits.TRISA4 = 1;
    ANSELAbits.ANSELA4 = 1;
    // vol=AD1AN4=RB1
    TRISBbits.TRISB1 = 1;
    ANSELBbits.ANSELB1 = 1;
    // expr=AD1AN5=RB3
    TRISBbits.TRISB3 = 1;
    ANSELBbits.ANSELB3 = 1;

    // TODO: digital GPIOs
}

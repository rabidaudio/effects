#include <xc.h>      // device registers

#include "fp8q24.h"

#define SAMPLE_RATE 48000 // Hz
#define AUDIO_BLOCK_SIZE 32 // TODO: what is a good value?

// Are we using an external crystal oscillator or internal FRC ?
#define EXTERNAL_OSC 0

#ifndef DEBUG
#define DEBUG 1
#endif

// NOTE: LED pins are shared with debugging pins
#define LEDS_ENABLED !(DEBUG)

#include "pcm3060.h"
#include "Mixer.h"

// NOTE: could pre-compute for 16k...
// unified memory bus, just declare LUTs with const
// fp8q24_t mixer_adc_to_fpt(uint32_t adcSample) {
//     // convert 12-bit adc to a cutoff frequency representing 10Hz to 10kHz
//     // this is 3 decades
//     // here floating point is okay because reading the controls and updating
//     // the settings is much lower priority than the audio and will be interrupted
//     float decade = (float)adcSample * 3.0 / (float) 4095;
//     float freq = pow(10, decade);
//     float ratio = freq / (float) SAMPLE_RATE;
//     return fl2fpt(ratio);
// }

// left channel, then right channel. 24bit signed integer samples
#define AUDIO_BUF_SIZE (AUDIO_BLOCK_SIZE*2) // TODO: x2 for double buffer?
volatile uint32_t audioInBuffer[AUDIO_BUF_SIZE];
volatile uint32_t audioOutBuffer[AUDIO_BUF_SIZE];

PCM3060 codec;
Mixer mixer;

void configureClocks();
void configurePins();
void configureSPI();
void configureADC();
void configurePinMappings();
void configureDMA();
void configureCodec();

int main() {
    configureClocks();
    configurePins();
    configureSPI();
    configureADC();
    // Timer?
    configurePinMappings();
    // configureDMA();

    mixer.setup();
    // read inputs and initial configure mixer

    // configureCodec();

    // timer to trigger ADC and GPIO reads
    // Alternatively: read at start of process block (with DMA configured to load from ADC)

    // TODO: measure ADC sample time
    // TODO: measure filter coefficent compute time
    // TODO: measure audio block compute time (populate in buffers with random data, then switch)
    // can perform these in loops, toggling output pin, and measure frequency

    // TODO: how to safely update mixer configuration without partial writes?
    // particularly with slow filter coefficent computation
    // expose filter coefficent set function
    //      e.g. `static void computeCoefficents(FilterType type, fp8q24_t q, fp8q24_t cutoff, fp8q24_t* out)`
    // create struct for all settings and double buffer

    while(1) {
        
    }

    return 0;
}

// TODO: invoke from DMA block complete interrupt
void onAudioBlockReady() {
    // TODO: disable interrupts
    // TODO: make any DMA changes to prepare for the next block

    // TODO: update mixer configuration

    // convert samples to fixed point
    for (size_t i = 0; i < AUDIO_BUF_SIZE; i++) {
        audioInBuffer[i] = s24_to_s32(audioInBuffer[i]);
    }
    fp8q24_t* inbuf = (fp8q24_t*) audioInBuffer + 0; // left in
    fp8q24_t* recvbuf = (fp8q24_t*) audioInBuffer + AUDIO_BLOCK_SIZE; // right in
    fp8q24_t* sendbuf = (fp8q24_t*) audioOutBuffer + 0; // left out
    fp8q24_t* outbuf = (fp8q24_t*) audioOutBuffer + AUDIO_BLOCK_SIZE; // left out

    mixer.processBlock(inbuf, sendbuf, recvbuf, outbuf, AUDIO_BLOCK_SIZE);

    // convert samples back to i24
    for (size_t i = 0; i < AUDIO_BUF_SIZE; i++) {
        audioOutBuffer[i] = (uint32_t) fpt_clamp(audioOutBuffer[i], FPT_MINUS_ONE, FPT_ONE);
    }

    // TODO: reenable interrupts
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

    // digital GPIOs
#if LEDS_ENABLED
    // if non-debug build, set RA0 and RA1 as outputs
    TRISAbits.TRISA0 = 0; // out
    TRISAbits.TRISA1 = 0; // out
#endif
    // bypass switch(in) = RA3
    TRISAbits.TRISA3 = 1; // in
    // phase invert sw (in) = RB0
    TRISBbits.TRISB0 = 1; // in
    // expression pedal detect (in) = RB2
    TRISBbits.TRISB2 = 1; // in
    // mode sw (in) = RB4
    TRISBbits.TRISB4 = 1; // in
}

void configureSPI() {
    ///// SPI1 = audio codec

    // TODO: disable interrupts
    SPI1CON1bits.ON = 0; // disble before configuring
    SPI1CON1 = 0; // reset
    SPI1BRG = 0; // reset
    SPI1BUF = 0; // clear the receive buffer. NOTE: SPIxBUF is a shared address for tx and rx buffers
    SPI1CON1bits.ENHBUF = 0; // disable enhanced mode (FIFO is only 4 bytes? useless)
    // TODO: if using interrupts (e.g. for DMA), some ceremony must be followed here.
    // see data sheet page 1033-1034
        // SPI1IMSKbits.SPIRBFEN = 1; 
        // _SPI1RXIE = 1; 
    SPI1STATbits.SPIROV = 0; // clear the overflow
    SPI1CON1bits.AUDEN = 1; // enable audio mode
    // audio mode = I2S
    SPI1CON1bits.AUDMOD = 0b00;
    SPI1CON1bits.FRMPOL = 0;
    SPI1CON1bits.CKP = 1;
    SPI1CON1bits.AUDMONO = 0; // stereo mode
    SPI1CON1bits.MSTEN = 0; // client mode
    // SPI1CON1bits.DISSDI = 1; // keep FIFO empty until DMA enabled. TODO set to zero after DMA ready
    // 24-bit mode:
    SPI1CON1bits.MODE16 = 1;
    SPI1CON1bits.MODE32 = 1;

    SPI1CON1bits.ON = 1; // enable


    ///// SPI2 = codec config

    // SPI is 16bit words: 0b0 + 7bit address + 8bit data. Max speed 25MHz
    SPI2CON1bits.ON = 0; // disble before configuring
    SPI2CON1 = 0; // reset
    SPI2BRG = 0; // reset
    SPI2BUF = 0; // clear the receive buffer. NOTE: SPIxBUF is a shared address for tx and rx buffers
    // Clock source: Standard speed peripheral clock (syclk/2 = 80MHz)
    SPI2CON1bits.MCLKEN = 0; // could switch to 1 for CLK9 for more control
    SPI2BRG = 39; // F_SPICLK / (2 * (SPIxBRG+1)) = 1MHz
    SPI2CON1bits.ENHBUF = 0;
    SPI2STATbits.SPIROV = 0; // clear the overflow
    // 16 bit mode
    SPI2CON1bits.MODE16 = 1;
    SPI2CON1bits.MODE32 = 0;
    SPI2CON1bits.CKP = 0; // clock active high
    SPI2CON1bits.CKE = 0; // transmit on clock rising edge
    SPI2CON1bits.DISSDI = 1; // input pin not used, there's no response from the codec
    SPI2CON1bits.FRMEN = 0; // disable frame mode
    SPI2CON1bits.MSSEN = 1; // let the module drive ~SS
    SPI2CON1bits.FRMPOL = 0; // active low

    SPI2CON1bits.ON = 1; // enable
}

void configureADC() {
    // ADC runs on CLK6

    // configure mode
    // in oversampling mode, TRG1SRC starts the inital conversion,
    // and TRG2SRC handles the subsequent conversions
    // ACCNUM samples will be accumulated, then ADnCHxIF interupt
    // ACCBURST disables all other conversions until oversampling complete
    
    AD1CONbits.ON = 0; // disable

    // NOTE: void pointer here is a hack to avoid type issues. All registers are
    // the same despite being different structs
    const void* channels[4] = { 
        (void*) &AD1CH0CONbits,
        (void*) &AD1CH1CONbits, 
        (void*) &AD1CH2CONbits,
        (void*) &AD1CH3CONbits };
    // mix=AD1AN0=RA2
    // effect=AD1AN1=RA4
    // vol=AD1AN4=RB1
    // expr=AD1AN5=RB3 // NOTE: only trigger AN5 when expression pedal detected
    const uint8_t pins[4] = { 0, 1, 4, 5 };
    for (size_t i = 0; i < 4; i++) {
        AD1CH0CONBITS* bits = (AD1CH0CONBITS*) channels[i];

        bits->MODE = 0b11; // oversampling mode
        bits->ACCNUM = 0b11; // 256 samples, 16bit result
        bits->ACCBRST = 1; // burst mode, get through all the conversions
        bits->TRG1SRC = 0b00001; // triggered when ADnSWTRG is set
        bits->TRG2SRC = 0b00010; // back-to-back
        bits->DIFF = 0; // single-ended mode (unsigned results)
        bits->NINSEL = 0; // single-ended (negative pin=gnd)
        bits->CMPMOD = 0; // comparator disabled
        bits->PINSEL = pins[i];
        bits->SAMC = 0b011; // sampling time (6.5 TADs = 81nS)
    }

    AD1CONbits.MODE = 2; // run?? referenced in sample code and header but not register description...

    // TODO: if all channels are triggered simultaneously, will it step through in order
    // or always execute the highest priority channel?
    // Gemini says they will queue. No mention in the data sheet. Diagram seems to suggest otherwise...
    // TODO: is possible, switch to TRIG1SRC = 0b11 where it is automatic, and use dma/interrupts to capture

    AD1CONbits.ON = 1; // enable
    while(AD1CONbits.ADRDY == 0);
}

void configurePinMappings() {
    // configure pin mappings (PPS is for digital only)
    
    RPCONbits.IOLOCK = 0; // unlock pin assignments

    // SPI1: SCK(in)=BCLK=RC3=RP36, SS(in)=LRCLK=RC4=RP37, SDI(in)=RD0=RP49, SDO(out)=RC0=RP33
    RPINR10bits.SCK1R = 36;
    RPINR10bits.SS1R = 37;
    RPINR10bits.SDI1R = 49;
    RPOR8bits.RP33R = _RPOUT_SDO1;

    // SPI2: SCK(out)=RD1(out)=RP50, MOSI(out)=RD2=RP51, SS(out)=RD3=RP52
    RPOR12bits.RP50R = _RPOUT_SCK2;
    RPOR12bits.RP51R = _RPOUT_SDO2;
    RPOR12bits.RP52R = _RPOUT_SS2;
    
    // REFO1=RC2=RP35(out)
    RPOR8bits.RP35R = _RPOUT_REFO1;

    RPCONbits.IOLOCK = 1; // write assignments and re-lock
}

void configureDMA() {
    // NOTE: hardware ping-pong mode would be ideal but there are bugs; confirm it
    // works first or use software double-buffering
    // https://ww1.microchip.com/downloads/aemDocuments/documents/MCU16/ProductDocuments/Errata/dsPIC33AK128MC106-Family-Silicon-Errata-and-Data-Sheet-Clarification-DS80001139.pdf

    // ping-pong mode operates in fixed pairs of channels (0+1, 2+3, etc),
    // each one re-enabling the other after transfer

    // instead of ping-pong mode, could make buffers and DMA transfer 2x as long, and use the 
    // complete and half-way interrupts to tell which half of the buffer is safe to operate on.
    // Or at the start of each interrupt, just flip new DMA addresses.

    DMACONbits.ON = 0; // disable
    DMACONbits.PRIORITY = 0; // fixed priority, always give priority to lowest channel
    // TODO: set limits of DMA addresses appropriately
    // DMAHIGH=0x5000;
    // DMALOW=0x0000;

    // ch1=audio Rx
    DMA0SRC = (uint32_t) &SPI1BUF; // read from SPI register
    DMA0DST = (uint32_t) &audioInBuffer; // write to audio buffer
    DMA0CNT = AUDIO_BLOCK_SIZE * 2; // repeat block-size times
    DMA0CHbits.SAMODE = 0; // do not increment source address
    DMA0CHbits.DAMODE = 1; // do increment dest address
    DMA0CHbits.TRMODE = 0b01; // repeated one-shot mode (repeats every CNT triggers)
    DMA0CHbits.RELOADS = 0; // do not reload src address (static anyway)
    DMA0CHbits.RELOADD = 1; // re-load the destination address at restart
    // .PPEN = 1; // enable ping-pong mode
    DMA0CHbits.SIZE = 0b10; // 32-bit transfers
    // TODO: interrupt on complete
    // DMA0CHbits.DONEEN=1
    DMA0SEL = 0x06; // SPI1RX

    DMA0CHbits.CHEN = 1; // enable channel

    // ch3=audio Tx
    DMA3SRC = (uint32_t) &audioOutBuffer; // read from audio buffer
    DMA3DST = (uint32_t) &SPI1BUF; // write to SPI register
    DMA3CNT = AUDIO_BLOCK_SIZE * 2; // repeat block-size times
    DMA3CHbits.SAMODE = 1; // do increment source address
    DMA3CHbits.DAMODE = 0; // do not increment dest address
    DMA3CHbits.TRMODE = 0b01; // repeated one-shot mode (repeats every CNT triggers)
    DMA3CHbits.RELOADS = 1; //  re-load the src address at restart
    DMA3CHbits.RELOADD = 0; // do not reload dest address (static anyway)
    // .PPEN = 1; // enable ping-pong mode
    DMA3CHbits.SIZE = 0b10; // 32-bit transfers
    DMA3SEL = 0x06; // SPI1RX

    DMA3CHbits.CHEN = 1; // enable channel

    // TODO: bit manipulation -- automatic fp conversion?
    // {[DMABUF XOR DMAINV] AND ~DMACLR} OR DMASET
    // (int32_t)(((val & 0x00FFFFFF) ^ 0x00800000) - 0x00800000)

    // ch4=ADC ??

    DMACONbits.ON = 1; // enable DMA
}

void configureCodec() {
    // run codec in host mode, with syncronized clocks (CLK1), at 512x fs
    // i2s mode with fs=48kHz
    codec.configureDAC(AUDIO_MODE_MASTER_512, AUDIO_FMT_I2S, true,
        false, false, false, DEEMPH_FREQ_48, true);
    codec.configureADC(AUDIO_MODE_MASTER_512, AUDIO_FMT_I2S, false, false, false);
    codec.enable();
}

#include "samd21.h"


#define NUM_SAMPLES   2000
#define BUF_SAMPLES   2048          // padded to a whole number of flash rows (4096 bytes)
#define DATA_ADDR     0x00030000UL  // reserved flash area for samples (must be row-aligned)
#define PAGE_SIZE     64            // SAMD21 flash page = 64 bytes
#define ROW_SIZE      256           // erase unit = 1 row = 4 pages

static uint16_t buf[BUF_SAMPLES] __attribute__((aligned(4)));
// Erase one 256-byte row. addr must be row-aligned.
static void flash_erase_row(uint32_t addr)
{
    NVMCTRL->ADDR.reg = addr / 2;   // ADDR takes a 16-bit word address
    NVMCTRL->CTRLA.reg = NVMCTRL_CTRLA_CMDEX_KEY | NVMCTRL_CTRLA_CMD_ER;
    while (!NVMCTRL->INTFLAG.bit.READY) {};
}
// Write len bytes (multiple of PAGE_SIZE) to erased flash at addr (page-aligned).
static void flash_write(uint32_t addr, const uint32_t *src, uint32_t len)
{
    volatile uint32_t *dst = (volatile uint32_t *) addr;
 
    for (uint32_t done = 0; done < len; done += PAGE_SIZE) {
        // clear the page buffer
        NVMCTRL->CTRLA.reg = NVMCTRL_CTRLA_CMDEX_KEY | NVMCTRL_CTRLA_CMD_PBC;
        while (!NVMCTRL->INTFLAG.bit.READY) {};
 
        // fill page buffer with 32-bit writes (8-bit writes are not allowed)
        for (uint32_t i = 0; i < PAGE_SIZE / 4; i++) {
            *dst++ = *src++;
        }
 
        // commit the page (address comes from the last page-buffer write)
        NVMCTRL->CTRLA.reg = NVMCTRL_CTRLA_CMDEX_KEY | NVMCTRL_CTRLA_CMD_WP;
        while (!NVMCTRL->INTFLAG.bit.READY) {};
    }
}

void adc_init(void){
    //set adc clock
    PM->APBCMASK.reg |= PM_APBCMASK_ADC;

    //set gen clock
    GCLK->CLKCTRL.reg = GCLK_CLKCTRL_CLKEN | GCLK_CLKCTRL_GEN_GCLK0 | GCLK_CLKCTRL_ID_ADC;
    while (GCLK->STATUS.bit.SYNCBUSY) {};

    //load calibration
    uint32_t bias = (*((uint32_t *) ADC_FUSES_BIASCAL_ADDR) & ADC_FUSES_BIASCAL_Msk) >> ADC_FUSES_BIASCAL_Pos;
    uint32_t linearity = (*((uint32_t *) ADC_FUSES_LINEARITY_0_ADDR) & ADC_FUSES_LINEARITY_0_Msk) >> ADC_FUSES_LINEARITY_0_Pos;
    linearity |= ((*((uint32_t *) ADC_FUSES_LINEARITY_1_ADDR) & ADC_FUSES_LINEARITY_1_Msk) >> ADC_FUSES_LINEARITY_1_Pos) << 5;
    while (ADC->STATUS.bit.SYNCBUSY) {};
    /* Write the calibration data. */
    ADC->CALIB.reg = ADC_CALIB_BIAS_CAL(bias) | ADC_CALIB_LINEARITY_CAL(linearity);
    while (ADC->STATUS.bit.SYNCBUSY) {};

    //config measurement params
    ADC->REFCTRL.reg = ADC_REFCTRL_REFSEL_INTVCC1; // 1/2 vcc reference voltage (1.65V)
    ADC->AVGCTRL.reg = ADC_AVGCTRL_SAMPLENUM_1; // 1 sample (as opposed to summing/averaging samples)

        /*12 bit resolution | adc clock prescaler div 32 -> 48mHz/32 = 1.5mHz*/
    ADC->CTRLB.reg = ADC_CTRLB_RESSEL_12BIT | ADC_CTRLB_PRESCALER_DIV32;
    while (ADC->STATUS.bit.SYNCBUSY) {};

    //config pin
        /*input gain = 1/2 | negative compare = gnd | positive compare = AIN17 (PA09)*/
    ADC->INPUTCTRL.reg = ADC_INPUTCTRL_GAIN_DIV2 | ADC_INPUTCTRL_MUXNEG_GND | ADC_INPUTCTRL_MUXPOS_PIN17;
    while (ADC->STATUS.bit.SYNCBUSY) {};
    
    PORT->Group[0].PINCFG[9].bit.PMUXEN = 0x1; //pin PA09 -> enable peripheral multiplexer
    PORT->Group[0].PMUX[4].bit.PMUXO = PORT_PMUX_PMUXO_B_Val; //set pin PA09 adc function (Group 0 -> PA), (PMUX[4] -> pin #8/9, PMUXO -> odd)

    //enable adc
    ADC->CTRLA.bit.ENABLE = 0x1;
    while (ADC->STATUS.bit.SYNCBUSY) {}; // wait for enable to complete

}
uint16_t adc_read(void){
    //enable software trigger
    ADC->SWTRIG.bit.START = 0x1;
    while(!ADC->INTFLAG.bit.RESRDY) {}; //wait until ready

    ADC->INTFLAG.bit.RESRDY = 0x1; //clear ready flag

    return ADC->RESULT.reg;
}


int main(){

    // red LED on PA10: output, off
    PORT->Group[0].DIRSET.reg = PORT_PA10;
    PORT->Group[0].OUTCLR.reg = PORT_PA10;
 
    adc_init();
    adc_read(); //throwaway reading

    for (int i = 0; i < NUM_SAMPLES; i++) {
        buf[i] = adc_read();
    }
 
    // save to flash
    uint32_t bytes = BUF_SAMPLES * sizeof(uint16_t);
    for (uint32_t off = 0; off < bytes; off += ROW_SIZE) {
        flash_erase_row(DATA_ADDR + off);
    }
    flash_write(DATA_ADDR, (const uint32_t *) buf, bytes);
 
    // done: LED on, then idle (don't rewrite flash in a loop)
    PORT->Group[0].OUTSET.reg = PORT_PA10;
    while (1) {};
}
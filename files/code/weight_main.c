#include "mcc_generated_files/system/system.h"
#include <stdint.h>

#ifndef _XTAL_FREQ
#define _XTAL_FREQ 64000000UL      /* must match the MCC clock setting */
#endif

/* ---------------- user settings ---------------- */
#define AMP_OUT_CHANNEL  ADC_CHANNEL_ANA0   /* RA0 */
#define NUM_SAMPLES      16                 /* power of 2 */
#define SW_GAIN          8                  /* software gain: DAC steps per ADC count.
                                               Raise it if the scope trace barely moves,
                                               lower it if the trace clips. */
/* ------------------------------------------------ */

static uint16_t read_amp_avg(void)
{
    uint32_t sum = 0;
    ADC_ChannelSelect(AMP_OUT_CHANNEL);
    for (uint8_t i = 0; i < NUM_SAMPLES; i++) {
        ADC_ConversionStart();
        while (!ADC_IsConversionDone()) { }
        sum += ADC_ConversionResultGet();
    }
    return (uint16_t)(sum / NUM_SAMPLES);
}

int main(void)
{
    SYSTEM_Initialize();

    __delay_ms(500);                        /* let the amp settle */
    uint16_t zero = read_amp_avg();         /* no-load reference */

    while (1) {
        /* re-zero on SW1 press (active low) */
        if (TARE_BTN_GetValue() == 0) {
            __delay_ms(20);
            if (TARE_BTN_GetValue() == 0) {
                zero = read_amp_avg();
                while (TARE_BTN_GetValue() == 0) { }

                /* confirm the tare: blink D1 three times */
                for (uint8_t i = 0; i < 3; i++) {
                    DEBUG_LED_SetHigh();
                    __delay_ms(150);
                    DEBUG_LED_SetLow();
                    __delay_ms(150);
                }
            }
        }

        uint16_t raw = read_amp_avg();
        int32_t out = 128 + ((int32_t)raw - (int32_t)zero) * SW_GAIN;
        if (out < 0)   out = 0;
        if (out > 255) out = 255;

        /* 8-bit DAC output on RA2 (WEIGHT_LEVEL).
           If your generated dac1.h has a write function, you can use that instead. */
        DAC1DATL = (uint8_t)out;

    }
}

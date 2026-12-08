---
title: "Appendix: Source Code"
---

# Appendix: Source Code

This page prints the complete final program of each board. What the programs do, the process diagrams and the messages between the boards are explained on the [Software](../07-Software%20Proposal.md) page.

| Board | Written by | File | Lines |
|---|---|---|:-:|
| Hub (Reminder & Alerts) | Taylor Callo | [hub_main.c](../files/code/hub_main.c) | 298 |
| Weight Sensing board | Natalia Castillo-Diaz | [weight_main.c](../files/code/weight_main.c) | 63 |
| Cap / Lid Sensing board | Arya Padiyar | [cap_lid_main.c](../files/code/cap_lid_main.c) | 351 |
| Storage Environment board | Sam Kholmuminov | [environment_main.c](../files/code/environment_main.c) | 683 |

## Hub (Reminder & Alerts)

**Written by:** Taylor Callo · **File:** [hub_main.c](../files/code/hub_main.c)

Built as an MCC project in MPLAB X; this file replaces the generated `main.c`.

```c
/*
 * TC Hub board (Team 102, Medication Guardian) - Hub application (original v1)
 * PIC18F57Q43 Curiosity Nano, XC8, MPLAB X (MCC project: keep MCC's files,
 * replace main.c with this file, do NOT add #pragma config lines)
 *
 * The hub reads the teammates' boards over the three 8-pin ribbon headers,
 * decides what is going on, and alerts the user (speaker tone + alert LED).
 * No real-time clock (stretch goal): dose timing is done in software.
 *
 * ---------------- Ribbon pinout (from the TC Hub PCB) ----------------
 *   J1 Weight board         J2 Cap/Lid board        J3 Environment board
 *   1 DOSE_READY_A RD0 out  1 DOSE_READY_B RD5 out  1 -
 *   2 DOSE_REMOVED RD1 in   2 LID_OPEN     RD6 in   2 TEMP_ALERT  RE1 in
 *   3 WEIGHT_FAULT RD2 in   3 LID_FAULT    RD7 in   3 LIGHT_ALERT RE2 in
 *   4 TARE_REQ     RD3 out  4 -                     4 -
 *   5 HEARTBEAT_A  RD4 in   5 HEARTBEAT_B  RE0 in   5 HEARTBEAT_D RF2 in
 *   6 WEIGHT_LEVEL RA0 an   6 -                     6 TEMP_LEVEL  RA1 an
 *   7 -                     7 -                     7 -
 *   8 GND                   8 GND                   8 GND
 *   (an = analog input through the R20/C20 and R21/C21 filters)
 *   CONFIRM the in/out directions against your team connection table.
 *
 * ---------------- Local I/O ----------------
 *   LEDs   : RA3 Ready, RA4 Taken, RA5 Error, RF3 Debug (+ Nano LED0)
 *   Buttons: RB0 SW1 Take Dose, RB1 SW2 Set/Mode, RF0 SW3 Debug (0 = pressed)
 *   Speaker: RC2 (to LM386)      Alert LED: RC5 (Q1 gate -> D7)
 *
 * ---------------- Behavior ----------------
 *   IDLE     : Debug LED heartbeat. Dose becomes due every DOSE_INTERVAL_S,
 *              or immediately when SW1 is pressed (demo).
 *   DOSE DUE : Ready LED + alert LED on, DOSE_READY_A/B high, reminder beep
 *              every REMIND_EVERY_S. Taken when the weight board reports
 *              DOSE_REMOVED, or when SW1 is pressed.
 *   TAKEN    : Taken LED on for TAKEN_SHOW_S, confirmation chirp, back to IDLE.
 *   FAULT    : any of WEIGHT_FAULT, LID_FAULT, TEMP_ALERT, LIGHT_ALERT
 *              (or a missing heartbeat / high temperature, if enabled):
 *              Error LED on, alert LED flashes, warning beep every 3 s.
 *   SW2      : sends a 200 ms TARE_REQ pulse to the weight board.
 *   Hold SW3 : RIBBON TEST mode (for the checkoff): outputs toggle at 2 Hz,
 *              LEDs mirror the inputs (Ready = DOSE_REMOVED, Taken = LID_OPEN,
 *              Error = any fault input, Debug = any heartbeat input).
 */

#include "mcc_generated_files/system/system.h"
#include <stdint.h>
#include <stdbool.h>

/* ======================= Settings ======================= */
#define DOSE_INTERVAL_S      60    /* demo dose period (no RTC)                */
#define REMIND_EVERY_S       5     /* reminder beep period while a dose is due */
#define TAKEN_SHOW_S         5     /* how long the Taken LED stays on          */

#define USE_TEAM_INPUTS      1     /* 0 = ignore ribbon inputs (testing alone) */
#define INPUTS_ACTIVE_HIGH   1     /* 1 = teammates' signals are active-high   */
#define CHECK_HEARTBEATS     0     /* 1 = fault if a board's heartbeat stops   */
#define HEARTBEAT_TIMEOUT_S  3
#define TEMP_LIMIT_COUNTS    4095  /* 12-bit ADC counts; lower it to enable a  */
                                   /* high-temperature fault from TEMP_LEVEL   */

/* ======================= Pin helpers ======================= */
#define RAW_IN(bit)   (INPUTS_ACTIVE_HIGH ? (bit) : !(bit))
#define TEAM_IN(bit)  (USE_TEAM_INPUTS ? RAW_IN(bit) : 0)

#define DOSE_REMOVED()  TEAM_IN(PORTDbits.RD1)
#define WEIGHT_FAULT()  TEAM_IN(PORTDbits.RD2)
#define HB_A()          TEAM_IN(PORTDbits.RD4)
#define LID_OPEN()      TEAM_IN(PORTDbits.RD6)
#define LID_FAULT()     TEAM_IN(PORTDbits.RD7)
#define HB_B()          TEAM_IN(PORTEbits.RE0)
#define TEMP_ALERT()    TEAM_IN(PORTEbits.RE1)
#define LIGHT_ALERT()   TEAM_IN(PORTEbits.RE2)
#define HB_D()          TEAM_IN(PORTFbits.RF2)

#define DOSE_READY_A    LATDbits.LATD0
#define TARE_REQ        LATDbits.LATD3
#define DOSE_READY_B    LATDbits.LATD5

#define LED_READY       LATAbits.LATA3
#define LED_TAKEN       LATAbits.LATA4
#define LED_ERROR       LATAbits.LATA5
#define LED_DEBUG       LATFbits.LATF3
#define SPEAKER         LATCbits.LATC2
#define ALERT_LED       LATCbits.LATC5

#define SW1()  (PORTBbits.RB0 == 0)
#define SW2()  (PORTBbits.RB1 == 0)
#define SW3()  (PORTFbits.RF0 == 0)

#define ADC_CH_WEIGHT  0x00   /* RA0 = ANA0 */
#define ADC_CH_TEMP    0x01   /* RA1 = ANA1 */

/* ======================= Init ======================= */
static void pins_init(void)
{
    /* Local outputs: RA3-RA5 LEDs, RF3 LED, RC2 speaker, RC5 alert gate */
    ANSELA &= ~0x38;  LATA &= ~0x38;  TRISA &= ~0x38;
    ANSELF &= ~0x08;  LATF &= ~0x08;  TRISF &= ~0x08;
    ANSELC &= ~0x24;  LATC &= ~0x24;  TRISC &= ~0x24;

    /* Buttons: RB0, RB1, RF0 digital inputs (external 10k pull-ups) */
    ANSELB &= ~0x03;  TRISB |= 0x03;
    ANSELF &= ~0x01;  TRISF |= 0x01;

    /* Port D ribbon pins: RD0, RD3, RD5 outputs; RD1, RD2, RD4, RD6, RD7 inputs */
    ANSELD = 0x00;
    LATD  &= ~0x29;
    TRISD  = 0xD6;   /* 1101 0110 */

    /* RE0-RE2 and RF2 ribbon inputs */
    ANSELE &= ~0x07;  TRISE |= 0x07;
    ANSELF &= ~0x04;  TRISF |= 0x04;

    /* RA0, RA1 analog inputs (WEIGHT_LEVEL, TEMP_LEVEL) */
    ANSELA |= 0x03;   TRISA |= 0x03;
}

static void adc_init(void)
{
    ADREF  = 0x00;   /* reference = VDD / VSS (0-3.3 V)       */
    ADACQL = 20;     /* acquisition time                      */
    ADACQH = 0;
    ADCON0 = 0x94;   /* ON, FRC clock, right-justified result */
}

static uint16_t adc_read(uint8_t channel)
{
    ADPCH = channel;
    ADCON0 |= 0x01;                /* GO */
    while (ADCON0 & 0x01) { }      /* wait for conversion */
    return ((uint16_t)ADRESH << 8) | ADRESL;   /* 0-4095 */
}

/* ======================= Sound ======================= */
static void beep_1k(uint16_t ms)
{
    for (uint16_t i = 0; i < ms; i++)
    {
        SPEAKER = 1; __delay_us(500);
        SPEAKER = 0; __delay_us(500);
    }
}

static void beep_2k(uint16_t ms)
{
    for (uint16_t i = 0; i < 2 * ms; i++)
    {
        SPEAKER = 1; __delay_us(250);
        SPEAKER = 0; __delay_us(250);
    }
}

static void chirp_ok(void)      { beep_2k(60); __delay_ms(60); beep_2k(60); }
static void chirp_warning(void) { beep_2k(150); __delay_ms(100); beep_2k(150); }

/* ======================= Ribbon test (hold SW3) ======================= */
static void ribbon_test(void)
{
    uint8_t t = 0;
    beep_1k(80);
    while (SW3())
    {
        bool phase = (t < 25);                 /* 2 Hz toggle (50 x 10 ms) */
        DOSE_READY_A = phase;
        DOSE_READY_B = phase;
        TARE_REQ     = phase;

        LED_READY = RAW_IN(PORTDbits.RD1);                          /* DOSE_REMOVED */
        LED_TAKEN = RAW_IN(PORTDbits.RD6);                          /* LID_OPEN     */
        LED_ERROR = RAW_IN(PORTDbits.RD2) || RAW_IN(PORTDbits.RD7) ||
                    RAW_IN(PORTEbits.RE1) || RAW_IN(PORTEbits.RE2);
        LED_DEBUG = RAW_IN(PORTDbits.RD4) || RAW_IN(PORTEbits.RE0) ||
                    RAW_IN(PORTFbits.RF2);                          /* heartbeats   */

        t = (t + 1) % 50;
        __delay_ms(10);
    }
    DOSE_READY_A = 0; DOSE_READY_B = 0; TARE_REQ = 0;
    LED_READY = 0; LED_TAKEN = 0; LED_ERROR = 0; LED_DEBUG = 0;
}

/* ======================= Main ======================= */
typedef enum { ST_IDLE, ST_DOSE_DUE, ST_TAKEN } state_t;

void main(void)
{
    SYSTEM_Initialize();
    pins_init();
    adc_init();

    state_t  state = ST_IDLE;
    uint8_t  tick = 0;                  /* 10 ms ticks, 0-99 */
    uint16_t seconds_in_state = 0;
    bool sw1_prev = false, sw2_prev = false;

    uint16_t weight_counts = 0, temp_counts = 0;   /* watch these in the debugger */

    bool hb_prev_a = false, hb_prev_b = false, hb_prev_d = false;
    uint8_t hb_age_a = 0, hb_age_b = 0, hb_age_d = 0;   /* seconds since last edge */

    chirp_ok();   /* power-on sound */

    while (1)
    {
        /* ---------- Buttons (press = edge from released to pressed) ---------- */
        bool sw1 = SW1(), sw2 = SW2();
        bool sw1_pressed = sw1 && !sw1_prev;
        bool sw2_pressed = sw2 && !sw2_prev;
        sw1_prev = sw1; sw2_prev = sw2;

        if (SW3()) { ribbon_test(); continue; }

        if (sw2_pressed)                      /* Set/Mode: tare the scale */
        {
            TARE_REQ = 1; beep_1k(50); __delay_ms(150); TARE_REQ = 0;
        }

        /* ---------- Heartbeat edge tracking ---------- */
        bool a = HB_A(), b = HB_B(), d = HB_D();
        if (a != hb_prev_a) { hb_age_a = 0; hb_prev_a = a; }
        if (b != hb_prev_b) { hb_age_b = 0; hb_prev_b = b; }
        if (d != hb_prev_d) { hb_age_d = 0; hb_prev_d = d; }

        bool hb_missing = CHECK_HEARTBEATS &&
            (hb_age_a > HEARTBEAT_TIMEOUT_S || hb_age_b > HEARTBEAT_TIMEOUT_S ||
             hb_age_d > HEARTBEAT_TIMEOUT_S);

        /* ---------- Faults ---------- */
        bool fault = WEIGHT_FAULT() || LID_FAULT() || TEMP_ALERT() || LIGHT_ALERT() ||
                     hb_missing || (temp_counts > TEMP_LIMIT_COUNTS);

        /* ---------- State machine ---------- */
        switch (state)
        {
        case ST_IDLE:
            DOSE_READY_A = 0; DOSE_READY_B = 0;
            LED_READY = 0; LED_TAKEN = 0;
            if (sw1_pressed || seconds_in_state >= DOSE_INTERVAL_S)
            {
                state = ST_DOSE_DUE; seconds_in_state = 0;
                beep_1k(200);
            }
            break;

        case ST_DOSE_DUE:
            DOSE_READY_A = 1; DOSE_READY_B = 1;
            LED_READY = 1;
            if (DOSE_REMOVED() || sw1_pressed)
            {
                state = ST_TAKEN; seconds_in_state = 0;
                LED_READY = 0; DOSE_READY_A = 0; DOSE_READY_B = 0;
                chirp_ok();
            }
            break;

        case ST_TAKEN:
            LED_TAKEN = 1;
            if (seconds_in_state >= TAKEN_SHOW_S)
            {
                state = ST_IDLE; seconds_in_state = 0;
                LED_TAKEN = 0;
            }
            break;
        }

        /* ---------- Outputs that depend on time ---------- */
        LED_ERROR = fault;

        if (fault)
            ALERT_LED = (tick < 25) || (tick >= 50 && tick < 75);   /* 2 Hz flash */
        else
            ALERT_LED = (state == ST_DOSE_DUE);

        LED_DEBUG = (tick < 10);                                    /* heartbeat  */

        /* ---------- Once per second ---------- */
        if (++tick >= 100)
        {
            tick = 0;
            seconds_in_state++;

            weight_counts = adc_read(ADC_CH_WEIGHT);
            temp_counts   = adc_read(ADC_CH_TEMP);

            if (hb_age_a < 255) hb_age_a++;
            if (hb_age_b < 255) hb_age_b++;
            if (hb_age_d < 255) hb_age_d++;

            if (state == ST_DOSE_DUE && (seconds_in_state % REMIND_EVERY_S) == 0)
                beep_1k(200);                            /* reminder   */
            if (fault && (seconds_in_state % 3) == 0)
                chirp_warning();                         /* fault beep */
        }

        (void)weight_counts;   /* available for future use (e.g., dose detection) */

        __delay_ms(10);
    }
}
```

## Weight Sensing board

**Written by:** Natalia Castillo-Diaz · **File:** [weight_main.c](../files/code/weight_main.c)

Built as an MCC project in MPLAB X. The pin names `TARE_BTN` and `DEBUG_LED` and the ADC and DAC settings come from MCC.

```c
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
```

## Cap / Lid Sensing board

**Written by:** Arya Padiyar · **File:** [cap_lid_main.c](../files/code/cap_lid_main.c)

Firmware v3, written directly against the PIC registers (no MCC).

```c
/*
 * Board B - Cap / Lid Sensing   |   Team 102, EGR 304   |   Arya Padiyar
 * PIC18F57Q43 Curiosity Nano, MPLAB X + XC8 (no MCC)
 * Firmware v3 - matches the Board B block diagram (Rev 3/4) and schematic Rev 4A
 *
 * Signal path (block diagram, top row):
 *   light -> photoresistor R18 / R19 divider (LDR_OUT)
 *         -> MCP6004 gain about VREF -> 15.9 Hz low-pass -> buffer -> RA0 (ADC)
 *         -> LM393 comparator (with hysteresis)            -> RB0 (digital)
 *
 * Pins (block diagram + schematic pin table):
 *   RA0  in   ADC_IN       buffered, filtered light level (U2B)
 *   RB0  in   CMP_OUT      LM393 output, 10k pull-up, 1 = cap open
 *   RD3  in   BTN_DBG      debug button SW1, 10k pull-up, 0 = pressed
 *   RC5  out  LED_LID      red lid status LED D4
 *   RF2  out  LED_DBG      yellow heartbeat LED D3
 *   J1 ribbon to hub J2:
 *   RD0  in   DOSE_READY   J1 pin 1  (hub -> B)
 *   RD1  out  LID_OPEN     J1 pin 2  (B -> hub)
 *   RD2  out  LID_FAULT    J1 pin 3  (B -> hub)
 *   RC3  in   UART_RX      J1 pin 4  (UART1 RX, hub -> B)
 *   RD4  out  HEARTBEAT_B  J1 pin 5  (B -> hub)
 *   --        spare        J1 pin 6
 *   RC2  out  UART_TX      J1 pin 7  (UART1 TX, B -> hub)
 *   GND                    J1 pin 8
 *   Nano-only debug (not on the block diagram, on the Nano itself):
 *   RF0/RF1   UART3 TX/RX  Nano USB virtual COM port, 9600 8-N-1
 *   RF3  out  Nano LED0    (active low) mirrors D4
 *
 * Behaviour:
 *   Power-up self test: D3 + D4 + LED0 on together for 1 s.
 *   D3 + HEARTBEAT_B: 1 Hz heartbeat (0.5 s on / 0.5 s off).
 *   Lid state: ADC on RA0 with hysteresis (open > 650 mV, closed < 500 mV),
 *              confirmed over 20 ms.
 *   LID_OPEN (pin 2) high while the cap is open.
 *   LID_FAULT (pin 3) high if any of:
 *      - comparator (RB0) disagrees with the ADC for > 1 s
 *      - ADC ~0 V for 100 ms  (photoresistor unplugged / open)
 *      - ADC stuck at the 3.3 V rail for 5 s (shorted sensor / op-amp fault)
 *   D4 (red): 10 Hz strobe = fault
 *             solid on     = cap open
 *             4 Hz blink   = hub says a dose is due (DOSE_READY) and the
 *                            cap is still closed: "open the lid"
 *             off          = cap closed, nothing due
 *   UART1 to hub (pin 7): "LID:0/1" and "FAULT:0/1" on every change.
 *   UART1 from hub (pin 4): '?' -> board replies with LID and FAULT.
 *   SW1 press: re-sends LID and FAULT to the hub and prints a status line.
 *              If SW1 reads pressed for > 3 s (e.g. rotated on its
 *              footprint) it is treated as stuck and ignored until released.
 *   Debug: status line over the Nano USB serial every 0.5 s.
 *
 * UART output is buffered (ring buffers drained every 1 ms), so printing
 * never stalls the 1 ms loop and the heartbeat stays at exactly 1 Hz.
 *
 * BENCH_BYPASS: set to 1 ONLY for the reworked bench board (op-amp stage
 * bypassed, photoresistor fed from RD5/RF3, JP3 removed). It uses the
 * raw-divider 1500 mV threshold with inverted polarity, turns off the
 * comparator cross-check and drives RD5/RF3 high as the LDR supply.
 * Leave it 0 for the board as drawn in the block diagram.
 */

#pragma config FEXTOSC = OFF, RSTOSC = HFINTOSC_64MHZ
#pragma config CLKOUTEN = OFF, PR1WAY = OFF, CSWEN = ON, FCMEN = OFF
#pragma config MCLRE = EXTMCLR, PWRTS = PWRT_OFF, MVECEN = OFF, IVT1WAY = OFF
#pragma config LPBOREN = OFF, BOREN = SBORDIS, BORV = VBOR_1P9, ZCD = OFF
#pragma config PPS1WAY = OFF, STVREN = ON, LVP = ON, XINST = OFF
#pragma config WDTCPS = WDTCPS_31, WDTE = OFF
#pragma config WDTCWS = WDTCWS_7, WDTCCS = SC
#pragma config BBSIZE = BBSIZE_512, BBEN = OFF, SAFEN = OFF, DEBUG = OFF
#pragma config WRTB = OFF, WRTC = OFF, WRTD = OFF, WRTSAF = OFF, WRTAPP = OFF
#pragma config CP = OFF

#include <xc.h>
#include <stdio.h>
#include <stdint.h>

#define _XTAL_FREQ 64000000UL

/* ================= build option ================= */
#define BENCH_BYPASS        0   /* 0 = board as drawn, 1 = reworked bench board */

/* ================= thresholds (ADC on RA0, mV) =================
 * Designed levels after the x1.33 gain stage (schematic):
 *   cap closed ~0.26 V, low light ~1.06 V, room light ~3.07 V
 * LM393 trips at LDR_OUT ~0.55 V, i.e. ~0.64 V at the ADC, so the
 * ADC window below brackets the comparator threshold.               */
#if BENCH_BYPASS
#define MV_LID_OPEN       1500u
#define MV_LID_CLOSED     1500u
#define LID_INVERTED         1   /* reworked divider: higher = darker */
#define CMP_CHECK            0
#define RAIL_CHECK           0
#else
#define MV_LID_OPEN        650u  /* above -> cap open   */
#define MV_LID_CLOSED      500u  /* below -> cap closed */
#define LID_INVERTED         0
#define CMP_CHECK            1
#define RAIL_CHECK           1
#endif
#define MV_DISCONNECTED     30u  /* ~0 V: photoresistor unplugged    */
#define MV_RAIL           3250u  /* stuck at the 3.3 V rail           */

/* ================= timing (ms) ================= */
#define ADC_PERIOD_MS       10u
#define LID_CONFIRM_MS      20u
#define CMP_FAULT_MS      1000u
#define OFF_FAULT_MS       100u
#define RAIL_FAULT_MS     5000u
#define DOSE_CONFIRM_MS     50u
#define BTN_DEBOUNCE_MS     30u
#define BTN_STUCK_MS      3000u
#define STATUS_PERIOD_MS   500u

/* ================= buffered UART output ================= */
#define DBG_BUF  128u
#define HUB_BUF   32u
static volatile uint8_t dbg_buf[DBG_BUF], hub_buf[HUB_BUF];
static uint8_t dbg_head, dbg_tail, hub_head, hub_tail;
static uint8_t to_hub = 0;          /* putch target: 0 = USB debug, 1 = hub */

void putch(char c)                  /* used by printf; drops if buffer full */
{
    if (to_hub) {
        uint8_t n = (uint8_t)((hub_head + 1u) % HUB_BUF);
        if (n != hub_tail) { hub_buf[hub_head] = (uint8_t)c; hub_head = n; }
    } else {
        uint8_t n = (uint8_t)((dbg_head + 1u) % DBG_BUF);
        if (n != dbg_tail) { dbg_buf[dbg_head] = (uint8_t)c; dbg_head = n; }
    }
}

static void uart_service(void)      /* call every loop: moves bytes to the UARTs */
{
    while (dbg_tail != dbg_head && !U3FIFObits.TXBF) {
        U3TXB = dbg_buf[dbg_tail];
        dbg_tail = (uint8_t)((dbg_tail + 1u) % DBG_BUF);
    }
    while (hub_tail != hub_head && !U1FIFObits.TXBF) {
        U1TXB = hub_buf[hub_tail];
        hub_tail = (uint8_t)((hub_tail + 1u) % HUB_BUF);
    }
}

static void uart_flush(void)
{
    while (dbg_tail != dbg_head || hub_tail != hub_head) uart_service();
}

static void uart_init(void)
{
    /* UART3 -> Nano USB serial: TX RF0, RX RF1 */
    ANSELFbits.ANSELF0 = 0;  TRISFbits.TRISF0 = 0;
    ANSELFbits.ANSELF1 = 0;  TRISFbits.TRISF1 = 1;
    RF0PPS  = 0x26;                  /* U3TX */
    U3RXPPS = 0x29;                  /* RF1  */
    U3BRGH = 0x01;  U3BRGL = 0xA0;   /* 9600 @ 64 MHz */
    U3CON0 = 0x30;  U3CON2 = 0x00;  U3CON1 = 0x80;

    /* UART1 -> hub over J1: TX RC2 (pin 7), RX RC3 (pin 4) */
    ANSELCbits.ANSELC2 = 0;  TRISCbits.TRISC2 = 0;
    ANSELCbits.ANSELC3 = 0;  TRISCbits.TRISC3 = 1;
    WPUCbits.WPUC3 = 1;              /* RX idles high if the ribbon is unplugged */
    RC2PPS  = 0x20;                  /* U1TX */
    U1RXPPS = 0x13;                  /* RC3  */
    U1BRGH = 0x01;  U1BRGL = 0xA0;
    U1CON0 = 0x30;  U1CON2 = 0x00;  U1CON1 = 0x80;
}

/* ================= ADC ================= */
static void adc_init(void)
{
    ANSELAbits.ANSELA0 = 1;  TRISAbits.TRISA0 = 1;
    ADREF  = 0x00;                   /* VDD (3.3 V VTG) / VSS */
    ADPCH  = 0x00;                   /* ANA0 */
    ADACQ  = 0x20;
    ADCON0 = 0x00;
    ADCON0bits.CS = 1;               /* FRC clock */
    ADCON0bits.FM = 1;               /* right justified */
    ADCON0bits.ON = 1;
}

static uint16_t adc_mv(void)
{
    ADCON0bits.GO = 1;
    while (ADCON0bits.GO) { }
    uint16_t raw = ((uint16_t)ADRESH << 8) | ADRESL;
    return (uint16_t)(((uint32_t)raw * 3300UL) / 4095UL);
}

/* ================= GPIO ================= */
static void io_init(void)
{
    /* inputs */
    ANSELBbits.ANSELB0 = 0;  TRISBbits.TRISB0 = 1;   /* CMP_OUT    */
    ANSELDbits.ANSELD3 = 0;  TRISDbits.TRISD3 = 1;   /* SW1        */
    ANSELDbits.ANSELD0 = 0;  TRISDbits.TRISD0 = 1;   /* DOSE_READY */

    /* outputs */
    LATCbits.LATC5 = 0;  ANSELCbits.ANSELC5 = 0;  TRISCbits.TRISC5 = 0;  /* D4          */
    LATFbits.LATF2 = 0;  ANSELFbits.ANSELF2 = 0;  TRISFbits.TRISF2 = 0;  /* D3          */
    LATFbits.LATF3 = 1;  ANSELFbits.ANSELF3 = 0;  TRISFbits.TRISF3 = 0;  /* LED0 off    */
    LATDbits.LATD1 = 0;  ANSELDbits.ANSELD1 = 0;  TRISDbits.TRISD1 = 0;  /* LID_OPEN    */
    LATDbits.LATD2 = 0;  ANSELDbits.ANSELD2 = 0;  TRISDbits.TRISD2 = 0;  /* LID_FAULT   */
    LATDbits.LATD4 = 0;  ANSELDbits.ANSELD4 = 0;  TRISDbits.TRISD4 = 0;  /* HEARTBEAT_B */

#if BENCH_BYPASS
    /* rework only: RD5 (J5 pin 1) high = 3.3 V feed for the photoresistor */
    LATDbits.LATD5 = 1;  ANSELDbits.ANSELD5 = 0;  TRISDbits.TRISD5 = 0;
#endif
}

static void set_d4(uint8_t on)
{
    LATCbits.LATC5 = on;
#if BENCH_BYPASS
    LATFbits.LATF3 = 1;              /* RF3 powers the bypass: keep high */
#else
    LATFbits.LATF3 = on ? 0 : 1;     /* Nano LED0 (active low) mirrors D4 */
#endif
}

static void self_test(void)
{
    LATFbits.LATF2 = 1;  set_d4(1);  LATFbits.LATF3 = 0;
    __delay_ms(1000);
    LATFbits.LATF2 = 0;  set_d4(0);
}

/* ================= hub messages ================= */
static void send_lid(uint8_t lid)     { to_hub = 1; printf("LID:%u\r\n", lid);     to_hub = 0; }
static void send_fault(uint8_t fault) { to_hub = 1; printf("FAULT:%u\r\n", fault); to_hub = 0; }

/* ================= main ================= */
void main(void)
{
    io_init();
    adc_init();
    uart_init();
    self_test();

    printf("\r\nBoard B firmware v3 - Team 102 (lid sensing)%s\r\n",
           BENCH_BYPASS ? " [BENCH_BYPASS]" : "");
    uart_flush();

    uint16_t t_ms = 0;                         /* 1 ms counter, wraps at 60 s */
    uint16_t mv = 0;

    uint8_t  lid_open = 0, last_raw = 0;
    uint16_t raw_ms = 0;
    uint16_t disagree_ms = 0, off_ms = 0, rail_ms = 0;
    uint8_t  fault = 0;
    uint8_t  last_lid = 0xFF, last_fault = 0xFF;   /* force first report */

    uint8_t  dose = 0;  uint16_t dose_ms = 0;
    uint8_t  btn_raw_last = 0, btn = 0, btn_stuck = 0;
    uint16_t btn_ms = 0, btn_held_ms = 0;
    uint8_t  hub_rx_seen = 0;

    while (1)
    {
        /* ---------- every 10 ms: sensor + lid + fault logic ---------- */
        if ((t_ms % ADC_PERIOD_MS) == 0) {
            mv = adc_mv();

            /* lid from ADC with hysteresis */
            uint8_t raw = lid_open;
            if (mv > MV_LID_OPEN)        raw = 1;
            else if (mv < MV_LID_CLOSED) raw = 0;
#if BENCH_BYPASS
            raw = (mv >= MV_LID_OPEN) ? 1u : 0u;
#endif
            if (LID_INVERTED) raw = (uint8_t)!raw;

            if (raw == last_raw) { if (raw_ms < LID_CONFIRM_MS) raw_ms += ADC_PERIOD_MS; }
            else                 { raw_ms = 0; last_raw = raw; }
            if (raw_ms >= LID_CONFIRM_MS) lid_open = raw;

            /* fault 1: comparator disagrees with ADC */
#if CMP_CHECK
            if (PORTBbits.RB0 != lid_open) { if (disagree_ms <= CMP_FAULT_MS) disagree_ms += ADC_PERIOD_MS; }
            else                             disagree_ms = 0;
#endif
            /* fault 2: sensor disconnected (~0 V) */
            if (mv < MV_DISCONNECTED) { if (off_ms < OFF_FAULT_MS) off_ms += ADC_PERIOD_MS; }
            else                        off_ms = 0;
            /* fault 3: stuck at the 3.3 V rail */
#if RAIL_CHECK
            if (mv > MV_RAIL) { if (rail_ms < RAIL_FAULT_MS) rail_ms += ADC_PERIOD_MS; }
            else                rail_ms = 0;
#endif
            fault = (disagree_ms > CMP_FAULT_MS) || (off_ms >= OFF_FAULT_MS)
                 || (rail_ms >= RAIL_FAULT_MS);
        }

        /* ---------- DOSE_READY from hub (J1 pin 1), 50 ms confirm ---------- */
        if (PORTDbits.RD0 != dose) {
            if (++dose_ms >= DOSE_CONFIRM_MS) { dose = PORTDbits.RD0; dose_ms = 0; }
        } else dose_ms = 0;

        /* ---------- SW1 debug button: debounce + stuck detection ---------- */
        uint8_t b = !PORTDbits.RD3;                       /* 1 = pressed */
        if (b != btn_raw_last) { btn_raw_last = b; btn_ms = 0; }
        else if (btn_ms < BTN_DEBOUNCE_MS) btn_ms++;
        if (btn_ms >= BTN_DEBOUNCE_MS && b != btn) {
            btn = b;
            if (btn && !btn_stuck) {                     /* clean press */
                send_lid(lid_open);  send_fault(fault);
                printf("SW1: status re-sent to hub\r\n");
            }
        }
        if (btn) { if (btn_held_ms < BTN_STUCK_MS) btn_held_ms++; else btn_stuck = 1; }
        else     { btn_held_ms = 0; btn_stuck = 0; }

        /* ---------- UART1 from hub (J1 pin 4): '?' = status request ---------- */
        while (!U1FIFObits.RXBE) {
            uint8_t c = U1RXB;
            hub_rx_seen = 1;
            if (c == '?') { send_lid(lid_open); send_fault(fault); }
        }

        /* ---------- outputs ---------- */
        uint8_t beat = (t_ms % 1000u) < 500u;            /* 1 Hz */
        LATFbits.LATF2 = beat;                           /* D3          */
        LATDbits.LATD4 = beat;                           /* HEARTBEAT_B */
        LATDbits.LATD1 = lid_open;                       /* LID_OPEN    */
        LATDbits.LATD2 = fault;                          /* LID_FAULT   */

        uint8_t d4;
        if (fault)          d4 = (t_ms % 100u) < 50u;    /* 10 Hz strobe          */
        else if (lid_open)  d4 = 1;                      /* cap open: solid on    */
        else if (dose)      d4 = (t_ms % 250u) < 125u;   /* dose due: 4 Hz blink  */
        else                d4 = 0;                      /* closed, nothing due   */
        set_d4(d4);

        /* ---------- hub messages on change ---------- */
        if (lid_open != last_lid)  { send_lid(lid_open);  last_lid = lid_open; }
        if (fault != last_fault)   { send_fault(fault);   last_fault = fault; }

        /* ---------- debug status every 0.5 s ---------- */
        if ((t_ms % STATUS_PERIOD_MS) == 0) {
            printf("light=%4u mV lid=%s cmp=%u fault=%u dose=%u btn=%u%s rx=%u\r\n",
                   mv, lid_open ? "OPEN  " : "CLOSED", (unsigned)PORTBbits.RB0,
                   fault, dose, btn, btn_stuck ? "(stuck)" : "", hub_rx_seen);
            hub_rx_seen = 0;
        }

        uart_service();
        __delay_ms(1);
        if (++t_ms >= 60000u) t_ms = 0;
    }
}
```

## Storage Environment board

**Written by:** Sam Kholmuminov · **File:** [environment_main.c](../files/code/environment_main.c)

Final program, written directly against the PIC registers (no MCC).

```c
/*
 * =====================================================================
 *  Board D (Storage Environment) - final program
 *  Team 102, Project Aurora - Sam Kholmuminov (SK)
 *  PIC18F57Q43 Curiosity Nano, MPLAB X + XC8, single file, no MCC
 * =====================================================================
 *
 *  What it does (once per second, timed by Timer0, printed in PuTTY at
 *  9600 baud over the Nano's USB serial port):
 *    - VDD      : the PIC's own supply, measured with the chip's internal
 *                 2.048 V reference. 3.3 V on USB (the final system),
 *                 5.0 V on the 9 V adapter. Every other voltage is worked
 *                 out from this number, so the readings are right on
 *                 either supply.
 *    - TEMP     : voltage on RA4 (TEMP_ADC) and the temperature in deg C
 *                 worked out from the NTC table (TDK B57164K 10k, curve 2904).
 *    - LIGHT    : voltage on RA1 (LIGHT_ADC), the photocell voltage before
 *                 the x2 gain stage (R5 = 10k), the photocell resistance
 *                 and a word (dark / dim / room light / bright). Says MAX
 *                 when the gain stage hits the supply rail.
 *    - BTN      : pressed / released (SW1 on RA5; the 10k pull-up R12 is on
 *                 the board, the PIC's weak pull-up is on too).
 *    - TEMP_LEVEL: DAC1 on RA2 sends the temperature as a voltage:
 *                 0 V = 0 C up to 3.3 V = 50 C (66 mV per deg C), the scale
 *                 in the team's cable table. It goes through op-amp U3D
 *                 and R9 to ribbon pin 6.
 *    - LEDs     : yellow LED D3 (RD5) changes once a second. Red LED D2 (RC5)
 *                 is on while the temperature is outside the safe range:
 *                 hotter than TEMP_HIGH_ALERT_C (27 C) or colder than
 *                 TEMP_LOW_ALERT_C (15 C).
 *    - RIBBON   : J1 pin 2 TEMP_ALERT on RF2 (high while too hot or too cold),
 *                 pin 3 LIGHT_ALERT on RF3 (high while the light input on
 *                 RA1 is above LIGHT_ALERT_V = 2.5 V),
 *                 pin 5 HEARTBEAT_D on RD4 (1 Hz "alive" signal: 0.5 s high,
 *                 0.5 s low, timed by Timer0).
 *                 RD1 and RD2 (the pins the PCB routes to J1 pins 2 and 3)
 *                 carry copies of the two alerts, so the program also works
 *                 with the Nano plugged into the PCB sockets.
 *                 J1 pin 4 (RC2) is held high and pin 1 (RC3) is read with
 *                 a weak pull-up; the team does not use these two pins.
 *
 *  Keys in PuTTY (read once a second):
 *    p = pause / continue printing      l = block / one-line log mode
 *    1 = ribbon outputs high (TEMP_LEVEL 3.3 V)
 *    0 = ribbon outputs low  (TEMP_LEVEL 0 V)      a = automatic
 *    any other key, or SW0 on the Nano  = help text
 * =====================================================================
 */

#define _XTAL_FREQ 64000000UL

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

/* ---- configuration bits ---- */
#pragma config FEXTOSC = OFF
#pragma config RSTOSC  = HFINTOSC_64MHZ
#pragma config CLKOUTEN = OFF
#pragma config PR1WAY = ON
#pragma config CSWEN = ON
#pragma config FCMEN = ON
#pragma config MCLRE = EXTMCLR
#pragma config PWRTS = PWRT_OFF
#pragma config MVECEN = ON
#pragma config IVT1WAY = ON
#pragma config LPBOREN = OFF
#pragma config BOREN = SBORDIS
#pragma config BORV = VBOR_1P9
#pragma config ZCD = OFF
#pragma config PPS1WAY = OFF
#pragma config STVREN = ON
#pragma config LVP = ON
#pragma config XINST = OFF
#pragma config WDTCPS = WDTCPS_31
#pragma config WDTE = OFF
#pragma config WDTCWS = WDTCWS_7
#pragma config WDTCCS = SC
#pragma config BBSIZE = BBSIZE_512
#pragma config BBEN = OFF
#pragma config SAFEN = OFF
#pragma config DEBUG = OFF
#pragma config WRTB = OFF
#pragma config WRTC = OFF
#pragma config WRTD = OFF
#pragma config WRTSAF = OFF
#pragma config WRTAPP = OFF
#pragma config CP = OFF

/* ---- delay helper: long delays are done 1 ms at a time, which is safe
 *      for every XC8 version ---- */
static void delay_ms(uint16_t ms)
{
    while (ms--) {
        __delay_ms(1);
    }
}

/* ---- circuit values from the schematic (edit if you change parts) ---- */
#define R_NTC_PULLDOWN   10000.0f   /* R7                                 */
#define R_LDR_PULLDOWN   3300.0f    /* R3                                 */
#define LIGHT_GAIN       2.0f       /* U3B: 1 + R5/R4 = 1 + 10k/10k       */
#define TEMP_HIGH_ALERT_C 27.0f     /* TEMP_ALERT (J1 pin 2) is high above this ...   */
#define TEMP_LOW_ALERT_C  15.0f     /* ... or below this (safe range = 15 to 27 C)    */
#define LIGHT_ALERT_V     2.5f       /* LIGHT_ALERT (J1 pin 3) goes high while the light input (RA1) is above this */
#define TEMP_LEVEL_FULL_V 3.3f      /* TEMP_LEVEL (J1 pin 6): this voltage ...        */
#define TEMP_LEVEL_FULL_C 50.0f     /* ... means this temperature; 0 V means 0 C      */

/* ---- ADC channels (ADPCH codes) ---- */
#define CH_TEMP   0x04   /* RA4 / ANA4  TEMP_ADC (was RA0)        */
#define CH_LIGHT  0x01   /* RA1 / ANA1  LIGHT_ADC                 */
#define CH_FVR    0x3E   /* FVR buffer 1 (2.048 V) -> gives VDD   */

#define ADC_SAMPLES 16

/* -------------------------------------------------------------------
 *  Timer0 = the clock of the program. 16-bit, free running.
 *  Clock = Fosc/4 = 16 MHz, prescaler 1:32768 -> 488.28 counts per second.
 *  It times the 1 Hz heartbeat on RD4 and the once-a-second loop.
 *  No interrupt is used: hb_service() is called from every wait loop.
 * ------------------------------------------------------------------- */
#define TICKS_PER_SECOND  488u      /* 0.9994 s */
#define TICKS_PER_HALF_S  244u      /* 0.4997 s -> heartbeat 1.0006 Hz */

static uint8_t  timer_ok    = 0;    /* 1 = Timer0 counts at the expected speed   */
static uint16_t timer_check = 0;    /* counts seen in 100 ms at start (about 49) */
static uint8_t  hb_auto     = 1;    /* 1 = heartbeat runs, 0 = held by the 1 / 0 test keys */
static uint16_t hb_last     = 0;    /* timer value at the last heartbeat change  */

static uint16_t timer_now(void)
{
    uint8_t lo = TMR0L;             /* reading TMR0L also latches the high byte */
    uint8_t hi = TMR0H;
    return (uint16_t)(((uint16_t)hi << 8) | lo);
}

static void timer_init(void)
{
    uint16_t t0;
    T0CON1 = 0x4F;                  /* clock Fosc/4, synchronised, prescaler 1:32768 */
    TMR0H  = 0;                     /* 16-bit write: high byte first             */
    TMR0L  = 0;
    T0CON0 = 0x90;                  /* Timer0 on, 16-bit mode, postscaler 1:1    */
    /* self-check: 100 ms must be about 49 counts */
    t0 = timer_now();
    delay_ms(100);
    timer_check = (uint16_t)(timer_now() - t0);
    timer_ok = (timer_check >= 40u && timer_check <= 60u) ? 1 : 0;
    hb_last = timer_now();
}

/* Heartbeat on RD4 (J1 pin 5): changes every half second = 1 Hz.
   Called very often (from every wait loop), does nothing most of the time. */
static void hb_service(void)
{
    if (hb_auto && timer_ok) {
        uint16_t now  = timer_now();
        uint16_t late = (uint16_t)(now - hb_last);
        if (late >= TICKS_PER_HALF_S) {
            if (late >= 2u * TICKS_PER_HALF_S) {
                hb_last = now;          /* far behind (should not happen): start again from now */
            } else {
                hb_last = (uint16_t)(hb_last + TICKS_PER_HALF_S);   /* keeps the rhythm exact */
            }
            LATD ^= 0x10;
        }
    }
}

/* -------------------------------------------------------------------
 *  UART1 on RF0 (TX) / RF1 (RX) = the Nano's USB serial port, 9600 baud
 * ------------------------------------------------------------------- */
static void uart_init(void)
{
    ANSELF &= (uint8_t)~0x03;
    TRISF  &= (uint8_t)~0x01;
    TRISF  |= 0x02;
    RF0PPS  = 0x20;                 /* RF0 <- UART1 TX                  */
    U1RXPPS = 0x29;                 /* UART1 RX <- RF1                  */
    U1BRGL = (uint8_t)(1666 & 0xFF);
    U1BRGH = (uint8_t)(1666 >> 8);  /* 9600 baud at 64 MHz, BRGS = 1    */
    U1CON0 = 0xB0;
    U1CON1 = 0x80;
    U1CON2 = 0x00;
}

static void uart_putc(char c)
{
    while (!U1FIFObits.TXBE) {
        hb_service();
    }
    U1TXB = (uint8_t)c;
}

static void uart_puts(const char *s)
{
    while (*s) {
        uart_putc(*s++);
    }
}

static void uart_put_u16(uint16_t v)
{
    char buf[6];
    uint8_t i = 0;
    if (v == 0) {
        uart_putc('0');
        return;
    }
    while (v) {
        buf[i++] = (char)('0' + v % 10);
        v /= 10;
    }
    while (i) {
        uart_putc(buf[--i]);
    }
}

/* print a float with 2 decimals, e.g. 4.98 or -3.50 */
static void uart_put_f2(float v)
{
    uint16_t x;
    if (v < 0.0f) {
        uart_putc('-');
        v = -v;
    }
    x = (uint16_t)(v * 100.0f + 0.5f);
    uart_put_u16(x / 100);
    uart_putc('.');
    uart_putc((char)('0' + (x / 10) % 10));
    uart_putc((char)('0' + x % 10));
}

/* print an unsigned number */
static void uart_put_u(uint16_t v)
{
    char buf[6]; uint8_t n = 0;
    do { buf[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 5);
    while (n) uart_putc(buf[--n]);
}

/* print a float with 1 decimal */
static void uart_put_f1(float v)
{
    uint16_t x;
    if (v < 0.0f) {
        uart_putc('-');
        v = -v;
    }
    x = (uint16_t)(v * 10.0f + 0.5f);
    uart_put_u16(x / 10);
    uart_putc('.');
    uart_putc((char)('0' + x % 10));
}

/* print a resistance like "18.2 k" or "820" */
static void uart_put_ohms(float r)
{
    if (r >= 999500.0f) {
        uart_puts(">1 M");
    } else if (r >= 1000.0f) {
        uart_put_f1(r / 1000.0f);
        uart_puts(" k");
    } else {
        uart_put_u16((uint16_t)(r + 0.5f));
        uart_putc(' ');
    }
    uart_puts("Ohm");
}

/* -------------------------------------------------------------------
 *  ADC, 12-bit, VDD as reference
 * ------------------------------------------------------------------- */
static void adc_init(void)
{
    ADCON0 = 0x84;          /* ON, right justified                      */
    ADCON1 = 0x00;
    ADCON2 = 0x00;
    ADCON3 = 0x00;
    ADREF  = 0x00;          /* Vref+ = VDD, Vref- = GND                 */
    ADCLK  = 63;            /* TAD = 2 us                               */
    ADACQL = 0xFF;          /* acquisition 8191 Fosc clocks = 128 us    */
    ADACQH = 0x1F;
    ADACT  = 0x00;
    FVRCON = 0x82;          /* FVR on, ADC buffer = 2.048 V             */
}

static uint16_t adc_read_once(uint8_t ch)
{
    ADPCH = ch;
    __delay_us(50);
    ADCON0 |= 0x01;
    while (ADCON0 & 0x01) {
    }
    return (uint16_t)(((uint16_t)ADRESH << 8) | ADRESL);
}

static uint16_t adc_read_avg(uint8_t ch)
{
    uint32_t sum = 0;
    uint8_t i;
    for (i = 0; i < ADC_SAMPLES; i++) {
        sum += adc_read_once(ch);
        hb_service();
    }
    return (uint16_t)(sum / ADC_SAMPLES);
}

/* -------------------------------------------------------------------
 *  Pins
 * ------------------------------------------------------------------- */
static void pins_init(void)
{
    /* analog inputs: RA4 TEMP_ADC, RA1 LIGHT_ADC (RA0, the old TEMP pin, is
       left as an unused analog input) */
    ANSELA |= 0x13;
    TRISA  |= 0x13;
    /* RA2 = DAC output: leave it as analog input, the DAC drives it   */
    ANSELA |= 0x04;
    TRISA  |= 0x04;
    /* RA5 = button: digital input, weak pull-up on (R12 on the board pulls
       it up as well). RD7, the old button pin, is left as an unused input. */
    ANSELA &= (uint8_t)~0x20;
    TRISA  |= 0x20;
    WPUA   |= 0x20;
    ANSELD &= (uint8_t)~0x80;
    TRISD  |= 0x80;
    /* RD5 = yellow LED, RC5 = red LED: outputs, off */
    ANSELD &= (uint8_t)~0x20;
    LATD   &= (uint8_t)~0x20;
    TRISD  &= (uint8_t)~0x20;
    ANSELC &= (uint8_t)~0x20;
    LATC   &= (uint8_t)~0x20;
    TRISC  &= (uint8_t)~0x20;
    /* Ribbon J1: RF2 (pin 2), RF3 (pin 3), RD4 (pin 5), RC2 (pin 4) = outputs, low;
       RD1 and RD2 (the old pin 2 / pin 3) are outputs too and copy RF2 / RF3;
       RC3 (pin 1) = input with weak pull-up.
       RF3 is also LED0 on the Nano (active low): LED0 lights while LIGHT_ALERT is 0.
       SW0 on RB4 (pull-up) still shows the help text. */
    ANSELD &= (uint8_t)~0x16;
    LATD   &= (uint8_t)~0x16;
    TRISD  &= (uint8_t)~0x16;
    ANSELC &= (uint8_t)~0x0C;
    LATC   &= (uint8_t)~0x04;
    TRISC  &= (uint8_t)~0x04;
    TRISC  |= 0x08;
    WPUC   |= 0x08;
    ANSELF &= (uint8_t)~0x0C;       /* RF2, RF3 digital                 */
    LATF   &= (uint8_t)~0x0C;       /* both low                         */
    TRISF  &= (uint8_t)~0x0C;       /* both outputs                     */
    ANSELB &= (uint8_t)~0x10;
    TRISB  |= 0x10;
    WPUB   |= 0x10;
}

#define YELLOW_ON()    (LATD |= 0x20)
#define YELLOW_OFF()   (LATD &= (uint8_t)~0x20)
#define YELLOW_TOGGLE() (LATD ^= 0x20)
#define RED_ON()       (LATC |= 0x20)
#define RED_OFF()      (LATC &= (uint8_t)~0x20)
#define BTN_PRESSED()  (!(PORTA & 0x20))      /* RA5, 0 = pressed */
#define TEMP_ALERT(x)  do { if (x) { LATF |= 0x04; LATD |= 0x02; } else { LATF &= (uint8_t)~0x04; LATD &= (uint8_t)~0x02; } } while (0)   /* RF2 (+ RD1) */
#define LIGHT_ALERT(x) do { if (x) { LATF |= 0x08; LATD |= 0x04; } else { LATF &= (uint8_t)~0x08; LATD &= (uint8_t)~0x04; } } while (0)   /* RF3 (+ RD2) */
#define HEARTBEAT(x)   do { if (x) LATD |= 0x10; else LATD &= (uint8_t)~0x10; } while (0)
#define UART_OUT(x)    do { if (x) LATC |= 0x04; else LATC &= (uint8_t)~0x04; } while (0)
#define UART_IN()      ((PORTC & 0x08) ? 1 : 0)
#define SW0_PRESSED()  (!(PORTB & 0x10))

/* -------------------------------------------------------------------
 *  DAC1 on RA2 (8-bit, VDD referenced)
 * ------------------------------------------------------------------- */
static void dac_init(void)
{
    DAC1DATL = 0;
    DAC1CON  = 0xA0;        /* EN=1, OE1=1 (RA2), PSS=VDD, NSS=VSS      */
}

/* DAC code for TEMP_LEVEL: 0 C -> 0 V ... TEMP_LEVEL_FULL_C (50 C) -> TEMP_LEVEL_FULL_V (3.3 V).
   The DAC output is VDD * code / 256, so the code is worked out from the measured
   VDD and the voltage is right on 3.3 V and on 5 V. No valid temperature -> 0 V. */
static uint8_t temp_level_code(float t_c, float vdd)
{
    float v, code;
    if (t_c < -98.0f || vdd < 1.0f) {
        return 0;
    }
    if (t_c < 0.0f) {
        t_c = 0.0f;
    }
    if (t_c > TEMP_LEVEL_FULL_C) {
        t_c = TEMP_LEVEL_FULL_C;
    }
    v = TEMP_LEVEL_FULL_V * t_c / TEMP_LEVEL_FULL_C;
    code = v * 256.0f / vdd + 0.5f;
    if (code > 255.0f) {
        code = 255.0f;
    }
    return (uint8_t)code;
}

/* -------------------------------------------------------------------
 *  NTC table: TDK B57164K0103 (10k), R/T curve 2904, B25/100 = 4300 K
 *  ratio = R_T / R_25 for -20 ... 80 C in 5 C steps
 * ------------------------------------------------------------------- */
#define NTC_T0     (-20)
#define NTC_STEP   5
static const float ntc_ratio[21] = {
    11.466f, 8.451f, 6.2927f, 4.7077f, 3.5563f, 2.7119f, 2.086f, 1.6204f,
    1.2683f, 1.0000f, 0.7942f, 0.63268f, 0.5074f, 0.41026f, 0.33363f,
    0.27243f, 0.2237f, 0.18459f, 0.15305f, 0.12755f, 0.10677f
};

/* temperature in C from the NTC resistance (ohms); returns -99 if out of table */
static float ntc_temp(float r_ntc)
{
    float ratio = r_ntc / 10000.0f;
    uint8_t i;
    if (ratio > ntc_ratio[0] || ratio < ntc_ratio[20]) {
        return -99.0f;
    }
    for (i = 0; i < 20; i++) {
        if (ratio >= ntc_ratio[i + 1]) {
            /* interpolate in log(ratio) between point i and i+1 */
            float l0 = log(ntc_ratio[i]);
            float l1 = log(ntc_ratio[i + 1]);
            float l  = log(ratio);
            float f  = (l0 - l) / (l0 - l1);
            return (float)(NTC_T0 + NTC_STEP * i) + (float)NTC_STEP * f;
        }
    }
    return -99.0f;
}

/* -------------------------------------------------------------------
 *  Screen output.  Two modes, key 'l' switches:
 *    block (default): one readable block per second with a reading number
 *                     on top; blocks stack up so you can scroll back.
 *    log:             one short line per second (easy to copy).
 * ------------------------------------------------------------------- */

static uint8_t log_mode = 0;
static uint8_t ribbon_mode = 'a';   /* 'a' automatic, '1' all high, '0' all low */
static uint8_t paused = 0;          /* 'p': stop printing, keep measuring */

static void help(void)
{
    uart_puts("\r\n=== Board D test ===\r\n");
    uart_puts("TEMP = RA4, LIGHT = RA1, BTN = RA5, DAC = RA2\r\n");
    uart_puts("Yellow LED changes each second. Red LED and TEMP_ALERT (pin 2) =\r\n");
    uart_puts("  temperature outside the safe range (colder than ");
    uart_put_f1(TEMP_LOW_ALERT_C);
    uart_puts(" C or hotter than ");
    uart_put_f1(TEMP_HIGH_ALERT_C);
    uart_puts(" C).\r\n");
    uart_puts("LIGHT_ALERT (pin 3) = high while the LIGHT voltage is above 2.5 V.\r\n");
    uart_puts("HEARTBEAT (pin 5) = 1 Hz. TEMP_LEVEL (pin 6) = 0 V at 0 C to 3.3 V at 50 C.\r\n");
    uart_puts("Timer check: ");
    uart_put_u16(timer_check);
    uart_puts(timer_ok ? " counts in 100 ms (ok, should be about 49)\r\n"
                       : " counts in 100 ms - NOT ok, should be about 49\r\n");
    uart_puts("Ribbon J1: 2 TEMP_ALERT (RF2), 3 LIGHT_ALERT (RF3), 5 HEARTBEAT (RD4),\r\n");
    uart_puts("           4 UART out (RC2), 1 UART in (RC3), 6 TEMP_LEVEL (DAC RA2), 8 GND\r\n");
    uart_puts("Keys: p = pause/continue printing, l = block/log mode,\r\n");
    uart_puts("      1 = ribbon outputs high, 0 = low, a = automatic, any other key = help.\r\n");
    uart_puts("(keys are read once a second - press once and wait)\r\n\r\n");
}

/* words for the light level, from the photocell resistance */
static const char *light_word(float r_ldr)
{
    if (r_ldr > 100000.0f) return "dark";
    if (r_ldr > 20000.0f)  return "dim";
    if (r_ldr > 4000.0f)   return "room light";
    return "bright";
}

void main(void)
{
    uint16_t reading = 0;
    uint16_t t_loop;
    uint8_t  temp_bad;              /* 1 = temperature outside the safe range */
    float    vdd, v_temp, v_light, r_ntc, v_raw, r_ldr, t_c;
    uint16_t a_fvr, a_temp, a_light;

    pins_init();
    adc_init();
    dac_init();
    uart_init();
    timer_init();
    delay_ms(100);
    help();
    t_loop = timer_now();

    while (1) {
        /* ---- help on key / SW0 ---- */
        if (SW0_PRESSED() || !U1FIFObits.RXBE) {
            uint8_t key = 0;
            while (!U1FIFObits.RXBE) {
                key = U1RXB;
            }
            if (key == '\r' || key == '\n' || key == ' ' || key == 0) {
                /* Enter / space: ignore (PuTTY may send them after a key) */
            } else if (key == 'p' || key == 'P') {
                paused = (uint8_t)!paused;
                uart_puts(paused ? "\r\n--- PAUSED (press p to continue) ---\r\n"
                                 : "\r\n--- running ---\r\n");
            } else if (key == 'l' || key == 'L') {
                log_mode = (uint8_t)!log_mode;
            } else if (key == '1' || key == '0' || key == 'a' || key == 'A') {
                ribbon_mode = (key == 'A') ? 'a' : key;
                uart_puts("\r\n--- ribbon mode: ");
                uart_puts(ribbon_mode == 'a' ? "automatic" : (ribbon_mode == '1' ? "ALL HIGH" : "ALL LOW"));
                uart_puts(" ---\r\n");
            } else {
                help();
            }
        }

        /* ---- measure ---- */
        a_fvr   = adc_read_avg(CH_FVR);
        a_temp  = adc_read_avg(CH_TEMP);
        a_light = adc_read_avg(CH_LIGHT);

        vdd = (a_fvr > 100) ? (2.048f * 4095.0f / (float)a_fvr) : 0.0f;
        v_temp  = vdd * (float)a_temp  / 4095.0f;
        v_light = vdd * (float)a_light / 4095.0f;

        /* ---- work out the numbers ---- */
        t_c = -99.0f; r_ntc = 0.0f; r_ldr = 0.0f;
        if (a_temp > 50 && a_temp < 4045) {
            r_ntc = R_NTC_PULLDOWN * (vdd - v_temp) / v_temp;     /* NTC on top, R7 below */
            t_c = ntc_temp(r_ntc);
        }
        if (a_light > 20 && a_light < 4000) {
            v_raw = v_light / LIGHT_GAIN;                            /* photocell node before the gain */
            r_ldr = R_LDR_PULLDOWN * (vdd - v_raw) / v_raw;          /* photocell on top, R3 below */
        }

        /* ---- is the temperature outside the safe range? ---- */
        temp_bad = (t_c > -98.0f && (t_c > TEMP_HIGH_ALERT_C || t_c < TEMP_LOW_ALERT_C)) ? 1 : 0;

        /* ---- ribbon outputs ---- */
        if (ribbon_mode == '1') {               /* test: everything high */
            hb_auto = 0;
            TEMP_ALERT(1); LIGHT_ALERT(1); HEARTBEAT(1); UART_OUT(1);
            DAC1DATL = temp_level_code(TEMP_LEVEL_FULL_C, vdd);     /* 3.3 V */
        } else if (ribbon_mode == '0') {        /* test: everything low */
            hb_auto = 0;
            TEMP_ALERT(0); LIGHT_ALERT(0); HEARTBEAT(0); UART_OUT(0);
            DAC1DATL = 0;                                           /* 0 V */
        } else {                                /* automatic */
            TEMP_ALERT(temp_bad);
            LIGHT_ALERT((v_light > LIGHT_ALERT_V) ? 1 : 0);
            UART_OUT(1);
            DAC1DATL = temp_level_code(t_c, vdd);                   /* TEMP_LEVEL = temperature */
            if (!hb_auto) {                     /* back from a test key: restart the heartbeat */
                hb_last = timer_now();
                hb_auto = 1;
            }
            if (!timer_ok) {                    /* fallback only: change once per loop */
                LATD ^= 0x10;
            }
        }

        if (paused) {
            /* nothing printed; ribbon, LEDs and DAC keep running */
        } else if (log_mode) {
            /* ---- short scrolling line ---- */
            uart_put_u(reading);
            uart_puts(": T ");
            if (t_c > -98.0f) { uart_put_f1(t_c); uart_puts("C"); } else uart_puts("??");
            uart_puts("  L ");
            if (a_light >= 4000)    uart_puts("MAX");
            else if (a_light <= 20) uart_puts("zero");
            else { uart_put_ohms(r_ldr); uart_puts(" "); uart_puts(light_word(r_ldr)); }
            uart_puts("  BTN ");
            uart_puts(BTN_PRESSED() ? "down" : "up");
            uart_puts("  DAC ");
            uart_put_f2(vdd * (float)DAC1DATL / 256.0f);
            uart_puts("V  VDD ");
            uart_put_f2(vdd);
            uart_puts("V  RIB ");
            uart_putc((LATF & 0x04) ? '1' : '0');
            uart_putc((LATF & 0x08) ? '1' : '0');
            uart_putc((LATD & 0x10) ? '1' : '0');
            uart_putc((LATC & 0x04) ? '1' : '0');
            uart_puts(" in ");
            uart_putc(UART_IN() ? '1' : '0');
            uart_puts("\r\n");
        } else {
            /* ---- one block per second, scrolls ---- */
            uart_puts("\r\n=== reading ");
            uart_put_u(reading);
            uart_puts(" ===\r\n");
            uart_puts(" PIC supply  ");
            uart_put_f2(vdd);
            uart_puts(" V");
            uart_puts(vdd < 4.0f ? "   (USB power: signals are 0 to 3.3 V)"
                                 : "   (5 V supply: signals are 0 to 5 V)");
            uart_puts("\r\n ------------------------------------------------\r\n");

            uart_puts(" TEMP    ");
            uart_put_f2(v_temp);
            uart_puts(" V    ");
            if (t_c > -98.0f) {
                uart_put_f1(t_c);
                uart_puts(" C      (thermistor ");
                uart_put_ohms(r_ntc);
                uart_puts(")");
            } else if (a_temp <= 50 || a_temp >= 4045) {
                uart_puts("!! stuck at rail - check RT1 / R7 / U3C");
            } else {
                uart_puts("out of range");
            }
            uart_puts("\r\n");

            uart_puts(" LIGHT   ");
            uart_put_f2(v_light);
            uart_puts(" V    ");
            if (a_light >= 4000)    uart_puts("MAX - too bright for the gain, or wiring");
            else if (a_light <= 20) uart_puts("zero - covered, or check R2 / R3 / U3A / U3B");
            else { uart_puts(light_word(r_ldr)); uart_puts("      (photocell "); uart_put_ohms(r_ldr); uart_puts(")"); }
            uart_puts("\r\n");

            uart_puts(" BUTTON  ");
            uart_puts(BTN_PRESSED() ? "PRESSED" : "released");
            uart_puts("\r\n");

            uart_puts(" TEMP_LEVEL ");
            uart_put_f2(vdd * (float)DAC1DATL / 256.0f);
            uart_puts(" V  (ribbon pin 6: 0 V = 0 C, 3.3 V = 50 C)\r\n");

            uart_puts(" RED LED ");
            if (!temp_bad) {
                uart_puts("off (safe range ");
                uart_put_f1(TEMP_LOW_ALERT_C);
                uart_puts(" to ");
                uart_put_f1(TEMP_HIGH_ALERT_C);
                uart_puts(" C)");
            } else if (t_c > TEMP_HIGH_ALERT_C) {
                uart_puts("ON  (too hot, above ");
                uart_put_f1(TEMP_HIGH_ALERT_C);
                uart_puts(" C)");
            } else {
                uart_puts("ON  (too cold, below ");
                uart_put_f1(TEMP_LOW_ALERT_C);
                uart_puts(" C)");
            }
            uart_puts("\r\n");
            if (!timer_ok) uart_puts(" !! Timer0 check failed - heartbeat is not 1 Hz\r\n");
            uart_puts(" RIBBON  pin2 TEMP_ALERT ");  uart_putc((LATF & 0x04) ? '1' : '0');
            uart_puts("   pin3 LIGHT_ALERT ");      uart_putc((LATF & 0x08) ? '1' : '0');
            uart_puts("   pin5 HEARTBEAT ");
            uart_puts(ribbon_mode == 'a' ? "1 Hz" : ((LATD & 0x10) ? "1" : "0"));
            uart_puts("\r\n         pin4 UART out ");   uart_putc((LATC & 0x04) ? '1' : '0');
            uart_puts("     pin1 UART in ");        uart_putc(UART_IN() ? '1' : '0');
            uart_puts("     mode: ");
            uart_puts(ribbon_mode == 'a' ? "automatic" : (ribbon_mode == '1' ? "ALL HIGH" : "ALL LOW"));
            uart_puts("\r\n ------------------------------------------------\r\n");
        }

        /* ---- LEDs ---- */
        YELLOW_TOGGLE();
        if (temp_bad) {                 /* red = too hot or too cold (real temperature, */
            RED_ON();                   /* not the 1 / 0 test keys)                     */
        } else {
            RED_OFF();
        }

        reading++;

        /* ---- wait for the rest of the second (the heartbeat keeps running) ---- */
        if (timer_ok) {
            while ((uint16_t)(timer_now() - t_loop) < TICKS_PER_SECOND) {
                hb_service();
            }
            t_loop = timer_now();
        } else {
            delay_ms(500);              /* fallback if Timer0 did not pass its check */
        }
    }
}
```

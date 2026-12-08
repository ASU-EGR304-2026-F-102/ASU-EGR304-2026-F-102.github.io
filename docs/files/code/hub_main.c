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

---
title: Software
---

# Software: Process Diagrams and Message Structure

**Last updated:** December 2026 (final programs)

## Overview

Project Aurora has four microcontrollers, one PIC18F57Q43 Curiosity Nano on each board. Each teammate wrote the program for their own board in C with MPLAB X and the XC8 compiler. At the end of the semester we connected the four boards with the ribbon cables and made the programs work together.

The boards do not share a data bus. Each message between two boards has its own wire in the ribbon cable:

- a **yes / no message** is one digital line (0 V = no, 3.3 V = yes),
- an **"I am alive" message** is a 1 Hz square wave (the heartbeat),
- a **number** (the weight, the temperature) is one analog voltage between 0 V and 3.3 V.

With this approach every message can be checked with a multimeter or one LED, and one board can be tested without the others. The cap board also has a serial (UART) link for text messages, which the hub does not use in the final system.

*Table 1: The four programs*

| Board | Written by | Built with | What the program does |
|---|---|---|---|
| Hub (Reminder & Alerts) | Taylor Callo | MPLAB X, XC8, MCC | Times the doses, drives the speaker and LEDs, reads the buttons and the signals from the three sensing boards |
| Weight Sensing | Natalia Castillo-Diaz | MPLAB X, XC8, MCC | Reads the amplified load cell signal, subtracts the tare value, and sends the weight level to the hub with the DAC |
| Cap / Lid Sensing | Arya Padiyar | MPLAB X, XC8 (no MCC) | Decides if the cap is open from the light level, checks the sensor for faults, and reports to the hub |
| Storage Environment | Sam Kholmuminov | MPLAB X, XC8 (no MCC) | Measures temperature and light once a second and raises an alert when they are outside the safe range |

## Message Structure

All messages are 3.3 V logic and active high. The cable and pin of each one are on the [Block Diagram](06-team-block-diagram.md#ribbon-cable-pin-assignments) page. Table 2 gives the meaning of every message in the team's design. Table 4 shows which of them the final programs use.

*Table 2: Every message between the boards*

| Message | From → to | Type | What the sender puts on the wire | What the hub does with it |
|---|---|---|---|---|
| DOSE_READY | Hub → Weight, Hub → Cap | Digital level | High while a dose is due | — (the hub sends it) |
| TARE_REQ | Hub → Weight | Digital pulse | One 200 ms high pulse when SW2 on the hub is pressed | — (the hub sends it) |
| DOSE_REMOVED | Weight → Hub | Digital level | High when the dose has been lifted out | Ends the reminder and shows "Taken" |
| WEIGHT_FAULT | Weight → Hub | Digital level | High when the weight reading is not valid | Fault: Error LED, flashing alert LED, warning beep |
| HEARTBEAT_A | Weight → Hub | 1 Hz square wave | Changes every 0.5 s while the board is running | Watches for changes; shown on the Debug LED in the cable test |
| WEIGHT_LEVEL | Weight → Hub | Analog, 0–3.3 V | DAC level: mid-scale at the tare point; it moves 8 DAC steps for every ADC count of change in the load cell signal | Measures it with the ADC once a second |
| LID_OPEN | Cap → Hub | Digital level | High while the cap is open | Shown on the Taken LED in the cable test |
| LID_FAULT | Cap → Hub | Digital level | High on a sensor fault | Fault: Error LED, flashing alert LED, warning beep |
| HEARTBEAT_B | Cap → Hub | 1 Hz square wave | 0.5 s high, 0.5 s low | Watches for changes; shown on the Debug LED in the cable test |
| TEMP_ALERT | Env. → Hub | Digital level | High while the temperature is outside 15–27 °C | Fault: Error LED, flashing alert LED, warning beep |
| LIGHT_ALERT | Env. → Hub | Digital level | High while the light signal is above 2.5 V | Fault: Error LED, flashing alert LED, warning beep |
| HEARTBEAT_D | Env. → Hub | 1 Hz square wave | 0.5 s high, 0.5 s low, timed by Timer0 | Watches for changes; shown on the Debug LED in the cable test |
| TEMP_LEVEL | Env. → Hub | Analog, 0–3.3 V | 0 V = 0 °C up to 3.3 V = 50 °C (66 mV per °C) | Measures it with the ADC once a second |

### Serial messages of the cap board

The cap board also reports over UART1 at 9600 baud, 8 data bits, no parity, 1 stop bit, on cable 2 pins 4 and 7. Each message is one line of text that ends with a carriage return and a line feed.

*Table 3: UART messages of the cap board*

| Direction | Message | Meaning |
|---|---|---|
| Cap → Hub | `LID:0` or `LID:1` | The cap is closed (0) or open (1). Sent when it changes |
| Cap → Hub | `FAULT:0` or `FAULT:1` | The sensor is fine (0) or has a fault (1). Sent when it changes |
| Hub → Cap | `?` | Request: the cap board answers with its `LID` and `FAULT` lines |

The hub's final program does not read or send these messages. The link is ready on the cap board for a later version of the hub program.

### Which messages the final programs use

Not every message in Table 2 is used by both ends in the final programs. This table is the exact state of the final code, so the pin tables, the block diagram and the code can be compared line by line.

*Table 4: Use of each message in the final programs*

| Message | Sender's program | Receiver's program |
|---|---|---|
| DOSE_READY (to Weight) | Hub drives it | Weight board does not read it |
| DOSE_READY (to Cap) | Hub drives it | Cap board reads it and blinks its red LED while the cap is still closed |
| TARE_REQ | Hub sends the pulse | Weight board does not read it; the scale is re-zeroed with the button on the weight board |
| DOSE_REMOVED | Weight board does not drive it | Hub reads the line |
| WEIGHT_FAULT | Weight board does not drive it | Hub reads the line |
| HEARTBEAT_A | Weight board does not drive it | Hub reads the line |
| WEIGHT_LEVEL | Weight board drives it | Hub measures it; the value is not used for a decision yet |
| LID_OPEN | Cap board drives it | Hub reads it in the cable test only |
| LID_FAULT | Cap board drives it | Hub uses it as a fault |
| HEARTBEAT_B, HEARTBEAT_D | Cap and environment boards drive them | Hub tracks them; the "heartbeat stopped" fault is switched off in the settings (`CHECK_HEARTBEATS 0`) |
| TEMP_ALERT, LIGHT_ALERT | Environment board drives them | Hub uses them as faults |
| TEMP_LEVEL | Environment board drives it | Hub measures it; the "temperature too high" limit is switched off in the settings (`TEMP_LIMIT_COUNTS 4095`) |
| UART `LID` / `FAULT` / `?` | Cap board sends and listens | Hub does not use the UART |

The weight board's final program sends the weight as an analog level and does not make the "dose removed" decision itself. In the final system the Take Dose button (SW1) on the hub is the way to confirm a dose.

## Process Diagrams

### One dose from start to finish

[![Sequence of messages for one dose](image/software/dose-sequence.png){ width="700" }](image/software/dose-sequence.png)

**Figure 1:** The messages between the boards for one dose, and for a storage alert. Solid arrows are yes / no messages; dashed arrows are the signals that are sent all the time.

### Hub

[![Hub state diagram](image/software/hub-state.png)](image/software/hub-state.png)

**Figure 2:** The three states of the hub program.

The hub program runs one loop every 10 ms. In every pass it reads the buttons and the ribbon inputs and updates the outputs.

- **Dose timing.** There is no clock chip in use. The program counts seconds itself, and a dose becomes due 60 s after the hub returns to idle (`DOSE_INTERVAL_S`, a short interval for demonstrations) or when SW1 is pressed.
- **Faults.** In any state, if WEIGHT_FAULT, LID_FAULT, TEMP_ALERT or LIGHT_ALERT is high, the Error LED turns on, the alert LED flashes at 2 Hz and the speaker gives a warning beep every 3 s.
- **Set / Mode button (SW2).** Sends the 200 ms TARE_REQ pulse.
- **Cable test.** While the Debug button (SW3) is held, the hub toggles its three outputs (both DOSE_READY lines and TARE_REQ) at 2 Hz and shows the inputs on its LEDs: Ready = DOSE_REMOVED, Taken = LID_OPEN, Error = any fault or alert line, Debug = any heartbeat line. This mode was written for checking the cables at the team check-off.
- **Sound.** The tones are made by switching pin RC2 on and off in software: 1 kHz for the reminder and 2 kHz for the chirps.

### Weight board

[![Weight board flowchart](image/software/weight-flow.png){ width="260" }](image/software/weight-flow.png)

**Figure 3:** Flowchart of the weight board program.

The program reads the amplified load cell signal on RA0 sixteen times and averages the readings. The first average after power-on is stored as the zero (tare) value. Pressing the tare button stores a new zero, and the debug LED blinks three times to confirm it. The difference between the reading and the zero is multiplied by a software gain of 8, added to 128 (the middle of the 8-bit DAC range) and written to the DAC on RA2. So WEIGHT_LEVEL sits at mid-scale at the tare point and moves up or down from there as the load on the cell changes.

### Cap / lid board

[![Cap board flowchart](image/software/cap-flow.png){ width="430" }](image/software/cap-flow.png)

**Figure 4:** Flowchart of the cap / lid board program.

The cap is called open when the light level is above 650 mV and closed when it is below 500 mV. The gap between the two numbers (hysteresis) stops the output from flickering when the light is near the limit. The LM393 comparator on the board makes the same decision in hardware, and the program compares the two: if they disagree for more than 1 s, something is wrong with the sensor and LID_FAULT goes high.

### Storage environment board

[![Environment board flowchart](image/software/env-flow.png){ width="360" }](image/software/env-flow.png)

**Figure 5:** Flowchart of the storage environment board program.

The heartbeat does not wait for the one-second loop. A hardware timer (Timer0) is checked from every place where the program waits, so HEARTBEAT_D stays at 1 Hz even while the program is busy printing.

## How we integrated the programs

Each program was first written and tested on its own board. The team's cable tables were the contract between the programs: every signal has one name, one cable pin, one direction and one meaning. For the final system we connected the boards to the hub with the ribbon cables and checked that the signals arrived. It took several rounds of finding and fixing problems before the boards communicated with each other (see the [Final System](08-final-system.md) page).

Some signals needed changes during integration. The environment board's program was changed so that its heartbeat is exactly 1 Hz, its TEMP_ALERT covers both "too hot" and "too cold", and TEMP_LEVEL carries the real temperature, as the cable table says. The cap board's program was extended to read DOSE_READY from the hub and blink its LED when a dose is due.

## Code

The source code of all four programs is printed in the [Appendix](Appendix/App-Source-Code.md). The files can also be downloaded here:

*Table 5: Source files of the final programs*

| Board | File | Notes |
|---|---|---|
| Hub | [hub_main.c](files/code/hub_main.c) | Goes into an MCC project in place of `main.c` |
| Weight Sensing | [weight_main.c](files/code/weight_main.c) | Goes into an MCC project in place of `main.c`; the pins and the ADC and DAC settings are made in MCC |
| Cap / Lid Sensing | [cap_lid_main.c](files/code/cap_lid_main.c) | Firmware v3. The complete MPLAB X project is in [Arya's datasheet](https://pxdiyar.github.io/aryapadiyar.github.io/) |
| Storage Environment | [environment_main.c](files/code/environment_main.c) | The complete MPLAB X project is in [Sam's datasheet](https://noblechief117.github.io/) |

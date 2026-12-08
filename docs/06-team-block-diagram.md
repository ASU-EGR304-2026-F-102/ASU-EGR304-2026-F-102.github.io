---
title: "Block Diagram"
---

# Team Block Diagram

**Last updated:** December 2026 (final system, as built)

## Overview

This page shows how the four Project Aurora boards are built and how they connect. Each teammate designed one PCB around a Microchip PIC18F57Q43 Curiosity Nano, with a 9 V barrel jack and a 5 V linear regulator. The boards share information only through 8-pin ribbon cables that follow the course pinout: pins 1–5 digital, pins 6–7 analog, and pin 8 ground.

We use a hub-and-spoke layout. The Reminder & Alerts board is the hub because it times the doses and gives the reminders. Each sensing board has its own cable to the hub, and the sensing boards never connect to each other.

*Table 1: The four boards of the final system*

| Board | Owner | Subsystem | Sensor / actuator | Main chips | Connectors |
|---|---|---|---|---|---|
| Hub | Taylor Callo | Reminder & Alerts | Actuators: 8 Ω speaker (Same Sky CMS-40558N-L152) and high-brightness LED (Kingbright WP7113SEC/J3) | LM386N-1 audio amplifier, AO3400A MOSFET | J1, J2, J3 |
| Spoke 1 | Natalia Castillo-Diaz | Weight Sensing | Sensor: 100 g load cell (HT Sensor Technology TAL221) | Instrumentation amplifier built from an MCP6004 quad op-amp, RC low-pass filter | J1 |
| Spoke 2 | Arya Padiyar | Cap / Lid Sensing | Sensor: CdS photoresistor under the cap | MCP6004 quad op-amp (gain, low-pass filter, buffer), LM393P comparator | J1 |
| Spoke 3 | Sam Kholmuminov | Storage Environment | Sensors: 10 kΩ NTC thermistor (TDK B57164K0103J000) and CdS photocell (Advanced Photonix NSL-19M51) | MCP6004 quad op-amp (buffers, gain of 2, low-pass filters) | J1 |

Each board is described in full in its owner's datasheet. The links are on the [home page](index.md#team-members-datasheet-links).

## Team Block Diagram

[![Team 102 block diagram](image/team102-block-diagram.drawio.png)](image/team102-block-diagram.drawio.png)

**Figure 1:** Team block diagram of the final system. Click the image to enlarge it. Source file: [team102-block-diagram.drawio](image/team102-block-diagram.drawio)

How to read the diagram:

- Arrows point toward the block that receives the signal.
- Gray connector pins are not used on that board.
- A dashed arrow means the pin is wired and assigned in the design, but that board's final program does not use it. The [Software](07-Software%20Proposal.md) page lists exactly which signals each program uses.
- Dashed boxes show the supply voltage of the parts inside them.

## Team Discussion

### How do we divide functions to minimize connections?

Each board processes its own sensor and sends the hub only short status signals, such as "cap open" or "too hot", plus one analog level where a number is useful (the weight and the temperature). Only the hub needs to know when a dose is due, so it is the only board with more than one connector. The whole system uses three cables. Every cable has spare pins left.

### Does the layout meet the minimum project requirements?

- **Natalia Castillo-Diaz (Weight):** load cell, instrumentation amplifier built from an MCP6004, and RC filter into the ADC.
- **Arya Padiyar (Cap / Lid):** photoresistor divider into an MCP6004 gain, filter and buffer stage for the ADC, plus an LM393 comparator for a clean open / closed signal.
- **Taylor Callo (Hub):** a tone from the PIC through an LM386 amplifier to a speaker, plus a MOSFET-switched high-brightness LED.
- **Sam Kholmuminov (Environment):** thermistor and photocell dividers, buffered, amplified and filtered by an MCP6004, into two ADC inputs, plus a DAC output for the temperature level.

Every board has a Curiosity Nano, a 5 V regulator, one ribbon connector for each cable, and its own sensing or actuation circuit. Together the team has three sensing boards and one actuation board.

### What happens if we lose a teammate?

The cap board and the environment board each send a 1 Hz heartbeat on pin 5, and the hub has the same input ready for the weight board. The hub program can raise an error when a heartbeat stops (this check is a setting in the hub code and is switched off in the final version). Each sensing board also has its own LEDs or button, so it can be tested alone without the hub, and the hub has a cable-test mode that shows every input on its LEDs.

## Ribbon Cable Pin Assignments

All board-to-board signals are 3.3 V logic and active HIGH: 0 V means "no" and 3.3 V means "yes". Pins 1–5 are digital, pins 6–7 are analog, and pin 8 is ground on every cable. The pin numbers are the hub's connector pins, which are fixed by the hub PCB.

### Cable 1: Hub J1 ↔ Weight board J1

*Table 2: Cable 1*

| Pin | Signal | From → to | Hub pin | Weight pin | Meaning |
|:-:|---|---|:-:|:-:|---|
| 1 | DOSE_READY | Hub → Weight | RD0 | RD0 | High while a dose is due |
| 2 | DOSE_REMOVED | Weight → Hub | RD1 | RD1 | High when the dose has been lifted out |
| 3 | WEIGHT_FAULT | Weight → Hub | RD2 | RD2 | High when the weight reading is not valid |
| 4 | TARE_REQ | Hub → Weight | RD3 | RD3 | 200 ms pulse = re-zero the scale |
| 5 | HEARTBEAT_A | Weight → Hub | RD4 | RB5 | 1 Hz "alive" signal |
| 6 | WEIGHT_LEVEL | Weight → Hub | RA0 (ADC) | RA2 (DAC1) | Weight as an analog voltage: mid-scale at the tare point, moving up or down as the load changes |
| 7 | spare | — | — | — | Not used |
| 8 | GND | — | GND | GND | Common ground |

In the final build the weight board is joined to this cable with jumper wires instead of the cable plugging straight into its J1 header (see the photo on the [Final System](08-final-system.md) page). The J1 header on the weight board PCB was laid out in a different pin order, which is listed in [Natalia's datasheet](https://njcasti6.github.io/njcasti6__EGR304_F26.github.io/). The weight board's final program drives WEIGHT_LEVEL; the other lines of this cable are assigned but not used by that program (dashed arrows in Figure 1).

### Cable 2: Hub J2 ↔ Cap / Lid board J1

*Table 3: Cable 2*

| Pin | Signal | From → to | Hub pin | Cap / Lid pin | Meaning |
|:-:|---|---|:-:|:-:|---|
| 1 | DOSE_READY | Hub → Cap / Lid | RD5 | RD0 | High while a dose is due |
| 2 | LID_OPEN | Cap / Lid → Hub | RD6 | RD1 | High while the cap is open |
| 3 | LID_FAULT | Cap / Lid → Hub | RD7 | RD2 | High on a sensor fault |
| 4 | UART_RX | Hub → Cap / Lid | — | RC3 | Serial status request to the cap board (not sent by the hub) |
| 5 | HEARTBEAT_B | Cap / Lid → Hub | RE0 | RD4 | 1 Hz "alive" signal |
| 6 | spare | — | — | — | Not used |
| 7 | UART_TX | Cap / Lid → Hub | — | RC2 | Serial status text from the cap board (not read by the hub) |
| 8 | GND | — | GND | GND | Common ground |

The cap board also sends its status as text on a serial (UART) link on pins 4 and 7. The hub's final program does not read this link; it uses the LID_OPEN, LID_FAULT and HEARTBEAT_B lines.

### Cable 3: Hub J3 ↔ Environment board J1

*Table 4: Cable 3*

| Pin | Signal | From → to | Hub pin | Env. pin | Meaning |
|:-:|---|---|:-:|:-:|---|
| 1 | spare | — | — | — | Not used |
| 2 | TEMP_ALERT | Env. → Hub | RE1 | RF2 | High while the temperature is outside 15–27 °C |
| 3 | LIGHT_ALERT | Env. → Hub | RE2 | RF3 | High while there is too much light |
| 4 | spare | — | — | — | Not used |
| 5 | HEARTBEAT_D | Env. → Hub | RF2 | RD4 | 1 Hz "alive" signal |
| 6 | TEMP_LEVEL | Env. → Hub | RA1 (ADC) | RA2 (DAC1) | Temperature as an analog voltage: 0–3.3 V = 0–50 °C |
| 7 | spare | — | — | — | Not used |
| 8 | GND | — | GND | GND | Common ground |

## Power

*Table 5: Supply voltages*

| Supply | Regulated? | Where it comes from | What it powers |
|---|---|---|---|
| 9 V | No | 9 V wall adapter into the barrel jack on each board | The input of the 5 V regulator |
| 5 V | Yes | STMicroelectronics L7805CV on each board | The Curiosity Nano's power input; on the hub also the LM386 amplifier and the alert LED |
| 3.3 V | Yes | The regulator on the Curiosity Nano | The PIC, the sensor circuits and every ribbon cable signal |

The Curiosity Nano can also be powered from its USB cable. In the final system the environment board ran this way: on USB power its whole circuit is at 3.3 V, the team's logic level.

## What changed since the first version of this page

The first team block diagram was drawn in October, before the parts were chosen. These are the changes to the final system:

| Board | First version | Final system | Why |
|---|---|---|---|
| Hub | Real-time clock chip (MCP7940N) keeps the schedule | No clock chip in use; the hub program times the doses itself | The clock was a stretch goal; the final program uses a software timer instead |
| Hub | Alert LED and speaker not chosen yet | Kingbright WP7113SEC/J3 and Same Sky CMS-40558N-L152; a debug button (SW3) and a debug LED were added | Chosen during component selection; holding the debug button starts the hub's cable test |
| Cap / Lid | Linear Hall-effect sensor (DRV5055) and a magnet in the cap | Photoresistor with an MCP6004 stage and the LM393 comparator; UART added on pins 4 and 7 | Recommended by the teaching team: no magnet has to be mounted in the cap, and it reuses a circuit already measured in the light lab |
| Weight | AD623 instrumentation amplifier | Instrumentation amplifier built from one MCP6004 | Much lower cost; chosen during component selection |
| Environment | Photodiode with a transimpedance amplifier, MCP6002 | CdS photocell with a gain-of-2 stage, one MCP6004 | The photocell gives a larger signal with a simpler circuit |
| Environment | Alerts on RD1 and RD2 | Alerts on RF2 and RF3, temperature input on RA4 | The Nano was rewired with jumper wires in the final build and these signals moved |

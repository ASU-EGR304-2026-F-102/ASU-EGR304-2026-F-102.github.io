---
title: Version 2.0
---

# Version 2.0

**Last updated:** December 2026

Version 2.0 is what we would build next if the project continued. The idea and the four functions stay the same. The problems we found in version 1 are fixed, and the product functions that are missing from the prototype are added. Every change below names the problem in version 1 that it answers.

This page is about the system as a whole. The changes to one board only are in that board's datasheet (links at the bottom of the page).

## What we would keep

These parts of version 1 did their job and would stay:

- **The hub-and-spoke layout** with one cable from the hub to each sensing board. A sensing board can be unplugged without disturbing the others.
- **One wire per message**, with yes / no lines, a heartbeat and one analog level per board. Every message can be checked with a multimeter or an LED.
- **One board per function**, each with its own test feature, so a board can be tested alone.
- **The sensors:** the 100 g load cell, the photoresistor under the cap, and the thermistor and photocell for the storage conditions.

## Hardware changes

*Table 1: Hardware changes for version 2.0*

| # | Change | Problem in version 1 that it fixes | Boards |
|:-:|---|---|---|
| H1 | A 3.3 V regulator on every board, so each board runs at 3.3 V from its own wall adapter | The boards make 5 V but all cable signals are 3.3 V. The environment board ran from USB power to be at 3.3 V, and the cap board feeds its 5 V into the Curiosity Nano's USB power pin | All |
| H2 | One shared KiCad library for the ribbon header, the barrel jack, the fuse holder and the Curiosity Nano sockets, checked once against the real parts | A cable header with a different pin order, a barrel jack that faced into the board, a fuse holder that did not fit, and sockets that did not hold the Nano's pins | All |
| H3 | A pull-down resistor on every cable input | With a cable unplugged, an input is left floating and can read as a random value | All |
| H4 | A series resistor and a test point on every cable signal | The signals can only be measured on the connector pins, and nothing protects a pin if two outputs are connected together by mistake | All |
| H5 | The Curiosity Nano on soldered pin headers or machined sockets | Two boards were connected with jumper wires in the final build | Weight, Environment |
| H6 | Use the real-time clock with its backup battery, which was the hub's stretch goal | The hub times the doses with a software counter and has no time of day | Hub |
| H7 | A small display for the time and the status | The prototype has status LEDs but cannot show the time or the next dose | Hub |
| H8 | A light source inside the cap for the cap sensor | The photoresistor needs room light, so the cap board cannot see the cap opening in a dark room | Cap / Lid |
| H9 | Reverse-polarity protection with a part that is in stock | One board has a wire jumper in place of the diode and one has no protection | Cap / Lid, Environment |
| H10 | An enclosure: a base with the bottle holder on the load cell, a panel for the hub's LEDs, buttons and speaker, and mounting holes on every board | The prototype is four bare boards on a bench | All |
| H11 | After the enclosure: the locking dose mechanism from one of our three concepts | Nothing in the prototype controls access to the medication | New |

## Software changes

*Table 2: Software changes for version 2.0*

| # | Change | Problem in version 1 that it fixes | Boards |
|:-:|---|---|---|
| S1 | The weight board decides "dose removed" itself, with a threshold and hysteresis, and drives DOSE_REMOVED, WEIGHT_FAULT and HEARTBEAT_A. It also reads TARE_REQ from the hub | The weight board sends only the analog level, so a dose has to be confirmed with a button | Weight |
| S2 | The hub confirms a dose when the cap was opened and the weight dropped; the button stays as a backup | The hub does not use LID_OPEN or the weight in normal operation | Hub |
| S3 | Turn on the heartbeat check and the temperature limit in the hub | Both are in the hub code but switched off | Hub |
| S4 | A real schedule: at least four dose times a day, set with the buttons and saved in the PIC's non-volatile memory | One fixed interval that is a constant in the program | Hub |
| S5 | A missed-dose state and a simple record of the events | The hub keeps reminding and does not record anything | Hub |
| S6 | A volume setting and a quiet mode for the reminders | The sound has one fixed volume | Hub |
| S7 | Use the cap board's serial link for more detail, or remove it and free two cable pins | The cap board sends status text that the hub does not read | Hub, Cap / Lid |

## What version 2.0 would do for the requirements

*Table 3: Product requirements that the changes would meet*

| Changes | Requirements they aim at |
|---|---|
| H6, H7, S4 (clock, display, schedule) | SW1, SW2, SW4, UX1, C1, C2 |
| S1, S2 (automatic dose confirmation) | SW5 |
| S5 (missed dose, record) | The user needs about a medication history (needs 9, 11 and 49 on the User Needs page) |
| S6 (volume) | C3 |
| H2, H5 (connectors and sockets) | M1 |
| H10 (enclosure) | M3, SF5 |
| H11 (locking mechanism) | PD1–PD4, SW3, UX3, M2, SF1–SF4 |

The requirement numbers are from the [Product Requirements](04-Product-Requirements.md) page, where the status of each one in version 1 is listed.

## Order of the work

If we started version 2.0 tomorrow, we would do it in this order, because each step makes the next one easier to test:

1. **Fix the foundation (H1–H5).** Same supply, same connector, pull-downs and test points on all four boards. These are the problems that showed up when the boards were connected.
2. **Finish the signals that are already designed (S1–S3).** No new hardware is needed for these, only the programs.
3. **Add the schedule (H6, H7, S4–S6).** This turns the demonstration timer into a real reminder.
4. **Build the enclosure (H10), then the mechanism (H11).**

## Board-level changes

Each teammate's datasheet describes that board in detail, and the changes to one board are on the Hardware V2.0 page of its datasheet. For example, the environment board's page covers the 3.3 V regulator, the turned barrel jack and an adjustable light gain, and the cap board's page covers the fuse holder footprint, the debug button and a light source for the sensor.

| Board | Datasheet |
|---|---|
| Reminder & Alerts (hub) | [Taylor's datasheet](https://tcallo.github.io/tcallo_EGR304_F26.github.io/) |
| Weight Sensing | [Natalia's datasheet](https://njcasti6.github.io/njcasti6__EGR304_F26.github.io/) |
| Cap / Lid Sensing | [Arya's datasheet](https://pxdiyar.github.io/aryapadiyar.github.io/) |
| Storage Environment | [Sam's datasheet](https://noblechief117.github.io/) |

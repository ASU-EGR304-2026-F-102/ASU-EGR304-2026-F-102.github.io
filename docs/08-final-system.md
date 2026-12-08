---
title: Final System
---

# Final System

**Last updated:** December 2026

## Summary

The final Project Aurora prototype is four custom circuit boards that work as one system. The hub reminds the user when a dose is due and shows problems. The three sensing boards measure the weight of the dose, detect when the cap is opened, and watch the storage temperature and light. The boards are joined by three 8-pin ribbon cables.

At the team check-off we showed the instructor the boards connected to each other and sending signals to each other, and the team received the check-off.

## The finished system

[![The four boards of the final system, labelled](image/final/project-aurora-boards-labelled.jpg){ width="520" }](image/final/project-aurora-boards-labelled.jpg)

**Figure 1:** The four boards on the bench during integration testing. Click the image to enlarge it.

- **C, the hub (top right):** the Curiosity Nano is on the left of the board, the five LEDs are along the top edge, the three buttons are in the middle, and the speaker is on its two wires to the right. The three ribbon connectors are on the bottom edge.
- **B, the cap / lid board (top left):** the wires at the far left lead to the photoresistor, so it can sit under a bottle cap.
- **A, the weight board (bottom left):** the wires at the left edge go to the load cell. The cable from the hub is joined to this board with jumper wires.
- **D, the storage environment board (bottom right):** in the final build its Curiosity Nano sits on the breadboard in front of the board and is connected with jumper wires.

The parts, schematic and PCB of each board are in its owner's datasheet (links on the [home page](index.md#team-members-datasheet-links)). How the boards are connected is on the [Block Diagram](06-team-block-diagram.md) page, and what the programs do is on the [Software](07-Software%20Proposal.md) page.

## How the system works

1. **Power on.** The hub plays a short start-up chirp. The cap board lights its LEDs for one second as a self test. The environment board starts measuring and sending its heartbeat.
2. **A dose becomes due.** The hub's timer runs out (60 s in the demonstration setting), or someone presses the Take Dose button (SW1). The hub turns on the green Ready LED and the bright alert LED, beeps every 5 seconds, and sets DOSE_READY high on the cables to the weight board and the cap board.
3. **The cap board asks for the cap to be opened.** While DOSE_READY is high and the cap is still closed, the red LED on the cap board blinks. When the cap comes off, light reaches the photoresistor, the LED goes solid, and LID_OPEN goes high.
4. **The dose is taken.** The user takes the dose and presses the Take Dose button. The hub plays the confirmation chirp, turns off the reminder, and lights the blue Taken LED for 5 seconds. Then it waits for the next dose.
5. **The weight is measured all the time.** The weight board sends the weight on the load cell to the hub as an analog level. The tare button on the weight board sets the present weight as zero.
6. **The storage is watched all the time.** If the temperature leaves the range of 15 °C to 27 °C, or the storage area is too bright, the environment board raises TEMP_ALERT or LIGHT_ALERT. The hub turns on the red Error LED, flashes the alert LED and gives a warning beep every 3 seconds until the condition is gone. A sensor fault on the cap board (LID_FAULT) is shown the same way.

## What we demonstrated

For the team check-off we showed the instructor that the boards were connected to each other and that signals were transmitted between them. The team received the check-off.

It did not work the first time. We had a lot of malfunctions when the boards were connected, and they had to be found and fixed before we could show the boards communicating. The next section lists the problems that are documented in our datasheets and code.

## Problems we solved

*Table 1: Problems found while building and integrating the system*

| Board | Problem | What we did |
|---|---|---|
| Storage environment | Some pins of the Curiosity Nano did not make reliable contact in the sockets on the PCB | The Nano was moved to a breadboard next to the board and connected with jumper wires. Four signals moved to other PIC pins, and the program was changed to match |
| Storage environment | The barrel jack footprint was turned the wrong way on the PCB: the plug opening faced into the board | The jack was mounted on two short wires |
| Storage environment | The board's own regulator makes 5 V, but the team's signals are 3.3 V | In the final system the board ran from the Curiosity Nano's USB supply, which is 3.3 V |
| Storage environment | The first program did not match the team's cable table (heartbeat rate, meaning of TEMP_ALERT, scale of TEMP_LEVEL) | The program was changed to follow the cable table exactly |
| Weight | The cable header on the weight board PCB has a different pin order from the hub's | The cable from the hub was joined to the weight board with jumper wires |
| Cap / lid | The debug button sits rotated on its footprint and reads as "pressed" all the time | The program treats a button that is held for more than 3 s as stuck and ignores it |
| Cap / lid | The amplifier stage had to be bypassed for a time during integration | The program has a build option for the bypassed board; the board was then returned to the designed circuit |
| Cap / lid | No reverse-polarity diode of the chosen type was in stock, and the fuse holder did not fit its footprint | A wire jumper replaced the diode, and the fuse holder was wired to its pads |
| Hub | The real-time clock was a stretch goal and is not used | The hub program times the doses with a software counter |

What we learned from these problems is on the [Lessons Learned](09-lessons-learned.md) page.

## How the prototype compares with the product requirements

The [product requirements](04-Product-Requirements.md) were written at the start of the semester for a complete medication dispenser, with a locking mechanism, a schedule and an enclosure. What we built in this course is the electronics of that product: the four boards. So the requirements about sensing, reminders and warnings are the ones the prototype can meet.

The status of every single requirement, with the reason, is in the table [Final Status of the Requirements](04-Product-Requirements.md#final-status-of-the-requirements). This is the summary:

*Table 2: Requirement status by group*

| Group | Built | Partly | Not built |
|---|:-:|:-:|:-:|
| Product design (PD1–PD4) | – | – | 4 |
| Software / functionality (SW1–SW8) | 3 (SW6 cap sensing, SW7 storage warnings, SW8 no internet needed) | 1 (SW5 weight sensing) | 4 |
| Interactivity and user experience (UX1–UX4) | 2 (UX2 sound and light, UX4 error shown) | 2 (UX1, UX3) | – |
| Customization (C1–C3) | – | – | 3 |
| Manufacturing (M1–M4) | 1 (M4 basic check) | 1 (M1 connections) | 2 |
| Safety (SF1–SF5) | – | – | 5 |
| **All 28 requirements** | **6** | **4** | **18** |

Nearly all of the requirements that are not built need the dispensing mechanism, the schedule settings or the enclosure. What we would change to meet them is on the [Version 2.0](10-version-2.md) page.

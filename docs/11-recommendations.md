---
title: Recommendations
---

# Recommendations for Future Students

**Last updated:** December 2026

This is our advice to the next EGR 304 teams. Every point comes from something that happened in our own project. The story behind each one is on the [Lessons Learned](09-lessons-learned.md) page.

## Before you design anything

### 1. Agree on the cable pinout in the first week, and treat it as a contract

Write one table: which signal is on which pin, which board sends it, and what high and low mean. Put it on the team website and make everyone design from that page. If someone needs to change a pin, the table changes first and the team is told. One of our boards was laid out with a different pin order, and its cable had to be joined with jumper wires.

### 2. Pick one logic voltage for the whole team

The course power circuit gives you 5 V, and the Curiosity Nano's own regulator makes 3.3 V. Decide together which one your cable signals use before anyone draws a schematic, and design every board's supply for it. Our boards make 5 V and our signals are 3.3 V, and we had to work around that at the end.

### 3. Ask the teaching team early

The cap sensor was changed from a Hall-effect sensor to a photoresistor after a recommendation from the teaching team, and the design review caught a power supply question on the same board. Feedback like this is worth the most before the board is ordered. Bring your block diagram and your schematic to office hours early.

## While you design your board

### 4. Reuse the circuits from the labs

The labs give you circuits that you have already built and measured: the voltage divider, the op-amp stages, the regulator. Our cap board uses the light sensor circuit from the lab, which had already been measured there. A circuit you have measured yourself is much less likely to surprise you than one from the internet.

### 5. Check what is in stock before you design around a part

One board lost its reverse-polarity diode because the part was not in stock, and several resistor and capacitor values had to be swapped for what was on hand. Look at the parts room and the distributor's stock first, and choose values that are easy to get.

### 6. Check every footprint against the real part

Print the PCB at 1:1 on paper and put the real parts on it before you order: the barrel jack, the fuse holder, the buttons, the Curiosity Nano. We had a jack that faced the wrong way, a fuse holder that did not fit and a button that was rotated. None of these shows up in the design rule check.

### 7. Add test points, LEDs and a debug button

They cost a few cents and save hours. A power LED, a heartbeat LED and a test point on every signal that leaves the board let you find a problem with only a multimeter.

## While you build and program

### 8. Order spares of the parts that are easy to damage

Sensors and chips get bent, overheated or lost. One of us ordered four of each main part: one for the breadboard, one for the PCB and two spares. It is cheap insurance.

### 9. Power the board before the microcontroller goes on it

Solder the power parts first and measure the regulated voltage with a multimeter. Only then plug in the Curiosity Nano. It is in the check-off instructions for a reason.

### 10. Put a test mode in every program

Our hub has a cable test that shows every input on an LED, and two of the sensing boards print their readings to the computer. Write this first, not last. It is also the fastest way to show at the check-off that your board works.

### 11. Connect the boards to each other as early as you can

Do not wait until every program is finished. As soon as two boards exist, connect them and send one signal, for example a heartbeat. We connected everything at the end, and a lot of malfunctions appeared then.

## For the team

### 12. Plan the stretch goals so the project works without them

Decide what the minimum working system is and build that first. Our real-time clock was a stretch goal, and because the reminders did not depend on it, we could still demonstrate the system without it.

### 13. Update the team website every time something changes

Our team block diagram was correct in October and wrong by December, because the boards changed and the page did not. Give the team pages one owner and update them in the same week as the change. It is much less work than rebuilding the page at the end, and everyone designs from the same version.

### 14. Keep your individual datasheet and the team report in step

The team report links to four datasheets. A pin table that differs between a datasheet and the team page causes confusion when the boards are connected. When you change your board, change both.

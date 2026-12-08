---
title: Lessons Learned
---

# Lessons Learned

**Last updated:** December 2026

This page looks back at the project as a team: what went wrong or right, and what we learned from it. What we would change in the design because of these lessons is on the [Version 2.0](10-version-2.md) page, and our advice to the next class is on the [Recommendations for Future Students](11-recommendations.md) page.

## What we learned

### 1. One connector pinout, checked on every board before the PCBs are ordered

Our team table said which signal is on which cable pin. The hub and two of the sensing boards followed it. On the weight board the header was laid out in a different order, and in the final build its cable was joined with jumper wires. A ten-minute review with all four schematics side by side, pin by pin, before ordering would have caught this. The same review should include the direction of every signal and which board has the pull-up or pull-down resistor.

### 2. Decide the logic voltage first, then design the power supply for it

Every board has a 5 V regulator because the course power circuit is a 9 V adapter and an L7805. But all our cable signals are 3.3 V. The boards handle this in different ways (the cap board, for example, feeds its 5 V into the Curiosity Nano, which then makes the 3.3 V), and the environment board in the end ran from USB power so that everything was at 3.3 V. Next time we would agree on "3.3 V everywhere" on day one and put a 3.3 V regulator on every board.

### 3. Footprints have to be checked against the real part

Several problems came from footprints, not from the circuits: a barrel jack that faced into the board, a fuse holder that did not fit, a push button rotated on its footprint, and Curiosity Nano sockets that did not hold the pins well. None of them shows up in the electrical rule check. Printing the board at 1:1 on paper and placing the real parts on it finds them in minutes.

### 4. Connect the boards early, even when they are not finished

We wrote and tested the four programs separately and connected everything at the end of the semester. A lot of malfunctions appeared when the boards were first connected. Some functions that were designed are not in the final programs: the hub does not use the weight level for a decision, the heartbeat check is switched off, and the cap board's serial link is not read. A first cable test in the week the boards arrived, with nothing but heartbeats, would have shown the problems earlier.

### 5. Test modes are worth the time

Every program has a test feature built in: the hub's cable test shows every input on an LED, the cap board has a self test and prints a status line, and the environment board prints every reading. With these it is possible to see on which side of a cable a problem is, without an oscilloscope on every wire.

### 6. Treat stretch goals as optional from the start

The real-time clock was planned as a stretch goal on the hub. The final hub program does not depend on it: it times the doses with a software counter, so the reminders work without the clock chip. Planning the "must have" path so that it works without the stretch goals is something we would do again.

### 7. Keep the team documents up to date with the boards

Our team block diagram was drawn in October and then fell behind: sensors changed, pins moved, and parts were chosen, but the team page still showed the first design until this final report. One owner for the team diagram, and an update every time a board changes, would keep one version that everyone can trust.

## The lessons in one table

*Table 1: Summary of the lessons*

| # | What happened | What we learned |
|:-:|---|---|
| 1 | One board had its cable header in a different pin order and needed jumper wires | Review the connector pinout on all four schematics before ordering |
| 2 | Boards make 5 V but the cable signals are 3.3 V | Decide the logic voltage first and design the supply for it |
| 3 | Jack, fuse holder, button and socket footprints did not fit the real parts | Check every footprint against the real part |
| 4 | The boards were connected to each other only at the end, and a lot of malfunctions appeared then | Connect the boards early, even with unfinished programs |
| 5 | Every program has a test feature that shows its signals without extra equipment | Build a test mode into every program |
| 6 | The real-time clock, a stretch goal, was left out, and the reminders work without it | Make the "must have" path work without the stretch goals |
| 7 | The team block diagram fell behind the boards | Give the team documents one owner and update them with every change |

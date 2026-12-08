<div style="text-align:center; margin: 0 0 2.5rem;">

  <h1 style="font-size:2.6rem; font-weight:600; margin:0.2rem 0 0.3rem;">Project Aurora</h1>
  <p style="font-size:1.15rem; color:#555; margin:0 0 1.2rem;">
    A smart medication holder that reminds you when a dose is due
    and watches how the medication is stored
  </p>

  <hr style="width:60px; border:0; border-top:3px solid #2196F3; margin:0 auto 1.2rem;">

  <p style="font-size:1rem; margin:0.2rem 0;"><b>Team 102</b> · EGR 304 Embedded Systems Design · Fall 2026</p>
  <p style="font-size:0.95rem; color:#555; margin:0.2rem 0;">Arizona State University · Instructor: Zane Reynolds</p>

  <p style="font-size:0.95rem; margin:1rem 0 0;">
    Arya Padiyar · Natalia Castillo-Diaz · Taylor Callo · Sam Kholmuminov
  </p>

  <p style="font-size:0.95rem; margin:0.6rem 0 0;"><b>Final report · December 2026</b></p>

  <img src="image/team102-qr.png" alt="QR code to the Project Aurora website" width="150" style="margin-top:1.5rem;">
  <p style="font-size:0.85rem; color:#777; margin:0.3rem 0 0;">Scan to open this site</p>

</div>

## Team Introduction

Team 102 designed and built Project Aurora in EGR 304: Embedded Systems Design at Arizona State University. Project Aurora is a smart medication holder for people who take medication every day. It reminds the user with sound and light when a dose is due, measures the weight of the dose, notices when the bottle cap is opened, and watches the temperature and the light where the medication is stored.

The final prototype is four circuit boards, one designed and built by each teammate. Every board has its own PIC18F57Q43 Curiosity Nano microcontroller and its own program. The boards are connected in a hub-and-spoke layout with three 8-pin ribbon cables: the Reminder & Alerts board is the hub, and the three sensing boards each have one cable to it.

[![The four Project Aurora boards](image/final/project-aurora-boards.jpg){ width="420" }](image/final/project-aurora-boards.jpg)

**Figure 1:** The four Project Aurora boards and their ribbon cables on the bench during integration testing. The hub with its LEDs and speaker is at the top right. Click the image to enlarge it. A labelled version is on the [Final System](08-final-system.md) page.

## What we built

| Board | Owner | What it does in the final system |
|---|---|---|
| Reminder & Alerts (hub) | Taylor Callo | Times the doses, reminds the user with a speaker and a bright LED, shows Ready / Taken / Error on status LEDs, and reads the signals from the three sensing boards |
| Weight Sensing | Natalia Castillo-Diaz | Measures the weight on a 100 g load cell and sends it to the hub as an analog level |
| Cap / Lid Sensing | Arya Padiyar | Uses a photoresistor under the cap to detect when the bottle is opened, and reports open / closed and sensor faults to the hub |
| Storage Environment | Sam Kholmuminov | Measures temperature and light in the storage area and tells the hub when they are outside the safe range |

## How to read this report

This website documents the whole project, from the first team meeting to the finished boards. The pages are in the order the work was done. Each one opens from the tabs at the top of the site.

1. [Team Organization](02-Team-Organization.md): our team charter and product mission statement
2. [User Needs and Benchmarking](03-User-Needs-and%20Benchmarking.md): the products we studied, the user needs we took from their reviews, and which needs the final prototype addresses
3. [Product Requirements](04-Product-Requirements.md): the requirements we wrote from those needs, and the final status of each one
4. [Design Ideation](05-design-ideation.md): our 100 ideas, the three product concepts, and the design we selected to build
5. [Block Diagram](06-team-block-diagram.md): the final team block diagram and the pin table of every ribbon cable
6. [Software](07-Software%20Proposal.md): what each board's program does, the process diagrams, the message structure and the code
7. [Final System](08-final-system.md): the finished system, what we demonstrated and the problems we solved
8. [Version 2.0](10-version-2.md): what we would change in a second version of the system
9. [Lessons Learned](09-lessons-learned.md): what we learned as a team
10. [Recommendations for Future Students](11-recommendations.md): our advice to the next teams
11. [Appendix](Appendix/index.md): the full team organization plan and the source code of all four boards

The User Needs, Product Requirements and Design Ideation pages were written early in the semester. Each of them has a section called "Updates for the final report" that says what was changed, and the Block Diagram page has a table of what changed since its first version.

The details of each board (component selection, schematic, bill of materials, power budget and PCB) are in the individual datasheets below.

## Team Members Datasheet links

| **Team Member**        | **Board** |**Ind Datasheet Links** |
| ---------------------- | --------- | -----------------------|
| Sam Kholmuminov | Storage Environment | [Sam Datasheet](https://noblechief117.github.io/) |
| Natalia Castillo-Diaz | Weight Sensing | [Natalia Datasheet](https://njcasti6.github.io/njcasti6__EGR304_F26.github.io/) |
| Taylor Callo | Reminder & Alerts (hub) | [Taylor Datasheet](https://tcallo.github.io/tcallo_EGR304_F26.github.io/) |
| Arya Padiyar | Cap / Lid Sensing | [Arya Datasheet](https://pxdiyar.github.io/aryapadiyar.github.io/) |

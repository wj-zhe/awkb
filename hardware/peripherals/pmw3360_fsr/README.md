# PMW3360 Sensor PCB

PMW3360 optical trackball sensor PCB derived from the Bastard Keyboards Charybdis design, modified with a dedicated connector for an FSR (force-sensing resistor).

## Bill of Materials (BOM)

| No. | Reference | Value | Qty | Notes |
| --: | :--- | :--- | :---: | :--- |
| 1 | C1 | 2.2uF | 1 | SMD capacitor (1206 hand-solder footprint) |
| 2 | C2 | 10uF | 1 | SMD capacitor (1206 hand-solder footprint) |
| 3 | C3, C6 | 4.7uF | 2 | SMD capacitor (1206 hand-solder footprint) |
| 4 | C4, C5 | 1uF | 2 | SMD capacitor (1206 hand-solder footprint) |
| 5 | IC1 | AP7331-WG-7 | 1 | Low-dropout (LDO) voltage regulator ([Datasheet](http://rs-online.com)) |
| 6 | J1 | [Hong Cheng HC-FPC-0.5-7P-FH20](https://lcsc.com) | 1 | 0.5mm pitch 7-pin horizontal flip FPC/FFC connector |
| 7 | J2 | [Screw Terminals 2 pin 2.54mm](https://abelectronics.co.uk) | 1 | 2.54mm pitch 2-pin horizontal screw terminal block |
| 8 | R1, R2*, R5 | 10k | 3 | SMD resistor (1206 hand-solder footprint) |
| 9 | R3* | 15k | 1 | SMD resistor (1206 hand-solder footprint) |
| 10 | R4 | 39 | 1 | 39Ω SMD resistor (1206 hand-solder footprint) |
| 11 | U1 | XC6206P332MR | 1 | 3.3V LDO voltage regulator, SOT-23 ([Datasheet](https://torexsemi.com)) |
| 12 | U2 | PMW3360DM-T2QU | 1 | Optical gaming/trackball navigation sensor (DIP-16) |
| 13 | FSR Sensor | [RP-C7.6LT-LF2](https://film-sensor.com) | 1 | 7.6mm low-force (2g–1.5kg) thin-film FSR; resistance decreases with pressure. |

> **(\*) Voltage Regulator Note:** If you use a fixed 2.0V `AP7331`, omit `R2` and `R3`. If you use an adjustable `AP7331`, populate `R2` and `R3` to set the output voltage. All passive components use **1206** packages.

### Case, Hardware & Fabricated Parts

| Part | Qty | Material / Spec | Notes |
| :--- | :---: | :--- | :--- |
| [**Trackball Holder**](<case/PMW3360 FSR trackball holder.step>) | 1 | 3D Print (PLA / PETG / Resin) | Holds the sensor PCB, roller bearings, and trackball |
| [**Bottom Plate**](<case/PCB_bottom_plate/pmw3360_fsr-bottom plate.dxf>) | 1 | Laser Cut (1.5–2mm Acrylic / FR4 / Steel) | Bottom mounting plate *(must be chamfered at the FSR screw hole)* |
| **Threaded Standoff Inserts** | 2 | M2 × 5mm Brass (`<3.5mm` OD) | Drop-in spacer pillars placed inside the two `3.5mm` through-holes (**no heat-melting needed**) |
| **Stack Screws (Standard)** | 3 | M2 × 3mm (Button / Flat Head) | Two fasten both ends of the first standoff insert; the third fastens the top end of the second standoff insert |
| **Stack Screw (Countersunk)** | 1 | M2 × 4mm (Countersunk) | Fastens the bottom end of the second standoff insert through the chamfered bottom plate (next to the FSR area) |
| **Trackball Roller Bearings (`JS6837-3C1L4M3`)** | 3 | `683ZZ` (`7mm` OD × `3mm` W) + `M3 × 4mm` shaft | Threaded bearing rollers for smooth trackball support ([AliExpress](https://aliexpress.com) / [Spec](https://zotybearing.com)) |
| **Rubber Foot Pad (FSR Actuator)** | 1 | `6–8mm` diameter × `3mm` height | Glued directly underneath the FSR sensor to transfer downward press force onto the sensing zone |
| **Half-Circle Rubber Feet** | — | Silicone / Polyurethane bumpers | Placed around the remaining edges of the bottom plate to level and stabilize the trackball module |

## Build Guide

1. **Solder SMD Components & Connectors:**
   * Populate all 1206 capacitors and resistors (`C1`–`C6`, `R1`–`R5`), the two
     voltage regulators (`IC1`, `U1`), the `0.5mm` 7-pin FPC connector (`J1`),
     the 2-pin screw terminal (`J2`), and the `PMW3360` optical sensor (`U2`)
     onto the PCB.
   * Clean flux residue thoroughly around the `PMW3360` sensor lens area before
     attaching the optical lens.

2. **Install Bearings & Drop-In Standoff Inserts:**
   * Screw the **3× `JS6837-3C1L4M3` threaded roller bearings** into the three
     bearing mounts inside the 3D-printed trackball holder.
   * Drop **1× M2 × 5mm brass threaded insert** into each of the **two `3.5mm`
     through-holes** on the trackball holder. Because the holes (`3.5mm`) are
     slightly wider than the inserts, they slide straight in without any
     heat-setting or melting.

3. **Prepare the Bottom Plate (Chamfering):**
   * Before assembling the stack, **chamfer the mounting hole on the FSR side**
     of the laser-cut bottom plate so the **M2 × 4mm countersunk screw** sits
     completely flush with the plate surface.

4. **Assemble the Vertical Stack (2-Hole Clamping):**
   * Stack the **Bottom Plate** (bottom), **PMW3360 Sensor PCB** (middle), and
     **3D-Printed Trackball Holder** (top) vertically, aligning the **two
     through-holes** and the **2× drop-in `M2 × 5mm` standoff inserts** inside
     them.
   * **Hole 1 (Standard side):** Thread **1× M2 × 3mm** screw from the top and
     **1× M2 × 3mm** screw from the bottom into the first standoff insert.
   * **Hole 2 (FSR side):** Thread **1× M2 × 3mm** screw from the top and **1×
     M2 × 4mm countersunk screw** from the chamfered bottom plate into the
     second standoff insert.

5. **Adhere the FSR Sensor & Rubber Feet:**
   * Connect the **RP-C7.6LT-LF2 FSR sensor** leads to the 2-pin screw terminal
     (`J2`) and glue the circular sensing head flat onto the designated spot on
     the bottom plate where countersunk screw is.
   * Glue **1× `6–8mm` diameter, `3mm` high rubber foot pad** directly
     underneath the center of the FSR sensor so downward weight from the
     trackball module presses evenly onto the sensing zone.
   * Stick **half-circle rubber feet** along the other perimeter areas of the
     bottom plate to keep the trackball housing level and wobble-free on your
     desk.
   * **Reference image**: <br>
      <a href="../../../docs/rev4/"><img src="../../../docs/rev4/trackball holder bottom.jpeg" height="450" alt="FSR location and foot-pad glueing position Reference"></a>

6. **Connect to Main PCB:**
   * Insert the **0.5mm 7-pin FPC ribbon cable** into `J1` and connect it to the
     main keyboard's MCU holder PCB, then drop the trackball into the cup.

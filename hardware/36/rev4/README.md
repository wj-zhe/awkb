# AWKB rev4 Hardware

## Case and printed parts
- [Curved case step file](<CASE/AWKB rev4 curvature case.step>)
- [Curved case bottom plate dxf file](<CASE/AWKB rev4 curvature case bottom plate.dxf>)

## Bill of Materials (BOM)

<!-- <Table: part, quantity, notes, link. Add `hardware/bom.csv`. Estimated cost.> -->

| No.  | Component | Qty | Notes |
| :---: | :--- | ---: | :--- |
| 1 | [IPXSM66AL (I-PEX P/N 20279-001E-03)](https://www.lcsc.com/product-detail/C20530486.html?s_z=n_q_ipx%252020279-001e&spm=wm.fly.bg.0.xh&lcsc_vid=FgcMX1NWE1NfV1UCTwJcBVcFFFIPVABWElZXU1JTQVQxVlNfT1NYVlBTTlBYUjsOAxUeFF5JWBYZEEoKFBINSQcJGk4NBhADEA4cHktXQ1JeSQwSGg0%3D) | 48 | IPEX Gen 4 coaxial / board-to-board receptacle |
| 2 | [PJ-320A](https://www.lcsc.com/product-detail/C2884926.html?s_z=n_q_PJ-320A&spm=wm.fly.bg.0.xh&lcsc_vid=FgcMX1NWE1NfV1UCTwJcBVcFFFIPVABWElZXU1JTQVQxVlNfT1NYVVBRT1hdXjsOAxUeFF5JWBYZEEoKFBINSQcJGk4dAgUUFAk%3D) | 2 | 3.5mm 4-pole TRRS audio jack socket |
| 3 | [1N4148WS](https://www.lcsc.com/product-detail/C5345963.html?s_z=n_q_1n4148ws) | 46 | SOD-323 switching diode *(reverse direction on thumb row)* |
| 4 | [FPC0510-4RL-TAG](https://www.lcsc.com/product-detail/C53055543.html?s_z=n_q_p_FPC0510-04RL&spm=wm.ssy.bg.0.stp&lcsc_vid=FgcMX1NWE1NfV1UCTwJcBVcFFFIPVABWElZXU1JTQVQxVlNfT1NYVVFQRVdXVDsOAxUeFF5JWBYZEEoKFBINSQcJGk4dAgUUFAk%3D) | 24 | 0.5mm pitch 10-pin FPC/FFC connector |
| 5 | [HC-FPC-0.5-7P-FH20](https://www.lcsc.com/product-detail/C49166752.html?s_z=n_q_fpc-0.5-7p&spm=wm.fly.bg.1.xh&lcsc_vid=FgcMX1NWE1NfV1UCTwJcBVcFFFIPVABWElZXU1JTQVQxVlNfT1NYVVBTQVlcUjsOAxUeFF5JWBYZEEoKFBINSQcJGk4dAgUUFAk%3D) | 1 | 0.5mm pitch 7-pin FPC/FFC connector |
| 6 | Seeeduino XIAO RP2040 | 2 | Microcontroller board (Seeed XIAO RP2040) |
| 7 | [Brass Hotswap Socket (Mill-Max style)](https://www.digikey.at/en/product-highlight/m/millmax/3305-series-open-bottom-receptacles) | 72 | 2 per keyswitch PCB; accepts `0.64–0.94mm` (`0.7–0.9mm`) pins, `~3mm` (`3.30mm`) length, `~2mm` (`1.96mm`) flange diameter |
| 8 | IPEX-4 (MHF4) Coaxial Cable (3–5mm) | 24 | Connects top & bottom keyswitch PCBs to the middle hub PCB via `IPXSM66AL` |

### Case & Fabricated Parts

| Part | Qty | Material / Process | Notes |
| :--- | :---: | :--- | :--- |
| [**Curved Case Parts (Left & Right)**](<CASE/AWKB rev4 curvature case.step>) | 1 set | 3D Print (PLA / PETG / Resin) | Sized for **M2 wire thread inserts (Helicoils)** glued in place (do not use standard brass heat-set inserts) |
| [**Bottom Plate (Left & Right)**](<CASE/AWKB rev4 curvature case bottom plate.dxf>) | 1 set | Laser Cut (1.5–2mm Acrylic / FR4 / Steel) | Or 3D-print if exported as STL/STEP |
| **M2 Wire Thread Inserts (Helicoil)** | 28 | M2 × `0.4` × `L`mm (304 Stainless Steel) | Thin coiled wire thread inserts glued into the 3D-printed M2 holes (instead of bulky brass heat-set inserts) |
| **Case Screws** | 30 | M2 × 5 mm (Button Head) | Secures bottom plate and internal mounts, locks horizontal thumb cluster position |
| [**Flush Nuts**](https://www.amazon.com/dp/B07TF6LHNP?lv=shuf&channelId=500&plpRedirect=mhFallback) | 4 | M2 × 2mm | Secures bottom plate and internal mounts, locks horizontal thumb cluster position |
| **Washers** | 4 | 4.5 x 8 mm Nylon (or PVC) | Use **nylon/plastic washers** if touching PCB traces to prevent shorts |

## Build Guide

1. **Verify Parts & Orientation:** Gather all components from the BOM above and
   double-check part orientations before applying solder.

2. **Populate Keyswitch PCBs (Hub vs. Outer PCBs):** Each 3-key column or
   thumb-row uses a **middle hub PCB** that bridges the top and bottom switch
   PCBs. Only solder the connectors each PCB position actually needs:

   * **Middle Hub PCBs:** Solder **2× `IPXSM66AL`** coaxial receptacles (one for
     the top PCB, one for the bottom PCB) and **1× `FPC0510-04RL-TAG`** 0.5mm
     FPC socket.
   * **Top & Bottom Switch PCBs:** Solder **1× `IPXSM66AL`** coaxial receptacle
     each (no FPC socket needed).
   * **Hotswap Sockets:** Install **2× Mill-Max `3305-1` (or `7305`) hotswap
     sockets** (or compatible brass pin receptacles: `0.7–0.9mm` pin ID, `3mm`
     length, `2mm` head diameter) into each keyswitch PCB.
   * **Reference image**: <br>
      <a href="../../../docs/rev4/"><img src="../../../docs/rev4/bottom view with labels.png" height="450" alt="Visual Wiring Reference"></a>

   * **Soldering Tip:** Use a hot air rework station (heat gun) or hot plate for
     the 0.5mm-pitch FPC sockets to ensure clean joints without bridging pins.
   * **⚠️ Important — Thumb Row Diodes:** Pay close attention to diode polarity
     on the thumb cluster keyswitch plate—the diode direction is **reversed**
     compared to the main finger columns.

3. **Socket & Mount the MCU:** Solder the female pin socket headers onto the MCU
holder PCB, solder male pin headers onto the Seeed XIAO RP2040 (if not
pre-soldered), and press the MCU firmly into the sockets.

4. **Connect & Test Before Final Assembly:**
   * Bridge the **top and bottom keyswitch PCBs** to each **middle hub PCB**
     using **3–5mm IPEX-4 (MHF4) coaxial cables** on the `IPXSM66AL`
     receptacles.
   * Run the **0.5mm 10-pin FPC ribbon cables** from the **middle hub PCBs** to
     the MCU holder PCB, and connect the FSR sensor and PMW3360 trackball PCB.
   * Flash the firmware and verify that every key, the trackball, and the FSR
     auto-mouse trigger respond properly before closing the case.

5. **Final Case Assembly:**
   * **Install M2 Wire Thread Inserts:** Insert and glue the **thin M2 coiled
     wire thread inserts (Helicoil style)** into the M2 mounting holes on each
     3D-printed case part (instead of melted brass heat-set inserts). Let the
     adhesive cure completely before tightening screws so the coils do not spin
     or pull out.
   * Install the electronics, trackball assembly, and keyswitches into the
     curved case, adjust the horizontal thumb cluster position for comfort, and
     secure the bottom plate with the M2 screws, flush nuts and washers.

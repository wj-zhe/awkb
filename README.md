# AWKB

A 36-key split ergonomic keyboard featuring a 5-pin square matrix, an adaptive
force-sensing resistor (FSR) auto-mouse layer, and a spin-to-scroll trackball.


[![AWKB rev4 Demo Video](https://youtu.be/z6FuYG88OkY/hqdefault.jpg)](https://youtu.be/z6FuYG88OkY)
<!-- [Watch the AWKB rev4 Typing & Spin-Scroll Demo on YouTube](https://youtu.be/z6FuYG88OkY) -->

## Highlights

- **MCU:** Powered by the Seeed XIAO RP2040.

- **5-Pin Square Matrix:** Supports up to 20 keys per half in theory, with 18
  keys populated per side using 6 sets of 3-row × 1-column (or 3-column × 1-row)
  combos for a simpler build.

- **Adaptive FSR Auto-Mouse Layer:** Uses a single FSR sensor (`GP26` by
  default) to detect a finger resting on the ball and automatically activate the
  mouse layer (layer 4). Instead of relying on a static threshold, the firmware
  tracks activity states (`IDLE`, `BALL_IDLE`, `TYPING`, `TRACKBALL_MOVE`) to
  dynamically adapt both the idle baseline (`thres`) and trigger margin
  (`delta`).

- **Spin-to-Scroll Trackball:** Rolling the ball in a circular motion switches
  directly into scrolling, with scroll direction and speed matching your
  rotation. A 4-gate check (consecutive 1/8 turns, continuous motion, turn
  angle, and step-distance consistency) prevents accidental triggers during
  normal cursor aiming. Traditional key-held layer scrolling is also included.

- **Adjustable Thumb Cluster:** Features a horizontally sliding mount, allowing
  you to fine-tune thumb key reach to match your hand geometry.

## Known Issues
  - In rare cases, the mouse layer can remain stuck after lifting a finger from
    the trackball.
  - Spin-scroll response is functional but still being tuned for smoother feel.

## Revisions & Documentation

- **rev4 (Active — Daily Driver)**
  - [Hardware, BOM & Build Guide](hardware/36/rev4/README.md)
  - [PMW3360 Trackball Sensor PCB & BOM](hardware/peripherals/pmw3360_fsr/README.md)
  - [Trackball & FSR Configuration](firmware/36/rev4/README.md)
  - [Firmware & Gesture Configuration](firmware/36/rev4/keymaps/fsr_trackball)

## Gallery

| Hero View | Exploded View 1 | Exploded View 2 |
| :---: | :---: | :---: |
| ![AWKB rev4](docs/rev4/trackball%20close-up.jpeg) | ![Exploded View](docs/rev4/Exploded%20view%20backside.png) | ![Exploded View](docs/rev4/Exploded%20view%20-%20right%20side%20only.png) |

<!-- *(Tip: Drag and drop your typing/spin-scroll `.mp4` demo directly into GitHub's web editor here so it renders as an inline player.)* -->

## Keymap

![Keymap Layout](docs/rev4/keymap%20-%20fsr%20trackball.png)

## Trackball & Gestures Summary
For full `config.h` macro tables and troubleshooting steps, see the [rev4
Firmware Configuration Guide](firmware/36/rev4/README.md).

### FSR Auto-Mouse Layer
- **How it works:** Raw ADC readings on `FSR_PIN` (`GP26`) are smoothed via a
  moving average (`ma.ma`) with slow drift correction (`ma.corr`). When `ma.ma -
  thres > delta` and you have not typed within `TAPPING_TERM`, layer 4 activates
  automatically.

- **Dynamic Calibration:** Pattern matching updates the idle baseline (`thres`)
  after release/idle sequences and adjusts the trigger margin (`delta`, clamped
  between `FSR_DELTA_MIN = 8` and `FSR_DELTA_MAX = 31`) after press-and-release
  cycles.

- **Key Tuning Macros:** Adjust sensitivity with `FSR_DELTA_MIN` /
  `FSR_DELTA_MAX`, tracking speed with `FSR_THRES_SHIFT_BIAS`, or enable live
  state logging via `FSR_DEBUG` (requires `CONSOLE_ENABLE`).

### Spin Scroll (Circular Gesture)
- **How it works:** Rolling the ball in a circle enters scroll mode once 4
  conditions pass: consecutive 1/8-turn sectors (`SPIN_CONFIRM = 3`), continuous
  motion (`SPIN_MOVE_MASK = 0x7`), valid turn angles (`SPIN_TURN_COT = 173`),
  and consistent step lengths (`SPIN_DIST_MIN = 50`, `SPIN_DIST_PCT = 75`).

- **Direction & Exit:** Clockwise rotation scrolls down by default
  (`SPIN_SCROLL_SIGN = -1`). Scrolling exits after `SPIN_EXIT_BACK = 2` reverse
  1/8 turns or `SPIN_TIMEOUT_MS = 200` ms of inactivity.

### Layer Scroll (Key-Held Scroll)
- **How it works:** When a scroll-enabled layer is active, trackball movement
  converts directly into scroll ticks instead of cursor movement.

- **Controls:** Configure default scroll layers via the `kb_scroll_layer`
  bitmask in `keyboard_pre_init_user()`, or toggle scrolling at runtime on the
  current layer with the `ENB_SC` keycode. Scroll acceleration scales smoothly
  between `KB_DIV_SLOW` (`12`) and `KB_DIV_FAST` (`4`).


## License & Credits
This repository uses separate open-source licenses for firmware, hardware, and documentation:
- **Firmware (`firmware/`):** Licensed under the [GNU General Public License v2.0 or later](firmware/LICENSE).
- **Hardware (`hardware/`):** Licensed under the [CERN Open Hardware Licence Version 2 - Permissive (CERN-OHL-P-2.0)](hardware/LICENSE).
- **Documentation & Media (`docs/`, `README.md`):** Licensed under [Creative Commons Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)](docs/LICENSE).

### Credits
- **[QMK Firmware](https://qmk.fm):** Built on QMK, using its official pointing device / trackball sensor driver and official documentation examples as the starting point for layer scrolling.
- **[Bastard Keyboards Charybdis](https://github.com):** Keywell curvature was inspired by the Charybdis.
- **[Claude (Anthropic)](https://anthropic.com):** Assisted with tweaking the layer-scroll implementation and developing the spin-to-scroll gesture algorithm.

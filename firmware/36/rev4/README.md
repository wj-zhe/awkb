# Trackball configuration

All options are plain macros. Set them in `config.h` (for example `#define
KB_DIV_SLOW 20`) to override the defaults in `trackball.c`, so you don't need to
edit the source. The feature builds with `POINTING_DEVICE_ENABLE`.

## Spin scroll (circular gesture)

Rolling the ball in a circle starts scrolling. The direction follows the
rotation, and the speed follows how fast you roll. A spin starts only when all
of these pass:

1. **Eighths in a row:** enough consecutive 1/8 turns in one direction.
2. **Continuous motion:** the ball moved for the last few reports.
3. **Turn angle:** the path really turned (a straight stroke fails).
4. **Even, long enough steps:** the step lengths are similar and add up to a minimum.

**Entry**

| Option | Default | Meaning |
|---|---|---|
| `SPIN_CONFIRM` | 3 | 1/8 turns in a row needed to start (max 15). Lower is quicker but easier to trigger by accident. |
| `SPIN_DEBOUNCE` | 2 | Reports a new sector must persist, which filters noise at sector boundaries. |
| `SPIN_MIN_SPEED` | 2 | Reports with `\|x\|+\|y\|` below this are ignored. |
| `SPIN_MOVE_MASK` | 0x7 | The last N reports must all be moving (one bit per report). `0` disables. |

**Turn-angle gate**

| Option | Default | Meaning |
|---|---|---|
| `SPIN_SEG_MIN` | 6 | Each movement segment needs at least this length to give an angle. |
| `SPIN_TURN_COT` | 173 | Allowed turn angle between segments: `100` = 45° to 135°, `173` = 30° to 150°, `58` = 60° to 120°. A wider window is more forgiving. |

**Step-distance gate**

| Option | Default | Meaning |
|---|---|---|
| `SPIN_DIST_N` | 3 | Steps compared (2 to 4). Entry needs N + 1 steps, because the first segment is not clean. |
| `SPIN_DIST_MIN` | 50 | Minimum total movement over those steps. Raise to reject small wiggles. `0` disables. |
| `SPIN_DIST_PCT` | 75 | No step may differ from the average by more than this percent. |

**Leaving**

| Option | Default | Meaning |
|---|---|---|
| `SPIN_EXIT_BACK` | 2 | 1/8 turns backward in a row that end scrolling (must be smaller than `SPIN_CONFIRM`). Those steps count toward starting the opposite direction. |
| `SPIN_TIMEOUT_MS` | 200 | No accepted step for this long ends the run. Raise for slow circles. |

**Output**

| Option | Default | Meaning |
|---|---|---|
| `SPIN_SHIFT_BASE` | 8 | Slowest rolling: 2^8 = 256 counts per tick. |
| `SPIN_SHIFT_MIN` | 2 | Fastest rolling: 2^2 = 4 counts per tick. |
| `SPIN_SCROLL_MAX` | 3 | Maximum ticks per report. |
| `SPIN_SCROLL_SIGN` | -1 | Set to `1` if the scroll direction is reversed. |

The compiler stops with an error if `SPIN_CONFIRM` is above 15, `SPIN_EXIT_BACK` is not smaller than `SPIN_CONFIRM`, or `SPIN_DIST_N` is outside 2 to 4.

**Tuning guide**

| Symptom | Try |
|---|---|
| Spin starts by accident while aiming | Raise `SPIN_DIST_MIN`, narrow `SPIN_TURN_COT` (for example 100), raise `SPIN_CONFIRM` |
| Real circles are missed or start late | Lower `SPIN_CONFIRM`, widen `SPIN_TURN_COT` (173 or more), raise `SPIN_DIST_PCT` |
| Scrolling stops during slow circles | Raise `SPIN_TIMEOUT_MS` |
| Direction sticks after reversing | Lower `SPIN_EXIT_BACK` to 1, or lower `SPIN_TIMEOUT_MS` |
| Scrolling too fast or too slow | Change `SPIN_SHIFT_BASE` and `SPIN_SHIFT_MIN` by 1 (each step is a factor of 2) |

## Layer scroll (key-held scroll)

While a scroll layer is active, ball movement is turned into wheel ticks and the cursor does not move.

- **Which layers scroll:** `kb_scroll_layer` is a bitmask set in `keymap.c` (`keyboard_pre_init_user`). Bit 0 is layer 1, bit 1 is layer 2, and so on. Example: layers 1 and 3 are `(1<<0) | (1<<2)`.
- **Toggle at runtime:** the `ENB_SC` keycode flips the current layer's bit.
- **Speed:** the number of ball counts needed for one tick changes smoothly with ball speed. A bigger divisor means slower scrolling.

| Option | Default | Meaning |
|---|---|---|
| `KB_DIV_SLOW` | 12 | Counts per tick when rolling slowly. Raise for slower, finer scrolling. |
| `KB_DIV_FAST` | 4 | Counts per tick when rolling fast. Raise for slower flicks. |
| `KB_SPD_LO` | 2 | Speed (`\|x\|+\|y\|` per report) at or below which the slow divisor applies. |
| `KB_SPD_HI` | 20 | Speed at or above which the fast divisor applies. Raise to delay the acceleration. |
| `KB_SCROLL_MAX` | 2 | Maximum ticks sent per report. |
| `SCROLL_CARRY` | 2 | Leftover movement kept between reports, in ticks (shared with spin scroll). Lower it if scrolling coasts after you stop. |

## Movement history (FSR builds only)

| Option | Default | Meaning |
|---|---|---|
| `TRACKBALL_MC_THRES` | 4 | The ball counts as "moving" after this many consecutive moving reports (1 to 31). Used by the FSR state logic. |

---

# FSR configuration

The FSR (force-sensing resistor) detects a finger resting on the ball and
switches to the mouse layer (layer 4). Instead of a fixed threshold, it learns
the idle level and the trigger margin while you use the keyboard. Enable it with
`FSR_ENABLE` together with `POINTING_DEVICE_ENABLE`.

| Option | Default | Meaning |
|---|---|---|
| `FSR_PIN` | `GP26` | ADC pin the FSR is wired to. |
| `FSR_DEBUG` | off | Define it to print one line per state change on the console. Requires `CONSOLE_ENABLE`. |

## How the trigger works

1. **Filter:** the raw reading is smoothed into `ma.ma`, with a slow average (`ma.corr`) correcting drift.
2. **State:** the firmware classifies what you are doing as one of `NA`, `IDLE`, `BALL_IDLE`, `TYPING` or `TRACKBALL_MOVE`. This is done in `housekeeping_task_user()` from the key idle time, the ball idle time and `TAPPING_TERM`.
3. **Adaptive idle level (`thres`):** it follows the filtered reading when a known pattern of states says no finger is pressing.
4. **Adaptive margin (`delta`):** it adapts when a press-then-release pattern is seen, and is limited to `FSR_DELTA_MIN` to `FSR_DELTA_MAX`.
5. **Output:** a finger is detected when `ma.ma - thres > delta`. Layer 4 turns on if you have not typed within `TAPPING_TERM`, and turns off when the signal drops.

## Idle level (`thres`)

The size of each step toward the filtered reading depends on how far away it is: a larger gap gives a slower step, up to the snap limit.

| Option | Default | Meaning |
|---|---|---|
| `FSR_A_MARGIN` | 20 | Pattern A (moved, stopped, released): the first reading must exceed the last by more than this to adapt. |
| `FSR_B_TOLERANCE` | 10 | Pattern B (typing interrupted): first and last readings must differ by less than this. |
| `FSR_THRES_SHIFT_MIN` | 1 | Fastest step: 1/2 of the gap. |
| `FSR_THRES_SHIFT_MAX` | 3 | Slowest step: 1/8 of the gap. |
| `FSR_THRES_SHIFT_BIAS` | 4 | Shifts all bands. Raise for faster tracking, lower for slower. |
| `FSR_THRES_SNAP` | 250 | Gaps at or above this jump straight to the reading. `0` disables. |

If your `fsr.c` still has the older three-band version, the equivalent options are `FSR_BAND_NEAR` (50), `FSR_BAND_MID` (100) and `FSR_BAND_FAR` (250).

## Trigger margin (`delta`)

| Option | Default | Meaning |
|---|---|---|
| `FSR_DELTA_SHIFT_MIN` | 1 | Fastest adaptation speed. |
| `FSR_DELTA_SHIFT_MAX` | 5 | Slowest adaptation speed. |
| `FSR_DELTA_SHIFT_BIAS` | 3 | Shifts the speed band. Raise for faster adaptation. |
| `FSR_DELTA_MIN` | 8 | Smallest allowed margin. Lower makes it more sensitive. |
| `FSR_DELTA_MAX` | 31 | Largest allowed margin. |

## Tracker

| Option | Default | Meaning |
|---|---|---|
| `FSR_RUN_SHIFT` | 2 | Weight of a new reading in each state's running average (1/4). |

## Set in the source

These aren't macros, so changing them means editing the source:

- the filter weights (0.7/0.3 and 0.9/0.1) in `fsr_filter()`
- the four state patterns (`FSR_PATTERN_A` to `FSR_PATTERN_D`)
- the long-idle time (9000 ms) and the layer number in `housekeeping_task_user()`

The filter and adaptation constants are applied once per housekeeping cycle. If you add features that change the scan rate, expect to retune them.

## Troubleshooting

| Symptom | Try |
|---|---|
| Mouse layer never turns on | Lower `FSR_DELTA_MIN`, or check `FSR_PIN` and the FPC wiring with `FSR_DEBUG` |
| Mouse layer turns on without a touch | Raise `FSR_DELTA_MIN`, or check for mechanical pressure on the sensor |
| Layer chatters near the threshold | Raise `FSR_DELTA_MIN`, or slow the margin with a higher `FSR_DELTA_SHIFT_BIAS` |
| Threshold drifts after a long session | Lower `FSR_THRES_SHIFT_BIAS` (faster tracking) or check the sensor mounting |

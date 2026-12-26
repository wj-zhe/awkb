// #include <math.h>

uint8_t kb_scroll_layer = 0;
bool kb_scroll = false;

/* ------------------------------------------------------------------ */
/* Movement history, shared by the FSR and the spin detector          */
/* One bit per report, newest in bit 0: was the ball moving?          */
/* ------------------------------------------------------------------ */
static uint32_t move_hist;

#ifdef FSR_ENABLE
#ifndef TRACKBALL_MC_THRES
#   define TRACKBALL_MC_THRES  4                                  // must be 1..31
#endif
#define MC_MASK             ((1u << TRACKBALL_MC_THRES) - 1)   // e.g. 4 -> 0b1111

bool t_move = false;

#endif // #ifdef FSR_ENABLE

/* ------------------------------------------------------------------ */
/* Scroll engine, shared by key-held scroll and spin scroll           */
/* ------------------------------------------------------------------ */

// Turns movement counts into wheel ticks.
//   acc   : keeps the remainder between reports (carried, not dropped)
//   delta : movement counts of this report (signed)
//   unit  : counts per tick
//   cap   : max |ticks| per report
// Returns signed ticks.
#ifndef SCROLL_CARRY
#   define SCROLL_CARRY  2     // leftover kept between reports, in ticks; a large value never limits it
#endif

static int scroll_ticks(int32_t *acc, int delta, int unit, int cap)
{
    *acc += delta;
    int ticks = clamp_int((int)(*acc / unit), -cap, cap);   // truncates toward zero
    *acc -= ticks * unit;
    *acc = clamp_int((int)*acc, -SCROLL_CARRY * unit, SCROLL_CARRY * unit);
    return ticks;
}

// ---- key-held scroll ----
// ---- speed-dependent divisor (counts per tick) ----
#ifndef KB_DIV_SLOW
#   define KB_DIV_SLOW  18     // counts per tick when rolling slowly
#endif
#ifndef KB_DIV_FAST
#   define KB_DIV_FAST   4     // counts per tick when rolling fast
#endif
#ifndef KB_SPD_LO
#   define KB_SPD_LO     2     // |x|+|y| per report at or below this: KB_DIV_SLOW
#endif
#ifndef KB_SPD_HI
#   define KB_SPD_HI    20     // |x|+|y| per report at or above this: KB_DIV_FAST
#endif
#ifndef KB_SCROLL_MAX
#   define KB_SCROLL_MAX    2      // max wheel ticks per report
#endif

static int32_t kb_acc_h, kb_acc_v;
static int32_t kb_spd;         // smoothed |x|+|y|, scaled by 16

// Counts per tick for this report: linear between KB_DIV_SLOW and KB_DIV_FAST.
static int kb_unit(uint16_t speed)
{
    kb_spd += ((int32_t)speed * 16 - kb_spd) / 2;                  // light smoothing
    int range = (KB_SPD_HI - KB_SPD_LO) * 16;
    int t     = clamp_int((int)kb_spd - KB_SPD_LO * 16, 0, range);
    return clamp_int(KB_DIV_SLOW + (KB_DIV_FAST - KB_DIV_SLOW) * t / range, 1, 1000);
}

// ---- spin scroll: speed picks the shift, so faster rolling accelerates ----
#ifndef SPIN_SHIFT_BASE
#   define SPIN_SHIFT_BASE  8      // shift for the slowest motion (2^8 = 256 counts per tick)
#endif
#ifndef SPIN_SHIFT_MIN
#   define SPIN_SHIFT_MIN   2      // shift for the fastest motion (2^2 = 4 counts per tick)
#endif
#ifndef SPIN_SCROLL_MAX
#   define SPIN_SCROLL_MAX  3      // max wheel ticks per report
#endif
#ifndef SPIN_SCROLL_SIGN
#   define SPIN_SCROLL_SIGN (-1)   // set to 1 if it scrolls the wrong way
#endif

static int32_t spin_acc;

/* ------------------------------------------------------------------ */
/* Spin (circular motion) detection: two states, bit-register based   */
/*                                                                     */
/* Every accepted 1/8 turn is shifted into two history registers,     */
/* newest in bit 0:                                                    */
/*     cw  : 1 for each clockwise eighth, 0 otherwise                  */
/*     ccw : 1 for each counter-clockwise eighth, 0 otherwise          */
/* A skipped sector shifts in two bits, so step size is kept. A step  */
/* in one direction shifts zeros into the other register, which is    */
/* what makes "in a row" automatic.                                    */
/*                                                                     */
/* Two more gates apply at entry only:                                 */
/*  - turn_hist: for each accepted step, did the path really TURN?    */
/*    The angle between the previous movement segment and the current */
/*    one must be inside a window (default 30..150 degrees), in the   */
/*    same direction as the step. Straight strokes fail this.          */
/*  - dist_hist: the lengths of the last SPIN_DIST_N segments must    */
/*    be even: none may differ from their average by more than        */
/*    SPIN_DIST_PCT percent.                                           */
/*                                                                     */
/*   IDLE   (spin_dir == 0): enter when the low SPIN_CONFIRM bits of  */
/*          cw (or ccw) are all 1, continuous motion, and both gates   */
/*          above pass.                                                */
/*   ACTIVE (spin_dir != 0): leave when the low SPIN_EXIT_BACK bits   */
/*          of the opposite register are all 1. Those bits stay in the */
/*          register, so they already count toward entering the        */
/*          opposite direction.                                        */
/*                                                                     */
/* One time rule: no accepted step for SPIN_TIMEOUT_MS clears the     */
/* registers and leaves ACTIVE.                                        */
/* ------------------------------------------------------------------ */

// ---- entry (IDLE) ----
#ifndef SPIN_CONFIRM
#   define SPIN_CONFIRM  3         // in 1/8 turns: 4 = 1/2 turn, 5 = 5/8, 6 = 3/4 (max 15)
#endif
#ifndef SPIN_DEBOUNCE
#   define SPIN_DEBOUNCE 2         // a new sector must be seen this many reports in a row
#endif
#ifndef SPIN_MIN_SPEED
#   define SPIN_MIN_SPEED 2        // |x|+|y| below this is ignored (slow aiming)
#endif
#ifndef SPIN_MOVE_MASK
#   define SPIN_MOVE_MASK  0x7     // IDLE: last 3 reports must all be moving; 0 disables
#endif

// ---- turn-angle gate (entry only) ----
#ifndef SPIN_SEG_MIN
#   define SPIN_SEG_MIN  6         // each segment needs |x|+|y| of at least this, else no angle
#endif
#ifndef SPIN_TURN_COT
#   define SPIN_TURN_COT 173       // cot(lower bound) * 100:
                                   //   100 = 45..135 deg,  173 = 30..150,  58 = 60..120
#endif

// ---- step-distance gate (entry only) ----
#ifndef SPIN_DIST_N
#   define SPIN_DIST_N   3         // clean steps compared (2..4). A run needs N+1 steps to
                                   // enter, because its first segment is not clean.
#endif
#ifndef SPIN_DIST_MIN
#   define SPIN_DIST_MIN 75        // min total |x|+|y| over the SPIN_DIST_N checked steps; 0 disables
#endif
#ifndef SPIN_DIST_PC
#   define SPIN_DIST_PCT 75        // max deviation of any step from the average, in percent
#endif

// ---- leaving (ACTIVE) ----
#ifndef SPIN_EXIT_BACK
#   define SPIN_EXIT_BACK  2       // 1/8-turns backward in a row that end ACTIVE
#endif

// ---- timing (both states) ----
#ifndef SPIN_TIMEOUT_MS
#   define SPIN_TIMEOUT_MS  200    // no accepted step for this long ends the run / ACTIVE
#endif

#if SPIN_CONFIRM > 15 || SPIN_EXIT_BACK >= SPIN_CONFIRM
#   error "SPIN_CONFIRM must be 15 or less, and SPIN_EXIT_BACK must be smaller than SPIN_CONFIRM"
#endif
#if SPIN_DIST_N < 2 || SPIN_DIST_N > 4
#   error "SPIN_DIST_N must be 2..4"
#endif

#define SPIN_ENTER_MASK  ((1u << SPIN_CONFIRM)     - 1)
#define SPIN_EXIT_MASK   ((1u << SPIN_EXIT_BACK)   - 1)
#define SPIN_TURN_MASK   ((1u << (SPIN_CONFIRM - 1)) - 1)   // the first step of a run has no turn
#define SPIN_DIST_MASK   (~0ull >> (64 - 16 * SPIN_DIST_N)) // N slots of 16 bits

static uint16_t cw;                // clockwise history, newest in bit 0
static uint16_t ccw;               // counter-clockwise history, newest in bit 0
static uint16_t turn_hist;         // 1 = that step's turn angle was inside the window
static uint64_t dist_hist;         // segment lengths, 16 bits each, newest in the low slot
static uint8_t  dist_cnt;          // how many clean lengths dist_hist holds (saturates at N)
static int8_t   last_sec = -1;     // current sector, 0..7
static int8_t   cand_sec = -1;     // sector waiting to be confirmed
static int8_t   cand_n;
static int8_t   spin_dir;          // 0 = IDLE, +1 / -1 = ACTIVE with that direction
static uint32_t step_t;            // time of last accepted step
static bool     step_jump;         // set by circle_step on a 135..225 degree jump

static int32_t  acc_x, acc_y;      // movement since the last accepted step (current segment)
static int32_t  seg_px, seg_py;    // previous segment vector

// 8 sectors, clockwise on screen (y positive = down):
// 0 right, 1 down-right, 2 down, 3 down-left, 4 left, 5 up-left, 6 up, 7 up-right
static inline int sector8(int16_t x, int16_t y)
{
    int ax = abs(x), ay = abs(y);

    if (ay * 5 < ax * 2) return (x > 0) ? 0 : 4;    // within ~22 deg of horizontal
    if (ax * 5 < ay * 2) return (y > 0) ? 2 : 6;    // within ~22 deg of vertical
    if (x > 0) return (y > 0) ? 1 : 7;
    return           (y > 0) ? 3 : 5;
}

// Returns the signed number of 1/8-turns moved (+ clockwise), usually -2..2.
// On a 135..225 degree jump it returns 0 and sets step_jump.
static int circle_step(int16_t x, int16_t y, uint16_t speed)
{
    step_jump = false;
    if (speed < SPIN_MIN_SPEED) return 0;

    int8_t sec = sector8(x, y);

    if (last_sec < 0) { last_sec = sec; return 0; }
    if (sec == last_sec) { cand_sec = -1; return 0; }

    // Debounce: the new sector must persist, which filters boundary flicker.
    if (sec != cand_sec) { cand_sec = sec; cand_n = 1; }
    else                 { cand_n++; }
    if (cand_n < SPIN_DEBOUNCE) return 0;
    cand_sec = -1;

    int d = (sec - last_sec) & 7;                    // 1..7, wraps for free
    last_sec = sec;

    if (d <= 2) return d;                            // 1 or 2 steps clockwise
    if (d >= 6) return d - 8;                        // 1 or 2 steps counter-clockwise
    step_jump = true;                                // jumped 135..225 deg
    return 0;
}

// Forget the current run (registers and segments). Keeps spin_dir and sector tracking.
static void spin_clear_run(void)
{
    cw = 0;  ccw = 0;  turn_hist = 0;
    dist_hist = 0;  dist_cnt = 0;
    acc_x = 0;  acc_y = 0;  seg_px = 0;  seg_py = 0;
}

static void spin_reset(void)
{
    spin_clear_run();
    spin_dir = 0;
    last_sec = -1;  cand_sec = -1;  cand_n = 0;
}

// Did the path turn, in the direction of `step`, by an angle inside the window?
// p = previous segment, c = current segment.
//   cross = |p||c| sin(angle)   dot = |p||c| cos(angle)
// 45..135 degrees  <=>  |cos| <= |sin|  <=>  |dot| <= |cross|  (no division, no lengths needed)
static bool turn_ok(int32_t px, int32_t py, int32_t cx, int32_t cy, int step)
{
    if (abs(px) + abs(py) < SPIN_SEG_MIN || abs(cx) + abs(cy) < SPIN_SEG_MIN) {
        return false;                                // too little movement to give an angle
    }

    int32_t cross = px * cy - py * cx;
    int32_t dot   = px * cx + py * cy;
    int32_t acr   = (cross < 0) ? -cross : cross;
    int32_t adt   = (dot   < 0) ? -dot   : dot;

    if (cross == 0 || (cross > 0) != (step > 0)) return false;   // not turning the step's way
    return (int64_t)adt * 100 <= (int64_t)acr * SPIN_TURN_COT;
}

// Are the newest SPIN_DIST_N segment lengths even?
// |d - avg| <= avg * PCT / 100 for each one, multiplied through by N to avoid the division.
static bool spin_dist_ok(void)
{
    if (dist_cnt < SPIN_DIST_N) return false;        // not enough clean steps yet

    uint32_t d[SPIN_DIST_N];
    uint32_t sum = 0;

    for (int k = 0; k < SPIN_DIST_N; k++) {
        d[k] = (uint32_t)((dist_hist >> (16 * k)) & 0xFFFF);
        sum += d[k];
    }

    if (sum < SPIN_DIST_MIN) return false;           // too little travel to be a deliberate spin

    for (int k = 0; k < SPIN_DIST_N; k++) {
        uint32_t scaled = d[k] * SPIN_DIST_N;
        uint32_t dev    = (scaled > sum) ? scaled - sum : sum - scaled;
        if (dev * 100 > sum * SPIN_DIST_PCT) return false;
    }
    return true;
}

static void spin_update(int16_t x, int16_t y, uint16_t speed)
{
    uint32_t now = timer_read32();

    int step = circle_step(x, y, speed);

    // The one time rule. Runs on every report, including x = y = 0.
    if ((cw | ccw | spin_dir) && timer_elapsed32(step_t) > SPIN_TIMEOUT_MS) {
        spin_clear_run();
        spin_dir = 0;
    }

    acc_x += x;  acc_y += y;                         // current segment

    if (step_jump) {                                 // 135..225 degree jump
        if (!spin_dir) spin_clear_run();             // not a circle (ignored while ACTIVE)
        return;
    }
    if (!step) return;

    // Entry needs continuous motion, which rejects arcs with pauses in them.
    if (!spin_dir && SPIN_MOVE_MASK && (move_hist & SPIN_MOVE_MASK) != SPIN_MOVE_MASK) {
        spin_clear_run();
        return;
    }

    // Record the step: |step| ones go into its own register, zeros into the other.
    int      n     = abs(step);
    uint16_t ones  = (1u << n) - 1;
    bool     first = !(cw | ccw);                    // first step of a run?
    cw     = (uint16_t)((cw  << n) | (step > 0 ? ones : 0));
    ccw    = (uint16_t)((ccw << n) | (step < 0 ? ones : 0));
    step_t = now;

    // Angle and length of the segment just completed.
    {
        int32_t cx = clamp_int(acc_x, -20000, 20000);     // keeps the products inside int32
        int32_t cy = clamp_int(acc_y, -20000, 20000);
        bool    ok = turn_ok(seg_px, seg_py, cx, cy, step);

        turn_hist = (uint16_t)((turn_hist << n) | (ok ? ones : 0));

        // The first segment of a run holds everything since the last clear, so it is not
        // a clean length and is skipped. A skipped sector counts as n steps of equal length.
        if (!first) {
            uint32_t len = (uint32_t)(abs(cx) + abs(cy)) / n;
            if (len > 0xFFFF) len = 0xFFFF;
            for (int k = 0; k < n; k++) {
                dist_hist = ((dist_hist << 16) | len) & SPIN_DIST_MASK;
            }
            dist_cnt = (uint8_t)clamp_int(dist_cnt + n, 0, SPIN_DIST_N);
        }

        seg_px = cx;  seg_py = cy;
        acc_x = 0;    acc_y = 0;
    }

    if (spin_dir) {
        // ACTIVE: leave when the opposite direction has run SPIN_EXIT_BACK eighths in a row.
        uint16_t opp = (spin_dir > 0) ? ccw : cw;
        if ((opp & SPIN_EXIT_MASK) == SPIN_EXIT_MASK) spin_dir = 0;
    } else {
        // IDLE: enter when the eighths in a row are enough and both gates pass.
        int8_t dir = ((cw  & SPIN_ENTER_MASK) == SPIN_ENTER_MASK) ?  1
                   : ((ccw & SPIN_ENTER_MASK) == SPIN_ENTER_MASK) ? -1 : 0;
        if (dir && (turn_hist & SPIN_TURN_MASK) == SPIN_TURN_MASK && spin_dist_ok()) {
            spin_dir = dir;
        }
    }
}

report_mouse_t pointing_device_task_user(report_mouse_t mouse_report) {

    uint16_t speed = abs(mouse_report.x) + abs(mouse_report.y);

    // One shared record of "was the ball moving", newest sample in bit 0.
    move_hist = (move_hist << 1) | (speed != 0);
#ifdef FSR_ENABLE
    t_move = (move_hist & MC_MASK) == MC_MASK;     // last N samples all 1
#endif

    if (kb_scroll) {
        // Key-held scroll. The detector is cleared so no stale direction is left over.
        spin_reset();
        spin_acc = 0;

        int unit = kb_unit(speed);
        mouse_report.h =  scroll_ticks(&kb_acc_h, mouse_report.x, unit, KB_SCROLL_MAX);
        mouse_report.v = -scroll_ticks(&kb_acc_v, mouse_report.y, unit, KB_SCROLL_MAX);

        // Clear the X and Y values of the mouse report
        mouse_report.x = 0;
        mouse_report.y = 0;

    } else {
        kb_spd = 0;

        // Called every report, including x = y = 0, so the timeout can end ACTIVE.
        spin_update(mouse_report.x, mouse_report.y, speed);

        if (spin_dir) {
            // Speed picks the shift (the band), so faster rolling scrolls faster.
            int shift = clamp_int(SPIN_SHIFT_BASE - ilog2_u16(speed), SPIN_SHIFT_MIN, SPIN_SHIFT_BASE);

            mouse_report.v = SPIN_SCROLL_SIGN * spin_dir
                           * scroll_ticks(&spin_acc, speed, 1 << shift, SPIN_SCROLL_MAX);

            // Uncomment to freeze the cursor while spin-scrolling:
            // mouse_report.x = 0;
            // mouse_report.y = 0;
        } else {
            spin_acc = 0;
        }
    }

    return mouse_report;
}

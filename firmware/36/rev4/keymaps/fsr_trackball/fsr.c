// Needs clamp_int() and ilog2_u16() from pointing_device_utils.h,
// which keymap.c includes before this file.
#include "analog.h"
#include <stdint.h>
#include <stdlib.h>

#ifndef FSR_PIN
#   define FSR_PIN GP26
#endif

// #define FSR_DEBUG               // uncomment: print one line per state change

struct idle_t {
    uint32_t k; // keypress idle timer
    uint32_t m; // mouse idle timer
} idle;

struct fsr_t {
    enum fsr_state_t : int8_t {
        NA = 0,
        IDLE,
        BALL_IDLE,
        TYPING,
        TRACKBALL_MOVE,
    } s;
#ifdef FSR_DEBUG
    int8_t prev_s;
#endif
} fsr;

/* ------------------------------------------------------------------ */
/* State-pattern tracker                                               */
/*                                                                     */
/* Remembers the newest 3 states (3 bits each) and the newest 3        */
/* readings (16 bits each) in lockstep. When the states match one of  */
/* the patterns below it reports which one, so the readings taken in  */
/* those states can be compared.                                       */
/* ------------------------------------------------------------------ */

#define FSR_STATE_BITS  3
#define FSR_STATE_MASK  ((1u << (3 * FSR_STATE_BITS)) - 1)   // 9 bits: newest 3 states

// Pack three states, oldest first: FSR_PACK3(a, b, c) = a -> b -> c
#define FSR_PACK3(a, b, c) \
    (((unsigned)(a) << (2 * FSR_STATE_BITS)) | ((unsigned)(b) << FSR_STATE_BITS) | (unsigned)(c))

#define FSR_PATTERN_A   FSR_PACK3(TRACKBALL_MOVE, BALL_IDLE,      NA)         // 4 -> 2 -> 0
#define FSR_PATTERN_B   FSR_PACK3(TYPING,         NA,             TYPING)     // 3 -> 0 -> 3
#define FSR_PATTERN_C   FSR_PACK3(NA,             BALL_IDLE,      NA)         // 0 -> 2 -> 0
#define FSR_PATTERN_D   FSR_PACK3(BALL_IDLE,      NA,             BALL_IDLE)  // 2 -> 0 -> 2

// What tracker_update() returns. The numbers are kept from the original code.
enum {
    FSR_HIT_NONE = 0,
    FSR_HIT_A    = 2,      // pattern A
    FSR_HIT_B    = 3,      // pattern B
    FSR_HIT_CD   = 4,      // pattern C or D
};

#define FSR_READ_BITS   16
#define FSR_READ_SLOT   0xFFFFull
#define FSR_READ_MASK   ((1ull << (3 * FSR_READ_BITS)) - 1)   // 48 bits: newest 3 readings

#define FSR_RUN_SHIFT   2      // weight of a new reading in a state's running average = 1/4

typedef struct {
    uint16_t states;      // packed state codes, 3 bits each, newest 3 kept (9 bits)
    uint64_t readings;    // packed readings, 16 bits each, newest 3 kept (48 bits)
    int      last_state;  // -1 = no sample yet
    uint16_t run_avg;     // moving average of the current state's run
} tracker_t;

#define TRACKER_INIT { 0, 0, -1, 0 }

static inline void tracker_out(const tracker_t *t, uint16_t out[3])
{
    out[0] = (uint16_t)((t->readings >> 32) & FSR_READ_SLOT);
    out[1] = (uint16_t)((t->readings >> 16) & FSR_READ_SLOT);
    out[2] = (uint16_t)( t->readings        & FSR_READ_SLOT);
}

// out[0..2] always receive the newest three readings, oldest first.
// Returns FSR_HIT_A / FSR_HIT_B / FSR_HIT_CD when the state pattern just completed,
// FSR_HIT_NONE otherwise.
static uint8_t tracker_update(tracker_t *t, uint8_t state, uint16_t reading, uint16_t out[3])
{
    // Same state as before: refresh the moving average, report, and leave.
    if (state == t->last_state) {
        t->run_avg += (reading - t->run_avg) >> FSR_RUN_SHIFT;
        t->readings = (t->readings & ~FSR_READ_SLOT) | t->run_avg;
        tracker_out(t, out);
        return FSR_HIT_NONE;
    }

    // State changed: seed a new run.
    t->last_state = state;
    t->run_avg    = reading;

    unsigned s = (state <= 7) ? (unsigned)state : 7u;

    t->states   = ((t->states   << FSR_STATE_BITS) | s)           & FSR_STATE_MASK;
    t->readings = ((t->readings << FSR_READ_BITS)  | reading)     & FSR_READ_MASK;

    tracker_out(t, out);

    if ((t->states == FSR_PATTERN_C) || (t->states == FSR_PATTERN_D)) return FSR_HIT_CD;
    if (t->states == FSR_PATTERN_B) return FSR_HIT_B;
    if (t->states == FSR_PATTERN_A) return FSR_HIT_A;
    return FSR_HIT_NONE;
}

/* ------------------------------------------------------------------ */
/* Tuning constants                                                    */
/* ------------------------------------------------------------------ */

// Moving the idle level (thres) toward the filtered reading
#define FSR_A_MARGIN      20   // pattern A: the first reading must exceed the last by more than this
#define FSR_B_TOLERANCE   10   // pattern B: first and last readings must differ by less than this

#define FSR_THRES_SHIFT_MIN   1   // fastest: 1/2 of the gap per update
#define FSR_THRES_SHIFT_MAX   3   // slowest: 1/8 of the gap per update
#define FSR_THRES_SHIFT_BIAS  4   // tuning knob: shift = log2(gap) - BIAS
#define FSR_THRES_SNAP      250   // gap at or above this: snap straight to ma (shift 0); 0 disables

// Adapting the trigger margin (delta)
#define FSR_DELTA_SHIFT_MIN   1
#define FSR_DELTA_SHIFT_MAX   5
#define FSR_DELTA_SHIFT_BIAS  3   // tuning knob: shift = log2(gap) - BIAS

static tracker_t fsr_tracker = TRACKER_INIT;

struct moving_avg_t {
    int16_t  ma;       // filtered reading
    int16_t  corr;     // slow average used to correct ma
    uint16_t thres;    // idle level
    int16_t  delta;    // trigger margin above thres
} ma;

/* ------------------------------------------------------------------ */
/* fsr_sense() and its four steps                                      */
/* ------------------------------------------------------------------ */

// Step 1: filter the raw reading into ma.ma and ma.corr.
static void fsr_filter(uint16_t reading)
{
    // [LATER] The constants below are per call, so the filter speed depends on how
    //         often this runs. Sampling on a fixed interval would make it time-based,
    //         but it changes your tuning, so only do it if you see a problem.

    int16_t adj = ma.ma - ma.corr;

    // Never negative: the tracker takes a uint16_t, and a negative value would wrap to ~65000.
    int next = (ma.ma * 7 + reading * 3) / 10 - adj;
    ma.ma = (int16_t)clamp_int(next, 0, INT16_MAX);

    ma.corr = (int16_t)((ma.corr * 9 + reading * 1) / 10);
}

// Step 2: feed the tracker with the current state and ma.ma.
static uint8_t fsr_track(uint16_t r[3])
{
    return tracker_update(&fsr_tracker, fsr.s, ma.ma, r);
}

// Step 3a: move the idle level toward ma.ma when a "finger is not pressing" pattern is seen.
// abd is the gap |ma - thres| measured BEFORE thres moves; the delta step reuses it.
static void fsr_adapt_thres(uint8_t hit, const uint16_t r[3], int16_t abd)
{
    bool settle = (hit == FSR_HIT_A && r[0] > r[2] + FSR_A_MARGIN)
               || (hit == FSR_HIT_B && abs(r[0] - r[2]) < FSR_B_TOLERANCE)
               || fsr.s == IDLE;
    if (!settle) return;

    int shift = clamp_int(ilog2_u16(abd) - FSR_THRES_SHIFT_BIAS,
                          FSR_THRES_SHIFT_MIN, FSR_THRES_SHIFT_MAX);
    if (FSR_THRES_SNAP && abd >= FSR_THRES_SNAP) shift = 0;

    // [LATER] Right-shift truncation makes thres stall up to (2^shift - 1) counts short
    //         when it rises. Adding half a step before the shift removes that bias, but it
    //         changes your tuning, so only do it if you see a problem.
    ma.thres += (ma.ma - ma.thres) >> shift;
}

// Step 3b: adapt the trigger margin when a pressed-then-released pattern is seen.
static void fsr_adapt_delta(uint8_t hit, const uint16_t r[3], int16_t abd)
{
    if ((hit == FSR_HIT_A || hit == FSR_HIT_CD) && r[0] < r[2]) {
        int shift = clamp_int(ilog2_u16(abd) - FSR_DELTA_SHIFT_BIAS,
                              FSR_DELTA_SHIFT_MIN, FSR_DELTA_SHIFT_MAX);
        ma.delta += ((ma.ma - ma.thres) - ma.delta) >> shift;
    }
}

#define FSR_DELTA_MIN  12      // trigger margin limits
#define FSR_DELTA_MAX  31

// Step 3c: keep delta inside FSR_DELTA_MIN..FSR_DELTA_MAX.
static void fsr_limit_delta(void)
{
    ma.delta = clamp_int(ma.delta, FSR_DELTA_MIN, FSR_DELTA_MAX);
}

// Step 4: is a finger on the ball?
static bool fsr_decide(void)
{
    // [LATER] Output hysteresis: a single sample turns this on or off, so layer 4 can
    //         chatter near the threshold. A short debounce or separate on/off levels
    //         would fix that. Only add it if you see the chatter.
    return (ma.ma - ma.thres > ma.delta);
}

#ifdef FSR_DEBUG
static void fsr_debug(uint8_t hit, const uint16_t r[3])
{
    if (fsr.s != fsr.prev_s) {
        dprintf("%1d %1d %4d %4d %4d %4d %4d \n", fsr.s, hit, ma.ma, ma.thres, ma.delta, r[0], r[2]);
    }
    fsr.prev_s = fsr.s;
}
#endif

// Called every housekeeping cycle. Returns true when a finger is on the ball.
bool fsr_sense(void)
{
    fsr_filter(analogReadPin(FSR_PIN));

    uint16_t r[3];                          // readings of the newest three state runs
    uint8_t  hit = fsr_track(r);

    int16_t abd = abs(ma.ma - ma.thres);    // computed before thres moves, as in the original

    fsr_adapt_thres(hit, r, abd);
    fsr_adapt_delta(hit, r, abd);
    fsr_limit_delta();

#ifdef FSR_DEBUG
    fsr_debug(hit, r);
#endif

    return fsr_decide();
}

/* ------------------------------------------------------------------ */
/* [STAGE 3] Planned: fsr_task()                                       */
/*                                                                     */
/* The block in keymap.c's housekeeping_task_user() that                */
/*   - reads idle.k / idle.m and picks fsr.s, and                      */
/*   - turns layer 4 on and off from fsr_sense()                       */
/* would move here as one function, and keymap.c would only call it.   */
/* Not done yet, because it also changes keymap.c.                     */
/* ------------------------------------------------------------------ */

#pragma once

#include <stdint.h>

// Helpers shared by trackball.c and fsr.c.
// `static inline` gives each file its own private copy, so there are no
// duplicate-symbol or unused-function problems.

// floor(log2(v)); v is forced nonzero because __builtin_clz(0) is undefined
static inline int ilog2_u16(uint16_t v)
{
    return 31 - __builtin_clz((unsigned)v | 1u);
}

static inline int clamp_int(int v, int lo, int hi)
{
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

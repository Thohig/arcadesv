/* Deterministic random numbers (xorshift32). The state lives in game_state so it is saved and compared with the rest. */
#ifndef MSNT_RNG_H
#define MSNT_RNG_H

#include <stdint.h>
#include "fixed.h"

typedef struct { uint32_t s; } rng_t;

static inline void rng_seed(rng_t *r, uint32_t seed) { r->s = seed ? seed : 0x6d736e74u; }

static inline uint32_t rng_next(rng_t *r)
{
    uint32_t x = r->s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    r->s = x;
    return x;
}

/* Integer in [lo, hi). */
static inline int32_t rng_range(rng_t *r, int32_t lo, int32_t hi)
{
    uint32_t span = (uint32_t)(hi - lo);
    return span ? lo + (int32_t)(rng_next(r) % span) : lo;
}

/* Fixed point value in [lo, hi). */
static inline fx rng_fx(rng_t *r, fx lo, fx hi)
{
    uint32_t span = (uint32_t)(hi - lo);
    return span ? lo + (fx)(((uint64_t)rng_next(r) * span) >> 32) : lo;
}

/* True with probability num/den. */
static inline int rng_chance(rng_t *r, uint32_t num, uint32_t den)
{
    return (rng_next(r) % den) < num;
}

#endif

/* 16.16 fixed point. The core never uses float or double. */
#ifndef MSNT_FIXED_H
#define MSNT_FIXED_H

#include <stdint.h>

typedef int32_t fx;

#define FX_SHIFT 16
#define FX_ONE ((fx)1 << FX_SHIFT)
#define FX_HALF (FX_ONE >> 1)

/* Integer to fixed and back. */
#define FX(i) ((fx)((int32_t)(i) * FX_ONE))
#define FX_INT(f) ((int32_t)((f) >> FX_SHIFT)) /* floor */
#define FX_ROUND(f) ((int32_t)(((f) + FX_HALF) >> FX_SHIFT))

/* Fraction a/b as fixed, computed at compile time with integers only. */
#define FX_FRAC(a, b) ((fx)(((int64_t)(a) * FX_ONE) / (b)))

static inline fx fx_mul(fx a, fx b) { return (fx)(((int64_t)a * b) >> FX_SHIFT); }
static inline fx fx_div(fx a, fx b) { return (fx)(((int64_t)a * FX_ONE) / b); } /* not <<: a may be negative */
static inline fx fx_abs(fx a) { return a < 0 ? -a : a; }
static inline fx fx_min(fx a, fx b) { return a < b ? a : b; }
static inline fx fx_max(fx a, fx b) { return a > b ? a : b; }
static inline fx fx_clamp(fx v, fx lo, fx hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline int fx_sign(fx a) { return (a > 0) - (a < 0); }

/* Move v toward target by at most step (step >= 0). */
static inline fx fx_approach(fx v, fx target, fx step)
{
    fx d = target - v;
    if (d > step) return v + step;
    if (d < -step) return v - step;
    return target;
}

/* Integer square root of a 64-bit value. */
static inline uint32_t isqrt64(uint64_t n)
{
    uint64_t res = 0, bit = (uint64_t)1 << 62;
    while (bit > n) bit >>= 2;
    while (bit) {
        if (n >= res + bit) { n -= res + bit; res = (res >> 1) + bit; }
        else res >>= 1;
        bit >>= 2;
    }
    return (uint32_t)res;
}

/* Length of (dx, dy) in fixed point. */
static inline fx fx_hypot(fx dx, fx dy)
{
    uint64_t s = (uint64_t)((int64_t)dx * dx) + (uint64_t)((int64_t)dy * dy);
    return (fx)isqrt64(s);
}

/* True if (dx, dy) is shorter than r (r in fixed point). No square root needed. */
static inline int fx_within(fx dx, fx dy, fx r)
{
    int64_t s = (int64_t)dx * dx + (int64_t)dy * dy;
    return s < (int64_t)r * r;
}

/* Sine for an angle in 1/256 turns (16.16, so FX(256) is a full turn). Result in fixed point. */
fx fx_sin(fx angle);

#endif

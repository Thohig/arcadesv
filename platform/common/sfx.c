#include "sfx.h"
#include "game.h"

typedef enum { W_SQUARE, W_TRIANGLE, W_NOISE } wave;

typedef struct {
    uint16_t f0, f1; /* start and end frequency, Hz */
    uint16_t ms;
    uint8_t wave;
    uint8_t volume; /* peak amplitude, at most 127 */
} sfx_def;

/* Short, soft placeholders; the real sounds come later. */
static const sfx_def DEFS[SFX_COUNT] = {
    /* SFX_JUMP        */ { 300, 620, 110, W_SQUARE, 40 },
    /* SFX_THROW       */ { 900, 500, 120, W_TRIANGLE, 60 },
    /* SFX_SHOOT       */ { 700, 350, 80, W_SQUARE, 40 },
    /* SFX_POUND       */ { 140, 50, 260, W_NOISE, 80 },
    /* SFX_WATCH       */ { 1320, 1320, 220, W_TRIANGLE, 60 },
    /* SFX_BLOW        */ { 2000, 1200, 300, W_NOISE, 30 },
    /* SFX_SLIDE       */ { 600, 200, 250, W_NOISE, 35 },
    /* SFX_STUN        */ { 520, 260, 180, W_TRIANGLE, 60 },
    /* SFX_SCARE       */ { 400, 900, 200, W_SQUARE, 35 },
    /* SFX_HURT        */ { 330, 110, 260, W_SQUARE, 50 },
    /* SFX_ALMOST      */ { 440, 330, 300, W_TRIANGLE, 60 },
    /* SFX_FLOWER      */ { 880, 1320, 180, W_TRIANGLE, 60 },
    /* SFX_BERRY       */ { 660, 990, 140, W_TRIANGLE, 60 },
    /* SFX_SOUND_FOUND */ { 523, 1046, 260, W_TRIANGLE, 70 },
    /* SFX_ALL_FLOWERS */ { 523, 1568, 600, W_TRIANGLE, 70 },
    /* SFX_SPLASH      */ { 1800, 300, 420, W_NOISE, 70 },
    /* SFX_PIP         */ { 3400, 4300, 90, W_TRIANGLE, 45 },
    /* SFX_NEIGH       */ { 950, 520, 380, W_SQUARE, 35 },
};

int sfx_length(int id)
{
    if (id < 0 || id >= SFX_COUNT) return 0;
    return (int)((uint32_t)DEFS[id].ms * SFX_RATE / 1000);
}

void sfx_render(int id, uint8_t *out)
{
    const sfx_def *d;
    int n, i;
    uint32_t phase = 0, noise = 0x12345678u;
    int held = 0;
    if (id < 0 || id >= SFX_COUNT) return;
    d = &DEFS[id];
    n = sfx_length(id);
    for (i = 0; i < n; i++) {
        /* frequency slides linearly; phase is a 16.16 fraction of one period */
        int32_t f = d->f0 + (int32_t)((int64_t)((int32_t)d->f1 - d->f0) * i / n);
        int32_t env, v;
        phase += (uint32_t)(((int64_t)f << 16) / SFX_RATE);
        phase &= 0xFFFF;
        switch (d->wave) {
        case W_SQUARE: v = phase < 0x8000 ? 127 : -127; break;
        case W_TRIANGLE: v = phase < 0x8000 ? (int32_t)(phase >> 7) - 128 : 383 - (int32_t)(phase >> 7); break;
        default:
            /* noise, resampled at the current frequency */
            if ((held += f) >= SFX_RATE) {
                held -= SFX_RATE;
                noise ^= noise << 13; noise ^= noise >> 17; noise ^= noise << 5;
            }
            v = (int32_t)(noise & 0xFF) - 128;
            break;
        }
        if (v > 127) v = 127;
        if (v < -127) v = -127;
        /* quick attack, linear release */
        env = i < 64 ? i * 4 : 256;
        env = env * (n - i) / n;
        v = v * d->volume / 127 * env / 256;
        out[i] = (uint8_t)(128 + v);
    }
}

/*
 * The sound effects: a small synthesizer in integer arithmetic, so every platform gets the
 * same bytes (see sfx.h). Each effect is up to six layers mixed together. A layer is one
 * voice with its own start, length, wave, pitch sweep, arpeggio, vibrato and envelope:
 *
 *   - waves: square with a chosen duty cycle, triangle, saw, sine (a parabola) and noise.
 *     Noise is sampled and held at the layer's frequency and then low-pass filtered, so a low
 *     frequency gives a rumble and a high one a hiss.
 *   - the pitch slides from f0 to f1 along a curve (straight, fast at first, or slow at first),
 *     and an arpeggio steps through semitones (a bell, a fanfare, two sad notes).
 *   - vibrato is a triangle wave on the pitch, as deep as `vib` / 256 of it.
 *   - the envelope rises over `attack` ms, then falls straight, falls fast like a plucked
 *     string or a bell, holds and lets go at the end, or starts again on each arpeggio note.
 *
 * No division by 64-bit numbers and no floating point, so a 601 renders all of them in a
 * moment when the game starts.
 */
#include "sfx.h"
#include "game.h"

enum { W_SQUARE, W_TRIANGLE, W_SAW, W_SINE, W_NOISE };
enum { E_LINEAR, E_PLUCK, E_HOLD, E_NOTES };
enum { C_LINEAR, C_OUT, C_IN }; /* pitch curve: straight, fast at first, slow at first */

typedef struct {
    uint16_t at, ms; /* start and length, ms */
    uint16_t f0, f1; /* start and end frequency, Hz (below 5000: the Mac plays at 11 kHz) */
    uint8_t wave;
    uint8_t volume; /* peak amplitude, at most 127 */
    uint8_t attack; /* ms */
    uint8_t env, curve;
    uint8_t color; /* square: duty cycle of 256 (0 = 128); noise: low-pass of 256 (0 = open) */
    uint8_t vib_hz, vib; /* vibrato rate, and depth in 1/256 of the pitch */
    uint8_t arp; /* ARPS row, 0 for none */
} layer;

#define MAX_LAYERS 6
typedef struct {
    layer l[MAX_LAYERS]; /* unused layers have ms 0 */
} sfx_def;

/* Arpeggios: semitones above (or below) the layer's pitch, played in equal parts of its length. */
#define ARP_NOTES 8
static const int8_t ARPS[][ARP_NOTES + 1] = {
    /* count, notes */
    { 0 },
    { 4, 0, 4, 7, 12 }, /* 1: a major chord up */
    { 7, 0, 4, 7, 12, 16, 19, 24 }, /* 2: the fanfare */
    { 2, 0, -5 }, /* 3: "aww", a fourth down */
    { 4, 12, 7, 12, 7 }, /* 4: stars round a stunned head */
    { 3, 0, 7, 12 }, /* 5: an open fifth up */
    { 4, 12, 19, 24, 19 }, /* 6: sparkles */
    { 6, 0, 3, 7, 12, 7, 3 }, /* 7: Skogsrået's song, up and down in minor */
};

/* 2^(s/12) in 16.16 for s = -12..24 */
static const int32_t SEMITONE[37] = {
    32768, 34716, 36781, 38968, 41285, 43740, 46341, 49097, 52016, 55109, 58386, 61858, 65536,
    69433, 73562, 77936, 82570, 87480, 92682, 98193, 104032, 110218, 116772, 123715, 131072,
    138866, 147123, 155872, 165140, 174960, 185364, 196386, 208064, 220436, 233544, 247431, 262144,
};

#define PHASE_PER_HZ 385995u /* 2^32 / SFX_RATE: one Hz as a step of the 32-bit phase */

/* at, ms, f0, f1, wave, volume, attack, env, curve, color, vib_hz, vib, arp */
static const sfx_def DEFS[SFX_COUNT] = {
    /* SFX_JUMP: a springy rise with a puff from the foot */
    { { { 0, 150, 260, 720, W_SQUARE, 30, 3, E_LINEAR, C_OUT, 64, 0, 0, 0 },
        { 0, 150, 520, 1440, W_TRIANGLE, 24, 3, E_LINEAR, C_OUT, 0, 0, 0, 0 },
        { 0, 35, 1500, 900, W_NOISE, 30, 1, E_PLUCK, C_LINEAR, 90, 0, 0, 0 } } },
    /* SFX_THROW: the steel key whooshes off and rings */
    { { { 0, 210, 900, 3200, W_NOISE, 44, 70, E_LINEAR, C_LINEAR, 70, 0, 0, 0 },
        { 10, 200, 2093, 2093, W_SINE, 30, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 10, 150, 2960, 2960, W_SINE, 18, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 40, 2500, 2500, W_NOISE, 22, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_SHOOT: the slingshot's rubber twangs */
    { { { 0, 130, 660, 230, W_TRIANGLE, 62, 2, E_PLUCK, C_OUT, 0, 30, 20, 0 },
        { 0, 45, 180, 90, W_SQUARE, 30, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 25, 4000, 4000, W_NOISE, 30, 1, E_PLUCK, C_LINEAR, 160, 0, 0, 0 } } },
    /* SFX_POUND: a belly flop, a thud and a splat */
    { { { 0, 330, 120, 40, W_TRIANGLE, 85, 4, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 0, 270, 700, 150, W_NOISE, 70, 2, E_PLUCK, C_OUT, 60, 0, 0, 0 },
        { 0, 70, 3000, 1500, W_NOISE, 30, 1, E_PLUCK, C_LINEAR, 200, 0, 0, 0 } } },
    /* SFX_WATCH: tick, tock, and the watch's chime */
    { { { 0, 20, 5000, 5000, W_NOISE, 50, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 130, 20, 3500, 3500, W_NOISE, 45, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 260, 440, 1319, 1319, W_SINE, 55, 2, E_PLUCK, C_LINEAR, 0, 6, 3, 0 },
        { 260, 400, 1976, 1976, W_SINE, 26, 2, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 260, 300, 2637, 2637, W_TRIANGLE, 12, 2, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_BLOW: a long breath through the dandelion, and a faint whistle */
    { { { 0, 420, 2400, 1100, W_NOISE, 85, 140, E_LINEAR, C_LINEAR, 60, 0, 0, 0 },
        { 60, 330, 1800, 2400, W_SINE, 12, 90, E_LINEAR, C_LINEAR, 0, 5, 12, 0 } } },
    /* SFX_SLIDE: a slide through grass and gravel */
    { { { 0, 300, 800, 250, W_NOISE, 55, 20, E_HOLD, C_OUT, 70, 0, 0, 0 },
        { 0, 300, 90, 60, W_TRIANGLE, 32, 20, E_HOLD, C_LINEAR, 0, 0, 0, 0 },
        { 0, 300, 2400, 1000, W_NOISE, 14, 20, E_HOLD, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_STUN: bonk, and stars round its head */
    { { { 0, 150, 520, 200, W_SQUARE, 40, 1, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 0, 60, 2000, 2000, W_NOISE, 30, 1, E_PLUCK, C_LINEAR, 120, 0, 0, 0 },
        { 110, 260, 1047, 1047, W_SINE, 34, 2, E_NOTES, C_LINEAR, 0, 8, 6, 4 } } },
    /* SFX_SCARE: "Iiih!", rising and trembling */
    { { { 0, 300, 600, 1250, W_SQUARE, 30, 30, E_LINEAR, C_IN, 40, 9, 25, 0 },
        { 0, 300, 1200, 2500, W_TRIANGLE, 20, 30, E_LINEAR, C_IN, 0, 9, 25, 0 } } },
    /* SFX_HURT: a wobbling fall and a knock */
    { { { 0, 340, 440, 110, W_SQUARE, 42, 2, E_LINEAR, C_IN, 0, 14, 12, 0 },
        { 0, 340, 220, 55, W_TRIANGLE, 40, 2, E_LINEAR, C_IN, 0, 0, 0, 0 },
        { 0, 50, 2500, 1000, W_NOISE, 40, 1, E_PLUCK, C_LINEAR, 140, 0, 0, 0 } } },
    /* SFX_ALMOST: two sad notes, "aww" */
    { { { 0, 480, 494, 494, W_TRIANGLE, 58, 10, E_NOTES, C_LINEAR, 0, 5, 10, 3 },
        { 0, 480, 247, 247, W_SQUARE, 16, 10, E_NOTES, C_LINEAR, 80, 5, 10, 3 } } },
    /* SFX_FLOWER: a twinkling chord with an echo */
    { { { 0, 300, 1047, 1047, W_TRIANGLE, 50, 2, E_NOTES, C_LINEAR, 0, 0, 0, 1 },
        { 60, 300, 1047, 1047, W_TRIANGLE, 20, 2, E_NOTES, C_LINEAR, 0, 0, 0, 1 },
        { 0, 360, 3136, 3136, W_SINE, 10, 40, E_PLUCK, C_LINEAR, 0, 10, 8, 0 } } },
    /* SFX_BERRY: a bloop, and a little bell */
    { { { 0, 90, 400, 900, W_SINE, 64, 2, E_LINEAR, C_OUT, 0, 0, 0, 0 },
        { 70, 210, 1319, 1319, W_TRIANGLE, 42, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 70, 210, 1976, 1976, W_SINE, 20, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_SOUND_FOUND: a stolen bell rings again */
    { { { 0, 620, 1047, 1047, W_TRIANGLE, 44, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 580, 1568, 1568, W_SINE, 30, 1, E_PLUCK, C_LINEAR, 0, 4, 2, 0 },
        { 0, 480, 2794, 2794, W_SINE, 15, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 420, 523, 523, W_SQUARE, 14, 1, E_NOTES, C_LINEAR, 64, 0, 0, 1 } } },
    /* SFX_ALL_FLOWERS: the fanfare for a whole bouquet */
    { { { 0, 900, 523, 523, W_TRIANGLE, 48, 2, E_NOTES, C_LINEAR, 0, 0, 0, 2 },
        { 120, 900, 659, 659, W_TRIANGLE, 26, 2, E_NOTES, C_LINEAR, 0, 0, 0, 2 },
        { 0, 1100, 262, 262, W_SQUARE, 14, 30, E_LINEAR, C_LINEAR, 64, 0, 0, 5 },
        { 500, 600, 1047, 1047, W_SINE, 16, 2, E_NOTES, C_LINEAR, 0, 0, 0, 6 } } },
    /* SFX_SPLASH: into the water, plop, and the drops falling back */
    { { { 0, 500, 3500, 500, W_NOISE, 62, 3, E_PLUCK, C_OUT, 120, 0, 0, 0 },
        { 0, 150, 350, 90, W_SINE, 60, 2, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 160, 70, 1600, 2600, W_SINE, 24, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 260, 60, 2000, 3000, W_SINE, 20, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 350, 60, 1400, 2300, W_SINE, 16, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_PIP: the great tit, "ti-ti-pyh" */
    { { { 0, 45, 3600, 4300, W_SINE, 44, 3, E_LINEAR, C_LINEAR, 0, 0, 0, 0 },
        { 90, 45, 3600, 4300, W_SINE, 44, 3, E_LINEAR, C_LINEAR, 0, 0, 0, 0 },
        { 180, 150, 4200, 3000, W_SINE, 48, 5, E_LINEAR, C_IN, 0, 25, 4, 0 } } },
    /* SFX_NEIGH: Bäckahästen whinnies and snorts */
    { { { 0, 650, 1050, 620, W_SQUARE, 30, 40, E_LINEAR, C_OUT, 70, 11, 40, 0 },
        { 0, 650, 525, 310, W_SAW, 26, 40, E_LINEAR, C_OUT, 0, 11, 40, 0 },
        { 0, 650, 1500, 900, W_NOISE, 20, 60, E_LINEAR, C_LINEAR, 60, 0, 0, 0 },
        { 560, 90, 200, 120, W_NOISE, 34, 2, E_PLUCK, C_LINEAR, 40, 0, 0, 0 } } },
    /* SFX_SING: Skogsrået sings between the trees, soft and wavering */
    { { { 0, 1100, 659, 659, W_SINE, 46, 90, E_NOTES, C_LINEAR, 0, 6, 9, 7 },
        { 40, 1060, 1319, 1319, W_SINE, 12, 120, E_NOTES, C_LINEAR, 0, 6, 9, 7 },
        { 0, 1100, 330, 330, W_TRIANGLE, 16, 250, E_LINEAR, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_BELL (at most 1.48 s, the web page's buffer): the church bell, a low strike and partials that ring on: the hum, the
       fundamental, the minor third and the fifth above, and the clang of the clapper */
    { { { 0, 1450, 196, 196, W_SINE, 40, 2, E_PLUCK, C_LINEAR, 0, 3, 2, 0 },
        { 0, 1300, 392, 392, W_SINE, 44, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 1000, 466, 466, W_SINE, 22, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 750, 587, 587, W_SINE, 18, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 450, 1046, 1046, W_SINE, 14, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 60, 2600, 1800, W_NOISE, 40, 1, E_PLUCK, C_OUT, 90, 0, 0, 0 } } },
    /* SFX_ROAR: Bergtrollet roars, a deep rumble that rises and falls */
    { { { 0, 1300, 70, 110, W_SAW, 40, 120, E_HOLD, C_OUT, 0, 9, 30, 0 },
        { 0, 1300, 140, 220, W_SQUARE, 22, 120, E_HOLD, C_OUT, 80, 9, 30, 0 },
        { 0, 1300, 500, 260, W_NOISE, 44, 150, E_HOLD, C_LINEAR, 30, 0, 0, 0 } } },
    /* SFX_JINGLE: the sleigh bell at its stand, a shaken jingle */
    { { { 0, 160, 2637, 2637, W_SINE, 36, 1, E_PLUCK, C_LINEAR, 0, 30, 6, 0 },
        { 70, 160, 3136, 3136, W_SINE, 34, 1, E_PLUCK, C_LINEAR, 0, 30, 6, 0 },
        { 140, 160, 2794, 2794, W_SINE, 32, 1, E_PLUCK, C_LINEAR, 0, 30, 6, 0 },
        { 210, 240, 3520, 3520, W_SINE, 30, 1, E_PLUCK, C_LINEAR, 0, 30, 6, 0 },
        { 0, 420, 4200, 4200, W_NOISE, 18, 2, E_PLUCK, C_LINEAR, 60, 0, 0, 0 } } },
    /* SFX_COWBELL: the cowbell, clonk, clonk */
    { { { 0, 420, 560, 560, W_SQUARE, 34, 1, E_PLUCK, C_LINEAR, 90, 0, 0, 0 },
        { 0, 420, 845, 845, W_TRIANGLE, 30, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 300, 480, 560, 560, W_SQUARE, 28, 1, E_PLUCK, C_LINEAR, 90, 0, 0, 0 },
        { 300, 480, 845, 845, W_TRIANGLE, 24, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_FIDDLE: Näcken's fiddle, a bowed chord up */
    { { { 0, 1000, 587, 587, W_SAW, 34, 40, E_NOTES, C_LINEAR, 0, 6, 10, 1 },
        { 0, 1000, 294, 294, W_SAW, 16, 90, E_LINEAR, C_LINEAR, 0, 6, 10, 0 } } },
    /* SFX_WHISTLE: the willow whistle, a quick run up and a breath */
    { { { 0, 720, 1175, 1175, W_SINE, 46, 12, E_NOTES, C_LINEAR, 0, 7, 8, 5 },
        { 0, 720, 3000, 3000, W_NOISE, 8, 30, E_LINEAR, C_LINEAR, 60, 0, 0, 0 } } },
    /* SFX_LUR: the birch-bark horn, a rough call that rises */
    { { { 0, 1250, 220, 294, W_SQUARE, 32, 120, E_HOLD, C_OUT, 70, 5, 8, 0 },
        { 0, 1250, 440, 587, W_SAW, 20, 150, E_HOLD, C_OUT, 0, 5, 8, 0 },
        { 0, 300, 1200, 600, W_NOISE, 14, 20, E_LINEAR, C_LINEAR, 90, 0, 0, 0 } } },
    /* SFX_SWITCH: the switch is thrown, klonk-klack */
    { { { 0, 60, 2200, 1500, W_NOISE, 48, 1, E_PLUCK, C_LINEAR, 80, 0, 0, 0 },
        { 0, 150, 330, 300, W_SQUARE, 34, 1, E_PLUCK, C_LINEAR, 60, 0, 0, 0 },
        { 130, 60, 2600, 1800, W_NOISE, 40, 1, E_PLUCK, C_LINEAR, 80, 0, 0, 0 },
        { 130, 150, 260, 240, W_SQUARE, 28, 1, E_PLUCK, C_LINEAR, 60, 0, 0, 0 } } },
    /* SFX_RAIL: the cart lands on the rails again, clack-clack */
    { { { 0, 50, 1600, 1000, W_NOISE, 46, 1, E_PLUCK, C_LINEAR, 100, 0, 0, 0 },
        { 0, 130, 180, 120, W_TRIANGLE, 44, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 90, 50, 1600, 1000, W_NOISE, 36, 1, E_PLUCK, C_LINEAR, 100, 0, 0, 0 },
        { 90, 130, 170, 110, W_TRIANGLE, 34, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_CLATTER: the stolen things come down, a rattle of pots, bells and spoons */
    { { { 0, 520, 3000, 1500, W_NOISE, 38, 2, E_PLUCK, C_OUT, 60, 0, 0, 0 },
        { 0, 120, 1760, 1700, W_SQUARE, 22, 1, E_PLUCK, C_LINEAR, 40, 0, 0, 0 },
        { 110, 120, 1319, 1300, W_SQUARE, 20, 1, E_PLUCK, C_LINEAR, 40, 0, 0, 0 },
        { 230, 150, 2093, 2000, W_TRIANGLE, 26, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 340, 170, 988, 980, W_TRIANGLE, 24, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_SUNRISE: the sun comes up over Kullen, a soft chord that grows */
    { { { 0, 1400, 294, 294, W_TRIANGLE, 30, 250, E_HOLD, C_LINEAR, 0, 4, 3, 0 },
        { 200, 1200, 370, 370, W_TRIANGLE, 24, 250, E_HOLD, C_LINEAR, 0, 4, 3, 0 },
        { 400, 1000, 440, 440, W_SINE, 24, 250, E_HOLD, C_LINEAR, 0, 0, 0, 0 },
        { 600, 800, 587, 587, W_SINE, 20, 200, E_HOLD, C_LINEAR, 0, 0, 0, 0 },
        { 700, 700, 1175, 1175, W_SINE, 10, 200, E_NOTES, C_LINEAR, 0, 0, 0, 6 } } },
    /* SFX_SNEEZE: Mosslurven sneezes at the bouquet, "a-a-a-TJO!" */
    { { { 0, 500, 300, 520, W_SQUARE, 22, 60, E_LINEAR, C_IN, 90, 8, 10, 0 },
        { 0, 500, 600, 1040, W_TRIANGLE, 16, 60, E_LINEAR, C_IN, 0, 8, 10, 0 },
        { 520, 260, 4000, 1500, W_NOISE, 62, 2, E_PLUCK, C_OUT, 30, 0, 0, 0 },
        { 520, 180, 700, 300, W_SQUARE, 34, 2, E_PLUCK, C_OUT, 80, 0, 0, 0 } } },
    /* SFX_TUMBLE: he falls off the little Dala horse, a wobble down, a thump and a clatter */
    { { { 0, 450, 500, 130, W_SQUARE, 34, 2, E_LINEAR, C_IN, 0, 12, 20, 0 },
        { 420, 200, 140, 50, W_SINE, 62, 1, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 420, 90, 1500, 700, W_NOISE, 42, 1, E_PLUCK, C_LINEAR, 120, 0, 0, 0 },
        { 560, 90, 880, 860, W_TRIANGLE, 24, 1, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
};

static int32_t samples(int32_t ms) { return ms * SFX_RATE / 1000; }

int sfx_length(int id)
{
    int32_t n = 0, k;
    if (id < 0 || id >= SFX_COUNT) return 0;
    for (k = 0; k < MAX_LAYERS; k++) {
        const layer *l = &DEFS[id].l[k];
        if (l->ms && samples(l->at) + samples(l->ms) > n) n = samples(l->at) + samples(l->ms);
    }
    return (int)n;
}

/* 1.0 = 65536, falling from 1 at t = 0 to 0 at t = 1 (t in 1/65536) */
static int32_t fall(int32_t t, int env)
{
    int32_t r = 65536 - t;
    if (r < 0) r = 0;
    if (env == E_LINEAR) return r;
    r = (int32_t)((uint32_t)r * (uint32_t)r >> 16); /* (1-t)^2 */
    if (env == E_PLUCK) r = (int32_t)((uint32_t)r * (uint32_t)(65536 - t) >> 16); /* (1-t)^3 */
    return r;
}

typedef struct {
    uint32_t phase, lfo, noise;
    int32_t held, lp;
} voice;

/* One sample of layer `l` at sample j of its length n (0 <= j < n), as -127..127. */
static int32_t layer_sample(const layer *l, voice *v, int32_t j, int32_t n)
{
    int32_t t = (int32_t)(((uint32_t)j << 16) / (uint32_t)n), c, f, w, e, a;
    int count = ARPS[l->arp][0], note = 0;
    /* pitch: the sweep, the arpeggio note and the vibrato */
    switch (l->curve) {
    case C_OUT: c = 65536 - (int32_t)((uint32_t)(65536 - t) * (uint32_t)(65536 - t) >> 16); break;
    case C_IN: c = (int32_t)((uint32_t)t * (uint32_t)t >> 16); break;
    default: c = t; break;
    }
    f = l->f0 + (((int32_t)l->f1 - l->f0) * (c >> 4) >> 12);
    if (count) {
        note = (int)(j * count / n);
        f = (int32_t)((uint32_t)f * (uint32_t)SEMITONE[ARPS[l->arp][1 + note] + 12] >> 16);
    }
    if (l->vib) {
        int32_t tri;
        v->lfo += (uint32_t)l->vib_hz * PHASE_PER_HZ;
        tri = (int32_t)(v->lfo >> 23); /* 0..511 */
        tri = tri < 256 ? tri * 2 - 256 : 767 - tri * 2; /* -256..256 */
        f += f * l->vib * tri >> 16;
    }
    if (f < 1) f = 1;
    v->phase += (uint32_t)f * PHASE_PER_HZ;
    /* the wave */
    switch (l->wave) {
    case W_SQUARE: w = (v->phase >> 24) < (l->color ? l->color : 128u) ? 127 : -127; break;
    case W_TRIANGLE: {
        int32_t p = (int32_t)(v->phase >> 23); /* 0..511 */
        w = p < 256 ? p - 128 : 383 - p;
        break;
    }
    case W_SAW: w = (int32_t)(v->phase >> 24) - 128; break;
    case W_SINE: {
        int32_t p = (int32_t)(v->phase >> 17 & 0x7FFF); /* half a period, 0..32767 */
        w = (p * (32768 - p)) >> 21; /* 0..128 */
        if (v->phase & 0x80000000u) w = -w;
        break;
    }
    default:
        /* noise, sampled and held at the pitch, then low-pass filtered */
        if ((v->held += f) >= SFX_RATE) {
            v->held %= SFX_RATE;
            v->noise ^= v->noise << 13;
            v->noise ^= v->noise >> 17;
            v->noise ^= v->noise << 5;
        }
        w = (int32_t)(v->noise & 0xFF) - 128;
        if (l->color) {
            v->lp += ((w * 256) - v->lp) * l->color >> 8; /* w * 256, not <<: w may be negative */
            w = v->lp >> 8;
        }
        break;
    }
    if (w > 127) w = 127;
    if (w < -127) w = -127;
    /* the envelope */
    a = samples(l->attack);
    if (l->env == E_NOTES && count) {
        int32_t len = n / count, k = j - note * len;
        e = fall((int32_t)(((uint32_t)k << 16) / (uint32_t)(len ? len : 1)), E_NOTES); /* (1-t)^2 per note */
        if (k < a) e = e * k / a;
    } else if (l->env == E_HOLD) {
        int32_t hold = n * 7 / 10;
        e = j < hold ? 65536 : (int32_t)(((uint32_t)(n - j) << 16) / (uint32_t)(n - hold));
        if (j < a) e = (int32_t)(((uint32_t)j << 16) / (uint32_t)a);
    } else {
        e = fall(t, l->env);
        if (j < a) e = e * j / a;
    }
    return (w * l->volume / 127) * (e >> 4) >> 12;
}

void sfx_render(int id, uint8_t *out)
{
    voice voices[MAX_LAYERS];
    int32_t n, i, k, start[MAX_LAYERS], len[MAX_LAYERS];
    if (id < 0 || id >= SFX_COUNT) return;
    n = sfx_length(id);
    for (k = 0; k < MAX_LAYERS; k++) {
        const layer *l = &DEFS[id].l[k];
        voices[k].phase = voices[k].lfo = 0;
        voices[k].noise = 0x12345678u + (uint32_t)k * 0x9E3779B9u;
        voices[k].held = voices[k].lp = 0;
        start[k] = samples(l->at);
        len[k] = l->ms ? samples(l->ms) : 0;
    }
    for (i = 0; i < n; i++) {
        int32_t mix = 0;
        for (k = 0; k < MAX_LAYERS; k++)
            if (len[k] && i >= start[k] && i < start[k] + len[k])
                mix += layer_sample(&DEFS[id].l[k], &voices[k], i - start[k], len[k]);
        if (mix > 127) mix = 127;
        if (mix < -127) mix = -127;
        out[i] = (uint8_t)(128 + mix);
    }
}

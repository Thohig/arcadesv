/*
 * The sound effects: a small synthesizer in integer arithmetic, so every platform gets the
 * same bytes at a given rate (see sfx.h). Each effect is up to six layers mixed together. A
 * layer is one voice with its own start, length, wave, pitch sweep, arpeggio, vibrato and
 * envelope:
 *
 *   - waves: square with a chosen duty cycle, triangle, saw, sine and noise. Square and saw
 *     are band-limited at their edges (polyBLEP), so high notes do not alias into a fizz.
 *     The sine is a parabola with a correction, close to a true sine. Noise is sampled and
 *     held at the layer's frequency and then low-pass filtered at the layer's cutoff, so a
 *     low frequency gives a rumble and a high one a hiss.
 *   - the pitch slides from f0 to f1 along a curve (straight, fast at first, or slow at first),
 *     and an arpeggio steps through semitones (a bell, a fanfare, two sad notes).
 *   - vibrato is a triangle wave on the pitch, as deep as `vib` / 256 of it.
 *   - the envelope rises over `attack` ms (at least MIN_ATTACK_MS, so nothing clicks), then
 *     falls straight, falls fast like a plucked string or a bell, holds and lets go at the
 *     end, or starts again on each arpeggio note. Every layer also fades out over its last
 *     few ms.
 *
 * The mix is turned down to SFX_GAIN, under the music, and goes through a gentle two-pole
 * low-pass at MIX_CUTOFF_HZ, which takes the edge off the hiss and the brightest partials.
 *
 * Per-sample work needs no division by 64-bit numbers and no floating point, so a 601 renders
 * all of them in a moment when the game starts.
 */
#include <string.h>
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
    uint8_t color; /* square: duty cycle of 256 (0 = 128); noise: low-pass cutoff in 20 Hz (0 = open) */
    uint8_t vib_hz, vib; /* vibrato rate, and depth in 1/256 of the pitch */
    uint8_t arp; /* ARPS row, 0 for none */
} layer;

#define MAX_LAYERS 6
typedef struct {
    layer l[MAX_LAYERS]; /* unused layers have ms 0 */
} sfx_def;

#define MIN_ATTACK_MS 4
#define RELEASE_MS 12
#define SFX_GAIN 176 /* of 256: the effects sit under the music */
#define MIX_CUTOFF_HZ 6000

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

/* at, ms, f0, f1, wave, volume, attack, env, curve, color, vib_hz, vib, arp */
static const sfx_def DEFS[SFX_COUNT] = {
    /* SFX_JUMP: a soft springy rise with a puff from the foot */
    { { { 0, 140, 260, 620, W_SINE, 36, 6, E_LINEAR, C_OUT, 0, 0, 0, 0 },
        { 0, 140, 520, 1240, W_TRIANGLE, 14, 6, E_LINEAR, C_OUT, 0, 0, 0, 0 },
        { 0, 35, 1500, 900, W_NOISE, 14, 3, E_PLUCK, C_LINEAR, 60, 0, 0, 0 } } },
    /* SFX_THROW: the steel key whooshes off and rings */
    { { { 0, 210, 900, 3200, W_NOISE, 34, 70, E_LINEAR, C_LINEAR, 28, 0, 0, 0 },
        { 10, 200, 2093, 2093, W_SINE, 22, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 10, 150, 2960, 2960, W_SINE, 10, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 40, 2500, 2500, W_NOISE, 10, 3, E_PLUCK, C_LINEAR, 125, 0, 0, 0 } } },
    /* SFX_SHOOT: the slingshot's rubber twangs */
    { { { 0, 130, 660, 230, W_TRIANGLE, 44, 4, E_PLUCK, C_OUT, 0, 30, 20, 0 },
        { 0, 45, 180, 90, W_TRIANGLE, 26, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 25, 4000, 4000, W_NOISE, 12, 3, E_PLUCK, C_LINEAR, 60, 0, 0, 0 } } },
    /* SFX_POUND: a belly flop, a thud and a splat */
    { { { 0, 330, 120, 45, W_TRIANGLE, 70, 5, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 0, 270, 700, 150, W_NOISE, 48, 4, E_PLUCK, C_OUT, 24, 0, 0, 0 },
        { 0, 70, 3000, 1500, W_NOISE, 16, 4, E_PLUCK, C_LINEAR, 90, 0, 0, 0 } } },
    /* SFX_WATCH: tick, tock, and the watch's chime */
    { { { 0, 20, 5000, 5000, W_NOISE, 26, 2, E_PLUCK, C_LINEAR, 150, 0, 0, 0 },
        { 130, 20, 3500, 3500, W_NOISE, 24, 2, E_PLUCK, C_LINEAR, 110, 0, 0, 0 },
        { 260, 440, 1319, 1319, W_SINE, 42, 4, E_PLUCK, C_LINEAR, 0, 6, 3, 0 },
        { 260, 400, 1976, 1976, W_SINE, 16, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 260, 300, 2637, 2637, W_SINE, 6, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_BLOW: a long breath through the dandelion, and a faint whistle */
    { { { 0, 420, 2400, 1100, W_NOISE, 60, 140, E_LINEAR, C_LINEAR, 24, 0, 0, 0 },
        { 60, 330, 1800, 2400, W_SINE, 10, 90, E_LINEAR, C_LINEAR, 0, 5, 12, 0 } } },
    /* SFX_SLIDE: a slide through grass and gravel */
    { { { 0, 300, 800, 250, W_NOISE, 40, 30, E_HOLD, C_OUT, 28, 0, 0, 0 },
        { 0, 300, 90, 60, W_TRIANGLE, 26, 30, E_HOLD, C_LINEAR, 0, 0, 0, 0 },
        { 0, 300, 2400, 1000, W_NOISE, 8, 30, E_HOLD, C_LINEAR, 100, 0, 0, 0 } } },
    /* SFX_STUN: bonk, and stars round its head */
    { { { 0, 150, 520, 200, W_TRIANGLE, 40, 4, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 0, 60, 2000, 2000, W_NOISE, 18, 3, E_PLUCK, C_LINEAR, 56, 0, 0, 0 },
        { 110, 260, 1047, 1047, W_SINE, 24, 6, E_NOTES, C_LINEAR, 0, 8, 6, 4 } } },
    /* SFX_SCARE: "Iiih!", rising and trembling */
    { { { 0, 300, 600, 1100, W_SQUARE, 20, 30, E_LINEAR, C_IN, 110, 9, 25, 0 },
        { 0, 300, 1200, 2200, W_TRIANGLE, 14, 30, E_LINEAR, C_IN, 0, 9, 25, 0 } } },
    /* SFX_HURT: a wobbling fall and a knock */
    { { { 0, 340, 440, 110, W_SQUARE, 26, 4, E_LINEAR, C_IN, 0, 14, 12, 0 },
        { 0, 340, 220, 55, W_TRIANGLE, 38, 4, E_LINEAR, C_IN, 0, 0, 0, 0 },
        { 0, 50, 2500, 1000, W_NOISE, 20, 3, E_PLUCK, C_LINEAR, 50, 0, 0, 0 } } },
    /* SFX_ALMOST: two sad notes, "aww" */
    { { { 0, 480, 494, 494, W_TRIANGLE, 46, 15, E_NOTES, C_LINEAR, 0, 5, 10, 3 },
        { 0, 480, 247, 247, W_SQUARE, 12, 15, E_NOTES, C_LINEAR, 120, 5, 10, 3 } } },
    /* SFX_FLOWER: a twinkling chord with an echo */
    { { { 0, 300, 1047, 1047, W_TRIANGLE, 38, 4, E_NOTES, C_LINEAR, 0, 0, 0, 1 },
        { 60, 300, 1047, 1047, W_TRIANGLE, 16, 4, E_NOTES, C_LINEAR, 0, 0, 0, 1 },
        { 0, 360, 3136, 3136, W_SINE, 7, 40, E_PLUCK, C_LINEAR, 0, 10, 8, 0 } } },
    /* SFX_BERRY: a bloop, and a little bell */
    { { { 0, 90, 400, 900, W_SINE, 46, 4, E_LINEAR, C_OUT, 0, 0, 0, 0 },
        { 70, 210, 1319, 1319, W_SINE, 30, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 70, 210, 1976, 1976, W_SINE, 12, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_SOUND_FOUND: a stolen bell rings again */
    { { { 0, 620, 1047, 1047, W_TRIANGLE, 38, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 580, 1568, 1568, W_SINE, 26, 4, E_PLUCK, C_LINEAR, 0, 4, 2, 0 },
        { 0, 480, 2794, 2794, W_SINE, 9, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 420, 523, 523, W_SQUARE, 10, 4, E_NOTES, C_LINEAR, 0, 0, 0, 1 } } },
    /* SFX_ALL_FLOWERS: the fanfare for a whole bouquet */
    { { { 0, 900, 523, 523, W_TRIANGLE, 42, 4, E_NOTES, C_LINEAR, 0, 0, 0, 2 },
        { 120, 900, 659, 659, W_TRIANGLE, 22, 4, E_NOTES, C_LINEAR, 0, 0, 0, 2 },
        { 0, 1100, 262, 262, W_SQUARE, 11, 30, E_LINEAR, C_LINEAR, 0, 0, 0, 5 },
        { 500, 600, 1047, 1047, W_SINE, 12, 4, E_NOTES, C_LINEAR, 0, 0, 0, 6 } } },
    /* SFX_SPLASH: into the water, plop, and the drops falling back */
    { { { 0, 500, 3500, 500, W_NOISE, 44, 4, E_PLUCK, C_OUT, 56, 0, 0, 0 },
        { 0, 150, 350, 90, W_SINE, 50, 4, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 160, 70, 1600, 2600, W_SINE, 18, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 260, 60, 2000, 3000, W_SINE, 15, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 350, 60, 1400, 2300, W_SINE, 12, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_PIP: the great tit, "ti-ti-pyh", softly and a little lower than the real bird */
    { { { 0, 45, 3000, 3500, W_SINE, 26, 6, E_LINEAR, C_LINEAR, 0, 0, 0, 0 },
        { 90, 45, 3000, 3500, W_SINE, 26, 6, E_LINEAR, C_LINEAR, 0, 0, 0, 0 },
        { 180, 150, 3500, 2600, W_SINE, 30, 8, E_LINEAR, C_IN, 0, 25, 4, 0 } } },
    /* SFX_NEIGH: Bäckahästen whinnies and snorts */
    { { { 0, 650, 1050, 620, W_SQUARE, 20, 40, E_LINEAR, C_OUT, 110, 11, 40, 0 },
        { 0, 650, 525, 310, W_SAW, 20, 40, E_LINEAR, C_OUT, 0, 11, 40, 0 },
        { 0, 650, 1500, 900, W_NOISE, 14, 60, E_LINEAR, C_LINEAR, 24, 0, 0, 0 },
        { 560, 90, 200, 120, W_NOISE, 26, 4, E_PLUCK, C_LINEAR, 15, 0, 0, 0 } } },
    /* SFX_SING: Skogsrået sings between the trees, soft and wavering */
    { { { 0, 1100, 659, 659, W_SINE, 40, 90, E_NOTES, C_LINEAR, 0, 6, 9, 7 },
        { 40, 1060, 1319, 1319, W_SINE, 10, 120, E_NOTES, C_LINEAR, 0, 6, 9, 7 },
        { 0, 1100, 330, 330, W_TRIANGLE, 14, 250, E_LINEAR, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_BELL (at most 1.48 s, the web page's buffer at 11 kHz): the church bell, a low
       strike and partials that ring on: the hum, the fundamental, the minor third and the
       fifth above, and the clang of the clapper */
    { { { 0, 1450, 196, 196, W_SINE, 36, 4, E_PLUCK, C_LINEAR, 0, 3, 2, 0 },
        { 0, 1300, 392, 392, W_SINE, 38, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 1000, 466, 466, W_SINE, 18, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 750, 587, 587, W_SINE, 14, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 450, 1046, 1046, W_SINE, 10, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 60, 2600, 1800, W_NOISE, 22, 3, E_PLUCK, C_OUT, 38, 0, 0, 0 } } },
    /* SFX_ROAR: Bergtrollet roars, a deep rumble that rises and falls */
    { { { 0, 1300, 70, 110, W_SAW, 36, 120, E_HOLD, C_OUT, 0, 9, 30, 0 },
        { 0, 1300, 140, 220, W_SQUARE, 16, 120, E_HOLD, C_OUT, 0, 9, 30, 0 },
        { 0, 1300, 500, 260, W_NOISE, 36, 150, E_HOLD, C_LINEAR, 11, 0, 0, 0 } } },
    /* SFX_JINGLE: the sleigh bell at its stand, a shaken jingle */
    { { { 0, 160, 2637, 2637, W_SINE, 24, 3, E_PLUCK, C_LINEAR, 0, 30, 6, 0 },
        { 70, 160, 3136, 3136, W_SINE, 22, 3, E_PLUCK, C_LINEAR, 0, 30, 6, 0 },
        { 140, 160, 2794, 2794, W_SINE, 21, 3, E_PLUCK, C_LINEAR, 0, 30, 6, 0 },
        { 210, 240, 3520, 3520, W_SINE, 20, 3, E_PLUCK, C_LINEAR, 0, 30, 6, 0 },
        { 0, 420, 4200, 4200, W_NOISE, 10, 4, E_PLUCK, C_LINEAR, 24, 0, 0, 0 } } },
    /* SFX_COWBELL: the cowbell, clonk, clonk */
    { { { 0, 420, 560, 560, W_SQUARE, 22, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 420, 845, 845, W_TRIANGLE, 26, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 300, 480, 560, 560, W_SQUARE, 18, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 300, 480, 845, 845, W_TRIANGLE, 20, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_FIDDLE: Näcken's fiddle, a bowed chord up */
    { { { 0, 1000, 587, 587, W_SAW, 26, 50, E_NOTES, C_LINEAR, 0, 6, 10, 1 },
        { 0, 1000, 294, 294, W_SAW, 13, 90, E_LINEAR, C_LINEAR, 0, 6, 10, 0 } } },
    /* SFX_WHISTLE: the willow whistle, a quick run up and a breath */
    { { { 0, 720, 1175, 1175, W_SINE, 38, 12, E_NOTES, C_LINEAR, 0, 7, 8, 5 },
        { 0, 720, 3000, 3000, W_NOISE, 6, 30, E_LINEAR, C_LINEAR, 24, 0, 0, 0 } } },
    /* SFX_LUR: the birch-bark horn, a rough call that rises */
    { { { 0, 1250, 220, 294, W_SQUARE, 22, 120, E_HOLD, C_OUT, 110, 5, 8, 0 },
        { 0, 1250, 440, 587, W_SAW, 15, 150, E_HOLD, C_OUT, 0, 5, 8, 0 },
        { 0, 300, 1200, 600, W_NOISE, 10, 20, E_LINEAR, C_LINEAR, 38, 0, 0, 0 } } },
    /* SFX_SWITCH: the switch is thrown, klonk-klack */
    { { { 0, 60, 2200, 1500, W_NOISE, 30, 3, E_PLUCK, C_LINEAR, 33, 0, 0, 0 },
        { 0, 150, 330, 300, W_TRIANGLE, 34, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 130, 60, 2600, 1800, W_NOISE, 26, 3, E_PLUCK, C_LINEAR, 33, 0, 0, 0 },
        { 130, 150, 260, 240, W_TRIANGLE, 28, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_RAIL: the cart lands on the rails again, clack-clack */
    { { { 0, 50, 1600, 1000, W_NOISE, 26, 3, E_PLUCK, C_LINEAR, 44, 0, 0, 0 },
        { 0, 130, 180, 120, W_TRIANGLE, 38, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 90, 50, 1600, 1000, W_NOISE, 20, 3, E_PLUCK, C_LINEAR, 44, 0, 0, 0 },
        { 90, 130, 170, 110, W_TRIANGLE, 30, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_CLATTER: the stolen things come down, a rattle of pots, bells and spoons */
    { { { 0, 520, 3000, 1500, W_NOISE, 26, 4, E_PLUCK, C_OUT, 24, 0, 0, 0 },
        { 0, 120, 1760, 1700, W_SQUARE, 14, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 110, 120, 1319, 1300, W_SQUARE, 13, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 230, 150, 2093, 2000, W_SINE, 18, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 340, 170, 988, 980, W_TRIANGLE, 20, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_SUNRISE: the sun comes up over Kullen, a soft chord that grows */
    { { { 0, 1400, 294, 294, W_TRIANGLE, 26, 250, E_HOLD, C_LINEAR, 0, 4, 3, 0 },
        { 200, 1200, 370, 370, W_TRIANGLE, 20, 250, E_HOLD, C_LINEAR, 0, 4, 3, 0 },
        { 400, 1000, 440, 440, W_SINE, 20, 250, E_HOLD, C_LINEAR, 0, 0, 0, 0 },
        { 600, 800, 587, 587, W_SINE, 16, 200, E_HOLD, C_LINEAR, 0, 0, 0, 0 },
        { 700, 700, 1175, 1175, W_SINE, 8, 200, E_NOTES, C_LINEAR, 0, 0, 0, 6 } } },
    /* SFX_SNEEZE: Mosslurven sneezes at the bouquet, "a-a-a-TJO!" */
    { { { 0, 500, 300, 520, W_SQUARE, 16, 60, E_LINEAR, C_IN, 0, 8, 10, 0 },
        { 0, 500, 600, 1040, W_TRIANGLE, 14, 60, E_LINEAR, C_IN, 0, 8, 10, 0 },
        { 520, 260, 4000, 1500, W_NOISE, 46, 4, E_PLUCK, C_OUT, 11, 0, 0, 0 },
        { 520, 180, 700, 300, W_SQUARE, 24, 4, E_PLUCK, C_OUT, 0, 0, 0, 0 } } },
    /* SFX_TUMBLE: he falls off the little Dala horse, a wobble down, a thump and a clatter */
    { { { 0, 450, 500, 130, W_TRIANGLE, 34, 4, E_LINEAR, C_IN, 0, 12, 20, 0 },
        { 420, 200, 140, 50, W_SINE, 56, 3, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 420, 90, 1500, 700, W_NOISE, 28, 3, E_PLUCK, C_LINEAR, 56, 0, 0, 0 },
        { 560, 90, 880, 860, W_TRIANGLE, 20, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_KNOCK: Mosslurven knocks on the glass in front of the camera: a hard little tick of
       the knuckle, a dull thump of the pane, and the glass ringing briefly over it */
    { { { 0, 14, 4500, 3000, W_NOISE, 34, 4, E_PLUCK, C_LINEAR, 200, 0, 0, 0 },
        { 0, 80, 240, 170, W_SINE, 34, 4, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 0, 230, 1865, 1850, W_SINE, 22, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 160, 2794, 2780, W_SINE, 12, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 0, 110, 4186, 4170, W_SINE, 6, 4, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_GIGGLE: Mosslurven titters, "hi-hi-hi", each a little lower, with a breath */
    { { { 0, 80, 950, 1150, W_TRIANGLE, 36, 8, E_PLUCK, C_IN, 0, 18, 14, 0 },
        { 130, 80, 880, 1060, W_TRIANGLE, 33, 8, E_PLUCK, C_IN, 0, 18, 14, 0 },
        { 260, 130, 820, 960, W_TRIANGLE, 30, 8, E_PLUCK, C_IN, 0, 18, 14, 0 },
        { 0, 400, 2500, 2000, W_NOISE, 5, 30, E_LINEAR, C_LINEAR, 60, 0, 0, 0 } } },
    /* SFX_RUSTLE: the moss rustles as he goes into it or out of it */
    { { { 0, 260, 1800, 1200, W_NOISE, 30, 40, E_LINEAR, C_LINEAR, 55, 0, 0, 0 },
        { 120, 300, 1600, 1000, W_NOISE, 26, 50, E_LINEAR, C_LINEAR, 45, 0, 0, 0 } } },
    /* SFX_HOOT: the owl, "hoo ... hoo-hoo", soft and low, with a little breath in it */
    { { { 0, 260, 392, 370, W_SINE, 40, 40, E_LINEAR, C_OUT, 0, 5, 6, 0 },
        { 380, 140, 370, 350, W_SINE, 34, 25, E_LINEAR, C_OUT, 0, 5, 6, 0 },
        { 560, 260, 370, 340, W_SINE, 36, 30, E_LINEAR, C_OUT, 0, 5, 6, 0 },
        { 0, 820, 900, 700, W_NOISE, 4, 60, E_LINEAR, C_LINEAR, 40, 0, 0, 0 } } },
    /* SFX_OAR: an oar dips in and pulls through the water, soft and low, with a drip after */
    { { { 0, 320, 900, 400, W_NOISE, 26, 60, E_LINEAR, C_OUT, 30, 0, 0, 0 },
        { 0, 120, 220, 140, W_SINE, 22, 6, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 340, 50, 1700, 2400, W_SINE, 8, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_STEP_GRASS: a soft brush of grass under a foot */
    { { { 0, 70, 2200, 1400, W_NOISE, 26, 6, E_PLUCK, C_LINEAR, 50, 0, 0, 0 },
        { 0, 45, 140, 90, W_SINE, 16, 3, E_PLUCK, C_OUT, 0, 0, 0, 0 } } },
    /* SFX_STEP_STONE: a short hard tap and a grain of gravel */
    { { { 0, 30, 3200, 2600, W_NOISE, 24, 1, E_PLUCK, C_LINEAR, 130, 0, 0, 0 },
        { 0, 45, 320, 230, W_TRIANGLE, 20, 1, E_PLUCK, C_OUT, 0, 0, 0, 0 } } },
    /* SFX_STEP_WOOD: a hollow knock on a plank */
    { { { 0, 90, 190, 150, W_TRIANGLE, 22, 2, E_PLUCK, C_OUT, 0, 0, 0, 0 },
        { 0, 30, 1200, 900, W_NOISE, 6, 2, E_PLUCK, C_LINEAR, 80, 0, 0, 0 } } },
    /* SFX_STEP_MOSS: a damp, muffled squelch */
    { { { 0, 110, 900, 480, W_NOISE, 26, 12, E_PLUCK, C_OUT, 22, 0, 0, 0 },
        { 0, 70, 110, 80, W_SINE, 16, 5, E_PLUCK, C_OUT, 0, 0, 0, 0 } } },
    /* SFX_STEP_WATER: a splashing step, and a drop */
    { { { 0, 130, 1500, 700, W_NOISE, 34, 8, E_PLUCK, C_OUT, 30, 0, 0, 0 },
        { 30, 60, 900, 1600, W_SINE, 9, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 } } },
    /* SFX_MOOD_CHEER: three bright notes up, a major chord on a music box */
    { { { 0, 160, 1047, 1047, W_TRIANGLE, 16, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 90, 160, 1319, 1319, W_TRIANGLE, 16, 3, E_PLUCK, C_LINEAR, 0, 0, 0, 0 },
        { 180, 300, 1568, 1568, W_TRIANGLE, 18, 3, E_PLUCK, C_LINEAR, 0, 5, 4, 0 } } },
    /* SFX_MOOD_FEAR: two low notes a half step apart, trembling */
    { { { 0, 420, 196, 185, W_TRIANGLE, 22, 40, E_LINEAR, C_OUT, 0, 9, 10, 0 },
        { 0, 420, 208, 196, W_SINE, 14, 40, E_LINEAR, C_OUT, 0, 9, 10, 0 } } },
};

static int32_t samples_at(int32_t ms, int32_t rate) { return ms * rate / 1000; }

int sfx_length_at(int id, int32_t rate)
{
    int32_t n = 0, k;
    if (id < 0 || id >= SFX_COUNT) return 0;
    for (k = 0; k < MAX_LAYERS; k++) {
        const layer *l = &DEFS[id].l[k];
        if (l->ms && samples_at(l->at, rate) + samples_at(l->ms, rate) > n) n = samples_at(l->at, rate) + samples_at(l->ms, rate);
    }
    return (int)n;
}

int sfx_length(int id) { return sfx_length_at(id, SFX_RATE); }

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

/* A one-pole low-pass at `hz`, as its coefficient in 1/65536: 1 - e^(-2 pi hz / rate). Once
   per layer, not per sample. */
static int32_t lowpass_coef(int32_t hz, int32_t rate)
{
    uint32_t w, x;
    int i;
    if (hz <= 0 || hz * 20 >= rate * 9) return 65536; /* at or past 0.45 of the rate: open */
    w = (uint32_t)hz * (3373259426u / (uint32_t)rate) * 2; /* 2 pi hz / rate, 1.0 = 2^30 */
    x = (1u << 30) - (w >> 8); /* e^-w = (1 - w/256)^256 */
    for (i = 0; i < 8; i++) x = (uint32_t)((uint64_t)x * x >> 30);
    return (int32_t)(((1u << 30) - x) >> 14);
}

/* One step of a one-pole low-pass: `*state` holds the output in 1/256 of a sample. */
static int32_t lowpass(int32_t *state, int32_t in, int32_t coef)
{
    *state += (int32_t)((int64_t)(in * 256 - *state) * coef >> 16);
    return *state >> 8;
}

/* The polyBLEP correction for a step up of 2 at phase 0, with `dt` the phase step per sample;
   1.0 = 32768. Smooths the jump over the samples on either side of it. */
static int32_t blep(uint32_t t, uint32_t dt)
{
    uint32_t d = dt >> 15;
    int32_t x;
    if (!d) return 0;
    if (t < dt) {
        x = (int32_t)(t / d); /* t / dt, 0..1 */
        if (x > 32768) x = 32768;
        return 2 * x - (x * x >> 15) - 32768;
    }
    if (t > ~dt) {
        x = -(int32_t)(~t / d); /* (t - 1) / dt, -1..0 */
        if (x < -32768) x = -32768;
        return (x * x >> 15) + 2 * x + 32768;
    }
    return 0;
}

typedef struct {
    uint32_t phase, lfo, noise;
    int32_t held, lp;
    int32_t coef; /* the noise's low-pass, 1/65536 */
} voice;

typedef struct {
    int32_t rate;
    uint32_t phase_per_hz; /* 2^32 / rate: one Hz as a step of the 32-bit phase */
    int32_t attack_min, release;
} render_ctx;

/* One sample of layer `l` at sample j of its length n (0 <= j < n), 32767 at full volume. */
static int32_t layer_sample(const render_ctx *r, const layer *l, voice *v, int32_t j, int32_t n)
{
    int32_t t, c, f, w, e, a, rel;
    int count = ARPS[l->arp][0], note = 0;
    uint32_t dt, tj = (uint32_t)j, tn = (uint32_t)n;
    /* how far into the layer, 1/65536: a layer of 65536 samples or more (the bell at 48 kHz)
       is halved first, so that j << 16 stays within 32 bits */
    while (tn > 65535) {
        tj >>= 1;
        tn >>= 1;
    }
    t = (int32_t)((tj << 16) / tn);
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
        v->lfo += (uint32_t)l->vib_hz * r->phase_per_hz;
        tri = (int32_t)(v->lfo >> 23); /* 0..511 */
        tri = tri < 256 ? tri * 2 - 256 : 767 - tri * 2; /* -256..256 */
        f += f * l->vib * tri >> 16;
    }
    if (f < 1) f = 1;
    dt = (uint32_t)f * r->phase_per_hz;
    v->phase += dt;
    /* the wave, -32768..32768 */
    switch (l->wave) {
    case W_SQUARE: {
        uint32_t duty = (uint32_t)(l->color ? l->color : 128u) << 24;
        w = v->phase < duty ? 32767 : -32767;
        w += blep(v->phase, dt) - blep(v->phase - duty, dt);
        break;
    }
    case W_TRIANGLE: {
        int32_t p = (int32_t)(v->phase >> 16); /* 0..65535 */
        w = p < 32768 ? p * 2 - 32768 : 98303 - p * 2;
        break;
    }
    case W_SAW: w = (int32_t)(v->phase >> 16) - 32768 - blep(v->phase, dt); break;
    case W_SINE: {
        int32_t p = (int32_t)(v->phase >> 17 & 0x7FFF); /* half a period, 0..32767 */
        int32_t y = (p * (32768 - p)) >> 13; /* a parabola, 0..32768 */
        w = (y * 25395 + ((y * y) >> 15) * 7373) >> 15; /* 0.775 y + 0.225 y^2: within 0.1% of a sine */
        if (v->phase & 0x80000000u) w = -w;
        break;
    }
    default:
        /* noise, sampled and held at the pitch, then low-pass filtered */
        if ((v->held += f) >= r->rate) {
            v->held %= r->rate;
            v->noise ^= v->noise << 13;
            v->noise ^= v->noise >> 17;
            v->noise ^= v->noise << 5;
        }
        w = (int32_t)(v->noise & 0xFFFF) - 32768;
        if (v->coef < 65536) w = lowpass(&v->lp, w, v->coef);
        break;
    }
    if (w > 32767) w = 32767;
    if (w < -32767) w = -32767;
    /* the envelope */
    a = samples_at(l->attack, r->rate);
    if (a < r->attack_min) a = r->attack_min;
    if (l->env == E_NOTES && count) {
        int32_t len = n / count, k = j - note * len;
        e = fall((int32_t)(((uint32_t)k << 16) / (uint32_t)(len ? len : 1)), E_NOTES); /* (1-t)^2 per note */
        if (a > len / 2) a = len / 2;
        if (k < a) e = e * (k >> 2) / ((a >> 2) + 1);
    } else if (l->env == E_HOLD) {
        int32_t hold = n * 7 / 10;
        e = j < hold ? 65536 : (int32_t)(((uint32_t)(n - j) << 16) / (uint32_t)(n - hold));
        if (j < a) e = (int32_t)(((uint32_t)j << 16) / (uint32_t)a);
    } else {
        e = fall(t, l->env);
        if (a > n / 2) a = n / 2;
        if (j < a) e = e * (j >> 2) / ((a >> 2) + 1);
    }
    /* and a short fade at the very end, so no layer stops on a click */
    rel = r->release < n / 4 ? r->release : n / 4;
    if (rel > 0 && n - j < rel) e = e * (n - j) / rel;
    return (w * l->volume / 127) * (e >> 4) >> 12;
}

/* Renders sound `id` at `rate` into o16 (16-bit) or o8 (8-bit offset binary). */
static void render(int id, int32_t rate, int16_t *o16, uint8_t *o8)
{
    voice voices[MAX_LAYERS];
    render_ctx r;
    int32_t n, i, k, start[MAX_LAYERS], len[MAX_LAYERS], mix_coef, lp1 = 0, lp2 = 0;
    if (id < 0 || id >= SFX_COUNT) return;
    if (rate < 8000) rate = 8000;
    if (rate > 48000) rate = 48000;
    r.rate = rate;
    r.phase_per_hz = (uint32_t)(0xFFFFFFFFu / (uint32_t)rate);
    r.attack_min = samples_at(MIN_ATTACK_MS, rate);
    r.release = samples_at(RELEASE_MS, rate);
    n = sfx_length_at(id, rate);
    for (k = 0; k < MAX_LAYERS; k++) {
        const layer *l = &DEFS[id].l[k];
        voices[k].phase = voices[k].lfo = 0;
        voices[k].noise = 0x12345678u + (uint32_t)k * 0x9E3779B9u;
        voices[k].held = voices[k].lp = 0;
        voices[k].coef = l->wave == W_NOISE && l->color ? lowpass_coef(l->color * 20, rate) : 65536;
        start[k] = samples_at(l->at, rate);
        len[k] = l->ms ? samples_at(l->ms, rate) : 0;
    }
    mix_coef = lowpass_coef(MIX_CUTOFF_HZ, rate);
    for (i = 0; i < n; i++) {
        int32_t mix = 0;
        for (k = 0; k < MAX_LAYERS; k++)
            if (len[k] && i >= start[k] && i < start[k] + len[k])
                mix += layer_sample(&r, &DEFS[id].l[k], &voices[k], i - start[k], len[k]);
        mix = mix * SFX_GAIN >> 8;
        if (mix_coef < 65536) mix = lowpass(&lp2, lowpass(&lp1, mix, mix_coef), mix_coef);
        if (mix > 32767) mix = 32767;
        if (mix < -32767) mix = -32767;
        if (o16) o16[i] = (int16_t)mix;
        if (o8) {
            int32_t b = (mix + 32768 + 128) >> 8; /* 128 + mix / 256, rounded */
            o8[i] = (uint8_t)(b < 1 ? 1 : b > 255 ? 255 : b);
        }
    }
}

void sfx_render(int id, uint8_t *out) { render(id, SFX_RATE, 0, out); }
void sfx_render16(int id, int32_t rate, int16_t *out) { render(id, rate, out, 0); }

/* ---------------------------------------------------------------- when to play, and how */

/*
 * Per effect: the shortest time between two starts (a second start sooner is dropped: two
 * players landing together, a run of pips), and how far the pitch may wander per play, in
 * 1/1024. The tuned ones (bells, chords, the instruments at Kullen) wander very little, so they
 * stay in tune with the music.
 */
typedef struct {
    uint16_t cooldown_ms;
    uint8_t spread;
} sfx_policy;

static const sfx_policy POLICY[SFX_COUNT] = {
    { 120, 40 }, /* SFX_JUMP */
    { 150, 40 }, /* SFX_THROW */
    { 120, 48 }, /* SFX_SHOOT */
    { 150, 40 }, /* SFX_POUND */
    { 300, 0 }, /* SFX_WATCH */
    { 250, 30 }, /* SFX_BLOW */
    { 250, 40 }, /* SFX_SLIDE */
    { 200, 24 }, /* SFX_STUN */
    { 400, 40 }, /* SFX_SCARE */
    { 300, 30 }, /* SFX_HURT */
    { 600, 0 }, /* SFX_ALMOST */
    { 120, 6 }, /* SFX_FLOWER */
    { 70, 16 }, /* SFX_BERRY */
    { 500, 0 }, /* SFX_SOUND_FOUND */
    { 1000, 0 }, /* SFX_ALL_FLOWERS */
    { 250, 48 }, /* SFX_SPLASH */
    { 400, 48 }, /* SFX_PIP */
    { 1200, 30 }, /* SFX_NEIGH */
    { 1200, 0 }, /* SFX_SING */
    { 1000, 0 }, /* SFX_BELL */
    { 1500, 30 }, /* SFX_ROAR */
    { 400, 0 }, /* SFX_JINGLE */
    { 500, 0 }, /* SFX_COWBELL */
    { 800, 0 }, /* SFX_FIDDLE */
    { 600, 0 }, /* SFX_WHISTLE */
    { 1000, 0 }, /* SFX_LUR */
    { 200, 30 }, /* SFX_SWITCH */
    { 120, 40 }, /* SFX_RAIL */
    { 400, 30 }, /* SFX_CLATTER */
    { 2000, 0 }, /* SFX_SUNRISE */
    { 800, 30 }, /* SFX_SNEEZE */
    { 400, 30 }, /* SFX_TUMBLE */
    { 150, 24 }, /* SFX_KNOCK */
    { 800, 30 }, /* SFX_GIGGLE */
    { 400, 40 }, /* SFX_RUSTLE */
    { 1500, 20 }, /* SFX_HOOT */
    { 250, 30 }, /* SFX_OAR */
    { 160, 60 }, /* SFX_STEP_GRASS */
    { 160, 60 }, /* SFX_STEP_STONE */
    { 160, 50 }, /* SFX_STEP_WOOD */
    { 160, 60 }, /* SFX_STEP_MOSS */
    { 160, 60 }, /* SFX_STEP_WATER */
    { 600, 0 }, /* SFX_MOOD_CHEER */
    { 2000, 0 }, /* SFX_MOOD_FEAR */
};

#define HEAT_COOL_MS 800 /* one start's worth of heat cools off in this long */
#define HEAT_MAX 1024 /* four quick starts in a row: the next is half as loud */

void sfx_gate_init(sfx_gate *g, uint32_t seed)
{
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 0x9E3779B9u;
}

static uint32_t gate_random(sfx_gate *g)
{
    g->rng ^= g->rng << 13;
    g->rng ^= g->rng >> 17;
    g->rng ^= g->rng << 5;
    return g->rng;
}

int32_t sfx_gate_play(sfx_gate *g, int id, uint32_t now_ms, int32_t *rate)
{
    int32_t gain, heat, spread;
    uint32_t r;
    *rate = 65536;
    if (id < 0 || id >= SFX_COUNT) return 0;
    heat = g->heat[id];
    if (g->started[id]) {
        uint32_t dt = now_ms - g->last[id];
        if (dt < POLICY[id].cooldown_ms) return 0;
        if (dt > 60000) dt = 60000;
        heat -= (int32_t)(dt * 256 / HEAT_COOL_MS);
        if (heat < 0) heat = 0;
    }
    /* quick repeats come a little softer, down to half */
    gain = 256 - (heat > HEAT_MAX ? HEAT_MAX : heat) / 8;
    r = gate_random(g);
    gain = gain * (232 + (int32_t)(r % 25)) >> 8; /* and up to 1 dB lower, at random */
    spread = POLICY[id].spread;
    if (spread) *rate = 65536 + ((int32_t)(r >> 8 & 0xFFFF) % (2 * spread + 1) - spread) * 64;
    /* the heat stops where the gain does, or a long walk would take minutes to cool off */
    g->heat[id] = (heat > HEAT_MAX ? HEAT_MAX : heat) + 256;
    g->last[id] = now_ms;
    g->started[id] = 1;
    return gain < 1 ? 1 : gain;
}

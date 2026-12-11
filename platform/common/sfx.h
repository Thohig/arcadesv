/*
 * The sound effects, synthesized with integer arithmetic so every platform gets the same
 * bytes at a given rate. The synthesizer works at any sample rate: the Mac takes 8-bit offset
 * binary mono (128 = silence) at SFX_RATE, the native format of the classic Mac Sound
 * Manager; the web page and SDL take 16-bit samples at SFX_HQ_RATE.
 *
 * The shells also ask sfx_gate_play before each effect they start: it keeps the same effect
 * from being started again right away, makes quick repeats a little quieter, and gives every
 * play a slightly different pitch and level, so repeats do not sound identical. Its random
 * numbers are its own: sound never touches the game's state.
 */
#ifndef MSNT_SFX_H
#define MSNT_SFX_H

#include <stdint.h>
#include "game.h"

#define SFX_RATE 11127 /* the Mac's "11 kHz" rate (rate11khz) */
#define SFX_HQ_RATE 44100 /* the web page and SDL */

/* Number of samples sound `id` (SFX_*) needs at SFX_RATE. */
int sfx_length(int id);
/* Writes sfx_length(id) 8-bit offset binary samples at SFX_RATE. */
void sfx_render(int id, uint8_t *out);

/* Number of samples sound `id` needs at `rate` (8000..48000). */
int sfx_length_at(int id, int32_t rate);
/* Writes sfx_length_at(id, rate) signed 16-bit samples at `rate`. */
void sfx_render16(int id, int32_t rate, int16_t *out);

typedef struct {
    uint32_t rng; /* the gate's own random numbers, never the game's */
    uint32_t last[SFX_COUNT]; /* when each effect last started, ms */
    int32_t heat[SFX_COUNT]; /* recent starts, 256 each, cooling off with time */
    uint8_t started[SFX_COUNT];
} sfx_gate;

void sfx_gate_init(sfx_gate *g, uint32_t seed);
/*
 * Effect `id` is about to start at `now_ms` (any clock in milliseconds that wraps at 2^32).
 * Returns its gain, 1..256 (256 = as rendered), or 0 when it should not be started because it
 * started only a moment ago. `*rate` is the playback speed for this play, 16.16 (65536 = as
 * rendered): a little higher or lower each time.
 */
int32_t sfx_gate_play(sfx_gate *g, int id, uint32_t now_ms, int32_t *rate);

#endif

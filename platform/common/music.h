/*
 * The music: a small tracker with synthesized instruments, mixed to 8-bit mono at
 * MUSIC_RATE, the same bytes on every platform (integer arithmetic only).
 *
 * The song is the family's midsummer tune from the music box. The music box itself (melody
 * and its low tines) always plays; every stolen sound the players have found turns on one
 * more channel, faded in: the bell, the whistle and the cowbell. By the tarn Näcken plays
 * along on his fiddle, a stroke on every beat, and the lily pads go under on the beats.
 *
 * Timing belongs to the core: a row is MUSIC_STEPS_PER_ROW game steps (core/tuning.h). In a
 * level the shells call music_follow every frame with the core's step, so what is heard
 * lines up with the game (the lily pads in Tjärnen will move to it); on pages and in the
 * title the music plays on by itself.
 *
 * The shells only move bytes: Mac through a Sound Manager double buffer, the web through
 * Web Audio buffers and SDL through its audio queue.
 */
#ifndef MSNT_MUSIC_H
#define MSNT_MUSIC_H

#include <stdint.h>
#include "sfx.h"
#include "campaign.h"

#define MUSIC_RATE SFX_RATE
#define MUSIC_CHANNELS 8

/* How often the music plays (the setting "Musik"): always, now and then, or never. Now and then
   it plays as a level starts, while something happens (a meeting, a ride, a chase, the dream,
   a new instrument, Mosslurven close by) and on pages and menus; in between it fades out and
   the region's own sounds are heard: crickets, wind, water, frogs, drops, birds. */
enum { MUSIC_ALWAYS = 0, MUSIC_SOMETIMES = 1, MUSIC_OFF = 2 };

typedef struct {
    int32_t sample; /* instrument, or -1 when silent */
    uint32_t phase; /* 16.16 position in the instrument's samples */
    uint32_t step; /* 16.16 advance per output sample: the note's pitch */
    int32_t release; /* samples since the note was let go, or -1 while held */
} music_voice;

typedef struct {
    music_voice voice[MUSIC_CHANNELS];
    int32_t pos; /* samples into the song */
    int32_t row; /* the next row to start */
    int32_t row_pos; /* where that row starts */
    int32_t gain[MUSIC_CHANNELS], target[MUSIC_CHANNELS]; /* 0..256, faded towards target */
    int32_t nudge; /* -1, 0 or 1: the song's clock is pulled towards the core's */
    int32_t count; /* samples rendered, for the nudges */
    int32_t paused; /* renders silence and stands still */
    int32_t reverse; /* Maran's dream: the rows are played from the back */
    int32_t voices; /* the voices won (progress_t.voices): that many notes of the hummed part are sung */
    int32_t mode; /* MUSIC_ALWAYS, MUSIC_SOMETIMES or MUSIC_OFF */
    int32_t jul; /* the Christmas night: a celesta and sleigh bells (music_set_jul); kept by music_init */
    int32_t presence, presence_target; /* 0..256: the whole music, faded in and out */
    int32_t keep_until; /* the game step until which the music plays on in a level */
    int32_t last_gives, last_level;
    /* the region's own sounds between the music */
    int32_t amb_region, amb_gain, amb_target;
    uint32_t amb_rng, amb_phase, amb_lfo;
    int32_t amb_lp, amb_lp2, amb_wait, amb_t, amb_len, amb_freq, amb_parts;
} music_t;

/* Builds the instruments and the song on the first call, then starts `m` at the beginning. */
void music_init(music_t *m);
/* Turns on the channels for this many found sounds (faded in, or at once with `now`). */
void music_set_found(music_t *m, int32_t instruments, int now); /* GIVES_* of the meetings met */
/* The voices won in the bonus levels and the dream: each one is one more note of a hummed
   part under the tune, spread over the song (0: the part is silent). */
void music_set_voices(music_t *m, int32_t voices, int now);
/* Näcken's fiddle, which plays in the tarn's levels: a stroke on every beat. */
void music_set_fiddle(music_t *m, int on, int now);
/* MUSIC_ALWAYS, MUSIC_SOMETIMES or MUSIC_OFF; kept by music_init. */
void music_set_mode(music_t *m, int mode);
/* The Christmas night (docs/PLAN_JUL.md): the music box plays as a celesta and the cowbell as
   sleigh bells, from the next note on. Kept by music_init. */
void music_set_jul(music_t *m, int on);
void music_render(music_t *m, uint8_t *out, int32_t n);
/* Jumps to a position in samples, with every note still sounding there. */
void music_seek(music_t *m, int32_t pos);
/*
 * Keeps the song with the core's clock: `step` is the level's game step, and `ahead` how
 * many samples from now the next rendered sample will be heard (what the shell has queued,
 * and the time since that step). Small differences are evened out unheard by moving the
 * song's clock a sample now and then; big ones (a new level, a restart) jump.
 */
void music_follow(music_t *m, int32_t step, int32_t ahead);
/*
 * What every shell does each frame before rendering: the channels follow the sounds found so
 * far, and while a level is running (`running`: the core is stepping it) the song follows its
 * steps. On pages and in menus it plays on by itself.
 */
void music_track(music_t *m, const campaign_t *c, int running, int32_t ahead);
/* Samples in one round of the song. */
int32_t music_length(void);

#endif

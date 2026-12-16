/*
 * The web's music (docs/planer/PLAN_LJUD.md): floating point, stereo, at the page's own rate.
 *
 * The Mac keeps its 8-bit music (music.c) on the branch mac-1. Here on main the web plays this
 * one instead: the family's tune on the music box at home and in the story book, and a tune of
 * its own in every region, in the folk music's keys, on a nyckelharpa with resonance strings
 * and a drone, a hardingfele, a willow flute, a jaw harp and a bagpipe.
 *
 * What plays when is still decided by music_track (music.c): the instruments found, the
 * voices won, Näcken's fiddle, the dream, "Musik: ibland". This file reads those decisions
 * from a music_t that is tracked but never rendered, picks the tune for the place, and adds
 * layers that come and go with the game: a drone of danger, the stamping of a chase, a pulse
 * as the night runs out, glitter in the bonus levels.
 *
 * Timing still belongs to the core: a row is MUSIC_STEPS_PER_ROW game steps, a bar six rows,
 * and in a level the song's clock follows the core's step. Every tune is in 3/4 (or 6/8) and
 * a whole number of bars, so the lily pads and the ring keep their beat in every region.
 *
 * Nothing here touches the game's state, and its random numbers are its own.
 */
#ifndef MSNT_MUSIC_HQ_H
#define MSNT_MUSIC_HQ_H

#include <stdint.h>
#include "music.h"
#include "campaign.h"

#define HQ_CHANNELS 15
#define HQ_RES_STRINGS 12
#define HQ_RES_SIZE 420 /* samples of a resonance string's delay line: the lowest string at 48 kHz */

/* the tunes (hq_song) */
enum { HQ_VISA = 0, HQ_SKOGEN, HQ_TJARNEN, HQ_MYREN, HQ_BERGET, HQ_KULLEN, HQ_SONGS };

/* the page's moods (hq_mood): from the core's SFX_MOOD_* sounds */
enum { HQ_MOOD_CHEER = 0, HQ_MOOD_FEAR };

typedef struct {
    float a1, a2, b0, b1, b2; /* a biquad's coefficients */
} hq_biquad;

typedef struct {
    int32_t inst; /* HQI_*, or -1 when silent */
    float f, f2, amp; /* Hz (f2: a drone's second string), loudness */
    double ph; /* 0..1 */
    double ph2; /* a drone's second string */
    int32_t age; /* samples since the note began */
    int32_t rel; /* samples since it was let go, or -1 while held */
    float env[7], pph[7]; /* the partials of a struck instrument */
    float nz, wander, lvl, trem;
    int32_t grace; /* samples left of a grace note before the main note */
    float grace_f;
    float pluck, center, svf_lp, svf_bp; /* the jaw harp */
    uint32_t rng;
} hq_voice;

typedef struct {
    hq_voice v;
    int32_t body; /* which body the filters are set for */
    float z[5][4]; /* the body filters' state */
    float gain, target; /* 0..1, faded */
} hq_channel;

typedef struct {
    int32_t rate;
    int32_t song, want_song; /* playing, and the one the place asks for */
    float song_gain; /* 0..1: fades out before a change of tune, in after it */
    double pos; /* samples into the song */
    double row_len; /* samples in a row */
    int32_t slot; /* the next sixteenth to start (two a row) */
    int32_t reverse; /* Maran's dream */
    int32_t voices; /* notes of the hummed part won */
    int32_t jul;
    int32_t variant; /* 0..2: the level's ornaments and where its tune begins */
    int32_t offset_bars; /* the tune begins this many bars in */
    int32_t last_level;
    float drift; /* the song clock's pull towards the core's, per sample */
    float presence, presence_target; /* the whole music, faded in and out (music_t's "Musik: ibland") */
    float fear; /* seconds left of the danger drone */
    float still; /* 0..1: nobody moves (Maran's count), everything but the drone fades */
    float night; /* 0..1 of the region's night gone */
    float meet; /* a meeting: the tune softer under the väsen */
    hq_channel ch[HQ_CHANNELS];
    /* the resonance strings */
    float res[HQ_RES_STRINGS][HQ_RES_SIZE];
    float res_n[HQ_RES_STRINGS], res_g[HQ_RES_STRINGS], res_prev[HQ_RES_STRINGS];
    int32_t res_w;
    /* the region's own sounds */
    int32_t amb_region, amb_jul;
    float amb_gain, amb_target;
    uint32_t amb_rng;
    double amb_phase, amb_lfo;
    float amb_lp, amb_lp2, amb_lpb, amb_pan, amb_freq;
    int32_t amb_wait, amb_t, amb_len, amb_parts;
    /* a second voice of the region's sounds: a far call, a bell, a bird of the dawn */
    double amb2_phase;
    float amb2_pan, amb2_freq, amb2_echo[24000];
    int32_t amb2_wait, amb2_t, amb2_len, amb2_kind, amb2_w;
    uint32_t rng;
    int64_t count;
} music_hq;

/* Builds the tunes and the instruments for `rate` (22050..48000) and starts at the beginning. */
void hq_init(music_hq *h, int32_t rate);
/*
 * Each frame before rendering: `m` is the music_t that music_track has just decided for
 * (never rendered), `c` the campaign, `running` whether the page steps a level, and `ahead`
 * samples (at h->rate) until the first rendered sample is heard, counted from the core's step.
 */
void hq_track(music_hq *h, const music_t *m, const campaign_t *c, int running, int32_t ahead);
/* `n` stereo frames, interleaved left and right, about -1..1. */
void hq_render(music_hq *h, float *lr, int32_t n);
/* A mood the core sent (HQ_MOOD_*): a väsen close in front brings the danger drone for a while. */
void hq_mood(music_hq *h, int kind);
/* Plays tune `song` from its start at once (the tools and the tests). */
void hq_force_song(music_hq *h, int song);
/* The tune that plays, HQ_*. */
int hq_song(const music_hq *h);
/* Samples in one round of tune `song` at the rate. */
int32_t hq_length(const music_hq *h, int song);
/* Rows in one round of tune `song`. */
int32_t hq_rows(int song);

/* ---------------------------------------------------------------- the web's own sounds */

/* Sounds the page plays where the game is silent today (PLAN_LJUD.md, förslag 6), and the
   ones it plays instead of the Mac's (the forest's kulning). Rendered once at start. */
enum {
    HQS_CLEAR = 0, /* a level done: a short cadence on the nyckelharpa */
    HQS_DAWN, /* the night ran out: a cock far off, and birds waking */
    HQS_LOST, /* both lost: two low notes dying out */
    HQS_SHAKE, /* the ground shakes: a dull thud */
    HQS_PAGE, /* a page of the story book turns */
    HQS_MENU_MOVE, /* a wooden click */
    HQS_MENU_PICK, /* a small tone */
    HQS_LAND, /* a soft landing after a high jump */
    HQS_SNOW1, HQS_SNOW2, HQS_SNOW3, /* steps in the snow on the Christmas night */
    HQS_KULNING, /* Skogsrået's song: a herding call with an echo */
    HQS_COUNT
};
int hq_sfx_length(int id, int32_t rate);
/* Writes hq_sfx_length(id, rate) samples, about -1..1. */
void hq_sfx_render(int id, int32_t rate, float *out);

#endif

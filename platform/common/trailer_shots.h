/*
 * The trailer's shots, shared by the two ways it is made: tools/trailer/trailer.c (the Mac's 8-bit
 * pictures, and the sound and music for both) and the web page's trailer mode (web_api.c,
 * filmed by tools/trailer/record.swift in 1920 x 1080). Both play the same shots with the same
 * computer players from the same deterministic core, so the web's pictures and the sound mixed
 * from the C side belong together frame for frame.
 */
#ifndef MSNT_TRAILER_SHOTS_H
#define MSNT_TRAILER_SHOTS_H

#include "game.h"
#include "bot.h"

#define TRAILER_FPS 25 /* the shots' frames are counted at this rate; the web films at twice it */

enum {
    S_PLAY = 0, /* the computer players play the level */
    S_STILL, /* nobody moves: the level as it lies */
    S_MARA, /* Maran comes for the one standing still */
    S_DREAM, /* in her dream: the level mirrored, the music backwards */
    S_FINALE, /* the top: the gift */
    S_FEAST, /* the top: the dance */
    S_TITLE, /* the title over the feast */
    S_KNOCK /* the title screen's play: Mosslurven knocks on the glass (titleshow.h) */
};

#define GIVES_ALL (GIVES_BELL | GIVES_WHISTLE | GIVES_COWBELL | GIVES_CHURCHBELL | GIVES_LUR | GIVES_FIDDLE)

/* A key script (the second trailer): from game step `at` (game_state.tick) player `player`
   holds `keys` (IN_*) for `steps` steps instead of what the computer would press. A list ends
   with steps 0. */
typedef struct {
    int32_t at, steps, player, keys;
} trailer_key_t;

enum {
    TF_NONE = 0,
    TF_NO_VEIL = 1 << 0, /* S_DREAM: the mirrored level at once, without the dark veil and its words */
    TF_QUIET = 1 << 1 /* the web shows no floating texts in the shot (the third trailer's, under its own words) */
};

typedef struct {
    int32_t id; /* level_info.id: region << 4 | place */
    int32_t x; /* > 0: the players are put here (world units) before the shot is played in */
    int32_t start; /* game steps played before the shot is filmed */
    int32_t frames; /* at TRAILER_FPS */
    int32_t special; /* S_* */
    int32_t gives; /* the instruments heard */
    const char *caption; /* over the lower part of the picture, or 0 */
    /* The second trailer's (docs/planer/PLAN_TRAILER2.md); the first leaves them 0: Lasse and Majken,
       played by the computer throughout. */
    int32_t pair; /* PAIR_* (figure.h) */
    const trailer_key_t *keys; /* or 0 */
    int32_t flags; /* TF_* */
} trailer_shot_t;

/* version 0 the long trailer (about 70 s), 1 the short one (15 s), 2 the second trailer's
   game shots ("Välj två", trailer2_shots.c), 3 the third's ("Papperteatern", trailer3_shots.c) */
int trailer_count(int version);
const trailer_shot_t *trailer_shot(int version, int s);
int trailer_level_index(int32_t id); /* the index in LEVELS of a level id */

/* Loads the shot's level into lv, starts g and the two bots as the shot wants, and plays its
   `start` steps; returns the level's index in LEVELS. The title play (S_KNOCK) needs nothing
   from the core but its level. */
int trailer_start(game_state *g, level_t *lv, bot_t bots[NUM_PLAYERS], const trailer_shot_t *sh);

/* The keys of one step of the shot (none while the level only lies there). */
void trailer_inputs(bot_t bots[NUM_PLAYERS], const game_state *g, const trailer_shot_t *sh, input_t in[NUM_PLAYERS]);

/* the second trailer's shots (trailer2_shots.c), and the third's ("Papperteatern", trailer3_shots.c) */
int trailer2_count(void);
const trailer_shot_t *trailer2_shot(int s);
int trailer3_count(void);
const trailer_shot_t *trailer3_shot(int s);

#endif

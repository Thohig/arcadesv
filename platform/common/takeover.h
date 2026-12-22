/*
 * Two people at one keyboard: when one of them has pressed nothing for a while (TAKEOVER_STEPS)
 * while the other plays on, the computer (core/bot.c, as a companion) plays that figure until
 * its player presses a key again. Every shell calls takeover_step on the step's keys before
 * the core gets them. It is the shell's: the core sees only keys, so the game is the same.
 */
#ifndef MSNT_TAKEOVER_H
#define MSNT_TAKEOVER_H

#include "game.h"
#include "bot.h"

#define TAKEOVER_STEPS TICKS(20000)

typedef struct {
    int32_t idle[NUM_PLAYERS]; /* steps in a level without a key from that player */
    int32_t on[NUM_PLAYERS]; /* the computer plays that figure */
    bot_t bot[NUM_PLAYERS];
    const bot_persona *persona; /* how it plays (bot_aid_persona); NULL: as a companion */
} takeover_t;

/* `in`: what each player pressed this step; `in_level`: the core plays a level now. Replaces the
   keys of a figure the computer plays. Returns the figures it plays, as bits (1 << player). */
int takeover_step(takeover_t *t, const game_state *g, int in_level, input_t in[NUM_PLAYERS], uint32_t seed);
/* As takeover_step, but only over the places in `people` (bits): the ones people play. The other
   places (the computer's own) are left as they are and never count as someone still playing. */
int takeover_step_people(takeover_t *t, const game_state *g, int in_level, input_t in[NUM_PLAYERS], uint32_t seed, int people);
/* Whom a figure the computer plays stays with: `now` while that place's person plays, else the
   first of the places in `people` whose person does; nobody playing: still `now`. The figures
   taken over do so by themselves; a shell asks for the computer's own. */
int takeover_lead(const takeover_t *t, int people, int now);
void takeover_reset(takeover_t *t);

#endif

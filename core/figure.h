/*
 * The figures and what each one can do (docs/FIGURER.md). The core asks for an ability, not
 * for Lasse or Majken, so another pair of figures can play the same levels. A role that neither
 * of them has falls to one of them (player_can): the bigger carries and lifts, the smaller
 * rides and pushes. A player's figure
 * is its body's type (body_t.type), set from carry_t.pair when a level starts; nothing new is
 * kept in game_state, so the game and its hash are the same as before for Lasse and Majken.
 */
#ifndef MSNT_FIGURE_H
#define MSNT_FIGURE_H

#include <stdint.h>

enum {
    CAN_CARRY = 1 << 0, /* carries the other on the shoulders: wades deep then, and throws her up */
    CAN_RIDE = 1 << 1, /* sits on the shoulders of one who can carry */
    CAN_LIFT = 1 << 2, /* lifts, carries and throws a stone (Berget) */
    CAN_PUSH = 1 << 3, /* a lying stone stops her like a wall; she pushes it and rides on it */
    CAN_CRAWL = 1 << 4, /* on all fours under a heap; slides under a gärdesgård */
    CAN_BREAK = 1 << 5, /* pushes through a bush at full speed (the others creep through) */
    KIT_KEY = 1 << 6, /* the steel key, the pocket watch and the belly flop */
    CAN_BLOCK = 1 << 8, /* on the ground and facing it, a creature that walks into him is knocked over */
    KIT_SLING = 1 << 7, /* the slingshot, the dandelion and the slide tackle */
    CAN_FLOAT = 1 << 9, /* light: the gungfly does not sink under her */
    KIT_WHISTLE = 1 << 10 /* the willow whistle: a sound wave far ahead, and the long tone (↓) */
};

/* Which figures play: the first in player slot 0, the second in slot 1. PAIR_ALL is the trio
   (docs/planer/PLAN_TRE.md): Lasse in slot 0, Majken in 1 and Stina in 2. PAIR_COUNT counts the
   pairs, which have their own texts (strings.h); the trio comes after them. */
enum { PAIR_LASSE_MAJKEN = 0, PAIR_LASSE_STINA = 1, PAIR_MAJKEN_STINA = 2, PAIR_COUNT, PAIR_ALL = PAIR_COUNT };

int figure_can(int32_t type, uint32_t what);
/* how far a knock pushes the figure back, in percent of HURT_PUSH: Lasse stands his ground */
int figure_push(int32_t type);
/* how big a figure is: the bigger of two takes the big seat in the rides */
int figure_size(int32_t type);
/* how high one sits on the figure's shoulders or back */
int figure_shoulder(int32_t type);
/* the figure in player slot `idx` for a pair or the trio */
int32_t pair_figure(int32_t pair, int idx);
/* how many play: 2 for a pair, 3 for the trio */
int pair_players(int32_t pair);

#endif

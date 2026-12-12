/*
 * The figures and what each one can do (docs/PLAN_STINA.md). The core asks for an ability, not
 * for Lasse or Majken, so another pair of figures can play the same levels. A player's figure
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
    KIT_SLING = 1 << 7 /* the slingshot, the dandelion and the slide tackle */
};

/* Which figures play: the first in player slot 0, the second in slot 1. */
enum { PAIR_LASSE_MAJKEN = 0, PAIR_COUNT };

int figure_can(int32_t type, uint32_t what);
/* how big a figure is: the bigger of two takes the big seat in the rides */
int figure_size(int32_t type);
/* the figure in player slot `idx` for a pair */
int32_t pair_figure(int32_t pair, int idx);

#endif

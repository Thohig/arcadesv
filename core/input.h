/* Abstract input for one player for one step. Platform shells fill this in; the core never reads keys. */
#ifndef MSNT_INPUT_H
#define MSNT_INPUT_H

#include <stdint.h>

enum {
    IN_LEFT = 1 << 0,
    IN_RIGHT = 1 << 1,
    IN_JUMP = 1 << 2,
    IN_DOWN = 1 << 3,
    IN_ATTACK = 1 << 4
};

typedef uint8_t input_t; /* bitmask of IN_* held this step */

/* The places in the game: two play in a pair, three with PAIR_ALL (figure.h). game_state.player_count
   says how many are in the level; a place beyond it is not in the level at all. */
#define NUM_PLAYERS 3
enum { PLAYER_LASSE = 0, PLAYER_MAJKEN = 1 };

#endif

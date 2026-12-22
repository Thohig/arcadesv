/*
 * A computer player: reads the game state and presses keys, exactly like a person at the
 * keyboard. It is used by the playtest program (tools/prov/playtest.c) and later as a companion
 * for one player.
 *
 * It only produces input, so it changes nothing in the rules, and in a network game only its
 * key presses travel, like a person's. It is deterministic: the same state, persona and
 * seed give the same keys, so a playtest run can be replayed exactly.
 */
#ifndef MSNT_BOT_H
#define MSNT_BOT_H

#include "game.h"

typedef struct {
    const char *name;
    int32_t reaction; /* steps between seeing something and pressing a key (1..BOT_MAX_DELAY) */
    int32_t miss_pct; /* chance in percent to overlook a danger when it first appears */
    int32_t greed; /* 0: ignore pickups, 1: take berries when hurt, 2: take every flower and berry */
    int32_t attack; /* 1: attacks creatures in front, 0: only jumps over them */
    int32_t dawdle_pct; /* chance in percent per second to stop and look around for a moment */
    int32_t lead; /* waits when this far ahead of the other player; 0: PARTNER_LEAD in bot.c.
                     Below 0 it follows: it stops this far behind the other player, walks on
                     again when it falls FOLLOW_SLACK further back, and leaves the creatures
                     in front of the other player to them */
    int32_t attack_range; /* attacks creatures this close; 0: ATTACK_RANGE in bot.c */
    /* Human-like (0: the others). Such a player only sees the picture, its reaction time varies
       from press to press (reaction..reaction_hi steps), it stops and jumps a little off
       (aim_err px), it knows the puzzles only from Tomtens tips, which take it read_s seconds
       to read, or after `tries` jumps at a cliff that do not get it up, it keeps no fixed
       distance to the other one, and late in the night it gets slower and more careless. */
    int32_t human;
    int32_t reaction_hi;
    int32_t aim_err;
    int32_t read_s;
    int32_t tries;
    /* 1: it holds back (the help "går bara bakom"): leaves the puzzles and the creatures to the
       other one until that one has come no further for SHY_WAIT, then helps until it moves on */
    int32_t shy;
} bot_persona;

extern const bot_persona BOT_EXPERIENCED; /* "van" */
extern const bot_persona BOT_BEGINNER; /* "nybörjare" */
extern const bot_persona BOT_GREEDY; /* "girig" */
extern const bot_persona BOT_COMPANION; /* "medspelare": follows one person and leaves them the work */
extern const bot_persona BOT_CHILD; /* "barn": slow, often surprised, never attacks, only jumps */
extern const bot_persona BOT_HUMAN_CALM; /* "lugn människa": human-like, careful, reads the tips */
extern const bot_persona BOT_SMALL_CHILD; /* "litet barn": human-like, slow and uneven, stops to look, misjudges
                                             jumps, never attacks, slow to understand a puzzle (playtest only) */
extern const bot_persona BOT_HUMAN_EAGER; /* "ivrig människa": human-like, rushes, skims the tips */
extern const bot_persona BOT_SHY; /* "bakom": a companion that holds back (bot_persona.shy) */

/* How much the computer helps a person it plays with (the book's question, docs/SPELA.md):
   the persona of every figure the computer plays then, from the start or taken over. */
enum { BOT_AID_BEHIND = 0, BOT_AID_HELP = 1, BOT_AID_LEAD = 2, BOT_AID_COUNT };
const bot_persona *bot_aid_persona(int aid);

#define BOT_MAX_DELAY 32

typedef struct {
    const bot_persona *persona;
    int32_t idx; /* which player it controls */
    rng_t rng;
    input_t queue[BOT_MAX_DELAY]; /* decisions waiting out the reaction time */
    int32_t head;
    int32_t ignore_x; /* a creature at this x was overlooked */
    int32_t last_danger; /* creature index seen last step, or -1 */
    int32_t stuck; /* steps without moving forward */
    fx best_x;
    int32_t climb; /* a cliff (gate + 1) it is jumping up, the tower's mark for her jump there, or 0 */
    int32_t hands_wait; /* steps before it presses ↓ for a stone again */
    /* human-like players */
    int32_t delay; /* its reaction time now, in steps */
    int32_t knows; /* KNOW_ bits: the puzzles it has understood */
    int32_t reading, read_tip; /* steps it has been reading the tip read_tip */
    int32_t tried; /* jumps at a cliff that did not get it up */
    int32_t trying; /* in the air from such a jump */
    uint32_t seen_stones; /* the stones it has seen: it remembers where they lie */
    int32_t aim; /* px it is off where it means to stop or jump */
    int32_t lead_now, lead_t; /* how far ahead it waits for the other one, and for how long more */
    int32_t dawdle; /* steps left standing still */
    int32_t waiting; /* a follower that has caught up and stands still */
    int32_t jump_hold; /* steps left holding jump */
    int32_t pit_hold; /* steps left holding the long jump over a pit (hinder_guard) */
    int32_t pit_dir; /* and which way it jumped */
    int32_t target, target_t; /* the pickup it is going for, and for how long */
    fx aim_x; /* where a hop over water should come down, or 0 */
    int32_t hop; /* 1 while a hop over water it decided on waits for its reaction time */
    int32_t attack_hold; /* the mine cart: let go of attack between throws */
    int32_t split_step; /* Berget's split ways: the x it jumped for, up the steps to the shelf (0: none) */
    int32_t retreat; /* Majken stopped at a gärdesgård: backing off for a new run */
    int32_t cart_seen, cart_skip; /* the mine cart: the last danger it saw, and one it overlooked */
    uint32_t skip[(MAX_PICKUPS + 31) / 32]; /* pickups it gave up on */
    /* the companion shows the way: it points at this plate or gate (world px) while it waits
       for the other one; 0: it points at nothing. Only for the picture. */
    int32_t point_x;
    fx other_best; /* the companion: how far the other one has come, */
    int32_t other_stuck; /* and for how many steps it has come no further */
    /* the trio: the one it stays with (a person the computer plays with), or -1: the nearest
       other, as with two. Two companions with one person both follow the person, not each other. */
    int32_t follow;
    int32_t ring_seen; /* the trio's ring dance: the whistles it has seen in this stop (bits) */
    fx shy_best; /* a shy one (bot_persona.shy): how far the other one has come, */
    int32_t shy_wait; /* and for how many steps not (moved on or not, standing still too) */
    /* the level it plays: when the tick goes back or the level changes, a new level (or the same
       one again) has started, and bot_input forgets what it knew of the last one */
    int32_t seen_tick, seen_level;
} bot_t;

void bot_init(bot_t *b, const bot_persona *persona, int idx, uint32_t seed);
input_t bot_input(bot_t *b, const game_state *s);
/* the one it stays with (bot_t.follow); -1: the nearest other */
void bot_follow(bot_t *b, int idx);

#endif

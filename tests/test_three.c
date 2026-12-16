/* Three places (docs/planer/PLAN_TRE.md, fas 1): who "the other" is, the trio PAIR_ALL, and an
   empty third place that is not in the level at all. */
#include <string.h>
#include "test.h"
#include "bot.h"
#include "campaign.h"

static level_t L;
static game_state S, T;

static void setup(int32_t pair)
{
    carry_t c;
    flat_level(&L);
    memset(&c, 0, sizeof c);
    c.pair = pair;
    game_init_carry(&S, &L, 1, &c);
    S.moss.b.x = FX(3900); /* out of the way */
}

static void test_pair_has_two(void)
{
    int k;
    setup(PAIR_LASSE_MAJKEN);
    CHECK(S.player_count == 2);
    setup(PAIR_LASSE_STINA);
    CHECK(S.player_count == 2);
    setup(PAIR_MAJKEN_STINA);
    CHECK(S.player_count == 2);
    game_init(&S, &L, 1);
    CHECK(S.player_count == 2);
    for (k = 0; k < PAIR_COUNT; k++) CHECK(pair_players(k) == 2);
    CHECK(pair_players(PAIR_ALL) == 3);
    CHECK(PAIR_ALL == 3);
}

static void test_helpers_with_two(void)
{
    setup(PAIR_LASSE_MAJKEN);
    CHECK(player_other(&S, 0) == 1);
    CHECK(player_other(&S, 1) == 0);
    CHECK(player_nearest(&S, 0) == 1);
    CHECK(player_nearest(&S, 1) == 0);
    S.players[0].b.x = FX(500);
    S.players[1].b.x = FX(300);
    CHECK(player_front(&S) == 0);
    CHECK(player_back(&S) == 1);
    S.players[1].b.x = FX(700);
    CHECK(player_front(&S) == 1);
    CHECK(player_back(&S) == 0);
    /* side by side: the first, as before (Lasse leads, Lasse is last) */
    S.players[1].b.x = FX(500);
    CHECK(player_front(&S) == 0);
    CHECK(player_back(&S) == 0);
    CHECK(!players_all_resting(&S));
    S.players[0].resting = 10;
    CHECK(!players_all_resting(&S));
    S.players[1].resting = 10;
    CHECK(players_all_resting(&S));
}

static void test_helpers_with_three(void)
{
    setup(PAIR_ALL);
    CHECK(S.player_count == 3);
    S.players[0].b.x = FX(1000);
    S.players[1].b.x = FX(400);
    S.players[2].b.x = FX(900);
    CHECK(player_nearest(&S, 0) == 2);
    CHECK(player_nearest(&S, 1) == 2);
    CHECK(player_nearest(&S, 2) == 0);
    CHECK(player_other(&S, 0) == 2); /* with three, the nearest of the others */
    CHECK(player_other(&S, 1) == 2);
    CHECK(player_front(&S) == 0);
    CHECK(player_back(&S) == 1);
    S.players[2].b.x = FX(1200);
    CHECK(player_front(&S) == 2);
    /* as near on both sides: the first in order */
    S.players[0].b.x = FX(500);
    S.players[1].b.x = FX(700);
    S.players[2].b.x = FX(600);
    CHECK(player_nearest(&S, 2) == 0);
    S.players[0].resting = S.players[1].resting = 10;
    CHECK(!players_all_resting(&S));
    S.players[2].resting = 10;
    CHECK(players_all_resting(&S));
}

static void test_trio_figures(void)
{
    CHECK(pair_figure(PAIR_ALL, 0) == CHAR_LASSE);
    CHECK(pair_figure(PAIR_ALL, 1) == CHAR_MAJKEN);
    CHECK(pair_figure(PAIR_ALL, 2) == CHAR_STINA);
    /* the pairs as before */
    CHECK(pair_figure(PAIR_LASSE_MAJKEN, 0) == CHAR_LASSE && pair_figure(PAIR_LASSE_MAJKEN, 1) == CHAR_MAJKEN);
    CHECK(pair_figure(PAIR_LASSE_STINA, 0) == CHAR_LASSE && pair_figure(PAIR_LASSE_STINA, 1) == CHAR_STINA);
    CHECK(pair_figure(PAIR_MAJKEN_STINA, 0) == CHAR_MAJKEN && pair_figure(PAIR_MAJKEN_STINA, 1) == CHAR_STINA);
    setup(PAIR_ALL);
    CHECK(S.players[0].b.type == CHAR_LASSE);
    CHECK(S.players[1].b.type == CHAR_MAJKEN);
    CHECK(S.players[2].b.type == CHAR_STINA);
    CHECK(S.players[2].horses == MAX_HORSES);
    CHECK(S.players[2].b.x == FX(L.spawn_x[1] - TRIO_SPAWN_BEHIND));
}

static void test_trio_abilities(void)
{
    setup(PAIR_ALL);
    /* everyone has a role of their own: nobody stands in for another */
    CHECK(player_can(&S, 0, CAN_CARRY) && player_can(&S, 0, CAN_LIFT) && player_can(&S, 0, KIT_KEY));
    CHECK(!player_can(&S, 0, CAN_RIDE));
    CHECK(player_can(&S, 1, CAN_RIDE) && player_can(&S, 1, CAN_PUSH) && player_can(&S, 1, KIT_SLING));
    CHECK(!player_can(&S, 1, CAN_CARRY) && !player_can(&S, 1, CAN_FLOAT));
    CHECK(player_can(&S, 2, CAN_RIDE) && player_can(&S, 2, CAN_FLOAT) && player_can(&S, 2, KIT_WHISTLE));
    CHECK(!player_can(&S, 2, CAN_CARRY) && !player_can(&S, 2, CAN_PUSH)); /* Majken pushes */
    CHECK(big_one(&S) == 0);
    CHECK(who_can(&S, CAN_FLOAT) == 2);
    CHECK(who_can(&S, CAN_PUSH) == 1);
    /* the pairs keep their stand-ins: Majken carries and lifts Stina */
    setup(PAIR_MAJKEN_STINA);
    CHECK(player_can(&S, 0, CAN_CARRY) && player_can(&S, 0, CAN_LIFT) && !player_can(&S, 0, CAN_RIDE));
    CHECK(player_can(&S, 1, CAN_RIDE) && player_can(&S, 1, CAN_PUSH));
    CHECK(big_one(&S) == 0);
    setup(PAIR_LASSE_STINA);
    CHECK(player_can(&S, 1, CAN_PUSH)); /* nobody pushes: the smaller does */
    CHECK(!player_can(&S, 2, CAN_FLOAT) && !player_can(&S, 2, CAN_RIDE)); /* the hammock's figure is not here */
}

/* A pair's third place: no body, never moved, never asked for, never counted. */
static void test_empty_place_is_not_there(void)
{
    static const uint8_t zero[sizeof(player_t)];
    int t, k;
    rng_t r;
    setup(PAIR_LASSE_STINA);
    CHECK(memcmp(&S.players[2], zero, sizeof zero) == 0);
    CHECK(S.rafts[2].lane == 0 && S.rafts[2].h == 0);
    CHECK(player_other(&S, 0) == 1 && player_nearest(&S, 1) == 0);
    CHECK(who_can(&S, CAN_CARRY) == 0);
    memcpy(&T, &S, sizeof T);
    rng_seed(&r, 99);
    for (t = 0; t < 30 * STEPS_PER_SECOND; t++) {
        input_t a[NUM_PLAYERS], b[NUM_PLAYERS];
        a[0] = b[0] = (input_t)(IN_RIGHT | (rng_chance(&r, 1, 8) ? IN_JUMP : 0));
        a[1] = b[1] = (input_t)(rng_chance(&r, 1, 2) ? IN_RIGHT : 0);
        a[2] = 0;
        b[2] = (input_t)(rng_next(&r) & 31u); /* keys at the empty place are never read */
        game_step(&S, a);
        game_step(&T, b);
    }
    CHECK(game_hash(&S) == game_hash(&T));
    CHECK(memcmp(&S.players[2], zero, sizeof zero) == 0);
    /* far ahead or not, the empty place leads nobody and is no one's other */
    setup(PAIR_LASSE_MAJKEN);
    S.players[0].b.x = FX(300);
    S.players[1].b.x = FX(400);
    S.players[2].b.x = FX(3500);
    CHECK(player_front(&S) == 1);
    CHECK(player_nearest(&S, 1) == 0);
    S.players[2].b.x = FX(10);
    CHECK(player_back(&S) == 0);
    /* both out of horses: game over, though the empty place never rested */
    for (k = 0; k < 2; k++) {
        S.players[k].horses = 1;
        S.players[k].hurt = 0;
    }
    player_hurt(&S, 0, S.players[0].b.x + FX(1));
    CHECK(S.players[0].resting > 0 && !S.lost);
    player_hurt(&S, 1, S.players[1].b.x + FX(1));
    CHECK(S.lost);
}

/* The trio: two out of horses is not yet game over, all three is. */
static void test_trio_game_over(void)
{
    int k;
    setup(PAIR_ALL);
    for (k = 0; k < 3; k++) {
        S.players[k].horses = 1;
        S.players[k].hurt = 0;
    }
    player_hurt(&S, 0, S.players[0].b.x + FX(1));
    player_hurt(&S, 2, S.players[2].b.x + FX(1));
    CHECK(S.players[0].resting > 0 && S.players[2].resting > 0);
    CHECK(!S.lost && !players_all_resting(&S));
    player_hurt(&S, 1, S.players[1].b.x + FX(1));
    CHECK(S.lost);
}

/* The trio plays a level: the third place is in it, and moves with its keys. */
static void test_trio_moves(void)
{
    fx x0;
    input_t in[NUM_PLAYERS] = { 0, 0, IN_RIGHT };
    int t;
    setup(PAIR_ALL);
    x0 = S.players[2].b.x;
    for (t = 0; t < STEPS_PER_SECOND; t++) game_step(&S, in);
    CHECK(S.players[2].b.x > x0 + FX(50));
    CHECK(S.players[0].b.x == FX(L.spawn_x[0]) && S.players[1].b.x == FX(L.spawn_x[1]));
}

/* The campaign reads only the pair's keys: a third key never turns a page. */
static void test_campaign_reads_two(void)
{
    static campaign_t c;
    input_t in[NUM_PLAYERS] = { 0, 0, 0 };
    int i;
    campaign_new(&c, 3);
    for (i = 0; i < 400; i++) {
        in[2] = (input_t)((i & 1) ? IN_JUMP : 0);
        campaign_step(&c, in);
    }
    CHECK(c.mode == CAMP_PAGE);
}

const test_case THREE_TESTS[] = {
    { "a pair is two in the level", test_pair_has_two },
    { "the other, the nearest, the front and the resting with two", test_helpers_with_two },
    { "the other, the nearest, the front and the resting with three", test_helpers_with_three },
    { "the trio: Lasse, Majken and Stina", test_trio_figures },
    { "the trio's abilities, and the pairs' stand-ins as before", test_trio_abilities },
    { "a pair's empty third place is not in the level", test_empty_place_is_not_there },
    { "the trio: game over when all three rest", test_trio_game_over },
    { "the trio: the third moves", test_trio_moves },
    { "the campaign reads only the pair's keys", test_campaign_reads_two },
    { 0, 0 }
};

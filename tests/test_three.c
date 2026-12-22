/* Three places (docs/planer/PLAN_TRE.md): who "the other" is, the trio PAIR_ALL, and an empty
   third place that is not in the level at all (fas 1); the platform levels with three (fas 2);
   the rides with three (fas 3); the meetings with three (fas 4). */
#include <string.h>
#include "test.h"
#include "bot.h"
#include "campaign.h"
#include "takeover.h"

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

/* ---------------------------------------------------------------- fas 2: the platform levels */

static void step3(input_t a, input_t b, input_t c, int n)
{
    input_t in[NUM_PLAYERS];
    in[0] = a;
    in[1] = b;
    in[2] = c;
    while (n-- > 0) game_step(&S, in);
}

static void stand(int k, int x)
{
    player_t *p = &S.players[k];
    p->b.x = FX(x);
    p->b.y = FX(L.ground_y);
    p->b.vx = p->b.vy = 0;
    p->b.ground = 1;
}

/* Lasse carries one of the two; the other cannot climb on too, nor onto the one riding. */
static void test_trio_shoulders(void)
{
    player_t *l = &S.players[0], *m = &S.players[1], *st = &S.players[2];
    int i;
    setup(PAIR_ALL);
    stand(0, 300);
    stand(1, 300);
    stand(2, 900);
    step3(0, IN_JUMP, 0, 1);
    for (i = 0; i < 2 * STEPS_PER_SECOND && !m->riding; i++) step3(0, 0, 0, 1);
    CHECK(m->riding);
    CHECK(player_rider(&S, 0) == 1 && player_carrier(&S, 1) == 0);
    /* Stina comes down on them: no tower */
    stand(2, 300);
    step3(0, 0, IN_JUMP, 1);
    for (i = 0; i < 2 * STEPS_PER_SECOND; i++) step3(0, 0, 0, 1);
    CHECK(m->riding && !st->riding);
    CHECK(player_rider(&S, 0) == 1 && player_rider(&S, 2) < 0);
    /* Majken gets down and goes off; then Stina climbs on */
    step3(0, IN_DOWN, 0, 1);
    for (i = 0; i < STEPS_PER_SECOND; i++) step3(0, 0, 0, 1);
    CHECK(!m->riding);
    stand(1, 900);
    stand(2, 300);
    step3(0, 0, IN_JUMP, 1);
    for (i = 0; i < 2 * STEPS_PER_SECOND && !st->riding; i++) step3(0, 0, 0, 1);
    CHECK(st->riding && player_rider(&S, 0) == 2 && player_carrier(&S, 2) == 0);
    /* he walks off with her, and throws her: only the one on his shoulders flies */
    for (i = 0; i < STEPS_PER_SECOND / 2; i++) step3(IN_RIGHT, 0, 0, 1);
    CHECK(st->riding && fx_abs(st->b.x - l->b.x) <= FX(SHOULDER_BACK));
    step3(0, 0, 0, 3);
    step3(IN_ATTACK, 0, 0, 1);
    CHECK(!st->riding && st->b.vy < 0 && !st->b.ground);
    CHECK(m->b.ground && m->b.x == FX(900));
}

/* A bubble floats to the nearest one ahead who is there, not to "the other". */
static void test_trio_bubble(void)
{
    player_t *st = &S.players[2];
    int i;
    setup(PAIR_ALL);
    stand(0, 1400);
    stand(1, 1000);
    stand(2, 100);
    CHECK(player_ahead(&S, 2) == 1); /* both ahead: Majken is nearer */
    S.players[1].resting = 50;
    CHECK(player_ahead(&S, 2) == 0); /* she is out of breath: to Lasse */
    S.players[1].resting = 0;
    S.players[1].bubble = 1;
    CHECK(player_ahead(&S, 2) == 0);
    S.players[1].bubble = 0;
    /* ahead before behind: from between them, to the one ahead though the other is nearer */
    stand(2, 1100);
    CHECK(player_ahead(&S, 2) == 0);
    /* and nobody there: no bubble */
    S.players[0].resting = S.players[1].resting = 50;
    CHECK(player_ahead(&S, 2) < 0);
    S.players[0].resting = S.players[1].resting = 0;
    /* left behind outside the picture, Stina floats up to Majken */
    stand(2, 100);
    S.camera_x = FX(1000);
    for (i = 0; i < BUBBLE_DELAY + 10 * STEPS_PER_SECOND && !st->bubble; i++) step3(0, 0, 0, 1);
    CHECK(st->bubble);
    for (i = 0; i < 20 * STEPS_PER_SECOND && st->bubble; i++) step3(0, 0, 0, 1);
    CHECK(!st->bubble);
    CHECK(fx_abs(st->b.x - S.players[1].b.x) < FX(80));
    /* in a bubble, with Majken just behind her: up to Lasse ahead, not back to the nearest */
    setup(PAIR_ALL);
    stand(0, 1400);
    stand(1, 60);
    stand(2, 100);
    st->bubble = 1;
    step3(0, 0, 0, 10);
    CHECK(st->bubble && st->b.x > FX(100));
}

/* The picture follows all three, and the two in front while the third is in a bubble. */
static void test_trio_camera(void)
{
    setup(PAIR_ALL);
    stand(0, 1400);
    stand(1, 1000);
    stand(2, 600);
    CHECK(players_mid_x(&S) == FX(1000)); /* the middle of the first and the last */
    S.players[2].bubble = 1;
    CHECK(players_mid_x(&S) == FX(1200));
    S.players[2].bubble = 0;
    S.players[0].resting = 10;
    CHECK(players_mid_x(&S) == FX(800));
    /* with two, the middle of the two as always, whatever they do */
    setup(PAIR_LASSE_MAJKEN);
    stand(0, 1400);
    stand(1, 1001);
    S.players[1].bubble = 1;
    CHECK(players_mid_x(&S) == (FX(1400) + FX(1001)) / 2);
}

/* Out of breath, one comes along with the nearest who is not: the others help one up. */
static void test_trio_resting(void)
{
    player_t *st = &S.players[2];
    setup(PAIR_ALL);
    stand(0, 1500);
    stand(1, 500);
    stand(2, 450);
    S.players[1].resting = 100;
    st->resting = 100;
    step3(0, 0, 0, 1);
    CHECK(!S.lost);
    CHECK(fx_abs(st->b.x - S.players[0].b.x) <= FX(RESPAWN_OFFSET));
    CHECK(fx_abs(S.players[1].b.x - S.players[0].b.x) <= FX(RESPAWN_OFFSET));
    CHECK(player_helper(&S, 2) == 0);
}

/* A strawberry to the one who picked it, else to the one of the others with fewest horses. */
static void test_trio_berries(void)
{
    setup(PAIR_ALL);
    S.moss.b.x = FX(3900);
    stand(0, 300);
    stand(1, 1000);
    stand(2, 1600);
    S.players[1].horses = MAX_HORSES - 1;
    S.players[2].horses = MAX_HORSES - 2;
    add_pickup(&S, PICKUP_BERRY, 0, 300, L.ground_y);
    step3(0, 0, 0, 1);
    CHECK(S.players[0].horses == MAX_HORSES);
    CHECK(S.players[1].horses == MAX_HORSES - 1);
    CHECK(S.players[2].horses == MAX_HORSES - 1);
    /* the picker first, when short */
    S.players[0].horses = MAX_HORSES - 2;
    add_pickup(&S, PICKUP_BERRY, 0, 300, L.ground_y);
    step3(0, 0, 0, 1);
    CHECK(S.players[0].horses == MAX_HORSES - 1 && S.players[2].horses == MAX_HORSES - 1);
}

/* Two on the low half of the seesaw: Lasse's hard landing throws them both. */
static void test_trio_seesaw(void)
{
    player_t *m = &S.players[1], *st = &S.players[2], *l = &S.players[0];
    fx top_m, top_s;
    int i;
    flat_level(&L);
    L.seesaw_count = 1;
    L.seesaws[0].x = 500;
    L.seesaws[0].y = 340;
    L.seesaws[0].w = 160;
    {
        carry_t c;
        memset(&c, 0, sizeof c);
        c.pair = PAIR_ALL;
        game_init_carry(&S, &L, 7, &c);
    }
    S.moss.b.x = FX(3500);
    m->b.x = FX(520);
    st->b.x = FX(550);
    m->b.y = st->b.y = FX(340 + SEESAW_DROP);
    m->b.ground = st->b.ground = 1;
    l->b.x = FX(630);
    l->b.y = FX(200);
    l->b.ground = 0;
    l->b.vy = 0;
    top_m = m->b.y;
    top_s = st->b.y;
    for (i = 0; i < 120; i++) {
        step3(0, 0, 0, 1);
        if (m->b.y < top_m) top_m = m->b.y;
        if (st->b.y < top_s) top_s = st->b.y;
    }
    CHECK(px(FX(340 + SEESAW_DROP) - top_m) > 150);
    CHECK(px(FX(340 + SEESAW_DROP) - top_s) > 150);
}

/* Myren's lantern: one of the three carries it; the two others have their hands free. */
static void test_trio_lantern(void)
{
    int i, n = 0, shots = 0;
    flat_level(&L);
    L.dark = 1;
    L.lantern_x = 300;
    L.lantern_y = 380;
    {
        carry_t c;
        memset(&c, 0, sizeof c);
        c.pair = PAIR_ALL;
        game_init_carry(&S, &L, 7, &c);
    }
    S.moss.b.x = FX(3500);
    stand(0, 300);
    stand(1, 300);
    stand(2, 300);
    step3(0, 0, 0, 2);
    CHECK(S.lantern_holder >= 0 && S.lantern_holder < 3);
    for (i = 0; i < 3; i++) n += lantern_held(&S, i);
    CHECK(n == 1);
    /* Majken and Stina shoot, if neither of them holds it */
    for (i = 0; i < 2 * STEPS_PER_SECOND; i++) {
        int k;
        step3(0, (input_t)(i % 20 == 0 ? IN_ATTACK : 0), (input_t)(i % 20 == 10 ? IN_ATTACK : 0), 1);
        for (k = 0; k < S.event_count; k++)
            if (S.events[k].type == EV_SOUND && (S.events[k].id == SFX_SHOOT || S.events[k].id == SFX_WHISTLE)) shots++;
    }
    CHECK(S.lantern_holder != 1 || shots > 0);
    CHECK(shots > 0);
}

/* A pit: up out of it in a bubble to the nearest one ahead. */
static void test_trio_pit(void)
{
    player_t *st = &S.players[2];
    int i, fell = 0;
    flat_level(&L);
    L.pit_count = 1;
    L.pit_x0[0] = 600;
    L.pit_x1[0] = 690;
    {
        carry_t c;
        memset(&c, 0, sizeof c);
        c.pair = PAIR_ALL;
        game_init_carry(&S, &L, 7, &c);
    }
    S.moss.b.x = FX(3500);
    stand(0, 1000);
    stand(1, 300);
    stand(2, 500);
    for (i = 0; i < 80; i++) {
        step3(0, 0, IN_RIGHT, 1);
        if (st->bubble) fell = 1;
    }
    CHECK(fell && st->horses == MAX_HORSES - 1);
    step3(0, 0, 0, 300);
    CHECK(!st->bubble && fx_abs(st->b.x - S.players[0].b.x) < FX(80)); /* to Lasse, ahead */
}

/* ---- fas 3: the rides ---- */

static void trio_level(int id)
{
    carry_t c;
    int l, i;
    for (l = 0; l < LEVEL_COUNT; l++)
        if (LEVELS[l].id == id) break;
    CHECK(l < LEVEL_COUNT);
    CHECK(level_load(&L, LEVELS[l].data, *LEVELS[l].size) == 0);
    memset(&c, 0, sizeof c);
    c.pair = PAIR_ALL;
    game_init_carry(&S, &L, 1, &c);
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0;
}

/* a ride with only these things on it */
static void trio_ride(int id, const obstacle_t *things, int n)
{
    int i;
    trio_level(id);
    S.obstacle_count = n;
    for (i = 0; i < n; i++) S.obstacles[i] = things[i];
}

static void ride3_to(int32_t z, input_t a, input_t b, input_t c)
{
    int i;
    for (i = 0; i < 4000 && S.ride_z <= FX(z); i++) step3(a, b, c, 1);
}

static int horses_lost(int k) { return MAX_HORSES - S.players[k].horses; }

static void test_trio_seats(void)
{
    setup(PAIR_ALL);
    CHECK(ride_seat(&S, 0) == 0 && ride_seat(&S, 1) == 1 && ride_seat(&S, 2) == 2);
    CHECK(ride_seat(&S, 3) == -1);
    /* a pair: the bigger and the smaller, as the rides always had, and no third */
    setup(PAIR_LASSE_MAJKEN);
    CHECK(ride_seat(&S, 0) == 0 && ride_seat(&S, 1) == 1 && ride_seat(&S, 2) == -1);
    setup(PAIR_LASSE_STINA);
    CHECK(ride_seat(&S, 0) == 0 && ride_seat(&S, 1) == 1 && ride_seat(&S, 2) == -1);
    setup(PAIR_MAJKEN_STINA);
    CHECK(ride_seat(&S, 0) == 0 && ride_seat(&S, 1) == 1 && ride_seat(&S, 2) == -1);
}

/* 3-2: three rafts, the third in the middle lane, each its own. */
static void test_trio_stream(void)
{
    const obstacle_t rock[] = { { 600, 1, RIDE_ROCK, 0 } };
    trio_ride(0x32, rock, 1);
    CHECK(S.rafts[0].lane == 0 && S.rafts[1].lane == 2 && S.rafts[2].lane == 1);
    ride3_to(700, 0, 0, 0);
    CHECK(S.rafts[0].crashes == 0 && S.rafts[1].crashes == 0 && S.rafts[2].crashes == 1);
    CHECK(horses_lost(2) == 1 && horses_lost(0) == 0 && horses_lost(1) == 0);
    /* hopped in time, she goes over it */
    trio_ride(0x32, rock, 1);
    ride3_to(560, 0, 0, 0);
    step3(0, 0, IN_JUMP, 1);
    ride3_to(700, 0, 0, 0);
    CHECK(S.rafts[2].crashes == 0);
}

/* 3-3: Lasse and Majken row, the third in the stern has no oar: she ducks, shoots and bails. */
static void test_trio_boat(void)
{
    const obstacle_t branch[] = { { 1500, 1, RIDE_BRANCH, 0 } };
    const obstacle_t drop[] = { { 1500, 1, RIDE_DROP, 0 } };
    int i, plain, bailed;
    fx v;
    trio_ride(0x34, branch, 1);
    CHECK(S.ride_boat && S.rafts[2].lx == S.rafts[0].lx);
    step3(0, 0, 0, 2);
    v = S.boat_v;
    step3(0, 0, IN_JUMP, 1);
    CHECK(S.boat_v <= v && S.rafts[2].oar == 0); /* no oar: her jump rows nothing */
    step3(0, 0, 0, 1);
    step3(IN_JUMP, 0, 0, 1);
    CHECK(S.boat_v > v && S.rafts[0].oar > 0);

    /* a low branch: all three duck, or the one who did not is hit */
    ride3_to(1400, 0, 0, 0);
    ride3_to(1600, IN_DOWN, IN_DOWN, 0);
    CHECK(S.rafts[2].crashes == 1 && horses_lost(2) == 1 && horses_lost(0) == 0 && horses_lost(1) == 0);
    trio_ride(0x34, branch, 1);
    ride3_to(1400, 0, 0, 0);
    ride3_to(1600, IN_DOWN, IN_DOWN, IN_DOWN);
    CHECK(S.rafts[0].crashes == 0);

    /* something from above, not shot: the one in the stern's */
    trio_ride(0x34, drop, 1);
    ride3_to(1600, 0, 0, 0);
    CHECK(S.rafts[0].crashes == 1 && horses_lost(2) == 1 && horses_lost(1) == 0);
    /* shot in time by her */
    trio_ride(0x34, drop, 1);
    ride3_to(1400, 0, 0, 0);
    step3(0, 0, IN_ATTACK, 1);
    ride3_to(1600, 0, 0, 0);
    CHECK(S.rafts[0].crashes == 0 && S.obstacles[0].gone);

    /* bailing: the boat goes again sooner after a crash */
    for (bailed = 0; bailed < 2; bailed++) {
        trio_ride(0x34, drop, 1);
        for (i = 0; i < 4000 && !S.rafts[0].crashes; i++) step3(0, 0, 0, 1);
        CHECK(S.rafts[0].crash > 0);
        for (i = 0; i < 2000 && S.rafts[0].crash > 0; i++) step3(0, 0, bailed && i % 2 == 0 ? IN_JUMP : 0, 1);
        if (!bailed) plain = i;
        else CHECK(i < plain / 2);
    }
}

/* 5-4: Lasse at the lever sets the switches, the two others duck the beams; all hop the gaps. */
static void test_trio_cart(void)
{
    const obstacle_t sw[] = { { 300, 1, RIDE_SWITCH, 0 } };
    const obstacle_t beam[] = { { 300, 0, RIDE_BEAM, 0 } };
    const obstacle_t gap[] = { { 300, 1, RIDE_GAP, 0 } };
    trio_ride(0x53, sw, 1);
    CHECK(S.rafts[0].lane == 1 && S.rafts[1].lane == 1 && S.rafts[2].lane == 1);
    step3(0, IN_RIGHT, 0, 1); /* Majken's right does nothing now */
    step3(0, 0, 0, 1);
    CHECK(S.cart_choice == 0);
    step3(IN_LEFT, 0, 0, 1);
    step3(0, 0, 0, 1);
    CHECK(S.cart_choice == -1);
    ride3_to(300, 0, 0, 0);
    CHECK(S.rafts[0].lane == 0 && S.rafts[1].lane == 0 && S.rafts[2].lane == 0);

    /* a beam: Lasse need not duck at the lever, the two others must */
    trio_ride(0x53, beam, 1);
    ride3_to(300, 0, IN_DOWN, IN_DOWN);
    CHECK(S.rafts[0].crashes == 0);
    trio_ride(0x53, beam, 1);
    ride3_to(300, IN_DOWN, IN_DOWN, 0);
    CHECK(S.rafts[0].crashes == 1 && S.rafts[2].crashes == 1 && horses_lost(2) == 1 && horses_lost(0) == 0);

    /* a vittra not scared off: the two others' task */
    {
        const obstacle_t vittra[] = { { 300, 1, RIDE_VITTRA, 0 } };
        trio_ride(0x53, vittra, 1);
        ride3_to(300, 0, 0, 0);
        CHECK(S.rafts[0].crashes == 1 && horses_lost(1) == 1 && horses_lost(0) == 0);
    }

    /* a gap: all three hop, or the one who did not is to blame */
    trio_ride(0x53, gap, 1);
    ride3_to(260, 0, 0, 0);
    step3(IN_JUMP, IN_JUMP, 0, 1);
    ride3_to(320, 0, 0, 0);
    CHECK(S.rafts[0].crashes == 1 && horses_lost(2) == 1 && horses_lost(0) == 0 && horses_lost(1) == 0);
}

/* 1-2: Lasse pushes the barrow with the two others in it: both duck a line. */
static void test_trio_barrow(void)
{
    const obstacle_t line[] = { { 300, 1, RIDE_LINE, 0 } };
    trio_ride(0x13, line, 1);
    CHECK(S.ride_barrow);
    ride3_to(300, 0, IN_DOWN, 0);
    CHECK(S.rafts[0].crashes == 1 && horses_lost(2) == 1 && horses_lost(1) == 0 && horses_lost(0) == 0);
    trio_ride(0x13, line, 1);
    ride3_to(300, 0, IN_DOWN, IN_DOWN);
    CHECK(S.rafts[0].crashes == 0);
    /* and Lasse's hop lifts all three */
    trio_ride(0x13, line, 0);
    step3(IN_JUMP, 0, 0, 1);
    CHECK(S.rafts[1].vh > 0 && S.rafts[2].vh > 0);
}

/* 4-2: up on the horse over the bog, all three: Majken first, then Stina, Lasse behind them. */
static void trio_mount(void)
{
    static const int AT[3] = { -75, 0, -34 }; /* Lasse too far back for the second seat */
    horse_t *h = &S.horse;
    fx back;
    int i, k;
    trio_level(0x43);
    CHECK(h->home && S.scroll);
    back = h->y - FX(HORSE_BACK);
    for (i = 0; i < 20; i++) {
        for (k = 0; k < 3; k++) {
            player_t *p = &S.players[k];
            if (p->horse) continue;
            p->b.x = h->x + FX(AT[k]);
            p->b.y = back + FX(2);
            p->b.vy = FX(1);
            p->b.vx = 0;
            p->b.ground = 0;
        }
        step3(0, 0, 0, 1);
    }
}

/* 4-2: three on the horse's back, the third behind the two. */
static void test_trio_horse(void)
{
    horse_t *h = &S.horse;
    int i;
    trio_mount();
    CHECK(S.players[0].horse && S.players[1].horse && S.players[2].horse);
    CHECK(h->rider == 1 && h->rider2 == 2);
    CHECK(h->phase != HORSE_GRAZE); /* all on: it is off */
    step3(0, 0, 0, HORSE_REAR_TICKS + 10);
    CHECK(S.players[0].b.x == h->x - FX(HORSE_SEAT3_BACK));
    CHECK(S.players[2].b.x == h->x - FX(HORSE_SEAT2_BACK));
    /* into the first pool with it, all three */
    for (i = 0; i < 20 * STEPS_PER_SECOND && h->phase != HORSE_DIVE; i++) step3(0, 0, 0, 1);
    CHECK(h->phase == HORSE_DIVE && h->rider < 0 && h->rider2 < 0);
    CHECK(!S.players[0].horse && !S.players[1].horse && !S.players[2].horse);

    /* the one in front jumps off: the two behind slide forward */
    trio_mount();
    step3(0, IN_JUMP, 0, 1);
    CHECK(!S.players[1].horse && h->rider == 2 && h->rider2 == 0);
    /* the one in the middle jumps off: the third slides forward */
    trio_mount();
    step3(0, 0, IN_JUMP, 1);
    CHECK(!S.players[2].horse && h->rider == 1 && h->rider2 == 0);
    /* the last jumps off: the two stay where they sit */
    trio_mount();
    step3(IN_JUMP, 0, 0, 1);
    CHECK(!S.players[0].horse && h->rider == 1 && h->rider2 == 2);
}

/* 2-2: a seed each at the start of the glide. */
static void test_trio_glide(void)
{
    int k;
    trio_level(0x23);
    CHECK(S.seed_count == L.seed_count + 1);
    CHECK(S.seeds[S.seed_count - 1].x == 2 * L.seeds[1].x - L.seeds[0].x);
    for (k = 0; k < 3; k++) {
        const seed_spot_t *d = &S.seeds[k == 2 ? S.seed_count - 1 : k];
        stand(k, d->x);
        S.players[k].b.y = FX(d->y);
    }
    step3(0, 0, 0, 1);
    CHECK(S.players[0].seed > 0 && S.players[1].seed > 0 && S.players[2].seed > 0);
    setup(PAIR_LASSE_MAJKEN); /* (a pair's glide is as it was: checked by test_forest) */
}

/* 6-2: three run, and the light shoves the last. */
static void test_trio_dawn(void)
{
    trio_level(0x62);
    step3(IN_RIGHT, IN_RIGHT, IN_RIGHT, 120);
    CHECK(S.chase.running);
    S.flowers = 7;
    step3(IN_RIGHT, IN_RIGHT, 0, 200);
    CHECK(S.players[2].b.x >= game_seen_left(&S) + FX(DAWN_EDGE) - FX(1));
    CHECK(S.players[2].shoved > 0 && S.players[0].shoved == 0 && S.players[1].shoved == 0);
    CHECK(S.flowers != 7 && (S.flowers & 4)); /* her shoves cost flowers, the first kinds first */
}

/* ---- fas 4: the meetings ---- */

static int count_proj(int type)
{
    int i, n = 0;
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (S.projectiles[i].active && S.projectiles[i].type == type) n++;
    return n;
}

static void level_pair(int id, int32_t pair)
{
    carry_t c;
    int l, i;
    for (l = 0; l < LEVEL_COUNT; l++)
        if (LEVELS[l].id == id) break;
    CHECK(l < LEVEL_COUNT);
    CHECK(level_load(&L, LEVELS[l].data, *LEVELS[l].size) == 0);
    memset(&c, 0, sizeof c);
    c.pair = pair;
    game_init_carry(&S, &L, 1, &c);
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0;
}

/* 1-3: he throws moss at two at a time. */
static void test_trio_meadow(void)
{
    int pair;
    for (pair = 0; pair < 2; pair++) {
        int k;
        level_pair(0x12, pair ? PAIR_ALL : PAIR_LASSE_MAJKEN);
        S.moss.b.x = FX(900);
        for (k = 0; k < S.player_count; k++) stand(k, 700 - 60 * k);
        S.chase.running = 1;
        S.chase.throw_t = 1;
        step3(0, 0, 0, 1);
        CHECK(count_proj(PROJ_MOSS) == (pair ? 2 : 1));
    }
}

/* the speed of the note just sent */
static fx note_speed(void)
{
    int i;
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (S.projectiles[i].active && S.projectiles[i].type == PROJ_NOTE) return fx_hypot(S.projectiles[i].vx, S.projectiles[i].vy);
    return 0;
}

/* 3-4: Näcken's notes come a step faster and quicker with three. */
static void test_trio_nack(void)
{
    static const int32_t EVERY[] = NACK_NOTE_TICKS;
    static const fx SPEED[] = NACK_NOTE_SPEED;
    level_pair(0x33, PAIR_LASSE_MAJKEN);
    S.nack.note_t = 1;
    step3(0, 0, 0, 1);
    CHECK(S.nack.note_t == EVERY[0]);
    CHECK(fx_abs(note_speed() - SPEED[0]) < FX(1) / 8);
    level_pair(0x33, PAIR_ALL);
    S.nack.note_t = 1;
    step3(0, 0, 0, 1);
    CHECK(S.nack.note_t == EVERY[1]);
    CHECK(fx_abs(note_speed() - SPEED[1]) < FX(1) / 8);
}

static int ring_strike(int i)
{
    fx x, y;
    ring_light(&S, i, &x, &y);
    return ring_hit(&S, x, y, 1);
}

/* 4-3: two lantern men carry whistles, and both are hit in the same stop. */
static void test_trio_ring(void)
{
    int i, w = 0, a = -1, b = -1, wrong = -1;
    level_pair(0x42, PAIR_LASSE_MAJKEN);
    for (i = 0; i < RING_LIGHTS; i++) w += ring_whistle(&S, i);
    CHECK(w == 1);
    level_pair(0x42, PAIR_ALL);
    for (i = 0; i < RING_LIGHTS; i++)
        if (ring_whistle(&S, i)) {
            if (a < 0) a = i;
            else b = i;
        } else if (wrong < 0) {
            wrong = i;
        }
    CHECK(a >= 0 && b >= 0 && wrong >= 0);
    S.ring.phase = RING_STOP;
    S.ring.t = 0;
    S.ring.row = FX_ONE;
    CHECK(ring_strike(a) && S.ring.hits == 0 && S.ring.phase == RING_STOP);
    CHECK(ring_strike(a) && S.ring.hits == 0); /* the same one again: nothing */
    CHECK(ring_strike(b) && S.ring.hits == 1 && S.ring.phase == RING_RIGHT);
    /* one whistle, then the stop ends: no hit, and a new stop starts from nothing */
    S.ring.phase = RING_STOP;
    S.ring.t = 0;
    S.ring.picked = -1;
    CHECK(ring_strike(b) && S.ring.hits == 1);
    S.ring.t = RING_STOP_TICKS;
    step3(0, 0, 0, 1);
    CHECK(S.ring.phase == RING_SHOW && S.ring.picked < 0 && S.ring.hits == 1);
    /* one whistle and a wrong one: wrong */
    S.ring.phase = RING_STOP;
    S.ring.t = 0;
    CHECK(ring_strike(a) && ring_strike(wrong) && S.ring.phase == RING_WRONG && S.ring.hits == 1);
}

/* 6-3: five piles, and he turns round once a dash. */
static void test_trio_kulle(void)
{
    int k, i;
    level_pair(0x63, PAIR_LASSE_MAJKEN);
    CHECK(kulle_piles(&S) == 3);
    level_pair(0x63, PAIR_ALL);
    CHECK(kulle_piles(&S) == 5);
    CHECK(kulle_flee_to(&S, 1, FX(100)) == 4 && kulle_flee_to(&S, 1, FX(600)) == 3); /* among all five */
    for (k = 0; k < 3; k++) stand(k, 300);
    kulle_flush(&S, 0);
    CHECK(S.kulle.phase == KULLE_RUN && kulle_pile_x(S.kulle.target) == 600); /* the furthest the other way */
    for (i = 0; i < KULLE_TURN_TICKS + 2 && S.moss.b.dir > 0; i++) step3(0, 0, 0, 1);
    CHECK(S.moss.b.dir < 0 && kulle_pile_x(S.kulle.target) == 70 && S.kulle.from == -3);
    /* a pair's: no turn */
    level_pair(0x63, PAIR_LASSE_MAJKEN);
    for (k = 0; k < 2; k++) stand(k, 300);
    kulle_flush(&S, 0);
    step3(0, 0, 0, KULLE_TURN_TICKS + 2);
    CHECK(S.moss.b.dir > 0 && kulle_pile_x(S.kulle.target) == 520);
}

/* 2-3: from the first hit Skogsrået sings for two at a time; the third takes a hand. */
static void test_trio_rade(void)
{
    rade_t *r = &S.rade;
    level_pair(0x22, PAIR_ALL);
    CHECK(r->meet);
    r->hits = 1;
    r->phase = RADE_SING;
    r->t = 0;
    r->x = FX(330);
    r->face = 1;
    r->listen_t = TICKS(60000);
    stand(0, 390);
    stand(1, 520);
    stand(2, 100);
    step3(0, 0, 0, 1);
    CHECK(r->victim == 0 && r->victim2 == 1);
    CHECK(rade_lure(&S, 0) < 0 && rade_lure(&S, 1) < 0 && rade_lure(&S, 2) == 0);
    /* two who are drawn cannot free each other */
    stand(1, FX_INT(S.players[0].b.x) + 10);
    step3(0, 0, 0, 1);
    CHECK(r->victim == 0 && r->victim2 == 1);
    stand(1, 520);
    /* the third takes the second by the hand */
    stand(2, FX_INT(S.players[1].b.x) + 10);
    step3(0, 0, 0, 1);
    CHECK(r->victim2 < 0 && r->free_t[1] > 0 && r->victim == 0);
    /* before the first hit: one at a time */
    level_pair(0x22, PAIR_ALL);
    r->phase = RADE_SING;
    r->x = FX(330);
    r->face = 1;
    r->listen_t = TICKS(60000);
    stand(0, 390);
    stand(1, 520);
    stand(2, 100);
    step3(0, 0, 0, 1);
    CHECK(r->victim == 0 && r->victim2 < 0);
}

/* 5-3: from the first ring two vittror come for the bell. */
static void test_trio_troll(void)
{
    int i;
    level_pair(0x52, PAIR_ALL);
    CHECK(S.troll.on && S.troll.vittra2 < 0);
    for (i = 0; i < 3; i++) stand(i, 250 + 20 * i);
    S.troll.hits = 1;
    S.troll.vittra_away = TROLL_VITTRA_FIRST;
    S.troll.vittra2_away = TROLL_VITTRA2_FIRST;
    for (i = 0; i < TROLL_VITTRA2_FIRST + 2; i++) {
        S.troll.phase = TROLL_WALK; /* (kept still: only the vittror) */
        S.troll.t = 0;
        S.players[0].hurt = S.players[1].hurt = S.players[2].hurt = 10;
        step3(0, 0, 0, 1);
    }
    CHECK(creature_there(&S, S.troll.vittra) && creature_there(&S, S.troll.vittra2) && S.troll.vittra != S.troll.vittra2);
    level_pair(0x52, PAIR_LASSE_MAJKEN);
    S.troll.hits = 1;
    S.troll.vittra2_away = 1;
    step3(0, 0, 0, 5);
    CHECK(S.troll.vittra2 < 0);
}

/* One person as Stina (or Majken), the computer the other two: at deep water Lasse takes the person
   over first, and the one left floats after them in a bubble. Nobody loses a horse. */
static void test_trio_carry_person(void)
{
    int who, i, k;
    for (who = 1; who < 3; who++) {
        player_t *p = &S.players[who], *o = &S.players[3 - who], *l = &S.players[0];
        bot_t b[NUM_PLAYERS];
        carry_t c;
        int over = 0;
        flat_level(&L);
        L.water_count = 1;
        L.waters[0].x0 = 900;
        L.waters[0].x1 = 1200;
        memset(&c, 0, sizeof c);
        c.pair = PAIR_ALL;
        game_init_carry(&S, &L, 1, &c);
        S.moss.b.x = FX(3900);
        stand(0, 560);
        stand(3 - who, 600);
        stand(who, 640);
        for (k = 0; k < 3; k++) {
            bot_init(&b[k], &BOT_COMPANION, k, 1);
            bot_follow(&b[k], who);
        }
        for (i = 0; i < 40 * STEPS_PER_SECOND; i++) {
            input_t in[NUM_PLAYERS];
            for (k = 0; k < 3; k++) in[k] = bot_input(&b[k], &S);
            /* the person: to the edge, up on his shoulders when he stands there, down on the far
               bank, and on */
            in[who] = 0;
            if (p->riding) in[who] = p->b.x > FX(1240) && (i & 1) ? IN_DOWN : 0;
            else if (p->b.x < FX(822) || (p->b.x > FX(1200) && p->b.x < FX(1900))) in[who] = IN_RIGHT;
            else if (p->b.x < FX(900) && (!p->b.ground || (i > 5 * STEPS_PER_SECOND && !l->b.vx && fx_abs(l->b.x - p->b.x) < FX(20)))) in[who] = IN_JUMP;
            game_step(&S, in);
            if (!over && p->b.x > FX(1210)) {
                over = i;
                CHECK(o->b.x < FX(900)); /* the other waited for her turn */
            }
        }
        CHECK(over);
        for (k = 0; k < 3; k++) CHECK(S.players[k].b.x > FX(1200) && S.players[k].horses == MAX_HORSES);
    }
}

/* Three people, or two and the computer's Lasse, and only one of them still presses keys: the
   figures taken over stay with that one, who is carried over deep water first. */
static void test_trio_carry_takeover(void)
{
    int who, own, i, k;
    for (who = 1; who < 3; who++)
        for (own = 0; own < 2; own++) {
            static takeover_t t;
            player_t *p = &S.players[who], *o = &S.players[3 - who], *l = &S.players[0];
            int over = 0, people = own ? 6 : 7;
            bot_t lasse;
            carry_t c;
            flat_level(&L);
            L.water_count = 1;
            L.waters[0].x0 = 900;
            L.waters[0].x1 = 1200;
            memset(&c, 0, sizeof c);
            c.pair = PAIR_ALL;
            game_init_carry(&S, &L, 1, &c);
            S.moss.b.x = FX(3900);
            stand(0, 560);
            stand(3 - who, 600);
            stand(who, 640);
            takeover_reset(&t);
            t.idle[0] = t.idle[3 - who] = TAKEOVER_STEPS; /* away for long */
            bot_init(&lasse, &BOT_COMPANION, 0, 1);
            bot_follow(&lasse, 1); /* the first person, as in web_api.c */
            for (i = 0; i < 40 * STEPS_PER_SECOND; i++) {
                input_t in[NUM_PLAYERS] = { 0 };
                /* the person, as in test_trio_carry_person */
                if (p->riding) in[who] = p->b.x > FX(1240) && (i & 1) ? IN_DOWN : 0;
                else if (p->b.x < FX(822) || (p->b.x > FX(1200) && p->b.x < FX(1900))) in[who] = IN_RIGHT;
                else if (p->b.x < FX(900) && (!p->b.ground || (i > 5 * STEPS_PER_SECOND && !l->b.vx && fx_abs(l->b.x - p->b.x) < FX(20)))) in[who] = IN_JUMP;
                if (over && !in[who]) t.idle[who] = 0; /* (still there) */
                CHECK(takeover_step_people(&t, &S, 1, in, 7, people) == (people & ~(1 << who)));
                if (own) {
                    bot_follow(&lasse, takeover_lead(&t, people, lasse.follow));
                    CHECK(lasse.follow == who);
                    in[0] = bot_input(&lasse, &S);
                }
                game_step(&S, in);
                if (!over && p->b.x > FX(1210)) {
                    over = i;
                    CHECK(o->b.x < FX(900));
                }
            }
            CHECK(over);
            for (k = 0; k < 3; k++) CHECK(S.players[k].b.x > FX(1200) && S.players[k].horses == MAX_HORSES);
        }
}

/* Fallen back out of deep water in the picture, with Lasse over it (he cannot wade back alone):
   a bubble takes her over, with two and with three, on one picture and with one each. Not while
   he is still on her side. */
static void test_left_by_deep_water(void)
{
    int pair, split, i, k;
    for (pair = 0; pair < 2; pair++)
        for (split = 0; split < 2; split++) {
            carry_t c;
            flat_level(&L);
            L.water_count = 1;
            L.waters[0].x0 = 900;
            L.waters[0].x1 = 1200;
            memset(&c, 0, sizeof c);
            c.pair = pair ? PAIR_ALL : PAIR_LASSE_MAJKEN;
            game_init_carry(&S, &L, 1, &c);
            S.split = split;
            S.moss.b.x = FX(3900);
            stand(0, 840);
            for (k = 1; k < S.player_count; k++) stand(k, 860 - 80 * (k - 1));
            for (i = 0; i < 5 * STEPS_PER_SECOND; i++) { step3(0, 0, 0, 1); CHECK(!S.players[1].bubble && !S.players[2].bubble); }
            stand(0, 1240);
            for (i = 0; i < 6 * STEPS_PER_SECOND; i++) step3(0, 0, 0, 1);
            for (k = 0; k < S.player_count; k++) CHECK(S.players[k].b.x > FX(1200) && !S.players[k].bubble && S.players[k].horses == MAX_HORSES);
            /* the last one falls in by herself: knocked back on the bank, a horse poorer, and fetched */
            k = S.player_count - 1;
            stand(k, 880);
            for (i = 0; i < 2 * STEPS_PER_SECOND && S.players[k].horses == MAX_HORSES; i++) step3(0, k == 1 ? IN_RIGHT : 0, k == 2 ? IN_RIGHT : 0, 1);
            CHECK(S.players[k].horses == MAX_HORSES - 1 && S.players[k].b.x < FX(900));
            for (i = 0; i < 8 * STEPS_PER_SECOND; i++) step3(0, 0, 0, 1);
            CHECK(S.players[k].b.x > FX(1200) && !S.players[k].bubble);
        }
}

/* The other way round: everybody he can carry is over already (on the moving platform, thrown),
   and Lasse is left on the bank with nobody to wade with. A bubble takes him after them, with two
   and with three, on one picture and with one each. Not while one of them is still before the
   water, on the platform or out of breath, nor while he is on the platform himself. */
static void test_lasse_left_by_deep_water(void)
{
    static const int32_t pairs[3] = { PAIR_LASSE_MAJKEN, PAIR_LASSE_STINA, PAIR_ALL };
    int n, split, i, k, last;
    for (n = 0; n < 3; n++)
        for (split = 0; split < 2; split++) {
            carry_t c;
            flat_level(&L);
            L.water_count = 1;
            L.waters[0].x0 = 900;
            L.waters[0].x1 = 1200;
            L.platform_count = 1;
            L.platforms[0].x = 1000;
            L.platforms[0].y = L.ground_y - 50;
            L.platforms[0].w = 100;
            memset(&c, 0, sizeof c);
            c.pair = pairs[n];
            game_init_carry(&S, &L, 1, &c);
            S.split = split;
            S.moss.b.x = FX(3900);
            last = S.player_count - 1;
            /* the last one still on the platform, the others over */
            stand(0, 850);
            for (k = 1; k < last; k++) stand(k, 1240);
            stand(last, 1050);
            S.players[last].b.y = FX(L.platforms[0].y);
            for (i = 0; i < 5 * STEPS_PER_SECOND; i++) { step3(0, 0, 0, 1); CHECK(!S.players[0].bubble); }
            CHECK(S.players[last].b.ground && S.players[last].b.x == FX(1050));
            /* and still before the water */
            stand(last, 780);
            for (i = 0; i < STEPS_PER_SECOND; i++) { step3(0, 0, 0, 1); CHECK(!S.players[0].bubble); }
            /* over, but he is on the platform: on his way himself */
            for (k = 1; k <= last; k++) stand(k, 1240 + 40 * k);
            stand(0, 1050);
            S.players[0].b.y = FX(L.platforms[0].y);
            for (i = 0; i < 5 * STEPS_PER_SECOND; i++) { step3(0, 0, 0, 1); CHECK(!S.players[0].bubble); }
            /* on the bank, one of them out of breath: not before she is back */
            stand(0, 850);
            S.players[last].resting = 3 * STEPS_PER_SECOND;
            while (S.players[last].resting) { step3(0, 0, 0, 1); CHECK(!S.players[0].bubble); }
            /* all over: he comes after them, once, and stays there */
            for (k = 1; k <= last; k++) stand(k, 1240 + 40 * k);
            for (i = 0; i < 6 * STEPS_PER_SECOND; i++) step3(0, 0, 0, 1);
            for (i = 0; i < 6 * STEPS_PER_SECOND; i++) {
                step3(0, 0, 0, 1);
                for (k = 0; k <= last; k++) CHECK(!S.players[k].bubble && S.players[k].b.x > FX(1200));
            }
            CHECK(S.players[0].horses == MAX_HORSES);
        }
}

/* Tjärnen 3-1 over the network: she rides the moving platform over alone while the computer plays
   Lasse (his window is hidden, web_api.c), and then runs on. */
static void test_lasse_left_in_tjarnen(void)
{
    int pair, aid, i;
    for (pair = 0; pair < 2; pair++)
        for (aid = 0; aid < 3; aid++) {
            player_t *p = &S.players[1];
            carry_t c;
            bot_t b;
            int over = 0;
            load_tjarnen(&L);
            memset(&c, 0, sizeof c);
            c.pair = pair ? PAIR_LASSE_STINA : PAIR_LASSE_MAJKEN;
            game_init_carry(&S, &L, 1, &c);
            S.split = 1;
            CHECK(S.movers[0].kind == MOVER_X && over_water(&S, FX(4110)) >= 0);
            stand(0, 3850);
            stand(1, S.platforms[S.movers[0].plat].x + 60);
            p->b.y = FX(S.platforms[S.movers[0].plat].y);
            bot_init(&b, bot_aid_persona(aid), 0, 5);
            for (i = 0; i < 40 * STEPS_PER_SECOND && !(over && S.players[0].b.x > FX(4260) && !S.players[0].bubble); i++) {
                input_t in[NUM_PLAYERS] = { 0 };
                int px = S.platforms[S.movers[0].plat].x;
                in[0] = bot_input(&b, &S);
                if (over || !p->b.ground || px > 4110) in[1] = (input_t)(IN_RIGHT | ((over ? i % 40 < 14 : p->b.x > FX(px + 75)) ? IN_JUMP : 0));
                game_step(&S, in);
                if (p->b.x > FX(4300)) over = 1;
            }
            CHECK(over && S.players[0].b.x > FX(4260));
        }
}

/* The one the others stay with is played by a computer that follows nobody (a figure left alone,
   the tools): it does not wait for the others to go first while they wait for it. */
static void test_trio_carry_no_deadlock(void)
{
    int who, i, k;
    for (who = 0; who < 3; who++) {
        bot_t b[NUM_PLAYERS];
        carry_t c;
        flat_level(&L);
        L.water_count = 1;
        L.waters[0].x0 = 900;
        L.waters[0].x1 = 1200;
        memset(&c, 0, sizeof c);
        c.pair = PAIR_ALL;
        game_init_carry(&S, &L, 1, &c);
        S.moss.b.x = FX(3900);
        for (k = 0; k < 3; k++) {
            bot_init(&b[k], k == who ? &BOT_EXPERIENCED : &BOT_COMPANION, k, 1);
            if (k != who) bot_follow(&b[k], who);
        }
        for (i = 0; i < 40 * STEPS_PER_SECOND; i++) {
            input_t in[NUM_PLAYERS];
            for (k = 0; k < 3; k++) in[k] = bot_input(&b[k], &S);
            game_step(&S, in);
        }
        for (k = 0; k < 3; k++) CHECK(S.players[k].b.x > FX(1200));
    }
}

/* The computer's Lasse follows Majken with Stina on his shoulders: at a creature he does not
   throw Stina, in a level or at Skogsrået. */
static void test_trio_no_throw_by_mistake(void)
{
    int meet, i;
    for (meet = 0; meet < 2; meet++) {
        bot_t b;
        carry_t c;
        player_t *st = &S.players[2];
        if (meet) level_pair(0x22, PAIR_ALL);
        else {
            flat_level(&L);
            memset(&c, 0, sizeof c);
            c.pair = PAIR_ALL;
            game_init_carry(&S, &L, 1, &c);
            S.moss.b.x = FX(3900);
        }
        bot_init(&b, &BOT_COMPANION, 0, 1);
        bot_follow(&b, 1);
        if (meet) {
            stand(0, 200);
            stand(1, 500);
            S.rade.x = FX(350);
        } else {
            stand(0, 600);
            stand(1, 900);
            add_creature(&S, CREATURE_FROG, 800, 380, -1);
        }
        st->b.x = S.players[0].b.x;
        st->b.y = FX(300);
        st->b.ground = 0;
        st->b.vy = 1000;
        for (i = 0; i < 30 && !st->riding; i++) step3(0, 0, 0, 1);
        CHECK(st->riding);
        for (i = 0; i < 6 * STEPS_PER_SECOND; i++) {
            if (st->riding) st->hurt = S.players[0].hurt = 0;
            if (meet) { /* her back to him, singing */
                S.rade.phase = RADE_SING;
                S.rade.t = 0;
                S.rade.face = 1;
                S.rade.victim = -1;
            }
            step3(bot_input(&b, &S), 0, 0, 1);
            CHECK(!st->b.coast); /* thrown */
            if (!st->riding) break;
        }
    }
}

/* 5-3 with the computer in all three seats: Majken and Stina duck the beams, and Lasse at the
   lever takes the side tracks with the stolen sounds. */
static void test_trio_cart_bots(void)
{
    int seed, t, k, cleared = 0, sounds = 0, beams = 0;
    bot_persona sure = BOT_EXPERIENCED;
    sure.miss_pct = 0; /* (none of them overlooks a beam or misreads a sign) */
    for (seed = 1; seed <= 3; seed++) {
        bot_t b[NUM_PLAYERS];
        int crashed = 0;
        level_pair(0x53, PAIR_ALL);
        CHECK(S.ride_cart && S.player_count == 3);
        for (k = 0; k < 3; k++) bot_init(&b[k], &sure, k, (uint32_t)(seed + 7 * k));
        for (t = 0; t < TICKS(90000) && !S.cleared; t++) {
            input_t in[NUM_PLAYERS];
            for (k = 0; k < 3; k++) in[k] = bot_input(&b[k], &S);
            game_step(&S, in);
            if (S.rafts[0].crash > 0 && !crashed && S.rafts[0].crash_type == RIDE_BEAM) beams++;
            crashed = S.rafts[0].crash > 0;
        }
        cleared += S.cleared;
        sounds += S.sounds_found;
    }
    CHECK(cleared == 3);
    CHECK(beams == 0);
    CHECK(sounds >= 3 * 4);
}

/* 5-1: Majken's jump at the tower leaves a mark of its own in bot_t.climb, which is no cliff.
   Out of breath in that jump she wakes with a hop beside Lasse, far from the tower: the mark is
   forgotten, and not read as a gate. */
static void test_tower_mark_is_no_cliff(void)
{
    bot_t b;
    player_t *m;
    int i;
    level_pair(0x51, PAIR_LASSE_MAJKEN);
    m = &S.players[1];
    for (i = 0; i < 2; i++) {
        bot_init(&b, &BOT_COMPANION, 1, 1);
        bot_input(&b, &S); /* (it has seen the level) */
        stand(0, 300);
        stand(1, 320);
        m->b.y -= FX(30);
        m->b.ground = 0;
        m->resting = i ? 5 : 0;
        b.climb = 1000; /* TOWER_CLIMB */
        bot_input(&b, &S);
        CHECK(b.climb == 0);
    }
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
    { "the trio: one on Lasse's shoulders at a time", test_trio_shoulders },
    { "the trio: the bubble floats to the nearest ahead", test_trio_bubble },
    { "the trio: the picture follows those not in a bubble", test_trio_camera },
    { "the trio: one out of breath comes along with the nearest", test_trio_resting },
    { "the trio: a strawberry to the one who needs it", test_trio_berries },
    { "the trio: the seesaw throws two", test_trio_seesaw },
    { "the trio: one carries the lantern", test_trio_lantern },
    { "the trio: up out of a pit to the one ahead", test_trio_pit },
    { "the rides' seats: a pair's two, and the trio's three", test_trio_seats },
    { "the trio: three rafts on the stream", test_trio_stream },
    { "the trio: two row, the third ducks, shoots and bails", test_trio_boat },
    { "the trio: Lasse at the lever, the two others duck", test_trio_cart },
    { "the trio: two in the barrow duck the lines", test_trio_barrow },
    { "the trio: three on the horse's back", test_trio_horse },
    { "the trio: a seed each for the glide", test_trio_glide },
    { "the trio: the light shoves the last", test_trio_dawn },
    { "the trio: moss at two at a time over the meadow", test_trio_meadow },
    { "the trio: Näcken's notes a step faster", test_trio_nack },
    { "the trio: two whistles in the ring, both in one stop", test_trio_ring },
    { "the trio: five piles on Kullen, and a turn", test_trio_kulle },
    { "the trio: Skogsrået sings for two", test_trio_rade },
    { "the trio: over deep water the person goes first", test_trio_carry_person },
    { "the trio: over deep water nobody waits for each other", test_trio_carry_no_deadlock },
    { "left before deep water that Lasse is over: the bubble", test_left_by_deep_water },
    { "Lasse left before deep water that the others are over: the bubble", test_lasse_left_by_deep_water },
    { "Lasse left before the deep water in Tjarnen, played by the computer", test_lasse_left_in_tjarnen },
    { "the trio: figures taken over let the person go first", test_trio_carry_takeover },
    { "the trio: Lasse does not throw the one he carries by mistake", test_trio_no_throw_by_mistake },
    { "the trio: two vittror after the bell", test_trio_troll },
    { "the trio: three computer players ride the cart", test_trio_cart_bots },
    { "the tower's mark in a jump is no cliff", test_tower_mark_is_no_cliff },
    { 0, 0 }
};

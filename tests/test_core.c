/* Fixed point, random numbers, physics, level loading and determinism. */
#include <string.h>
#include "test.h"

static game_state S, S2;
static level_t LV;

/* ---------------------------------------------------------------- fixed point and rng */

static void test_fixed(void)
{
    CHECK(fx_mul(FX(3), FX_FRAC(1, 2)) == FX_FRAC(3, 2));
    CHECK(fx_div(FX(3), FX(4)) == FX_FRAC(3, 4));
    CHECK(isqrt64(1000000) == 1000);
    CHECK(isqrt64(999999) == 999);
    CHECK(fx_hypot(FX(3), FX(4)) == FX(5));
    CHECK(fx_within(FX(3), FX(4), FX(6)));
    CHECK(!fx_within(FX(3), FX(4), FX(5)));
    CHECK_NEAR(px(fx_sin(0)), 0.0, 0.0001);
    CHECK_NEAR(px(fx_sin(FX(64))), 1.0, 0.0001);
    CHECK_NEAR(px(fx_sin(FX(128))), 0.0, 0.0001);
    CHECK_NEAR(px(fx_sin(FX(192))), -1.0, 0.0001);
    CHECK_NEAR(px(fx_sin(FX(32))), 0.70711, 0.001);
    CHECK_NEAR(px(fx_sin(FX(256 + 32))), 0.70711, 0.001);
    CHECK(fx_approach(FX(10), FX(20), FX(3)) == FX(13));
    CHECK(fx_approach(FX(10), FX(11), FX(3)) == FX(11));
    CHECK(fx_approach(FX(10), FX(0), FX(3)) == FX(7));
}

static void test_rng(void)
{
    rng_t a, b;
    int i, same = 1, in_range = 1;
    rng_seed(&a, 1234);
    rng_seed(&b, 1234);
    for (i = 0; i < 1000; i++) {
        if (rng_next(&a) != rng_next(&b)) same = 0;
        {
            int32_t v = rng_range(&a, -5, 7);
            fx f = rng_fx(&a, FX(2), FX(3));
            if (v < -5 || v >= 7 || f < FX(2) || f >= FX(3)) in_range = 0;
            rng_range(&b, -5, 7);
            rng_fx(&b, FX(2), FX(3));
        }
    }
    CHECK(same);
    CHECK(in_range);
    rng_seed(&b, 4321);
    CHECK(rng_next(&a) != rng_next(&b));
}

/* ---------------------------------------------------------------- physics */

/* The prototype's own integration (dt = 1/60 s, as in a browser) for comparison. */
static double prototype_jump_height(double jump)
{
    double y = 0, vy = -jump, dt = 1.0 / 60, top = 0;
    do {
        vy += 980 * dt;
        y += vy * dt;
        if (y < top) top = y;
    } while (y < 0);
    return -top;
}

static double measure_jump(int player)
{
    input_t in[2] = { 0, 0 };
    fx top;
    int i;
    flat_level(&LV);
    game_init(&S, &LV, 1);
    top = S.players[player].b.y;
    in[player] = IN_JUMP;
    game_step(&S, in);
    in[player] = 0;
    for (i = 0; i < 200; i++) {
        game_step(&S, in);
        if (S.players[player].b.y < top) top = S.players[player].b.y;
    }
    CHECK(S.players[player].b.ground);
    CHECK(S.players[player].b.y == FX(380));
    return 380.0 - px(top);
}

static void test_jump_heights(void)
{
    /* Lasse 330 and Majken 370 under gravity 980: about 52 and 67 px including the step error. */
    CHECK_NEAR(measure_jump(PLAYER_LASSE), prototype_jump_height(LASSE_JUMP), 2.0);
    CHECK_NEAR(measure_jump(PLAYER_MAJKEN), prototype_jump_height(MAJKEN_JUMP), 2.0);
    CHECK(measure_jump(PLAYER_MAJKEN) > measure_jump(PLAYER_LASSE));
}

static void test_walk_becomes_run(void)
{
    int i, first_over_walk = -1;
    const char_tuning *t = &CHAR_TUNING[CHAR_LASSE];
    fx top = 0;
    flat_level(&LV);
    game_init(&S, &LV, 1);
    for (i = 1; i <= 150; i++) {
        step_n(&S, IN_RIGHT, 0, 1);
        if (S.players[0].b.vx > t->walk_max && first_over_walk < 0) first_over_walk = i;
        if (S.players[0].b.vx > top) top = S.players[0].b.vx;
    }
    /* 0.55 s is 27.5 steps: running starts on step 28. */
    CHECK(first_over_walk == 28);
    CHECK_NEAR(px_per_s(top), LASSE_RUN, 0.5);
    CHECK_NEAR(px_per_s(S.players[0].b.vx), LASSE_RUN, 0.5);

    /* Releasing and pressing again starts from walking. */
    step_n(&S, 0, 0, 100);
    CHECK(S.players[0].b.vx == 0);
    step_n(&S, IN_RIGHT, 0, 20);
    CHECK_NEAR(px_per_s(S.players[0].b.vx), LASSE_WALK, 0.5);
}

static void test_walk_speeds(void)
{
    flat_level(&LV);
    game_init(&S, &LV, 1);
    step_n(&S, IN_LEFT, IN_RIGHT, 20);
    CHECK_NEAR(px_per_s(S.players[0].b.vx), -LASSE_WALK, 0.5);
    CHECK_NEAR(px_per_s(S.players[1].b.vx), MAJKEN_WALK, 0.5);
    CHECK(S.players[0].b.dir == -1);
    step_n(&S, IN_LEFT, IN_RIGHT, 60);
    CHECK_NEAR(px_per_s(S.players[1].b.vx), MAJKEN_RUN, 0.5);
}

static void test_logs_carry_only_from_above(void)
{
    fx top;
    int i;
    flat_level(&LV);
    LV.platform_count = 1;
    LV.platforms[0].x = 150;
    LV.platforms[0].y = 345;
    LV.platforms[0].w = 120;
    game_init(&S, &LV, 1);
    /* Lasse starts under the log at x 200 and jumps straight up through it. */
    top = S.players[0].b.y;
    step_n(&S, IN_JUMP, 0, 1);
    for (i = 0; i < 100; i++) {
        step_n(&S, 0, 0, 1);
        if (S.players[0].b.y < top) top = S.players[0].b.y;
    }
    CHECK(px(top) < 345); /* went up through the log */
    CHECK(S.players[0].b.ground);
    CHECK(S.players[0].b.y == FX(345)); /* and landed on top of it */

    /* Walking off the end drops back to the ground. */
    step_n(&S, IN_RIGHT, 0, 60);
    step_n(&S, 0, 0, 60);
    CHECK(px(S.players[0].b.x) > 274);
    CHECK(S.players[0].b.y == FX(380));
}

/* Lasse has just jumped this step: his speed is a whole jump less one step of gravity. */
static int lasse_jumped(void) { return S.players[0].b.vy == -CHAR_TUNING[CHAR_LASSE].jump + GRAVITY; }

/* Lasse up on a log, walking right until the step he leaves its end. */
static void lasse_walks_off_log(void)
{
    int i;
    flat_level(&LV);
    LV.platform_count = 1;
    LV.platforms[0].x = 150;
    LV.platforms[0].y = 345;
    LV.platforms[0].w = 120;
    game_init(&S, &LV, 1);
    step_n(&S, IN_JUMP, 0, 1);
    step_n(&S, 0, 0, 100);
    CHECK(S.players[0].b.ground && S.players[0].b.y == FX(345));
    for (i = 0; i < 200 && S.players[0].b.ground; i++) step_n(&S, IN_RIGHT, 0, 1);
    CHECK(!S.players[0].b.ground);
}

/* Coyote time: a jump 1 to COYOTE_STEPS steps after walking off works, one step later not. */
static void test_coyote_time(void)
{
    static const int AFTER[] = { 1, COYOTE_STEPS, COYOTE_STEPS + 1 };
    int k;
    for (k = 0; k < 3; k++) {
        lasse_walks_off_log();
        step_n(&S, IN_RIGHT, 0, AFTER[k] - 1);
        CHECK(!S.players[0].b.ground);
        step_n(&S, IN_RIGHT | IN_JUMP, 0, 1);
        CHECK(lasse_jumped() == (AFTER[k] <= COYOTE_STEPS));
    }
    /* no second jump in the air: neither after a late jump nor after one from the ground */
    lasse_walks_off_log();
    step_n(&S, IN_RIGHT | IN_JUMP, 0, 1);
    CHECK(lasse_jumped());
    step_n(&S, IN_RIGHT, 0, 1);
    step_n(&S, IN_RIGHT | IN_JUMP, 0, 1);
    CHECK(!lasse_jumped());
    flat_level(&LV);
    game_init(&S, &LV, 1);
    step_n(&S, IN_JUMP, 0, 1);
    CHECK(lasse_jumped());
    step_n(&S, 0, 0, 1);
    step_n(&S, IN_JUMP, 0, 1);
    CHECK(!lasse_jumped());
}

/* Jump buffering: a press 1 to JUMP_BUFFER_STEPS steps before landing is made on landing. */
static void test_jump_buffer(void)
{
    static const int BEFORE[] = { 1, JUMP_BUFFER_STEPS, JUMP_BUFFER_STEPS + 1 };
    int k, i, land = 0;
    /* the step he lands on after a jump from the ground (step 0 is the jump) */
    flat_level(&LV);
    game_init(&S, &LV, 1);
    step_n(&S, IN_JUMP, 0, 1);
    for (i = 1; i < 200 && !S.players[0].b.ground; i++) {
        step_n(&S, 0, 0, 1);
        land = i;
    }
    CHECK(land > 20);
    for (k = 0; k < 3; k++) {
        game_init(&S, &LV, 1);
        step_n(&S, IN_JUMP, 0, 1);
        for (i = 1; i <= land; i++) step_n(&S, i == land + 1 - BEFORE[k] ? IN_JUMP : 0, 0, 1);
        CHECK(S.players[0].b.ground);
        step_n(&S, 0, 0, 1); /* the first step on the ground, with no key held */
        CHECK(lasse_jumped() == (BEFORE[k] <= JUMP_BUFFER_STEPS));
    }
    /* a saved jump does not go off when Majken sits down on his shoulders: the first run finds
       the step she sits down, the second presses jump two steps before it */
    land = -1;
    for (k = 0; k < 2; k++) {
        int mount = -1;
        game_init(&S, &LV, 1);
        S.players[1].b.x = S.players[0].b.x;
        S.players[1].b.y = S.players[0].b.y - FX(MOUNT_TOP + 40);
        S.players[1].b.ground = 0;
        for (i = 0; i < 100 && !S.players[1].riding; i++) {
            step_n(&S, 0, k && i == land - 2 ? IN_JUMP : 0, 1);
            if (S.players[1].riding) mount = i;
        }
        CHECK(mount >= 3);
        if (!k) land = mount;
        step_n(&S, 0, 0, 20);
        CHECK(S.players[1].riding);
    }
}

/* ---------------------------------------------------------------- level */

static void test_level_load(void)
{
    /* the prototype's logs, lowered so a jump reaches them (docs/PROVSPELNING.md) */
    static const int proto[11][3] = {
        { 520, 320, 160 }, { 760, 318, 140 }, { 1120, 336, 200 }, { 1420, 320, 120 }, { 1620, 334, 160 },
        { 2300, 336, 140 }, { 2700, 322, 220 }, { 3050, 320, 160 }, { 3400, 322, 200 },
        { 3720, 326, 160 }, { 4330, 324, 180 }
    }; /* the log at 2000 gave way to the water; the last two came with the second tarn */
    static const uint8_t bad[] = { 'N', 'O', 'P', 'E', 0, 1, 0, 0 };
    int i, flowers = 0, berries = 0, on_logs = 0;
    load_tjarnen(&LV);
    CHECK(LV.length == 5400);
    CHECK(LV.ground_y == 380);
    CHECK(LV.spawn_x[0] == 140 && LV.spawn_x[1] == 80 && LV.spawn_x[2] == 420);
    CHECK(LV.platform_count == 16); /* the last four move (core/hinder.c): the ferry, two rotten, one up and down */
    CHECK(LV.mover_count == 4 && LV.movers[0].plat == 12 && LV.movers[0].kind == MOVER_X && LV.movers[1].kind == MOVER_FALL);
    /* and one high up, with a flower: only from Lasse's shoulders */
    CHECK(LV.ground_y - LV.platforms[11].y > 120 && LV.ground_y - LV.platforms[11].y < 160);
    for (i = 0; i < 11 && i < LV.platform_count; i++) {
        CHECK(LV.platforms[i].x == proto[i][0] && LV.platforms[i].y == proto[i][1] && LV.platforms[i].w == proto[i][2]);
        CHECK(LV.ground_y - LV.platforms[i].y <= 62); /* Majken reaches every log, Lasse those 45 px up */
    }
    for (i = 0; i < LV.pickup_count; i++) {
        if (LV.pickups[i].kind == PICKUP_FLOWER) flowers++;
        else berries++;
    }
    CHECK(flowers == 7);
    CHECK(berries == 20); /* three of them in the air over the first tarn: off Bäckahästen; five over the rotten logs */
    CHECK(LV.horse_x > 0 && LV.horse_x < LV.waters[0].x0);
    CHECK(LV.creature_count > 10);
    for (i = 0; i < LV.creature_count; i++)
        if (LV.creatures[i].platform >= 0) on_logs++;
    CHECK(on_logs > 0);
    /* the water with its lily pads, going under one after the other */
    CHECK(LV.water_count == 2 && LV.waters[0].x0 == 1850 && LV.waters[0].x1 == 2240);
    CHECK(LV.lily_count == 4 && LV.lilies[0].beat == 0 && LV.lilies[1].beat == 2 && LV.lilies[2].beat == 1);
    for (i = 0; i + 1 < LV.lily_count; i++) /* in each tarn the next pad goes under two beats later */
        if (LV.lilies[i + 1].x - LV.lilies[i].x < 120) CHECK((LV.lilies[i + 1].beat - LV.lilies[i].beat + 3) % 3 == 2);
    for (i = 0; i < LV.creature_count; i++) {
        int w;
        for (w = 0; w < LV.water_count; w++)
            CHECK(LV.creatures[i].type == CREATURE_CROW || LV.creatures[i].x < LV.waters[w].x0 ||
                  LV.creatures[i].x > LV.waters[w].x1);
    }
    CHECK(level_load(&LV, bad, sizeof bad) != 0);
}

/* ---------------------------------------------------------------- determinism */

static uint32_t random_inputs_run(uint32_t seed, uint32_t input_seed, int steps, uint32_t *mid_hash)
{
    rng_t r;
    input_t in[2] = { 0, 0 };
    int i, k;
    load_tjarnen(&LV);
    game_init(&S, &LV, seed);
    rng_seed(&r, input_seed);
    for (i = 0; i < steps; i++) {
        /* Change a player's buttons now and then, like a person would. */
        for (k = 0; k < 2; k++)
            if (rng_chance(&r, 1, 12)) {
                input_t v = (input_t)(rng_next(&r) & 31);
                if ((v & IN_LEFT) && (v & IN_RIGHT) && rng_chance(&r, 3, 4)) v &= ~IN_LEFT;
                in[k] = v;
            }
        game_step(&S, in);
        if (i == steps / 2 && mid_hash) *mid_hash = game_hash(&S);
    }
    return game_hash(&S);
}

static void test_determinism(void)
{
    uint32_t mid1 = 0, mid2 = 0;
    int steps = 5 * 60 * STEPS_PER_SECOND; /* five minutes */
    uint32_t h1 = random_inputs_run(7, 99, steps, &mid1);
    uint32_t h2 = random_inputs_run(7, 99, steps, &mid2);
    uint32_t h3 = random_inputs_run(8, 99, steps, 0);
    CHECK(h1 == h2);
    CHECK(mid1 == mid2);
    CHECK(h1 != h3);

    /* Copying the state and stepping both copies gives the same result (needed for rollback and replays). */
    {
        input_t in[2] = { IN_RIGHT | IN_ATTACK, IN_RIGHT | IN_JUMP };
        load_tjarnen(&LV);
        game_init(&S, &LV, 3);
        step_n(&S, IN_RIGHT, IN_RIGHT, 300);
        memcpy(&S2, &S, sizeof S);
        game_step(&S, in);
        game_step(&S2, in);
        CHECK(game_hash(&S) == game_hash(&S2));
    }
}

const test_case CORE_TESTS[] = {
    { "fixed point", test_fixed },
    { "random numbers", test_rng },
    { "jump heights match the prototype", test_jump_heights },
    { "walking becomes running after 0.55 s", test_walk_becomes_run },
    { "walk and run speeds", test_walk_speeds },
    { "logs carry only from above", test_logs_carry_only_from_above },
    { "coyote time: a jump just after an edge", test_coyote_time },
    { "jump buffering: a jump just before landing", test_jump_buffer },
    { "Tjarnen 3-1 loads, with logs a jump reaches", test_level_load },
    { "same input gives the same state", test_determinism },
    { 0, 0 }
};

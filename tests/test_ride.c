/* The ride levels (core/ride.c): rafts, lanes, hops, ducks, crashes and the end of the stream. */
#include <string.h>
#include "test.h"
#include "bot.h"
#include "campaign.h"

static level_t L;
static game_state S;

/* a ride 3000 long with one thing at z 600 in the middle lane (a log: in every lane) */
static void stream(int type)
{
    memset(&L, 0, sizeof L);
    L.length = 3000;
    L.ground_y = 380;
    L.region = 3;
    L.kind = LEVEL_RIDE;
    L.obstacle_count = 1;
    L.obstacles[0].z = 600;
    L.obstacles[0].lane = 1;
    L.obstacles[0].type = type;
    game_init(&S, &L, 1);
}

/* steps until the stream reaches z, with these keys */
static void ride_to(int z, input_t lasse, input_t majken)
{
    while (S.ride_z < FX(z)) step_n(&S, lasse, majken, 1);
}

static void test_ride_level(void)
{
    level_t lv;
    int i;
    CHECK(level_load(&lv, LEVELS[first_level_of(3) + 1].data, *LEVELS[first_level_of(3) + 1].size) == 0);
    CHECK(lv.kind == LEVEL_RIDE && lv.region == 3 && lv.length == 12000);
    CHECK(lv.obstacle_count > 30);
    for (i = 1; i < lv.obstacle_count; i++) CHECK(lv.obstacles[i].z >= lv.obstacles[i - 1].z);
    game_init(&S, &lv, 3);
    CHECK(S.ride && S.rafts[0].lane == 0 && S.rafts[1].lane == 2 && S.creatures[0].active == 0);
}

/* left and right move a lane per press; holding does not move further */
static void test_ride_steer(void)
{
    stream(RIDE_BELL);
    step_n(&S, IN_RIGHT, IN_LEFT, 1);
    CHECK(S.rafts[0].lane == 1 && S.rafts[1].lane == 1);
    step_n(&S, IN_RIGHT, IN_LEFT, 20);
    CHECK(S.rafts[0].lane == 1 && S.rafts[0].lx == 0 && S.rafts[1].lx == 0);
    step_n(&S, 0, 0, 1);
    step_n(&S, IN_RIGHT, 0, 1);
    step_n(&S, 0, 0, 1);
    step_n(&S, IN_RIGHT, 0, 1);
    CHECK(S.rafts[0].lane == 2); /* not past the edge */
}

/* A rock in the lane: a hop clears it, not hopping crashes, which costs night but no horse. */
static void test_ride_rock(void)
{
    int night;
    stream(RIDE_ROCK);
    step_n(&S, IN_RIGHT, 0, 1); /* Lasse to the middle, Majken stays right */
    ride_to(600 - 60, 0, 0);
    step_n(&S, IN_JUMP, 0, 1);
    night = S.night;
    ride_to(700, 0, 0);
    CHECK(S.rafts[0].crashes == 0 && S.rafts[1].crashes == 0);

    stream(RIDE_ROCK);
    step_n(&S, IN_RIGHT, 0, 1);
    night = S.night;
    ride_to(700, 0, 0);
    CHECK(S.rafts[0].crashes == 1 && S.rafts[1].crashes == 0);
    CHECK(S.night >= night + RIDE_CRASH_NIGHT && S.players[0].horses == MAX_HORSES);
}

/* a branch must be ducked under; a hop goes into it */
static void test_ride_branch(void)
{
    stream(RIDE_BRANCH);
    step_n(&S, IN_RIGHT, 0, 1);
    ride_to(700, IN_DOWN, 0);
    CHECK(S.rafts[0].crashes == 0);

    stream(RIDE_BRANCH);
    step_n(&S, IN_RIGHT, 0, 1);
    ride_to(600 - 60, 0, 0);
    step_n(&S, IN_JUMP, 0, 1);
    ride_to(700, 0, 0);
    CHECK(S.rafts[0].crashes == 1);
}

/* a whirlpool is too long to hop over: only steering around it helps */
static void test_ride_whirl(void)
{
    stream(RIDE_WHIRL);
    step_n(&S, IN_RIGHT, 0, 1);
    ride_to(600 - 30, 0, 0);
    step_n(&S, IN_JUMP, 0, 1);
    ride_to(600 + RIDE_WHIRL_LEN + 10, 0, 0);
    CHECK(S.rafts[0].crashes == 1 && S.rafts[1].crashes == 0);
}

/* a log lies across the stream: both must hop */
static void test_ride_log(void)
{
    stream(RIDE_LOG);
    ride_to(600 - 60, 0, 0);
    step_n(&S, IN_JUMP, 0, 1);
    ride_to(700, 0, 0);
    CHECK(S.rafts[0].crashes == 0 && S.rafts[1].crashes == 1);
}

/* a bell in the lane is a stolen sound found */
static void test_ride_bell(void)
{
    stream(RIDE_BELL);
    step_n(&S, IN_RIGHT, 0, 1);
    ride_to(700, 0, 0);
    CHECK(S.sounds_found == 1 && S.obstacles[0].gone && S.rafts[0].bells == 1);
}

/* the end of the stream: the level is done a moment later, never lost */
static void test_ride_end(void)
{
    stream(RIDE_ROCK);
    ride_to(3000, 0, 0);
    CHECK(!S.cleared && !S.lost);
    step_n(&S, 0, 0, RIDE_END_TICKS);
    CHECK(S.cleared && !S.lost);
}

/* the computer players ride Bäcken 3-2 without many crashes, and take some sounds */
static void test_ride_bot(void)
{
    static const bot_persona *const P[] = { &BOT_EXPERIENCED, &BOT_BEGINNER, &BOT_CHILD };
    level_t lv;
    int p;
    level_load(&lv, LEVELS[first_level_of(3) + 1].data, *LEVELS[first_level_of(3) + 1].size);
    for (p = 0; p < 3; p++) {
        bot_t b[2];
        int k, n = 0;
        game_init(&S, &lv, 7);
        for (k = 0; k < 2; k++) bot_init(&b[k], P[p], k, 7);
        while (!S.cleared && n++ < NIGHT_FULL) {
            input_t in[2];
            for (k = 0; k < 2; k++) in[k] = bot_input(&b[k], &S);
            game_step(&S, in);
        }
        CHECK(S.cleared);
        if (p == 0) CHECK(S.rafts[0].crashes + S.rafts[1].crashes <= 2 && S.sounds_found >= 3);
        if (p == 2) CHECK(S.rafts[0].crashes + S.rafts[1].crashes <= 12);
        printf("    %s: %d + %d crashes, %d sounds\n", P[p]->name, (int)S.rafts[0].crashes, (int)S.rafts[1].crashes,
               (int)S.sounds_found);
    }
}

const test_case RIDE_TESTS[] = {
    { "the ride level loads", test_ride_level },
    { "rafts change lane", test_ride_steer },
    { "a rock is hopped over", test_ride_rock },
    { "a branch is ducked under", test_ride_branch },
    { "a whirlpool is steered around", test_ride_whirl },
    { "a log is hopped over", test_ride_log },
    { "a bell is a sound found", test_ride_bell },
    { "the end of the stream", test_ride_end },
    { "the computer rides the stream", test_ride_bot },
    { 0, 0 }
};

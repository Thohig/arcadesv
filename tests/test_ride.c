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

/* something from above: neither a hop nor a duck helps, only another lane or Majken's shot,
   which reaches it from her own lane */
static void test_ride_drop(void)
{
    stream(RIDE_DROP);
    step_n(&S, IN_RIGHT, 0, 1); /* Lasse into its lane, Majken stays right */
    ride_to(560, IN_DOWN, 0);
    ride_to(700, 0, 0);
    CHECK(S.rafts[0].crashes == 1 && S.rafts[1].crashes == 0 && S.players[0].horses == MAX_HORSES - 1);

    stream(RIDE_DROP);
    step_n(&S, IN_RIGHT, 0, 1);
    ride_to(300, 0, 0);
    step_n(&S, 0, IN_ATTACK, 1); /* within reach: shot away */
    CHECK(S.obstacles[0].gone);
    ride_to(700, 0, 0);
    CHECK(S.rafts[0].crashes == 0);
}

/* the one behind: each crash brings it nearer; upon them it takes a sound found on the ride */
static void test_ride_chase(void)
{
    int i;
    stream(RIDE_ROCK);
    S.rafts[1].bells = 1;
    S.sounds_found = 1;
    S.ride_chase = 2 * RIDE_CHASE_CRASH; /* two crashes already */
    step_n(&S, IN_RIGHT, 0, 1); /* Lasse into the rock's lane */
    ride_to(700, 0, 0);
    CHECK(S.rafts[0].crashes == 1);
    CHECK(S.rafts[1].bells == 0 && S.sounds_found == 0); /* taken from Majken's basket */
    CHECK(S.ride_chase < RIDE_CHASE_FULL / 2);
    i = S.ride_chase;
    step_n(&S, 0, 0, 10);
    CHECK(S.ride_chase == i - 10 * RIDE_CHASE_EASE); /* and it falls behind again */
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

/* A rock in the lane: a hop clears it, not hopping crashes, which costs night and a horse, but
   never the last one. */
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
    CHECK(S.night >= night + RIDE_CRASH_NIGHT && S.players[0].horses == MAX_HORSES - 1);
    CHECK(S.players[1].horses == MAX_HORSES);

    stream(RIDE_ROCK);
    S.players[0].horses = 1;
    step_n(&S, IN_RIGHT, 0, 1);
    ride_to(700, 0, 0);
    CHECK(S.rafts[0].crashes == 1 && S.players[0].horses == 1); /* the ride can not be lost */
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

/* The rowing boat: a calm tjärn 4000 long with one thing at z 1500 */
static void tjarn(int type, int lane)
{
    stream(type);
    L.length = 4000;
    L.vehicle = VEHICLE_BOAT;
    L.obstacles[0].z = 1500;
    L.obstacles[0].lane = lane;
    game_init(&S, &L, 1);
}

/* n strokes: the oars this one or both take, a stroke as often as an oar can */
static void row(int lasse, int majken, int n)
{
    while (n-- > 0) {
        step_n(&S, lasse ? IN_JUMP : 0, majken ? IN_JUMP : 0, 1);
        step_n(&S, 0, 0, BOAT_STROKE_GAP);
    }
}

static void test_boat_oars(void)
{
    fx z;
    level_t lv;
    int i, found = -1;
    for (i = 0; i < LEVEL_COUNT; i++)
        if (LEVELS[i].page == PAGE_BATEN) found = i;
    CHECK(found == first_level_of(3) + 2 && LEVELS[found].id == 0x34);
    CHECK(level_load(&lv, LEVELS[found].data, *LEVELS[found].size) == 0);
    CHECK(lv.kind == LEVEL_RIDE && lv.vehicle == VEHICLE_BOAT && lv.region == 3);
    game_init(&S, &lv, 3);
    CHECK(S.ride_boat && S.ride_cart && S.rafts[0].lx == 0 && S.rafts[1].lx == 0);
    step_n(&S, 0, 0, 1);
    CHECK(S.boat_in_time == 0); /* how to row was told */

    /* Lasse alone at the left oar: the boat goes forward and turns right */
    tjarn(RIDE_BELL, 0);
    row(1, 0, 4);
    CHECK(S.rafts[0].lx > FX(60) && S.rafts[0].lx == S.rafts[1].lx && S.ride_z > 0);
    /* Majken alone at the right oar: left */
    tjarn(RIDE_BELL, 0);
    row(0, 1, 4);
    CHECK(S.rafts[0].lx < FX(-60));
    /* both in time: straight, and further than one alone */
    tjarn(RIDE_BELL, 0);
    row(1, 0, 6);
    z = S.ride_z;
    tjarn(RIDE_BELL, 0);
    row(1, 1, 6);
    CHECK(fx_abs(S.rafts[0].lx) < FX(5) && S.ride_z > z + FX(100) && S.boat_in_time >= 6);
    /* nobody rows: the tjärn still carries it slowly */
    tjarn(RIDE_BELL, 0);
    step_n(&S, 0, 0, 100);
    CHECK(S.ride_z >= BOAT_DRIFT * 99 && S.ride_z <= BOAT_DRIFT * 101);
}

static void test_boat_crash(void)
{
    /* a rock ahead in the middle: rowed straight into it, the boat stops dead, and it was on
       neither side: the one who rowed less pays */
    tjarn(RIDE_ROCK, 1);
    while (S.rafts[0].crash == 0 && S.ride_z < FX(1600)) row(1, 1, 1);
    CHECK(S.rafts[0].crashes == 1 && S.rafts[1].crashes == 1 && S.boat_v == 0 && S.ride_z < FX(1520));
    while (S.ride_z < FX(1600)) row(1, 1, 1);
    CHECK(S.players[0].horses + S.players[1].horses == 2 * MAX_HORSES - 1);
    /* steered round it by Lasse's oar alone: no crash */
    tjarn(RIDE_ROCK, 1);
    row(1, 0, 4);
    while (S.ride_z < FX(1600)) row(1, 1, 1);
    CHECK(S.rafts[0].crashes == 0);
    /* a whirlpool spins it once and throws it out to the side: not spun again and again */
    tjarn(RIDE_WHIRL, 1);
    while (S.ride_z < FX(1500 + RIDE_WHIRL_LEN + 200)) row(1, 1, 1);
    CHECK(S.rafts[0].crashes == 1 && fx_abs(S.rafts[0].lx) >= FX(RIDE_LANE_W - 10));
    /* a low branch: both must duck */
    tjarn(RIDE_BRANCH, 1);
    while (S.ride_z < FX(1350)) row(1, 1, 1);
    while (S.ride_z < FX(1600)) step_n(&S, IN_DOWN, 0, 1);
    CHECK(S.rafts[0].crashes == 1 && S.players[1].horses == MAX_HORSES - 1);
    tjarn(RIDE_BRANCH, 1);
    while (S.ride_z < FX(1350)) row(1, 1, 1);
    while (S.ride_z < FX(1600)) step_n(&S, IN_DOWN, IN_DOWN, 1);
    CHECK(S.rafts[0].crashes == 0);
    /* a bell where the boat goes is a sound */
    tjarn(RIDE_BELL, 1);
    while (S.ride_z < FX(1600)) row(1, 1, 1);
    CHECK(S.sounds_found == 1 && S.obstacles[0].gone);
}

/* the boat's own gags: a rock on the tjärn is no cave-in, and the one behind is the näck */
static void test_boat_texts(void)
{
    int i, rock = 0, ras = 0, nack = 0, vittra = 0, n = 0;
    tjarn(RIDE_ROCK, 1);
    while (S.rafts[0].crash == 0 && S.ride_z < FX(1600) && n++ < 4000) {
        S.ride_chase = RIDE_CHASE_FULL / 2 - 1; /* this crash brings it near */
        step_n(&S, n % (BOAT_STROKE_GAP + 1) == 0 ? IN_JUMP : 0, n % (BOAT_STROKE_GAP + 1) == 0 ? IN_JUMP : 0, 1);
        for (i = 0; i < S.event_count; i++) {
            if (S.events[i].type != EV_TEXT) continue;
            rock |= S.events[i].id == STR_RIDE_ROCK;
            ras |= S.events[i].id == STR_CART_RAS;
            nack |= S.events[i].id == STR_CHASE_NEAR_NACK;
            vittra |= S.events[i].id == STR_CHASE_NEAR_VITTRA;
        }
    }
    CHECK(S.rafts[0].crashes == 1);
    CHECK(rock && !ras && nack && !vittra);
}

static void test_boat_bot(void)
{
    static const bot_persona *const P[] = { &BOT_EXPERIENCED, &BOT_BEGINNER, &BOT_CHILD };
    level_t lv;
    int p, found = 0, i;
    for (i = 0; i < LEVEL_COUNT; i++)
        if (LEVELS[i].page == PAGE_BATEN) found = i;
    level_load(&lv, LEVELS[found].data, *LEVELS[found].size);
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
        CHECK(S.cleared && n < TICKS(90000));
        if (p == 0) CHECK(S.rafts[0].crashes <= 2 && S.sounds_found >= 3);
        printf("    %s: %d crashes, %d sounds, %d s\n", P[p]->name, (int)S.rafts[0].crashes, (int)S.sounds_found, n / 50);
    }
}

/* A human-like computer player on the stream: its reaction time varies, but every lane press it
   decides on is pressed once, none lost and none twice. */
static void test_ride_human_presses(void)
{
    static const bot_persona *const P[] = { &BOT_SMALL_CHILD, &BOT_HUMAN_CALM, &BOT_HUMAN_EAGER };
    level_t lv;
    int p;
    level_load(&lv, LEVELS[first_level_of(3) + 1].data, *LEVELS[first_level_of(3) + 1].size);
    for (p = 0; p < 3; p++) {
        bot_t b[2];
        int k, n = 0, decided = 0, pressed = 0;
        game_init(&S, &lv, 1 + p);
        for (k = 0; k < 2; k++) bot_init(&b[k], P[p], k, 1 + p);
        while (!S.cleared && n++ < NIGHT_FULL) {
            input_t in[2];
            for (k = 0; k < 2; k++) in[k] = bot_input(&b[k], &S);
            decided += (b[0].queue[(b[0].head + BOT_MAX_DELAY - 1) % BOT_MAX_DELAY] & (IN_LEFT | IN_RIGHT)) != 0;
            pressed += (in[0] & (IN_LEFT | IN_RIGHT)) != 0;
            game_step(&S, in);
        }
        CHECK(S.cleared);
        CHECK(decided > 0 && pressed <= decided && decided - pressed <= 1); /* (one may still be on its way) */
    }
}

const test_case RIDE_TESTS[] = {
    { "the boat: each oar turns it, both in time go straight", test_boat_oars },
    { "the boat: rocks, branches and bells", test_boat_crash },
    { "the boat: its own texts, not the mine cart's", test_boat_texts },
    { "the computer rows over the tjärn", test_boat_bot },
    { "the ride level loads", test_ride_level },
    { "rafts change lane", test_ride_steer },
    { "a rock is hopped over", test_ride_rock },
    { "something from above: another lane, or her shot", test_ride_drop },
    { "the one behind takes a sound when a crash brings it upon them", test_ride_chase },
    { "a branch is ducked under", test_ride_branch },
    { "a whirlpool is steered around", test_ride_whirl },
    { "a log is hopped over", test_ride_log },
    { "a bell is a sound found", test_ride_bell },
    { "the end of the stream", test_ride_end },
    { "the computer rides the stream", test_ride_bot },
    { "a human-like computer presses each lane press once", test_ride_human_presses },
    { 0, 0 }
};

#include <string.h>
#include "test.h"
#include "bot.h"

static level_t L;
static game_state S;

/* a flat level with water from 400 to 700 and three pads on beats 0, 2 and 1, as in Tjärnen */
static void lake(void)
{
    int i;
    flat_level(&L);
    L.water_count = 1;
    L.waters[0].x0 = 400;
    L.waters[0].x1 = 700;
    L.lily_count = 3;
    for (i = 0; i < 3; i++) {
        L.lilies[i].x = 430 + i * 90;
        L.lilies[i].w = 60;
        L.lilies[i].beat = (2 * i) % 3; /* each dips two beats after the one before */
    }
    game_init(&S, &L, 1);
    S.moss.b.x = FX(3900); /* out of the way */
}

static fx surface(void) { return FX(L.ground_y + WATER_BELOW); }

/* The pads go under once a bar, each on its own beat, and tremble just before. */
static void test_lily_cycle(void)
{
    const int beat = MUSIC_STEPS_PER_ROW * MUSIC_ROWS_PER_BEAT, bar = MUSIC_STEPS_PER_ROW * MUSIC_ROWS_PER_BAR;
    int t, under = 0;
    CHECK(lily_depth(0, 0) == 0 && lily_depth(LILY_SINK_STEPS, 0) == LILY_DEPTH);
    CHECK(lily_depth(beat + LILY_SINK_STEPS, 1) == LILY_DEPTH && lily_depth(LILY_SINK_STEPS, 1) == 0);
    {
        static game_state g;
        lily_t p0 = { 0, 60, 0, 0 }, p1 = { 0, 60, 1, 0 };
        g.tick = bar - 1;
        CHECK(lily_trembles(&g, &p0));
        g.tick = beat;
        CHECK(!lily_trembles(&g, &p0));
        g.tick = beat - 1;
        CHECK(lily_trembles(&g, &p1));
    }
    for (t = 0; t < bar; t++)
        if (lily_depth(t, 2) > LILY_SOLID_DEPTH) under++;
    CHECK(under > 15 && under < 30); /* about half a second in every 1.8 */
    CHECK(lily_depth(5 * bar + 2 * beat + 3, 2) == lily_depth(2 * beat + 3, 2));
}

/* Walking off the bank: into the water, back on the bank, a horse poorer. */
static void test_fall_in(void)
{
    int i, splashed = 0;
    lake();
    S.players[0].b.x = FX(380);
    for (i = 0; i < 100 && !splashed; i++) {
        int k;
        step_n(&S, IN_RIGHT, 0, 1);
        for (k = 0; k < S.event_count; k++)
            if (S.events[k].type == EV_SPLASH) splashed = 1;
    }
    CHECK(splashed);
    CHECK(S.players[0].horses == MAX_HORSES - 1);
    CHECK(S.players[0].b.x < FX(L.waters[0].x0));
}

/* Standing on a pad: carried down a little, then it goes under and so does the figure. */
static void test_stand_on_pad(void)
{
    const int beat = MUSIC_STEPS_PER_ROW * MUSIC_ROWS_PER_BEAT;
    int i, carried = 0;
    lake();
    /* on the third pad (beat 1) at the start of the bar: it is up for a whole beat */
    S.players[0].b.x = FX(L.lilies[2].x + 30);
    S.players[0].b.y = surface();
    S.players[0].b.ground = 1;
    step_n(&S, 0, 0, beat - 1);
    CHECK(S.players[0].b.y == surface() && S.players[0].b.ground);
    for (i = 0; i < 30 && S.players[0].horses == MAX_HORSES; i++) {
        step_n(&S, 0, 0, 1);
        if (S.players[0].b.y > surface() && S.players[0].b.ground) carried = 1;
    }
    CHECK(carried);
    CHECK(S.players[0].horses == MAX_HORSES - 1);
}

/* A hop over the water is on its way only while it is: past the far bank, and floating in a
   bubble, a human-like one has none left to wait for at the next water. */
static void test_hop_mark_ends(void)
{
    bot_t bot;
    lake();
    bot_init(&bot, &BOT_HUMAN_CALM, 0, 5);
    S.players[0].b.x = FX(900);
    S.players[1].b.x = FX(1000);
    step_n(&S, 0, 0, 1);
    bot.hop = 1; /* (its last hop landed out here) */
    bot_input(&bot, &S);
    CHECK(bot.hop == 0);
    S.players[0].b.x = FX(380); /* by the water, but in a bubble */
    S.players[0].bubble = 1;
    bot.hop = 1;
    bot_input(&bot, &S);
    CHECK(bot.hop == 0);
}

/* Hopping from pad to pad, landing when the next one has come up, gets across: the computer
   player does it, quick and slow, as Lasse and as Majken. */
static void test_cross_on_pads(void)
{
    static const bot_persona *const WHO[] = { &BOT_EXPERIENCED, &BOT_BEGINNER, &BOT_CHILD };
    int k, idx, t;
    for (k = 0; k < 3; k++)
        for (idx = 0; idx < 2; idx++) { /* (a pair) */
            bot_t bot;
            lake();
            bot_init(&bot, WHO[k], idx, 5);
            S.players[idx].b.x = FX(300);
            S.players[1 - idx].b.x = FX(200);
            for (t = 0; t < 20 * STEPS_PER_SECOND && S.players[idx].b.x < FX(800); t++) {
                input_t in[NUM_PLAYERS] = { 0, 0 };
                in[idx] = bot_input(&bot, &S);
                game_step(&S, in);
            }
            if (S.players[idx].horses < MAX_HORSES - 1 || S.players[idx].b.x < FX(800))
                printf("  %s as %s: x %.0f, %d horses\n", WHO[k]->name, idx ? "Majken" : "Lasse", px(S.players[idx].b.x),
                       (int)S.players[idx].horses);
            CHECK(S.players[idx].b.x >= FX(800));
            /* the quick one stays dry; the slow ones may get a foot wet once */
            CHECK(S.players[idx].horses >= MAX_HORSES - (WHO[k] == &BOT_EXPERIENCED ? 0 : 1));
        }
}

/* Mosslurven wades: waist deep and slowly, and up on the far bank again. */
static void test_moss_wades(void)
{
    int t;
    fx deepest = 0, fastest = 0;
    lake();
    S.moss.b.x = FX(370);
    S.moss.b.y = FX(L.ground_y);
    S.players[0].b.x = FX(300); /* close enough that he goes on, not so close that he leaps */
    S.players[1].b.x = FX(280);
    for (t = 0; t < 12 * STEPS_PER_SECOND && S.moss.b.x < FX(760); t++) {
        S.players[0].b.x = S.moss.b.x - FX(MOSS_RUN_DIST + 20);
        S.players[1].b.x = S.players[0].b.x - FX(20);
        step_n(&S, 0, 0, 1);
        if (S.moss.b.ground && over_water(&S, S.moss.b.x) >= 0) {
            if (S.moss.b.y > deepest) deepest = S.moss.b.y;
            if (S.moss.b.vx > fastest) fastest = S.moss.b.vx;
        }
    }
    CHECK(deepest == FX(L.ground_y + WATER_BELOW + MOSS_WADE_DEPTH));
    CHECK(fastest <= MOSS_WADE_SPEED);
    CHECK(S.moss.b.x >= FX(760) && S.moss.b.y == FX(L.ground_y)); /* out on the far bank */
}

/* Pressing down in the very step he falls in with his last horse: no belly flop kept for when he
   is back. */
static void test_fall_in_keeps_no_flop(void)
{
    int i, k, wave = 0;
    lake();
    S.players[1].b.x = FX(200);
    S.players[0].horses = 1;
    S.players[0].b.x = FX(505); /* between two pads */
    S.players[0].b.y = surface() + FX(WATER_SINK) - FX(2);
    S.players[0].b.vy = FX(5);
    S.players[0].b.ground = 0;
    step_n(&S, IN_DOWN, 0, 1);
    CHECK(S.players[0].resting > 0);
    CHECK(S.players[0].pound == 0);
    for (i = 0; i < REST_TICKS + 60; i++) {
        step_n(&S, 0, 0, 1);
        for (k = 0; k < S.event_count; k++)
            if (S.events[k].type == EV_SHOCKWAVE) wave = 1;
    }
    CHECK(!S.players[0].resting && S.players[0].b.ground && !wave);
    /* with horses left: knocked back to the bank, and no flop there either */
    lake();
    S.players[0].b.x = FX(505);
    S.players[0].b.y = surface() + FX(WATER_SINK) - FX(2);
    S.players[0].b.vy = FX(5);
    S.players[0].b.ground = 0;
    step_n(&S, IN_DOWN, 0, 1);
    CHECK(S.players[0].hurt > 0 && S.players[0].pound == 0);
}

/* On a log over the water the steps sound of wood, not of water. */
static void test_steps_on_a_log_over_water(void)
{
    int i, k, wood = 0, water = 0;
    load_tjarnen(&L);
    game_init(&S, &L, 1);
    S.players[1].b.x = FX(3900);
    S.players[0].b.x = FX(3975); /* the log at 3970..4070, over the water from 3960 */
    S.players[0].b.y = FX(S.ground_y - 60);
    S.players[0].b.ground = 0;
    for (i = 0; i < 45 && FX_INT(S.players[0].b.x) < 4060; i++) {
        step_n(&S, IN_RIGHT, 0, 1);
        for (k = 0; k < S.event_count; k++) {
            if (S.events[k].type != EV_SOUND || S.events[k].arg != 0) continue;
            if (S.events[k].id == SFX_STEP_WOOD) wood++;
            if (S.events[k].id == SFX_STEP_WATER) water++;
        }
    }
    CHECK(S.players[0].b.ground && FX_INT(S.players[0].b.y) < S.ground_y - 30);
    CHECK(wood > 0 && water == 0);
}

const test_case WATER_TESTS[] = {
    { "falling in with down pressed keeps no belly flop", test_fall_in_keeps_no_flop },
    { "steps on a log over the water sound of wood", test_steps_on_a_log_over_water },
    { "lily pads go under on their beat", test_lily_cycle },
    { "falling in the water costs a horse and puts one on the bank", test_fall_in },
    { "a pad carries until it goes under", test_stand_on_pad },
    { "hopping on the pads in time gets across", test_cross_on_pads },
    { "a hop on its way is forgotten past the water and in a bubble", test_hop_mark_ends },
    { "Mosslurven wades through the water", test_moss_wades },
    { 0, 0 }
};

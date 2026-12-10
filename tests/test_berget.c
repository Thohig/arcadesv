/* Berget (region 5): stones Lasse lifts, plates and gates, and caves whose roof falls
   (core/stone.c). */
#include <string.h>
#include "test.h"
#include "campaign.h"
#include "bot.h"

static level_t L;
static game_state S;

static void berget(uint32_t seed)
{
    int k = first_level_of(5), i;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, seed);
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0;
}

/* a few steps with Lasse's input; Majken stands still */
static void run(input_t lasse, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        input_t in[NUM_PLAYERS] = { lasse, 0 };
        game_step(&S, in);
    }
}

/* Lasse at x on the ground, Majken far behind, out of the way */
static void place(fx x)
{
    S.players[PLAYER_LASSE].b.x = x;
    S.players[PLAYER_LASSE].b.y = FX(S.ground_y);
    S.players[PLAYER_LASSE].b.vx = S.players[PLAYER_LASSE].b.vy = 0;
    S.players[PLAYER_LASSE].b.dir = 1;
    S.players[PLAYER_MAJKEN].b.x = x - FX(160);
}

static void test_berget_level(void)
{
    int k = first_level_of(5), g, cliffs = 0;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, 1);
    CHECK(L.region == 5 && L.kind == LEVEL_PLATFORM && LEVELS[k].page == PAGE_BERGET);
    CHECK(first_level_of(4) < k);
    CHECK(S.stone_count == 4 && S.gate_count == 3 && S.plate_count == 1 && S.cave_count == 2);
    for (g = 0; g < S.gate_count; g++) {
        CHECK(gate_closed(&S, g));
        if (S.gates[g].plate < 0) cliffs++;
    }
    CHECK(cliffs == 2 && S.gates[S.plates[0].gate].plate == 0);
    CHECK(L.check_count == 2);
    /* a level without stones has none */
    level_load(&L, LEVELS[0].data, *LEVELS[0].size);
    game_init(&S, &L, 1);
    CHECK(S.stone_count == 0 && S.gate_count == 0 && S.cave_count == 0);
}

/* ↓ beside a stone lifts it; it goes where he goes; ↓ sets it down in front of him; attack
   throws it */
static void test_stone_lift_carry_throw(void)
{
    stone_t *st;
    fx x;
    berget(1);
    st = &S.stones[0];
    st->x = FX(5300); /* open ground with nothing to land on */
    place(st->x - FX(20));
    run(0, 3);
    run(IN_DOWN, 1);
    CHECK(st->holder == PLAYER_LASSE && stone_held(&S, PLAYER_LASSE));
    run(0, 1);
    run(IN_RIGHT, 30);
    CHECK(st->x == S.players[PLAYER_LASSE].b.x && st->y == S.players[PLAYER_LASSE].b.y - FX(STONE_CARRY_Y));
    /* his hands are full: attack does not throw the key, it throws the stone */
    run(0, 20);
    x = S.players[PLAYER_LASSE].b.x;
    run(IN_DOWN, 1);
    CHECK(st->holder < 0);
    run(0, 10);
    CHECK(st->ground && st->y == FX(S.ground_y) && fx_abs(st->x - (x + FX(STONE_PUT))) <= FX(1));
    /* lift it again and throw it */
    place(st->x - FX(20));
    run(0, 2);
    run(IN_DOWN, 1);
    CHECK(st->holder == PLAYER_LASSE);
    run(0, 1);
    x = st->x;
    run(IN_ATTACK, 1);
    CHECK(st->holder < 0 && st->thrown && st->vx > 0 && st->vy < 0);
    run(0, 80);
    CHECK(st->ground && st->x > x + FX(60) && st->y == FX(S.ground_y));
    /* a knock makes him drop it */
    place(st->x - FX(20));
    run(0, 2);
    run(IN_DOWN, 1);
    CHECK(st->holder == PLAYER_LASSE);
    player_hurt(&S, PLAYER_LASSE, st->x + FX(40));
    CHECK(st->holder < 0);
    /* Majken cannot lift it */
    run(0, 80);
    S.players[PLAYER_MAJKEN].b.x = st->x - FX(20);
    S.players[PLAYER_MAJKEN].b.y = FX(S.ground_y);
    {
        int i;
        for (i = 0; i < 4; i++) {
            input_t in[NUM_PLAYERS] = { 0, (input_t)(i & 1 ? 0 : IN_DOWN) };
            game_step(&S, in);
        }
    }
    CHECK(st->holder < 0);
}

/* a lying stone carries from above: a step up; and stones stand on stones */
static void test_stone_step(void)
{
    stone_t *a, *b;
    int i;
    berget(1);
    a = &S.stones[0];
    b = &S.stones[1];
    place(a->x - FX(60));
    S.players[PLAYER_LASSE].b.y = a->y - FX(STONE_H) - FX(20);
    S.players[PLAYER_LASSE].b.x = a->x;
    run(0, 20);
    CHECK(S.players[PLAYER_LASSE].b.ground && S.players[PLAYER_LASSE].b.y == a->y - FX(STONE_H));
    /* a stone dropped on another lies on it; lifting the lower one lets it fall */
    b->x = a->x;
    b->y = a->y - FX(STONE_H) - FX(40);
    b->ground = 0;
    S.players[PLAYER_LASSE].b.x = a->x - FX(200);
    S.players[PLAYER_LASSE].b.y = FX(S.ground_y);
    run(0, 40);
    CHECK(b->ground && b->y == a->y - FX(STONE_H));
    a->holder = PLAYER_MAJKEN; /* away (only Lasse lifts, but the falling is what is tested) */
    for (i = 0; i < 40; i++) {
        input_t in[NUM_PLAYERS] = { 0, 0 };
        game_step(&S, in);
        a->holder = PLAYER_MAJKEN;
    }
    CHECK(b->ground && b->y == FX(S.ground_y));
}

/* a closed gate stops the players and the stones; its plate opens it, a stone on the plate keeps
   it open */
static void test_gate_plate(void)
{
    gate_t *gt;
    const plate_t *pl;
    int g;
    berget(1);
    pl = &S.plates[0];
    g = pl->gate;
    gt = &S.gates[g];
    place(FX(gt->x - 120));
    run(IN_RIGHT, 120);
    CHECK(S.players[PLAYER_LASSE].b.x < FX(gt->x - GATE_W / 2));
    CHECK(gate_closed(&S, g));
    /* Lasse stands on the plate: it rises */
    place(FX((pl->x0 + pl->x1) / 2));
    run(0, GATE_OPEN_TICKS + 2);
    CHECK(!gate_closed(&S, g));
    /* off the plate: it comes down */
    place(FX(pl->x0 - 200));
    run(0, GATE_OPEN_TICKS);
    CHECK(gate_closed(&S, g));
    /* a stone on the plate holds it open, and then one walks through */
    S.stones[0].x = FX((pl->x0 + pl->x1) / 2);
    S.stones[0].y = FX(S.ground_y);
    S.stones[0].ground = 1;
    place(FX(gt->x - 100));
    run(0, GATE_OPEN_TICKS + 2);
    CHECK(!gate_closed(&S, g));
    run(IN_RIGHT, 100);
    CHECK(S.players[PLAYER_LASSE].b.x > FX(gt->x + 40));
}

/* a cliff: from the ground Lasse cannot get up it; from a stone at its foot he can */
static void test_cliff(void)
{
    int g, i;
    gate_t *gt;
    berget(1);
    for (g = 0; g < S.gate_count && S.gates[g].plate >= 0; g++) {
    }
    gt = &S.gates[g];
    place(FX(gt->x - 80));
    run(IN_RIGHT, 10);
    run(IN_RIGHT | IN_JUMP, 40);
    run(IN_RIGHT, 40);
    CHECK(S.players[PLAYER_LASSE].b.x < FX(gt->x));
    /* a stone against the face, Lasse up on it, then a jump */
    for (i = 1; i < S.stone_count; i++) S.stones[i].x = FX(100 + 40 * i);
    S.stones[0].x = FX(gt->x - GATE_W / 2 - STONE_W / 2);
    S.stones[0].y = FX(S.ground_y);
    S.stones[0].ground = 1;
    place(S.stones[0].x);
    S.players[PLAYER_LASSE].b.y = FX(S.ground_y - STONE_H - 10);
    S.players[PLAYER_LASSE].b.x = S.stones[0].x - FX(6);
    run(0, 20);
    CHECK(body_on_stone(&S, &S.players[PLAYER_LASSE].b));
    run(IN_RIGHT | IN_JUMP, 30);
    run(IN_RIGHT, 30);
    CHECK(S.players[PLAYER_LASSE].b.x > FX(gt->x + 20) && S.players[PLAYER_LASSE].b.y == FX(gt->top));
}

/* noise under a cave's roof makes it creak; a moment later rocks fall where the two stood, and a
   rock on a head costs a dalahäst; who runs gets away */
static void test_cave(void)
{
    cave_t *c;
    int h;
    berget(2);
    c = &S.caves[0];
    place(FX((c->x0 + c->x1) / 2));
    run(0, 2);
    CHECK(c->phase == CAVE_STILL);
    cave_disturb(&S, S.players[PLAYER_LASSE].b.x, FX(S.ground_y));
    CHECK(c->phase == CAVE_CREAK);
    h = S.players[PLAYER_LASSE].horses;
    run(0, CAVE_CREAK_TICKS + 60);
    CHECK(S.players[PLAYER_LASSE].horses == h - 1);
    run(0, CAVE_LIE_TICKS + CAVE_REST_TICKS + 60);
    CHECK(c->phase == CAVE_STILL);
    /* again, but he runs while it creaks */
    place(FX(c->x0 + 40));
    S.players[PLAYER_LASSE].hurt = 0;
    run(0, 2);
    cave_disturb(&S, S.players[PLAYER_LASSE].b.x, FX(S.ground_y));
    h = S.players[PLAYER_LASSE].horses;
    run(IN_RIGHT, CAVE_CREAK_TICKS + 60);
    CHECK(S.players[PLAYER_LASSE].horses == h);
    /* outside the cave nothing creaks, and the steel key under the roof is noise */
    berget(2);
    cave_disturb(&S, FX(c->x0 - 100), FX(S.ground_y));
    CHECK(S.caves[0].phase == CAVE_STILL);
    place(FX(c->x0 + 20));
    run(0, 2);
    run(IN_ATTACK, 1);
    run(0, 20);
    CHECK(S.caves[0].phase != CAVE_STILL);
}

/* two experienced bots get through: they fetch the stones, climb the cliffs and wait at the gate */
static void test_berget_bots(void)
{
    int seed, cleared = 0;
    for (seed = 1; seed <= 6; seed++) {
        bot_t a, b;
        int n = 0, k = first_level_of(5);
        level_load(&L, LEVELS[k].data, *LEVELS[k].size);
        game_init(&S, &L, seed);
        bot_init(&a, &BOT_EXPERIENCED, PLAYER_LASSE, seed);
        bot_init(&b, &BOT_EXPERIENCED, PLAYER_MAJKEN, seed + 7);
        while (n++ < 15000 && !S.cleared && !S.lost) {
            input_t in[NUM_PLAYERS];
            in[0] = bot_input(&a, &S);
            in[1] = bot_input(&b, &S);
            game_step(&S, in);
        }
        cleared += S.cleared;
    }
    CHECK(cleared == 6);
}

const test_case BERGET_TESTS[] = {
    { "Berget 5-1: stones, cliffs, a gate and two caves", test_berget_level },
    { "a stone: lifted, carried, set down, thrown, dropped", test_stone_lift_carry_throw },
    { "a stone is a step, and stones stand on stones", test_stone_step },
    { "a gate stops; its plate opens it", test_gate_plate },
    { "a cliff is climbed from a stone at its foot", test_cliff },
    { "a cave creaks at noise and its rocks fall", test_cave },
    { "two bots get over Berget", test_berget_bots },
    { 0, 0 }
};

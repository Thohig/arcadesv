/* Trädgården (region 1): Tomten's tips (core/tomte.c) and the chase over the meadow (core/chase.c). */
#include <string.h>
#include "test.h"
#include "bot.h"
#include "campaign.h"

static level_t L;
static game_state S;

static void garden(int nth, uint32_t seed)
{
    int k = first_level_of(1) + nth;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, seed);
}

static void put_players(int x)
{
    S.players[0].b.x = FX(x);
    S.players[1].b.x = FX(x - 40);
}

static void test_garden_levels(void)
{
    garden(0, 1);
    CHECK(first_level_of(1) == 0 && L.region == 1 && L.background == 1 && L.kind == LEVEL_PLATFORM);
    CHECK(LEVELS[0].page == PAGE_TRADGARDEN && LEVELS[1].page == PAGE_KARRAN && LEVELS[2].page == PAGE_JAKT);
    CHECK(L.tomte_count == 9 && S.tomte.count == 9 && S.tomte.stop == 0 && !S.chase.on);
    CHECK(game_hud_message(&S) == STR_TOMTE_0); /* the first tip shows at once */
    garden(2, 1);
    CHECK(L.kind == LEVEL_CHASE && S.chase.on && S.tomte.count == 0 && L.region == 1);
}

/* passed, he trots on to his next stop, and his tip shows there */
static void test_tomte_walks_on(void)
{
    int n = 0;
    garden(0, 2);
    put_players(S.tomte.stop_x[0] + TOMTE_PASS + 10);
    step_n(&S, 0, 0, 1);
    CHECK(S.tomte.walk && S.tomte.stop == 1 && tomte_tip(&S) == STR_NONE);
    while (S.tomte.walk && n++ < 500) step_n(&S, 0, 0, 1);
    printf("    to the next stop in %.1f s\n", (double)n / STEPS_PER_SECOND);
    CHECK(!S.tomte.walk && S.tomte.x == FX(S.tomte.stop_x[1]) && S.tomte.dir == -1);
    CHECK(game_hud_message(&S) == STR_TOMTE_1);
    put_players(S.tomte.stop_x[1] - TOMTE_READ - 20);
    step_n(&S, 0, 0, 1);
    CHECK(tomte_tip(&S) == STR_NONE); /* too far to read */
}

/* players far ahead: he hurries past the stops they left behind */
static void test_tomte_skips(void)
{
    int n = 0;
    garden(0, 3);
    put_players(2100);
    while ((S.tomte.walk || S.tomte.x < FX(2100)) && n++ < 2000) step_n(&S, 0, 0, 1);
    CHECK(S.tomte.stop_x[S.tomte.stop] == 2300 && !S.tomte.walk);
    CHECK(game_hud_message(&S) == STR_TOMTE_5);
    /* past the last stop he stays there */
    put_players(S.tomte.stop_x[8] + 400);
    step_n(&S, 0, 0, 1500);
    CHECK(S.tomte.stop == 8 && !S.tomte.walk && S.tomte.x == FX(S.tomte.stop_x[8]));
}

/* he waits for them, then runs; close behind him he is faster than they are */
/* 1-1's gärdesgård: nobody walks or crawls under it, Majken's slide tackle does; on the latch
   beyond it its gate opens for good */
static void test_fence(void)
{
    gate_t *g;
    player_t *m;
    int i;
    garden(0, 1);
    CHECK(S.gate_count == 1 && S.gates[0].fence && S.gates[0].plate == 0 && S.plates[0].latch);
    g = &S.gates[0];
    m = &S.players[PLAYER_MAJKEN];
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0;
    S.tomte.count = 0;
    S.players[PLAYER_LASSE].b.x = FX(g->x - 200);
    m->b.x = FX(g->x - 60);
    for (i = 0; i < 60; i++) {
        input_t in[NUM_PLAYERS] = { 0, IN_RIGHT | IN_DOWN }; /* crawling */
        game_step(&S, in);
    }
    CHECK(m->b.x < FX(g->x));
    m->b.x = FX(g->x - 220);
    m->b.vx = 0;
    for (i = 0; i < 200 && m->b.x < FX(g->x + 50); i++) {
        input_t in[NUM_PLAYERS] = { 0, IN_RIGHT };
        if (m->b.x > FX(g->x - 70) && m->slide <= 0 && m->cool <= 0) in[1] |= IN_DOWN; /* the slide */
        game_step(&S, in);
    }
    CHECK(m->b.x > FX(g->x));
    for (i = 0; i < 4 * STEPS_PER_SECOND; i++) { /* to the middle of the latch, and stand */
        fx mid = FX((S.plates[0].x0 + S.plates[0].x1) / 2);
        input_t in[NUM_PLAYERS] = { 0, m->b.x < mid - FX(6) ? IN_RIGHT : m->b.x > mid + FX(6) ? IN_LEFT : 0 };
        game_step(&S, in);
    }
    for (i = 0; i < 2 * GATE_OPEN_TICKS; i++) {
        input_t in[NUM_PLAYERS] = { IN_RIGHT, 0 };
        game_step(&S, in);
    }
    CHECK(g->open == GATE_OPEN_TICKS);
}

static void test_chase_runs(void)
{
    fx x0, gap0;
    garden(2, 4);
    x0 = S.moss.b.x;
    step_n(&S, 0, 0, 200);
    CHECK(S.moss.b.x == x0 && !S.chase.running && game_hud_message(&S) == STR_NONE);
    put_players(px(x0) - CHASE_START + 20 > 0 ? (int)px(x0) - CHASE_START + 20 : 0);
    step_n(&S, 0, 0, 1);
    CHECK(S.chase.running && game_hud_message(&S) == STR_CHASE_TIP);
    gap0 = S.moss.b.x - S.players[1].b.x;
    step_n(&S, IN_RIGHT, IN_RIGHT, 3 * STEPS_PER_SECOND);
    printf("    Majken running 3 s: the gap %.0f -> %.0f px\n", px(gap0), px(S.moss.b.x - S.players[1].b.x));
    CHECK(S.moss.b.x - S.players[1].b.x > FX(CHASE_NEAR / 2)); /* she does not run him down */
    /* standing still they fall behind, but he only walks then */
    step_n(&S, 0, 0, 5 * STEPS_PER_SECOND);
    CHECK(S.moss.b.vx <= CHASE_WALK + FX_ONE / 8);
}

/* Majken's dandelion puff's lead seed, there and still */
static void lead_seed(fx x, fx y)
{
    projectile_t *q = new_projectile(&S, PROJ_SEED, PLAYER_MAJKEN, x, y, 0, 0);
    if (q) {
        q->lead = 1;
        q->life = SEED_LEAD_TICKS;
    }
}

static projectile_t *moss_ball(void)
{
    int i;
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (S.projectiles[i].active && S.projectiles[i].type == PROJ_MOSS) return &S.projectiles[i];
    return 0;
}

/* he throws moss at the nearest player; it lands by them, and stings */
static void test_chase_throws(void)
{
    projectile_t *b = 0;
    int n = 0, landed_dx = 9999, hurt = 0;
    garden(2, 5);
    put_players((int)px(S.moss.b.x) - CHASE_START + 20);
    while (!(b = moss_ball()) && n++ < 10 * STEPS_PER_SECOND) step_n(&S, IN_RIGHT, IN_RIGHT, 1);
    CHECK(b != 0 && S.chase.pose > 0);
    printf("    the first throw after %.1f s\n", (double)n / STEPS_PER_SECOND);
    /* aimed a little ahead of the nearer one, Lasse, who keeps running */
    for (n = 0; b && b->active && n < 3 * STEPS_PER_SECOND; n++) {
        int h = S.players[0].horses + S.players[1].horses;
        step_n(&S, IN_RIGHT, IN_RIGHT, 1);
        if (S.players[0].horses + S.players[1].horses < h) hurt = 1;
        if (b->active && b->vy == 0 && landed_dx == 9999) landed_dx = (int)px(fx_abs(b->x - S.players[0].b.x));
    }
    printf("    %s\n", hurt ? "it hit" : "it missed");
    CHECK(hurt || landed_dx < 80);
    /* the dandelion's lead seed blows it away */
    garden(2, 5);
    S.chase.running = 1;
    S.chase.throw_t = 1;
    put_players((int)px(S.moss.b.x) - 300);
    step_n(&S, 0, 0, 1);
    CHECK((b = moss_ball()) != 0);
    step_n(&S, 0, 0, 15); /* away from him */
    if (b) {
        lead_seed(b->x + b->vx, b->y + b->vy);
        step_n(&S, 0, 0, 1);
        CHECK(!b->active);
    }
}

/* a hit (here a lead seed) makes him stumble and drop a sound, three times */
static void test_chase_hits(void)
{
    int k, i, items = 0;
    garden(2, 6);
    put_players((int)px(S.moss.b.x) - 200);
    step_n(&S, 0, 0, 1);
    for (k = 1; k <= CHASE_HITS + 1; k++) {
        fx x = S.moss.b.x;
        lead_seed(S.moss.b.x, S.moss.b.y - FX(MOSS_HIT_Y));
        step_n(&S, 0, 0, 1);
        CHECK(S.chase.hits == (k <= CHASE_HITS ? k : CHASE_HITS));
        if (k <= CHASE_HITS) {
            CHECK(S.chase.stumble > 0);
            step_n(&S, 0, 0, CHASE_STUMBLE_TICKS / 2);
            CHECK(fx_abs(S.moss.b.x - x) < FX(20)); /* down on the ground */
        }
        for (i = 0; i < MAX_PROJECTILES; i++) S.projectiles[i].active = 0;
        step_n(&S, 0, 0, CHASE_STUMBLE_TICKS);
    }
    for (i = 0; i < MAX_SOUND_ITEMS; i++) items += S.sound_items[i].active;
    CHECK(items + S.sounds_found == CHASE_HITS);
    /* after the third he throws no more */
    S.chase.throw_t = 0;
    step_n(&S, 0, 0, 1);
    CHECK(moss_ball() == 0);
}

/* at the forest edge he is gone, and the level is done */
static void test_chase_forest(void)
{
    int n = 0;
    garden(2, 7);
    S.chase.running = 1;
    S.moss.b.x = FX(S.catch_x);
    while (!S.cleared && n++ < 20 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.chase.in_forest && S.moss.escaped && S.cleared);
    printf("    done %.1f s after the forest edge\n", (double)n / STEPS_PER_SECOND);
}

/* the computer players get through both levels */
static void test_garden_bots(void)
{
    static const bot_persona *const P[][2] = { { &BOT_EXPERIENCED, &BOT_EXPERIENCED }, { &BOT_BEGINNER, &BOT_COMPANION },
                                              { &BOT_CHILD, &BOT_COMPANION } };
    int lvl, p;
    for (lvl = 0; lvl < 2; lvl++)
        for (p = 0; p < 3; p++) {
            bot_t b[2];
            int k, n = 0;
            garden(lvl, 11 + p);
            for (k = 0; k < 2; k++) bot_init(&b[k], P[p][k], k, 11 + p);
            while (!S.cleared && !S.lost && n++ < 5 * 60 * STEPS_PER_SECOND) {
                input_t in[2];
                for (k = 0; k < 2; k++) in[k] = bot_input(&b[k], &S);
                game_step(&S, in);
            }
            printf("    1-%d %s + %s: %s after %d s, %d + %d horses, %d sounds%s\n", lvl + 1, P[p][0]->name, P[p][1]->name,
                   S.cleared ? "done" : S.lost ? "lost" : "not done", n / STEPS_PER_SECOND, (int)S.players[0].horses,
                   (int)S.players[1].horses, (int)S.sounds_found, lvl ? (S.chase.hits ? " (hit him)" : "") : "");
            if (p == 0) CHECK(S.cleared);
        }
}

const test_case GARDEN_TESTS[] = {
    { "Trädgården's levels load", test_garden_levels },
    { "the gärdesgård: only the slide tackle gets under it", test_fence },
    { "Tomten trots on to his next stop", test_tomte_walks_on },
    { "Tomten skips the stops left behind", test_tomte_skips },
    { "the chase: he waits, then runs", test_chase_runs },
    { "the chase: he throws moss", test_chase_throws },
    { "the chase: hits make him stumble", test_chase_hits },
    { "the chase: gone in the forest", test_chase_forest },
    { "the computer gets through Trädgården", test_garden_bots },
    { 0, 0 }
};

/* Kullen (region 6): the sound places, played with ↓, open the gates of old chairs; 6-1 as
   a whole (core/stone.c). */
#include <string.h>
#include "test.h"
#include "campaign.h"
#include "bot.h"

static level_t L;
static game_state S;

static void kullen(uint32_t seed)
{
    int k = first_level_of(6), i;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, seed);
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0;
}

static void run2(input_t lasse, input_t majken, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        input_t in[NUM_PLAYERS] = { lasse, majken };
        game_step(&S, in);
    }
}

static void put(int idx, fx x)
{
    body_t *b = &S.players[idx].b;
    b->x = x;
    b->y = FX(S.ground_y);
    b->vx = b->vy = 0;
    b->ground = 1;
    b->dir = 1;
}

/* 6-1: region 6 with its story page, five sound places, each with its gate; the fiddle's past
   the heap */
static void test_kullen_level(void)
{
    int i, chimes = 0, heap = -1;
    kullen(1);
    CHECK(L.region == 6 && L.kind == LEVEL_PLATFORM && LEVELS[first_level_of(6)].page == PAGE_KULLEN);
    CHECK(LEVELS[first_level_of(6)].id == 0x61);
    for (i = 0; i < S.gate_count; i++)
        if (S.gates[i].crack) heap = i;
    for (i = 0; i < S.plate_count; i++) {
        const plate_t *pl = &S.plates[i];
        if (!pl->chime) continue;
        chimes |= pl->chime;
        CHECK(pl->latch && !pl->rung && pl->gate >= 0 && gate_closed(&S, pl->gate));
        if (pl->chime == GIVES_FIDDLE) CHECK(pl->gate == heap && pl->x0 > S.gates[heap].x);
    }
    CHECK(heap >= 0);
    CHECK(chimes == (GIVES_BELL | GIVES_COWBELL | GIVES_FIDDLE | GIVES_WHISTLE | GIVES_LUR));
    CHECK(S.chimes == 0);
}

/* standing on it is not enough; ↓ there plays it, and the gate rises for good; again does
   nothing; ↓ beside it does nothing */
static void test_chime(void)
{
    const plate_t *pl;
    int g;
    kullen(1);
    pl = &S.plates[0];
    g = pl->gate;
    CHECK(pl->chime == GIVES_BELL);
    put(PLAYER_LASSE, FX(pl->x0 - 30));
    put(PLAYER_MAJKEN, FX(pl->x0 - 80));
    run2(IN_DOWN, 0, 1);
    run2(0, 0, 3);
    CHECK(!pl->rung && S.chimes == 0);
    put(PLAYER_LASSE, FX((pl->x0 + pl->x1) / 2));
    run2(0, 0, GATE_OPEN_TICKS + 5);
    CHECK(!pl->rung && gate_closed(&S, g)); /* (his weight does nothing) */
    run2(IN_DOWN, 0, 1);
    CHECK(pl->rung && S.chimes == GIVES_BELL);
    run2(0, 0, GATE_OPEN_TICKS + 2);
    CHECK(!gate_closed(&S, g));
    put(PLAYER_LASSE, FX(pl->x1 + 200));
    run2(0, 0, 100);
    CHECK(!gate_closed(&S, g) && S.chimes == GIVES_BELL);
    /* Majken plays one too, and ↓ there is not a crawl's first step on the way */
    pl = &S.plates[2];
    put(PLAYER_MAJKEN, FX((pl->x0 + pl->x1) / 2));
    run2(0, 0, 2);
    run2(0, IN_DOWN, 1);
    CHECK(pl->rung && (S.chimes & pl->chime));
}

/* two experienced bots play all five and get through, and so do a child with a companion */
static void test_kullen_bots(void)
{
    int seed, cleared = 0, all = 0;
    for (seed = 1; seed <= 8; seed++) {
        bot_t a, b;
        int n = 0, k = first_level_of(6);
        level_load(&L, LEVELS[k].data, *LEVELS[k].size);
        game_init(&S, &L, seed);
        if (seed <= 6) {
            bot_init(&a, &BOT_EXPERIENCED, PLAYER_LASSE, seed);
            bot_init(&b, &BOT_EXPERIENCED, PLAYER_MAJKEN, seed + 7);
        } else {
            bot_init(&a, &BOT_CHILD, PLAYER_LASSE, seed);
            bot_init(&b, &BOT_COMPANION, PLAYER_MAJKEN, seed + 7);
        }
        while (n++ < 18000 && !S.cleared && !S.lost) {
            input_t in[NUM_PLAYERS];
            in[0] = bot_input(&a, &S);
            in[1] = bot_input(&b, &S);
            game_step(&S, in);
        }
        cleared += S.cleared;
        all += S.chimes == (GIVES_BELL | GIVES_COWBELL | GIVES_FIDDLE | GIVES_WHISTLE | GIVES_LUR);
    }
    CHECK(cleared == 8);
    CHECK(all == 8);
}

const test_case KULLEN_TESTS[] = {
    { "Kullen 6-1: five sound places and a heap", test_kullen_level },
    { "a sound place: ↓ plays it, and its gate rises for good", test_chime },
    { "bots play the sound places and get over Kullen", test_kullen_bots },
    { 0, 0 }
};

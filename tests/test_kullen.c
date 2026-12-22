/* Kullen (region 6): the sound places, played with ↓, open the gates of old chairs; 6-1 as
   a whole (core/stone.c). */
#include <stdio.h>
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

/* 6-2: the picture waits until he runs, then moves on by itself; whoever is left at its edge is
   pushed along and drops a flower, at most one so often; a knock takes no horse */
static void test_dawn_chase(void)
{
    int k = first_level_of(6) + 1, i;
    fx cam;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    CHECK(L.kind == LEVEL_CHASE && L.scroll > 0 && LEVELS[k].page == PAGE_GRYNING && LEVELS[k].id == 0x62);
    game_init(&S, &L, 1);
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0;
    CHECK(S.scroll > 0);
    run2(0, 0, 50);
    CHECK(!S.chase.running && S.camera_x == 0); /* nobody came yet */
    run2(IN_RIGHT, IN_RIGHT, 120);
    CHECK(S.chase.running);
    cam = S.camera_x;
    S.flowers = 5;
    run2(0, 0, 200); /* standing still: the picture goes on without them */
    CHECK(S.camera_x >= cam + 200 * S.scroll - FX(1));
    CHECK(S.players[0].b.x >= game_seen_left(&S) + FX(DAWN_EDGE) - FX(1));
    CHECK(S.flowers == 0); /* two shoves, one flower each (both pushed at once) */
    i = S.players[0].horses;
    player_hurt(&S, 0, S.players[0].b.x + FX(10));
    CHECK(S.players[0].horses == i && !S.lost);
}

/* bots of all kinds get up to the top of the hill */
static void test_dawn_bots(void)
{
    static const bot_persona *const P[4][2] = {
        { &BOT_EXPERIENCED, &BOT_EXPERIENCED }, { &BOT_BEGINNER, &BOT_COMPANION },
        { &BOT_CHILD, &BOT_COMPANION }, { &BOT_HUMAN_CALM, &BOT_HUMAN_EAGER } };
    int seed, cleared = 0;
    for (seed = 1; seed <= 8; seed++) {
        bot_t a, b;
        int n = 0, k = first_level_of(6) + 1;
        level_load(&L, LEVELS[k].data, *LEVELS[k].size);
        game_init(&S, &L, seed);
        bot_init(&a, P[seed % 4][0], PLAYER_LASSE, seed);
        bot_init(&b, P[seed % 4][1], PLAYER_MAJKEN, seed + 7);
        while (n++ < 6000 && !S.cleared && !S.lost) {
            input_t in[NUM_PLAYERS];
            in[0] = bot_input(&a, &S);
            in[1] = bot_input(&b, &S);
            game_step(&S, in);
        }
        cleared += S.cleared;
    }
    CHECK(cleared == 8);
}

/* 6-3: hidden in the nest; passing by does nothing, standing there frightens him out, away to
   the far side; whoever waits there almost has him; the third time he sits; nobody loses a horse */
static void test_kulle(void)
{
    int k = first_level_of(6) + 2, i, n;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    CHECK(L.kind == LEVEL_KULLE && LEVELS[k].page == PAGE_SOLUPPGANG && LEVELS[k].id == 0x63);
    game_init(&S, &L, 1);
    CHECK(S.kulle.on && S.kulle.phase == KULLE_HIDE && S.moss.escaped);
    CHECK(S.moss.b.x == FX(kulle_pile_x(KULLE_FIRST_PILE)));
    CHECK(kulle_flee_to(&S, 1, FX(100)) == 2 && kulle_flee_to(&S, 1, FX(600)) == 0 && kulle_flee_to(&S, 2, FX(300)) == 0);
    /* Majken runs past the nest: he stays */
    put(PLAYER_MAJKEN, FX(kulle_pile_x(1) - 80));
    run2(0, IN_RIGHT, 70);
    CHECK(S.kulle.phase == KULLE_HIDE || S.kulle.phase == KULLE_PEEK);
    /* Majken waits at the right pile, Lasse stands by the nest from the left */
    put(PLAYER_MAJKEN, FX(kulle_pile_x(2)));
    put(PLAYER_LASSE, FX(kulle_pile_x(1) - 30));
    run2(0, 0, KULLE_FLUSH_TICKS + 2);
    CHECK(S.kulle.phase == KULLE_RUN && S.kulle.target == 2 && !S.moss.escaped);
    for (n = 0; n < 200 && S.kulle.phase == KULLE_RUN; n++) run2(0, 0, 1);
    CHECK(S.kulle.hits == 1 && S.kulle.catcher == PLAYER_MAJKEN && S.kulle.phase == KULLE_SLIP);
    /* the knock of a thrown moss takes no horse */
    i = S.players[0].horses;
    player_hurt(&S, 0, S.players[0].b.x + FX(10));
    CHECK(S.players[0].horses == i);
    /* a cone or steel in his pile frightens him too */
    for (n = 0; n < 400 && S.kulle.phase != KULLE_HIDE; n++) run2(0, 0, 1);
    CHECK(S.kulle.phase == KULLE_HIDE);
    moss_scare(&S);
    CHECK(S.kulle.phase == KULLE_RUN);
}

/* bots of all kinds bring him to sit and give him the tune, in under 90 s, without losing a horse */
static void test_kulle_bots(void)
{
    static const bot_persona *const P[4][2] = {
        { &BOT_EXPERIENCED, &BOT_EXPERIENCED }, { &BOT_BEGINNER, &BOT_COMPANION },
        { &BOT_CHILD, &BOT_COMPANION }, { &BOT_HUMAN_CALM, &BOT_HUMAN_EAGER } };
    int seed, cleared = 0, horses = 1;
    for (seed = 1; seed <= 8; seed++) {
        bot_t a, b;
        int n = 0, k = first_level_of(6) + 2;
        level_load(&L, LEVELS[k].data, *LEVELS[k].size);
        game_init(&S, &L, seed);
        bot_init(&a, P[seed % 4][0], PLAYER_LASSE, seed);
        bot_init(&b, P[seed % 4][1], PLAYER_MAJKEN, seed + 7);
        while (n++ < 90 * STEPS_PER_SECOND && !S.cleared && !S.lost) {
            input_t in[NUM_PLAYERS];
            in[0] = bot_input(&a, &S);
            in[1] = bot_input(&b, &S);
            game_step(&S, in);
        }
        cleared += S.cleared;
        horses &= S.players[0].horses == MAX_HORSES && S.players[1].horses == MAX_HORSES;
    }
    CHECK(cleared == 8);
    CHECK(horses);
}

/* the trio: a person standing about, and the computer plays the two others; the one waiting
   reckons with all five piles and his turn, and they bring him to sit */
static void test_kulle_trio_bots(void)
{
    int seed, sat = 0;
    for (seed = 1; seed <= 4; seed++) {
        bot_t b[3];
        carry_t c;
        int n = 0, k = first_level_of(6) + 2;
        level_load(&L, LEVELS[k].data, *LEVELS[k].size);
        memset(&c, 0, sizeof c);
        c.pair = PAIR_ALL;
        game_init_carry(&S, &L, seed, &c);
        for (k = 1; k < 3; k++) {
            bot_init(&b[k], &BOT_COMPANION, k, seed + k);
            bot_follow(&b[k], 0);
        }
        while (n++ < 60 * STEPS_PER_SECOND && S.kulle.phase != KULLE_SIT && !S.lost) {
            input_t in[NUM_PLAYERS] = { 0 };
            for (k = 1; k < 3; k++) in[k] = bot_input(&b[k], &S);
            game_step(&S, in);
        }
        sat += S.kulle.phase == KULLE_SIT;
    }
    CHECK(sat == 4);
}

/* the finale: he is sad, a wrong gift makes a scene and lies at home again, the tune ends it */
static void test_finale(void)
{
    int n, k = first_level_of(6) + 2, g, home;
    level_load(&L, LEVELS[k].data, *LEVELS[k].size);
    game_init(&S, &L, 4);
    S.kulle.phase = KULLE_SIT;
    S.kulle.t = KULLE_SIT_TICKS - 1;
    S.moss.escaped = 0;
    S.moss.b.x = FX(kulle_pile_x(2));
    S.players[0].b.x = S.players[1].b.x = FX(300); /* between the gifts and him */
    run2(0, 0, 2);
    CHECK(S.kulle.phase == KULLE_SAD);
    for (g = 0; g < KULLE_GIFTS; g++) CHECK(S.kulle.gift_home[g] < 300 && S.kulle.gift_holder[g] < 0); /* away from him */
    CHECK(S.kulle.gift_home[0] != S.kulle.gift_home[1] && S.kulle.gift_home[1] != S.kulle.gift_home[2]);
    /* passing by takes nothing; stopping takes it */
    S.players[0].b.x = S.kulle.gift_x[GIFT_HORSE];
    S.players[0].b.vx = VEL(150);
    run2(0, 0, 1);
    S.players[0].b.x = S.kulle.gift_x[GIFT_HORSE];
    S.players[0].b.vx = 0;
    run2(0, 0, KULLE_GIFT_STOP + 4);
    CHECK(kulle_gift_held(&S, 0) == GIFT_HORSE);
    home = S.kulle.gift_home[GIFT_HORSE];
    for (n = 0; n < 600 && S.kulle.phase == KULLE_SAD; n++) run2(IN_RIGHT, 0, 1);
    CHECK(S.kulle.phase == KULLE_WRONG && S.kulle.given == GIFT_HORSE && S.kulle.tries == 1);
    run2(0, 0, KULLE_WRONG_TICKS + 1);
    CHECK(S.kulle.phase == KULLE_SAD && FX_INT(S.kulle.gift_x[GIFT_HORSE]) == home && kulle_gift_held(&S, 0) < 0);
    /* the tune: Majken carries it to him */
    S.players[1].b.x = S.kulle.gift_x[GIFT_NOTES];
    S.players[1].b.vx = 0;
    run2(0, 0, KULLE_GIFT_STOP + 4);
    CHECK(kulle_gift_held(&S, 1) == GIFT_NOTES);
    for (n = 0; n < 600 && S.kulle.phase == KULLE_SAD; n++) run2(0, IN_RIGHT, 1);
    CHECK(S.kulle.phase == KULLE_MELODY && !S.cleared);
    for (n = 0; n < KULLE_MELODY_TICKS + KULLE_GIVE_TICKS + KULLE_DANCE_TICKS + 10 && !S.cleared; n++) run2(0, 0, 1);
    CHECK(S.cleared && S.kulle.phase == KULLE_DANCE);
    CHECK(S.players[0].horses == MAX_HORSES && S.players[1].horses == MAX_HORSES);
}

/* Network play: a picture each, but 6-3, the troll's meeting and the bonus levels keep the one
   shared picture, which stands still. */
static void test_one_picture(void)
{
    static const int32_t KINDS[3] = { LEVEL_KULLE, LEVEL_TROLL, LEVEL_BONUS };
    static level_t lv;
    static game_state g;
    int k, l, seen[3] = { 0, 0, 0 };
    for (l = 0; l < LEVEL_COUNT + campaign_bonus_count(); l++) {
        const level_info *li = l < LEVEL_COUNT ? &LEVELS[l] : &BONUS_LEVELS[campaign_bonus_region(l - LEVEL_COUNT) - 1];
        input_t in[NUM_PLAYERS] = { 0, 0, 0 };
        carry_t c;
        int i;
        CHECK(level_load(&lv, li->data, *li->size) == 0);
        for (k = 0; k < 3 && lv.kind != KINDS[k]; k++) ;
        if (k == 3) continue;
        seen[k]++;
        memset(&c, 0, sizeof c);
        c.split = 1;
        game_init_carry(&g, &lv, 1, &c);
        for (i = 0; i < STEPS_PER_SECOND; i++) {
            g.players[0].b.x = FX(400);
            g.players[1].b.x = FX(400);
            game_step(&g, in);
        }
        g.players[0].b.x = FX(550);
        CHECK(g.camera_x == 0 && game_view_target(&g, 0) == 0 && game_view_target(&g, 1) == 0);
    }
    CHECK(seen[0] == 1 && seen[1] == 1 && seen[2] == NIGHT_REGIONS);
}

const test_case KULLEN_TESTS[] = {
    { "network play: 6-3, the troll and the bonus levels are one picture", test_one_picture },
    { "the finale: the gifts, and the tune", test_finale },
    { "Mot soluppgången 6-3: frightened out, into the arms of the other", test_kulle },
    { "bots of all kinds bring Mosslurven to sit", test_kulle_bots },
    { "the trio: two computer players bring Mosslurven to sit", test_kulle_trio_bots },
    { "Gryningsjakten 6-2: the picture moves on, the dawn light pushes", test_dawn_chase },
    { "bots of all kinds get through the dawn chase", test_dawn_bots },
    { "Kullen 6-1: five sound places and a heap", test_kullen_level },
    { "a sound place: ↓ plays it, and its gate rises for good", test_chime },
    { "bots play the sound places and get over Kullen", test_kullen_bots },
    { 0, 0 }
};

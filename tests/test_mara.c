/* Maran (core/mara.c): standing still too long in a platform level, her dream (the level
   mirrored, Mosslurven behind), waking, the dream voice, and once a region. */
#include <stddef.h>
#include <string.h>
#include "test.h"
#include "campaign.h"

static campaign_t C;
static const input_t NONE[NUM_PLAYERS] = { 0, 0 };

static void turn(void)
{
    input_t a[NUM_PLAYERS] = { IN_JUMP, 0 };
    int k;
    for (k = 0; k < TICKS(700); k++) campaign_step(&C, NONE);
    campaign_step(&C, a);
    campaign_step(&C, NONE);
}

/* into Trädgården 1-1, the players on the ground */
static void into_level(uint32_t seed)
{
    int k;
    campaign_new(&C, seed);
    turn();
    turn();
    for (k = 0; k < 100; k++) campaign_step(&C, NONE); /* down on the ground */
}

static int had_text(int id)
{
    int i;
    for (i = 0; i < C.game.event_count; i++)
        if (C.game.events[i].type == EV_TEXT && C.game.events[i].id == id) return 1;
    return 0;
}

static void still(int32_t n)
{
    int32_t k;
    for (k = 0; k < n && !C.dreaming; k++) campaign_step(&C, NONE);
}

/* she comes after MARA_TICKS still, the hooves at MARA_WARN_TICKS; a key starts the count again */
static void test_mara_comes(void)
{
    input_t key[NUM_PLAYERS] = { 0, IN_LEFT };
    fx lx;
    into_level(5);
    CHECK(C.mode == CAMP_PLAY && C.game.mara_ok && !C.dreaming);
    still(MARA_TICKS - 200);
    CHECK(!C.dreaming && C.game.mara_t > MARA_WARN_TICKS);
    campaign_step(&C, key);
    CHECK(C.game.mara_t == 0);
    still(MARA_WARN_TICKS - 1);
    CHECK(C.game.mara_t == MARA_WARN_TICKS - 1);
    campaign_step(&C, NONE);
    CHECK(had_text(STR_MARA_NEAR));
    lx = C.game.players[0].b.x;
    still(MARA_TICKS);
    CHECK(C.dreaming && C.game.dream && C.mode == CAMP_PLAY);
    CHECK(C.progress.mara & 1);
    CHECK(C.awake.players[0].b.x == lx && !C.awake.mara_ok);
    /* the mirror: they start near x 0 and run right towards the level's start */
    CHECK(FX_INT(C.game.players[0].b.x) < 300 && C.game.creatures[0].active == 0);
    CHECK(C.game.level_length == C.awake.level_length);
}

/* in the dream the night stands still, a knock wakes, and the level is as it was */
/* her shadow gallops once over the sky long before she comes, once a level */
static void test_mara_glimpse(void)
{
    input_t step[NUM_PLAYERS] = { IN_RIGHT, 0 };
    into_level(4);
    while (C.game.mara_glimpse == 0 && C.game.mara_t < MARA_WARN_TICKS) still(1);
    CHECK(C.game.mara_glimpse > 0 && C.game.mara_t == MARA_GLIMPSE_AT);
    campaign_step(&C, step); /* a step: the stillness starts over */
    still(MARA_GLIMPSE_TICKS + MARA_GLIMPSE_AT);
    CHECK(C.game.mara_glimpse == 0 && C.game.mara_glimpsed); /* not twice */
}

static void test_mara_wake(void)
{
    int32_t night, k;
    static game_state before;
    into_level(6);
    still(MARA_TICKS + 2);
    CHECK(C.dreaming);
    night = C.game.night;
    before = C.awake;
    for (k = 0; k < DREAM_WAIT_TICKS; k++) campaign_step(&C, NONE);
    CHECK(C.dreaming && C.game.night == night);
    /* Mosslurven comes up behind the ones who stand still and wakes them */
    for (k = 0; k < TICKS(15000) && C.dreaming; k++) campaign_step(&C, NONE);
    CHECK(!C.dreaming && !C.game.dream && had_text(STR_DREAM_WOKE));
    CHECK(memcmp(&C.game, &before, offsetof(game_state, event_count)) == 0); /* all but the events */
    CHECK(C.level.kind == LEVEL_PLATFORM && C.level.creature_count > 0);
    CHECK(C.progress.voices == 0);
    /* and she does not come again in this region, not after a game over either */
    still(MARA_TICKS + 10);
    CHECK(!C.dreaming && !C.game.mara_ok);
}

/* who reaches the level's start in the dream wins a dream voice */
static void test_mara_voice(void)
{
    int32_t k;
    into_level(7);
    still(MARA_TICKS + 2);
    CHECK(C.dreaming);
    C.game.players[1].b.x = FX(C.game.level_length - DREAM_GOAL + 4);
    for (k = 0; k < 3 && C.dreaming; k++) campaign_step(&C, NONE);
    CHECK(!C.dreaming && had_text(STR_DREAM_VOICE) && C.progress.voices == 1);
}

/* not in a ride or a chase, and the save keeps the regions she came in */
static void test_mara_where(void)
{
    progress_t p, q;
    uint8_t buf[PROGRESS_BYTES];
    int i;
    into_level(8);
    for (i = 0; i < LEVEL_COUNT; i++) {
        memset(&p, 0, sizeof p);
        p.level = i;
        if (campaign_continue(&C, &p, 3) != 0) continue;
        turn();
        if (C.mode != CAMP_PLAY) continue;
        CHECK(C.game.mara_ok == (C.level.kind == LEVEL_PLATFORM && !C.level.scroll));
    }
    memset(&p, 0, sizeof p);
    p.mara = 0x25;
    p.bonus_open = 0x3;
    progress_pack(&p, buf);
    CHECK(progress_unpack(&q, buf, PROGRESS_BYTES) == 0 && q.mara == 0x25 && q.bonus_open == 0x3);
    /* a region she came in: not again */
    p.level = 0;
    CHECK(campaign_continue(&C, &p, 3) == 0);
    turn();
    CHECK(C.mode == CAMP_PLAY && !C.game.mara_ok);
}

/* the mirror keeps the ground, the water and the pads, from the left */
static void test_mirror(void)
{
    static level_t a, b;
    int i, lv;
    for (lv = 0; lv < LEVEL_COUNT; lv++) {
        if (level_load(&a, LEVELS[lv].data, *LEVELS[lv].size) != 0 || a.kind != LEVEL_PLATFORM) continue;
        b = a;
        level_mirror(&b);
        CHECK(b.platform_count == a.platform_count && b.water_count <= a.water_count && b.lily_count == a.lily_count);
        for (i = 0; i < b.platform_count; i++) CHECK(b.platforms[i].x + b.platforms[i].w + a.platforms[i].x == a.length);
        for (i = 1; i < b.water_count; i++) CHECK(b.waters[i].x0 > b.waters[i - 1].x1);
        for (i = 1; i < b.lily_count; i++) CHECK(b.lilies[i].x > b.lilies[i - 1].x);
        CHECK(b.creature_count == 0 && b.gate_count == 0 && !b.dark && b.spawn_x[0] == DREAM_SPAWN_X);
    }
}

/* R in the dream starts the dream over, as when it began: they sleep on, and wake where they
   fell asleep with what they had then, not in the level's start with the horses back. */
static void test_mara_restart(void)
{
    static game_state before;
    static const input_t RIGHT[NUM_PLAYERS] = { IN_RIGHT, IN_RIGHT };
    fx x0, x1, moss;
    int32_t night, saves, k;
    into_level(6);
    C.game.players[0].horses = 1;
    still(MARA_TICKS + 2);
    CHECK(C.dreaming);
    before = C.awake;
    night = C.game.night;
    x0 = C.game.players[0].b.x;
    x1 = C.game.players[1].b.x;
    moss = C.game.moss.b.x;
    for (k = 0; k < 2 * STEPS_PER_SECOND; k++) campaign_step(&C, RIGHT);
    CHECK(C.dreaming && C.game.players[0].b.x != x0 && C.game.dream_t > 0);
    saves = C.saves;
    campaign_restart_level(&C);
    CHECK(C.mode == CAMP_PLAY && C.dreaming && C.game.dream && !C.game.lost && !C.game.dream_end);
    CHECK(C.saves > saves && C.game.tick == 0 && C.game.dream_t == 0);
    CHECK(C.game.players[0].b.x == x0 && C.game.players[1].b.x == x1 && C.game.moss.b.x == moss);
    CHECK(C.game.night == night && C.level.length == C.game.level_length);
    /* caught in the dream begun again: awake where they stood, with the one horse */
    C.game.dream_end = DREAM_CAUGHT;
    for (k = 0; k < 3 && C.dreaming; k++) campaign_step(&C, NONE);
    CHECK(!C.dreaming && C.game.players[0].horses == 1 && !C.game.mara_ok);
    CHECK(memcmp(&C.game, &before, offsetof(game_state, event_count)) == 0);
    /* awake, R is the level from its start as ever */
    campaign_restart_level(&C);
    CHECK(!C.dreaming && C.game.tick == 0 && C.game.players[0].horses == MAX_HORSES);
}

const test_case MARA_TESTS[] = {
    { "R in the dream starts the dream over, not the level", test_mara_restart },
    { "Maran comes when both stand still", test_mara_comes },
    { "her shadow once, long before she comes", test_mara_glimpse },
    { "the dream: the night stands still, a knock wakes", test_mara_wake },
    { "a dream voice at the level's start", test_mara_voice },
    { "only in platform levels, once a region", test_mara_where },
    { "the level mirrored", test_mirror },
    { 0, 0 }
};

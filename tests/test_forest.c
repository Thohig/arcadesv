/* Skogen (region 2): Skogsrået and the paths that lead wrong (core/rade.c). */
#include <string.h>
#include "test.h"
#include "bot.h"
#include "campaign.h"

static level_t L;
static game_state S;

static void forest(int nth, uint32_t seed)
{
    int k = first_level_of(2) + nth, i;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, seed);
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0; /* only her */
}

static int said(string_id id)
{
    int i;
    for (i = 0; i < S.event_count; i++)
        if (S.events[i].type == EV_TEXT && S.events[i].id == (int32_t)id) return 1;
    return 0;
}

static int flowers_lying(void)
{
    int i, n = 0;
    for (i = 0; i < MAX_PICKUPS; i++)
        if (S.pickups[i].active && S.pickups[i].kind == PICKUP_FLOWER) n++;
    return n;
}

static void test_forest_levels(void)
{
    forest(0, 1);
    CHECK(L.region == 2 && L.background == 2 && L.kind == LEVEL_PLATFORM);
    CHECK(LEVELS[first_level_of(2)].page == PAGE_SKOGEN && LEVELS[first_level_of(2) + 1].page == PAGE_RADET);
    CHECK(L.rade_count == 3 && S.rade.count == 3 && S.rade.phase == RADE_AWAY && !S.rade.meet);
    CHECK(L.wrong_count == 3 && S.wrong_count == 3 && S.wrongs[0].x0 == 1300 && S.wrongs[0].x1 == 1900);
    forest(1, 1);
    CHECK(L.kind == LEVEL_RADE && S.rade.meet && S.rade.phase == RADE_SING && S.moss.escaped);
    CHECK(game_hud_message(&S) == STR_RADE_MEET_TIP);
    /* the order of the game: Trädgården, Skogen, Tjärnen */
    CHECK(first_level_of(1) < first_level_of(2) && first_level_of(2) < first_level_of(3));
}

/* following a path of logs to its end: round in a ring, back where it began */
static void test_wrong_path(void)
{
    int n = 0;
    forest(0, 2);
    S.players[1].b.x = FX(1700); /* Majken below on the ground */
    S.players[0].b.x = FX(1860);
    S.players[0].b.y = FX(236);
    S.players[0].b.ground = 1;
    while (S.players[0].b.x > FX(1500) && n++ < 200) step_n(&S, IN_RIGHT, IN_RIGHT, 1);
    CHECK(S.players[0].b.x < FX(1320) && said(STR_WRONG_PATH));
    printf("    back at x %.0f after %.1f s on the path\n", px(S.players[0].b.x), (double)n / STEPS_PER_SECOND);
    /* below it, on the ground, the way is right */
    n = 0;
    while (S.players[1].b.x < FX(2000) && n++ < 400) step_n(&S, 0, IN_RIGHT, 1);
    CHECK(S.players[1].b.x >= FX(2000));
}

/* she rises behind the leader and draws the one who has strayed */
static void rade_ready(uint32_t seed)
{
    int n = 0;
    forest(0, seed);
    S.moss.b.x = FX(2900);
    S.players[0].b.x = FX(2150 + RADE_SHOW + 10); /* Lasse ahead */
    S.players[1].b.x = FX(2050); /* Majken behind, by her stop */
    step_n(&S, 0, 0, 1);
    CHECK(S.rade.phase == RADE_RISE && S.rade.x == FX(2150) && S.rade.face == -1);
    while (S.rade.victim < 0 && n++ < 200) step_n(&S, 0, 0, 1);
    CHECK(S.rade.phase == RADE_SING && S.rade.victim == PLAYER_MAJKEN);
    CHECK(rade_lure(&S, PLAYER_MAJKEN) == 1 && rade_lure(&S, PLAYER_LASSE) == 0);
    CHECK(game_hud_message(&S) == STR_RADE_TIP);
}

static void test_rade_draws(void)
{
    int n = 0;
    fx x0;
    rade_ready(3);
    x0 = S.players[1].b.x;
    /* she walks to her even jumping and attacking, and holding back only slows her */
    step_n(&S, 0, IN_LEFT | IN_JUMP | IN_ATTACK, STEPS_PER_SECOND);
    CHECK(S.players[1].b.x > x0 && S.players[1].b.ground && count_projectiles(&S, PROJ_CONE) == 0);
    printf("    holding back: %.0f px in 1 s\n", px(S.players[1].b.x - x0));
    CHECK(S.players[1].b.x - x0 < FX(30));
    while (S.players[1].horses == MAX_HORSES && n++ < 20 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    printf("    she has her after %.1f s more\n", (double)n / STEPS_PER_SECOND);
    CHECK(S.players[1].horses == MAX_HORSES - 1 && S.rade.victim < 0 && S.rade.free_t[1] > 0);
    CHECK(S.players[1].b.x < S.rade.x); /* thrown back from her */
}

static void test_rade_hand(void)
{
    int n = 0;
    rade_ready(4);
    while (S.rade.victim >= 0 && n++ < 10 * STEPS_PER_SECOND) step_n(&S, IN_LEFT, 0, 1);
    CHECK(S.rade.victim < 0 && S.players[1].horses == MAX_HORSES && S.rade.free_t[1] > 0);
    printf("    Lasse took her hand after %.1f s\n", (double)n / STEPS_PER_SECOND);
    /* together they are safe */
    step_n(&S, 0, 0, RADE_FREE_TICKS + 5);
    CHECK(S.rade.victim < 0);
}

static void test_rade_steel(void)
{
    int n = 0, f0;
    rade_ready(5);
    f0 = flowers_lying();
    step_n(&S, IN_LEFT, 0, 1);
    step_n(&S, IN_ATTACK, 0, 1);
    while (S.rade.phase == RADE_SING && n++ < 3 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.rade.phase == RADE_FLEE && S.rade.victim < 0 && flowers_lying() == f0 + 1);
    step_n(&S, 0, 0, RADE_FLEE_TICKS + 1);
    CHECK(S.rade.phase == RADE_AWAY && S.rade.stop == 1);
}

/* the meeting: steel at her front makes her laugh, in her back it counts */
static void test_rade_meeting(void)
{
    int n = 0, i;
    forest(1, 6);
    S.rade.listen_t = 100000;
    S.players[0].b.x = FX(250);
    S.players[1].b.x = FX(450); /* behind her */
    S.rade.free_t[0] = 100000; /* Lasse stands his ground: she does not draw him */
    step_n(&S, IN_RIGHT, IN_LEFT, 1);
    CHECK(S.rade.face == -1);
    step_n(&S, IN_ATTACK, 0, 1);
    while (S.rade.laugh_cool == 0 && n++ < 2 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.rade.hits == 0 && S.rade.laugh_cool > 0);
    S.players[0].b.x = FX(250);
    S.players[1].b.x = FX(450);
    n = 0;
    step_n(&S, 0, IN_LEFT, 1);
    step_n(&S, 0, IN_ATTACK, 1);
    while (S.rade.hits == 0 && n++ < 2 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.rade.hits == 1 && S.rade.phase == RADE_HURT);
    /* out again by the next spot */
    n = 0;
    while (S.rade.phase != RADE_SING && n++ < 10 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.rade.x == FX(220));
    /* twice more in the back, and she flees with the cowbell */
    for (i = 0; i < 2; i++) {
        S.rade.phase = RADE_SING;
        S.rade.face = -1;
        S.players[1].b.x = S.rade.x + FX(100);
        CHECK(rade_hit(&S, S.rade.x, FX(L.ground_y - RADE_HIT_Y), PLAYER_MAJKEN));
    }
    CHECK(S.rade.hits == RADE_HITS && S.rade.phase == RADE_GIVEN);
    n = 0;
    while (!S.cleared && n++ < 10 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.cleared && S.sounds_found == 1);
}

/* now and then she turns to listen to the forest: her back to the nearest player */
static void test_rade_listens(void)
{
    forest(1, 7);
    S.rade.listen_t = 2;
    step_n(&S, 0, 0, 2);
    CHECK(S.rade.phase == RADE_LISTEN && S.rade.face == 1 && S.rade.victim < 0);
    S.players[0].b.x = FX(200);
    CHECK(rade_hit(&S, S.rade.x, FX(L.ground_y - RADE_HIT_Y), PLAYER_LASSE) && S.rade.hits == 1);
}

/* a game saved before Skogen came between Trädgården and Tjärnen goes on where it was */
static void test_old_save(void)
{
    progress_t p, q;
    uint8_t b[PROGRESS_BYTES];
    memset(&p, 0, sizeof p);
    p.level = 2; /* Tjärnen 3-1 then */
    p.region_level = 2;
    p.night = 1000;
    progress_pack(&p, b);
    b[31] = 1; /* version 1 */
    CHECK(progress_unpack(&q, b) == 0 && q.level == first_level_of(3) && q.region_level == first_level_of(3));
    p.level = p.region_level = 1;
    progress_pack(&p, b);
    b[31] = 1;
    CHECK(progress_unpack(&q, b) == 0 && q.level == 1 && q.region_level == 1);
    progress_pack(&p, b);
    CHECK(progress_unpack(&q, b) == 0 && q.level == 1);
}

/* the computer players get through both levels */
static void test_forest_bots(void)
{
    static const bot_persona *const P[][2] = { { &BOT_EXPERIENCED, &BOT_EXPERIENCED }, { &BOT_BEGINNER, &BOT_COMPANION },
                                              { &BOT_CHILD, &BOT_COMPANION } };
    int lvl, p;
    for (lvl = 0; lvl < 2; lvl++)
        for (p = 0; p < 3; p++) {
            bot_t b[2];
            int k, n = 0, k2 = first_level_of(2) + lvl, rings = 0, has = 0;
            CHECK(level_load(&L, LEVELS[k2].data, *LEVELS[k2].size) == 0);
            game_init(&S, &L, 21 + p);
            for (k = 0; k < 2; k++) bot_init(&b[k], P[p][k], k, 21 + p);
            while (!S.cleared && !S.lost && n++ < 5 * 60 * STEPS_PER_SECOND) {
                input_t in[2];
                for (k = 0; k < 2; k++) in[k] = bot_input(&b[k], &S);
                game_step(&S, in);
                rings += said(STR_WRONG_PATH);
                has += said(STR_RADE_HAS);
            }
            printf("    2-%d %s + %s: %s after %d s, %d + %d horses, %d rings, caught %d times, %d hits\n", lvl + 1,
                   P[p][0]->name, P[p][1]->name, S.cleared ? "done" : S.lost ? "lost" : "not done", n / STEPS_PER_SECOND,
                   (int)S.players[0].horses, (int)S.players[1].horses, rings, has, (int)S.rade.hits);
            if (p == 0) CHECK(S.cleared);
        }
}

const test_case FOREST_TESTS[] = {
    { "Skogen's levels load", test_forest_levels },
    { "a path that leads wrong goes in a ring", test_wrong_path },
    { "Skogsrået draws the one who strayed", test_rade_draws },
    { "a hand frees the one she draws", test_rade_hand },
    { "steel makes her turn and flee", test_rade_steel },
    { "the meeting: only her back counts", test_rade_meeting },
    { "the meeting: she listens to the forest", test_rade_listens },
    { "an old save goes on where it was", test_old_save },
    { "the computer gets through Skogen", test_forest_bots },
    { 0, 0 }
};

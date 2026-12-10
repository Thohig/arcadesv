/* Myren (region 4): the dark, the lantern (core/bog.c), the quaking moss mats and the
   will-o'-wisps. */
#include <string.h>
#include "test.h"
#include "campaign.h"
#include "bot.h"

static level_t L;
static game_state S;

static void bog(uint32_t seed)
{
    int k = first_level_of(4), i;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, seed);
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0;
}

static int said(string_id id)
{
    int i;
    for (i = 0; i < S.event_count; i++)
        if (S.events[i].type == EV_TEXT && S.events[i].id == (int32_t)id) return 1;
    return 0;
}

static int first_mat(void)
{
    int i;
    for (i = 0; i < S.lily_count; i++)
        if (S.lilies[i].beat == LILY_SOFT) return i;
    return -1;
}

static void test_bog_level(void)
{
    int k = first_level_of(4), i, mats = 0, wisps = 0;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, 1);
    CHECK(L.region == 4 && L.background == 5 && L.kind == LEVEL_PLATFORM && LEVELS[k].page == PAGE_MYREN);
    CHECK(L.dark && S.dark && L.lantern_x == 270 && L.lantern_y == 380);
    CHECK(S.lantern_holder == -1 && S.lantern_x == FX(270) && S.lantern_y == FX(380));
    for (i = 0; i < S.lily_count; i++)
        if (S.lilies[i].beat == LILY_SOFT && S.lilies[i].depth == 0) mats++;
    for (i = 0; i < MAX_CREATURES; i++)
        if (S.creatures[i].active && S.creatures[i].type == CREATURE_WISP) wisps++;
    CHECK(mats == S.lily_count && mats >= 8);
    CHECK(wisps >= 4 && S.water_count == 4 && L.check_count == 2);
    /* after Tjärnen, and a level without dark has no lantern */
    CHECK(first_level_of(3) < first_level_of(4));
    level_load(&L, LEVELS[0].data, *LEVELS[0].size);
    game_init(&S, &L, 1);
    CHECK(!S.dark && S.lantern_holder == -2);
}

/* standing on a moss mat: it sinks, then gives way and the figure goes in; empty, it comes up */
static void test_moss_mat(void)
{
    int m, t = 0, fell = 0, under = 0;
    bog(3);
    m = first_mat();
    CHECK(m >= 0);
    S.players[0].b.x = FX(S.lilies[m].x + 35);
    S.players[0].b.y = FX(L.ground_y + WATER_BELOW);
    S.players[0].b.ground = 1;
    S.players[1].b.x = FX(100);
    step_n(&S, 0, 0, 1);
    CHECK(S.players[0].b.ground);
    while (t < 200 && !fell) {
        step_n(&S, 0, 0, 1);
        t++;
        if (S.players[0].horses < MAX_HORSES) fell = 1;
        if (S.lilies[m].depth == LILY_DEPTH) under = 1;
        if (t == 40) CHECK(S.lilies[m].depth > 2 && S.lilies[m].depth <= GUNGFLY_HOLD_DEPTH && S.players[0].b.ground);
        if (t == 40) CHECK(lily_trembles(&S, &S.lilies[m]));
    }
    /* about 1.6 s to stand on it */
    CHECK(fell && t > 60 && t < 110);
    CHECK(under);
    /* the figure is out of the water again (a horse poorer); the mat comes up */
    step_n(&S, 0, 0, 3 * STEPS_PER_SECOND);
    CHECK(S.lilies[m].depth == 0 && S.players[0].horses == MAX_HORSES - 1);
}

/* hopping on in time: a mat holds a moment, so one who keeps going gets across. The bot is the
   player here: it never waits on a mat, it only picks its hop */
static void test_moss_mat_crossing(void)
{
    bot_t a, b;
    int n = 0;
    bog(4);
    bot_init(&a, &BOT_EXPERIENCED, PLAYER_LASSE, 1);
    bot_init(&b, &BOT_EXPERIENCED, PLAYER_MAJKEN, 2);
    S.players[0].b.x = FX(S.waters[0].x0 - 60);
    S.players[1].b.x = FX(S.waters[0].x0 - 100);
    while (S.players[1].b.x < FX(S.waters[0].x1 + 40) && n++ < 1500) {
        input_t in[NUM_PLAYERS];
        in[0] = bot_input(&a, &S);
        in[1] = bot_input(&b, &S);
        game_step(&S, in);
    }
    CHECK(S.players[0].b.x >= FX(S.waters[0].x1 + 40) && S.players[1].b.x >= FX(S.waters[0].x1 + 40));
    CHECK(S.players[0].horses == MAX_HORSES && S.players[1].horses == MAX_HORSES);
}

/* the lantern: taken with empty hands, carried, set down with attack, dropped by a knock */
static void test_lantern(void)
{
    int i, keys = 0;
    bog(5);
    S.players[0].b.x = FX(250);
    S.players[1].b.x = FX(80);
    step_n(&S, IN_RIGHT, 0, 1);
    CHECK(S.lantern_holder == PLAYER_LASSE && said(STR_LANTERN_TAKEN));
    CHECK(game_hud_message(&S) == STR_LANTERN_TIP);
    step_n(&S, IN_RIGHT, 0, 30);
    CHECK(S.lantern_x == S.players[0].b.x && S.lantern_y == S.players[0].b.y);
    /* the hand holds the lantern: no key; attack sets it down where he stands */
    step_n(&S, IN_ATTACK, 0, 1);
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (S.projectiles[i].active) keys++;
    CHECK(keys == 0 && S.lantern_holder == -1 && S.lantern_x == S.players[0].b.x);
    /* Majken takes it up; a knock makes her drop it */
    S.players[0].b.x = FX(700);
    S.players[1].b.x = S.lantern_x;
    step_n(&S, 0, 0, 1);
    CHECK(S.lantern_holder == PLAYER_MAJKEN);
    player_hurt(&S, PLAYER_MAJKEN, S.players[1].b.x + FX(20));
    CHECK(S.lantern_holder == -1);
    /* not taken while hurt and blinking */
    step_n(&S, 0, 0, 2);
    CHECK(S.lantern_holder == -1);
    /* the one who set it down takes it again only after walking away from it */
    bog(7);
    S.players[0].b.x = FX(270);
    S.players[1].b.x = FX(80);
    step_n(&S, 0, 0, 1);
    CHECK(S.lantern_holder == PLAYER_LASSE);
    step_n(&S, IN_ATTACK, 0, 1);
    step_n(&S, 0, 0, 10);
    CHECK(S.lantern_holder == -1);
    step_n(&S, IN_RIGHT, 0, 20);
    step_n(&S, IN_LEFT, 0, 20);
    CHECK(S.lantern_holder == PLAYER_LASSE);
}

/* the will-o'-wisp hangs in the air in a figure eight round its place; a cone knocks it away */
static void test_wisp(void)
{
    creature_t *e = &S.creatures[0];
    fx minx = FX(9999), maxx = 0, miny = FX(9999), maxy = 0;
    int i;
    bog(6);
    e->active = 1;
    e->type = CREATURE_WISP;
    e->x = e->home_x = FX(2000);
    e->y = e->base_y = FX(290);
    e->platform = -1;
    S.players[0].b.x = FX(300);
    S.players[1].b.x = FX(200);
    for (i = 0; i < 300; i++) {
        step_n(&S, 0, 0, 1);
        if (e->x < minx) minx = e->x;
        if (e->x > maxx) maxx = e->x;
        if (e->y < miny) miny = e->y;
        if (e->y > maxy) maxy = e->y;
    }
    CHECK(maxx - minx > FX(2 * WISP_RX - 4) && maxx - minx <= FX(2 * WISP_RX) + FX_ONE);
    CHECK(maxy - miny > FX(2 * WISP_RY - 4) && maxy - miny <= FX(2 * WISP_RY) + FX_ONE);
    CHECK(CREATURE_FLIES(e) && CREATURE_DEFS[CREATURE_WISP].move == MOVE_HOVER);
    creature_stun(&S, e, STUN_FALL);
    CHECK(e->stun > 0);
}

const test_case BOG_TESTS[] = {
    { "Myren 4-1: dark, a lantern, moss mats and will-o'-wisps", test_bog_level },
    { "a moss mat sinks under a foot and gives way", test_moss_mat },
    { "a moss mat holds long enough to hop across", test_moss_mat_crossing },
    { "the lantern: taken, carried, set down, dropped", test_lantern },
    { "the will-o'-wisp hovers in a figure eight", test_wisp },
    { 0, 0 }
};

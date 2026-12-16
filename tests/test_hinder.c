/* The platform game's obstacles (core/hinder.c): väsen landed on, fly agarics, pits, moving and
   falling logs, seesaws, nest boxes, rolling stones, falling cones and burrows. */
#include <string.h>
#include "test.h"

static level_t L;
static game_state S;

static void start(void)
{
    game_init(&S, &L, 7);
    S.moss.b.x = FX(3500);
}

/* both players out of the way except `who`, placed at x on the ground */
static player_t *alone(int who, int x)
{
    player_t *p = &S.players[who];
    S.players[1 - who].b.x = FX(150);
    p->b.x = FX(x);
    p->b.y = FX(L.ground_y);
    p->b.vx = p->b.vy = 0;
    p->b.ground = 1;
    return p;
}

static input_t keys_of(int who, input_t k, input_t *other) { *other = 0; return who == 0 ? k : 0; }

static void step_one(int who, input_t k, int n)
{
    input_t o;
    input_t mine = keys_of(who, k, &o);
    if (who == 0) step_n(&S, mine, 0, n);
    else step_n(&S, 0, k, n);
}

static double rise_of(int who, input_t k, int steps)
{
    fx top = S.players[who].b.y;
    int i;
    for (i = 0; i < steps; i++) {
        step_one(who, k, 1);
        if (S.players[who].b.y < top) top = S.players[who].b.y;
    }
    return px(FX(L.ground_y) - top);
}

static void test_stomp(void)
{
    player_t *p;
    creature_t *e;
    flat_level(&L);
    start();
    e = add_creature(&S, CREATURE_VITTRA, 600, 380, -1);
    p = alone(0, 600);
    p->b.y = FX(380 - 40);
    p->b.vy = VEL(150);
    p->b.ground = 0;
    step_n(&S, 0, 0, 4);
    CHECK(e->stun > 0 && p->b.vy < 0 && p->horses == MAX_HORSES);
    CHECK(S.hinder_tips & HTIP_STOMP);
    /* a belly flop onto it is a stomp too: the bounce is no flop, and lands with no shockwave */
    {
        int i, wave = 0;
        start();
        e = add_creature(&S, CREATURE_VITTRA, 600, 380, -1);
        p = alone(0, 600);
        p->b.y = FX(380 - 40);
        p->b.vy = VEL(150);
        p->b.ground = 0;
        p->pound = 1;
        step_n(&S, 0, 0, 4);
        CHECK(e->stun > 0 && p->b.vy < 0 && !p->pound);
        e->active = 0; /* down on the ground, not on it again */
        for (i = 0; i < 80 && !p->b.ground; i++) {
            int k;
            step_n(&S, 0, 0, 1);
            for (k = 0; k < S.event_count; k++) wave |= S.events[k].type == EV_SHOCKWAVE;
        }
        CHECK(p->b.ground && !wave);
    }
    /* held jump bounces higher */
    {
        double low, high;
        start();
        e = add_creature(&S, CREATURE_VITTRA, 600, 380, -1);
        p = alone(0, 600);
        p->b.y = FX(380 - 40);
        p->b.vy = VEL(150);
        p->b.ground = 0;
        low = rise_of(0, 0, 40);
        start();
        e = add_creature(&S, CREATURE_VITTRA, 600, 380, -1);
        p = alone(0, 600);
        p->b.y = FX(380 - 40);
        p->b.vy = VEL(150);
        p->b.ground = 0;
        p->prev_input = IN_JUMP;
        high = rise_of(0, IN_JUMP, 40);
        printf("    bounce off a vittra: %.0f px, with jump held %.0f px\n", low, high);
        CHECK(high > low + 30 && low > 40);
    }
    /* from the side it still hurts */
    start();
    e = add_creature(&S, CREATURE_VITTRA, 600, 380, -1);
    p = alone(1, 560);
    step_n(&S, 0, IN_RIGHT, 40);
    CHECK(p->horses == MAX_HORSES - 1 && e->stun <= 0);
}

static void test_mushroom(void)
{
    double low, high;
    flat_level(&L);
    L.mush_count = 1;
    L.mush_x[0] = 600;
    L.mush_y[0] = 380;
    start();
    alone(0, 600)->b.y = FX(380 - 60);
    S.players[0].b.ground = 0;
    low = rise_of(0, 0, 60);
    start();
    alone(0, 600)->b.y = FX(380 - 60);
    S.players[0].b.ground = 0;
    high = rise_of(0, IN_JUMP, 60);
    printf("    the fly agaric throws Lasse %.0f px up, %.0f px with jump held\n", low, high);
    CHECK(low > 150 && high > low + 40);
    /* Mosslurven walks past it */
    start();
    S.moss.b.x = FX(560);
    S.moss.b.y = FX(380);
    S.moss.b.ground = 1;
    body_step(&S, &S.moss.b, 1, 0);
    CHECK(!S.moss.b.spring);
}

static void test_pit(void)
{
    player_t *p;
    int i, fell = 0;
    flat_level(&L);
    L.pit_count = 1;
    L.pit_x0[0] = 600;
    L.pit_x1[0] = 690;
    start();
    p = alone(1, 500);
    S.players[0].b.x = FX(300);
    for (i = 0; i < 80; i++) {
        step_n(&S, 0, IN_RIGHT, 1);
        if (p->bubble) fell = 1;
    }
    CHECK(fell && p->horses == MAX_HORSES - 1);
    step_n(&S, 0, 0, 200);
    CHECK(!p->bubble && fx_abs(p->b.x - S.players[0].b.x) < FX(80)); /* back with the other */
    /* a running jump clears it */
    start();
    p = alone(1, 420);
    S.players[0].b.x = FX(300);
    step_n(&S, 0, IN_RIGHT, 45);
    for (i = 0; i < 60 && p->b.x < FX(720); i++) step_n(&S, 0, (input_t)(IN_RIGHT | (p->b.x > FX(585) ? IN_JUMP : 0)), 1);
    CHECK(p->horses == MAX_HORSES && p->b.x >= FX(700) && !p->bubble);
    /* nobody to float to: back on the edge */
    start();
    p = alone(1, 640);
    S.players[0].b.x = FX(650);
    S.players[0].b.ground = 0;
    p->b.ground = 0;
    step_n(&S, 0, 0, 80);
    CHECK(S.players[0].b.x < FX(600) && !S.players[0].bubble && pit_at(&S, S.players[1].b.x) < 0); /* out, and the other back with him */
    /* Mosslurven leaps them */
    start();
    S.moss.b.x = FX(560);
    S.moss.b.y = FX(380);
    for (i = 0; i < 120; i++) {
        body_step(&S, &S.moss.b, 1, S.moss.b.ground && pit_at(&S, S.moss.b.x + FX(24)) >= 0);
        CHECK(S.moss.b.y <= FX(380));
    }
    /* a stone pushed or dropped into it goes down and lies where the map laid it again */
    start();
    S.stone_count = 1;
    memset(&S.stones[0], 0, sizeof S.stones[0]);
    S.stones[0].holder = -1;
    S.stones[0].home_x = FX(300);
    S.stones[0].home_y = FX(380);
    S.stones[0].x = FX(645);
    S.stones[0].y = FX(380);
    S.stones[0].ground = 1;
    step_n(&S, 0, 0, 60);
    CHECK(S.stones[0].x == FX(300) && S.stones[0].y == FX(380) && S.stones[0].ground);
    /* back from catching one's breath, behind the other who stands past a pit: not in the pit */
    start();
    p = alone(1, 200);
    S.players[0].b.x = FX(700);
    S.players[0].b.dir = 1;
    p->resting = 1;
    p->horses = 0;
    step_n(&S, 0, 0, 60);
    CHECK(!p->resting && !p->bubble && p->horses == MAX_HORSES && pit_at(&S, p->b.x) < 0 && p->b.y == FX(380));
    /* a vittra turns at the edge */
    start();
    {
        creature_t *e = add_creature(&S, CREATURE_VITTRA, 590, 380, -1);
        e->dir = 1;
        step_n(&S, 0, 0, 200);
        CHECK(pit_at(&S, e->x) < 0);
    }
}

static void test_moving_log(void)
{
    player_t *p;
    flat_level(&L);
    L.platform_count = 1;
    L.platforms[0].x = 500;
    L.platforms[0].y = 300;
    L.platforms[0].w = 100;
    L.mover_count = 1;
    L.movers[0].plat = 0;
    L.movers[0].kind = MOVER_X;
    L.movers[0].range = 120;
    L.movers[0].period = 100;
    start();
    CHECK(S.log_count == 1 && S.mover_count == 1);
    p = alone(0, 520);
    p->b.y = FX(300);
    step_n(&S, 0, 0, 50);
    CHECK(S.platforms[0].x == 620 && p->b.y == FX(300) && fx_abs(p->b.x - FX(640)) < FX(2));
    step_n(&S, 0, 0, 50);
    CHECK(S.platforms[0].x == 500);
    /* up and down */
    L.movers[0].kind = MOVER_Y;
    L.movers[0].range = -80;
    start();
    p = alone(0, 520);
    p->b.y = FX(300);
    step_n(&S, 0, 0, 50);
    CHECK(S.platforms[0].y == 220 && p->b.y == FX(220) && p->b.ground);
}

static void test_falling_log(void)
{
    player_t *p;
    int i;
    flat_level(&L);
    L.platform_count = 1;
    L.platforms[0].x = 500;
    L.platforms[0].y = 300;
    L.platforms[0].w = 100;
    L.mover_count = 1;
    L.movers[0].plat = 0;
    L.movers[0].kind = MOVER_FALL;
    start();
    p = alone(0, 540);
    p->b.y = FX(300);
    step_n(&S, 0, 0, 2);
    CHECK(S.movers[0].phase == FALL_SHAKING && S.platforms[0].y == 300);
    step_n(&S, 0, 0, FALL_SHAKE + 10);
    CHECK(S.movers[0].phase == FALL_FALLING && S.platforms[0].y > 300);
    for (i = 0; i < 100 && S.movers[0].phase != FALL_GONE_; i++) step_n(&S, 0, 0, 1);
    CHECK(S.movers[0].phase == FALL_GONE_ && p->b.y == FX(380)); /* down on the ground */
    step_n(&S, 0, 0, FALL_BACK);
    CHECK(S.movers[0].phase == FALL_STILL && S.platforms[0].y == 300);
}

static void test_seesaw(void)
{
    player_t *m, *l;
    double up;
    flat_level(&L);
    L.seesaw_count = 1;
    L.seesaws[0].x = 500;
    L.seesaws[0].y = 340;
    L.seesaws[0].w = 160;
    start();
    CHECK(S.platform_count == 2 && S.platforms[0].y == 340 + SEESAW_DROP && S.platforms[1].y == 340 - SEESAW_DROP);
    /* Majken on the low (left) half; Lasse comes down hard on the high one */
    m = &S.players[1];
    l = &S.players[0];
    m->b.x = FX(530);
    m->b.y = FX(340 + SEESAW_DROP);
    m->b.ground = 1;
    l->b.x = FX(630);
    l->b.y = FX(200);
    l->b.ground = 0;
    l->b.vy = 0;
    {
        fx top = m->b.y, tilt = 0;
        int i;
        for (i = 0; i < 120; i++) {
            step_n(&S, 0, 0, 1);
            if (m->b.y < top) {
                top = m->b.y;
                tilt = S.seesaws[0].tilt;
            }
        }
        up = px(FX(340 + SEESAW_DROP) - top);
        CHECK(tilt == -FX_ONE);
        /* and coming down hard on what is now the high half, she throws him */
        CHECK(S.seesaws[0].tilt > 0 && l->b.y < FX(340 - SEESAW_DROP));
    }
    printf("    the seesaw throws Majken %.0f px up\n", up);
    CHECK(up > 200);
}

static void test_nest(void)
{
    player_t *p;
    int i, n = 0;
    flat_level(&L);
    L.nest_count = 1;
    L.nests[0].x = 600;
    L.nests[0].y = 380 - 140;
    L.nests[0].gives = NEST_BERRIES;
    start();
    CHECK(S.nest_count == 1 && S.platform_count == 1 && S.platforms[0].y == 380 - 140 - NEST_H);
    p = alone(0, 600);
    step_n(&S, IN_JUMP, 0, 1);
    step_n(&S, 0, 0, 40);
    for (i = 0; i < MAX_PICKUPS; i++) n += S.pickups[i].active && S.pickups[i].kind == PICKUP_BERRY;
    CHECK(S.nests[0].used && n == NEST_BERRY_COUNT && p->b.y == FX(380));
    /* its top carries */
    p->b.y = FX(380 - 200);
    p->b.ground = 0;
    step_n(&S, 0, 0, 40);
    CHECK(p->b.y == FX(380 - 140 - NEST_H) && p->b.ground);
}

static void test_rollers(void)
{
    player_t *p;
    int i, hurt = 0;
    flat_level(&L);
    L.roller_count = 1;
    L.roller_x[0] = 1100;
    L.roller_every[0] = 3 * STEPS_PER_SECOND;
    start();
    p = alone(1, 700);
    for (i = 0; i < 6 * STEPS_PER_SECOND && !hurt; i++) {
        step_n(&S, 0, 0, 1);
        if (p->horses < MAX_HORSES) hurt = 1;
    }
    CHECK(hurt);
    /* jumping over it */
    start();
    p = alone(1, 700);
    for (i = 0; i < 8 * STEPS_PER_SECOND; i++) {
        int near = S.rollers[0].on && S.rollers[0].rx - p->b.x < FX(70) && S.rollers[0].rx > p->b.x;
        step_n(&S, 0, near ? IN_JUMP : 0, 1);
    }
    CHECK(p->horses == MAX_HORSES);
    /* Lasse facing it stands his ground, and it breaks */
    start();
    p = alone(0, 700);
    p->b.dir = 1;
    for (i = 0; i < 6 * STEPS_PER_SECOND; i++) step_n(&S, 0, 0, 1);
    CHECK(p->horses == MAX_HORSES);
    /* the key breaks one: the next comes after `every`, as after any other stone */
    start();
    p = alone(1, 700);
    for (i = 0; i < 6 * STEPS_PER_SECOND && !S.rollers[0].on; i++) step_n(&S, 0, 0, 1);
    CHECK(S.rollers[0].on);
    CHECK(rollers_key(&S, S.rollers[0].rx, S.rollers[0].ry - FX(ROLL_R)) == 1);
    step_n(&S, 0, 0, 1);
    CHECK(!S.rollers[0].on && S.rollers[0].t >= S.rollers[0].every - 1);
}

static void test_pine(void)
{
    player_t *p;
    flat_level(&L);
    L.pine_count = 1;
    L.pine_x[0] = 600;
    L.pine_y[0] = 200;
    start();
    p = alone(1, 600);
    step_n(&S, 0, 0, 1);
    CHECK(S.pines[0].phase == PINE_SHAKING);
    step_n(&S, 0, 0, PINE_SHAKE + 30);
    CHECK(p->horses == MAX_HORSES - 1 && S.pines[0].phase == PINE_LYING);
    step_n(&S, 0, 0, PINE_LIE + PINE_GROW + 2);
    CHECK(S.pines[0].phase == PINE_HANG || S.pines[0].phase == PINE_SHAKING);
    /* walking on under it in time */
    start();
    p = alone(1, 560);
    step_n(&S, 0, IN_RIGHT, 60);
    CHECK(p->horses == MAX_HORSES && S.pines[0].phase >= PINE_FALLING);
}

static void test_burrow(void)
{
    player_t *m;
    int i, n = 0, hidden = 0;
    flat_level(&L);
    L.burrow_count = 1;
    L.burrow_x0[0] = 600;
    L.burrow_x1[0] = 1000;
    L.burrow_berries[0] = 3;
    start();
    m = alone(1, 605);
    step_n(&S, 0, IN_DOWN, 1);
    CHECK(m->burrow == 1);
    for (i = 0; i < 200 && (m->burrow || !m->b.ground); i++) {
        step_n(&S, 0, 0, 1);
        if (m->burrow) hidden++;
    }
    for (i = 0; i < MAX_PICKUPS; i++) n += S.pickups[i].active;
    CHECK(!m->burrow && fx_abs(m->b.x - FX(1000)) < FX(20) && n == 3 && S.burrow_looted[0] && hidden > 40);
    /* Lasse is too big */
    start();
    alone(0, 605);
    step_n(&S, IN_DOWN, 0, 1);
    CHECK(!S.players[0].burrow);
    /* Majken with Stina on her shoulders does not go down */
    start();
    S.players[0].b.type = CHAR_MAJKEN;
    S.players[1].b.type = CHAR_STINA;
    m = alone(0, 605);
    S.players[1].b = m->b;
    S.players[1].riding = 1;
    step_n(&S, IN_DOWN, 0, 1);
    CHECK(!m->burrow);
}

/* a pit fall right behind the other, who stands just past it: not let go over the pit again */
static void test_pit_no_loop(void)
{
    player_t *p;
    flat_level(&L);
    L.pit_count = 1;
    L.pit_x0[0] = 600;
    L.pit_x1[0] = 660;
    start();
    p = alone(1, 630);
    S.players[0].b.x = FX(670);
    S.players[0].b.dir = 1;
    p->b.ground = 0;
    step_n(&S, 0, 0, 300);
    CHECK(p->horses == MAX_HORSES - 1 && !p->bubble && pit_at(&S, p->b.x) < 0);
}

static void test_dream_clears(void)
{
    flat_level(&L);
    L.pit_count = L.mush_count = L.roller_count = 1;
    L.pit_x0[0] = 500;
    L.pit_x1[0] = 560;
    L.shelf_count = 1; /* a split way's shelf: no plates or gates in the dream, so no shelf either */
    L.shelves[0].x = 900;
    L.shelves[0].w = 400;
    level_mirror(&L);
    CHECK(L.pit_count == 0 && L.mush_count == 0 && L.roller_count == 0 && L.shelf_count == 0);
}

const test_case HINDER_TESTS[] = {
    { "landing on a väsen puts it to sleep and bounces", test_stomp },
    { "a fly agaric throws one up", test_mushroom },
    { "a pit: in a bubble back to the other", test_pit },
    { "a moving log carries", test_moving_log },
    { "a rotten log falls and comes back", test_falling_log },
    { "the seesaw throws", test_seesaw },
    { "a nest box bumped from below", test_nest },
    { "rolling stones", test_rollers },
    { "a cone falls", test_pine },
    { "a burrow", test_burrow },
    { "a pit fall does not loop", test_pit_no_loop },
    { "the dream has no obstacles", test_dream_clears },
    { 0, 0 }
};

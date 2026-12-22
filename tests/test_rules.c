/* Attacks, creatures, lives, pickups and Mosslurven. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "test.h"
#include "campaign.h"

static game_state S;
static level_t LV;

static void fresh(void)
{
    flat_level(&LV);
    game_init(&S, &LV, 1);
}

static projectile_t *find_proj(int type)
{
    int i;
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (S.projectiles[i].active && S.projectiles[i].type == type) return &S.projectiles[i];
    return 0;
}

static int had_event(int type, int id)
{
    int i;
    for (i = 0; i < S.event_count; i++)
        if (S.events[i].type == type && S.events[i].id == id) return 1;
    return 0;
}

/* ---------------------------------------------------------------- Lasse */

/* The key is swung close in front (närkamp, docs/FIGURER.md): it stays by his hand, reaches
   KEY_REACH ahead and is gone after the swing; another swing waits for that. */
static void test_key_swing(void)
{
    projectile_t *k;
    double start_x, far = 0;
    int i, second_blocked = 0;
    fresh();
    start_x = px(S.players[0].b.x);
    step_n(&S, IN_ATTACK, 0, 1);
    k = find_proj(PROJ_KEY);
    CHECK(k != 0);
    if (!k) return;
    CHECK(S.players[0].attack > 0);
    for (i = 1; i < 100 && k->active; i++) {
        step_n(&S, i == 5 ? IN_ATTACK : 0, 0, 1);
        if (i == 5) second_blocked = count_projectiles(&S, PROJ_KEY) == 1;
        if (k->active && px(k->x) - start_x > far) far = px(k->x) - start_x;
    }
    CHECK(second_blocked);
    CHECK(!k->active);
    CHECK(far > KEY_REACH - 8 && far <= KEY_REACH); /* (its last step ends the swing) */
    CHECK(i <= KEY_SWING_TICKS + 2);
    step_n(&S, 0, 0, 20);
    step_n(&S, IN_ATTACK, 0, 1);
    CHECK(count_projectiles(&S, PROJ_KEY) == 1);
}

/* the swing goes with him when he walks */
static void test_key_goes_with_him(void)
{
    projectile_t *k;
    int i, near = 1;
    fresh();
    step_n(&S, IN_ATTACK, 0, 1);
    k = find_proj(PROJ_KEY);
    for (i = 0; i < 10 && k && k->active; i++) {
        step_n(&S, IN_LEFT, 0, 1);
        if (k->active && fx_abs(k->x - S.players[0].b.x) > FX(KEY_REACH + 1)) near = 0;
    }
    CHECK(k != 0 && near);
}

/* what is close in front of him is scared off, a low crow too; what is further off is not */
static void test_key_scares_creatures(void)
{
    creature_t *near, *crow, *far;
    int x;
    fresh();
    x = (int)px(S.players[0].b.x);
    near = add_creature(&S, CREATURE_VITTRA, x + 50, LV.ground_y, -1);
    crow = add_creature(&S, CREATURE_CROW, x + 40, LV.ground_y - 80, -1);
    crow->t = 0;
    far = add_creature(&S, CREATURE_VITTRA, x + 150, LV.ground_y, -1);
    step_n(&S, IN_ATTACK, 0, 1);
    step_n(&S, 0, 0, 20);
    CHECK(near->gone && crow->gone);
    CHECK(!far->gone);
}

static void test_belly_flop(void)
{
    creature_t *near, *far;
    int i, landed = 0;
    fresh();
    near = add_creature(&S, CREATURE_VITTRA, 330, 380, -1);
    far = add_creature(&S, CREATURE_VITTRA, 400, 380, -1);
    step_n(&S, IN_JUMP, 0, 1);
    step_n(&S, 0, 0, 8);
    step_n(&S, IN_DOWN, 0, 1);
    CHECK(S.players[0].pound);
    CHECK_NEAR(px_per_s(S.players[0].b.vy), 760, 0.5);
    for (i = 0; i < 40 && !landed; i++) {
        step_n(&S, 0, 0, 1);
        if (had_event(EV_SHOCKWAVE, 0)) landed = 1;
    }
    CHECK(landed);
    CHECK(!S.players[0].pound);
    /* Within 150 px the creature falls over; further away nothing happens. */
    CHECK(near->stun_kind == STUN_FALL && near->stun > 0);
    CHECK(far->stun == 0);
}

static void test_pocket_watch(void)
{
    creature_t *e;
    fx ex, mx;
    int night;
    fresh();
    S.moss.b.x = FX(500); /* close enough that he would move */
    e = add_creature(&S, CREATURE_VITTRA, 1000, 380, -1);
    night = S.night;
    step_n(&S, IN_DOWN, 0, 1);
    step_n(&S, IN_DOWN | IN_ATTACK, 0, 1);
    CHECK(S.freeze > 0);
    CHECK(S.night - night < NIGHT_PERCENT(1)); /* nothing at once: the hands race while it holds */
    ex = e->x;
    mx = S.moss.b.x;
    step_n(&S, 0, IN_RIGHT, 100);
    CHECK(e->x == ex);
    CHECK(S.moss.b.x == mx);
    CHECK(S.players[1].b.x > FX(150)); /* the players keep moving */
    step_n(&S, 0, 0, 60);
    CHECK(S.freeze == 0);
    CHECK(e->x != ex);
    CHECK(S.night - night >= NIGHT_PERCENT(WATCH_NIGHT_COST - 1)); /* about 6 % more than the steps */
}

/* Five kinds of flowers in a level open the region's bonus level; all seven still give the
   horses back */
static void test_five_flowers(void)
{
    int i, said = 0;
    fresh();
    S.flowers = 0x0F; /* four kinds */
    drop_flower(&S, S.players[0].b.x);
    for (i = 0; i < 20 && !S.bouquet; i++) {
        step_n(&S, 0, 0, 1);
        said |= had_event(EV_TEXT, STR_BONUS_FLOWERS);
    }
    CHECK(S.bouquet && said);
    CHECK(S.flowers != (1 << FLOWER_KINDS) - 1);
}

/* While the watch holds him, the one who reaches him takes a sound from his sack: once. */
static void test_pocket_watch_grab(void)
{
    int i, grabs = 0;
    fresh();
    S.players[1].b.x = FX(300);
    S.moss.b.x = FX(500);
    step_n(&S, IN_DOWN, 0, 1);
    step_n(&S, IN_DOWN | IN_ATTACK, 0, 1);
    CHECK(S.freeze > 0);
    for (i = 0; i < 120 && S.freeze > 0; i++) {
        step_n(&S, 0, IN_RIGHT, 1);
        if (had_event(EV_TEXT, STR_WATCH_GRAB)) grabs++;
    }
    CHECK(grabs == 1);
    CHECK(S.sound_items[0].active || S.sounds_found == 1);
    CHECK(S.moss.drop_cool > 0); /* his own "Nästan!" drops nothing right after */
}

/* ---------------------------------------------------------------- Majken */

static void test_slingshot_max_three(void)
{
    int i, most = 0;
    fresh();
    for (i = 0; i < 100; i++) {
        step_n(&S, 0, (i & 1) ? IN_ATTACK : 0, 1);
        if (count_projectiles(&S, PROJ_CONE) > most) most = count_projectiles(&S, PROJ_CONE);
    }
    CHECK(most >= 2);
    CHECK(most <= CONE_MAX);
}

static void test_slingshot_knocks_over(void)
{
    creature_t *e;
    fresh();
    /* Cones leave the hand 48 px up and drop to vittra height about 330 px away. */
    e = add_creature(&S, CREATURE_VITTRA, 465, 380, -1);
    e->stun = 1000; /* keep it from walking away during the test */
    S.players[1].b.x = FX(130);
    step_n(&S, 0, IN_ATTACK, 1);
    e->stun = 0;
    step_n(&S, 0, 0, 40);
    CHECK(e->stun_kind == STUN_FALL);
    CHECK(!e->gone);
}

static void test_dandelion_sleep(void)
{
    creature_t *e;
    fresh();
    e = add_creature(&S, CREATURE_VITTRA, 160, 380, -1);
    step_n(&S, 0, IN_DOWN, 1);
    step_n(&S, 0, IN_DOWN | IN_ATTACK, 1);
    CHECK(count_projectiles(&S, PROJ_SEED) == SEED_COUNT);
    step_n(&S, 0, 0, 30);
    CHECK(e->stun_kind == STUN_SLEEP);
    CHECK(e->stun > STUN_FALL_TICKS); /* 3.5 s, longer than falling over */
}

static void test_slide_tackle(void)
{
    creature_t *e;
    fresh();
    S.players[0].b.x = FX(50);
    step_n(&S, 0, IN_RIGHT, 40); /* run */
    e = add_creature(&S, CREATURE_VITTRA, FX_INT(S.players[1].b.x) + 60, 380, -1);
    step_n(&S, 0, IN_RIGHT | IN_DOWN, 1);
    CHECK(S.players[1].slide > 0);
    step_n(&S, 0, IN_RIGHT, 20);
    CHECK(e->gone);
    CHECK(S.players[1].horses == MAX_HORSES);

    /* Standing still, down does not slide. */
    fresh();
    step_n(&S, 0, IN_DOWN, 1);
    CHECK(S.players[1].slide == 0);
}

/* ---------------------------------------------------------------- creatures and lives */

static void test_touch_costs_a_horse(void)
{
    fx x0;
    fresh();
    S.players[0].b.x = FX(1000);
    x0 = S.players[1].b.x;
    add_creature(&S, CREATURE_VITTRA, FX_INT(x0) + 5, 380, -1);
    step_n(&S, 0, 0, 1);
    CHECK(S.players[1].horses == MAX_HORSES - 1);
    CHECK(S.players[1].hurt > 0);
    CHECK(S.players[1].b.vx < 0); /* pushed back, away from the creature */
    step_n(&S, 0, 0, 10);
    CHECK(S.players[1].horses == MAX_HORSES - 1); /* no double hit while blinking */
}

static void test_out_of_horses(void)
{
    fresh();
    S.players[0].b.x = FX(1000);
    S.players[1].horses = 1;
    S.flowers = (1 << FLOWER_BLAKLOCKA) | (1 << FLOWER_RODKLOVER);
    add_creature(&S, CREATURE_VITTRA, 105, 380, -1);
    step_n(&S, 0, 0, 1);
    CHECK(S.players[1].resting > 0); /* catches her breath, out of the game */
    CHECK(S.flowers == (1 << FLOWER_BLAKLOCKA) || S.flowers == (1 << FLOWER_RODKLOVER));
    step_n(&S, 0, 0, REST_TICKS);
    CHECK(!S.players[1].resting);
    CHECK(S.players[1].horses == MAX_HORSES);
    CHECK(fx_abs(S.players[1].b.x - S.players[0].b.x) <= FX(RESPAWN_OFFSET)); /* next to Lasse */
    CHECK(!S.lost);
}

/* Lasse on the ground knocks over a creature that walks into him from in front; from behind it
   hits him */
static void test_lasse_blocks(void)
{
    creature_t *e;
    int h;
    fresh();
    h = S.players[0].horses;
    S.players[0].b.dir = 1;
    e = add_creature(&S, CREATURE_VITTRA, (int)px(S.players[0].b.x) + 10, 380, -1);
    step_n(&S, 0, 0, 1);
    CHECK(e->stun > 0 && S.players[0].horses == h && S.players[0].hurt == 0);
    fresh();
    S.players[0].b.dir = -1;
    e = add_creature(&S, CREATURE_VITTRA, (int)px(S.players[0].b.x) + 10, 380, -1);
    step_n(&S, 0, 0, 1);
    CHECK(S.players[0].horses == h - 1);
}

static void test_both_out_of_horses(void)
{
    fresh();
    S.players[0].b.x = FX(1000);
    S.players[1].horses = 1;
    add_creature(&S, CREATURE_VITTRA, 105, 380, -1);
    step_n(&S, 0, 0, 1);
    CHECK(S.players[1].resting > 0);
    S.players[0].horses = 1;
    S.players[0].b.dir = -1; /* (facing it he would knock it over) */
    add_creature(&S, CREATURE_VITTRA, 1005, 380, -1);
    step_n(&S, 0, 0, 1);
    CHECK(S.lost);
    CHECK(had_event(EV_LOST, 0));
}

static void test_frozen_or_stunned_creatures_are_harmless(void)
{
    creature_t *e;
    fresh();
    e = add_creature(&S, CREATURE_VITTRA, 105, 380, -1);
    creature_stun(&S, e, STUN_SLEEP);
    step_n(&S, 0, 0, 5);
    CHECK(S.players[1].horses == MAX_HORSES);
}

static void test_creature_movement(void)
{
    creature_t *v, *f, *c;
    fx cy = 0, lo = FX(1000), hi = 0;
    int i, hopped = 0;
    fresh();
    S.players[0].b.x = S.players[1].b.x = FX(50);
    v = add_creature(&S, CREATURE_VITTRA, 2000, 380, -1);
    f = add_creature(&S, CREATURE_FROG, 2500, 380, -1);
    c = add_creature(&S, CREATURE_CROW, 1500, 250, -1);
    for (i = 0; i < 1000; i++) {
        step_n(&S, 0, 0, 1);
        if (f->y < FX(370)) hopped = 1;
        if (c->y < lo) lo = c->y;
        if (c->y > hi) hi = c->y;
        cy = c->y;
    }
    (void)cy;
    CHECK(fx_abs(v->x - FX(2000)) <= FX(VITTRA_GROUND_RANGE + 2));
    CHECK(hopped);
    CHECK(fx_abs(f->x - FX(2500)) < FX(FROG_RANGE + 60));
    CHECK_NEAR(px(hi - lo), 2 * CROW_AMPLITUDE, 1.0);
}

static void test_vittra_stays_on_its_log(void)
{
    creature_t *e;
    int i, ok = 1;
    flat_level(&LV);
    LV.platform_count = 1;
    LV.platforms[0].x = 1000;
    LV.platforms[0].y = 300;
    LV.platforms[0].w = 160;
    game_init(&S, &LV, 1);
    e = add_creature(&S, CREATURE_VITTRA, 1080, 300, 0);
    for (i = 0; i < 1000; i++) {
        step_n(&S, 0, 0, 1);
        if (e->x < FX(1000) || e->x > FX(1160)) ok = 0;
    }
    CHECK(ok);
}

/* ---------------------------------------------------------------- pickups */

static void test_berry(void)
{
    pickup_t *b;
    fresh();
    S.players[1].horses = 2;
    b = add_pickup(&S, PICKUP_BERRY, 0, 110, 380);
    step_n(&S, 0, 0, 1);
    CHECK(S.players[1].horses == 3);
    CHECK(!b->active);
    /* A full player still takes it: the horse goes to the other one, who lost one, */
    S.players[0].horses = 2;
    b = add_pickup(&S, PICKUP_BERRY, 0, 110, 380);
    step_n(&S, 0, 0, 1);
    CHECK(!b->active && S.players[0].horses == 3 && S.players[1].horses == 3);
    /* or, both full, it is kept as a spare horse, */
    S.spare = 0;
    b = add_pickup(&S, PICKUP_BERRY, 0, 110, 380);
    step_n(&S, 0, 0, 1);
    CHECK(!b->active && S.spare == 1 && had_event(EV_TEXT, STR_BERRY_SPARE));
    /* or, the spares full too, only eaten: never left lying out of reach */
    S.spare = BONUS_SPARE_MAX;
    b = add_pickup(&S, PICKUP_BERRY, 0, 110, 380);
    step_n(&S, 0, 0, 1);
    CHECK(!b->active && S.spare == BONUS_SPARE_MAX && had_event(EV_TEXT, STR_BERRY_FULL));
}

/* A creature shot down does not get up under someone's feet: one can walk past it, and it gets
   up when nobody is there. */
static void test_stunned_stays_down(void)
{
    creature_t *e;
    int h;
    fresh();
    h = S.players[0].horses;
    S.players[0].b.dir = -1; /* (not standing his ground: that would knock it over) */
    e = add_creature(&S, CREATURE_VITTRA, (int)px(S.players[0].b.x) + 4, 380, -1);
    creature_stun(&S, e, STUN_FALL);
    CHECK(e->stun == STUN_FALL_TICKS);
    step_n(&S, 0, 0, STUN_FALL_TICKS + STEPS_PER_SECOND);
    CHECK(e->stun == 1 && S.players[0].horses == h && S.players[0].hurt == 0);
    e->x = FX(2000);
    e->vx = 0;
    step_n(&S, 0, 0, 1);
    CHECK(e->stun == 0 && e->stun_kind == STUN_NONE);
}

static void test_seven_flowers(void)
{
    int f;
    fresh();
    S.players[0].horses = 1;
    S.players[1].horses = 2;
    for (f = 0; f < FLOWER_KINDS - 1; f++) {
        add_pickup(&S, PICKUP_FLOWER, f, 100, 380);
        step_n(&S, 0, 0, 1);
    }
    CHECK(S.flowers == (1 << (FLOWER_KINDS - 1)) - 1);
    CHECK(S.players[0].horses == 1);
    add_pickup(&S, PICKUP_FLOWER, FLOWER_KINDS - 1, 100, 380);
    step_n(&S, 0, 0, 1);
    CHECK(S.players[0].horses == MAX_HORSES);
    CHECK(S.players[1].horses == MAX_HORSES);
    CHECK(S.flowers == 0);
}

/* ---------------------------------------------------------------- Mosslurven */

static void test_moss_waits(void)
{
    load_tjarnen(&LV);
    game_init(&S, &LV, 5);
    step_n(&S, 0, 0, 10 * STEPS_PER_SECOND);
    /* The players stand at 80 and 140: he walks to about 300 px ahead and waits. */
    CHECK(px(S.moss.b.x) - 140 > MOSS_FAR);
    CHECK(px(S.moss.b.x) - 140 < MOSS_FAR + 20);
    CHECK(S.moss.wait > 0);
}

/* Waiting a while, he crouches down in the moss and peeks out; the great tit pips; when the
   players come on, he is up and away. */
static void test_moss_hides(void)
{
    int i, pips = 0;
    load_tjarnen(&LV);
    game_init(&S, &LV, 5);
    for (i = 0; i < 10 * STEPS_PER_SECOND; i++) {
        step_n(&S, 0, 0, 1);
        if (had_event(EV_TEXT, STR_PIP)) pips++;
    }
    CHECK(S.moss.hide > MOSS_HIDE_IN);
    CHECK(S.moss.b.dir == -1); /* peeking back at them */
    CHECK(pips >= 2);
    for (i = 0; i < 5 * STEPS_PER_SECOND && S.moss.hide; i++) step_n(&S, IN_RIGHT, IN_RIGHT, 1);
    CHECK(!S.moss.hide);
    step_n(&S, IN_RIGHT, IN_RIGHT, STEPS_PER_SECOND);
    CHECK(S.moss.b.dir == 1 && S.moss.b.vx > 0);
}

static void test_moss_almost(void)
{
    int i, almost = 0;
    fresh();
    S.players[0].b.x = FX(1000);
    S.moss.b.x = FX(1060); /* a player has come within 70 px */
    step_n(&S, 0, 0, 1);
    CHECK(had_event(EV_TEXT, STR_ALMOST));
    CHECK(S.moss.slip > 0);
    CHECK(px_per_s(S.moss.b.vx) > MOSS_RUN);
    step_n(&S, 0, 0, 30);
    CHECK(S.sound_items[0].active || S.sounds_found == 1); /* he dropped a stolen sound */

    /* In a chase at full speed it happens at the end of the level, where he waits: the
       near-capture. */
    fresh();
    S.moss.b.x = FX(400);
    for (i = 0; i < 150 * STEPS_PER_SECOND && !almost; i++) {
        step_n(&S, IN_RIGHT, IN_RIGHT, 1);
        if (had_event(EV_TEXT, STR_CATCH_LASSE) || had_event(EV_TEXT, STR_CATCH_MAJKEN)) almost = 1;
    }
    CHECK(almost);
}

static void test_moss_scared_by_steel(void)
{
    fresh();
    S.moss.b.x = S.players[0].b.x + FX(50); /* the key is swung close */
    step_n(&S, IN_ATTACK, 0, 1);
    step_n(&S, 0, 0, 15);
    CHECK(S.moss.scare_cool > 0);
    CHECK(S.sound_items[0].active);
}

/* Mosslurven's traps: walking into a trip wire trips one; a cone shoots one off; a moss ball
   dropped as he passes becomes a mat that sinks one who stands still, and is gone in time */
static void test_traps(void)
{
    int k;
    flat_level(&LV);
    LV.trap_count = 3;
    LV.trap_x[0] = 600; LV.trap_kind[0] = TRAP_WIRE;
    LV.trap_x[1] = 900; LV.trap_kind[1] = TRAP_WIRE;
    LV.trap_x[2] = 1400; LV.trap_kind[2] = TRAP_BALL;
    game_init(&S, &LV, 1);
    S.players[1].b.x = FX(100);
    S.players[0].b.x = FX(560);
    for (k = 0; k < STEPS_PER_SECOND * 2 && !S.players[0].stuck; k++) step_n(&S, IN_RIGHT, 0, 1);
    CHECK(S.players[0].stuck > 0 && S.trap_state[0] == 0);
    /* Majken shoots off the second */
    S.players[1].b.x = FX(760);
    S.players[1].b.dir = 1;
    step_n(&S, 0, IN_ATTACK, 1);
    for (k = 0; k < STEPS_PER_SECOND && S.trap_state[1]; k++) step_n(&S, 0, 0, 1);
    CHECK(S.trap_state[1] == 0);
    /* the moss ball: dropped when he passes, then a mat for a while */
    S.trap_state[2] = 0; /* (the flat level's Mosslurven is far ahead: it was dropped already) */
    S.moss.b.x = FX(1450);
    step_n(&S, 0, 0, 1);
    CHECK(S.trap_state[2] > 0 && quag_at(&S, FX(1400)) >= 0);
    step_n(&S, 0, 0, MOSSMAT_LIFE);
    CHECK(S.trap_state[2] == -1 && quag_at(&S, FX(1400)) < 0);
}

/* Kullen's magpie: it hurts no one, takes a flower from who it touches, and drops it when hit */
static void test_magpie(void)
{
    creature_t *e;
    int k, i, lying = 0;
    flat_level(&LV);
    game_init(&S, &LV, 1);
    S.flowers = (1 << 2) | (1 << 4);
    e = add_creature(&S, CREATURE_MAGPIE, 600, LV.ground_y - 30, -1);
    S.players[0].b.x = e->x;
    S.players[1].b.x = FX(100);
    step_n(&S, 0, 0, 1);
    CHECK(e->wait == 5 && S.flowers == (1 << 2) && S.players[0].hurt <= 0 && !S.players[0].resting);
    step_n(&S, 0, 0, 1);
    CHECK(S.flowers == (1 << 2)); /* one at a time */
    creature_stun(&S, e, STUN_FALL);
    CHECK(e->wait == 0);
    for (i = 0; i < MAX_PICKUPS; i++)
        if (S.pickups[i].active && S.pickups[i].kind == PICKUP_FLOWER && S.pickups[i].flower == 4) lying++;
    CHECK(lying == 1);
    (void)k;
}

/* Berget's vätte (5-1): curled near a player, a cone glances off; Lasse's belly flop opens it */
static void test_vatte(void)
{
    creature_t *e;
    int k, tip = 0;
    flat_level(&LV);
    game_init(&S, &LV, 1);
    e = add_creature(&S, CREATURE_VATTE, 600, LV.ground_y, -1);
    S.players[0].b.x = FX(600 - VATTE_CURL_DX + 40);
    S.players[1].b.x = FX(100);
    step_n(&S, 0, 0, 2);
    CHECK(vatte_curled(e));
    /* Majken's cone glances off it */
    S.players[1].b.x = FX(400);
    S.players[1].b.dir = 1;
    for (k = 0; k < STEPS_PER_SECOND && e->stun <= 0; k++) {
        int j;
        step_n(&S, 0, k == 0 ? IN_ATTACK : 0, 1);
        for (j = 0; j < S.event_count; j++)
            if (S.events[j].type == EV_TEXT && S.events[j].id == STR_VATTE_TIP) tip++;
    }
    CHECK(e->stun <= 0 && tip == 1);
    /* Lasse's belly flop next to it opens it */
    S.players[0].b.x = FX(600 - 30);
    S.players[0].b.y = FX(LV.ground_y - 120);
    S.players[0].b.ground = 0;
    S.players[0].b.vy = 0;
    step_n(&S, IN_DOWN, 0, 1);
    for (k = 0; k < STEPS_PER_SECOND && e->stun <= 0; k++) step_n(&S, 0, 0, 1);
    CHECK(e->stun > 0 && !vatte_curled(e));
}

/* Myren's gungfly on dry land (4-1): who stands still on it sinks and wades out; who keeps
   walking crosses it */
static void test_quag(void)
{
    int k = first_level_of(4), q, tip = 0;
    CHECK(level_load(&LV, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &LV, 1);
    CHECK(S.quag_count == 2);
    q = S.quag_x0[0] + 60;
    S.players[0].b.x = FX(q);
    S.players[0].b.y = FX(S.ground_y);
    S.players[0].b.vx = 0;
    S.players[0].b.ground = 1;
    S.players[1].b.x = FX(q - 600);
    for (k = 0; k < QUAG_SINK + 2 && !S.players[0].stuck; k++) {
        int e;
        step_n(&S, 0, 0, 1);
        for (e = 0; e < S.event_count; e++)
            if (S.events[e].type == EV_TEXT && S.events[e].id == STR_QUAG_TIP) tip++;
    }
    CHECK(S.players[0].stuck > 0 && tip == 1);
    step_n(&S, 0, 0, QUAG_STUCK + 1);
    CHECK(S.players[0].stuck == 0);
    /* walking across it sinks no one */
    S.players[0].b.x = FX(S.quag_x0[0] - 40);
    for (k = 0; k < STEPS_PER_SECOND * 2; k++) {
        step_n(&S, IN_RIGHT, 0, 1);
        CHECK(!S.players[0].stuck);
    }
}

/* Tjärnen's fog bank (3-1): a platform in it shows only near a player, and the first one in
   hears the tip */
static void test_fog(void)
{
    int k, tip = 0;
    load_tjarnen(&LV);
    game_init(&S, &LV, 1);
    CHECK(S.fog_count == 1);
    CHECK(fog_hides(&S, FX(S.fog_x0[0] + 300)));
    CHECK(!fog_hides(&S, FX(S.fog_x0[0] - 100))); /* outside it, all shows */
    S.players[0].b.x = FX(S.fog_x0[0] + 200);
    CHECK(!fog_hides(&S, FX(S.fog_x0[0] + 300)));
    CHECK(fog_hides(&S, FX(S.fog_x0[0] + 200 + FOG_SEE + 20)));
    step_n(&S, 0, 0, 1);
    for (k = 0; k < S.event_count; k++)
        if (S.events[k].type == EV_TEXT && S.events[k].id == STR_FOG_TIP) tip++;
    CHECK(tip == 1 && S.fog_tip);
}

/*
 * Mosslurven can never be caught. Players chase him with random and with greedy input over many
 * seeds. Outside the pocket watch's freeze nobody gets within 30 px of him, and a player in
 * his near zone always sends him leaping away at once.
 */
static void test_moss_cannot_be_caught(void)
{
    uint32_t seed;
    int closest_ok = 1, react_ok = 1, escaped_first = 1, runs = 0, almost = 0;
    double closest = 1e9;
    for (seed = 1; seed <= 120; seed++) {
        rng_t r;
        input_t in[2] = { IN_RIGHT, IN_RIGHT };
        int i, greedy = seed % 2, prev_window = 0;
        load_tjarnen(&LV);
        LV.water_count = 1; /* random keys do not carry Majken over the deep tarn */
        game_init(&S, &LV, seed);
        rng_seed(&r, seed * 7919);
        for (i = 0; i < 150 * STEPS_PER_SECOND && !S.moss.escaped; i++) {
            int k, in_window = 0;
            fx lead, dist;
            for (k = 0; k < 2; k++) {
                if (greedy) {
                    in[k] = IN_RIGHT;
                    if (rng_chance(&r, 1, 20)) in[k] |= IN_JUMP;
                    if (rng_chance(&r, 1, 30)) in[k] |= IN_ATTACK;
                } else if (rng_chance(&r, 1, 10)) {
                    in[k] = (input_t)(rng_next(&r) & (IN_RIGHT | IN_JUMP | IN_ATTACK | IN_LEFT));
                    if (rng_chance(&r, 2, 3)) in[k] = (in[k] & ~IN_LEFT) | IN_RIGHT;
                }
                in[k] &= ~IN_DOWN; /* no pocket watch: it is allowed to freeze him */
            }
            game_step(&S, in);
            for (k = 0; k < S.event_count; k++)
                if (S.events[k].type == EV_TEXT && S.events[k].id == STR_ALMOST) almost++;
            if (S.freeze > 0 || S.moss.ending) continue; /* the near-capture at the end is allowed */
            for (k = 0; k < 2; k++) {
                fx dx = fx_abs(S.players[k].b.x - S.moss.b.x);
                fx dy = fx_abs(S.players[k].b.y - S.moss.b.y);
                if (dy < FX(60) && px(dx) < closest) closest = px(dx);
                if (dy < FX(60) && dx < FX(30)) closest_ok = 0;
            }
            lead = fx_max(S.players[0].b.x, S.players[1].b.x);
            dist = S.moss.b.x - lead;
            in_window = dist < FX(MOSS_NEAR) && dist > FX(-MOSS_BEHIND) && S.moss.slip == 0;
            if (in_window && prev_window) react_ok = 0;
            prev_window = in_window;
        }
        if (S.moss.escaped) {
            runs++;
            if (fx_max(S.players[0].b.x, S.players[1].b.x) >= S.moss.b.x) escaped_first = 0;
        }
    }
    printf("       closest approach %.1f px, %d of 120 chases reached the end, %d times \"Nastan!\"\n", closest, runs,
           almost);
    CHECK(closest_ok);
    CHECK(react_ok);
    CHECK(escaped_first);
    CHECK(runs > 30); /* the greedy chases do reach the end */
    CHECK(almost > 60); /* he tires after his leaps, so the players do come close in the middle too */
}

/* The night in stages: Trädgården (region 1) has 240 s, the first sixth of the clock face. At
   three quarters of them the clock says the trail is going cold; at the end it is cold. */
static void test_night_and_dawn(void)
{
    fresh();
    CHECK(S.night_region == 1 && S.night_full == 240 * STEPS_PER_SECOND);
    step_n(&S, 0, 0, 60 * STEPS_PER_SECOND);
    CHECK(game_region_night_percent(&S) == 25 && game_night_percent(&S) == 4);
    CHECK(game_night_label(&S) == STR_NIGHT_DUSK);
    step_n(&S, 0, 0, 120 * STEPS_PER_SECOND);
    CHECK(game_night_label(&S) == STR_NIGHT_HURRY);
    step_n(&S, 0, 0, 60 * STEPS_PER_SECOND - 1);
    CHECK(!S.dawn);
    step_n(&S, 0, 0, 1);
    CHECK(S.dawn);
    CHECK(had_event(EV_DAWN, 0));
}

/* The badger digs holes; walking into one, Lasse falls in and climbs out a moment later
   without losing a horse; jumping over one passes it; a belly flop fills it */
/* The owl: it dives at whoever stands still under the open sky, after a hoot; whoever moves on
   in time, or stands under a platform, is safe. */
static void test_owl(void)
{
    creature_t *e;
    int i, warned = -1, horses;
    fresh();
    e = add_creature(&S, CREATURE_OWL, 600, 150, -1);
    S.players[0].b.x = FX(620);
    S.players[1].b.x = FX(1600); /* far from its branch */
    horses = S.players[0].horses;
    for (i = 0; i < OWL_STILL + 20 && warned < 0; i++) {
        step_n(&S, 0, 0, 1);
        if (e->hop == OWL_WARNING) warned = i;
    }
    CHECK(warned >= OWL_STILL - 5 && S.owl_tip == 1);
    /* standing still: it comes */
    step_n(&S, 0, 0, OWL_WARN + 2 * STEPS_PER_SECOND);
    CHECK(S.players[0].horses == horses - 1);

    /* moving on when it hoots: it dives at the empty spot */
    fresh();
    e = add_creature(&S, CREATURE_OWL, 600, 150, -1);
    S.players[0].b.x = FX(620);
    S.players[1].b.x = FX(1600);
    horses = S.players[0].horses;
    for (i = 0; i < OWL_STILL + 20 && e->hop != OWL_WARNING; i++) step_n(&S, 0, 0, 1);
    CHECK(e->hop == OWL_WARNING);
    step_n(&S, IN_RIGHT, 0, OWL_WARN + 2 * STEPS_PER_SECOND);
    CHECK(S.players[0].horses == horses);
    step_n(&S, 0, 0, 3 * STEPS_PER_SECOND);
    CHECK(e->hop == OWL_PERCHED && e->x == e->home_x && e->y == e->base_y); /* back on its branch */

    /* under a platform nothing happens, however long */
    fresh();
    e = add_creature(&S, CREATURE_OWL, 600, 150, -1);
    S.platforms[0].x = 560;
    S.platforms[0].y = 300;
    S.platforms[0].w = 120;
    S.platform_count = 1;
    S.players[0].b.x = FX(620);
    S.players[1].b.x = FX(1600);
    step_n(&S, 0, 0, 3 * OWL_STILL);
    CHECK(e->hop == OWL_PERCHED && S.players[0].still == 0);

    /* a cone knocks it out of its dive, and it goes back up */
    fresh();
    e = add_creature(&S, CREATURE_OWL, 600, 150, -1);
    S.players[0].b.x = FX(620);
    S.players[1].b.x = FX(1600);
    for (i = 0; i < OWL_STILL + OWL_WARN + 20 && e->hop != OWL_DIVING; i++) step_n(&S, 0, 0, 1);
    CHECK(e->hop == OWL_DIVING);
    creature_stun(&S, e, STUN_FALL);
    CHECK(e->hop == OWL_RISING);
}

/* A chase's bush: Lasse runs through it at full speed, Majken creeps. */
static void test_bush(void)
{
    fresh();
    S.bush_count = 1;
    S.bush_x0[0] = 600;
    S.bush_x1[0] = 800;
    S.players[0].b.x = FX(560);
    S.players[1].b.x = FX(1500);
    step_n(&S, IN_RIGHT, 0, 2 * STEPS_PER_SECOND);
    CHECK(S.players[0].b.x > FX(800) && S.bush_tip == 1);
    S.players[1].b.x = FX(560);
    step_n(&S, 0, IN_RIGHT, STEPS_PER_SECOND);
    CHECK(S.players[1].b.x < FX(700)); /* creeping: about BUSH_CREEP */
    CHECK(fx_abs(S.players[1].b.vx) <= BUSH_CREEP);
    step_n(&S, 0, IN_RIGHT, 6 * STEPS_PER_SECOND);
    CHECK(S.players[1].b.x > FX(800)); /* she gets through */
}

static void test_badger_holes(void)
{
    creature_t *e;
    int i, h = -1, horses, stuck = 0;
    fresh();
    e = add_creature(&S, CREATURE_BADGER, 700, 380, -1);
    for (i = 0; i < 10 * STEPS_PER_SECOND && h < 0; i++) {
        step_n(&S, 0, 0, 1);
        for (h = 0; h < MAX_HOLES && !S.hole_age[h]; h++) {}
        if (h == MAX_HOLES) h = -1;
    }
    CHECK(h >= 0 && abs(S.hole_x[h] - 700) <= BADGER_RANGE + 2);
    if (h < 0) return;
    CHECK(S.hole_tips & 1);
    e->active = 0; /* out of the way */
    /* walk into it */
    S.players[0].b.x = FX(S.hole_x[h] - 50);
    S.players[1].b.x = FX(S.hole_x[h] - 400);
    horses = S.players[0].horses;
    for (i = 0; i < 2 * STEPS_PER_SECOND && !stuck; i++) {
        step_n(&S, IN_RIGHT, 0, 1);
        stuck = S.players[0].stuck > 0;
    }
    CHECK(stuck && S.players[0].b.x == FX(S.hole_x[h]));
    step_n(&S, IN_RIGHT | IN_JUMP, 0, HOLE_STUCK / 2);
    CHECK(S.players[0].b.x == FX(S.hole_x[h])); /* still in it */
    step_n(&S, IN_RIGHT, 0, HOLE_STUCK);
    CHECK(S.players[0].stuck == 0 && S.players[0].b.x > FX(S.hole_x[h] + HOLE_W / 2));
    CHECK(S.players[0].horses == horses);
    /* jumping over it, nothing happens */
    S.players[0].b.x = FX(S.hole_x[h] - 70);
    step_n(&S, IN_RIGHT, 0, 10);
    step_n(&S, IN_RIGHT | IN_JUMP, 0, 1);
    for (i = 0; i < STEPS_PER_SECOND; i++) {
        step_n(&S, IN_RIGHT, 0, 1);
        CHECK(S.players[0].stuck == 0);
    }
    /* a belly flop on it fills it */
    S.players[0].b.x = FX(S.hole_x[h] + 10);
    S.players[0].b.y = FX(380 - 90);
    S.players[0].b.vx = S.players[0].b.vy = 0;
    S.players[0].b.ground = 0;
    for (i = 0; i < STEPS_PER_SECOND && !S.players[0].b.ground; i++) step_n(&S, IN_DOWN, 0, 1);
    step_n(&S, 0, 0, 2);
    CHECK(!S.hole_age[h] && (S.hole_tips & 2) && S.players[0].stuck == 0);
}

/* ---------------------------------------------------------------- carried, knocked, floated */

/* A knock throws one back: the step after there is no jump on top of it, however fresh the ground. */
static void test_knock_leaves_no_jump(void)
{
    fresh();
    step_n(&S, 0, 0, 5);
    CHECK(S.players[1].b.ground && S.players[1].b.coyote > 0);
    player_hurt(&S, 1, S.players[1].b.x + FX(10));
    CHECK(S.players[1].hurt > 0 && S.players[1].b.coyote == 0);
    step_n(&S, 0, IN_JUMP, 1);
    CHECK(S.players[1].b.vy >= -HURT_HOP);
    CHECK(!had_event(EV_SOUND, SFX_JUMP));
}

/* Down in the moss or gone, Mosslurven is not there to be scared: no stolen sound from nowhere. */
static void test_moss_gone_not_scared(void)
{
    int32_t dropped;
    fresh();
    dropped = S.sounds_dropped;
    S.moss.escaped = 1;
    moss_scare(&S);
    CHECK(S.sounds_dropped == dropped && S.moss.scare == 0);
    S.moss.escaped = 0;
    S.moss.sink = 1;
    moss_scare(&S);
    CHECK(S.sounds_dropped == dropped && S.moss.scare == 0);
    S.moss.sink = 0;
    moss_scare(&S);
    CHECK(S.sounds_dropped == dropped + 1 && S.moss.scare > 0);
}

/* The hidden music box is not found from a bubble, nor by the one a bubble lets go over a hop. */
static void test_secret_not_by_bubble(void)
{
    int i;
    fresh();
    S.secret_x = 1650;
    S.moss.b.x = FX(3900);
    /* floating through its place */
    S.players[1].b.x = FX(2600);
    S.players[0].b.x = FX(1650);
    S.players[0].b.y = FX(S.ground_y - 170);
    S.players[0].bubble = 1;
    secret_step(&S);
    CHECK(!S.secret_found);
    /* let go BUBBLE_ABOVE over the other, who is in the middle of a hop by the box */
    S.players[1].b.x = FX(1680);
    S.players[1].b.y = FX(S.ground_y - 56);
    S.players[1].b.ground = 0;
    S.players[1].b.vy = 0;
    S.players[1].b.dir = 1;
    S.players[0].b.x = FX(1680 - RESPAWN_OFFSET);
    S.players[0].b.y = S.players[1].b.y - FX(BUBBLE_ABOVE);
    step_n(&S, 0, 0, 1);
    CHECK(!S.players[0].bubble && S.players[0].hurt > 0); /* out of it, and safe a moment */
    CHECK(!S.secret_found);
    for (i = 0; i < 100; i++) step_n(&S, 0, 0, 1);
    CHECK(!S.secret_found && S.players[0].b.ground);
    /* from his shoulders (or thrown) it still is */
    S.players[1].b.x = FX(1650);
    S.players[1].b.y = FX(S.ground_y - 150);
    S.players[1].hurt = 0;
    secret_step(&S);
    CHECK(S.secret_found);
}

/* Let go of the bubble right by a väsen in the air: it costs no horse. */
static void test_bubble_lets_go_safe(void)
{
    int32_t horses;
    fresh();
    S.moss.b.x = FX(3900);
    S.players[1].b.x = FX(1680);
    S.players[1].b.dir = 1;
    S.players[0].b.x = FX(1680 - RESPAWN_OFFSET);
    S.players[0].b.y = S.players[1].b.y - FX(BUBBLE_ABOVE);
    S.players[0].bubble = 1;
    horses = S.players[0].horses;
    add_creature(&S, CREATURE_CROW, 1680 - RESPAWN_OFFSET, S.ground_y - BUBBLE_ABOVE - 18, 0);
    step_n(&S, 0, 0, 3);
    CHECK(!S.players[0].bubble);
    CHECK(S.players[0].horses == horses);
}

/* Let go by the bubble one blinks and is safe from a knock, and that is all of it: one steers
   as ever. A real knock still holds one, for as long of the blinking as is its own. */
static void test_bubble_grace_steers(void)
{
    fx x, still;
    int horses;
    fresh();
    S.moss.b.x = FX(3900);
    S.players[1].b.x = FX(1680);
    S.players[1].b.dir = 1;
    S.players[0].b.x = FX(1680 - RESPAWN_OFFSET);
    S.players[0].b.y = S.players[1].b.y - FX(BUBBLE_ABOVE);
    S.players[0].bubble = 1;
    step_n(&S, 0, 0, 1);
    CHECK(!S.players[0].bubble && S.players[0].hurt == BUBBLE_GRACE - 1 && S.players[0].grace == BUBBLE_GRACE);
    x = S.players[0].b.x;
    step_n(&S, IN_RIGHT, 0, 8);
    CHECK(S.players[0].hurt > 0 && S.players[0].b.vx > 0 && S.players[0].b.x > x + FX(4));
    /* and nothing takes a horse meanwhile */
    horses = S.players[0].horses;
    player_hurt(&S, 0, S.players[0].b.x + FX(10));
    CHECK(S.players[0].horses == horses && S.players[0].grace > 0);
    /* knocked: the keys do nothing until the blinking is over */
    fresh();
    S.moss.b.x = FX(3900);
    player_hurt(&S, 0, S.players[0].b.x + FX(10));
    CHECK(S.players[0].hurt == HURT_TICKS && S.players[0].grace == 0);
    step_n(&S, 0, 0, 20);
    still = S.players[0].b.x;
    fresh();
    S.moss.b.x = FX(3900);
    player_hurt(&S, 0, S.players[0].b.x + FX(10));
    step_n(&S, IN_RIGHT, 0, 20);
    CHECK(S.players[0].hurt > 0 && S.players[0].b.x == still);
    /* a knock and then the bubble: the knock's own steps hold, the rest of the blinking does not */
    fresh();
    S.moss.b.x = FX(3900);
    S.players[0].hurt = BUBBLE_GRACE;
    S.players[0].grace = BUBBLE_GRACE - 10;
    x = S.players[0].b.x;
    step_n(&S, IN_RIGHT, 0, 10);
    CHECK(S.players[0].b.x == x && S.players[0].b.vx == 0 && S.players[0].hurt == S.players[0].grace);
    step_n(&S, IN_RIGHT, 0, 5);
    CHECK(S.players[0].hurt > 0 && S.players[0].b.x > x);
}

/* The easy setting: blinking out of a bubble only holds the count towards a horse up; a knock
   that takes one starts it over. */
static void test_easy_regen_blinking(void)
{
    fresh();
    S.easy = 1;
    S.moss.b.x = FX(3900);
    S.players[1].b.x = FX(1680);
    S.players[1].b.dir = 1;
    S.players[0].b.x = FX(1680 - RESPAWN_OFFSET);
    S.players[0].b.y = S.players[1].b.y - FX(BUBBLE_ABOVE);
    S.players[0].bubble = 1;
    S.players[0].horses = MAX_HORSES - 1;
    S.players[0].regen = EASY_REGEN - 20;
    step_n(&S, 0, 0, 1);
    CHECK(!S.players[0].bubble && S.players[0].hurt > 0);
    CHECK(S.players[0].regen >= EASY_REGEN - 20);
    step_n(&S, 0, 0, BUBBLE_GRACE + 30);
    CHECK(S.players[0].horses == MAX_HORSES); /* it came back, the blinking only a wait */
    S.players[0].horses = MAX_HORSES - 1;
    S.players[0].regen = EASY_REGEN - 5;
    player_hurt(&S, 0, S.players[0].b.x + FX(10));
    CHECK(S.players[0].horses == MAX_HORSES - 2 && S.players[0].regen == 0);
    step_n(&S, 0, 0, 10);
    CHECK(S.players[0].horses == MAX_HORSES - 2 && S.players[0].regen == 0); /* blinking: held */
}

/* Back from catching one's breath while the helper is down a burrow: up on the ground, not under it. */
static void test_back_over_the_burrow(void)
{
    int i;
    fresh();
    S.moss.b.x = FX(3900);
    S.burrow_count = 1;
    S.burrow_x0[0] = 1000;
    S.burrow_x1[0] = 1600;
    S.players[1].b.x = FX(1000);
    S.players[1].burrow = 1;
    S.players[1].burrow_t = 0;
    S.players[0].resting = 3;
    S.players[0].horses = 0;
    for (i = 0; i < 20; i++) {
        step_n(&S, 0, 0, 1);
        CHECK(S.players[0].b.y <= FX(S.ground_y));
    }
    CHECK(!S.players[0].resting && S.players[1].burrow);
}

/* A bonus level has no flowers: a wisp put to sleep there drops none. */
static void test_bonus_wisp_no_flower(void)
{
    creature_t *e;
    int i, n = 0;
    fresh();
    e = add_creature(&S, CREATURE_WISP, 600, 300, 0);
    S.bonus.on = 1;
    for (i = 0; i < 40; i++) {
        e->stun = 0;
        creature_stun(&S, e, STUN_SLEEP);
    }
    for (i = 0; i < MAX_PICKUPS; i++)
        if (S.pickups[i].active && S.pickups[i].kind == PICKUP_FLOWER) n++;
    CHECK(n == 0 && e->stun > 0);
    S.bonus.on = 0;
    for (i = 0; i < 40; i++) {
        e->stun = 0;
        creature_stun(&S, e, STUN_SLEEP);
    }
    for (i = 0; i < MAX_PICKUPS; i++)
        if (S.pickups[i].active && S.pickups[i].kind == PICKUP_FLOWER) n++;
    CHECK(n > 0); /* (in a level it does) */
}

/* A dandelion pose carried up onto his shoulders ends there as on the ground (here one cannot
   start one up there: it takes ground under the feet). */
static void test_blow_ends_on_shoulders(void)
{
    fresh();
    S.players[1].b.x = S.players[0].b.x;
    S.players[1].b.y = S.players[0].b.y - FX(SHOULDER_Y);
    S.players[1].riding = 1;
    step_n(&S, 0, 0, 2);
    CHECK(S.players[1].riding);
    S.players[1].blow = BLOW_TICKS;
    step_n(&S, 0, 0, BLOW_TICKS + 2);
    CHECK(S.players[1].riding && S.players[1].blow == 0);
}

const test_case RULE_TESTS[] = {
    { "a dandelion pose ends on his shoulders too", test_blow_ends_on_shoulders },
    { "a knock leaves no jump in the step after", test_knock_leaves_no_jump },
    { "Mosslurven gone in the moss is not scared", test_moss_gone_not_scared },
    { "the hidden music box is not found by a bubble", test_secret_not_by_bubble },
    { "the bubble's grace keeps a knock away and nothing else: one steers", test_bubble_grace_steers },
    { "a bubble lets go safe", test_bubble_lets_go_safe },
    { "back from resting over the helper's burrow", test_back_over_the_burrow },
    { "a wisp asleep in a bonus level drops no flower", test_bonus_wisp_no_flower },
    { "the badger digs holes, and a belly flop fills them", test_badger_holes },
    { "the owl dives at whoever stands still in the open", test_owl },
    { "a chase's bush: Lasse pushes through, Majken creeps", test_bush },
    { "the steel key is swung close in front", test_key_swing },
    { "Mosslurven hides in the moss and the great tit pips", test_moss_hides },
    { "the swing goes with him", test_key_goes_with_him },
    { "Lasse knocks over what walks into him in front", test_lasse_blocks },
    { "steel key scares creatures away", test_key_scares_creatures },
    { "belly flop knocks over creatures within 150 px", test_belly_flop },
    { "pocket watch freezes all but the players", test_pocket_watch },
    { "pocket watch: a sound from his sack, once", test_pocket_watch_grab },
    { "five kinds of flowers open the bonus level", test_five_flowers },
    { "slingshot: at most three cones", test_slingshot_max_three },
    { "slingshot knocks creatures over", test_slingshot_knocks_over },
    { "dandelion puts creatures to sleep", test_dandelion_sleep },
    { "slide tackle while running", test_slide_tackle },
    { "touching a creature costs a dala horse", test_touch_costs_a_horse },
    { "easy: blinking holds the horse's return up, it does not start it over", test_easy_regen_blinking },
    { "out of horses: back next to the other player", test_out_of_horses },
    { "both out of horses: the level is lost", test_both_out_of_horses },
    { "stunned creatures are harmless", test_frozen_or_stunned_creatures_are_harmless },
    { "creatures patrol, hop and fly in waves", test_creature_movement },
    { "vittra stays on its log", test_vittra_stays_on_its_log },
    { "wild strawberry gives back a horse", test_berry },
    { "a creature shot down stays down under one's feet", test_stunned_stays_down },
    { "seven kinds of flowers give back all horses", test_seven_flowers },
    { "Mosslurven waits when the players fall behind", test_moss_waits },
    { "Mosslurven: Nastan!", test_moss_almost },
    { "Mosslurven is scared by steel", test_moss_scared_by_steel },
    { "Tjarnen fog hides far platforms", test_fog },
    { "Myren quag sinks one who stands still", test_quag },
    { "Berget vatte curls, only a flop opens it", test_vatte },
    { "Kullen magpie steals a flower, drops it when hit", test_magpie },
    { "Mosslurven trip wires and moss balls", test_traps },
    { "Mosslurven can never be caught", test_moss_cannot_be_caught },
    { "each region has its own part of the night", test_night_and_dawn },
    { 0, 0 }
};

/* Together: Majken on Lasse's shoulders, the shoulder throw and the wade through deep water. */
#include <string.h>
#include "test.h"
#include "bot.h"
#include "takeover.h"
#include "campaign.h"

static level_t L;
static game_state S;

static player_t *lasse(void) { return &S.players[PLAYER_LASSE]; }
static player_t *majken(void) { return &S.players[PLAYER_MAJKEN]; }

/* a flat level, both standing at 300 side by side; with deep water from 600 to 900 if asked */
static void setup(int water)
{
    flat_level(&L);
    if (water) {
        L.water_count = 1;
        L.waters[0].x0 = 600;
        L.waters[0].x1 = 900;
    }
    game_init(&S, &L, 1);
    S.moss.b.x = FX(3900); /* out of the way */
    lasse()->b.x = FX(300);
    majken()->b.x = FX(300);
}

/* Majken jumps straight up beside him and comes down on him: she sits on his shoulders. */
static void climb_on(void)
{
    int i;
    step_n(&S, 0, IN_JUMP, 1);
    for (i = 0; i < 2 * STEPS_PER_SECOND && !majken()->riding; i++) step_n(&S, 0, 0, 1);
}

static void test_climb_on(void)
{
    int i;
    setup(0);
    climb_on();
    CHECK(majken()->riding);
    CHECK(majken()->b.y == lasse()->b.y - FX(SHOULDER_Y));
    /* he walks off with her */
    for (i = 0; i < STEPS_PER_SECOND; i++) step_n(&S, IN_RIGHT, 0, 1);
    CHECK(majken()->riding);
    CHECK(lasse()->b.x > FX(360));
    CHECK(fx_abs(majken()->b.x - lasse()->b.x) <= FX(SHOULDER_BACK));
    /* and jumps with her, a little lower than alone */
    step_n(&S, IN_JUMP, 0, 1);
    CHECK(majken()->riding && !lasse()->b.ground);
    CHECK(majken()->b.y == lasse()->b.y - FX(SHOULDER_Y));
}

/* Walking past him she does not climb on: only coming down on him from above. */
static void test_no_climb_from_the_side(void)
{
    int i;
    setup(0);
    majken()->b.x = FX(200);
    for (i = 0; i < 2 * STEPS_PER_SECOND; i++) step_n(&S, 0, IN_RIGHT, 1);
    CHECK(!majken()->riding);
    CHECK(majken()->b.x > FX(400));
}

static double peak_of_jump(void)
{
    fx top = majken()->b.y;
    int i;
    for (i = 0; i < 2 * STEPS_PER_SECOND; i++) {
        step_n(&S, 0, 0, 1);
        if (majken()->b.y < top) top = majken()->b.y;
    }
    return px(FX(L.ground_y) - top);
}

/* From his shoulders she jumps much higher than from the ground. */
static void test_jump_from_shoulders(void)
{
    double alone, from_shoulders;
    setup(0);
    lasse()->b.x = FX(600); /* away from him */
    step_n(&S, 0, IN_JUMP, 1);
    alone = peak_of_jump();
    setup(0);
    lasse()->b.x = FX(600); /* not under her this time */
    climb_on();
    CHECK(!majken()->riding); /* he was not there */
    setup(0);
    climb_on();
    step_n(&S, 0, IN_JUMP, 1);
    CHECK(!majken()->riding);
    from_shoulders = peak_of_jump();
    printf("       Majken jumps %.0f px alone, %.0f px from his shoulders\n", alone, from_shoulders);
    CHECK(from_shoulders > alone + 70);
    CHECK(majken()->riding); /* straight up and down: back on his shoulders */
}

/* ↓ takes her down beside him; she can also shoot from up there. */
static void test_get_down_and_shoot(void)
{
    setup(0);
    climb_on();
    step_n(&S, 0, IN_ATTACK, 1);
    CHECK(majken()->riding);
    CHECK(count_projectiles(&S, PROJ_SEED) == SEED_COUNT);
    step_n(&S, 0, 0, 1);
    step_n(&S, 0, IN_DOWN, 1);
    CHECK(!majken()->riding);
    step_n(&S, 0, 0, STEPS_PER_SECOND);
    CHECK(majken()->b.ground && majken()->b.y == FX(L.ground_y));
    CHECK(!majken()->riding);
}

/* E with her on his shoulders: the shoulder throw, high and far, instead of the key. */
static void test_shoulder_throw(void)
{
    int i;
    double top;
    setup(0);
    climb_on();
    step_n(&S, IN_ATTACK, 0, 1);
    CHECK(!majken()->riding);
    CHECK(count_projectiles(&S, PROJ_KEY) == 0);
    top = 0;
    for (i = 0; i < 3 * STEPS_PER_SECOND && !(majken()->b.ground && i > 2); i++) {
        step_n(&S, 0, IN_LEFT, 1); /* she cannot steer back in the air */
        if (px(FX(L.ground_y) - majken()->b.y) > top) top = px(FX(L.ground_y) - majken()->b.y);
    }
    printf("       the shoulder throw: %.0f px high, %.0f px ahead\n", top, px(majken()->b.x - lasse()->b.x));
    CHECK(top > 140);
    CHECK(majken()->b.x - lasse()->b.x > FX(200));
}

/* He is knocked: she falls off. */
static void test_falls_off_when_he_is_hurt(void)
{
    setup(0);
    climb_on();
    player_hurt(&S, PLAYER_LASSE, lasse()->b.x + FX(10));
    step_n(&S, 0, 0, 1);
    CHECK(!majken()->riding);
    CHECK(majken()->horses == MAX_HORSES);
}

/* She loses her last horse up there: she is off his shoulders while she catches her breath,
   and he is alone again (no wading, his own attack). */
static void test_rests_off_the_shoulders(void)
{
    setup(0);
    climb_on();
    CHECK(majken()->riding);
    majken()->horses = 1;
    player_hurt(&S, PLAYER_MAJKEN, majken()->b.x + FX(10));
    CHECK(majken()->resting && !majken()->riding && player_rider(&S, PLAYER_LASSE) < 0);
    step_n(&S, 0, 0, 1);
    CHECK(!majken()->riding && !lasse()->wading);
}

/* The easy setting: a badger digs on half the clock (two holes in five of its rounds), whatever
   step it started on. */
static void test_easy_badger(void)
{
    int t0, holes[2], i, k;
    for (t0 = 0; t0 < 2; t0++) {
        creature_t *e;
        setup(0);
        S.easy = 1;
        e = add_creature(&S, CREATURE_BADGER, 1500, L.ground_y, 1);
        e->t = t0;
        for (i = 0; i < 5 * (BADGER_DIG_EVERY + BADGER_DIG_TICKS); i++) step_n(&S, 0, 0, 1);
        for (holes[t0] = k = 0; k < MAX_HOLES; k++) holes[t0] += S.hole_age[k] != 0;
    }
    CHECK(holes[0] == 2 && holes[1] == 2);
}

/* Alone he falls into deep water; with her on his shoulders he wades through it. */
static void test_carry_over_water(void)
{
    int i;
    setup(1);
    lasse()->b.x = FX(560);
    for (i = 0; i < STEPS_PER_SECOND; i++) step_n(&S, IN_RIGHT, 0, 1);
    CHECK(lasse()->horses == MAX_HORSES - 1); /* fell in */

    setup(1);
    lasse()->b.x = majken()->b.x = FX(560);
    climb_on();
    CHECK(majken()->riding);
    for (i = 0; i < 6 * STEPS_PER_SECOND && lasse()->b.x < FX(950); i++) {
        step_n(&S, IN_RIGHT, 0, 1);
        if (over_water(&S, lasse()->b.x) >= 0 && lasse()->b.ground)
            CHECK(lasse()->b.y == FX(L.ground_y + WATER_BELOW + LASSE_WADE_DEPTH));
    }
    CHECK(lasse()->b.x >= FX(950));
    CHECK(lasse()->horses == MAX_HORSES && majken()->horses == MAX_HORSES);
    CHECK(lasse()->b.y == FX(L.ground_y)); /* up on the far bank */
    CHECK(i > 3 * STEPS_PER_SECOND); /* slowly through the water */
}

/* She jumps off in the middle of the water: he wades on and out, but she falls in. */
static void test_left_in_the_water(void)
{
    int i;
    setup(1);
    lasse()->b.x = majken()->b.x = FX(560);
    climb_on();
    for (i = 0; i < 2 * STEPS_PER_SECOND; i++) step_n(&S, IN_RIGHT, 0, 1);
    CHECK(over_water(&S, lasse()->b.x) >= 0);
    step_n(&S, 0, IN_DOWN, 1);
    for (i = 0; i < 6 * STEPS_PER_SECOND; i++) step_n(&S, IN_RIGHT, 0, 1);
    CHECK(lasse()->horses == MAX_HORSES);
    CHECK(lasse()->b.x > FX(900));
    CHECK(majken()->horses == MAX_HORSES - 1);
}

/* Two computer players at deep water: he waits, she climbs on, he wades over, she gets down. */
static void test_bots_carry_over(void)
{
    bot_t bl, bm;
    int i, rode = 0;
    setup(1);
    lasse()->b.x = FX(300);
    majken()->b.x = FX(200);
    bot_init(&bl, &BOT_EXPERIENCED, PLAYER_LASSE, 3);
    bot_init(&bm, &BOT_COMPANION, PLAYER_MAJKEN, 4);
    for (i = 0; i < 30 * STEPS_PER_SECOND && !(lasse()->b.x > FX(1000) && majken()->b.x > FX(950)); i++) {
        input_t a = bot_input(&bl, &S), b = bot_input(&bm, &S);
        step_n(&S, a, b, 1);
        if (majken()->riding) rode = 1;
    }
    CHECK(rode);
    CHECK(lasse()->b.x > FX(1000) && majken()->b.x > FX(950));
    CHECK(!majken()->riding);
    CHECK(lasse()->horses == MAX_HORSES && majken()->horses == MAX_HORSES);
}

/* A computer player made once plays level after level (as on the web): at a new level, or the
   same one started over, it forgets where the other one got to in the last one, and still
   holds back and stays with the one it follows. */
static void test_bot_new_level(void)
{
    bot_t bm;
    int i;
    setup(0);
    bot_init(&bm, &BOT_SHY, PLAYER_MAJKEN, 4);
    bot_follow(&bm, PLAYER_LASSE);
    bm.knows = 1;
    for (i = 0; i < 2 * STEPS_PER_SECOND; i++) step_n(&S, IN_RIGHT, bot_input(&bm, &S), 1);
    lasse()->b.x = FX(3500); /* the end of the level */
    for (i = 0; i < STEPS_PER_SECOND; i++) step_n(&S, 0, bot_input(&bm, &S), 1);
    CHECK(bm.other_best > FX(3000) && bm.shy_best > FX(3000));
    setup(0); /* the next level */
    bot_input(&bm, &S);
    CHECK(bm.other_best < FX(1000) && bm.shy_best < FX(1000) && bm.other_stuck == 0 && bm.shy_wait == 0);
    CHECK(bm.best_x < FX(1000) && bm.stuck <= 1 && bm.cart_skip == -1);
    CHECK(bm.persona == &BOT_SHY && bm.idx == PLAYER_MAJKEN && bm.follow == PLAYER_LASSE && bm.knows == 1);
}

/* Two at one keyboard, and Majken's player leaves: after TAKEOVER_STEPS the computer plays her,
   she follows Lasse; one key from her player and she is hers again. Nobody pressing anything
   (both away) does not start it. */
/* Two people and the computer's Stina (the web's usual game): a person's place left alone is taken,
   and the computer's own place does not count as someone still playing */
static void test_takeover_beside_computer(void)
{
    static takeover_t t;
    carry_t c;
    input_t in[NUM_PLAYERS];
    int i, bits = 0;
    memset(&L, 0, sizeof L);
    L.length = 4000; L.ground_y = 380; L.spawn_x[0] = 200; L.spawn_x[1] = 100; L.spawn_x[2] = 3000;
    memset(&c, 0, sizeof c);
    c.pair = PAIR_ALL;
    game_init_carry(&S, &L, 1, &c);
    CHECK(S.player_count == 3);
    takeover_reset(&t);
    for (i = 0; i < TAKEOVER_STEPS + 10; i++) { in[0] = IN_RIGHT; in[1] = in[2] = 0; bits = takeover_step_people(&t, &S, 1, in, 7, 3); }
    CHECK(bits == 2);
    takeover_reset(&t);
    for (i = 0; i < TAKEOVER_STEPS + 10; i++) { in[0] = in[1] = in[2] = 0; bits = takeover_step_people(&t, &S, 1, in, 7, 3); }
    CHECK(bits == 0);
    takeover_reset(&t);
    for (i = 0; i < TAKEOVER_STEPS + 10; i++) { in[0] = IN_RIGHT; in[1] = IN_LEFT; in[2] = 0; bits = takeover_step(&t, &S, 1, in, 7); }
    CHECK(bits == 4);
}

static void test_takeover(void)
{
    static takeover_t t;
    input_t in[NUM_PLAYERS];
    int i, bits = 0;
    setup(0);
    takeover_reset(&t);
    for (i = 0; i < TAKEOVER_STEPS + 10; i++) { /* both away: the game just waits */
        in[0] = in[1] = 0;
        bits = takeover_step(&t, &S, 1, in, 7);
    }
    CHECK(bits == 0);
    takeover_reset(&t);
    for (i = 0; i < TAKEOVER_STEPS - 1; i++) {
        in[0] = IN_RIGHT;
        in[1] = 0;
        bits = takeover_step(&t, &S, 1, in, 7);
        step_n(&S, in[0], in[1], 1);
    }
    CHECK(bits == 0); /* not yet */
    for (i = 0; i < 12 * STEPS_PER_SECOND; i++) {
        in[0] = IN_RIGHT;
        in[1] = 0;
        bits = takeover_step(&t, &S, 1, in, 7);
        step_n(&S, in[0], in[1], 1);
    }
    CHECK(bits == 1 << PLAYER_MAJKEN);
    CHECK(majken()->b.x > FX(700)); /* she came along */
    in[0] = IN_RIGHT;
    in[1] = IN_LEFT;
    bits = takeover_step(&t, &S, 1, in, 7);
    CHECK(bits == 0 && in[1] == IN_LEFT); /* her player's key, at once */
    /* outside a level nothing counts */
    takeover_reset(&t);
    for (i = 0; i < TAKEOVER_STEPS + 10; i++) {
        in[0] = IN_RIGHT;
        in[1] = 0;
        bits = takeover_step(&t, &S, 0, in, 7);
    }
    CHECK(bits == 0);
}

/* ---------------------------------------------------------------- Bäckahästen */

/* a flat level with the horse grazing at 300 and water from 900 to 1200 */
static void horse_setup(void)
{
    setup(1);
    L.waters[0].x0 = 900;
    L.waters[0].x1 = 1200;
    L.horse_x = 300;
    game_init(&S, &L, 1);
    S.moss.b.x = FX(3900);
    lasse()->b.x = FX(100);
    majken()->b.x = FX(300);
}

/* Majken jumps straight up beside it and comes down on its back. */
static void mount_majken(void)
{
    int i;
    step_n(&S, 0, IN_JUMP, 1);
    for (i = 0; i < 2 * STEPS_PER_SECOND && !majken()->horse; i++) step_n(&S, 0, 0, 1);
}

/* Let go by the bubble over its back, one lands on it, blinking or not; out of a knock one does not. */
static void test_horse_from_the_bubble(void)
{
    int i;
    horse_setup();
    lasse()->b.x = FX(300 + RESPAWN_OFFSET);
    lasse()->b.dir = 1;
    majken()->b.x = FX(300);
    majken()->b.y = lasse()->b.y - FX(BUBBLE_ABOVE);
    majken()->bubble = 1;
    step_n(&S, 0, 0, 1);
    CHECK(!majken()->bubble && majken()->hurt > 0 && majken()->grace == majken()->hurt + 1);
    for (i = 0; i < 2 * STEPS_PER_SECOND && !majken()->horse; i++) step_n(&S, 0, 0, 1);
    CHECK(majken()->horse && S.horse.rider == PLAYER_MAJKEN);
    for (i = 0; i < BUBBLE_GRACE; i++) step_n(&S, 0, 0, 1);
    CHECK(majken()->hurt == 0 && majken()->grace == 0);
    /* thrown by a knock, with as much of the blinking left: past it, down on the ground */
    horse_setup();
    majken()->b.y = FX(L.ground_y - BUBBLE_ABOVE);
    majken()->b.ground = 0;
    majken()->hurt = BUBBLE_GRACE;
    for (i = 0; i < 2 * STEPS_PER_SECOND && !majken()->b.ground; i++) step_n(&S, 0, 0, 1);
    CHECK(majken()->b.ground && !majken()->horse && S.horse.rider < 0);
    /* (and with the blinking over she lands on it from there: the fall itself is one that mounts) */
    horse_setup();
    majken()->b.y = FX(L.ground_y - BUBBLE_ABOVE);
    majken()->b.ground = 0;
    for (i = 0; i < 2 * STEPS_PER_SECOND && !majken()->horse; i++) step_n(&S, 0, 0, 1);
    CHECK(majken()->horse);
}

static void test_horse_ride_into_water(void)
{
    int i, dove = 0;
    horse_setup();
    CHECK(S.horse.home == 300 && S.horse.phase == HORSE_GRAZE);
    mount_majken();
    CHECK(majken()->horse && S.horse.rider == PLAYER_MAJKEN);
    CHECK(majken()->b.y == FX(L.ground_y - HORSE_BACK));
    /* it rears, then runs off with her, fast */
    step_n(&S, 0, 0, HORSE_REAR_TICKS + STEPS_PER_SECOND);
    CHECK(S.horse.phase == HORSE_GALLOP);
    CHECK(px_per_s(S.horse.vx) > MAJKEN_RUN);
    CHECK(majken()->horse && fx_abs(majken()->b.x - S.horse.x) < FX(10));
    /* she stays on: into the water with it */
    for (i = 0; i < 4 * STEPS_PER_SECOND; i++) {
        step_n(&S, 0, 0, 1);
        if (S.horse.phase == HORSE_DIVE) dove = 1;
    }
    CHECK(dove);
    CHECK(!majken()->horse);
    CHECK(majken()->horses == MAX_HORSES - 1);
    CHECK(majken()->b.x < FX(900)); /* back on the bank */
    /* and later it grazes again where it was */
    step_n(&S, 0, 0, HORSE_RETURN_TICKS);
    CHECK(S.horse.phase == HORSE_GRAZE && S.horse.x == FX(300));
}

/* Over the bog it bolts: the one in front calms it with four presses of the down key on an
   even beat; pressing too fast starts the count again, and the one behind cannot calm it. */
static void test_horse_bolt_calm(void)
{
    int k;
    horse_setup();
    mount_majken();
    S.horse.phase = HORSE_GALLOP;
    S.horse.bolt = HORSE_BOLT_TICKS;
    for (k = 0; k < HORSE_CALM_PRESSES - 1; k++) {
        horse_calm_press(&S, PLAYER_MAJKEN);
        S.horse.calm_t = HORSE_BEAT_MIN + 2;
    }
    CHECK(S.horse.bolt > 0 && S.horse.calm == HORSE_CALM_PRESSES - 1);
    S.horse.calm_t = 2; /* too fast: no beat */
    horse_calm_press(&S, PLAYER_MAJKEN);
    CHECK(S.horse.bolt > 0 && S.horse.calm == 1);
    horse_calm_press(&S, PLAYER_LASSE); /* not on it in front */
    CHECK(S.horse.calm == 1);
    for (k = 0; k < HORSE_CALM_PRESSES - 1; k++) {
        S.horse.calm_t = HORSE_BEAT_MIN + 2;
        horse_calm_press(&S, PLAYER_MAJKEN);
    }
    CHECK(S.horse.bolt == 0 && S.horse.bolt_next == HORSE_BOLT_EVERY);
    /* bolting it runs faster than it gallops */
    S.horse.bolt = HORSE_BOLT_TICKS;
    S.scroll = 1;
    S.horse.bolt_next = 0;
    step_n(&S, 0, 0, STEPS_PER_SECOND);
    CHECK(S.horse.phase != HORSE_GALLOP || S.horse.vx > HORSE_SPEED);
}

/* A flower on the ground is picked from the horse's back as it runs past. */
static void test_horse_picks_flowers(void)
{
    int i;
    horse_setup();
    S.pickups[0].active = 1;
    S.pickups[0].kind = PICKUP_FLOWER;
    S.pickups[0].flower = 3;
    S.pickups[0].x = FX(600);
    S.pickups[0].y = FX(L.ground_y);
    mount_majken();
    CHECK(majken()->horse);
    for (i = 0; i < 2 * STEPS_PER_SECOND && S.pickups[0].active; i++) step_n(&S, 0, 0, 1);
    CHECK(!S.pickups[0].active && (S.flowers & (1 << 3)));
}

/* Jumping off in time: far out over the water, higher than from the ground. */
static void test_horse_jump_off(void)
{
    int i;
    fx top = FX(L.ground_y);
    horse_setup();
    mount_majken();
    for (i = 0; i < 6 * STEPS_PER_SECOND && S.horse.x < FX(840); i++) step_n(&S, 0, 0, 1);
    step_n(&S, 0, IN_JUMP, 1);
    CHECK(!majken()->horse && S.horse.rider < 0);
    for (i = 0; i < 2 * STEPS_PER_SECOND && !majken()->b.ground; i++) {
        step_n(&S, 0, IN_LEFT, 1); /* the horse's speed carries her: she cannot turn back */
        if (majken()->b.y < top) top = majken()->b.y;
        if (over_water(&S, majken()->b.x) >= 0 && majken()->b.y > FX(L.ground_y)) break;
    }
    printf("       off the horse: %.0f px high, out to x %.0f\n", px(FX(L.ground_y) - top), px(majken()->b.x));
    CHECK(px(FX(L.ground_y) - top) > 120);
    CHECK(majken()->b.x > FX(1060));
    CHECK(majken()->horses == MAX_HORSES);
}

/* On the horse, creatures in the way scatter, and nothing hurts the rider. */
static void test_horse_scatters_creatures(void)
{
    creature_t *e;
    int i;
    horse_setup();
    e = add_creature(&S, CREATURE_VITTRA, 600, L.ground_y, -1);
    mount_majken();
    for (i = 0; i < 3 * STEPS_PER_SECOND && S.horse.x < FX(700); i++) step_n(&S, 0, 0, 1);
    CHECK(e->gone || e->stun > 0);
    CHECK(majken()->horses == MAX_HORSES);
}

/* With Majken on his shoulders Lasse does not get on; walking past it, nobody does. */
static void test_horse_not_from_the_side(void)
{
    horse_setup();
    lasse()->b.x = FX(200);
    step_n(&S, IN_RIGHT, 0, 2 * STEPS_PER_SECOND);
    CHECK(!lasse()->horse && S.horse.phase == HORSE_GRAZE);
}

/* The hidden music box: out of reach alone, reached from his shoulders. */
static void test_secret_box(void)
{
    int i, best = 0;
    setup(0);
    S.secret_x = 300;
    /* alone she jumps straight up under it, and does not reach it */
    step_n(&S, 0, IN_JUMP, 1);
    for (i = 0; i < 2 * STEPS_PER_SECOND; i++) step_n(&S, 0, 0, 1);
    CHECK(!S.secret_found);
    /* nor does he, jumping with her on his shoulders */
    setup(0);
    S.secret_x = 300;
    climb_on();
    CHECK(majken()->riding);
    step_n(&S, IN_JUMP, 0, 1);
    for (i = 0; i < 2 * STEPS_PER_SECOND; i++) step_n(&S, 0, 0, 1);
    CHECK(!S.secret_found);
    /* from his shoulders she reaches it */
    CHECK(majken()->riding);
    step_n(&S, 0, IN_JUMP, 1);
    for (i = 0; i < 2 * STEPS_PER_SECOND && !S.secret_found; i++) {
        int h = S.ground_y - FX_INT(majken()->b.y);
        if (h > best) best = h;
        step_n(&S, 0, 0, 1);
    }
    CHECK(S.secret_found == 1);
    (void)best;
    /* every region's first level has one, away from anything to climb on */
    for (i = 1; i <= 6; i++) CHECK(secret_x_for(LEVELS[first_level_of(i)].id) > 0);
}

/* The easy setting: the väsen at half speed, and a lost horse comes back after a while. */
static void test_easy(void)
{
    int i;
    setup(0);
    S.easy = 1;
    lasse()->horses = MAX_HORSES - 1;
    for (i = 0; i < EASY_REGEN + 2; i++) step_n(&S, 0, 0, 1);
    CHECK(lasse()->horses == MAX_HORSES);
    setup(0);
    lasse()->horses = MAX_HORSES - 1;
    for (i = 0; i < EASY_REGEN + 2; i++) step_n(&S, 0, 0, 1);
    CHECK(lasse()->horses == MAX_HORSES - 1);
}

/* The figures ask for abilities (figure.h): Lasse and Majken have the ones they always had, and
   the first pair puts them in the slots they always had. */
static void test_figures(void)
{
    setup(0);
    CHECK(lasse()->b.type == CHAR_LASSE && majken()->b.type == CHAR_MAJKEN);
    CHECK(pair_figure(PAIR_LASSE_MAJKEN, 0) == CHAR_LASSE && pair_figure(PAIR_LASSE_MAJKEN, 1) == CHAR_MAJKEN);
    CHECK(who_can(&S, CAN_CARRY) == PLAYER_LASSE && who_can(&S, CAN_LIFT) == PLAYER_LASSE);
    CHECK(who_can(&S, CAN_BREAK) == PLAYER_LASSE && who_can(&S, KIT_KEY) == PLAYER_LASSE);
    CHECK(who_can(&S, CAN_RIDE) == PLAYER_MAJKEN && who_can(&S, CAN_PUSH) == PLAYER_MAJKEN);
    CHECK(who_can(&S, CAN_CRAWL) == PLAYER_MAJKEN && who_can(&S, KIT_SLING) == PLAYER_MAJKEN);
    CHECK(!player_can(&S, PLAYER_LASSE, CAN_RIDE) && !player_can(&S, PLAYER_MAJKEN, CAN_CARRY));
    CHECK(big_one(&S) == PLAYER_LASSE);
    CHECK(!figure_can(CHAR_MOSS, CAN_CARRY | CAN_RIDE | KIT_KEY | KIT_SLING));
}

/* the level with a pair (PAIR_*): both standing at 300 side by side */
static void setup_pair(int32_t pair)
{
    carry_t c;
    flat_level(&L);
    memset(&c, 0, sizeof c);
    c.pair = pair;
    game_init_carry(&S, &L, 1, &c);
    S.moss.b.x = FX(3900);
    S.players[0].b.x = S.players[1].b.x = FX(300);
}

/* Stina (docs/FIGURER.md): with Lasse she rides and pushes; with Majken, Majken carries and
   lifts in Lasse's stead, and Stina rides and pushes */
static void test_stina_pairs(void)
{
    setup_pair(PAIR_LASSE_STINA);
    CHECK(S.players[0].b.type == CHAR_LASSE && S.players[1].b.type == CHAR_STINA);
    CHECK(who_can(&S, CAN_CARRY) == 0 && who_can(&S, CAN_LIFT) == 0 && who_can(&S, KIT_KEY) == 0);
    CHECK(who_can(&S, CAN_RIDE) == 1 && who_can(&S, CAN_PUSH) == 1 && who_can(&S, KIT_WHISTLE) == 1);
    CHECK(who_can(&S, KIT_SLING) < 0 && player_can(&S, 1, CAN_FLOAT) && player_can(&S, 1, CAN_CRAWL));
    setup_pair(PAIR_MAJKEN_STINA);
    CHECK(S.players[0].b.type == CHAR_MAJKEN && S.players[1].b.type == CHAR_STINA && big_one(&S) == 0);
    CHECK(player_can(&S, 0, CAN_CARRY) && player_can(&S, 0, CAN_LIFT) && !player_can(&S, 0, CAN_RIDE) && !player_can(&S, 0, CAN_PUSH));
    CHECK(player_can(&S, 1, CAN_RIDE) && player_can(&S, 1, CAN_PUSH) && !player_can(&S, 1, CAN_CARRY));
    CHECK(who_can(&S, KIT_KEY) < 0 && who_can(&S, KIT_SLING) == 0 && who_can(&S, KIT_WHISTLE) == 1);
    CHECK(body_tuning(&S.players[1].b)->jump < body_tuning(&S.players[0].b)->jump);
    CHECK(figure_push(CHAR_STINA) > figure_push(CHAR_MAJKEN) && figure_push(CHAR_MAJKEN) > figure_push(CHAR_LASSE));
    CHECK(pair_figure(99, 0) == CHAR_LASSE); /* an unknown pair: the first */
}

/* Stina's whistle: the wave goes far straight ahead and knocks a creature over a short while */
static void test_stina_wave(void)
{
    creature_t *e;
    int i;
    setup_pair(PAIR_LASSE_STINA);
    S.players[0].b.x = FX(100);
    S.players[1].b.dir = 1;
    e = add_creature(&S, CREATURE_VITTRA, 550, 380, -1);
    e->dir = 1;
    step_n(&S, 0, IN_ATTACK, 1);
    CHECK(count_projectiles(&S, PROJ_WAVE) == 1);
    for (i = 0; i < STEPS_PER_SECOND && e->stun <= 0; i++) step_n(&S, 0, 0, 1);
    CHECK(e->stun > 0 && e->stun <= WAVE_STUN_TICKS);
    CHECK(count_projectiles(&S, PROJ_WAVE) == 0);
}

/* No long tone: ↓ + attack is the wave, and the wave lulls a will-o'-wisp in its way */
static void test_stina_wave_lulls(void)
{
    creature_t *wisp;
    player_t *st;
    int i;
    setup_pair(PAIR_MAJKEN_STINA);
    st = &S.players[1];
    st->b.dir = 1;
    wisp = add_creature(&S, CREATURE_WISP, FX_INT(st->b.x) + 140, FX_INT(st->b.y) - WAVE_HAND_Y, -1);
    step_n(&S, 0, IN_DOWN | IN_ATTACK, 1);
    CHECK(count_projectiles(&S, PROJ_WAVE) == 1);
    for (i = 0; i < STEPS_PER_SECOND && wisp->stun <= 0; i++) step_n(&S, 0, 0, 1);
    CHECK(wisp->stun > 0 && wisp->stun_kind == STUN_SLEEP);
}

/* Majken carries Stina on her back, lower than on Lasse's shoulders */
static void test_majken_carries_stina(void)
{
    int i;
    setup_pair(PAIR_MAJKEN_STINA);
    step_n(&S, 0, IN_JUMP, 1);
    for (i = 0; i < STEPS_PER_SECOND && !S.players[1].riding; i++) step_n(&S, 0, 0, 1);
    CHECK(S.players[1].riding);
    CHECK(S.players[0].b.y - S.players[1].b.y == FX(SHOULDER_Y_SMALL));
}

/* A human-like player's presses come through its own reaction time (bot_t.delay), longer than
   its persona's shortest. The slow little child still presses ↓ once for a stone, and does not
   set it down again as soon as it is up, or lift it again as soon as it is down. */
static void test_slow_hands_press_once(void)
{
    int l, seed, lifts = 0, again = 0;
    for (l = 0; l < LEVEL_COUNT; l++)
        if (LEVELS[l].id == 0x51) break;
    CHECK(l < LEVEL_COUNT);
    for (seed = 1; seed <= 3; seed++) {
        bot_t b[NUM_PLAYERS];
        int holder[MAX_STONES], lift_at[MAX_STONES], put_at[MAX_STONES], i, k, step;
        CHECK(level_load(&L, LEVELS[l].data, *LEVELS[l].size) == 0);
        game_init(&S, &L, (uint32_t)seed);
        CHECK(S.stone_count > 0);
        for (k = 0; k < S.player_count; k++) bot_init(&b[k], &BOT_SMALL_CHILD, k, (uint32_t)seed);
        for (i = 0; i < MAX_STONES; i++) holder[i] = -1, lift_at[i] = put_at[i] = -1000;
        for (step = 0; step < S.night_full && !S.cleared && !S.lost; step++) {
            input_t in[NUM_PLAYERS] = { 0 };
            for (k = 0; k < S.player_count; k++) in[k] = bot_input(&b[k], &S);
            game_step(&S, in);
            for (i = 0; i < S.stone_count; i++) {
                int h = S.stones[i].holder;
                if (h >= 0 && holder[i] < 0) {
                    lifts++;
                    lift_at[i] = step;
                    if (step - put_at[i] <= 40) again++;
                }
                if (h < 0 && holder[i] >= 0) {
                    put_at[i] = step;
                    if (step - lift_at[i] <= 40) again++;
                }
                holder[i] = h;
            }
        }
    }
    printf("    litet barn: %d lifts, %d undone at once\n", lifts, again);
    CHECK(lifts > 0);
    CHECK(again * 2 < lifts);
}

/* And its hop from pad to pad stays decided until the press has come through: it does not plan
   anew meanwhile and take off backing or from a standstill, down into the water. */
static void test_slow_hop_keeps_its_run(void)
{
    int l, seed, hops = 0, still = 0;
    for (l = 0; l < LEVEL_COUNT; l++)
        if (LEVELS[l].id == 0x31) break;
    CHECK(l < LEVEL_COUNT);
    for (seed = 1; seed <= 3; seed++) {
        bot_t b[NUM_PLAYERS];
        int k, step, w, ground[NUM_PLAYERS] = { 0 };
        CHECK(level_load(&L, LEVELS[l].data, *LEVELS[l].size) == 0);
        game_init(&S, &L, (uint32_t)seed);
        CHECK(S.lily_count > 0);
        for (k = 0; k < S.player_count; k++) bot_init(&b[k], &BOT_SMALL_CHILD, k, (uint32_t)seed);
        for (step = 0; step < S.night_full && !S.cleared && !S.lost; step++) {
            input_t in[NUM_PLAYERS] = { 0 };
            for (k = 0; k < S.player_count; k++) in[k] = bot_input(&b[k], &S);
            game_step(&S, in);
            for (k = 0; k < S.player_count; k++) {
                const body_t *me = &S.players[k].b;
                /* a jump of its own, from the bank's edge or from a pad */
                if (ground[k] && !me->ground && me->vy < 0)
                    for (w = 0; w < S.water_count; w++)
                        if (me->x > FX(S.waters[w].x0 - 60) && me->x < FX(S.waters[w].x1)) {
                            hops++;
                            if (me->vx <= 0) still++;
                        }
                ground[k] = me->ground;
            }
        }
    }
    printf("    litet barn: %d hops over the water, %d of them without a run\n", hops, still);
    CHECK(hops > 0);
    CHECK(still * 5 < hops);
}

const test_case TOGETHER_TESTS[] = {
    { "out of breath on his shoulders, she is off them", test_rests_off_the_shoulders },
    { "the easy setting: a badger digs at half the pace", test_easy_badger },
    { "Lasse and Majken have the abilities they always had", test_figures },
    { "Stina's pairs: who carries, rides, lifts and pushes", test_stina_pairs },
    { "Stina's whistle sends a wave far ahead", test_stina_wave },
    { "no long tone: the wave lulls a will-o'-wisp", test_stina_wave_lulls },
    { "Majken carries Stina on her back", test_majken_carries_stina },
    { "the hidden music box is reached only from his shoulders", test_secret_box },
    { "the easy setting gives a lost horse back", test_easy },
    { "on Baeckahaesten into the water", test_horse_ride_into_water },
    { "let go by the bubble over Baeckahaesten: up on it", test_horse_from_the_bubble },
    { "over the bog the horse bolts, and down on a beat calms it", test_horse_bolt_calm },
    { "off Baeckahaesten in time, far out over the water", test_horse_jump_off },
    { "a flower on the ground is picked from Baeckahaesten's back", test_horse_picks_flowers },
    { "Baeckahaesten scatters creatures", test_horse_scatters_creatures },
    { "nobody gets on Baeckahaesten from the side", test_horse_not_from_the_side },
    { "two computer players carry each other over deep water", test_bots_carry_over },
    { "a computer player starts each level afresh", test_bot_new_level },
    { "two at one keyboard: the computer plays a figure left alone, and gives it back", test_takeover },
    { "two at one keyboard beside the computer's Stina: a place left alone is taken", test_takeover_beside_computer },
    { "Majken jumps onto Lasse's shoulders and rides along", test_climb_on },
    { "walking past him she does not climb on", test_no_climb_from_the_side },
    { "from his shoulders she jumps much higher", test_jump_from_shoulders },
    { "down from his shoulders, and shooting from up there", test_get_down_and_shoot },
    { "the shoulder throw sends her high and far", test_shoulder_throw },
    { "she falls off when he is knocked", test_falls_off_when_he_is_hurt },
    { "he carries her over deep water", test_carry_over_water },
    { "left in the water: he wades out, she falls in", test_left_in_the_water },
    { "a slow human-like player presses once for the stone", test_slow_hands_press_once },
    { "a slow human-like player's hop over the pads keeps its run", test_slow_hop_keeps_its_run },
    { 0, 0 }
};

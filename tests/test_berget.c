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
    CHECK(S.stone_count == 4 && S.gate_count == 4 && S.plate_count == 3 && S.cave_count == 2);
    for (g = 0; g < S.gate_count; g++) {
        CHECK(gate_closed(&S, g));
        if (S.gates[g].plate < 0) cliffs++;
    }
    CHECK(cliffs == 1 && S.gates[S.plates[0].gate].plate == 0 && S.gates[S.plates[1].gate].plate == 1);
    /* the first plate lies on the ground; the tower's up on a ledge, latched */
    CHECK(S.plates[0].y == S.ground_y && !S.plates[0].latch);
    CHECK(S.plates[1].latch && S.plates[1].y == S.ground_y - 190);
    CHECK(L.check_count == 2);
    /* a level without stones has none */
    level_load(&L, LEVELS[3].data, *LEVELS[3].size); /* Skogen 2-1 */
    game_init(&S, &L, 1);
    CHECK(S.stone_count == 0 && S.gate_count == 0 && S.cave_count == 0);
}

/* blinking after the bubble let go he lifts a stone as ever; knocked, he does not */
static void test_stone_in_bubble_grace(void)
{
    stone_t *st;
    berget(1);
    st = &S.stones[0];
    st->x = FX(5560);
    place(st->x - FX(20));
    run(0, 3);
    S.players[PLAYER_LASSE].hurt = HURT_TICKS;
    run(IN_DOWN, 1);
    CHECK(st->holder < 0);
    run(0, 1);
    S.players[PLAYER_LASSE].hurt = S.players[PLAYER_LASSE].grace = BUBBLE_GRACE;
    run(IN_DOWN, 1);
    CHECK(S.players[PLAYER_LASSE].hurt > 0 && st->holder == PLAYER_LASSE && stone_held(&S, PLAYER_LASSE));
}

/* ↓ beside a stone lifts it; it goes where he goes; ↓ sets it down in front of him; attack
   throws it */
static void test_stone_lift_carry_throw(void)
{
    stone_t *st;
    fx x;
    berget(1);
    st = &S.stones[0];
    st->x = FX(5560); /* open ground with nothing to land on */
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

/* both players' input for n steps */
static void run2(input_t lasse, input_t majken, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        input_t in[NUM_PLAYERS] = { lasse, majken };
        game_step(&S, in);
    }
}

static void put_majken(fx x, fx y)
{
    body_t *m = &S.players[PLAYER_MAJKEN].b;
    m->x = x;
    m->y = y;
    m->vx = m->vy = 0;
    m->ground = 1;
    m->dir = 1;
}

/* the stones out of the way, but one lying at x on the ground */
static stone_t *one_stone(fx x)
{
    int i;
    for (i = 1; i < S.stone_count; i++) {
        S.stones[i].x = FX(100 + 40 * i);
        S.stones[i].y = FX(S.ground_y);
    }
    S.stones[0].x = x;
    S.stones[0].y = FX(S.ground_y);
    S.stones[0].ground = 1;
    S.stones[0].holder = -1;
    return &S.stones[0];
}

/* Majken leans on a stone a moment and then pushes it; Lasse walks past it; a gate or a stone on
   top stops it; she gets up on it with a jump */
static void test_stone_push(void)
{
    stone_t *st;
    const body_t *m = &S.players[PLAYER_MAJKEN].b;
    fx x;
    berget(1);
    st = one_stone(FX(5560));
    place(FX(5000));
    put_majken(st->x - FX(70), FX(S.ground_y));
    run2(0, IN_RIGHT, 30);
    CHECK(m->x == st->x - FX(STONE_W / 2 + BODY_HALF_W) && st->x == FX(5560)); /* stopped, leaning */
    run2(0, IN_RIGHT, STONE_PUSH_DELAY + 50);
    CHECK(st->x > FX(5590) && st->x < FX(5660) && st->ground && m->x == st->x - FX(STONE_W / 2 + BODY_HALF_W));
    /* let go: it stays */
    x = st->x;
    run2(0, 0, 20);
    CHECK(st->x == x);
    /* from the other side it goes back */
    put_majken(st->x + FX(60), FX(S.ground_y));
    S.players[PLAYER_MAJKEN].b.dir = -1;
    run2(0, IN_LEFT, STONE_PUSH_DELAY + 40);
    CHECK(st->x < x);
    /* Lasse walks past */
    place(st->x - FX(80));
    run(IN_RIGHT, 80);
    CHECK(S.players[PLAYER_LASSE].b.x > st->x + FX(40));
    /* a stone on it: too heavy */
    S.stones[1].x = st->x;
    S.stones[1].y = st->y - FX(STONE_H) - FX(10);
    S.stones[1].ground = 0;
    run2(0, 0, 20);
    CHECK(S.stones[1].ground && S.stones[1].y == st->y - FX(STONE_H));
    x = st->x;
    put_majken(st->x - FX(70), FX(S.ground_y));
    run2(0, IN_RIGHT, STONE_PUSH_DELAY + 60);
    CHECK(st->x == x && m->x == st->x - FX(STONE_W / 2 + BODY_HALF_W));
    /* she jumps up on it */
    S.stones[1].x = FX(200);
    S.stones[1].y = FX(S.ground_y);
    run2(0, IN_JUMP | IN_RIGHT, 12);
    run2(0, 0, 30);
    CHECK(body_on_stone(&S, m) && m->y == st->y - FX(STONE_H));
    /* against a cliff it does not go */
    {
        int g;
        for (g = 0; g < S.gate_count && S.gates[g].plate >= 0; g++) {
        }
        st = one_stone(FX(S.gates[g].x - GATE_W / 2 - STONE_W / 2));
        x = st->x;
        place(FX(200));
        put_majken(st->x - FX(60), FX(S.ground_y));
        run2(0, IN_RIGHT, STONE_PUSH_DELAY + 60);
        CHECK(st->x == x);
    }
}

/* The tower: Lasse lifts the stone Majken stands on and carries her; with her on it he does
   not throw it; from up there she jumps onto the ledge, where his shoulders do not reach; the
   plate up there lets the roots go for good */
static void test_tower(void)
{
    const plate_t *pl;
    stone_t *st;
    const body_t *m = &S.players[PLAYER_MAJKEN].b, *l = &S.players[PLAYER_LASSE].b;
    fx mid;
    int g, i;
    berget(1);
    pl = &S.plates[1];
    g = pl->gate;
    mid = FX((pl->x0 + pl->x1) / 2);
    /* from his shoulders under the plate she does not reach it */
    place(mid);
    put_majken(mid, l->y - FX(MOUNT_LOW + 20));
    S.players[PLAYER_MAJKEN].b.ground = 0;
    run2(0, 0, 10);
    CHECK(S.players[PLAYER_MAJKEN].riding);
    run2(0, IN_JUMP, 1);
    run2(0, 0, 80);
    CHECK(m->y > FX(pl->y) + FX(50));
    /* she stands on a stone; he lifts it with her on it */
    berget(1);
    st = one_stone(mid - FX(200));
    place(st->x - FX(30));
    put_majken(st->x, st->y - FX(STONE_H));
    run2(0, 0, 3);
    CHECK(body_on_stone(&S, m));
    run2(IN_DOWN, 0, 1);
    run2(0, 0, 2);
    CHECK(st->holder == PLAYER_LASSE && m->ground && m->y == l->y - FX(STONE_CARRY_Y + STONE_H));
    /* he carries her: she goes with him */
    run2(IN_RIGHT, 0, 30);
    run2(0, 0, 20);
    CHECK(m->ground && m->y == st->y - FX(STONE_H) && fx_abs(m->x - st->x) < FX(STONE_W / 2));
    /* attack does not throw it with her on it */
    run2(IN_ATTACK, 0, 1);
    run2(0, 0, 5);
    CHECK(st->holder == PLAYER_LASSE && m->y == st->y - FX(STONE_H));
    /* under the plate she jumps up onto the ledge */
    for (i = 0; i < 200 && fx_abs(l->x - mid) > FX(4); i++) run2(l->x < mid ? IN_RIGHT : IN_LEFT, 0, 1);
    run2(0, 0, 30);
    CHECK(m->y == st->y - FX(STONE_H));
    run2(0, IN_JUMP, 1);
    run2(0, 0, 60);
    CHECK(m->ground && m->y == FX(pl->y) && st->holder == PLAYER_LASSE);
    /* on the plate the roots rise; once they are up they stay up */
    run2(0, 0, GATE_OPEN_TICKS);
    CHECK(!gate_closed(&S, g));
    run2(0, IN_RIGHT, 150);
    CHECK(!gate_closed(&S, g) && m->y == FX(S.ground_y) && m->x > FX(S.gates[g].x));
    run(IN_RIGHT, 150);
    CHECK(l->x > FX(S.gates[g].x + 40));
}

/* set down with her on it, she comes down with it */
static void test_tower_set_down(void)
{
    stone_t *st;
    const body_t *m = &S.players[PLAYER_MAJKEN].b;
    berget(1);
    st = one_stone(FX(5560));
    place(st->x - FX(30));
    put_majken(st->x, st->y - FX(STONE_H));
    run2(0, 0, 3);
    run2(IN_DOWN, 0, 1);
    run2(0, 0, 3);
    CHECK(st->holder == PLAYER_LASSE);
    run2(IN_DOWN, 0, 1);
    run2(0, 0, 20);
    CHECK(st->holder < 0 && st->ground && m->ground && m->y == st->y - FX(STONE_H) && body_on_stone(&S, m));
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

/* two human-like bots: they learn the stones and the tower (from the tips, or by trying) and
   mostly get through */
static void test_berget_humans(void)
{
    int seed, cleared = 0, by_trying = 0;
    for (seed = 1; seed <= 8; seed++) {
        bot_t a, b;
        int n = 0, k = first_level_of(5), knew[2] = { 0, 0 }, j;
        level_load(&L, LEVELS[k].data, *LEVELS[k].size);
        game_init(&S, &L, seed);
        bot_init(&a, &BOT_HUMAN_CALM, PLAYER_LASSE, seed);
        bot_init(&b, &BOT_HUMAN_EAGER, PLAYER_MAJKEN, seed);
        CHECK(a.knows == 0 && b.knows == 0);
        while (n++ < 24000 && !S.cleared && !S.lost) {
            input_t in[NUM_PLAYERS];
            in[0] = bot_input(&a, &S);
            in[1] = bot_input(&b, &S);
            game_step(&S, in);
            for (j = 0; j < 2; j++) {
                const bot_t *bb = j ? &b : &a;
                if (bb->knows != knew[j] && bb->reading == 0) by_trying++;
                knew[j] = bb->knows;
            }
        }
        cleared += S.cleared;
        CHECK(!S.cleared || (a.knows & 3) == 3); /* Lasse cannot have done it without both */
    }
    CHECK(cleared >= 6);
    CHECK(by_trying > 0);
}

/* The heap at the end of 5-1: Lasse does not get through; Majken walking is stopped too, but
   crawls in (or slides in and crawls on), slowly and without jumping; on the plate past it the
   heap rises for good. While it is down, the bubble does not take him past it. */
/* 5-1's third stone sits wedged: lifting and pushing only say so, until a belly flop beside it */
static void test_stuck_stone(void)
{
    stone_t *st;
    int i, said = 0;
    berget(1);
    st = &S.stones[2];
    CHECK(st->stuck && !S.stones[0].stuck);
    place(st->x - FX(20));
    run(0, 2);
    run(IN_DOWN, 1);
    for (i = 0; i < S.event_count; i++) said |= S.events[i].type == EV_TEXT && S.events[i].id == STR_STONE_STUCK;
    CHECK(said && st->holder < 0);
    place(st->x - FX(60));
    run(IN_JUMP, 12);
    run(IN_DOWN, 1);
    for (i = 0; i < 80 && st->stuck; i++) run(0, 1);
    CHECK(!st->stuck);
    place(st->x - FX(20));
    run(IN_DOWN, 1);
    CHECK(st->holder == PLAYER_LASSE);
}

/* With Lasse there, Majken's slide tackle into a wedged stone does nothing at first; once someone
   has been by it STONE_HELP_TICKS (a small child as Lasse who cannot belly flop), it knocks it loose */
static int slide_at_stone(stone_t *st)
{
    const body_t *m = &S.players[PLAYER_MAJKEN].b;
    int i;
    S.players[PLAYER_LASSE].b.x = st->x - FX(900); /* far behind: only she is by it */
    put_majken(st->x - FX(300), FX(S.ground_y));
    for (i = 0; i < 200 && m->x < st->x - FX(130); i++) run2(0, IN_RIGHT, 1);
    run2(0, IN_RIGHT | IN_DOWN, 1);
    run2(0, IN_RIGHT, 40);
    return !st->stuck;
}

static void test_stuck_stone_helped(void)
{
    stone_t *st;
    berget(1);
    st = &S.stones[2];
    CHECK(st->stuck && st->stuck_t == 0);
    CHECK(!slide_at_stone(st));
    CHECK(st->stuck_t > 0 && st->stuck_t < STONE_HELP_TICKS); /* she was by it a while */
    st->stuck_t = STONE_HELP_TICKS;
    CHECK(slide_at_stone(st));
}

static void test_crack(void)
{
    int g = 3;
    const gate_t *gt;
    const body_t *l = &S.players[PLAYER_LASSE].b, *m = &S.players[PLAYER_MAJKEN].b;
    fx near, far;
    berget(1);
    gt = &S.gates[g];
    CHECK(gt->crack == 50 && gt->plate == 2 && S.plates[2].latch);
    near = FX(gt->x - gt->crack - BODY_HALF_W);
    far = FX(gt->x + gt->crack + BODY_HALF_W);
    /* he is stopped, and so is she on her feet */
    place(near - FX(60));
    run(IN_RIGHT, 60);
    CHECK(l->x == near);
    put_majken(near - FX(100), FX(S.ground_y));
    run2(0, IN_RIGHT, 60);
    CHECK(m->x == near && !S.players[PLAYER_MAJKEN].crawl);
    /* on all fours she goes in, slowly, and does not jump */
    run2(0, 0, 10); /* (pressing on the heap she still has her speed: ↓ would be a slide) */
    run2(0, IN_RIGHT | IN_DOWN, 10);
    CHECK(S.players[PLAYER_MAJKEN].crawl && m->x > near && fx_abs(m->vx) <= CRAWL_SPEED);
    run2(0, IN_RIGHT | IN_JUMP, 5); /* inside she stays down without ↓ */
    CHECK(S.players[PLAYER_MAJKEN].crawl && m->ground);
    run2(0, IN_RIGHT, 100);
    CHECK(m->x > far && !S.players[PLAYER_MAJKEN].crawl);
    /* running in, a slide takes her under, and she crawls on from where it stops */
    put_majken(near - FX(200), FX(S.ground_y));
    S.players[PLAYER_MAJKEN].cool = 0;
    run2(0, IN_RIGHT, 40);
    run2(0, IN_RIGHT | IN_DOWN, 1);
    CHECK(S.players[PLAYER_MAJKEN].slide > 0);
    run2(0, IN_RIGHT, 140);
    CHECK(m->x > far);
    /* Lasse alone, far behind her: no bubble over the heap */
    put_majken(far + FX(400), FX(S.ground_y));
    run2(0, 0, BUBBLE_DELAY + 20);
    CHECK(!S.players[PLAYER_LASSE].bubble && l->x < near + FX_ONE);
    /* on the plate: up, and it stays up when she steps off */
    put_majken(FX((S.plates[2].x0 + S.plates[2].x1) / 2), FX(S.ground_y));
    run2(0, 0, GATE_OPEN_TICKS + 2);
    CHECK(!gate_closed(&S, g));
    put_majken(far + FX(300), FX(S.ground_y));
    run2(IN_RIGHT, 0, 80);
    CHECK(!gate_closed(&S, g) && l->x > far);
}

/* Gångarna delar sig: a shelf of rock, gates on each way opened by plates on the other */
static int gangarna(void)
{
    int k;
    for (k = 0; k < LEVEL_COUNT; k++)
        if (LEVELS[k].page == PAGE_GANGARNA) break;
    CHECK(k < LEVEL_COUNT);
    if (k == LEVEL_COUNT) return k;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, 3);
    return k;
}

static void test_split_ways(void)
{
    int k = gangarna(), g, up = 0, down = 0;
    body_t *l = &S.players[PLAYER_LASSE].b, *m = &S.players[PLAYER_MAJKEN].b;
    fx shelf_y;
    CHECK(k == first_level_of(5) + 1 && LEVELS[k].id == 0x54 && LEVELS[k + 1].page == PAGE_TROLLET);
    CHECK(S.shelf_count == 1 && S.gate_count == 6 && S.plate_count == 6);
    shelf_y = FX(S.shelves[0].y);
    for (g = 0; g < S.gate_count; g++) {
        if (S.gates[g].bottom) up++;
        else down++;
        /* each gate's plate lies on the other way */
        CHECK((S.plates[S.gates[g].plate].y == S.shelves[0].y) == !S.gates[g].bottom);
    }
    CHECK(up == 3 && down == 3);

    /* the shelf carries from above */
    put_majken(FX(1100), shelf_y - FX(30));
    m->ground = 0;
    run2(0, 0, 40);
    CHECK(m->y == shelf_y && m->ground);
    /* and is a roof from below: Lasse's jump stops under it */
    place(FX(1100));
    run(IN_JUMP, 1);
    run(0, 60);
    CHECK(l->y == FX(S.ground_y));
    place(FX(1100));
    {
        fx top = l->y;
        int i;
        run(IN_JUMP, 1);
        for (i = 0; i < 60; i++) {
            run(IN_JUMP, 1);
            if (l->y < top) top = l->y;
        }
        CHECK(top >= FX(S.shelves[0].y + S.shelves[0].h + SHELF_HEAD));
    }

    /* the gate up on the shelf stops Majken up there, and not Lasse below it */
    gangarna();
    place(FX(1340));
    put_majken(FX(1340), shelf_y);
    run2(IN_RIGHT, IN_RIGHT, 80);
    CHECK(m->x < FX(1392) && l->x > FX(1420));
    /* the ground's gate stops Lasse, and not her above */
    gangarna();
    place(FX(1640));
    put_majken(FX(1640), shelf_y);
    S.gates[0].open = GATE_OPEN_TICKS; /* (behind her) */
    run2(IN_RIGHT, IN_RIGHT, 80);
    CHECK(l->x < FX(1692) && m->x > FX(1720));
    /* her plate up there opens his gate */
    gangarna();
    place(FX(1640));
    put_majken(FX(1570), shelf_y);
    run2(0, 0, GATE_OPEN_TICKS + 2);
    run2(IN_RIGHT, 0, 80);
    CHECK(l->x > FX(1720));
}

static void test_split_bots(void)
{
    static const bot_persona *const P[] = { &BOT_EXPERIENCED, &BOT_BEGINNER, &BOT_CHILD };
    int p, seed;
    for (p = 0; p < 3; p++)
        for (seed = 1; seed <= 3; seed++) {
            bot_t a, b;
            int n = 0, split = 0;
            gangarna();
            game_init(&S, &L, (uint32_t)seed);
            for (n = 0; n < MAX_CREATURES; n++) S.creatures[n].active = 0; /* the ways, not the creatures past them */
            n = 0;
            bot_init(&a, P[p], PLAYER_LASSE, (uint32_t)seed);
            bot_init(&b, P[p], PLAYER_MAJKEN, (uint32_t)seed + 7);
            while (n++ < TICKS(300000) && !S.cleared && !S.lost) {
                input_t in[NUM_PLAYERS];
                in[0] = bot_input(&a, &S);
                in[1] = bot_input(&b, &S);
                game_step(&S, in);
                if (S.players[1].b.x > FX(2000) && S.players[1].b.x < FX(3000) && S.players[1].b.y == FX(S.shelves[0].y) &&
                    S.players[0].b.y == FX(S.ground_y))
                    split = 1;
            }
            CHECK(S.cleared && split);
            if (!S.cleared || p == 2) printf("    %s %d: %s in %d s\n", P[p]->name, seed, S.cleared ? "through" : "stuck", n / 50);
        }
}

/* the helper: Mosslurven's tit comes with a tip when they stand stuck, shows the plate later,
   and flies back as soon as they get on */
static void test_helper(void)
{
    int g, i;
    const helper_t *h = &S.helper;
    const plate_t *pl;
    berget(3);
    g = S.plates[0].gate;
    pl = &S.plates[0];
    place(FX(S.gates[g].x - 150));
    S.players[PLAYER_MAJKEN].b.x = FX(pl->x0 - 300); /* off the plate */
    run(0, HELP_AFTER - 10);
    CHECK(h->phase == HELP_AWAY && helper_tip(&S) == STR_NONE);
    for (i = 0; i < 20 * STEPS_PER_SECOND && h->phase != HELP_TIP; i++) run(0, 1);
    CHECK(h->phase == HELP_TIP);
    CHECK(h->x == FX(S.gates[g].x) && h->y == FX(S.gates[g].top)); /* on the gate */
    CHECK(helper_tip(&S) == STR_HELP_PLATE);
    CHECK(game_hud_message_help(&S, 1) == STR_HELP_PLATE && game_hud_message_help(&S, 0) != STR_HELP_PLATE);
    run(0, HELP_SHOW_AFTER - HELP_AFTER - i);
    for (i = 0; i < 20 * STEPS_PER_SECOND && h->x != FX((pl->x0 + pl->x1) / 2); i++) run(0, 1);
    CHECK(h->phase == HELP_SHOW && h->x == FX((pl->x0 + pl->x1) / 2) && h->y == FX(pl->y)); /* on the plate */
    {
        int pips = 0;
        for (i = 0; i < 4 * STEPS_PER_SECOND; i++) {
            int e;
            run(0, 1);
            for (e = 0; e < S.event_count; e++)
                if (S.events[e].type == EV_SOUND && S.events[e].id == SFX_PIP && S.events[e].arg == HELP_PIP) pips++;
        }
        CHECK(pips >= 2);
    }
    /* Majken as a bot learns from it: she goes to the plate it sits on, and the gate opens */
    {
        static bot_t b;
        bot_init(&b, &BOT_CHILD, PLAYER_MAJKEN, 5);
        for (i = 0; i < 12 * STEPS_PER_SECOND && gate_closed(&S, g); i++) {
            input_t in[NUM_PLAYERS] = { 0, bot_input(&b, &S) };
            game_step(&S, in);
        }
        CHECK(!gate_closed(&S, g));
    }
    /* Lasse through the gate: they got on, and it flies back to him */
    run(IN_RIGHT, STEPS_PER_SECOND * 3 / 2);
    CHECK(h->phase == HELP_OUT || h->phase == HELP_AWAY);
    CHECK(helper_tip(&S) == STR_NONE);
    for (i = 0; i < 6 * STEPS_PER_SECOND; i++) run(0, 1);
    CHECK(h->phase == HELP_AWAY || h->phase == HELP_IN); /* (stood still again a while: fine either way) */
}

/* sitting down: after a long while still, or a shorter rest by a lit lantern post */
static void test_sitting(void)
{
    berget(4);
    place(FX(500));
    run(0, SIT_AFTER - 1);
    CHECK(!player_sits(&S, PLAYER_LASSE));
    run(0, 2);
    CHECK(player_sits(&S, PLAYER_LASSE) && player_sits(&S, PLAYER_MAJKEN));
    run(IN_RIGHT, 1);
    CHECK(!player_sits(&S, PLAYER_LASSE) && player_sits(&S, PLAYER_MAJKEN));
    /* by a lantern post they have passed: sooner */
    CHECK(S.post_count == 2);
    place(FX(S.post_x[0] + 20));
    S.players[PLAYER_LASSE].idle = S.players[PLAYER_MAJKEN].idle = 0;
    run(0, SIT_BY_POST + 2);
    CHECK(player_sits(&S, PLAYER_LASSE));
    CHECK(!player_sits(&S, PLAYER_MAJKEN)); /* (she is 160 behind, away from it) */
}

const test_case BERGET_TESTS[] = {
    { "they sit down when they rest a while", test_sitting },
    { "Mosslurven's tit helps those stuck: a tip, then where", test_helper },
    { "the split ways: a shelf, and gates opened from the other way", test_split_ways },
    { "two bots take a way each and open for each other", test_split_bots },
    { "Berget 5-1: stones, cliffs, a gate and two caves", test_berget_level },
    { "a stone: lifted, carried, set down, thrown, dropped", test_stone_lift_carry_throw },
    { "a stone: lifted while blinking out of a bubble", test_stone_in_bubble_grace },
    { "a stone is a step, and stones stand on stones", test_stone_step },
    { "a gate stops; its plate opens it", test_gate_plate },
    { "a cliff is climbed from a stone at its foot", test_cliff },
    { "a cave creaks at noise and its rocks fall", test_cave },
    { "Majken pushes a stone, and climbs it", test_stone_push },
    { "the tower: Lasse lifts the stone she stands on", test_tower },
    { "the tower: set down with her on it", test_tower_set_down },
    { "the heap: Majken crawls through its crack", test_crack },
    { "a wedged stone: a belly flop knocks it loose", test_stuck_stone },
    { "a wedged stone: after a while her slide tackle too", test_stuck_stone_helped },
    { "two bots get over Berget", test_berget_bots },
    { "two human-like bots learn Berget and get over it", test_berget_humans },
    { 0, 0 }
};

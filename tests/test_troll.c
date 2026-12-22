/* Bergtrollet, the meeting in Berget 5-2 (core/troll.c): the church bell rung by its ears while
   it roars, the stamp's rocks, the boulders, and the horn it drops. */
#include <string.h>
#include "test.h"
#include "campaign.h"
#include "bot.h"

static level_t L;
static game_state S;

static int troll_level(void)
{
    int l;
    for (l = 0; l < LEVEL_COUNT; l++)
        if (LEVELS[l].id == 0x52) return l;
    return -1;
}

static void meeting(uint32_t seed)
{
    int l = troll_level();
    CHECK(l >= 0);
    CHECK(level_load(&L, LEVELS[l].data, *LEVELS[l].size) == 0);
    game_init(&S, &L, seed);
}

static stone_t *bell(void)
{
    int i = troll_bell(&S);
    CHECK(i >= 0);
    return &S.stones[i < 0 ? 0 : i];
}

static void test_troll_level(void)
{
    int l = troll_level();
    CHECK(l > 1 && LEVELS[l - 2].id == 0x51 && LEVELS[l - 1].id == 0x54); /* after 5-1, where the bell was dropped, and the split ways */
    CHECK(LEVELS[l].page == PAGE_TROLLET && LEVELS[l].gives == GIVES_LUR);
    meeting(1);
    CHECK(L.kind == LEVEL_TROLL && S.troll.on && S.troll.phase == TROLL_WALK);
    CHECK(bell()->x == FX(TROLL_BELL_X) && bell()->holder < 0);
    CHECK(S.moss.escaped);
}

/* rung by its ears while it roars: it holds them and backs; far off, or not roaring, it laughs */
static void test_troll_ring(void)
{
    fx x;
    meeting(2);
    S.troll.phase = TROLL_WALK;
    troll_ring(&S, S.troll.x - FX(40));
    CHECK(S.troll.hits == 0);
    S.troll.phase = TROLL_ROAR;
    troll_ring(&S, S.troll.x - FX(TROLL_RING_NEAR + 20));
    CHECK(S.troll.hits == 0 && S.troll.phase == TROLL_ROAR);
    S.troll.x = FX(TROLL_HOME_X - 100);
    x = S.troll.x;
    troll_ring(&S, S.troll.x - FX(60));
    CHECK(S.troll.hits == 1 && S.troll.phase == TROLL_EARS);
    step_n(&S, 0, 0, TICKS(1200));
    CHECK(S.troll.x > x); /* it backed towards its gate */
}

/* steel or a cone on the bell lying before it rings it; in Lasse's arms it does not */
static void test_troll_bell_rings(void)
{
    stone_t *b;
    meeting(3);
    b = bell();
    S.troll.phase = TROLL_ROAR;
    S.troll.x = b->x + FX(80);
    CHECK(troll_bell_hit(&S, b->x + FX(5), b->y - FX(STONE_H / 2)));
    CHECK(S.troll.hits == 1);
    CHECK(!troll_bell_hit(&S, b->x + FX(60), b->y - FX(STONE_H / 2)));
    b->holder = PLAYER_LASSE;
    CHECK(!troll_bell_hit(&S, b->x, b->y - FX(STONE_H / 2)));
}

/* the bell landing hard rings: thrown before the roaring troll it counts */
static void test_troll_bell_thrown(void)
{
    stone_t *b;
    int n = 0;
    meeting(4);
    b = bell();
    b->holder = -1;
    b->ground = 0;
    b->x = S.troll.x - FX(70);
    b->y = FX(S.ground_y - 120);
    b->vy = 0;
    S.troll.phase = TROLL_ROAR;
    S.troll.t = 0;
    S.players[0].b.x = FX(40);
    S.players[1].b.x = FX(20);
    while (!b->ground && n++ < 100) step_n(&S, 0, 0, 1);
    CHECK(S.troll.hits == 1);
}

/* Thrown at the troll from anywhere before it the bell stops at its body and falls down by its
   feet: roaring, it hears it. Nor does the troll leave one that lies there out of reach behind it. */
static void test_troll_bell_not_past(void)
{
    static const int32_t FROM[4] = { 60, 100, 150, 220 };
    stone_t *b;
    int k, n;
    for (k = 0; k < 4; k++) {
        meeting(4);
        b = bell();
        S.troll.phase = TROLL_ROAR;
        S.players[0].b.x = S.troll.x - FX(FROM[k]);
        S.players[0].b.dir = 1;
        S.players[1].b.x = FX(20);
        b->holder = PLAYER_LASSE;
        b->ground = 0;
        step_n(&S, 0, 0, 1);
        step_n(&S, IN_RIGHT | IN_ATTACK, 0, 1);
        CHECK(b->holder < 0);
        for (n = 0; n < 100 && !b->ground; n++) step_n(&S, 0, 0, 1);
        CHECK(b->ground && b->x < S.troll.x && S.troll.x - b->x < FX(TROLL_RING_NEAR));
        CHECK(S.troll.hits == 1);
    }
    /* it lies before the troll at home, and the troll comes out as far as it dares */
    meeting(4);
    b = bell();
    b->x = S.troll.x - FX(70);
    S.players[0].b.x = S.players[1].b.x = FX(30);
    S.troll.t = -TICKS(20000);
    for (n = 0; n < TICKS(12000); n++) {
        S.players[0].horses = S.players[1].horses = MAX_HORSES;
        step_n(&S, 0, 0, 1);
    }
    CHECK(S.troll.x < FX(300) && b->x < S.troll.x + FX(30));
    /* and Lasse can ring it there with the key */
    S.players[0].b.x = S.troll.x - FX(TROLL_W / 2 + 8);
    S.players[0].b.vx = 0;
    S.players[0].b.dir = 1;
    S.players[0].hurt = S.players[0].resting = 0;
    S.troll.phase = TROLL_ROAR;
    S.troll.t = 0;
    step_n(&S, IN_ATTACK, 0, 1);
    step_n(&S, 0, 0, KEY_ATTACK_TICKS);
    CHECK(S.troll.hits == 1);
}

/* the boulder: who stands in its way loses a horse; who jumps over it does not */
static void test_troll_boulder(void)
{
    int h;
    meeting(5);
    S.troll.boulder = 1;
    S.troll.boulder_x = S.players[0].b.x + FX(40);
    S.troll.phase = TROLL_WALK;
    S.troll.t = -TICKS(10000); /* it does nothing else meanwhile */
    h = S.players[0].horses;
    step_n(&S, 0, 0, TICKS(600));
    CHECK(S.players[0].horses == h - 1);
    meeting(5);
    S.troll.boulder = 1;
    S.troll.boulder_x = S.players[0].b.x + FX(45); /* it passes under him at the top of the jump (at 35 it hit him
                                                      on the way up: Lasse, knocked back, found a horse) */
    S.troll.t = -TICKS(10000);
    h = S.players[0].horses;
    step_n(&S, IN_JUMP, 0, 6);
    step_n(&S, 0, 0, TICKS(800));
    CHECK(S.players[0].horses == h);
}

/* the stamp: rocks come down where the two stood */
static void test_troll_stomp(void)
{
    int j, near = 0;
    meeting(6);
    S.troll.phase = TROLL_STOMP;
    S.troll.t = 0;
    step_n(&S, 0, 0, TROLL_STOMP_UP + 1);
    CHECK(S.troll.rocks);
    for (j = 0; j < TROLL_ROCKS; j++) near |= fx_abs(FX(S.troll.rock_x[j]) - S.players[0].b.x) < FX(12);
    CHECK(near);
}

/* the third ring: it flees into the mountain, drops the horn, and the meeting is done */
static void test_troll_flees(void)
{
    int n = 0;
    meeting(7);
    S.troll.hits = TROLL_HITS - 1;
    S.troll.phase = TROLL_ROAR;
    troll_ring(&S, S.troll.x - FX(40));
    CHECK(S.troll.phase == TROLL_FLEE);
    while (!S.cleared && n++ < TROLL_FLEE_TICKS + 10) step_n(&S, 0, 0, 1);
    CHECK(S.cleared && S.sounds_found == 1);
}

/* From the first ring: a second boulder after the first, and a vittra that drags the bell off
   to the left until she is knocked down or scared */
static void test_troll_angrier(void)
{
    int n = 0, e;
    stone_t *b;
    meeting(3);
    S.troll.hits = 1;
    S.troll.phase = TROLL_ROLL;
    S.troll.t = 0;
    S.players[0].b.x = S.players[1].b.x = FX(30); /* out of the way */
    while (S.troll.phase == TROLL_ROLL && n++ < TICKS(5000)) {
        step_n(&S, 0, 0, 1);
        S.players[0].hurt = S.players[1].hurt = 0;
        S.players[0].horses = S.players[1].horses = 3;
    }
    CHECK(S.troll.boulder2 || S.troll.boulder2_x < S.troll.x);
    S.troll.vittra_away = 1;
    S.troll.phase = TROLL_EARS; /* it holds its ears a while: no more moves meanwhile */
    S.troll.t = 0;
    b = bell();
    b->x = FX(250);
    S.players[0].b.x = S.players[1].b.x = FX(420);
    step_n(&S, 0, 0, 2);
    e = S.troll.vittra;
    CHECK(creature_there(&S, e));
    for (n = 0; n < TICKS(9000) && !S.troll.vittra_drag; n++) {
        S.troll.phase = TROLL_EARS;
        S.troll.t = 0;
        step_n(&S, 0, 0, 1);
    }
    CHECK(S.troll.vittra_drag);
    {
        fx before = b->x;
        int i;
        for (i = 0; i < TICKS(1000); i++) {
            S.troll.t = 0;
            step_n(&S, 0, 0, 1);
        }
        CHECK(b->x < before - FX(15)); /* off with it */
    }
    creature_stun(&S, &S.creatures[e], STUN_FALL);
    step_n(&S, 0, 0, 1);
    CHECK(!S.troll.vittra_drag); /* she lets go */
    creature_scare(&S, &S.creatures[e]);
    step_n(&S, 0, 0, 2);
    CHECK(S.troll.vittra < 0 && S.troll.vittra_away > 0);
}

/* two computer players: Lasse carries the bell to the troll, and they ring it when it roars */
static void test_troll_bots(void)
{
    int seed, done = 0;
    for (seed = 1; seed <= 4; seed++) {
        bot_t a, b;
        int n = 0;
        meeting((uint32_t)seed);
        bot_init(&a, &BOT_EXPERIENCED, PLAYER_LASSE, (uint32_t)seed);
        bot_init(&b, &BOT_EXPERIENCED, PLAYER_MAJKEN, (uint32_t)seed);
        while (!S.cleared && !S.lost && n++ < TICKS(120000)) {
            input_t in[NUM_PLAYERS];
            in[0] = bot_input(&a, &S);
            in[1] = bot_input(&b, &S);
            game_step(&S, in);
        }
        done += S.cleared;
        CHECK(n < TICKS(70000)); /* in a minute or so */
    }
    CHECK(done == 4);
}

const test_case TROLL_TESTS[] = {
    { "the meeting with Bergtrollet", test_troll_level },
    { "the bell by its ears while it roars", test_troll_ring },
    { "steel or a cone rings the bell", test_troll_bell_rings },
    { "angrier: two boulders and a vittra after the bell", test_troll_angrier },
    { "the bell landing hard rings", test_troll_bell_thrown },
    { "the bell does not get past the troll", test_troll_bell_not_past },
    { "the troll's boulder", test_troll_boulder },
    { "the troll's stamp brings rocks down", test_troll_stomp },
    { "three rings, and it flees with the horn", test_troll_flees },
    { "two computer players ring the troll away", test_troll_bots },
    { 0, 0 },
};

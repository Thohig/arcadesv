/* The mine cart in Berget 5-3 (core/ride.c, VEHICLE_CART): one cart for both on three tracks.
   Majken sets the switches, Lasse ducks under the beams, both hop over the gaps, and a vittra on
   the rails is scared off ahead. A crash on a side track ends on the main track. */
#include <string.h>
#include "test.h"
#include "campaign.h"
#include "bot.h"

static level_t L;
static game_state S;

static int cart_level(void)
{
    int l;
    for (l = 0; l < LEVEL_COUNT; l++)
        if (LEVELS[l].id == 0x53) return l;
    return -1;
}

/* The cart with only `n` things in the tunnel, the first at z (whole units). */
static void tunnel(const obstacle_t *things, int n)
{
    int l = cart_level(), i;
    CHECK(l >= 0);
    CHECK(level_load(&L, LEVELS[l].data, *LEVELS[l].size) == 0);
    game_init(&S, &L, 1);
    S.obstacle_count = n;
    for (i = 0; i < n; i++) S.obstacles[i] = things[i];
}

static void run(int steps, input_t lasse, input_t majken)
{
    int i;
    for (i = 0; i < steps; i++) {
        input_t in[NUM_PLAYERS];
        in[PLAYER_LASSE] = lasse;
        in[PLAYER_MAJKEN] = majken;
        game_step(&S, in);
    }
}

/* until the cart has gone past z */
static void ride_to(int32_t z, input_t lasse, input_t majken)
{
    int i;
    for (i = 0; i < 2000 && S.ride_z <= FX(z); i++) run(1, lasse, majken);
}

static void test_cart_level(void)
{
    int l = cart_level();
    CHECK(l > 0 && LEVELS[l - 1].id == 0x52); /* behind Bergaporten, after the troll */
    CHECK(LEVELS[l].page == PAGE_GRUVAN);
    tunnel(0, 0);
    CHECK(L.kind == LEVEL_RIDE && L.vehicle == VEHICLE_CART && S.ride && S.ride_cart);
    CHECK(S.rafts[0].lane == 1 && S.rafts[1].lane == 1); /* both in the cart, on the main track */
}

static void test_cart_switch(void)
{
    const obstacle_t t[] = { { 300, 1, RIDE_SWITCH, 0 }, { 900, 1, RIDE_SWITCH, 0 } };
    tunnel(t, 2);
    run(1, IN_LEFT, 0); /* Lasse's left does nothing */
    run(1, 0, 0);
    CHECK(S.cart_choice == 0);
    run(1, 0, IN_RIGHT);
    run(1, 0, 0);
    run(1, 0, IN_RIGHT); /* a step at a time, and no further than the right track */
    run(1, 0, 0);
    CHECK(S.cart_choice == 1);
    ride_to(300, 0, 0);
    CHECK(S.rafts[0].lane == 2 && S.rafts[1].lane == 2 && S.cart_choice == 0);
    ride_to(900, 0, 0); /* the next switch, nothing picked: back to the main track */
    CHECK(S.rafts[0].lane == 1);
}

static void test_cart_beam(void)
{
    const obstacle_t t[] = { { 300, 0, RIDE_BEAM, 0 } };
    tunnel(t, 1);
    ride_to(300, IN_DOWN, 0); /* Lasse ducks; Majken is small enough */
    CHECK(S.rafts[0].crashes == 0);
    tunnel(t, 1);
    ride_to(300, 0, IN_DOWN);
    CHECK(S.rafts[0].crashes == 1 && S.rafts[1].crashes == 1); /* the cart stops for both */
}

static void hop_at(int32_t z, int lasse, int majken)
{
    ride_to(z - 60, 0, 0);
    run(1, lasse ? IN_JUMP : 0, majken ? IN_JUMP : 0);
    ride_to(z, 0, 0);
}

static void test_cart_gap(void)
{
    const obstacle_t t[] = { { 300, 1, RIDE_GAP, 0 } };
    int32_t night;
    tunnel(t, 1);
    hop_at(300, 1, 1);
    CHECK(S.rafts[0].crashes == 0);
    tunnel(t, 1);
    night = S.night;
    hop_at(300, 1, 0);
    CHECK(S.rafts[0].crashes == 1);
    CHECK(S.night - night <= NIGHT_OF(&S, RIDE_CRASH_NIGHT) + 400); /* once, not twice */
}

static void test_cart_vittra(void)
{
    const obstacle_t t[] = { { 800, 1, RIDE_VITTRA, 0 } };
    tunnel(t, 1);
    ride_to(800 - CART_SHOOT + 50, 0, 0);
    run(1, 0, IN_ATTACK);
    CHECK(S.obstacles[0].gone);
    ride_to(800, 0, 0);
    CHECK(S.rafts[0].crashes == 0);
    tunnel(t, 1);
    run(1, IN_ATTACK, 0); /* too far off */
    CHECK(!S.obstacles[0].gone);
    ride_to(800, 0, 0);
    CHECK(S.rafts[0].crashes == 1);
}

static void test_cart_derail(void)
{
    const obstacle_t t[] = { { 200, 1, RIDE_SWITCH, 0 }, { 500, 0, RIDE_VITTRA, 0 }, { 800, 0, RIDE_BELL, 0 } };
    fx z;
    tunnel(t, 3);
    run(1, 0, IN_LEFT);
    ride_to(500, 0, 0);
    CHECK(S.rafts[0].crashes == 1 && S.rafts[0].lane == 1 && S.rafts[1].lane == 1);
    z = S.ride_z;
    run(10, 0, 0);
    CHECK(S.ride_z == z); /* it stands still while crashed */
    ride_to(800, 0, 0);
    CHECK(S.sounds_found == 0 && !S.obstacles[2].gone); /* the sound on the side track is lost */
    tunnel(t, 3);
    run(1, 0, IN_LEFT);
    ride_to(300, 0, 0);
    run(1, 0, IN_ATTACK);
    ride_to(800, 0, 0);
    CHECK(S.sounds_found == 1);
}

static void test_cart_raft_unchanged(void)
{
    int l;
    for (l = 0; l < LEVEL_COUNT; l++) {
        if (LEVELS[l].id != 0x32) continue; /* Bäcken 3-2 still has a raft each */
        CHECK(level_load(&L, LEVELS[l].data, *LEVELS[l].size) == 0);
        game_init(&S, &L, 1);
        CHECK(L.vehicle == VEHICLE_RAFT && !S.ride_cart && S.rafts[0].lane == 0 && S.rafts[1].lane == 2);
        return;
    }
    CHECK(0);
}

static void test_cart_bots(void)
{
    int seed, t, l = cart_level(), cleared = 0, sounds = 0;
    for (seed = 1; seed <= 4; seed++) {
        bot_t b[NUM_PLAYERS];
        CHECK(level_load(&L, LEVELS[l].data, *LEVELS[l].size) == 0);
        game_init(&S, &L, (uint32_t)seed);
        bot_init(&b[0], &BOT_EXPERIENCED, 0, (uint32_t)seed);
        bot_init(&b[1], &BOT_EXPERIENCED, 1, (uint32_t)seed + 7);
        for (t = 0; t < TICKS(90000) && !S.cleared; t++) {
            input_t in[NUM_PLAYERS];
            in[0] = bot_input(&b[0], &S);
            in[1] = bot_input(&b[1], &S);
            game_step(&S, in);
        }
        cleared += S.cleared;
        sounds += S.sounds_found;
    }
    CHECK(cleared == 4);
    CHECK(sounds >= 4 * 4); /* the side tracks are worth it */
}

const test_case CART_TESTS[] = {
    { "the mine cart in Berget 5-3", test_cart_level },
    { "Majken sets the switches", test_cart_switch },
    { "Lasse ducks under a beam", test_cart_beam },
    { "both hop over a gap", test_cart_gap },
    { "a vittra on the rails scared off", test_cart_vittra },
    { "a crash on a side track ends on the main track", test_cart_derail },
    { "Bäcken keeps a raft each", test_cart_raft_unchanged },
    { "two computer players ride the cart", test_cart_bots },
    { 0, 0 },
};

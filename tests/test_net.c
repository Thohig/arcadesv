/* Lockstep network play (platform/net/lockstep.c): two sessions over a slow, uneven wire. */
#include <string.h>
#include "test.h"
#include "lockstep.h"
#include "campaign.h"

static level_t L;
static game_state A, B;
static net_session NA, NB;

/* a wire that delivers each chunk of bytes some ticks later, in order */
#define WIRE_MAX 4096
typedef struct {
    uint8_t bytes[WIRE_MAX * 4];
    int due[WIRE_MAX * 4];
    int n;
} wire_t;
static wire_t AB, BA;

static void wire_put(wire_t *w, const uint8_t *b, int k, int due)
{
    int i;
    if (w->n > 0 && due < w->due[w->n - 1]) due = w->due[w->n - 1]; /* in order */
    for (i = 0; i < k && w->n < WIRE_MAX * 4; i++) {
        w->bytes[w->n] = b[i];
        w->due[w->n++] = due;
    }
}
static void wire_deliver(wire_t *w, net_session *to, int now)
{
    int k = 0;
    while (k < w->n && w->due[k] <= now) k++;
    if (!k) return;
    net_feed(to, w->bytes, k);
    memmove(w->bytes, w->bytes + k, (size_t)(w->n - k));
    memmove(w->due, w->due + k, (size_t)(w->n - k) * sizeof(int));
    w->n -= k;
}

static uint32_t rnd = 1;
static int next_rnd(int m) { rnd = rnd * 1103515245u + 12345u; return (int)((rnd >> 16) % (uint32_t)m); }

/* Ticks both machines; returns the number of steps simulated on A. */
static int clock_t_;
static int run(int ticks, int jitter, int corrupt_at)
{
    int t, end = clock_t_ + ticks;
    uint8_t buf[NET_OUT_MAX];
    for (t = clock_t_; t < end; t++, clock_t_++) {
        int k;
        input_t in[2];
        net_local(&NA, (input_t)(next_rnd(4) ? IN_RIGHT | (next_rnd(9) ? 0 : IN_JUMP) : 0));
        net_local(&NB, (input_t)(next_rnd(3) ? IN_RIGHT | (next_rnd(7) ? 0 : IN_ATTACK) : IN_LEFT));
        while (net_ready(&NA)) {
            net_next(&NA, in);
            game_step(&A, in);
            if ((int)NA.sim == corrupt_at) A.players[0].b.x += 1;
            net_after_step(&NA, game_hash(&A));
        }
        while (net_ready(&NB)) {
            net_next(&NB, in);
            game_step(&B, in);
            net_after_step(&NB, game_hash(&B));
        }
        k = net_take(&NA, buf, sizeof buf);
        wire_put(&AB, buf, k, t + 1 + next_rnd(jitter + 1));
        k = net_take(&NB, buf, sizeof buf);
        wire_put(&BA, buf, k, t + 1 + next_rnd(jitter + 1));
        wire_deliver(&AB, &NB, t);
        wire_deliver(&BA, &NA, t);
    }
    return (int)NA.sim;
}

static void link_up(int delay, uint32_t fa, uint32_t fb)
{
    net_start st;
    memset(&AB, 0, sizeof AB);
    memset(&BA, 0, sizeof BA);
    clock_t_ = 0;
    load_tjarnen(&L);
    net_init(&NA, 1, delay, fa);
    net_init(&NB, 0, delay, fb);
    memset(&st, 0, sizeof st);
    st.seed = 77;
    st.host_player = PLAYER_LASSE;
    net_start_game(&NA, &st);
    game_init(&A, &L, st.seed);
}

/* The guest builds its game from the host's start once it comes. */
static void guest_starts(void)
{
    int t;
    uint8_t buf[NET_OUT_MAX];
    for (t = 0; t < 10 && !NB.started; t++) {
        wire_put(&AB, buf, net_take(&NA, buf, sizeof buf), 0);
        wire_put(&BA, buf, net_take(&NB, buf, sizeof buf), 0);
        wire_deliver(&AB, &NB, 0);
        wire_deliver(&BA, &NA, 0);
    }
    if (NB.started) game_init(&B, &L, NB.start.seed);
}

static void test_lockstep_agrees(void)
{
    int steps;
    link_up(3, 42, 42);
    guest_starts();
    CHECK(NB.started && NB.start.seed == 77);
    CHECK(NA.me == PLAYER_LASSE && NB.me == PLAYER_MAJKEN);
    CHECK(NA.status == NET_RUNNING && NB.status == NET_RUNNING);
    /* a home network or a near relay: 20-40 ms on the wire, uneven; the delay of 3 steps hides it */
    steps = run(60 * STEPS_PER_SECOND, 1, -1);
    printf("       %d of %d steps in a minute with 20-40 ms on the wire\n", steps, 60 * STEPS_PER_SECOND);
    CHECK(steps > 58 * STEPS_PER_SECOND);
    /* a bad one, up to 140 ms: slower, but still the same game */
    steps = run(60 * STEPS_PER_SECOND, 6, -1) - steps;
    printf("       %d with up to 140 ms\n", steps);
    CHECK(steps > 20 * STEPS_PER_SECOND);
    CHECK(NA.status == NET_RUNNING && NB.status == NET_RUNNING);
    CHECK(NB.sim > 0 && (NA.sim > NB.sim ? NA.sim - NB.sim : NB.sim - NA.sim) <= 8);
    /* both machines have played exactly the same game */
    if (NA.sim == NB.sim) CHECK(game_hash(&A) == game_hash(&B));
    CHECK(A.players[0].b.x > FX(400) || A.players[0].horses < MAX_HORSES); /* the keys did something */
}

static void test_lockstep_desync_and_versions(void)
{
    link_up(2, 42, 42);
    guest_starts();
    run(10 * STEPS_PER_SECOND, 2, 120);
    CHECK(NA.status == NET_DESYNC || NB.status == NET_DESYNC);
    CHECK(NA.desync_step == 150 || NB.desync_step == 150);

    link_up(2, 42, 43); /* another build */
    guest_starts();
    CHECK(NA.status == NET_MISMATCH && NB.status == NET_MISMATCH);
    CHECK(!net_ready(&NA));

    link_up(2, 42, 42);
    guest_starts();
    net_bye(&NB);
    run(10, 0, -1);
    CHECK(NA.status == NET_GONE);
}

static void test_fingerprint(void)
{
    CHECK(net_fingerprint() != 0 && net_fingerprint() == net_fingerprint());
}

const test_case NET_TESTS[] = {
    { "lockstep: two machines play the same game", test_lockstep_agrees },
    { "lockstep: a desync, another build, goodbye", test_lockstep_desync_and_versions },
    { "lockstep: the build's fingerprint", test_fingerprint },
    { 0, 0 }
};

/* Lockstep network play (platform/net/lockstep.c): two sessions over a slow, uneven wire. */
#include <string.h>
#include "test.h"
#include "lockstep.h"
#include "campaign.h"
#include "tuning.h"
#include "bot.h"
#include "figure.h"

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
static int wire_down; /* the connection is broken: what is sent is lost */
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
        k = wire_down ? 0 : net_take(&NA, buf, sizeof buf); /* (A cannot send while down: it keeps its bytes) */
        if (!wire_down) wire_put(&AB, buf, k, t + 1 + next_rnd(jitter + 1));
        k = net_take(&NB, buf, sizeof buf);
        if (!wire_down) wire_put(&BA, buf, k, t + 1 + next_rnd(jitter + 1));
        if (wire_down) continue;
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
    st.pair = PAIR_MAJKEN_STINA; /* the guest plays the host's pair */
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
    CHECK(NB.start.pair == PAIR_MAJKEN_STINA);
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

/* The trio over the network (PLAN_TRE.md, phase 10): two machines play Lasse and Majken, and
   each lets the computer play Stina from the start's seed, asked once a step before the step, as
   web_api.c and the SDL shell do. The pair comes over in the start, and over two minutes of an
   uneven wire, through the story page and into the level, the two games stay the same. */
static campaign_t CA, CB;
static void test_lockstep_trio(void)
{
    net_start st;
    bot_t ba, bb;
    uint8_t buf[NET_OUT_MAX];
    int t, moved = 0;
    int32_t x0 = 0;
    memset(&AB, 0, sizeof AB);
    memset(&BA, 0, sizeof BA);
    net_init(&NA, 1, 3, 42);
    net_init(&NB, 0, 3, 42);
    memset(&st, 0, sizeof st);
    st.seed = 4711;
    st.host_player = PLAYER_LASSE;
    st.pair = PAIR_ALL;
    net_start_game(&NA, &st);
    campaign_new(&CA, st.seed);
    campaign_set_pair(&CA, st.pair);
    bot_init(&ba, &BOT_COMPANION, 2, st.seed ^ 0x7e1a7u);
    bot_follow(&ba, PLAYER_LASSE);
    for (t = 0; t < 10 && !NB.started; t++) {
        wire_put(&AB, buf, net_take(&NA, buf, sizeof buf), 0);
        wire_put(&BA, buf, net_take(&NB, buf, sizeof buf), 0);
        wire_deliver(&AB, &NB, 0);
        wire_deliver(&BA, &NA, 0);
    }
    CHECK(NB.started && NB.start.pair == PAIR_ALL);
    if (!NB.started) return;
    campaign_new(&CB, NB.start.seed);
    campaign_set_pair(&CB, NB.start.pair);
    bot_init(&bb, &BOT_COMPANION, 2, NB.start.seed ^ 0x7e1a7u);
    bot_follow(&bb, PLAYER_LASSE);
    for (t = 0; t < 120 * STEPS_PER_SECOND; t++) {
        input_t in[NUM_PLAYERS];
        int k;
        net_local(&NA, (input_t)(next_rnd(4) ? IN_RIGHT | (next_rnd(9) ? 0 : IN_JUMP) : 0));
        net_local(&NB, (input_t)(next_rnd(3) ? IN_RIGHT | (next_rnd(7) ? 0 : IN_ATTACK) : IN_LEFT));
        while (net_ready(&NA)) {
            memset(in, 0, sizeof in);
            net_next(&NA, in);
            if (CA.game.player_count > 2) in[2] = CA.mode == CAMP_PLAY ? bot_input(&ba, &CA.game) : 0;
            campaign_step(&CA, in);
            if (CA.mode == CAMP_PLAY && CA.game.player_count > 2) {
                if (!x0) x0 = CA.game.players[2].b.x;
                else if (CA.game.players[2].b.x - x0 > FX(200)) moved = 1;
            }
            net_after_step(&NA, game_hash(&CA.game));
        }
        while (net_ready(&NB)) {
            memset(in, 0, sizeof in);
            net_next(&NB, in);
            if (CB.game.player_count > 2) in[2] = CB.mode == CAMP_PLAY ? bot_input(&bb, &CB.game) : 0;
            campaign_step(&CB, in);
            net_after_step(&NB, game_hash(&CB.game));
        }
        k = net_take(&NA, buf, sizeof buf);
        wire_put(&AB, buf, k, t + 1 + next_rnd(3));
        k = net_take(&NB, buf, sizeof buf);
        wire_put(&BA, buf, k, t + 1 + next_rnd(3));
        wire_deliver(&AB, &NB, t);
        wire_deliver(&BA, &NA, t);
    }
    printf("       %d steps; the trio: %d players, Stina went %d px\n", (int)NA.sim, (int)CA.game.player_count, (int)FX_INT(CA.game.players[2].b.x - x0));
    CHECK(NA.status == NET_RUNNING && NB.status == NET_RUNNING);
    CHECK(CA.game.player_count == 3 && CB.game.player_count == 3);
    CHECK(moved); /* the computer played her */
    CHECK(NB.sim > 0 && (NA.sim > NB.sim ? NA.sim - NB.sim : NB.sim - NA.sim) <= 8);
    if (NA.sim == NB.sim) CHECK(game_hash(&CA.game) == game_hash(&CB.game));
}

/* A's wifi drops for two seconds: what was on its way is lost both ways, the relay holds the
   game (and says so to B), A connects again and asks for the keys it missed, B is told A is
   back and does the same. Then they go on with the same game. */
static void test_lockstep_reconnect(void)
{
    static const uint8_t lost[] = { 1, NET_RELAY_LOST }, back[] = { 1, NET_RELAY_BACK };
    static const uint8_t token[] = { 17, NET_RELAY_TOKEN, 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p' };
    uint8_t buf[NET_OUT_MAX];
    int before, k;
    link_up(3, 42, 42);
    guest_starts();
    net_feed(&NA, token, (int)sizeof token);
    CHECK(strcmp(NA.token, "abcdefghijklmnop") == 0 && NA.status == NET_RUNNING);
    run(10 * STEPS_PER_SECOND, 2, -1);
    /* down: everything on the wire is lost, and nothing gets through for two seconds */
    AB.n = BA.n = 0;
    net_feed(&NB, lost, (int)sizeof lost);
    CHECK(NB.peer_lost);
    wire_down = 1;
    before = (int)NA.sim;
    run(2 * STEPS_PER_SECOND, 2, -1);
    CHECK((int)NA.sim - before <= 8); /* the game waits for the keys it cannot get */
    wire_down = 0;
    /* up again: A connected anew, and the relay tells B */
    net_reconnected(&NA);
    net_feed(&NB, back, (int)sizeof back);
    CHECK(!NB.peer_lost);
    before = (int)NA.sim;
    run(10 * STEPS_PER_SECOND, 2, -1);
    printf("       %d steps in 10 s after the connection came back\n", (int)NA.sim - before);
    CHECK((int)NA.sim - before > 7 * STEPS_PER_SECOND); /* (jitter up to 60 ms: a little slower) */
    CHECK(NA.status == NET_RUNNING && NB.status == NET_RUNNING);
    if (NA.sim == NB.sim) CHECK(game_hash(&A) == game_hash(&B));
    /* the report for the relay is one frame of its own type */
    net_take(&NA, buf, sizeof buf);
    net_report(&NA, 0x31);
    k = net_take(&NA, buf, sizeof buf);
    CHECK(k == 26 && buf[0] == 25 && buf[1] == NET_REPORT && buf[21] == 0x31 && buf[25] == 1);
    /* B's own connection died while A was away: the relay's word that A is back went to the dead
       one, and after B connects anew the relay only says so if A is still away */
    net_feed(&NB, lost, (int)sizeof lost);
    CHECK(NB.peer_lost);
    net_reconnected(&NB);
    CHECK(!NB.peer_lost);
    net_feed(&NB, lost, (int)sizeof lost); /* (still away: said again after the 3) */
    CHECK(NB.peer_lost);
    before = (int)NB.sim;
    run(2 * STEPS_PER_SECOND, 2, -1);
    CHECK(NA.status == NET_RUNNING && NB.status == NET_RUNNING && (int)NB.sim > before);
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

/* A plays the last step first and says goodbye. Its last keys and the goodbye reach B at once: B
   still plays every step A did, and only then is the other gone (the story's last page). */
static void test_lockstep_goodbye_after_keys(void)
{
    uint8_t buf[NET_OUT_MAX];
    input_t in[2];
    int t, k, held = 0;
    uint8_t late[NET_OUT_MAX];
    link_up(3, 42, 42);
    guest_starts();
    run(2 * STEPS_PER_SECOND, 0, -1);
    net_feed(&NB, AB.bytes, AB.n);
    net_feed(&NA, BA.bytes, BA.n);
    AB.n = BA.n = 0;
    for (t = 0; t < 3; t++) { /* what A sends is held up on the way; B's keys come */
        net_local(&NA, IN_RIGHT);
        net_local(&NB, IN_RIGHT);
        while (net_ready(&NB)) {
            net_next(&NB, in);
            game_step(&B, in);
            net_after_step(&NB, game_hash(&B));
        }
        k = net_take(&NB, buf, sizeof buf);
        net_feed(&NA, buf, k);
        while (net_ready(&NA)) {
            net_next(&NA, in);
            game_step(&A, in);
            net_after_step(&NA, game_hash(&A));
        }
        held += net_take(&NA, late + held, (int)sizeof late - held);
    }
    net_bye(&NA);
    held += net_take(&NA, late + held, (int)sizeof late - held);
    CHECK(NA.sim > NB.sim);
    net_feed(&NB, late, held);
    CHECK(NB.status == NET_GONE);
    CHECK(net_ready(&NB));
    while (net_ready(&NB) && NB.sim < NA.sim) {
        net_next(&NB, in);
        game_step(&B, in);
        net_after_step(&NB, game_hash(&B));
    }
    CHECK(NB.sim == NA.sim && game_hash(&A) == game_hash(&B));
    /* the keys run out: now it is over, and no new ones are taken */
    for (t = 0; t < NET_WINDOW && net_ready(&NB); t++) net_next(&NB, in);
    CHECK(t < 8 && !net_ready(&NB) && !net_local(&NB, 0) && NB.status == NET_GONE);

    /* gone before the game began: nothing to play */
    net_init(&NB, 0, 3, 42);
    net_init(&NA, 1, 3, 42);
    net_bye(&NA);
    k = net_take(&NA, buf, sizeof buf);
    net_feed(&NB, buf, k);
    CHECK(NB.status == NET_GONE && !net_ready(&NB));
}

static void test_fingerprint(void)
{
    CHECK(net_fingerprint() != 0 && net_fingerprint() == net_fingerprint());
}

/* Network play: a picture each and a rubber band instead of the bubble at the picture's edge. */
static void test_split_rubber_band(void)
{
    static game_state S;
    int i;
    double far = 0;
    flat_level(&L);
    game_init(&S, &L, 5);
    S.split = 1;
    S.players[0].b.x = FX(300);
    S.players[1].b.x = FX(300);
    /* Lasse runs off; Majken stays */
    for (i = 0; i < 12 * STEPS_PER_SECOND; i++) {
        step_n(&S, IN_RIGHT, 0, 1);
        if (px(S.players[0].b.x - S.players[1].b.x) > far) far = px(S.players[0].b.x - S.players[1].b.x);
    }
    printf("       furthest apart: %.0f px\n", far);
    CHECK(far > SPLIT_PULL + 200 && far <= SPLIT_FAR + 1);
    CHECK(!S.players[0].bubble && !S.players[1].bubble); /* far outside the shared picture, no bubble */
    /* the pull holds back only running away: back towards her it is as fast as ever */
    {
        fx x0 = S.players[0].b.x;
        step_n(&S, IN_LEFT, 0, 2 * STEPS_PER_SECOND);
        CHECK(px(x0 - S.players[0].b.x) > 250);
    }
    /* each sees their own figure, in the narrowest picture (the Mac's) */
    S.players[0].b.x = FX(2400);
    S.players[1].b.x = FX(1300);
    for (i = 0; i < S.player_count; i++) {
        fx left = game_seen_left_of(game_view_target(&S, i));
        CHECK(S.players[i].b.x > left + FX(30) && S.players[i].b.x < left + FX(VIEW_SEEN_W - 30));
    }
    /* thrown far beyond the band, the one behind floats up to the one ahead */
    S.players[1].b.x = S.players[0].b.x - FX(SPLIT_BUBBLE + 100);
    step_n(&S, 0, 0, BUBBLE_DELAY + 2);
    CHECK(S.players[1].bubble && !S.players[0].bubble);

    /* without network play the shared picture decides, as before */
    game_init(&S, &L, 5);
    S.players[0].b.x = FX(300);
    S.players[1].b.x = FX(300);
    step_n(&S, IN_RIGHT, 0, 8 * STEPS_PER_SECOND);
    CHECK(S.players[1].bubble || px(S.players[0].b.x - S.players[1].b.x) < VIEW_SEEN_W);
    CHECK(game_view_target(&S, 0) == S.camera_x);
}

/* The picture each stays with the chase from level to level. */
static void test_split_campaign(void)
{
    static campaign_t C;
    input_t none[2] = { 0, 0 }, jump[2] = { 0, IN_JUMP };
    int i;
    campaign_new(&C, 9);
    campaign_set_split(&C, 1);
    for (i = 0; i < 20 && C.mode != CAMP_PLAY; i++) {
        int k;
        for (k = 0; k < STEPS_PER_SECOND; k++) campaign_step(&C, none);
        campaign_step(&C, jump);
    }
    CHECK(C.mode == CAMP_PLAY && C.game.split == 1);
    campaign_restart_level(&C);
    CHECK(C.game.split == 1);
}

const test_case NET_TESTS[] = {
    { "network play: the rubber band and a picture each", test_split_rubber_band },
    { "network play: a picture each from level to level", test_split_campaign },
    { "lockstep: two machines play the same game", test_lockstep_agrees },
    { "lockstep: the trio, Stina the computer's on both", test_lockstep_trio },
    { "lockstep: a dropped connection is picked up again", test_lockstep_reconnect },
    { "lockstep: a desync, another build, goodbye", test_lockstep_desync_and_versions },
    { "lockstep: the last keys and the goodbye at once", test_lockstep_goodbye_after_keys },
    { "lockstep: the build's fingerprint", test_fingerprint },
    { 0, 0 }
};

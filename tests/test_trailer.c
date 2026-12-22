/* The trailers' shots (platform/common/trailer_shots.h). The old trailer, long and short, must
   play exactly as it did before the second trailer was added (docs/planer/PLAN_TRAILER2.md): every
   shot is played as tools/trailer/trailer.c plays it, and the game's hash after each shot is folded
   into one number that was taken before the change. */
#include "test.h"
#include "trailer_shots.h"

static uint32_t play_version(int version)
{
    static game_state g;
    static level_t lv;
    bot_t bots[NUM_PLAYERS];
    uint32_t h = 2166136261u;
    int s, i;
    for (s = 0; s < trailer_count(version); s++) {
        const trailer_shot_t *sh = trailer_shot(version, s);
        trailer_start(&g, &lv, bots, sh);
        if (sh->special != S_KNOCK && sh->special != S_TITLE)
            for (i = 0; i < sh->frames * STEPS_PER_SECOND / TRAILER_FPS; i++) {
                input_t in[NUM_PLAYERS];
                trailer_inputs(bots, &g, sh, in);
                game_step(&g, in);
            }
        h = (h ^ game_hash(&g)) * 16777619u;
    }
    return h;
}

/* taken from main at c5bdaff, before the trailer's shots had a pair, keys or flags; taken again
   when the ring dance got its row (ring_t.row), a word more in the hash: the ring is in no shot;
   taken again when the state got a third place (docs/planer/PLAN_TRE.md, fas 1 and 4): a player, a
   raft, player_count, Skogsrået's second victim and the troll's second vittra more in the hash,
   the shots played as before; and when the nest boxes left the levels (2026-12-16): shots in 1-1
   and 2-1 had them; and when each figure got one attack (docs/FIGURER.md): the computer plays
   the shots differently; and when a wedged stone counted the time someone has been by it
   (stone_t.stuck_t, 2026-12-16): a word more in the hash; and when the bubble's grace got its
   count (player_t.grace, 2026-12-22): a word more a player */
#define OLD_LONG 0xc2b997f8u
#define OLD_SHORT 0x883c16f3u

static void old_trailer_unchanged(void)
{
    uint32_t a = play_version(0), b = play_version(1);
    if (a != OLD_LONG || b != OLD_SHORT) printf("  trailern: lång %08x, kort %08x\n", (unsigned)a, (unsigned)b);
    CHECK(a == OLD_LONG);
    CHECK(b == OLD_SHORT);
}

/* What the second trailer's shots show (platform/common/trailer2_shots.c): each is played as
   tools/trailer/trailer2.c and the web play it, and what it is in the trailer for must happen in it. */
enum { SEEN_RIDE = 1, SEEN_STONE = 2, SEEN_FENCE = 4, SEEN_WISP_SLEEPS = 8, SEEN_DREAM = 16, SEEN_SLIDE = 32 };

static int under_fence(const game_state *g, const player_t *p)
{
    int i;
    for (i = 0; i < g->gate_count; i++)
        if (g->gates[i].fence && p->b.x > FX(g->gates[i].x - 50) && p->b.x < FX(g->gates[i].x + 50) && (p->crawl || p->slide)) return 1;
    return 0;
}

static int play_shot2(int s)
{
    static game_state g;
    static level_t lv;
    bot_t bots[NUM_PLAYERS];
    const trailer_shot_t *sh = trailer_shot(2, s);
    int seen = 0, i, k;
    trailer_start(&g, &lv, bots, sh);
    for (i = 0; i < sh->frames * STEPS_PER_SECOND / TRAILER_FPS; i++) {
        input_t in[NUM_PLAYERS];
        trailer_inputs(bots, &g, sh, in);
        game_step(&g, in);
        for (k = 0; k < g.player_count; k++) {
            if (g.players[k].riding) seen |= SEEN_RIDE;
            if (g.players[k].slide) seen |= SEEN_SLIDE;
            if (under_fence(&g, &g.players[k])) seen |= SEEN_FENCE;
        }
        for (k = 0; k < g.stone_count; k++)
            if (g.stones[k].holder >= 0) seen |= SEEN_STONE;
        for (k = 0; k < MAX_CREATURES; k++)
            if (g.creatures[k].active && g.creatures[k].type == CREATURE_WISP && g.creatures[k].stun_kind == STUN_SLEEP && g.creatures[k].stun > 0)
                seen |= SEEN_WISP_SLEEPS;
        if (g.dream) seen |= SEEN_DREAM;
    }
    return seen;
}

static void second_trailer_shows_it(void)
{
    static const struct { int shot, pair, must; } WANT[] = {
        { 0, PAIR_LASSE_MAJKEN, SEEN_RIDE }, /* Majken up on Lasse's shoulders */
        { 1, PAIR_LASSE_MAJKEN, SEEN_STONE }, /* he lifts a stone */
        { 2, PAIR_MAJKEN_STINA, SEEN_FENCE | SEEN_SLIDE }, /* she slides under the gärdesgård */
        { 4, PAIR_LASSE_STINA, SEEN_FENCE }, /* Stina crawls under it */
        { 5, PAIR_LASSE_STINA, SEEN_WISP_SLEEPS }, /* the whistle lulls a will-o'-wisp */
        { 6, PAIR_LASSE_MAJKEN, SEEN_RIDE },
        { 7, PAIR_LASSE_STINA, SEEN_RIDE },
        { 8, PAIR_MAJKEN_STINA, SEEN_STONE },
        { 17, PAIR_LASSE_MAJKEN, SEEN_DREAM },
    };
    size_t i;
    for (i = 0; i < sizeof WANT / sizeof WANT[0]; i++) {
        int seen = play_shot2(WANT[i].shot);
        if ((seen & WANT[i].must) != WANT[i].must) printf("  klipp %d: såg %x, ska se %x\n", WANT[i].shot, seen, WANT[i].must);
        CHECK((seen & WANT[i].must) == WANT[i].must);
        CHECK(trailer_shot(2, WANT[i].shot)->pair == WANT[i].pair);
    }
}

/* a pair's figures are the ones who play the shot */
static void second_trailer_pairs(void)
{
    static game_state g;
    static level_t lv;
    bot_t bots[NUM_PLAYERS];
    int s;
    for (s = 0; s < trailer_count(2); s++) {
        const trailer_shot_t *sh = trailer_shot(2, s);
        trailer_start(&g, &lv, bots, sh);
        CHECK(g.players[0].b.type == pair_figure(sh->pair, 0));
        CHECK(g.players[1].b.type == pair_figure(sh->pair, 1));
    }
}

/* The third trailer's shots ("Papperteatern", platform/common/trailer3_shots.c): every shot is
   played through without the level ending in it (a page of the story would come up), the ring
   dance shot is the ring dance, and Stina, whose lantern the light act shows, plays those shots. */
static void third_trailer_plays(void)
{
    static game_state g;
    static level_t lv;
    bot_t bots[NUM_PLAYERS];
    int s, i, k;
    CHECK(trailer_count(3) == 9);
    for (s = 0; s < trailer_count(3); s++) {
        const trailer_shot_t *sh = trailer_shot(3, s);
        int ended = 0;
        trailer_start(&g, &lv, bots, sh);
        if (sh->special == S_PLAY)
            for (i = 0; i < sh->frames * STEPS_PER_SECOND / TRAILER_FPS; i++) {
                input_t in[NUM_PLAYERS];
                trailer_inputs(bots, &g, sh, in);
                game_step(&g, in);
                for (k = 0; k < g.event_count; k++)
                    if (g.events[k].type == EV_CLEAR || g.events[k].type == EV_LOST || g.events[k].type == EV_DAWN) ended = 1;
            }
        if (ended) printf("  klipp %d: banan tar slut i klippet\n", s);
        CHECK(!ended);
        if (s == 5) CHECK(lv.kind == LEVEL_RING);
        if (s == 3 || s == 4) CHECK(sh->pair == PAIR_LASSE_STINA);
    }
}

const test_case TRAILER_TESTS[] = {
    { "the old trailer plays as before", old_trailer_unchanged },
    { "the second trailer's shots show what they are for", second_trailer_shows_it },
    { "the second trailer's pairs play", second_trailer_pairs },
    { "the third trailer's shots play through", third_trailer_plays },
    { 0, 0 },
};

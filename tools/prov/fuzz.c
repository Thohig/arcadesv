/* Random keys on every level, in Maran's mirrored dream of every platform level, and on the bonus
   levels. Each step it checks that the players stay in the level and the picture, that their
   speeds and horses stay in range and that the night never goes below zero; then it plays the
   same keys again and checks the game ends the same. Build it with -fsanitize=address,undefined
   too (docs/PROVSPELNING.md). Usage: msnt_fuzz [seeds per level, default 30]
   FUZZ_PAIR=n plays the figures of PAIR_* n (figure.h); 3, PAIR_ALL, is the trio, all three
   with keys of their own. Without it, Lasse and Majken as always. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "campaign.h"
static game_state S, R; static level_t L;
static uint32_t rs = 1;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static int bad;
static void fail(const char *what, int lv, int mode, uint32_t seed, int step, int k)
{
    if (bad++ < 40) printf("  %-40s level %d mode %d seed %u step %d player %d x %d y %d\n", what, lv, mode, (unsigned)seed, step, k,
        k >= 0 ? FX_INT(S.players[k].b.x) : 0, k >= 0 ? FX_INT(S.players[k].b.y) : 0);
}
static input_t keys[NUM_PLAYERS][30000];
static int pair = -1; /* FUZZ_PAIR; -1: game_init, as always */
static void init(game_state *g, uint32_t seed)
{
    carry_t c;
    if (pair < 0) { game_init(g, &L, seed); return; }
    memset(&c, 0, sizeof c);
    c.pair = pair;
    game_init_carry(g, &L, seed, &c);
}
static void play(const level_info *li, int lv, int mode, uint32_t seed, int steps)
{
    int step, k, held[NUM_PLAYERS] = { 0 }; input_t cur[NUM_PLAYERS] = { 0 };
    if (level_load(&L, li->data, *li->size) != 0) { printf("no load %d\n", lv); return; }
    if (mode == 1 && L.kind != LEVEL_PLATFORM) return; /* Maran comes only in platform levels */
    if (mode == 1) level_mirror(&L);
    init(&S, seed);
    if (mode == 1) dream_init(&S);
    rs = seed * 2654435761u + 1;
    for (step = 0; step < steps; step++) {
        for (k = 0; k < S.player_count; k++) {
            if (held[k]-- <= 0) {
                uint32_t r = rnd();
                cur[k] = (input_t)((r & 7) < 5 ? IN_RIGHT : (r & 7) == 5 ? IN_LEFT : 0);
                if (r & 0x10) cur[k] |= IN_JUMP;
                if ((r & 0x60) == 0x60) cur[k] |= IN_ATTACK;
                if ((r & 0x380) == 0x380) cur[k] |= IN_DOWN;
                held[k] = 1 + (int)((r >> 12) % 25);
            }
            keys[k][step] = cur[k];
        }
        game_step(&S, cur);
        for (k = 0; k < S.player_count; k++) {
            const player_t *p = &S.players[k];
            if (p->horses < 0 || p->horses > MAX_HORSES + 9) fail("horses out of range", lv, mode, seed, step, k);
            if (!S.ride && !S.bonus.on && (p->b.x < FX(-400) || p->b.x > FX(S.level_length + 400))) fail("player outside the level", lv, mode, seed, step, k);
            if (!S.ride && p->b.y > FX(S.ground_y + 200) && !p->resting && !p->bubble) fail("player far under the ground", lv, mode, seed, step, k);
            if (!S.ride && p->b.y < FX(-1500)) fail("player far above the picture", lv, mode, seed, step, k);
            if (p->b.vx > FX(60) || p->b.vx < FX(-60) || p->b.vy > FX(60) || p->b.vy < FX(-60)) fail("speed out of range", lv, mode, seed, step, k);
        }
        if (S.night < 0) fail("night negative", lv, mode, seed, step, -1);
        if (S.cleared || S.lost || S.dawn) break;
    }
    /* the same keys again give the same game */
    {
        uint32_t h = game_hash(&S); int n = step < steps ? step + 1 : steps, i;
        game_state *T = &R;
        level_load(&L, li->data, *li->size);
        if (mode == 1) level_mirror(&L);
        init(T, seed);
        if (mode == 1) dream_init(T);
        for (i = 0; i < n; i++) { input_t in[NUM_PLAYERS] = { keys[0][i], keys[1][i], keys[2][i] }; game_step(T, in); }
        if (game_hash(T) != h) fail("not deterministic", lv, mode, seed, n, -1);
    }
}
int main(int argc, char **argv)
{
    int seeds = argc > 1 ? atoi(argv[1]) : 30, lv, s, n = 0;
    if (getenv("FUZZ_PAIR")) pair = atoi(getenv("FUZZ_PAIR"));
    for (lv = 0; lv < LEVEL_COUNT; lv++)
        for (s = 1; s <= seeds; s++) { play(&LEVELS[lv], lv, 0, s, 30000); n++; play(&LEVELS[lv], lv, 1, s + 1000, 3000); n++; }
    for (lv = 0; lv < NIGHT_REGIONS; lv++)
        for (s = 1; s <= seeds; s++) { play(&BONUS_LEVELS[lv], 100 + lv, 0, s, 4000); n++; }
    printf("%d runs, %d problems\n", n, bad);
    return bad != 0;
}

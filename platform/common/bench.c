/*
 * Measures what drawing a frame costs, for planning the Mac version's speed.
 * Plays Tjärnen 3-1 with scripted input (both players run right, jump and attack now and then),
 * and the ride Bäcken 3-2 (steering from side to side and jumping), and draws every second step,
 * like the Mac at 25 fps. The ride is measured before more rides build on its perspective
 * (docs/planer/PLAN_BANOR.md, build order 1). Prints, per kind of picture, the bytes
 * written, the runs (one memcpy or memset each) and the rows walked, the rows a shell has to
 * copy to the screen, and the time per frame on this machine.
 *
 * On a modern computer it also checks every frame against a full redraw (the scene redraws
 * only the rows that changed at the top of the screen).
 *
 * Usage: msnt_bench [steps] [low] [ride]   (low: the merged background layers of slow Macs;
 *        ride: Bäcken 3-2 instead of Tjärnen 3-1)
 * On the Mac (MSNTBench) it runs 1000 steps of each level at both detail levels.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scene.h"

#ifdef MSNT_MAC
#include <Timer.h>
typedef struct { unsigned long hi, lo; } msnt_wide;
extern pascal void Microseconds(msnt_wide *t);
static unsigned long now_us(void)
{
    msnt_wide w;
    Microseconds(&w);
    return w.lo;
}
#else
#include <time.h>
static unsigned long now_us(void) { return (unsigned long)((double)clock() * 1e6 / CLOCKS_PER_SEC); }
#endif

#include "campaign.h"

/* the levels measured, by their fixed ids (level_info.id): places in LEVELS move as levels come */
#define BENCH_PLATFORM bench_level(0x31) /* Tjärnen 3-1 */
#define BENCH_RIDE bench_level(0x32) /* Bäcken 3-2 */
#define BENCH_CART bench_level(0x53) /* Gruvvagnen 5-3 */

static int bench_level(int32_t id)
{
    int k;
    for (k = 0; k < LEVEL_COUNT; k++)
        if (LEVELS[k].id == id) return k;
    return 0;
}

static const char *KIND[S8_STAT_KINDS] = { "himmel", "bakgrundslager", "mark och stockar", "figurer och saker",
                                           "förgrund", "effekter och text", "skyltar", "-" };
static uint8_t pixels[SCREEN_W * SCREEN_H], check[SCREEN_W * SCREEN_H], prev[SCREEN_W * SCREEN_H];
static game_state g;
static level_t level;
static scene_t sc, full;

/* Returns the number of errors found by the check. */
static int run(int which, int steps, int low, int verify)
{
    surface8 surf;
    int i, k, frames = 0, errors = 0;
    unsigned long changed = 0, bytes = 0, runs = 0, rows = 0, spent = 0, t0;
    unsigned long sum = 2166136261u; /* FNV-1a over every frame: the pictures must not change */
    if (level_load(&level, LEVELS[which].data, *LEVELS[which].size) != 0) {
        printf("kunde inte läsa banan\n");
        return 1;
    }
    memset(&s8_stats, 0, sizeof s8_stats);
    game_init(&g, &level, 7);
    scene_init(&sc);
    scene_set_level(&sc, which);
    sc.low_detail = low;
    s8_init(&surf, pixels, SCREEN_W, SCREEN_W, SCREEN_H);
    for (i = 0; i < steps; i++) {
        input_t in[NUM_PLAYERS];
        if (level.kind == LEVEL_RIDE) { /* steer from side to side, jump now and then */
            in[0] = ((i / 80) % 2 ? IN_LEFT : IN_RIGHT) | ((i % 60) == 30 ? IN_JUMP : 0);
            in[1] = ((i / 110) % 2 ? IN_RIGHT : IN_LEFT) | ((i % 70) == 20 ? IN_JUMP : 0);
        } else {
            in[0] = IN_RIGHT | ((i % 60) == 30 ? IN_JUMP : 0) | ((i % 90) == 10 ? IN_ATTACK : 0);
            in[1] = IN_RIGHT | ((i % 70) == 20 ? IN_JUMP : 0);
        }
        game_step(&g, in);
        scene_take_events(&sc, &g);
        scene_update(&sc, 20);
        if (!(i % 2)) continue;
        if (verify) full = sc;
        t0 = now_us();
        scene_draw(&sc, &g, &surf, OVERLAY_NONE);
        spent += now_us() - t0;
        frames++;
        if (frames > 1)
            for (k = 0; k < SCREEN_H; k++) changed += sc.changed[k];
        for (k = 0; k < SCREEN_W * SCREEN_H; k += 7) sum = ((sum ^ pixels[k]) * 16777619u) & 0xFFFFFFFFu;
        if (!verify) continue;
        /* the frame must be exactly what drawing every row gives; rows not marked in
           sc.changed must be the same as in the previous frame */
        {
            s8_stats_t keep = s8_stats;
            surface8 cs;
            int y;
            scene_invalidate(&full);
            s8_init(&cs, check, SCREEN_W, SCREEN_W, SCREEN_H);
            scene_draw(&full, &g, &cs, OVERLAY_NONE);
            s8_stats = keep;
            if (memcmp(pixels, check, sizeof pixels) != 0) {
                for (y = 0; y < SCREEN_H && !memcmp(pixels + y * SCREEN_W, check + y * SCREEN_W, SCREEN_W); y++) {}
                printf("fel: bildruta %d skiljer sig från en hel omritning på rad %d\n", frames, y);
                errors++;
            }
            if (frames > 1)
                for (y = 0; y < SCREEN_H; y++)
                    if (!sc.changed[y] && memcmp(pixels + y * SCREEN_W, prev + y * SCREEN_W, SCREEN_W)) {
                        printf("fel: bildruta %d, rad %d ändrades men är inte markerad\n", frames, y);
                        errors++;
                        break;
                    }
            memcpy(prev, pixels, sizeof prev);
        }
    }
    printf("%s, %s detalj: %d bildrutor, %lu µs per bildruta att rita\n", which == BENCH_RIDE ? "Bäcken 3-2" : which == BENCH_CART ? "Gruvvagnen 5-3" : "Tjärnen 3-1",
           low ? "låg" : "full", frames, spent / frames);
    printf("%-20s %9s %10s %7s\n", "per bildruta", "byte", "körningar", "rader");
    for (k = 0; k < S8_STAT_KINDS; k++) {
        if (!s8_stats.bytes[k] && !s8_stats.rows[k]) continue;
        printf("%-20s %9lu %10lu %7lu\n", KIND[k], s8_stats.bytes[k] / frames, s8_stats.runs[k] / frames,
               s8_stats.rows[k] / frames);
        bytes += s8_stats.bytes[k];
        runs += s8_stats.runs[k];
        rows += s8_stats.rows[k];
    }
    printf("%-20s %9lu %10lu %7lu\n", "summa", bytes / frames, runs / frames, rows / frames);
    printf("överritning %lu.%02lu gånger skärmen, %lu av %d rader att kopiera till skärmen\n\n",
           bytes / frames / (SCREEN_W * SCREEN_H), bytes / frames * 100 / (SCREEN_W * SCREEN_H) % 100,
           frames > 1 ? changed / (unsigned long)(frames - 1) : 0, SCREEN_H);
    printf("kontrollsumma över bildrutorna: %08lx\n\n", sum);
    if (errors) printf("%d fel\n\n", errors);
    return errors;
}

int main(int argc, char **argv)
{
#ifdef MSNT_MAC
    (void)argc;
    (void)argv;
    run(BENCH_PLATFORM, 1000, 0, 0);
    run(BENCH_PLATFORM, 1000, 1, 0);
    run(BENCH_RIDE, 1000, 0, 0);
    run(BENCH_RIDE, 1000, 1, 0);
    run(BENCH_CART, 1000, 0, 0);
    run(BENCH_CART, 1000, 1, 0);
    printf("Tryck på returtangenten för att avsluta.\n");
    getchar();
    return 0;
#else
    {
        int i, low = 0, ride = 0, cart = 0;
        for (i = 2; i < argc; i++) {
            low |= !strcmp(argv[i], "low");
            ride |= !strcmp(argv[i], "ride");
            cart |= !strcmp(argv[i], "cart");
        }
        return run(cart ? BENCH_CART : ride ? BENCH_RIDE : BENCH_PLATFORM, argc > 1 ? atoi(argv[1]) : 3000, low, 1) ? 1 : 0;
    }
#endif
}

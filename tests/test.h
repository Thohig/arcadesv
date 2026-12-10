/* A very small test harness. Tests may use floating point; the core may not. */
#ifndef MSNT_TEST_H
#define MSNT_TEST_H

#include <stdio.h>
#include "game.h"

extern int test_failures;
extern const char *test_current;

#define CHECK(cond) do { if (!(cond)) { test_failures++; \
    printf("  FAIL %s:%d in %s: %s\n", __FILE__, __LINE__, test_current, #cond); } } while (0)

#define CHECK_NEAR(a, b, tol) do { double a_ = (a), b_ = (b); \
    if (a_ - b_ > (tol) || b_ - a_ > (tol)) { test_failures++; \
    printf("  FAIL %s:%d in %s: %s = %.3f, expected %.3f +/- %.3f\n", __FILE__, __LINE__, \
           test_current, #a, a_, b_, (double)(tol)); } } while (0)

typedef void (*test_fn)(void);
typedef struct { const char *name; test_fn fn; } test_case;

/* Helpers shared by the test files (test_main.c). */
double px(fx v); /* fixed to world units */
double px_per_s(fx v); /* per-step speed to px/s */

/* A flat test level: ground at 380, length 4000, no creatures or pickups, Mosslurven far away. */
void flat_level(level_t *lv);
void load_tjarnen(level_t *lv);
int first_level_of(int region); /* index in LEVELS of the region's first level */
void step_n(game_state *s, input_t lasse, input_t majken, int n);
creature_t *add_creature(game_state *s, int type, int x, int y, int platform);
pickup_t *add_pickup(game_state *s, int kind, int flower, int x, int y);

#endif

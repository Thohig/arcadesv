#include <string.h>
#include "test.h"
#include "campaign.h"

int test_failures = 0;
const char *test_current = "";

extern const uint8_t level_tjarnen_3_1[];
extern const size_t level_tjarnen_3_1_size;

extern const test_case CORE_TESTS[];
extern const test_case RULE_TESTS[];
extern const test_case CAMPAIGN_TESTS[];
extern const test_case MENU_TESTS[];
extern const test_case MUSIC_TESTS[];
extern const test_case MUSIC_HQ_TESTS[];
extern const test_case WATER_TESTS[];
extern const test_case RIDE_TESTS[];
extern const test_case ENCOUNTER_TESTS[];
extern const test_case TOGETHER_TESTS[];
extern const test_case NET_TESTS[];
extern const test_case GARDEN_TESTS[];
extern const test_case FOREST_TESTS[];
extern const test_case BOG_TESTS[];
extern const test_case BERGET_TESTS[];
extern const test_case KULLEN_TESTS[];
extern const test_case BONUS_TESTS[];
extern const test_case MARA_TESTS[];
extern const test_case TROLL_TESTS[];
extern const test_case CART_TESTS[];
extern const test_case STRING_TESTS[];
extern const test_case HINDER_TESTS[];
extern const test_case TRAILER_TESTS[];
extern const test_case THREE_TESTS[];
extern const test_case SCENE_TESTS[];

double px(fx v) { return v / 65536.0; }
double px_per_s(fx v) { return v / 65536.0 * STEPS_PER_SECOND; }

void flat_level(level_t *lv)
{
    memset(lv, 0, sizeof *lv);
    lv->length = 4000;
    lv->ground_y = 380;
    lv->spawn_x[0] = 200;
    lv->spawn_x[1] = 100;
    lv->spawn_x[2] = 3000;
}

void load_tjarnen(level_t *lv)
{
    int r = level_load(lv, level_tjarnen_3_1, level_tjarnen_3_1_size);
    if (r != 0) printf("  could not load tjarnen_3_1: %d\n", r);
}

void step_n(game_state *s, input_t lasse, input_t majken, int n)
{
    input_t in[NUM_PLAYERS] = { 0 };
    in[0] = lasse;
    in[1] = majken;
    while (n-- > 0) game_step(s, in);
}

creature_t *add_creature(game_state *s, int type, int x, int y, int platform)
{
    int i;
    for (i = 0; i < MAX_CREATURES; i++) {
        creature_t *e = &s->creatures[i];
        if (!e->active) {
            memset(e, 0, sizeof *e);
            e->active = 1;
            e->type = type;
            e->x = e->home_x = FX(x);
            e->y = e->base_y = FX(y);
            e->platform = platform;
            e->dir = -1;
            return e;
        }
    }
    return 0;
}

pickup_t *add_pickup(game_state *s, int kind, int flower, int x, int y)
{
    int i;
    for (i = 0; i < MAX_PICKUPS; i++) {
        pickup_t *p = &s->pickups[i];
        if (!p->active) {
            p->active = 1;
            p->kind = kind;
            p->flower = flower;
            p->x = FX(x);
            p->y = FX(y);
            return p;
        }
    }
    return 0;
}

static int run(const test_case *tests)
{
    int n = 0;
    for (; tests->fn; tests++, n++) {
        int before = test_failures;
        test_current = tests->name;
        tests->fn();
        printf("%s %s\n", test_failures == before ? "ok  " : "FAIL", tests->name);
    }
    return n;
}

int main(void)
{
    int n = run(CORE_TESTS);
    n += run(RULE_TESTS);
    n += run(CAMPAIGN_TESTS);
    n += run(MENU_TESTS);
    n += run(MUSIC_TESTS);
    n += run(MUSIC_HQ_TESTS);
    n += run(WATER_TESTS);
    n += run(RIDE_TESTS);
    n += run(ENCOUNTER_TESTS);
    n += run(TOGETHER_TESTS);
    n += run(GARDEN_TESTS);
    n += run(FOREST_TESTS);
    n += run(BOG_TESTS);
    n += run(BERGET_TESTS);
    n += run(KULLEN_TESTS);
    n += run(BONUS_TESTS);
    n += run(MARA_TESTS);
    n += run(TROLL_TESTS);
    n += run(CART_TESTS);
    n += run(NET_TESTS);
    n += run(STRING_TESTS);
    n += run(HINDER_TESTS);
    n += run(TRAILER_TESTS);
    n += run(THREE_TESTS);
    n += run(SCENE_TESTS);
    printf("\n%d tests, %d failed checks\n", n, test_failures);
    return test_failures ? 1 : 0;
}

int first_level_of(int region)
{
    int k = 0;
    while (k < LEVEL_COUNT && LEVELS[k].region != region) k++;
    return k;
}

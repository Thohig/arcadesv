/*
 * Prints the state hash after scripted play on Tjärnen 3-1, Bäcken 3-2 (a ride) and the meeting with
 * Näcken (3-3) for a few seeds.
 * The same program runs natively, as WebAssembly (tools/web_selftest.mjs) and later on PowerPC.
 * Matching output means the builds compute exactly the same game: the basis for cross-play.
 */
#include <stdio.h>
#include "game.h"

extern const uint8_t level_tjarnen_3_1[];
extern const size_t level_tjarnen_3_1_size;
extern const uint8_t level_tjarnen_3_2[];
extern const size_t level_tjarnen_3_2_size;
extern const uint8_t level_tjarnen_3_3[];
extern const size_t level_tjarnen_3_3_size;

static const uint32_t SEEDS[] = { 1, 2, 31, 1234, 0xdeadbeefu };

int main(void)
{
    static level_t lv;
    unsigned i;
    if (level_load(&lv, level_tjarnen_3_1, level_tjarnen_3_1_size) != 0) return 1;
    for (i = 0; i < sizeof SEEDS / sizeof SEEDS[0]; i++)
        printf("seed %u: %08x\n", (unsigned)SEEDS[i], (unsigned)game_selftest(&lv, SEEDS[i], 3 * 60 * STEPS_PER_SECOND));
    if (level_load(&lv, level_tjarnen_3_2, level_tjarnen_3_2_size) != 0) return 1;
    for (i = 0; i < sizeof SEEDS / sizeof SEEDS[0]; i++)
        printf("ride seed %u: %08x\n", (unsigned)SEEDS[i], (unsigned)game_selftest(&lv, SEEDS[i], 60 * STEPS_PER_SECOND));
    if (level_load(&lv, level_tjarnen_3_3, level_tjarnen_3_3_size) != 0) return 1;
    for (i = 0; i < sizeof SEEDS / sizeof SEEDS[0]; i++)
        printf("meeting seed %u: %08x\n", (unsigned)SEEDS[i], (unsigned)game_selftest(&lv, SEEDS[i], 60 * STEPS_PER_SECOND));
    return 0;
}

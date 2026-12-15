/*
 * Prints the state hash after scripted play on every level of the game (campaign.h LEVELS,
 * then the bonus levels) for a few seeds.
 * The same program runs natively, as WebAssembly (tools/prov/web_selftest.mjs) and on PowerPC.
 * Matching output means the builds compute exactly the same game: the basis for cross-play.
 */
#include <stdio.h>
#include "campaign.h"

static const uint32_t SEEDS[] = { 1, 2, 31, 1234, 0xdeadbeefu };

int main(void)
{
    static level_t lv;
    int l;
    unsigned i;
    for (l = 0; l < LEVEL_COUNT + campaign_bonus_count(); l++) {
        const level_info *li = l < LEVEL_COUNT ? &LEVELS[l] : &BONUS_LEVELS[campaign_bonus_region(l - LEVEL_COUNT) - 1];
        if (level_load(&lv, li->data, *li->size) != 0) return 1;
        for (i = 0; i < sizeof SEEDS / sizeof SEEDS[0]; i++)
            printf("level %d seed %u: %08x\n", l, (unsigned)SEEDS[i],
                   (unsigned)game_selftest(&lv, SEEDS[i], 2 * 60 * STEPS_PER_SECOND));
    }
    return 0;
}

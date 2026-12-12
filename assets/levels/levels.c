/* The game's levels in order, with their region and story page. Add new levels here and to
   MSNT_LEVELS in CMakeLists.txt. The last number is the level's id in a save: a new level gets a
   new one (region * 16 + the n-th level made in the region), and no id is ever changed or used
   again. */
#include "campaign.h"

extern const uint8_t level_tradgarden_1_1[];
extern const size_t level_tradgarden_1_1_size;
extern const uint8_t level_tradgarden_1_2[];
extern const size_t level_tradgarden_1_2_size;
extern const uint8_t level_tradgarden_1_3[];
extern const size_t level_tradgarden_1_3_size;
extern const uint8_t level_skogen_2_1[];
extern const size_t level_skogen_2_1_size;
extern const uint8_t level_skogen_2_2[];
extern const size_t level_skogen_2_2_size;
extern const uint8_t level_skogen_2_3[];
extern const size_t level_skogen_2_3_size;
extern const uint8_t level_tjarnen_3_1[];
extern const size_t level_tjarnen_3_1_size;
extern const uint8_t level_tjarnen_3_2[];
extern const size_t level_tjarnen_3_2_size;
extern const uint8_t level_tjarnen_baten[];
extern const size_t level_tjarnen_baten_size;
extern const uint8_t level_tjarnen_3_3[];
extern const size_t level_tjarnen_3_3_size;
extern const uint8_t level_myren_4_1[];
extern const size_t level_myren_4_1_size;
extern const uint8_t level_myren_4_2[];
extern const size_t level_myren_4_2_size;
extern const uint8_t level_myren_4_3[];
extern const size_t level_myren_4_3_size;
extern const uint8_t level_berget_5_1[];
extern const size_t level_berget_5_1_size;
extern const uint8_t level_berget_gangarna[];
extern const size_t level_berget_gangarna_size;
extern const uint8_t level_berget_5_2[];
extern const size_t level_berget_5_2_size;
extern const uint8_t level_berget_5_3[];
extern const size_t level_berget_5_3_size;
extern const uint8_t level_kullen_6_1[];
extern const size_t level_kullen_6_1_size;
extern const uint8_t level_kullen_6_2[];
extern const size_t level_kullen_6_2_size;
extern const uint8_t level_kullen_6_3[];
extern const size_t level_kullen_6_3_size;
extern const uint8_t level_tradgarden_bonus[];
extern const size_t level_tradgarden_bonus_size;
extern const uint8_t level_skogen_bonus[];
extern const size_t level_skogen_bonus_size;
extern const uint8_t level_tjarnen_bonus[];
extern const size_t level_tjarnen_bonus_size;
extern const uint8_t level_myren_bonus[];
extern const size_t level_myren_bonus_size;
extern const uint8_t level_berget_bonus[];
extern const size_t level_berget_bonus_size;
extern const uint8_t level_kullen_bonus[];
extern const size_t level_kullen_bonus_size;

const level_info LEVELS[] = {
    { level_tradgarden_1_1, &level_tradgarden_1_1_size, 1, PAGE_TRADGARDEN, 0, 0x11 },
    { level_tradgarden_1_2, &level_tradgarden_1_2_size, 1, PAGE_KARRAN, 0, 0x13 }, /* the wheelbarrow, added in fas D */
    { level_tradgarden_1_3, &level_tradgarden_1_3_size, 1, PAGE_JAKT, GIVES_BELL, 0x12 },
    { level_skogen_2_1, &level_skogen_2_1_size, 2, PAGE_SKOGEN, 0, 0x21 },
    { level_skogen_2_2, &level_skogen_2_2_size, 2, PAGE_FROET, 0, 0x23 }, /* the glide, added in fas D */
    { level_skogen_2_3, &level_skogen_2_3_size, 2, PAGE_RADET, GIVES_COWBELL, 0x22 },
    { level_tjarnen_3_1, &level_tjarnen_3_1_size, 3, PAGE_TJARNEN, 0, 0x31 },
    { level_tjarnen_3_2, &level_tjarnen_3_2_size, 3, PAGE_BACKEN, 0, 0x32 },
    { level_tjarnen_baten, &level_tjarnen_baten_size, 3, PAGE_BATEN, 0, 0x34 }, /* the rowing boat, added 2026-12-12 */
    { level_tjarnen_3_3, &level_tjarnen_3_3_size, 3, PAGE_NACKEN, GIVES_FIDDLE, 0x33 },
    { level_myren_4_1, &level_myren_4_1_size, 4, PAGE_MYREN, 0, 0x41 },
    { level_myren_4_2, &level_myren_4_2_size, 4, PAGE_HASTEN, 0, 0x43 }, /* the ride on Bäckahästen, added in fas D */
    { level_myren_4_3, &level_myren_4_3_size, 4, PAGE_RING, GIVES_WHISTLE, 0x42 },
    { level_berget_5_1, &level_berget_5_1_size, 5, PAGE_BERGET, GIVES_CHURCHBELL, 0x51 },
    { level_berget_gangarna, &level_berget_gangarna_size, 5, PAGE_GANGARNA, 0, 0x54 }, /* the split ways, added 2026-12-12 */
    { level_berget_5_2, &level_berget_5_2_size, 5, PAGE_TROLLET, GIVES_LUR, 0x52 },
    { level_berget_5_3, &level_berget_5_3_size, 5, PAGE_GRUVAN, 0, 0x53 },
    { level_kullen_6_1, &level_kullen_6_1_size, 6, PAGE_KULLEN, 0, 0x61 },
    { level_kullen_6_2, &level_kullen_6_2_size, 6, PAGE_GRYNING, 0, 0x62 },
    { level_kullen_6_3, &level_kullen_6_3_size, 6, PAGE_SOLUPPGANG, 0, 0x63 },
};
const int32_t LEVEL_COUNT = sizeof LEVELS / sizeof LEVELS[0];

/* The bonus levels, one per region (index region - 1); a full bouquet opens them. Kept apart
   from LEVELS, so the saved level numbers stay as they are. A missing one is { 0 }. */
const level_info BONUS_LEVELS[NIGHT_REGIONS] = {
    { level_tradgarden_bonus, &level_tradgarden_bonus_size, 1, PAGE_BONUS_TRADGARDEN, 0, 0x10 },
    { level_skogen_bonus, &level_skogen_bonus_size, 2, PAGE_BONUS_SKOGEN, 0, 0x20 },
    { level_tjarnen_bonus, &level_tjarnen_bonus_size, 3, PAGE_BONUS_TJARNEN, 0, 0x30 },
    { level_myren_bonus, &level_myren_bonus_size, 4, PAGE_BONUS_MYREN, 0, 0x40 },
    { level_berget_bonus, &level_berget_bonus_size, 5, PAGE_BONUS_BERGET, 0, 0x50 },
    { level_kullen_bonus, &level_kullen_bonus_size, 6, PAGE_BONUS_KULLEN, 0, 0x60 },
};

/* The game's levels in order, with their region and story page. Add new levels here and to
   MSNT_LEVELS in CMakeLists.txt. */
#include "campaign.h"

extern const uint8_t level_tradgarden_1_1[];
extern const size_t level_tradgarden_1_1_size;
extern const uint8_t level_tradgarden_1_2[];
extern const size_t level_tradgarden_1_2_size;
extern const uint8_t level_skogen_2_1[];
extern const size_t level_skogen_2_1_size;
extern const uint8_t level_skogen_2_2[];
extern const size_t level_skogen_2_2_size;
extern const uint8_t level_tjarnen_3_1[];
extern const size_t level_tjarnen_3_1_size;
extern const uint8_t level_tjarnen_3_2[];
extern const size_t level_tjarnen_3_2_size;
extern const uint8_t level_tjarnen_3_3[];
extern const size_t level_tjarnen_3_3_size;
extern const uint8_t level_myren_4_1[];
extern const size_t level_myren_4_1_size;
extern const uint8_t level_myren_4_2[];
extern const size_t level_myren_4_2_size;
extern const uint8_t level_berget_5_1[];
extern const size_t level_berget_5_1_size;

const level_info LEVELS[] = {
    { level_tradgarden_1_1, &level_tradgarden_1_1_size, 1, PAGE_TRADGARDEN },
    { level_tradgarden_1_2, &level_tradgarden_1_2_size, 1, PAGE_JAKT },
    { level_skogen_2_1, &level_skogen_2_1_size, 2, PAGE_SKOGEN },
    { level_skogen_2_2, &level_skogen_2_2_size, 2, PAGE_RADET },
    { level_tjarnen_3_1, &level_tjarnen_3_1_size, 3, PAGE_TJARNEN },
    { level_tjarnen_3_2, &level_tjarnen_3_2_size, 3, PAGE_BACKEN },
    { level_tjarnen_3_3, &level_tjarnen_3_3_size, 3, PAGE_NACKEN },
    { level_myren_4_1, &level_myren_4_1_size, 4, PAGE_MYREN },
    { level_myren_4_2, &level_myren_4_2_size, 4, PAGE_RING },
    { level_berget_5_1, &level_berget_5_1_size, 5, PAGE_BERGET },
};
const int32_t LEVEL_COUNT = sizeof LEVELS / sizeof LEVELS[0];

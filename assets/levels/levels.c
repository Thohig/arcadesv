/* The game's levels in order, with their region and story page. Add new levels here and to
   MSNT_LEVELS in CMakeLists.txt. */
#include "campaign.h"

extern const uint8_t level_tjarnen_3_1[];
extern const size_t level_tjarnen_3_1_size;
extern const uint8_t level_tjarnen_3_2[];
extern const size_t level_tjarnen_3_2_size;
extern const uint8_t level_tjarnen_3_3[];
extern const size_t level_tjarnen_3_3_size;

const level_info LEVELS[] = {
    { level_tjarnen_3_1, &level_tjarnen_3_1_size, 3, PAGE_TJARNEN },
    { level_tjarnen_3_2, &level_tjarnen_3_2_size, 3, PAGE_BACKEN },
    { level_tjarnen_3_3, &level_tjarnen_3_3_size, 3, PAGE_NACKEN },
};
const int32_t LEVEL_COUNT = sizeof LEVELS / sizeof LEVELS[0];

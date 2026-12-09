/* The game's levels in order, with their region and story page. Add new levels here and to
   MSNT_LEVELS in CMakeLists.txt. */
#include "campaign.h"

extern const uint8_t level_tjarnen_3_1[];
extern const size_t level_tjarnen_3_1_size;

const level_info LEVELS[] = {
    { level_tjarnen_3_1, &level_tjarnen_3_1_size, 3, PAGE_TJARNEN },
};
const int32_t LEVEL_COUNT = sizeof LEVELS / sizeof LEVELS[0];

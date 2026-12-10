#include "strings.h"

extern const char *const STRINGS_SV[STR_COUNT];

static const char *const *const TABLES[LANG_COUNT] = { STRINGS_SV };
static language current = LANG_SV;

void str_set_language(language lang)
{
    if (lang >= 0 && lang < LANG_COUNT) current = lang;
}

const char *str_get(string_id id)
{
    const char *s;
    if (id < 0 || id >= STR_COUNT) return "";
    s = TABLES[current][id];
    return s ? s : "";
}

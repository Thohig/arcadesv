#include "strings.h"

extern const char *const STRINGS_SV[STR_COUNT];
extern const char *const STRINGS_EN[STR_COUNT];

static const char *const *const TABLES[LANG_COUNT] = { STRINGS_SV, STRINGS_EN };
static language current = LANG_SV;

void str_set_language(language lang)
{
    if (lang >= 0 && lang < LANG_COUNT) current = lang;
}

language str_language(void) { return current; }

const char *str_get(string_id id)
{
    const char *s;
    if (id < 0 || id >= STR_COUNT) return "";
    s = TABLES[current][id];
    if (!s) s = STRINGS_SV[id]; /* not translated yet */
    return s ? s : "";
}

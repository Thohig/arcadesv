#include "strings.h"

extern const char *const STRINGS_SV[STR_COUNT];
extern const char *const STRINGS_SV_JUL[STR_COUNT];

static const char *const *const TABLES[LANG_COUNT] = { STRINGS_SV };
static const char *const *const JUL_TABLES[LANG_COUNT] = { STRINGS_SV_JUL };
static language current = LANG_SV;
static int jul;

void str_set_jul(int on) { jul = on != 0; }
int str_jul(void) { return jul; }

void str_set_language(language lang)
{
    if (lang >= 0 && lang < LANG_COUNT) current = lang;
}

const char *str_get(string_id id)
{
    const char *s;
    if (id < 0 || id >= STR_COUNT) return "";
    s = jul ? JUL_TABLES[current][id] : 0;
    if (!s) s = TABLES[current][id];
    return s ? s : "";
}

int str_jul_on(int setting, int month, int day)
{
    if (setting == JUL_ON) return 1;
    if (setting == JUL_OFF) return 0;
    return month == 11 || month == 12 || (month == 1 && day <= 6);
}

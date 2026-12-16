#include "strings.h"

extern const char *const STRINGS_SV[STR_COUNT];
extern const char *const STRINGS_SV_JUL[STR_COUNT];
extern const char *const STRINGS_SV_LASSE_STINA[STR_COUNT];
extern const char *const STRINGS_SV_MAJKEN_STINA[STR_COUNT];
extern const char *const STRINGS_SV_JUL_LASSE_STINA[STR_COUNT];
extern const char *const STRINGS_SV_JUL_MAJKEN_STINA[STR_COUNT];
extern const char *const STRINGS_SV_TRIO[STR_COUNT];
extern const char *const STRINGS_SV_JUL_TRIO[STR_COUNT];
extern const char *const STRINGS_EN[STR_COUNT];
extern const char *const STRINGS_EN_JUL[STR_COUNT];
extern const char *const STRINGS_EN_LASSE_STINA[STR_COUNT];
extern const char *const STRINGS_EN_MAJKEN_STINA[STR_COUNT];
extern const char *const STRINGS_EN_JUL_LASSE_STINA[STR_COUNT];
extern const char *const STRINGS_EN_JUL_MAJKEN_STINA[STR_COUNT];
extern const char *const STRINGS_EN_TRIO[STR_COUNT];
extern const char *const STRINGS_EN_JUL_TRIO[STR_COUNT];

static const char *const *const TABLES[LANG_COUNT] = { STRINGS_SV, STRINGS_EN };
static const char *const *const JUL_TABLES[LANG_COUNT] = { STRINGS_SV_JUL, STRINGS_EN_JUL };
/* by pair (core/figure.h), and last the trio (PAIR_ALL): 0 Lasse + Majken has none of its own */
static const char *const *const PAIR_TABLES[LANG_COUNT][STR_PAIRS] = {
    { 0, STRINGS_SV_LASSE_STINA, STRINGS_SV_MAJKEN_STINA, STRINGS_SV_TRIO },
    { 0, STRINGS_EN_LASSE_STINA, STRINGS_EN_MAJKEN_STINA, STRINGS_EN_TRIO },
};
static const char *const *const JUL_PAIR_TABLES[LANG_COUNT][STR_PAIRS] = {
    { 0, STRINGS_SV_JUL_LASSE_STINA, STRINGS_SV_JUL_MAJKEN_STINA, STRINGS_SV_JUL_TRIO },
    { 0, STRINGS_EN_JUL_LASSE_STINA, STRINGS_EN_JUL_MAJKEN_STINA, STRINGS_EN_JUL_TRIO },
};
static language current = LANG_SV;
static int jul, pair;

void str_set_jul(int on) { jul = on != 0; }
int str_jul(void) { return jul; }
void str_set_pair(int p) { pair = p > 0 && p < STR_PAIRS ? p : 0; }
int str_pair(void) { return pair; }

void str_set_language(language lang)
{
    if (lang >= 0 && lang < LANG_COUNT) current = lang;
}
language str_language(void) { return current; }

/* the text in one language, the most particular first: the Christmas pair's, the pair's, the
   Christmas night's, the usual one */
static const char *lookup(language l, string_id id)
{
    const char *s = jul && JUL_PAIR_TABLES[l][pair] ? JUL_PAIR_TABLES[l][pair][id] : 0;
    if (!s && PAIR_TABLES[l][pair]) s = PAIR_TABLES[l][pair][id];
    if (!s && jul) s = JUL_TABLES[l][id];
    if (!s) s = TABLES[l][id];
    return s;
}

const char *str_get(string_id id)
{
    const char *s;
    if (id < 0 || id >= STR_COUNT) return "";
    s = lookup(current, id);
    if (!s && current != LANG_SV) s = lookup(LANG_SV, id); /* not translated yet: the Swedish */
    return s ? s : "";
}

int str_jul_on(int setting, int month, int day)
{
    if (setting == JUL_ON) return 1;
    if (setting == JUL_OFF) return 0;
    return month == 11 || month == 12 || (month == 1 && day <= 6);
}

const char *str_get_for(string_id id, int p, int j)
{
    int was_pair = pair, was_jul = jul;
    const char *s;
    str_set_pair(p);
    str_set_jul(j);
    s = str_get(id);
    pair = was_pair;
    jul = was_jul;
    return s;
}

/* The texts, and the sound effects. */
#include <string.h>
#include "test.h"
#include "strings.h"
#include "font.h"
#include "sfx.h"
#include "figure.h"
#include "campaign.h"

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
/* the Swedish tables, then the English ones in the same order */
static const char *const *const ALL_TABLES[] = { STRINGS_SV, STRINGS_SV_JUL, STRINGS_SV_LASSE_STINA, STRINGS_SV_MAJKEN_STINA,
                                                 STRINGS_SV_JUL_LASSE_STINA, STRINGS_SV_JUL_MAJKEN_STINA, STRINGS_SV_TRIO, STRINGS_SV_JUL_TRIO,
                                                 STRINGS_EN, STRINGS_EN_JUL, STRINGS_EN_LASSE_STINA, STRINGS_EN_MAJKEN_STINA,
                                                 STRINGS_EN_JUL_LASSE_STINA, STRINGS_EN_JUL_MAJKEN_STINA, STRINGS_EN_TRIO, STRINGS_EN_JUL_TRIO };
#define TABLE_COUNT ((int)(sizeof ALL_TABLES / sizeof ALL_TABLES[0]))

static int has_glyph(const font_t *f, unsigned code)
{
    int i;
    for (i = 0; i < f->count; i++)
        if (f->glyphs[i].code == code) return 1;
    return 0;
}

/* Every character of every text is in the Mac's bitmap fonts (tools/bilder/build_font.py). */
static void test_strings_fonts(void)
{
    int id;
    for (id = 1; id < TABLE_COUNT * STR_COUNT; id++) {
        const unsigned char *p = (const unsigned char *)ALL_TABLES[id / STR_COUNT][id % STR_COUNT];
        while (p && *p) {
            unsigned c = *p++;
            if (c >= 0xE0) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
            else if (c >= 0xC0) { c = (c & 31) << 6 | (p[0] & 63); p++; }
            if (c == '\n') continue;
            if (!has_glyph(&FONT_MAIN, c) || !has_glyph(&FONT_SMALL, c)) {
                printf("  string %d: U+%04X has no glyph\n", id, c);
                CHECK(0);
            }
        }
    }
}

/* The Christmas night: by the date from 1 November to 6 January, or always or never; its texts
   replace only those it has, and every text it changes is there without it too. */
static void test_strings_jul(void)
{
    int id;
    CHECK(str_jul_on(JUL_AUTO, 11, 1) && str_jul_on(JUL_AUTO, 12, 31) && str_jul_on(JUL_AUTO, 1, 6));
    CHECK(!str_jul_on(JUL_AUTO, 1, 7) && !str_jul_on(JUL_AUTO, 10, 31) && !str_jul_on(JUL_AUTO, 6, 21));
    CHECK(str_jul_on(JUL_ON, 6, 21) && !str_jul_on(JUL_OFF, 12, 24));
    CHECK(strcmp(str_get(STR_TITLE), "Midsommarnattens tjuv") == 0);
    str_set_jul(1);
    CHECK(strcmp(str_get(STR_TITLE), "Julnattens tjuv") == 0);
    CHECK(strcmp(str_get(STR_PAUSED), STRINGS_SV[STR_PAUSED]) == 0); /* not changed: the usual one */
    str_set_jul(0);
    CHECK(strcmp(str_get(STR_TITLE), "Midsommarnattens tjuv") == 0);
    for (id = 1; id < STR_COUNT; id++)
        if (STRINGS_SV_JUL[id]) CHECK(STRINGS_SV[id] != 0);
}

/* The texts that name only a figure, as it is: they are chosen by the figure, not the pair */
static int by_figure(int id)
{
    static const int IDS[] = { STR_LASSE_RESPAWN, STR_MAJKEN_RESPAWN, STR_NAME_LASSE, STR_NAME_MAJKEN, STR_CATCH_MAJKEN,
                               STR_CATCH_LASSE, STR_MENU_PLAYERS_LASSE, STR_MENU_PLAYERS_MAJKEN, STR_RADE_LURE_LASSE,
                               STR_RADE_LURE_MAJKEN, STR_BOOK_PAIR0, STR_BOOK_PAIR1, STR_BOOK_PAIR2, STR_BOOK_PAIR_ALL };
    int i;
    for (i = 0; i < (int)(sizeof IDS / sizeof IDS[0]); i++)
        if (IDS[i] == id) return 1;
    return 0;
}

/* The pair's texts: one with Stina never names Majken's sling or Pappa where he is not, and one
   without Lasse never his key, watch or belly flop as theirs; the Christmas night has its own
   for every text that has both; the base is there for each. */
static void test_strings_pair(void)
{
    static const char *const NOT1[] = { "Majken", "slangbell", "kottar", "maskros", "glid", 0 };
    static const char *const NOT2[] = { "Pappa", "pappas axlar", "Lasse", "magplask", "med nyckeln", "stålnyckeln,", 0 };
    int id, j, k;
    for (id = 1; id < STR_COUNT; id++) {
        if (STRINGS_SV_LASSE_STINA[id] || STRINGS_SV_MAJKEN_STINA[id]) CHECK(STRINGS_SV[id] != 0);
        if (STRINGS_SV_JUL[id] && STRINGS_SV_LASSE_STINA[id]) CHECK(STRINGS_SV_JUL_LASSE_STINA[id] != 0);
        if (STRINGS_SV_JUL[id] && STRINGS_SV_MAJKEN_STINA[id]) CHECK(STRINGS_SV_JUL_MAJKEN_STINA[id] != 0);
        if (STRINGS_SV_JUL_LASSE_STINA[id] || STRINGS_SV_JUL_MAJKEN_STINA[id]) CHECK(STRINGS_SV_JUL[id] != 0);
        if (by_figure(id)) continue;
        for (j = 0; j < 2; j++) {
            const char *t1 = str_get_for((string_id)id, PAIR_LASSE_STINA, j), *t2 = str_get_for((string_id)id, PAIR_MAJKEN_STINA, j);
            /* Majken asleep at home, and the pages that tell of her, may name her */
            int home1 = strstr(t1, "hängmattan") || strstr(t1, "soffan");
            for (k = 0; NOT1[k]; k++)
                if (strstr(t1, NOT1[k]) && !(home1 && k == 0) && !(id == STR_SEED_TIP || id == STR_SEED_TAKEN || id == STR_HELP_STUCK) &&
                    !(k == 3 && (id == STR_STORY_BONUS_SKOGEN || id == STR_STORY_FROET)) /* the giant seeds */) {
                    printf("  Lasse + Stina, string %d%s: \"%s\"\n", id, j ? " (jul)" : "", NOT1[k]);
                    CHECK(0);
                }
            for (k = 0; NOT2[k]; k++)
                if (strstr(t2, NOT2[k]) && !(id == STR_STONE_STUCK && k == 3) && !(id == STR_STORY_INTRO && k == 0) /* Pappa stays at the dance */) {
                    printf("  Majken + Stina, string %d%s: \"%s\"\n", id, j ? " (jul)" : "", NOT2[k]);
                    CHECK(0);
                }
        }
    }
    /* The trio's: each has a usual text and, where that has one, a Christmas text of its own; the
       story pages it has name all three, and none of them leaves anyone at home */
    for (id = 1; id < STR_COUNT; id++) {
        if (STRINGS_SV_TRIO[id]) CHECK(STRINGS_SV[id] != 0 && STRINGS_EN_TRIO[id] != 0);
        if (STRINGS_EN_TRIO[id]) CHECK(STRINGS_SV_TRIO[id] != 0);
        if (STRINGS_SV_JUL[id] && STRINGS_SV_TRIO[id]) CHECK(STRINGS_SV_JUL_TRIO[id] != 0 && STRINGS_EN_JUL_TRIO[id] != 0);
        if (STRINGS_SV_JUL_TRIO[id]) CHECK(STRINGS_SV_TRIO[id] != 0 && STRINGS_SV_JUL[id] != 0);
        for (j = 0; j < 2; j++) {
            const char *t = str_get_for((string_id)id, PAIR_ALL, j);
            if (strstr(t, "hängmattan") || strstr(t, "somnat i soffan")) {
                printf("  the trio, string %d%s: someone stays at home\n", id, j ? " (jul)" : "");
                CHECK(0);
            }
        }
    }
    CHECK(strstr(str_get_for(STR_STORY_INTRO, PAIR_ALL, 0), "Stina") && strstr(str_get_for(STR_STORY_INTRO, PAIR_ALL, 0), "Majken"));
    CHECK(strstr(str_get_for(STR_STORY_END, PAIR_ALL, 1), "Lasse, Majken och Stina") != 0);
    CHECK(strcmp(str_get_for(STR_TOMTE_0, PAIR_ALL, 0), STRINGS_SV[STR_TOMTE_0]) == 0); /* Lasse's and Majken's keys */
    /* what is set: the pair, then back */
    str_set_pair(PAIR_MAJKEN_STINA);
    CHECK(strstr(str_get(STR_TOMTE_0), "Majken går") != 0);
    str_set_jul(1);
    CHECK(strstr(str_get(STR_TOMTE_0), "Jultomten") != 0 && strstr(str_get(STR_TOMTE_0), "Majken går") != 0);
    str_set_jul(0);
    str_set_pair(PAIR_LASSE_MAJKEN);
    CHECK(strcmp(str_get(STR_TOMTE_0), STRINGS_SV[STR_TOMTE_0]) == 0);
}

/* A tip names the down key as it is chosen ({L3}, {M3}), not as an arrow that is one player's
   key only; the menus' own help lines are about the arrow keys. And the trio's ride gags blame
   nobody by name: with three it is another who ducks, and either may shoot. */
static void test_strings_keys(void)
{
    static const char *const NAMES[] = { "Pappa", "Majken", "Stina", "Dad", 0 };
    static const int RIDE[] = { STR_CART_BEAM, STR_BARROW_LINE, STR_DROP_SHOT };
    int id, k, j;
    for (id = 1; id < TABLE_COUNT * STR_COUNT; id++) {
        const char *t = ALL_TABLES[id / STR_COUNT][id % STR_COUNT];
        if (!t || id % STR_COUNT == STR_MENU_HELP || id % STR_COUNT == STR_BOOK_HELP) continue;
        if (strstr(t, "\xE2\x86\x93")) { /* ↓ */
            printf("  table %d string %d: an arrow for the down key\n", id / STR_COUNT, id % STR_COUNT);
            CHECK(0);
        }
    }
    for (k = 0; k < 3; k++) {
        CHECK(STRINGS_SV_TRIO[RIDE[k]] != 0 && STRINGS_EN_TRIO[RIDE[k]] != 0);
        for (j = 0; NAMES[j]; j++) {
            CHECK(!STRINGS_SV_TRIO[RIDE[k]] || !strstr(STRINGS_SV_TRIO[RIDE[k]], NAMES[j]));
            CHECK(!STRINGS_EN_TRIO[RIDE[k]] || !strstr(STRINGS_EN_TRIO[RIDE[k]], NAMES[j]));
        }
    }
    /* Majken's key by her place: second with Pappa, first with Stina */
    CHECK(strstr(STRINGS_SV[STR_CRACK_TIP], "{M3}") && strstr(STRINGS_SV_MAJKEN_STINA[STR_CRACK_TIP], "{L3}"));
    CHECK(strstr(STRINGS_SV[STR_HELP_STUCK], "{M3}") && strstr(STRINGS_SV_MAJKEN_STINA[STR_HELP_STUCK], "{L3}"));
}

/* The sound effects: each fits the web page's buffer (16384 samples), is not silent and never
   clips the 8-bit range all the way, and is rendered the same way twice. */
static void test_sfx(void)
{
    static uint8_t a[16384], b[16384];
    int id;
    for (id = 0; id < SFX_COUNT; id++) {
        int n = sfx_length(id), i, lo = 255, hi = 0;
        CHECK(n > 0 && n <= (int)sizeof a);
        if (n <= 0 || n > (int)sizeof a) continue;
        sfx_render(id, a);
        sfx_render(id, b);
        CHECK(memcmp(a, b, (size_t)n) == 0);
        for (i = 0; i < n; i++) {
            if (a[i] < lo) lo = a[i];
            if (a[i] > hi) hi = a[i];
        }
        /* the effects sit under the music, so the quietest swing only about +-15 */
        if (hi - lo < 24) printf("  sound %d is almost silent (%d..%d)\n", id, lo, hi);
        CHECK(hi - lo >= 24);
        CHECK(lo >= 1 && hi <= 255);
        CHECK(a[n - 1] > 118 && a[n - 1] < 138); /* ends near silence: no click */
    }
}

/* how many times the {L.}/{M.} key marks, %, and \n are in a text */
static int marks(const char *t)
{
    int n = 0;
    for (; t && *t; t++) n += (*t == '{') * 100 + (*t == '%') * 10000 + (*t == '\n');
    return n;
}

/* English (docs/planer/PLAN_ENGELSKA.md): every Swedish text has an English one in the same
   table and no other, with the same key marks and line breaks, the same spaces at the ends (a
   piece joined to another), and the game plays the same in both languages. */
static void test_strings_english(void)
{
    static level_t lv;
    int t, id, missing = 0;
    uint32_t sv, en;
    for (t = 0; t < TABLE_COUNT / 2; t++)
        for (id = 1; id < STR_COUNT; id++) {
            const char *a = ALL_TABLES[t][id], *b = ALL_TABLES[t + TABLE_COUNT / 2][id];
            size_t la, lb;
            if (!a != !b) {
                if (missing++ < 10) printf("  table %d string %d: %s\n", t, id, a ? "no English" : "English without Swedish");
                continue;
            }
            if (!a) continue;
            la = strlen(a);
            lb = strlen(b);
            if (marks(a) != marks(b)) { printf("  table %d string %d: the marks differ\n", t, id); CHECK(0); }
            if ((la && a[0] == ' ') != (lb && b[0] == ' ') || (la && a[la - 1] == ' ') != (lb && b[lb - 1] == ' ')) {
                printf("  table %d string %d: the spaces at the ends differ\n", t, id);
                CHECK(0);
            }
        }
    if (missing) printf("  %d texts differ in which language has them\n", missing);
    CHECK(missing == 0);
    str_set_language(LANG_EN);
    CHECK(str_language() == LANG_EN);
    CHECK(strcmp(str_get(STR_TITLE), "The Thief of Midsummer Night") == 0);
    str_set_jul(1);
    CHECK(strcmp(str_get(STR_TITLE), "The Thief of Christmas Night") == 0);
    str_set_jul(0);
    CHECK(level_load(&lv, LEVELS[0].data, *LEVELS[0].size) == 0);
    en = game_selftest(&lv, 31, 20 * STEPS_PER_SECOND);
    str_set_language(LANG_SV);
    sv = game_selftest(&lv, 31, 20 * STEPS_PER_SECOND);
    CHECK(en == sv);
    CHECK(strcmp(str_get(STR_TITLE), "Midsommarnattens tjuv") == 0);
}

const test_case STRING_TESTS[] = {
    { "every text has glyphs in the Mac fonts", test_strings_fonts },
    { "the Christmas night's texts", test_strings_jul },
    { "the pairs' texts", test_strings_pair },
    { "the English texts", test_strings_english },
    { "the tips name the chosen keys, and the trio's ride gags nobody", test_strings_keys },
    { "the sound effects are sound and deterministic", test_sfx },
    { 0, 0 }
};

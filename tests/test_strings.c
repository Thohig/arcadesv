/* The texts in every language, and the sound effects. */
#include <string.h>
#include "test.h"
#include "strings.h"
#include "font.h"
#include "sfx.h"

extern const char *const STRINGS_SV[STR_COUNT];
extern const char *const STRINGS_EN[STR_COUNT];

static int has_glyph(const font_t *f, unsigned code)
{
    int i;
    for (i = 0; i < f->count; i++)
        if (f->glyphs[i].code == code) return 1;
    return 0;
}

/* Every character of every text is in the Mac's bitmap fonts (tools/build_font.py). */
static void test_strings_fonts(void)
{
    const char *const *tables[2] = { STRINGS_SV, STRINGS_EN };
    int t, id;
    for (t = 0; t < 2; t++)
        for (id = 1; id < STR_COUNT; id++) {
            const unsigned char *p = (const unsigned char *)tables[t][id];
            while (p && *p) {
                unsigned c = *p++;
                if (c >= 0xE0) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
                else if (c >= 0xC0) { c = (c & 31) << 6 | (p[0] & 63); p++; }
                if (c == '\n') continue;
                if (!has_glyph(&FONT_MAIN, c) || !has_glyph(&FONT_SMALL, c)) {
                    printf("  string %d in language %d: U+%04X has no glyph\n", id, t, c);
                    CHECK(0);
                }
            }
        }
}

/* Every Swedish text has an English one, and the language can be changed back and forth. */
static void test_strings_english(void)
{
    int id;
    for (id = 1; id < STR_COUNT; id++) {
        if (!STRINGS_EN[id] || !STRINGS_SV[id]) printf("  string %d is missing\n", id);
        CHECK(STRINGS_SV[id] && STRINGS_EN[id]);
    }
    str_set_language(LANG_EN);
    CHECK(strcmp(str_get(STR_MENU_KEYS), "Keys") == 0);
    str_set_language(LANG_SV);
    CHECK(strcmp(str_get(STR_MENU_KEYS), "Tangenter") == 0);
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
        if (hi - lo < 40) printf("  sound %d is almost silent (%d..%d)\n", id, lo, hi);
        CHECK(hi - lo >= 40);
        CHECK(lo >= 1 && hi <= 255);
        CHECK(a[n - 1] > 118 && a[n - 1] < 138); /* ends near silence: no click */
    }
}

const test_case STRING_TESTS[] = {
    { "every text has glyphs in the Mac fonts", test_strings_fonts },
    { "every text is in English too", test_strings_english },
    { "the sound effects are sound and deterministic", test_sfx },
    { 0, 0 }
};

/* The texts, and the sound effects. */
#include <string.h>
#include "test.h"
#include "strings.h"
#include "font.h"
#include "sfx.h"

extern const char *const STRINGS_SV[STR_COUNT];
extern const char *const STRINGS_SV_JUL[STR_COUNT];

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
    int id;
    for (id = 1; id < 2 * STR_COUNT; id++) {
        const unsigned char *p = (const unsigned char *)(id < STR_COUNT ? STRINGS_SV[id] : STRINGS_SV_JUL[id - STR_COUNT]);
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

const test_case STRING_TESTS[] = {
    { "every text has glyphs in the Mac fonts", test_strings_fonts },
    { "the Christmas night's texts", test_strings_jul },
    { "the sound effects are sound and deterministic", test_sfx },
    { 0, 0 }
};

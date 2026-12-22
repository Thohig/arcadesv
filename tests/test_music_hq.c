/* The web's music (music_hq.c): floating point is fine here, it never touches the game. */
#include <math.h>
#include <string.h>
#include "test.h"
#include "music_hq.h"
#include "sfx.h"

static music_hq h;
static float buf[2 * 48000];

/* every tune is whole bars, so the lily pads and the ring keep their beat in every region */
static void test_hq_tunes_are_whole_bars(void)
{
    int s;
    hq_init(&h, 48000);
    for (s = 0; s < HQ_SONGS; s++) {
        CHECK(hq_rows(s) > 0 && hq_rows(s) % 6 == 0);
        CHECK(hq_length(&h, s) == hq_rows(s) * 14400); /* a row is 0.3 s, as in the core */
    }
}

/* every tune sounds, is not too loud and has no holes in the numbers */
static void test_hq_tunes_sound(void)
{
    int s, i;
    for (s = 0; s < HQ_SONGS; s++) {
        float pk = 0;
        double sum = 0;
        int bad = 0;
        hq_init(&h, 48000);
        hq_force_song(&h, s);
        for (i = 0; i < HQ_CHANNELS; i++) h.ch[i].gain = h.ch[i].target = i < 9 ? 1.0f : 0.0f;
        h.voices = 64;
        hq_render(&h, buf, 48000);
        for (i = 0; i < 2 * 48000; i++) {
            if (buf[i] != buf[i]) bad++;
            if (fabsf(buf[i]) > pk) pk = fabsf(buf[i]);
            sum += buf[i] * buf[i];
        }
        CHECK(bad == 0);
        CHECK(pk < 0.9f);
        CHECK(sqrt(sum / (2.0 * 48000)) > 0.03);
    }
}

/* the tune follows the place: the family's at home and in the book, the region's in a level,
   the family's again in the finale on Kullen and on the Christmas night */
static void test_hq_tune_for_the_place(void)
{
    static music_t m;
    static campaign_t c;
    static const int WANT[7] = { 0, HQ_VISA, HQ_SKOGEN, HQ_TJARNEN, HQ_MYREN, HQ_BERGET, HQ_KULLEN };
    int r;
    memset(&c, 0, sizeof c);
    music_init(&m);
    hq_init(&h, 44100);
    c.mode = CAMP_PAGE;
    music_track(&m, &c, 0, 0);
    hq_track(&h, &m, &c, 0, 0);
    CHECK(h.want_song == HQ_VISA);
    c.mode = CAMP_PLAY;
    for (r = 1; r <= 6; r++) {
        c.level_loaded = first_level_of(r);
        music_track(&m, &c, 0, 0);
        hq_track(&h, &m, &c, 1, 0);
        CHECK(h.want_song == WANT[r]);
        hq_render(&h, buf, 44100); /* the old tune fades out and the new one comes in */
        CHECK(hq_song(&h) == WANT[r]);
    }
    c.game.kulle.on = 1;
    c.game.kulle.phase = KULLE_MELODY;
    music_track(&m, &c, 0, 0);
    hq_track(&h, &m, &c, 1, 0);
    CHECK(h.want_song == HQ_VISA && h.ch[13].target == 1.0f); /* the finale: the tune on the nyckelharpa too */
    c.game.kulle.on = 0;
    c.level_loaded = first_level_of(3);
    music_set_jul(&m, 1);
    music_track(&m, &c, 0, 0);
    hq_track(&h, &m, &c, 1, 0);
    CHECK(h.want_song == HQ_TJARNEN); /* the Christmas night: the region's tune, with Christmas in it */
    CHECK(h.ch[4].target >= 0.7f && h.ch[14].target >= 0.45f); /* the sleigh bells and the celesta */
    c.level_loaded = first_level_of(1);
    music_track(&m, &c, 0, 0);
    hq_track(&h, &m, &c, 1, 0);
    CHECK(h.want_song == HQ_VISA); /* at home the family's tune, on the celesta */
    music_set_jul(&m, 0);
}

/* in a level the tune keeps the core's clock: a jump at the start, then it stays within a beat */
static void test_hq_follows_the_core(void)
{
    static music_t m;
    static campaign_t c;
    int i;
    memset(&c, 0, sizeof c);
    music_init(&m);
    hq_init(&h, 48000);
    c.mode = CAMP_PLAY;
    c.level_loaded = first_level_of(2);
    music_track(&m, &c, 0, 0);
    hq_track(&h, &m, &c, 1, 0);
    hq_render(&h, buf, 48000); /* into the forest's tune */
    for (i = 0; i < 100; i++) {
        double want, len = hq_length(&h, hq_song(&h)), d;
        c.game.tick = i + 1;
        hq_track(&h, &m, &c, 1, 0);
        hq_render(&h, buf, 48000 / STEPS_PER_SECOND);
        want = fmod((double)(i + 2) * 48000 / STEPS_PER_SECOND + h.offset_bars * 6 * h.row_len, len);
        d = fabs(want - h.pos);
        if (d > len / 2) d = len - d;
        if (i > 10) CHECK(d < 48000 * 0.13);
    }
}

/* the layers: a chase brings the stamping and the second voice, a väsen close the danger drone,
   the last of the night a pulse */
static void test_hq_layers(void)
{
    static music_t m;
    static campaign_t c;
    int i;
    memset(&c, 0, sizeof c);
    music_init(&m);
    hq_init(&h, 48000);
    c.mode = CAMP_PLAY;
    c.level_loaded = first_level_of(6);
    c.game.night_full = 1000;
    music_track(&m, &c, 0, 0);
    hq_track(&h, &m, &c, 1, 0);
    CHECK(h.ch[9].target == 0 && h.ch[10].target == 0 && h.ch[11].target == 0 && h.ch[12].target == 0);
    for (i = 0; i < 2 * STEPS_PER_SECOND; i++) { /* well into the tune */
        c.game.tick = i + 1;
        hq_track(&h, &m, &c, 1, 0);
        hq_render(&h, buf, 48000 / STEPS_PER_SECOND);
    }
    CHECK(h.ch[11].gain == 0 && h.ch[11].v.inst < 0);
    c.game.chase.on = 1;
    hq_mood(&h, HQ_MOOD_FEAR);
    c.game.night = 900;
    hq_track(&h, &m, &c, 1, 0);
    CHECK(h.ch[9].target == 1 && h.ch[10].target == 1 && h.ch[11].target == 1 && h.ch[12].target == 1);
    /* and the danger drone is heard, not only let in: its one note is at the tune's start */
    hq_render(&h, buf, 48000 / STEPS_PER_SECOND);
    CHECK(h.ch[11].gain > 0 && h.ch[11].v.inst >= 0);
    for (i = 0; i < 3 * STEPS_PER_SECOND; i++) {
        c.game.tick = 2 * STEPS_PER_SECOND + i + 1;
        hq_track(&h, &m, &c, 1, 0);
        hq_render(&h, buf, 48000 / STEPS_PER_SECOND);
    }
    CHECK(h.ch[11].gain == 1 && h.ch[11].v.inst >= 0);
}

/* the long effects end at the page's 48 kHz as they do at 44.1: the bell's first layer is longer
   than 65535 samples there, and still rings out */
static int sfx_tail_peak(int id, int32_t rate, int16_t *s)
{
    int n = sfx_length_at(id, rate), i, pk = 0;
    sfx_render16(id, rate, s);
    for (i = n - rate / 20; i < n; i++) { /* the last 50 ms */
        int v = s[i] < 0 ? -s[i] : s[i];
        if (v > pk) pk = v;
    }
    return pk;
}

static void test_sfx_long_layers(void)
{
    static int16_t s[96000];
    int id, longest = 0;
    for (id = 0; id < SFX_COUNT; id++) {
        int n = sfx_length_at(id, 48000), a, b;
        CHECK(n > 0 && n <= (int)(sizeof s / sizeof s[0]));
        if (n < 65536 || n > (int)(sizeof s / sizeof s[0])) continue;
        if (n > longest) longest = n;
        a = sfx_tail_peak(id, 44100, s);
        b = sfx_tail_peak(id, 48000, s);
        CHECK(b <= a * 2 + 64);
    }
    CHECK(longest > 65535); /* or nothing was tried */
    CHECK(sfx_tail_peak(SFX_BELL, 48000, s) < 100);
}

/* only quick repeats come softer: a long walk does not leave the steps at half for minutes */
static void test_sfx_gate_cools(void)
{
    sfx_gate g;
    int32_t rate, gain;
    uint32_t now = 1000;
    int i;
    sfx_gate_init(&g, 1);
    for (i = 0; i < 400; i++, now += 300) sfx_gate_play(&g, SFX_STEP_GRASS, now, &rate);
    now += 10000;
    gain = sfx_gate_play(&g, SFX_STEP_GRASS, now, &rate);
    CHECK(gain >= 232 * 224 / 256); /* a start's worth of heat left at the most, and the 1 dB */
}

/* the page's own sounds are there, sound, and stay within -1..1 */
static void test_hq_sounds(void)
{
    static float s[48000 * 6];
    int id, i;
    for (id = 0; id < HQS_COUNT; id++) {
        int n = hq_sfx_length(id, 48000), bad = 0;
        float pk = 0;
        CHECK(n > 0 && n <= (int)(sizeof s / sizeof s[0]));
        hq_sfx_render(id, 48000, s);
        for (i = 0; i < n; i++) {
            if (s[i] != s[i]) bad++;
            if (fabsf(s[i]) > pk) pk = fabsf(s[i]);
        }
        CHECK(bad == 0 && pk > 0.1f && pk <= 1.0f);
    }
}

const test_case MUSIC_HQ_TESTS[] = {
    { "the web's tunes are whole bars", test_hq_tunes_are_whole_bars },
    { "the web's tunes sound", test_hq_tunes_sound },
    { "the web's tune follows the place", test_hq_tune_for_the_place },
    { "the web's tune keeps the core's clock", test_hq_follows_the_core },
    { "the web's layers come with the game", test_hq_layers },
    { "the page's own sounds", test_hq_sounds },
    { "the long effects ring out at 48 kHz", test_sfx_long_layers },
    { "the effects' heat cools off", test_sfx_gate_cools },
    { 0, 0 }
};

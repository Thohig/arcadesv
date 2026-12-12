#include <string.h>
#include "test.h"
#include "music.h"

#define ALL_THREE (GIVES_BELL | GIVES_WHISTLE | GIVES_COWBELL)

static uint8_t straight[MUSIC_RATE * 130], cut[4096];

static uint32_t fnv(const uint8_t *p, int32_t n)
{
    uint32_t h = 2166136261u;
    while (n-- > 0) h = (h ^ *p++) * 16777619u;
    return h;
}

/* The song sounds, fills the 8 bits without clipping all the time, and is the same everywhere. */
static void test_music_renders(void)
{
    static music_t m;
    int32_t len, i, lo = 255, hi = 0, clipped = 0;
    music_init(&m);
    len = music_length();
    CHECK(len > MUSIC_RATE * 50 && len < (int32_t)sizeof straight);
    music_set_found(&m, ALL_THREE, 1);
    music_render(&m, straight, len);
    for (i = 0; i < len; i++) {
        if (straight[i] < lo) lo = straight[i];
        if (straight[i] > hi) hi = straight[i];
        if (straight[i] == 1 || straight[i] == 255) clipped++;
    }
    CHECK(hi - lo > 150); /* it is not quiet */
    CHECK(clipped < len / 1000); /* and rarely too loud */
    printf("  music: %d samples, %d..%d, %d clipped, checksum %08x\n", (int)len, (int)lo, (int)hi, (int)clipped,
           (unsigned)fnv(straight, len));
    CHECK(fnv(straight, len) == 0xb27714dfu); /* the same bytes on every machine */
}

/* The Christmas night: the celesta and the sleigh bells sound, differ from the midsummer music,
   are rarely too loud and are the same bytes on every machine. */
static void test_music_jul(void)
{
    static music_t m;
    static uint8_t jul[MUSIC_RATE * 120];
    int32_t len = music_length(), i, lo = 255, hi = 0, clipped = 0;
    m.jul = 0;
    music_set_jul(&m, 1);
    music_init(&m);
    CHECK(m.jul == 1); /* music_init keeps it */
    music_set_found(&m, ALL_THREE, 1);
    music_render(&m, jul, len);
    for (i = 0; i < len; i++) {
        if (jul[i] < lo) lo = jul[i];
        if (jul[i] > hi) hi = jul[i];
        if (jul[i] == 1 || jul[i] == 255) clipped++;
    }
    CHECK(hi - lo > 150);
    CHECK(clipped < len / 1000);
    CHECK(memcmp(jul, straight, (size_t)len) != 0);
    printf("  christmas music: %d..%d, %d clipped, checksum %08x\n", (int)lo, (int)hi, (int)clipped, (unsigned)fnv(jul, len));
    CHECK(fnv(jul, len) == 0xe38702beu);
    music_set_jul(&m, 0);
}

/* Jumping into the song gives the same sound as playing up to there. */
static void test_music_seek(void)
{
    static music_t m;
    static const int32_t AT[] = { 1, 3338, 50000, 123456, 200000, 333333, 400000, 612345 };
    int k;
    music_init(&m);
    music_set_found(&m, ALL_THREE, 1);
    /* the second round, where the notes ringing over from the first are there too */
    music_render(&m, straight, music_length());
    music_render(&m, straight, music_length());
    for (k = 0; k < (int)(sizeof AT / sizeof AT[0]); k++) {
        int32_t at = AT[k] % (music_length() - (int32_t)sizeof cut);
        music_init(&m);
        music_set_found(&m, ALL_THREE, 1);
        music_seek(&m, at);
        music_render(&m, cut, sizeof cut);
        if (memcmp(cut, straight + at, sizeof cut) != 0) printf("  differs after a jump to %d\n", (int)at);
        CHECK(memcmp(cut, straight + at, sizeof cut) == 0);
    }
}

/* Following the core: a level start jumps there, and a small lag is pulled in unheard. */
static void test_music_follow(void)
{
    static music_t m;
    int32_t i, want;
    music_init(&m);
    music_render(&m, cut, 2000);
    music_follow(&m, 0, 0); /* a level begins */
    CHECK(m.pos == 0);
    /* the core is 20 ms ahead of what is heard: within a second the song has caught up */
    for (i = 0; i < 50; i++) {
        music_follow(&m, i + 1, 0);
        music_render(&m, cut, MUSIC_RATE / STEPS_PER_SECOND);
    }
    want = (int32_t)((int64_t)51 * MUSIC_RATE / STEPS_PER_SECOND);
    CHECK(m.pos - want < 320 && want - m.pos < 320);
}

/* Each instrument a meeting gives turns on its channel, faded in. */
static void test_music_layers(void)
{
    static music_t m;
    music_init(&m);
    CHECK(m.gain[0] == 256 && m.gain[2] == 0 && m.gain[3] == 0);
    music_set_found(&m, GIVES_BELL, 0);
    CHECK(m.gain[2] == 0 && m.target[2] == 256 && m.target[3] == 0);
    music_render(&m, straight, MUSIC_RATE * 2);
    CHECK(m.gain[2] == 256 && m.gain[3] == 0);
    music_set_found(&m, GIVES_BELL | GIVES_WHISTLE, 1);
    CHECK(m.gain[3] == 256 && m.gain[4] == 0);
}

/* Näcken's fiddle: only in the tarn's levels, apart from the found sounds, and not too loud. */
static void test_music_fiddle(void)
{
    static music_t m;
    static campaign_t c;
    int32_t len, i, clipped = 0, f = 5; /* the fiddle */
    music_init(&m);
    CHECK(m.gain[f] == 0);
    music_set_fiddle(&m, 1, 1);
    music_set_found(&m, ALL_THREE, 1);
    music_set_found(&m, 0, 1);
    CHECK(m.gain[f] == 256); /* the found sounds leave it alone */
    music_set_found(&m, ALL_THREE, 1);
    len = music_length();
    music_render(&m, straight, len);
    for (i = 0; i < len; i++)
        if (straight[i] == 1 || straight[i] == 255) clipped++;
    printf("  with the fiddle: %d clipped, checksum %08x\n", (int)clipped, (unsigned)fnv(straight, len));
    CHECK(clipped < len / 1000);
    CHECK(fnv(straight, len) == 0x848d2f92u); /* the same bytes on every machine */
    /* in a level of region 3 it plays; on a page it does not */
    music_init(&m);
    memset(&c, 0, sizeof c);
    c.mode = CAMP_PLAY;
    c.level_loaded = first_level_of(3);
    CHECK(LEVELS[c.level_loaded].region == 3);
    music_track(&m, &c, 0, 0);
    CHECK(m.target[f] == 256);
    c.mode = CAMP_PAGE;
    music_track(&m, &c, 0, 0);
    CHECK(m.target[f] == 0);
}

/* The music grows with the meetings: after skogsrået the cowbell, after Näcken the fiddle stays
   in every level, after the will-o'-wisps the whistle; how many sounds were found does not matter. */
static void test_music_grows_with_meetings(void)
{
    static music_t m;
    static campaign_t c;
    int32_t i, rade = -1, ring = -1, after_nack = -1;
    for (i = 0; i < LEVEL_COUNT; i++) {
        if (LEVELS[i].page == PAGE_RADET) rade = i;
        if (LEVELS[i].page == PAGE_RING) ring = i;
        if (LEVELS[i].page == PAGE_NACKEN) after_nack = i + 1;
    }
    CHECK(rade > 0 && ring > rade && after_nack > 0 && after_nack < LEVEL_COUNT);
    music_init(&m);
    memset(&c, 0, sizeof c);
    c.mode = CAMP_PAGE;
    c.progress.sounds = 9; /* many sounds, but no meeting yet */
    music_track(&m, &c, 0, 0);
    CHECK(m.target[2] == 0 && m.target[3] == 0 && m.target[4] == 0);
    c.progress.level = rade + 1;
    music_track(&m, &c, 0, 0);
    CHECK(m.target[2] == 256 && m.target[4] == 256 && m.target[3] == 0); /* the bells of 1-2 and the cowbell */
    c.progress.level = after_nack;
    c.mode = CAMP_PLAY;
    c.level_loaded = after_nack;
    music_track(&m, &c, 0, 0);
    CHECK(LEVELS[after_nack].region != 3 && m.target[5] == 256); /* the fiddle stays */
    c.progress.level = ring + 1;
    music_track(&m, &c, 0, 0);
    CHECK(m.target[3] == 256);
    CHECK(campaign_instruments(LEVEL_COUNT) & GIVES_CHURCHBELL);
}

/* The horn comes with Bergtrollet's lur, and every voice won is one more hummed note: none sings
   without voices, more voices sing more, and the song stays the same length and in range. */
static int32_t loud(const uint8_t *b, int32_t n)
{
    int32_t i, sum = 0;
    for (i = 0; i < n; i++) sum += b[i] > 128 ? b[i] - 128 : 128 - b[i];
    return sum;
}
static void test_music_voices(void)
{
    static music_t m;
    int32_t len, none, few, all;
    music_init(&m);
    len = music_length();
    music_set_found(&m, GIVES_LUR, 1);
    CHECK(m.gain[6] == 256 && m.gain[7] == 0);
    music_set_found(&m, 0, 1);
    music_render(&m, straight, len);
    none = loud(straight, len);
    music_init(&m);
    music_set_voices(&m, 5, 1);
    CHECK(m.gain[7] == 256);
    music_render(&m, straight, len);
    few = loud(straight, len);
    music_init(&m);
    music_set_voices(&m, 99, 1);
    music_render(&m, straight, len);
    all = loud(straight, len);
    printf("  voices: loudness %d, 5 voices %d, all %d\n", (int)none, (int)few, (int)all);
    CHECK(none < few && few < all);
    music_set_voices(&m, 0, 1);
    CHECK(m.gain[7] == 0);
}

/* The setting "Musik": now and then it plays as a level starts and fades out after a minute,
   with the region's own sounds instead; it comes back with Mosslurven close by. Always: it never
   fades. Off: never heard, and the region's sounds are. */
static void test_music_sometimes(void)
{
    static music_t m;
    static campaign_t c;
    int step;
    memset(&c, 0, sizeof c);
    c.mode = CAMP_PLAY;
    c.level_loaded = first_level_of(1);
    c.game.moss.b.x = FX(9000);
    music_set_mode(&m, MUSIC_SOMETIMES);
    music_init(&m);
    CHECK(m.mode == MUSIC_SOMETIMES); /* kept by init */
    music_track(&m, &c, 0, 0);
    CHECK(m.presence_target == 256 && m.amb_target == 0);
    c.game.tick = TICKS(14000);
    music_track(&m, &c, 0, 0);
    CHECK(m.presence_target == 256); /* the level's start */
    c.game.tick = TICKS(16000);
    music_track(&m, &c, 0, 0);
    CHECK(m.presence_target == 0); /* 15 s in: it fades */
    for (step = 0; step < 6; step++) { /* 6 s of sound: faded out, the crickets in */
        music_track(&m, &c, 0, 0);
        music_render(&m, straight, MUSIC_RATE);
    }
    CHECK(m.presence == 0 && m.amb_region == 1 && m.amb_gain > 200);
    c.game.moss.b.x = c.game.players[0].b.x + FX(100); /* Mosslurven close by: he teases there all the time */
    music_track(&m, &c, 0, 0);
    CHECK(m.presence_target == 0);
    c.game.moss.ending = 1; /* the catch at the end: it plays */
    music_track(&m, &c, 0, 0);
    CHECK(m.presence_target == 256);
    c.game.moss.ending = 0;
    music_set_mode(&m, MUSIC_ALWAYS);
    c.game.moss.b.x = FX(9000);
    c.game.tick = TICKS(200000);
    music_track(&m, &c, 0, 0);
    CHECK(m.presence_target == 256 && m.amb_target == 0);
    music_set_mode(&m, MUSIC_OFF);
    music_track(&m, &c, 0, 0);
    CHECK(m.presence_target == 0);
    c.mode = CAMP_PAGE; /* a page: now and then it plays, and nothing of the region */
    music_set_mode(&m, MUSIC_SOMETIMES);
    music_track(&m, &c, 0, 0);
    CHECK(m.presence_target == 256 && m.amb_target == 0);
}

const test_case MUSIC_TESTS[] = {
    { "now and then the music rests, and the region is heard", test_music_sometimes },
    { "the horn and the voices won join the music", test_music_voices },
    { "the music sounds the same everywhere", test_music_renders },
    { "the Christmas music has a celesta and sleigh bells", test_music_jul },
    { "jumping into the music sounds as playing up to there", test_music_seek },
    { "the music follows the core's clock", test_music_follow },
    { "the meetings' instruments turn on the music's channels", test_music_layers },
    { "Näcken's fiddle plays by the tarn", test_music_fiddle },
    { "the music grows with the meetings", test_music_grows_with_meetings },
    { 0, 0 }
};

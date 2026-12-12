/* The music: see music.h. */
#include <string.h>
#include "music.h"
#include "tuning.h"

/* ---------------------------------------------------------------- the song */

/*
 * One string per channel, one token per row (an eighth note; a bar of 3/4 is six rows):
 *   c5, f#4 ...  a note (sharps only)    .  the note goes on    -  the note stops
 *   x            the instrument's own pitch
 * `|` only marks the bars. The song is A1 A2 B A2, 32 bars.
 */
#define A_START "a4 . d5 . f#5 . | a5 . . . f#5 g5 | a5 . g5 . f#5 . | e5 . . . . . | g5 . f#5 . e5 . | f#5 . d5 . b4 . | "
#define A1_END "b4 . c#5 . d5 . | e5 . . . . . | "
#define A2_END "a4 . e5 . c#5 . | d5 . . . . . | "
#define B_PART "b5 . a5 . g5 . | f#5 . . . e5 d5 | e5 . f#5 . g5 . | a5 . . . . . | b5 . a5 . g5 . | f#5 . e5 . d5 . | e5 . g5 . c#5 . | d5 . . . . . | "

/* the low tines, one chord a bar: D D D A G D, then A A or A D */
#define LD "d3 . f#4 . a4 . | "
#define LA "a2 . c#4 . e4 . | "
#define LG "g2 . b3 . d4 . | "
#define LOW_A1 LD LD LD LA LG LD LA LA
#define LOW_A2 LD LD LD LA LG LD LA LD
#define LOW_B LG LD LA LD LG LD LA LD

/* the bell rings the chord's root every other bar */
#define BELL_A "d6 . . . . . | . . . . . . | d6 . . . . . | . . . . . . | g5 . . . . . | . . . . . . | a5 . . . . . | . . . . . . | "
#define BELL_B "g5 . . . . . | . . . . . . | a5 . . . . . | . . . . . . | g5 . . . . . | . . . . . . | a5 . . . . . | d6 . . . . . | "

/* the whistle: a run into the next phrase in the A parts, the tune an octave up in B */
#define REST ". . . . . . | "
#define W_A1 REST REST REST ". . c#6 d6 e6 - | " REST REST REST ". . a5 b5 c#6 - | "
#define W_A2 REST REST REST ". . c#6 d6 e6 - | " REST REST REST ". . d6 e6 f#6 - | "
#define W_B "b6 . a6 . g6 . | f#6 . . . e6 d6 | e6 . f#6 . g6 . | a6 . . . . - | b6 . a6 . g6 . | f#6 . e6 . d6 - | " REST REST

/* Näcken's fiddle by the tarn: a stroke on every beat, the chord's root and then two of its
   tones (the lily pads go under on the beats) */
#define FD "d4 - a4 - f#4 - | "
#define FA "a3 - e4 - c#4 - | "
#define FG "g3 - d4 - b3 - | "
#define FIDDLE_A1 FD FD FD FA FG FD FA FA
#define FIDDLE_A2 FD FD FD FA FG FD FA FD
#define FIDDLE_B FG FD FA FD FG FD FA FD

/* the cowbell on the first and third beat */
#define COW "x . . . x . | "
#define COW_END "x . . . . . | "
#define COW_8 COW COW COW COW COW COW COW COW_END

/* the birch-bark horn from Bergtrollet: a long call at the start of each phrase */
#define LUR_A "a3 . . . d4 . | . . . . . - | " REST REST "a3 . . . e4 . | . . . . . - | " REST REST
#define LUR_B "g3 . . . d4 . | . . . . . - | " REST "a3 . . . e4 . | . . . . . - | " REST "d4 . . . a3 . | . . . . . - | "

/* the voices won in the bonus levels and in Maran's dream: a hummed part under the tune, two
   notes a bar from the chord. Each voice won is one more of its 64 notes (VOICE_ORDER). */
#define VD "a4 . . . f#4 . | "
#define VA "e4 . . . c#4 . | "
#define VG "d4 . . . b3 . | "
#define VOICE_A1 VD VD VD VA VG VD VA VA
#define VOICE_A2 VD VD VD VA VG VD VA VD
#define VOICE_B VG VD VA VD VG VD VA VD

static const char *const SONG[MUSIC_CHANNELS] = {
    A_START A1_END A_START A2_END B_PART A_START A2_END,
    LOW_A1 LOW_A2 LOW_B LOW_A2,
    BELL_A BELL_A BELL_B BELL_A,
    W_A1 W_A2 W_B W_A2,
    COW_8 COW_8 COW_8 COW_8,
    FIDDLE_A1 FIDDLE_A2 FIDDLE_B FIDDLE_A2,
    LUR_A LUR_A LUR_B LUR_A,
    VOICE_A1 VOICE_A2 VOICE_B VOICE_A2,
};

enum { I_TINE, I_TINE_LOW, I_BELL, I_WHISTLE, I_COWBELL, I_FIDDLE, I_LUR, I_VOICE, I_CELESTA, I_SLEIGH, INSTRUMENTS };
enum { C_VOICE = 7 }; /* the channel of the voices */

/* which instrument each channel plays, how loud (0..64), and the instrument (GIVES_*) a meeting
   must have given for it to play: 0 always. The fiddle is also heard where Näcken plays. */
#define NEEDS_FIDDLE GIVES_FIDDLE
#define NEEDS_VOICES (1 << 12) /* not an instrument: on while voices have been won */
static const int8_t CHANNEL_INSTRUMENT[MUSIC_CHANNELS] = { I_TINE, I_TINE_LOW, I_BELL, I_WHISTLE, I_COWBELL, I_FIDDLE, I_LUR, I_VOICE };
static const int8_t CHANNEL_VOLUME[MUSIC_CHANNELS] = { 64, 44, 34, 30, 30, 30, 20, 20 };
static const int16_t CHANNEL_NEEDS[MUSIC_CHANNELS] = { 0, 0, GIVES_BELL, GIVES_WHISTLE, GIVES_COWBELL, GIVES_FIDDLE, GIVES_LUR, NEEDS_VOICES };

#define MAX_ROWS 256
#define NOTE_OFF (-1)
#define NOTE_HOLD 0
#define NOTE_SELF 127

static int8_t grid[MUSIC_CHANNELS][MAX_ROWS];
/* the order the hummed part's notes are won in: the rank of the note that starts on a row, or
   -1. Ranks step through the notes 37 at a time (37 and 64 share no factor), so the first voices
   are spread over the whole song */
#define VOICE_NOTES 64
static int16_t voice_rank[MAX_ROWS];
static int32_t rows;
static int32_t built;

/* a note name such as "f#5" as a MIDI note number, or NOTE_HOLD if it is not one */
static int parse_note(const char *t, int len)
{
    static const int8_t LETTER[7] = { 9, 11, 0, 2, 4, 5, 7 }; /* a b c d e f g */
    int n, i = 1;
    if (len == 1 && t[0] == 'x') return NOTE_SELF;
    if (t[0] < 'a' || t[0] > 'g') return NOTE_HOLD;
    n = LETTER[t[0] - 'a'];
    if (i < len && t[i] == '#') {
        n++;
        i++;
    }
    if (i >= len || t[i] < '0' || t[i] > '8') return NOTE_HOLD;
    return n + 12 * (t[i] - '0' + 1);
}

static void parse_song(void)
{
    int c;
    rows = 0;
    for (c = 0; c < MUSIC_CHANNELS; c++) {
        const char *p = SONG[c];
        int r = 0;
        while (*p) {
            const char *t;
            int len;
            while (*p == ' ' || *p == '|') p++;
            if (!*p) break;
            t = p;
            while (*p && *p != ' ' && *p != '|') p++;
            len = (int)(p - t);
            if (r >= MAX_ROWS) break;
            if (len == 1 && t[0] == '.') grid[c][r] = NOTE_HOLD;
            else if (len == 1 && t[0] == '-') grid[c][r] = NOTE_OFF;
            else grid[c][r] = (int8_t)parse_note(t, len);
            r++;
        }
        if (r > rows) rows = r;
    }
    {
        int r, n = 0;
        for (r = 0; r < MAX_ROWS; r++) {
            int e = grid[C_VOICE][r];
            voice_rank[r] = -1;
            if (r < rows && e != NOTE_HOLD && e != NOTE_OFF) voice_rank[r] = (int16_t)(n++ * 37 % VOICE_NOTES);
        }
    }
}

/* ---------------------------------------------------------------- the instruments */

/* a quarter of a sine, 0..32767 */
static const int16_t QUARTER_SINE[257] = {
    0, 201, 402, 603, 804, 1005, 1206, 1407, 1608, 1809, 2009, 2210, 2410, 2611, 2811, 3012, 3212, 3412, 3612, 3811, 4011,
    4210, 4410, 4609, 4808, 5007, 5205, 5404, 5602, 5800, 5998, 6195, 6393, 6590, 6786, 6983, 7179, 7375, 7571, 7767, 7962,
    8157, 8351, 8545, 8739, 8933, 9126, 9319, 9512, 9704, 9896, 10087, 10278, 10469, 10659, 10849, 11039, 11228, 11417,
    11605, 11793, 11980, 12167, 12353, 12539, 12725, 12910, 13094, 13279, 13462, 13645, 13828, 14010, 14191, 14372, 14553,
    14732, 14912, 15090, 15269, 15446, 15623, 15800, 15976, 16151, 16325, 16499, 16673, 16846, 17018, 17189, 17360, 17530,
    17700, 17869, 18037, 18204, 18371, 18537, 18703, 18868, 19032, 19195, 19357, 19519, 19680, 19841, 20000, 20159, 20317,
    20475, 20631, 20787, 20942, 21096, 21250, 21403, 21554, 21705, 21856, 22005, 22154, 22301, 22448, 22594, 22739, 22884,
    23027, 23170, 23311, 23452, 23592, 23731, 23870, 24007, 24143, 24279, 24413, 24547, 24680, 24811, 24942, 25072, 25201,
    25329, 25456, 25582, 25708, 25832, 25955, 26077, 26198, 26319, 26438, 26556, 26674, 26790, 26905, 27019, 27133, 27245,
    27356, 27466, 27575, 27683, 27790, 27896, 28001, 28105, 28208, 28310, 28411, 28510, 28609, 28706, 28803, 28898, 28992,
    29085, 29177, 29268, 29358, 29447, 29534, 29621, 29706, 29791, 29874, 29956, 30037, 30117, 30195, 30273, 30349, 30424,
    30498, 30571, 30643, 30714, 30783, 30852, 30919, 30985, 31050, 31113, 31176, 31237, 31297, 31356, 31414, 31470, 31526,
    31580, 31633, 31685, 31736, 31785, 31833, 31880, 31926, 31971, 32014, 32057, 32098, 32137, 32176, 32213, 32250, 32285,
    32318, 32351, 32382, 32412, 32441, 32469, 32495, 32521, 32545, 32567, 32589, 32609, 32628, 32646, 32663, 32678, 32692,
    32705, 32717, 32728, 32737, 32745, 32752, 32757, 32761, 32765, 32766, 32767,
};

/* sine of a phase where 65536 is a whole turn, -32767..32767 */
static int32_t isin(uint32_t phase)
{
    uint32_t p = phase & 0xFFFF, q = p & 0x3FFF;
    int32_t i, f, v;
    if (p & 0x4000) q = 0x4000 - q; /* the falling half of a half turn */
    i = (int32_t)(q >> 6);
    f = (int32_t)(q & 63);
    v = i >= 256 ? QUARTER_SINE[256] : QUARTER_SINE[i] + (((QUARTER_SINE[i + 1] - QUARTER_SINE[i]) * f) >> 6);
    return p & 0x8000 ? -v : v;
}

/* 2^(k/12) in 16.16 */
static const int32_t SEMITONE[12] = { 65536, 69433, 73562, 77936, 82570, 87480, 92682, 98193, 104032, 110218, 116772, 123715 };

/* 2^(d/12) in 16.16, for d from -60 to 60 */
static uint32_t pitch_ratio(int d)
{
    int oct = (d + 120) / 12 - 10, semi = (d + 120) % 12;
    uint32_t r = (uint32_t)SEMITONE[semi];
    return oct >= 0 ? r << oct : r >> -oct;
}

/* a note's frequency in 16.16 Hz (A4, note 69, is 440 Hz) */
static uint32_t note_hz(int note) { return (uint32_t)(((uint64_t)440 * pitch_ratio(note - 69))); }

typedef struct {
    int8_t *data;
    int32_t len, loop_start, loop_len; /* loop_len 0: played once */
    int32_t note; /* the note the samples are at */
} instrument;

static instrument inst[INSTRUMENTS];

/* one partial: a frequency ratio (16.16) to the base, a loudness (0..256) and how quickly it
   fades (the time in ms to fall to about a third) */
typedef struct {
    int32_t ratio, amp, tau_ms;
} partial;

#define MAX_PARTIALS 8

/* the per-sample fade for a time constant, as a 0.32 fraction: 1 - 1/t + 1/(2 t^2) */
static uint32_t decay_factor(int32_t tau_ms)
{
    uint64_t t = (uint64_t)tau_ms * MUSIC_RATE / 1000;
    if (t < 2) t = 2;
    return (uint32_t)(0xFFFFFFFFu - (((uint64_t)1 << 32) / t) + (((uint64_t)1 << 31) / (t * t)));
}

/*
 * Adds up decaying sine partials. With out == 0 it only returns the loudest point, so the
 * second pass can scale the instrument to fill the 8 bits.
 */
static int32_t synth(int8_t *out, int32_t len, int32_t base_note, const partial *pp, int np, int32_t attack,
                     int32_t noise_amp, int32_t noise_len, int32_t peak, int32_t loop_from)
{
    uint32_t phase[MAX_PARTIALS], step[MAX_PARTIALS], decay[MAX_PARTIALS], env[MAX_PARTIALS];
    uint32_t hz = note_hz(base_note), rnd = 0x2545F491u;
    int32_t i, k, most = 1, smooth = 0;
    for (k = 0; k < np; k++) {
        phase[k] = 0;
        step[k] = (uint32_t)(((uint64_t)hz * (uint32_t)pp[k].ratio / MUSIC_RATE) >> 0);
        decay[k] = pp[k].tau_ms > 0 ? decay_factor(pp[k].tau_ms) : 0xFFFFFFFFu;
        env[k] = (uint32_t)pp[k].amp << 22; /* amp 256 -> 2^30 */
    }
    for (i = 0; i < len; i++) {
        int64_t v = 0;
        int32_t s;
        for (k = 0; k < np; k++) {
            v += (int64_t)isin(phase[k] >> 16) * (int32_t)(env[k] >> 14); /* 2^15 * 2^16 */
            phase[k] += step[k];
            /* a sustained instrument stops fading where its loop begins */
            if (loop_from <= 0 || i < loop_from) env[k] = (uint32_t)(((uint64_t)env[k] * decay[k]) >> 32);
        }
        s = (int32_t)(v >> 16); /* about +-32767 per full partial */
        if (i < noise_len) {
            /* a breath or a knock at the start, smoothed a little */
            rnd ^= rnd << 13;
            rnd ^= rnd >> 17;
            rnd ^= rnd << 5;
            smooth += (((int32_t)(rnd & 0xFFFF) - 32768) - smooth) / 3;
            s += smooth * noise_amp / 256 * (noise_len - i) / noise_len;
        }
        if (i < attack) s = s * i / attack;
        if (!out) {
            if (s > most) most = s;
            if (-s > most) most = -s;
        } else {
            int32_t o = s * 112 / peak;
            out[i] = (int8_t)(o > 127 ? 127 : o < -127 ? -127 : o);
        }
    }
    return most;
}

static int8_t tine[14000], tine_low[17000], bell[24000], whistle[4600], cowbell[5600], fiddle[5200], lur[5200], hum[5200];
/* the Christmas night's (music_set_jul): the music box as a celesta, and sleigh bells for the cowbell */
static int8_t celesta[12000], sleigh[6000];

/* the length of a loop from `from` on, near `at_least`, that ends where a period of `note` does */
static int32_t loop_length(int32_t note, int32_t from, int32_t at_least, int32_t room)
{
    uint32_t step = (uint32_t)((uint64_t)note_hz(note) * 65536 / MUSIC_RATE), err_best = 0xFFFFFFFFu; /* 0.32 turns per sample */
    int32_t i, best = 0;
    for (i = at_least; i <= room - from; i++) {
        uint32_t frac = step * (uint32_t)i, err = frac < 0x80000000u ? frac : 0u - frac;
        if (err < err_best) {
            err_best = err;
            best = i;
        }
    }
    return best;
}

static void make(int id, int8_t *buf, int32_t len, int32_t note, const partial *pp, int np, int32_t attack,
                 int32_t noise_amp, int32_t noise_len, int32_t loop_from)
{
    int32_t peak = synth(0, len, note, pp, np, attack, noise_amp, noise_len, 1, loop_from);
    synth(buf, len, note, pp, np, attack, noise_amp, noise_len, peak, loop_from);
    inst[id].data = buf;
    inst[id].len = len;
    inst[id].note = note;
    inst[id].loop_start = 0;
    inst[id].loop_len = 0;
}

#define R(x) ((int32_t)((x) * 65536.0 + 0.5)) /* folded by the compiler: no floats at run time */

static void build_instruments(void)
{
    /* a music box tine: the tone, a quick metallic ping a little above the fifth octave */
    static const partial P_TINE[] = { { R(1.0), 256, 700 }, { R(2.0), 40, 250 }, { R(5.4), 90, 60 } };
    /* the bell: hum, strike note, minor third, fifth, octave and some inharmonic shimmer */
    static const partial P_BELL[] = { { R(0.5), 90, 1600 }, { R(1.0), 256, 1100 }, { R(1.19), 120, 800 }, { R(1.5), 70, 600 },
                                    { R(2.0), 110, 500 }, { R(2.74), 60, 250 }, { R(4.07), 40, 120 } };
    /* a wooden whistle: almost a pure tone */
    static const partial P_WHISTLE[] = { { R(1.0), 256, 0 }, { R(2.0), 18, 0 }, { R(3.0), 8, 0 } };
    /* a cowbell: a clonk of close, out of tune partials */
    static const partial P_COW[] = { { R(1.0), 256, 220 }, { R(1.47), 190, 170 }, { R(2.09), 110, 110 }, { R(2.56), 80, 70 } };
    /* a fiddle: a bowed string, all the harmonics falling off as 1/n, rough at the start */
    static const partial P_FIDDLE[] = { { R(1.0), 256, 0 }, { R(2.0), 128, 0 }, { R(3.0), 85, 0 }, { R(4.0), 64, 0 },
                                        { R(5.0), 51, 0 }, { R(6.0), 43, 0 }, { R(7.0), 37, 0 }, { R(8.0), 32, 0 } };
    int32_t loop_from = 600, best;

    make(I_TINE, tine, sizeof tine, 81, P_TINE, 3, 12, 0, 0, 0);
    make(I_TINE_LOW, tine_low, sizeof tine_low, 57, P_TINE, 3, 20, 0, 0, 0);
    make(I_BELL, bell, sizeof bell, 84, P_BELL, 7, 10, 30, 40, 0);
    make(I_COWBELL, cowbell, sizeof cowbell, 72, P_COW, 4, 8, 80, 60, 0);

    /* the whistle and the fiddle hold their notes: loop a stretch that ends where a period does */
    best = loop_length(89, loop_from, 1500, (int32_t)sizeof whistle);
    make(I_WHISTLE, whistle, loop_from + best, 89, P_WHISTLE, 3, 260, 50, 500, loop_from);
    inst[I_WHISTLE].loop_start = loop_from;
    inst[I_WHISTLE].loop_len = best;
    best = loop_length(62, loop_from, 2000, (int32_t)sizeof fiddle);
    make(I_FIDDLE, fiddle, loop_from + best, 62, P_FIDDLE, 8, 440, 70, 300, loop_from);
    inst[I_FIDDLE].loop_start = loop_from;
    inst[I_FIDDLE].loop_len = best;
    /* the birch-bark horn: a rough, hollow horn, strong low harmonics and a breath at the start */
    {
        static const partial P_LUR[] = { { R(1.0), 256, 0 }, { R(2.0), 200, 0 }, { R(3.0), 150, 0 }, { R(4.0), 80, 0 },
                                         { R(5.0), 50, 0 }, { R(6.0), 24, 0 } };
        /* a hummed voice: soft, a little of the octave and the twelfth */
        static const partial P_HUM[] = { { R(1.0), 256, 0 }, { R(2.0), 50, 0 }, { R(3.0), 20, 0 } };
        best = loop_length(57, loop_from, 2000, (int32_t)sizeof lur);
        make(I_LUR, lur, loop_from + best, 57, P_LUR, 6, 500, 90, 500, loop_from);
        inst[I_LUR].loop_start = loop_from;
        inst[I_LUR].loop_len = best;
        best = loop_length(66, loop_from, 2000, (int32_t)sizeof hum);
        make(I_VOICE, hum, loop_from + best, 66, P_HUM, 3, 590, 0, 0, loop_from);
        inst[I_VOICE].loop_start = loop_from;
        inst[I_VOICE].loop_len = best;
    }
    /* the Christmas night: a celesta, round and clear with a soft high shimmer, and sleigh bells,
       a bunch of small high bells shaken twice (the second shake added in a little later) */
    {
        static const partial P_CELESTA[] = { { R(1.0), 256, 900 }, { R(2.0), 50, 400 }, { R(4.0), 70, 160 }, { R(6.27), 30, 60 } };
        static const partial P_SLEIGH[] = { { R(1.0), 200, 90 }, { R(1.34), 180, 80 }, { R(1.71), 150, 70 }, { R(2.23), 140, 60 },
                                            { R(2.9), 90, 50 }, { R(3.6), 60, 40 } };
        int32_t i, shake = 1300;
        make(I_CELESTA, celesta, sizeof celesta, 81, P_CELESTA, 4, 10, 20, 30, 0);
        make(I_SLEIGH, sleigh, sizeof sleigh, 91, P_SLEIGH, 6, 6, 160, 500, 0);
        for (i = (int32_t)sizeof sleigh - 1; i >= shake; i--) {
            int32_t v = sleigh[i] + sleigh[i - shake] * 5 / 8;
            sleigh[i] = (int8_t)(v > 127 ? 127 : v < -127 ? -127 : v);
        }
    }
}

/* ---------------------------------------------------------------- playing */

#define RELEASE 160 /* samples a stopped note takes to fall silent */
#define FADE_EVERY 48 /* samples per step of a channel fading in or out */
/* now and then (MUSIC_SOMETIMES): how long the music plays on in a level, in game steps */
#define MUSIC_KEEP_START TICKS(15000) /* as a level starts (most levels take 30-60 s) */
#define MUSIC_KEEP_NEW TICKS(20000) /* after a new instrument has come in */
#define NUDGE_EVERY 16
#define NUDGE_ABOVE 300 /* samples off before the clock is pulled */
#define JUMP_ABOVE 1500 /* samples off before it jumps */

static int32_t row_start(int32_t r) { return (int32_t)((int64_t)r * MUSIC_STEPS_PER_ROW * MUSIC_RATE / STEPS_PER_SECOND); }

int32_t music_length(void) { return row_start(rows); }

/* the instrument a channel plays: on the Christmas night the music box is a celesta and the
   cowbell is sleigh bells (the same notes and rows, so everything keeps time as before) */
static int channel_instrument(const music_t *m, int c)
{
    int id = CHANNEL_INSTRUMENT[c];
    if (m->jul && id == I_TINE) return I_CELESTA;
    if (m->jul && id == I_COWBELL) return I_SLEIGH;
    return id;
}

static void start_note(music_t *m, int c, int note)
{
    int id = channel_instrument(m, c);
    const instrument *in = &inst[id];
    music_voice *v = &m->voice[c];
    v->sample = id;
    v->phase = 0;
    v->step = note == NOTE_SELF ? 65536u : pitch_ratio(note - in->note);
    v->release = -1;
}

/* The song's row r, or in Maran's dream the rows from the back: the music box's tune backwards */
static int cell(const music_t *m, int c, int32_t r)
{
    int32_t at = m->reverse ? rows - 1 - r : r;
    /* a note of the hummed part not yet won is a rest */
    if (c == C_VOICE && voice_rank[at] >= m->voices) return NOTE_OFF;
    return grid[c][at];
}

static void play_row(music_t *m, int32_t r)
{
    int c;
    for (c = 0; c < MUSIC_CHANNELS; c++) {
        int e = cell(m, c, r);
        if (e == NOTE_OFF) {
            if (m->voice[c].sample >= 0 && m->voice[c].release < 0) m->voice[c].release = 0;
        } else if (e != NOTE_HOLD) {
            start_note(m, c, e);
        }
    }
}

/* wraps a voice's position into its loop, or ends it; 0 when it has ended */
static int settle(music_voice *v)
{
    const instrument *in;
    uint32_t end;
    if (v->sample < 0) return 0;
    in = &inst[v->sample];
    end = (uint32_t)in->len << 16;
    if (v->phase >= end) {
        if (!in->loop_len) {
            v->sample = -1;
            return 0;
        }
        v->phase = (uint32_t)in->loop_start * 65536u +
                   (v->phase - (uint32_t)in->loop_start * 65536u) % ((uint32_t)in->loop_len * 65536u);
    }
    if (v->release >= RELEASE) {
        v->sample = -1;
        return 0;
    }
    return 1;
}

void music_init(music_t *m)
{
    int c;
    if (!built) {
        parse_song();
        build_instruments();
        built = 1;
    }
    {
        int32_t mode = m->mode, jul = m->jul;
        memset(m, 0, sizeof *m);
        m->mode = mode >= MUSIC_ALWAYS && mode <= MUSIC_OFF ? mode : MUSIC_SOMETIMES;
        m->jul = jul == 1;
    }
    for (c = 0; c < MUSIC_CHANNELS; c++) {
        m->voice[c].sample = -1;
        m->gain[c] = m->target[c] = CHANNEL_NEEDS[c] == 0 ? 256 : 0;
    }
    m->presence = m->presence_target = m->mode == MUSIC_OFF ? 0 : 256;
    m->last_level = -1;
    m->amb_rng = 0x2545F491u;
}

void music_set_jul(music_t *m, int on) { m->jul = on != 0; }

void music_set_mode(music_t *m, int mode)
{
    m->mode = mode >= MUSIC_ALWAYS && mode <= MUSIC_OFF ? mode : MUSIC_SOMETIMES;
}

/* ---------------------------------------------------------------- the region's own sounds */

#define PRESENCE_EVERY (MUSIC_RATE * 4 / 256) /* samples per step of the music fading: 4 s in all */
#define AMB_EVERY (MUSIC_RATE * 3 / 256)
#define HZ(f) ((uint32_t)(f) * 386001u) /* a phase step of f Hz at MUSIC_RATE (2^32 / 11127) */

static uint32_t amb_rand(music_t *m)
{
    uint32_t x = m->amb_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return m->amb_rng = x;
}
static int32_t amb_between(music_t *m, int32_t lo, int32_t hi) { return lo + (int32_t)(amb_rand(m) % (uint32_t)(hi - lo + 1)); }
/* a soft triangle wave, -1024..1023 */
static int32_t tri(uint32_t phase)
{
    int32_t x = (int32_t)(phase >> 20);
    return x < 2048 ? x - 1024 : 3071 - x;
}
/* a slow swell 0..256 over the lfo's round */
static int32_t swell(uint32_t phase) { return (tri(phase) + 1024) >> 3; }

/* One sample of region r's sounds, about -1500..1500 in the music's own sum. */
static int32_t ambience(music_t *m)
{
    int32_t noise = (int32_t)(amb_rand(m) >> 21) - 1024, s = 0, env, k;
    const int32_t sec = MUSIC_RATE;
    switch (m->amb_region) {
    case 1: /* Trädgården: crickets, three chirps at a time, now near, now far */
    case 6: /* Kullen: birds, a few rising whistles */
        if (--m->amb_wait <= 0) {
            m->amb_wait = m->amb_region == 1 ? amb_between(m, sec * 2 / 5, sec * 6 / 5) : amb_between(m, sec, sec * 4);
            m->amb_t = 0;
            m->amb_parts = m->amb_region == 1 ? 3 : amb_between(m, 2, 5);
            m->amb_freq = m->amb_region == 1 ? amb_between(m, 3500, 4100) : amb_between(m, 1800, 2400);
            m->amb_len = m->amb_region == 1 ? sec / 40 : sec / 16; /* a chirp; as long again silent */
        }
        if (m->amb_t < m->amb_parts * 2 * m->amb_len) {
            k = m->amb_t % (2 * m->amb_len);
            if (k < m->amb_len) {
                env = k < m->amb_len / 4 ? k * 4 * 256 / m->amb_len : (m->amb_len - k) * 256 * 4 / (3 * m->amb_len);
                /* the birds glide up through a chirp */
                m->amb_phase += HZ(m->amb_freq + (m->amb_region == 6 ? k * 900 / m->amb_len : 0));
                s = tri(m->amb_phase) * env >> 8;
                s = s * (m->amb_region == 1 ? 3 : 5) / 4;
            }
            m->amb_t++;
        }
        break;
    case 2: /* Skogen: wind in the trees, swelling slowly */
        m->amb_lfo += HZ(1) / 7;
        m->amb_lp += (noise - m->amb_lp) >> 5;
        m->amb_lp2 += (m->amb_lp - m->amb_lp2) >> 3;
        s = m->amb_lp2 * (64 + swell(m->amb_lfo)) >> 6;
        break;
    case 3: /* Tjärnen: water lapping on the stones, and now and then a plop */
        m->amb_lfo += HZ(1) * 2 / 3;
        m->amb_lp += (noise - m->amb_lp) >> 4;
        s = m->amb_lp * (32 + swell(m->amb_lfo)) >> 6;
        if (--m->amb_wait <= 0) {
            m->amb_wait = amb_between(m, sec * 2, sec * 6);
            m->amb_t = 0;
            m->amb_len = sec / 12;
        }
        if (m->amb_t < m->amb_len) {
            m->amb_phase += HZ(700 - 500 * m->amb_t / m->amb_len);
            s += tri(m->amb_phase) * (m->amb_len - m->amb_t) / m->amb_len;
            m->amb_t++;
        }
        break;
    case 4: /* Myren: frogs croaking in the bog, over a faint wind */
        m->amb_lp += (noise - m->amb_lp) >> 6;
        s = m->amb_lp / 2;
        if (--m->amb_wait <= 0) {
            m->amb_wait = amb_between(m, sec, sec * 3);
            m->amb_t = 0;
            m->amb_parts = amb_between(m, 2, 4);
            m->amb_freq = amb_between(m, 110, 160);
            m->amb_len = sec / 12;
        }
        if (m->amb_t < m->amb_parts * 2 * m->amb_len) {
            k = m->amb_t % (2 * m->amb_len);
            if (k < m->amb_len) {
                uint32_t saw;
                env = k < m->amb_len / 5 ? k * 5 * 256 / m->amb_len : (m->amb_len - k) * 256 * 5 / (4 * m->amb_len);
                m->amb_phase += HZ(m->amb_freq);
                saw = m->amb_phase >> 21; /* 0..2047: a buzzing saw, softened */
                m->amb_lp2 += (((int32_t)saw - 1024) - m->amb_lp2) >> 2;
                s += m->amb_lp2 * env >> 8;
            }
            m->amb_t++;
        }
        break;
    case 5: /* Berget: drops falling in the mine, and a low rumble far inside */
        m->amb_lp += (noise - m->amb_lp) >> 7;
        s = m->amb_lp;
        if (--m->amb_wait <= 0) {
            m->amb_wait = amb_between(m, sec * 7 / 10, sec * 5 / 2);
            m->amb_t = 0;
            m->amb_freq = amb_between(m, 1200, 2000);
            m->amb_len = sec / 9;
        }
        if (m->amb_t < m->amb_len) {
            m->amb_phase += HZ(m->amb_freq + 600 * m->amb_t / m->amb_len);
            env = (m->amb_len - m->amb_t) * 256 / m->amb_len;
            s += tri(m->amb_phase) * env * env >> 16;
            m->amb_t++;
        }
        break;
    default:
        break;
    }
    return s * 4;
}

void music_set_found(music_t *m, int32_t instruments, int now)
{
    int c;
    for (c = 0; c < MUSIC_CHANNELS; c++) {
        if (CHANNEL_NEEDS[c] == NEEDS_FIDDLE || CHANNEL_NEEDS[c] == NEEDS_VOICES) continue;
        m->target[c] = (instruments & CHANNEL_NEEDS[c]) == CHANNEL_NEEDS[c] ? 256 : 0;
        if (now) m->gain[c] = m->target[c];
    }
}

void music_set_voices(music_t *m, int32_t voices, int now)
{
    m->voices = voices;
    m->target[C_VOICE] = voices > 0 ? 256 : 0;
    if (now) m->gain[C_VOICE] = m->target[C_VOICE];
}

void music_set_fiddle(music_t *m, int on, int now)
{
    int c;
    for (c = 0; c < MUSIC_CHANNELS; c++)
        if (CHANNEL_NEEDS[c] == NEEDS_FIDDLE) {
            m->target[c] = on ? 256 : 0;
            if (now) m->gain[c] = m->target[c];
        }
}

void music_render(music_t *m, uint8_t *out, int32_t n)
{
    int32_t i, len = music_length();
    if (m->paused) {
        memset(out, 128, (size_t)n);
        return;
    }
    for (i = 0; i < n; i++) {
        int32_t sum = 0, o;
        int c;
        if (m->pos >= len) {
            m->pos -= len;
            m->row = 0;
            m->row_pos = 0;
        }
        while (m->pos >= m->row_pos && m->row < rows) {
            play_row(m, m->row);
            m->row++;
            m->row_pos = m->row < rows ? row_start(m->row) : 0x7FFFFFFF;
        }
        for (c = 0; c < MUSIC_CHANNELS; c++) {
            music_voice *v = &m->voice[c];
            if (settle(v) && m->gain[c]) {
                const instrument *in = &inst[v->sample];
                int32_t k = (int32_t)(v->phase >> 16), f = (int32_t)(v->phase & 0xFFFF), a = in->data[k], b;
                if (k + 1 < in->len) b = in->data[k + 1];
                else b = in->loop_len ? in->data[in->loop_start] : 0;
                a += ((b - a) * f) >> 16;
                a = a * CHANNEL_VOLUME[c] * m->gain[c] >> 8; /* +-8128 at most */
                if (v->release >= 0) a = a * (RELEASE - v->release) / RELEASE;
                sum += a;
            }
            if (v->sample >= 0) {
                v->phase += v->step;
                if (v->release >= 0) v->release++;
            }
        }
        sum = sum * m->presence >> 8;
        if (m->amb_region && (m->amb_gain || m->amb_target)) sum += ambience(m) * m->amb_gain >> 8;
        o = (sum * 5) >> 9;
        out[i] = (uint8_t)(128 + (o > 127 ? 127 : o < -127 ? -127 : o));

        m->count++;
        if (m->count % PRESENCE_EVERY == 0 && m->presence != m->presence_target) m->presence += m->presence < m->presence_target ? 1 : -1;
        if (m->count % AMB_EVERY == 0 && m->amb_gain != m->amb_target) m->amb_gain += m->amb_gain < m->amb_target ? 1 : -1;
        if (m->count % FADE_EVERY == 0)
            for (c = 0; c < MUSIC_CHANNELS; c++)
                if (m->gain[c] != m->target[c]) m->gain[c] += m->gain[c] < m->target[c] ? 1 : -1;
        m->pos++;
        /* pulled towards the core's clock: a row comes a sample sooner or later; the notes
           themselves are untouched, so nothing is heard */
        if (m->nudge && m->count % NUDGE_EVERY == 0 && m->pos > 1 && m->pos < len - 1) m->pos += m->nudge;
    }
}

void music_seek(music_t *m, int32_t pos)
{
    int32_t len = music_length(), c;
    pos %= len;
    if (pos < 0) pos += len;
    m->pos = pos;
    /* the next row to start: the first that starts at or after pos */
    m->row = (int32_t)((int64_t)pos * STEPS_PER_SECOND / ((int64_t)MUSIC_STEPS_PER_ROW * MUSIC_RATE));
    while (m->row < rows && row_start(m->row) < pos) m->row++;
    while (m->row > 0 && row_start(m->row - 1) >= pos) m->row--;
    m->row_pos = m->row < rows ? row_start(m->row) : 0x7FFFFFFF;
    m->nudge = 0;
    for (c = 0; c < MUSIC_CHANNELS; c++) {
        music_voice *v = &m->voice[c];
        int32_t k, off = 0, back;
        int stopped = 0;
        m->gain[c] = m->target[c];
        v->sample = -1;
        /* the latest note or stop before pos, looking back up to a whole round */
        for (k = 1; k <= rows; k++) {
            int32_t r = m->row - k, at;
            int e;
            if (r < 0) r += rows;
            e = cell(m, (int)c, r);
            if (e == NOTE_HOLD) continue;
            at = row_start(r) - (m->row - k < 0 ? len : 0);
            if (e == NOTE_OFF) {
                if (!stopped) off = at; /* the latest stop: before a wrap it is below 0 */
                stopped = 1;
                continue;
            }
            /* a note: it has sounded since `at`, and was stopped at `off` if that came after */
            start_note(m, (int)c, e);
            back = pos - at;
            {
                const instrument *in = &inst[v->sample];
                uint64_t ph = (uint64_t)back * v->step, end = (uint64_t)in->len << 16;
                if (ph >= end) {
                    if (in->loop_len)
                        ph = ((uint64_t)in->loop_start << 16) +
                             (ph - ((uint64_t)in->loop_start << 16)) % ((uint64_t)in->loop_len << 16);
                    else
                        v->sample = -1; /* it has rung out */
                }
                v->phase = (uint32_t)ph;
            }
            if (stopped && v->sample >= 0) v->release = pos - off;
            settle(v);
            break;
        }
    }
}

void music_follow(music_t *m, int32_t step, int32_t ahead)
{
    int32_t len = music_length(), want, diff;
    want = (int32_t)(((int64_t)step * MUSIC_RATE / STEPS_PER_SECOND + ahead) % len);
    diff = want - m->pos;
    if (diff > len / 2) diff -= len;
    if (diff < -len / 2) diff += len;
    if (diff > JUMP_ABOVE || diff < -JUMP_ABOVE) music_seek(m, want);
    else m->nudge = diff > NUDGE_ABOVE ? 1 : diff < -NUDGE_ABOVE ? -1 : 0;
}

void music_track(music_t *m, const campaign_t *c, int running, int32_t ahead)
{
    int level = c->mode == CAMP_PLAY || c->mode == CAMP_DAWN || c->mode == CAMP_LOST || c->mode == CAMP_BONUS;
    int32_t gives = campaign_instruments(c->progress.level);
    int dream = level && c->dreaming;
    if (dream != m->reverse) { /* into the dream or out of it: the tune turns, from where it is */
        m->reverse = dream;
        music_seek(m, m->pos);
    }
    /* on Mosslurven's hill everything is still, but for his music box: each sound place played
       brings its instrument back */
    if (level && c->level_loaded >= 0 && LEVELS[c->level_loaded].region == 6 && c->game.plate_count)
        gives = (gives & ~(GIVES_BELL | GIVES_WHISTLE | GIVES_COWBELL | GIVES_FIDDLE | GIVES_LUR)) | c->game.chimes;
    /* on the top, as he sits down tired and the sun comes up, only his music box plays */
    if (level && c->game.kulle.on && c->game.kulle.phase >= KULLE_SIT) gives = 0;
    /* the finale: the music box's tune on every sound found */
    if (level && c->game.kulle.on && c->game.kulle.phase >= KULLE_MELODY)
        gives = GIVES_BELL | GIVES_WHISTLE | GIVES_COWBELL | GIVES_CHURCHBELL | GIVES_LUR | GIVES_FIDDLE;
    if (dream) gives = 0; /* in Maran's dream only the music box, backwards */
    music_set_found(m, gives, 0);
    /* the voices won hum along, but not in the dream or while only his music box plays on the top */
    music_set_voices(m, dream || (level && c->game.kulle.on && c->game.kulle.phase >= KULLE_SIT && c->game.kulle.phase < KULLE_MELODY)
                            ? 0 : c->progress.voices, 0);
    /* Näcken plays along by the water in the tarn's levels; once he is met, the fiddle stays */
    music_set_fiddle(m, (gives & GIVES_FIDDLE) ||
                            (level && !dream && c->level_loaded >= 0 && LEVELS[c->level_loaded].region == 3 &&
                             (!c->game.encounter || nack_playing(&c->game))), 0);
    if (running && level) music_follow(m, c->game.tick, ahead);
    else m->nudge = 0;

    /* how often it plays: always, never, or now and then with the region's own sounds between */
    {
        const game_state *g = &c->game;
        int region = level && c->level_loaded >= 0 && c->level_loaded < LEVEL_COUNT ? LEVELS[c->level_loaded].region : 0;
        int wanted = 1;
        if (level && c->level_loaded != m->last_level) { /* a new level: the music opens it */
            m->last_level = c->level_loaded;
            m->keep_until = g->tick + MUSIC_KEEP_START;
            m->last_gives = gives;
        }
        if (!level) m->last_level = -1;
        if (level && (gives & ~m->last_gives)) m->keep_until = g->tick + MUSIC_KEEP_NEW; /* a new instrument: heard */
        if (level) m->last_gives = gives;
        /* (Mosslurven close by no longer keeps it: he teases near them most of every level, so it
           never fell silent; the chase, the meetings and the catch at the end still play) */
        if (m->mode == MUSIC_OFF) wanted = 0;
        else if (m->mode == MUSIC_SOMETIMES && level)
            wanted = dream || c->mode == CAMP_BONUS || (region == 3 && !g->ride) /* the tarn: the lily pads go under on the beats (not on its rides) */
                     || g->encounter || g->chase.on || g->troll.on || g->kulle.on || g->moss.ending > 0 /* the catch at the end */
                     || g->tick < m->keep_until;
        m->presence_target = wanted ? 256 : 0;
        if (region != m->amb_region && m->amb_gain == 0) m->amb_region = region;
        m->amb_target = level && region == m->amb_region && !dream && m->mode != MUSIC_ALWAYS ? 256 - m->presence : 0;
    }
}

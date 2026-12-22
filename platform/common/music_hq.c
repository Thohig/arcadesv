/* The web's music: see music_hq.h and docs/MUSIK.md. */
#include <math.h>
#include <string.h>
#include "music_hq.h"
#include "tuning.h"
#include "visa.h"

#define TAU 6.28318530718f

/* ---------------------------------------------------------------- the tunes */

/*
 * The same format as music.c, one token per row (an eighth; a bar of 3/4 is six rows), with a
 * little more:
 *   d5,e5   two sixteenths in the row          ^d5  a quick grace note from above first
 *   bb4     flats as well as sharps            c+5  a quarter tone up: the neutral third
 *   .       the note goes on                   -    the note stops
 * Parts left out are made from the chords, one a bar: the low accompaniment, the bell, the
 * whistle, the cowbell, Näcken's fiddle, the horn, the hummed voices, the second voice under
 * the tune, the stamping and the danger drone.
 */
typedef struct {
    const char *mel, *acc, *bell, *whistle, *cow, *fiddle, *lur, *voice;
    const char *chords; /* one a bar: D, Dm, Dn (a neutral third), G7 is not needed */
    const char *scale; /* the mode's tones, for the second voice: "d e f g a b c" */
    const char *drone; /* the drone's note ("d3"), or 0 for none */
    const char *res; /* the resonance strings' notes */
    const char *stamp; /* the stamping's pattern in a bar ("x . . . x ."), or 0: the polska's */
    int8_t mel_inst, acc_inst, drone_inst, fiddle_inst;
    int8_t acc_style; /* ACC_*: how the low part is made from the chords */
    int8_t swing; /* the polska's lilt: the second beat late, the third a little early */
    int8_t stamp_on; /* the stamping plays all the time (the march), not only in a chase */
    int8_t mung_root; /* the jaw harp's fundamental (a MIDI note) */
    const char *name;
} song_def;

enum { ACC_POLSKA = 0, ACC_MARCH, ACC_LONG };

/* the instruments */
enum {
    HQI_TINE = 0, HQI_TINE_LOW, HQI_CELESTA, HQI_BELL, HQI_COWBELL, HQI_SLEIGH, HQI_WHISTLE, HQI_SPILA, HQI_FIDDLE,
    HQI_NYCKEL, HQI_NYCKEL_LOW, HQI_HARDING, HQI_SACK, HQI_MUNG, HQI_LUR, HQI_HUM, HQI_STAMP, HQI_DRONE_NYCKEL,
    HQI_DRONE_SACK, HQI_DRONE_HARD, HQI_DANGER, HQI_PULSE, HQI_COUNT
};

/* the channels, as music.c's first eight and then the layers */
enum {
    C_MEL = 0, C_ACC, C_BELL, C_WHISTLE, C_COW, C_FIDDLE, C_LUR, C_VOICE,
    C_DRONE, C_MEL2, C_STAMP, C_DANGER, C_PULSE, C_REWARD, C_GLITTER
};

/* Trädgården, the story book, the title and the end: the family's tune on the music box */
static const char VISA_CHORDS[] = "D D D A G D A A | D D D A G D A D | G D A D G D A D | D D D A G D A D";

/* Kullen: Mosslurven's own polska, D dorian, on the nyckelharpa. In the finale it turns into
   the family's tune. */
#define K_A "d5 e5,f5 g5 f5,e5 d5 a4 | c5,d5 e5,c5 a4 g4 a4 . | f5 g5,a5 b5 a5,g5 f5 d5 | e5,f5 g5,e5 c5 a4 e5 . | " \
            "d5 e5,f5 g5 a5 b5,a5 g5,f5 | e5 c5,e5 g5 f5,e5 f5 d5 | a5 g5,f5 e5 d5,c5 d5,e5 f5,e5 | d5 . a4,c5 d5 . . | "
#define K_B "a5 . b5,c6 d6 c6,b5 a5 | g5 a5,g5 f5 e5 d5 . | f5 g5,a5 b5 . a5,g5 f5 | e5 f5,e5 c5 e5 a4 . | " \
            "a5 . b5,c6 d6 e6,d6 c6 | b5 c6,b5 a5 g5 f5 e5 | f5 a5,g5 f5,e5 d5,c5 e5 c5 | d5 . . a4 d5 - | "
#define K_CH "Dm Am G Am Dm C Am Dm | "
#define K_CHB "G Dm G Am G C C Dm | "

/* Tjärnen: Näcken's polska, D dorian and darker, on his hardingfele */
#define T_A "d4 f4,a4 d5 . c5,b4 a4 | b4 a4,g4 f4 e4 d4 . | a4 d5,e5 f5 e5,d5 c5 a4 | b4 . a4,g4 a4 . - | " \
            "d5 e5,f5 g5 . f5,e5 d5 | c5 d5,c5 a4 f4 g4 a4 | b4 a4,b4 c5 a4 g4,f4 e4 | d4 . . a3 d4 - | "
#define T_B "a4 . c5,d5 e5 f5,e5 d5 | c5 . b4,a4 b4 c5 a4 | d5 . f5,g5 a5 g5,f5 e5 | f5 e5,d5 c5 . a4 . | " \
            "a5 g5,f5 e5 f5,e5 d5 c5 | b4 c5,d5 e5 d5 c5,b4 a4 | g4 a4,b4 c5 a4 g4,e4 f4 | d4 . . . . - | "
#define T_CH "Dm G Dm Am Dm F Am Dm | "
#define T_CHB "Am Am Dm F C G Am Dm | "

/* Skogen: Skogsrået's herding tune that turns into a polska, E dorian, on a willow flute */
#define S_A "e5 . . . g5 a5 | b5 . . . . . | d6 . b5 . a5 g5 | a5 . . . . - | " \
            "g5 . a5 . b5 . | e5 . . . d5 . | e5 . f#5 . g5 f#5 | e5 . . . . - | "
#define S_B "e5 f#5,g5 a5 g5,f#5 e5 b4 | d5 e5,d5 b4 a4 b4 . | e5 g5,a5 b5 a5,g5 f#5 d5 | e5 f#5,e5 d5 b4 e5 . | " \
            "b5 c#6,b5 a5 g5,a5 b5 g5 | a5 b5,a5 g5 f#5 d5 . | e5 g5,f#5 e5,d5 b4,d5 e5 d5 | e5 . . b4 e5 - | "
#define S_CH "Em Em G A G Em D Em | "
#define S_CHB "Em D Em Em G D A Em | "

/* Myren: the will-o'-the-wisps' slow ring dance, A mixolydian with a neutral third (c+), on a low
   nyckelharpa over a jaw harp */
#define M_A "a4 . . . c+5 . | e5 . . . d5 c+5 | b4 . . . a4 . | g4 . . . . - | " \
            "a4 . c+5 . e5 . | g5 . . . f#5 e5 | d5 . c+5 . b4 . | a4 . . . . - | "
#define M_B "e5 . . . f#5 . | g5 . f#5 . e5 . | d5 . . . e5 c+5 | a4 . . . . - | " \
            "c+5 . d5 . e5 . | a5 . . . g5 e5 | d5 . c+5 . b4 g4 | a4 . . . . - | "
#define M_CH "An An Em G An G D An | "
#define M_CHB "Em G D An An G Em An | "

/* Berget: a heavy march in 6/8 for the troll and the mine, G mixolydian, on a bagpipe */
#define B_A "g4 . a4 b4 . g4 | d5 . c5 b4 . a4 | g4 . b4 d5 . f5 | e5 . d5 c5 . - | " \
            "b4 . c5 d5 . b4 | c5 . a4 f4 . a4 | g4 . a4 b4 . a4 | g4 . . g4 . - | "
#define B_B "d5 . d5 e5 . f5 | g5 . f5 e5 . d5 | c5 . c5 d5 . e5 | d5 . . b4 . - | " \
            "d5 . e5 f5 . d5 | c5 . b4 a4 . c5 | b4 . g4 a4 . f4 | g4 . . g4 . - | "
#define B_CH "G Dm G C G F G G | "
#define B_CHB "Dm C F G Dm F G G | "

static const song_def SONGS[HQ_SONGS] = {
    { A_START A1_END A_START A2_END B_PART A_START A2_END, LOW_A1 LOW_A2 LOW_B LOW_A2, BELL_A BELL_A BELL_B BELL_A,
      W_A1 W_A2 W_B W_A2, COW_8 COW_8 COW_8 COW_8, FIDDLE_A1 FIDDLE_A2 FIDDLE_B FIDDLE_A2, LUR_A LUR_A LUR_B LUR_A,
      VOICE_A1 VOICE_A2 VOICE_B VOICE_A2, VISA_CHORDS, "d e f# g a b c#", 0, "d4 e4 f#4 g4 a4 b4 c#5 d5 e5 f#5 a5 d6", 0,
      HQI_TINE, HQI_TINE_LOW, -1, HQI_FIDDLE, ACC_POLSKA, 0, 0, 38, "visa" },
    { S_A S_B S_A S_B, 0, 0, 0, 0, 0, 0, 0, S_CH S_CHB S_CH S_CHB, "e f# g a b c# d", "e3",
      "e4 f#4 g4 a4 b4 c#5 d5 e5 f#5 g5 b5 e6", 0, HQI_SPILA, HQI_NYCKEL_LOW, HQI_DRONE_NYCKEL, HQI_FIDDLE, ACC_LONG, 1, 0, 40,
      "skogen" },
    { T_A T_A T_B T_B, 0, 0, 0, 0, 0, 0, 0, T_CH T_CH T_CHB T_CHB, "d e f g a b c", "d3", "d4 e4 f4 g4 a4 b4 c5 d5 e5 f5 a5 d6", 0,
      HQI_HARDING, HQI_NYCKEL_LOW, HQI_DRONE_HARD, HQI_FIDDLE, ACC_POLSKA, 1, 0, 38, "tjarnen" },
    { M_A M_B M_A M_B, 0, 0, 0, 0, 0, 0, 0, M_CH M_CHB M_CH M_CHB, "a b c+ d e f# g", "a2", "a4 b4 c+5 d5 e5 f#5 g5 a5 b5 d6 e6 a6",
      "x . . . . .", HQI_NYCKEL, HQI_MUNG, HQI_DRONE_NYCKEL, HQI_FIDDLE, ACC_POLSKA, 0, 0, 45, "myren" },
    { B_A B_A B_B B_B, 0, 0, 0, 0, 0, 0, 0, B_CH B_CH B_CHB B_CHB, "g a b c d e f", "g3", "g4 a4 b4 c5 d5 e5 f5 g5 a5 b5 d6 g6",
      "x . . x . .", HQI_SACK, HQI_NYCKEL_LOW, HQI_DRONE_SACK, HQI_FIDDLE, ACC_MARCH, 0, 1, 43, "berget" },
    { K_A K_A K_B K_B, 0, 0, 0, 0, 0, 0, 0, K_CH K_CH K_CHB K_CHB, "d e f g a b c", "d3", "d4 e4 f4 g4 a4 b4 c5 d5 e5 f5 a5 d6",
      0, HQI_NYCKEL, HQI_NYCKEL_LOW, HQI_DRONE_NYCKEL, HQI_FIDDLE, ACC_POLSKA, 1, 0, 38, "kullen" },
};

/* which instrument each layer plays, how loud, and where in the stereo picture (-1..1) */
static const float CH_VOLUME[HQ_CHANNELS] = { 0.34f, 0.22f, 0.15f, 0.12f, 0.12f, 0.13f, 0.11f, 0.10f,
                                              0.10f, 0.17f, 0.30f, 0.11f, 0.15f, 0.24f, 0.07f };
static const float CH_PAN[HQ_CHANNELS] = { 0.0f, -0.25f, 0.35f, 0.3f, -0.4f, -0.3f, 0.4f, -0.15f,
                                           0.1f, -0.2f, 0.0f, 0.15f, 0.0f, 0.18f, 0.28f };

#define MAX_ROWS 240
#define MAX_SLOTS (MAX_ROWS * 2)
#define N_HOLD 0
#define N_OFF (-1)

/* the tunes as sixteenths: a note in quarter tones (MIDI * 2), N_HOLD or N_OFF */
static int16_t grid[HQ_SONGS][HQ_CHANNELS][MAX_SLOTS];
static uint8_t grace[HQ_SONGS][MAX_SLOTS]; /* the tune's grace notes */
static uint8_t dur[HQ_SONGS][MAX_SLOTS]; /* the tune's note lengths, in sixteenths (at most 255) */
static int16_t voice_rank[HQ_SONGS][MAX_SLOTS];
static int32_t rows[HQ_SONGS];
static float res_notes[HQ_SONGS][HQ_RES_STRINGS];
static int built;

/* "f#5", "bb4", "c+5" as quarter tones (MIDI * 2), or 0 */
static int parse_note(const char *t, int len)
{
    static const int8_t LETTER[7] = { 9, 11, 0, 2, 4, 5, 7 }; /* a b c d e f g */
    int n, q = 0, i = 1;
    if (len < 2 || t[0] < 'a' || t[0] > 'g') return 0;
    n = LETTER[t[0] - 'a'];
    if (i < len - 1 && t[i] == '#') n++, i++;
    else if (i < len - 1 && t[i] == 'b') n--, i++;
    else if (i < len - 1 && t[i] == '+') q = 1, i++;
    if (i >= len || t[i] < '0' || t[i] > '8') return 0;
    return (n + 12 * (t[i] - '0' + 1)) * 2 + q;
}

/* one row's token into two sixteenths; returns 1 if it held a grace mark */
static int parse_cell(const char *t, int len, int16_t out[2])
{
    int g = 0, k;
    const char *comma = 0;
    for (k = 0; k < len; k++)
        if (t[k] == ',') comma = t + k;
    if (t[0] == '^') g = 1, t++, len--;
    if (comma) {
        int a = (int)(comma - t), b = len - a - 1;
        out[0] = a == 1 && t[0] == '.' ? N_HOLD : a == 1 && t[0] == '-' ? N_OFF : (int16_t)parse_note(t, a);
        out[1] = b == 1 && comma[1] == '.' ? N_HOLD : b == 1 && comma[1] == '-' ? N_OFF : (int16_t)parse_note(comma + 1, b);
    } else {
        out[0] = len == 1 && t[0] == '.' ? N_HOLD : len == 1 && t[0] == '-' ? N_OFF : (int16_t)parse_note(t, len);
        out[1] = N_HOLD;
    }
    return g;
}

/* a part written out: returns its rows */
static int parse_part(const char *p, int16_t *cells, uint8_t *g)
{
    int r = 0;
    while (p && *p) {
        const char *t;
        int len, gr;
        while (*p == ' ' || *p == '|') p++;
        if (!*p) break;
        t = p;
        while (*p && *p != ' ' && *p != '|') p++;
        len = (int)(p - t);
        if (r >= MAX_ROWS) break;
        if (len == 1 && t[0] == 'x') { /* the instrument's own pitch: the cowbell's */
            cells[2 * r] = 72 * 2;
            cells[2 * r + 1] = N_HOLD;
            gr = 0;
        } else {
            gr = parse_cell(t, len, cells + 2 * r);
        }
        if (g && gr) g[2 * r] = 1;
        r++;
    }
    return r;
}

/* the chords, one a bar: their root (MIDI pitch class 0..11) and third in quarter tones */
static int parse_chords(const char *p, int8_t *root, int8_t *third, int most)
{
    static const int8_t LETTER[7] = { 9, 11, 0, 2, 4, 5, 7 };
    int b = 0;
    while (*p && b < most) {
        while (*p == ' ' || *p == '|') p++;
        if (!*p) break;
        root[b] = LETTER[(p[0] | 32) - 'a'];
        p++;
        if (*p == '#') root[b]++, p++;
        else if (*p == 'b') root[b]--, p++;
        third[b] = 8; /* major: four semitones */
        if (*p == 'm') third[b] = 6, p++;
        else if (*p == 'n') third[b] = 7, p++;
        while (*p && *p != ' ' && *p != '|') p++;
        b++;
    }
    return b;
}

/* a note of pitch class `pc` (quarter tones allowed: pc in quarter tones) between lo and hi (MIDI*2) */
static int16_t place(int pcq, int lo)
{
    int n = lo - (lo % 24) + pcq;
    while (n < lo) n += 24;
    return (int16_t)n;
}

/* the mode's tones in quarter tones, from "d e f g a b c" */
static int parse_scale(const char *p, int *out)
{
    int n = 0;
    while (*p && n < 7) {
        char t[4];
        int k = 0, q;
        while (*p == ' ') p++;
        while (*p && *p != ' ' && k < 2) t[k++] = *p++;
        t[k++] = '4';
        q = parse_note(t, k);
        if (q) out[n++] = q % 24;
        while (*p && *p != ' ') p++;
    }
    return n;
}

/* the note a third below `q` in the mode (q in quarter tones) */
static int16_t third_below(int q, const int *scale, int n)
{
    int pc = q % 24, k, best = -1;
    for (k = 0; k < n; k++)
        if (scale[k] == pc) best = k;
    if (best < 0) return (int16_t)(q - 6);
    {
        int t = scale[(best + n - 2) % n], d = pc - t;
        if (d <= 0) d += 24;
        return (int16_t)(q - d);
    }
}

static void build_song(int s)
{
    const song_def *d = &SONGS[s];
    int16_t *G[HQ_CHANNELS];
    int8_t root[64], third[64];
    int c, r, bars, nr, scale[7], ns;
    for (c = 0; c < HQ_CHANNELS; c++) {
        G[c] = grid[s][c];
        for (r = 0; r < MAX_SLOTS; r++) G[c][r] = N_HOLD;
    }
    nr = parse_part(d->mel, G[C_MEL], grace[s]);
    rows[s] = nr;
    bars = parse_chords(d->chords, root, third, 64);
    ns = parse_scale(d->scale, scale);
    if (d->acc) parse_part(d->acc, G[C_ACC], 0);
    if (d->bell) parse_part(d->bell, G[C_BELL], 0);
    if (d->whistle) parse_part(d->whistle, G[C_WHISTLE], 0);
    if (d->cow) parse_part(d->cow, G[C_COW], 0);
    if (d->fiddle) parse_part(d->fiddle, G[C_FIDDLE], 0);
    if (d->lur) parse_part(d->lur, G[C_LUR], 0);
    if (d->voice) parse_part(d->voice, G[C_VOICE], 0);
    for (r = 0; r < bars && r * 6 < nr; r++) {
        int at = r * 12, R = root[r] * 2, T = (root[r] * 2 + third[r]) % 24, F = (root[r] * 2 + 14) % 24, k;
        /* the low part */
        if (!d->acc) {
            if (d->acc_style == ACC_LONG) {
                G[C_ACC][at] = place(R, 45 * 2);
                G[C_ACC][at + 8] = place(F, 50 * 2);
            } else if (d->acc_style == ACC_MARCH) {
                G[C_ACC][at] = place(R, 40 * 2);
                G[C_ACC][at + 4] = N_OFF;
                G[C_ACC][at + 6] = place(F, 45 * 2);
                G[C_ACC][at + 10] = N_OFF;
            } else {
                G[C_ACC][at] = place(R, 40 * 2);
                G[C_ACC][at + 3] = N_OFF;
                G[C_ACC][at + 4] = place(F, 50 * 2);
                G[C_ACC][at + 7] = N_OFF;
                G[C_ACC][at + 8] = place(T, 53 * 2);
                G[C_ACC][at + 11] = N_OFF;
            }
        }
        /* the bell rings the root every other bar */
        if (!d->bell && r % 2 == 0) G[C_BELL][at] = place(R, 79 * 2);
        /* the whistle doubles the tune an octave up in every other phrase of four bars */
        if (!d->whistle) {
            if ((r / 4) % 2 == 1)
                for (k = 0; k < 12; k++) {
                    int e = G[C_MEL][at + k];
                    G[C_WHISTLE][at + k] = (int16_t)(e > 0 ? e + 24 : e);
                }
            else if (r % 4 == 0)
                G[C_WHISTLE][at] = N_OFF;
        }
        /* the cowbell on the first and third beat */
        if (!d->cow) {
            G[C_COW][at] = 72 * 2;
            if (r % 8 != 7) G[C_COW][at + 8] = 72 * 2;
        }
        /* Näcken's fiddle: a stroke on every beat, the root and then two of the chord's tones */
        if (!d->fiddle) {
            G[C_FIDDLE][at] = place(R, 55 * 2);
            G[C_FIDDLE][at + 2] = N_OFF;
            G[C_FIDDLE][at + 4] = place(F, 60 * 2);
            G[C_FIDDLE][at + 6] = N_OFF;
            G[C_FIDDLE][at + 8] = place(T, 58 * 2);
            G[C_FIDDLE][at + 10] = N_OFF;
        }
        /* the horn: a long call at the start of each phrase */
        if (!d->lur) {
            if (r % 4 == 0) {
                G[C_LUR][at] = place(F, 52 * 2);
                G[C_LUR][at + 8] = place(R, 57 * 2);
            } else if (r % 4 == 1) {
                G[C_LUR][at + 10] = N_OFF;
            }
        }
        /* the hummed voices: the chord's fifth and then its third */
        if (!d->voice) {
            G[C_VOICE][at] = place(F, 62 * 2);
            G[C_VOICE][at + 8] = place(T, 58 * 2);
        }
        /* the pulse as the night runs out: the root, low, on every beat */
        for (k = 0; k < 3; k++) {
            G[C_PULSE][at + 4 * k] = place(R, 38 * 2);
            G[C_PULSE][at + 4 * k + 2] = N_OFF;
        }
        /* the stamping */
        {
            const char *p = d->stamp ? d->stamp : "x . . . x .";
            int16_t cells[12];
            int n = parse_part(p, cells, 0), j;
            for (j = 0; j < n && j < 6; j++) G[C_STAMP][at + 2 * j] = cells[2 * j] > 0 ? 36 * 2 : N_HOLD;
        }
    }
    /* the drone and the danger drone are held through the whole tune */
    if (d->drone) {
        int16_t cells[2];
        parse_part(d->drone, cells, 0);
        G[C_DRONE][0] = cells[0];
        G[C_DANGER][0] = cells[0];
    } else {
        G[C_DRONE][0] = N_OFF;
        G[C_DANGER][0] = (int16_t)place(root[0] * 2, 50 * 2);
    }
    /* the second voice, a third under the tune; the reward and the glitter double it */
    for (r = 0; r < nr * 2; r++) {
        int e = G[C_MEL][r];
        G[C_MEL2][r] = (int16_t)(e > 0 ? third_below(e, scale, ns) : e);
        G[C_REWARD][r] = (int16_t)(e > 0 ? (e < 62 * 2 ? e + 24 : e) : e);
        G[C_GLITTER][r] = (int16_t)(e > 0 ? e + 24 : e);
    }
    /* the tune's note lengths, for the ornaments */
    for (r = 0; r < nr * 2; r++) {
        int k = r + 1;
        if (G[C_MEL][r] <= 0) {
            dur[s][r] = 0;
            continue;
        }
        while (k < nr * 2 && G[C_MEL][k] == N_HOLD) k++;
        dur[s][r] = (uint8_t)(k - r > 255 ? 255 : k - r);
    }
    /* the order the hummed part's notes are won in, as in music.c */
    {
        int n = 0;
        for (r = 0; r < MAX_SLOTS; r++) {
            int e = G[C_VOICE][r];
            voice_rank[s][r] = -1;
            if (r < nr * 2 && e > 0) voice_rank[s][r] = (int16_t)(n++ * 37 % 64);
        }
    }
    /* the resonance strings */
    {
        int16_t cells[2 * HQ_RES_STRINGS];
        int n = parse_part(d->res, cells, 0), k;
        for (k = 0; k < HQ_RES_STRINGS; k++) res_notes[s][k] = k < n ? cells[2 * k] * 0.5f : 74.0f;
    }
}

/* ---------------------------------------------------------------- wave tables and filters */

#define TBL 2048
enum { T_SINE = 0, T_SAW, T_ODD, T_VOICE, T_REED, TABLES };
#define TLEVELS 6 /* 2, 4, 8, 16, 32, 64 harmonics */
static float tables[TABLES][TLEVELS][TBL + 1];

static void build_tables(void)
{
    int k, l, n, i;
    for (k = 0; k < TABLES; k++)
        for (l = 0; l < TLEVELS; l++) {
            float *t = tables[k][l], pk = 1e-9f;
            int nh = 2 << l;
            for (i = 0; i <= TBL; i++) t[i] = 0;
            for (n = 1; n <= (k == T_SINE ? 1 : nh); n++) {
                float a = 0;
                if (k == T_SINE || k == T_SAW) a = 1.0f / (float)n;
                else if (k == T_ODD) a = n % 2 ? 1.0f / (float)n : 0.08f / (float)n;
                else if (k == T_VOICE) a = powf((float)n, -1.9f);
                else a = n % 2 ? 1.0f / (float)n : 0.35f / (float)n;
                for (i = 0; i < TBL; i++) t[i] += a * sinf(TAU * (float)n * (float)i / TBL);
            }
            for (i = 0; i < TBL; i++)
                if (fabsf(t[i]) > pk) pk = fabsf(t[i]);
            for (i = 0; i < TBL; i++) t[i] /= pk;
            t[TBL] = t[0];
        }
}

static float look(const float *t, double ph)
{
    float x = (float)(ph * TBL);
    int i = (int)x;
    float f = x - (float)i;
    if (i < 0) i = 0;
    if (i >= TBL) i = TBL - 1;
    return t[i] + (t[i + 1] - t[i]) * f;
}

static const float *table_for(int kind, float f, int32_t rate)
{
    int most = (int)(rate * 0.45f / (f > 1 ? f : 1)), l = 0;
    while (l + 1 < TLEVELS && (2 << (l + 1)) <= most) l++;
    return tables[kind][l];
}

static float sine(double ph) { return look(tables[T_SINE][0], ph - floor(ph)); }

/* RBJ biquads */
enum { BQ_LP = 0, BQ_HP, BQ_PEAK };
static hq_biquad biquad(int type, float f, float q, float db, int32_t rate)
{
    hq_biquad b;
    float w = TAU * (f < rate * 0.45f ? f : rate * 0.45f) / (float)rate, cs = cosf(w), sn = sinf(w), al = sn / (2 * q);
    float A = powf(10.0f, db / 40.0f), b0, b1, b2, a0, a1, a2;
    if (type == BQ_LP) b0 = (1 - cs) / 2, b1 = 1 - cs, b2 = b0, a0 = 1 + al, a1 = -2 * cs, a2 = 1 - al;
    else if (type == BQ_HP) b0 = (1 + cs) / 2, b1 = -(1 + cs), b2 = b0, a0 = 1 + al, a1 = -2 * cs, a2 = 1 - al;
    else b0 = 1 + al * A, b1 = -2 * cs, b2 = 1 - al * A, a0 = 1 + al / A, a1 = -2 * cs, a2 = 1 - al / A;
    b.b0 = b0 / a0, b.b1 = b1 / a0, b.b2 = b2 / a0, b.a1 = a1 / a0, b.a2 = a2 / a0;
    return b;
}

/* the bodies: three resonances give the nyckelharpa its nasal, singing sound */
enum { BODY_NONE = 0, BODY_NYCKEL, BODY_HARDING, BODY_SACK, BODY_PIPE, BODY_HORN, BODIES };
static hq_biquad bodies[BODIES][5];
static int body_n[BODIES];
static float body_gain[BODIES];
static int32_t built_rate;

static void build_bodies(int32_t rate)
{
    hq_biquad *b;
    b = bodies[BODY_NYCKEL];
    b[0] = biquad(BQ_HP, 140, 0.7f, 0, rate);
    b[1] = biquad(BQ_PEAK, 290, 1.4f, 3, rate);
    b[2] = biquad(BQ_PEAK, 1250, 1.8f, 6, rate);
    b[3] = biquad(BQ_PEAK, 2700, 2.5f, 7, rate);
    b[4] = biquad(BQ_LP, 6500, 0.7f, 0, rate);
    body_n[BODY_NYCKEL] = 5, body_gain[BODY_NYCKEL] = 0.45f;
    b = bodies[BODY_HARDING];
    b[0] = biquad(BQ_HP, 140, 0.7f, 0, rate);
    b[1] = biquad(BQ_PEAK, 450, 1.2f, 3, rate);
    b[2] = biquad(BQ_PEAK, 2100, 1.6f, 5, rate);
    b[3] = biquad(BQ_PEAK, 3600, 2.0f, 4, rate);
    b[4] = biquad(BQ_LP, 8000, 0.7f, 0, rate);
    body_n[BODY_HARDING] = 5, body_gain[BODY_HARDING] = 0.5f;
    b = bodies[BODY_SACK];
    b[0] = biquad(BQ_HP, 120, 0.7f, 0, rate);
    b[1] = biquad(BQ_PEAK, 1500, 1.2f, 5, rate);
    b[2] = biquad(BQ_PEAK, 3100, 2.0f, 3, rate);
    b[3] = biquad(BQ_LP, 5200, 0.7f, 0, rate);
    body_n[BODY_SACK] = 4, body_gain[BODY_SACK] = 0.5f;
    b = bodies[BODY_PIPE];
    b[0] = biquad(BQ_HP, 300, 0.7f, 0, rate);
    b[1] = biquad(BQ_LP, 7000, 0.7f, 0, rate);
    body_n[BODY_PIPE] = 2, body_gain[BODY_PIPE] = 1.0f;
    b = bodies[BODY_HORN];
    b[0] = biquad(BQ_HP, 90, 0.7f, 0, rate);
    b[1] = biquad(BQ_PEAK, 700, 1.0f, 3, rate);
    b[2] = biquad(BQ_LP, 3500, 0.7f, 0, rate);
    body_n[BODY_HORN] = 3, body_gain[BODY_HORN] = 0.8f;
    body_n[BODY_NONE] = 0, body_gain[BODY_NONE] = 1.0f;
    built_rate = rate;
}

/* ---------------------------------------------------------------- the instruments */

enum { K_STRUCK = 0, K_BOWED, K_REED, K_MUNG, K_STAMP };

typedef struct {
    int8_t kind, table, body;
    float att, rel; /* s */
    float noise; /* bow or breath noise; a struck instrument's knock */
    float noise_ms; /* a struck instrument's knock, ms */
    int8_t np;
    float ratio[7], pamp[7], tau[7]; /* struck: the partials (tau 0: held) */
    float restrike; /* s: the sleigh bells shaken a second time */
    int8_t click, chiff, res, bowbar;
    float vol;
    float dyad; /* a drone's second string, semitones above (0: none) */
    float trem; /* Hz */
} inst_def;

static const inst_def INST[HQI_COUNT] = {
    /* the music box's tines: the tone, and a quick metallic ping a little above the fifth octave */
    [HQI_TINE] = { K_STRUCK, T_SINE, BODY_NONE, 0.002f, 0.015f, 0, 0, 3, { 1, 2, 5.4f }, { 1, 0.16f, 0.35f }, { 0.7f, 0.25f, 0.06f }, 0, 0, 0, 0, 0, 0.8f, 0, 0 },
    [HQI_TINE_LOW] = { K_STRUCK, T_SINE, BODY_NONE, 0.003f, 0.015f, 0, 0, 3, { 1, 2, 5.4f }, { 1, 0.16f, 0.35f }, { 0.9f, 0.3f, 0.06f }, 0, 0, 0, 0, 0, 0.8f, 0, 0 },
    [HQI_CELESTA] = { K_STRUCK, T_SINE, BODY_NONE, 0.002f, 0.02f, 0.08f, 3, 4, { 1, 2, 4, 6.27f }, { 1, 0.2f, 0.27f, 0.12f }, { 0.9f, 0.4f, 0.16f, 0.06f }, 0, 0, 0, 0, 0, 0.75f, 0, 0 },
    [HQI_BELL] = { K_STRUCK, T_SINE, BODY_NONE, 0.002f, 0.05f, 0.12f, 4, 7, { 0.5f, 1, 1.19f, 1.5f, 2, 2.74f, 4.07f }, { 0.35f, 1, 0.47f, 0.27f, 0.43f, 0.23f, 0.16f }, { 1.6f, 1.1f, 0.8f, 0.6f, 0.5f, 0.25f, 0.12f }, 0, 0, 0, 0, 0, 0.45f, 0, 0 },
    [HQI_COWBELL] = { K_STRUCK, T_SINE, BODY_NONE, 0.001f, 0.03f, 0.3f, 6, 4, { 1, 1.47f, 2.09f, 2.56f }, { 1, 0.74f, 0.43f, 0.31f }, { 0.22f, 0.17f, 0.11f, 0.07f }, 0, 0, 0, 0, 0, 0.5f, 0, 0 },
    [HQI_SLEIGH] = { K_STRUCK, T_SINE, BODY_NONE, 0.001f, 0.03f, 0.5f, 45, 6, { 1, 1.34f, 1.71f, 2.23f, 2.9f, 3.6f }, { 0.78f, 0.7f, 0.59f, 0.55f, 0.35f, 0.23f }, { 0.09f, 0.08f, 0.07f, 0.06f, 0.05f, 0.04f }, 0.117f, 0, 0, 0, 0, 0.45f, 0, 0 },
    /* a wooden whistle: almost a pure tone, a breath and a little chiff */
    [HQI_WHISTLE] = { K_REED, T_VOICE, BODY_PIPE, 0.03f, 0.05f, 0.1f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 1, 0, 0, 0.6f, 0, 0 },
    /* the willow flute (spilåpipa): breathier */
    [HQI_SPILA] = { K_REED, T_VOICE, BODY_PIPE, 0.03f, 0.05f, 0.25f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 1, 0, 0, 0.5f, 0, 0 },
    /* Näcken's fiddle */
    [HQI_FIDDLE] = { K_BOWED, T_SAW, BODY_HARDING, 0.03f, 0.08f, 0.035f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, 0, 0.55f, 0, 0 },
    /* the nyckelharpa: a bowed string, the key's tangent, the body and the resonance strings */
    [HQI_NYCKEL] = { K_BOWED, T_SAW, BODY_NYCKEL, 0.045f, 0.09f, 0.035f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 1, 0, 1, 0, 0.9f, 0, 0 },
    [HQI_NYCKEL_LOW] = { K_BOWED, T_SAW, BODY_NYCKEL, 0.06f, 0.12f, 0.03f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 1, 0, 1, 0, 0.75f, 0, 0 },
    /* the hardingfele: brighter, Näcken's */
    [HQI_HARDING] = { K_BOWED, T_SAW, BODY_HARDING, 0.035f, 0.08f, 0.04f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 1, 0, 0.95f, 0, 0 },
    /* the Swedish bagpipe: a clarinet-like chanter */
    [HQI_SACK] = { K_REED, T_ODD, BODY_SACK, 0.004f, 0.008f, 0.02f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, 0, 0.8f, 0, 0 },
    /* the jaw harp */
    [HQI_MUNG] = { K_MUNG, T_SAW, BODY_NONE, 0.002f, 0.12f, 0, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, 0, 0.15f, 0, 0 },
    /* the birch-bark horn: rough, hollow, with breath */
    [HQI_LUR] = { K_REED, T_REED, BODY_HORN, 0.06f, 0.12f, 0.12f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, 0, 0.6f, 0, 0 },
    /* the hummed voices */
    [HQI_HUM] = { K_REED, T_VOICE, BODY_NONE, 0.08f, 0.12f, 0.02f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, 0, 0.5f, 0, 0 },
    [HQI_STAMP] = { K_STAMP, T_SINE, BODY_NONE, 0.001f, 0.02f, 0.6f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, 0, 1.0f, 0, 0 },
    /* the drones: bowed all the time, a dip at each change of the bow (once a bar) */
    [HQI_DRONE_NYCKEL] = { K_BOWED, T_SAW, BODY_NYCKEL, 0.25f, 0.6f, 0.02f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 1, 1, 0.5f, 7, 0 },
    [HQI_DRONE_SACK] = { K_REED, T_ODD, BODY_SACK, 0.15f, 0.4f, 0.01f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, 0, 0.5f, 12, 0 },
    [HQI_DRONE_HARD] = { K_BOWED, T_SAW, BODY_HARDING, 0.25f, 0.6f, 0.02f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 1, 1, 0.45f, 7, 0 },
    /* danger: a tremolo on a semitone */
    [HQI_DANGER] = { K_BOWED, T_SAW, BODY_NYCKEL, 0.4f, 0.8f, 0.03f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, 0, 0.8f, 1, 9 },
    /* the night running out: a low pulse */
    [HQI_PULSE] = { K_BOWED, T_SAW, BODY_NYCKEL, 0.02f, 0.25f, 0.02f, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, 0, 0.9f, 0, 0 },
};

static float midi_hz(float m) { return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f); }

static float vrand(uint32_t *s)
{
    uint32_t x = *s ? *s : 1u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return (float)(x >> 8) * (1.0f / 8388608.0f) - 1.0f;
}

/* starts a note; `back` samples have already gone (after a jump into the middle of a tune) */
static void voice_start(hq_voice *v, int inst, float midi, float amp, int32_t back, int32_t rate)
{
    const inst_def *d = &INST[inst];
    int k;
    float keep = v->inst == inst && v->rel < 0 && inst == HQI_MUNG ? v->center : 0;
    v->inst = inst;
    v->f = midi_hz(midi);
    v->f2 = d->dyad != 0 ? midi_hz(midi + d->dyad) : 0;
    v->amp = amp;
    v->age = back;
    v->rel = -1;
    v->grace = 0;
    v->rng = v->rng * 1664525u + 1013904223u + (uint32_t)(midi * 977.0f);
    if (d->kind == K_STRUCK)
        for (k = 0; k < d->np; k++) {
            v->pph[k] = 0;
            v->env[k] = d->pamp[k] * (d->tau[k] > 0 ? expf(-(float)back / (d->tau[k] * (float)rate)) : 1.0f);
        }
    if (d->kind == K_MUNG) {
        v->pluck = 1;
        v->center = keep > 0 ? keep : v->f;
    }
    if (back == 0) v->ph = 0, v->ph2 = 0.37;
}

static void voice_release(hq_voice *v)
{
    if (v->inst >= 0 && v->rel < 0) v->rel = 0;
}

/* one sample of a voice, before its body; `bar` is where in the bar (0..1) the tune is */
static float voice_sample(hq_voice *v, int32_t rate, float bar_pos)
{
    const inst_def *d;
    float e = 1, s = 0, f, t;
    int k;
    if (v->inst < 0) return 0;
    d = &INST[v->inst];
    t = (float)v->age / (float)rate;
    if (d->att > 0 && t < d->att) e = d->kind == K_BOWED ? sinf(t / d->att * 1.5707963f) : t / d->att;
    if (v->rel >= 0) {
        float r = (float)v->rel / ((float)rate * d->rel);
        if (r >= 1) {
            v->inst = -1;
            return 0;
        }
        e *= 1 - r;
    }
    f = v->f;
    if (v->grace > 0) {
        f = v->grace_f;
        v->grace--;
    }
    switch (d->kind) {
    case K_STRUCK: {
        float live = 0;
        for (k = 0; k < d->np; k++) {
            v->pph[k] += f * d->ratio[k] / (float)rate;
            if (v->pph[k] >= 1) v->pph[k] -= floorf(v->pph[k]);
            s += sine(v->pph[k]) * v->env[k];
            if (d->tau[k] > 0) v->env[k] *= 1.0f - 1.0f / (d->tau[k] * (float)rate);
            live += v->env[k];
            if (d->restrike > 0 && v->age == (int32_t)(d->restrike * (float)rate)) v->env[k] += d->pamp[k] * 0.6f;
        }
        if (d->noise > 0 && t * 1000 < d->noise_ms) {
            v->nz += (vrand(&v->rng) - v->nz) * 0.33f;
            s += v->nz * d->noise * (1 - t * 1000 / d->noise_ms);
        }
        if (live < 0.0005f && t > 0.05f && (d->restrike == 0 || t > d->restrike + 0.05f)) v->inst = -1;
        break;
    }
    case K_BOWED: {
        const float *tb = table_for(d->table, f, rate);
        float scratch;
        if (d->bowbar) { /* the bow changes at the bar: a dip */
            float k2 = bar_pos < 0.5f ? bar_pos : bar_pos - 1;
            e *= 1 - 0.35f * expf(-(k2 / 0.02f) * (k2 / 0.02f));
        }
        if (d->trem > 0) {
            v->trem += d->trem / (float)rate;
            if (v->trem >= 1) v->trem -= 1;
            e *= 0.55f + 0.45f * fabsf(sinf(3.14159265f * v->trem));
        }
        v->wander += vrand(&v->rng) * 0.02f - v->wander * 0.002f;
        v->lvl += vrand(&v->rng) * 0.01f - v->lvl * 0.004f;
        v->ph += f * (1 + v->wander * 0.0025f) / (float)rate;
        v->ph -= floor(v->ph);
        v->nz += (vrand(&v->rng) - v->nz) * 0.35f;
        scratch = d->noise + (t < d->att * 1.6f ? 0.22f * (1 - t / (d->att * 1.6f)) : 0);
        s = look(tb, v->ph) * (1 + v->lvl * 0.4f) + v->nz * scratch;
        if (v->f2 > 0) {
            v->ph2 += v->f2 * (1 - v->wander * 0.002f) / (float)rate;
            v->ph2 -= floor(v->ph2);
            s += look(table_for(d->table, v->f2, rate), v->ph2) * 0.7f;
        }
        if (d->click && t < 0.006f) s += vrand(&v->rng) * 0.5f * (1 - t / 0.006f);
        break;
    }
    case K_REED: {
        const float *tb = table_for(d->table, f, rate);
        float lift = d->chiff ? 1 + 0.012f * expf(-t / 0.03f) : 1;
        v->ph += f * lift / (float)rate;
        v->ph -= floor(v->ph);
        v->nz += (vrand(&v->rng) - v->nz) * 0.5f;
        s = look(tb, v->ph) + v->nz * d->noise;
        if (d->dyad != 0) { /* the bagpipe's drone an octave down */
            v->ph2 += f * 0.5f / (float)rate;
            v->ph2 -= floor(v->ph2);
            s += look(table_for(d->table, f * 0.5f, rate), v->ph2) * 0.8f;
        }
        break;
    }
    case K_MUNG: { /* one low buzzing tone; the tune is a narrow resonance moved over its overtones */
        float f0 = midi_hz((float)v->amp), F, hp;
        const float *tb = table_for(T_SAW, f0, rate);
        v->ph += f0 / (float)rate;
        v->ph -= floor(v->ph);
        v->center += (v->f - v->center) * (1 - expf(-1.0f / (0.008f * (float)rate)));
        F = 2 * sinf(3.14159265f * (v->center < rate * 0.2f ? v->center : rate * 0.2f) / (float)rate);
        s = look(tb, v->ph) * v->pluck;
        v->pluck *= 1 - 1.0f / (0.35f * (float)rate);
        v->svf_lp += F * v->svf_bp;
        hp = s - v->svf_lp - v->svf_bp / 14.0f;
        v->svf_bp += F * hp;
        s = s * 0.12f + v->svf_bp * 0.5f;
        if (v->age > rate * 4 && v->rel < 0) v->rel = 0;
        v->age++;
        if (v->rel >= 0) v->rel++;
        return s * e * d->vol * 1.6f; /* (amp holds the fundamental) */
    }
    case K_STAMP: {
        float fq = 45 + 50 * expf(-t / 0.03f);
        v->ph += fq / (float)rate;
        v->ph -= floor(v->ph);
        v->nz += (vrand(&v->rng) - v->nz) * 0.2f;
        s = sine(v->ph) * expf(-t / 0.09f) + v->nz * expf(-t / 0.012f) * 0.6f;
        if (t > 0.35f) v->inst = -1;
        break;
    }
    }
    v->age++;
    if (v->rel >= 0) v->rel++;
    return s * e * v->amp * d->vol;
}

static float body_run(hq_channel *c, float x)
{
    int k, n = body_n[c->body];
    for (k = 0; k < n; k++) {
        const hq_biquad *b = &bodies[c->body][k];
        float *z = c->z[k], y = b->b0 * x + b->b1 * z[0] + b->b2 * z[1] - b->a1 * z[2] - b->a2 * z[3];
        z[1] = z[0], z[0] = x, z[3] = z[2], z[2] = y;
        x = y;
    }
    return x * body_gain[c->body];
}

/* ---------------------------------------------------------------- playing */

static int channel_inst(const music_hq *h, int c)
{
    const song_def *d = &SONGS[h->song];
    switch (c) {
    case C_MEL: return h->jul && h->song == HQ_VISA ? HQI_CELESTA : d->mel_inst;
    case C_ACC: return h->jul && h->song == HQ_VISA ? HQI_CELESTA : d->acc_inst;
    case C_BELL: return HQI_BELL;
    case C_WHISTLE: return HQI_WHISTLE;
    case C_COW: return h->jul ? HQI_SLEIGH : HQI_COWBELL;
    case C_FIDDLE: return d->fiddle_inst;
    case C_LUR: return HQI_LUR;
    case C_VOICE: return HQI_HUM;
    case C_DRONE: return d->drone_inst;
    case C_MEL2: return d->mel_inst == HQI_TINE ? HQI_NYCKEL : d->mel_inst;
    case C_STAMP: return HQI_STAMP;
    case C_DANGER: return HQI_DANGER;
    case C_PULSE: return HQI_PULSE;
    case C_REWARD: return HQI_NYCKEL;
    default: return HQI_CELESTA;
    }
}

int32_t hq_rows(int song)
{
    if (!built) return 0;
    return rows[song];
}

int32_t hq_length(const music_hq *h, int song) { return (int32_t)(rows[song] * h->row_len); }
int hq_song(const music_hq *h) { return h->song; }

/* where sixteenth `k` starts: a polska's second beat comes a little late, its third a little early */
static double slot_time(const music_hq *h, int32_t k)
{
    static const float LILT[12] = { 0, 0, 0, 0, 0.10f, 0.07f, 0.04f, 0.02f, -0.05f, -0.03f, 0, 0 };
    double t = (double)k * h->row_len * 0.5;
    if (SONGS[h->song].swing) t += LILT[k % 12] * h->row_len;
    return t;
}

static int cell_at(const music_hq *h, int c, int32_t slot)
{
    int32_t n = rows[h->song], at = slot;
    if (h->reverse) at = 2 * (n - 1 - slot / 2) + slot % 2;
    if (at < 0 || at >= 2 * n) return N_HOLD;
    if (c == C_VOICE && grid[h->song][c][at] > 0 && voice_rank[h->song][at] >= h->voices) return N_OFF;
    return grid[h->song][c][at];
}

static void play_slot(music_hq *h, int32_t slot, int32_t back)
{
    int c;
    for (c = 0; c < HQ_CHANNELS; c++) {
        hq_channel *ch = &h->ch[c];
        int e = cell_at(h, c, slot), inst;
        if (e == N_OFF) {
            voice_release(&ch->v);
            continue;
        }
        inst = channel_inst(h, c);
        if (inst < 0) continue;
        if (e == N_HOLD) {
            if (inst == HQI_MUNG && ch->v.inst == HQI_MUNG && slot % 2 == 0) ch->v.pluck = 1; /* plucked on every eighth */
            continue;
        }
        {
            float prev = ch->v.inst >= 0 ? ch->v.f : 0, m = (float)e * 0.5f;
            int g = 0;
            if (c == C_MEL || c == C_REWARD) {
                int32_t at = h->reverse ? 2 * (rows[h->song] - 1 - slot / 2) + slot % 2 : slot;
                int d = at >= 0 && at < MAX_SLOTS ? dur[h->song][at] : 0;
                g = grace[h->song][at];
                if (h->variant == 1 && d >= 4 && slot % 12 == 0) g = 1; /* a drill on the long notes of the bar's start */
                if (h->variant == 2 && d >= 4) g = 1;
            }
            voice_start(&ch->v, inst, m, inst == HQI_MUNG ? (float)SONGS[h->song].mung_root : 1.0f, back, h->rate);
            if (INST[inst].body != ch->body) {
                ch->body = INST[inst].body;
                memset(ch->z, 0, sizeof ch->z);
            }
            /* a grace note from above; the bagpipe's between two equal notes */
            if (inst == HQI_SACK && prev > 0 && fabsf(prev - ch->v.f) < 0.5f) g = 2;
            if (g && back == 0) {
                ch->v.grace = (int32_t)(0.035f * (float)h->rate);
                ch->v.grace_f = ch->v.f * (g == 2 ? 1.4983f : 1.1225f);
            }
        }
    }
}

/* starts channel c with what sounds there at the tune's position: the latest note before it
   (within the whole tune for the held drones, else four bars), unless it was stopped */
static void resume_channel(music_hq *h, int c)
{
    int32_t n = rows[h->song] * 2, k, most = c == C_DRONE || c == C_DANGER ? n : 48;
    double len = hq_length(h, h->song);
    hq_voice *v = &h->ch[c].v;
    v->inst = -1;
    for (k = 1; k <= most && k <= n; k++) {
        int32_t s = h->slot - k;
        int e;
        if (s < 0) s += n;
        e = cell_at(h, c, s);
        if (e == N_HOLD) continue;
        if (e > 0) {
            int inst = channel_inst(h, c);
            double at = slot_time(h, s) - (h->slot - k < 0 ? len : 0);
            if (inst >= 0) {
                voice_start(v, inst, (float)e * 0.5f, inst == HQI_MUNG ? (float)SONGS[h->song].mung_root : 1.0f,
                            (int32_t)(h->pos - at), h->rate);
                h->ch[c].body = INST[inst].body;
            }
        }
        break;
    }
}

/* stops every voice, and starts at `pos` with what sounds there */
static void seek(music_hq *h, double pos)
{
    int32_t n = rows[h->song] * 2, c;
    double len = hq_length(h, h->song);
    pos = fmod(pos, len);
    if (pos < 0) pos += len;
    h->pos = pos;
    h->slot = (int32_t)(pos / (h->row_len * 0.5));
    while (h->slot < n && slot_time(h, h->slot) < pos) h->slot++;
    while (h->slot > 0 && slot_time(h, h->slot - 1) >= pos) h->slot--;
    for (c = 0; c < HQ_CHANNELS; c++) resume_channel(h, (int)c);
}

static void switch_song(music_hq *h, int song)
{
    int c;
    h->song = song;
    for (c = 0; c < HQ_CHANNELS; c++) {
        h->ch[c].v.inst = -1;
        memset(h->ch[c].z, 0, sizeof h->ch[c].z);
    }
    for (c = 0; c < HQ_RES_STRINGS; c++) {
        float f = midi_hz(res_notes[song][c]);
        h->res_n[c] = (float)h->rate / f - 0.5f;
        if (h->res_n[c] > HQ_RES_SIZE - 4) h->res_n[c] = HQ_RES_SIZE - 4;
        h->res_g[c] = powf(0.001f, 1.0f / (f * 5.0f));
        h->res_prev[c] = 0;
        memset(h->res[c], 0, sizeof h->res[c]);
    }
    seek(h, h->pos);
}

void hq_init(music_hq *h, int32_t rate)
{
    int c, s;
    if (rate < 22050) rate = 22050;
    if (rate > 48000) rate = 48000;
    if (!built) {
        for (s = 0; s < HQ_SONGS; s++) build_song(s);
        build_tables();
        built = 1;
    }
    if (built_rate != rate) build_bodies(rate);
    memset(h, 0, sizeof *h);
    h->rate = rate;
    h->row_len = (double)MUSIC_STEPS_PER_ROW * rate / STEPS_PER_SECOND;
    for (c = 0; c < HQ_CHANNELS; c++) {
        h->ch[c].v.inst = -1;
        h->ch[c].v.rng = 0x9E3779B9u * (uint32_t)(c + 1);
        h->ch[c].gain = h->ch[c].target = c <= C_ACC || c == C_DRONE ? 1.0f : 0.0f;
    }
    h->song = h->want_song = HQ_VISA;
    h->song_gain = 1;
    h->presence = h->presence_target = 1;
    h->last_level = -1;
    h->amb_rng = 0x2545F491u;
    h->rng = 0x1234567u;
    switch_song(h, HQ_VISA);
}

void hq_force_song(music_hq *h, int song)
{
    h->want_song = song;
    h->song_gain = 1;
    switch_song(h, song);
    seek(h, 0);
}

void hq_mood(music_hq *h, int kind)
{
    if (kind == HQ_MOOD_FEAR) h->fear = 6.0f;
}

void hq_track(music_hq *h, const music_t *m, const campaign_t *c, int running, int32_t ahead)
{
    int level = c->mode == CAMP_PLAY || c->mode == CAMP_DAWN || c->mode == CAMP_LOST || c->mode == CAMP_OUT || c->mode == CAMP_BONUS;
    const game_state *g = &c->game;
    int region = !level ? 0 : c->level.region ? c->level.region
                 : c->level_loaded >= 0 && c->level_loaded < LEVEL_COUNT ? LEVELS[c->level_loaded].region : 0;
    int want = HQ_VISA, k;
    int finale = level && g->kulle.on && g->kulle.phase >= KULLE_MELODY;
    h->jul = m->jul;
    h->voices = m->voices;
    if (level) { /* (on the Christmas night too: the region's tune, with Christmas in it) */
        if (region == 2) want = HQ_SKOGEN;
        else if (region == 3) want = HQ_TJARNEN;
        else if (region == 4) want = HQ_MYREN;
        else if (region == 5) want = HQ_BERGET;
        else if (region == 6) want = g->kulle.on && g->kulle.phase >= KULLE_SIT ? HQ_VISA : HQ_KULLEN;
    }
    h->want_song = want;
    if (m->reverse != h->reverse) {
        h->reverse = m->reverse;
        seek(h, h->pos);
    }
    /* a new level: its ornaments, and where its tune begins */
    if (level && c->level_loaded != h->last_level) {
        int id = c->level_loaded >= 0 && c->level_loaded < LEVEL_COUNT ? LEVELS[c->level_loaded].id : c->level_loaded;
        int bars = rows[want] / 6;
        h->last_level = c->level_loaded;
        h->variant = (id + region) % 3;
        h->offset_bars = bars >= 24 ? (h->variant * 8) % bars : 0;
    }
    if (!level) h->last_level = -1, h->variant = 0, h->offset_bars = 0;
    /* the clock: in a level the tune follows the core's steps */
    h->drift = 0;
    if (running && level && h->song == want) {
        double len = hq_length(h, h->song);
        double target = fmod((double)g->tick * h->rate / STEPS_PER_SECOND + ahead + h->offset_bars * 6 * h->row_len, len), diff;
        diff = target - h->pos;
        if (diff > len / 2) diff -= len;
        if (diff < -len / 2) diff += len;
        if (diff > h->rate * 0.12 || diff < -h->rate * 0.12) seek(h, target);
        else h->drift = (float)(diff / (h->rate * 2.0));
        if (h->drift > 0.004f) h->drift = 0.004f;
        if (h->drift < -0.004f) h->drift = -0.004f;
    }
    /* the layers */
    for (k = 0; k < 8; k++) h->ch[k].target = (float)m->target[k] / 256.0f;
    h->ch[C_DRONE].target = SONGS[h->song].drone ? 1.0f : 0.0f;
    h->ch[C_MEL2].target = level && g->chase.on ? 1.0f : 0.0f;
    h->ch[C_STAMP].target = level && (g->chase.on || SONGS[h->song].stamp_on) ? (g->chase.on ? 1.0f : 0.55f) : 0.0f;
    h->ch[C_DANGER].target = level && h->fear > 0 ? 1.0f : 0.0f;
    h->night = level && g->night_full > 0 ? (float)g->night / (float)g->night_full : 0;
    h->ch[C_PULSE].target = level && c->mode == CAMP_PLAY && h->night > 0.85f && !g->kulle.on ? 1.0f : 0.0f;
    h->ch[C_REWARD].target = want == HQ_VISA && (finale || c->mode == CAMP_OVER || (c->mode == CAMP_PAGE && c->page == PAGE_END)) ? 1.0f : 0.0f;
    h->ch[C_GLITTER].target = c->mode == CAMP_BONUS ? 1.0f : 0.0f;
    /* the Christmas night in a region's tune: the sleigh bells ring all the time, and a celesta
       plays the tune softly an octave up */
    if (h->jul && want != HQ_VISA) {
        if (h->ch[C_COW].target < 0.7f) h->ch[C_COW].target = 0.7f;
        if (h->ch[C_GLITTER].target < 0.45f) h->ch[C_GLITTER].target = 0.45f;
    }
    h->still = level && g->mara_t > STEPS_PER_SECOND * 4 ? 1.0f : 0.0f;
    h->meet = level && g->encounter ? 1.0f : 0.0f;
    h->presence_target = (float)m->presence_target / 256.0f;
    /* the region's own sounds: between the music, or softly under it with "Musik: alltid" */
    if (region != h->amb_region && h->amb_gain < 0.01f) h->amb_region = region;
    h->amb_jul = h->jul;
    h->amb_target = level && region == h->amb_region && !m->reverse
                        ? (m->mode == MUSIC_ALWAYS ? 0.3f : 1.0f - h->presence) : 0.0f;
}

/* ---------------------------------------------------------------- the region's own sounds */

static float arand(music_hq *h) { return vrand(&h->amb_rng); }
static int32_t abetween(music_hq *h, float lo, float hi) { return (int32_t)((lo + (hi - lo) * (arand(h) * 0.5f + 0.5f)) * h->rate); }

/* a soft triangle, -1..1 */
static float tri(double ph)
{
    float x = (float)(ph - floor(ph));
    return x < 0.5f ? 4 * x - 1 : 3 - 4 * x;
}

/* the kulning's pitch path: [s, MIDI] */
static const float KULNING[][2] = { { 0, 79 }, { 0.15f, 86 }, { 1.2f, 86 }, { 1.3f, 84 }, { 1.4f, 86 }, { 1.8f, 86 },
                                    { 2.0f, 83 }, { 2.4f, 83 }, { 2.55f, 81 }, { 3.2f, 81 }, { 3.4f, 77.5f }, { 4.2f, 77.5f } };
#define KULNING_LEN 4.2f
static float kulning_pitch(float t)
{
    int j = 0, n = (int)(sizeof KULNING / sizeof KULNING[0]);
    float u;
    while (j < n - 2 && KULNING[j + 1][0] <= t) j++;
    u = (t - KULNING[j][0]) / (KULNING[j + 1][0] - KULNING[j][0]);
    if (u < 0) u = 0;
    if (u > 1) u = 1;
    return KULNING[j][1] + (KULNING[j + 1][1] - KULNING[j][1]) * (u * u * (3 - 2 * u));
}

/* one stereo sample of the region's sounds */
static void ambience(music_hq *h, float *l, float *r)
{
    float noise = arand(h), s = 0, e, k, sec = (float)h->rate, wide = 0, s2 = 0;
    int region = h->amb_jul ? 7 : h->amb_region;
    switch (region) {
    case 1: /* Trädgården: crickets, three chirps at a time, now near, now far; fewer as the night goes */
    case 6: /* Kullen: birds, a few rising whistles */
        if (--h->amb_wait <= 0) {
            float later = region == 1 ? 1 + 2.5f * h->night : 1;
            h->amb_wait = region == 1 ? (int32_t)(abetween(h, 0.4f, 1.2f) * later) : abetween(h, 1, 4);
            h->amb_t = 0;
            h->amb_parts = region == 1 ? 3 : 2 + (int32_t)((arand(h) * 0.5f + 0.5f) * 3.9f);
            h->amb_freq = region == 1 ? 3500 + 600 * (arand(h) * 0.5f + 0.5f) : 1800 + 600 * (arand(h) * 0.5f + 0.5f);
            h->amb_len = (int32_t)(region == 1 ? sec / 40 : sec / 16);
            h->amb_pan = arand(h) * 0.8f;
        }
        if (h->amb_t < h->amb_parts * 2 * h->amb_len) {
            int32_t kk = h->amb_t % (2 * h->amb_len);
            if (kk < h->amb_len) {
                k = (float)kk / (float)h->amb_len;
                e = k < 0.25f ? k * 4 : (1 - k) * 4.0f / 3.0f;
                h->amb_phase += (h->amb_freq + (region == 6 ? k * 900 : 0)) / sec;
                s = tri(h->amb_phase) * e * (region == 1 ? 0.06f : 0.1f);
            }
            h->amb_t++;
        }
        wide = h->amb_pan;
        break;
    case 2: /* Skogen: wind in the trees, swelling slowly */
    case 7: /* the Christmas night: a colder wind */
        h->amb_lfo += 1.0 / 7.0 / sec;
        h->amb_lp += (noise - h->amb_lp) * (region == 7 ? 0.05f : 0.03f);
        h->amb_lp2 += (h->amb_lp - h->amb_lp2) * 0.12f;
        s = h->amb_lp2 * (0.25f + (tri(h->amb_lfo) * 0.5f + 0.5f)) * (region == 7 ? 0.5f : 0.7f);
        h->amb_lpb += (arand(h) - h->amb_lpb) * 0.03f; /* the other ear hears other leaves */
        s2 = h->amb_lpb * (0.25f + (tri(h->amb_lfo + 0.3) * 0.5f + 0.5f)) * (region == 7 ? 0.25f : 0.35f);
        break;
    case 3: /* Tjärnen: water lapping on the stones, and now and then a plop */
        h->amb_lfo += 0.66 / sec;
        h->amb_lp += (noise - h->amb_lp) * 0.06f;
        s = h->amb_lp * (0.12f + (tri(h->amb_lfo) * 0.5f + 0.5f) * 0.5f) * 0.8f;
        if (--h->amb_wait <= 0) {
            h->amb_wait = abetween(h, 2, 6);
            h->amb_t = 0;
            h->amb_len = (int32_t)(sec / 12);
            h->amb_pan = arand(h) * 0.7f;
        }
        if (h->amb_t < h->amb_len) {
            k = (float)h->amb_t / (float)h->amb_len;
            h->amb_phase += (700 - 500 * k) / sec;
            s2 = tri(h->amb_phase) * (1 - k) * 0.12f;
            h->amb_t++;
        }
        break;
    case 4: /* Myren: frogs croaking in the bog, over a faint wind */
        h->amb_lp += (noise - h->amb_lp) * 0.015f;
        s = h->amb_lp * 0.5f;
        if (--h->amb_wait <= 0) {
            h->amb_wait = abetween(h, 1, 3);
            h->amb_t = 0;
            h->amb_parts = 2 + (int32_t)((arand(h) * 0.5f + 0.5f) * 2.9f);
            h->amb_freq = 110 + 50 * (arand(h) * 0.5f + 0.5f);
            h->amb_len = (int32_t)(sec / 12);
            h->amb_pan = arand(h) * 0.8f;
        }
        if (h->amb_t < h->amb_parts * 2 * h->amb_len) {
            int32_t kk = h->amb_t % (2 * h->amb_len);
            if (kk < h->amb_len) {
                k = (float)kk / (float)h->amb_len;
                e = k < 0.2f ? k * 5 : (1 - k) * 1.25f;
                h->amb_phase += h->amb_freq / sec;
                h->amb_lp2 += ((float)(h->amb_phase - floor(h->amb_phase)) * 2 - 1 - h->amb_lp2) * 0.25f;
                s2 = h->amb_lp2 * e * 0.15f;
            }
            h->amb_t++;
        }
        wide = h->amb_pan;
        break;
    case 5: /* Berget: drops falling in the mine, and a low rumble far inside */
        h->amb_lp += (noise - h->amb_lp) * 0.008f;
        s = h->amb_lp * 1.4f;
        if (--h->amb_wait <= 0) {
            h->amb_wait = abetween(h, 0.7f, 2.5f);
            h->amb_t = 0;
            h->amb_freq = 1200 + 800 * (arand(h) * 0.5f + 0.5f);
            h->amb_len = (int32_t)(sec / 9);
            h->amb_pan = arand(h) * 0.8f;
        }
        if (h->amb_t < h->amb_len) {
            k = (float)h->amb_t / (float)h->amb_len;
            h->amb_phase += (h->amb_freq + 600 * k) / sec;
            s2 = tri(h->amb_phase) * (1 - k) * (1 - k) * 0.12f;
            h->amb_t++;
        }
        break;
    default:
        break;
    }
    /* the far sounds: a kulning across the forest or the water, a church bell far off on the
       Christmas night, and the dawn chorus as the night runs out */
    {
        float o = 0;
        if (--h->amb2_wait <= 0 && h->amb2_t >= h->amb2_len) {
            h->amb2_t = 0;
            h->amb2_kind = 0;
            if (region == 2 || region == 3) h->amb2_kind = 1, h->amb2_len = (int32_t)(KULNING_LEN * sec), h->amb2_wait = abetween(h, 40, 90);
            if (region == 7) h->amb2_kind = 2, h->amb2_len = (int32_t)(3.5f * sec), h->amb2_wait = abetween(h, 20, 40);
            if (h->night > 0.88f && region != 7) h->amb2_kind = 3, h->amb2_len = (int32_t)(sec / 6), h->amb2_wait = abetween(h, 0.4f, 1.6f);
            if (!h->amb2_kind) h->amb2_wait = (int32_t)sec, h->amb2_len = 0;
            h->amb2_pan = arand(h) * 0.7f;
            h->amb2_freq = h->amb2_kind == 3 ? 2400 + 1200 * (arand(h) * 0.5f + 0.5f) : h->amb2_freq; /* (its own: amb_freq is the region's voice) */
        }
        if (h->amb2_t < h->amb2_len) {
            float t = (float)h->amb2_t / sec;
            if (h->amb2_kind == 1) {
                float f = midi_hz(kulning_pitch(t)) * (1 + 0.004f * sinf(TAU * 5.3f * t));
                float env = (t < 0.08f ? t / 0.08f : 1) * (t > KULNING_LEN - 0.5f ? (KULNING_LEN - t) / 0.5f : 1);
                h->amb2_phase += f / sec;
                h->amb2_phase -= floor(h->amb2_phase);
                o = (sine(h->amb2_phase) + 0.28f * sine(2 * h->amb2_phase)) * env * 0.035f;
            } else if (h->amb2_kind == 2) {
                float f = 392, env = expf(-t / 1.2f);
                h->amb2_phase += f / sec;
                o = (sine(h->amb2_phase) + 0.5f * sine(h->amb2_phase * 2.01) + 0.3f * sine(h->amb2_phase * 2.4)) * env * 0.04f;
            } else if (h->amb2_kind == 3) {
                float k3 = t * 6, env = k3 < 0.2f ? k3 * 5 : (1 - k3) * 1.25f;
                h->amb2_phase += (h->amb2_freq + 1500 * k3) / sec;
                o = tri(h->amb2_phase) * (env > 0 ? env : 0) * 0.05f;
            }
            h->amb2_t++;
        }
        /* an echo from far away, darker each time */
        {
            int32_t d = (int32_t)(0.45f * sec), w = h->amb2_w, rd = (w - d + 24000) % 24000;
            float back = h->amb2_echo[rd];
            h->amb2_echo[w] = (o + back * 0.42f) * 0.9f;
            h->amb2_w = (w + 1) % 24000;
            o += back * 0.5f;
        }
        *l += o * (1 - h->amb2_pan) * 0.8f;
        *r += o * (1 + h->amb2_pan) * 0.8f;
    }
    if (region == 2 || region == 7) { /* the wind: one ear hears other leaves than the other */
        *l += s;
        *r += s2 * 2;
        return;
    }
    *l += s * (1 - wide) + s2 * (1 - h->amb_pan) * 0.9f;
    *r += s * (1 + wide) + s2 * (1 + h->amb_pan) * 0.9f;
}

/* ---------------------------------------------------------------- rendering */

static float soft(float x)
{
    if (x > 3) x = 3;
    if (x < -3) x = -3;
    return x * (27 + x * x) / (27 + 9 * x * x);
}

void hq_render(music_hq *h, float *lr, int32_t n)
{
    int32_t i, total;
    float sec = (float)h->rate, fade = 1.0f / (0.6f * sec), pan_l[HQ_CHANNELS], pan_r[HQ_CHANNELS];
    int c;
    for (c = 0; c < HQ_CHANNELS; c++) {
        float a = (CH_PAN[c] + 1) * 0.785398f;
        pan_l[c] = cosf(a) * CH_VOLUME[c];
        pan_r[c] = sinf(a) * CH_VOLUME[c];
    }
    for (i = 0; i < n; i++) {
        float L = 0, R = 0, res_in = 0, mul;
        double len = hq_length(h, h->song), bar = 6 * h->row_len;
        float bar_pos = (float)(fmod(h->pos, bar) / bar);
        total = rows[h->song] * 2;
        /* a change of tune: out, and in again from where the clock is */
        if (h->want_song != h->song) {
            h->song_gain -= 1.0f / (0.8f * sec);
            if (h->song_gain <= 0) {
                h->song_gain = 0;
                switch_song(h, h->want_song);
                len = hq_length(h, h->song);
                total = rows[h->song] * 2;
            }
        } else if (h->song_gain < 1) {
            h->song_gain += 1.0f / (0.8f * sec);
            if (h->song_gain > 1) h->song_gain = 1;
        }
        if (h->pos >= len) {
            h->pos -= len;
            h->slot = 0;
        }
        while (h->slot < total && h->pos >= slot_time(h, h->slot)) play_slot(h, h->slot++, 0);
        for (c = 0; c < HQ_CHANNELS; c++) {
            hq_channel *ch = &h->ch[c];
            float x;
            /* a held drone on its way in: its one note was played long ago (or stopped while the
               channel was out), so it starts here, before the gain leaves zero */
            if (ch->v.inst < 0 && ch->gain <= 0 && ch->target > 0 && (c == C_DRONE || c == C_DANGER))
                resume_channel(h, c);
            if (ch->gain != ch->target) {
                float sp = c == C_DANGER ? fade * 2 : fade;
                ch->gain += ch->gain < ch->target ? sp : -sp;
                if (fabsf(ch->gain - ch->target) < sp) ch->gain = ch->target;
            }
            if (ch->gain <= 0 && ch->target <= 0) { /* out of the music: nothing to work out */
                ch->v.inst = -1;
                continue;
            }
            if (ch->v.inst < 0) continue;
            x = voice_sample(&ch->v, h->rate, bar_pos);
            if (ch->body) x = body_run(ch, x);
            if (ch->gain <= 0) continue;
            mul = ch->gain;
            if (c != C_DRONE && c != C_DANGER) mul *= 1 - 0.75f * h->still;
            if (c <= C_VOICE || c == C_MEL2) mul *= 1 - 0.4f * h->meet;
            x *= mul;
            if (INST[ch->v.inst >= 0 ? ch->v.inst : 0].res) res_in += x;
            L += x * pan_l[c];
            R += x * pan_r[c];
        }
        /* the resonance strings: they ring with what is played near their pitch, and go on after */
        {
            float out = 0;
            int j, w = h->res_w;
            for (j = 0; j < HQ_RES_STRINGS; j++) {
                float rp = (float)w - h->res_n[j], fr, d;
                int a;
                if (rp < 0) rp += HQ_RES_SIZE;
                a = (int)rp;
                fr = rp - (float)a;
                d = h->res[j][a] + (h->res[j][(a + 1) % HQ_RES_SIZE] - h->res[j][a]) * fr;
                {
                    float y = res_in * 0.003f + h->res_g[j] * 0.5f * (d + h->res_prev[j]);
                    h->res_prev[j] = d;
                    h->res[j][w] = y;
                    out += y * (j % 2 ? 0.8f : 1.2f);
                }
            }
            h->res_w = (w + 1) % HQ_RES_SIZE;
            L += out * 0.12f;
            R += out * 0.12f * (0.9f);
        }
        mul = h->presence * h->song_gain;
        L *= mul;
        R *= mul;
        if (h->amb_region && (h->amb_gain > 0 || h->amb_target > 0)) {
            float al = 0, ar = 0;
            ambience(h, &al, &ar);
            L += al * h->amb_gain;
            R += ar * h->amb_gain;
        }
        lr[2 * i] = soft(L);
        lr[2 * i + 1] = soft(R);
        /* the fades, and the clock */
        if (h->presence != h->presence_target) {
            float sp = 1.0f / (4.0f * sec);
            h->presence += h->presence < h->presence_target ? sp : -sp;
            if (fabsf(h->presence - h->presence_target) < sp) h->presence = h->presence_target;
        }
        if (h->amb_gain != h->amb_target) {
            float sp = 1.0f / (3.0f * sec);
            h->amb_gain += h->amb_gain < h->amb_target ? sp : -sp;
            if (fabsf(h->amb_gain - h->amb_target) < sp) h->amb_gain = h->amb_target;
        }
        if (h->fear > 0) h->fear -= 1.0f / sec;
        h->pos += 1.0 + h->drift;
        h->count++;
    }
}

/* ---------------------------------------------------------------- the web's own sounds */

static const float SFX_SECONDS[HQS_COUNT] = { 1.9f, 2.6f, 2.6f, 0.9f, 0.45f, 0.06f, 0.6f, 0.2f, 0.16f, 0.16f, 0.16f, 5.6f };

int hq_sfx_length(int id, int32_t rate)
{
    if (id < 0 || id >= HQS_COUNT) return 0;
    return (int)(SFX_SECONDS[id] * (float)rate);
}

/* one note of an instrument into `out`, through its body */
static void note_into(float *out, int32_t n, int32_t rate, int inst, float midi, float at, float len, float amp)
{
    hq_channel ch;
    int32_t i, i0 = (int32_t)(at * (float)rate), stop = i0 + (int32_t)(len * (float)rate);
    memset(&ch, 0, sizeof ch);
    ch.v.inst = -1;
    ch.v.rng = (uint32_t)(midi * 1000 + at * 7777) | 1u;
    voice_start(&ch.v, inst, midi, 1.0f, 0, rate);
    ch.body = INST[inst].body;
    for (i = i0; i < n && ch.v.inst >= 0; i++) {
        float x;
        if (i == stop) voice_release(&ch.v);
        x = voice_sample(&ch.v, rate, 0.25f);
        if (ch.body) x = body_run(&ch, x);
        out[i] += x * amp;
    }
}

static void normalize(float *out, int32_t n, float peak)
{
    float pk = 1e-6f;
    int32_t i;
    for (i = 0; i < n; i++)
        if (fabsf(out[i]) > pk) pk = fabsf(out[i]);
    for (i = 0; i < n; i++) out[i] *= peak / pk;
}

void hq_sfx_render(int id, int32_t rate, float *out)
{
    int32_t n = hq_sfx_length(id, rate), i;
    float sec = (float)rate;
    uint32_t rs = 0x51ED27u + (uint32_t)id * 7919u;
    if (n <= 0) return;
    if (!built) {
        int s;
        for (s = 0; s < HQ_SONGS; s++) build_song(s);
        build_tables();
        built = 1;
    }
    if (built_rate != rate) build_bodies(rate);
    for (i = 0; i < n; i++) out[i] = 0;
    switch (id) {
    case HQS_CLEAR: /* the root, the fifth and the root: done */
        note_into(out, n, rate, HQI_NYCKEL, 74, 0.0f, 0.2f, 0.8f);
        note_into(out, n, rate, HQI_NYCKEL, 69, 0.22f, 0.2f, 0.7f);
        note_into(out, n, rate, HQI_NYCKEL, 74, 0.44f, 0.9f, 0.9f);
        note_into(out, n, rate, HQI_NYCKEL, 62, 0.44f, 0.9f, 0.45f);
        note_into(out, n, rate, HQI_TINE, 86, 0.44f, 1.2f, 0.25f);
        normalize(out, n, 0.6f);
        break;
    case HQS_LOST: /* two low notes, dying out */
        note_into(out, n, rate, HQI_NYCKEL_LOW, 57, 0.0f, 0.55f, 0.8f);
        note_into(out, n, rate, HQI_NYCKEL_LOW, 50, 0.6f, 1.3f, 0.7f);
        for (i = 0; i < n; i++) out[i] *= 1 - 0.6f * (float)i / (float)n;
        normalize(out, n, 0.5f);
        break;
    case HQS_DAWN: { /* a cock far off: four glides through a throat, and birds waking */
        static const float SYL[4][3] = { { 0.00f, 0.12f, 520 }, { 0.16f, 0.12f, 600 }, { 0.32f, 0.12f, 700 }, { 0.48f, 0.55f, 820 } };
        double ph = 0;
        float lp = 0, bp = 0;
        int k;
        for (k = 0; k < 4; k++) {
            int32_t a = (int32_t)(SYL[k][0] * sec), b = a + (int32_t)(SYL[k][1] * sec);
            for (i = a; i < b && i < n; i++) {
                float u = (float)(i - a) / (float)(b - a), f = SYL[k][2] * (k == 3 ? 1.0f - 0.25f * u : 1.0f + 0.1f * u);
                float e = sinf(3.14159f * u), F, hp, x;
                ph += f / sec;
                x = (float)(ph - floor(ph)) * 2 - 1;
                F = 2 * sinf(3.14159f * 1400 / sec);
                lp += F * bp;
                hp = x - lp - bp / 3;
                bp += F * hp;
                out[i] += (bp * 0.5f + x * 0.1f) * e * 0.5f;
            }
        }
        for (k = 0; k < 9; k++) { /* the birds */
            float at = 1.0f + 0.17f * (float)k + 0.06f * vrand(&rs), f0 = 2500 + 900 * vrand(&rs);
            int32_t a = (int32_t)(at * sec), len = (int32_t)(sec / 14);
            double bph = 0;
            for (i = a; i < a + len && i < n; i++) {
                float u = (float)(i - a) / (float)len;
                bph += (f0 + 1400 * u) / sec;
                out[i] += tri(bph) * (u < 0.2f ? u * 5 : (1 - u) * 1.25f) * 0.25f;
            }
        }
        /* far away: darker and softer */
        {
            float z = 0;
            for (i = 0; i < n; i++) z += (out[i] - z) * 0.3f, out[i] = z;
        }
        normalize(out, n, 0.4f);
        break;
    }
    case HQS_SHAKE: { /* a dull thud in the ground */
        double ph = 0;
        float z = 0;
        for (i = 0; i < n; i++) {
            float t = (float)i / sec, f = 38 + 30 * expf(-t / 0.05f);
            ph += f / sec;
            z += (vrand(&rs) - z) * 0.02f;
            out[i] = sinf(TAU * (float)ph) * expf(-t / 0.25f) + z * 3 * expf(-t / 0.3f);
        }
        normalize(out, n, 0.7f);
        break;
    }
    case HQS_PAGE: { /* paper: a soft swish rising, and the page settling */
        float lp = 0, bp = 0;
        for (i = 0; i < n; i++) {
            float t = (float)i / sec, u = t / 0.45f, c = 1200 + 3500 * u, F = 2 * sinf(3.14159f * c / sec), hp, x = vrand(&rs);
            float e = u < 0.6f ? sinf(u / 0.6f * 1.5708f) : (1 - u) / 0.4f;
            lp += F * bp;
            hp = x - lp - bp * 0.8f;
            bp += F * hp;
            out[i] = bp * e * (0.6f + 0.4f * sinf(TAU * 23 * t)) + (t > 0.36f && t < 0.38f ? vrand(&rs) * 0.4f : 0);
        }
        normalize(out, n, 0.25f);
        break;
    }
    case HQS_MENU_MOVE: { /* a wooden click */
        float lp = 0, bp = 0;
        for (i = 0; i < n; i++) {
            float t = (float)i / sec, F = 2 * sinf(3.14159f * 2200 / sec), hp;
            lp += F * bp;
            hp = (t < 0.002f ? vrand(&rs) : 0) - lp - bp * 0.08f;
            bp += F * hp;
            out[i] = bp * expf(-t / 0.012f) + sinf(TAU * 900 * t) * expf(-t / 0.008f) * 0.3f;
        }
        normalize(out, n, 0.3f);
        break;
    }
    case HQS_MENU_PICK: /* a music box's two notes */
        note_into(out, n, rate, HQI_TINE, 81, 0.0f, 0.5f, 0.6f);
        note_into(out, n, rate, HQI_TINE, 88, 0.07f, 0.5f, 0.5f);
        normalize(out, n, 0.35f);
        break;
    case HQS_LAND: { /* a soft thud */
        double ph = 0;
        float z = 0;
        for (i = 0; i < n; i++) {
            float t = (float)i / sec;
            ph += (90 - 40 * t / 0.2f) / sec;
            z += (vrand(&rs) - z) * 0.1f;
            out[i] = sinf(TAU * (float)ph) * expf(-t / 0.04f) + z * expf(-t / 0.02f);
        }
        normalize(out, n, 0.35f);
        break;
    }
    case HQS_SNOW1:
    case HQS_SNOW2:
    case HQS_SNOW3: { /* crunch: many tiny cracks in the snow */
        float lp = 0, bp = 0, grain = 0;
        for (i = 0; i < n; i++) {
            float t = (float)i / sec, u = t / 0.16f, F = 2 * sinf(3.14159f * (2600 + 600 * (float)(id - HQS_SNOW1)) / sec), hp, x;
            if (vrand(&rs) > 0.985f - 0.01f * (float)(id - HQS_SNOW1)) grain = 1;
            grain *= 0.93f;
            x = vrand(&rs) * grain;
            lp += F * bp;
            hp = x - lp - bp * 0.7f;
            bp += F * hp;
            out[i] = (bp + x * 0.3f) * (u < 0.15f ? u / 0.15f : (1 - u) / 0.85f);
        }
        normalize(out, n, 0.3f);
        break;
    }
    case HQS_KULNING: { /* Skogsrået's song: a herding call, and the far shore answering */
        double ph = 0;
        int32_t d = (int32_t)(0.55f * sec);
        float z = 0;
        for (i = 0; i < (int32_t)(KULNING_LEN * sec) && i < n; i++) {
            float t = (float)i / sec, f = midi_hz(kulning_pitch(t)) * (1 + 0.004f * sinf(TAU * 5.3f * t));
            float e = (t < 0.08f ? t / 0.08f : 1) * (t > KULNING_LEN - 0.5f ? (KULNING_LEN - t) / 0.5f : 1);
            ph += f / sec;
            ph -= floor(ph);
            out[i] = (sine(ph) + 0.28f * sine(2 * ph) + 0.08f * sine(3 * ph) + vrand(&rs) * 0.02f) * e * 0.5f;
        }
        for (i = d; i < n; i++) { /* the echo: darker each time */
            z += (out[i - d] * 0.45f - z) * 0.35f;
            out[i] += z;
        }
        normalize(out, n, 0.5f);
        break;
    }
    default:
        break;
    }
}

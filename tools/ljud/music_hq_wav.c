/*
 * Writes the web's music (music_hq.c) to a stereo WAV file to listen to, and prints how loud
 * each tune and each layer is:
 *
 *   ./build/msnt_music_hq_wav ut.wav [tune 0..5|all] [seconds] [layers]
 *
 * `layers` is a list of channels to turn on beyond the tune's own (mel2,stamp,danger,pulse,
 * reward,glitter), or "found" for every instrument found.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "music_hq.h"

static void put32(FILE *f, uint32_t v)
{
    fputc((int)(v & 255), f), fputc((int)(v >> 8 & 255), f), fputc((int)(v >> 16 & 255), f), fputc((int)(v >> 24 & 255), f);
}
static void put16(FILE *f, uint32_t v) { fputc((int)(v & 255), f), fputc((int)(v >> 8 & 255), f); }

static music_hq h;

int main(int argc, char **argv)
{
    static const char *NAMES[HQ_SONGS] = { "visa", "skogen", "tjarnen", "myren", "berget", "kullen" };
    int rate = 48000, from = 0, to = HQ_SONGS - 1, s, c;
    float secs = argc > 3 ? (float)atof(argv[3]) : 20;
    const char *layers = argc > 4 ? argv[4] : "found";
    float *buf;
    int32_t n = (int32_t)(secs * rate), total = 0;
    FILE *f;
    if (argc < 2) {
        fprintf(stderr, "usage: %s out.wav [tune|all] [seconds] [layers]\n", argv[0]);
        return 2;
    }
    if (argc > 2 && strcmp(argv[2], "all") != 0) from = to = atoi(argv[2]);
    buf = malloc(sizeof(float) * 2 * (size_t)n * (size_t)(to - from + 1));
    for (s = from; s <= to; s++) {
        float pk = 0;
        double sum = 0;
        int32_t i;
        float *o = buf + 2 * (size_t)total;
        hq_init(&h, rate);
        hq_force_song(&h, s);
        h.voices = 64;
        for (c = 0; c < 8; c++) h.ch[c].gain = h.ch[c].target = (c < 2 || strstr(layers, "found")) ? 1.0f : 0.0f;
        h.ch[9].gain = h.ch[9].target = strstr(layers, "mel2") ? 1.0f : 0.0f;
        h.ch[10].gain = h.ch[10].target = strstr(layers, "stamp") ? 1.0f : 0.0f;
        h.ch[11].gain = h.ch[11].target = strstr(layers, "danger") ? 1.0f : 0.0f;
        h.ch[12].gain = h.ch[12].target = strstr(layers, "pulse") ? 1.0f : 0.0f;
        h.ch[13].gain = h.ch[13].target = strstr(layers, "reward") ? 1.0f : 0.0f;
        h.ch[14].gain = h.ch[14].target = strstr(layers, "glitter") ? 1.0f : 0.0f;
        if (strncmp(layers, "solo", 4) == 0) { /* one channel alone: "solo3" */
            int only = atoi(layers + 4);
            for (c = 0; c < HQ_CHANNELS; c++) h.ch[c].gain = h.ch[c].target = c == only ? 1.0f : 0.0f;
        }
        hq_render(&h, o, n);
        for (i = 0; i < 2 * n; i++) {
            if (fabsf(o[i]) > pk) pk = fabsf(o[i]);
            sum += o[i] * o[i];
            if (o[i] != o[i]) { fprintf(stderr, "NaN in %s at %d\n", NAMES[s], i); return 1; }
        }
        printf("%-8s %3d rows  peak %.3f  rms %.3f\n", NAMES[s], hq_rows(s), pk, sqrt(sum / (2.0 * n)));
        total += n;
    }
    f = fopen(argv[1], "wb");
    if (!f) return 1;
    fputs("RIFF", f), put32(f, 36 + (uint32_t)total * 4), fputs("WAVEfmt ", f), put32(f, 16), put16(f, 1), put16(f, 2);
    put32(f, (uint32_t)rate), put32(f, (uint32_t)rate * 4), put16(f, 4), put16(f, 16), fputs("data", f), put32(f, (uint32_t)total * 4);
    for (c = 0; c < 2 * total; c++) {
        float x = buf[c] > 1 ? 1 : buf[c] < -1 ? -1 : buf[c];
        put16(f, (uint32_t)(uint16_t)(int16_t)(x * 32767));
    }
    fclose(f);
    return 0;
}

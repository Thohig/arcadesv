/*
 * Writes every sound effect to a 16-bit WAV file to listen to, half a second apart, and prints
 * each one's length and loudness. The rate is SFX_HQ_RATE (the web page and SDL) unless given;
 * 11127 is what the Mac renders (there in 8 bits).
 *
 *   ./build/msnt_sfx_wav ljud.wav [rate]
 */
#include <stdio.h>
#include <stdlib.h>
#include "sfx.h"
#include "game.h"

static void put32(FILE *f, uint32_t v)
{
    fputc((int)(v & 255), f);
    fputc((int)(v >> 8 & 255), f);
    fputc((int)(v >> 16 & 255), f);
    fputc((int)(v >> 24 & 255), f);
}

static void put16(FILE *f, uint32_t v)
{
    fputc((int)(v & 255), f);
    fputc((int)(v >> 8 & 255), f);
}

int main(int argc, char **argv)
{
    int32_t rate = argc > 2 ? atoi(argv[2]) : SFX_HQ_RATE, n = 0, id, i, total = 0;
    int16_t *buf;
    FILE *f;
    if (argc < 2 || rate < 8000 || rate > 48000) {
        fprintf(stderr, "usage: %s out.wav [rate, 8000..48000]\n", argv[0]);
        return 2;
    }
    for (id = 0; id < SFX_COUNT; id++) total += sfx_length_at(id, rate) + rate / 2;
    buf = (int16_t *)malloc((size_t)total * sizeof *buf);
    if (!buf) return 1;
    for (id = 0; id < SFX_COUNT; id++) {
        int len = sfx_length_at(id, rate), peak = 0;
        double sum = 0;
        sfx_render16(id, rate, buf + n);
        for (i = 0; i < len; i++) {
            int v = abs(buf[n + i]);
            if (v > peak) peak = v;
            sum += (double)v * v;
        }
        printf("%2d: %4d ms, peak %5d, rms %7.1f\n", (int)id, len * 1000 / rate, peak, len ? __builtin_sqrt(sum / len) : 0.0);
        n += len;
        for (i = 0; i < rate / 2; i++) buf[n++] = 0;
    }
    f = fopen(argv[1], "wb");
    if (!f) return 1;
    fwrite("RIFF", 1, 4, f);
    put32(f, (uint32_t)(36 + n * 2));
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);
    put16(f, 1);
    put16(f, 1);
    put32(f, (uint32_t)rate);
    put32(f, (uint32_t)rate * 2);
    put16(f, 2);
    put16(f, 16);
    fwrite("data", 1, 4, f);
    put32(f, (uint32_t)n * 2);
    for (i = 0; i < n; i++) put16(f, (uint16_t)buf[i]);
    fclose(f);
    free(buf);
    return 0;
}

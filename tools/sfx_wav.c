/*
 * Writes every sound effect to a WAV file to listen to, half a second apart, and prints each
 * one's length and loudness.
 *
 *   ./build/msnt_sfx_wav ljud.wav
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
    static uint8_t buf[SFX_RATE * 30];
    int32_t n = 0, id, i;
    FILE *f;
    if (argc < 2) {
        fprintf(stderr, "usage: %s out.wav\n", argv[0]);
        return 2;
    }
    for (id = 0; id < SFX_COUNT; id++) {
        int len = sfx_length(id), peak = 0;
        double sum = 0;
        sfx_render(id, buf + n);
        for (i = 0; i < len; i++) {
            int v = abs(buf[n + i] - 128);
            if (v > peak) peak = v;
            sum += (double)v * v;
        }
        printf("%2d: %4d ms, peak %3d, rms %5.1f\n", (int)id, len * 1000 / SFX_RATE, peak, len ? __builtin_sqrt(sum / len) : 0.0);
        n += len;
        for (i = 0; i < SFX_RATE / 2; i++) buf[n++] = 128;
    }
    f = fopen(argv[1], "wb");
    if (!f) return 1;
    fwrite("RIFF", 1, 4, f);
    put32(f, (uint32_t)(36 + n));
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);
    put16(f, 1);
    put16(f, 1);
    put32(f, SFX_RATE);
    put32(f, SFX_RATE);
    put16(f, 1);
    put16(f, 8);
    fwrite("data", 1, 4, f);
    put32(f, (uint32_t)n);
    fwrite(buf, 1, (size_t)n, f);
    fclose(f);
    return 0;
}

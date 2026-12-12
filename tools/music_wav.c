/*
 * Writes the music to a WAV file to listen to: one round of the song where the found sounds
 * come in one by one (the music box, then the bell, the whistle and the cowbell, eight bars
 * each), then a round with everything, and one more with Näcken's fiddle as by the tarn.
 *
 *   ./build/msnt_music_wav musik.wav
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "music.h"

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
    static music_t m;
    static uint8_t buf[MUSIC_RATE * 260];
    int32_t len, n = 0, part;
    FILE *f;
    if (argc < 2) {
        fprintf(stderr, "usage: %s out.wav [jul]\n", argv[0]);
        return 2;
    }
    if (argc > 2 && strcmp(argv[2], "jul") == 0) music_set_jul(&m, 1); /* the Christmas night's music */
    music_init(&m);
    len = music_length();
    for (part = 0; part < 4; part++) {
        static const int32_t grows[4] = { 0, GIVES_BELL, GIVES_BELL | GIVES_COWBELL,
                                          GIVES_BELL | GIVES_COWBELL | GIVES_WHISTLE };
        music_set_found(&m, grows[part], 0);
        music_render(&m, buf + n, len / 4);
        n += len / 4;
    }
    music_render(&m, buf + n, len - n);
    n = len;
    music_render(&m, buf + n, len);
    n += len;
    music_set_fiddle(&m, 1, 0);
    music_render(&m, buf + n, len);
    n += len;
    f = fopen(argv[1], "wb");
    if (!f) return 1;
    fwrite("RIFF", 1, 4, f);
    put32(f, (uint32_t)(36 + n));
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);
    put16(f, 1); /* PCM */
    put16(f, 1); /* mono */
    put32(f, MUSIC_RATE);
    put32(f, MUSIC_RATE);
    put16(f, 1);
    put16(f, 8);
    fwrite("data", 1, 4, f);
    put32(f, (uint32_t)n);
    fwrite(buf, 1, (size_t)n, f);
    fclose(f);
    printf("%s: %.1f s\n", argv[1], n / (double)MUSIC_RATE);
    return 0;
}

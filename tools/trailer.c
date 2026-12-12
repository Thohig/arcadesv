/*
 * The trailer: plays a list of shots from the game with two computer players, draws every
 * frame as the game does (scene.c, 640 x 480 in 256 colours) and mixes the music and the
 * sound effects, so the trailer is the game itself and can be made again after any change.
 * The game is deterministic: the same build gives the same trailer.
 *
 * Writes into a folder:
 *   frames.bin  "MSNTVID1", width, height, frames per second and frame count (4 bytes each,
 *               little endian), then for each frame its palette (256 x RGB) and its pixels
 *   audio.wav   16-bit mono at 44.1 kHz
 * tools/trailer/encode.swift turns them into an MP4 (H.264 and AAC) with AVFoundation.
 *
 * Usage: msnt_trailer <folder> [kort] [stills]   (kort: the 15 s version; stills: also a PPM of
 *        every shot's middle frame)
 *
 * The shots follow the proposal of 2026-12-11: the quiet garden, the theft, a montage of the
 * regions while the music grows, the two players together, Maran's dream, the dawn, the gift and
 * the feast, and the title.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scene.h"
#include "strings.h"
#include "campaign.h"
#include "bot.h"
#include "music.h"
#include "sfx.h"
#include "font.h"
#include "titleshow.h"
#include "trailer_shots.h"

/* 25 frames a second for the Mac's pictures; the web's trailer (webb) is filmed at 50 */
static int FPS = TRAILER_FPS, STEPS_PER_FRAME = STEPS_PER_SECOND / TRAILER_FPS;
#define OUT_RATE 44100
#define MAX_FRAMES (50 * 90)
#define MAX_SAMPLES (SFX_RATE * 92) /* 90 s and a little */


static uint8_t pixels[SCREEN_W * SCREEN_H], frame[SCREEN_W * SCREEN_H], text_px[SCREEN_W * 40];
static int audio_only; /* webb: only the sound, for the web's pictures */
static game_state g;
static level_t level;
static scene_t sc;
static int jul; /* "jul": the Christmas night's snow and music (docs/PLAN_JUL.md) */
static music_t mus;
static bot_t bots[NUM_PLAYERS];
static int32_t mix[MAX_SAMPLES];
static int32_t sample_at; /* where this frame's sound starts, at SFX_RATE */
static uint8_t *sfx_data[SFX_COUNT];
static int sfx_len[SFX_COUNT];
static FILE *video;
static int frames_written;

static void put32(FILE *f, uint32_t v)
{
    fputc((int)(v & 255), f);
    fputc((int)(v >> 8 & 255), f);
    fputc((int)(v >> 16 & 255), f);
    fputc((int)(v >> 24 & 255), f);
}

/* the game's sounds this step, into the mix where this frame's sound is */
static void take_sounds(int step_in_frame)
{
    int i;
    for (i = 0; i < g.event_count; i++) {
        const game_event *e = &g.events[i];
        int32_t at, k;
        if (e->type != EV_SOUND || e->id < 0 || e->id >= SFX_COUNT) continue;
        if (!sfx_data[e->id]) {
            sfx_len[e->id] = sfx_length(e->id);
            sfx_data[e->id] = malloc((size_t)sfx_len[e->id]);
            sfx_render(e->id, sfx_data[e->id]);
        }
        at = sample_at + step_in_frame * SFX_RATE / STEPS_PER_SECOND;
        for (k = 0; k < sfx_len[e->id] && at + k < MAX_SAMPLES; k++) mix[at + k] += ((int32_t)sfx_data[e->id][k] - 128) * 2 / 3;
    }
}

/* Text in the main font, `scale` times as big, centred at y, white with a black edge. */
/* The captions on the Christmas night: the midsummer night is a Christmas night there. */
static const char *jul_caption(const char *t)
{
    static const char *const SWAP[][2] = {
        { "En midsommarnatt …", "En julnatt …" },
        { "En midsommarnatt försvann alla ljud …", "En julnatt försvann alla ljud …" },
        { "Skatorna snor blommor", "Skatorna snor julblommor" },
        { "Midsommarnattens tjuv", "Julnattens tjuv" },
    };
    size_t i;
    if (!jul || !t) return t;
    for (i = 0; i < sizeof SWAP / sizeof SWAP[0]; i++)
        if (strcmp(t, SWAP[i][0]) == 0) return SWAP[i][1];
    return t;
}

static void big_text(uint8_t *dst, int cy, const char *t, int scale)
{
    surface8 s;
    int w = s8_text_width(&FONT_MAIN, t), x, y, dx, dy, x0 = SCREEN_W / 2 - w * scale / 2;
    memset(text_px, 1, sizeof text_px);
    s8_init(&s, text_px, SCREEN_W, SCREEN_W, 40);
    s8_text(&s, &FONT_MAIN, 0, 4, t, 2);
    for (y = 0; y < 40; y++)
        for (x = 0; x < w && x < SCREEN_W; x++) {
            if (text_px[y * SCREEN_W + x] != 2) continue;
            for (dy = -1; dy <= scale; dy++)
                for (dx = -1; dx <= scale; dx++) { /* the edge first, then the letter over it */
                    int px = x0 + x * scale + dx, py = cy + (y - 4) * scale + dy;
                    if (px < 0 || px >= SCREEN_W || py < 0 || py >= SCREEN_H) continue;
                    if (dst[py * SCREEN_W + px] != 0) dst[py * SCREEN_W + px] = 255;
                }
        }
    for (y = 0; y < 40; y++)
        for (x = 0; x < w && x < SCREEN_W; x++) {
            if (text_px[y * SCREEN_W + x] != 2) continue;
            for (dy = 0; dy < scale; dy++)
                for (dx = 0; dx < scale; dx++) {
                    int px = x0 + x * scale + dx, py = cy + (y - 4) * scale + dy;
                    if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H) dst[py * SCREEN_W + px] = 0;
                }
        }
}

static void write_frame(const uint8_t *px)
{
    const rgb8 *pal = scene_palette();
    int i;
    if (audio_only) {
        frames_written++;
        return;
    }
    for (i = 0; i < 256; i++) {
        fputc(pal[i].r, video);
        fputc(pal[i].g, video);
        fputc(pal[i].b, video);
    }
    fwrite(px, 1, sizeof frame, video);
    frames_written++;
}

static void save_still(const char *dir, int n, const uint8_t *px)
{
    char path[1024];
    const rgb8 *pal = scene_palette();
    FILE *f;
    int x, y;
    snprintf(path, sizeof path, "%s/shot%02d.ppm", dir, n);
    f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
    for (y = 0; y < SCREEN_H; y++)
        for (x = 0; x < SCREEN_W; x++) {
            const rgb8 *c = &pal[px[y * SCREEN_W + x]];
            fputc(c->r, f);
            fputc(c->g, f);
            fputc(c->b, f);
        }
    fclose(f);
}

/* The level of shot sh, set up as the shot wants it (trailer_shots.c), and its music. */
static void start_shot(const trailer_shot_t *sh)
{
    int which = trailer_start(&g, &level, bots, sh);
    scene_init(&sc);
    scene_set_level(&sc, which);
    scene_init_level(&sc);
    sc.clean = 1;
    sc.jul = jul;
    scene_invalidate(&sc);
    music_set_found(&mus, sh->gives, 0);
    music_set_fiddle(&mus, (sh->gives & GIVES_FIDDLE) != 0, 0);
    music_set_voices(&mus, sh->special == S_FEAST || sh->special == S_TITLE ? 64 : 0, 0);
    if ((sh->special == S_DREAM) != mus.reverse) {
        mus.reverse = sh->special == S_DREAM;
        music_seek(&mus, mus.pos);
    }
}

static void write_wav(const char *dir)
{
    char path[1024];
    FILE *f;
    int32_t n = sample_at, out = (int32_t)((int64_t)n * OUT_RATE / SFX_RATE), i;
    snprintf(path, sizeof path, "%s/audio.wav", dir);
    f = fopen(path, "wb");
    if (!f) exit(1);
    fwrite("RIFF", 1, 4, f);
    put32(f, 36 + (uint32_t)out * 2);
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);
    put32(f, 1 | 1 << 16); /* PCM, mono */
    put32(f, OUT_RATE);
    put32(f, OUT_RATE * 2);
    put32(f, 2 | 16 << 16);
    fwrite("data", 1, 4, f);
    put32(f, (uint32_t)out * 2);
    for (i = 0; i < out; i++) {
        /* linear between the 11 kHz samples */
        int64_t p = (int64_t)i * SFX_RATE * 256 / OUT_RATE;
        int32_t k = (int32_t)(p >> 8), fr = (int32_t)(p & 255), a = mix[k], b = k + 1 < n ? mix[k + 1] : a;
        int32_t v = (a * (256 - fr) + b * fr) / 256 * 180;
        /* the end fades out over the last two seconds */
        if (i > out - OUT_RATE * 2) v = (int32_t)((int64_t)v * (out - i) / (OUT_RATE * 2));
        if (v > 32767) v = 32767;
        if (v < -32767) v = -32767;
        fputc(v & 255, f);
        fputc((v >> 8) & 255, f);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    char path[1024];
    surface8 surf;
    int stills = 0, s, f, i, total = 0, version = 0, shot_count;
    int32_t knock_ms = 0;
    static uint8_t chunk[SFX_RATE];
    if (argc < 2) {
        fprintf(stderr, "användning: msnt_trailer <mapp> [kort] [stills] [webb] [jul]\n");
        return 2;
    }
    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "stills") == 0) stills = 1;
        if (strcmp(argv[i], "kort") == 0) version = 1;
        if (strcmp(argv[i], "jul") == 0) jul = 1;
        if (strcmp(argv[i], "webb") == 0) { /* the web films a step a frame, and needs only the sound */
            audio_only = 1;
            FPS = STEPS_PER_SECOND;
            STEPS_PER_FRAME = 1;
        }
    }
    shot_count = trailer_count(version);
    for (s = 0; s < shot_count; s++) total += trailer_shot(version, s)->frames * FPS / TRAILER_FPS;
    snprintf(path, sizeof path, "%s/frames.bin", argv[1]);
    video = fopen(path, "wb");
    if (!video) {
        fprintf(stderr, "kan inte skriva %s\n", path);
        return 1;
    }
    fwrite("MSNTVID1", 1, 8, video);
    put32(video, SCREEN_W);
    put32(video, SCREEN_H);
    put32(video, FPS);
    put32(video, (uint32_t)total);
    s8_init(&surf, pixels, SCREEN_W, SCREEN_W, SCREEN_H);
    music_set_jul(&mus, jul);
    str_set_jul(jul);
    music_init(&mus);
    for (s = 0; s < shot_count; s++) {
        const trailer_shot_t *sh = trailer_shot(version, s);
        int frames = sh->frames * FPS / TRAILER_FPS;
        start_shot(sh);
        knock_ms = 12500; /* the title play, from a little before his knocks on the glass */
        for (f = 0; f < frames; f++) {
            int32_t next = (int32_t)((int64_t)(frames_written + 1) * SFX_RATE / FPS), n = next - sample_at;
            if (sh->special == S_KNOCK) {
                /* the play's own sounds; the Mac's picture is the garden as it lies */
                int32_t ids[8], n2 = title_show_sounds(knock_ms, knock_ms + 1000 / FPS, ids, 8), j;
                for (j = 0; j < n2; j++) {
                    g.event_count = 1;
                    g.events[0].type = EV_SOUND;
                    g.events[0].id = ids[j];
                    take_sounds(0);
                }
                g.event_count = 0;
                knock_ms += 1000 / FPS;
                if (f == 0) {
                    scene_update(&sc, 1000 / FPS);
                    scene_draw(&sc, &g, &surf, OVERLAY_NONE);
                }
                memcpy(frame, pixels, sizeof frame);
                if (sh->caption && f >= 12 * FPS / TRAILER_FPS && f < frames - 8 * FPS / TRAILER_FPS) {
                    surface8 band;
                    s8_init(&band, frame, SCREEN_W, SCREEN_W, SCREEN_H);
                    s8_rect(&band, 0, 400, SCREEN_W, 52, 255);
                    big_text(frame, 410, jul_caption(sh->caption), 2);
                }
            } else if (sh->special != S_TITLE) {
                for (i = 0; i < STEPS_PER_FRAME; i++) {
                    input_t in[NUM_PLAYERS];
                    int k;
                    for (k = 0; k < NUM_PLAYERS; k++)
                        in[k] = sh->special == S_STILL || sh->special == S_MARA ? 0 : bot_input(&bots[k], &g);
                    game_step(&g, in);
                    take_sounds(i);
                    scene_take_events(&sc, &g);
                }
                /* the finale: the tune on every instrument once the notes are given */
                if (sh->special == S_FINALE) music_set_found(&mus, g.kulle.phase >= KULLE_MELODY ? GIVES_ALL : 0, 0);
                scene_update(&sc, 1000 / FPS);
                scene_invalidate(&sc); /* every row, since nothing is kept between shots */
                scene_draw(&sc, &g, &surf, OVERLAY_NONE);
                memcpy(frame, pixels, sizeof frame);
                if (sh->caption && f >= 12 * FPS / TRAILER_FPS && f < frames - 8 * FPS / TRAILER_FPS) {
                    surface8 band;
                    s8_init(&band, frame, SCREEN_W, SCREEN_W, SCREEN_H);
                    s8_rect(&band, 0, 400, SCREEN_W, 52, 255);
                    big_text(frame, 410, jul_caption(sh->caption), 2);
                }
            } else {
                /* the title over the feast, still */
                if (f == 0) {
                    scene_update(&sc, 1000 / FPS);
                    scene_draw(&sc, &g, &surf, OVERLAY_NONE);
                }
                memcpy(frame, pixels, sizeof frame);
                for (i = 60 * SCREEN_W; i < 200 * SCREEN_W; i++) frame[i] = (i / SCREEN_W + i) % 2 ? 255 : frame[i];
                big_text(frame, 80, jul_caption("Midsommarnattens tjuv"), 3);
                big_text(frame, 140, "Ett plattformsspel för två", 2);
                if (f > 40 * FPS / TRAILER_FPS) big_text(frame, 168, "Mac OS 7–9 och webbläsaren · thohig.github.io/arcadesv", 1);
            }
            write_frame(frame);
            /* the music for this frame, and the frame's sounds already in the mix */
            music_render(&mus, chunk, n);
            for (i = 0; i < n && sample_at + i < MAX_SAMPLES; i++) mix[sample_at + i] += (int32_t)chunk[i] - 128;
            sample_at = next;
            if (stills && f == frames / 2) save_still(argv[1], s, frame);
        }
        fprintf(stderr, "klipp %d: bana %02x, %d bilder\n", s, (unsigned)sh->id, sh->frames);
    }
    if (video) fclose(video);
    write_wav(argv[1]);
    printf("%d bilder (%d s) i %s\n", frames_written, frames_written / FPS, argv[1]);
    return 0;
}

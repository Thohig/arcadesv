/*
 * The film of the whole game in the Mac's pictures: the title, the book answered with the keys,
 * and the whole chase played by the computer (platform/common/film.h) to the end screen, drawn
 * as the Mac and the SDL shell draw it (scene.c, 640 x 480 in 256 colours) and heard as they
 * play it (music.c, sfx.c). One picture a game step, 50 a second. The game is deterministic:
 * the web's film (tools/film/game.mjs) plays the same chase from the same seed.
 *
 * The pictures go to stdout, each a 4-byte little-endian length and an 8-bit BMP, for
 * tools/film/encode_stream.swift. Into a folder it writes:
 *   film.wav   the whole film's sound, 16-bit mono at 44.1 kHz
 *   jakt.wav   the same from the chase's first step on (for the web's film)
 *   film.txt   the pictures, where the chase starts, and a line at every page and level
 *
 * Usage: msnt_film_mac <folder> [max pictures] | encode_stream film.mp4 50 hevc 12 3 nearest
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "campaign.h"
#include "render8.h"
#include "scene.h"
#include "menu.h"
#include "strings.h"
#include "records.h"
#include "sfx.h"
#include "music.h"
#include "film.h"

#define FPS 50
#define RATE SFX_HQ_RATE
#define PER_FRAME (RATE / FPS)
#define MAX_PLAYING 6
#define MAX_FRAMES (FPS * 60 * 40)

/* the Mac's key codes (platform/mac/main.c), for the key card */
enum { K_A = 0x00, K_S = 0x01, K_D = 0x02, K_W = 0x0D, K_E = 0x0E, K_RETURN = 0x24, K_LEFT = 0x7B, K_RIGHT = 0x7C, K_DOWN = 0x7D, K_UP = 0x7E };
static const int DEFAULT_KEYS[2][KA_COUNT] = {
    { K_A, K_D, K_W, K_S, K_E },
    { K_LEFT, K_RIGHT, K_UP, K_DOWN, K_RETURN },
};
static const char *key_name(int code)
{
    switch (code) {
    case K_A: return "A";
    case K_S: return "S";
    case K_D: return "D";
    case K_W: return "W";
    case K_E: return "E";
    case K_RETURN: return "Enter";
    case K_LEFT: return "←";
    case K_RIGHT: return "→";
    case K_DOWN: return "↓";
    case K_UP: return "↑";
    default: return "?";
    }
}

static struct {
    uint8_t pixels[SCREEN_W * SCREEN_H];
    surface8 surface;
    campaign_t camp;
    scene_t scene;
    scene_overlay overlay;
    menu_t menu;
    records_t records;
    film_t film;
    int filming; /* the chase is played */
    long frame;
    long chase_frame; /* the picture of the chase's first step */
    FILE *log;
} G;

static struct {
    music_t music;
    uint8_t mchunk[256];
    int32_t mpos, mlen, mprev;
    int16_t *sfx[SFX_COUNT];
    int sfx_len[SFX_COUNT];
    sfx_gate gate;
    struct { int id; uint32_t pos, step; int32_t gain; } playing[MAX_PLAYING];
    int16_t *out;
    long n;
} A;

static void play_sfx(int id)
{
    int i, slot = 0;
    int32_t rate, gain;
    if (id < 0 || id >= SFX_COUNT || !A.sfx[id]) return;
    gain = sfx_gate_play(&A.gate, id, (uint32_t)(G.frame * 1000 / FPS), &rate);
    if (!gain) return;
    for (i = 0; i < MAX_PLAYING; i++) {
        if (A.playing[i].id < 0) { slot = i; break; }
        if (A.playing[i].pos > A.playing[slot].pos) slot = i;
    }
    A.playing[slot].id = id;
    A.playing[slot].pos = 0;
    A.playing[slot].step = (uint32_t)rate;
    A.playing[slot].gain = gain;
}

static int in_level(void) { return G.camp.mode == CAMP_PLAY || G.camp.mode == CAMP_DAWN || G.camp.mode == CAMP_LOST || G.camp.mode == CAMP_OUT || G.camp.mode == CAMP_BONUS; }

/* one picture's sound, as platform/sdl/main.c's audio_pump makes it */
static void audio_frame(int running)
{
    const uint32_t mstep = (uint32_t)(((uint64_t)MUSIC_RATE << 16) / RATE);
    int32_t mix[PER_FRAME];
    int i, k;
    A.music.paused = G.overlay == OVERLAY_PAUSE && in_level();
    for (i = 0; i < PER_FRAME; i++) {
        int32_t at = A.mpos >> 16, fr = A.mpos & 0xFFFF, a, b;
        while (at >= A.mlen) {
            if (A.mlen) A.mprev = (A.mchunk[A.mlen - 1] - 128) * 256;
            A.mpos -= A.mlen << 16;
            at -= A.mlen;
            music_set_mode(&A.music, G.menu.music);
            music_set_jul(&A.music, str_jul());
            music_track(&A.music, &G.camp, running, (int32_t)((int64_t)i * MUSIC_RATE / RATE));
            music_render(&A.music, A.mchunk, sizeof A.mchunk);
            A.mlen = (int32_t)sizeof A.mchunk;
        }
        a = at ? (A.mchunk[at - 1] - 128) * 256 : A.mprev;
        b = (A.mchunk[at] - 128) * 256;
        mix[i] = a + (int32_t)(((int64_t)(b - a) * fr) >> 16);
        A.mpos += (int32_t)mstep;
    }
    for (k = 0; k < MAX_PLAYING; k++) {
        int id = A.playing[k].id;
        const int16_t *d;
        uint32_t end;
        if (id < 0) continue;
        d = A.sfx[id];
        end = (uint32_t)(A.sfx_len[id] - 1) << 16;
        for (i = 0; i < PER_FRAME && A.playing[k].pos < end; i++) {
            uint32_t p = A.playing[k].pos, at = p >> 16;
            int32_t v = d[at] + (int32_t)(((int64_t)(d[at + 1] - d[at]) * (int32_t)(p & 0xFFFF)) >> 16);
            mix[i] += v * A.playing[k].gain >> 8;
            A.playing[k].pos += A.playing[k].step;
        }
        if (A.playing[k].pos >= end) A.playing[k].id = -1;
    }
    for (i = 0; i < PER_FRAME && A.n < (long)MAX_FRAMES * PER_FRAME; i++) {
        int32_t v = mix[i];
        A.out[A.n++] = (int16_t)(v < -32767 ? -32767 : v > 32767 ? 32767 : v);
    }
}

static void put32(FILE *f, uint32_t v)
{
    fputc((int)(v & 255), f);
    fputc((int)(v >> 8 & 255), f);
    fputc((int)(v >> 16 & 255), f);
    fputc((int)(v >> 24 & 255), f);
}

static void write_wav(const char *path, const int16_t *s, long n)
{
    FILE *f = fopen(path, "wb");
    long i;
    if (!f) { fprintf(stderr, "kan inte skriva %s\n", path); exit(1); }
    fwrite("RIFF", 1, 4, f);
    put32(f, 36 + (uint32_t)n * 2);
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);
    put32(f, 1 | 1 << 16);
    put32(f, RATE);
    put32(f, RATE * 2);
    put32(f, 2 | 16 << 16);
    fwrite("data", 1, 4, f);
    put32(f, (uint32_t)n * 2);
    for (i = 0; i < n; i++) { fputc(s[i] & 255, f); fputc((s[i] >> 8) & 255, f); }
    fclose(f);
}

/* the picture as an 8-bit BMP, its length first */
static void write_picture(void)
{
    static uint8_t bmp[54 + 1024 + SCREEN_W * SCREEN_H];
    const rgb8 *pal = scene_palette();
    uint32_t size = sizeof bmp;
    uint8_t *h = bmp;
    int i, y;
    memset(bmp, 0, 54);
    h[0] = 'B'; h[1] = 'M';
#define P32(at, v) (h[at] = (uint8_t)((v) & 255), h[at + 1] = (uint8_t)((v) >> 8 & 255), h[at + 2] = (uint8_t)((v) >> 16 & 255), h[at + 3] = (uint8_t)((v) >> 24 & 255))
    P32(2, size);
    P32(10, 54 + 1024);
    P32(14, 40);
    P32(18, SCREEN_W);
    P32(22, SCREEN_H);
    h[26] = 1; h[28] = 8;
    P32(34, SCREEN_W * SCREEN_H);
    P32(46, 256);
    for (i = 0; i < 256; i++) {
        h[54 + i * 4] = pal[i].b;
        h[54 + i * 4 + 1] = pal[i].g;
        h[54 + i * 4 + 2] = pal[i].r;
    }
    for (y = 0; y < SCREEN_H; y++) memcpy(bmp + 54 + 1024 + (size_t)y * SCREEN_W, G.pixels + (size_t)(SCREEN_H - 1 - y) * SCREEN_W, SCREEN_W);
    fputc((int)(size & 255), stdout);
    fputc((int)(size >> 8 & 255), stdout);
    fputc((int)(size >> 16 & 255), stdout);
    fputc((int)(size >> 24 & 255), stdout);
    fwrite(bmp, 1, size, stdout);
}

static void open_menu(int screen)
{
    G.menu.can_continue = 0;
    G.menu.bonus_open = 0;
    G.menu.saved_region = 1;
    G.menu.book_friends = 1 << BOOK_FRIEND_INVITE | 1 << BOOK_FRIEND_CODE | 1 << BOOK_FRIEND_NEAR;
    G.menu.in_level = G.camp.mode == CAMP_PLAY;
    G.menu.low_detail = G.scene.low_detail;
    G.menu.rec_lines = 0;
    if (screen == MENU_PAUSE) records_to_menu(&G.records, &G.camp, &G.menu);
    menu_open(&G.menu, screen);
    G.overlay = screen == MENU_TITLE || screen == MENU_SPLASH || screen == MENU_END ? OVERLAY_TITLE : OVERLAY_PAUSE;
}

static void start(void)
{
    campaign_new(&G.camp, 1); /* the web's film plays seed 1 too */
    campaign_set_pair(&G.camp, PAIR_ALL); /* as the web: all three, always */
    campaign_set_easy(&G.camp, G.menu.easy);
    film_init(&G.film);
    G.filming = 1;
    G.menu.screen = MENU_CLOSED;
    G.overlay = OVERLAY_NONE;
}

static void choose(int item)
{
    if (item == MI_NEW || item == MI_CONTINUE) start();
}

static void frame(void)
{
    int running = G.overlay == OVERLAY_NONE;
    if (running && G.filming && G.camp.mode != CAMP_OVER) {
        input_t in[NUM_PLAYERS];
        int was = in_level(), i, mode = G.camp.mode, page = G.camp.page, level = campaign_scene_level(&G.camp);
        if (G.chase_frame < 0) G.chase_frame = G.frame;
        film_inputs(&G.film, &G.camp, in);
        campaign_step(&G.camp, in);
        records_after_step(&G.records, &G.camp, &G.scene);
        if (in_level()) {
            if (!was) scene_init_level(&G.scene);
            scene_take_events(&G.scene, &G.camp.game);
            for (i = 0; i < G.camp.game.event_count; i++)
                if (G.camp.game.events[i].type == EV_SOUND && !(G.camp.game.events[i].arg == HELP_PIP && G.menu.help_off))
                    play_sfx(G.camp.game.events[i].id);
        }
        if (G.camp.mode != mode || G.camp.page != page || campaign_scene_level(&G.camp) != level)
            fprintf(G.log, "bild %ld steg %d: läge %d sida %d bana %d (sparad %d)\n", G.frame, (int)G.film.steps, (int)G.camp.mode,
                    (int)G.camp.page, campaign_scene_level(&G.camp), (int)G.camp.progress.level);
        if (G.camp.mode == CAMP_OVER) {
            fprintf(G.log, "slutet vid bild %ld, steg %d, hash %08x\n", G.frame, (int)G.film.steps, (unsigned)game_hash(&G.camp.game));
            G.menu.end_sounds = (int)G.camp.progress.sounds;
            G.menu.end_voices = (int)G.camp.progress.voices;
            open_menu(MENU_END);
        }
    }
    scene_update(&G.scene, 1000 / FPS);
    audio_frame(running);
    scene_set_level(&G.scene, G.overlay == OVERLAY_TITLE ? scene_title_level(G.menu.screen == MENU_END) : campaign_scene_level(&G.camp));
    if (G.overlay == OVERLAY_TITLE) scene_draw_page(&G.scene, &G.surface, -1, G.overlay);
    else if (G.camp.mode == CAMP_PAGE) scene_draw_page(&G.scene, &G.surface, G.camp.page, G.overlay);
    else {
        scene_set_lanterns(&G.scene, G.camp.level.check_count, G.camp.level.check_x, G.camp.check_next);
        scene_draw(&G.scene, &G.camp.game, &G.surface, G.overlay);
    }
    {
        int i;
        for (i = 0; i < G.scene.title_sfx_n; i++) play_sfx(G.scene.title_sfx[i]);
        G.scene.title_sfx_n = 0;
    }
    write_picture();
    G.frame++;
}

static void hold(double seconds)
{
    long n = (long)(seconds * FPS);
    while (n-- > 0) frame();
}

static void key(int k, double after)
{
    int item = menu_key(&G.menu, k);
    frame();
    frame();
    choose(item);
    hold(after);
}

/* the book's row for menu item `it`, then ← → until done() says the answer is there */
static int row_of(int it)
{
    int i;
    for (i = 0; i < G.menu.count; i++)
        if (G.menu.items[i] == it) return i;
    return -1;
}
/* the first time the book's rows are blank until answered */
static int asked(int it)
{
    /* menu.c's own word for it: a blank row is labelled STR_BOOK_BLANK */
    return G.menu.book_known || strcmp(menu_label(&G.menu, it), str_get(STR_BOOK_BLANK)) != 0;
}
static void answer(int it, int (*done)(void))
{
    int at = row_of(it), n = 0;
    if (at < 0) { fprintf(G.log, "ingen rad %d i boken\n", it); return; }
    while (G.menu.sel != at) key(G.menu.sel < at ? MK_DOWN : MK_UP, 0.35);
    while ((!asked(it) || !done()) && n++ < 8) key(MK_RIGHT, 0.6);
    if (!asked(it) || !done()) fprintf(G.log, "boken: rad %d blev inte som den skulle\n", it);
    hold(0.8);
}
static int pair_ok(void) { return G.menu.pair == PAIR_ALL; } /* (start() plays all three, as the web) */
static int two_ok(void) { return G.menu.book_how == BOOK_HOW_TWO; }
static int brave_ok(void) { return G.menu.easy == 0; }
static int help_ok(void) { return G.menu.help_off == 0; }

int main(int argc, char **argv)
{
    char path[1024];
    long limit = argc > 2 ? atol(argv[2]) : MAX_FRAMES, i;
    if (argc < 2) {
        fprintf(stderr, "användning: msnt_film_mac <mapp> [antal bilder] | encode_stream film.mp4 50 hevc 12 3 nearest\n");
        return 2;
    }
    if (limit > MAX_FRAMES) limit = MAX_FRAMES;
    snprintf(path, sizeof path, "%s/film.txt", argv[1]);
    G.log = fopen(path, "w");
    if (!G.log) { fprintf(stderr, "kan inte skriva %s\n", path); return 1; }
    setvbuf(G.log, NULL, _IOLBF, 0);
    A.out = (int16_t *)malloc(sizeof(int16_t) * (size_t)MAX_FRAMES * PER_FRAME);
    for (i = 0; i < SFX_COUNT; i++) {
        A.sfx_len[i] = sfx_length_at((int)i, RATE);
        A.sfx[i] = (int16_t *)malloc(((size_t)A.sfx_len[i] + 1) * sizeof(int16_t));
        sfx_render16((int)i, RATE, A.sfx[i]);
    }
    for (i = 0; i < MAX_PLAYING; i++) A.playing[i].id = -1;
    sfx_gate_init(&A.gate, 0x5eed);
    music_init(&A.music);

    s8_init(&G.surface, G.pixels, SCREEN_W, SCREEN_W, SCREEN_H);
    scene_init(&G.scene);
    G.scene.menu = &G.menu;
    G.menu.sound = 1;
    G.menu.music = MUSIC_SOMETIMES;
    G.menu.key_name = key_name;
    G.menu.can_quit = 1;
    G.menu.jul_season = 0; /* a midsummer night, as in the web's film */
    menu_set_default_keys(&G.menu, DEFAULT_KEYS);
    str_set_jul(0);
    G.chase_frame = -1;
    open_menu(MENU_SPLASH);

    /* the title and the book, as tools/film/game.mjs does on the web */
    hold(14);
    key(MK_OK, 2);
    key(MK_OK, 2.5);
    answer(MI_PAIR, pair_ok);
    answer(MI_BOOK_HOW, two_ok);
    answer(MI_EASY, brave_ok);
    answer(MI_HELPER, help_ok);
    {
        int at = row_of(MI_KEYS);
        if (at >= 0) {
            while (G.menu.sel != at) key(G.menu.sel < at ? MK_DOWN : MK_UP, 0.35);
            hold(0.8);
            key(MK_OK, 4);
            key(MK_BACK, 1.5);
        }
    }
    {
        int at = row_of(MI_BOOK_TURN);
        while (at >= 0 && G.menu.sel != at) key(G.menu.sel < at ? MK_DOWN : MK_UP, 0.35);
    }
    hold(1.5);
    key(MK_OK, 0);
    fprintf(G.log, "jakten börjar vid bild %ld\n", G.frame);

    /* the chase, to the end screen and 25 s of it */
    {
        long end_at = -1;
        while (G.frame < limit) {
            frame();
            if (end_at < 0 && G.camp.mode == CAMP_OVER) end_at = G.frame;
            if (end_at >= 0 && G.frame - end_at > 25 * FPS) break;
        }
    }
    fflush(stdout);
    fprintf(G.log, "%ld bilder; första steget i bild %ld\n", G.frame, G.chase_frame);
    snprintf(path, sizeof path, "%s/film.wav", argv[1]);
    write_wav(path, A.out, A.n);
    if (G.chase_frame >= 0) {
        snprintf(path, sizeof path, "%s/jakt.wav", argv[1]);
        write_wav(path, A.out + G.chase_frame * PER_FRAME, A.n - G.chase_frame * PER_FRAME);
    }
    fprintf(stderr, "%ld bilder (%.1f min), jakten från bild %ld\n", G.frame, G.frame / (double)FPS / 60, G.chase_frame);
    fclose(G.log);
    return 0;
}

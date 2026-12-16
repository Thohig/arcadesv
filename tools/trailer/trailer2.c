/*
 * The second trailer, "Midsommarnattens tjuv – Välj två" (docs/planer/PLAN_TRAILER2.md). Its game shots
 * are platform/common/trailer2_shots.c (version 2 of trailer_shots.h); the Blender scenes, the
 * captions and the cut are tools/trailer/compose.swift's, after tools/trailer/klipp.txt.
 *
 *   msnt_trailer2 sok [steps]      plays every level with every pair and prints where something
 *                                  worth a shot happens (the shots are picked from that)
 *   msnt_trailer2 spar <bana> <par> <från> <till>
 *                                  where the two are every 10 steps (bana in hex, e.g. 41)
 *   msnt_trailer2 lista [version]  the shots (version 2, or 3 for "Papperteatern"): number, frames
 *                                  at 50 a second, level, caption
 *   msnt_trailer2 ljud <klipp.txt> <out.wav>
 *                                  the whole trailer's sound, 16-bit mono 44.1 kHz: the music
 *                                  as the cut wants it and the game's sounds of every game shot.
 *                                  Also the third trailer's (klipp3.txt, "version 3" and "jul")
 *   msnt_trailer2 bilder <shot> <every> <dir>   every n-th of those pictures as BMP files, to look at
 *   msnt_trailer2 mac <shot>
 *                                  the Mac's pictures of one shot, 50 a second, to stdout for
 *                                  tools/film/encode_stream.swift (a 4-byte length and a BMP each)
 *
 * A game shot here is played a step a picture at 50 a second, as the web films it, so the web's
 * picture n and the Mac's picture n show the same step.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "campaign.h"
#include "strings.h"
#include "bot.h"
#include "scene.h"
#include "render8.h"
#include "music.h"
#include "music_hq.h"
#include "sfx.h"
#include "trailer_shots.h"

#define FPS 50 /* a picture a game step */
#define OUT_RATE 44100

static game_state g;
static level_t level;
static bot_t bots[NUM_PLAYERS];

static const char *const PAIR_NAME[PAIR_COUNT] = { "Lasse+Majken", "Lasse+Stina", "Majken+Stina" };

/* ---------- sok: where in the levels something happens ---------- */

static int near_fence(const game_state *s, fx x)
{
    int i;
    for (i = 0; i < s->gate_count; i++)
        if (s->gates[i].fence && x > FX(s->gates[i].x - 50) && x < FX(s->gates[i].x + 50)) return 1;
    return 0;
}

static void search(int max_steps)
{
    int pair, k, i, step, p;
    for (pair = 0; pair < PAIR_COUNT; pair++)
        for (k = 0; k < LEVEL_COUNT; k++) {
            carry_t carry;
            int32_t riding[NUM_PLAYERS] = { 0 }, slide[NUM_PLAYERS] = { 0 }, crawlf[NUM_PLAYERS] = { 0 };
            int32_t holder[MAX_STONES], trap[MAX_TRAPS], wisp[MAX_CREATURES], ending = 0, escaped = 0;
            if (level_load(&level, LEVELS[k].data, *LEVELS[k].size) != 0) continue;
            memset(&carry, 0, sizeof carry);
            carry.pair = pair;
            game_init_carry(&g, &level, 11, &carry);
            for (i = 0; i < g.player_count; i++) bot_init(&bots[i], &BOT_EXPERIENCED, i, 5 + i);
            for (i = 0; i < MAX_STONES; i++) holder[i] = -1;
            for (i = 0; i < MAX_TRAPS; i++) trap[i] = 0;
            for (i = 0; i < MAX_CREATURES; i++) wisp[i] = 0;
            printf("== %s bana %02x (%d) kind %d\n", PAIR_NAME[pair], (unsigned)LEVELS[k].id, k, level.kind);
            for (i = 0; i < MAX_CREATURES; i++)
                if (g.creatures[i].active && (g.creatures[i].type == CREATURE_WISP || g.creatures[i].type == CREATURE_MAGPIE))
                    printf("  väsen %d sort %d x%d\n", i, g.creatures[i].type, FX_INT(g.creatures[i].x));
            for (step = 0; step < max_steps; step++) {
                input_t in[NUM_PLAYERS];
                int done = 0;
                for (p = 0; p < g.player_count; p++) in[p] = bot_input(&bots[p], &g);
                game_step(&g, in);
#define SAY(...) do { printf("  %5d x%5d ", step, FX_INT(g.players[0].b.x)); printf(__VA_ARGS__); printf("\n"); } while (0)
                for (i = 0; i < g.event_count; i++) {
                    const game_event *e = &g.events[i];
                    if (e->type == EV_CLEAR || e->type == EV_LOST || e->type == EV_DAWN) done = 1;
                    if (e->type == EV_TEXT && (e->id == STR_STINA_CALL || e->id == STR_MAGPIE_TIP || e->id == STR_MAGPIE_STOLE ||
                                               e->id == STR_MAGPIE_DROP || e->id == STR_FENCE_OPEN || e->id == STR_ESCAPED))
                        SAY("text %d \"%s\"", e->id, str_get_for((string_id)e->id, pair, 0));
                    if (e->type == EV_SOUND && (e->id == SFX_SHOOT || e->id == SFX_THROW || e->id == SFX_SLIDE || e->id == SFX_POUND ||
                                                e->id == SFX_BLOW || e->id == SFX_WHISTLE || e->id == SFX_STUN || e->id == SFX_WATCH))
                        SAY("ljud %d av %d", e->id, e->arg);
                }
                for (p = 0; p < g.player_count; p++) {
                    const player_t *pl = &g.players[p];
                    int cf = (pl->crawl > 0 || pl->slide > 0) && near_fence(&g, pl->b.x);
                    if (pl->riding && !riding[p]) SAY("axlar: spelare %d sätter sig", p);
                    if (pl->slide && !slide[p]) SAY("glid: spelare %d", p);
                    if (cf && !crawlf[p]) SAY("under gärdesgård: spelare %d (%s)", p, pl->slide ? "glider" : "kryper");
                    riding[p] = pl->riding;
                    slide[p] = pl->slide;
                    crawlf[p] = cf;
                }
                for (i = 0; i < g.stone_count; i++) {
                    if (g.stones[i].holder != holder[i])
                        SAY("sten %d: %s %d", i, g.stones[i].holder >= 0 ? "lyfts av" : "släpps av", g.stones[i].holder >= 0 ? g.stones[i].holder : holder[i]);
                    holder[i] = g.stones[i].holder;
                }
                for (i = 0; i < g.trap_count; i++) {
                    if (g.trap_state[i] != trap[i]) SAY("fälla %d (sort %d) x%d: %d -> %d", i, g.trap_kind[i], g.trap_x[i], trap[i], g.trap_state[i]);
                    trap[i] = g.trap_state[i];
                }
                for (i = 0; i < MAX_CREATURES; i++) {
                    const creature_t *c = &g.creatures[i];
                    int sleeping = c->active && c->type == CREATURE_WISP && c->stun > 0 && c->stun_kind == STUN_SLEEP;
                    if (sleeping && !wisp[i]) SAY("irrbloss %d somnar x%d", i, FX_INT(c->x));
                    wisp[i] = sleeping;
                }
                if (g.moss.ending != ending) SAY("Mosslurven: slut %d -> %d", ending, g.moss.ending);
                if (g.moss.escaped && !escaped) SAY("Mosslurven smiter");
                ending = g.moss.ending;
                escaped = g.moss.escaped;
                if (done) {
                    SAY("slut");
                    break;
                }
            }
        }
}

/* ---------- spar: where the two are, step by step, in one level for one pair ---------- */

static void track(int32_t id, int pair, int from, int to)
{
    carry_t carry;
    int i, step, k = trailer_level_index(id);
    if (level_load(&level, LEVELS[k].data, *LEVELS[k].size) != 0) exit(1);
    memset(&carry, 0, sizeof carry);
    carry.pair = pair;
    game_init_carry(&g, &level, 11, &carry);
    for (i = 0; i < g.player_count; i++) bot_init(&bots[i], &BOT_EXPERIENCED, i, 5 + i);
    for (step = 0; step < to; step++) {
        input_t in[NUM_PLAYERS];
        for (i = 0; i < g.player_count; i++) in[i] = bot_input(&bots[i], &g);
        game_step(&g, in);
        if (step >= from && step % 10 == 0)
            printf("%5d tick %5d  0: x%5d y%4d %s%s  1: x%5d y%4d %s%s  moss x%5d\n", step, g.tick,
                   FX_INT(g.players[0].b.x), FX_INT(g.players[0].b.y), g.players[0].b.ground ? "mark" : "luft", g.players[0].riding ? " axlar" : "",
                   FX_INT(g.players[1].b.x), FX_INT(g.players[1].b.y), g.players[1].b.ground ? "mark" : "luft", g.players[1].riding ? " axlar" : "",
                   FX_INT(g.moss.b.x));
    }
}

/* ---------- the cut (tools/trailer/klipp.txt), read the same way as compose.swift reads it ---------- */

#define MAX_SEGS 64
#define MAX_MUSIC 64
enum { SEG_BLENDER, SEG_GAME, SEG_SPLIT, SEG_BLACK };
typedef struct {
    int kind, shot;
    double secs, from;
} seg_t;
typedef struct {
    double at, volume;
    char mode[16];
    int restart;
} music_cue_t;
static seg_t segs[MAX_SEGS];
/* the shots' version (trailer_shots.h): 2, or what the cut's line "version <n>" says; the
   cut's line "jul" gives the Christmas night's instruments (the third trailer, klipp3.txt) */
static int version = 2, jul_music;
/* the cut's line "nymusik": the web's music (music_hq.c, PLAN_LJUD.md) in stereo instead of the Mac's */
static int hq_music;
static music_cue_t cues[MAX_MUSIC];
static int seg_count, cue_count;

static void read_cut(const char *path)
{
    char line[512];
    FILE *f = fopen(path, "r");
    int n = 0;
    if (!f) {
        fprintf(stderr, "kan inte läsa %s\n", path);
        exit(1);
    }
    while (fgets(line, sizeof line, f)) {
        char word[32], arg[64];
        n++;
        if (sscanf(line, "%31s", word) != 1 || word[0] == '#') continue;
        if (strcmp(word, "version") == 0) {
            version = atoi(line + strlen("version"));
            continue;
        }
        if (strcmp(word, "jul") == 0) {
            jul_music = 1;
            continue;
        }
        if (strcmp(word, "nymusik") == 0) {
            hq_music = 1;
            continue;
        }
        /* spel3d, djup and svep (the third trailer) are game shots as far as the sound goes, and a
           text card (textkort, its rad and fotnot lines ignored) is a black one */
        if (strcmp(word, "blender") == 0 || strcmp(word, "spel") == 0 || strcmp(word, "delad") == 0 || strcmp(word, "svart") == 0 ||
            strcmp(word, "spel3d") == 0 || strcmp(word, "djup") == 0 || strcmp(word, "svep") == 0 ||
            strcmp(word, "textkort") == 0) {
            seg_t *sg = &segs[seg_count];
            char *from;
            if (seg_count >= MAX_SEGS) exit(1);
            memset(sg, 0, sizeof *sg);
            sg->kind = strcmp(word, "blender") == 0 ? SEG_BLENDER : strcmp(word, "delad") == 0 ? SEG_SPLIT : strcmp(word, "svart") == 0 || strcmp(word, "textkort") == 0 ? SEG_BLACK : SEG_GAME;
            if (sg->kind == SEG_BLACK ? sscanf(line, "%*s %lf", &sg->secs) != 1 : sscanf(line, "%*s %63s %lf", arg, &sg->secs) != 2) {
                fprintf(stderr, "%s:%d: kan inte läsa raden\n", path, n);
                exit(1);
            }
            if (sg->kind == SEG_GAME || sg->kind == SEG_SPLIT) {
                const trailer_shot_t *sh;
                sg->shot = atoi(arg);
                if ((from = strstr(line, " från ")) != 0) sg->from = atof(from + strlen(" från "));
                sh = trailer_shot(version, sg->shot);
                if (!sh || (sg->from + sg->secs) * FPS > sh->frames * FPS / TRAILER_FPS + 0.5) {
                    fprintf(stderr, "%s:%d: klipp %d är för kort (%.2f s behövs)\n", path, n, sg->shot, sg->from + sg->secs);
                    exit(1);
                }
            }
            seg_count++;
        } else if (strcmp(word, "musik") == 0) {
            music_cue_t *c = &cues[cue_count];
            if (cue_count >= MAX_MUSIC) exit(1);
            memset(c, 0, sizeof *c);
            c->volume = 1;
            if (sscanf(line, "%*s %lf %15s %lf", &c->at, c->mode, &c->volume) < 2) {
                fprintf(stderr, "%s:%d: kan inte läsa raden\n", path, n);
                exit(1);
            }
            c->restart = strstr(line, "början") != 0;
            cue_count++;
        }
    }
    fclose(f);
}

static double cut_length(void)
{
    double t = 0;
    int i;
    for (i = 0; i < seg_count; i++) t += segs[i].secs;
    return t;
}

/* ---------- ljud: the whole trailer's sound ---------- */

static int32_t *mix;
static int32_t mix_len;
static uint8_t *sfx_data[SFX_COUNT];
static int sfx_len[SFX_COUNT];

static void add_sounds(const game_state *s, int32_t at)
{
    int i, k;
    for (i = 0; i < s->event_count; i++) {
        const game_event *e = &s->events[i];
        if (e->type != EV_SOUND || e->id < 0 || e->id >= SFX_COUNT) continue;
        if (!sfx_data[e->id]) {
            sfx_len[e->id] = sfx_length(e->id);
            sfx_data[e->id] = malloc((size_t)sfx_len[e->id]);
            sfx_render(e->id, sfx_data[e->id]);
        }
        for (k = 0; k < sfx_len[e->id] && at + k < mix_len; k++) mix[at + k] += ((int32_t)sfx_data[e->id][k] - 128) * 2 / 3;
    }
}

/* a game shot's own sounds, from `from` seconds into it for `secs`, at sample `at` */
static void shot_sounds(int shot, double from, double secs, int32_t at)
{
    const trailer_shot_t *sh = trailer_shot(version, shot);
    int skip = (int)(from * FPS + 0.5), steps = (int)(secs * FPS + 0.5), f;
    trailer_start(&g, &level, bots, sh);
    for (f = 0; f < skip + steps; f++) {
        input_t in[NUM_PLAYERS];
        if (sh->special == S_TITLE || sh->special == S_KNOCK) break;
        trailer_inputs(bots, &g, sh, in);
        game_step(&g, in);
        if (f >= skip) add_sounds(&g, at + (int32_t)((int64_t)(f - skip) * SFX_RATE / FPS));
    }
}

static void put32(FILE *f, uint32_t v);

static void make_sound(const char *cut, const char *out_path)
{
    static music_t mus;
    static music_hq hq;
    static campaign_t camp; /* the music's place: not in a level, so the family's tune (HQ_VISA) */
    static uint8_t chunk[SFX_RATE];
    float *hq_mix = 0;
    int32_t hq_at = 0;
    double t0 = 0, volume = 1, target = 1;
    int32_t frames, f, i, out, at = 0;
    int cue = 0;
    FILE *o;
    read_cut(cut);
    frames = (int32_t)(cut_length() * FPS + 0.5);
    mix_len = (int32_t)((int64_t)frames * SFX_RATE / FPS) + SFX_RATE;
    mix = calloc((size_t)mix_len, sizeof *mix);
    /* the game shots' sounds where they are cut in */
    for (i = 0; i < seg_count; i++) {
        if (segs[i].kind == SEG_GAME || segs[i].kind == SEG_SPLIT)
            shot_sounds(segs[i].shot, segs[i].from, segs[i].secs, (int32_t)(t0 * SFX_RATE));
        t0 += segs[i].secs;
    }
    /* the music, a picture at a time, as the cues say */
    music_init(&mus);
    music_set_jul(&mus, jul_music);
    if (hq_music) {
        hq_init(&hq, OUT_RATE);
        camp.mode = CAMP_TITLE;
        hq_mix = calloc((size_t)frames * OUT_RATE / FPS * 2 + 2 * OUT_RATE, sizeof *hq_mix);
    }
    for (f = 0; f < frames; f++) {
        int32_t next = (int32_t)((int64_t)(f + 1) * SFX_RATE / FPS), n = next - at;
        double t = (double)f / FPS;
        while (cue < cue_count && cues[cue].at <= t + 1e-6) {
            const music_cue_t *c = &cues[cue++];
            int dream = strcmp(c->mode, "dröm") == 0;
            int32_t gives = strcmp(c->mode, "G1") == 0 ? GIVES_BELL
                          : strcmp(c->mode, "G2") == 0 ? GIVES_BELL | GIVES_COWBELL
                          : strcmp(c->mode, "G3") == 0 ? GIVES_BELL | GIVES_COWBELL | GIVES_FIDDLE
                          : strcmp(c->mode, "G4") == 0 ? GIVES_BELL | GIVES_COWBELL | GIVES_FIDDLE | GIVES_WHISTLE
                          : strcmp(c->mode, "G5") == 0 ? GIVES_BELL | GIVES_COWBELL | GIVES_FIDDLE | GIVES_WHISTLE | GIVES_LUR
                          : strcmp(c->mode, "alla") == 0 || strcmp(c->mode, "fest") == 0 ? GIVES_ALL : 0;
            if (strcmp(c->mode, "tyst") == 0) {
                volume = target = 0; /* at once: the music stops dead */
                continue;
            }
            target = c->volume;
            if (volume <= 0) volume = target; /* after the silence it is simply there */
            music_set_found(&mus, gives, 0);
            music_set_fiddle(&mus, (gives & GIVES_FIDDLE) != 0, 0);
            music_set_voices(&mus, strcmp(c->mode, "fest") == 0 ? 64 : 0, 0);
            if (c->restart) music_seek(&mus, 0);
            if (c->restart && hq_music) hq_force_song(&hq, HQ_VISA);
            if (dream != mus.reverse) {
                mus.reverse = dream;
                music_seek(&mus, mus.pos);
            }
        }
        if (volume < target) volume = volume + 0.04 < target ? volume + 0.04 : target;
        if (volume > target) volume = volume - 0.04 > target ? volume - 0.04 : target;
        if (hq_music) { /* the new music, at the output's rate; the old one only decides */
            int32_t hq_next = (int32_t)((int64_t)(f + 1) * OUT_RATE / FPS), m = hq_next - hq_at;
            hq_track(&hq, &mus, &camp, 0, 0);
            hq_render(&hq, hq_mix + 2 * (size_t)hq_at, m);
            for (i = 0; i < 2 * m; i++) hq_mix[2 * (size_t)hq_at + i] *= (float)volume;
            hq_at = hq_next;
            music_render(&mus, chunk, n); /* (its clock and fades go on, unheard) */
        } else {
            music_render(&mus, chunk, n);
            for (i = 0; i < n && at + i < mix_len; i++) mix[at + i] += (int32_t)(((int32_t)chunk[i] - 128) * volume);
        }
        at = next;
    }
    /* 16-bit at 44.1 kHz, as tools/trailer/trailer.c writes it (mono; stereo with the new
       music), the last two seconds faded out */
    o = fopen(out_path, "wb");
    if (!o) exit(1);
    out = (int32_t)((int64_t)frames * OUT_RATE / FPS);
    {
        int ch = hq_music ? 2 : 1, k2;
        fwrite("RIFF", 1, 4, o);
        put32(o, 36 + (uint32_t)out * 2 * ch);
        fwrite("WAVEfmt ", 1, 8, o);
        put32(o, 16);
        put32(o, 1 | (uint32_t)ch << 16);
        put32(o, OUT_RATE);
        put32(o, OUT_RATE * 2 * ch);
        put32(o, 2 * ch | 16 << 16);
        fwrite("data", 1, 4, o);
        put32(o, (uint32_t)out * 2 * ch);
        for (i = 0; i < out; i++) {
            int64_t p = (int64_t)i * SFX_RATE * 256 / OUT_RATE;
            int32_t k = (int32_t)(p >> 8), fr = (int32_t)(p & 255), a = k < mix_len ? mix[k] : 0, b = k + 1 < mix_len ? mix[k + 1] : a;
            for (k2 = 0; k2 < ch; k2++) {
                int32_t v = (a * (256 - fr) + b * fr) / 256 * 180;
                if (hq_music) v += (int32_t)(hq_mix[2 * (size_t)i + k2] * 1.8f * 32767.0f);
                if (i > out - OUT_RATE * 2) v = (int32_t)((int64_t)v * (out - i) / (OUT_RATE * 2));
                if (v > 32767) v = 32767;
                if (v < -32767) v = -32767;
                fputc(v & 255, o);
                fputc((v >> 8) & 255, o);
            }
        }
    }
    free(hq_mix);
    fclose(o);
    printf("%.2f s ljud i %s (%d segment, %d musikbyten)\n", (double)frames / FPS, out_path, seg_count, cue_count);
}

/* ---------- lista ---------- */

static void list_shots(void)
{
    int s;
    for (s = 0; s < trailer_count(version); s++) {
        const trailer_shot_t *sh = trailer_shot(version, s);
        printf("%2d %4d bana %02x %-12s %s\n", s, sh->frames * FPS / TRAILER_FPS, (unsigned)sh->id, PAIR_NAME[sh->pair],
               sh->caption ? sh->caption : "");
    }
}

/* ---------- mac: one shot's pictures ---------- */

static uint8_t pixels[SCREEN_W * SCREEN_H];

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

/* an 8-bit BMP of the picture, after its 4-byte length for tools/film/encode_stream.swift */
static void write_bmp(FILE *f, int with_length)
{
    const rgb8 *pal = scene_palette();
    uint32_t size = 14 + 40 + 1024 + SCREEN_W * SCREEN_H;
    int i, y;
    if (with_length) put32(f, size);
    fputc('B', f);
    fputc('M', f);
    put32(f, size);
    put32(f, 0);
    put32(f, 14 + 40 + 1024);
    put32(f, 40);
    put32(f, SCREEN_W);
    put32(f, SCREEN_H);
    put16(f, 1);
    put16(f, 8);
    put32(f, 0);
    put32(f, SCREEN_W * SCREEN_H);
    put32(f, 2835);
    put32(f, 2835);
    put32(f, 256);
    put32(f, 0);
    for (i = 0; i < 256; i++) {
        fputc(pal[i].b, f);
        fputc(pal[i].g, f);
        fputc(pal[i].r, f);
        fputc(0, f);
    }
    for (y = SCREEN_H - 1; y >= 0; y--) fwrite(pixels + y * SCREEN_W, 1, SCREEN_W, f);
}

static const char *stills_dir; /* bilder: every `stills_every`-th picture as a BMP file instead */
static int stills_every;

static void mac_shot(int s)
{
    static scene_t sc;
    surface8 surf;
    const trailer_shot_t *sh = trailer_shot(2, s);
    int frames, f, which;
    if (!sh) {
        fprintf(stderr, "inget klipp %d\n", s);
        exit(2);
    }
    frames = sh->frames * FPS / TRAILER_FPS;
    s8_init(&surf, pixels, SCREEN_W, SCREEN_W, SCREEN_H);
    which = trailer_start(&g, &level, bots, sh);
    scene_init(&sc);
    scene_set_level(&sc, which);
    scene_init_level(&sc);
    sc.clean = 1;
    if (sh->flags & TF_NO_VEIL) { /* as if the veil had come and gone long ago */
        sc.dream_was = g.dream;
        sc.dream_ms = -100000;
    }
    scene_invalidate(&sc);
    for (f = 0; f < frames; f++) {
        input_t in[NUM_PLAYERS];
        if (sh->special != S_TITLE && sh->special != S_KNOCK) { /* (as the web page plays it) */
            trailer_inputs(bots, &g, sh, in);
            game_step(&g, in);
            scene_take_events(&sc, &g);
        }
        scene_update(&sc, 1000 / FPS);
        scene_invalidate(&sc);
        scene_draw(&sc, &g, &surf, OVERLAY_NONE);
        if (!stills_dir) write_bmp(stdout, 1);
        else if (f % stills_every == 0) {
            char path[1024];
            FILE *o;
            snprintf(path, sizeof path, "%s/k%02d_%04d.bmp", stills_dir, s, f);
            o = fopen(path, "wb");
            if (!o) exit(1);
            write_bmp(o, 0);
            fclose(o);
        }
    }
    fflush(stdout);
    fprintf(stderr, "klipp %d: %d bilder\n", s, frames);
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "sok") == 0) {
        search(argc >= 3 ? atoi(argv[2]) : 12000);
        return 0;
    }
    if (argc >= 6 && strcmp(argv[1], "spar") == 0) { /* spar <level id, hex> <pair> <from> <to> */
        track((int32_t)strtol(argv[2], 0, 16), atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "lista") == 0) { /* lista [version] */
        if (argc >= 3) version = atoi(argv[2]);
        list_shots();
        return 0;
    }
    if (argc >= 5 && strcmp(argv[1], "bilder") == 0) { /* bilder <shot> <every> <dir>: stills to look at */
        stills_every = atoi(argv[3]) > 0 ? atoi(argv[3]) : 25;
        stills_dir = argv[4];
        mac_shot(atoi(argv[2]));
        return 0;
    }
    if (argc >= 4 && strcmp(argv[1], "ljud") == 0) {
        make_sound(argv[2], argv[3]);
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "mac") == 0) {
        mac_shot(atoi(argv[2]));
        return 0;
    }
    fprintf(stderr, "användning: msnt_trailer2 sok [steg] | lista | ljud <klipp.txt> <ut.wav> | mac <klipp>\n");
    return 2;
}

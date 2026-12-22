/*
 * SDL2 shell for development on a modern computer, not a version for players. It follows main:
 * for trying the core, tests, network play over TCP, trailers, films and msnt_bench. It draws
 * the 8-bit frame from platform/common, but the Mac's own picture lives on the branch mac-1
 * (docs/planer/UTGAVELINJE.md), so no time goes into this shell's drawing.
 * It only handles the window, drawing, timing and keys. All game rules are in core/.
 *
 * Keys are read as a snapshot every frame (SDL_GetKeyboardState), the same way the Mac shell
 * reads GetKeys, so several held keys at once always work for two players.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include <time.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "game.h"
#include "campaign.h"
#include "render8.h"
#include "scene.h"
#include "menu.h"
#include "strings.h"
#include "bot.h"
#include "takeover.h"
#include "records.h"
#include "sfx.h"
#include "music.h"
#ifndef __EMSCRIPTEN__
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include "lockstep.h"
/* network play, below at net_connect */
static struct {
    int fd, role, begun;
    int head; /* still reading what the relay says first */
    uint8_t hbuf[64];
    int hn;
    Uint64 retry_until; /* the connection broke: connecting again with the token until then */
    char spec[160];
    net_session s;
} N = { -1, 0, 0, 0, { 0 }, 0, 0, { 0 }, { 0 } };
#define NET_ON (N.begun)
#else
#define NET_ON 0
#endif

extern const uint8_t level_tjarnen_3_1[];
extern const size_t level_tjarnen_3_1_size;

/* ---------------------------------------------------------------- key bindings */

/* The default keys; the player can choose others on the keys screen (menu.h), and they are
   kept with the settings as SDL scancodes. Shift and Command are never game keys (see the
   design document), and the keys the shell itself uses (Esc, R, F1, F2, M, F) are not either. */
static const int DEFAULT_KEYS[2][KA_COUNT] = {
    { SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_E },
    { SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_RETURN },
};

static int key_allowed(SDL_Scancode k)
{
    switch (k) {
    case SDL_SCANCODE_LSHIFT: case SDL_SCANCODE_RSHIFT: case SDL_SCANCODE_LGUI: case SDL_SCANCODE_RGUI:
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT:
    case SDL_SCANCODE_CAPSLOCK: case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_R: case SDL_SCANCODE_F1:
    case SDL_SCANCODE_F2: case SDL_SCANCODE_M: case SDL_SCANCODE_F: case SDL_SCANCODE_UNKNOWN:
        return 0;
    default:
        return k > 0 && k < SDL_NUM_SCANCODES;
    }
}

/* The key's name on the keys screen, as on the keyboard of this layout. */
static const char *key_name(int code)
{
    static char buf[32];
    const char *n;
    switch (code) {
    case SDL_SCANCODE_LEFT: return "←";
    case SDL_SCANCODE_RIGHT: return "→";
    case SDL_SCANCODE_UP: return "↑";
    case SDL_SCANCODE_DOWN: return "↓";
    case SDL_SCANCODE_RETURN: return "Enter";
    case SDL_SCANCODE_SPACE: return str_get(STR_KEY_SPACE);
    default: break;
    }
    n = SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)code));
    snprintf(buf, sizeof buf, "%s", n && *n ? n : "?");
    return buf;
}

static int down(const Uint8 *ks, int code)
{
    if (code <= 0 || code >= SDL_NUM_SCANCODES) return 0;
    if (code == SDL_SCANCODE_RETURN && ks[SDL_SCANCODE_KP_ENTER]) return 1; /* the keypad's Enter too */
    return ks[code] != 0;
}

/* ---------------------------------------------------------------- state */

static struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    uint8_t pixels[SCREEN_W * SCREEN_H];
    uint32_t rgba[SCREEN_W * SCREEN_H];
    uint32_t lut[256];
    unsigned palette_serial;
    surface8 surface;
    level_t level; /* for the screenshot mode */
    campaign_t camp;
    scene_t scene;
    scene_overlay overlay;
    menu_t menu;
    bot_t bot; /* the other player when one person plays */
    bot_t bot3; /* the trio's Stina (place 2): always the computer here, with the first person; over
                   the network the same on both machines (lockstep.h) */
    takeover_t takeover; /* two at one keyboard: the computer plays a figure left alone */
    int alone; /* over the network the other is gone for good: this one plays on with the computer */
    int alone_me; /* (the figure this one plays then) */
    unsigned long alone_until; /* the line saying so shows until then (ms) */
    input_t held[NUM_PLAYERS]; /* keys still down from the menu: ignored until let go */
    int detail_decided; /* the detail level was chosen (F2) or measured: no more trial */
    int trial_frames, trial_ms; /* the first seconds of play, measured to choose the detail level */
    int saves; /* campaign saves already written */
    char save_path[1024];
    char settings_path[1024];
    char records_path[1024];
    records_t records; /* the player's own (records.h) */
    Uint64 last;
    Uint64 accumulator; /* in performance counter ticks */
    Uint64 step_ticks;
    int running;
    int frames, fps_ms;
    uint32_t seed;
} G;

/* This player's keys as the core's input bits. */
static input_t read_player(const Uint8 *ks, int p)
{
    const int *k = G.menu.keys[p];
    input_t in = 0;
    if (down(ks, k[KA_LEFT])) in |= IN_LEFT;
    if (down(ks, k[KA_RIGHT])) in |= IN_RIGHT;
    if (down(ks, k[KA_JUMP])) in |= IN_JUMP;
    if (down(ks, k[KA_DOWN])) in |= IN_DOWN;
    if (down(ks, k[KA_ATTACK])) in |= IN_ATTACK;
    return in;
}

/* ---------------------------------------------------------------- saved progress */

static int load_progress(progress_t *p)
{
    uint8_t b[PROGRESS_BYTES];
    FILE *f = G.save_path[0] ? fopen(G.save_path, "rb") : 0;
    size_t n;
    if (!f) return -1;
    n = fread(b, 1, sizeof b, f); /* an older save is shorter */
    fclose(f);
    return progress_unpack(p, b, (int32_t)n);
}

static void save_progress(void)
{
    uint8_t b[PROGRESS_BYTES];
    FILE *f;
    if (!G.save_path[0]) return;
    progress_pack(&G.camp.progress, b);
    f = fopen(G.save_path, "wb");
    if (!f) return;
    fwrite(b, 1, sizeof b, f);
    fclose(f);
}

/* the player's own records (records.h), kept apart from the chase */
static void load_records(void)
{
    uint8_t b[RECORDS_BYTES];
    FILE *f = G.records_path[0] ? fopen(G.records_path, "rb") : 0;
    int n;
    if (!f) return;
    n = (int)fread(b, 1, sizeof b, f);
    fclose(f);
    records_unpack(&G.records, b, n);
}

static void save_records(void)
{
    uint8_t b[RECORDS_BYTES];
    FILE *f;
    if (!G.records_path[0]) return;
    records_pack(&G.records, b);
    f = fopen(G.records_path, "wb");
    if (!f) return;
    fwrite(b, 1, sizeof b, f);
    fclose(f);
}

/* players, sound, detail and keys, kept between runs */
static void load_settings(void)
{
    uint8_t b[MENU_SETTINGS_BYTES] = { 0 };
    FILE *f = G.settings_path[0] ? fopen(G.settings_path, "rb") : 0;
    int n;
    if (!f) return;
    n = (int)fread(b, 1, sizeof b, f);
    fclose(f);
    if (menu_settings_unpack(&G.menu, b, n) > 0) {
        G.scene.low_detail = G.menu.low_detail;
        G.detail_decided = 1;
    }
}

/* The key F: fullscreen or a window, kept with the settings */
static void set_fullscreen(int on)
{
    G.menu.fullscreen = on;
    if (G.window) SDL_SetWindowFullscreen(G.window, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

/* The Christmas night (docs/JUL.md): by the date and the setting "Jul", its texts, music and snow */
static void apply_jul(void)
{
    time_t now = time(0);
    struct tm *t = localtime(&now);
    int on = str_jul_on(G.menu.jul, t ? t->tm_mon + 1 : 6, t ? t->tm_mday : 21);
    G.menu.jul_season = str_jul_on(JUL_AUTO, t ? t->tm_mon + 1 : 6, t ? t->tm_mday : 21); /* the book asks then */
    str_set_jul(on);
    G.scene.jul = on;
    scene_invalidate(&G.scene);
}

static void save_settings(void)
{
    uint8_t b[MENU_SETTINGS_BYTES];
    FILE *f;
    if (!G.settings_path[0]) return;
    menu_settings_pack(&G.menu, G.detail_decided, b);
    f = fopen(G.settings_path, "wb");
    if (!f) return;
    fwrite(b, 1, sizeof b, f);
    fclose(f);
}

/* ---------------------------------------------------------------- sound
   The music and the effects, mixed here in 16 bits at SFX_HQ_RATE and queued to SDL a little
   ahead. The music is rendered at MUSIC_RATE and stretched up with linear interpolation; the
   effects are rendered at SFX_HQ_RATE and played at the speed and level sfx_gate_play gives. */
#define AUDIO_RATE SFX_HQ_RATE
#define AUDIO_FILL 8192 /* samples kept queued: about 0.19 s */
#define AUDIO_CHUNK 1024
#define MAX_PLAYING 6

static struct {
    SDL_AudioDeviceID dev;
    music_t music;
    uint8_t mchunk[256]; /* music at MUSIC_RATE, and where we are in it */
    int32_t mpos, mlen; /* 16.16 into mchunk, and how many it holds */
    int32_t mprev; /* the sample before mchunk[0] */
    int16_t *sfx[SFX_COUNT];
    int sfx_len[SFX_COUNT];
    sfx_gate gate;
    struct { int id; uint32_t pos, step; int32_t gain; } playing[MAX_PLAYING]; /* pos, step 16.16 */
} A;

static void audio_init(void)
{
    SDL_AudioSpec want, have;
    int i;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return;
    SDL_zero(want);
    want.freq = AUDIO_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 1024;
    A.dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!A.dev) return;
    for (i = 0; i < SFX_COUNT; i++) {
        A.sfx_len[i] = sfx_length_at(i, AUDIO_RATE);
        A.sfx[i] = (int16_t *)malloc(((size_t)A.sfx_len[i] + 1) * sizeof(int16_t));
        if (A.sfx[i]) sfx_render16(i, AUDIO_RATE, A.sfx[i]);
    }
    for (i = 0; i < MAX_PLAYING; i++) A.playing[i].id = -1;
    sfx_gate_init(&A.gate, (uint32_t)SDL_GetPerformanceCounter());
    music_init(&A.music);
    A.mpos = A.mlen = 0;
    SDL_PauseAudioDevice(A.dev, 0);
}

static void play_sfx(int id)
{
    int i, slot = 0;
    int32_t rate, gain;
    if (!A.dev || id < 0 || id >= SFX_COUNT || !A.sfx[id]) return;
    gain = sfx_gate_play(&A.gate, id, SDL_GetTicks(), &rate);
    if (!gain) return;
    for (i = 0; i < MAX_PLAYING; i++) {
        if (A.playing[i].id < 0) {
            slot = i;
            break;
        }
        if (A.playing[i].pos > A.playing[slot].pos) slot = i; /* else the one furthest along */
    }
    A.playing[slot].id = id;
    A.playing[slot].pos = 0;
    A.playing[slot].step = (uint32_t)rate;
    A.playing[slot].gain = gain;
}

static void play_sounds(void)
{
    int i;
    for (i = 0; i < G.camp.game.event_count; i++)
        if (G.camp.game.events[i].type == EV_SOUND && !(G.camp.game.events[i].arg == HELP_PIP && G.menu.help_off))
            play_sfx(G.camp.game.events[i].id);
}

/* the title play's sounds, which the last draw found due */
static void play_title_sounds(void)
{
    int i;
    for (i = 0; i < G.scene.title_sfx_n; i++) play_sfx(G.scene.title_sfx[i]);
    G.scene.title_sfx_n = 0;
}

static int in_level(void);

/* `running`: a level is being stepped; `since`: samples (at MUSIC_RATE) since its last step */
static void audio_pump(int running, int32_t since)
{
    const uint32_t mstep = (uint32_t)(((uint64_t)MUSIC_RATE << 16) / AUDIO_RATE);
    Uint32 queued;
    if (!A.dev) return;
    A.music.paused = G.overlay == OVERLAY_PAUSE && in_level();
    queued = SDL_GetQueuedAudioSize(A.dev) / sizeof(int16_t);
    while (queued < AUDIO_FILL) {
        int32_t mix[AUDIO_CHUNK];
        int16_t out[AUDIO_CHUNK];
        int i, k;
        /* the music, stretched from MUSIC_RATE */
        for (i = 0; i < AUDIO_CHUNK; i++) {
            int32_t at = A.mpos >> 16, fr = A.mpos & 0xFFFF, a, b;
            while (at >= A.mlen) {
                if (A.mlen) A.mprev = (A.mchunk[A.mlen - 1] - 128) * 256;
                A.mpos -= A.mlen << 16;
                at -= A.mlen;
                music_set_mode(&A.music, G.menu.music);
                music_set_jul(&A.music, str_jul());
                music_track(&A.music, &G.camp, running, (int32_t)((int64_t)(queued + (Uint32)i) * MUSIC_RATE / AUDIO_RATE) + since);
                music_render(&A.music, A.mchunk, sizeof A.mchunk);
                A.mlen = (int32_t)sizeof A.mchunk;
            }
            a = at ? (A.mchunk[at - 1] - 128) * 256 : A.mprev;
            b = (A.mchunk[at] - 128) * 256;
            mix[i] = a + (int32_t)(((int64_t)(b - a) * fr) >> 16);
            A.mpos += (int32_t)mstep;
        }
        /* the effects, each at its own speed and level */
        for (k = 0; k < MAX_PLAYING; k++) {
            int id = A.playing[k].id;
            const int16_t *d;
            uint32_t end;
            if (id < 0) continue;
            d = A.sfx[id];
            end = (uint32_t)(A.sfx_len[id] - 1) << 16;
            for (i = 0; i < AUDIO_CHUNK && A.playing[k].pos < end; i++) {
                uint32_t p = A.playing[k].pos, at = p >> 16;
                int32_t v = d[at] + (int32_t)(((int64_t)(d[at + 1] - d[at]) * (int32_t)(p & 0xFFFF)) >> 16);
                mix[i] += v * A.playing[k].gain >> 8;
                A.playing[k].pos += A.playing[k].step;
            }
            if (A.playing[k].pos >= end) A.playing[k].id = -1;
        }
        for (i = 0; i < AUDIO_CHUNK; i++) {
            int32_t v = G.menu.sound ? mix[i] : 0;
            out[i] = (int16_t)(v < -32767 ? -32767 : v > 32767 ? 32767 : v);
        }
        SDL_QueueAudio(A.dev, out, sizeof out);
        queued += AUDIO_CHUNK;
    }
}

static int in_level(void) { return G.camp.mode == CAMP_PLAY || G.camp.mode == CAMP_DAWN || G.camp.mode == CAMP_LOST || G.camp.mode == CAMP_OUT || G.camp.mode == CAMP_BONUS; }

static void open_menu(int screen)
{
    progress_t p;
    G.menu.can_continue = load_progress(&p) == 0;
    G.menu.bonus_open = G.menu.can_continue ? (int)p.bonus_open : 0; /* the bonus levels played again from here */
    G.menu.saved_region = G.menu.can_continue && p.level >= 0 && p.level < LEVEL_COUNT ? (int)LEVELS[p.level].region : 1;
    G.menu.in_level = G.camp.mode == CAMP_PLAY;
    G.menu.restart_costs = campaign_restart_costs(&G.camp);
    G.menu.low_detail = G.scene.low_detail;
    G.menu.rec_lines = 0;
    if (screen == MENU_PAUSE) records_to_menu(&G.records, &G.camp, &G.menu);
    menu_open(&G.menu, screen);
    G.overlay = screen == MENU_TITLE || screen == MENU_SPLASH || screen == MENU_END ? OVERLAY_TITLE : OVERLAY_PAUSE;
}

static void close_menu(void)
{
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    G.menu.screen = MENU_CLOSED;
    G.overlay = OVERLAY_NONE;
    /* the key that chose the item must not also jump or turn the page */
    G.held[0] = read_player(ks, 0);
    G.held[1] = read_player(ks, 1);
}

static void to_title(void)
{
    G.alone = 0;
    open_menu(MENU_SPLASH);
}

/* the whole story is told: the end screen, with what came home */
static void to_end(void)
{
    G.menu.end_sounds = (int)G.camp.progress.sounds;
    G.menu.end_voices = (int)G.camp.progress.voices;
    open_menu(MENU_END);
}

/* At the title the picture is the first level's (the title screen shows its page's picture);
   on the end screen it is the last level's. */
static int shown_level(void)
{
    if (G.overlay == OVERLAY_TITLE) return scene_title_level(G.menu.screen == MENU_END);
    return campaign_scene_level(&G.camp);
}

/* the computer plays the other figure when one person plays */
static void start_bot(void)
{
    if (G.menu.players != PLAYERS_TWO)
        bot_init(&G.bot, &BOT_COMPANION, G.menu.players == PLAYERS_LASSE ? PLAYER_MAJKEN : PLAYER_LASSE, G.seed ^ 0x5eedu);
    bot_init(&G.bot3, &BOT_COMPANION, 2, G.seed ^ 0x5eedu);
    bot_follow(&G.bot3, G.menu.players == PLAYERS_MAJKEN ? PLAYER_MAJKEN : PLAYER_LASSE);
}

static void start(int cont)
{
    progress_t p;
    G.alone = 0;
    takeover_reset(&G.takeover);
    G.seed = (uint32_t)SDL_GetTicks() * 2654435761u + 1u;
    if (!cont || load_progress(&p) != 0 || campaign_continue(&G.camp, &p, G.seed) != 0) campaign_new(&G.camp, G.seed);
    campaign_set_pair(&G.camp, G.menu.pair); /* the book's pair */
    campaign_set_easy(&G.camp, G.menu.easy == 1);
    /* the brave setting: only as a new chase begins; a saved one keeps its own, or goes down from it */
    if (!cont && G.menu.easy == 2) campaign_set_brave(&G.camp, 1);
    else if (cont && G.menu.easy != 2) campaign_set_brave(&G.camp, 0);
    G.saves = G.camp.saves;
    if (!cont) save_progress();
    save_settings(); /* the book's answers, for next time */
    start_bot();
    close_menu();
}

/* a bonus level again from the title: back to the title after it, with the new voices saved */
static void start_bonus(void)
{
    progress_t p;
    G.alone = 0;
    takeover_reset(&G.takeover);
    G.seed = (uint32_t)SDL_GetTicks() * 2654435761u + 1u;
    if (load_progress(&p) != 0 || campaign_play_bonus(&G.camp, &p, G.menu.bonus_region, G.seed) != 0) return;
    campaign_set_pair(&G.camp, G.menu.pair);
    campaign_set_easy(&G.camp, G.menu.easy == 1);
    G.saves = G.camp.saves;
    save_settings();
    start_bot();
    close_menu();
}

/* The level from its start (R, the pause menu). A new try is only a new seed, nothing to save;
   in the brave setting it cost a match, and that is saved as a match after a game over is. */
static void restart_level(void)
{
    int brave = G.camp.progress.brave;
    campaign_restart_level(&G.camp);
    if (!brave) G.saves = G.camp.saves;
}

/* The level's page again, and then the level from its start: a new try as R is, saved as R is. */
static void reread_page(void)
{
    int brave = G.camp.progress.brave;
    campaign_reread_page(&G.camp);
    if (!brave) G.saves = G.camp.saves;
}

static void choose(int item)
{
    switch (item) {
    case MI_CONTINUE: start(1); break;
    case MI_NEW: start(0); break;
    case MI_BONUS: start_bonus(); break;
    case MI_RESUME: close_menu(); break;
    case MI_RESTART:
        restart_level();
        close_menu();
        break;
    case MI_REREAD:
        reread_page();
        close_menu();
        break;
    case MI_PLAYERS:
        start_bot();
        save_settings();
        break;
    case MI_JUL:
        apply_jul();
        save_settings();
        break;
    case MI_PAIR:
        save_settings();
        break;
    case MI_SOUND:
    case MI_MUSIC:
    case MI_HELPER:
    case MI_EASY:
    case MI_KEY_RESET:
    case MI_BIND:
        save_settings();
        break;
    case MI_TITLE: to_title(); break;
    case MI_QUIT: G.running = 0; break;
    default: break;
    }
}

static int menu_key_of(SDL_Scancode k)
{
    switch (k) {
    case SDL_SCANCODE_UP: case SDL_SCANCODE_W: return MK_UP;
    case SDL_SCANCODE_DOWN: case SDL_SCANCODE_S: return MK_DOWN;
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_A: return MK_LEFT;
    case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_D: return MK_RIGHT;
    case SDL_SCANCODE_SPACE: case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_E: return MK_OK;
    case SDL_SCANCODE_ESCAPE: return MK_BACK;
    default: return 0;
    }
}

/* The line at the top in a game on this computer: the computer plays a figure left alone, or
   plays on for the other one who did not come back over the network. */
static void local_line(void)
{
    if (NET_ON) return;
    G.scene.net_line[0] = 0;
    if (G.alone && SDL_GetTicks() < G.alone_until)
        snprintf(G.scene.net_line, sizeof G.scene.net_line, "%s%s", str_get(STR_NET_ALONE), str_get(scene_fig_name(G.camp.game.players[1 - G.alone_me].b.type)));
    else if (G.takeover.on[0] || G.takeover.on[1])
        snprintf(G.scene.net_line, sizeof G.scene.net_line, "%s%s%s", str_get(STR_BOT_TAKES), str_get(scene_fig_name(G.camp.game.players[G.takeover.on[0] ? 0 : 1].b.type)),
                 str_get(STR_BOT_TAKES_KEY));
}

/* This frame's keys for both figures. */
static void read_keys(input_t keys[NUM_PLAYERS])
{
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    int k;
    keys[0] = read_player(ks, 0);
    keys[1] = read_player(ks, 1);
    for (k = 2; k < NUM_PLAYERS; k++) keys[k] = 0; /* the trio's third is the computer's (step_input) */
    for (k = 0; k < NUM_PLAYERS; k++) {
        G.held[k] &= keys[k];
        keys[k] &= (input_t)~G.held[k];
    }
}

/* One step's input from the frame's keys: with one person, both key sets steer theirs. The
   computer's figures and the takeover count game steps, so this runs once for every step played
   and never for a frame without one. */
static void step_input(input_t in[NUM_PLAYERS], const input_t keys[NUM_PLAYERS])
{
    memcpy(in, keys, NUM_PLAYERS * sizeof in[0]);
    if (G.alone || G.menu.players != PLAYERS_TWO) {
        int me = G.alone ? G.alone_me : G.menu.players == PLAYERS_LASSE ? PLAYER_LASSE : PLAYER_MAJKEN;
        in[me] |= in[1 - me];
        in[1 - me] = in_level() ? bot_input(&G.bot, &G.camp.game) : 0;
        G.scene.point_who = 1 - me; /* the companion shows the way (bot_t.point_x) */
        G.scene.point_x = G.bot.point_x;
        takeover_reset(&G.takeover);
    } else {
        takeover_step(&G.takeover, &G.camp.game, in_level(), in, G.seed ^ (uint32_t)G.camp.game.tick);
        bot_follow(&G.bot3, takeover_lead(&G.takeover, 3, G.bot3.follow)); /* Stina stays with one who plays */
        G.scene.point_x = 0;
    }
    if (G.camp.game.player_count > 2 && !NET_ON) { /* the trio: the computer plays Stina */
        in[2] = in_level() ? bot_input(&G.bot3, &G.camp.game) : 0;
        if (!G.scene.point_x) { G.scene.point_who = 2; G.scene.point_x = G.bot3.point_x; }
    }
}

/* The colours of the region shown (they change behind a story page). */
static void set_palette(void)
{
    const rgb8 *pal = scene_palette();
    int i;
    for (i = 0; i < 256; i++)
        G.lut[i] = 0xFF000000u | ((uint32_t)pal[i].b << 16) | ((uint32_t)pal[i].g << 8) | pal[i].r;
    G.palette_serial = scene_palette_serial();
}

static void present(void)
{
    int i;
    for (i = 0; i < SCREEN_W * SCREEN_H; i++) G.rgba[i] = G.lut[G.pixels[i]];
    SDL_UpdateTexture(G.texture, NULL, G.rgba, SCREEN_W * 4);
    SDL_RenderClear(G.renderer);
    SDL_RenderCopy(G.renderer, G.texture, NULL, NULL);
    SDL_RenderPresent(G.renderer);
}

static void handle_events(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) G.running = 0;
        if (e.type == SDL_KEYDOWN && !e.key.repeat) {
            SDL_Scancode k = e.key.keysym.scancode;
            if (G.overlay != OVERLAY_NONE && G.menu.binding) {
                /* the keys screen waits for a key: Esc gives up */
                if (k == SDL_SCANCODE_ESCAPE) menu_key(&G.menu, MK_BACK);
                else choose(menu_bind(&G.menu, key_allowed(k) ? (int)k : -1));
                continue;
            }
            if (G.overlay != OVERLAY_NONE) {
                int mk = menu_key_of(k);
                if (!mk && (G.menu.screen == MENU_SPLASH || G.menu.screen == MENU_END) && k != SDL_SCANCODE_F && k != SDL_SCANCODE_M)
                    mk = MK_OK; /* any key (but F and M, below) */
                if (mk) choose(menu_key(&G.menu, mk));
            } else if (NET_ON) {
                /* over the network nothing may change the chase on one machine only */
            } else if (k == SDL_SCANCODE_ESCAPE) {
                open_menu(MENU_PAUSE);
            } else if (k == SDL_SCANCODE_R) {
                restart_level();
            }
            if (k == SDL_SCANCODE_F1) G.scene.debug = !G.scene.debug;
            if (k == SDL_SCANCODE_F2) {
                G.scene.low_detail = G.menu.low_detail = !G.scene.low_detail;
                G.detail_decided = 1;
                save_settings();
            }
            if (k == SDL_SCANCODE_F && G.menu.can_fullscreen) { /* (named under the book) */
                set_fullscreen(!G.menu.fullscreen);
                save_settings();
            }
            if (k == SDL_SCANCODE_M && G.menu.sound >= 0) {
                G.menu.sound = !G.menu.sound;
                save_settings();
            }
        }
        if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST && G.overlay == OVERLAY_NONE && !NET_ON)
            open_menu(MENU_PAUSE);
    }
}

/* For checking the picture without a person at the keyboard: MSNT_SHOT=file.bmp plays
   MSNT_SHOT_STEPS steps with both players running right (from MSNT_SHOT_X, if set), then saves
   the frame and quits. MSNT_SHOT_LEVEL picks a level from the list, by its place in LEVELS (1: the wheelbarrow 1-2, a ride).
   MSNT_SHOT_TOGETHER: Majken starts on Lasse's shoulders and he only walks. MSNT_SHOT_IDLE: nobody moves.
   MSNT_SHOT_RAIN: a stomp under the first shelf (Kullen's bonus level: strawberries rain).
   MSNT_SHOT_DREAM: in Maran's dream. MSNT_SHOT_MARA=n: Maran near, as after n still steps (with MSNT_SHOT_IDLE).
   MSNT_SHOT_HORSE: Majken starts on Bäckahästen (with MSNT_SHOT_X near it).
   MSNT_SHOT_GLIDE=x: once Lasse has a giant dandelion seed he glides, going right up to x.
   MSNT_SHOT_PAGE (-1: the title) with MSNT_SHOT_MENU (a menu_screen) draws a page or a
   menu; MSNT_SHOT_BIND: the keys screen waiting for a key; MSNT_SHOT_BOOK=how: the book (MENU_BOOK) with BOOK_HOW_* how,
   MSNT_SHOT_SEL its row chosen, MSNT_SHOT_BLANK the first time (rows blank);
   MSNT_SHOT_MS: that moment of the title's play (titleshow.h). MSNT_SHOT_PAIR: the figures (PAIR_*).
   MSNT_SHOT_HOLJE: the level's hölje as in the brave setting, 1 with no bridge, 2 with the dream
   bridge (docs/planer/PLAN_DROMBRON.md). */
static int shot_frames(void)
{
    const char *n = getenv("MSNT_SHOT_STEPS");
    return n ? atoi(n) : 150;
}

static void take_shot(void)
{
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, SCREEN_W, SCREEN_H, 8, SDL_PIXELFORMAT_INDEX8);
    const rgb8 *pal = scene_palette();
    SDL_Color c[256];
    int i, y;
    for (i = 0; i < 256; i++) { c[i].r = pal[i].r; c[i].g = pal[i].g; c[i].b = pal[i].b; c[i].a = 255; }
    SDL_SetPaletteColors(surf->format->palette, c, 0, 256);
    for (y = 0; y < SCREEN_H; y++) memcpy((uint8_t *)surf->pixels + y * surf->pitch, G.pixels + y * SCREEN_W, SCREEN_W);
    SDL_SaveBMP(surf, getenv("MSNT_SHOT"));
    SDL_FreeSurface(surf);
}

static void scripted_frames(void)
{
    int n = shot_frames(), i;
    game_state *g = &G.camp.game;
    G.overlay = OVERLAY_NONE;
    G.seed = 7;
    G.scene.low_detail = getenv("MSNT_LOW") != NULL;
    if (getenv("MSNT_SHOT_PAIR")) str_set_pair(atoi(getenv("MSNT_SHOT_PAIR"))); /* its texts and pages */
    if (getenv("MSNT_SHOT_JUL")) { /* the Christmas night, whatever the date */
        str_set_jul(1);
        G.scene.jul = 1;
        scene_invalidate(&G.scene);
    }
    if (getenv("MSNT_SHOT_PAGE")) {
        int page = atoi(getenv("MSNT_SHOT_PAGE"));
        if (page < 0) to_title();
        if (getenv("MSNT_SHOT_MENU")) open_menu(atoi(getenv("MSNT_SHOT_MENU")));
        if (getenv("MSNT_SHOT_BOOK")) { /* the book, answered as asked */
            G.menu.book_how = atoi(getenv("MSNT_SHOT_BOOK"));
            G.menu.book_known = !getenv("MSNT_SHOT_BLANK");
            if (G.menu.book_how == BOOK_HOW_NET) G.menu.can_net = 1;
            if (getenv("MSNT_SHOT_PAIR")) G.menu.pair = atoi(getenv("MSNT_SHOT_PAIR"));
            if (getenv("MSNT_SHOT_JUL")) str_set_jul(1), G.menu.jul_season = 1; /* and its first row */
            if (getenv("MSNT_SHOT_SAVED")) G.menu.can_continue = 1, G.menu.saved_region = atoi(getenv("MSNT_SHOT_SAVED"));
            menu_open(&G.menu, MENU_BOOK);
            G.overlay = OVERLAY_TITLE;
            if (getenv("MSNT_SHOT_SEL")) G.menu.sel = atoi(getenv("MSNT_SHOT_SEL"));
        }
        if (G.menu.screen == MENU_KEYS && getenv("MSNT_SHOT_BIND")) { /* waiting for a key */
            G.menu.sel = 2;
            menu_key(&G.menu, MK_OK);
        }
        if (G.menu.screen == MENU_NET) { /* the Mac's net screen, with two Macs found */
            strcpy(G.menu.net_peer[0], "Kalles Mac");
            strcpy(G.menu.net_peer[1], "Skolans Performa");
            G.menu.net_peers = 2;
            menu_net_refresh(&G.menu);
            G.menu.sel = G.menu.count - 2;
        }
        scene_set_level(&G.scene, getenv("MSNT_SHOT_LEVEL") ? atoi(getenv("MSNT_SHOT_LEVEL")) : shown_level()); /* the region the page leads into */
        if (getenv("MSNT_SHOT_MS")) G.scene.clock_ms = G.scene.drawn_ms = atoi(getenv("MSNT_SHOT_MS")); /* a moment of the title's play */
        scene_draw_page(&G.scene, &G.surface, page, G.overlay);
        take_shot();
        return;
    }
    if (getenv("MSNT_SHOT_LEVEL")) { /* another level of the list, by index */
        int l = atoi(getenv("MSNT_SHOT_LEVEL"));
        if (l >= 0 && l < LEVEL_COUNT) level_load(&G.level, LEVELS[l].data, *LEVELS[l].size);
        else if (l >= LEVEL_COUNT && l < LEVEL_COUNT + campaign_bonus_count()) { /* then the bonus levels */
            const level_info *b = &BONUS_LEVELS[campaign_bonus_region(l - LEVEL_COUNT) - 1];
            level_load(&G.level, b->data, *b->size);
        }
    }
    scene_set_level(&G.scene, getenv("MSNT_SHOT_LEVEL") ? atoi(getenv("MSNT_SHOT_LEVEL")) : 0);
    set_palette();
    if (getenv("MSNT_SHOT_DREAM")) level_mirror(&G.level); /* Maran's dream: the level mirrored */
    if (getenv("MSNT_SHOT_HOLJE")) { /* the hölje's pads: marks with no bridge, or mist pads */
        int w, k;
        for (w = 0; w < G.level.water_count; w++)
            for (k = 0; k < G.level.lily_count && (G.level.holje & (1 << w)); k++)
                if (G.level.lilies[k].x >= G.level.waters[w].x0 && G.level.lilies[k].x < G.level.waters[w].x1)
                    G.level.lilies[k].beat = atoi(getenv("MSNT_SHOT_HOLJE")) == 1 ? LILY_HOLE : LILY_MIST;
    }
    if (getenv("MSNT_SHOT_PAIR")) { /* the figures who play (PAIR_*): "Välj två" */
        carry_t c;
        memset(&c, 0, sizeof c);
        c.pair = atoi(getenv("MSNT_SHOT_PAIR"));
        game_init_carry(g, &G.level, G.seed, &c);
    } else
        game_init(g, &G.level, G.seed);
    { /* the level's hidden music box, as the campaign would put it there */
        int l = getenv("MSNT_SHOT_LEVEL") ? atoi(getenv("MSNT_SHOT_LEVEL")) : 0;
        if (l >= 0 && l < LEVEL_COUNT) g->secret_x = secret_x_for(LEVELS[l].id);
    }
    if (getenv("MSNT_SHOT_NIGHT")) g->night = g->night_full * atoi(getenv("MSNT_SHOT_NIGHT")) / 100; /* this far into its night */
    if (getenv("MSNT_SHOT_DREAM")) dream_init(g);
    if (getenv("MSNT_SHOT_FINALE") && g->kulle.on) { /* the finale (6-3): MSNT_SHOT_FINALE = a kulle_phase from KULLE_SAD */
        input_t none[NUM_PLAYERS] = { 0, 0 };
        int ph = atoi(getenv("MSNT_SHOT_FINALE"));
        g->kulle.phase = KULLE_SIT;
        g->kulle.t = KULLE_SIT_TICKS - 1;
        g->moss.escaped = 0;
        g->moss.b.x = FX(kulle_pile_x(2));
        g->players[0].b.x = FX(300);
        g->players[1].b.x = FX(250);
        game_step(g, none);
        if (ph > KULLE_SAD) {
            g->kulle.phase = ph;
            g->kulle.t = 0;
            g->kulle.given = ph >= KULLE_MELODY ? GIFT_NOTES : GIFT_HORSE;
            if (getenv("MSNT_SHOT_FINALE_T")) g->kulle.t = atoi(getenv("MSNT_SHOT_FINALE_T")); /* steps into the phase */
        }
        if (ph == KULLE_SAD) g->kulle.gift_holder[GIFT_NOTES] = PLAYER_MAJKEN;
    }
    if (getenv("MSNT_SHOT_RAIN") && g->cave_count) /* Kullen's bonus: a stomp under the first shelf */
        cave_disturb(g, FX((g->caves[0].x0 + g->caves[0].x1) / 2), FX(g->ground_y - 10));
    if (getenv("MSNT_SHOT_MARA")) { /* Maran near: both have stood still this many steps */
        g->mara_ok = 1;
        g->mara_t = atoi(getenv("MSNT_SHOT_MARA"));
    }
    { /* the lanterns behind the start are lit, as if the players had passed them */
        int lit = 0, from = getenv("MSNT_SHOT_X") ? atoi(getenv("MSNT_SHOT_X")) : 0;
        while (lit < G.level.check_count && G.level.check_x[lit] <= from + 200) lit++;
        scene_set_lanterns(&G.scene, G.level.check_count, G.level.check_x, lit);
    }
    if (g->ride && getenv("MSNT_SHOT_X")) g->ride_z = FX(atoi(getenv("MSNT_SHOT_X"))); /* on a ride: this far down */
    else if (getenv("MSNT_SHOT_X")) { /* start further on, MSNT_SHOT_X px into the level */
        int k;
        for (k = 0; k < g->player_count; k++) g->players[k].b.x = FX(atoi(getenv("MSNT_SHOT_X")) + k * 30);
    }
    if (getenv("MSNT_SHOT_TOGETHER")) g->players[PLAYER_MAJKEN].riding = 1;
    if (getenv("MSNT_SHOT_HORSE") && g->horse.home) { /* Majken comes down on Bäckahästen's back */
        body_t *m = &g->players[PLAYER_MAJKEN].b;
        m->x = g->horse.x;
        m->y = g->horse.y - FX(HORSE_BACK + 4);
        m->vy = FX(1);
        m->ground = 0;
        if (g->dark) g->lantern_holder = PLAYER_MAJKEN; /* the dark ride: she has the lantern */
    }
    for (i = 0; i < n; i++) {
        input_t in[NUM_PLAYERS];
        in[0] = IN_RIGHT | ((i % 60) == 30 ? IN_JUMP : 0) | ((i % 90) == 10 ? IN_ATTACK : 0);
        in[1] = IN_RIGHT | ((i % 70) == 20 ? IN_JUMP : 0);
        if (getenv("MSNT_SHOT_TOGETHER")) { in[0] = IN_RIGHT; in[1] = 0; }
        if (getenv("MSNT_SHOT_IDLE")) in[0] = in[1] = 0; /* nobody moves: Mosslurven hides */
        if (getenv("MSNT_SHOT_HORSE")) in[1] = 0;
        if (getenv("MSNT_SHOT_GLIDE") && g->players[0].seed > 0) /* up the updraft under the seed */
            in[0] = IN_JUMP | (g->players[0].b.x < FX(atoi(getenv("MSNT_SHOT_GLIDE"))) ? IN_RIGHT : 0);
        game_step(g, in);
        scene_take_events(&G.scene, g);
        scene_update(&G.scene, 20);
        scene_draw(&G.scene, g, &G.surface, G.overlay);
    }
    G.scene.debug = getenv("MSNT_SHOT_DEBUG") != NULL;
    if (getenv("MSNT_SHOT_PAUSE")) { /* the pause menu over it, with the level's records */
        int l = getenv("MSNT_SHOT_LEVEL") ? atoi(getenv("MSNT_SHOT_LEVEL")) : 0;
        G.camp.mode = CAMP_PLAY;
        if (l >= 0 && l < LEVEL_COUNT) g->level_id = LEVELS[l].id;
        g->flowers_seen = atoi(getenv("MSNT_SHOT_PAUSE"));
        open_menu(MENU_PAUSE);
    }
    scene_draw(&G.scene, g, &G.surface, G.overlay);
    take_shot();
}

/* After each campaign step: start a level's scene, take its events and sounds. */
static void after_step(int was_playing)
{
    if (records_after_step(&G.records, &G.camp, &G.scene)) save_records();
    if (!in_level()) return;
    if (!was_playing) {
        scene_init_level(&G.scene);
    }
    scene_take_events(&G.scene, &G.camp.game);
    play_sounds();
}

/* ---------------------------------------------------------------- network play
   MSNT_NET=host[:port][/room] plays with someone else through the relay (tools/relay/relay.mjs),
   in lockstep (platform/net/lockstep.h): a step of keys per 20 ms goes out, and every step both
   machines' keys are here for is played. Whoever comes first to the room starts a new chase
   as Lasse. Over the network there is no pause menu, nothing is saved, and Esc and R do nothing. */
#ifndef __EMSCRIPTEN__

static int net_connect(const char *spec)
{
    char host[128], room[32] = "msnt", port[8] = "8661", line[128], *c;
    struct addrinfo hints, *res, *a;
    int one = 1;
    snprintf(host, sizeof host, "%s", spec);
    if ((c = strchr(host, '/')) != NULL) { snprintf(room, sizeof room, "%s", c + 1); *c = 0; }
    if ((c = strchr(host, ':')) != NULL) { snprintf(port, sizeof port, "%s", c + 1); *c = 0; }
    memset(&hints, 0, sizeof hints);
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port, &hints, &res) != 0) return -1;
    for (a = res; a; a = a->ai_next) {
        N.fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (N.fd >= 0 && connect(N.fd, a->ai_addr, a->ai_addrlen) == 0) break;
        if (N.fd >= 0) close(N.fd);
        N.fd = -1;
    }
    freeaddrinfo(res);
    if (N.fd < 0) return -1;
    setsockopt(N.fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
    /* version 3 (tools/relay/relay.mjs): a kind (the relay makes up the name), or the token to come back with */
    if (N.s.token[0]) snprintf(line, sizeof line, "MSNT - v3 token=%s\n", N.s.token);
    else snprintf(line, sizeof line, "MSNT %s v3 kind=sdl\n", room);
    if (write(N.fd, line, strlen(line)) < 0) return -1;
    fcntl(N.fd, F_SETFL, fcntl(N.fd, F_GETFL) | O_NONBLOCK);
    snprintf(N.spec, sizeof N.spec, "%s", spec);
    N.head = 1;
    N.hn = 0;
    if (!N.s.token[0]) {
        char name[40] = "";
        if (strlen(room) == 4 && strspn(room, "0123456789") == 4) str_room_name(atoi(room), name, (int)sizeof name);
        printf("Nätspel: väntar på medspelaren i \"%s\"%s%s ...\n", room, name[0] ? ", " : "", name);
    }
    fflush(stdout);
    return 0;
}

/* What the relay says before the game's bytes: 0 (nobody, or the game was not held), 3 (back in
   the same game), 4 and four digits (the code it made up for room "*", before the rest), or 1/2
   (host or not), the other's kind and its name. Returns how many bytes of buf it used, or -1 when
   the relay said no. */
static int net_head(const uint8_t *buf, int n)
{
    int used = 0;
again:
    while (N.head && used < n && N.hn < (int)sizeof N.hbuf) N.hbuf[N.hn++] = buf[used++];
    if (!N.hn) return used;
    if (N.hbuf[0] == 0) return -1;
    if (N.hbuf[0] == 4) {
        char code[5], name[40] = "";
        if (N.hn < 5) return used;
        memcpy(code, N.hbuf + 1, 4);
        code[4] = 0;
        str_room_name(atoi(code), name, (int)sizeof name);
        printf("Nätspel: koden är %s%s%s, väntar på medspelaren ...\n", code, name[0] ? ", " : "", name);
        fflush(stdout);
        memmove(N.hbuf, N.hbuf + 5, (size_t)(N.hn - 5));
        N.hn -= 5;
        goto again;
    }
    if (N.hbuf[0] == 3 && N.role) {
        N.head = 0;
        N.retry_until = 0;
        net_reconnected(&N.s);
        printf("Nätspel: förbindelsen är tillbaka\n");
    } else {
        static const char *const kinds[] = { "webben", "Mac", "dator" };
        if (N.hn < 3 || N.hn < 3 + N.hbuf[2]) return used;
        N.role = N.hbuf[0];
        net_init(&N.s, N.role == 1, 3, net_fingerprint());
        N.head = 0;
        printf("Nätspel: du spelar med %.*s (%s)\n", N.hbuf[2] ? N.hbuf[2] : 13, N.hbuf[2] ? (const char *)N.hbuf + 3 : "en medspelare",
               kinds[N.hbuf[1] < 3 ? N.hbuf[1] : 0]);
    }
    fflush(stdout);
    /* (bytes after the head that were read into hbuf go to the game) */
    {
        int skip = N.hbuf[0] == 3 ? 1 : 3 + N.hbuf[2];
        if (N.hn > skip) net_feed(&N.s, N.hbuf + skip, N.hn - skip);
    }
    return used;
}

static void net_end(string_id why)
{
    if (N.begun && why == STR_MENU_NET_GONE) { /* the other is gone for good: play on alone */
        int me = N.s.me;
        if (N.fd >= 0) close(N.fd);
        N.fd = -1;
        N.begun = N.role = 0;
        N.retry_until = 0;
        N.s.token[0] = 0;
        G.alone = 1;
        G.alone_me = me;
        G.alone_until = SDL_GetTicks() + 6000;
        bot_init(&G.bot, &BOT_COMPANION, 1 - me, G.seed ^ (uint32_t)G.camp.game.tick ^ 0x5eedu);
        campaign_set_split(&G.camp, 0);
        G.scene.view_on = 0;
        printf("Nätspel: %s%s\n", str_get(STR_NET_ALONE), str_get(scene_fig_name(G.camp.game.players[1 - me].b.type)));
        fflush(stdout);
        return;
    }
    if (N.fd >= 0) close(N.fd);
    N.fd = -1;
    N.begun = 0;
    N.role = 0;
    N.retry_until = 0;
    N.s.token[0] = 0;
    G.scene.view_on = 0;
    printf("Nätspel: %s\n", str_get(why));
    fflush(stdout);
    to_title();
}

/* Bytes in and out, and the start of the chase once both are here. */
static void net_pump(void)
{
    uint8_t buf[NET_OUT_MAX];
    int n;
    if (N.retry_until) { /* connecting again with the token, once a second */
        static Uint64 next;
        if (SDL_GetTicks() > N.retry_until) { N.retry_until = 0; N.s.token[0] = 0; net_end(STR_MENU_NET_GONE); return; }
        if (N.fd >= 0 || SDL_GetTicks() < next) goto read;
        next = SDL_GetTicks() + 1000;
        if (net_connect(N.spec) != 0) return;
    }
read:
    if (N.fd < 0) return;
    while ((n = (int)read(N.fd, buf, sizeof buf)) > 0) {
        int at = 0;
        if (N.head) {
            at = net_head(buf, n);
            if (at < 0) { N.s.token[0] = 0; N.retry_until = 0; net_end(N.role ? STR_MENU_NET_GONE : STR_MENU_NET_NONE); return; }
            if (N.head) continue;
        }
        net_feed(&N.s, buf + at, n - at);
    }
    /* the other said goodbye (and the relay closes then): net_frame first plays the steps whose keys came before it */
    if (N.begun && N.s.status == NET_GONE && net_ready(&N.s)) return;
    if (n == 0 || (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) {
        if (N.role && N.s.token[0] && N.s.status < NET_DESYNC) { /* the relay holds the game a while */
            close(N.fd);
            N.fd = -1;
            if (!N.retry_until) {
                N.retry_until = SDL_GetTicks() + 55000;
                printf("Nätspel: %s\n", str_get(STR_NET_RECONNECTING));
                fflush(stdout);
            }
            return;
        }
        net_end(N.role ? STR_MENU_NET_GONE : STR_MENU_NET_NONE);
        return;
    }
    if (!N.role || N.head) return;
    if (N.s.status == NET_DESYNC) {
        uint8_t out[64];
        int k;
        net_report(&N.s, (uint32_t)(G.camp.progress.level >= 0 ? LEVELS[G.camp.progress.level].id : 0));
        while ((k = net_take(&N.s, out, sizeof out)) > 0)
            if (write(N.fd, out, (size_t)k) < 0) break;
    }
    if (N.s.status >= NET_DESYNC) {
        net_end(N.s.status == NET_DESYNC ? STR_MENU_NET_DESYNC : N.s.status == NET_MISMATCH ? STR_MENU_NET_OTHER : STR_MENU_NET_GONE);
        return;
    }
    if (N.role == 1 && N.s.status == NET_START_WAIT && !N.s.started) {
        net_start st;
        memset(&st, 0, sizeof st);
        st.seed = (uint32_t)SDL_GetPerformanceCounter() | 1;
        st.host_player = PLAYER_LASSE;
        st.pair = (uint8_t)G.menu.pair; /* the host's "Välj två" */
        net_start_game(&N.s, &st);
    }
    if (N.s.started && !N.begun) {
        progress_t p;
        N.begun = 1;
        bot_init(&G.bot3, &BOT_COMPANION, 2, N.s.start.seed ^ 0x7e1a7u); /* as msnt_net_begin in web_api.c */
        bot_follow(&G.bot3, PLAYER_LASSE);
        if (N.s.start.cont && progress_unpack(&p, N.s.start.progress, NET_START_BYTES) == 0) campaign_continue(&G.camp, &p, N.s.start.seed);
        else campaign_new(&G.camp, N.s.start.seed);
        campaign_set_pair(&G.camp, N.s.start.pair); /* the host's choice */
        campaign_set_split(&G.camp, 1); /* a picture each */
        G.menu.players = PLAYERS_TWO;
        close_menu();
        printf("Nätspel: du spelar %s\n", N.s.me == PLAYER_LASSE ? "Lasse" : "Majken");
        fflush(stdout);
    }
    while ((n = net_take(&N.s, buf, sizeof buf)) > 0)
        if (write(N.fd, buf, (size_t)n) < 0) break;
}

static void net_frame(Uint64 elapsed)
{
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    input_t keys = (input_t)(read_player(ks, 0) | read_player(ks, 1));
    int ticks = 0, n;
    input_t in[NUM_PLAYERS] = { 0 }; /* (net_next fills two: the third is read on the pages before the first level too) */
    G.accumulator += elapsed;
    while (G.accumulator >= G.step_ticks && ticks < 5) {
        if (!net_local(&N.s, keys)) { /* the other machine lags behind */
            G.accumulator = 0;
            break;
        }
        G.accumulator -= G.step_ticks;
        ticks++;
    }
    if (G.accumulator > G.step_ticks * 5) G.accumulator = 0;
    for (n = 0; n < 8 && net_ready(&N.s); n++) {
        int was_playing = in_level();
        net_next(&N.s, in);
        if (G.camp.game.player_count > 2) in[2] = in_level() ? bot_input(&G.bot3, &G.camp.game) : 0; /* the trio's third */
        campaign_step(&G.camp, in);
        net_after_step(&N.s, game_hash(&G.camp.game));
        after_step(was_playing);
        if (in_level()) scene_follow_view(&G.scene, &G.camp.game, N.s.me, !was_playing);
    }
    if (G.camp.mode == CAMP_OVER) {
        if (N.s.status != NET_GONE) { /* (not net_pump: it could act on the other's goodbye) */
            uint8_t out[NET_OUT_MAX];
            int k;
            net_bye(&N.s);
            while ((k = net_take(&N.s, out, sizeof out)) > 0)
                if (write(N.fd, out, (size_t)k) < 0) break;
        }
        net_end(STR_MENU_NET_TITLE);
    }
}

/* The window is closed in the middle of a chase: say goodbye, or the relay holds the game a
   minute for a connection it takes for broken. */
static void net_quit(void)
{
    uint8_t buf[NET_OUT_MAX];
    int k, i;
    if (!N.begun || N.fd < 0) return;
    if (N.s.status < NET_DESYNC) {
        net_bye(&N.s);
        while ((k = net_take(&N.s, buf, sizeof buf)) > 0)
            if (write(N.fd, buf, (size_t)k) < 0) break;
        /* (closing with bytes unread would reset the connection and could lose the goodbye) */
        shutdown(N.fd, SHUT_WR);
        for (i = 0; i < 20; i++) {
            k = (int)read(N.fd, buf, sizeof buf);
            if (k == 0 || (k < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) break;
            if (k < 0) SDL_Delay(10);
        }
    }
    close(N.fd);
    N.fd = -1;
}
#else
static void net_pump(void) {}
static void net_frame(Uint64 elapsed) { (void)elapsed; }
#endif

static void frame(void)
{
    Uint64 now = SDL_GetPerformanceCounter();
    Uint64 elapsed = now - G.last;
    int ms = (int)(elapsed * 1000 / SDL_GetPerformanceFrequency());
    int steps = 0;
    G.last = now;
    if (ms > 250) ms = 250;

    handle_events();
    net_pump();

    if (NET_ON) {
        net_frame(elapsed);
        scene_update(&G.scene, ms);
    } else if (G.overlay == OVERLAY_NONE) {
        input_t keys[NUM_PLAYERS], in[NUM_PLAYERS];
        read_keys(keys);
        G.accumulator += elapsed;
        /* Fixed steps: 50 per second, at most 5 per frame so a slow frame does not snowball. */
        while (G.accumulator >= G.step_ticks && steps < 5 && G.camp.mode != CAMP_OVER && G.camp.mode != CAMP_TITLE) {
            int was_playing = in_level();
            step_input(in, keys); /* the bot decides every step */
            if (G.camp.easy != (G.menu.easy == 1)) campaign_set_easy(&G.camp, G.menu.easy == 1); /* (never over the network) */
            campaign_step(&G.camp, in);
            after_step(was_playing);
            G.accumulator -= G.step_ticks;
            steps++;
        }
        if (G.accumulator > G.step_ticks * 5) G.accumulator = 0;
        local_line();
        if (G.camp.saves != G.saves) {
            G.saves = G.camp.saves;
            if (!G.alone) save_progress(); /* (a chase from the network: this computer's own stays) */
        }
        if (G.camp.mode == CAMP_TITLE) to_title(); /* a bonus level played again is over */
        if (G.camp.mode == CAMP_OVER) {
            if (!G.alone) remove(G.save_path); /* the whole story is told: nothing to continue */
            to_end();
        }
        scene_update(&G.scene, ms);
    } else {
        G.accumulator = 0;
        scene_update(&G.scene, ms); /* the title's play goes on */
    }
    audio_pump(G.overlay == OVERLAY_NONE || NET_ON, (int32_t)(G.accumulator * MUSIC_RATE / SDL_GetPerformanceFrequency()));

    /* the detail level, the first time: low if the first 3 s of play run under 24 frames a second */
    if (G.overlay == OVERLAY_NONE && G.camp.mode == CAMP_PLAY && !G.detail_decided && !NET_ON) {
        G.trial_frames++;
        G.trial_ms += ms;
        if (G.trial_ms >= 3000) {
            if (G.trial_frames * 1000 / G.trial_ms < 24) G.scene.low_detail = G.menu.low_detail = 1;
            G.detail_decided = 1;
            save_settings();
        }
    }
    G.frames++;
    G.fps_ms += ms;
    if (G.fps_ms >= 1000) {
        G.scene.fps = G.frames;
        G.frames = 0;
        G.fps_ms -= 1000;
    }

    scene_set_level(&G.scene, shown_level());
    if (scene_palette_serial() != G.palette_serial) set_palette();
    if (G.overlay == OVERLAY_TITLE) {
        scene_draw_page(&G.scene, &G.surface, -1, G.overlay);
        play_title_sounds();
    }
    else if (G.camp.mode == CAMP_PAGE) {
        G.scene.page_more = campaign_page_more(&G.camp);
        scene_draw_page(&G.scene, &G.surface, G.camp.page, G.overlay);
    }
    else {
        scene_set_lanterns(&G.scene, G.camp.level.check_count, G.camp.level.check_x, G.camp.check_next);
        G.scene.matches1 = campaign_matches(&G.camp) + 1; /* the brave setting's box (0: off) */
        scene_draw(&G.scene, &G.camp.game, &G.surface, G.overlay);
    }
    present();
}

#ifdef __EMSCRIPTEN__
static void web_frame(void) { frame(); }
#endif

int main(int argc, char **argv)
{
    int scale = 2;
    (void)argc;
    (void)argv;

    if (level_load(&G.level, LEVELS[0].data, *LEVELS[0].size) != 0) {
        fprintf(stderr, "could not load level\n");
        return 1;
    }
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
#ifdef __EMSCRIPTEN__
    scale = 1;
#endif
    G.window = SDL_CreateWindow("Midsommarnattens tjuv", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                SCREEN_W * scale, SCREEN_H * scale, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    G.renderer = SDL_CreateRenderer(G.window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!G.window || !G.renderer) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    SDL_RenderSetLogicalSize(G.renderer, SCREEN_W, SCREEN_H);
    G.texture = SDL_CreateTexture(G.renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_W, SCREEN_H);

    s8_init(&G.surface, G.pixels, SCREEN_W, SCREEN_W, SCREEN_H);
    scene_init(&G.scene);
    G.scene.menu = &G.menu;
    G.menu.sound = -1; /* until the sound has started, below */
    G.menu.music = MUSIC_SOMETIMES;
    G.menu.key_name = key_name;
    menu_set_default_keys(&G.menu, DEFAULT_KEYS);
#ifdef __EMSCRIPTEN__
    G.menu.can_quit = 0;
#else
    G.menu.can_quit = 1;
    G.menu.can_fullscreen = 1;
#endif
    set_palette();

    {
        char *dir = SDL_GetPrefPath("arcadesv", "Midsommarnattens tjuv");
        if (dir) {
            snprintf(G.save_path, sizeof G.save_path, "%sframsteg.bin", dir);
            snprintf(G.settings_path, sizeof G.settings_path, "%sinstallningar.bin", dir);
            snprintf(G.records_path, sizeof G.records_path, "%srekord.bin", dir);
            SDL_free(dir);
        }
    }
    if (getenv("MSNT_SHOT")) {
        scripted_frames();
        SDL_Quit();
        return 0;
    }
    audio_init();
    if (A.dev) G.menu.sound = 1;
    load_settings();
    apply_jul();
    if (G.menu.fullscreen && G.menu.can_fullscreen) set_fullscreen(1);
    load_records();
    to_title();
#ifndef __EMSCRIPTEN__
    if (getenv("MSNT_NET") && net_connect(getenv("MSNT_NET")) != 0) {
        fprintf(stderr, "Nätspel: kommer inte fram till reläet %s\n", getenv("MSNT_NET"));
        return 1;
    }
#endif
    G.step_ticks = SDL_GetPerformanceFrequency() / STEPS_PER_SECOND;
    G.last = SDL_GetPerformanceCounter();
    G.running = 1;

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(web_frame, 0, 1);
#else
    while (G.running) frame();
    net_quit();
    SDL_Quit();
#endif
    return 0;
}

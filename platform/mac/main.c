/*
 * Mac OS shell (System 7.5 and later, PowerPC, built with Retro68). Like the SDL shell it only
 * handles the screen, timing, keys and sound; every rule is in core/ and every pixel is drawn
 * by platform/common into an 8-bit buffer.
 *
 * Screen: the main screen is switched to 256 colours while the game runs (and restored on
 * quit), the menu bar is hidden, and a black window covers the screen with the 640x480 game
 * in the middle. The frame is drawn into an offscreen GWorld that uses the game palette.
 * When the screen's colour table matches that palette exactly, a custom blitter copies the
 * GWorld straight into screen memory; otherwise CopyBits does it, which also maps colours.
 *
 * Keys: GetKeys reads the whole keyboard every frame, so both players' held keys always work.
 * Events are used for suspend/resume, the menus (platform/common/menu.c), R, F1, F2 and Command-Q.
 *
 * Network play (docs/NATVERK.md): lockstep (platform/net/) over AppleTalk to another Mac, or
 * over MacTCP to the relay (macnet.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Quickdraw.h>
#include <Windows.h>
#include <Menus.h>
#include <Fonts.h>
#include <Dialogs.h>
#include <TextEdit.h>
#include <Events.h>
#include <Sound.h>
#include <Timer.h>
#include <LowMem.h>
#include <MacMemory.h>
#include <ToolUtils.h>
#include <Files.h>
#include <OSUtils.h>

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
#include "lockstep.h"
#include "macnet.h"
#include "relay_addr.h"

/* Not in Retro68's Multiversal headers, but exported by InterfaceLib or defined by Apple. */
typedef struct { unsigned long hi, lo; } msnt_wide;
extern pascal void Microseconds(msnt_wide *t);
#define rate11khz 0x2B7745D1UL /* 11127.27 Hz as 16.16 */
#define initMono 0x0080
#define gdDevType 0
#define suspendResumeMessage 1
#define resumeFlag 1


/* ---------------------------------------------------------------- key codes (Apple keyboard) */

enum {
    K_A = 0x00, K_S = 0x01, K_D = 0x02, K_W = 0x0D, K_E = 0x0E, K_R = 0x0F, K_Q = 0x0C,
    K_RETURN = 0x24, K_SPACE = 0x31, K_ESCAPE = 0x35, K_KP_ENTER = 0x4C, K_F1 = 0x7A, K_F2 = 0x78, K_M = 0x2E, K_F = 0x03,
    K_LEFT = 0x7B, K_RIGHT = 0x7C, K_DOWN = 0x7D, K_UP = 0x7E, K_NONE = 0xFF
};

/* The default keys; the player can choose others on the keys screen (menu.h), and they are
   kept with the settings as Apple key codes. Shift and Command are never game keys (see the
   design document), and neither are the keys the shell itself uses (Esc, R, F1, F2, M, F). */
static const int DEFAULT_KEYS[2][KA_COUNT] = {
    { K_A, K_D, K_W, K_S, K_E },
    { K_LEFT, K_RIGHT, K_UP, K_DOWN, K_RETURN },
};

static int key_allowed(int code, int modifiers)
{
    if (modifiers & (cmdKey | shiftKey)) return 0;
    switch (code) {
    case K_ESCAPE: case K_R: case K_F1: case K_F2: case K_M: case K_F:
    case 0x36: case 0x37: case 0x38: case 0x39: case 0x3A: case 0x3B: case 0x3C: case 0x3D: case 0x3E:
        return 0; /* Command, Shift, Caps Lock, Option and Control */
    default:
        return code >= 0 && code < 0x80;
    }
}

/* The key's name on the keys screen: the character it gives on this Mac's keyboard layout
   (KCHR), so a Swedish keyboard shows Å, Ä and Ö. */
static const char *key_name(int code)
{
    static const struct { uint8_t code; const char *name; } NAMES[] = {
        { K_LEFT, "←" }, { K_RIGHT, "→" }, { K_UP, "↑" }, { K_DOWN, "↓" }, { K_RETURN, "Enter" },
        { K_KP_ENTER, "Enter (num)" }, { 0x30, "Tab" }, { 0x33, "Delete" }, { 0x47, "Clear" },
        { 0x41, "Num ." }, { 0x43, "Num *" }, { 0x45, "Num +" }, { 0x4B, "Num /" }, { 0x4E, "Num -" },
        { 0x51, "Num =" }, { 0x52, "Num 0" }, { 0x53, "Num 1" }, { 0x54, "Num 2" }, { 0x55, "Num 3" },
        { 0x56, "Num 4" }, { 0x57, "Num 5" }, { 0x58, "Num 6" }, { 0x59, "Num 7" }, { 0x5B, "Num 8" },
        { 0x5C, "Num 9" }, { 0x63, "F3" }, { 0x76, "F4" }, { 0x60, "F5" }, { 0x61, "F6" }, { 0x62, "F7" },
        { 0x64, "F8" }, { 0x65, "F9" }, { 0x6D, "F10" }, { 0x67, "F11" }, { 0x6F, "F12" }, { 0x69, "F13" },
        { 0x6B, "F14" }, { 0x71, "F15" }, { 0x72, "Help" }, { 0x73, "Home" }, { 0x74, "Page Up" },
        { 0x75, "Del" }, { 0x77, "End" }, { 0x79, "Page Down" },
    };
    /* Mac Roman letters the fonts have, upper case, in UTF-8 */
    static const struct { uint8_t mac; const char *utf8; } ROMAN[] = {
        { 0x80, "Ä" }, { 0x81, "Å" }, { 0x83, "É" }, { 0x85, "Ö" }, { 0x86, "Ü" }, { 0x8A, "Ä" },
        { 0x8C, "Å" }, { 0x8E, "É" }, { 0x9A, "Ö" }, { 0x9F, "Ü" },
    };
    static char buf[16];
    unsigned i;
    uint32_t state = 0;
    Ptr kchr;
    unsigned ch;
    if (code == K_SPACE) return str_get(STR_KEY_SPACE);
    for (i = 0; i < sizeof NAMES / sizeof NAMES[0]; i++)
        if (NAMES[i].code == code) return NAMES[i].name;
    kchr = (Ptr)GetScriptManagerVariable(smKCHRCache);
    ch = kchr ? (unsigned)(KeyTranslate(kchr, (uint16_t)code, &state) & 0xFF) : 0;
    if (ch > 32 && ch < 127) {
        buf[0] = (char)(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
        buf[1] = 0;
        return buf;
    }
    for (i = 0; i < sizeof ROMAN / sizeof ROMAN[0]; i++)
        if (ROMAN[i].mac == ch) return ROMAN[i].utf8;
    snprintf(buf, sizeof buf, "#%d", code);
    return buf;
}

static int key_down(const unsigned char *km, int code)
{
    if (code < 0 || code >= 0x80) return 0;
    if (code == K_RETURN && ((km[K_KP_ENTER >> 3] >> (K_KP_ENTER & 7)) & 1)) return 1; /* the keypad's Enter too */
    return (km[code >> 3] >> (code & 7)) & 1;
}

/* One player's keys (menu_t.keys[player]) as the core's input bits. */
static input_t read_player(const unsigned char *km, const int *k)
{
    input_t in = 0;
    if (key_down(km, k[KA_LEFT])) in |= IN_LEFT;
    if (key_down(km, k[KA_RIGHT])) in |= IN_RIGHT;
    if (key_down(km, k[KA_JUMP])) in |= IN_JUMP;
    if (key_down(km, k[KA_DOWN])) in |= IN_DOWN;
    if (key_down(km, k[KA_ATTACK])) in |= IN_ATTACK;
    return in;
}

/* ---------------------------------------------------------------- state */

static struct {
    WindowPtr window;
    GWorldPtr gworld;
    PixMapHandle gpix;
    CTabHandle ctab;
    PaletteHandle palette;
    GDHandle device;
    short old_depth;
    short old_mbar;
    RgnHandle mbar_rgn;
    Rect game_rect; /* global coordinates of the 640x480 game area */
    long device_seed; /* screen colour table seed when `direct` was last decided */
    int direct; /* 1: custom blitter into screen memory */
    surface8 surface;
    campaign_t camp;
    int saves; /* campaign saves already written */
    records_t records; /* the player's own (records.h) */
    scene_t scene;
    scene_overlay overlay;
    menu_t menu;
    bot_t bot; /* the other player when one person plays */
    bot_t bot3; /* the trio's Stina (place 2): always the computer here; over the network asked
                   once a step on both machines (lockstep.h, net_start.pair) */
    takeover_t takeover; /* two at one keyboard: the computer plays a figure left alone */
    int alone; /* over the network the other is gone for good: this one plays on with the computer */
    int alone_me; /* (the figure this one plays then) */
    unsigned long alone_until; /* the line saying so shows until then (TickCount) */
    input_t held[NUM_PLAYERS]; /* keys still down from the menu: ignored until let go */
    int running, in_front;
    int full_blit; /* copy every row next frame, not just the changed ones */
    unsigned palette_serial; /* scene_palette_serial() when the colours were last set */
    /* detail: the first 3 seconds of play are measured; below 24 fps the merged background
       layers are used from then on */
    int detail_decided;
    unsigned long trial_frames, trial_us, trial_fps10;
    uint32_t seed;
    /* timing, written to "MSNT timing" on quit */
    unsigned long frames, steps, draw_us, blit_us, total_ms;
    /* memory, also written there: free in the heap at the start and at its lowest, and the
       largest block that could still be had then (docs/planer/PLAN_SPELET.md, "Minne på Mac") */
    long mem_start, mem_low, block_low;
    int mem_low_level;
} G;

extern long art_res_held_max; /* art_res.c */
extern int art_res_misses;

static int shown_level(void);

/* Once a second, after a frame is drawn: how much of the heap is left. */
static void mem_sample(void)
{
    long free_now = FreeMem();
    if (!G.mem_low || free_now < G.mem_low) {
        G.mem_low = free_now;
        G.mem_low_level = shown_level();
    }
    if (free_now <= G.mem_low) G.block_low = MaxBlock();
}

static unsigned long now_us(void)
{
    msnt_wide t;
    Microseconds(&t);
    return t.lo;
}

/* ---------------------------------------------------------------- sound */

#define SOUND_CHANNELS 2

static SndChannelPtr channels[SOUND_CHANNELS];
static SoundHeaderPtr sounds[SFX_COUNT];
static int next_channel;

static void sound_init(void)
{
    int i;
    for (i = 0; i < SOUND_CHANNELS; i++)
        if (SndNewChannel(&channels[i], sampledSynth, initMono, NULL) != noErr) channels[i] = NULL;
    for (i = 0; i < SFX_COUNT; i++) {
        int n = sfx_length(i);
        SoundHeaderPtr h = (SoundHeaderPtr)NewPtrClear(sizeof(SoundHeader) + n);
        if (!h) continue;
        h->samplePtr = NULL; /* samples follow the header */
        h->length = n;
        h->sampleRate = rate11khz;
        h->encode = stdSH;
        h->baseFrequency = 60;
        sfx_render(i, (uint8_t *)h->sampleArea);
        sounds[i] = h;
    }
}

/* Sound Manager 3.0 commands (Mac OS 7.5 has them; the headers here do not) */
enum { msnt_volumeCmd = 46, msnt_rateMultiplierCmd = 86 };
static sfx_gate gate;

static void sound_play(int id)
{
    SndCommand c;
    SndChannelPtr ch;
    int32_t rate, gain;
    if (id < 0 || id >= SFX_COUNT || !sounds[id]) return;
    if (!gate.rng) sfx_gate_init(&gate, (uint32_t)TickCount() * 2654435761u + 1);
    gain = sfx_gate_play(&gate, id, (uint32_t)(now_us() / 1000), &rate);
    if (!gain) return; /* it started only a moment ago */
    ch = channels[next_channel];
    next_channel = (next_channel + 1) % SOUND_CHANNELS;
    if (!ch) return;
    c.cmd = quietCmd; c.param1 = 0; c.param2 = 0;
    SndDoImmediate(ch, &c);
    c.cmd = flushCmd;
    SndDoImmediate(ch, &c);
    /* a little higher or lower, and softer on quick repeats (both ignored by an older Sound Manager) */
    c.cmd = msnt_rateMultiplierCmd; c.param1 = 0; c.param2 = (long)rate;
    SndDoImmediate(ch, &c);
    c.cmd = msnt_volumeCmd; c.param1 = 0; c.param2 = (long)gain << 16 | gain;
    SndDoImmediate(ch, &c);
    c.cmd = bufferCmd; c.param1 = 0; c.param2 = (long)sounds[id];
    SndDoImmediate(ch, &c);
}

/*
 * The music plays through its own channel with a Sound Manager double buffer. Its callback
 * runs at interrupt time, so it only copies: the main loop renders the music into a ring
 * a little ahead (music_pump), and the callback takes the next MUSIC_DB_FRAMES from it.
 */
static int in_level(void);

#define MUSIC_RING 8192 /* a power of two */
#define MUSIC_DB_FRAMES 512
#define MUSIC_FILL 2048 /* samples kept in the ring: about 0.18 s */

static music_t music;
static uint8_t music_ring[MUSIC_RING];
static volatile unsigned long ring_write, ring_read; /* samples written and taken, ever */
static SndChannelPtr music_chan;
static SndDoubleBufferHeader music_dbh;
static SndDoubleBackUPP music_back_upp;

static pascal void music_back(SndChannelPtr chan, SndDoubleBufferPtr db)
{
    unsigned long avail = ring_write - ring_read, r = ring_read;
    long i;
    (void)chan;
    for (i = 0; i < MUSIC_DB_FRAMES; i++)
        db->dbSoundData[i] = (unsigned long)i < avail ? music_ring[(r + (unsigned long)i) & (MUSIC_RING - 1)] : 128;
    ring_read = r + (avail < MUSIC_DB_FRAMES ? avail : MUSIC_DB_FRAMES);
    db->dbNumFrames = MUSIC_DB_FRAMES;
    db->dbFlags |= dbBufferReady;
}

/* Keeps the ring filled. `running`: a level is being stepped; `since_us`: time since the last step. */
static void music_pump(int running, unsigned long since_us)
{
    unsigned long queued = ring_write - ring_read;
    if (!music_chan) return;
    music.paused = G.overlay == OVERLAY_PAUSE && in_level();
    while (queued < MUSIC_FILL) {
        uint8_t chunk[256];
        unsigned long w = ring_write;
        int32_t ahead = (int32_t)(queued + MUSIC_DB_FRAMES + since_us * MUSIC_RATE / 1000000UL);
        int i;
        music_set_mode(&music, G.menu.music);
        music_set_jul(&music, str_jul());
        music_track(&music, &G.camp, running, ahead);
        music_render(&music, chunk, sizeof chunk);
        if (!G.menu.sound) memset(chunk, 128, sizeof chunk);
        for (i = 0; i < (int)sizeof chunk; i++) music_ring[(w + (unsigned long)i) & (MUSIC_RING - 1)] = chunk[i];
        ring_write = w + sizeof chunk;
        queued += sizeof chunk;
    }
}

static void music_start(void)
{
    int i;
    music_init(&music);
    if (SndNewChannel(&music_chan, sampledSynth, initMono, NULL) != noErr) {
        music_chan = NULL;
        return;
    }
    music_back_upp = NewSndDoubleBackUPP(music_back);
    music_dbh.dbhNumChannels = 1;
    music_dbh.dbhSampleSize = 8;
    music_dbh.dbhCompressionID = 0;
    music_dbh.dbhPacketSize = 0;
    music_dbh.dbhSampleRate = rate11khz;
    music_dbh.dbhDoubleBack = music_back_upp;
    for (i = 0; i < 2; i++) {
        SndDoubleBufferPtr db = (SndDoubleBufferPtr)NewPtrClear(sizeof(SndDoubleBuffer) + MUSIC_DB_FRAMES);
        if (!db) {
            SndDisposeChannel(music_chan, true);
            music_chan = NULL;
            return;
        }
        music_dbh.dbhBufferPtr[i] = db;
    }
    music_pump(0, 0);
    music_back(music_chan, music_dbh.dbhBufferPtr[0]);
    music_back(music_chan, music_dbh.dbhBufferPtr[1]);
    if (SndPlayDoubleBuffer(music_chan, &music_dbh) != noErr) {
        SndDisposeChannel(music_chan, true);
        music_chan = NULL;
    }
}

static void sound_quit(void)
{
    int i;
    for (i = 0; i < SOUND_CHANNELS; i++)
        if (channels[i]) SndDisposeChannel(channels[i], true);
    if (music_chan) SndDisposeChannel(music_chan, true);
}

/* ---------------------------------------------------------------- screen */

static void menu_bar_hide(void)
{
    Rect r;
    if (G.mbar_rgn) return;
    G.old_mbar = LMGetMBarHeight();
    r = qd.screenBits.bounds;
    r.bottom = r.top + G.old_mbar;
    G.mbar_rgn = NewRgn();
    RectRgn(G.mbar_rgn, &r);
    UnionRgn(GetGrayRgn(), G.mbar_rgn, GetGrayRgn());
    LMSetMBarHeight(0);
}

static void menu_bar_show(void)
{
    if (!G.mbar_rgn) return;
    LMSetMBarHeight(G.old_mbar);
    DiffRgn(GetGrayRgn(), G.mbar_rgn, GetGrayRgn());
    DisposeRgn(G.mbar_rgn);
    G.mbar_rgn = NULL;
    DrawMenuBar();
}

static short device_depth(void) { return (**(**G.device).gdPMap).pixelSize; }

static void depth_set_8(void)
{
    G.old_depth = device_depth();
    if (G.old_depth != 8 && HasDepth(G.device, 8, 1 << gdDevType, 1 << gdDevType))
        SetDepth(G.device, 8, 1 << gdDevType, 1 << gdDevType);
}

static void depth_restore(void)
{
    if (G.old_depth && device_depth() != G.old_depth)
        SetDepth(G.device, G.old_depth, 1 << gdDevType, 1 << gdDevType);
}

/* Decide whether the screen's colours are exactly the game palette, so raw bytes can be copied. */
static void check_direct(void)
{
    PixMapHandle pm = (**G.device).gdPMap;
    CTabHandle dev = (**pm).pmTable;
    const rgb8 *pal = scene_palette();
    Rect b = (**pm).bounds;
    int i, ok = (**pm).pixelSize == 8 && (**dev).ctSize == 255;
    /* a screen smaller than the game: the blitter would write outside it; CopyBits clips */
    if (G.game_rect.left < b.left || G.game_rect.top < b.top || G.game_rect.right > b.right || G.game_rect.bottom > b.bottom) ok = 0;
    for (i = 0; ok && i < 256; i++) {
        const RGBColor *c = &(**dev).ctTable[i].rgb;
        if ((c->red >> 8) != pal[i].r || (c->green >> 8) != pal[i].g || (c->blue >> 8) != pal[i].b) ok = 0;
    }
    G.direct = ok;
    G.device_seed = (**dev).ctSeed;
}

/* The region's colours (scene_palette), for the offscreen frame and the window: they change
   behind a story page, when a level of another region comes. */
static void palette_apply(void)
{
    const rgb8 *pal = scene_palette();
    CTabHandle gt = G.gpix ? (**G.gpix).pmTable : NULL;
    int i;
    for (i = 0; i < 256; i++) {
        (**G.ctab).ctTable[i].value = i;
        (**G.ctab).ctTable[i].rgb.red = pal[i].r * 257;
        (**G.ctab).ctTable[i].rgb.green = pal[i].g * 257;
        (**G.ctab).ctTable[i].rgb.blue = pal[i].b * 257;
        if (gt && gt != G.ctab) (**gt).ctTable[i] = (**G.ctab).ctTable[i];
    }
    (**G.ctab).ctSeed = GetCTSeed();
    if (gt && gt != G.ctab) CTabChanged(gt);
    G.palette_serial = scene_palette_serial();
    if (!G.palette) return; /* screen_init sets up the window's palette itself */
    CTab2Palette(G.ctab, G.palette, pmTolerant | pmExplicit, 0);
    ActivatePalette(G.window);
    check_direct();
    G.full_blit = 1;
}

static int screen_init(void)
{
    Rect screen, bounds;
    static unsigned char no_title[1] = { 0 };

    G.device = GetMainDevice();
    depth_set_8();
    menu_bar_hide();

    /* the game palette, as a colour table for the GWorld and a palette for the window */
    G.ctab = (CTabHandle)NewHandleClear(sizeof(ColorTable) + 255 * sizeof(ColorSpec));
    if (!G.ctab) return -1;
    (**G.ctab).ctFlags = 0;
    (**G.ctab).ctSize = 255;
    palette_apply();

    screen = (**G.device).gdRect;
    G.window = NewCWindow(NULL, &screen, no_title, true, plainDBox, (WindowPtr)-1L, false, 0);
    if (!G.window) return -1;
    SetPort(G.window);
    G.palette = NewPalette(256, G.ctab, pmTolerant | pmExplicit, 0);
    SetPalette(G.window, G.palette, true);
    ActivatePalette(G.window);
    PaintRect(&G.window->portRect);

    G.game_rect.left = screen.left + ((screen.right - screen.left) - SCREEN_W) / 2;
    G.game_rect.top = screen.top + ((screen.bottom - screen.top) - SCREEN_H) / 2;
    G.game_rect.left &= ~7; /* 8-byte aligned rows for the blitter */
    G.game_rect.right = G.game_rect.left + SCREEN_W;
    G.game_rect.bottom = G.game_rect.top + SCREEN_H;

    SetRect(&bounds, 0, 0, SCREEN_W, SCREEN_H);
    if (NewGWorld(&G.gworld, 8, &bounds, G.ctab, NULL, 0) != noErr) return -1;
    G.gpix = GetGWorldPixMap(G.gworld);
    if (!LockPixels(G.gpix)) return -1;
    s8_init(&G.surface, (uint8_t *)GetPixBaseAddr(G.gpix), (**G.gpix).rowBytes & 0x3FFF, SCREEN_W, SCREEN_H);
    check_direct();
    return 0;
}

static void screen_quit(void)
{
    if (G.gworld) DisposeGWorld(G.gworld);
    if (G.window) DisposeWindow(G.window);
    menu_bar_show();
    depth_restore();
}

/*
 * Copies the frame to the screen: only the rows scene_draw marked as changed (most of the flat
 * sky and the plaques stay as they are), or every row after the screen was painted over.
 */
static void blit(void)
{
    PixMapHandle pm = (**G.device).gdPMap;
    const uint8_t *changed = G.scene.changed;
    int all = G.full_blit;
    if ((**(**pm).pmTable).ctSeed != G.device_seed) {
        check_direct();
        all = 1;
    }
    G.full_blit = 0;

    if (G.direct && G.in_front) {
        /* custom blitter: 8 bytes at a time straight into screen memory */
        long dst_row = (**pm).rowBytes & 0x3FFF;
        Rect b = (**pm).bounds;
        uint8_t *dst = (uint8_t *)(**pm).baseAddr + (long)(G.game_rect.top - b.top) * dst_row + (G.game_rect.left - b.left);
        const uint8_t *src = G.surface.pixels;
        int y;
        for (y = 0; y < SCREEN_H; y++) {
            const double *s = (const double *)src;
            double *d = (double *)dst;
            int x;
            if (!all && !changed[y]) {
                src += G.surface.pitch;
                dst += dst_row;
                continue;
            }
            for (x = 0; x < SCREEN_W / 8; x += 4) {
                double a = s[x], b2 = s[x + 1], c = s[x + 2], e = s[x + 3];
                d[x] = a; d[x + 1] = b2; d[x + 2] = c; d[x + 3] = e;
            }
            src += G.surface.pitch;
            dst += dst_row;
        }
    } else {
        Rect src, dst, game = G.game_rect;
        int y0, y1;
        SetPort(G.window);
        GlobalToLocal((Point *)&game.top);
        GlobalToLocal((Point *)&game.bottom);
        ForeColor(blackColor);
        BackColor(whiteColor);
        /* one CopyBits per band of changed rows */
        for (y0 = 0; y0 < SCREEN_H; y0 = y1) {
            if (!all && !changed[y0]) {
                y1 = y0 + 1;
                continue;
            }
            for (y1 = y0 + 1; y1 < SCREEN_H && (all || changed[y1]); y1++) {}
            SetRect(&src, 0, y0, SCREEN_W, y1);
            SetRect(&dst, game.left, game.top + y0, game.right, game.top + y1);
            CopyBits((BitMap *)*G.gpix, &G.window->portBits, &src, &dst, srcCopy, NULL);
        }
    }
}

/* ---------------------------------------------------------------- game */

/* Saved progress, "Midsommarnattens tjuv", and the settings, "Midsommarnattens tjuv val",
   in the Preferences folder. */
#define ON_SYSTEM_DISK ((short)0x8000) /* kOnSystemDisk, missing from the Retro68 headers */

static int pref_spec(FSSpec *spec, ConstStr255Param name)
{
    int16_t vref;
    int32_t dir;
    OSErr e;
    if (FindFolder(ON_SYSTEM_DISK, kPreferencesFolderType, true, &vref, &dir) != noErr) return -1;
    e = FSMakeFSSpec(vref, dir, name, spec);
    return e == noErr || e == fnfErr ? 0 : -1;
}

static int save_spec(FSSpec *spec) { return pref_spec(spec, "\pMidsommarnattens tjuv"); }

static int read_pref(ConstStr255Param name, void *b, long size)
{
    FSSpec spec;
    short ref;
    long n = size;
    OSErr e;
    if (pref_spec(&spec, name) != 0 || FSpOpenDF(&spec, fsRdPerm, &ref) != noErr) return -1;
    e = FSRead(ref, &n, b);
    FSClose(ref);
    return e == noErr && n == size ? 0 : -1;
}

/* Reads at most `size` bytes; returns how many, or -1. */
static long read_pref_upto(ConstStr255Param name, void *b, long size)
{
    FSSpec spec;
    short ref;
    long n = size;
    OSErr e;
    if (pref_spec(&spec, name) != 0 || FSpOpenDF(&spec, fsRdPerm, &ref) != noErr) return -1;
    e = FSRead(ref, &n, b);
    FSClose(ref);
    return e == noErr || e == eofErr ? n : -1;
}

static void write_pref(ConstStr255Param name, const void *b, long size)
{
    FSSpec spec;
    short ref;
    long n = size;
    if (pref_spec(&spec, name) != 0) return;
    FSpCreate(&spec, 'MSNT', 'pref', smSystemScript); /* fails harmlessly if it exists */
    if (FSpOpenDF(&spec, fsRdWrPerm, &ref) != noErr) return;
    SetEOF(ref, 0);
    FSWrite(ref, &n, b);
    FSClose(ref);
}

static int load_progress(progress_t *p)
{
    uint8_t b[PROGRESS_BYTES];
    long n = read_pref_upto("\pMidsommarnattens tjuv", b, sizeof b); /* an older save is shorter */
    return n > 0 ? progress_unpack(p, b, (int32_t)n) : -1;
}

static void save_progress(void)
{
    uint8_t b[PROGRESS_BYTES];
    progress_pack(&G.camp.progress, b);
    write_pref("\pMidsommarnattens tjuv", b, sizeof b);
}

/* players, sound and a detail level chosen by hand, kept between runs */
static void load_settings(void)
{
    uint8_t b[MENU_SETTINGS_BYTES];
    long n = read_pref_upto("\pMidsommarnattens tjuv val", b, sizeof b);
    if (n <= 0) return;
    if (menu_settings_unpack(&G.menu, b, (int)n) > 0) {
        G.scene.low_detail = G.menu.low_detail;
        G.detail_decided = 1;
    }
}

/* The Christmas night (docs/JUL.md): by the Mac's clock and the setting "Jul", its texts,
   music and snow */
static void apply_jul(void)
{
    unsigned long secs;
    DateTimeRec t;
    int on;
    GetDateTime(&secs);
    SecondsToDate(secs, &t);
    on = str_jul_on(G.menu.jul, t.month, t.day);
    G.menu.jul_season = str_jul_on(JUL_AUTO, t.month, t.day); /* the book asks then */
    str_set_jul(on);
    G.scene.jul = on;
    scene_invalidate(&G.scene);
}

static void save_settings(void)
{
    uint8_t b[MENU_SETTINGS_BYTES];
    menu_settings_pack(&G.menu, G.detail_decided, b);
    write_pref("\pMidsommarnattens tjuv val", b, sizeof b);
}

/* the player's own records (records.h), in a pref file of their own */
static void load_records(void)
{
    uint8_t b[RECORDS_BYTES];
    long n = read_pref_upto("\pMidsommarnattens tjuv rekord", b, sizeof b);
    if (n > 0) records_unpack(&G.records, b, (int)n);
}

static void save_records(void)
{
    uint8_t b[RECORDS_BYTES];
    records_pack(&G.records, b);
    write_pref("\pMidsommarnattens tjuv rekord", b, sizeof b);
}

static void forget_progress(void)
{
    FSSpec spec;
    if (save_spec(&spec) == 0) FSpDelete(&spec);
}

static int in_level(void) { return G.camp.mode == CAMP_PLAY || G.camp.mode == CAMP_DAWN || G.camp.mode == CAMP_LOST || G.camp.mode == CAMP_OUT || G.camp.mode == CAMP_BONUS; }

static void open_menu(int screen)
{
    progress_t p;
    G.menu.can_continue = load_progress(&p) == 0;
    G.menu.bonus_open = G.menu.can_continue ? (int)p.bonus_open : 0; /* the bonus levels played again from here */
    G.menu.saved_region = G.menu.can_continue && p.level >= 0 && p.level < LEVEL_COUNT ? (int)LEVELS[p.level].region : 1;
    /* the book's ways to find the friend: a code given or got, or a Mac near */
    G.menu.book_friends = 1 << BOOK_FRIEND_INVITE | 1 << BOOK_FRIEND_CODE | 1 << BOOK_FRIEND_NEAR;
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
    uint8_t km[16];
    GetKeys((void *)km);
    G.menu.screen = MENU_CLOSED;
    G.overlay = OVERLAY_NONE;
    /* the key that chose the item must not also jump or turn the page */
    G.held[0] = read_player(km, G.menu.keys[0]);
    G.held[1] = read_player(km, G.menu.keys[1]);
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
    G.seed = (uint32_t)TickCount() * 2654435761u + now_us() + 1u;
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
    G.seed = (uint32_t)TickCount() * 2654435761u + now_us() + 1u;
    if (load_progress(&p) != 0 || campaign_play_bonus(&G.camp, &p, G.menu.bonus_region, G.seed) != 0) return;
    campaign_set_pair(&G.camp, G.menu.pair);
    campaign_set_easy(&G.camp, G.menu.easy == 1);
    G.saves = G.camp.saves;
    save_settings();
    start_bot();
    close_menu();
}

/* ---------------------------------------------------------------- network play */

static struct {
    int active; /* on the net screen, or playing over the network */
    int role_known, begun;
    net_session s;
    uint32_t fingerprint;
    int connecting; /* hosting, joining or inviting: the link is taken */
    uint8_t head[64]; /* what the relay says first, as it comes (tools/relay/relay.mjs) */
    int head_n;
    unsigned long retry_until, retry_next; /* the connection broke: connecting again with the token */
    unsigned long last_rx; /* when the relay last sent anything */
    int polling; /* asking the relay who waits nearby */
    uint8_t poll[256];
    int poll_n;
    unsigned long poll_next;
    int at_peers; /* how many of the menu's peers are Macs over AppleTalk; the rest wait at the relay */
    char near_code[MENU_NET_PEERS][5];
    char near_name[MENU_NET_PEERS][MENU_NAME_MAX];
    int near_n;
    /* those who wait open to all, from the relay's list (docs/planer/PLAN_MEDSPELARE.md): asked for in
       turn with the nearby ones, as long as the relay has it */
    int poll_list; /* the question going on is for the list */
    unsigned long poll_began;
    int list_state; /* 0 not known yet, 1 the relay has the list, 2 an older relay */
    unsigned long list_next; /* an older relay: when to ask again */
    char list_code[MENU_NET_PEERS][5];
    char list_name[MENU_NET_PEERS][MENU_NAME_MAX];
    int list_n;
    int from_list; /* joining one chosen in the list: a 0 means someone else was first */
    int quick; /* quick play: a 0 means it cannot be had now */
    unsigned long seek_since; /* quick play, waiting: since when */
    char other[MENU_NAME_MAX]; /* the other one, and where it plays */
    char room[5]; /* the code of the room over the relay, "" on AppleTalk */
    unsigned long with_until, back_until;
    int was_lost;
} N;

/* the other one's name and where it plays, for the menu and the line at the top */
/* "Glada Ekorren (Mac) i Mossiga Gläntan": the name the relay made up, where it plays, and the
   room's made-up name when there is a code ("" for none) */
static void who(char *out, int max, const uint8_t *name, int n, int kind, const char *code)
{
    static const string_id KIND[] = { STR_NET_KIND_WEB, STR_NET_KIND_MAC, STR_NET_KIND_SDL };
    char room[40] = "";
    if (n > 24) n = 24;
    if (code && strlen(code) == 4) {
        snprintf(room, sizeof room, "%s", str_get(STR_NET_IN));
        str_room_name(atoi(code), room + strlen(room), (int)(sizeof room - strlen(room)));
    }
    if (n) snprintf(out, (size_t)max, "%.*s%s%s", n, (const char *)name, str_get(KIND[kind < 3 ? kind : 0]), room);
    else snprintf(out, (size_t)max, "%s%s%s", str_get(STR_NET_SOMEONE), str_get(KIND[kind < 3 ? kind : 0]), room);
}

static void net_message(int id)
{
    G.menu.net_msg = id;
    G.menu.net_rev++;
}

/* the relay on the internet, built in; "" when there is none */
static const char *relay_address(void) { return MSNT_RELAY_IP; }

static void net_flush(void)
{
    uint8_t buf[512];
    int n;
    if (!N.role_known) return;
    while ((n = net_take(&N.s, buf, sizeof buf)) > 0) link_write(buf, n);
}

/* Nobody is waited for any more, in no way: what the net screen's rows say of it. A new way of
   finding the other one drops the link of the old one, so this comes first then. */
static void net_wait_clear(void)
{
    N.from_list = N.quick = 0;
    N.seek_since = 0;
    if (G.menu.net_seeking || G.menu.net_seen[0] || G.menu.net_invite[0]) G.menu.net_rev++;
    G.menu.net_seeking = 0;
    G.menu.net_seen[0] = 0;
    G.menu.net_invite[0] = 0;
}

static void net_leave(void)
{
    if (N.begun) {
        net_bye(&N.s);
        net_flush();
    }
    link_close();
    link_stop_looking();
    N.active = N.role_known = N.begun = 0;
    N.connecting = N.polling = N.head_n = 0;
    N.retry_until = 0;
    N.s.token[0] = 0;
    N.near_n = N.at_peers = N.list_n = 0;
    net_wait_clear();
    N.other[0] = 0; /* (the next one may come over AppleTalk, with no name from the relay) */
    if (G.scene.net_line[0]) scene_invalidate(&G.scene);
    G.scene.net_line[0] = 0;
    G.menu.net_on = 0;
    G.scene.view_on = 0;
    G.menu.net_peers = 0;
}

/* The other is gone for good in a chase going on: play on alone, the computer as its figure.
   Nothing of it is saved. */
static void net_alone(void)
{
    int me = N.s.me;
    net_leave();
    G.alone = 1;
    G.alone_me = me;
    G.alone_until = TickCount() + 6 * 60;
    bot_init(&G.bot, &BOT_COMPANION, 1 - me, G.seed ^ (uint32_t)G.camp.game.tick ^ 0x5eedu);
    campaign_set_split(&G.camp, 0);
    campaign_net_page(&G.camp); /* a page on it first; the level goes on when it is turned */
    G.scene.view_on = 0;
    close_menu();
}

/* Back on the net screen with what went wrong, looking for Macs again. */
static void net_fail(int msg)
{
    if (N.begun && msg == STR_MENU_NET_GONE) {
        net_alone();
        return;
    }
    net_leave();
    open_menu(MENU_TITLE);
    G.menu.from = MENU_TITLE;
    menu_open(&G.menu, MENU_NET);
    N.active = 1;
    if (at_start() != 0 && msg == STR_MENU_NET_NO_REPLY) msg = STR_MENU_NET_NO_APPLETALK;
    net_message(msg);
}

/* A name from AppleTalk, in Mac Roman (my_name in macnet.c), as the UTF-8 the menu is drawn
   from: the letters the made-up names have, and '?' for any other above ASCII. */
static void roman_to_utf8(char *out, int max, const char *in)
{
    static const struct { uint8_t mac; const char *utf8; } ROMAN[] = {
        { 0x80, "Ä" }, { 0x81, "Å" }, { 0x83, "É" }, { 0x85, "Ö" }, { 0x86, "Ü" }, { 0x8A, "ä" },
        { 0x8C, "å" }, { 0x8E, "é" }, { 0x9A, "ö" }, { 0x9F, "ü" },
    };
    int n = 0;
    for (; *in; in++) {
        uint8_t ch = (uint8_t)*in;
        const char *u = "?";
        unsigned i;
        int len;
        if (ch < 0x80) {
            if (n + 1 >= max) break;
            out[n++] = (char)ch;
            continue;
        }
        for (i = 0; i < sizeof ROMAN / sizeof ROMAN[0]; i++)
            if (ROMAN[i].mac == ch) u = ROMAN[i].utf8;
        len = (int)strlen(u);
        if (n + len >= max) break;
        memcpy(out + n, u, (size_t)len);
        n += len;
    }
    out[n] = 0;
}

/* The menu's list: the Macs found over AppleTalk, then those who wait with a code at the relay
   on this Mac's network. */
static void peers_to_menu(void)
{
    char names[LINK_PEERS][LINK_NAME_MAX];
    int i, n, changed;
    n = at_peers(names);
    if (n > MENU_NET_PEERS) n = MENU_NET_PEERS;
    N.at_peers = n;
    changed = 0;
    for (i = 0; i < n; i++) {
        char name[MENU_NAME_MAX];
        roman_to_utf8(name, (int)sizeof name, names[i]);
        if (strcmp(name, G.menu.net_peer[i]) != 0) {
            memcpy(G.menu.net_peer[i], name, MENU_NAME_MAX);
            changed = 1;
        }
    }
    for (i = 0; i < N.near_n && n < MENU_NET_PEERS; i++, n++)
        if (strcmp(N.near_name[i], G.menu.net_peer[n]) != 0) {
            memcpy(G.menu.net_peer[n], N.near_name[i], MENU_NAME_MAX);
            changed = 1;
        }
    for (i = 0; i < N.list_n && n < MENU_NET_PEERS; i++, n++)
        if (strcmp(N.list_name[i], G.menu.net_peer[n]) != 0) {
            memcpy(G.menu.net_peer[n], N.list_name[i], MENU_NAME_MAX);
            changed = 1;
        }
    if (n != G.menu.net_peers) changed = 1;
    G.menu.net_peers = n;
    if (changed) menu_net_refresh(&G.menu);
}

/* An older relay, which has no list: no quick play or open invite; asked again in five minutes */
static void list_old(void)
{
    N.list_state = 2;
    N.list_next = TickCount() + 5 * 60 * 60;
    N.list_n = 0;
    if (G.menu.net_list_ok) {
        G.menu.net_list_ok = 0;
        menu_net_refresh(&G.menu);
    }
}

/* The list's rows (tools/relay/relay.mjs): LIST_MARK 0xA1, a count, and for each the four digits,
   its kind, flags, seconds waited (2 bytes), the length of its name and the name. One also
   among the nearby ones is shown only there. */
static void read_list(void)
{
    int k, at = 2, j;
    if (N.poll_n < 2 || N.poll[0] != 0xA1) { list_old(); return; }
    N.list_n = 0;
    for (k = 0; k < N.poll[1] && N.list_n < MENU_NET_PEERS && at + 9 <= N.poll_n; k++) {
        int len = N.poll[at + 8], secs = N.poll[at + 6] << 8 | N.poll[at + 7], dup = 0;
        char *name = N.list_name[N.list_n];
        if (at + 9 + len > N.poll_n) break;
        memcpy(N.list_code[N.list_n], N.poll + at, 4);
        N.list_code[N.list_n][4] = 0;
        for (j = 0; j < N.near_n; j++) dup |= strcmp(N.near_code[j], N.list_code[N.list_n]) == 0;
        who(name, MENU_NAME_MAX, N.poll + at + 9, len, N.poll[at + 4], NULL);
        if (secs < 60) snprintf(name + strlen(name), MENU_NAME_MAX - strlen(name), "%s", str_get(STR_NET_JUST_NOW));
        else snprintf(name + strlen(name), MENU_NAME_MAX - strlen(name), "%s%d%s", str_get(STR_NET_WAITED), secs / 60, str_get(STR_NET_MINUTES));
        if (!dup) N.list_n++;
        at += 9 + len;
    }
    N.list_state = 1;
    if (!G.menu.net_list_ok) {
        G.menu.net_list_ok = 1;
        menu_net_refresh(&G.menu);
    }
}

/* Who waits nearby, and who waits open to all, asked of the relay in turn now and then while the
   net screen shows and the link is free. Nearby: a count, then four digits, a kind, a name
   length and a name each. The list: read_list. An older relay takes "list" for a room and
   waits there, or pairs: so the list is given up on at once when the first byte is not 0xA1,
   and after a second and a half with no answer. */
static void poll_near(void)
{
    int st, n, at, k;
    if (!N.polling) {
        char line[48];
        if (N.connecting || N.role_known || !relay_address()[0] || TickCount() < N.poll_next) return;
        if (N.list_state == 2 && TickCount() >= N.list_next) N.list_state = 0;
        N.poll_list = N.list_state != 2 && !N.poll_list;
        snprintf(line, sizeof line, "MSNT - list v3 build=%lx", (unsigned long)net_fingerprint());
        if ((N.poll_list ? tcp_line(relay_address(), line) : tcp_near(relay_address())) != 0) { N.poll_next = TickCount() + 600; return; }
        N.polling = 1;
        N.poll_n = 0;
        N.poll_began = TickCount();
        return;
    }
    st = link_poll();
    while (st == LINK_OPEN || st == LINK_FAILED) {
        n = link_read(N.poll + N.poll_n, (int)sizeof N.poll - N.poll_n);
        if (n <= 0) break;
        N.poll_n += n;
    }
    if (N.poll_list && st != LINK_FAILED && ((N.poll_n > 0 && N.poll[0] != 0xA1) || TickCount() - N.poll_began > 90)) {
        link_drop(); /* an older relay, or none answering */
        N.polling = 0;
        N.poll_next = TickCount() + 180;
        if (N.list_state != 1 || N.poll_n > 0) list_old();
        peers_to_menu();
        return;
    }
    if (st != LINK_FAILED) return; /* (the relay closes once it has answered) */
    link_drop();
    N.polling = 0;
    N.poll_next = TickCount() + 180;
    if (N.poll_list) {
        read_list();
        peers_to_menu();
        return;
    }
    N.near_n = 0;
    for (k = 0, at = 1; N.poll_n > 0 && k < N.poll[0] && N.near_n < MENU_NET_PEERS && at + 6 <= N.poll_n; k++) {
        int len = N.poll[at + 5];
        if (at + 6 + len > N.poll_n) break;
        memcpy(N.near_code[N.near_n], N.poll + at, 4);
        N.near_code[N.near_n][4] = 0;
        who(N.near_name[N.near_n], MENU_NAME_MAX, N.poll + at + 6, len, N.poll[at + 4], N.near_code[N.near_n]);
        N.near_n++;
        at += 6 + len;
    }
    peers_to_menu();
}

/* ---------------------------------------------------------------- a new version from the relay */
/* At the title the Mac asks the relay for the newest Mac version (tools/relay/relay.mjs). The
   relay has fetched it from the site and checked it. If it is newer than this build, the title
   menu offers it; the file comes over the same TCP link and is written as a new program next to
   this one ("Midsommarnattens tjuv (ny)", or "(ny 2)" when this one has that name), its two
   forks from the MacBinary file, and kept only if its CRC-32 is the one announced. A program
   cannot replace itself while it runs. */
enum { UP_IDLE = 0, UP_ASKING, UP_ASKED, UP_FETCHING };
static struct {
    int state;
    unsigned long next;
    uint8_t head[12]; /* the relay's: build, size, CRC-32 */
    int head_n;
    uint8_t bin[128]; /* the MacBinary file's own header */
    uint32_t build, size, crc, got, sum, dlen, rlen;
    short df, rf;
    int created;
    FSSpec spec;
} U;

static uint32_t crc_table[256];
static uint32_t crc32_add(uint32_t crc, const uint8_t *p, long n)
{
    if (!crc_table[1]) {
        uint32_t i, k, c;
        for (i = 0; i < 256; i++) {
            for (c = i, k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            crc_table[i] = c;
        }
    }
    crc = ~crc;
    while (n-- > 0) crc = crc_table[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static void update_state(int st, int pct)
{
    int was = G.menu.update;
    if (st == G.menu.update && pct == G.menu.update_pct) return;
    G.menu.update = st;
    G.menu.update_pct = pct;
    if ((was == MENU_UPDATE_NONE) != (st == MENU_UPDATE_NONE)) menu_title_refresh(&G.menu);
    else G.menu.net_rev++;
}

static void update_close(int keep)
{
    if (U.df) FSClose(U.df);
    if (U.rf) FSClose(U.rf);
    U.df = U.rf = 0;
    if (U.created && !keep) FSpDelete(&U.spec);
    if (U.created) FlushVol(NULL, U.spec.vRefNum);
    U.created = 0;
}

/* the new program's file, in this one's folder, from the MacBinary header. This program may
   itself be the "(ny)" of the last time: a file that runs can be neither deleted nor written
   over, so then the new one gets the second name. */
static int update_create(const uint8_t *h)
{
    FCBPBRec pb;
    Str255 name;
    FInfo fi;
    ConstStr255Param names[2];
    OSType type = be32(h + 65), creator = be32(h + 69);
    int k;
    names[0] = "\pMidsommarnattens tjuv (ny)";
    names[1] = "\pMidsommarnattens tjuv (ny 2)";
    memset(&pb, 0, sizeof pb);
    pb.ioNamePtr = name;
    pb.ioRefNum = LMGetCurApRefNum();
    if (PBGetFCBInfoSync(&pb) != noErr) return -1;
    for (k = 0; k < 2; k++) {
        if (FSMakeFSSpec(pb.ioFCBVRefNum, pb.ioFCBParID, names[k], &U.spec) == noErr) FSpDelete(&U.spec);
        if (FSpCreate(&U.spec, creator, type, smSystemScript) == noErr) break;
    }
    if (k == 2) return -1;
    U.created = 1;
    if (FSpGetFInfo(&U.spec, &fi) == noErr) {
        fi.fdFlags = (uint16_t)(h[73] << 8 | h[101]) & ~0x0100; /* (not "inited": the Finder reads the icons again) */
        FSpSetFInfo(&U.spec, &fi);
    }
    if (FSpOpenDF(&U.spec, fsRdWrPerm, &U.df) != noErr) return -1;
    if (FSpOpenRF(&U.spec, fsRdWrPerm, &U.rf) != noErr) return -1;
    return 0;
}

/* the part of [at, at+n) that falls in [from, from+len), written to the fork */
static int write_part(short ref, uint32_t at, const uint8_t *p, long n, uint32_t from, uint32_t len)
{
    uint32_t a = at > from ? at : from, b = at + (uint32_t)n < from + len ? at + (uint32_t)n : from + len;
    long count;
    if (b <= a) return 0;
    count = (long)(b - a);
    return FSWrite(ref, &count, p + (a - at)) == noErr ? 0 : -1;
}

/* file bytes as they come: the header, then the data fork, then the resource fork */
static int update_take(const uint8_t *p, long n)
{
    uint32_t at = U.got, rstart;
    if (n <= 0) return 0;
    if (at + (uint32_t)n > U.size) return -1;
    U.sum = crc32_add(U.sum, p, n);
    if (at < 128) { /* the header */
        long k = 128 - (long)at < n ? 128 - (long)at : n;
        memcpy(U.bin + at, p, (size_t)k);
        if (at + (uint32_t)k == 128) {
            if (U.bin[0] != 0 || U.bin[1] == 0 || U.bin[1] > 63) return -1;
            U.dlen = be32(U.bin + 83);
            U.rlen = be32(U.bin + 87);
            if (128 + ((U.dlen + 127) & ~127u) + U.rlen > U.size) return -1;
            if (update_create(U.bin) != 0) return -1;
        }
    }
    if (at + (uint32_t)n > 128) {
        rstart = 128 + ((U.dlen + 127) & ~127u);
        if (write_part(U.df, at, p, n, 128, U.dlen) != 0 || write_part(U.rf, at, p, n, rstart, U.rlen) != 0) return -1;
    }
    U.got += (uint32_t)n;
    return 0;
}

static void update_pump(void)
{
    uint8_t buf[4096];
    int st, n;
    if (MSNT_BUILD == 0 || !relay_address()[0]) return;
    if (N.active) { /* network play took the link */
        if (U.state == UP_ASKING) {
            U.state = UP_IDLE;
            U.next = TickCount() + 600;
        } else if (U.state == UP_FETCHING) {
            update_close(0);
            U.state = UP_ASKED;
            update_state(MENU_UPDATE_FAILED, 0);
        }
        return;
    }
    if (U.state == UP_IDLE) { /* ask once, at the title, a moment after the start */
        if ((G.menu.screen != MENU_SPLASH && G.menu.screen != MENU_TITLE) || TickCount() < U.next) return;
        U.state = tcp_version(relay_address()) == 0 ? UP_ASKING : UP_ASKED;
        U.head_n = 0;
        return;
    }
    if (U.state != UP_ASKING && U.state != UP_FETCHING) return;
    st = link_poll();
    while (st == LINK_OPEN || st == LINK_FAILED) {
        if (U.head_n < 12) { /* build, size and CRC first */
            n = link_read(U.head + U.head_n, 12 - U.head_n);
            if (n <= 0) break;
            U.head_n += n;
            if (U.head_n == 12 && U.state == UP_FETCHING &&
                (be32(U.head) != U.build || be32(U.head + 4) != U.size || be32(U.head + 8) != U.crc)) break; /* not that one any more */
            continue;
        }
        if (U.state != UP_FETCHING) break;
        n = link_read(buf, (int)sizeof buf);
        if (n <= 0) break;
        if (update_take(buf, n) != 0) {
            st = LINK_FAILED;
            U.got = 0; /* (failed) */
            break;
        }
    }
    if (U.state == UP_FETCHING) {
        int done = U.got == U.size && U.size > 0;
        if (!done && st != LINK_FAILED && !(U.head_n == 12 && be32(U.head) != U.build)) {
            update_state(MENU_UPDATE_FETCHING, U.size ? (int)((double)U.got * 100.0 / U.size) : 0);
            return;
        }
        link_drop();
        U.state = UP_ASKED;
        done = done && U.sum == U.crc;
        update_close(done);
        update_state(done ? MENU_UPDATE_DONE : MENU_UPDATE_FAILED, 100);
        return;
    }
    if (st != LINK_FAILED) return; /* (the relay closes once it has answered) */
    link_drop();
    U.state = UP_ASKED;
    if (U.head_n == 12 && be32(U.head) > (uint32_t)MSNT_BUILD && be32(U.head + 4) > 128) {
        U.build = be32(U.head);
        U.size = be32(U.head + 4);
        U.crc = be32(U.head + 8);
        update_state(MENU_UPDATE_AVAILABLE, 0);
    }
}

static void update_fetch(void)
{
    if (G.menu.update != MENU_UPDATE_AVAILABLE && G.menu.update != MENU_UPDATE_FAILED) return;
    if (U.state != UP_ASKED || tcp_fetch(relay_address(), U.build) != 0) {
        update_state(MENU_UPDATE_FAILED, 0);
        return;
    }
    U.state = UP_FETCHING;
    U.head_n = 0;
    U.got = U.sum = 0;
    update_state(MENU_UPDATE_FETCHING, 0);
}

/* The line at the top while playing over the network. */
static void net_line(void)
{
    char line[sizeof G.scene.net_line];
    unsigned long now = TickCount();
    line[0] = 0;
    if (N.begun) {
        if (N.was_lost && !N.s.peer_lost) N.back_until = now + 150;
        N.was_lost = N.s.peer_lost;
        if (N.retry_until) snprintf(line, sizeof line, "%s", str_get(STR_NET_RECONNECTING));
        else if (N.s.peer_lost) snprintf(line, sizeof line, "%s", str_get(STR_NET_PEER_LOST));
        else if (now < N.back_until) snprintf(line, sizeof line, "%s", str_get(STR_NET_BACK));
        else if (now < N.with_until && N.other[0]) snprintf(line, sizeof line, "%s%s", str_get(STR_NET_WITH), N.other);
    }
    if (strcmp(line, G.scene.net_line) != 0) {
        memcpy(G.scene.net_line, line, sizeof line);
        scene_invalidate(&G.scene);
    }
}

/* The connection to the relay broke in a game it holds: connect again with the token, now and
   then, for a while. Returns 1 while trying. */
static int net_retry(int st)
{
    if (!N.retry_until) return 0;
    if (TickCount() > N.retry_until) {
        N.retry_until = 0;
        net_fail(STR_MENU_NET_GONE);
        return 1;
    }
    if (st == LINK_FAILED) link_drop();
    if ((st == LINK_FAILED || st == LINK_NONE) && TickCount() >= N.retry_next) {
        N.retry_next = TickCount() + 90;
        N.head_n = 0;
        tcp_rejoin(relay_address(), N.s.token);
    }
    return 1;
}

/* What the relay says before the game's bytes: 4 and a code to invite with, 0 (nobody waits with
   the code, or the game was not held), 3 (back in the same game), or 1/2 (host or not), the
   other's kind, the length of its name and the name. Returns how many bytes were used, or -1. */
static int relay_head(const uint8_t *buf, int n)
{
    int used = 0, skip;
    for (;;) {
        while (used < n && N.head_n < (int)sizeof N.head) N.head[N.head_n++] = buf[used++];
        if (!N.head_n) return used;
        if (N.head[0] == 0) return -1;
        if (N.head[0] == 4) {
            if (N.head_n < 5) return used;
            memcpy(G.menu.net_invite, N.head + 1, 4);
            G.menu.net_invite[4] = 0;
            memcpy(N.room, G.menu.net_invite, 5);
            net_message(STR_NET_INVITED);
            skip = 5;
        } else if (N.head[0] == 5) { /* waiting open: the name the list shows */
            int len;
            if (N.head_n < 2 || N.head_n < 2 + N.head[1]) return used;
            len = N.head[1] < 24 ? N.head[1] : 24;
            memcpy(G.menu.net_seen, N.head + 2, (size_t)len);
            G.menu.net_seen[len] = 0;
            G.menu.net_rev++;
            skip = 2 + N.head[1];
        } else if (N.head[0] == 3 && N.role_known) {
            N.retry_until = 0;
            net_reconnected(&N.s);
            skip = 1;
            break;
        } else {
            if (N.head_n < 3 || N.head_n < 3 + N.head[2]) return used;
            who(N.other, MENU_NAME_MAX, N.head + 3, N.head[2], N.head[1], N.room);
            net_init(&N.s, N.head[0] == 1, 3, N.fingerprint);
            N.role_known = 1;
            N.seek_since = 0; /* paired: no longer waiting in any list */
            G.menu.net_seeking = 0;
            G.menu.net_seen[0] = 0;
            skip = 3 + N.head[2];
            break;
        }
        memmove(N.head, N.head + skip, (size_t)(N.head_n - skip));
        N.head_n -= skip;
    }
    /* the game's own bytes that came with the head */
    if (N.head_n > skip) net_feed(&N.s, N.head + skip, N.head_n - skip);
    N.head_n = -1; /* read: what comes now is the game's */
    return used;
}

/* Bytes in and out, the Macs found, and the start of the chase once both are here. */
static void net_pump(void)
{
    uint8_t buf[512];
    int n, st;
    if (!N.active) return;
    if (N.seek_since && !N.role_known) { /* quick play: the seconds waited, on its row */
        int t = (int)((TickCount() - N.seek_since) / 60) + 1;
        if (t != G.menu.net_seeking) {
            G.menu.net_seeking = t;
            G.menu.net_rev++;
        }
    }
    if (G.menu.screen == MENU_NET && !N.begun) {
        poll_near();
        if (N.polling) { peers_to_menu(); return; }
        peers_to_menu();
    }
    st = link_poll();
    /* the other has said goodbye: the steps whose keys came before it are played first (the
       main loop), and only then is it gone (lockstep.h, net_ready) */
    if (N.begun && N.s.status == NET_GONE && net_ready(&N.s)) { net_line(); return; }
    if (net_retry(st) && st != LINK_OPEN) { net_line(); return; }
    if (st == LINK_FAILED) {
        if (N.role_known && link_is_tcp() && N.s.token[0] && N.s.status < NET_DESYNC) {
            /* the relay holds the game a while: connect again */
            N.retry_until = TickCount() + 55 * 60;
            N.retry_next = 0;
            net_retry(st);
            net_line();
            return;
        }
        net_fail(N.begun || N.role_known ? STR_MENU_NET_GONE : STR_MENU_NET_NO_REPLY);
        return;
    }
    if (st != LINK_OPEN) return;
    if (!N.fingerprint) N.fingerprint = net_fingerprint();
    if (!N.role_known && !link_is_tcp()) { /* over AppleTalk the Mac that waited hosts */
        net_init(&N.s, link_is_host(), 3, N.fingerprint);
        N.role_known = 1;
        N.head_n = -1;
        N.other[0] = 0; /* (no name from a relay) */
    }
    while ((n = link_read(buf, sizeof buf)) > 0) {
        int at = 0;
        N.last_rx = TickCount();
        if (N.head_n >= 0) {
            at = relay_head(buf, n);
            if (at < 0) {
                N.retry_until = 0;
                net_fail(N.role_known ? STR_MENU_NET_GONE : N.quick ? STR_NET_QUICK_NO : N.from_list ? STR_NET_TAKEN : STR_NET_NO_CODE);
                return;
            }
            if (N.head_n >= 0) continue;
        }
        if (at < n) net_feed(&N.s, buf + at, n - at);
    }
    if (!N.role_known || N.head_n >= 0) return;
    /* nothing from the relay for a while, and it has not said the other is away: this Mac's
       connection is gone without MacTCP noticing yet */
    if (link_is_tcp() && N.begun && N.s.token[0] && !N.s.peer_lost && TickCount() - N.last_rx > 8 * 60) {
        link_drop();
        N.retry_until = TickCount() + 55 * 60;
        N.retry_next = 0;
        net_line();
        return;
    }
    if (N.s.status == NET_DESYNC) { /* tell the relay where, so the fault can be found */
        net_report(&N.s, (uint32_t)(G.camp.progress.level >= 0 && G.camp.progress.level < LEVEL_COUNT ? LEVELS[G.camp.progress.level].id : 0));
        net_flush();
    }
    if (N.begun && N.s.status == NET_GONE && net_ready(&N.s)) { net_line(); return; } /* (as above) */
    if (N.s.status >= NET_DESYNC) {
        net_fail(N.s.status == NET_DESYNC ? STR_MENU_NET_DESYNC : N.s.status == NET_MISMATCH ? STR_MENU_NET_OTHER : STR_MENU_NET_GONE);
        return;
    }
    if (N.s.host && N.s.status == NET_START_WAIT && !N.s.started) { /* a new chase; the host's figure */
        net_start st0;
        memset(&st0, 0, sizeof st0);
        st0.seed = (uint32_t)TickCount() * 2654435761u + now_us() + 1u;
        st0.host_player = G.menu.players == PLAYERS_MAJKEN ? PLAYER_MAJKEN : PLAYER_LASSE;
        st0.pair = (uint8_t)G.menu.pair; /* the host's "Välj två" */
        net_start_game(&N.s, &st0);
    }
    if (N.s.started && !N.begun) {
        progress_t p;
        N.begun = 1;
        N.with_until = TickCount() + 300;
        N.last_rx = TickCount();
        bot_init(&G.bot3, &BOT_COMPANION, 2, N.s.start.seed ^ 0x7e1a7u); /* as msnt_net_begin in web_api.c */
        bot_follow(&G.bot3, PLAYER_LASSE);
        if (N.s.start.cont && progress_unpack(&p, N.s.start.progress, NET_START_BYTES) == 0) campaign_continue(&G.camp, &p, N.s.start.seed);
        else campaign_new(&G.camp, N.s.start.seed);
        campaign_set_pair(&G.camp, N.s.start.pair); /* the host's choice */
        campaign_set_split(&G.camp, 1); /* a picture each */
        G.saves = G.camp.saves; /* nothing is saved over the network */
        G.menu.net_on = 1;
        close_menu();
    }
    net_line();
    net_flush();
}

/* This machine's keys: both key sets steer its figure; none while a menu is open. */
static input_t net_keys(void)
{
    uint8_t km[16];
    input_t a, b;
    if (G.overlay != OVERLAY_NONE) return 0;
    GetKeys((void *)km);
    a = read_player(km, G.menu.keys[0]);
    b = read_player(km, G.menu.keys[1]);
    G.held[0] &= a;
    G.held[1] &= b;
    return (input_t)((a & ~G.held[0]) | (b & ~G.held[1]));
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
    int r;
    if (item == MI_UPDATE) {
        update_fetch();
        return;
    }
    if (item >= MI_NET_PEER && item < MI_NET_PEER + MENU_NET_PEERS) {
        int i = item - MI_NET_PEER;
        N.polling = 0;
        N.connecting = 1;
        N.role_known = N.begun = 0;
        N.head_n = 0;
        net_wait_clear();
        if (i < N.at_peers) { N.room[0] = 0; r = at_join(i); }
        else if (i - N.at_peers < N.near_n) {
            memcpy(N.room, N.near_code[i - N.at_peers], 5);
            r = tcp_join(relay_address(), N.room, 1);
        } else if (i - N.at_peers - N.near_n < N.list_n) { /* one waiting open, from the list */
            memcpy(N.room, N.list_code[i - N.at_peers - N.near_n], 5);
            N.from_list = 1;
            r = tcp_join(relay_address(), N.room, 1);
        } else r = STR_NET_NO_CODE;
        if (r) N.connecting = 0;
        net_message(r ? r : STR_MENU_NET_CONNECTING);
        return;
    }
    switch (item) {
    case MI_NET:
        N.active = 1;
        save_settings(); /* the book's answers, for next time */
        r = at_start();
        net_message(r ? r : STR_MENU_NET_LOOKING);
        if (G.menu.net_then) { /* the book said how: a code to give */
            int then = G.menu.net_then;
            G.menu.net_then = 0;
            choose(then);
        }
        break;
    case MI_NET_HOST:
        N.polling = 0;
        N.connecting = 1;
        N.head_n = -1;
        net_wait_clear();
        r = at_host();
        if (r) N.connecting = 0;
        net_message(r ? r : STR_MENU_NET_HOSTING);
        break;
    case MI_NET_INVITE:
    case MI_NET_CODE:
        if (item == MI_NET_CODE && strlen(G.menu.net_code) != 4) break;
        if (!relay_address()[0]) { net_message(STR_NET_NO_RELAY); break; }
        N.role_known = N.begun = 0;
        N.polling = 0;
        N.connecting = 1;
        N.head_n = 0;
        net_wait_clear();
        if (item == MI_NET_CODE) memcpy(N.room, G.menu.net_code, 5);
        else N.room[0] = 0; /* the relay picks the code */
        r = tcp_join(relay_address(), item == MI_NET_INVITE ? "*" : G.menu.net_code, item == MI_NET_CODE);
        if (r) N.connecting = 0;
        net_message(r ? r : STR_MENU_NET_CONNECTING);
        break;
    case MI_NET_QUICK:
    case MI_NET_OPEN: { /* only offered when the relay has the list (read_list) */
        char line[48];
        if (!relay_address()[0]) { net_message(STR_NET_NO_RELAY); break; }
        N.role_known = N.begun = 0;
        N.polling = 0;
        N.connecting = 1;
        N.head_n = 0;
        N.room[0] = 0;
        net_wait_clear();
        N.quick = item == MI_NET_QUICK;
        snprintf(line, sizeof line, N.quick ? "MSNT - quick v3 kind=mac build=%lx" : "MSNT * open v3 kind=mac build=%lx",
                 (unsigned long)net_fingerprint());
        r = tcp_line(relay_address(), line);
        if (r) N.connecting = 0;
        else if (N.quick) {
            N.seek_since = TickCount();
            G.menu.net_seeking = 1;
        }
        net_message(r ? r : STR_MENU_NET_CONNECTING);
        break;
    }
    case MI_NET_LEAVE: net_leave(); break;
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
    case MI_TITLE:
        if (N.active) net_leave();
        to_title();
        break;
    case MI_QUIT: G.running = 0; break;
    default: break;
    }
}

static int menu_key_of(int code)
{
    switch (code) {
    case K_UP: case K_W: return MK_UP;
    case K_DOWN: case K_S: return MK_DOWN;
    case K_LEFT: case K_A: return MK_LEFT;
    case K_RIGHT: case K_D: return MK_RIGHT;
    case K_SPACE: case K_RETURN: case K_KP_ENTER: case K_E: return MK_OK;
    case K_ESCAPE: return MK_BACK;
    default: return 0;
    }
}

/* The line at the top in a game on this Mac: the computer plays a figure left alone, or plays
   on for the other one who did not come back over the network. */
static void local_line(void)
{
    char line[sizeof G.scene.net_line];
    line[0] = 0;
    if (G.alone && TickCount() < G.alone_until)
        snprintf(line, sizeof line, "%s%s", str_get(STR_NET_ALONE), str_get(scene_fig_name(G.camp.game.players[1 - G.alone_me].b.type)));
    else if (G.takeover.on[0] || G.takeover.on[1])
        snprintf(line, sizeof line, "%s%s%s", str_get(STR_BOT_TAKES), str_get(scene_fig_name(G.camp.game.players[G.takeover.on[0] ? 0 : 1].b.type)),
                 str_get(STR_BOT_TAKES_KEY));
    if (strcmp(line, G.scene.net_line) != 0) {
        memcpy(G.scene.net_line, line, sizeof line);
        scene_invalidate(&G.scene);
    }
}

/* This step's input for both figures: with one person, both key sets steer theirs. */
static void read_input(input_t in[NUM_PLAYERS])
{
    uint8_t km[16];
    int k;
    GetKeys((void *)km);
    in[0] = read_player(km, G.menu.keys[0]);
    in[1] = read_player(km, G.menu.keys[1]);
    for (k = 2; k < NUM_PLAYERS; k++) in[k] = 0; /* the trio's third is the computer's (below) */
    for (k = 0; k < NUM_PLAYERS; k++) {
        G.held[k] &= in[k];
        in[k] &= (input_t)~G.held[k];
    }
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
    if (G.camp.game.player_count > 2) { /* the trio: the computer plays Stina */
        in[2] = in_level() ? bot_input(&G.bot3, &G.camp.game) : 0;
        if (!G.scene.point_x) { G.scene.point_who = 2; G.scene.point_x = G.bot3.point_x; }
    }
    local_line();
}

static void play_sounds(void)
{
    int i;
    for (i = 0; i < G.camp.game.event_count; i++)
        if (G.camp.game.events[i].type == EV_SOUND && G.menu.sound && !(G.camp.game.events[i].arg == HELP_PIP && G.menu.help_off) &&
            !(G.camp.game.events[i].id >= SFX_STEP_GRASS && G.camp.game.events[i].id <= SFX_STEP_WATER)) /* one sound at a time here: no footsteps */
            sound_play(G.camp.game.events[i].id);
}

/* the title play's sounds, which the last draw found due */
static void play_title_sounds(void)
{
    int i;
    for (i = 0; i < G.scene.title_sfx_n; i++)
        if (G.menu.sound) sound_play(G.scene.title_sfx[i]);
    G.scene.title_sfx_n = 0;
}

static void handle_key(int code, int modifiers)
{
    if ((modifiers & cmdKey) && code == K_Q) {
        G.running = 0;
        return;
    }
    if (G.overlay != OVERLAY_NONE && G.menu.binding) {
        /* the keys screen waits for a key: Esc gives up */
        if (code == K_ESCAPE) menu_key(&G.menu, MK_BACK);
        else choose(menu_bind(&G.menu, key_allowed(code, modifiers) ? code : -1));
        return;
    }
    if (G.overlay != OVERLAY_NONE) {
        int mk = menu_key_of(code);
        if (!mk && (G.menu.screen == MENU_SPLASH || G.menu.screen == MENU_END) && code != K_M) mk = MK_OK; /* any key (but M, below) */
        if (mk) choose(menu_key(&G.menu, mk));
    } else if (code == K_ESCAPE) {
        open_menu(MENU_PAUSE);
    } else if (code == K_R && !N.begun) {
        restart_level();
    }
    if (code == K_F1) G.scene.debug = !G.scene.debug;
    if (code == K_F2) {
        /* by hand: the automatic choice no longer applies */
        G.scene.low_detail = G.menu.low_detail = !G.scene.low_detail;
        G.detail_decided = 1;
        save_settings();
    }
    if (code == K_M && G.menu.sound >= 0) { /* sound on or off (named under the book) */
        G.menu.sound = !G.menu.sound;
        save_settings();
    }
}

static void handle_events(void)
{
    EventRecord ev;
    while (WaitNextEvent(everyEvent, &ev, 0, NULL)) {
        switch (ev.what) {
        case keyDown:
            /* the relay's address is typed on the net screen */
            if (G.overlay != OVERLAY_NONE && !(ev.modifiers & cmdKey) && menu_type(&G.menu, (int)(ev.message & charCodeMask)))
                break;
            handle_key((int)((ev.message & keyCodeMask) >> 8), ev.modifiers);
            break;
        case updateEvt:
            BeginUpdate((WindowPtr)ev.message);
            PaintRect(&((WindowPtr)ev.message)->portRect);
            EndUpdate((WindowPtr)ev.message);
            G.full_blit = 1;
            break;
        case osEvt:
            if (((ev.message >> 24) & 0xFF) == suspendResumeMessage) {
                if (ev.message & resumeFlag) {
                    G.in_front = 1;
                    G.full_blit = 1;
                    menu_bar_hide();
                    HideCursor();
                    SetPort(G.window);
                    InvalRect(&G.window->portRect);
                } else {
                    G.in_front = 0;
                    if (G.overlay == OVERLAY_NONE) open_menu(MENU_PAUSE);
                    ShowCursor();
                    menu_bar_show();
                }
            }
            break;
        default:
            break;
        }
    }
}

/* Frames a second in tenths, from a time in ms. Kept within 32 bits: frames * 10^7 over
   microseconds wraps from 430 frames on. */
static unsigned long fps10_of(unsigned long frames, unsigned long ms)
{
    if (!ms) ms = 1;
    if (frames < 400000UL) return frames * 10000UL / ms;
    return frames / (ms / 10000UL ? ms / 10000UL : 1);
}

static void write_timing(void)
{
    unsigned long fps10 = fps10_of(G.frames, G.total_ms);
    FILE *f;
    if (!G.frames) return;
    f = fopen("MSNT timing", "w");
    if (!f) return;
    fprintf(f, "frames %lu, steps %lu, seconds %lu\n", G.frames, G.steps, G.total_ms / 1000UL);
    fprintf(f, "fps %lu.%lu\n", fps10 / 10, fps10 % 10);
    fprintf(f, "draw %lu us/frame, blit %lu us/frame (%s)\n", G.draw_us / G.frames, G.blit_us / G.frames,
            G.direct ? "custom blitter" : "CopyBits");
    fprintf(f, "memory: partition %ld KB, free before the pictures %ld KB, at least %ld KB (largest block then %ld KB, level %d)\n",
            (long)(GetApplLimit() - (Ptr)ApplicationZone()) / 1024, G.mem_start / 1024, G.mem_low / 1024,
            G.block_low / 1024, G.mem_low_level);
    fprintf(f, "pictures: at most %ld KB held at once, %d parts could not be read\n", art_res_held_max / 1024,
            art_res_misses);
    fprintf(f, "detail %s", G.scene.low_detail ? "low" : "full");
    if (G.trial_fps10) fprintf(f, " (first 3 s of play at full detail: %lu.%lu fps)", G.trial_fps10 / 10, G.trial_fps10 % 10);
    fprintf(f, "\n");
    fclose(f);
}

int main(void)
{
    unsigned long last, acc = 0, fps_us = 0, ms_us = 0;
    int fps_frames = 0;

    InitGraf(&qd.thePort);
    InitFonts();
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(NULL);
    InitCursor();
    MaxApplZone();
    FlushEvents(everyEvent, 0);

    if (screen_init() != 0) {
        screen_quit();
        SysBeep(10);
        return 1;
    }
    G.mem_start = FreeMem(); /* the offscreen frame is made; no region's pictures yet */
    sound_init();
    scene_init(&G.scene);
    G.scene.menu = &G.menu;
    G.menu.sound = 1;
    G.menu.music = MUSIC_SOMETIMES;
    U.next = TickCount() + 180; /* (the new version: asked for a moment after the start) */
    G.menu.can_quit = 1;
    G.menu.can_net = 1;
    G.menu.key_name = key_name;
    menu_set_default_keys(&G.menu, DEFAULT_KEYS);
    load_settings();
    apply_jul();
    load_records();
    music_start();
    HideCursor();

    to_title();
    G.running = 1;
    G.in_front = 1;
    G.full_blit = 1;
    last = now_us();

    while (G.running) {
        unsigned long t0 = now_us(), t1, t2, elapsed = t0 - last;
        int ms, steps = 0;
        last = t0;
        if (elapsed > 250000UL) elapsed = 250000UL;
        ms_us += elapsed; /* whole ms, the rest kept: a fast Mac's frames are shorter than one */
        ms = (int)(ms_us / 1000);
        ms_us -= (unsigned long)ms * 1000;

        handle_events();
        net_pump();
        update_pump();

        if (N.begun) {
            /* over the network: one step of this Mac's keys per 20 ms, and every step both
               machines' keys are here for (a menu does not stop the chase) */
            input_t keys = net_keys(), in[NUM_PLAYERS];
            int ticks = 0, k;
            for (k = 0; k < NUM_PLAYERS; k++) in[k] = 0; /* (net_next fills two) */
            acc += elapsed;
            while (acc >= 1000000UL / STEPS_PER_SECOND && ticks < 5) {
                if (!net_local(&N.s, keys)) { /* the other machine lags behind */
                    acc = 0;
                    break;
                }
                acc -= 1000000UL / STEPS_PER_SECOND;
                ticks++;
            }
            if (acc > 5 * 1000000UL / STEPS_PER_SECOND) acc = 0;
            while (steps < 8 && net_ready(&N.s)) {
                int was_playing = in_level();
                net_next(&N.s, in);
                if (G.camp.game.player_count > 2) in[2] = in_level() ? bot_input(&G.bot3, &G.camp.game) : 0; /* the trio's third */
                campaign_step(&G.camp, in);
                net_after_step(&N.s, game_hash(&G.camp.game));
                if (records_after_step(&G.records, &G.camp, &G.scene)) save_records();
                if (in_level()) {
                    if (!was_playing) scene_init_level(&G.scene);
                    scene_take_events(&G.scene, &G.camp.game);
                    play_sounds();
                    scene_follow_view(&G.scene, &G.camp.game, N.s.me, !was_playing); /* a picture each */
                }
                steps++;
            }
            net_flush();
            if (G.camp.mode == CAMP_OVER) {
                net_leave();
                to_title();
            }
            scene_update(&G.scene, ms);
        } else if (G.overlay == OVERLAY_NONE) {
            input_t in[NUM_PLAYERS];
            read_input(in);
            acc += elapsed;
            /* fixed steps: 50 per second, at most 5 per frame so a slow frame does not snowball */
            while (acc >= 1000000UL / STEPS_PER_SECOND && steps < 5 && G.camp.mode != CAMP_OVER && G.camp.mode != CAMP_TITLE) {
                int was_playing = in_level();
                if (steps > 0 && (G.menu.players != PLAYERS_TWO || G.camp.game.player_count > 2)) read_input(in); /* the bot decides every step */
                if (G.camp.easy != (G.menu.easy == 1)) campaign_set_easy(&G.camp, G.menu.easy == 1); /* (never over the network) */
                campaign_step(&G.camp, in);
                if (records_after_step(&G.records, &G.camp, &G.scene)) save_records();
                if (in_level()) {
                    if (!was_playing) scene_init_level(&G.scene);
                    scene_take_events(&G.scene, &G.camp.game);
                    play_sounds();
                }
                acc -= 1000000UL / STEPS_PER_SECOND;
                steps++;
            }
            if (acc > 5 * 1000000UL / STEPS_PER_SECOND) acc = 0;
            if (G.camp.saves != G.saves) {
                G.saves = G.camp.saves;
                if (!G.alone) save_progress(); /* (a chase from the network: this Mac's own stays) */
            }
            if (G.camp.mode == CAMP_TITLE) to_title(); /* a bonus level played again is over */
            if (G.camp.mode == CAMP_OVER) {
                if (!G.alone) forget_progress(); /* the whole story is told: nothing to continue */
                to_end();
            }
            scene_update(&G.scene, ms);
        } else {
            acc = 0;
            scene_update(&G.scene, ms); /* the title's play goes on */
        }
        music_pump(G.overlay == OVERLAY_NONE || N.begun, acc);

        fps_frames++;
        fps_us += elapsed;
        if (G.overlay == OVERLAY_NONE && G.camp.mode == CAMP_PLAY && !G.detail_decided) {
            G.trial_frames++;
            G.trial_us += elapsed;
            if (G.trial_us >= 3000000UL) {
                G.trial_fps10 = fps10_of(G.trial_frames, G.trial_us / 1000);
                if (G.trial_fps10 < 240) G.scene.low_detail = G.menu.low_detail = 1;
                G.detail_decided = 1;
                save_settings(); /* (with the menu's copy: a later save must not undo the choice) */
            }
        }
        if (fps_us >= 1000000UL) {
            G.scene.fps = fps_frames;
            fps_frames = 0;
            fps_us -= 1000000UL;
        }

        t1 = now_us();
        scene_set_level(&G.scene, shown_level());
        if (scene_palette_serial() != G.palette_serial) palette_apply();
        if (G.overlay == OVERLAY_TITLE) {
            scene_draw_page(&G.scene, &G.surface, -1, G.overlay);
            play_title_sounds(); /* (only the title's page finds any due) */
        } else if (G.camp.mode == CAMP_PAGE) {
            G.scene.page_more = campaign_page_more(&G.camp);
            scene_draw_page(&G.scene, &G.surface, G.camp.page, G.overlay);
        } else {
            scene_set_lanterns(&G.scene, G.camp.level.check_count, G.camp.level.check_x, G.camp.check_next);
            G.scene.matches1 = campaign_matches(&G.camp) + 1; /* the brave setting's box (0: off) */
            scene_draw(&G.scene, &G.camp.game, &G.surface, G.overlay);
        }
        t2 = now_us();
        if (G.in_front) blit();

        G.frames++;
        if (fps_frames == 0) mem_sample(); /* (the second just turned, and this frame is drawn) */
        G.steps += steps;
        G.draw_us += t2 - t1;
        G.blit_us += now_us() - t2;
        G.total_ms += (unsigned long)ms;
    }

    if (N.active) net_leave();
    update_close(0); /* a new version not all here is not kept */
    link_quit();
    write_timing();
    sound_quit();
    ShowCursor();
    screen_quit();
    return 0;
}

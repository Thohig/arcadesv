/* Draws the levels with the prototype's art (platform/common/art_data.c). See scene.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scene.h"
#include "campaign.h"
#include "art_data.h"
#include "titleshow.h"

/* ---------------------------------------------------------------- palette */

/*
 * The palette comes with the art (tools/bilder/build_assets.py, one per region). The few colours the
 * scene draws itself (text, overlays, effects) are looked up once in the part every region's
 * palette shares, so they are the same everywhere.
 */
enum { K_INK, K_CREAM, K_RED, K_DARK, K_TEAL, K_GOLD, K_SKY, K_WATER, K_FOAM,
       K_ROCK, K_ROCK_HI, K_LEAF, K_LEAF_DARK, K_BANK, K_WOOD, K_WOOD_END, K_DEEP, K_REED, K_MOSSG,
       K_TUNNEL, K_FLOOR, K_RAIL, K_LAMP, K_CART, K_WEDGE, K_WEDGE_HOT, K_SNOW, K_COUNT };
static const uint32_t WANT[K_COUNT] = { 0x2a2420, 0xf4ead0, 0xc4374a, 0x3a2a22, 0x4f8f9a, 0xe0b040, 0x0e1a36, 0x264656, 0xa8c8d0,
                                        0x7d838c, 0xa9b0b8, 0x5f8f4a, 0x3f6a35, 0x24392c, 0x7a5032, 0xc89a62, 0x14283c,
                                        0x4f7d4a, 0x7a8a6a, 0x0c0b0e, 0x4a3a2c, 0x8a8580, 0xffd77a, 0x7a6a58,
                                        0xf2dc90, 0xf2b0a0, 0xf4f7fb };
static uint8_t COL[K_COUNT];
static uint8_t sky_top;
static int palette_ready;
static int region_slot = -1; /* in ART_REGION: whose palette and backgrounds are shown */
static unsigned palette_serial;
static const art_region *RG = &ART_REGION[0];
static const art_bgset *BG = &ART_REGION[0].bg; /* the backgrounds shown: RG's own, its bonus set, the title's or the end's */
static const art_level *LV = &ART_LEVEL[0];
#define C_INK COL[K_INK]
#define C_CREAM COL[K_CREAM]
#define C_RED COL[K_RED]
#define C_DARK COL[K_DARK]
#define C_TEAL COL[K_TEAL]
#define C_GOLD COL[K_GOLD]
#define C_WATER COL[K_WATER]
#define C_FOAM COL[K_FOAM]

static uint8_t nearest_colour(uint32_t hex)
{
    int i, best = 1;
    int32_t bd = 0x7fffffff;
    for (i = 1; i <= ART_FIXED_COLOURS; i++) {
        const rgb8 *c = &ART_PALETTES[0][i];
        int32_t dr = c->r - (int32_t)(hex >> 16 & 255), dg = c->g - (int32_t)(hex >> 8 & 255), db = c->b - (int32_t)(hex & 255);
        int32_t d = dr * dr * 3 + dg * dg * 4 + db * db * 2;
        if (d < bd) {
            bd = d;
            best = i;
        }
    }
    return (uint8_t)best;
}

static void build_palette(void)
{
    int i;
    for (i = 0; i < K_COUNT; i++) COL[i] = nearest_colour(WANT[i]);
    palette_ready = 1;
}

/* The region whose own pictures are at hand (art_region_open), or -1, and the parts of its
   block held: its midsommar pictures (always, with the region), its Christmas pictures and
   one pair's story pages in one season. The last two are fetched the first time one of their
   pictures is drawn, so a Mac never holds the pages of the pairs and the season not shown. */
static art_region_pixels region_px, jul_px, page_px;
static int region_px_slot = -1;
static int jul_px_state;   /* 0: not asked for, 1: held, -1: could not be had */
static int page_px_part = -1, page_px_failed = -1;

/* Where an art picture's run-length codes are: 0, or -1 if its region's are not at hand. */
static int art_codes(const art_sprite *a, const uint8_t **data, const uint32_t **rows)
{
    const art_region_pixels *px = &region_px;
    if (a->region < 0) {
        *data = ART_DATA;
        *rows = ART_ROWS + a->row;
        return 0;
    }
    if (a->region != region_px_slot) return -1;
    if (a->part == ART_PART_JUL) {
        if (jul_px_state == 0) jul_px_state = art_region_open(region_px_slot, ART_PART_JUL, &jul_px) == 0 ? 1 : -1;
        if (jul_px_state < 0) return -1;
        px = &jul_px;
    } else if (a->part != ART_PART_MIDSOMMAR) {
        if (a->part != page_px_part) {
            if (a->part == page_px_failed) return -1;
            page_px_part = -1; /* the open lets the pages held before go */
            if (art_region_open(region_px_slot, a->part, &page_px) != 0) {
                page_px_failed = a->part;
                return -1;
            }
            page_px_part = a->part;
        }
        px = &page_px;
    }
    *data = px->data;
    *rows = px->rows + a->row;
    return 0;
}

/* Level `level`'s pictures, and its region's backgrounds and palette. A new region's
   pictures are fetched here (from disk on a Mac): the shells change level behind a page. */
static void bg_set(const art_bgset *set);

static void select_level(int level)
{
    if (!palette_ready) build_palette();
    LV = &ART_LEVEL[level >= 0 && level < ART_LEVELS ? level : 0];
    if (LV->region == region_slot) return;
    region_slot = LV->region;
    RG = &ART_REGION[region_slot];
    palette_serial++;
    jul_px_state = 0; /* the region's other parts go with it */
    page_px_part = page_px_failed = -1;
    region_px_slot = art_region_open(region_slot, ART_PART_MIDSOMMAR, &region_px) == 0 ? region_slot : -1;
    BG = 0;
    bg_set(&RG->bg);
}

/* Which of the region's background sets is shown (its own when that one has none). */
static void bg_set(const art_bgset *set)
{
    const uint8_t *p;
    const uint32_t *rows;
    if (set->sky < 0) set = &RG->bg;
    if (set == BG) return;
    BG = set;
    /* the colour of the sky's top row fills the screen above the pictures */
    /* first code of the row: literal or fill, short (1 byte) or long (3 bytes) */
    if (art_codes(&ART_SPRITES[BG->sky], &p, &rows) != 0) {
        sky_top = COL[K_SKY];
        return;
    }
    p += rows[0];
    sky_top = p[0] < 0x80 ? COL[K_SKY] : (p[0] & 0x3F) ? p[1] : p[3];
}

/* The level whose region holds the title's pictures (Tjärnen) or the end's (Kullen): the shells
   show it behind the title, so that the right region's pictures and palette are at hand. */
int scene_title_level(int end)
{
    int i, region = end ? 6 : 3;
    for (i = 0; i < ART_LEVELS; i++)
        if (ART_REGION[ART_LEVEL[i].region].region == region) return i;
    return 0;
}

/* The Christmas night (docs/JUL.md): the region's own colours in winter, the same mapping as
   the web page's winterHex: green that is not dark turns to snow, dark green to a cold spruce green,
   pale straw and sand to snow, the rest a little colder. Only the region's own colours (the
   backgrounds, the ground and the logs): the shared ones of the figures stay as they are. */
static int pal_jul, winter_slot = -1;
static rgb8 winter_pal[256];

static rgb8 winter_colour(rgb8 c)
{
    float r = c.r / 255.0f, g = c.g / 255.0f, b = c.b / 255.0f;
    float mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    float l = (mx + mn) / 2, dd = mx - mn, hue = 0, sat, H, S, L, cc, x, m, R, G, B;
    float al = 2 * l - 1 < 0 ? 1 - 2 * l : 2 * l - 1;
    rgb8 o;
    sat = dd == 0 ? 0 : dd / (1 - al);
    if (dd > 0) {
        if (mx == r) hue = 60 * ((g - b) / dd);
        else if (mx == g) hue = 60 * ((b - r) / dd + 2);
        else hue = 60 * ((r - g) / dd + 4);
        if (hue < 0) hue += 360;
    }
    H = hue; S = sat * 0.8f; L = l;
    if (hue >= 55 && hue <= 175 && sat > 0.1f) {
        if (l >= 0.3f) { H = 212; S = 0.32f; L = 0.84f + (l - 0.3f) * 0.2f; if (L > 0.96f) L = 0.96f; }
        else { H = 168; S = sat * 0.45f; L = l * 0.92f; }
    } else if (hue >= 25 && hue < 55 && l > 0.62f && sat < 0.75f) {
        H = 214; S = 0.25f; L = 0.9f;
    }
    al = 2 * L - 1 < 0 ? 1 - 2 * L : 2 * L - 1;
    cc = (1 - al) * S;
    x = H / 60;
    while (x >= 2) x -= 2;
    x = cc * (1 - (x - 1 < 0 ? 1 - x : x - 1));
    m = L - cc / 2;
    if (H < 60) { R = cc; G = x; B = 0; }
    else if (H < 120) { R = x; G = cc; B = 0; }
    else if (H < 180) { R = 0; G = cc; B = x; }
    else if (H < 240) { R = 0; G = x; B = cc; }
    else if (H < 300) { R = x; G = 0; B = cc; }
    else { R = cc; G = 0; B = x; }
    o.r = (uint8_t)((R + m) * 255 + 0.5f);
    o.g = (uint8_t)((G + m) * 255 + 0.5f);
    o.b = (uint8_t)((B + m) * 255 + 0.5f);
    return o;
}

const rgb8 *scene_palette(void)
{
    int i;
    if (region_slot < 0) select_level(0);
    if (!pal_jul) return ART_PALETTES[region_slot];
    if (winter_slot != region_slot) {
        for (i = 0; i < 256; i++)
            winter_pal[i] = i > ART_FIXED_COLOURS && i < 255 ? winter_colour(ART_PALETTES[region_slot][i]) : ART_PALETTES[region_slot][i];
        winter_slot = region_slot;
    }
    return winter_pal;
}

unsigned scene_palette_serial(void) { return palette_serial; }

void scene_set_level(scene_t *sc, int level)
{
    sc->level = level;
    select_level(level);
}

/* ---------------------------------------------------------------- presentation state */

void scene_init(scene_t *sc)
{
    memset(sc, 0, sizeof *sc);
    sc->full = 1;
    sc->level = -1;
    sc->name_level = -1; /* no name shown yet: level 0's shows too */
    select_level(0);
}

void scene_init_level(scene_t *sc)
{
    memset(sc->texts, 0, sizeof sc->texts);
    sc->shake_ms = sc->watch_ms = sc->shock_ms = sc->splash_ms = 0;
    memset(sc->phase, 0, sizeof sc->phase);
    sc->tit_set = 0;
    sc->full = 1;
    sc->page_shown = 0;
}

/*
 * A level starts, or starts over: its name and Tomten's tips show again, and a dream left
 * behind in the last try is not woken from in this one. Seen on the game's own clock, so every
 * way there is found (a page turned, R, the pause menu, back at the lantern after a game over)
 * and none that only goes on where the play was (a page in the middle of a level): the clock
 * is new (game_init), or it went back with nobody waking. Maran's dream has a new clock too
 * and is no start, and waking puts the old one back.
 */
static void watch_level_start(scene_t *sc, const game_state *s)
{
    int back = s->tick < sc->seen_tick;
    if (back && !s->dream && (s->tick <= 1 || !sc->seen_dream)) {
        sc->name_level = -1;
        sc->tips_level = -1;
        sc->tips_n = 0;
        sc->tip_id = -1;
        sc->dream_was = sc->dream_ms = sc->wake_ms = sc->veil_on = 0;
    }
    sc->seen_tick = s->tick;
    sc->seen_dream = s->dream;
}

void scene_invalidate(scene_t *sc) { sc->full = 1; sc->page_shown = 0; }

/* how far a text has risen, in world units: the 21 pixels of draw_texts over its 1600 ms */
static fx text_rise(const scene_text *t)
{
    int ms = t->ms < 0 ? 0 : t->ms > 1600 ? 1600 : t->ms;
    return (fx)((int64_t)FX(21) * (1600 - ms) / 1600); /* (more than 32 bits near the end) */
}

/*
 * A floating text. The same text again while it still shows only starts it over; another one
 * where one already floats goes above it, so they never lie on top of each other (the web page
 * does the same, msg in platform/web/index.html).
 */
static void add_text(scene_t *sc, const char *a, const char *b, fx x, fx y)
{
    char text[sizeof sc->texts[0].text];
    int i, k, best = 0;
    snprintf(text, sizeof text, "%s%s", a, b);
    for (i = 0; i < SCENE_MAX_TEXTS; i++) {
        scene_text *t = &sc->texts[i];
        if (t->ms > 0 && !strcmp(t->text, text)) {
            t->x = x;
            t->y = y;
            t->ms = 1600;
            return;
        }
    }
    for (k = 0; k < 4; k++) {
        const scene_text *near = NULL;
        for (i = 0; i < SCENE_MAX_TEXTS && !near; i++) {
            const scene_text *t = &sc->texts[i];
            fx dx = t->x - x, dy = t->y - text_rise(t) - y;
            if (t->ms > 0 && dx < FX(180) && dx > -FX(180) && dy < FX(14) && dy > -FX(14)) near = t;
        }
        if (!near) break;
        y = near->y - text_rise(near) - FX(16);
    }
    {   /* at most three float at once: the oldest fade first */
        int alive = 0;
        for (i = 0; i < SCENE_MAX_TEXTS; i++) alive += sc->texts[i].ms > 250;
        while (alive-- >= 3) {
            int old = -1;
            for (i = 0; i < SCENE_MAX_TEXTS; i++)
                if (sc->texts[i].ms > 250 && (old < 0 || sc->texts[i].ms < sc->texts[old].ms)) old = i;
            if (old >= 0) sc->texts[old].ms = 250;
        }
    }
    for (i = 0; i < SCENE_MAX_TEXTS; i++) {
        if (sc->texts[i].ms <= 0) {
            best = i;
            break;
        }
        if (sc->texts[i].ms < sc->texts[best].ms) best = i;
    }
    memcpy(sc->texts[best].text, text, sizeof text);
    sc->texts[best].x = x;
    sc->texts[best].y = y;
    sc->texts[best].ms = 1600;
}

/*
 * Where a floating text at (x, y) goes so that it lies over the heads of whoever stands under it,
 * not on their faces: the whole width of the text, as draw_texts lays it out (two lines past
 * 60 %) and where it draws it, kept inside the screen whose left edge is the world's `left`.
 */
static fx over_heads(const game_state *s, const char *text, fx x, fx y, fx left)
{
    static const int head[CHAR_COUNT] = { 150, 118, 170, 100 };
    fx reach, half, right = left + FX(SCREEN_W) * VIEW_SCALE_DEN / VIEW_SCALE_NUM;
    int k, w = s8_text_width(&FONT_MAIN, text);
    if (w > SCREEN_W * 6 / 10) w = w / 2 + 8;
    reach = FX(w / 2 + 20) * VIEW_SCALE_DEN / VIEW_SCALE_NUM;
    half = FX(w / 2 + 6) * VIEW_SCALE_DEN / VIEW_SCALE_NUM;
    if (x < left + half) x = left + half;
    if (x > right - half) x = right - half;
    if (reach < FX(90)) reach = FX(90);
    for (k = 0; k <= s->player_count; k++) {
        const body_t *b = k < s->player_count ? &s->players[k].b : &s->moss.b;
        fx top = b->y - FX(head[b->type] + 8);
        if (b->x - x < reach && x - b->x < reach && top < y) y = top;
    }
    return y;
}

void scene_take_events(scene_t *sc, const game_state *s)
{
    int i;
    watch_level_start(sc, s);
    for (i = 0; i < s->event_count; i++) {
        const game_event *e = &s->events[i];
        switch (e->type) {
        case EV_TEXT:
            if (s->ride) {
                /* over the raft (x is its place sideways); see ride_proj */
                fx x = FX(306) + fx_mul(fx_mul(e->x, FX(240) / 390), FX(17) / 10);
                add_text(sc, str_get((string_id)e->id), "", fx_clamp(x, FX(150), FX(463)), FX(226 - 26 * e->arg));
                break;
            }
            {
                char text[sizeof sc->texts[0].text];
                snprintf(text, sizeof text, "%s%s", str_get((string_id)e->id), e->arg ? str_get(STR_ALREADY_HAVE) : "");
                add_text(sc, str_get((string_id)e->id), e->arg ? str_get(STR_ALREADY_HAVE) : "", e->x,
                         over_heads(s, text, e->x, e->y, game_seen_left(s)));
            }
            break;
        case EV_SHAKE:
            sc->shake_ms = 330;
            sc->shake_strength = e->arg;
            break;
        case EV_WATCH:
            sc->watch_ms = 3000;
            sc->watch_x = e->x;
            sc->watch_y = e->y;
            break;
        case EV_SHOCKWAVE:
            sc->shock_ms = 400;
            sc->shock_x = e->x;
            sc->shock_y = e->y;
            break;
        case EV_SOUND:
            if (e->id == SFX_PIP) sc->tit_pip_ms = 350;
            if (e->id >= SFX_FLOWER && e->id <= SFX_ALL_FLOWERS) { /* picked: the nearest one cheers */
                sc->cheer_ms = 800;
                sc->cheer_x = FX_INT(e->x);
            }
            break;
        case EV_SPLASH:
            sc->splash_ms = 450;
            sc->splash_big = e->id ? 2 : 1; /* Näcken diving: twice the size */
            sc->splash_x = e->x;
            sc->splash_y = e->y;
            break;
        default:
            break;
        }
    }
}

void scene_update(scene_t *sc, int ms)
{
    int i;
    for (i = 0; i < SCENE_MAX_TEXTS; i++)
        if (sc->texts[i].ms > 0) sc->texts[i].ms -= ms;
    if (sc->shake_ms > 0) sc->shake_ms -= ms;
    if (sc->watch_ms > 0) sc->watch_ms -= ms;
    if (sc->shock_ms > 0) sc->shock_ms -= ms;
    if (sc->splash_ms > 0) sc->splash_ms -= ms;
    if (sc->tit_pip_ms > 0) sc->tit_pip_ms -= ms;
    if (sc->cheer_ms > 0) sc->cheer_ms -= ms;
    sc->clock_ms += ms;
}

/* ---------------------------------------------------------------- coordinates */

static fx cam_x;
static int shake_dx, shake_dy;

static int wscale(int world) { return world * VIEW_SCALE_NUM / VIEW_SCALE_DEN; }
static int sx(fx wx) { return (int)((((int64_t)(wx - cam_x)) * VIEW_SCALE_NUM / VIEW_SCALE_DEN) >> FX_SHIFT) + shake_dx; }
static int sy(fx wy) { return (int)((((int64_t)(wy - FX(VIEW_TOP))) * VIEW_SCALE_NUM / VIEW_SCALE_DEN) >> FX_SHIFT) + shake_dy; }

static uint32_t hash32(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

/* Sine for small animations: angle in 1/256 turns, result -amp..amp. */
static int wave(int32_t angle, int amp) { return (int)(((int64_t)fx_sin(FX(angle & 255)) * amp) >> FX_SHIFT); }
/* the wave angle (256 a turn) of something going k radians a second, ms into the scene: in 64 bits,
   since clock_ms only grows (ms * 14 * 256 would pass INT_MAX after ten minutes) */
static int32_t ms_angle(int32_t ms, int k) { return (int32_t)((int64_t)ms * k * 256 / 6283 % 256); }

/* On the Christmas night a picture's own Christmas picture where it has one (the Lucia bun,
   the Christmas flowers, Jultomten, ...: tools/bilder/capture/capture.html?jul), else the picture. */
static int art_id(int id) { return pal_jul && ART_JUL_OF[id] >= 0 ? ART_JUL_OF[id] : id; }

static void sprite(surface8 *d, int id, int x, int y, int flip)
{
    s8_sprite_t sp;
    const art_sprite *a = &ART_SPRITES[art_id(id)];
    sp.w = a->w;
    sp.h = a->h;
    sp.ox = a->ox;
    sp.oy = a->oy;
    if (art_codes(a, &sp.data, &sp.rows) != 0) return;
    s8_sprite(d, &sp, x, y, flip);
}

static void sprite_mono(surface8 *d, int id, int x, int y, int flip, uint8_t c)
{
    s8_sprite_t sp;
    const art_sprite *a = &ART_SPRITES[art_id(id)];
    sp.w = a->w;
    sp.h = a->h;
    sp.ox = a->ox;
    sp.oy = a->oy;
    if (art_codes(a, &sp.data, &sp.rows) != 0) return;
    s8_sprite_mono(d, &sp, x, y, flip, c);
}

/* ---------------------------------------------------------------- background and level */

/* The first screen row from which sprite `id`, drawn at (x, y), hides everything behind it
   across the whole screen width; SCREEN_H if it does not. */
static int cover_row(int id, int x, int y)
{
    const art_sprite *a = &ART_SPRITES[art_id(id)];
    int left = x - a->ox;
    if (a->solid >= a->h || left > 0 || left + a->w < SCREEN_W) return SCREEN_H;
    return y - a->oy + a->solid;
}

/* The region's layers, far to near: all six, or at low detail two (sky and layers 0-3 merged) */
static int layers(int low, int L[6])
{
    int i;
    if (low) {
        L[0] = BG->far;
        L[1] = BG->bg0 + 4;
        return 2;
    }
    L[0] = BG->sky;
    for (i = 0; i < ART_BG_LAYERS; i++) L[1 + i] = BG->bg0 + i;
    return 6;
}

/* in 1/100 of the camera's movement; -1: fixed to the screen */
static int parallax(int id)
{
    if (id == BG->sky) return -1;
    if (id == BG->far) return ART_FAR_PARALLAX;
    if (id == BG->mid) return ART_MID_PARALLAX;
    return ART_BG_PARALLAX[id - BG->bg0];
}

/* the level's decor between the backgrounds and the level, moving slower than the level */
static void draw_decor(surface8 *d)
{
    int k;
    for (k = 0; k < 2; k++)
        if (LV->deco[k] >= 0)
            sprite(d, LV->deco[k], -wscale((int)(((int64_t)cam_x * LV->deco_parallax[k] / 100) >> FX_SHIFT)) + shake_dx, sy(0), 0);
}

/*
 * The sky and the parallax layers (all six, or three merged ones at low detail). Each is drawn
 * only down to the row where the layers in front of it, and the ground, cover the screen
 * completely: that saves about a fifth of the pixels of a frame.
 */
static void draw_background(surface8 *d, int low)
{
    int L[6], n = layers(low, L), top = sy(0) - shake_dy, i, cover[6];
    int c = LV->ground >= 0 ? cover_row(LV->ground, sx(0), sy(0)) : SCREEN_H, c0 = c;
    for (i = n - 1; i >= 0; i--) {
        const art_sprite *a = &ART_SPRITES[L[i]];
        cover[i] = c;
        /* parallax layers are drawn twice, side by side, so they always span the screen */
        if (a->solid < a->h && top - a->oy + a->solid < c) c = top - a->oy + a->solid;
    }
    for (i = 0; i < n; i++) {
        int par = parallax(L[i]);
        s8_clip(d, 0, 0, SCREEN_W, cover[i]);
        if (par < 0) {
            sprite(d, L[i], 0, top, 0);
        } else {
            int scroll = wscale((int)(((int64_t)cam_x * par / 100) >> FX_SHIFT)) % ART_BG_PERIOD;
            sprite(d, L[i], -scroll, top, 0);
            sprite(d, L[i], ART_BG_PERIOD - scroll, top, 0);
        }
        S8_STAT_KIND(1);
    }
    s8_clip(d, 0, 0, SCREEN_W, c0);
    draw_decor(d);
    s8_clip(d, 0, 0, d->w, d->h);
}

/* Maran's dream is the level mirrored, without its pits and with only the water that has pads:
   the level's own ground picture (its shafts and banks where the awake level has them) does not
   fit it, so the dream gets a plain ground from the core's own water. It is darkened anyway. */
static void draw_dream_ground(surface8 *d, const game_state *s)
{
    int gy = sy(FX(s->ground_y)), top = LV->ground >= 0 ? cover_row(LV->ground, sx(0), sy(0)) : gy, i;
    if (top > gy) top = gy;
    s8_rect(d, 0, top, SCREEN_W, SCREEN_H - top, COL[K_LEAF]);
    s8_rect(d, 0, gy + wscale(24), SCREEN_W, SCREEN_H - gy, COL[K_LEAF_DARK]);
    s8_hline(d, 0, SCREEN_W - 1, gy, C_INK);
    for (i = 0; i < s->water_count; i++) { /* the opening down to the water (draw_water_front fills it) */
        int x0 = sx(FX(s->waters[i].x0)), x1 = sx(FX(s->waters[i].x1));
        if (x1 < 0 || x0 > SCREEN_W) continue;
        s8_rect(d, x0, gy, x1 - x0, SCREEN_H - gy, COL[K_DEEP]);
        s8_rect(d, x0 - 1, gy, 2, SCREEN_H - gy, C_INK);
        s8_rect(d, x1 - 1, gy, 2, SCREEN_H - gy, C_INK);
    }
}

static void draw_level(surface8 *d, const game_state *s)
{
    int i;
    /* the Christmas night's garden has a Christmas tree where the maypole stands, its own
       picture behind the ground (which has no pole then): 1-1's by the farm, the bonus level's
       in the middle */
    if (LV->ground >= 0 && art_id(LV->ground) != LV->ground)
        sprite(d, s->bonus.on ? ART_JULGRAN_BONUS : ART_JULGRAN, sx(FX(s->bonus.on ? s->bonus.pole_x : 170)), sy(FX(s->ground_y)), 0);
    if (s->dream) draw_dream_ground(d, s);
    else if (LV->ground >= 0) sprite(d, LV->ground, sx(0), sy(0), 0);
    for (i = 0; i < s->platform_count && i < LV->logs; i++) {
        const platform_t *p = &s->platforms[i];
        if (fog_hides(s, FX(p->x + p->w / 2))) continue; /* Tjärnen's fog: far away it does not show */
        sprite(d, LV->log0 + i, sx(FX(p->x)), sy(FX(p->y)), 0);
    }
    /* Berget's split ways: a shelf of rock (drawn with shapes: it is too long for a picture) */
    for (i = 0; i < s->shelf_count; i++) {
        const shelf_t *sh = &s->shelves[i];
        int x0 = sx(FX(sh->x)), x1 = sx(FX(sh->x + sh->w)), y0 = sy(FX(sh->y)), y1 = sy(FX(sh->y + sh->h)), xx;
        int32_t wx;
        if (x1 < -20 || x0 > SCREEN_W + 20) continue;
        s8_rect(d, x0 - 1, y0 - 1, x1 - x0 + 2, y1 - y0 + 2, C_INK);
        s8_rect(d, x0, y0, x1 - x0, y1 - y0, COL[K_ROCK]);
        s8_rect(d, x0, y0, x1 - x0, 3, COL[K_MOSSG]);
        for (wx = sh->x + 30; wx < sh->x + sh->w; wx += 30) { /* its rough underside */
            xx = sx(FX(wx));
            if (xx < -20 || xx > SCREEN_W + 20) continue;
            s8_triangle(d, xx - 12, y1, xx + 12, y1, xx + ((wx / 30) % 2 ? 4 : -3), y1 + 4 + (wx / 30) % 3 * 2, C_INK);
            s8_triangle(d, xx - 10, y1 - 1, xx + 10, y1 - 1, xx + ((wx / 30) % 2 ? 4 : -3), y1 + 2 + (wx / 30) % 3 * 2, COL[K_ROCK]);
            if ((wx / 30) % 3 == 1) s8_line(d, xx, y0 + 6, xx + 12, y0 + 10, COL[K_ROCK_HI]);
        }
    }
    /* Myren's gungfly on dry land: a dark, wet patch of moss that bobs */
    for (i = 0; i < s->quag_count; i++) {
        int x0 = sx(FX(s->quag_x0[i])), x1 = sx(FX(s->quag_x1[i])), gy = sy(FX(s->ground_y));
        int bob = (s->tick / 12) & 1;
        if (x1 < 0 || x0 > SCREEN_W) continue;
        s8_ellipse(d, (x0 + x1) / 2, gy + 3 + bob, (x1 - x0) / 2, 5, COL[K_DARK]);
        s8_dither_rect(d, x0 + 4, gy - 1 + bob, x1 - x0 - 8, 4, COL[K_TEAL]);
    }
    /* Mosslurven's traps: a trip wire between two pegs (slack once snapped), and the moss mat */
    for (i = 0; i < s->trap_count; i++) {
        int x = sx(FX(s->trap_x[i])), gy = sy(FX(s->ground_y));
        if (x < -80 || x > SCREEN_W + 80) continue;
        if (s->trap_kind[i] == TRAP_WIRE) {
            s8_line(d, x - 8, gy, x - 8, gy - 9, COL[K_WOOD]);
            s8_line(d, x + 8, gy, x + 8, gy - 9, COL[K_WOOD]);
            if (s->trap_state[i] == 1) s8_hline(d, x - 8, x + 8, gy - 7, COL[K_INK]);
            else s8_line(d, x - 8, gy - 7, x - 4, gy - 1, COL[K_INK]);
        } else if (s->trap_state[i] > 0) {
            int bob = (s->tick / 10) & 1, w = sx(FX(MOSSMAT_W)) - sx(0);
            s8_ellipse(d, x, gy + 1 + bob, w / 2, 5, COL[K_MOSSG]);
            s8_dither_rect(d, x - w / 2 + 6, gy - 2 + bob, w - 12, 3, COL[K_LEAF_DARK]);
        }
    }
    /* and the fog bank itself, a pale haze over the water's edge: thinner toward its top and its
       ends, and rounded there, so it is a haze and no pale wall */
    for (i = 0; i < s->fog_count; i++) {
        int x0 = sx(FX(s->fog_x0[i])), x1 = sx(FX(s->fog_x1[i])), left = 1, right = 1;
        int y0 = sy(FX(s->ground_y - 150)), h = sy(FX(s->ground_y - 40)) - y0;
        if (x1 < 0 || x0 > SCREEN_W) continue;
        if (x0 < 0) x0 = 0, left = 0;
        if (x1 > SCREEN_W) x1 = SCREEN_W, right = 0;
        s8_dither_fade(d, x0, y0, x1 - x0, h, C_CREAM, left, right, h * 2 / 3);
    }
}

/* The platform game's obstacles (core/hinder.c), drawn with shapes: behind the figures the fly
   agarics, nest boxes, seesaws, burrows and the branches the cones hang from; in front of them
   (draw_hinder_front) the rolling stones, the cones and the dark down in the pits. A moving
   log is the map's own log picture, drawn where the core has it (draw_level). */
static void draw_hinder(surface8 *d, const game_state *s)
{
    int i, gy = sy(FX(s->ground_y));
    for (i = 0; i < s->burrow_count; i++) {
        int x0 = sx(FX(s->burrow_x0[i])), x1 = sx(FX(s->burrow_x1[i]));
        if (x1 < -40 || x0 > SCREEN_W + 40) continue;
        s8_clip(d, 0, 0, d->w, gy + 1); /* only the mounds above the line: the ground's own picture is below it */
        s8_ellipse(d, x0, gy, wscale(31), wscale(25), C_INK);
        s8_ellipse(d, x0, gy, wscale(29), wscale(23), COL[K_WOOD]);
        s8_ellipse(d, x0, gy + 1, wscale(14), wscale(15), COL[K_TUNNEL]);
        s8_ellipse(d, x1, gy, wscale(20), wscale(15), C_INK);
        s8_ellipse(d, x1, gy, wscale(19), wscale(14), COL[K_WOOD]);
        s8_ellipse(d, x1, gy + 1, wscale(9), wscale(9), COL[K_TUNNEL]);
        s8_clip(d, 0, 0, d->w, d->h);
    }
    for (i = 0; i < s->mush_count; i++) { /* its cap's top is where a figure lands */
        int x = sx(FX(s->mush_x[i])), y = sy(FX(s->mush_y[i])), q = s->mush_squash[i];
        int h = wscale(MUSH_H) - q * wscale(5) / MUSH_SQUASH, rx = wscale(MUSH_W / 2) + q * wscale(4) / MUSH_SQUASH;
        if (x < -40 || x > SCREEN_W + 40) continue;
        s8_rect(d, x - wscale(6) - 1, y - h + wscale(8), wscale(12) + 2, h - wscale(8) + 1, C_INK);
        s8_rect(d, x - wscale(6), y - h + wscale(8), wscale(12), h - wscale(8), C_CREAM);
        s8_ellipse(d, x, y - h + wscale(7), rx + 1, wscale(7) + 1, C_INK);
        s8_ellipse(d, x, y - h + wscale(7), rx, wscale(7), COL[K_RED]);
        s8_disc(d, x - rx / 2, y - h + wscale(5), wscale(2) + 1, C_CREAM);
        s8_disc(d, x + wscale(2), y - h + wscale(3), wscale(2), C_CREAM);
        s8_disc(d, x + rx / 2 + 1, y - h + wscale(7), wscale(2) + 1, C_CREAM);
    }
    for (i = 0; i < s->nest_count; i++) {
        const nest_t *n = &s->nests[i];
        int up = n->bump > 0 ? wscale(5) * n->bump / NEST_BUMP : 0;
        int x = sx(FX(n->x)), y = sy(FX(n->y)) - up, w = wscale(NEST_W), h = wscale(NEST_H);
        if (x < -40 || x > SCREEN_W + 40) continue;
        s8_rect(d, x - w / 2 - 1, y - h - 1, w + 2, h + 2, C_INK);
        s8_rect(d, x - w / 2, y - h, w, h, COL[K_WOOD_END]);
        s8_triangle(d, x - w / 2 - wscale(5), y - h + 1, x + w / 2 + wscale(5), y - h + 1, x, y - h - wscale(12), C_INK);
        s8_triangle(d, x - w / 2 - wscale(3), y - h, x + w / 2 + wscale(3), y - h, x, y - h - wscale(10), COL[K_WOOD]);
        s8_disc(d, x, y - h + wscale(11), wscale(5), COL[K_TUNNEL]);
        if (!n->used) s8_disc(d, x, y - h + wscale(11), wscale(2) + 1, COL[K_GOLD]);
    }
    for (i = 0; i < s->seesaw_count; i++) {
        const seesaw_t *w = &s->seesaws[i];
        const platform_t *l = &s->platforms[w->plat], *r = &s->platforms[w->plat + 1];
        int cx = sx(FX(w->x + w->w / 2)), x0 = sx(FX(w->x)), x1 = sx(FX(w->x + w->w));
        int yl = sy(FX(l->y)), yr = sy(FX(r->y)), k;
        if (x1 < -20 || x0 > SCREEN_W + 20) continue;
        s8_triangle(d, cx - wscale(19), gy + 1, cx + wscale(19), gy + 1, cx, sy(FX(w->y + 4)), C_INK);
        s8_triangle(d, cx - wscale(16), gy, cx + wscale(16), gy, cx, sy(FX(w->y + 7)), COL[K_ROCK]);
        for (k = -1; k <= wscale(10); k++) s8_line(d, x0, yl + k, x1, yr + k, k < 0 || k == wscale(10) ? C_INK : COL[K_WOOD]);
    }
    for (i = 0; i < s->pine_count; i++) {
        int x = sx(FX(s->pines[i].x)), y = sy(FX(s->pines[i].y)), k;
        if (x < -60 || x > SCREEN_W + 60) continue;
        for (k = -1; k <= 1; k++) s8_line(d, x - wscale(34), y - wscale(10) + k, x + wscale(10), y - wscale(8) + k, COL[K_WOOD]);
        for (k = 0; k < 5; k++) {
            int bx = x - wscale(30) + k * wscale(9);
            s8_line(d, bx, y - wscale(11), bx - wscale(5), y - wscale(19), COL[K_LEAF_DARK]);
            s8_line(d, bx, y - wscale(10), bx + wscale(3), y - wscale(3), COL[K_LEAF_DARK]);
        }
    }
}

static void draw_cone(surface8 *d, int x, int y)
{
    s8_ellipse(d, x, y + wscale(13), wscale(6) + 1, wscale(13) + 1, C_INK);
    s8_ellipse(d, x, y + wscale(13), wscale(6), wscale(13), COL[K_WOOD]);
    s8_hline(d, x - wscale(4), x + wscale(4), y + wscale(8), C_INK);
    s8_hline(d, x - wscale(4), x + wscale(4), y + wscale(15), C_INK);
}

static void draw_hinder_front(surface8 *d, const game_state *s)
{
    int i, gy = sy(FX(s->ground_y));
    for (i = 0; i < s->pit_count; i++) { /* the dark that a figure sinks into */
        int x0 = sx(FX(s->pit_x0[i])), x1 = sx(FX(s->pit_x1[i]));
        if (x1 < 0 || x0 > SCREEN_W) continue;
        s8_dither_rect(d, x0, gy + wscale(18), x1 - x0, wscale(16), COL[K_TUNNEL]);
        s8_rect(d, x0, gy + wscale(34), x1 - x0, SCREEN_H - gy, COL[K_TUNNEL]);
    }
    for (i = 0; i < s->roller_count; i++) {
        const roller_t *r = &s->rollers[i];
        int x = sx(r->rx), y = sy(r->ry - FX(ROLL_R)), rr = wscale(ROLL_R), a = FX_INT(r->turn) & 255;
        fx c = fx_sin(FX(a + 64)), sn = fx_sin(FX(a));
        if (!r->on || x < -30 || x > SCREEN_W + 30) continue;
        s8_disc(d, x, y, rr + 1, C_INK);
        s8_disc(d, x, y, rr, COL[K_ROCK]);
        s8_line(d, x - FX_INT(fx_mul(c, FX(rr - 3))), y - FX_INT(fx_mul(sn, FX(rr - 3))), x + FX_INT(fx_mul(c, FX(rr - 3))), y + FX_INT(fx_mul(sn, FX(rr - 3))), C_INK);
        s8_disc(d, x - rr / 3, y - rr / 3, 2, COL[K_ROCK_HI]);
    }
    for (i = 0; i < s->pine_count; i++) {
        const pine_t *c = &s->pines[i];
        int x = sx(FX(c->x)), y = sy(FX(c->y));
        if (x < -40 || x > SCREEN_W + 40) continue;
        switch (c->phase) {
        case PINE_SHAKING: draw_cone(d, x + ((c->t / 3) & 1 ? 2 : -2), y); break;
        case PINE_FALLING: draw_cone(d, x, sy(c->fy) - wscale(26)); break;
        case PINE_LYING:
            s8_ellipse(d, x, gy - wscale(6), wscale(13) + 1, wscale(6) + 1, C_INK);
            s8_ellipse(d, x, gy - wscale(6), wscale(13), wscale(6), COL[K_WOOD]);
            break;
        case PINE_GROWING:
            if (c->t > PINE_GROW / 2) draw_cone(d, x, y);
            else s8_disc(d, x, y + wscale(4), wscale(3), COL[K_LEAF]);
            break;
        default: draw_cone(d, x, y); break;
        }
    }
}

/* The lily pads: they sink on their beat and shiver just before (core/physics.c). */
static void draw_lilies(surface8 *d, const game_state *s)
{
    int i;
    for (i = 0; i < s->lily_count && LV->lilies > 0; i++) {
        const lily_t *l = &s->lilies[i];
        int dx = lily_trembles(s, l) ? ((s->tick & 2) ? 1 : -1) : 0;
        if (l->beat == LILY_HOLE) continue; /* a hölje with no bridge: no pad (docs/planer/PLAN_DROMBRON.md) */
        if (l->beat == LILY_MIST) { /* the dream bridge: a pale pad of mist */
            int cx = sx(FX(l->x + l->w / 2)), y = sy(FX(s->ground_y + WATER_BELOW + 3)), rx = wscale(l->w / 2 + 4);
            s8_ellipse(d, cx, y, rx + 1, wscale(6) + 1, C_FOAM);
            s8_ellipse(d, cx, y, rx, wscale(6), COL[K_SNOW]);
            s8_hline(d, cx - rx / 2, cx + rx / 3, y - wscale(2), C_FOAM);
            continue;
        }
        sprite(d, LV->lily0 + i % LV->lilies, sx(FX(l->x)) + dx, sy(FX(s->ground_y + WATER_BELOW + l->depth)), 0);
        if (l->depth > LILY_SOLID_DEPTH) {
            /* rings spreading on the water while it is under */
            int y = sy(FX(s->ground_y + WATER_BELOW + 3)), out = wscale(4 + l->depth * 14 / LILY_DEPTH);
            int x0 = sx(FX(l->x)), x1 = sx(FX(l->x + l->w));
            s8_hline(d, x0 - out - wscale(10), x0 - out, y, C_FOAM);
            s8_hline(d, x1 + out, x1 + out + wscale(10), y, C_FOAM);
        }
    }
}

/* In front of the figures: the water a fallen figure sinks into, and the lower half of the pads. */
static void draw_water_front(surface8 *d, const game_state *s)
{
    int i;
    for (i = 0; i < s->water_count; i++) {
        int x0 = sx(FX(s->waters[i].x0)), x1 = sx(FX(s->waters[i].x1)), y = sy(FX(s->ground_y + WATER_BELOW + 6));
        if (water_holje(s, i)) { /* a hölje: black, with a glossy streak (docs/planer/PLAN_DROMBRON.md) */
            s8_rect(d, x0, y, x1 - x0, SCREEN_H - y, COL[K_TUNNEL]);
            s8_hline(d, x0 + (x1 - x0) / 8, x0 + (x1 - x0) / 2, y + wscale(2), C_FOAM);
            continue;
        }
        s8_rect(d, x0, y, x1 - x0, SCREEN_H - y, C_WATER);
        s8_hline(d, x0, x1 - 1, y, C_FOAM);
    }
}

static void draw_foreground(surface8 *d)
{
    /* ferns and bushes in front of everything, moving faster than the world */
    int x = -wscale((int)(((int64_t)cam_x * 5 / 4) >> FX_SHIFT)) + shake_dx, y = sy(0), i;
    for (i = 0; i < LV->fgs; i++) sprite(d, LV->fg0 + i, x, y, 0);
}

/* ---------------------------------------------------------------- characters */

typedef struct {
    int first; /* ART_ id of the first pose */
    int stride, walk, run;
} char_art;

static const char_art CHAR_ART[CHAR_COUNT] = {
    { ART_LASSE_IDLE0, ART_LASSE_STRIDE, ART_LASSE_WALK, ART_LASSE_RUN },
    { ART_MAJKEN_IDLE0, ART_MAJKEN_STRIDE, ART_MAJKEN_WALK, ART_MAJKEN_RUN },
    { ART_MOSS_IDLE0, ART_MOSS_STRIDE, ART_MOSS_WALK, ART_MOSS_RUN },
    { ART_STINA_IDLE0, ART_STINA_STRIDE, ART_STINA_WALK, ART_STINA_RUN },
};

typedef struct {
    int pound, slide, attack, blow, hurt, scared, riding, crawl;
    int hang; /* Lasse or Majken under a giant dandelion seed in the air */
    int flee, hide, sink; /* Mosslurven: steps of leaping away, of hiding, of sinking away */
    int sit; /* Mosslurven: sitting down, tired (6-3) */
    int dream; /* Mosslurven in Maran's dream: bigger, and dark all through */
    int finale; /* Mosslurven in the finale: 1 sad, 2 sneezing, 3 thrown off the horse, 4 giving, 5 dancing */
    int seated; /* Lasse and Majken: 1 sitting down for a rest (player_sits) */
    int mood; /* MOOD_*: only on the ground and when nothing else shows */
} pose_flags;

/* The moods (as the web's moodPose): Lasse and Majken cheer when they pick something, back off
   from a väsen close in front, and fidget standing about before they sit (Lasse yawns and looks
   at his key, Majken waves and picks a flower); Mosslurven, waiting, teases and laughs. */
enum { MOOD_NONE, MOOD_CHEER, MOOD_FEAR, MOOD_FIDGET1, MOOD_FIDGET2, MOOD_TEASE, MOOD_LAUGH };
static int mood_art(int type, int mood)
{
    if (type == CHAR_MOSS) return mood == MOOD_TEASE ? ART_MOSS_TEASE : mood == MOOD_LAUGH ? ART_MOSS_LAUGH : -1;
    if (type == CHAR_LASSE)
        return mood == MOOD_CHEER ? ART_LASSE_CHEER : mood == MOOD_FEAR ? ART_LASSE_FEAR
             : mood == MOOD_FIDGET1 ? ART_LASSE_YAWN : mood == MOOD_FIDGET2 ? ART_LASSE_WATCH : -1;
    if (type == CHAR_STINA)
        return mood == MOOD_CHEER ? ART_STINA_CHEER : mood == MOOD_FEAR ? ART_STINA_FEAR
             : mood == MOOD_FIDGET1 ? ART_STINA_WAVE : mood == MOOD_FIDGET2 ? ART_STINA_PICK : -1;
    return mood == MOOD_CHEER ? ART_MAJKEN_CHEER : mood == MOOD_FEAR ? ART_MAJKEN_FEAR
         : mood == MOOD_FIDGET1 ? ART_MAJKEN_WAVE : mood == MOOD_FIDGET2 ? ART_MAJKEN_PICK : -1;
}

/* Lasse's or Majken's sitting pictures: SEAT_SIT, SEAT_ROW0, SEAT_ROW1 (the oars pulled home), SEAT_DUCK */
enum { SEAT_SIT, SEAT_ROW0, SEAT_ROW1, SEAT_DUCK };
static int seat_art(int type, int seat)
{
    return (type == CHAR_LASSE ? ART_LASSE_SIT : type == CHAR_STINA ? ART_STINA_SIT : ART_MAJKEN_SIT) + seat;
}

static int kid_mood(const scene_t *sc, const game_state *s, int i)
{
    const player_t *p = &s->players[i], *o = &s->players[player_other(s, i)];
    int k, px = FX_INT(p->b.x), py = FX_INT(p->b.y), sp = FX_INT(fx_abs(p->b.vx) * STEPS_PER_SECOND);
    if (!p->b.ground || p->attack || p->blow > 0 || p->hurt || p->slide > 0 || p->pound || p->riding || p->horse || p->crawl ||
        p->stuck > 0 || p->resting || player_sits(s, i))
        return MOOD_NONE;
    if (sc->cheer_ms > 0 && abs(sc->cheer_x - px) < 160 && abs(sc->cheer_x - px) <= abs(sc->cheer_x - FX_INT(o->b.x)))
        return sp < 130 ? MOOD_CHEER : MOOD_NONE;
    if (sp < 130)
        for (k = 0; k < MAX_CREATURES; k++) {
            const creature_t *e = &s->creatures[k];
            int ex = FX_INT(e->x);
            if (e->active && !e->gone && e->stun <= 0 && abs(ex - px) < 120 && (ex - px) * (p->b.dir < 0 ? -1 : 1) > -20 &&
                abs(FX_INT(e->y) - py) < 70)
                return MOOD_FEAR;
        }
    if (sp == 0 && p->idle >= TICKS(3500) && p->idle < TICKS(5300)) return MOOD_FIDGET1;
    if (sp == 0 && p->idle >= TICKS(5500) && p->idle < TICKS(7700)) return MOOD_FIDGET2;
    return MOOD_NONE;
}

/* Like the prototype's pose(), but choosing one of the captured poses. */
static void draw_character(scene_t *sc, surface8 *d, const body_t *b, pose_flags f, int ms)
{
    const char_art *a = &CHAR_ART[b->type];
    int sp = FX_INT(fx_abs(b->vx) * STEPS_PER_SECOND); /* world units per second */
    int lo = a->walk * 6 / 10;
    int s256 = sp <= lo ? 0 : sp >= a->run ? 256 : (sp - lo) * 256 / (a->run - lo);
    int pose;
    int32_t *phase = &sc->phase[b->type];
    if ((f.riding || f.seated) && b->type != CHAR_MOSS && !f.hurt && !f.attack && !f.blow) {
        /* on his shoulders, astride the horse, or sat down for a rest */
        /* (the sitting picture sits where its feet were: up on the horse's back, up on his shoulders) */
        fx y = b->y - (f.riding == 2 ? FX(HORSE_SIT_DY + 24) : f.riding ? FX(14) : 0);
        sprite(d, seat_art(b->type, SEAT_SIT), sx(b->x), sy(y), b->dir < 0);
        return;
    }
    if (f.riding) {
        pose = POSE_IDLE0 + (sc->clock_ms % 2618) * 4 / 2618;
    } else if (!b->ground) {
        pose = b->vy < 0 ? POSE_UP : POSE_DOWN;
    } else if (sp < 6) {
        pose = POSE_IDLE0 + (sc->clock_ms % 2618) * 4 / 2618; /* breathing, sin(2.4 t) */
    } else {
        /* the prototype's walk cycle advances speed / (stride * (1 + 0.4 s)) radians a second;
           phase counts whole cycles in 1/65536 */
        *phase += (int32_t)((int64_t)sp * ms * 65536 * 256 / ((int64_t)a->stride * (256 + s256 * 4 / 10) * 6283));
        pose = (s256 > 128 ? POSE_RUN0 : POSE_WALK0) + ((*phase >> 13) & 7);
    }
    if (b->type == CHAR_MOSS) {
        if (f.finale == 1) pose = POSE_SAD0 + (int)(sc->clock_ms / 700 % 2);
        else if (f.finale == 2) pose = POSE_SCARE;
        else if (f.finale == 3) pose = POSE_HURT;
        else if (f.finale == 4) pose = POSE_GIVE;
        else if (f.finale == 5) pose = POSE_DANCE0 + (int)(sc->clock_ms / 260 % 4);
        else if (f.sit) pose = POSE_SIT;
        else if (f.sink) pose = POSE_SINK0 + (f.sink * 6 / MOSS_SINK_TICKS > 5 ? 5 : f.sink * 6 / MOSS_SINK_TICKS);
        else if (f.hide && f.hide < MOSS_HIDE_IN) pose = POSE_HIDE0 + f.hide * 4 / MOSS_HIDE_IN;
        else if (f.hide) pose = POSE_PEEK0 + (sc->clock_ms % 3696) * 4 / 3696; /* sin(1.7 t) */
        else if (f.flee) pose = POSE_FLEE0 + (int)(((*phase & 0xFFFF) * 6) >> 16);
    }
    if (f.scared) pose = b->ground ? POSE_SCARE : POSE_SCAREUP;
    if (f.blow) pose = POSE_BLOW;
    if (f.attack) pose = POSE_ATTACK0 + (f.attack > KEY_ATTACK_TICKS * 2 / 3 ? 0 : f.attack > KEY_ATTACK_TICKS / 3 ? 1 : 2);
    if (f.slide) pose = POSE_SLIDE;
    if (f.pound) pose = POSE_POUND;
    if (f.hurt) {
        if ((f.hurt * 12 / STEPS_PER_SECOND) % 2) return; /* blinks while hurt */
        pose = POSE_HURT;
    }
    if (f.mood && b->ground && !f.attack && !f.blow && !f.slide && !f.pound && !f.hurt && !f.scared && !f.crawl &&
        !f.hide && !f.sink && !f.sit && !f.finale && !f.dream && mood_art(b->type, f.mood) >= 0) {
        sprite(d, mood_art(b->type, f.mood), sx(b->x), sy(b->y), b->dir < 0);
        return;
    }
    if (f.crawl && !f.hurt) { /* on all fours: hands and knees in turn, two to a stride */
        sprite(d, (b->type == CHAR_STINA ? ART_STINA_CRAWL0 : ART_MAJKEN_CRAWL0) + ((*phase >> 13) & 3), sx(b->x), sy(b->y), b->dir < 0);
        return;
    }
    if (f.hang && !f.hurt && !b->ground && b->type != CHAR_MOSS) { /* hanging from the stalk, legs dangling */
        sprite(d, (b->type == CHAR_LASSE ? ART_LASSE_HANG0 : b->type == CHAR_STINA ? ART_STINA_HANG0 : ART_MAJKEN_HANG0) + (sc->clock_ms / 320) % 2, sx(b->x), sy(b->y), b->dir < 0);
        return;
    }
    if (f.dream) { /* a shadow, drawn a little wider and taller than himself */
        int k, x = sx(b->x), y = sy(b->y);
        for (k = -1; k <= 1; k++) {
            sprite_mono(d, a->first + pose, x + k * 3, y, b->dir < 0, C_INK);
            sprite_mono(d, a->first + pose, x + k * 3, y - 4, b->dir < 0, C_INK);
        }
        return;
    }
    sprite(d, a->first + pose, sx(b->x), sy(b->y), b->dir < 0);
}

/*
 * The great tit: sits on Mosslurven's head and hops, flutters above him when he runs, sits on
 * the moss when he hides (and pips, giving him away), and flies off when he sinks away. As on
 * the web (titStep in index.html), in world px.
 */
static void draw_tit(scene_t *sc, surface8 *d, const moss_t *m, const helper_t *h, int pile_x, int ms)
{
    int mx = FX_INT(m->b.x), my = FX_INT(m->b.y), dir = m->b.dir < 0 ? -1 : 1;
    int tx, ty, perch = 1, dx, dy, dist, v, flying, id, hop = 0;
    if (!sc->tit_set) {
        sc->tit_set = 1;
        sc->tit_x = mx;
        sc->tit_y = my - 115;
        sc->tit_dir = 1;
        sc->tit_away_ms = 0;
    }
    if (h && h->phase != HELP_AWAY) {
        /* the helper (core/helper.c): off to the stuck players, sitting where the core has it */
        sc->tit_away_ms = 0;
        tx = FX_INT(h->x);
        ty = FX_INT(h->y);
        perch = h->phase == HELP_TIP || (h->phase == HELP_SHOW && h->x == h->spot_x && h->y == h->spot_y);
        dir = h->dir;
    } else if (m->escaped && pile_x >= 0) {
        /* hidden in a pile on the top of Kullen: the tit sits on it, and pips now and then */
        sc->tit_away_ms = 0;
        tx = pile_x;
        ty = FX_INT(m->b.y) - 66;
        if (sc->clock_ms % 2900 < 300) sc->tit_pip_ms = 120;
    } else if (m->escaped || m->sink > MOSS_SINK_TICKS * 3 / 5) {
        /* away over the trees */
        if (sc->tit_away_ms > 1500) return;
        sc->tit_away_ms += ms;
        tx = sc->tit_x + 140 * ms / 1000 + 1;
        ty = sc->tit_y - 90 * ms / 1000 - 1;
        perch = 0;
    } else {
        sc->tit_away_ms = 0;
        if (m->hide) {
            tx = mx - dir * 7;
            ty = my - 52;
        } else if (m->slip || !m->b.ground || fx_abs(m->b.vx) * STEPS_PER_SECOND > FX(150) || m->sink) {
            tx = mx - dir * 11;
            ty = my - 156 + FX_INT(fx_sin(FX((sc->clock_ms % 698) * 256 / 698)) * 3);
            perch = 0;
        } else {
            tx = mx + dir * 5;
            ty = my - 116;
        }
    }
    dx = tx - sc->tit_x;
    dy = ty - sc->tit_y;
    dist = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
    v = (perch ? 380 : 700) * ms / 1000 + 1;
    flying = !perch || dist > 2;
    if (dist <= v) {
        sc->tit_x = tx;
        sc->tit_y = ty;
    } else {
        sc->tit_x += dx * v / dist;
        sc->tit_y += dy * v / dist;
    }
    if (flying && (dx > 1 || dx < -1)) sc->tit_dir = dx > 0 ? 1 : -1;
    else if (!flying) sc->tit_dir = dir;
    if (flying) {
        id = ART_TIT_FLY0 + (sc->clock_ms / 40) % 3;
    } else {
        int t = sc->clock_ms % 1300;
        id = sc->tit_pip_ms > 0 ? ART_TIT_PIP : ART_TIT_SIT;
        if (t < 250) hop = (int)(5 * fx_sin(FX(t * 128 / 250)) >> FX_SHIFT); /* a little hop now and then */
    }
    sprite(d, id, sx(FX(sc->tit_x)), sy(FX(sc->tit_y - hop)), sc->tit_dir < 0);
}

/* Bäckahästen: grazing, rearing, galloping (with its own stride clock) or diving. */
static void draw_horse(scene_t *sc, surface8 *d, const horse_t *h)
{
    int id;
    if (!h->home || h->phase == HORSE_GONE) return;
    if (h->phase == HORSE_GRAZE) id = ART_HORSE_GRAZE0 + (sc->clock_ms / 1200) % 2;
    else if (h->phase == HORSE_REAR) id = ART_HORSE_REAR;
    else if (h->phase == HORSE_GALLOP) id = ART_HORSE_RUN0 + (sc->clock_ms / (h->bolt > 0 ? 50 : 80)) % 4; /* bolting: wilder */
    else id = ART_HORSE_DIVE;
    sprite(d, id, sx(h->x), sy(h->y), 0);
}

/* ---------------------------------------------------------------- creatures and items */

/* frames counted from a first one must lie as drawn here among the generated art (a vittra's
   waddle once ran into the frog's pictures; keys and cones take turns) */
typedef char art_order_check[(ART_KEY1 == ART_KEY0 + 2 && ART_KEY7 == ART_KEY0 + 14 && ART_CONE7 == ART_CONE0 + 14
                              && ART_KRAKA3 == ART_KRAKA0 + 3 && ART_HORSE_RUN3 == ART_HORSE_RUN0 + 3) ? 1 : -1];

static void draw_creature(surface8 *d, const creature_t *e, int frozen)
{
    int x = sx(e->x), y = sy(e->y), id;
    const char *label = 0;
    if (x < -60 || x > SCREEN_W + 60) return;
    if (e->type == CREATURE_OWL) /* on its branch, hooting, or on the wing (also when knocked) */
        id = e->stun > 0 || e->hop >= OWL_DIVING ? ART_UGGLA2 : e->hop == OWL_WARNING ? ART_UGGLA1 : ART_UGGLA0;
    else if (e->stun > 0 && e->stun_kind == STUN_FALL)
        id = e->type == CREATURE_VITTRA ? ART_VITTRA_FALL : e->type == CREATURE_FROG ? ART_GRODA_FALL
           : e->type == CREATURE_WISP ? ART_IRRBLOSS_FALL : e->type == CREATURE_CAT ? ART_KATT_FALL
           : e->type == CREATURE_BADGER ? ART_GRAVLING_FALL : e->type == CREATURE_VATTE ? ART_VATTE_FALL
           : e->type == CREATURE_MAGPIE ? ART_SKATA_FALL : ART_KRAKA_FALL;
    else if (e->stun > 0 || frozen) /* stunned or frozen: standing still */
        id = e->type == CREATURE_VITTRA ? ART_VITTRA0 : e->type == CREATURE_FROG ? ART_GRODA0 : e->type == CREATURE_WISP ? ART_IRRBLOSS0
           : e->type == CREATURE_CAT ? ART_KATT0 : e->type == CREATURE_BADGER ? ART_GRAVLING0 : e->type == CREATURE_VATTE ? (e->hop ? ART_VATTE1 : ART_VATTE0)
           : e->type == CREATURE_MAGPIE ? (e->wait > 0 ? ART_SKATA1 : ART_SKATA0) : ART_KRAKA1;
    else if (e->type == CREATURE_MAGPIE) /* with or without a stolen flower */
        id = e->wait > 0 ? ART_SKATA1 : ART_SKATA0;
    else if (e->type == CREATURE_VATTE) /* walking, or curled into a stone near a player */
        id = e->hop ? ART_VATTE1 : (e->t / 8) % 2 ? ART_VATTE2 : ART_VATTE0; /* curled, or waddling */
    else if (e->type == CREATURE_BADGER) /* ambles, and now and then stands digging */
        id = e->t % (BADGER_DIG_EVERY + BADGER_DIG_TICKS) >= BADGER_DIG_EVERY ? ART_GRAVLING1 : (e->t / 8) % 2 ? ART_GRAVLING2 : ART_GRAVLING0;
    else if (e->type == CREATURE_CAT) /* sits a while and washes a paw, then runs */
        id = e->t % (CAT_RUN_TICKS + CAT_SIT_TICKS) >= CAT_RUN_TICKS ? ART_KATT1 : (e->t / 5) % 2 ? ART_KATT2 : ART_KATT0;
    else if (e->type == CREATURE_VITTRA) { /* the waddle, as the page's 9 rad/s; the frames are not
                                              in a row among the art (VITTRA_FALL and GRODA0 follow VITTRA0) */
        static const int WADDLE[4] = { ART_VITTRA0, ART_VITTRA1, ART_VITTRA2, ART_VITTRA3 };
        id = WADDLE[(e->t * 2 / 17) % 4];
    }
    else if (e->type == CREATURE_FROG) /* crouching before the hop, in the air, croaking */
        id = e->y < e->base_y ? ART_GRODA2 : e->hop > FROG_HOP_TICKS - 18 ? ART_GRODA1
           : e->hop > 12 && e->hop < 44 && (e->t / 20) % 2 ? ART_GRODA3 : ART_GRODA0;
    else if (e->type == CREATURE_WISP) { /* flickering */
        static const int FLICKER[4] = { ART_IRRBLOSS0, ART_IRRBLOSS1, ART_IRRBLOSS0, ART_IRRBLOSS2 };
        id = FLICKER[(e->t / 5) % 4];
    }
    else {
        /* wing beat sin(14 t) in the prototype: one of four captured angles */
        int w = (e->stun > 0 || frozen) ? 1 : (int)(((int64_t)(fx_sin(FX((e->t * 1141 / 100) & 255)) + FX_ONE) * 4) >> (FX_SHIFT + 1));
        id = ART_KRAKA0 + (w > 3 ? 3 : w);
    }
    sprite(d, id, x, y, e->dir < 0);
    if (e->gone) label = str_get(STR_CREATURE_SCARED);
    else if (frozen) label = "II";
    else if (e->stun > 0) label = str_get(e->stun_kind == STUN_SLEEP ? STR_CREATURE_SLEEP : STR_CREATURE_FALL);
    if (label) s8_text_centered(d, &FONT_MAIN, x, y - 48, label, C_CREAM, C_INK);
}

/* The badger's holes: a pit of dark earth with the earth thrown up beside it. */
/* The chases' bushes, in front of the figures: round clumps, swaying after Lasse pushed through */
static void draw_bushes(surface8 *d, const game_state *s)
{
    int i, k;
    for (i = 0; i < s->bush_count; i++) {
        int x0 = sx(FX(s->bush_x0[i])), x1 = sx(FX(s->bush_x1[i])), y = sy(FX(s->ground_y + 4));
        int w = x1 - x0, n = w / 32 > 2 ? w / 32 : 2, sway = 0;
        if (x1 < -40 || x0 > SCREEN_W + 40) continue;
        if (s->bush_shake[i] > 0) sway = (s->bush_shake[i] / 3 % 2 ? 1 : -1) * (1 + s->bush_shake[i] / 10);
        for (k = 0; k < n; k++) {
            int r = w / n * 7 / 10 + (k % 2) * 4, cx = x0 + (2 * k + 1) * w / (2 * n) + sway;
            s8_disc(d, cx, y - r * 8 / 10, r + 1, C_INK);
            s8_disc(d, cx, y - r * 8 / 10, r, COL[k % 2 ? K_REED : K_LEAF_DARK]);
            s8_disc(d, cx - r / 3, y - r, r / 4, COL[K_LEAF]);
        }
    }
}

static void draw_holes(surface8 *d, const game_state *s)
{
    int i;
    for (i = 0; i < MAX_HOLES; i++) {
        int x, y, rx;
        if (!s->hole_age[i]) continue;
        x = sx(FX(s->hole_x[i]));
        y = sy(FX(s->ground_y + 3));
        rx = wscale(HOLE_W / 2 + 2);
        if (x < -40 || x > SCREEN_W + 40) continue;
        s8_ellipse(d, x + rx + wscale(7), y - wscale(2), wscale(8), wscale(4), COL[K_WOOD]);
        s8_ellipse(d, x, y, rx + 1, wscale(7) + 1, C_INK);
        s8_ellipse(d, x, y, rx, wscale(7), COL[K_WOOD]);
        s8_ellipse(d, x, y + 1, rx - wscale(4), wscale(4), COL[K_TUNNEL]);
    }
}

/* ---------------------------------------------------------------- the bonus level */

#define BONUS_POLE_H 260 /* the maypole's height, as the web page draws it */

/* The loop: a figure near one edge is also seen coming in at the other. How far to move the copy. */
static fx bonus_ghost(const game_state *s, fx x)
{
    if (!s->bonus.on) return 0;
    if (x < FX(60)) return FX(s->level_length);
    if (x > FX(s->level_length - 60)) return -FX(s->level_length);
    return 0;
}

/* the wreaths swinging round the maypole, each on its ribbon from the top */
static void draw_wreaths(surface8 *d, const game_state *s)
{
    static const int RIB[4] = { K_TEAL, K_GOLD, K_RED, K_CREAM };
    const bonus_t *b = &s->bonus;
    int i, px = sx(FX(b->pole_x)), py = sy(FX(s->ground_y - BONUS_POLE_H + 8));
    if (!b->on) return;
    for (i = 0; i < b->wreath_count; i++) {
        const platform_t *p = &s->platforms[b->wreath_first + i];
        int wx = sx(FX(p->x + p->w / 2)), wy = sy(FX(p->y + 1));
        /* a sagging ribbon: two straight pieces through a point below the middle */
        int mx = (px + wx) / 2, my = (py + wy) / 2 + wscale(10);
        uint8_t c = COL[RIB[i % 4]];
        s8_line(d, px, py, mx, my, c);
        s8_line(d, mx, my, wx, wy, c);
        sprite(d, ART_WREATH, sx(FX(p->x)), sy(FX(p->y)), 0);
    }
}

/* the line under the picture: the hourglass, who has picked what, and the round; at the end the result */
/* the name of a figure who plays (CHAR_*) */
string_id scene_fig_name(int32_t type) { return type == CHAR_LASSE ? STR_NAME_LASSE : type == CHAR_STINA ? STR_NAME_STINA : STR_NAME_MAJKEN; }
static string_id fig_name(int32_t type) { return scene_fig_name(type); }

static void draw_bonus_hud(surface8 *d, const game_state *s)
{
    const bonus_t *b = &s->bonus;
    char buf[160], who[96] = "";
    int t = (b->t + STEPS_PER_SECOND - 1) / STEPS_PER_SECOND, k, n = s->player_count < NUM_PLAYERS ? s->player_count : NUM_PLAYERS;
    if (!b->on) return;
    /* every figure who plays and what it has picked (in the trio Stina too) */
    for (k = 0; k < n; k++) {
        size_t at = strlen(who);
        snprintf(who + at, sizeof who - at, "%s%s %d", k ? " \xC2\xB7 " : "", str_get(fig_name(s->players[k].b.type)), (int)b->berries[k]);
    }
    if (b->over)
        snprintf(buf, sizeof buf, "%s    %s%d    %s%d", who, str_get(STR_BONUS_VOICES), (int)b->rounds, str_get(STR_BONUS_SPARES), (int)b->horses);
    else
        snprintf(buf, sizeof buf, "%d:%02d    %s    %d/%d", t / 60, t % 60, who, BONUS_ROUND - (int)b->left, BONUS_ROUND);
    s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, SCREEN_H - 26, buf, C_CREAM, C_INK);
}

static void draw_items(surface8 *d, const game_state *s)
{
    int i;
    for (i = 0; i < MAX_PICKUPS; i++) {
        const pickup_t *p = &s->pickups[i];
        if (p->active && (p->kind != PICKUP_BERRY || bonus_lit(s) || (s->tick / 6) % 4 == 0)) /* off the beat: a faint flicker */
            sprite(d, p->kind == PICKUP_BERRY ? ART_BERRY : ART_FLOWER0 + p->flower, sx(p->x), sy(p->y), 0);
    }
    for (i = 0; i < MAX_SOUND_ITEMS; i++) {
        const sound_item_t *it = &s->sound_items[i];
        if (it->active) sprite(d, ART_SOUND0 + it->kind, sx(it->x), sy(it->y), 0);
    }
    for (i = 0; i < MAX_PROJECTILES; i++) {
        const projectile_t *p = &s->projectiles[i];
        int id;
        if (!p->active) continue;
        /* the key is swung close (docs/FIGURER.md): from -110 degrees over his head to 60 down in
           front, mirrored to his side, like the web; cones spin 720 a second: eight captured angles */
        if (p->type == PROJ_KEY) {
            int t = p->t < KEY_SWING_TICKS ? p->t : KEY_SWING_TICKS;
            int a = -110 + 170 * t / KEY_SWING_TICKS;
            sprite(d, ART_KEY0 + 2 * (((a + 360 + 22) / 45) & 7), sx(p->x), sy(p->y), p->vx < 0); /* the keys and cones take turns among the art */
            continue;
        }
        if (p->type == PROJ_WAVE) { /* Stina's sound wave: it grows as it goes (three captured sizes) */
            int k = p->t * 3 / WAVE_TICKS;
            sprite(d, ART_WAVE0 + (k > 2 ? 2 : k), sx(p->x), sy(p->y), p->vx < 0);
            continue;
        }
        else if (p->type == PROJ_CONE) id = ART_CONE0 + 2 * ((p->t * 8 / 25) % 8);
        else if (p->type == PROJ_NOTE) id = ART_NOTE;
        else if (p->type == PROJ_MOSS) id = ART_MOSSBALL0 + (p->vy ? (p->t / 4) & 3 : 0); /* it tumbles until it lands */
        else id = ART_SEED;
        sprite(d, id, sx(p->x), sy(p->y), 0);
    }
}

/* Tomten in Trädgården: standing he holds up his lantern (it sways, and now and then he blinks);
   trotting on he carries it low. He is captured facing the players, to the left. */
static void draw_tomte(surface8 *d, const game_state *s)
{
    const tomte_t *t = &s->tomte;
    int id;
    if (!t->count) return;
    if (t->walk) id = ART_TOMTE_WALK0 + (t->t * 153 / 1000) % 4; /* the page's 12 rad/s, four pictures */
    else if (t->t % 275 >= 200 && t->t % 275 < 260) id = ART_TOMTE_WAVE; /* waving to them now and then */
    else id = t->t % 185 >= 178 ? ART_TOMTE_STAND3 : ART_TOMTE_STAND0 + (t->t / 33) % 3;
    sprite(d, id, sx(t->x), sy(FX(s->ground_y)), t->dir > 0);
}

/* Näcken on his stone in the meeting (Tjärnen 3-3): the bow sways while he plays, he lowers
   it in the silence, and after a hit he is under the water for a moment. */
static void draw_nack(surface8 *d, const game_state *s)
{
    int x = sx(FX(NACK_X)), y = sy(FX(NACK_Y)), id, i;
    if (!s->encounter) return;
    sprite(d, ART_NACK_STONE, x, y, 0);
    switch (s->nack.phase) {
    case NACK_PLAY:
    case NACK_GIVEN: {
        /* the bow sways 7 rad/s while he plays, 12 at the dance */
        int speed = s->nack.phase == NACK_GIVEN ? 978 : 570;
        int w = (int)(((int64_t)(fx_sin(FX((s->tick * speed / 100) & 255)) + FX_ONE) * 4) >> (FX_SHIFT + 1));
        id = (s->nack.phase == NACK_GIVEN ? ART_NACK_GIVEN0 : ART_NACK_PLAY0) + (w > 3 ? 3 : w);
        break;
    }
    case NACK_BOW:
        /* slower, then the bow comes down: the silence is coming */
        if (s->nack.t < NACK_BOW_TICKS / 2) {
            int w = (int)(((int64_t)(fx_sin(FX((s->nack.t * 285 / 100) & 255)) + FX_ONE) * 4) >> (FX_SHIFT + 1));
            id = ART_NACK_PLAY0 + (w > 3 ? 3 : w);
        } else {
            id = ART_NACK_STILL;
        }
        break;
    case NACK_HURT:
        /* down into the water; then only his hair and eyes show, as in Kittelsen's Nøkken */
        if (s->nack.t < NACK_HURT_TICKS / 4) return;
        id = s->nack.t < NACK_HURT_TICKS * 3 / 4 ? ART_NACK_DIVE : ART_NACK_STILL;
        break;
    default:
        id = ART_NACK_STILL;
        break;
    }
    sprite(d, id, x, y, 0);
    /* three marks over his head: one is filled with steel for each time he was bound */
    for (i = 0; i < NACK_HITS; i++) {
        int mx = x + wscale((i - 1) * 16), my = y - wscale(122);
        s8_disc(d, mx, my, 5, C_CREAM);
        s8_disc(d, mx, my, 3, i < s->nack.hits ? C_FOAM : C_DARK);
    }
}

/* Skogsrået in Skogen: she rises out of the mist (a pale shape first), sings with her hair and
   hand swaying, listens to the forest, and flees seen from behind, flickering away. Notes float
   over the one she draws. In the meeting three marks over her head count the hits. She is
   captured facing left. */
static void draw_rade(surface8 *d, const game_state *s)
{
    const rade_t *r = &s->rade;
    int x = sx(r->x), y = sy(FX(s->ground_y)), flip = r->face > 0, id, i;
    if (!r->count && !r->meet) return;
    switch (r->phase) {
    case RADE_RISE:
        if (r->t < RADE_RISE_TICKS / 2) {
            sprite_mono(d, ART_RADE_SING0, x, y, flip, C_CREAM);
            return;
        }
        id = ART_RADE_SING0;
        break;
    case RADE_SING:
        id = ART_RADE_SING0 + (s->tick / 18) % 4;
        break;
    case RADE_TURN:
        id = ART_RADE_SING0;
        if (r->t >= RADE_TURN_TICKS / 2) flip = !flip;
        break;
    case RADE_LISTEN:
        id = ART_RADE_LISTEN;
        break;
    case RADE_FLEE:
    case RADE_HURT:
    case RADE_GIVEN:
        if (r->t > RADE_FLEE_TICKS || (r->t > RADE_FLEE_TICKS * 3 / 4 && (r->t & 2))) return;
        id = ART_RADE_BACK0 + (r->t / 4) % 2;
        flip = 0;
        break;
    default:
        return;
    }
    sprite(d, id, x, y, flip);
    /* her false twin of leaves: across the clearing, looking the other way, its feet off the moss,
       and flickering (every few steps it is only its outline) */
    if (r->meet && r->twin && id != ART_RADE_BACK0 && id != ART_RADE_BACK0 + 1 && r->phase != RADE_RISE) {
        int tx = sx(r->twin_x), ty = y - wscale(8) + wave(s->tick * 4, wscale(3));
        if ((s->tick / 3) % 4 == 0) sprite_mono(d, id, tx, ty, !flip, C_CREAM);
        else sprite(d, id, tx, ty, !flip);
    }
    if (r->meet)
        for (i = 0; i < RADE_HITS; i++) {
            int mx = x + wscale((i - 1) * 16), my = y - wscale(150);
            s8_disc(d, mx, my, 5, C_CREAM);
            s8_disc(d, mx, my, 3, i < r->hits ? C_FOAM : C_DARK);
        }
    if (r->phase == RADE_SING && r->victim >= 0) {
        const body_t *b = &s->players[r->victim].b;
        for (i = 0; i < 2; i++) {
            int k = (s->tick + i * 25) % 50; /* two notes rising, one after the other */
            sprite(d, ART_NOTE, sx(b->x) + wave(s->tick * 3 + i * 90, wscale(10)), sy(b->y) - wscale(120 + k * 30 / 50), 0);
        }
    }
}

/* The giant dandelion seeds (Skogen) standing in the moss, and fluff rising in the updrafts
   (not in low detail). */
static void draw_seeds(scene_t *sc, surface8 *d, const game_state *s)
{
    int i, k;
    for (i = 0; i < s->seed_count; i++)
        if (s->seeds[i].regrow == 0)
            sprite(d, ART_BIGSEED0 + (sc->clock_ms / 700 + i) % 2, sx(FX(s->seeds[i].x)), sy(FX(s->seeds[i].y + 4)), 0);
    if (sc->low_detail) return;
    for (i = 0; i < s->wind_count; i++) {
        const wind_t *w = &s->winds[i];
        int h = w->y1 - w->y0, wdt = w->x1 - w->x0;
        for (k = 0; k < 10; k++) {
            int speed = 60 + (k * 37) % 50; /* px a second */
            int up = (int)(((int64_t)sc->clock_ms * speed / 1000 + k * 53) % h);
            int x = w->x0 + 8 + (k * 41) % (wdt - 16) + wave((int32_t)(sc->clock_ms / 16 + k * 40), 6);
            if (w->lift < 0) /* a downdraft: brown leaves falling */
                s8_ellipse(d, sx(FX(x)), sy(FX(w->y0 + up)), 3, 2, COL[K_WOOD_END]);
            else
                s8_disc(d, sx(FX(x)), sy(FX(w->y1 - up)), 2, C_CREAM);
        }
    }
}

void scene_set_lanterns(scene_t *sc, int count, const int32_t *x, int lit)
{
    int i;
    if (count > MAX_CHECKPOINTS) count = MAX_CHECKPOINTS;
    sc->lantern_count = count;
    sc->lanterns_lit = lit;
    for (i = 0; i < count; i++) sc->lantern_x[i] = x[i];
}

/* The hidden music box (core/secret.c): birch bark on a thread, swaying, high over the ground. */
static void draw_secret(const scene_t *sc, surface8 *d, const game_state *s)
{
    int x, y, top, sway;
    if (!s->secret_x || s->secret_found || s->dream) return;
    x = sx(FX(s->secret_x));
    if (x < -30 || x > SCREEN_W + 30) return;
    y = sy(FX(s->ground_y - SECRET_Y));
    top = sy(FX(s->ground_y - SECRET_Y - 130));
    sway = (int)(sc->clock_ms / 400 % 4);
    sway = sway == 3 ? 1 : sway - 1; /* -1 0 1 0 */
    s8_line(d, x, top < 0 ? 0 : top, x + sway, y - 4, C_CREAM);
    if (!sc->low_detail) s8_ring(d, x + sway, y + 3, wscale(20) + (int)(sc->clock_ms / 300 % 2), C_GOLD);
    s8_round_rect(d, x + sway - 10, y - 5, 20, 14, 3, C_CREAM);
    s8_frame(d, x + sway - 10, y - 5, 20, 14, C_DARK);
    s8_line(d, x + sway - 4, y - 5, x + sway - 4, y + 8, C_DARK);
    s8_line(d, x + sway + 4, y - 5, x + sway + 4, y + 8, C_DARK);
    s8_disc(d, x + sway + 12, y + 1, 2, C_GOLD);
}

/* The night's own weather, simpler than on the web: a band of mist over the ground early in
   the night, and dew glinting in the grass as the dawn comes. Not at low detail. */
static void draw_night_air(const scene_t *sc, surface8 *d, const game_state *s)
{
    int pct, gy, i;
    if (sc->low_detail || s->dream || s->bonus.on) return;
    pct = game_night_percent(s);
    gy = sy(FX(s->ground_y));
    if (pct < 20) { /* the mist: dithered bands, thinner as the night goes on */
        int h = (20 - pct) / 5 + 1;
        for (i = 0; i < 3; i++) s8_dither_rect(d, 0, gy - wscale(40) + i * 5, SCREEN_W, h, C_FOAM);
    }
    if (pct > 78) { /* the dew: drops on the grass catching the light in turn */
        int n = (pct - 78) * 2 + 4, world0 = FX_INT(cam_x);
        for (i = 0; i < n && i < 40; i++) {
            int wx = (world0 / 97 + i) * 97 + (i * 37) % 60, x = sx(FX(wx));
            if (x < 0 || x >= SCREEN_W) continue;
            if ((int)((sc->clock_ms / 250 + (uint32_t)(i * 7)) % 5) == 0) {
                s8_hline(d, x - 1, x + 1, gy - 3 - i % 4, C_CREAM);
                s8_hline(d, x, x, gy - 4 - i % 4, C_CREAM);
                s8_hline(d, x, x, gy - 2 - i % 4, C_CREAM);
            } else {
                s8_hline(d, x, x, gy - 3 - i % 4, C_FOAM);
            }
        }
    }
}

/* The Christmas night (docs/JUL.md), simpler than on the web: a snow edge along the ground
   (not over the water) and on the logs, and snowflakes falling. Only pictures: the game is the
   same. Fewer flakes at low detail. */
static int on_water(const game_state *s, int32_t wx)
{
    int i;
    for (i = 0; i < s->water_count; i++)
        if (wx > s->waters[i].x0 - 8 && wx < s->waters[i].x1 + 8) return 1;
    return 0;
}

static void draw_jul_ground(const scene_t *sc, surface8 *d, const game_state *s)
{
    int i, x, gy;
    if (!sc->jul || s->dream) return;
    gy = sy(FX(s->ground_y));
    for (x = 0; x < SCREEN_W; x += 8) { /* the ground's edge, a little wavy */
        int32_t wx = FX_INT(cam_x) + x * VIEW_SCALE_DEN / VIEW_SCALE_NUM;
        int bump = (int)((wx / 9) % 3);
        if (on_water(s, wx) || pit_at(s, FX(wx)) >= 0) continue; /* (no snow over a pit either) */
        s8_hline(d, x, x + 7, gy - 3 - bump, C_INK);
        s8_rect(d, x, gy - 2 - bump, 8, 3 + bump, COL[K_SNOW]);
    }
    for (i = 0; i < s->platform_count && i < LV->logs; i++) { /* snow on the logs */
        const platform_t *p = &s->platforms[i];
        int x0 = sx(FX(p->x)) + 4, x1 = sx(FX(p->x + p->w)) - 4, y = sy(FX(p->y));
        if (x1 < 0 || x0 > SCREEN_W || fog_hides(s, FX(p->x + p->w / 2))) continue;
        s8_hline(d, x0, x1, y - 3, C_INK);
        s8_rect(d, x0, y - 2, x1 - x0 + 1, 3, COL[K_SNOW]);
    }
}

static void draw_jul_snow(const scene_t *sc, surface8 *d, const game_state *s)
{
    int i, n;
    if (!sc->jul || s->dream) return;
    n = sc->low_detail ? 12 : 28;
    for (i = 0; i < n; i++) {
        int speed = 16 + (i % 3) * 9; /* pixels a second: the far flakes slower */
        int y = (int)(((uint32_t)sc->clock_ms * (uint32_t)speed / 1000 + (uint32_t)(i * 53)) % SCREEN_H);
        int x = (int)(((uint32_t)(i * 131) + (uint32_t)wave((int32_t)(sc->clock_ms / 40 + i * 29), 6) + 640u) % SCREEN_W);
        if (i % 3 == 0) { /* a near flake: a small cross */
            s8_hline(d, x - 1, x + 1, y, COL[K_SNOW]);
            s8_hline(d, x, x, y - 1, COL[K_SNOW]);
            s8_hline(d, x, x, y + 1, COL[K_SNOW]);
        } else {
            s8_hline(d, x, x + 1, y, COL[K_SNOW]);
            s8_hline(d, x, x + 1, y + 1, COL[K_SNOW]);
        }
    }
}

/* The companion shows the way: a little arrow over its head towards the plate, and the spot. */
static void draw_pointing(const scene_t *sc, surface8 *d, const game_state *s)
{
    const body_t *b;
    int x, y, tx, dir, k, blink = (int)(sc->clock_ms / 350 % 2);
    if (!sc->point_x || sc->point_who < 0 || sc->point_who >= s->player_count) return;
    b = &s->players[sc->point_who].b;
    x = sx(b->x);
    y = sy(b->y) - wscale(b->type == CHAR_LASSE ? 150 : b->type == CHAR_STINA ? 102 : 118) - blink * 2;
    tx = sx(FX(sc->point_x));
    dir = tx >= x ? 1 : -1;
    for (k = 0; k < 6; k++) s8_hline(d, x - dir * 6, x + dir * (4 - k), y + k - 3 + (k > 2 ? 0 : 0), C_GOLD);
    for (k = 0; k < 5; k++) s8_line(d, x + dir * (4 + k), y - 4 + k, x + dir * (4 + k), y + 4 - k, C_GOLD);
    if (tx > -20 && tx < SCREEN_W + 20 && blink) { /* the spot it means, on the ground or a ledge */
        int gy = sy(FX(s->ground_y)) - 2, i;
        for (i = 0; i < s->plate_count; i++)
            if (sc->point_x >= s->plates[i].x0 && sc->point_x <= s->plates[i].x1) gy = sy(FX(s->plates[i].y)) - 2;
        s8_line(d, tx - 8, gy - 16, tx, gy - 6, C_GOLD);
        s8_line(d, tx + 8, gy - 16, tx, gy - 6, C_GOLD);
        s8_line(d, tx - 7, gy - 16, tx, gy - 7, C_GOLD);
        s8_line(d, tx + 7, gy - 16, tx, gy - 7, C_GOLD);
    }
}

/* A lantern on a birch pole: dark until the players pass it, then a warm light that flickers. */
static void draw_lanterns(scene_t *sc, surface8 *d, const game_state *s)
{
    int i;
    for (i = 0; i < sc->lantern_count; i++) {
        int x = sx(FX(sc->lantern_x[i])), y0 = sy(FX(s->ground_y)), top = sy(FX(s->ground_y - 100));
        int lx = x + wscale(14), ly = top + wscale(8), w = wscale(14), h = wscale(20);
        if (x < -40 || x > SCREEN_W + 40) continue;
        s8_rect(d, x - 2, top, 5, y0 - top, C_CREAM);
        s8_frame(d, x - 2, top, 5, y0 - top, C_INK);
        s8_hline(d, x - 2, x + 2, top + 30, C_INK);
        s8_hline(d, x - 2, x + 2, top + 58, C_INK);
        s8_rect(d, x, top, lx - x + 1, 3, C_INK);
        s8_line(d, lx, top + 2, lx, ly, C_INK);
        if (i < sc->lanterns_lit) {
            if (!sc->low_detail) {
                int r = wscale(22) + (int)(sc->clock_ms / 140 % 2);
                s8_ring(d, lx, ly + h / 2, r, C_GOLD);
                s8_ring(d, lx, ly + h / 2, r - 5, C_GOLD);
            }
            s8_round_rect(d, lx - w / 2, ly, w, h, 3, C_GOLD);
            s8_rect(d, lx - 2, ly + 5, 5, h - 10, C_CREAM);
        } else {
            s8_round_rect(d, lx - w / 2, ly, w, h, 3, C_DARK);
        }
        s8_frame(d, lx - w / 2, ly, w, h, C_INK);
        s8_rect(d, lx - w / 2 - 1, ly - 2, w + 2, 3, C_INK);
    }
}

/* The seed over the hands of the one carrying it. */
static void draw_carried_seed(scene_t *sc, surface8 *d, const player_t *p, int idx)
{
    /* by figure, not by place, so Majken and Stina hold it the same in every pair */
    static const int HAND_Y[CHAR_COUNT] = { [CHAR_LASSE] = 108, [CHAR_MAJKEN] = 80, [CHAR_MOSS] = 80, [CHAR_STINA] = 66 };
    if (p->seed <= 0 || p->resting) return;
    sprite(d, ART_BIGSEED0 + (sc->clock_ms / 450 + idx) % 2, sx(p->b.x) + p->b.dir * 2,
           sy(p->b.y - FX(HAND_Y[p->b.type >= 0 && p->b.type < CHAR_COUNT ? p->b.type : CHAR_MAJKEN])), 0);
}

/* Myren: the lantern, in a hand (it swings as one walks) or where it was set down. */
static void draw_hand_lantern(scene_t *sc, surface8 *d, const game_state *s)
{
    /* as LANTERN_HAND_Y in index.html: by figure, so Majken+Stina hold it as in the trio */
    static const int HAND_Y[CHAR_COUNT] = { [CHAR_LASSE] = 52, [CHAR_MAJKEN] = 40, [CHAR_MOSS] = 40, [CHAR_STINA] = 32 };
    int x = sx(s->lantern_x), y = sy(s->lantern_y);
    if (!s->dark || s->lantern_holder < -1) return;
    if (s->lantern_holder >= 0) {
        const player_t *p = &s->players[s->lantern_holder];
        if (p->resting) return;
        x = sx(p->b.x) + p->b.dir * wscale(16);
        y = sy(p->b.y - FX(HAND_Y[p->b.type >= 0 && p->b.type < CHAR_COUNT ? p->b.type : CHAR_MAJKEN] - 22));
        if (p->b.vx != 0) x += (int)((sc->clock_ms / 200) % 2) * 2 - 1; /* a little swing */
    }
    sprite(d, ART_HANDLANTERN, x, y, 0);
}

/* Lyktgubbarnas ringdans: the five lantern men, each with the face the web page shows */
static void draw_ring(scene_t *sc, surface8 *d, const game_state *s)
{
    const ring_t *r = &s->ring;
    int i;
    if (!r->meet) return;
    for (i = 0; i < RING_LIGHTS; i++) {
        fx x, y;
        int face = 0, bob = (int)((sc->clock_ms / 120 + (uint32_t)i * 5) % 8);
        ring_light(s, i, &x, &y);
        if (ring_whistle(s, i) && (r->phase == RING_SHOW || r->phase == RING_RIGHT || r->phase == RING_GIVEN || ring_revealed(s, i)))
            face = 2;
        else if (ring_revealed(s, i) || (r->phase == RING_WRONG && i == r->picked))
            face = 1;
        sprite(d, ART_LYKTGUBBE0 + face, sx(x), sy(y) + (bob < 4 ? bob : 8 - bob) / 2, 0);
    }
}

/* Berget: the caves' dark insides and the plates, behind everything (the roofs come later). */
static void draw_berget_back(surface8 *d, const game_state *s)
{
    int i, ph = (int)(s->tick / 6 % 4), swing = ph == 1 ? 1 : ph == 3 ? -1 : 0; /* a played sound swings */
    if (s->kulle.on) /* the top of Kullen: the piles round his nest, behind him */
        for (i = 0; i < kulle_piles(s); i++) sprite(d, ART_NESTPILE0 + (i == 1), sx(FX(kulle_pile_x(i))), sy(FX(s->ground_y)), 0);
    for (i = 0; i < s->cave_count; i++) {
        const cave_t *c = &s->caves[i];
        int x0 = sx(FX(c->x0)), x1 = sx(FX(c->x1)), y0 = sy(FX(c->roof)), y1 = sy(FX(s->ground_y));
        int left = x0 >= 0, right = x1 <= SCREEN_W; /* its ends on the screen get soft edges */
        if (x1 < 0 || x0 > SCREEN_W) continue;
        if (x0 < 0) x0 = 0;
        if (x1 > SCREEN_W) x1 = SCREEN_W;
        if (s->night_region == 6) { /* Kullen: a shelf on birch posts, nothing dark under it */
            int a = sx(FX(c->x0 + 2)), b = sx(FX(c->x1 - 6));
            if (a >= 0 && a < SCREEN_W - 3) s8_rect(d, a, y0, 3, y1 - y0, C_CREAM);
            if (b >= 0 && b < SCREEN_W - 3) s8_rect(d, b, y0, 3, y1 - y0, C_CREAM);
            continue;
        }
        s8_dither_soft(d, x0, y0, x1 - x0, y1 - y0, C_INK, left, right, 18);
    }
    for (i = 0; i < s->plate_count; i++) {
        const plate_t *p = &s->plates[i];
        int lit = p->gate >= 0 && p->gate < s->gate_count && s->gates[p->gate].open > 0;
        if (p->chime) { /* Kullen: a sound place, an empty stand until its sound is played */
            static const int16_t CHIMES[] = { 1, 2, 4, 8, 16, 256 };
            int k;
            sprite(d, ART_STAND, sx(FX(p->x0)), sy(FX(p->y)), 0);
            for (k = 0; k < 6 && p->rung; k++)
                if (CHIMES[k] == p->chime) sprite(d, ART_STANDITEM0 + k, sx(FX(p->x0 + 30)) + swing, sy(FX(p->y - 46)), 0);
            continue;
        }
        sprite(d, lit ? ART_PLATE1 : ART_PLATE0, sx(FX(p->x0)), sy(FX(p->y < s->ground_y ? p->y : s->ground_y + 2)), 0);
    }
}

/* Berget: the cliffs and the roots' gates, the stones, and the caves' roofs and rocks. */
static void draw_berget(scene_t *sc, surface8 *d, const game_state *s)
{
    int i, j;
    for (i = 0; i < s->gate_count; i++) {
        const gate_t *g = &s->gates[i];
        int lift = g->plate < 0 ? 0 : (s->ground_y - g->top + 10) * g->open / GATE_OPEN_TICKS;
        int kullen = s->night_region == 6; /* there the gates are old chairs, the heaps stolen things */
        if (g->fence) { /* Trädgården: a gärdesgård; its posts stand, the gate between them rises */
            int x = sx(FX(g->x)), top = sy(FX(g->top)), bot = sy(FX(s->ground_y)), h = bot - top, k, xx, up = sy(FX(s->ground_y - lift)) - bot;
            for (k = -1; k <= 1; k += 2) {
                s8_rect(d, x + k * 22 - 2, top - 10, 5, h + 12, C_INK);
                s8_rect(d, x + k * 22 - 1, top - 9, 3, h + 10, COL[K_WOOD]);
                for (xx = 34; xx < 90; xx += 12) {
                    s8_line(d, x + k * xx, bot, x + k * (xx + 22), bot - h * 85 / 100, C_INK);
                    s8_line(d, x + k * xx + 1, bot, x + k * (xx + 22) + 1, bot - h * 85 / 100, COL[K_WOOD]);
                }
            }
            for (k = 0; k < 3; k++) {
                int y = (k == 0 ? bot - 26 : k == 1 ? bot - h / 2 : top + 10) + up;
                s8_rect(d, x - 20, y - 2, 40, 5, C_INK);
                s8_rect(d, x - 19, y - 1, 38, 3, COL[K_WOOD]);
            }
            for (k = -1; k <= 1; k += 2) { /* the gate's own two stiles, so it rises as one frame */
                s8_rect(d, x + k * 18 - 2, top + 8 + up, 5, h - 31, C_INK);
                s8_rect(d, x + k * 18 - 1, top + 9 + up, 3, h - 33, COL[K_WOOD]);
            }
            s8_line(d, x - 18, bot - 26 + up, x + 18, top + 10 + up, C_INK);
            continue;
        }
        if (s->night_region == 2) { /* Skogen 2-2: a spruce trunk, with the stubs of dead branches */
            int x = sx(FX(g->x)), top = sy(FX(g->top)), bot = sy(FX(s->ground_y)), y;
            s8_rect(d, x - 9, top, 18, bot - top, C_INK);
            s8_rect(d, x - 7, top, 14, bot - top, COL[K_WOOD]);
            s8_rect(d, x - 7, top, 4, bot - top, COL[K_WOOD_END]);
            for (y = top + 14; y < bot - 10; y += 26) {
                int side = (y / 26) & 1 ? 1 : -1;
                s8_line(d, x + side * 7, y, x + side * 20, y - 8, C_INK);
                s8_line(d, x + side * 7, y + 1, x + side * 20, y - 7, COL[K_WOOD]);
            }
            continue;
        }
        if (g->bottom) { /* up on a shelf: the roots between its top and the shelf, rising out of the way */
            lift = (g->bottom - g->top + 10) * g->open / GATE_OPEN_TICKS;
            s8_clip(d, 0, sy(FX(g->top - lift - 4)), SCREEN_W, sy(FX(g->bottom)));
            sprite(d, ART_ROOTS, sx(FX(g->x)), sy(FX(g->bottom - lift)), 0);
            s8_clip(d, 0, 0, d->w, d->h);
            continue;
        }
        if (s->shelf_count && g->x > s->shelves[0].x && g->x < s->shelves[0].x + s->shelves[0].w)
            s8_clip(d, 0, sy(FX(g->top)), SCREEN_W, d->h); /* under a shelf: into the rock as it rises */
        sprite(d, g->crack ? (kullen ? ART_JUNKHEAP : ART_HEAP) : g->plate < 0 ? ART_CLIFF : kullen ? ART_CHAIRS : ART_ROOTS, sx(FX(g->x)), sy(FX(s->ground_y - lift)), 0);
        s8_clip(d, 0, 0, d->w, d->h);
    }
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        /* the church bell trembles a while after a ring */
        int dx = st->bell && s->troll.rang > 0 && st->holder < 0 ? (int)(sc->clock_ms / 50 % 3) - 1 : 0;
        sprite(d, st->bell ? ART_BELLSTONE : ART_STONE, sx(st->x) + dx, sy(st->y), 0);
        if (st->stuck) { /* wedged: a rock wedge on each side, and a crack in the ground under it */
            int x = sx(st->x), y = sy(st->y), k;
            for (k = -1; k <= 1; k += 2) {
                s8_triangle(d, x + k * 16, y + 1, x + k * 28, y + 1, x + k * 17, y - 15, C_INK);
                s8_triangle(d, x + k * 17, y, x + k * 26, y, x + k * 18, y - 12, COL[K_ROCK]);
            }
            s8_line(d, x - 10, y + 2, x - 3, y + 6, C_INK);
            s8_line(d, x - 3, y + 6, x + 8, y + 3, C_INK);
        }
    }
    for (i = 0; i < s->cave_count; i++) {
        const cave_t *c = &s->caves[i];
        int shake = c->phase == CAVE_CREAK ? (int)(sc->clock_ms / 40 % 3) - 1 : 0, x, kullen = s->night_region == 6;
        if (sx(FX(c->x1)) < 0 || sx(FX(c->x0)) > SCREEN_W) continue;
        for (x = c->x0; x < c->x1; x += 78) sprite(d, kullen ? ART_JUNKSHELF : ART_CAVEROOF, sx(FX(x)) + shake, sy(FX(c->roof)), 0);
        if (!kullen) { /* the roof's ends slope down like a hillside, not cut off straight */
            const art_sprite *r = &ART_SPRITES[ART_CAVEROOF];
            int top = sy(FX(c->roof)) - r->oy, bot = top + r->h - 12, w = (bot - top) / 2;
            int xl = sx(FX(c->x0)) + shake, xr = sx(FX(c->x0 + (c->x1 - c->x0 - 1) / 78 * 78)) + r->w + shake;
            uint8_t rock = COL[K_ROCK];
            int py = top + (bot - top) / 3; /* the roof's own colour, taken from where it was just drawn */
            if (py >= 0 && py < d->h) {
                if (xl + 6 >= 0 && xl + 6 < d->w) rock = d->pixels[py * d->pitch + xl + 6];
                else if (xr - 7 >= 0 && xr - 7 < d->w) rock = d->pixels[py * d->pitch + xr - 7];
            }
            s8_triangle(d, xl, top, xl, bot, xl - w, bot, rock);
            s8_line(d, xl, top, xl - w, bot, C_INK);
            s8_triangle(d, xr - 1, top, xr - 1, bot, xr - 1 + w, bot, rock);
            s8_line(d, xr - 1, top, xr - 1 + w, bot, C_INK);
        }
        for (j = 0; j < CAVE_ROCKS; j++) {
            if (c->phase == CAVE_CREAK && !sc->low_detail) { /* dust trickles where they will come down */
                int y = sy(FX(c->roof + 8)) + (int)((sc->clock_ms / 30 + (uint32_t)j * 7) % 40);
                s8_rect(d, sx(FX(c->rock_x[j])), y, 2, 2, C_CREAM);
            }
            if (c->phase == CAVE_FALL && c->rock_y[j] < FX(s->ground_y)) sprite(d, kullen ? ART_JUNKFALL0 + (j & 3) : ART_ROCK, sx(FX(c->rock_x[j])), sy(c->rock_y[j]), 0);
        }
    }
}

/* Bergtrollet (5-2): its pose, the boulder it rolls and the rocks its stamp brings down */
static void draw_troll(surface8 *d, const game_state *s)
{
    static const int POSE[] = { ART_TROLL_STAND, ART_TROLL_STOMP, ART_TROLL_ROLL, ART_TROLL_ROAR, ART_TROLL_EARS };
    const troll_t *t = &s->troll;
    int j, pose;
    if (!t->on) return;
    pose = t->phase == TROLL_STOMP ? (t->t < TROLL_STOMP_UP ? 1 : 0)
         : t->phase == TROLL_ROLL ? 2 : t->phase == TROLL_ROAR ? 3 : t->phase == TROLL_EARS ? 4 : 0;
    if (!(t->phase == TROLL_FLEE && t->x > FX(s->level_length - 60))) { /* gone in through its gate */
        int bob = t->phase == TROLL_WALK || t->phase == TROLL_FLEE ? (int)((t->t / 6) & 1) : 0;
        sprite(d, POSE[pose], sx(t->x), sy(FX(s->ground_y)) - bob, t->face > 0);
    }
    if (t->boulder) sprite(d, ART_BOULDER0 + (int)((-(t->boulder_turn >> FX_SHIFT) >> 4) & 3), sx(t->boulder_x), sy(FX(s->ground_y - TROLL_BOULDER_R)), 0);
    if (t->boulder2) sprite(d, ART_BOULDER0 + (int)((-(t->boulder2_turn >> FX_SHIFT) >> 4) & 3), sx(t->boulder2_x), sy(FX(s->ground_y - TROLL_BOULDER_R)), 0);
    if (t->rocks)
        for (j = 0; j < TROLL_ROCKS; j++)
            if (t->rock_y[j] < FX(s->ground_y)) sprite(d, ART_ROCK, sx(FX(t->rock_x[j])), sy(t->rock_y[j]), 0);
}

/* Myren: the night lies over everything as a dither of ink, but for round holes of light at
   the lantern, at the lanterns lit along the way and round each will-o'-wisp. Row by row, the
   spans between the holes are dithered. */
static void draw_darkness(scene_t *sc, surface8 *d, const game_state *s)
{
    enum { MAX_LIGHTS = 12 };
    int cx[MAX_LIGHTS], cy[MAX_LIGHTS], r[MAX_LIGHTS], n = 0, i, y;
    fx lx = s->lantern_x, ly = s->lantern_y;
    if (!s->dark) return;
    if (s->lantern_holder >= 0) {
        lx = s->players[s->lantern_holder].b.x;
        ly = s->players[s->lantern_holder].b.y - FX(30);
    }
    if (s->lantern_holder >= -1) { cx[n] = sx(lx); cy[n] = sy(ly - FX(8)); r[n++] = wscale(140); }
    for (i = 0; i < s->player_count; i++) { /* Stina's own lantern lights a ring round her (docs/FIGURER.md) */
        const player_t *p = &s->players[i];
        if (p->b.type == CHAR_STINA && n < MAX_LIGHTS) { cx[n] = sx(p->b.x + p->b.dir * FX(10)); cy[n] = sy(p->b.y - FX(30)); r[n++] = wscale(95); }
    }
    for (i = 0; i < sc->lantern_count && i < sc->lanterns_lit && n < MAX_LIGHTS; i++) {
        cx[n] = sx(FX(sc->lantern_x[i] + 14)); cy[n] = sy(FX(s->ground_y - 82)); r[n++] = wscale(100);
    }
    for (i = 0; i < RING_LIGHTS && s->ring.meet && n < MAX_LIGHTS; i++) {
        fx x, y;
        ring_light(s, i, &x, &y);
        cx[n] = sx(x); cy[n] = sy(y - FX(4)); r[n++] = wscale(40);
    }
    for (i = 0; i < MAX_CREATURES && n < MAX_LIGHTS; i++) {
        const creature_t *e = &s->creatures[i];
        /* a lulled one burns still and wide, like a lantern: it lights the way over the pool */
        if (e->active && e->type == CREATURE_WISP) { cx[n] = sx(e->x); cy[n] = sy(e->y - FX(10)); r[n++] = wscale(e->stun > 0 && e->stun_kind == STUN_SLEEP ? 110 : 45); }
    }
    for (y = 0; y < SCREEN_H; y++) {
        int x0[MAX_LIGHTS], x1[MAX_LIGHTS], m = 0, x = 0, k;
        for (i = 0; i < n; i++) {
            int dy = y - cy[i], w;
            if (dy < -r[i] || dy > r[i]) continue;
            w = (int)isqrt64((uint64_t)(r[i] * r[i] - dy * dy));
            /* in order of their left edge */
            for (k = m; k > 0 && x0[k - 1] > cx[i] - w; k--) { x0[k] = x0[k - 1]; x1[k] = x1[k - 1]; }
            x0[k] = cx[i] - w; x1[k] = cx[i] + w; m++;
        }
        for (k = 0; k < m; k++) {
            if (x0[k] > x) s8_dither_rect(d, x, y, x0[k] - x, 1, C_INK);
            if (x1[k] + 1 > x) x = x1[k] + 1;
        }
        if (x < SCREEN_W) s8_dither_rect(d, x, y, SCREEN_W - x, 1, C_INK);
    }
}

static void draw_effects(scene_t *sc, surface8 *d)
{
    if (sc->shock_ms > 0) {
        int r = wscale((400 - sc->shock_ms) * 180 / 400);
        int x = sx(sc->shock_x), y = sy(sc->shock_y);
        s8_line(d, x - r, y, x - r - 8, y - 8, C_INK);
        s8_line(d, x + r, y, x + r + 8, y - 8, C_INK);
        s8_line(d, x - r / 2, y - 2, x - r / 2 - 3, y - 11, C_INK);
        s8_line(d, x + r / 2, y - 2, x + r / 2 + 3, y - 11, C_INK);
    }
    if (sc->watch_ms > 0) sprite(d, ART_CLOCK, sx(sc->watch_x), sy(sc->watch_y), 0);
    if (sc->splash_ms > 0) {
        /* drops thrown up in a fan, falling back */
        int t = 450 - sc->splash_ms, k, x = sx(sc->splash_x), y = sy(sc->splash_y);
        for (k = -3; k <= 3; k++) {
            int dx = wscale(k * t * sc->splash_big / 18), dy = wscale((t * (6 - (k < 0 ? -k : k)) / 14 - t * t / 1100) * sc->splash_big);
            s8_disc(d, x + dx, y - dy, 2, C_FOAM);
        }
        s8_ellipse(d, x, y, wscale((14 + t / 12) * sc->splash_big), 3, C_FOAM);
    }
}

#define TEXT_TOP 96 /* under the HUD and Tomten's tip */
static void draw_texts(scene_t *sc, const game_state *s, surface8 *d)
{
    /* Each over where it happened, but never past the edge of the screen nor up in the HUD; one
       wider than 60 % of the screen on two lines, split at the space nearest the middle. Laid out
       newest first where they are drawn: an older one that would lie on a newer one goes up above
       it (it is rising anyway, so it never jumps back down). */
    typedef struct { int i, x, y, w, h, split; char line[sizeof sc->texts[0].text]; } placed;
    placed at[SCENE_MAX_TEXTS], tmp;
    int n = 0, i, j, k;
    for (i = 0; i < SCENE_MAX_TEXTS; i++) {
        scene_text *t = &sc->texts[i];
        int w, split = -1, half, x;
        if (t->ms <= 0) continue;
        /* someone who rises into it after it came (a jump, a lifted stone) pushes it up: never down */
        if (s) t->y = over_heads(s, t->text, t->x, t->y - text_rise(t), cam_x) + text_rise(t);
        memcpy(at[n].line, t->text, sizeof at[n].line);
        w = s8_text_width(&FONT_MAIN, at[n].line);
        if (w > SCREEN_W * 6 / 10) {
            int len = (int)strlen(at[n].line);
            for (k = 1; k < len - 1; k++)
                if (at[n].line[k] == ' ' && (split < 0 || abs(k - len / 2) < abs(split - len / 2))) split = k;
            if (split > 0) {
                int w2;
                at[n].line[split] = 0;
                w = s8_text_width(&FONT_MAIN, at[n].line);
                w2 = s8_text_width(&FONT_MAIN, at[n].line + split + 1);
                if (w2 > w) w = w2;
            }
        }
        x = sx(t->x);
        half = w / 2 + 6;
        if (x < half) x = half;
        if (x > SCREEN_W - half) x = SCREEN_W - half;
        at[n].i = i;
        at[n].x = x;
        at[n].w = w + 12;
        at[n].split = split;
        at[n].h = (split > 0 ? 2 : 1) * FONT_MAIN.line_height;
        at[n].y = sy(t->y) - (1600 - t->ms) * 21 / 1600 - (split > 0 ? FONT_MAIN.line_height : 0);
        n++;
    }
    /* newest (most time left) first */
    for (i = 1; i < n; i++)
        for (j = i; j > 0 && sc->texts[at[j].i].ms > sc->texts[at[j - 1].i].ms; j--)
            tmp = at[j], at[j] = at[j - 1], at[j - 1] = tmp;
    for (i = 0; i < n; i++) {
        if (at[i].y < TEXT_TOP) at[i].y = TEXT_TOP; /* risen to the HUD: it stays under it */
        for (k = 0; k < 6; k++) {
            int hit = -1;
            for (j = 0; j < i && hit < 0; j++)
                if (abs(at[i].x - at[j].x) * 2 < at[i].w + at[j].w && at[i].y < at[j].y + at[j].h && at[j].y < at[i].y + at[i].h) hit = j;
            if (hit < 0) break;
            at[i].y = at[hit].y - at[i].h - 1;
        }
        if (at[i].y < TEXT_TOP) continue; /* pushed up into the HUD by newer ones: it is the older, let it go */
        s8_text_centered(d, &FONT_MAIN, at[i].x, at[i].y, at[i].line, C_CREAM, C_INK);
        if (at[i].split > 0) s8_text_centered(d, &FONT_MAIN, at[i].x, at[i].y + FONT_MAIN.line_height, at[i].line + at[i].split + 1, C_CREAM, C_INK);
    }
}

/* ---------------------------------------------------------------- the ride, from behind */

static void draw_plaques(scene_t *sc, const game_state *s, surface8 *d);
static void draw_overlay(const scene_t *sc, surface8 *d, scene_overlay o);
static void draw_debug(scene_t *sc, const game_state *s, surface8 *d);

/*
 * A point d units down the stream from the rafts and lx sideways is drawn at k times its size,
 * k = F / (F + BACK + d), the same picture as the web page (platform/web/index.html, RIDE).
 * Everything is drawn with the plain shapes of render8 and redrawn every frame.
 */
#define R_HORIZON 226
#define R_BOTTOM 470
#define R_F 240
#define R_BACK 150
#define R_CX 306
#define R_BANK 205
#define R_SEE 1600
#define R_RAISE 120 /* the background lies this much higher than in a platform level */
#define R_STEP 90 /* ripples and reeds this far apart */

typedef struct {
    int x, y;
    fx k;
} rproj;

static rproj ride_proj(int32_t d, fx lx)
{
    rproj p;
    if (d < 1 - R_BACK) d = 1 - R_BACK;
    p.k = FX(R_F) / (R_F + R_BACK + d);
    p.x = sx(FX(R_CX) + fx_mul(fx_mul(lx, p.k), FX(17) / 10));
    p.y = sy(FX(R_HORIZON) + (R_BOTTOM - R_HORIZON) * p.k);
    return p;
}

/* a size of v world units, d down the stream, in pixels */
static int rk(fx k, int v) { return wscale(FX_INT(k * v)); }

/* an ellipse with an ink edge */
static void inked_ellipse(surface8 *d, int x, int y, int rx, int ry, uint8_t c)
{
    s8_ellipse(d, x, y, rx + 1, ry + 1, C_INK);
    s8_ellipse(d, x, y, rx, ry, c);
}

static void ride_stream(surface8 *d, const game_state *s)
{
    rproj far = ride_proj(R_SEE, 0), near = ride_proj(-R_BACK, 0);
    int fw = rk(far.k, R_BANK * 17 / 10), nw = rk(near.k, R_BANK * 17 / 10);
    int32_t z = FX_INT(s->ride_z), dd;
    s8_rect(d, 0, far.y - 4, SCREEN_W, SCREEN_H - far.y + 4, COL[K_BANK]);
    /* the stream in the water's own blue: the deep blue is too near the banks' dark green in a
       region's 256 colours, and the stream was lost against them */
    s8_triangle(d, far.x - fw, far.y, far.x + fw, far.y, near.x + nw, near.y, COL[K_WATER]);
    s8_triangle(d, far.x - fw, far.y, near.x + nw, near.y, near.x - nw, near.y, COL[K_WATER]);
    s8_line(d, far.x - fw, far.y, near.x - nw, near.y, C_INK);
    s8_line(d, far.x + fw, far.y, near.x + nw, near.y, C_INK);
    for (dd = R_STEP - z % R_STEP - R_BACK; dd < R_SEE; dd += R_STEP) {
        int32_t row = (z + dd) / R_STEP, i;
        static const int LX[4] = { -150, -60, 30, 120 };
        for (i = 0; i < 4; i++) {
            rproj q = ride_proj(dd, FX(LX[i] + (row * 37) % 50));
            int w = rk(q.k, 18);
            if (dd < R_SEE - 300 || (row + i) % 2) s8_hline(d, q.x - w, q.x + w, q.y, dd > 700 ? COL[K_WATER] : C_FOAM);
        }
        {
            /* reeds on one bank or the other */
            int side = row % 2 ? 1 : -1;
            rproj b = ride_proj(dd, FX(side * (R_BANK + 20)));
            uint8_t c = COL[K_REED];
            s8_line(d, b.x, b.y, b.x - rk(b.k, 6), b.y - rk(b.k, 60), c);
            s8_line(d, b.x, b.y, b.x + rk(b.k, 4), b.y - rk(b.k, 70), c);
            s8_line(d, b.x, b.y, b.x + rk(b.k, 12), b.y - rk(b.k, 48), c);
        }
    }
}

/* RIDE_DROP: something hovering high over a lane, its shadow on the ground under it, and its
   wings beating: a dragonfly over the stream (0), a bat in the mine (1), a magpie over the
   path (2) */
static void drop_draw(surface8 *d, int x, int y, fx k, int kind, int ms, int i)
{
    int hy = y - rk(k, 150) + wave(ms_angle(ms, 3) + i * 50, rk(k, 4));
    int flap = wave(ms_angle(ms, 14) + i * 30, rk(k, 10));
    uint8_t body = kind == 0 ? C_TEAL : C_DARK, wing = kind == 0 ? C_FOAM : C_DARK;
    s8_ellipse(d, x, y + rk(k, 2), rk(k, 22), rk(k, 5) + 1, C_INK);
    s8_triangle(d, x, hy, x - rk(k, 40), hy - rk(k, 12) - flap, x - rk(k, 36), hy + rk(k, 6), wing);
    s8_triangle(d, x, hy, x + rk(k, 40), hy - rk(k, 12) - flap, x + rk(k, 36), hy + rk(k, 6), wing);
    if (kind == 0) {
        s8_rect(d, x - rk(k, 2), hy - rk(k, 4), rk(k, 4) + 1, rk(k, 34), body);
        s8_disc(d, x, hy - rk(k, 6), rk(k, 5) + 1, body);
    } else {
        inked_ellipse(d, x, hy, rk(k, kind == 2 ? 22 : 12), rk(k, 8), body);
        if (kind == 2) s8_ellipse(d, x + rk(k, 6), hy + rk(k, 1), rk(k, 10), rk(k, 4), C_CREAM);
        s8_disc(d, x - rk(k, 4), hy - rk(k, 2), rk(k, 1) + 1, kind == 1 ? C_GOLD : C_CREAM);
    }
}

static void ride_draw_thing(surface8 *d, const obstacle_t *o, rproj p, int ms, int i)
{
    fx k = p.k;
    int x = p.x, y = p.y;
    switch (o->type) {
    case RIDE_DROP:
        drop_draw(d, x, y, k, 0, ms, i);
        break;
    case RIDE_ROCK:
        s8_ellipse(d, x, y + rk(k, 4), rk(k, 56), rk(k, 10) + 1, C_FOAM);
        inked_ellipse(d, x, y - rk(k, 18), rk(k, 46), rk(k, 26), COL[K_ROCK]);
        s8_ellipse(d, x - rk(k, 14), y - rk(k, 30), rk(k, 14), rk(k, 5), COL[K_ROCK_HI]);
        s8_ellipse(d, x + rk(k, 8), y - rk(k, 40), rk(k, 16), rk(k, 4), COL[K_LEAF]);
        s8_rect(d, x - rk(k, 60), y + rk(k, 4) + 1, rk(k, 120), rk(k, 20), COL[K_DEEP]); /* the rock's foot in the water */
        break;
    case RIDE_BRANCH: {
        int top = y - rk(k, 172), j;
        s8_round_rect(d, x - rk(k, 124), top - rk(k, 10), rk(k, 248), rk(k, 20), rk(k, 9), C_INK);
        s8_round_rect(d, x - rk(k, 120), top - rk(k, 8), rk(k, 240), rk(k, 16), rk(k, 8), COL[K_WOOD]);
        for (j = 0; j < 6; j++) {
            int mx = x + rk(k, -80 + j * 34), len = rk(k, 40 + (j * 23) % 30);
            s8_line(d, mx, top, mx, top + len, COL[K_MOSSG]);
            s8_line(d, mx + 1, top, mx + 1, top + len, COL[K_LEAF]);
        }
        break;
    }
    case RIDE_WHIRL: {
        int j;
        inked_ellipse(d, x, y, rk(k, 84), rk(k, 22), COL[K_DEEP]);
        for (j = 0; j < 6; j++) {
            int a = (int)((int64_t)ms * 140 / 1000 * 256 / 360 % 256) + j * 43, r = j % 2 ? 58 : 32;
            int px = x + wave(a + 64, rk(k, r)), py = y + wave(a, rk(k, r * 26 / 100));
            s8_hline(d, px - rk(k, 10), px + rk(k, 10), py, C_FOAM);
        }
        break;
    }
    case RIDE_LOG:
        s8_ellipse(d, x, y + rk(k, 6), rk(k, 340), rk(k, 10) + 1, C_FOAM);
        s8_round_rect(d, x - rk(k, 332), y - rk(k, 36), rk(k, 664), rk(k, 42), rk(k, 20), C_INK);
        s8_round_rect(d, x - rk(k, 330), y - rk(k, 34), rk(k, 660), rk(k, 38), rk(k, 19), COL[K_WOOD]);
        s8_hline(d, x - rk(k, 300), x + rk(k, 120), y - rk(k, 24), C_DARK);
        s8_hline(d, x - rk(k, 200), x + rk(k, 260), y - rk(k, 10), C_DARK);
        inked_ellipse(d, x + rk(k, 330), y - rk(k, 15), rk(k, 12), rk(k, 19), COL[K_WOOD_END]);
        break;
    case RIDE_BELL: {
        int by = y - rk(k, 26) + wave(ms_angle(ms, 4) + i * 40, rk(k, 4));
        s8_ellipse(d, x, y + rk(k, 2), rk(k, 26), rk(k, 6) + 1, C_FOAM);
        s8_triangle(d, x, by - rk(k, 22), x - rk(k, 17), by + rk(k, 18), x + rk(k, 17), by + rk(k, 18), C_INK);
        inked_ellipse(d, x, by - rk(k, 4), rk(k, 13), rk(k, 18), C_GOLD);
        s8_disc(d, x, by + rk(k, 16), rk(k, 5), COL[K_DARK]);
        break;
    }
    default:
        break;
    }
}

static void ride_leaf(surface8 *d, rproj p, int lift)
{
    fx k = p.k;
    s8_ellipse(d, p.x, p.y + rk(k, 8), rk(k, 74), rk(k, 14), COL[K_DEEP]); /* its shadow */
    inked_ellipse(d, p.x, p.y + rk(k, 10) - lift, rk(k, 72), rk(k, 16), COL[K_LEAF]);
    s8_triangle(d, p.x, p.y + rk(k, 10) - lift, p.x - rk(k, 8), p.y - rk(k, 7) - lift, p.x + rk(k, 12), p.y - rk(k, 7) - lift,
                COL[K_DEEP]);
    s8_hline(d, p.x - rk(k, 44), p.x + rk(k, 46), p.y + rk(k, 14) - lift, COL[K_LEAF_DARK]);
}

/* The mine cart (Berget 5-3), k at its back edge: the body, or only its front edge (over the legs
   of the two in it). */
static void cart_body(surface8 *d, rproj p, int lift, int front)
{
    fx k = p.k * 5 / 4;
    int x = p.x, y = p.y - lift, top = front ? 30 : 46;
    if (!front) {
        s8_ellipse(d, x, p.y + rk(k, 8), rk(k, 70), rk(k, 12), C_INK); /* its shadow */
        inked_ellipse(d, x - rk(k, 42), y + rk(k, 4), rk(k, 13), rk(k, 13), C_DARK);
        inked_ellipse(d, x + rk(k, 42), y + rk(k, 4), rk(k, 13), rk(k, 13), C_DARK);
    }
    s8_triangle(d, x - rk(k, 68), y - rk(k, top + 2), x + rk(k, 68), y - rk(k, top + 2), x + rk(k, 58), y + 1, C_INK);
    s8_triangle(d, x - rk(k, 68), y - rk(k, top + 2), x + rk(k, 58), y + 1, x - rk(k, 58), y + 1, C_INK);
    s8_triangle(d, x - rk(k, 66), y - rk(k, top), x + rk(k, 66), y - rk(k, top), x + rk(k, 56), y, COL[K_CART]);
    s8_triangle(d, x - rk(k, 66), y - rk(k, top), x + rk(k, 56), y, x - rk(k, 56), y, COL[K_CART]);
    s8_hline(d, x - rk(k, 66), x + rk(k, 66), y - rk(k, top), COL[K_WOOD_END]);
    s8_hline(d, x - rk(k, 60), x + rk(k, 60), y - rk(k, 14), C_DARK);
}

static void cart_tunnel(surface8 *d, const game_state *s)
{
    rproj far = ride_proj(R_SEE, 0), near = ride_proj(-R_BACK, 0);
    int fw = rk(far.k, 230 * 17 / 10), nw = rk(near.k, 230 * 17 / 10), lane, side;
    int32_t z = FX_INT(s->ride_z), dd;
    s8_rect(d, 0, 0, SCREEN_W, SCREEN_H, COL[K_TUNNEL]);
    s8_triangle(d, far.x - fw, far.y, far.x + fw, far.y, near.x + nw, near.y, COL[K_FLOOR]);
    s8_triangle(d, far.x - fw, far.y, near.x + nw, near.y, near.x - nw, near.y, COL[K_FLOOR]);
    for (dd = 60 - z % 60 - R_BACK; dd < R_SEE; dd += 60) /* the sleepers */
        for (lane = 0; lane < RIDE_LANES; lane++) {
            rproj a = ride_proj(dd, ride_lane_x(lane) - FX(34)), b = ride_proj(dd, ride_lane_x(lane) + FX(34));
            s8_hline(d, a.x, b.x, a.y, C_INK);
        }
    for (lane = 0; lane < RIDE_LANES; lane++) /* the rails */
        for (side = -22; side <= 22; side += 44) {
            rproj a = ride_proj(R_SEE, ride_lane_x(lane) + FX(side)), b = ride_proj(-R_BACK, ride_lane_x(lane) + FX(side));
            s8_line(d, a.x, a.y, b.x, b.y, COL[K_RAIL]);
        }
    for (dd = 420 - z % 420 - R_BACK; dd < R_SEE; dd += 420) { /* the posts, with a lantern */
        rproj l = ride_proj(dd, FX(-230)), r = ride_proj(dd, FX(230));
        int top = l.y - rk(l.k, 260 * 17 / 10), w = rk(l.k, 8) + 1;
        s8_rect(d, l.x - w, top, 2 * w, l.y - top, COL[K_WOOD]);
        s8_rect(d, r.x - w, top, 2 * w, r.y - top, COL[K_WOOD]);
        s8_rect(d, l.x - w, top - w, r.x - l.x + 2 * w, 2 * w, COL[K_WOOD]);
        s8_disc(d, l.x + rk(l.k, 24), l.y - (l.y - top) * 7 / 10, rk(l.k, 9) + 1, COL[K_LAMP]);
    }
}

static void cart_draw_thing(surface8 *d, const game_state *s, const obstacle_t *o, int32_t dd, int ms, int i)
{
    rproj p = ride_proj(dd, o->type == RIDE_BEAM ? 0 : ride_lane_x(o->lane));
    fx k = p.k;
    int x = p.x, y = p.y;
    switch (o->type) {
    case RIDE_DROP:
        drop_draw(d, x, y, k, 1, ms, i);
        break;
    case RIDE_ROCK: /* fallen stone where the track ends */
        inked_ellipse(d, x - rk(k, 30), y - rk(k, 20), rk(k, 40), rk(k, 26), COL[K_ROCK]);
        inked_ellipse(d, x + rk(k, 28), y - rk(k, 26), rk(k, 44), rk(k, 34), COL[K_ROCK]);
        inked_ellipse(d, x, y - rk(k, 50), rk(k, 30), rk(k, 24), COL[K_ROCK]);
        s8_ellipse(d, x - rk(k, 6), y - rk(k, 60), rk(k, 14), rk(k, 5), COL[K_ROCK_HI]);
        break;
    case RIDE_BELL: {
        int by = y - rk(k, 72) + wave(ms_angle(ms, 4) + i * 40, rk(k, 4));
        s8_line(d, x, y - rk(k, 150), x, by - rk(k, 20), COL[K_RAIL]);
        s8_triangle(d, x, by - rk(k, 22), x - rk(k, 17), by + rk(k, 18), x + rk(k, 17), by + rk(k, 18), C_INK);
        inked_ellipse(d, x, by - rk(k, 4), rk(k, 13), rk(k, 18), C_GOLD);
        s8_disc(d, x, by + rk(k, 16), rk(k, 5), C_DARK);
        break;
    }
    case RIDE_SWITCH: { /* a sign on a post, its arrow showing Majken's pick */
        int ty = y - rk(k, 138), len = rk(k, 18);
        s8_rect(d, x - rk(k, 4), ty, rk(k, 8) + 1, y - ty, C_DARK);
        s8_round_rect(d, x - rk(k, 35), y - rk(k, 162), rk(k, 70), rk(k, 46), rk(k, 6), C_INK);
        s8_round_rect(d, x - rk(k, 33), y - rk(k, 160), rk(k, 66), rk(k, 42), rk(k, 5), COL[K_WOOD_END]);
        s8_line(d, x, ty + len / 2, x + s->cart_choice * len, ty - len, C_RED);
        s8_line(d, x + 1, ty + len / 2, x + 1 + s->cart_choice * len, ty - len, C_RED);
        break;
    }
    case RIDE_BEAM: {
        int top = y - rk(k, 196), w = rk(k, 11) + 1;
        s8_rect(d, x - rk(k, 200), top, rk(k, 400), rk(k, 30) + 1, C_INK);
        s8_rect(d, x - rk(k, 199), top + 1, rk(k, 398), rk(k, 28), COL[K_WOOD]);
        s8_rect(d, x - rk(k, 200) - w, top, 2 * w, y - top + rk(k, 40), COL[K_WOOD]);
        s8_rect(d, x + rk(k, 200) - w, top, 2 * w, y - top + rk(k, 40), COL[K_WOOD]);
        break;
    }
    case RIDE_GAP: { /* a hole in the floor, rails and all, 60 long */
        rproj a = ride_proj(dd - 30, ride_lane_x(o->lane) - FX(46)), b = ride_proj(dd - 30, ride_lane_x(o->lane) + FX(46));
        rproj c = ride_proj(dd + 30, ride_lane_x(o->lane) + FX(46)), e = ride_proj(dd + 30, ride_lane_x(o->lane) - FX(46));
        s8_triangle(d, a.x, a.y, b.x, b.y, c.x, c.y, COL[K_TUNNEL]);
        s8_triangle(d, a.x, a.y, c.x, c.y, e.x, e.y, COL[K_TUNNEL]);
        break;
    }
    case RIDE_VITTRA:
        s8_ellipse(d, x, y + rk(k, 2), rk(k, 26), rk(k, 6) + 1, C_INK);
        inked_ellipse(d, x, y - rk(k, 28), rk(k, 19), rk(k, 29), COL[K_ROCK]);
        s8_triangle(d, x - rk(k, 10), y - rk(k, 54), x - rk(k, 4), y - rk(k, 78), x + rk(k, 2), y - rk(k, 56), C_INK);
        s8_disc(d, x - rk(k, 6), y - rk(k, 40), rk(k, 3) + 1, COL[K_LAMP]);
        s8_disc(d, x + rk(k, 6), y - rk(k, 40), rk(k, 3) + 1, COL[K_LAMP]);
        break;
    default:
        break;
    }
}

/* Trädgården 1-2: the meadow down the hill, the cart track, fence posts and hay racks going by */
static void barrow_hill(surface8 *d, const game_state *s)
{
    rproj far = ride_proj(R_SEE, 0), near = ride_proj(-R_BACK, 0);
    int fw = rk(far.k, 190 * 17 / 10), nw = rk(near.k, 190 * 17 / 10);
    int32_t z = FX_INT(s->ride_z), dd;
    s8_rect(d, 0, far.y - 4, SCREEN_W, SCREEN_H - far.y + 4, COL[K_LEAF]);
    s8_triangle(d, far.x - fw, far.y, far.x + fw, far.y, near.x + nw, near.y, COL[K_WOOD_END]);
    s8_triangle(d, far.x - fw, far.y, near.x + nw, near.y, near.x - nw, near.y, COL[K_WOOD_END]);
    s8_line(d, far.x - fw, far.y, near.x - nw, near.y, COL[K_LEAF_DARK]);
    s8_line(d, far.x + fw, far.y, near.x + nw, near.y, COL[K_LEAF_DARK]);
    for (dd = R_STEP - z % R_STEP - R_BACK; dd < R_SEE; dd += R_STEP) {
        int32_t row = (z + dd) / R_STEP;
        int side = row % 2 ? 1 : -1;
        rproj b = ride_proj(dd, FX(side * 240));
        if (row % 5 == 0) { /* a hay rack */
            s8_triangle(d, b.x - rk(b.k, 62), b.y + 1, b.x, b.y - rk(b.k, 122), b.x + rk(b.k, 62), b.y + 1, C_INK);
            s8_triangle(d, b.x - rk(b.k, 60), b.y, b.x, b.y - rk(b.k, 120), b.x + rk(b.k, 60), b.y, C_GOLD);
            s8_hline(d, b.x - rk(b.k, 40), b.x + rk(b.k, 40), b.y - rk(b.k, 40), COL[K_WOOD]);
        } else { /* a fence post, and a tuft of grass */
            int w = rk(b.k, 4) + 1;
            s8_rect(d, b.x - w, b.y - rk(b.k, 70), 2 * w, rk(b.k, 70), COL[K_WOOD]);
            s8_line(d, b.x - rk(b.k, 30), b.y, b.x - rk(b.k, 36), b.y - rk(b.k, 22), COL[K_LEAF_DARK]);
            s8_line(d, b.x - rk(b.k, 24), b.y, b.x - rk(b.k, 20), b.y - rk(b.k, 26), COL[K_LEAF_DARK]);
        }
    }
}

/* what lies on the path down the hill: a fence, a hen, a washing line, a stolen sound */
static void barrow_draw_thing(surface8 *d, const obstacle_t *o, int32_t dd, int ms, int i)
{
    rproj p = ride_proj(dd, o->type == RIDE_LINE ? 0 : ride_lane_x(o->lane));
    fx k = p.k;
    int x = p.x, y = p.y, w = rk(k, 4) + 1;
    switch (o->type) {
    case RIDE_DROP:
        drop_draw(d, x, y, k, 2, ms, i);
        break;
    case RIDE_FENCE: /* a gärdesgård: posts, and the slanted rails */
        s8_rect(d, x - rk(k, 64) - w, y - rk(k, 58), 2 * w, rk(k, 58), COL[K_WOOD]);
        s8_rect(d, x + rk(k, 64) - w, y - rk(k, 58), 2 * w, rk(k, 58), COL[K_WOOD]);
        s8_line(d, x - rk(k, 70), y - rk(k, 10), x + rk(k, 70), y - rk(k, 48), COL[K_WOOD_END]);
        s8_line(d, x - rk(k, 70), y - rk(k, 11), x + rk(k, 70), y - rk(k, 49), C_INK);
        s8_line(d, x - rk(k, 70), y - rk(k, 54), x + rk(k, 70), y - rk(k, 14), COL[K_WOOD_END]);
        s8_line(d, x - rk(k, 70), y - rk(k, 55), x + rk(k, 70), y - rk(k, 15), C_INK);
        s8_line(d, x - rk(k, 70), y - rk(k, 30), x + rk(k, 70), y - rk(k, 30), COL[K_WOOD_END]);
        break;
    case RIDE_HEN:
        inked_ellipse(d, x, y - rk(k, 14), rk(k, 20), rk(k, 14), C_CREAM);
        inked_ellipse(d, x + rk(k, 12), y - rk(k, 34), rk(k, 8), rk(k, 8), C_CREAM);
        s8_disc(d, x + rk(k, 12), y - rk(k, 43), rk(k, 3) + 1, C_RED);
        s8_disc(d, x + rk(k, 21), y - rk(k, 33), rk(k, 2) + 1, C_GOLD);
        break;
    case RIDE_LINE: { /* two birch poles and a line over the whole path, washing on it */
        int top = y - rk(k, 160), l = x - rk(k, 230), r = x + rk(k, 230);
        static const int CX[4] = { -150, -60, 30, 110 }, CW[4] = { 40, 46, 44, 30 }, CH[4] = { 44, 40, 52, 36 };
        int j;
        s8_rect(d, l - w, top, 2 * w, y - top, C_CREAM);
        s8_rect(d, r - w, top, 2 * w, y - top, C_CREAM);
        s8_hline(d, l, r, top + rk(k, 6), C_INK);
        for (j = 0; j < 4; j++) {
            uint8_t c = j == 1 ? C_RED : j == 2 ? C_TEAL : C_CREAM;
            int cx = x + rk(k, CX[j]) + wave(ms_angle(ms, 2) + j * 60 + i, rk(k, 2));
            s8_rect(d, cx, top + rk(k, 6), rk(k, CW[j]) + 1, rk(k, CH[j]) + 1, C_INK);
            s8_rect(d, cx + 1, top + rk(k, 6) + 1, rk(k, CW[j]) - 1, rk(k, CH[j]) - 1, c);
        }
        break;
    }
    default:
        break;
    }
}

/* Mosslurven far ahead: too small for his pictures, so a few shapes, with the red cap on his
   head that tells him from a frog. On his leaf in the stream, in his own cart in the mine, and on
   foot down the hill ahead of the barrow (as on the web page). */
static void ride_moss(surface8 *d, rproj p, int cart, int afoot)
{
    fx k = p.k;
    int y = p.y - rk(k, 4);
    if (cart) y -= rk(k, 30);
    if (cart) cart_body(d, p, 0, 0);
    else if (!afoot) ride_leaf(d, p, 0);
    s8_triangle(d, p.x - rk(k, 30), y - rk(k, 70), p.x - rk(k, 12), y - rk(k, 100), p.x - rk(k, 4), y - rk(k, 74), C_INK);
    s8_triangle(d, p.x + rk(k, 30), y - rk(k, 70), p.x + rk(k, 12), y - rk(k, 100), p.x + rk(k, 4), y - rk(k, 74), C_INK);
    inked_ellipse(d, p.x, y - rk(k, 34), rk(k, 30), rk(k, 36), COL[K_MOSSG]);
    inked_ellipse(d, p.x, y - rk(k, 78), rk(k, 22), rk(k, 18), COL[K_MOSSG]);
    s8_disc(d, p.x - rk(k, 8), y - rk(k, 80), 1, C_INK);
    s8_disc(d, p.x + rk(k, 8), y - rk(k, 80), 1, C_INK);
    inked_ellipse(d, p.x, y - rk(k, 98), rk(k, 14), rk(k, 8), C_RED);
}

static void ride_player(scene_t *sc, surface8 *d, const game_state *s, int k)
{
    const raft_t *r = &s->rafts[k];
    const char_art *a = &CHAR_ART[s->players[k].b.type];
    rproj p = ride_proj(0, r->lx);
    int lift = wscale(FX_INT(fx_mul(fx_mul(r->h, p.k), FX(17) / 10))), pose, flip = k == PLAYER_MAJKEN;
    if (r->crash > 0) {
        /* the gag: the leaf spins, and the rider with it */
        flip = (r->crash / 6) % 2;
        pose = POSE_HURT;
    } else if (r->h > 0) {
        pose = r->vh > 0 ? POSE_UP : POSE_DOWN;
    } else if (r->duck) {
        pose = POSE_SLIDE;
    } else {
        pose = POSE_IDLE0 + (sc->clock_ms % 2618) * 4 / 2618;
    }
    ride_leaf(d, p, lift);
    sprite(d, a->first + pose, p.x, p.y - lift + wscale(4), flip);
}

/* The wheelbarrow: Majken sits in it, Lasse beside and behind it pushes; it hops when he does. */
static void barrow_riders(scene_t *sc, surface8 *d, const game_state *s)
{
    const raft_t *r0 = &s->rafts[0];
    rproj p = ride_proj(70, r0->lx + FX(18)), q = ride_proj(-30, r0->lx - FX(58));
    int lift = wscale(FX_INT(fx_mul(fx_mul(r0->h, p.k), FX(17) / 10))), k, shake = r0->crash > 0 ? wave(r0->crash * 28, 3) : 0;
    int qlift = wscale(FX_INT(fx_mul(fx_mul(r0->h, q.k), FX(17) / 10)));
    fx bk = p.k * 115 / 100;
    int x = p.x + shake, y = p.y - lift;
    s8_ellipse(d, x, p.y + rk(bk, 8), rk(bk, 56), rk(bk, 10), C_INK); /* the shadow */
    inked_ellipse(d, x, y - rk(bk, 6), rk(bk, 14), rk(bk, 14), C_DARK); /* the wheel ahead */
    s8_triangle(d, x - rk(bk, 58), y - rk(bk, 50), x + rk(bk, 58), y - rk(bk, 50), x + rk(bk, 40), y - rk(bk, 10), C_INK);
    s8_triangle(d, x - rk(bk, 58), y - rk(bk, 50), x + rk(bk, 40), y - rk(bk, 10), x - rk(bk, 40), y - rk(bk, 10), C_INK);
    s8_triangle(d, x - rk(bk, 56), y - rk(bk, 48), x + rk(bk, 56), y - rk(bk, 48), x + rk(bk, 39), y - rk(bk, 11), COL[K_WOOD]);
    s8_triangle(d, x - rk(bk, 56), y - rk(bk, 48), x + rk(bk, 39), y - rk(bk, 11), x - rk(bk, 39), y - rk(bk, 11), COL[K_WOOD]);
    for (k = PLAYER_MAJKEN; k >= PLAYER_LASSE; k--) {
        const raft_t *r = &s->rafts[k];
        const char_art *a = &CHAR_ART[s->players[k].b.type];
        int pose;
        if (r->crash > 0) pose = POSE_HURT;
        else if (r->h > 0) pose = r->vh > 0 ? POSE_UP : POSE_DOWN;
        else if (r->duck) pose = POSE_SLIDE;
        else pose = POSE_IDLE0 + (sc->clock_ms % 2618) * 4 / 2618;
        if (k == PLAYER_MAJKEN) {
            if (r->crash > 0 || r->h > 0) sprite(d, a->first + pose, x, y - rk(bk, 30), 0);
            else sprite(d, seat_art(s->players[k].b.type, r->duck ? SEAT_DUCK : SEAT_SIT), x, y - rk(bk, 22), 0); /* sitting in it */
            /* the barrow's front edge over her legs, and the handles */
            s8_rect(d, x - rk(bk, 50), y - rk(bk, 34), rk(bk, 100), rk(bk, 24), COL[K_WOOD]);
            s8_hline(d, x - rk(bk, 50), x + rk(bk, 50), y - rk(bk, 34), C_INK);
            s8_line(d, x - rk(bk, 36), y - rk(bk, 10), x - rk(bk, 46), y + rk(bk, 40), C_DARK);
            s8_line(d, x + rk(bk, 36), y - rk(bk, 10), x + rk(bk, 46), y + rk(bk, 40), C_DARK);
        } else {
            sprite(d, a->first + pose, q.x, q.y - qlift, 0);
        }
    }
}

/* The rowing boat (Tjärnen): its stern, the two in it, and its front edge over their legs; it
   leans as it turns, and each oar sweeps back through the water on a stroke. */
static void boat_hull(surface8 *d, int x, int y, fx k, int lean, int front)
{
    int top = front ? 24 : 34, w = front ? 80 : 84;
    s8_triangle(d, x - rk(k, w + 2), y - rk(k, top + 2) - lean, x + rk(k, w + 2), y - rk(k, top + 2) + lean, x + rk(k, 42), y + rk(k, 15), C_INK);
    s8_triangle(d, x - rk(k, w + 2), y - rk(k, top + 2) - lean, x + rk(k, 42), y + rk(k, 15), x - rk(k, 42), y + rk(k, 15), C_INK);
    s8_triangle(d, x - rk(k, w), y - rk(k, top) - lean, x + rk(k, w), y - rk(k, top) + lean, x + rk(k, 40), y + rk(k, 13), COL[front ? K_WOOD_END : K_WOOD]);
    s8_triangle(d, x - rk(k, w), y - rk(k, top) - lean, x + rk(k, 40), y + rk(k, 13), x - rk(k, 40), y + rk(k, 13), COL[front ? K_WOOD_END : K_WOOD]);
    s8_line(d, x - rk(k, w), y - rk(k, top) - lean, x + rk(k, w), y - rk(k, top) + lean, COL[K_WOOD_END]);
    if (!front) s8_line(d, x - rk(k, 70), y - rk(k, 8) - lean / 2, x + rk(k, 70), y - rk(k, 8) + lean / 2, C_DARK);
}

static void boat_riders(scene_t *sc, surface8 *d, const game_state *s)
{
    const raft_t *r0 = &s->rafts[0];
    rproj p = ride_proj(0, r0->lx);
    fx k = p.k * 17 / 10;
    int shake = r0->crash > 0 ? wave(r0->crash * 28, 3) : 0, bob = wave(ms_angle(sc->clock_ms, 2), 2), i;
    int lean = FX_INT(s->boat_vx * 9), x = p.x + shake, y = p.y + bob;
    if (lean > 10) lean = 10;
    if (lean < -10) lean = -10;
    lean = rk(k, lean);
    s8_ellipse(d, x, p.y + rk(k, 10), rk(k, 96), rk(k, 16), COL[K_DEEP]); /* its shadow */
    boat_hull(d, x, y, k, lean, 0);
    s8_clip(d, 0, 0, d->w, y + rk(k, 6)); /* their legs, down in the boat, end inside the hull */
    for (i = 0; i < 2; i++) { /* the boat's two seats (a third comes with the rides for three) */
        const raft_t *r = &s->rafts[i];
        const char_art *a = &CHAR_ART[s->players[i].b.type];
        rproj q = ride_proj(0, r0->lx + FX(i == PLAYER_LASSE ? -26 : 26));
        int oy = q.y + bob + (i ? lean : -lean) / 2;
        if (r->crash > 0) {
            sprite(d, a->first + POSE_HURT, q.x + shake, oy - rk(q.k, 4), i == PLAYER_MAJKEN);
        } else { /* sitting low in it, rowing: the oars pulled home on a stroke, then reaching forward again */
            int f = r->oar * 256 / BOAT_OAR_TICKS;
            int seat = r->duck ? SEAT_DUCK : r->oar > 0 && f > 40 && f < 216 ? SEAT_ROW1 : SEAT_ROW0;
            sprite(d, seat_art(s->players[i].b.type, seat), q.x + shake, oy - rk(q.k, 10), i == PLAYER_MAJKEN);
        }
    }
    s8_clip(d, 0, 0, d->w, d->h);
    boat_hull(d, x, y + rk(k, 2), k, lean, 1);
    for (i = 0; i < 2; i++) { /* the oars, from the oarlocks out into the water */
        int side = i == PLAYER_LASSE ? -1 : 1, f = s->rafts[i].oar * 256 / BOAT_OAR_TICKS; /* 256: the stroke just taken */
        int sweep = s->rafts[i].oar > 0 ? wave((256 - f) / 2, 26) : 0;
        int ox = x + side * rk(k, 70), oy = y - rk(k, 30) + side * lean;
        int ex = x + side * rk(k, 170 - sweep), ey = y + rk(k, 22);
        s8_line(d, ox, oy, ex, ey, C_INK);
        s8_line(d, ox, oy + 1, ex, ey + 1, COL[K_WOOD]);
        inked_ellipse(d, ex + side * rk(k, 10), ey + rk(k, 5), rk(k, 14), rk(k, 5), COL[K_WOOD]);
    }
}

/* The cart with both in it: it hops when both hop, and each is at their own height in it. */
static void cart_riders(scene_t *sc, surface8 *d, const game_state *s)
{
    const raft_t *r0 = &s->rafts[0];
    rproj p = ride_proj(0, r0->lx);
    fx low = s->rafts[0].h < s->rafts[1].h ? s->rafts[0].h : s->rafts[1].h;
    int lift = wscale(FX_INT(fx_mul(fx_mul(low, p.k), FX(17) / 10))), k, shake = r0->crash > 0 ? wave(r0->crash * 28, 3) : 0;
    p.x += shake;
    cart_body(d, p, lift, 0);
    s8_clip(d, 0, 0, d->w, p.y - lift); /* sitting: their legs end inside the cart */
    for (k = 0; k < 2; k++) { /* the cart's two seats */
        const raft_t *r = &s->rafts[k];
        const char_art *a = &CHAR_ART[s->players[k].b.type];
        rproj q = ride_proj(0, r->lx + FX(k == PLAYER_LASSE ? -26 : 26));
        int up = wscale(FX_INT(fx_mul(fx_mul(r->h, q.k), FX(17) / 10))), pose;
        if (r->crash > 0) pose = POSE_HURT;
        else if (r->h > 0) pose = r->vh > 0 ? POSE_UP : POSE_DOWN;
        else pose = -1;
        if (pose >= 0) sprite(d, a->first + pose, q.x + shake, q.y - up - rk(q.k, 30), k == PLAYER_MAJKEN);
        else /* sitting in it; ducking, sunk down low */
            sprite(d, seat_art(s->players[k].b.type, SEAT_SIT), q.x + shake, q.y - up - rk(q.k, r->duck ? 4 : 20), k == PLAYER_MAJKEN);
    }
    s8_clip(d, 0, 0, d->w, d->h);
    cart_body(d, p, lift, 1);
}

/* The one behind on a ride, at the right edge as a crash brings it nearer: a fox by the barrow,
   a näck's head in the stream, a vittra in a cart of its own in the mine. */
static void draw_chaser(scene_t *sc, const game_state *s, surface8 *d)
{
    int32_t c = s->ride_chase * 1000 / RIDE_CHASE_FULL;
    rproj p;
    fx k;
    int x, y;
    if (c <= 50) return;
    p = ride_proj(-R_BACK + 30 + c * 190 / 1000, FX(s->ride_barrow ? 175 : s->ride_cart && !s->ride_boat ? 200 : 150));
    k = p.k * 9 / 10;
    x = p.x;
    y = p.y + wave(ms_angle(sc->clock_ms, s->ride_barrow ? 14 : 5), 3);
    if (s->ride_barrow) { /* the fox, running */
        inked_ellipse(d, x - rk(k, 62), y - rk(k, 12), rk(k, 26), rk(k, 9), COL[K_RED]);
        inked_ellipse(d, x, y - rk(k, 22), rk(k, 42), rk(k, 18), COL[K_RED]);
        inked_ellipse(d, x + rk(k, 46), y - rk(k, 32), rk(k, 14), rk(k, 11), COL[K_RED]);
        s8_triangle(d, x + rk(k, 36), y - rk(k, 40), x + rk(k, 40), y - rk(k, 56), x + rk(k, 46), y - rk(k, 40), C_INK);
        s8_triangle(d, x + rk(k, 46), y - rk(k, 40), x + rk(k, 52), y - rk(k, 56), x + rk(k, 56), y - rk(k, 38), C_INK);
        s8_disc(d, x - rk(k, 86), y - rk(k, 14), rk(k, 5) + 1, C_CREAM);
        s8_disc(d, x + rk(k, 48), y - rk(k, 34), rk(k, 2) + 1, C_INK);
    } else if (s->ride_cart && !s->ride_boat) { /* the vittra in its cart */
        s8_rect(d, x - rk(k, 40), y - rk(k, 30), rk(k, 80), rk(k, 30), C_INK);
        s8_rect(d, x - rk(k, 38), y - rk(k, 28), rk(k, 76), rk(k, 26), COL[K_WOOD]);
        inked_ellipse(d, x, y - rk(k, 44), rk(k, 14), rk(k, 16), COL[K_ROCK]);
        s8_triangle(d, x - rk(k, 12), y - rk(k, 54), x + rk(k, 8), y - rk(k, 88), x + rk(k, 12), y - rk(k, 52), COL[K_ROCK]);
        s8_disc(d, x + rk(k, 4), y - rk(k, 46), rk(k, 4) + 1, C_CREAM);
        s8_disc(d, x + rk(k, 5), y - rk(k, 46), rk(k, 2) + 1, C_INK);
    } else { /* the näck: a head in the water, and two eyes */
        s8_ellipse(d, x, y, rk(k, 60), rk(k, 10) + 1, COL[K_DEEP]);
        inked_ellipse(d, x, y - rk(k, 18), rk(k, 26), rk(k, 20), COL[K_MOSSG]);
        s8_rect(d, x - rk(k, 28), y - rk(k, 4), rk(k, 56), rk(k, 8), COL[K_DEEP]);
        s8_disc(d, x - rk(k, 9), y - rk(k, 20), rk(k, 5) + 1, C_CREAM);
        s8_disc(d, x + rk(k, 9), y - rk(k, 20), rk(k, 5) + 1, C_CREAM);
        s8_disc(d, x - rk(k, 8), y - rk(k, 19), rk(k, 2) + 1, C_INK);
        s8_disc(d, x + rk(k, 10), y - rk(k, 19), rk(k, 2) + 1, C_INK);
    }
}

static void draw_ride(scene_t *sc, const game_state *s, surface8 *d)
{
    int32_t z = FX_INT(s->ride_z), moss_d = s->level_length - z + 60, i, k;
    int ms = sc->clock_ms, moss_drawn = 0, rafts_drawn = 0;
    if (moss_d > RIDE_MOSS_AHEAD) moss_d = RIDE_MOSS_AHEAD;
    if (moss_d < 300) moss_d = 300; /* he stays ahead of them to the end, and hops off there */
    if (s->ride_barrow) barrow_hill(d, s);
    else if (s->ride_cart && !s->ride_boat) cart_tunnel(d, s);
    else ride_stream(d, s);
    /* far to near: the list is sorted by z; the turn after the last (i == -1) draws what is left */
    for (i = s->obstacle_count - 1; i >= -1; i--) {
        const obstacle_t *o = i >= 0 && i < s->obstacle_count ? &s->obstacles[i] : 0;
        int32_t dd = o ? o->z - z : -1000;
        if (!moss_drawn && dd <= moss_d && s->ride_end < 60) {
            int cart = s->ride_cart && !s->ride_barrow && !s->ride_boat, off = s->ride_end;
            if (!off) ride_moss(d, ride_proj(moss_d, s->ride_moss_lx), cart, s->ride_barrow);
            else { /* "Han hoppade av!": his leaf, boat or cart stays on the track, he hops off to the side */
                rproj vp = ride_proj(moss_d, s->ride_moss_lx), mp;
                fx side = s->ride_moss_lx < 0 ? -FX(9) : FX(9);
                int hop = off < 24 ? 70 * 4 * off * (24 - off) / (24 * 24) : 0;
                if (cart) cart_body(d, vp, 0, 0);
                else if (!s->ride_barrow) ride_leaf(d, vp, 0);
                mp = ride_proj(moss_d, s->ride_moss_lx + side * off);
                mp.y -= rk(mp.k, hop);
                ride_moss(d, mp, 0, 1);
            }
            moss_drawn = 1;
        }
        if (!rafts_drawn && dd <= (s->ride_barrow ? 70 : 0)) { /* the barrow rolls a little ahead */
            if (s->ride_barrow) barrow_riders(sc, d, s);
            else if (s->ride_boat) boat_riders(sc, d, s);
            else if (s->ride_cart) cart_riders(sc, d, s);
            else for (k = 0; k < s->player_count; k++) ride_player(sc, d, s, k);
            rafts_drawn = 1;
        }
        if (!o || o->gone || dd < -60 || dd > R_SEE) continue;
        if (s->ride_barrow && o->type != RIDE_BELL) barrow_draw_thing(d, o, dd, ms, i);
        else if (s->ride_barrow) ride_draw_thing(d, o, ride_proj(dd, ride_lane_x(o->lane)), ms, i);
        else if (s->ride_cart && !s->ride_boat) cart_draw_thing(d, s, o, dd, ms, i);
        else ride_draw_thing(d, o, ride_proj(dd, o->type == RIDE_LOG ? 0 : ride_lane_x(o->lane)), ms, i);
    }
}

/* The whole frame of a ride: everything moves, so every row is drawn and changed. */
static void draw_level_name(scene_t *sc, surface8 *d, int overlay);

static void draw_ride_frame(scene_t *sc, const game_state *s, surface8 *d, scene_overlay overlay)
{
    int L[6], i, n = (layers(sc->low_detail, L), sc->low_detail ? 1 : 3), top = -wscale(R_RAISE) + shake_dy, horizon = ride_proj(R_SEE, 0).y;
    d->touched = 0;
    s8_clip(d, 0, 0, SCREEN_W, horizon);
    s8_rect(d, 0, 0, SCREEN_W, horizon, sky_top);
    for (i = 0; i < n && (!s->ride_cart || s->ride_barrow || s->ride_boat); i++) { /* underground: no sky (the tunnel fills the frame) */
        sprite(d, L[i], shake_dx, top, 0);
        if (parallax(L[i]) >= 0) sprite(d, L[i], shake_dx + ART_BG_PERIOD, top, 0);
    }
    s8_clip(d, 0, 0, d->w, d->h);
    draw_ride(sc, s, d);
    draw_chaser(sc, s, d);
    draw_texts(sc, NULL, d); /* over the rafts: nobody rises into them */
    if (!sc->clean) {
        draw_plaques(sc, s, d);
        draw_level_name(sc, d, overlay);
    }
    if (sc->debug) draw_debug(sc, s, d);
    draw_overlay(sc, d, overlay);
    memset(sc->changed, 1, sizeof sc->changed);
    memset(sc->touched, 1, sizeof sc->touched);
    sc->full = 1; /* the next platform frame starts from scratch */
    sc->page_shown = 0;
}

/* ---------------------------------------------------------------- the allmoge HUD */

/* The ring blinks red while the watch holds the time, and from 75 % of the region's night
   (in place of the word "Skynda på!") */
static int medallion_blinks(const game_state *s) { return game_region_night_percent(s) >= 75; }

/* Everything the plaques show, to tell whether they need drawing again. */
static uint32_t hud_signature(scene_t *sc, const game_state *s)
{
    uint32_t h = 2166136261u;
    uint32_t v[8];
    int i, fresh = s->flowers & ~sc->gui_flowers;
    if (fresh) {
        /* the flower just picked hops for 400 ms */
        for (i = FLOWER_KINDS - 1; i > 0 && !(fresh >> i & 1); i--) {}
        sc->pop_flower = i;
        sc->pop_ms = sc->clock_ms;
    }
    sc->gui_flowers = s->flowers;
    v[0] = (uint32_t)s->players[0].horses;
    v[1] = (uint32_t)(s->players[1].horses | (s->player_count > 2 ? (s->players[2].horses + 1) << 8 : 0));
    v[2] = (uint32_t)s->flowers;
    v[3] = (uint32_t)(sc->pop_ms && sc->clock_ms - sc->pop_ms < 400 ? sc->pop_flower + 1 : 0);
    v[4] = (uint32_t)s->night_region;
    v[5] = (uint32_t)(128 * game_night_percent(s) / 100);
    v[6] = (uint32_t)s->sounds_found;
    v[7] = (uint32_t)(medallion_blinks(s) ? 1 + (sc->clock_ms / 250) % 2 : 0);
    for (i = 0; i < 8; i++) h = (h ^ v[i]) * 16777619u;
    h = (h ^ (uint32_t)sc->matches1) * 16777619u;
    return h;
}

static void draw_plaques(scene_t *sc, const game_state *s, surface8 *d)
{
    int i, p;
    char buf[32];
    int hop = sc->pop_ms && sc->clock_ms - sc->pop_ms < 400 ? sc->pop_flower : -1;
    /* the corners with empty horses and the medallion with a grey wreath; then what differs */
    sprite(d, ART_GUI, 0, 0, 0);
    /* the faces of the figures who play: Lasse or Majken to the left, Majken or Stina to the right */
    sprite(d, s->players[0].b.type == CHAR_MAJKEN ? ART_FACE0_MAJKEN : ART_FACE0_LASSE, 0, 0, 0);
    sprite(d, s->players[1].b.type == CHAR_STINA ? ART_FACE1_STINA : ART_FACE1_MAJKEN, 0, 0, 0);
    if (s->player_count > 2) {
        /* the trio's third (Stina) under the first, in the left corner, a face's height down: her
           face from the right corner moved over, and the left corner's horses */
        const art_sprite *a = &ART_SPRITES[art_id(ART_FACE0_LASSE)], *b = &ART_SPRITES[art_id(ART_FACE1_STINA)];
        sprite(d, ART_FACE1_STINA, (b->ox - a->ox) + 0, (b->oy - a->oy) + a->h + 4, 0);
    }
    for (p = 0; p < s->player_count && p < 3; p++)
        for (i = 0; i < MAX_HORSES; i++) {
            int id = ART_HORSE0_0 + (p == 1) * 3 + i, dy = p == 2 ? ART_SPRITES[art_id(ART_FACE0_LASSE)].h + 4 : 0;
            if (i < s->players[p].horses) {
                sprite(d, id, 0, dy, 0);
            } else {
                /* an empty place: the web's dashed outline is only loose dots this small, so the
                   horse's own shape, dark with a cream edge, over them */
                sprite_mono(d, id, -1, dy, 0, C_CREAM);
                sprite_mono(d, id, 1, dy, 0, C_CREAM);
                sprite_mono(d, id, 0, dy - 1, 0, C_CREAM);
                sprite_mono(d, id, 0, dy + 1, 0, C_CREAM);
                sprite_mono(d, id, 0, dy, 0, C_DARK);
            }
        }
    for (i = 0; i < FLOWER_KINDS; i++)
        if (s->flowers & (1 << i)) sprite(d, ART_GUIFLOWER0 + i, 0, i == hop ? -3 : 0, 0);
    {
        /* the watch: this region's sixth of the night as a light wedge, three slices of 10
           degrees (256 to a turn, 0 straight up); the hand goes over the whole night, from the
           moon (left) to the sun (right) */
        int x = ART_GUI_HAND_X, y = ART_GUI_HAND_Y, r = ART_GUI_FACE_R, k;
        int32_t a0 = -64 + (s->night_region - 1) * 128 / 6, a = -64 + 128 * game_night_percent(s) / 100;
        int blink = medallion_blinks(s) && (sc->clock_ms / 250) % 2;
        uint8_t c = game_region_night_percent(s) >= 75 ? COL[K_WEDGE_HOT] : COL[K_WEDGE];
        for (k = 0; k < 3; k++) {
            int32_t b0 = a0 + k * 64 / 9, b1 = a0 + (k + 1) * 64 / 9;
            s8_triangle(d, x, y, x + wave(b0, r), y - wave(b0 + 64, r), x + wave(b1, r), y - wave(b1 + 64, r), c);
        }
        {
            int dx = wave(a, ART_GUI_HAND_LEN), dy = -wave(a + 64, ART_GUI_HAND_LEN);
            s8_line(d, x, y, x + dx, y + dy, C_DARK);
            s8_line(d, x + 1, y, x + 1 + dx, y + dy, C_DARK);
        }
        s8_disc(d, x, y, 1, C_RED);
        if (blink) {
            s8_ring(d, x, y, ART_GUI_WATCH_R, C_RED);
            s8_ring(d, x, y, ART_GUI_WATCH_R - 1, C_RED);
        }
    }
    snprintf(buf, sizeof buf, "× %d", (int)s->sounds_found);
    {
        /* light text with a dark edge: it lies straight on the picture */
        int x = ART_GUI_SOUNDS_X, y = ART_GUI_SOUNDS_Y - FONT_MAIN.ascent, k;
        for (k = 0; k < 4; k++) s8_text(d, &FONT_MAIN, x + (k == 0) - (k == 1), y + (k == 2) - (k == 3), buf, C_INK);
        s8_text(d, &FONT_MAIN, x, y, buf, C_CREAM);
    }
    if (sc->matches1 > 0) {
        /* the brave setting: a box of matches as far left of the watch as the sack is right of it
           (only drawn simply: docs/planer/PLAN_MODIGT.md) */
        int bx = 2 * ART_GUI_HAND_X - ART_GUI_SOUNDS_X - 34, by = ART_GUI_SOUNDS_Y - FONT_MAIN.ascent, k;
        snprintf(buf, sizeof buf, "× %d", sc->matches1 - 1);
        s8_rect(d, bx - 14, by + 1, 12, 8, C_INK);
        s8_rect(d, bx - 13, by + 2, 10, 6, C_GOLD);
        s8_rect(d, bx - 13, by + 4, 10, 2, C_RED);
        for (k = 0; k < 4; k++) s8_text(d, &FONT_MAIN, bx + (k == 0) - (k == 1), by + (k == 2) - (k == 3), buf, C_INK);
        s8_text(d, &FONT_MAIN, bx, by, buf, C_CREAM);
    }
}

/* how close Mosslurven is */
/* the dawn chase: the light at the picture's left edge that pushes whoever is left behind, a
   band of gold that thins out to the right, and shimmers a little */
/* Maran's dream: the level behind the figures goes dark, half the pixels */
static void draw_dream(surface8 *d)
{
    int y0 = sy(FX(VIEW_TOP));
    s8_dither_rect(d, 0, y0, SCREEN_W, SCREEN_H - y0, C_INK);
}

/* Maran near: the hooves are heard, the edges go dark and her shadow rides over the sky */
static void draw_mara_rider(surface8 *d, int x, int y);
static void draw_mara_rider_in(surface8 *d, int x, int y, uint8_t c);
static void draw_mara(surface8 *d, const game_state *s)
{
    int near, w;
    if (s->dream) return;
    if (s->mara_t < MARA_WARN_TICKS) {
        /* her early glimpse: the shadow gallops once, high over the sky */
        if (s->mara_glimpse > 0) {
            near = (MARA_GLIMPSE_TICKS - s->mara_glimpse) * 256 / MARA_GLIMPSE_TICKS;
            draw_mara_rider(d, SCREEN_W + 60 - (SCREEN_W + 120) * near / 256, 40 + ((s->tick >> 2) & 1) * 2);
        }
        return;
    }
    near = (s->mara_t - MARA_WARN_TICKS) * 256 / (MARA_TICKS - MARA_WARN_TICKS); /* 0..256 */
    w = SCREEN_W * near / 640;
    if (w > 0) {
        s8_dither_rect(d, 0, 0, w, SCREEN_H, C_INK);
        s8_dither_rect(d, SCREEN_W - w, 0, w, SCREEN_H, C_INK);
    }
    /* the mare and her rider, right to left over the sky */
    draw_mara_rider(d, SCREEN_W + 60 - (SCREEN_W + 120) * near / 256, 70 + ((s->tick >> 2) & 1) * 2);
}

/*
 * Into Maran's dream and out of it: the picture goes dark, she gallops across with them, and
 * the words say what happened; on waking the dark lifts. Mosslurven waits DREAM_WAIT_TICKS
 * before he hunts, so nobody loses anything while it shows. Only the picture.
 */
#define VEIL_IN_MS 2200
#define VEIL_OUT_MS 900
static void draw_dream_veil(scene_t *sc, surface8 *d, const game_state *s)
{
    int t, on = 0;
    if (s->dream != sc->dream_was) {
        if (s->dream) sc->dream_ms = sc->clock_ms;
        else sc->wake_ms = sc->clock_ms;
        sc->dream_was = s->dream;
    }
    if (s->dream && (t = sc->clock_ms - sc->dream_ms) < VEIL_IN_MS) {
        on = 1;
        if (t < 300 || t >= 1500) s8_dither_rect(d, 0, 0, SCREEN_W, SCREEN_H, C_INK);
        else s8_rect(d, 0, 0, SCREEN_W, SCREEN_H, C_INK);
        if (t < 1500) {
            int x = SCREEN_W + 80 - (SCREEN_W + 160) * t / 1500, y = SCREEN_H / 2 - 30 + ((t / 80) & 1) * 3;
            draw_mara_rider_in(d, x, y, C_FOAM); /* pale against the dark, as in a dream */
            if (t >= 300) s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, SCREEN_H / 2 + 40, str_get(STR_DREAM_BEGINS), C_CREAM, C_INK);
        }
    } else if (!s->dream && sc->wake_ms && (t = sc->clock_ms - sc->wake_ms) < VEIL_OUT_MS) {
        on = 1;
        if (t < 400) s8_rect(d, 0, 0, SCREEN_W, SCREEN_H, C_INK);
        else s8_dither_rect(d, 0, 0, SCREEN_W, SCREEN_H, C_INK);
        if (t < 400) s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, SCREEN_H / 2, str_get(STR_DREAM_WOKE), C_CREAM, C_INK);
    }
    if (on || sc->veil_on) sc->full = 1; /* the frame after it is drawn whole again (the plaques too) */
    sc->veil_on = on;
}

static void draw_mara_rider_in(surface8 *d, int x, int y, uint8_t c)
{
    s8_ellipse(d, x, y, 34, 12, c); /* the body */
    s8_triangle(d, x - 30, y - 6, x - 52, y - 22, x - 40, y + 2, c); /* neck and head */
    s8_triangle(d, x - 52, y - 22, x - 60, y - 14, x - 46, y - 12, c);
    s8_triangle(d, x + 28, y - 4, x + 50, y + 8, x + 30, y + 6, c); /* the tail */
    s8_rect(d, x - 26, y + 8, 4, 20, c); /* legs, at a gallop */
    s8_rect(d, x - 12, y + 8, 4, 16, c);
    s8_rect(d, x + 10, y + 8, 4, 18, c);
    s8_rect(d, x + 22, y + 8, 4, 14, c);
    s8_triangle(d, x - 6, y - 8, x + 8, y - 8, x, y - 40, c); /* the rider, hunched */
    s8_disc(d, x - 2, y - 42, 6, c);
}

static void draw_mara_rider(surface8 *d, int x, int y) { draw_mara_rider_in(d, x, y, C_INK); }

/* The finale's three gifts: on the ground, in a player's hands, or by him in a wrong gift's scene */
/* The feast on the top (KULLE_DANCE): the maypole in the middle, Näcken playing on his stone,
   Bergtrollet stamping every other beat, and Tomten, Skogsrået and two lyktgubbar dancing round
   the pole (kulle_guest), those behind it drawn before it (front 0) and the rest after (1). */
static void draw_feast(surface8 *d, const game_state *s, int front)
{
    static const int RING[4][2] = { { ART_TOMTE_WALK0, 4 }, { ART_RADE_SING0, 4 }, { ART_LYKTGUBBE2, 1 }, { ART_LYKTGUBBE0, 1 } };
    int i, beat = s->tick / (2 * MUSIC_STEPS_PER_ROW), gy = s->ground_y;
    if (!s->kulle.on || s->kulle.phase != KULLE_DANCE) return;
    if (!front) {
        int32_t x, dir, fr;
        sprite(d, ART_MAYPOLE, sx(FX(KULLE_POLE_X)), sy(FX(gy)), 0);
        if (kulle_guest(s, GUEST_NACK, &x, &dir, &fr)) {
            sprite(d, ART_NACK_STONE, sx(FX(x)), sy(FX(gy - 66)), dir > 0);
            sprite(d, ART_NACK_GIVEN0 + (s->tick * 978 / 10000) % 4, sx(FX(x)), sy(FX(gy - 66)), dir > 0);
        }
        if (kulle_guest(s, GUEST_TROLL, &x, &dir, &fr))
            sprite(d, s->kulle.t >= KULLE_GUESTS_IN && beat % 2 ? ART_TROLL_STOMP : ART_TROLL_STAND, sx(FX(x)), sy(FX(gy)), dir > 0);
    }
    for (i = 0; i < 4; i++) {
        int32_t x, dir, fr, y = gy - (i >= GUEST_LYKT0 ? 40 : 0);
        if (!kulle_guest(s, i, &x, &dir, &fr) || fr != front) continue;
        y -= (s->tick / 4 + i * 3) % 8 < 4 ? (s->tick / 4 + i * 3) % 4 * 2 : (4 - (s->tick / 4 + i * 3) % 4) * 2; /* a hop */
        sprite(d, RING[i][0] + (RING[i][1] > 1 ? (s->tick * 153 / 1000) % RING[i][1] : 0), sx(FX(x)), sy(FX(y)), dir > 0);
    }
}

static void draw_gifts(surface8 *d, const game_state *s)
{
    const kulle_t *k = &s->kulle;
    int g;
    if (k->phase < KULLE_SAD || k->phase == KULLE_DANCE) return; /* put away for the feast */
    for (g = 0; g < KULLE_GIFTS; g++) {
        fx x = k->gift_x[g], y = FX(s->ground_y);
        if (k->given == g && k->phase >= KULLE_MELODY) continue; /* in his hands: the tune is being played */
        if (k->gift_holder[g] >= 0) {
            const body_t *b = &s->players[k->gift_holder[g]].b;
            x = b->x + b->dir * FX(14);
            y = b->y - FX(b->type == CHAR_LASSE ? 62 : b->type == CHAR_STINA ? 34 : 42);
        }
        sprite(d, ART_GIFT0 + g, sx(x), sy(y), 0);
    }
}

static void draw_dawn_edge(surface8 *d, const game_state *s)
{
    int w, y0 = sy(FX(VIEW_TOP)), h = SCREEN_H - y0, k;
    if (!s->scroll || !s->chase.running || s->moss.ending) return;
    w = sx(game_seen_left(s) + FX(DAWN_EDGE));
    if (w < 2) return;
    s8_dither_rect(d, 0, y0, w, h, C_GOLD);
    for (k = 0; k < 4; k++) { /* thinning lines of light beyond the band */
        int x = w + 3 + k * 5 + (int)((s->tick >> 2) + (uint32_t)k) % 2;
        s8_dither_rect(d, x, y0 + (k & 1), 1, h - (k & 1), C_GOLD);
    }
}

static void draw_hud_message(scene_t *sc, const game_state *s, surface8 *d)
{
    string_id m = game_hud_message_help(s, !sc->menu || !sc->menu->help_off);
    char text[256];
    int y;
    if ((int)m != sc->tip_id) { /* each tip's first showing in this level: a long one goes 12 s after it, also when it comes back */
        int k, at = -1;
        if (sc->tips_level != sc->level) sc->tips_level = sc->level, sc->tips_n = 0;
        for (k = 0; k < sc->tips_n; k++)
            if (sc->tips_id[k] == (int)m) at = k;
        if (at < 0 && sc->tips_n < 8) at = sc->tips_n++, sc->tips_id[at] = (int)m, sc->tips_ms[at] = sc->clock_ms;
        sc->tip_id = (int)m;
        sc->tip_ms = at >= 0 ? sc->tips_ms[at] : sc->clock_ms;
    }
    if (m == STR_NONE) return;
    if (sc->menu) menu_expand_keys(sc->menu, str_get(m), text, (int)sizeof text);
    else snprintf(text, sizeof text, "%s", str_get(m));
    /* a long tip goes after 12 s: it has been read, and the play under it is seen again */
    if (strlen(text) > 40 && sc->clock_ms - sc->tip_ms > 12000) return;
    /* under the medallion's wreath, and under the level's name while it shows */
    y = sc->name_level == sc->level && sc->clock_ms - sc->name_ms < 3000 ? 78 : 62;
    if (s8_text_width(&FONT_MAIN, text) > SCREEN_W - 24) {
        /* too wide for the screen (Skogen's long tips): two lines, split at the space nearest
           the middle */
        int n = (int)strlen(text), k, best = -1;
        for (k = 1; k < n - 1; k++)
            if (text[k] == ' ' && (best < 0 || abs(k - n / 2) < abs(best - n / 2))) best = k;
        if (best > 0) {
            text[best] = 0;
            s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, y, text, C_CREAM, C_INK);
            s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, y + FONT_MAIN.line_height, text + best + 1, C_CREAM, C_INK);
            return;
        }
    }
    s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, y, text, C_CREAM, C_INK);
}

/* "Bana 3-2" under the medallion for three seconds as a level starts, and behind the pause
   menu. It returns whether it shows, so Tomten's tip can step down under it. */
static int level_name_shows(scene_t *sc, int overlay)
{
    if (sc->level < 0 || sc->level >= LEVEL_COUNT) return 0; /* a bonus level has no number */
    if (sc->level != sc->name_level) {
        sc->name_level = sc->level;
        sc->name_ms = sc->clock_ms;
    }
    return overlay == OVERLAY_PAUSE || sc->clock_ms - sc->name_ms < 3000;
}

static void draw_level_name(scene_t *sc, surface8 *d, int overlay)
{
    char name[8], buf[24];
    if (!level_name_shows(sc, overlay)) return;
    campaign_level_name(sc->level, name);
    snprintf(buf, sizeof buf, "%s %s", str_get(STR_LEVEL), name);
    s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, 58, buf, C_CREAM, C_INK);
    if (sc->wreath) { /* all flowers and all sounds once found here: a little wreath after the name */
        static const int8_t DX[8] = { 0, 5, 7, 5, 0, -5, -7, -5 }, DY[8] = { -7, -5, 0, 5, 7, 5, 0, -5 };
        int cx = SCREEN_W / 2 + s8_text_width(&FONT_MAIN, buf) / 2 + 16, cy = 66, k;
        for (k = 0; k < 8; k++) s8_disc(d, cx + DX[k], cy + DY[k], 3, k & 1 ? COL[K_LEAF] : k & 2 ? C_RED : C_GOLD);
    }
}

static int wrapped_text(surface8 *d, const font_t *f, int x, int y, int w, const char *p, uint8_t c);

/* The title and pause menus (menu.h), on a page over the dimmed picture. */
static void menu_row(surface8 *d, const font_t *f, int cx, int y, int w, const char *label, int chosen)
{
    if (chosen) s8_round_rect(d, cx - w / 2, y - 3, w, 22, 8, C_GOLD);
    s8_text_centered(d, f, cx, y, label, C_DARK, C_DARK);
}

/* ---- the book (MENU_BOOK): "Innan natten börjar", Tomten's questions filled in as the story ---- */

/* Words of `p` flowing on from (*x, *y) inside [x0, x0 + w): drawn only if `draw`. */
static void flow(surface8 *d, const font_t *f, int x0, int w, int *x, int *y, const char *p, uint8_t c, int draw)
{
    char word[96];
    int space = s8_text_width(f, " ");
    while (*p) {
        size_t n = 0;
        int ww;
        while (*p == ' ') p++;
        if (!*p) break;
        while (*p && *p != ' ' && n + 1 < sizeof word) word[n++] = *p++;
        word[n] = 0;
        ww = s8_text_width(f, word);
        if (*x > x0 && *x + ww > x0 + w) {
            *x = x0;
            *y += f->line_height;
        }
        if (draw) s8_text(d, f, *x, *y, word, c);
        *x += ww + space;
    }
}

/* One row of the story: its beginning, then the word chosen (with ← → when it is the row chosen).
   Returns the y under it. */
static int book_row(surface8 *d, const menu_t *m, int item, int chosen, int x0, int w, int y0, int draw)
{
    const font_t *f = &FONT_MAIN;
    char pre[160], word[200];
    int x = x0, y = y0, post = menu_book_post(m, item);
    menu_book_pre(m, item, pre, (int)sizeof pre);
    if (chosen) snprintf(word, sizeof word, "\xE2\x86\x90 %s \xE2\x86\x92", menu_label(m, item));
    else snprintf(word, sizeof word, "%s", menu_label(m, item));
    flow(d, f, x0, w, &x, &y, pre, C_DARK, draw);
    flow(d, f, x0, w, &x, &y, word, chosen ? C_RED : C_TEAL, draw);
    if (post != STR_NONE) flow(d, f, x0, w, &x, &y, str_get((string_id)post), C_DARK, draw);
    return y + f->line_height;
}

/* A figure of the pair as a picture (feet at x, y); `pale`: the one the computer or the friend plays. */
static void book_figure(surface8 *d, int32_t type, int x, int y, int flip, int pale)
{
    static const int idle[3] = { ART_LASSE_IDLE0, ART_MAJKEN_IDLE0, ART_STINA_IDLE0 };
    int id = idle[type == CHAR_LASSE ? 0 : type == CHAR_STINA ? 2 : 1];
    const art_sprite *a = &ART_SPRITES[art_id(id)];
    sprite(d, id, x, y, flip);
    if (pale) s8_dither_rect(d, x - a->w, y - a->h - 4, 2 * a->w, a->h + 8, C_CREAM);
}

/* The picture beside the story: the two at the garden gate, as the answers have it. */
static void book_picture(surface8 *d, const menu_t *m, int x0, int y0, int w, int h)
{
    int pair = m->pair >= 0 && m->pair < PAIR_COUNT ? m->pair : 0;
    int gy = y0 + h - 30, k, me = m->book_me == 1;
    int32_t a = pair_figure(pair, 0), b = pair_figure(pair, 1);
    s8_round_rect(d, x0, y0, w, h, 12, COL[K_SKY]);
    for (k = 0; k < 14; k++) s8_disc(d, x0 + 12 + (int)((k * 37u) % (unsigned)(w - 24)), y0 + 14 + (int)((k * 53u) % 90u), 1, C_CREAM); /* stars */
    s8_disc(d, x0 + w - 34, y0 + 30, 14, COL[K_LAMP]); /* the moon */
    s8_round_rect(d, x0, gy, w, y0 + h - gy, 8, str_jul() ? COL[K_SNOW] : COL[K_LEAF_DARK]); /* grass, or snow */
    /* the gate: two posts and the slats */
    s8_rect(d, x0 + 14, gy - 70, 8, 72, COL[K_WOOD]);
    s8_rect(d, x0 + 54, gy - 70, 8, 72, COL[K_WOOD]);
    for (k = 0; k < 3; k++) s8_rect(d, x0 + 22, gy - 60 + k * 22, 32, 5, COL[K_WOOD_END]);
    if (m->book_how == BOOK_HOW_NET) { /* the friend far away, in a round window */
        int cx = x0 + w - 44, cy = y0 + 80;
        book_figure(d, me ? b : a, x0 + w / 2 - 4, gy + 4, 0, 0);
        s8_disc(d, cx, cy, 30, C_CREAM);
        s8_ring(d, cx, cy, 30, COL[K_WOOD]);
        {
            static const int idle[3] = { ART_LASSE_IDLE0, ART_MAJKEN_IDLE0, ART_STINA_IDLE0 };
            int32_t t = me ? a : b;
            int id = idle[t == CHAR_LASSE ? 0 : t == CHAR_STINA ? 2 : 1];
            const art_sprite *as = &ART_SPRITES[art_id(id)];
            s8_sprite_t sp;
            sp.w = as->w;
            sp.h = as->h;
            sp.ox = as->ox;
            sp.oy = as->oy;
            if (art_codes(as, &sp.data, &sp.rows) == 0) s8_sprite_scaled(d, &sp, cx, cy + 26, 1, 40);
        }
        return;
    }
    book_figure(d, a, x0 + w / 2 - 14, gy + 4, 0, m->book_how == BOOK_HOW_ONE && me);
    book_figure(d, b, x0 + w / 2 + 34, gy + 4, 1, m->book_how == BOOK_HOW_ONE && !me);
}

static void draw_book(surface8 *d, const menu_t *m)
{
    const font_t *f = &FONT_MAIN;
    const int px0 = 20, py0 = 12, pw = SCREEN_W - 40, ph = SCREEN_H - 24;
    const int tx = px0 + 28, tw = 380, picx = tx + tw + 14, picw = px0 + pw - 20 - picx;
    int y, i, sel = m->count ? m->items[m->sel] : MI_NONE, keys = menu_book_keys(m);
    s8_round_rect(d, px0, py0, pw, ph, 18, C_CREAM);
    s8_round_rect(d, px0 + 8, py0 + 8, pw - 16, 3, 1, C_GOLD);
    s8_round_rect(d, px0 + 8, py0 + ph - 11, pw - 16, 3, 1, C_GOLD);
    s8_text_centered(d, f, SCREEN_W / 2, py0 + 22, str_get(STR_BOOK_TITLE), C_RED, C_RED);
    /* in the Christmas time the first words are a row of their own (MI_JUL) */
    y = m->count && m->items[0] == MI_JUL ? py0 + 52 : wrapped_text(d, f, tx, py0 + 52, tw, str_get(STR_BOOK_INTRO), C_DARK) + 6;
    book_picture(d, m, picx, py0 + 52, picw, 236);
    for (i = 0; i < m->count; i++) {
        int item = m->items[i];
        if (item == MI_KEYS && i + 1 < m->count && m->items[i + 1] == MI_BOOK_TURN) { /* side by side */
            y += 8;
            menu_row(d, f, tx + tw / 4 - 6, y, 170, menu_label(m, item), i == m->sel);
            menu_row(d, f, tx + 3 * tw / 4 + 6, y, 170, menu_label(m, MI_BOOK_TURN), i + 1 == m->sel);
            y += 28;
            i++;
            continue;
        }
        if (item == MI_BOOK_TURN) {
            y += 8;
            menu_row(d, f, tx + tw / 2, y, 200, menu_label(m, item), i == m->sel);
            y += 28;
            continue;
        }
        if (i == m->sel) { /* a soft mark under the row chosen */
            int h = book_row(d, m, item, 1, tx, tw, y, 0) - y;
            s8_round_rect(d, tx - 8, y - 3, tw + 16, h + 4, 8, COL[K_LAMP]);
        }
        y = book_row(d, m, item, i == m->sel, tx, tw, y, 1) + 4;
    }
    /* Tomten's question for the row chosen, under the story */
    if (y < py0 + 300) y = py0 + 300;
    s8_round_rect(d, tx - 8, y + 6, pw - 2 * (tx - px0) + 16, 2, 1, C_GOLD);
    wrapped_text(d, f, tx, y + 18, pw - 2 * (tx - px0), str_get((string_id)menu_book_ask(m, sel)), C_RED);
    if (keys != STR_NONE) {
        char line[200];
        snprintf(line, sizeof line, "%s \xC2\xB7 %s", str_get(STR_BOOK_HELP), str_get((string_id)keys));
        s8_text_centered(d, &FONT_SMALL, SCREEN_W / 2, py0 + ph - 28, line, C_TEAL, C_TEAL);
    } else {
        s8_text_centered(d, &FONT_SMALL, SCREEN_W / 2, py0 + ph - 28, str_get(STR_BOOK_HELP), C_TEAL, C_TEAL);
    }
}

static void draw_menu(surface8 *d, const menu_t *m)
{
    const font_t *f = &FONT_MAIN;
    const int lh = 24, klh = 22;
    int w = m->screen == MENU_KEYS ? 600 : 440, x = (SCREEN_W - w) / 2, h, y, i = 0, body = 0, rows = m->count;
    string_id head = m->screen == MENU_PAUSE ? STR_MENU_PAUSE : m->screen == MENU_KEYS ? STR_MENU_KEYS : m->screen == MENU_NET ? STR_MENU_NET
                   : STR_TITLE;
    string_id note = m->screen == MENU_NET ? (m->net_msg ? (string_id)m->net_msg : STR_MENU_NET_MAC_HELP) : STR_NONE;
    s8_dither_rect(d, 0, 0, SCREEN_W, SCREEN_H, C_INK);
    if (m->screen == MENU_BOOK) {
        draw_book(d, m);
        return;
    }
    if (m->screen == MENU_KEYS) {
        /* the ten keys in two columns, then the moves in words */
        body = 6 * klh + 10 + 7 * f->line_height + 16;
        rows = m->count - 2 * KA_COUNT;
    }
    if (m->screen == MENU_ASK_NEW) body = 2 * f->line_height + 10;
    if (m->screen == MENU_PAUSE && m->rec_lines) { /* each line wrapped to the page: about its width over the page's */
        int k;
        for (k = 0, body = 8; k < m->rec_lines && k < 3; k++)
            body += (s8_text_width(&FONT_SMALL, m->rec[k]) / (w - 70) + 1) * FONT_SMALL.line_height + 2;
    }
    if (m->screen == MENU_NET) {
        w = 520;
        x = (SCREEN_W - w) / 2;
        body = 4 * f->line_height + 10;
    }
    h = 24 + 30 + body + rows * lh + 40;
    y = (SCREEN_H - h) / 2;
    s8_round_rect(d, x, y, w, h, 18, C_CREAM);
    s8_round_rect(d, x + 8, y + 8, w - 16, 3, 1, C_GOLD);
    s8_round_rect(d, x + 8, y + h - 11, w - 16, 3, 1, C_GOLD);
    y += 24;
    s8_text_centered(d, f, SCREEN_W / 2, y, str_get(head), C_RED, C_RED);
    y += 34;
    if (m->screen == MENU_KEYS) {
        /* the pair the texts follow: in a hunt the game's (over the network the host's), not this menu's */
        int col, top = y, cw = (w - 64) / 2, pair = str_pair() >= 0 && str_pair() <= PAIR_ALL ? str_pair() : m->pair;
        for (col = 0; col < 2; col++) {
            int cx = x + 32 + cw / 2 + col * cw, k;
            s8_text_centered(d, f, cx, top, str_get(fig_name(pair_figure(pair, col))), C_RED, C_RED);
            for (k = 0; k < KA_COUNT; k++) {
                int item = MI_BIND + col * KA_COUNT + k, at;
                for (at = 0; at < m->count && m->items[at] != item; at++) {}
                menu_row(d, f, cx, top + klh * (k + 1), cw - 16, menu_label(m, item), at == m->sel);
            }
        }
        y = top + 6 * klh + 10;
        y = wrapped_text(d, f, x + 24, y, w - 48, str_get(STR_KEYS_LASSE), C_DARK) + 2;
        y = wrapped_text(d, f, x + 24, y, w - 48, str_get(STR_KEYS_MAJKEN), C_DARK) + 2;
        y = wrapped_text(d, f, x + 24, y, w - 48, str_get(STR_MENU_SOLO_NOTE), C_DARK) + 2;
        wrapped_text(d, f, x + 24, y, w - 48, str_get(STR_MENU_SHELL_KEYS), C_TEAL);
        y = top + body;
        i = 2 * KA_COUNT;
    } else if (m->screen == MENU_ASK_NEW) {
        y = wrapped_text(d, f, x + 30, y, w - 60, str_get(STR_MENU_NEW_ASK), C_DARK) + 10;
    } else if (m->screen == MENU_PAUSE && m->rec_lines) { /* the level's flowers, the wreath, the boxes */
        int top = y, k;
        for (k = 0; k < m->rec_lines && k < 3; k++) y = wrapped_text(d, &FONT_SMALL, x + 30, y, w - 60, m->rec[k], C_TEAL) + 2;
        y = top + body;
    } else if (m->screen == MENU_NET) {
        int top = y;
        wrapped_text(d, f, x + 30, y, w - 60, str_get(note), C_DARK);
        y = top + body;
        if (m->net_invite[0]) { /* the code to give the other one, as a note pinned in the book */
            const char *code = m->net_invite;
            int cw = s8_text_width(f, code) + 40;
            s8_round_rect(d, x + w - cw - 14, y - 50, cw, 30, 4, COL[K_LAMP]);
            s8_disc(d, x + w - cw / 2 - 14, y - 50, 4, C_RED);
            s8_text_centered(d, f, x + w - cw / 2 - 14, y - 44, code, C_DARK, C_DARK);
        }
    }
    for (; i < m->count; i++, y += lh) menu_row(d, f, SCREEN_W / 2, y, w - 80, menu_label(m, m->items[i]), i == m->sel);
    if (m->screen == MENU_KEYS && m->key_msg)
        s8_text_centered(d, &FONT_SMALL, SCREEN_W / 2, y + 12, str_get((string_id)m->key_msg), C_RED, C_RED);
    else
        s8_text_centered(d, &FONT_SMALL, SCREEN_W / 2, y + 12, str_get(STR_MENU_HELP), C_TEAL, C_TEAL);
}

static void draw_splash(surface8 *d);
static void draw_end(surface8 *d, const menu_t *m);

static void draw_overlay(const scene_t *sc, surface8 *d, scene_overlay o)
{
    if (o == OVERLAY_NONE || !sc->menu || sc->menu->screen == MENU_CLOSED) return;
    if (sc->menu->screen == MENU_SPLASH) draw_splash(d);
    else if (sc->menu->screen == MENU_END) draw_end(d, sc->menu);
    else draw_menu(d, sc->menu);
}

static void draw_debug(scene_t *sc, const game_state *s, surface8 *d)
{
    char buf[128];
    fx lead = fx_max(s->players[0].b.x, s->players[1].b.x);
    int i;
    snprintf(buf, sizeof buf, "%d fps%s  steg %d  natt %d%%  Mosslurven %+d px  hash %08x", sc->fps,
             sc->low_detail ? " (låg detalj)" : "", (int)s->tick, (int)game_night_percent(s), (int)FX_INT(s->moss.b.x - lead),
             (unsigned)game_hash(s));
    s8_rect(d, 0, SCREEN_H - 18, SCREEN_W, 18, C_INK);
    s8_text(d, &FONT_MAIN, 4, SCREEN_H - 17, buf, C_CREAM);
    /* Mosslurven's zones: near (70) and far (300) */
    {
        int y = sy(FX(s->ground_y)) + 6;
        s8_hline(d, sx(s->moss.b.x - FX(MOSS_NEAR)), sx(s->moss.b.x + FX(MOSS_BEHIND)), y, C_RED);
        s8_hline(d, sx(s->moss.b.x - FX(MOSS_FAR)), sx(s->moss.b.x - FX(MOSS_NEAR)), y + 2, C_GOLD);
    }
    for (i = 0; i < s->player_count; i++) {
        const body_t *b = &s->players[i].b;
        snprintf(buf, sizeof buf, "%d px/s", (int)FX_INT(b->vx * STEPS_PER_SECOND));
        s8_text_centered(d, &FONT_MAIN, sx(b->x), sy(b->y) + 8, buf, C_CREAM, C_INK);
    }
}

void scene_draw(scene_t *sc, const game_state *s, surface8 *d, scene_overlay overlay)
{
    if (sc->jul != pal_jul) { /* the Christmas night came or went: the shell sets the colours anew */
        pal_jul = sc->jul;
        palette_serial++;
    }
    int i, frozen = 0, ms = sc->clock_ms - sc->drawn_ms;
    int top, band, f0, f1, hud, y, full;
    uint32_t sig;
    pose_flags f;
    watch_level_start(sc, s);
    sc->drawn_ms = sc->clock_ms;
    select_level(sc->level);
    bg_set(sc->level >= LEVEL_COUNT ? &RG->bonus : &RG->bg); /* a bonus level: the strawberry patch */
    cam_x = sc->view_on ? game_seen_left_of(sc->view_x) : game_seen_left(s);
    shake_dx = shake_dy = 0;
    if (sc->shake_ms > 0) {
        uint32_t h = hash32((uint32_t)sc->clock_ms);
        int amp = sc->shake_strength * sc->shake_ms / 330;
        if (amp > 0) {
            shake_dx = (int)(h % (uint32_t)(amp + 1)) - amp / 2;
            shake_dy = (int)((h >> 8) % (uint32_t)(amp + 1)) / 2 - amp / 4;
        }
    }
    s8_clip(d, 0, 0, d->w, d->h);
    if (s->ride) {
        draw_ride_frame(sc, s, d, overlay);
        return;
    }
    S8_STAT_KIND(0);
    /* the flat sky above the pictures: only the rows something covered last frame */
    top = sy(0) - shake_dy;
    band = top < 0 ? 0 : top > SCREEN_H ? SCREEN_H : top;
    full = sc->full || band != sc->band;
    memset(sc->changed, full, (size_t)band);
    memset(sc->changed + band, 1, (size_t)(SCREEN_H - band));
    sig = hud_signature(sc, s);
    if (sig != sc->hud_sig) {
        /* the GUI has no plaques under it: clear the sky behind it before it changes */
        int h = ART_SPRITES[ART_GUI].h < band ? ART_SPRITES[ART_GUI].h : band;
        memset(sc->touched, 1, (size_t)(h > 0 ? h : 0));
    }
    f0 = SCREEN_H;
    if (full) {
        f0 = 0;
        s8_rect(d, 0, 0, SCREEN_W, band, sky_top);
    } else {
        for (y = 0; y < band; y++) {
            if (!sc->touched[y]) continue;
            for (f1 = y; f1 < band && sc->touched[f1]; f1++) sc->changed[f1] = 1;
            s8_rect(d, 0, y, SCREEN_W, f1 - y, sky_top);
            if (y < f0) f0 = y;
            y = f1;
        }
    }
    memset(sc->touched, 0, sizeof sc->touched);
    s8_touch_reset(d);
    d->touched = sc->touched;
    draw_background(d, sc->low_detail);
    S8_STAT_KIND(2);
    draw_berget_back(d, s);
    draw_level(d, s);
    draw_hinder(d, s);
    draw_jul_ground(sc, d, s);
    draw_lilies(d, s);
    S8_STAT_KIND(3);
    draw_nack(d, s);
    draw_tomte(d, s);
    draw_rade(d, s);
    draw_troll(d, s);
    draw_seeds(sc, d, s);
    draw_lanterns(sc, d, s);
    draw_secret(sc, d, s);
    draw_pointing(sc, d, s);
    draw_night_air(sc, d, s);
    draw_jul_snow(sc, d, s);
    draw_ring(sc, d, s);
    draw_wreaths(d, s);
    draw_items(d, s);
    draw_holes(d, s);
    for (i = 0; i < MAX_CREATURES; i++)
        if (s->creatures[i].active) {
            creature_t e = s->creatures[i];
            draw_creature(d, &e, frozen);
            if ((e.x += bonus_ghost(s, e.x)) != s->creatures[i].x) draw_creature(d, &e, frozen);
        }

    memset(&f, 0, sizeof f);
    f.scared = s->moss.scare > 0;
    f.flee = s->moss.slip;
    f.hide = s->moss.hide;
    f.sink = s->moss.sink;
    f.sit = s->kulle.on && s->kulle.phase >= KULLE_SIT && s->kulle.phase <= KULLE_MELODY;
    if (s->kulle.on) {
        const kulle_t *k = &s->kulle;
        if (k->phase == KULLE_SAD || (k->phase == KULLE_WRONG && k->t > TICKS(2400))) f.finale = 1;
        else if (k->phase == KULLE_WRONG) f.finale = k->given == GIFT_BOUQUET ? 2 : 3;
        else if (k->phase == KULLE_GIVE) f.finale = 4;
        else if (k->phase == KULLE_DANCE) f.finale = 5;
        draw_gifts(d, s);
        draw_feast(d, s, 0);
        draw_feast(d, s, 1);
    }
    f.attack = s->chase.pose; /* the chase: throwing moss back */
    f.dream = s->dream;
    if (s->moss.b.ground && s->moss.b.vx == 0 && !f.scared && !f.flee && !f.hide && !f.sink && !f.sit && !f.finale && !f.attack) {
        int t;
        sc->moss_still_ms += ms;
        t = sc->moss_still_ms % 7000;
        if (sc->moss_still_ms > 1000 && t >= 1000 && t < 2800) f.mood = MOOD_TEASE;
        else if (sc->moss_still_ms > 1000 && t >= 4000 && t < 5600) f.mood = MOOD_LAUGH;
    } else sc->moss_still_ms = 0;
    if (s->dream) draw_dream(d); /* behind those who are hunted */
    if (!s->moss.escaped) draw_character(sc, d, &s->moss.b, f, ms);
    draw_tit(sc, d, &s->moss, sc->menu && sc->menu->help_off ? 0 : &s->helper, s->kulle.on && s->kulle.phase <= KULLE_PEEK ? kulle_pile_x(s->kulle.pile) : -1, ms);
    memset(&f, 0, sizeof f);
    for (i = s->player_count - 1; i >= 0; i--) {
        const player_t *p = &s->players[i];
        f.pound = p->pound;
        f.slide = p->slide > 0;
        f.crawl = p->crawl;
        f.attack = p->attack;
        f.blow = p->blow > 0;
        f.hurt = p->hurt;
        f.scared = 0;
        f.riding = p->horse ? 2 : p->riding;
        f.hang = p->b.glide > 0 || (p->seed > 0 && !p->riding && !p->horse);
        f.seated = player_sits(s, i);
        f.mood = kid_mood(sc, s, i);
        if (p->resting || p->burrow) continue; /* catching its breath, or down a burrow: out of the picture */
        if (p->horse) { /* astride: the legs go behind the horse */
            body_t b = p->b;
            b.y += FX(HORSE_SIT_DY);
            draw_character(sc, d, &b, f, ms);
        } else {
            body_t b = p->b;
            if (p->stuck > 0) b.y += FX(HOLE_DEPTH); /* down in the badger's hole */
            draw_character(sc, d, &b, f, ms);
            if ((b.x += bonus_ghost(s, b.x)) != p->b.x) draw_character(sc, d, &b, f, ms); /* round the loop */
        }
        draw_carried_seed(sc, d, p, i);
        if (p->bubble) { /* floating back from outside the picture */
            int bx = sx(p->b.x), by = sy(p->b.y - FX(38)), r = wscale(46);
            s8_ring(d, bx, by, r, C_CREAM);
            s8_ring(d, bx, by, r - 1, C_CREAM);
            s8_disc(d, bx - r / 3, by - r / 2, 3, C_CREAM);
        }
    }
    draw_bushes(d, s);
    draw_hand_lantern(sc, d, s);
    draw_berget(sc, d, s);
    draw_horse(sc, d, &s->horse); /* in front of its rider */
    draw_hinder_front(d, s);
    draw_water_front(d, s);
    S8_STAT_KIND(4);
    draw_foreground(d);
    draw_darkness(sc, d, s);
    draw_dawn_edge(d, s);
    draw_mara(d, s);
    S8_STAT_KIND(5);
    draw_effects(sc, d);
    draw_texts(sc, s, d);
    draw_dream_veil(sc, d, s);
    S8_STAT_KIND(6);
    hud = !sc->clean && (full || sig != sc->hud_sig || f0 < ART_SPRITES[ART_GUI].h || band < ART_SPRITES[ART_GUI].h);
    if (hud) {
        /* the plaques cover their own rows the same way every frame: not counted as drawn over */
        d->touched = 0;
        draw_plaques(sc, s, d);
        d->touched = sc->touched;
    }
    if (!sc->clean) {
        draw_level_name(sc, d, overlay);
        draw_hud_message(sc, s, d);
        if (sc->net_line[0]) s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, 104, sc->net_line, C_CREAM, C_INK);
        draw_bonus_hud(d, s);
    }
    if (sc->debug) draw_debug(sc, s, d);
    draw_overlay(sc, d, overlay);

    d->touched = 0;
    if (hud) memset(sc->changed, 1, (size_t)ART_SPRITES[ART_GUI].h);
    for (y = 0; y < band; y++) sc->changed[y] |= sc->touched[y];
    sc->band = band;
    sc->hud_sig = sig;
    sc->full = 0;
    sc->page_shown = 0;
}

/* Draws utf8 text wrapped to width w; "\n" starts a new line. Returns the y below it. */
static int wrapped_text(surface8 *d, const font_t *f, int x, int y, int w, const char *p, uint8_t c)
{
    char line[256] = "", word[128];
    size_t ln = 0;
    while (*p) {
        size_t wn = 0;
        while (*p == ' ') p++;
        while (*p && *p != ' ' && *p != '\n' && wn + 1 < sizeof word) word[wn++] = *p++;
        word[wn] = 0;
        if (wn) {
            char test[256];
            snprintf(test, sizeof test, "%s%s%s", line, ln ? " " : "", word);
            if (ln && s8_text_width(f, test) > w) {
                s8_text(d, f, x, y, line, c);
                y += f->line_height;
                snprintf(line, sizeof line, "%s", word);
            } else {
                snprintf(line, sizeof line, "%s", test);
            }
            ln = strlen(line);
        }
        if (*p == '\n') {
            if (ln) s8_text(d, f, x, y, line, c);
            y += f->line_height;
            line[0] = 0;
            ln = 0;
            p++;
        }
        if (ln == 0) line[0] = 0;
    }
    if (ln) {
        s8_text(d, f, x, y, line, c);
        y += f->line_height;
    }
    return y;
}

/* The picture of each story page (campaign.h story_page), drawn in the game's style from its own
   figures (platform/web/index.html pageArt): a region's own, but for the dawn's. */
/* (as each pair draws it: Lasse + Majken, Lasse + Stina, Majken + Stina; str_pair says which. The
   trio has Lasse's and Majken's here: SDL spends no time on its pictures) */
#define PAGE_ART_PAIRS 3
static const int16_t PAGE_ART_PAIR[PAGE_ART_PAIRS][PAGE_COUNT] = {
    {
        ART_PAGE0, ART_PAGE1, ART_PAGE2, ART_PAGE3, ART_PAGE4, ART_PAGE5, ART_PAGE6, ART_PAGE7, ART_PAGE8,
        ART_PAGE9, ART_PAGE10, ART_PAGE11, ART_PAGE12, ART_PAGE13, ART_PAGE14, ART_PAGE15, ART_PAGE16, ART_PAGE17,
        ART_PAGE18, ART_PAGE19, ART_PAGE20, ART_PAGE21, ART_PAGE22, ART_PAGE23, ART_PAGE24, ART_PAGE25, ART_PAGE26,
        ART_PAGE27, ART_PAGE28, ART_PAGE29, ART_PAGE30, ART_PAGE31, ART_PAGE32, ART_PAGE33, ART_PAGE34,
        ART_PAGE35,
        ART_PAGE2, /* PAGE_MATCHES_OUT: the dawn's picture (SDL only; the Mac has no brave setting) */
    },
    {
        ART_PAGE0_P1, ART_PAGE1_P1, ART_PAGE2_P1, ART_PAGE3_P1, ART_PAGE4_P1, ART_PAGE5_P1, ART_PAGE6_P1, ART_PAGE7_P1, ART_PAGE8_P1,
        ART_PAGE9_P1, ART_PAGE10_P1, ART_PAGE11_P1, ART_PAGE12_P1, ART_PAGE13_P1, ART_PAGE14_P1, ART_PAGE15_P1, ART_PAGE16_P1, ART_PAGE17_P1,
        ART_PAGE18_P1, ART_PAGE19_P1, ART_PAGE20_P1, ART_PAGE21_P1, ART_PAGE22_P1, ART_PAGE23_P1, ART_PAGE24_P1, ART_PAGE25_P1, ART_PAGE26_P1,
        ART_PAGE27_P1, ART_PAGE28_P1, ART_PAGE29_P1, ART_PAGE30_P1, ART_PAGE31_P1, ART_PAGE32_P1, ART_PAGE33_P1, ART_PAGE34_P1,
        ART_PAGE35_P1,
        ART_PAGE2_P1, /* PAGE_MATCHES_OUT: the dawn's picture (SDL only; the Mac has no brave setting) */
    },
    {
        ART_PAGE0_P2, ART_PAGE1_P2, ART_PAGE2_P2, ART_PAGE3_P2, ART_PAGE4_P2, ART_PAGE5_P2, ART_PAGE6_P2, ART_PAGE7_P2, ART_PAGE8_P2,
        ART_PAGE9_P2, ART_PAGE10_P2, ART_PAGE11_P2, ART_PAGE12_P2, ART_PAGE13_P2, ART_PAGE14_P2, ART_PAGE15_P2, ART_PAGE16_P2, ART_PAGE17_P2,
        ART_PAGE18_P2, ART_PAGE19_P2, ART_PAGE20_P2, ART_PAGE21_P2, ART_PAGE22_P2, ART_PAGE23_P2, ART_PAGE24_P2, ART_PAGE25_P2, ART_PAGE26_P2,
        ART_PAGE27_P2, ART_PAGE28_P2, ART_PAGE29_P2, ART_PAGE30_P2, ART_PAGE31_P2, ART_PAGE32_P2, ART_PAGE33_P2, ART_PAGE34_P2,
        ART_PAGE35_P2,
        ART_PAGE2_P2, /* PAGE_MATCHES_OUT: the dawn's picture (SDL only; the Mac has no brave setting) */
    },
};
#define PAGE_ART(page) PAGE_ART_PAIR[str_pair() < PAGE_ART_PAIRS ? str_pair() : 0][page]
#define PAGE_ART_W 480
#define PAGE_ART_H 150

/* A story page's picture in a cream frame, its top left at (x, y). */
static void framed_art(surface8 *d, int page, int x, int y)
{
    const uint8_t *data;
    const uint32_t *rows;
    if (art_codes(&ART_SPRITES[art_id(PAGE_ART(page))], &data, &rows) != 0) return; /* its region is not at hand */
    s8_round_rect(d, x - 8, y - 8, PAGE_ART_W + 16, PAGE_ART_H + 16, 10, C_CREAM);
    s8_round_rect(d, x - 3, y - 3, PAGE_ART_W + 6, PAGE_ART_H + 6, 4, C_GOLD);
    sprite(d, PAGE_ART(page), x, y, 0);
}

/* A small cream plaque with one line on it, centred on cx. */
static void plaque(surface8 *d, int cx, int y, const char *text, uint8_t c)
{
    int w = s8_text_width(&FONT_MAIN, text) + 40;
    s8_round_rect(d, cx - w / 2, y - 6, w, FONT_MAIN.line_height + 12, 10, C_CREAM);
    s8_text_centered(d, &FONT_MAIN, cx, y, text, c, c);
}

/* The name as big as it fits, cream on ink, with a gold line under it. Returns the y under it. */
static int big_name(surface8 *d, int y, const char *name, uint8_t c, uint8_t outline)
{
    int w = s8_text_width(&FONT_MAIN, name), k = w > 0 ? (SCREEN_W - 60) / w : 3;
    if (k > 3) k = 3;
    if (k < 1) k = 1;
    s8_text_big_centered(d, &FONT_MAIN, SCREEN_W / 2, y, k, k, name, c, outline);
    y += FONT_MAIN.line_height * k + 4;
    s8_round_rect(d, SCREEN_W / 2 - 150, y, 300, 4, 2, C_GOLD);
    return y + 14;
}

/* The title screen (menu.h MENU_SPLASH), over the play: the name and what to do. */
static void draw_splash(surface8 *d)
{
    int y = big_name(d, 34, str_get(STR_TITLE), C_CREAM, C_INK);
    s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, y, str_get(STR_SPLASH_SUB), C_CREAM, C_INK);
    plaque(d, SCREEN_W / 2, SCREEN_H - 40, str_get(STR_SPLASH_PRESS), C_TEAL);
}

/* world units to screen pixels, for the close-up (in units from the seen part's corner) */
static int vs(int units) { return units * VIEW_SCALE_NUM / VIEW_SCALE_DEN; }

/* Mosslurven teasing the camera (titleshow.h), over the region's picture. */
static void draw_title_show(scene_t *sc, surface8 *d)
{
    title_show_t t;
    int ms = sc->clock_ms - sc->drawn_ms;
    const fx base = FX(1125) - FX(287) / 2; /* the camera at rest: the cottage across the water in the middle */
    if (ms < 0 || ms > 250) ms = 0;
    sc->title_sfx_n = ms > 0 ? title_show_sounds(sc->drawn_ms, sc->clock_ms, sc->title_sfx, 4) : 0;
    sc->drawn_ms = sc->clock_ms;
    title_show(sc->clock_ms, &t);
    /* a knock shakes the picture */
    if (t.knock_ms >= 0 && t.knock_ms < 160) shake_dx = (t.knock_ms / 40 % 2) ? 3 : -3;
    cam_x = base + FX(t.cam) + FX(287) / 2 + FX(shake_dx);
    s8_rect(d, 0, 0, SCREEN_W, SCREEN_H, sky_top);
    draw_background(d, sc->low_detail);
    if (t.big) {
        const art_sprite *a;
        s8_sprite_t sp;
        int id = ART_MOSS_IDLE0 + (sc->clock_ms % 2618) * 4 / 2618;
        a = &ART_SPRITES[id];
        sp.w = a->w;
        sp.h = a->h;
        sp.ox = a->ox;
        sp.oy = a->oy;
        if (art_codes(a, &sp.data, &sp.rows) == 0) s8_sprite_scaled(d, &sp, vs(t.x) + shake_dx, vs(t.y), t.dir < 0, t.big);
    } else if (t.pose != TS_GONE) {
        body_t b;
        pose_flags f;
        memset(&b, 0, sizeof b);
        memset(&f, 0, sizeof f);
        b.type = CHAR_MOSS;
        b.x = base + FX(t.x);
        b.y = FX(t.y);
        b.vx = FX(t.vx) / STEPS_PER_SECOND;
        b.vy = FX(t.vy);
        b.dir = t.dir;
        b.ground = t.pose != TS_JUMP;
        if (t.pose == TS_FLEE) f.flee = 1;
        if (t.pose == TS_HIDE) f.hide = t.k >= 1000 ? MOSS_HIDE_IN : 1 + t.k * (MOSS_HIDE_IN - 1) / 1000;
        if (t.pose == TS_DANCE) f.finale = 5;
        draw_character(sc, d, &b, f, ms);
    }
    /* where the knuckles hit: rings on the glass, and the word */
    if (t.knocks && t.knock_ms < 900) {
        int x = vs(t.knock_x), y = vs(t.knock_y), r = 6 + t.knock_ms / 30;
        s8_ring(d, x, y, r, C_CREAM);
        if (r > 10) s8_ring(d, x, y, r - 6, C_INK);
        if (t.knock_ms < 600) s8_text_centered(d, &FONT_MAIN, x, y - 40 - t.knock_ms / 30, str_get(STR_TITLE_KNOCK), C_CREAM, C_INK);
    }
    shake_dx = 0;
}

/* The end screen (MENU_END): the feast, what came home, and thanks. */
static void draw_end(surface8 *d, const menu_t *m)
{
    char buf[80];
    int y;
    s8_dither_rect(d, 0, 0, SCREEN_W, SCREEN_H, C_INK);
    y = big_name(d, 30, str_get(STR_END_TITLE), C_RED, C_CREAM);
    framed_art(d, PAGE_END, (SCREEN_W - PAGE_ART_W) / 2, y + 8);
    y += 8 + PAGE_ART_H + 24;
    {   /* the words on a dark plate of their own, not on the checkered feast behind */
        int lines = 2 + (m->end_voices > 0), h = lines * (FONT_MAIN.line_height + 4) + 6 + 12;
        s8_rect(d, SCREEN_W / 2 - 160, y - 8, 320, h, C_INK);
        s8_frame(d, SCREEN_W / 2 - 160, y - 8, 320, h, C_GOLD);
    }
    snprintf(buf, sizeof buf, "%s%d", str_get(STR_END_SOUNDS), m->end_sounds);
    s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, y, buf, C_CREAM, C_INK);
    y += FONT_MAIN.line_height + 4;
    if (m->end_voices > 0) {
        snprintf(buf, sizeof buf, "%s%d", str_get(STR_END_VOICES), m->end_voices);
        s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, y, buf, C_CREAM, C_INK);
        y += FONT_MAIN.line_height + 4;
    }
    s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, y + 10, str_get(STR_END_THANKS), C_GOLD, C_INK);
    plaque(d, SCREEN_W / 2, SCREEN_H - 50, str_get(STR_SPLASH_PRESS), C_TEAL);
}

void scene_draw_page(scene_t *sc, surface8 *d, int page, scene_overlay overlay)
{
    if (sc->jul != pal_jul) { /* (as in scene_draw) */
        pal_jul = sc->jul;
        palette_serial++;
    }
    /* nearly the whole screen: the text above, the picture under it */
    const int px0 = 20, py0 = 12, pw = SCREEN_W - 40, ph = SCREEN_H - 24;
    /* after a level, the flowers it still had go under the picture, which moves up to make room */
    const int note_lines = sc->page_note[0] ? s8_text_width(&FONT_SMALL, sc->page_note) / (pw - 80) + 1 : 0;
    const int art_y = py0 + ph - 40 - PAGE_ART_H - note_lines * FONT_SMALL.line_height;
    int text_end;
    /* the menu's signature whole, beside it: packed into the same word it would lose bits */
    uint32_t shown = (uint32_t)(page + 2) | (uint32_t)overlay << 8 | (sc->page_note[0] ? 0x80u : 0) | (sc->page_more ? 0x40u : 0);
    uint32_t sig = sc->menu && overlay ? menu_sig(sc->menu) : 0;
    int playing = page < 0 && overlay && sc->menu && sc->menu->screen == MENU_SPLASH; /* the title's play moves */
    if (sc->page_shown == shown && sc->page_menu_sig == sig && !playing) {
        memset(sc->changed, 0, sizeof sc->changed);
        return;
    }
    select_level(sc->level); /* behind the title: scene_title_level's, which the shell gave */
    /* the title's moonlit farm by Tjärnen, or the end's sunrise over it from Kullen */
    bg_set(page >= 0 ? &RG->bg : sc->menu && sc->menu->screen == MENU_END ? &RG->end : &RG->title);
    s8_clip(d, 0, 0, d->w, d->h);
    d->touched = 0;
    /* the picture: the forest of the region, still, as on a page in a book */
    /* the title: the cottage across the water in the middle (layer 1 at 0.16: 1125 * 0.16 = 180) */
    cam_x = FX(page < 0 ? 1125 : 300 + page * 900);
    shake_dx = shake_dy = 0;
    if (playing) {
        draw_title_show(sc, d);
        goto done;
    }
    s8_rect(d, 0, 0, SCREEN_W, SCREEN_H, sky_top);
    draw_background(d, sc->low_detail);
    if (page < 0) goto done; /* just the picture, behind the title */
    s8_round_rect(d, px0, py0, pw, ph, 18, C_CREAM);
    s8_round_rect(d, px0 + 8, py0 + 8, pw - 16, 3, 1, C_GOLD);
    s8_round_rect(d, px0 + 8, py0 + ph - 11, pw - 16, 3, 1, C_GOLD);
    s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, py0 + 26, str_get(campaign_page_title(page)), C_RED, C_RED);
    text_end = wrapped_text(d, &FONT_MAIN, px0 + 36, py0 + 56, pw - 72, str_get(campaign_page_text(page)), C_DARK);
    if (page >= 0 && sc->page_more) /* the brave setting's sentence before Myren 4-1, as its own paragraph */
        text_end = wrapped_text(d, &FONT_MAIN, px0 + 36, text_end + FONT_MAIN.line_height / 2, pw - 72, str_get((string_id)sc->page_more), C_DARK);
    /* the picture, if the text leaves room for it (it is not drawn when its region is not in) */
    if (page < PAGE_COUNT && text_end <= art_y) sprite(d, PAGE_ART(page), (SCREEN_W - PAGE_ART_W) / 2, art_y, 0);
    if (note_lines == 1) /* between the picture and "turn the page", centred as on the web page */
        s8_text_centered(d, &FONT_SMALL, SCREEN_W / 2, art_y + PAGE_ART_H + 3, sc->page_note, C_RED, C_RED);
    else if (note_lines)
        wrapped_text(d, &FONT_SMALL, px0 + 40, art_y + PAGE_ART_H + 3, pw - 80, sc->page_note, C_RED);
    s8_text_centered(d, &FONT_SMALL, SCREEN_W / 2, py0 + ph - 26, str_get(STR_PAGE_NEXT), C_TEAL, C_TEAL);
done:
    draw_overlay(sc, d, overlay);
    memset(sc->changed, 1, sizeof sc->changed);
    sc->page_shown = shown;
    sc->page_menu_sig = sig;
    sc->full = 1; /* the next level frame starts from scratch */
}

void scene_follow_view(scene_t *sc, const game_state *s, int me, int snap)
{
    fx target = game_view_target(s, me);
    if (snap || !sc->view_on) sc->view_x = target;
    else sc->view_x += fx_mul(target - sc->view_x, CAMERA_FOLLOW);
    sc->view_on = s->split;
}

/* Placeholder drawing of Tjärnen 3-1 under the moon. See scene.h. */
#include <stdio.h>
#include <string.h>
#include "scene.h"

/* ---------------------------------------------------------------- palette */

enum {
    C_WHITE = 0,
    C_SKY0, C_SKY1, C_SKY2, C_SKY3, C_MOON, C_STAR,
    C_HILL, C_FAR, C_MID, C_NEAR, C_GROUND, C_GROUND_DARK, C_GRASS, C_MIST,
    C_LOG, C_LOG_DARK, C_LOG_END, C_MOSSY,
    C_SKIN, C_LASSE_SHIRT, C_LASSE_PANTS, C_LASSE_CAP, C_BEARD, C_BOOT,
    C_MAJKEN_DRESS, C_MAJKEN_RED, C_HAIR,
    C_MOSS_BODY, C_MOSS_DARK, C_MOSS_SKIN, C_MOSS_NOSE, C_MUSHROOM,
    C_VITTRA, C_VITTRA_DARK, C_FROG, C_CROW, C_BEAK,
    C_KEY, C_CONE, C_SEED, C_BELL, C_BRASS,
    C_BERRY, C_LEAF,
    C_F_PRASTKRAGE, C_F_RODKLOVER, C_F_BLAKLOCKA, C_F_MIDSOMMAR, C_F_HUMLE, C_F_KRAKVICKER, C_F_KARINGTAND,
    C_CREAM, C_RED, C_PINK, C_GREEN, C_BLUE, C_TEAL, C_GOLD, C_DARK, C_DALA_RED, C_DALA_BLUE, C_FACE,
    C_INK, C_FADED,
    C_BLACK = 255
};

static rgb8 PALETTE[256];

static void pal(int i, uint32_t hex)
{
    PALETTE[i].r = (uint8_t)(hex >> 16);
    PALETTE[i].g = (uint8_t)(hex >> 8);
    PALETTE[i].b = (uint8_t)hex;
}

static void build_palette(void)
{
    /* Colours from the prototype, the world ones darkened and cooled for "Månsken vid tjärnen". */
    pal(C_WHITE, 0xffffff);
    pal(C_SKY0, 0x0e1a36); pal(C_SKY1, 0x14244a); pal(C_SKY2, 0x1d3160); pal(C_SKY3, 0x2a4274);
    pal(C_MOON, 0xf4eedf); pal(C_STAR, 0xc8d2e8);
    pal(C_HILL, 0x2c3e5c); pal(C_FAR, 0x22334f); pal(C_MID, 0x1a2a42); pal(C_NEAR, 0x132036);
    pal(C_GROUND, 0x3e5a4a); pal(C_GROUND_DARK, 0x2f4a3e); pal(C_GRASS, 0x5f7f5e); pal(C_MIST, 0x8a9ab4);
    pal(C_LOG, 0x6e4a30); pal(C_LOG_DARK, 0x4a3020); pal(C_LOG_END, 0xb89068); pal(C_MOSSY, 0x5a7444);
    pal(C_SKIN, 0xd8ae90); pal(C_LASSE_SHIRT, 0x9a4236); pal(C_LASSE_PANTS, 0x405066); pal(C_LASSE_CAP, 0x3a6490);
    pal(C_BEARD, 0x7a4428); pal(C_BOOT, 0x5a3c24);
    pal(C_MAJKEN_DRESS, 0xd4b058); pal(C_MAJKEN_RED, 0xb84236); pal(C_HAIR, 0x8a603a);
    pal(C_MOSS_BODY, 0x7e9260); pal(C_MOSS_DARK, 0x5e7a40); pal(C_MOSS_SKIN, 0xb4a68c); pal(C_MOSS_NOSE, 0xb48c7e);
    pal(C_MUSHROOM, 0xb84034);
    pal(C_VITTRA, 0x6e7e94); pal(C_VITTRA_DARK, 0x4e5e74); pal(C_FROG, 0x638c44); pal(C_CROW, 0x26262c); pal(C_BEAK, 0xc9a24a);
    pal(C_KEY, 0xb4bcc8); pal(C_CONE, 0x8a5a32); pal(C_SEED, 0xf4eedf); pal(C_BELL, 0xc9a24a); pal(C_BRASS, 0xb07a44);
    pal(C_BERRY, 0xc4374a); pal(C_LEAF, 0x4f7d5a);
    pal(C_F_PRASTKRAGE, 0xf4f0e4); pal(C_F_RODKLOVER, 0xc8406a); pal(C_F_BLAKLOCKA, 0x5a6ad8);
    pal(C_F_MIDSOMMAR, 0x8a4ab0); pal(C_F_HUMLE, 0xd68a7a); pal(C_F_KRAKVICKER, 0x6a5ad0); pal(C_F_KARINGTAND, 0xf2c230);
    pal(C_CREAM, 0xf4ead0); pal(C_RED, 0xc4374a); pal(C_PINK, 0xe0788a); pal(C_GREEN, 0x4f7d5a); pal(C_BLUE, 0x2f5f7a);
    pal(C_TEAL, 0x4f8f9a); pal(C_GOLD, 0xe0b040); pal(C_DARK, 0x3a2a22); pal(C_DALA_RED, 0xd2492a); pal(C_DALA_BLUE, 0x1f5fa8);
    pal(C_FACE, 0xfbf3dc);
    pal(C_INK, 0x2a2420); pal(C_FADED, 0xc8bfa8);
    pal(C_BLACK, 0x000000);
}

const rgb8 *scene_palette(void)
{
    if (PALETTE[C_WHITE].r == 0) build_palette();
    return PALETTE;
}

static const uint8_t FLOWER_COLOUR[FLOWER_KINDS] = {
    C_F_PRASTKRAGE, C_F_RODKLOVER, C_F_BLAKLOCKA, C_F_MIDSOMMAR, C_F_HUMLE, C_F_KRAKVICKER, C_F_KARINGTAND
};

/* ---------------------------------------------------------------- presentation state */

void scene_init(scene_t *sc)
{
    memset(sc, 0, sizeof *sc);
    scene_palette();
}

static void add_text(scene_t *sc, const char *a, const char *b, fx x, fx y)
{
    int i, best = 0;
    for (i = 0; i < SCENE_MAX_TEXTS; i++) {
        if (sc->texts[i].ms <= 0) { best = i; break; }
        if (sc->texts[i].ms < sc->texts[best].ms) best = i;
    }
    snprintf(sc->texts[best].text, sizeof sc->texts[best].text, "%s%s", a, b);
    sc->texts[best].x = x;
    sc->texts[best].y = y;
    sc->texts[best].ms = 1600;
}

void scene_take_events(scene_t *sc, const game_state *s)
{
    int i;
    for (i = 0; i < s->event_count; i++) {
        const game_event *e = &s->events[i];
        switch (e->type) {
        case EV_TEXT:
            add_text(sc, str_get((string_id)e->id), e->arg ? str_get(STR_ALREADY_HAVE) : "", e->x, e->y);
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
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}

/* Sine for small animations: angle in 1/256 turns, result -amp..amp. */
static int wave(int32_t angle, int amp) { return (int)(((int64_t)fx_sin(FX(angle & 255)) * amp) >> FX_SHIFT); }

/* ---------------------------------------------------------------- background */

static void draw_pines(surface8 *d, int factor_pct, int period, int count, int base_y, int min_h, int max_h, uint8_t c, uint32_t seed)
{
    /* A repeating band of fir silhouettes that scrolls at factor_pct of the camera. */
    int scroll = (int)(((int64_t)cam_x * factor_pct / 100) >> FX_SHIFT);
    int k, rep;
    for (rep = -1; rep <= 1 + SCREEN_W / wscale(period); rep++) {
        for (k = 0; k < count; k++) {
            uint32_t h = hash32(seed + (uint32_t)k * 977u);
            int wx = (int)(h % (uint32_t)period) + rep * period;
            int x = wscale(wx - (scroll % period));
            int ht = wscale(min_h + (int)((h >> 12) % (uint32_t)(max_h - min_h)));
            int w = ht * 34 / 100, tiers = 4, t;
            if (x + w < 0 || x - w > SCREEN_W) continue;
            for (t = 0; t < tiers; t++) {
                int top = base_y - ht + ht * t * 2 / 9;
                int bot = base_y - ht / 8 - (ht * 7 / 8) * (tiers - 1 - t) / tiers;
                int ww = w * (4 + 6 * (t + 1)) / 40 * 4 / 3;
                s8_triangle(d, x, top, x - ww, bot, x + ww, bot, c);
            }
            s8_rect(d, x - 1, base_y - ht / 8, 3, ht / 8, c);
        }
    }
}

static void draw_background(surface8 *d, const game_state *s)
{
    int ground = sy(FX(s->ground_y));
    int y, i;
    /* sky in bands, darker at the top */
    for (y = 0; y < ground; y++) {
        uint8_t c = y < 90 ? C_SKY0 : y < 170 ? C_SKY1 : y < 240 ? C_SKY2 : C_SKY3;
        s8_hline(d, 0, SCREEN_W - 1, y, c);
    }
    /* stars and moon, almost fixed */
    {
        int scroll = (int)(((int64_t)cam_x * 8 / 100) >> FX_SHIFT);
        for (i = 0; i < 70; i++) {
            uint32_t h = hash32(1000u + (uint32_t)i);
            int x = (int)(h % 1800u) - wscale(scroll) % 1800;
            int yy = 50 + (int)((h >> 11) % 200u);
            if (x < 0) x += 1800;
            if (x < SCREEN_W) s8_rect(d, x, yy, 1 + (int)(h >> 30 == 0), 1, C_STAR);
        }
        s8_disc(d, 520 - wscale(scroll) % 1800, 110, 22, C_MOON);
    }
    draw_pines(d, 16, 1800, 26, ground - 50, 120, 200, C_HILL, 11u);
    draw_pines(d, 28, 1800, 34, ground - 30, 130, 220, C_FAR, 22u);
    draw_pines(d, 42, 1800, 30, ground - 10, 170, 270, C_MID, 33u);
    s8_dither_rect(d, 0, ground - 40, SCREEN_W, 14, C_MIST);
    draw_pines(d, 60, 1800, 22, ground + 4, 200, 300, C_NEAR, 44u);
}

static void draw_ground(surface8 *d, const game_state *s)
{
    int ground = sy(FX(s->ground_y));
    int x, first;
    s8_rect(d, 0, ground, SCREEN_W, SCREEN_H - ground, C_GROUND);
    s8_rect(d, 0, ground + 13, SCREEN_W, SCREEN_H - ground - 13, C_GROUND_DARK);
    s8_hline(d, 0, SCREEN_W - 1, ground, C_INK);
    /* grass tufts every 14 world units */
    first = FX_INT(cam_x) / 14 * 14 - 14;
    for (x = first; x < FX_INT(cam_x) + VIEW_W + 28; x += 14) {
        uint32_t h = hash32((uint32_t)x);
        int px = sx(FX(x));
        s8_line(d, px, ground, px + (int)(h % 3) - 1, ground - 3 - (int)((h >> 8) % 5), C_GRASS);
    }
    /* Mosslurven's hill at the end of the level */
    {
        int hx = sx(FX(s->level_length - 60)), hw = wscale(320), hh = wscale(130);
        s8_ellipse(d, hx + hw / 2, ground, hw / 2, hh, C_MOSSY);
        s8_ellipse(d, hx + hw / 2, ground, wscale(30), wscale(54), C_LOG_DARK);
        s8_hline(d, 0, SCREEN_W - 1, ground, C_INK);
    }
}

static void draw_platforms(surface8 *d, const game_state *s)
{
    int i;
    for (i = 0; i < s->platform_count; i++) {
        const platform_t *p = &s->platforms[i];
        int x = sx(FX(p->x)), y = sy(FX(p->y)), w = wscale(p->w), h = wscale(20);
        if (x + w < 0 || x > SCREEN_W) continue;
        s8_rect(d, x + 4, y, w - 4, h, C_INK);
        s8_rect(d, x + 5, y + 1, w - 6, h - 2, C_LOG);
        s8_hline(d, x + 7, x + w - 4, y + h - 4, C_LOG_DARK);
        s8_hline(d, x + w / 5, x + w / 2, y + 1, C_MOSSY);
        s8_ellipse(d, x + 5, y + h / 2, 5, h / 2, C_INK);
        s8_ellipse(d, x + 5, y + h / 2, 4, h / 2 - 1, C_LOG_END);
        s8_ring(d, x + 5, y + h / 2, 2, C_LOG_DARK);
    }
}

/* ---------------------------------------------------------------- characters */

typedef struct {
    int w, h; /* body size in world units, feet at the origin */
    uint8_t body, legs, head, boots;
    int stride;
} char_look;

static const char_look LOOKS[CHAR_COUNT] = {
    { 36, 124, C_LASSE_SHIRT, C_LASSE_PANTS, C_SKIN, C_BOOT, 34 },
    { 26, 84, C_MAJKEN_DRESS, C_SKIN, C_SKIN, C_MAJKEN_RED, 24 },
    { 64, 150, C_MOSS_BODY, C_MOSS_DARK, C_MOSS_SKIN, C_MOSS_DARK, 30 },
};

typedef struct {
    int pound, slide, attack, blow, hurt, scared;
} pose_flags;

static void draw_character(surface8 *d, const body_t *b, pose_flags f, int clock_ms)
{
    const char_look *lk = &LOOKS[b->type];
    int fx_ = sx(b->x), fy = sy(b->y);
    int w = wscale(lk->w), h = wscale(lk->h), dir = b->dir;
    int head_r = b->type == CHAR_MAJKEN ? wscale(17) : wscale(22);
    int leg_h = h * (b->type == CHAR_MAJKEN ? 36 : 40) / 100, leg_w = w / 3 + 1;
    int body_top, body_h, swing = 0, bob = 0, hx, hy, lean = 0;
    int speed = fx_abs(b->vx);

    if (f.hurt && (clock_ms / 80) % 2) return; /* blink */

    if (f.slide) {
        /* lying low and long */
        s8_round_rect(d, fx_ - h / 2, fy - w, h, w, w / 2, lk->body);
        s8_disc(d, fx_ + dir * h / 2, fy - w / 2 - 2, head_r, lk->head);
        s8_rect(d, fx_ + dir * (h / 2 + head_r / 2) - 1, fy - w / 2 - 4, 3, 3, C_INK);
        return;
    }
    if (!b->ground) {
        leg_h = leg_h * 2 / 3;
    } else if (speed > FX_FRAC(1, 4)) {
        int phase = (int)((b->x / lk->stride) >> 8); /* 256 per stride */
        swing = wave(phase, leg_w + 2 + (speed > VEL(150) ? 4 : 0));
        bob = -((swing < 0 ? -swing : swing) / 3);
        lean = speed > VEL(150) ? 3 : 1;
    } else {
        bob = wave(clock_ms / 16, 1);
    }
    if (f.pound) leg_h = leg_h / 2;

    /* legs */
    s8_rect(d, fx_ - leg_w + swing - 1, fy - leg_h + bob, leg_w, leg_h - 2, lk->legs);
    s8_rect(d, fx_ + 1 - swing, fy - leg_h + bob, leg_w, leg_h - 2, lk->legs);
    s8_rect(d, fx_ - leg_w + swing - 1 + (dir > 0 ? 0 : -2), fy - 3 + bob, leg_w + 3, 3, lk->boots);
    s8_rect(d, fx_ + 1 - swing + (dir > 0 ? 0 : -2), fy - 3 + bob, leg_w + 3, 3, lk->boots);

    /* body */
    body_top = fy - h + head_r * 2 - 2 + bob;
    body_h = (fy - leg_h + bob) - body_top + 2;
    if (b->type == CHAR_MAJKEN) {
        s8_triangle(d, fx_ + lean * dir, body_top, fx_ - w * 3 / 4, body_top + body_h, fx_ + w * 3 / 4, body_top + body_h, lk->body);
    } else {
        s8_round_rect(d, fx_ - w / 2 + lean * dir, body_top, w, body_h, w / 3, lk->body);
    }
    if (b->type == CHAR_LASSE) s8_rect(d, fx_ - w / 2 + lean * dir, body_top + body_h - 6, w, 5, C_LASSE_PANTS);
    if (b->type == CHAR_MOSS) {
        /* root belt and bells */
        s8_rect(d, fx_ - w / 2 + lean * dir, body_top + body_h - 10, w, 4, C_LOG);
        s8_rect(d, fx_ - 8 + wave(clock_ms / 8, 2), body_top + body_h - 6, 5, 7, C_BELL);
        s8_rect(d, fx_ + 4 + wave(clock_ms / 8 + 64, 2), body_top + body_h - 6, 5, 7, C_BRASS);
        /* the music box, held to his chest */
        s8_rect(d, fx_ + dir * (w / 2 - 4) - 7, body_top + body_h / 3, 14, 10, C_LOG_DARK);
        s8_frame(d, fx_ + dir * (w / 2 - 4) - 7, body_top + body_h / 3, 14, 10, C_BRASS);
    }

    /* arm: forward when attacking, up when scared */
    {
        int ax = fx_ + dir * (w / 3) + lean * dir, ay = body_top + 6;
        int ex = ax + dir * (w / 2), ey = ay + h / 4;
        if (f.attack || f.blow) { ex = ax + dir * (w + 4); ey = ay - 2; }
        if (f.pound || f.scared) { ex = ax + dir * 3; ey = ay - h / 4; }
        s8_line(d, ax, ay, ex, ey, lk->body == C_MAJKEN_DRESS ? C_SKIN : lk->legs);
        s8_line(d, ax + 1, ay, ex + 1, ey, lk->body == C_MAJKEN_DRESS ? C_SKIN : lk->legs);
        s8_disc(d, ex, ey, 2, lk->head);
    }

    /* head */
    hx = fx_ + dir * (w / 6) + lean * dir * 2;
    hy = body_top - head_r + 2;
    if (b->type == CHAR_MAJKEN) {
        /* braid flying behind */
        int bl = speed > VEL(150) || !b->ground ? 4 : 1;
        s8_line(d, hx - dir * head_r, hy, hx - dir * (head_r + 6 + bl * 2), hy + head_r + 6 - bl * 2, C_HAIR);
        s8_line(d, hx - dir * head_r + 1, hy, hx - dir * (head_r + 6 + bl * 2) + 1, hy + head_r + 6 - bl * 2, C_HAIR);
    }
    s8_disc(d, hx, hy, head_r, lk->head);
    if (b->type == CHAR_LASSE) {
        s8_ellipse(d, hx + dir * 4, hy + head_r / 2, head_r * 2 / 3, head_r / 2, C_BEARD); /* beard */
        s8_rect(d, hx - head_r, hy - head_r + 2, head_r * 2, head_r / 2, C_LASSE_CAP); /* cap */
        s8_rect(d, hx + (dir > 0 ? head_r - 2 : -head_r - 6), hy - head_r / 2 - 1, 8, 3, C_LASSE_CAP);
        s8_disc(d, hx + dir * (head_r - 1), hy + 2, 3, C_PINK); /* potato nose */
    } else if (b->type == CHAR_MAJKEN) {
        s8_rect(d, hx - head_r, hy - head_r + 1, head_r * 2, head_r / 2, C_HAIR);
        s8_disc(d, hx - 6, hy - head_r + 1, 2, C_PINK); /* flower crown */
        s8_disc(d, hx - 1, hy - head_r, 2, C_GOLD);
        s8_disc(d, hx + 4, hy - head_r, 2, C_F_BLAKLOCKA);
    } else {
        s8_triangle(d, hx, hy - head_r - 12, hx - 7, hy - head_r + 4, hx + 7, hy - head_r + 4, C_MUSHROOM); /* mushroom hat */
        s8_ellipse(d, hx + dir * (head_r - 2), hy + 6, 8, 6, C_MOSS_NOSE); /* long nose */
        s8_rect(d, hx - head_r, hy - head_r / 2, head_r / 2, head_r, C_MOSS_DARK); /* hair */
    }
    s8_rect(d, hx + dir * (head_r / 2) - 1, hy - head_r / 4, 3, 3, C_INK); /* eye */
}

/* ---------------------------------------------------------------- small things */

static void draw_creature(surface8 *d, const creature_t *e, int clock_ms, int frozen)
{
    int x = sx(e->x), y = sy(e->y);
    const char *label = 0;
    if (x < -40 || x > SCREEN_W + 40) return;
    if (e->type == CREATURE_VITTRA) {
        if (e->stun_kind == STUN_FALL && e->stun > 0) {
            s8_ellipse(d, x, y - 6, 14, 6, C_VITTRA);
        } else {
            s8_triangle(d, x, y - 22, x - 9, y, x + 9, y, C_VITTRA);
            s8_triangle(d, x + e->dir * -2, y - 34, x - 7, y - 14, x + 7, y - 14, C_VITTRA_DARK);
            s8_rect(d, x + e->dir * 3 - 1, y - 14, 3, 3, C_WHITE);
        }
    } else if (e->type == CREATURE_FROG) {
        s8_ellipse(d, x, y - 7, 11, 7, C_FROG);
        s8_disc(d, x + e->dir * 5, y - 13, 4, C_FROG);
        s8_rect(d, x + e->dir * 6, y - 15, 2, 2, C_INK);
    } else {
        int flap = (e->stun > 0 || frozen) ? 0 : wave(e->t * 9, 8);
        s8_ellipse(d, x, y, 10, 6, C_CROW);
        s8_disc(d, x + e->dir * 8, y - 4, 4, C_CROW);
        s8_triangle(d, x + e->dir * 11, y - 5, x + e->dir * 17, y - 3, x + e->dir * 11, y - 2, C_BEAK);
        s8_triangle(d, x - 3, y - 2, x - e->dir * 15, y - 8 - flap, x + 4, y - 2, C_CROW);
    }
    if (e->gone) label = str_get(STR_CREATURE_SCARED);
    else if (frozen) label = "II";
    else if (e->stun > 0) label = str_get(e->stun_kind == STUN_SLEEP ? STR_CREATURE_SLEEP : STR_CREATURE_FALL);
    if (label) s8_text_centered(d, &FONT_MAIN, x, y - 46, label, C_CREAM, C_INK);
    (void)clock_ms;
}

static void draw_flower(surface8 *d, int x, int y, int flower, int size)
{
    s8_line(d, x, y, x, y - size * 2, C_LEAF);
    s8_disc(d, x, y - size * 2, size, FLOWER_COLOUR[flower]);
    s8_rect(d, x - 1, y - size * 2 - 1, 2, 2, flower == FLOWER_PRASTKRAGE ? C_GOLD : C_CREAM);
}

static void draw_items(surface8 *d, const game_state *s, int clock_ms)
{
    int i;
    for (i = 0; i < MAX_PICKUPS; i++) {
        const pickup_t *p = &s->pickups[i];
        int x, y;
        if (!p->active) continue;
        x = sx(p->x) + (p->kind == PICKUP_FLOWER ? wave(clock_ms / 12 + i * 40, 1) : 0);
        y = sy(p->y);
        if (p->kind == PICKUP_BERRY) {
            s8_ellipse(d, x, y - 6, 5, 6, C_BERRY);
            s8_triangle(d, x - 4, y - 12, x, y - 15, x + 4, y - 12, C_LEAF);
        } else {
            draw_flower(d, x, y, p->flower, 5);
        }
    }
    for (i = 0; i < MAX_SOUND_ITEMS; i++) {
        const sound_item_t *it = &s->sound_items[i];
        int x, y;
        if (!it->active) continue;
        x = sx(it->x);
        y = sy(it->y);
        if (it->kind == SOUND_WHISTLE) s8_round_rect(d, x - 6, y - 3, 12, 5, 2, C_KEY);
        else {
            s8_triangle(d, x, y - 7, x - 6, y + 4, x + 6, y + 4, it->kind == SOUND_BELL ? C_BELL : C_BRASS);
            s8_disc(d, x, y + 5, 1, C_INK);
        }
    }
    for (i = 0; i < MAX_PROJECTILES; i++) {
        const projectile_t *p = &s->projectiles[i];
        int x, y;
        if (!p->active) continue;
        x = sx(p->x);
        y = sy(p->y);
        if (p->type == PROJ_KEY) {
            int a = p->t * 18; /* spins */
            int dx = wave(a, 9), dy = wave(a + 64, 9);
            s8_line(d, x - dx, y - dy, x + dx, y + dy, C_KEY);
            s8_line(d, x - dx + 1, y - dy, x + dx + 1, y + dy, C_KEY);
            s8_ring(d, x - dx, y - dy, 3, C_KEY);
        } else if (p->type == PROJ_CONE) {
            s8_ellipse(d, x, y, 3, 4, C_CONE);
        } else {
            s8_disc(d, x, y, 2, C_SEED);
        }
    }
}

static void draw_effects(scene_t *sc, surface8 *d)
{
    if (sc->shock_ms > 0) {
        int r = (400 - sc->shock_ms) * 180 / 400;
        int x = sx(sc->shock_x), y = sy(sc->shock_y);
        s8_line(d, x - wscale(r), y, x - wscale(r) - 8, y - 8, C_CREAM);
        s8_line(d, x + wscale(r), y, x + wscale(r) + 8, y - 8, C_CREAM);
        s8_ellipse(d, x, y, wscale(r), 2, C_CREAM);
    }
    if (sc->watch_ms > 0) {
        int x = sx(sc->watch_x), y = sy(sc->watch_y);
        s8_disc(d, x, y, 19, C_GOLD);
        s8_disc(d, x, y, 15, C_FACE);
        s8_line(d, x, y, x, y - 10, C_INK);
        s8_line(d, x, y, x + 6, y + 4, C_INK);
    }
}

static void draw_texts(scene_t *sc, surface8 *d)
{
    int i;
    for (i = 0; i < SCENE_MAX_TEXTS; i++) {
        const scene_text *t = &sc->texts[i];
        if (t->ms <= 0) continue;
        s8_text_centered(d, &FONT_MAIN, sx(t->x), sy(t->y) - (1600 - t->ms) * 21 / 1600, t->text, C_CREAM, C_INK);
    }
}

/* ---------------------------------------------------------------- the allmoge HUD */

static void plaque(surface8 *d, int x, int y, int w, int h)
{
    s8_round_rect(d, x, y, w, h, h / 2, C_RED);
    s8_round_rect(d, x + 2, y + 2, w - 4, h - 4, h / 2 - 2, C_CREAM);
    s8_round_rect(d, x + 4, y + 4, w - 8, h - 8, h / 2 - 4, C_TEAL);
    s8_round_rect(d, x + 5, y + 5, w - 10, h - 10, h / 2 - 5, C_CREAM);
}

static void dala_horse(surface8 *d, int x, int y, int full, int flip)
{
    /* 22 x 20, facing right (or left), feet at y */
    int f = flip ? -1 : 1;
    uint8_t body = full ? C_DALA_RED : C_FADED;
    s8_rect(d, x - 9, y - 12, 18, 7, body);
    s8_rect(d, x - 9, y - 5, 4, 5, body);
    s8_rect(d, x + 5, y - 5, 4, 5, body);
    s8_triangle(d, x + f * 5, y - 12, x + f * 9, y - 19, x + f * 10, y - 10, body);
    s8_rect(d, flip ? x - 13 : x + 8, y - 20, 5, 5, body);
    if (full) {
        s8_rect(d, x - 4, y - 12, 8, 4, C_DALA_BLUE);
        s8_disc(d, x, y - 9, 1, C_GOLD);
    }
}

static void face(surface8 *d, int x, int y, int who)
{
    s8_disc(d, x, y, 14, C_BLUE);
    s8_disc(d, x, y, 12, C_CREAM);
    s8_disc(d, x, y, 9, C_SKIN);
    if (who == PLAYER_LASSE) {
        s8_rect(d, x - 9, y - 9, 18, 5, C_LASSE_CAP);
        s8_ellipse(d, x + 1, y + 5, 6, 4, C_BEARD);
    } else {
        s8_rect(d, x - 9, y - 9, 18, 4, C_HAIR);
        s8_disc(d, x - 5, y - 9, 2, C_PINK);
        s8_disc(d, x, y - 10, 2, C_GOLD);
        s8_disc(d, x + 5, y - 9, 2, C_F_BLAKLOCKA);
    }
    s8_rect(d, x - 4, y - 2, 2, 2, C_INK);
    s8_rect(d, x + 3, y - 2, 2, 2, C_INK);
}

static void draw_hud(scene_t *sc, const game_state *s, surface8 *d)
{
    int i;
    char buf[32];
    /* left: Lasse */
    plaque(d, 6, 6, 196, 38);
    face(d, 26, 25, PLAYER_LASSE);
    for (i = 0; i < MAX_HORSES; i++) dala_horse(d, 60 + i * 26, 36, i < s->players[0].horses, 0);
    {
        int out = count_projectiles(s, PROJ_KEY) > 0;
        uint8_t c = out ? C_FADED : C_KEY;
        s8_line(d, 146, 33, 158, 17, c);
        s8_line(d, 147, 33, 159, 17, c);
        s8_ring(d, 160, 15, 4, out ? C_FADED : C_INK);
        s8_rect(d, 146, 29, 4, 2, c);
    }
    s8_triangle(d, 180, 14, 174, 30, 186, 30, C_RED); /* tulip */
    s8_line(d, 180, 30, 180, 36, C_GREEN);

    /* right: Majken */
    plaque(d, SCREEN_W - 202, 6, 196, 38);
    face(d, SCREEN_W - 26, 25, PLAYER_MAJKEN);
    for (i = 0; i < MAX_HORSES; i++) dala_horse(d, SCREEN_W - 60 - i * 26, 36, i < s->players[1].horses, 1);
    {
        int ready = s->players[1].cool <= 15;
        uint8_t c = ready ? C_LOG : C_FADED;
        int x = SCREEN_W - 150;
        s8_line(d, x, 34, x, 24, c);
        s8_line(d, x, 24, x - 6, 14, c);
        s8_line(d, x, 24, x + 6, 14, c);
        s8_line(d, x - 6, 14, x + 6, 14, C_DARK);
    }
    s8_triangle(d, SCREEN_W - 180, 14, SCREEN_W - 186, 30, SCREEN_W - 174, 30, C_RED);
    s8_line(d, SCREEN_W - 180, 30, SCREEN_W - 180, 36, C_GREEN);

    /* middle: flowers, pocket watch, stolen sounds */
    plaque(d, 210, 4, 220, 42);
    for (i = 0; i < FLOWER_KINDS; i++) {
        int x = 232 + i * 15;
        if (s->flowers & (1 << i)) draw_flower(d, x, 38, i, 4);
        else {
            s8_line(d, x, 38, x, 30, C_FADED);
            s8_ring(d, x, 30, 4, C_FADED);
        }
    }
    {
        int cx = 357, cy = 17, n = game_night_percent(s);
        int32_t a = -64 + 128 * n / 100; /* the hand goes from the moon (left) to the sun (right) */
        s8_disc(d, cx, cy, 12, C_GOLD);
        s8_disc(d, cx, cy, 10, C_FACE);
        s8_disc(d, cx - 5, cy - 2, 2, C_DALA_BLUE);
        s8_disc(d, cx - 4, cy - 3, 1, C_FACE);
        s8_disc(d, cx + 5, cy - 2, 2, C_GOLD);
        s8_line(d, cx, cy, cx + wave(a, 8), cy - wave(a + 64, 8), C_DARK);
        s8_disc(d, cx, cy, 1, C_RED);
        if (s->freeze > 0 && (sc->clock_ms / 250) % 2) s8_ring(d, cx, cy, 13, C_RED);
        s8_text_centered(d, &FONT_MAIN, cx, 30, str_get(game_night_label(s)), C_DARK, C_DARK);
    }
    s8_triangle(d, 392, 14, 386, 30, 398, 30, C_GOLD);
    s8_disc(d, 392, 31, 2, C_DARK);
    snprintf(buf, sizeof buf, "× %d", (int)s->sounds_found);
    s8_text(d, &FONT_MAIN, 402, 12, buf, C_DARK);

    /* how close Mosslurven is */
    {
        string_id m = game_hud_message(s);
        if (m != STR_NONE) s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, 54, str_get(m), C_CREAM, C_INK);
    }
}

static void draw_overlay(surface8 *d, scene_overlay o)
{
    if (o == OVERLAY_NONE) return;
    s8_dither_rect(d, 0, 0, SCREEN_W, SCREEN_H, C_INK);
    if (o == OVERLAY_TITLE) {
        s8_round_rect(d, 60, 150, 520, 170, 20, C_CREAM);
        s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, 170, str_get(STR_TITLE), C_DARK, C_DARK);
        s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, 200, str_get(STR_PRESS_START), C_RED, C_RED);
        s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, 240, str_get(STR_KEYS_LASSE), C_DARK, C_DARK);
        s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, 262, str_get(STR_KEYS_MAJKEN), C_DARK, C_DARK);
        s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, 290, "Esc paus · R börja om · F1 felsökning", C_TEAL, C_TEAL);
    } else {
        s8_round_rect(d, 200, 210, 240, 50, 20, C_CREAM);
        s8_text_centered(d, &FONT_MAIN, SCREEN_W / 2, 227, str_get(STR_PAUSED), C_DARK, C_DARK);
    }
}

static void draw_debug(scene_t *sc, const game_state *s, surface8 *d)
{
    char buf[128];
    fx lead = fx_max(s->players[0].b.x, s->players[1].b.x);
    int i;
    snprintf(buf, sizeof buf, "%d fps  steg %d  natt %d%%  Mosslurven %+d px  frys %d  hash %08x",
             sc->fps, (int)s->tick, (int)game_night_percent(s), (int)FX_INT(s->moss.b.x - lead), (int)s->freeze,
             (unsigned)game_hash(s));
    s8_rect(d, 0, SCREEN_H - 18, SCREEN_W, 18, C_INK);
    s8_text(d, &FONT_MAIN, 4, SCREEN_H - 17, buf, C_CREAM);
    /* Mosslurven's zones: near (70) and far (300) */
    {
        int y = sy(FX(s->ground_y)) + 6;
        s8_hline(d, sx(s->moss.b.x - FX(MOSS_NEAR)), sx(s->moss.b.x + FX(MOSS_BEHIND)), y, C_RED);
        s8_hline(d, sx(s->moss.b.x - FX(MOSS_FAR)), sx(s->moss.b.x - FX(MOSS_NEAR)), y + 2, C_GOLD);
    }
    for (i = 0; i < NUM_PLAYERS; i++) {
        const body_t *b = &s->players[i].b;
        snprintf(buf, sizeof buf, "%d px/s", (int)FX_INT(b->vx * STEPS_PER_SECOND));
        s8_text_centered(d, &FONT_MAIN, sx(b->x), sy(b->y) + 8, buf, C_CREAM, C_INK);
    }
}

void scene_draw(scene_t *sc, const game_state *s, surface8 *d, scene_overlay overlay)
{
    int i, frozen = s->freeze > 0;
    pose_flags f;
    cam_x = s->camera_x;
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
    draw_background(d, s);
    draw_ground(d, s);
    draw_platforms(d, s);
    draw_items(d, s, sc->clock_ms);
    for (i = 0; i < MAX_CREATURES; i++)
        if (s->creatures[i].active) draw_creature(d, &s->creatures[i], sc->clock_ms, frozen);

    memset(&f, 0, sizeof f);
    f.scared = s->moss.scare > 0 || s->moss.slip > 0;
    draw_character(d, &s->moss.b, f, sc->clock_ms);
    for (i = NUM_PLAYERS - 1; i >= 0; i--) {
        const player_t *p = &s->players[i];
        f.pound = p->pound;
        f.slide = p->slide > 0;
        f.attack = p->attack > 0;
        f.blow = p->blow > 0;
        f.hurt = p->hurt > 0;
        f.scared = 0;
        draw_character(d, &p->b, f, sc->clock_ms);
    }
    draw_effects(sc, d);
    draw_texts(sc, d);
    draw_hud(sc, s, d);
    if (sc->debug) draw_debug(sc, s, d);
    draw_overlay(d, overlay);
}

/*
 * Drawing into an 8-bit indexed framebuffer: the same pixels on every platform.
 * The SDL and web shells convert the buffer through the palette; the Mac shell will hand it
 * to a GWorld and CopyBits. Plain C99, no floating point, so it also runs well on a 601.
 */
#ifndef MSNT_RENDER8_H
#define MSNT_RENDER8_H

#include <stdint.h>
#include "font.h"

#define SCREEN_W 640
#define SCREEN_H 480

typedef struct {
    uint8_t *pixels;
    int pitch; /* bytes per row */
    int w, h;
    int clip_x0, clip_y0, clip_x1, clip_y1; /* clip rectangle, x1/y1 exclusive */
    int touch_y0, touch_y1; /* rows written since s8_touch_reset (y1 exclusive; empty if y0 >= y1) */
    uint8_t *touched; /* if set: one byte per row, set to 1 when the row is written */
} surface8;

typedef struct {
    uint8_t r, g, b;
} rgb8;

/*
 * Counters for tools that measure what a frame costs (platform/common/bench.c). Only built
 * with MSNT_STATS; the game itself counts nothing.
 */
#define S8_STAT_KINDS 8
typedef struct {
    int kind; /* what is being drawn now, set by the caller */
    unsigned long bytes[S8_STAT_KINDS], runs[S8_STAT_KINDS], rows[S8_STAT_KINDS];
} s8_stats_t;
#ifdef MSNT_STATS
extern s8_stats_t s8_stats;
#define S8_STAT_KIND(k) (s8_stats.kind = (k))
#else
#define S8_STAT_KIND(k) ((void)0)
#endif

void s8_init(surface8 *s, uint8_t *pixels, int pitch, int w, int h);
void s8_clip(surface8 *s, int x0, int y0, int x1, int y1);
void s8_touch_reset(surface8 *s);
void s8_clear(surface8 *s, uint8_t c);
void s8_rect(surface8 *s, int x, int y, int w, int h, uint8_t c);
void s8_frame(surface8 *s, int x, int y, int w, int h, uint8_t c);
void s8_hline(surface8 *s, int x0, int x1, int y, uint8_t c);
void s8_line(surface8 *s, int x0, int y0, int x1, int y1, uint8_t c);
void s8_disc(surface8 *s, int cx, int cy, int r, uint8_t c);
void s8_ring(surface8 *s, int cx, int cy, int r, uint8_t c);
void s8_ellipse(surface8 *s, int cx, int cy, int rx, int ry, uint8_t c);
void s8_round_rect(surface8 *s, int x, int y, int w, int h, int r, uint8_t c);
void s8_triangle(surface8 *s, int x0, int y0, int x1, int y1, int x2, int y2, uint8_t c);
/* Checkerboard: every other pixel, for cheap transparency in 256 colours. */
void s8_dither_rect(surface8 *s, int x, int y, int w, int h, uint8_t c);
/* The same with soft edges: a sparser pattern near the top and the sides marked (left, right),
   and the top corners there rounded with radius r. For a cave's dark opening. */
void s8_dither_soft(surface8 *s, int x, int y, int w, int h, uint8_t c, int left, int right, int r);
/* A haze: half the pixels inside, a quarter and then an eighth within `edge` of the top and the
   sides marked, so it thins out toward them. */
void s8_dither_fade(surface8 *s, int x, int y, int w, int h, uint8_t c, int left, int right, int edge);

/*
 * Run-length coded sprite (format: tools/bilder/build_assets.py). (x, y) is where the sprite's anchor
 * lands; flip mirrors it horizontally around the anchor.
 */
typedef struct {
    int w, h, ox, oy;
    const uint8_t *data;
    const uint32_t *rows; /* offset of each row in data */
} s8_sprite_t;
void s8_sprite(surface8 *s, const s8_sprite_t *sp, int x, int y, int flip);
/* The same, drawing every pixel in one colour (for blinking and silhouettes). */
void s8_sprite_mono(surface8 *s, const s8_sprite_t *sp, int x, int y, int flip, uint8_t c);
/* The same, `pct` percent of its size (nearest pixel): slow, for one big figure on the title. */
void s8_sprite_scaled(surface8 *s, const s8_sprite_t *sp, int x, int y, int flip, int pct);

/* UTF-8 text. Returns the width in pixels. */
int s8_text_width(const font_t *f, const char *utf8);
int s8_text(surface8 *s, const font_t *f, int x, int y, const char *utf8, uint8_t c);
/* Text with a one-pixel outline, readable on any background. */
void s8_text_outlined(surface8 *s, const font_t *f, int x, int y, const char *utf8, uint8_t c, uint8_t outline);
void s8_text_centered(surface8 *s, const font_t *f, int cx, int y, const char *utf8, uint8_t c, uint8_t outline);
/* Text with every font pixel drawn k x k, centred on cx, with an outline `o` pixels wide (none
   if outline == c). For the names on the title and end screens. */
void s8_text_big_centered(surface8 *s, const font_t *f, int cx, int y, int k, int o, const char *utf8, uint8_t c, uint8_t outline);

#endif

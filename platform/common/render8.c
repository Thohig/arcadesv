#include <string.h>
#include "render8.h"

/* widen the touched row range */
#define TOUCH(s, a, b)                                          \
    do {                                                        \
        if ((a) < (s)->touch_y0) (s)->touch_y0 = (a);           \
        if ((b) > (s)->touch_y1) (s)->touch_y1 = (b);           \
        if ((s)->touched) memset((s)->touched + (a), 1, (size_t)((b) - (a))); \
    } while (0)

void s8_touch_reset(surface8 *s)
{
    s->touch_y0 = s->h;
    s->touch_y1 = 0;
}

#ifdef MSNT_STATS
s8_stats_t s8_stats;
#define STAT_RUN(n) (s8_stats.bytes[s8_stats.kind] += (unsigned long)(n), s8_stats.runs[s8_stats.kind]++)
#define STAT_ROW() (s8_stats.rows[s8_stats.kind]++)
#else
#define STAT_RUN(n) ((void)0)
#define STAT_ROW() ((void)0)
#endif

void s8_init(surface8 *s, uint8_t *pixels, int pitch, int w, int h)
{
    s->pixels = pixels;
    s->pitch = pitch;
    s->w = w;
    s->h = h;
    s->touched = 0;
    s8_clip(s, 0, 0, w, h);
    s8_touch_reset(s);
}

void s8_clip(surface8 *s, int x0, int y0, int x1, int y1)
{
    s->clip_x0 = x0 < 0 ? 0 : x0;
    s->clip_y0 = y0 < 0 ? 0 : y0;
    s->clip_x1 = x1 > s->w ? s->w : x1;
    s->clip_y1 = y1 > s->h ? s->h : y1;
}

void s8_clear(surface8 *s, uint8_t c)
{
    int y;
    for (y = 0; y < s->h; y++) memset(s->pixels + y * s->pitch, c, (size_t)s->w);
}

void s8_hline(surface8 *s, int x0, int x1, int y, uint8_t c)
{
    if (y < s->clip_y0 || y >= s->clip_y1) return;
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    if (x0 < s->clip_x0) x0 = s->clip_x0;
    if (x1 >= s->clip_x1) x1 = s->clip_x1 - 1;
    if (x1 < x0) return;
    STAT_RUN(x1 - x0 + 1);
    TOUCH(s, y, y + 1);
    memset(s->pixels + y * s->pitch + x0, c, (size_t)(x1 - x0 + 1));
}

void s8_rect(surface8 *s, int x, int y, int w, int h, uint8_t c)
{
    int yy;
    if (w <= 0) return;
    for (yy = y; yy < y + h; yy++) s8_hline(s, x, x + w - 1, yy, c);
}

static void plot(surface8 *s, int x, int y, uint8_t c)
{
    if (x >= s->clip_x0 && x < s->clip_x1 && y >= s->clip_y0 && y < s->clip_y1) {
        s->pixels[y * s->pitch + x] = c;
        TOUCH(s, y, y + 1);
    }
}

void s8_frame(surface8 *s, int x, int y, int w, int h, uint8_t c)
{
    s8_hline(s, x, x + w - 1, y, c);
    s8_hline(s, x, x + w - 1, y + h - 1, c);
    s8_rect(s, x, y, 1, h, c);
    s8_rect(s, x + w - 1, y, 1, h, c);
}

void s8_line(surface8 *s, int x0, int y0, int x1, int y1, uint8_t c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        int e2;
        plot(s, x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void s8_ellipse(surface8 *s, int cx, int cy, int rx, int ry, uint8_t c)
{
    int y;
    if (rx <= 0 || ry <= 0) return;
    for (y = -ry; y <= ry; y++) {
        /* x extent from x^2/rx^2 + y^2/ry^2 <= 1, in integers */
        long num = (long)rx * rx * ((long)ry * ry - (long)y * y);
        long den = (long)ry * ry;
        long q = num / den, x = 0;
        while ((x + 1) * (x + 1) <= q) x++;
        s8_hline(s, cx - (int)x, cx + (int)x, cy + y, c);
    }
}

void s8_disc(surface8 *s, int cx, int cy, int r, uint8_t c) { s8_ellipse(s, cx, cy, r, r, c); }

void s8_ring(surface8 *s, int cx, int cy, int r, uint8_t c)
{
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        plot(s, cx + x, cy + y, c); plot(s, cx - x, cy + y, c);
        plot(s, cx + x, cy - y, c); plot(s, cx - x, cy - y, c);
        plot(s, cx + y, cy + x, c); plot(s, cx - y, cy + x, c);
        plot(s, cx + y, cy - x, c); plot(s, cx - y, cy - x, c);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
}

void s8_round_rect(surface8 *s, int x, int y, int w, int h, int r, uint8_t c)
{
    int yy;
    if (r * 2 > h) r = h / 2;
    if (r * 2 > w) r = w / 2;
    for (yy = 0; yy < h; yy++) {
        int inset = 0;
        int d = yy < r ? r - yy : (yy >= h - r ? yy - (h - r - 1) : 0);
        if (d > 0) {
            long q = (long)r * r - (long)(d) * (d), k = 0;
            while ((k + 1) * (k + 1) <= q) k++;
            inset = r - (int)k;
        }
        s8_hline(s, x + inset, x + w - 1 - inset, y + yy, c);
    }
}

void s8_triangle(surface8 *s, int x0, int y0, int x1, int y1, int x2, int y2, uint8_t c)
{
    int y, t;
    /* sort by y */
    if (y1 < y0) { t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (y2 < y0) { t = y0; y0 = y2; y2 = t; t = x0; x0 = x2; x2 = t; }
    if (y2 < y1) { t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
    if (y2 == y0) return;
    for (y = y0; y <= y2; y++) {
        int xa = x0 + (x2 - x0) * (y - y0) / (y2 - y0);
        int xb;
        if (y < y1) xb = (y1 == y0) ? x1 : x0 + (x1 - x0) * (y - y0) / (y1 - y0);
        else xb = (y2 == y1) ? x1 : x1 + (x2 - x1) * (y - y1) / (y2 - y1);
        s8_hline(s, xa, xb, y, c);
    }
}

void s8_dither_rect(surface8 *s, int x, int y, int w, int h, uint8_t c)
{
    int xx, yy;
    for (yy = y; yy < y + h; yy++)
        for (xx = x + ((yy ^ x) & 1); xx < x + w; xx += 2) plot(s, xx, yy, c);
}

void s8_dither_fade(surface8 *s, int x, int y, int w, int h, uint8_t c, int left, int right, int edge)
{
    int xx, yy;
    for (yy = y; yy < y + h; yy++)
        for (xx = x; xx < x + w; xx++) {
            int e = yy - y, k;
            if (left && xx - x < e) e = xx - x;
            if (right && x + w - 1 - xx < e) e = x + w - 1 - xx;
            k = e * 3 / (edge > 0 ? edge : 1); /* 0, 1, 2: an eighth, a quarter, half */
            if (k == 0 ? ((xx & 3) == 0 && (yy & 1) == 0 && ((xx ^ yy) & 2) == 0)
                : k == 1 ? ((xx + yy) & 3) == 0 && (yy & 1) == 0
                : ((xx + yy) & 1) == 0)
                plot(s, xx, yy, c);
        }
}

void s8_dither_soft(surface8 *s, int x, int y, int w, int h, uint8_t c, int left, int right, int r)
{
    int xx, yy;
    for (yy = y; yy < y + h; yy++) {
        int dy = yy - y, in = 0, a, b;
        if (dy < r) { /* the rounded top corners: inset by r - sqrt(r^2 - (r - dy)^2) */
            int k = r - dy, q = 0;
            while ((q + 1) * (q + 1) <= r * r - k * k) q++;
            in = r - q;
        }
        a = x + (left ? in : 0);
        b = x + w - (right ? in : 0);
        for (xx = a; xx < b; xx++) {
            int e = dy, el = xx - a, er = b - 1 - xx;
            if (left && el < e) e = el;
            if (right && er < e) e = er;
            if (e < 8 ? ((xx + yy) & 3) == 0 && (yy & 1) == 0 : ((xx + yy) & 1) == 0) plot(s, xx, yy, c);
        }
    }
}

/* ---------------------------------------------------------------- text */

static const char *utf8_next(const char *p, uint32_t *cp)
{
    const unsigned char *u = (const unsigned char *)p;
    if (u[0] < 0x80) { *cp = u[0]; return p + 1; }
    if ((u[0] & 0xE0) == 0xC0 && u[1]) { *cp = ((uint32_t)(u[0] & 0x1F) << 6) | (u[1] & 0x3F); return p + 2; }
    if ((u[0] & 0xF0) == 0xE0 && u[1] && u[2]) {
        *cp = ((uint32_t)(u[0] & 0x0F) << 12) | ((uint32_t)(u[1] & 0x3F) << 6) | (u[2] & 0x3F);
        return p + 3;
    }
    *cp = '?';
    return p + 1;
}

static const font_glyph *find_glyph(const font_t *f, uint32_t cp)
{
    int lo = 0, hi = f->count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (f->glyphs[mid].code == cp) return &f->glyphs[mid];
        if (f->glyphs[mid].code < cp) lo = mid + 1;
        else hi = mid - 1;
    }
    return cp == '?' ? 0 : find_glyph(f, '?');
}

int s8_text_width(const font_t *f, const char *p)
{
    int w = 0;
    while (*p) {
        uint32_t cp;
        const font_glyph *g;
        p = utf8_next(p, &cp);
        g = find_glyph(f, cp);
        if (g) w += g->advance;
    }
    return w;
}

int s8_text(surface8 *s, const font_t *f, int x, int y, const char *p, uint8_t c)
{
    int x0 = x;
    while (*p) {
        uint32_t cp;
        const font_glyph *g;
        p = utf8_next(p, &cp);
        g = find_glyph(f, cp);
        if (!g) continue;
        {
            int row_bytes = (g->w + 7) / 8, gy, gx;
            const uint8_t *bits = f->bits + g->offset;
            for (gy = 0; gy < g->h; gy++)
                for (gx = 0; gx < g->w; gx++)
                    if (bits[gy * row_bytes + (gx >> 3)] & (0x80 >> (gx & 7))) plot(s, x + g->x + gx, y + g->y + gy, c);
        }
        x += g->advance;
    }
    return x - x0;
}

void s8_text_outlined(surface8 *s, const font_t *f, int x, int y, const char *p, uint8_t c, uint8_t outline)
{
    s8_text(s, f, x - 1, y, p, outline);
    s8_text(s, f, x + 1, y, p, outline);
    s8_text(s, f, x, y - 1, p, outline);
    s8_text(s, f, x, y + 1, p, outline);
    s8_text(s, f, x, y, p, c);
}

void s8_text_centered(surface8 *s, const font_t *f, int cx, int y, const char *p, uint8_t c, uint8_t outline)
{
    int x = cx - s8_text_width(f, p) / 2;
    if (outline != c) s8_text_outlined(s, f, x, y, p, c, outline);
    else s8_text(s, f, x, y, p, c);
}

static void text_big(surface8 *s, const font_t *f, int x, int y, int k, const char *p, uint8_t c)
{
    while (*p) {
        uint32_t cp;
        const font_glyph *g;
        p = utf8_next(p, &cp);
        g = find_glyph(f, cp);
        if (!g) continue;
        {
            int row_bytes = (g->w + 7) / 8, gy, gx;
            const uint8_t *bits = f->bits + g->offset;
            for (gy = 0; gy < g->h; gy++)
                for (gx = 0; gx < g->w; gx++)
                    if (bits[gy * row_bytes + (gx >> 3)] & (0x80 >> (gx & 7)))
                        s8_rect(s, x + (g->x + gx) * k, y + (g->y + gy) * k, k, k, c);
        }
        x += g->advance * k;
    }
}

void s8_text_big_centered(surface8 *s, const font_t *f, int cx, int y, int k, int o, const char *p, uint8_t c, uint8_t outline)
{
    int x = cx - s8_text_width(f, p) * k / 2;
    if (outline != c) {
        int dx, dy;
        for (dy = -o; dy <= o; dy += o)
            for (dx = -o; dx <= o; dx += o)
                if (dx || dy) text_big(s, f, x + dx, y + dy, k, p, outline);
    }
    text_big(s, f, x, y, k, p, c);
}

/* ---------------------------------------------------------------- sprites */

/*
 * Copies one run of sprite pixels. The source (packed sprite data) and the destination are
 * almost never aligned the same way, and a plain C memcpy then falls back to one byte at a
 * time. This aligns the destination and moves 4 bytes per load and store; PowerPC loads
 * unaligned 32-bit words in hardware, and the compiler turns the 4-byte memcpy into one load.
 */
static void copy_run(uint8_t *d, const uint8_t *s, int n)
{
    if (n >= 12) {
        while ((uintptr_t)d & 3) {
            *d++ = *s++;
            n--;
        }
        while (n >= 16) {
            uint32_t a, b, c, e;
            memcpy(&a, s, 4);
            memcpy(&b, s + 4, 4);
            memcpy(&c, s + 8, 4);
            memcpy(&e, s + 12, 4);
            ((uint32_t *)d)[0] = a;
            ((uint32_t *)d)[1] = b;
            ((uint32_t *)d)[2] = c;
            ((uint32_t *)d)[3] = e;
            s += 16;
            d += 16;
            n -= 16;
        }
        while (n >= 4) {
            uint32_t a;
            memcpy(&a, s, 4);
            *(uint32_t *)d = a;
            s += 4;
            d += 4;
            n -= 4;
        }
    }
    while (n-- > 0) *d++ = *s++;
}

static void sprite_rows(surface8 *s, const s8_sprite_t *sp, int x, int y, int flip, int mono, uint8_t mc)
{
    int left = flip ? x - (sp->w - 1 - sp->ox) : x - sp->ox;
    int top = y - sp->oy;
    int r0 = 0, r1 = sp->h, r;
    int cx0 = s->clip_x0, cx1 = s->clip_x1;
    if (left >= cx1 || left + sp->w <= cx0) return;
    if (top < s->clip_y0) r0 = s->clip_y0 - top;
    if (top + r1 > s->clip_y1) r1 = s->clip_y1 - top;
    if (r0 < r1) TOUCH(s, top + r0, top + r1);
    for (r = r0; r < r1; r++) {
        const uint8_t *p = sp->data + sp->rows[r];
        uint8_t *row = s->pixels + (top + r) * s->pitch;
        int px = 0; /* position inside the sprite */
        STAT_ROW();
        for (;;) {
            int op = *p++, n, i, dx;
            if (op == 0) break;
            if (op < 0x80) {
                px += op;
                continue;
            }
            n = op & 0x3F;
            if (n == 0) { /* long run: 16-bit length */
                n = p[0] | p[1] << 8;
                p += 2;
            }
            if (!flip) {
                /* only the part of the run inside the clip: wide images (the ground) are mostly outside */
                int a0, a1;
                dx = left + px;
                if (dx >= cx1) break;
                a0 = dx < cx0 ? cx0 - dx : 0;
                a1 = dx + n > cx1 ? cx1 - dx : n;
                if (a0 < a1) {
                    uint8_t *d = row + dx + a0;
                    STAT_RUN(a1 - a0);
                    if (op >= 0xC0) memset(d, mono ? mc : p[0], (size_t)(a1 - a0));
                    else if (mono) memset(d, mc, (size_t)(a1 - a0));
                    else copy_run(d, p + a0, a1 - a0);
                }
            } else {
                STAT_RUN(n);
                /* mirrored: sprite pixel px lands at left + w-1-px */
                dx = left + sp->w - 1 - px;
                for (i = 0; i < n; i++) {
                    int xx = dx - i;
                    if (xx >= cx0 && xx < cx1) row[xx] = mono ? mc : (op >= 0xC0 ? p[0] : p[i]);
                }
            }
            p += op >= 0xC0 ? 1 : n;
            px += n;
        }
    }
}

void s8_sprite(surface8 *s, const s8_sprite_t *sp, int x, int y, int flip) { sprite_rows(s, sp, x, y, flip, 0, 0); }

void s8_sprite_mono(surface8 *s, const s8_sprite_t *sp, int x, int y, int flip, uint8_t c)
{
    sprite_rows(s, sp, x, y, flip, 1, c);
}

void s8_sprite_scaled(surface8 *s, const s8_sprite_t *sp, int x, int y, int flip, int pct)
{
    int w = sp->w * pct / 100, h = sp->h * pct / 100;
    int left = flip ? x - (sp->w - 1 - sp->ox) * pct / 100 : x - sp->ox * pct / 100;
    int top = y - sp->oy * pct / 100, dy;
    if (pct <= 0 || left >= s->clip_x1 || left + w <= s->clip_x0) return;
    for (dy = 0; dy < h; dy++) {
        int yy = top + dy, r = dy * 100 / pct, px = 0;
        const uint8_t *p;
        uint8_t *row;
        if (yy < s->clip_y0 || yy >= s->clip_y1 || r >= sp->h) continue;
        TOUCH(s, yy, yy + 1);
        p = sp->data + sp->rows[r];
        row = s->pixels + yy * s->pitch;
        for (;;) {
            int op = *p++, n, d0, d1, dx;
            if (op == 0) break;
            if (op < 0x80) {
                px += op;
                continue;
            }
            n = op & 0x3F;
            if (n == 0) {
                n = p[0] | p[1] << 8;
                p += 2;
            }
            /* the screen pixels whose source pixel is in this run */
            d0 = (px * pct + 99) / 100;
            d1 = ((px + n) * pct + 99) / 100;
            for (dx = d0; dx < d1; dx++) {
                int i = dx * 100 / pct - px, xx = flip ? left + w - 1 - dx : left + dx;
                if (i < 0) i = 0;
                if (i >= n) i = n - 1;
                if (xx >= s->clip_x0 && xx < s->clip_x1) row[xx] = op >= 0xC0 ? p[0] : p[i];
            }
            p += op >= 0xC0 ? 1 : n;
            px += n;
        }
    }
}

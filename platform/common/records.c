/* The player's own records: see records.h. */
#include <string.h>
#include <stdio.h>
#include "records.h"
#include "strings.h"
#include "scene.h"
#include "menu.h"

static int slot(records_t *r, int32_t id, int make)
{
    int i;
    for (i = 0; i < r->count; i++)
        if (r->id[i] == (uint8_t)id) return i;
    if (!make || r->count >= RECORDS_MAX) return -1;
    r->id[r->count] = (uint8_t)id;
    r->mark[r->count] = 0;
    return r->count++;
}

static int region_of(int32_t id)
{
    int i;
    for (i = 0; i < LEVEL_COUNT; i++)
        if (LEVELS[i].id == id) return LEVELS[i].region;
    return 0;
}

int records_mark(const records_t *r, int32_t id)
{
    int i;
    for (i = 0; i < r->count; i++)
        if (r->id[i] == (uint8_t)id) return r->mark[i];
    return 0;
}

int records_secret_count(const records_t *r)
{
    int n = 0, b;
    for (b = r->secrets; b; b &= b - 1) n++;
    return n;
}

int records_update(records_t *r, const campaign_t *c)
{
    const game_state *g = &c->game;
    int i, before, region;
    uint8_t mark;
    if (!g->level_id || c->dreaming) return 0;
    if (c->mode != CAMP_PLAY && c->mode != CAMP_DAWN && c->mode != CAMP_LOST && c->mode != CAMP_OUT && c->mode != CAMP_PAGE) return 0;
    mark = (uint8_t)(g->flowers_seen & 0x7f);
    if (g->cleared && g->flowers_seen == 0x7f && g->sounds_here >= g->sounds_dropped) mark |= RECORDS_WREATH;
    region = region_of(g->level_id);
    before = r->secrets;
    if (g->secret_found && region) r->secrets |= 1 << (region - 1);
    i = records_mark(r, g->level_id);
    if ((i | mark) == i) return r->secrets != before;
    i = slot(r, g->level_id, 1);
    if (i < 0) return r->secrets != before;
    r->mark[i] |= mark;
    return 1;
}

void records_pack(const records_t *r, uint8_t out[RECORDS_BYTES])
{
    int i;
    memset(out, 0, RECORDS_BYTES);
    memcpy(out, "MSNR", 4);
    out[4] = 1; /* version */
    out[5] = (uint8_t)r->secrets;
    out[6] = (uint8_t)r->count;
    for (i = 0; i < r->count && i < RECORDS_MAX; i++) {
        out[7 + 2 * i] = r->id[i];
        out[8 + 2 * i] = r->mark[i];
    }
}

int records_unpack(records_t *r, const uint8_t *in, int n)
{
    int i;
    memset(r, 0, sizeof *r);
    if (n < 7 || memcmp(in, "MSNR", 4) != 0 || in[4] != 1 || in[6] > RECORDS_MAX || n < 7 + 2 * in[6]) return -1;
    r->secrets = in[5] & 0x3f;
    r->count = in[6];
    for (i = 0; i < r->count; i++) {
        r->id[i] = in[7 + 2 * i];
        r->mark[i] = in[8 + 2 * i];
    }
    return 0;
}

static void add(char *out, const char *s)
{
    size_t n = strlen(out);
    if (n + strlen(s) + 1 < RECORDS_LINE_MAX) strcpy(out + n, s);
}

/* the kinds still lying in the level that `have` lacks, with where; returns how many */
static int missing_here(const game_state *g, int have, char *out)
{
    /* grouped by where they lie: "i början: Prästkrage, Rödklöver; i mitten: ..." */
    int k, i, part, missing = 0;
    for (part = 0; part < 3; part++) {
        int here = 0;
        for (k = 0; k < FLOWER_KINDS; k++) {
            int x = -1;
            for (i = 0; i < MAX_PICKUPS && x < 0; i++) {
                const pickup_t *f = &g->pickups[i];
                if (f->active && f->kind == PICKUP_FLOWER && f->flower == k) x = FX_INT(f->x);
            }
            if (x < 0 || (have & (1 << k)) || (x * 3 / g->level_length > 2 ? 2 : x * 3 / g->level_length) != part) continue;
            if (here++) add(out, ", ");
            else {
                if (missing) add(out, "; ");
                add(out, str_get((string_id)(STR_REC_AT_START + part)));
            }
            add(out, str_get((string_id)(STR_FLOWER_0 + k)));
            missing++;
        }
    }
    return missing;
}

int records_step(records_t *r, const campaign_t *c, char missed[RECORDS_LINE_MAX])
{
    const game_state *g = &c->game;
    int out = records_update(r, c) ? RECORDS_CHANGED : 0;
    if (g->cleared && g->level_id && !c->dreaming && (r->done_id != g->level_id || r->done_tick != g->tick)) {
        r->done_id = g->level_id;
        r->done_tick = g->tick;
        missed[0] = 0;
        add(missed, str_get(STR_REC_MISSED));
        if (!missing_here(g, g->flowers_seen, missed)) missed[0] = 0;
        out |= RECORDS_CLEARED;
    }
    return out;
}

int records_lines(const records_t *r, const campaign_t *c, char out[RECORDS_LINES][RECORDS_LINE_MAX])
{
    const game_state *g = &c->game;
    int have, n = 0, missing;
    if (!g->level_id || c->dreaming || (c->mode != CAMP_PLAY && c->mode != CAMP_DAWN)) return 0;
    /* the kinds still lying here that were never picked in this level: their names and where */
    have = records_mark(r, g->level_id) | g->flowers_seen;
    out[0][0] = 0;
    add(out[0], str_get(STR_REC_FLOWERS));
    missing = missing_here(g, have, out[0]);
    if (missing) n = 1;
    else if ((have & 0x7f) == 0x7f) { out[0][0] = 0; add(out[0], str_get(STR_REC_ALL_FOUND)); n = 1; }
    if (records_mark(r, g->level_id) & RECORDS_WREATH) {
        out[n][0] = 0;
        add(out[n], str_get(STR_REC_WREATH));
        n++;
    }
    if (records_secret_count(r)) {
        char num[16];
        snprintf(num, sizeof num, "%d / 6", records_secret_count(r));
        out[n][0] = 0;
        add(out[n], str_get(STR_REC_SECRETS));
        add(out[n], num);
        n++;
    }
    return n;
}

int records_after_step(records_t *r, const campaign_t *c, void *scene)
{
    scene_t *sc = (scene_t *)scene;
    char missed[RECORDS_LINE_MAX];
    int got = records_step(r, c, missed);
    if (got & RECORDS_CLEARED) snprintf(sc->page_note, sizeof sc->page_note, "%s", missed);
    else if (c->mode == CAMP_PLAY && !c->game.cleared) sc->page_note[0] = 0;
    sc->wreath = c->game.level_id && (records_mark(r, c->game.level_id) & RECORDS_WREATH) != 0;
    return (got & RECORDS_CHANGED) != 0;
}

void records_to_menu(const records_t *r, const campaign_t *c, void *menu)
{
    menu_t *m = (menu_t *)menu;
    char lines[RECORDS_LINES][RECORDS_LINE_MAX];
    int k;
    m->rec_lines = records_lines(r, c, lines);
    for (k = 0; k < m->rec_lines; k++) {
        memcpy(m->rec[k], lines[k], sizeof m->rec[k]); /* (both RECORDS_LINE_MAX) */
        m->rec[k][sizeof m->rec[k] - 1] = 0;
    }
}

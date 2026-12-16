/* Binary level loader. Format: docs/LEVEL_FORMAT.md. Big-endian, read byte by byte so it works on any CPU. */
#include <string.h>
#include "game.h"

#define TAG(a, b, c, d) (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define LEVEL_VERSION 1

typedef struct {
    const uint8_t *p, *end;
    int bad;
} reader;

static uint32_t rd_u32(reader *r)
{
    uint32_t v;
    if (r->end - r->p < 4) { r->bad = 1; return 0; }
    v = ((uint32_t)r->p[0] << 24) | ((uint32_t)r->p[1] << 16) | ((uint32_t)r->p[2] << 8) | r->p[3];
    r->p += 4;
    return v;
}

static uint16_t rd_u16(reader *r)
{
    uint16_t v;
    if (r->end - r->p < 2) { r->bad = 1; return 0; }
    v = (uint16_t)((r->p[0] << 8) | r->p[1]);
    r->p += 2;
    return v;
}

static int32_t rd_i16(reader *r) { return (int16_t)rd_u16(r); }

int level_load(level_t *out, const uint8_t *data, size_t size)
{
    reader r;
    uint32_t sections, i;
    memset(out, 0, sizeof *out);
    r.p = data;
    r.end = data + size;
    r.bad = 0;

    if (rd_u32(&r) != TAG('M', 'S', 'N', 'T')) return -1;
    if (rd_u16(&r) != LEVEL_VERSION) return -2;
    sections = rd_u16(&r);

    for (i = 0; i < sections && !r.bad; i++) {
        uint32_t tag = rd_u32(&r), len = rd_u32(&r);
        reader sec;
        int32_t n, k;
        if (r.bad || (size_t)(r.end - r.p) < len) return -3;
        sec.p = r.p;
        sec.end = r.p + len;
        sec.bad = 0;
        r.p += len;

        if (tag == TAG('M', 'E', 'T', 'A')) {
            out->length = rd_i16(&sec);
            out->ground_y = rd_i16(&sec);
            out->region = rd_i16(&sec);
            out->background = rd_i16(&sec);
        } else if (tag == TAG('G', 'O', 'A', 'L')) {
            out->kind = rd_i16(&sec);
            out->catch_x = rd_i16(&sec);
            if (sec.end - sec.p >= 2) out->vehicle = rd_i16(&sec); /* newer maps: a ride's vehicle */
            if (sec.end - sec.p >= 2) out->scroll = rd_i16(&sec); /* and a chase's moving picture */
        } else if (tag == TAG('S', 'P', 'W', 'N')) {
            for (k = 0; k < 3; k++) out->spawn_x[k] = rd_i16(&sec);
        } else if (tag == TAG('H', 'R', 'S', 'E')) {
            out->horse_x = rd_i16(&sec);
        } else if (tag == TAG('P', 'L', 'A', 'T')) {
            n = rd_u16(&sec);
            if (n > MAX_PLATFORMS) return -4;
            out->platform_count = n;
            for (k = 0; k < n; k++) {
                out->platforms[k].x = rd_i16(&sec);
                out->platforms[k].y = rd_i16(&sec);
                out->platforms[k].w = rd_i16(&sec);
            }
        } else if (tag == TAG('C', 'R', 'T', 'R')) {
            n = rd_u16(&sec);
            if (n > MAX_CREATURES) return -4;
            out->creature_count = n;
            for (k = 0; k < n; k++) {
                out->creatures[k].type = rd_i16(&sec);
                if (out->creatures[k].type < 0 || out->creatures[k].type >= CREATURE_KINDS) return -4;
                out->creatures[k].x = rd_i16(&sec);
                out->creatures[k].y = rd_i16(&sec);
                out->creatures[k].platform = rd_i16(&sec);
            }
        } else if (tag == TAG('W', 'A', 'T', 'R')) {
            n = rd_u16(&sec);
            if (n > MAX_WATERS) return -4;
            out->water_count = n;
            for (k = 0; k < n; k++) {
                out->waters[k].x0 = rd_i16(&sec);
                out->waters[k].x1 = rd_i16(&sec);
            }
        } else if (tag == TAG('H', 'O', 'L', 'J')) {
            n = rd_u16(&sec);
            for (k = 0; k < n; k++) {
                int32_t w = rd_i16(&sec);
                if (w >= 0 && w < MAX_WATERS) out->holje |= 1 << w;
            }
        } else if (tag == TAG('L', 'I', 'L', 'Y')) {
            n = rd_u16(&sec);
            if (n > MAX_LILIES) return -4;
            out->lily_count = n;
            for (k = 0; k < n; k++) {
                out->lilies[k].x = rd_i16(&sec);
                out->lilies[k].w = rd_i16(&sec);
                out->lilies[k].beat = rd_i16(&sec);
                if (out->lilies[k].beat < 0 || out->lilies[k].beat > LILY_SOFT) out->lilies[k].beat = 0;
            }
        } else if (tag == TAG('R', 'I', 'D', 'E')) {
            n = rd_u16(&sec);
            if (n > MAX_OBSTACLES) return -4;
            out->obstacle_count = n;
            for (k = 0; k < n; k++) {
                out->obstacles[k].z = rd_i16(&sec);
                out->obstacles[k].lane = rd_i16(&sec);
                out->obstacles[k].type = rd_i16(&sec);
                if (out->obstacles[k].lane < 0 || out->obstacles[k].lane >= RIDE_LANES) out->obstacles[k].lane = 1;
                if (out->obstacles[k].type < 0 || out->obstacles[k].type >= RIDE_KINDS) out->obstacles[k].type = RIDE_ROCK;
            }
        } else if (tag == TAG('T', 'O', 'M', 'T')) {
            n = rd_u16(&sec);
            if (n > MAX_TOMTE_STOPS) return -4;
            out->tomte_count = n;
            for (k = 0; k < n; k++) {
                out->tomte_x[k] = rd_i16(&sec);
                out->tomte_tip[k] = rd_i16(&sec);
            }
        } else if (tag == TAG('R', 'A', 'D', 'E')) {
            n = rd_u16(&sec);
            if (n > MAX_RADE_STOPS) return -4;
            out->rade_count = n;
            for (k = 0; k < n; k++) out->rade_x[k] = rd_i16(&sec);
        } else if (tag == TAG('W', 'R', 'N', 'G')) {
            n = rd_u16(&sec);
            if (n > MAX_WRONG_PATHS) return -4;
            out->wrong_count = n;
            for (k = 0; k < n; k++) {
                out->wrongs[k].x0 = rd_i16(&sec);
                out->wrongs[k].y0 = rd_i16(&sec);
                out->wrongs[k].x1 = rd_i16(&sec);
                out->wrongs[k].y1 = rd_i16(&sec);
            }
        } else if (tag == TAG('S', 'T', 'O', 'N')) {
            n = rd_u16(&sec);
            if (n > MAX_STONES) return -4;
            out->stone_count = n;
            for (k = 0; k < n; k++) {
                out->stones[k].x = rd_i16(&sec);
                out->stones[k].y = rd_i16(&sec);
                out->stones[k].goal_x = rd_i16(&sec);
                /* added later: wedged until a belly flop; an older file has 6 bytes a stone */
                out->stones[k].stuck = len == 2 + 6 * (uint32_t)n ? 0 : rd_i16(&sec);
            }
        } else if (tag == TAG('P', 'L', 'T', 'E')) {
            n = rd_u16(&sec);
            if (n > MAX_PLATES) return -4;
            out->plate_count = n;
            for (k = 0; k < n; k++) {
                out->plates[k].x0 = rd_i16(&sec);
                out->plates[k].x1 = rd_i16(&sec);
                out->plates[k].gate = rd_i16(&sec);
                /* added later: its top and the latch; an older file (6 bytes a plate) has them on the
                   ground. Later still a sound place's sound (12 bytes a plate) */
                if (len == 2 + 6 * (uint32_t)n) {
                    out->plates[k].y = out->ground_y;
                } else {
                    out->plates[k].y = rd_i16(&sec);
                    out->plates[k].latch = rd_i16(&sec);
                    if (len == 2 + 12 * (uint32_t)n) out->plates[k].chime = rd_i16(&sec);
                }
            }
        } else if (tag == TAG('G', 'A', 'T', 'E')) {
            n = rd_u16(&sec);
            if (n > MAX_GATES) return -4;
            out->gate_count = n;
            for (k = 0; k < n; k++) {
                out->gates[k].x = rd_i16(&sec);
                out->gates[k].top = rd_i16(&sec);
                /* added later: a heap's crack; an older file has 4 bytes a gate */
                out->gates[k].crack = len == 2 + 4 * (uint32_t)n ? 0 : rd_i16(&sec);
                /* later still: a gärdesgård (8 bytes a gate) */
                out->gates[k].fence = len >= 2 + 8 * (uint32_t)n ? rd_i16(&sec) : 0;
                /* later still: a gate up on a shelf, with its bottom (10 bytes a gate) */
                out->gates[k].bottom = len == 2 + 10 * (uint32_t)n ? rd_i16(&sec) : 0;
            }
        } else if (tag == TAG('S', 'H', 'L', 'F')) {
            n = rd_u16(&sec);
            if (n > MAX_SHELVES) return -4;
            out->shelf_count = n;
            for (k = 0; k < n; k++) {
                out->shelves[k].x = rd_i16(&sec);
                out->shelves[k].y = rd_i16(&sec);
                out->shelves[k].w = rd_i16(&sec);
                out->shelves[k].h = rd_i16(&sec);
            }
        } else if (tag == TAG('C', 'A', 'V', 'E')) {
            n = rd_u16(&sec);
            if (n > MAX_CAVES) return -4;
            out->cave_count = n;
            for (k = 0; k < n; k++) {
                out->caves[k].x0 = rd_i16(&sec);
                out->caves[k].x1 = rd_i16(&sec);
                out->caves[k].roof = rd_i16(&sec);
            }
        } else if (tag == TAG('B', 'U', 'S', 'H')) {
            n = rd_u16(&sec);
            if (n > MAX_BUSHES) return -4;
            out->bush_count = n;
            for (k = 0; k < n; k++) {
                out->bush_x0[k] = rd_i16(&sec);
                out->bush_x1[k] = rd_i16(&sec);
            }
        } else if (tag == TAG('T', 'R', 'A', 'P')) {
            n = rd_u16(&sec);
            if (n > MAX_TRAPS) return -4;
            out->trap_count = n;
            for (k = 0; k < n; k++) {
                out->trap_x[k] = rd_i16(&sec);
                out->trap_kind[k] = rd_i16(&sec);
            }
        } else if (tag == TAG('Q', 'U', 'A', 'G')) {
            n = rd_u16(&sec);
            if (n > MAX_QUAGS) return -4;
            out->quag_count = n;
            for (k = 0; k < n; k++) {
                out->quag_x0[k] = rd_i16(&sec);
                out->quag_x1[k] = rd_i16(&sec);
            }
        } else if (tag == TAG('F', 'O', 'G', ' ')) {
            n = rd_u16(&sec);
            if (n > MAX_FOGS) return -4;
            out->fog_count = n;
            for (k = 0; k < n; k++) {
                out->fog_x0[k] = rd_i16(&sec);
                out->fog_x1[k] = rd_i16(&sec);
            }
        } else if (tag == TAG('D', 'A', 'R', 'K')) {
            out->dark = 1;
            out->lantern_x = rd_i16(&sec);
            out->lantern_y = rd_i16(&sec);
        } else if (tag == TAG('C', 'H', 'K', 'P')) {
            n = rd_u16(&sec);
            if (n > MAX_CHECKPOINTS) return -4;
            out->check_count = n;
            for (k = 0; k < n; k++) out->check_x[k] = rd_i16(&sec);
        } else if (tag == TAG('S', 'E', 'E', 'D')) {
            n = rd_u16(&sec);
            if (n > MAX_SEED_SPOTS) return -4;
            out->seed_count = n;
            for (k = 0; k < n; k++) {
                out->seeds[k].x = rd_i16(&sec);
                out->seeds[k].y = rd_i16(&sec);
                out->seeds[k].regrow = 0;
            }
        } else if (tag == TAG('W', 'I', 'N', 'D')) {
            n = rd_u16(&sec);
            if (n > MAX_WINDS) return -4;
            out->wind_count = n;
            for (k = 0; k < n; k++) {
                out->winds[k].x0 = rd_i16(&sec);
                out->winds[k].y0 = rd_i16(&sec);
                out->winds[k].x1 = rd_i16(&sec);
                out->winds[k].y1 = rd_i16(&sec);
                out->winds[k].lift = rd_i16(&sec);
            }
        } else if (tag == TAG('P', 'I', 'C', 'K')) {
            n = rd_u16(&sec);
            if (n > MAX_PICKUPS) return -4;
            out->pickup_count = n;
            for (k = 0; k < n; k++) {
                out->pickups[k].kind = rd_i16(&sec);
                out->pickups[k].flower = rd_i16(&sec);
                out->pickups[k].x = rd_i16(&sec);
                out->pickups[k].y = rd_i16(&sec);
            }
        } else if (tag == TAG('M', 'U', 'S', 'H')) {
            n = rd_u16(&sec);
            if (n > MAX_MUSHROOMS) return -4;
            out->mush_count = n;
            for (k = 0; k < n; k++) {
                out->mush_x[k] = rd_i16(&sec);
                out->mush_y[k] = rd_i16(&sec);
            }
        } else if (tag == TAG('P', 'I', 'T', 'S')) {
            n = rd_u16(&sec);
            if (n > MAX_PITS) return -4;
            out->pit_count = n;
            for (k = 0; k < n; k++) {
                out->pit_x0[k] = rd_i16(&sec);
                out->pit_x1[k] = rd_i16(&sec);
            }
        } else if (tag == TAG('M', 'O', 'V', 'E')) {
            n = rd_u16(&sec);
            if (n > MAX_MOVERS) return -4;
            out->mover_count = n;
            for (k = 0; k < n; k++) {
                out->movers[k].plat = rd_i16(&sec);
                out->movers[k].kind = rd_i16(&sec);
                out->movers[k].range = rd_i16(&sec);
                out->movers[k].period = rd_i16(&sec);
                if (out->movers[k].kind < MOVER_X || out->movers[k].kind > MOVER_FALL) return -4;
                if (out->movers[k].kind != MOVER_FALL && out->movers[k].period <= 0) return -4;
            }
        } else if (tag == TAG('S', 'S', 'A', 'W')) {
            n = rd_u16(&sec);
            if (n > MAX_SEESAWS) return -4;
            out->seesaw_count = n;
            for (k = 0; k < n; k++) {
                out->seesaws[k].x = rd_i16(&sec);
                out->seesaws[k].y = rd_i16(&sec);
                out->seesaws[k].w = rd_i16(&sec);
            }
        } else if (tag == TAG('N', 'E', 'S', 'T')) {
            n = rd_u16(&sec);
            if (n > MAX_NESTS) return -4;
            out->nest_count = n;
            for (k = 0; k < n; k++) {
                out->nests[k].x = rd_i16(&sec);
                out->nests[k].y = rd_i16(&sec);
                out->nests[k].gives = rd_i16(&sec);
                out->nests[k].flower = rd_i16(&sec);
                if (out->nests[k].flower < 0 || out->nests[k].flower >= FLOWER_KINDS) out->nests[k].flower = 0;
            }
        } else if (tag == TAG('R', 'O', 'L', 'L')) {
            n = rd_u16(&sec);
            if (n > MAX_ROLLERS) return -4;
            out->roller_count = n;
            for (k = 0; k < n; k++) {
                out->roller_x[k] = rd_i16(&sec);
                out->roller_every[k] = rd_i16(&sec);
                if (out->roller_every[k] < STEPS_PER_SECOND) out->roller_every[k] = STEPS_PER_SECOND;
            }
        } else if (tag == TAG('P', 'I', 'N', 'E')) {
            n = rd_u16(&sec);
            if (n > MAX_PINES) return -4;
            out->pine_count = n;
            for (k = 0; k < n; k++) {
                out->pine_x[k] = rd_i16(&sec);
                out->pine_y[k] = rd_i16(&sec);
            }
        } else if (tag == TAG('B', 'U', 'R', 'R')) {
            n = rd_u16(&sec);
            if (n > MAX_BURROWS) return -4;
            out->burrow_count = n;
            for (k = 0; k < n; k++) {
                out->burrow_x0[k] = rd_i16(&sec);
                out->burrow_x1[k] = rd_i16(&sec);
                out->burrow_berries[k] = rd_i16(&sec);
            }
        }
        /* Unknown sections are skipped, so newer tools can add data older games ignore. */
        if (sec.bad) return -5;
    }
    if (r.bad) return -5;
    if (out->length <= 0 || out->ground_y <= 0) return -6;
    return 0;
}

/* Maran's dream (mara.c): the level the other way round. x becomes length - x, so the players
   run back towards the level's start; only the ground, the water, the pads, the platforms and
   the seeds and updrafts stay, and only the water that has pads. Who and what lived there is gone, and so are the gates
   and the shelf of the split ways (with no plates or gates it would only be a roof over the way). */
void level_mirror(level_t *lv)
{
    int32_t L = lv->length, i, t;
    for (i = 0; i < lv->platform_count; i++) lv->platforms[i].x = L - lv->platforms[i].x - lv->platforms[i].w;
    for (i = 0; i < lv->water_count; i++) {
        t = lv->waters[i].x0;
        lv->waters[i].x0 = L - lv->waters[i].x1;
        lv->waters[i].x1 = L - t;
    }
    /* the hölje marks follow their water round */
    for (i = t = 0; i < lv->water_count; i++)
        if (lv->holje & (1 << i)) t |= 1 << (lv->water_count - 1 - i);
    lv->holje = t;
    /* the water and the pads from the left again, as the rest of the core expects them */
    for (i = 0; i < lv->water_count / 2; i++) {
        water_t w = lv->waters[i];
        lv->waters[i] = lv->waters[lv->water_count - 1 - i];
        lv->waters[lv->water_count - 1 - i] = w;
    }
    for (i = 0; i < lv->lily_count; i++) lv->lilies[i].x = L - lv->lilies[i].x - lv->lilies[i].w;
    /* water with no pads, that Lasse wades through with her on his shoulders: dry in the dream */
    {
        int32_t holje = 0;
        for (i = t = 0; i < lv->water_count; i++) {
            int j, pads = 0;
            for (j = 0; j < lv->lily_count; j++)
                if (lv->lilies[j].x >= lv->waters[i].x0 && lv->lilies[j].x < lv->waters[i].x1) pads = 1;
            if (!pads) continue;
            if (lv->holje & (1 << i)) holje |= 1 << t;
            lv->waters[t++] = lv->waters[i];
        }
        lv->water_count = t;
        lv->holje = holje;
    }
    for (i = 0; i < lv->lily_count / 2; i++) {
        lily_t l = lv->lilies[i];
        int32_t beat = l.beat; /* the beats stay in the order one steps on the pads */
        lv->lilies[i] = lv->lilies[lv->lily_count - 1 - i];
        lv->lilies[lv->lily_count - 1 - i] = l;
        lv->lilies[lv->lily_count - 1 - i].beat = lv->lilies[i].beat;
        lv->lilies[i].beat = beat;
    }
    for (i = 0; i < lv->seed_count; i++) lv->seeds[i].x = L - lv->seeds[i].x;
    for (i = 0; i < lv->wind_count; i++) {
        t = lv->winds[i].x0;
        lv->winds[i].x0 = L - lv->winds[i].x1;
        lv->winds[i].x1 = L - t;
    }
    lv->creature_count = lv->pickup_count = lv->obstacle_count = 0;
    lv->tomte_count = lv->rade_count = lv->wrong_count = lv->check_count = 0;
    lv->stone_count = lv->plate_count = lv->gate_count = lv->cave_count = lv->bush_count = lv->fog_count = lv->quag_count = lv->trap_count = 0;
    lv->shelf_count = 0;
    /* the platform game's obstacles: the logs lie still where the map put them, and the rest is gone */
    lv->mush_count = lv->pit_count = lv->mover_count = lv->seesaw_count = lv->nest_count = 0;
    lv->roller_count = lv->pine_count = lv->burrow_count = 0;
    lv->dark = 0;
    lv->lantern_x = lv->lantern_y = 0;
    lv->horse_x = 0;
    lv->catch_x = 0;
    lv->spawn_x[0] = DREAM_SPAWN_X;
    lv->spawn_x[1] = DREAM_SPAWN_X - 50;
    lv->spawn_x[2] = DREAM_MOSS_START;
}

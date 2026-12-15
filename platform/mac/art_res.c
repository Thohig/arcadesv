/*
 * A region's own pictures on the Mac: read from the application's resource fork, a region's
 * parts at a time, so that only the shared pictures and what one region shows are in memory
 * (docs/planer/PLAN_SPELET.md, "Minne på Mac"). Resource 'ARTR' 128 + slot * ART_PARTS + part holds
 * the part that tools/bilder/build_assets.py writes as platform/mac/art_r<slot>_<part>.bin: "ARTR",
 * the number of rows, the rows' offsets and the run-length codes, all big-endian like the
 * PowerPC.
 *
 * Three parts can be held: the region's midsommar pictures, its Christmas pictures and one
 * pair's story pages in one season. The scene asks for the region when the level's region
 * changes, which the game does behind a story page, and for the others the first time it
 * draws one of their pictures.
 */
#include <Memory.h>
#include <Resources.h>
#include <string.h>

#include "art_data.h"

#define ART_RES_TYPE 'ARTR'
#define ART_RES_BASE 128

enum { HOLD_REGION, HOLD_JUL, HOLD_PAGES, HOLDS };

static Handle held[HOLDS];
static int held_id[HOLDS] = { -1, -1, -1 };

/* For "MSNT timing" (main.c): the most bytes of pictures held at once, and the parts that
   could not be read (most likely: not enough memory). */
long art_res_held_max;
int art_res_misses;

static void let_go(int k)
{
    if (!held[k]) return;
    HUnlock(held[k]);
    ReleaseResource(held[k]);
    held[k] = NULL;
    held_id[k] = -1;
}

int art_region_open(int slot, int part, art_region_pixels *out)
{
    Handle h;
    const uint8_t *p;
    uint32_t rows;
    int k, id;
    if (slot < 0 || slot >= ART_REGIONS || part < 0 || part >= ART_PARTS) return -1;
    k = part == ART_PART_MIDSOMMAR ? HOLD_REGION : part == ART_PART_JUL ? HOLD_JUL : HOLD_PAGES;
    id = ART_RES_BASE + slot * ART_PARTS + part;
    if (!held[k] || held_id[k] != id) {
        /* first, so that their memory can hold the next: a new region lets every part go */
        if (k == HOLD_REGION) {
            let_go(HOLD_PAGES);
            let_go(HOLD_JUL);
        }
        let_go(k);
        h = GetResource(ART_RES_TYPE, (short)id);
        if (!h || !*h) {
            art_res_misses++;
            return -1;
        }
        HNoPurge(h);
        MoveHHi(h);
        HLock(h);
        held[k] = h;
        held_id[k] = id;
        {
            long sum = 0;
            int i;
            for (i = 0; i < HOLDS; i++)
                if (held[i]) sum += GetHandleSize(held[i]);
            if (sum > art_res_held_max) art_res_held_max = sum;
        }
    }
    p = (const uint8_t *)*held[k];
    if (GetHandleSize(held[k]) < 8 || memcmp(p, "ARTR", 4) != 0) {
        let_go(k);
        return -1;
    }
    memcpy(&rows, p + 4, 4); /* big-endian, as the machine */
    out->rows = (const uint32_t *)(p + 8);
    out->data = p + 8 + 4 * rows;
    return 0;
}

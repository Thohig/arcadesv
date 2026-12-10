/*
 * A region's own pictures on the Mac: read from the application's resource fork, one region
 * at a time, so that only the shared pictures and one region's are in memory
 * (docs/PLAN_SPELET.md, "Minne på Mac"). Resource 'ARTR' 128 + slot holds the block that
 * tools/build_assets.py writes as platform/mac/art_r<slot>.bin: "ARTR", the number of rows,
 * the rows' offsets and the run-length codes, all big-endian like the PowerPC.
 *
 * The scene asks for a region when the level's region changes, which the game does behind a
 * story page, so the moment the disk takes is not seen in play.
 */
#include <Memory.h>
#include <Resources.h>
#include <string.h>

#include "art_data.h"

#define ART_RES_TYPE 'ARTR'
#define ART_RES_BASE 128

static Handle held;
static int held_slot = -1;

static void let_go(void)
{
    if (!held) return;
    HUnlock(held);
    ReleaseResource(held);
    held = NULL;
    held_slot = -1;
}

int art_region_open(int slot, art_region_pixels *out)
{
    Handle h;
    const uint8_t *p;
    uint32_t rows;
    if (slot < 0 || slot >= ART_REGIONS) return -1;
    if (!held || held_slot != slot) {
        let_go(); /* first, so that its memory can hold the next */
        h = GetResource(ART_RES_TYPE, (short)(ART_RES_BASE + slot));
        if (!h || !*h) return -1;
        HNoPurge(h);
        MoveHHi(h);
        HLock(h);
        held = h;
        held_slot = slot;
    }
    p = (const uint8_t *)*held;
    if (GetHandleSize(held) < 8 || memcmp(p, "ARTR", 4) != 0) {
        let_go();
        return -1;
    }
    memcpy(&rows, p + 4, 4); /* big-endian, as the machine */
    out->rows = (const uint32_t *)(p + 8);
    out->data = p + 8 + 4 * rows;
    return 0;
}

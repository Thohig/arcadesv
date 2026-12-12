/*
 * Records the player keeps between chases (only this machine's; never part of the rules):
 * which kinds of flowers have ever been picked in each level, the wreath for a level where all
 * seven kinds and every stolen sound were found in one go, and the hidden music boxes found.
 * The pause menu shows them for the level being played, with where the flowers still missing
 * lie. Saved apart from the chase ("MSNR", version, the boxes, then the level ids and marks).
 */
#ifndef MSNT_RECORDS_H
#define MSNT_RECORDS_H

#include <stdint.h>
#include "campaign.h"

#define RECORDS_MAX 32
#define RECORDS_BYTES (4 + 1 + 1 + 1 + RECORDS_MAX * 2)
#define RECORDS_WREATH 0x80 /* in a level's mark; bits 0..6: the flower kinds */
#define RECORDS_LINES 3
#define RECORDS_LINE_MAX 320

typedef struct {
    int32_t secrets; /* bit r - 1: region r's hidden music box */
    int32_t count;
    uint8_t id[RECORDS_MAX], mark[RECORDS_MAX];
    /* not saved: the level clear already seen by records_step */
    int32_t done_id, done_tick;
} records_t;

/* From the level being played (or just cleared) in c. Returns 1 if the records changed. */
int records_update(records_t *r, const campaign_t *c);
int records_mark(const records_t *r, int32_t level_id);
int records_secret_count(const records_t *r);
void records_pack(const records_t *r, uint8_t out[RECORDS_BYTES]);
int records_unpack(records_t *r, const uint8_t *in, int n); /* 0 on success; r empty otherwise */
/* The pause menu's lines about the level being played: the flowers still missing here and
   about where they lie, the wreath, the boxes. Returns how many (0 outside a level). */
/* After every campaign step: records_update, and when a level was just cleared the flowers
   left lying in it, never picked there, into `missed` ("" none). Returns RECORDS_CHANGED
   (save them) | RECORDS_CLEARED (a level was just cleared). */
enum { RECORDS_CHANGED = 1, RECORDS_CLEARED = 2 };
int records_step(records_t *r, const campaign_t *c, char missed[RECORDS_LINE_MAX]);
/* For the 8-bit shells, after every campaign step: records_step, the wreath by the level's
   name, and the note on the page after a level. Returns 1 if the records should be saved. */
int records_after_step(records_t *r, const campaign_t *c, void *scene);
/* The pause menu's lines into the menu (menu_t: rec, rec_lines). */
void records_to_menu(const records_t *r, const campaign_t *c, void *menu);
int records_lines(const records_t *r, const campaign_t *c, char out[RECORDS_LINES][RECORDS_LINE_MAX]);

#endif

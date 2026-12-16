/*
 * The film of the whole game: the computer plays every figure through the campaign from the first page to
 * the last, as tools/prov/campaign_run.c does, at a pace a person can watch. The story pages stay up
 * long enough to be read, they stand still once a region so Maran can come, and every region's
 * bonus level is opened (a cheat: the bouquet is given at the region's last level if the players
 * have not picked one themselves). Shared by the web page's film mode (web_api.c, index.html?film)
 * and the Mac's pictures (tools/film/film_mac.c), so both films play the same game.
 */
#ifndef MSNT_FILM_H
#define MSNT_FILM_H

#include "campaign.h"
#include "bot.h"

#define FILM_PAGE_STEPS 400 /* a story page stays up 8 s */
#define FILM_STILL_STEPS (25 * STEPS_PER_SECOND) /* standing still for Maran */

typedef struct {
    bot_t bots[NUM_PLAYERS];
    int32_t last_mode, last_level, last_tick, was_dreaming;
    int32_t still, still_region;
    int32_t steps;
} film_t;

void film_init(film_t *f);
/* The keys of the next step of c, and the cheat; call before campaign_step(c, in). */
void film_inputs(film_t *f, campaign_t *c, input_t in[NUM_PLAYERS]);

#endif

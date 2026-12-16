/* The film of the whole game (film.h). Follows tools/prov/campaign_run.c. */
#include <string.h>
#include "film.h"

void film_init(film_t *f)
{
    memset(f, 0, sizeof *f);
    f->last_mode = -1;
    f->last_level = -2;
    f->last_tick = -1;
}

void film_inputs(film_t *f, campaign_t *c, input_t in[NUM_PLAYERS])
{
    int playing = c->mode == CAMP_PLAY || c->mode == CAMP_BONUS || c->mode == CAMP_DAWN || c->mode == CAMP_LOST || c->mode == CAMP_OUT;
    uint32_t seed = c->seed + (uint32_t)f->steps;
    in[0] = in[1] = in[2] = 0;
    f->steps++;
    if (c->mode != f->last_mode || campaign_scene_level(c) != f->last_level || (playing && c->game.tick < f->last_tick) ||
        c->dreaming != f->was_dreaming) {
        bot_init(&f->bots[0], &BOT_EXPERIENCED, 0, seed);
        bot_init(&f->bots[1], &BOT_EXPERIENCED, 1, seed + 1);
        bot_init(&f->bots[2], &BOT_EXPERIENCED, 2, seed + 2); /* the trio's third */
        if (c->mode == CAMP_PLAY && c->game.night_region != f->still_region) f->still = 0;
    }
    f->last_mode = c->mode;
    f->last_level = campaign_scene_level(c);
    f->was_dreaming = c->dreaming;
    f->last_tick = playing ? c->game.tick : -1;
    if (c->mode == CAMP_PAGE) {
        /* let go first (campaign.c turns on a new press), then turn the page once it has been read */
        if (c->t >= FILM_PAGE_STEPS && c->t % 40 == 0) in[0] = IN_JUMP;
        return;
    }
    if (!playing) return;
    if (c->mode == CAMP_PLAY && !c->dreaming) {
        /* the cheat: every region's bonus level opens, at its last level if not before */
        int lv = c->progress.level, region = LEVELS[lv].region;
        if (!c->game.bouquet && !(c->progress.bonus_open & (1 << (region - 1))) &&
            (lv + 1 >= LEVEL_COUNT || LEVELS[lv + 1].region != region))
            c->game.bouquet = 1;
        /* the cheat: the hidden music box is reached when the first figure passes under it */
        if (c->game.secret_x && !c->game.secret_found) {
            int32_t dx = FX_INT(c->game.players[0].b.x) - c->game.secret_x;
            if (dx > -20 && dx < 20) c->game.secret_found = 1;
        }
        /* once a region, in a platform level where Maran may come, they stand still a while */
        if (c->game.mara_ok && f->still_region != c->game.night_region && c->level.kind == LEVEL_PLATFORM &&
            c->game.tick > 500 && c->game.players[0].b.ground && c->game.players[1].b.ground) {
            if (++f->still > FILM_STILL_STEPS) {
                f->still_region = c->game.night_region;
                f->still = 0;
            }
            return;
        }
    }
    in[0] = bot_input(&f->bots[0], &c->game);
    in[1] = bot_input(&f->bots[1], &c->game);
    if (c->game.player_count > 2) in[2] = bot_input(&f->bots[2], &c->game);
}

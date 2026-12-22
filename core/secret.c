/*
 * The hidden music boxes (one in the first level of each region): a little box of birch bark
 * hanging from a thread, SECRET_Y px over the ground where no platform is near. Nobody reaches
 * it alone; Majken does from Lasse's shoulders or thrown by him. Touched, it plays, and the
 * campaign shows a page of Mosslurven alone with his music box (PAGE_SECRET1 + region - 1),
 * once a chase. Every machine runs this the same: it is part of the rules.
 */
#include "game.h"
#include "tuning.h"

static const struct { int32_t id, x; } SECRETS[] = {
    { 0x11, 1650 }, /* Trädgården 1-1: between the barns, over the meadow */
    { 0x21, 1000 }, /* Skogen 2-1: in a spruce, before the first stair of logs */
    { 0x31, 4700 }, /* Tjärnen 3-1: over the last bank */
    { 0x41, 3800 }, /* Myren 4-1: in a birch on the dry bank after the third pool */
    { 0x51, 2700 }, /* Berget 5-1: under an overhang */
    { 0x61, 4000 }, /* Kullen 6-1: in the old oak */
};

int32_t secret_x_for(int32_t level_id)
{
    size_t i;
    for (i = 0; i < sizeof SECRETS / sizeof SECRETS[0]; i++)
        if (SECRETS[i].id == level_id) return SECRETS[i].x;
    return 0;
}

void secret_step(game_state *s)
{
    int k;
    if (!s->secret_x || s->secret_found || s->dream || s->bonus.on) return;
    for (k = 0; k < s->player_count; k++) {
        const player_t *p = &s->players[k];
        int32_t h = s->ground_y - FX_INT(p->b.y), dx = FX_INT(p->b.x) - s->secret_x;
        /* not one floating by in a bubble, just let go of it (still blinking: the bubble's grace
           holds the find back, though nothing else one does) or down a burrow */
        if (p->resting || p->bubble || p->burrow || p->hurt > 0 || dx < -SECRET_DX || dx > SECRET_DX || h < SECRET_FEET_MIN || h > SECRET_Y + 20) continue;
        s->secret_found = 1;
        game_emit(s, EV_TEXT, STR_SECRET_FOUND, 0, FX(s->secret_x), FX(s->ground_y - SECRET_Y - 30));
        game_emit(s, EV_SOUND, SFX_ALL_FLOWERS, 0, FX(s->secret_x), FX(s->ground_y - SECRET_Y));
        return;
    }
}

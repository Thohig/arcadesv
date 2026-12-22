/*
 * The sounds of the mood (only sounds: nothing here changes the rules). Footsteps, a little
 * different on grass, stone, wood, moss and in water; a short frightened note when a väsen
 * comes close in front of someone; the cheerful one is played where a new kind of flower is
 * picked (actors.c).
 */
#include "game.h"
#include "tuning.h"

static int in_water(const game_state *s, fx x)
{
    int i, px = FX_INT(x);
    for (i = 0; i < s->water_count; i++)
        if (px >= s->waters[i].x0 && px < s->waters[i].x1) return 1;
    return 0;
}

static int surface(const game_state *s, const player_t *p)
{
    const body_t *b = &p->b;
    int up = FX_INT(b->y) < s->ground_y - 2, r = s->night_region;
    if (p->wading || (!up && in_water(s, b->x))) return SFX_STEP_WATER; /* (not on a log over it; the lily pads lie low) */
    if (r == 5) return SFX_STEP_STONE; /* Berget: rock, and the mine */
    if (up) return SFX_STEP_WOOD; /* the platforms: logs, roofs, planks */
    if (r == 2 || r == 4) return SFX_STEP_MOSS; /* needles in Skogen, moss on Myren */
    return SFX_STEP_GRASS;
}

void mood_step(game_state *s)
{
    int k, i, j;
    if (s->bonus.on || s->ride || s->cleared) return;
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        const body_t *b = &p->b;
        fx speed = b->vx < 0 ? -b->vx : b->vx;
        if (p->fear_cool > 0) p->fear_cool--;
        if (p->resting || p->bubble || p->riding || p->horse) continue;
        if (b->ground && speed > STEP_MIN_SPEED) {
            p->stride += speed;
            if (p->stride >= FX(STEP_STRIDE)) {
                p->stride -= FX(STEP_STRIDE);
                game_emit(s, EV_SOUND, surface(s, p), k, b->x, b->y);
            }
        } else {
            p->stride = FX(STEP_STRIDE) / 2; /* the first step comes soon after setting off */
        }
        if (p->fear_cool || s->dream) continue;
        for (i = 0; i < MAX_CREATURES; i++) {
            const creature_t *e = &s->creatures[i];
            fx dx = (e->x - b->x) * b->dir;
            if (!e->active || e->gone || e->stun > 0) continue;
            if (dx > 0 && dx < FX(FEAR_NEAR) && (e->y - b->y < FX(80) && b->y - e->y < FX(80))) {
                game_emit(s, EV_SOUND, SFX_MOOD_FEAR, k, e->x, e->y);
                p->fear_cool = FEAR_COOL;
                for (j = 0; j < s->player_count; j++) s->players[j].fear_cool = FEAR_COOL; /* one note for all */
                break;
            }
        }
    }
}

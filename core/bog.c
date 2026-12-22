/*
 * The dark bog (Myren): the night is so dark there that only the lantern lights it. The
 * lantern lies at the map's "lantern" point at the start; who touches it with empty hands
 * carries it, in one hand, so the other cannot throw, shoot, blow or slide. Attack sets it down
 * where one stands, and a knock drops it. Which of the two carries the light and which one
 * fights is up to them.
 *
 * The dark is drawn by the shells (a fixed mask round the lantern, the lit lanterns along the
 * level and the will-o'-wisps); the core only knows where the lantern is.
 */
#include "game.h"

void lantern_init(game_state *s, const level_t *lv)
{
    s->dark = lv->dark;
    s->lantern_holder = lv->dark ? -1 : -2;
    s->lantern_x = FX(lv->lantern_x);
    s->lantern_y = FX(lv->lantern_y);
    s->lantern_left_by = -1;
}

int lantern_held(const game_state *s, int idx) { return s->lantern_holder == idx; }

void lantern_put_down(game_state *s, int idx)
{
    player_t *p = &s->players[idx];
    if (s->lantern_holder != idx) return;
    s->lantern_holder = -1;
    s->lantern_left_by = idx;
    s->lantern_x = p->b.x;
    /* on the ground or the log under the feet; in the air it falls to the ground */
    s->lantern_y = p->b.ground ? p->b.y : FX(s->ground_y);
    if (over_water(s, s->lantern_x) >= 0 && !p->b.ground) s->lantern_y = FX(s->ground_y);
    game_emit(s, EV_SOUND, SFX_PIP, idx, s->lantern_x, s->lantern_y);
}

void lantern_step(game_state *s)
{
    int k;
    if (s->lantern_holder == -2) return;
    if (s->lantern_holder >= 0) {
        player_t *p = &s->players[s->lantern_holder];
        /* on Bäckahästen in the dark ride (4-2) it is kept: the horse needs no hands */
        if (p->resting || p->bubble || (p->horse && !s->scroll)) lantern_put_down(s, s->lantern_holder);
        else {
            s->lantern_x = p->b.x;
            s->lantern_y = p->b.y;
        }
        return;
    }
    if (s->lantern_left_by >= 0 && fx_abs(s->players[s->lantern_left_by].b.x - s->lantern_x) >= FX(LANTERN_TAKE_DX))
        s->lantern_left_by = -1; /* walked away from it: may take it again */
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        if (k == s->lantern_left_by) continue;
        if (p->seed > 0 || p->resting || p->bubble || p->horse || p->riding || p->hurt > p->grace) continue;
        if (fx_abs(p->b.x - s->lantern_x) >= FX(LANTERN_TAKE_DX) || p->b.y > s->lantern_y + FX_ONE ||
            p->b.y < s->lantern_y - FX(LANTERN_TAKE_DY))
            continue;
        s->lantern_holder = k;
        game_emit(s, EV_TEXT, STR_LANTERN_TAKEN, 0, p->b.x, p->b.y - FX(150));
        game_emit(s, EV_SOUND, SFX_PIP, k, p->b.x, p->b.y);
        break;
    }
}

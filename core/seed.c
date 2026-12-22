/*
 * The giant dandelion seeds (Skogen): they stand at the points of the map's "seeds" layer. Who
 * touches one, with empty hands, carries it over the head for SEED_CARRY_TICKS: holding jump in
 * the air glides under it (body_step), and the updrafts of the "wind" layer lift a glider up to
 * the treetops. Both hands hold the stalk, so there is no throwing, shooting or blowing; attack
 * lets go of it. A knock also blows it away. Where one was taken a new one opens after a while.
 */
#include "game.h"

void seeds_init(game_state *s, const level_t *lv)
{
    int i;
    s->seed_count = lv->seed_count > MAX_SEED_SPOTS ? MAX_SEED_SPOTS : lv->seed_count;
    for (i = 0; i < s->seed_count; i++) s->seeds[i] = lv->seeds[i];
    if (s->player_count > 2 && lv->scroll && lv->kind == LEVEL_PLATFORM && s->seed_count >= 2 && s->seed_count < MAX_SEED_SPOTS) {
        /* the glide (2-2) for the trio: a seed each at the start, the third one as far on from
           the second as the second stands from the first (docs/planer/PLAN_TRE.md) */
        seed_spot_t *d = &s->seeds[s->seed_count++];
        *d = s->seeds[1];
        d->x += s->seeds[1].x - s->seeds[0].x;
    }
    s->wind_count = lv->wind_count > MAX_WINDS ? MAX_WINDS : lv->wind_count;
    for (i = 0; i < s->wind_count; i++) s->winds[i] = lv->winds[i];
}

void seed_let_go(game_state *s, int idx)
{
    player_t *p = &s->players[idx];
    if (p->seed <= 0) return;
    p->seed = 0;
    game_emit(s, EV_TEXT, STR_SEED_GONE, 0, p->b.x, p->b.y - FX(150));
    game_emit(s, EV_SOUND, SFX_BLOW, idx, p->b.x, p->b.y);
}

/* One glides under a seed of one's own, or under the seed of the one on one's shoulders. */
int seed_carried(const game_state *s, int idx)
{
    if (s->players[idx].seed > 0) return 1;
    {
        int r = player_rider(s, idx);
        return player_can(s, idx, CAN_CARRY) && r >= 0 && s->players[r].seed > 0;
    }
}

void seeds_step(game_state *s)
{
    int i, k;
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        if (p->seed <= 0) continue;
        if (p->resting || p->bubble || p->horse) p->seed = 1; /* gone with the next count */
        else if (s->scroll && !s->chase.on) continue; /* the glide: it lasts the whole level */
        if (--p->seed == 0) {
            p->seed = 1;
            seed_let_go(s, k);
        }
    }
    for (i = 0; i < s->seed_count; i++) {
        seed_spot_t *d = &s->seeds[i];
        if (d->regrow > 0) {
            d->regrow--;
            continue;
        }
        for (k = 0; k < s->player_count; k++) {
            player_t *p = &s->players[k];
            if (p->seed > 0 || p->resting || p->bubble || p->horse || p->riding || p->hurt > p->grace) continue;
            if (fx_abs(p->b.x - FX(d->x)) >= FX(SEED_TAKE_DX) || p->b.y > FX(d->y) + FX_ONE || p->b.y < FX(d->y - SEED_TAKE_DY))
                continue;
            p->seed = SEED_CARRY_TICKS;
            d->regrow = SEED_REGROW_TICKS;
            game_emit(s, EV_TEXT, STR_SEED_TAKEN, 0, FX(d->x), FX(d->y - 150));
            game_emit(s, EV_SOUND, SFX_BLOW, k, FX(d->x), FX(d->y));
            break;
        }
    }
}

/*
 * Bäckahästen (Tjärnen, designdokumentet): a pale horse grazing by the water. Whoever lands on
 * its back gets a fast ride, but the horse wants down into the tarn: at the water it dives, and
 * a rider still on it falls in. Jumping off in time, with the horse's speed, carries far out
 * over the water. Then the horse comes back up and grazes again.
 */
#include "game.h"

void horse_init(game_state *s, int32_t home)
{
    horse_t *h = &s->horse;
    h->home = home;
    h->x = FX(home);
    h->y = FX(s->ground_y);
    h->vx = h->vy = 0;
    h->phase = HORSE_GRAZE;
    h->t = 0;
    h->rider = -1;
}

/* The first water ahead of x, or -1. */
static int water_ahead(const game_state *s, fx x)
{
    int w, best = -1;
    for (w = 0; w < s->water_count; w++)
        if (FX(s->waters[w].x0) > x - FX(HORSE_DIVE_AT) && (best < 0 || s->waters[w].x0 < s->waters[best].x0)) best = w;
    return best;
}

void horse_jump_off(game_state *s, int idx)
{
    player_t *p = &s->players[idx];
    horse_t *h = &s->horse;
    p->horse = 0;
    p->b.vx = h->vx;
    p->b.vy = -fx_mul(body_tuning(&p->b)->jump, HORSE_JUMP_MUL);
    p->b.ground = 0;
    p->b.coast = 1; /* the horse's speed carries it: no steering until it lands */
    h->rider = -1;
    game_emit(s, EV_SOUND, SFX_JUMP, idx, p->b.x, p->b.y);
}

/* Landing on its back while it grazes: up on the horse. */
static void try_mount(game_state *s)
{
    horse_t *h = &s->horse;
    int k;
    fx back = h->y - FX(HORSE_BACK);
    for (k = 0; k < NUM_PLAYERS; k++) {
        player_t *p = &s->players[k];
        if (p->horse || p->riding || p->hurt > 0 || p->bubble || p->resting || p->b.ground || p->b.vy < 0) continue;
        if (k == PLAYER_LASSE && s->players[PLAYER_MAJKEN].riding) continue; /* not with her on his shoulders */
        if (fx_abs(p->b.x - h->x) > FX(HORSE_MOUNT_DX) || p->b.y < back || p->b.y > back + FX(24)) continue;
        p->horse = 1;
        p->slide = p->pound = 0;
        p->b.coast = 0;
        h->rider = k;
        h->phase = HORSE_REAR;
        h->t = 0;
        game_emit(s, EV_SOUND, SFX_NEIGH, 0, h->x, h->y);
        game_emit(s, EV_TEXT, STR_HORSE, 0, h->x, h->y - FX(170));
        return;
    }
}

void horse_step(game_state *s)
{
    horse_t *h = &s->horse;
    int i;
    if (!h->home) return;
    h->t++;
    switch (h->phase) {
    case HORSE_GRAZE:
        try_mount(s);
        break;
    case HORSE_REAR:
        if (h->t >= HORSE_REAR_TICKS) {
            h->phase = HORSE_GALLOP;
            h->t = 0;
        }
        break;
    case HORSE_GALLOP: {
        int w = water_ahead(s, h->x);
        h->vx = fx_min(h->vx + HORSE_ACCEL, HORSE_SPEED);
        h->x += h->vx;
        /* it runs straight through the small creatures: they scatter */
        for (i = 0; i < MAX_CREATURES; i++) {
            creature_t *e = &s->creatures[i];
            if (e->active && !e->gone && e->type != CREATURE_CROW && fx_abs(e->x - h->x) < FX(HORSE_SCARE_DX) &&
                fx_abs(e->y - h->y) < FX(30))
                creature_scare(s, e);
        }
        if ((w >= 0 && h->x >= FX(s->waters[w].x0 - HORSE_DIVE_AT)) || (w < 0 && h->t > HORSE_NO_WATER_TICKS)) {
            /* down into the tarn, and the rider with it */
            if (h->rider >= 0) {
                player_t *p = &s->players[h->rider];
                p->horse = 0;
                p->b.vx = h->vx;
                p->b.vy = -VEL(60);
                p->b.ground = 0;
                p->b.coast = 1;
                h->rider = -1;
            }
            h->phase = HORSE_DIVE;
            h->t = 0;
            h->vx = HORSE_DIVE_VX;
            h->vy = -HORSE_DIVE_VY;
            game_emit(s, EV_SOUND, SFX_NEIGH, 1, h->x, h->y);
        }
        break;
    }
    case HORSE_DIVE:
        h->x += h->vx;
        h->vy += GRAVITY;
        h->y += h->vy;
        if (h->y > FX(s->ground_y + 70)) {
            game_emit(s, EV_SPLASH, 1, 0, h->x, FX(s->ground_y + WATER_BELOW));
            game_emit(s, EV_SOUND, SFX_SPLASH, 0, h->x, FX(s->ground_y));
            h->phase = HORSE_GONE;
            h->t = 0;
        }
        break;
    default: /* HORSE_GONE: under the water a while, then back grazing where it was */
        if (h->t >= HORSE_RETURN_TICKS) horse_init(s, h->home);
        break;
    }
    /* the rider sits on its back */
    if (h->rider >= 0) {
        body_t *b = &s->players[h->rider].b;
        b->x = h->x - FX(HORSE_SEAT_BACK);
        b->y = h->y - FX(HORSE_BACK);
        b->vx = h->vx;
        b->vy = 0;
        b->ground = 1;
        b->landed = 0;
        b->dir = 1;
        s->players[h->rider].outside = 0;
    }
}

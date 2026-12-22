/*
 * Bäckahästen (Tjärnen, designdokumentet): a pale horse grazing by the water. Whoever lands on
 * its back gets a fast ride, but the horse wants down into the tarn: at the water it dives, and
 * a rider still on it falls in. Jumping off in time, with the horse's speed, carries far out
 * over the water. Then the horse comes back up and grazes again.
 */
#include "game.h"

/* The ride over the bog (Myren 4-2): a level that moves on by itself, with the horse. There it
   carries both (in the trio all three), dives into every pool, and comes up past it to be mounted again. */
static int bog_ride(const game_state *s) { return s->scroll && !s->chase.on; }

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
    h->rider2 = -1;
    h->bolt = h->calm = h->calm_t = 0;
    if (!h->bolt_next) h->bolt_next = HORSE_BOLT_FIRST;
}

/* The one in front pressed ↓ on its back: on an even beat, three calm a bolting horse. */
void horse_calm_press(game_state *s, int idx)
{
    horse_t *h = &s->horse;
    if (h->bolt <= 0 || h->rider != idx) return;
    if (h->calm > 0 && (h->calm_t < HORSE_BEAT_MIN || h->calm_t > HORSE_BEAT_MAX)) h->calm = 0; /* no beat: again */
    h->calm++;
    h->calm_t = 0;
    game_emit(s, EV_SOUND, SFX_PIP, idx, h->x, h->y);
    if (h->calm >= HORSE_CALM_PRESSES) {
        h->bolt = 0;
        h->calm = 0;
        h->bolt_next = HORSE_BOLT_EVERY;
        game_emit(s, EV_TEXT, STR_HORSE_CALM, 0, h->x, h->y - FX(170));
    }
}

/* The first water ahead of x, or -1. */
static int water_ahead(const game_state *s, fx x)
{
    int w, best = -1;
    for (w = 0; w < s->water_count; w++)
        if (FX(s->waters[w].x0) > x - FX(HORSE_DIVE_AT) && (best < 0 || s->waters[w].x0 < s->waters[best].x0)) best = w;
    return best;
}

/* The trio: the third on its back, behind the two, or -1 (docs/planer/PLAN_TRE.md). */
static int horse_third(const game_state *s)
{
    int k;
    for (k = 0; k < s->player_count; k++)
        if (s->players[k].horse && k != s->horse.rider && k != s->horse.rider2) return k;
    return -1;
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
    if (h->rider2 == idx) h->rider2 = horse_third(s);
    else if (h->rider == idx) {
        h->rider = h->rider2; /* the one behind slides forward */
        h->rider2 = horse_third(s);
    }
    game_emit(s, EV_SOUND, SFX_JUMP, idx, p->b.x, p->b.y);
}

/* Over the bog: whether someone who can still get up is not on its back yet. */
static int waiting_for(const game_state *s)
{
    int k;
    for (k = 0; k < s->player_count; k++) {
        const player_t *p = &s->players[k];
        if (!p->horse && !p->resting && !p->bubble) return 1;
    }
    return 0;
}

/* Landing on its back while it grazes: up on the horse. */
static void try_mount(game_state *s)
{
    horse_t *h = &s->horse;
    int k;
    fx back = h->y - FX(HORSE_BACK);
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        /* (knocked, one does not land on it; let go by the bubble over it, one does) */
        if (p->horse || p->riding || p->hurt > p->grace || p->bubble || p->resting || p->b.ground || p->b.vy < 0) continue;
        if (player_rider(s, k) >= 0) continue; /* not with the other on one's shoulders */
        if (fx_abs(p->b.x - h->x) > FX(HORSE_MOUNT_DX + (h->rider2 >= 0 ? HORSE_SEAT3_BACK : h->rider >= 0 ? HORSE_SEAT2_BACK : 0)) ||
            p->b.y < back || p->b.y > back + FX(24))
            continue;
        p->horse = 1;
        p->slide = p->pound = 0;
        p->b.coast = 0;
        if (h->rider < 0) h->rider = k;
        else if (h->rider2 < 0) h->rider2 = k;
        /* (else the third, behind the two: horse_third) */
        h->t = 0;
        /* over the bog it waits for the others to get up too (a while), elsewhere it is off */
        if (!bog_ride(s) || !waiting_for(s)) h->phase = HORSE_REAR;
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
        if (h->rider >= 0 && h->phase == HORSE_GRAZE && h->t >= HORSE_WAIT_TICKS) {
            h->phase = HORSE_REAR;
            h->t = 0;
        }
        break;
    case HORSE_REAR:
        if (h->t >= HORSE_REAR_TICKS) {
            h->phase = HORSE_GALLOP;
            h->t = 0;
        }
        break;
    case HORSE_GALLOP: {
        int w = water_ahead(s, h->x);
        if (bog_ride(s)) {
            /* now and then it bolts, with a pool far enough ahead to calm it before it */
            if (h->bolt > 0) {
                h->bolt--;
                h->calm_t++;
                if (h->bolt == 0) h->bolt_next = HORSE_BOLT_EVERY;
            } else if (h->bolt_next > 0) {
                h->bolt_next--;
            } else if (w >= 0 && s->waters[w].x0 - FX_INT(h->x) > HORSE_BOLT_ROOM) {
                h->bolt = HORSE_BOLT_TICKS;
                h->calm = h->calm_t = 0;
                game_emit(s, EV_SOUND, SFX_NEIGH, 0, h->x, h->y);
                if (!h->bolt_tip) {
                    h->bolt_tip = 1;
                    game_emit(s, EV_TEXT, STR_HORSE_BOLT, 0, h->x, h->y - FX(170));
                }
            }
        }
        if (h->bolt > 0) h->vx = fx_min(h->vx + HORSE_ACCEL, HORSE_BOLT_SPEED);
        else if (h->vx > HORSE_SPEED) h->vx = fx_max(h->vx - HORSE_ACCEL, HORSE_SPEED);
        else h->vx = fx_min(h->vx + HORSE_ACCEL, HORSE_SPEED);
        h->x += h->vx;
        /* it runs straight through the small creatures: they scatter */
        for (i = 0; i < MAX_CREATURES; i++) {
            creature_t *e = &s->creatures[i];
            if (e->active && !e->gone && !CREATURE_FLIES(e) && fx_abs(e->x - h->x) < FX(HORSE_SCARE_DX) &&
                fx_abs(e->y - h->y) < FX(30))
                creature_scare(s, e);
        }
        if (bog_ride(s) && w < 0 && h->x >= FX(s->catch_x - HORSE_STOP_BEFORE)) {
            /* past the last pool: it stops, and they get down */
            while (h->rider >= 0) horse_jump_off(s, h->rider);
            h->vx = 0;
            h->home = FX_INT(h->x);
            h->phase = HORSE_STAND; /* and is done */
            break;
        }
        if ((w >= 0 && h->x >= FX(s->waters[w].x0 - HORSE_DIVE_AT)) || (w < 0 && !bog_ride(s) && h->t > HORSE_NO_WATER_TICKS)) {
            /* down into the tarn, and the riders with it */
            int k, third = horse_third(s);
            for (k = 0; k < 3; k++) {
                int r = k == 2 ? third : k ? h->rider2 : h->rider;
                player_t *p;
                if (r < 0) continue;
                p = &s->players[r];
                p->horse = 0;
                p->b.vx = h->vx;
                p->b.vy = -VEL(60);
                p->b.ground = 0;
                p->b.coast = 1;
            }
            h->rider = h->rider2 = -1;
            if (bog_ride(s) && w >= 0) h->home = s->waters[w].x1 + HORSE_UP_BEYOND; /* up past this pool */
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
    case HORSE_GONE: /* under the water a while, then back grazing where it was (or past it) */
        if (h->t >= (bog_ride(s) ? HORSE_UP_TICKS : HORSE_RETURN_TICKS)) {
            horse_init(s, h->home);
            if (bog_ride(s)) game_emit(s, EV_TEXT, STR_HORSE_UP, 0, h->x, h->y - FX(170));
        }
        break;
    default: /* HORSE_STAND: over the bog, at the end */
        break;
    }
    /* the riders sit on its back */
    for (i = 0; i < 3; i++) {
        int r = i == 2 ? horse_third(s) : i ? h->rider2 : h->rider;
        body_t *b;
        if (r < 0) continue;
        b = &s->players[r].b;
        b->x = h->x - FX(i == 2 ? HORSE_SEAT3_BACK : i ? HORSE_SEAT2_BACK : HORSE_SEAT_BACK);
        b->y = h->y - FX(HORSE_BACK);
        b->vx = h->vx;
        b->vy = 0;
        b->ground = 1;
        b->landed = 0;
        b->dir = 1;
        s->players[r].outside = 0;
    }
}

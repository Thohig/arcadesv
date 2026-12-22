/*
 * The platform game's obstacles (docs/LEVEL_FORMAT.md): landing on a väsen, the fly agarics that
 * throw one up, the pits, the logs that slide or fall, the seesaws, the nest boxes bumped from
 * below, the stones that roll down at the players, the cones that fall and the burrows the small
 * ones crawl through.
 */
#include "game.h"

int figure_head(int32_t type)
{
    switch (type) {
    case CHAR_LASSE: return 100;
    case CHAR_MAJKEN: return 80;
    case CHAR_STINA: return 66;
    default: return 90;
    }
}

int platform_is_log(const game_state *s, int i) { return i >= 0 && i < s->log_count; }

int pit_at(const game_state *s, fx x)
{
    int i;
    for (i = 0; i < s->pit_count; i++)
        if (x > FX(s->pit_x0[i] + PIT_LIP) && x < FX(s->pit_x1[i] - PIT_LIP)) return i;
    return -1;
}

static int player_index(const game_state *s, const body_t *b)
{
    int k;
    for (k = 0; k < NUM_PLAYERS; k++)
        if (b == &s->players[k].b) return k;
    return -1;
}

/* Who is on their feet in the level, as the obstacles see it */
static int present(const player_t *p) { return !p->resting && !p->bubble && !p->burrow; }

static int stands_on(const body_t *b, const platform_t *p)
{
    return b->ground && b->x > FX(p->x - PLATFORM_EDGE) && b->x < FX(p->x + p->w + PLATFORM_EDGE) && fx_abs(b->y - FX(p->y)) < FX_ONE;
}

static platform_t *add_platform(game_state *s, int32_t x, int32_t y, int32_t w)
{
    platform_t *p;
    if (s->platform_count >= MAX_PLATFORMS) return 0;
    p = &s->platforms[s->platform_count++];
    p->x = x;
    p->y = y;
    p->w = w;
    return p;
}

/* ---------------------------------------------------------------- seesaws */

static int32_t seesaw_half_y(const seesaw_t *w, int right)
{
    int32_t d = FX_ROUND(fx_mul(w->tilt, FX(SEESAW_DROP)));
    return right ? w->y - d : w->y + d;
}

/* Puts both halves where the tilt says, carrying whoever stands on them. */
static void seesaw_place(game_state *s, seesaw_t *w)
{
    int side, k;
    for (side = 0; side < 2; side++) {
        platform_t *p = &s->platforms[w->plat + side];
        int32_t ny = seesaw_half_y(w, side);
        if (ny == p->y) continue;
        for (k = 0; k < NUM_PLAYERS; k++)
            if (stands_on(&s->players[k].b, p)) s->players[k].b.y += FX(ny - p->y);
        p->y = ny;
    }
}

static void seesaws_step(game_state *s)
{
    int i, k;
    for (i = 0; i < s->seesaw_count; i++) {
        seesaw_t *w = &s->seesaws[i];
        int high = w->tilt > 0 ? 1 : w->tilt < 0 ? 0 : -1; /* the half that is up */
        int on[2] = { 0, 0 }, side;
        int hit = -1;
        if (w->thrown < STEPS_PER_SECOND * 4) w->thrown++;
        for (k = 0; k < NUM_PLAYERS; k++) {
            player_t *p = &s->players[k];
            for (side = 0; side < 2; side++) {
                if (!present(p) || !stands_on(&p->b, &s->platforms[w->plat + side])) continue;
                on[side] |= 1 << k;
                if (side == high && p->b.landed >= SEESAW_HIT) hit = k;
            }
        }
        if (hit >= 0) {
            /* a hard landing on the high half: it goes down at once, and the other half throws */
            int other = 1 - high;
            fx up = figure_size(s->players[hit].b.type) >= 2 ? SEESAW_LAUNCH : SEESAW_LAUNCH_LIGHT;
            w->want = high ? -FX_ONE : FX_ONE;
            w->thrown = 0;
            for (k = 0; k < NUM_PLAYERS; k++) {
                player_t *p = &s->players[k];
                if (k == hit || !(on[other] & (1 << k))) continue;
                p->b.vy = -up;
                p->b.ground = 0;
                p->b.coast = 0;
                p->b.coyote = 0;
                p->b.jbuf = 0;
                game_emit(s, EV_SOUND, SFX_JUMP, p->b.type, p->b.x, p->b.y);
                if (!(s->hinder_tips & HTIP_SEESAW)) {
                    s->hinder_tips |= HTIP_SEESAW;
                    game_emit(s, EV_TEXT, STR_SEESAW_THROW, 0, p->b.x, p->b.y - FX(150));
                }
            }
            game_emit(s, EV_SOUND, SFX_KNOCK, hit, FX(w->x + w->w / 2), FX(w->y));
        } else if (high >= 0 && on[high] && !on[1 - high]) {
            w->want = high ? -FX_ONE : FX_ONE; /* weight on the high half alone tips it slowly */
        }
        w->tilt = fx_approach(w->tilt, w->want, w->thrown < 8 ? SEESAW_FAST : SEESAW_SLOW);
        seesaw_place(s, w);
    }
}

/* ---------------------------------------------------------------- set up */

void hinder_init(game_state *s, const level_t *lv)
{
    int i;
    s->log_count = lv->platform_count > MAX_PLATFORMS ? MAX_PLATFORMS : lv->platform_count;
    s->mush_count = lv->mush_count;
    for (i = 0; i < s->mush_count; i++) {
        s->mush_x[i] = lv->mush_x[i];
        s->mush_y[i] = lv->mush_y[i];
    }
    s->pit_count = lv->pit_count;
    for (i = 0; i < s->pit_count; i++) {
        s->pit_x0[i] = lv->pit_x0[i];
        s->pit_x1[i] = lv->pit_x1[i];
    }
    s->mover_count = 0;
    for (i = 0; i < lv->mover_count; i++) {
        const level_mover_t *lm = &lv->movers[i];
        mover_t *m;
        if (lm->plat < 0 || lm->plat >= s->log_count) continue;
        m = &s->movers[s->mover_count++];
        m->plat = lm->plat;
        m->kind = lm->kind;
        m->range = lm->range;
        m->period = lm->period > 0 ? lm->period : 1;
        m->x0 = s->platforms[lm->plat].x;
        m->y0 = s->platforms[lm->plat].y;
        m->t = m->kind == MOVER_FALL ? FALL_FADE : 0;
        m->phase = FALL_STILL;
        m->fy = FX(m->y0);
    }
    /* the boxes and the seesaws are platforms after the map's logs and its shelves */
    s->nest_count = 0;
    for (i = 0; i < lv->nest_count; i++) {
        nest_t *n = &s->nests[s->nest_count];
        n->x = lv->nests[i].x;
        n->y = lv->nests[i].y;
        n->gives = lv->nests[i].gives;
        n->flower = lv->nests[i].flower;
        n->plat = s->platform_count;
        if (!add_platform(s, n->x - NEST_W / 2, n->y - NEST_H, NEST_W)) break;
        s->nest_count++;
    }
    s->seesaw_count = 0;
    for (i = 0; i < lv->seesaw_count; i++) {
        seesaw_t *w = &s->seesaws[s->seesaw_count];
        if (s->platform_count + 2 > MAX_PLATFORMS) break;
        w->x = lv->seesaws[i].x;
        w->y = lv->seesaws[i].y;
        w->w = lv->seesaws[i].w;
        w->plat = s->platform_count;
        w->tilt = w->want = FX_ONE;
        w->thrown = STEPS_PER_SECOND * 4;
        add_platform(s, w->x, seesaw_half_y(w, 0), w->w / 2);
        add_platform(s, w->x + w->w / 2, seesaw_half_y(w, 1), w->w - w->w / 2);
        s->seesaw_count++;
    }
    s->roller_count = lv->roller_count;
    for (i = 0; i < s->roller_count; i++) {
        s->rollers[i].x = lv->roller_x[i];
        s->rollers[i].every = lv->roller_every[i];
    }
    s->pine_count = lv->pine_count;
    for (i = 0; i < s->pine_count; i++) {
        s->pines[i].x = lv->pine_x[i];
        s->pines[i].y = lv->pine_y[i];
        s->pines[i].fy = FX(lv->pine_y[i]);
    }
    s->burrow_count = lv->burrow_count;
    for (i = 0; i < s->burrow_count; i++) {
        s->burrow_x0[i] = lv->burrow_x0[i];
        s->burrow_x1[i] = lv->burrow_x1[i];
        s->burrow_berries[i] = lv->burrow_berries[i];
    }
}

/* ---------------------------------------------------------------- moving and falling logs */

static void carry_riders(game_state *s, int plat, const platform_t *was, int32_t dx, int32_t dy)
{
    int k, i;
    if (!dx && !dy) return;
    for (k = 0; k < NUM_PLAYERS; k++) {
        body_t *b = &s->players[k].b;
        if (!present(&s->players[k]) || !stands_on(b, was)) continue;
        b->x += FX(dx);
        b->y += FX(dy);
    }
    for (i = 0; i < MAX_PICKUPS; i++) {
        pickup_t *f = &s->pickups[i];
        if (!f->active || f->x <= FX(was->x) || f->x >= FX(was->x + was->w) || f->y > FX(was->y) || f->y < FX(was->y - 50)) continue;
        f->x += FX(dx); /* a berry lying on it */
        f->y += FX(dy);
    }
    for (i = 0; i < MAX_CREATURES; i++) {
        creature_t *e = &s->creatures[i];
        if (!e->active || e->gone || e->platform != plat) continue;
        e->x += FX(dx);
        e->home_x += FX(dx);
        e->y += FX(dy);
        e->base_y += FX(dy);
    }
}

void movers_step(game_state *s)
{
    int i, k;
    for (i = 0; i < s->mover_count; i++) {
        mover_t *m = &s->movers[i];
        platform_t *p = &s->platforms[m->plat];
        platform_t was = *p;
        if (s->freeze > 0) continue; /* the pocket watch holds them too */
        if (m->kind == MOVER_FALL) {
            switch (m->phase) {
            case FALL_STILL:
                if (m->t < FALL_FADE) m->t++;
                for (k = 0; k < NUM_PLAYERS; k++)
                    if (present(&s->players[k]) && stands_on(&s->players[k].b, p)) {
                        m->phase = FALL_SHAKING;
                        m->t = 0;
                        game_emit(s, EV_SOUND, SFX_RUSTLE, 0, FX(p->x + p->w / 2), FX(p->y));
                        if (!(s->hinder_tips & HTIP_FALL)) {
                            s->hinder_tips |= HTIP_FALL;
                            game_emit(s, EV_TEXT, STR_LOG_CREAKS, 0, FX(p->x + p->w / 2), FX(p->y - 90));
                        }
                    }
                break;
            case FALL_SHAKING:
                if (++m->t >= FALL_SHAKE) {
                    m->phase = FALL_FALLING;
                    m->t = 0;
                    m->fy = FX(p->y);
                    m->vy = 0;
                    game_emit(s, EV_SOUND, SFX_TUMBLE, 0, FX(p->x + p->w / 2), FX(p->y));
                }
                break;
            case FALL_FALLING:
                m->vy += FALL_GRAVITY;
                m->fy += m->vy;
                p->y = FX_INT(m->fy);
                if (p->y > s->ground_y + FALL_GONE) {
                    m->phase = FALL_GONE_;
                    m->t = 0;
                    p->y = 30000; /* nothing lands on it */
                }
                break;
            default:
                if (++m->t >= FALL_BACK) {
                    m->phase = FALL_STILL;
                    m->t = 0;
                    p->y = m->y0;
                    p->x = m->x0;
                }
                break;
            }
            continue;
        }
        {
            /* to and fro: from where the map put it, `range` away and back, eased at both ends */
            int32_t off;
            fx a;
            m->t = (m->t + 1) % m->period;
            a = (fx)((int64_t)FX(256) * m->t / m->period);
            off = FX_ROUND(fx_mul(FX(m->range), (FX_ONE - fx_sin(a + FX(64))) / 2));
            if (m->kind == MOVER_X) p->x = m->x0 + off;
            else p->y = m->y0 + off;
            carry_riders(s, m->plat, &was, p->x - was.x, p->y - was.y);
        }
    }
}

/* ---------------------------------------------------------------- fly agarics */

fx mush_landing(const game_state *s, fx x, fx old_y, fx y, int *which)
{
    int i;
    for (i = 0; i < s->mush_count; i++) {
        fx top = FX(s->mush_y[i] - MUSH_H);
        if (fx_abs(x - FX(s->mush_x[i])) < FX(MUSH_W / 2 + 2) && old_y <= top + FX_ONE && y >= top) {
            if (which) *which = i;
            return top;
        }
    }
    return 0;
}

/* ---------------------------------------------------------------- nest boxes */

static int free_pickup(game_state *s)
{
    int i;
    for (i = 0; i < MAX_PICKUPS; i++)
        if (!s->pickups[i].active) return i;
    return -1;
}

static void put_pickup(game_state *s, int kind, int flower, int32_t x, int32_t y)
{
    int i = free_pickup(s);
    pickup_t *f;
    if (i < 0) return;
    f = &s->pickups[i];
    f->active = 1;
    f->kind = kind;
    f->flower = flower;
    f->x = FX(x);
    f->y = FX(y);
}

static void nest_give(game_state *s, nest_t *n, int k)
{
    int32_t top = n->y - NEST_H - 4;
    n->used = 1;
    if (n->gives == NEST_FLOWER) {
        put_pickup(s, PICKUP_FLOWER, n->flower, n->x, top);
    } else if (n->gives == NEST_BERRIES) {
        int j;
        for (j = 0; j < NEST_BERRY_COUNT; j++) put_pickup(s, PICKUP_BERRY, 0, n->x + (j - 1) * 30, top - (j == 1 ? 14 : 0));
    } else {
        put_pickup(s, PICKUP_BERRY, 0, n->x, top);
    }
    game_emit(s, EV_SOUND, SFX_KNOCK, k, FX(n->x), FX(n->y));
    if (!(s->hinder_tips & HTIP_NEST)) {
        s->hinder_tips |= HTIP_NEST;
        game_emit(s, EV_TEXT, STR_NEST_BUMP, 0, FX(n->x), FX(n->y - 100));
    }
}

void nests_bump(game_state *s, body_t *b, fx old_y)
{
    int i, k = player_index(s, b);
    fx head;
    if (k < 0 || b->vy >= 0) return;
    head = FX(figure_head(b->type));
    for (i = 0; i < s->nest_count; i++) {
        nest_t *n = &s->nests[i];
        fx bottom = FX(n->y);
        if (fx_abs(b->x - FX(n->x)) >= FX(NEST_W / 2 + 6)) continue;
        if (old_y - head < bottom || b->y - head >= bottom) continue;
        b->y = bottom + head;
        b->vy = 0;
        n->bump = NEST_BUMP;
        if (!n->used) nest_give(s, n, k);
        else game_emit(s, EV_SOUND, SFX_STEP_WOOD, k, FX(n->x), FX(n->y));
    }
}

/* ---------------------------------------------------------------- landing on a väsen */

int stomps_on(const game_state *s, const player_t *p, const creature_t *e)
{
    fx old_y = p->b.y - p->b.vy;
    return !p->b.ground && p->b.vy > 0 && old_y < e->y - FX(STOMP_ABOVE) && p->b.y > e->y - FX(STOMP_TOP) && p->b.y < e->y + FX(4) &&
           fx_abs(game_dx(s, p->b.x, e->x)) < FX(TOUCH_DX) && !CREATURE_LIGHT(e) && !e->gone && !p->horse && present(p);
}

void creature_stomp(game_state *s, int k, creature_t *e)
{
    player_t *p = &s->players[k];
    if (vatte_curled(e)) game_emit(s, EV_SOUND, SFX_KNOCK, k, e->x, e->y); /* off the stone it has become */
    else if (e->stun <= 0) creature_stun(s, e, STUN_FALL);
    p->b.vy = -((p->prev_input & IN_JUMP) ? STOMP_BOUNCE_HELD : STOMP_BOUNCE);
    p->b.ground = 0;
    p->b.coast = 0;
    p->b.coyote = 0;
    p->b.jbuf = 0;
    p->pound = 0; /* a belly flop onto a väsen is a stomp: the bounce is no flop, and no shockwave where it lands */
    p->slide = 0;
    p->stomps++;
    if (!(s->hinder_tips & HTIP_STOMP)) {
        s->hinder_tips |= HTIP_STOMP;
        game_emit(s, EV_TEXT, STR_STOMP, 0, e->x, e->y - FX(90));
    }
}

/* ---------------------------------------------------------------- pits */

void pit_fall(game_state *s, int idx)
{
    player_t *p = &s->players[idx];
    const player_t *o = &s->players[1 - idx];
    int w = pit_at(s, p->b.x);
    int to_other;
    if (w < 0 || p->b.y < FX(s->ground_y + PIT_DEEP)) return;
    to_other = present(o) && pit_at(s, o->b.x) < 0 && o->b.y <= FX(s->ground_y) && !s->lost;
    game_emit(s, EV_SOUND, SFX_TUMBLE, idx, p->b.x, FX(s->ground_y));
    p->slide = p->pound = 0;
    if (!to_other) {
        /* nobody to float back to: up on the edge before the pit */
        p->b.x = FX(s->pit_x0[w] - PIT_EDGE_BACK);
        p->b.y = FX(s->ground_y);
        p->b.vx = p->b.vy = 0;
        p->b.ground = 1;
        player_hurt(s, idx, p->b.x + FX(1));
        return;
    }
    p->b.vx = p->b.vy = 0;
    player_hurt(s, idx, p->b.x);
    if (!p->resting) {
        p->bubble = 1; /* back to the other in a bubble (actors.c, bubble_step) */
        p->outside = 0;
        p->attack = p->blow = 0;
    }
    if (!(s->hinder_tips & HTIP_PIT)) {
        s->hinder_tips |= HTIP_PIT;
        game_emit(s, EV_TEXT, STR_PIT_FALL, 0, o->b.x, o->b.y - FX(160));
    }
}

/* ---------------------------------------------------------------- burrows */

int burrow_mouth(const game_state *s, fx x)
{
    int i;
    for (i = 0; i < s->burrow_count; i++)
        if (fx_abs(x - FX(s->burrow_x0[i])) < FX(BURROW_MOUTH)) return i;
    return -1;
}

void burrow_enter(game_state *s, int idx, int burrow)
{
    player_t *p = &s->players[idx];
    p->burrow = burrow + 1;
    p->burrow_t = 0;
    p->b.vx = p->b.vy = 0;
    p->b.ground = 0;
    p->crawl = p->slide = p->attack = p->blow = 0;
    game_emit(s, EV_SOUND, SFX_RUSTLE, idx, p->b.x, p->b.y);
    if (!(s->hinder_tips & HTIP_BURROW)) {
        s->hinder_tips |= HTIP_BURROW;
        game_emit(s, EV_TEXT, STR_BURROW_IN, 0, p->b.x, p->b.y - FX(110));
    }
}

static int32_t burrow_ticks(const game_state *s, int i)
{
    int32_t t = FX(s->burrow_x1[i] - s->burrow_x0[i]) / BURROW_SPEED;
    return t > BURROW_MIN ? t : BURROW_MIN;
}

int burrow_step(game_state *s, int idx)
{
    player_t *p = &s->players[idx];
    int i = p->burrow - 1;
    int32_t T, dist;
    if (!p->burrow) return 0;
    T = burrow_ticks(s, i);
    dist = s->burrow_x1[i] - s->burrow_x0[i];
    p->burrow_t++;
    p->hurt = 0;
    p->outside = 0;
    p->b.vx = p->b.vy = 0;
    p->b.ground = 0;
    p->b.dir = dist >= 0 ? 1 : -1;
    p->b.x = FX(s->burrow_x0[i]) + (fx)((int64_t)FX(dist) * p->burrow_t / T);
    p->b.y = FX(s->ground_y + BURROW_DEEP);
    if (p->burrow_t < T) return 1;
    /* up at its end with a hop; the first time, with the badger's store */
    p->burrow = 0;
    p->b.x = FX(s->burrow_x1[i]);
    p->b.y = FX(s->ground_y);
    p->b.vy = -BURROW_HOP;
    game_emit(s, EV_SOUND, SFX_RUSTLE, idx, p->b.x, p->b.y);
    if (!s->burrow_looted[i] && s->burrow_berries[i] > 0) {
        int j, n = s->burrow_berries[i];
        s->burrow_looted[i] = 1;
        for (j = 0; j < n; j++)
            put_pickup(s, PICKUP_BERRY, 0, s->burrow_x1[i] + 40 + j * 30, s->ground_y - 20 - (j % 2) * 34);
        game_emit(s, EV_TEXT, STR_BURROW_LOOT, 0, p->b.x, p->b.y - FX(130));
        game_emit(s, EV_SOUND, SFX_MOOD_CHEER, idx, p->b.x, p->b.y);
    }
    return 1;
}

/* ---------------------------------------------------------------- rolling stones */

static void roller_crumble(game_state *s, roller_t *r)
{
    r->on = 0;
    game_emit(s, EV_SOUND, SFX_CLATTER, 0, r->rx, r->ry);
    game_emit(s, EV_SHAKE, 0, 3, r->rx, r->ry);
}

int rollers_key(game_state *s, fx x, fx y)
{
    int i;
    for (i = 0; i < s->roller_count; i++) {
        roller_t *r = &s->rollers[i];
        if (r->on && fx_abs(r->rx - x) < FX(ROLL_R + 16) && fx_abs((r->ry - FX(ROLL_R)) - y) < FX(ROLL_R + 22)) {
            roller_crumble(s, r);
            r->t = r->every; /* the next one comes as after any other stone, not as the first after waking */
            return 1;
        }
    }
    return 0;
}

static fx lead_x(const game_state *s)
{
    fx lead = FX(-30000);
    int k;
    for (k = 0; k < NUM_PLAYERS; k++)
        if (!s->players[k].resting && s->players[k].b.x > lead) lead = s->players[k].b.x;
    return lead;
}

static void rollers_step(game_state *s)
{
    int i, k;
    fx lead = lead_x(s);
    for (i = 0; i < s->roller_count; i++) {
        roller_t *r = &s->rollers[i];
        int awake = lead > FX(r->x - ROLL_WAKE) && lead < FX(r->x - ROLL_NEAR);
        if (s->freeze > 0) continue; /* the pocket watch holds them, and none comes */
        if (!r->on) {
            if (r->t > 0) {
                if (--r->t == 0 && awake) {
                    r->on = 1;
                    r->rx = FX(r->x);
                    r->ry = FX(s->ground_y);
                    r->vy = 0;
                    r->start_x = r->x;
                    game_emit(s, EV_SOUND, SFX_RAIL, 0, r->rx, r->ry);
                    if (!(s->hinder_tips & HTIP_ROLL)) {
                        s->hinder_tips |= HTIP_ROLL;
                        game_emit(s, EV_TEXT, STR_ROLL_COMES, 0, r->rx - FX(80), FX(s->ground_y - 150));
                    }
                }
            } else if (awake) {
                r->t = ROLL_FIRST;
            }
            continue;
        }
        r->rx -= ROLL_SPEED;
        r->turn = (r->turn - (fx)((int64_t)FX(256) * ROLL_SPEED / FX(2 * 314 * ROLL_R / 100))) & (FX(256) - 1); /* (it rolls left) */
        if (pit_at(s, r->rx) >= 0 || over_water(s, r->rx) >= 0 || r->ry > FX(s->ground_y)) {
            r->vy += GRAVITY;
            r->ry += r->vy;
            if (r->ry > FX(s->ground_y + 200)) {
                if (over_water(s, r->rx) >= 0) game_emit(s, EV_SPLASH, 0, -1, r->rx, FX(s->ground_y + WATER_BELOW));
                r->on = 0;
                r->t = r->every;
            }
            continue;
        }
        if (FX(r->start_x) - r->rx > FX(ROLL_RANGE) || r->rx < FX(LEFT_LIMIT)) {
            roller_crumble(s, r);
            r->t = r->every;
            continue;
        }
        for (k = 0; k < NUM_PLAYERS; k++) {
            player_t *p = &s->players[k];
            if (!present(p) || p->horse || p->riding) continue;
            if (fx_abs(p->b.x - r->rx) >= FX(ROLL_R + 8)) continue;
            if (p->b.y <= r->ry - FX(2 * ROLL_R - 4) || p->b.y > r->ry + FX(8)) continue; /* over it: cleared */
            if (player_can(s, k, CAN_BLOCK) && p->b.ground && p->hurt <= 0 && (r->rx - p->b.x) * p->b.dir >= 0) {
                roller_crumble(s, r); /* he stands his ground facing it: it breaks on him */
                p->b.vx = 0;
            } else {
                player_hurt(s, k, r->rx);
            }
            if (!r->on) break;
        }
        if (!r->on) r->t = r->every;
    }
}

/* ---------------------------------------------------------------- falling cones */

static void pines_step(game_state *s)
{
    int i, k;
    for (i = 0; i < s->pine_count; i++) {
        pine_t *c = &s->pines[i];
        switch (c->phase) {
        case PINE_HANG:
            for (k = 0; k < NUM_PLAYERS; k++) {
                const player_t *p = &s->players[k];
                if (present(p) && fx_abs(p->b.x - FX(c->x)) < FX(PINE_WAKE) && p->b.y > FX(c->y)) {
                    c->phase = PINE_SHAKING;
                    c->t = 0;
                    game_emit(s, EV_SOUND, SFX_RUSTLE, 0, FX(c->x), FX(c->y));
                    if (!(s->hinder_tips & HTIP_PINE)) {
                        s->hinder_tips |= HTIP_PINE;
                        game_emit(s, EV_TEXT, STR_PINE_FALLS, 0, FX(c->x), FX(c->y - 30));
                    }
                    break;
                }
            }
            break;
        case PINE_SHAKING:
            if (s->freeze <= 0 && ++c->t >= PINE_SHAKE) {
                c->phase = PINE_FALLING;
                c->fy = FX(c->y);
                c->vy = 0;
            }
            break;
        case PINE_FALLING:
            if (s->freeze > 0) break;
            c->vy += GRAVITY;
            c->fy += c->vy;
            for (k = 0; k < NUM_PLAYERS; k++) {
                player_t *p = &s->players[k];
                if (!present(p) || p->riding) continue;
                if (fx_abs(p->b.x - FX(c->x)) < FX(PINE_HIT) && c->fy > p->b.y - FX(figure_head(p->b.type)) && c->fy < p->b.y) {
                    player_hurt(s, k, FX(c->x));
                    c->phase = PINE_LYING;
                    c->fy = FX(s->ground_y);
                    c->t = 0;
                    break;
                }
            }
            if (c->phase == PINE_FALLING && c->fy >= FX(s->ground_y)) {
                if (pit_at(s, FX(c->x)) >= 0 || over_water(s, FX(c->x)) >= 0) {
                    c->phase = PINE_GROWING; /* gone down there */
                } else {
                    c->phase = PINE_LYING;
                    c->fy = FX(s->ground_y);
                    game_emit(s, EV_SOUND, SFX_STEP_WOOD, 0, FX(c->x), c->fy);
                }
                c->t = 0;
            }
            break;
        case PINE_LYING:
            if (++c->t >= PINE_LIE) {
                c->phase = PINE_GROWING;
                c->t = 0;
            }
            break;
        default:
            if (++c->t >= PINE_GROW) {
                c->phase = PINE_HANG;
                c->t = 0;
                c->fy = FX(c->y);
            }
            break;
        }
    }
}

/* ---------------------------------------------------------------- after the players */

void hinder_step(game_state *s)
{
    int i, k;
    for (i = 0; i < s->mush_count; i++)
        if (s->mush_squash[i] > 0) s->mush_squash[i]--;
    for (i = 0; i < s->nest_count; i++)
        if (s->nests[i].bump > 0) s->nests[i].bump--;
    for (k = 0; k < NUM_PLAYERS; k++)
        if (s->players[k].b.ground) s->players[k].stomps = 0;
    if (s->freeze > 0) return; /* the pocket watch holds seesaws, stones and cones */
    if (s->seesaw_count) seesaws_step(s);
    if (s->roller_count) rollers_step(s);
    if (s->pine_count) pines_step(s);
}

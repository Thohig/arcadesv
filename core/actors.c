/*
 * Players, Mosslurven, small creatures, projectiles, stolen sounds and pickups.
 * Ported from the prototype: playerActions(), mossAI(), combat(), berryCheck() and flowerCheck().
 */
#include "game.h"

static fx feet_dx(fx a, fx b) { return fx_abs(a - b); }

/* ------------------------------------------------------------------ projectiles */

int count_projectiles(const game_state *s, int type)
{
    int i, n = 0;
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (s->projectiles[i].active && s->projectiles[i].type == type) n++;
    return n;
}

static projectile_t *new_projectile(game_state *s, int type, int owner, fx x, fx y, fx vx, fx vy)
{
    int i;
    for (i = 0; i < MAX_PROJECTILES; i++) {
        projectile_t *p = &s->projectiles[i];
        if (!p->active) {
            p->active = 1;
            p->type = type;
            p->owner = owner;
            p->x = x;
            p->y = y;
            p->vx = vx;
            p->vy = vy;
            p->t = 0;
            p->life = 0;
            return p;
        }
    }
    return 0;
}

static void throw_key(game_state *s, int idx)
{
    body_t *b = &s->players[idx].b;
    new_projectile(s, PROJ_KEY, idx, b->x + FX(20) * b->dir, b->y - FX(KEY_HAND_Y), KEY_SPEED * b->dir, -KEY_LIFT);
    game_emit(s, EV_SOUND, SFX_THROW, 0, b->x, b->y);
}

static void shoot_cone(game_state *s, int idx)
{
    body_t *b = &s->players[idx].b;
    new_projectile(s, PROJ_CONE, idx, b->x + FX(16) * b->dir, b->y - FX(CONE_HAND_Y), CONE_SPEED * b->dir, -CONE_LIFT);
    game_emit(s, EV_SOUND, SFX_SHOOT, 0, b->x, b->y);
}

static void blow_dandelion(game_state *s, int idx)
{
    body_t *b = &s->players[idx].b;
    int i;
    for (i = 0; i < SEED_COUNT; i++) {
        fx y = b->y - FX(SEED_HAND_Y) + rng_fx(&s->rng, FX(-6), FX(6));
        fx vx = rng_fx(&s->rng, VEL(120), VEL(260)) * b->dir;
        fx vy = rng_fx(&s->rng, VEL(-60), VEL(20));
        projectile_t *p = new_projectile(s, PROJ_SEED, idx, b->x + FX(18) * b->dir, y, vx, vy);
        if (p) p->life = rng_range(&s->rng, SEED_MIN_LIFE, SEED_MAX_LIFE + 1);
    }
    game_emit(s, EV_TEXT, STR_DANDELION, 0, b->x + FX(50) * b->dir, b->y - FX(110));
    game_emit(s, EV_SOUND, SFX_BLOW, 0, b->x, b->y);
}

/* ------------------------------------------------------------------ creatures */

void creature_stun(game_state *s, creature_t *e, int kind)
{
    if (e->gone) return;
    e->stun = kind == STUN_SLEEP ? STUN_SLEEP_TICKS : STUN_FALL_TICKS;
    e->stun_kind = kind;
    game_emit(s, EV_SOUND, SFX_STUN, kind, e->x, e->y);
}

static void drop_flower(game_state *s, fx x)
{
    int missing[FLOWER_KINDS], n = 0, f, i;
    for (f = 0; f < FLOWER_KINDS; f++) {
        int lying = 0;
        if (s->flowers & (1 << f)) continue;
        for (i = 0; i < MAX_PICKUPS; i++) {
            const pickup_t *p = &s->pickups[i];
            if (p->active && p->kind == PICKUP_FLOWER && p->flower == f) lying = 1;
        }
        if (!lying) missing[n++] = f;
    }
    if (n) f = missing[rng_range(&s->rng, 0, n)];
    else f = rng_range(&s->rng, 0, FLOWER_KINDS);
    for (i = 0; i < MAX_PICKUPS; i++) {
        pickup_t *p = &s->pickups[i];
        if (!p->active) {
            p->active = 1;
            p->kind = PICKUP_FLOWER;
            p->flower = f;
            p->x = x;
            p->y = FX(s->ground_y);
            return;
        }
    }
}

void creature_scare(game_state *s, creature_t *e)
{
    fx mid;
    if (e->gone) return;
    mid = (s->players[0].b.x + s->players[1].b.x) / 2;
    e->gone = 1;
    e->vy = -SCARE_HOP;
    e->vx = (e->x < mid ? -1 : 1) * SCARE_PUSH;
    game_emit(s, EV_SOUND, SFX_SCARE, e->type, e->x, e->y);
    if (rng_chance(&s->rng, SCARE_FLOWER_CHANCE, 100)) drop_flower(s, e->x);
}

void creatures_step(game_state *s)
{
    int i, k;
    for (i = 0; i < MAX_CREATURES; i++) {
        creature_t *e = &s->creatures[i];
        if (!e->active) continue;
        e->t++;
        if (e->gone) {
            e->vy += GRAVITY;
            e->x += e->vx;
            e->y += e->vy;
            if (e->y > FX(CREATURE_REMOVE_Y)) e->active = 0;
            continue;
        } else if (s->freeze > 0) {
            /* the pocket watch holds everything still */
        } else if (e->stun > 0) {
            if (--e->stun == 0) e->stun_kind = STUN_NONE;
        } else if (e->type == CREATURE_VITTRA) {
            fx centre, limit;
            e->x += VITTRA_SPEED * e->dir;
            if (e->platform >= 0) {
                const platform_t *p = &s->platforms[e->platform];
                centre = FX(p->x) + FX(p->w) / 2;
                limit = FX(p->w) / 2 - FX(10);
            } else {
                centre = e->home_x;
                limit = FX(VITTRA_GROUND_RANGE);
            }
            if (fx_abs(e->x - centre) > limit) {
                e->dir = -e->dir;
                e->x += FX(2) * e->dir;
            }
        } else if (e->type == CREATURE_FROG) {
            e->vy += GRAVITY;
            e->x += e->vx;
            e->y += e->vy;
            if (e->y >= e->base_y) {
                e->y = e->base_y;
                e->vx = 0;
                e->vy = 0;
                if (++e->hop > FROG_HOP_TICKS) {
                    e->hop = 0;
                    if (fx_abs(e->x - e->home_x) > FX(FROG_RANGE)) e->dir = e->x > e->home_x ? -1 : 1;
                    else if (rng_chance(&s->rng, 1, 2)) e->dir = -e->dir;
                    e->vx = FROG_HOP_VX * e->dir;
                    e->vy = -FROG_HOP_VY;
                }
            }
        } else if (e->type == CREATURE_CROW) {
            e->x += CROW_SPEED * e->dir;
            e->y = e->base_y + CROW_AMPLITUDE * fx_sin(CROW_ANGLE_STEP * e->t);
            if (fx_abs(e->x - e->home_x) > FX(CROW_RANGE)) e->dir = -e->dir;
        }

        /* Touching a player. */
        for (k = 0; k < NUM_PLAYERS; k++) {
            player_t *p = &s->players[k];
            if (e->gone) break;
            if (feet_dx(p->b.x, e->x) < FX(TOUCH_DX) &&
                fx_abs((p->b.y - FX(30)) - (e->y - FX(12))) < FX(TOUCH_DY)) {
                if (p->slide > 0 || p->pound) { creature_scare(s, e); continue; }
                if (e->stun > 0 || s->freeze > 0) continue;
                player_hurt(s, k, e->x);
            }
        }
    }
}

/* ------------------------------------------------------------------ players */

void player_hurt(game_state *s, int idx, fx from_x)
{
    player_t *p = &s->players[idx];
    if (p->hurt > 0) return;
    p->hurt = HURT_TICKS;
    p->b.vx = (p->b.x < from_x ? -1 : 1) * HURT_PUSH;
    p->b.vy = -HURT_HOP;
    p->b.ground = 0;
    p->pound = 0;
    p->slide = 0;
    p->horses--;
    game_emit(s, EV_SOUND, SFX_HURT, idx, p->b.x, p->b.y);
    if (p->horses <= 0) {
        const player_t *o = &s->players[1 - idx];
        p->horses = MAX_HORSES;
        p->b.x = o->b.x - FX(RESPAWN_OFFSET) * o->b.dir;
        p->b.y = o->b.y;
        p->b.vx = 0;
        p->b.vy = -RESPAWN_HOP;
        if (s->flowers) {
            int have[FLOWER_KINDS], n = 0, f;
            for (f = 0; f < FLOWER_KINDS; f++)
                if (s->flowers & (1 << f)) have[n++] = f;
            s->flowers &= ~(1 << have[rng_range(&s->rng, 0, n)]);
        }
        game_emit(s, EV_TEXT, idx == PLAYER_LASSE ? STR_LASSE_RESPAWN : STR_MAJKEN_RESPAWN, 0,
                  p->b.x, p->b.y - FX(150));
    }
}

static void shockwave(game_state *s, player_t *p)
{
    int i;
    game_emit(s, EV_SHAKE, 0, 10, p->b.x, p->b.y);
    game_emit(s, EV_SHOCKWAVE, 0, 0, p->b.x, p->b.y);
    game_emit(s, EV_SOUND, SFX_POUND, 0, p->b.x, p->b.y);
    for (i = 0; i < MAX_CREATURES; i++) {
        creature_t *e = &s->creatures[i];
        if (e->active && !e->gone && fx_abs(e->x - p->b.x) < FX(POUND_RADIUS) &&
            fx_abs(e->y - p->b.y) < FX(POUND_HEIGHT))
            creature_stun(s, e, STUN_FALL);
    }
    if (fx_abs(s->moss.b.x - p->b.x) < FX(POUND_MOSS_RADIUS)) moss_scare(s);
}

void player_landed(game_state *s, player_t *p)
{
    if (p->pound) {
        p->pound = 0;
        shockwave(s, p);
    }
}

static int pressed(input_t now, int32_t prev, int bit) { return (now & bit) && !(prev & bit); }

static void lasse_actions(game_state *s, player_t *p, input_t in)
{
    int attack = pressed(in, p->prev_input, IN_ATTACK);
    if (attack && (in & IN_DOWN) && p->b.ground && p->cool <= 0) {
        s->freeze = WATCH_FREEZE_TICKS;
        s->night += NIGHT_PERCENT(WATCH_NIGHT_COST);
        if (s->night > NIGHT_FULL) s->night = NIGHT_FULL;
        p->cool = WATCH_COOLDOWN;
        game_emit(s, EV_TEXT, STR_WATCH, 0, p->b.x, p->b.y - FX(150));
        game_emit(s, EV_WATCH, 0, 0, p->b.x, p->b.y - FX(170));
        game_emit(s, EV_SOUND, SFX_WATCH, 0, p->b.x, p->b.y);
    } else if (attack && p->cool <= 0 && count_projectiles(s, PROJ_KEY) == 0) {
        p->attack = KEY_ATTACK_TICKS;
        p->cool = KEY_COOLDOWN;
        throw_key(s, PLAYER_LASSE);
    }
    if (pressed(in, p->prev_input, IN_DOWN) && !p->b.ground && !p->pound) {
        p->pound = 1;
        p->b.vy = POUND_SPEED;
        p->b.vx = fx_mul(p->b.vx, POUND_VX_KEEP);
    }
}

static void majken_actions(game_state *s, player_t *p, input_t in)
{
    int attack = pressed(in, p->prev_input, IN_ATTACK);
    const char_tuning *t = body_tuning(&p->b);
    if (attack && (in & IN_DOWN) && p->b.ground && p->cool <= 0) {
        p->blow = BLOW_TICKS;
        p->cool = BLOW_COOLDOWN;
        blow_dandelion(s, PLAYER_MAJKEN);
    } else if (attack && p->cool <= 0 && count_projectiles(s, PROJ_CONE) < CONE_MAX) {
        p->attack = CONE_ATTACK_TICKS;
        p->cool = CONE_COOLDOWN;
        shoot_cone(s, PLAYER_MAJKEN);
    }
    if (pressed(in, p->prev_input, IN_DOWN) && p->b.ground &&
        fx_abs(p->b.vx) > fx_mul(t->walk_max, SLIDE_MIN_SPEED_MUL) && p->slide <= 0 && p->cool <= 0) {
        p->slide = SLIDE_TICKS;
        p->cool = SLIDE_COOLDOWN;
        p->b.vx = fx_mul(t->run_max, SLIDE_SPEED_MUL) * p->b.dir;
        game_emit(s, EV_SOUND, SFX_SLIDE, 0, p->b.x, p->b.y);
    }
}

void players_step(game_state *s, const input_t in[NUM_PLAYERS])
{
    int i;
    for (i = 0; i < NUM_PLAYERS; i++) {
        player_t *p = &s->players[i];
        input_t k = in[i];
        int move = ((k & IN_RIGHT) ? 1 : 0) - ((k & IN_LEFT) ? 1 : 0);
        if (p->slide > 0) move = p->b.dir;
        if (p->hurt > 0) move = 0;
        body_step(s, &p->b, move, (k & IN_JUMP) && !(p->slide > 0));
        if (p->b.landed) player_landed(s, p);

        if (p->cool > 0) p->cool--;
        if (i == PLAYER_LASSE) lasse_actions(s, p, k);
        else majken_actions(s, p, k);

        if (p->attack > 0) p->attack--;
        if (p->blow > 0) p->blow--;
        if (p->slide > 0) p->slide--;
        if (p->hurt > 0) p->hurt--;
        p->prev_input = k;
    }
}

/* ------------------------------------------------------------------ Mosslurven */

void drop_sound_item(game_state *s, fx x, fx y)
{
    int i;
    for (i = 0; i < MAX_SOUND_ITEMS; i++) {
        sound_item_t *it = &s->sound_items[i];
        if (!it->active) {
            it->active = 1;
            it->kind = rng_range(&s->rng, 0, SOUND_KINDS);
            it->x = x;
            it->y = y;
            it->vx = SOUND_DROP_VX;
            it->vy = SOUND_DROP_VY;
            it->t = 0;
            return;
        }
    }
}

void moss_scare(game_state *s)
{
    moss_t *m = &s->moss;
    if (m->scare_cool > 0) return;
    m->scare_cool = MOSS_SCARE_COOLDOWN;
    m->scare = MOSS_SCARE_TICKS;
    m->b.vy = -MOSS_SCARE_HOP;
    m->b.ground = 0;
    drop_sound_item(s, m->b.x - FX(20), m->b.y - FX(30));
    game_emit(s, EV_TEXT, STR_MOSS_SCARED, 0, m->b.x, m->b.y - FX(150));
    game_emit(s, EV_SOUND, SFX_SCARE, 99, m->b.x, m->b.y);
}

/* The rubber band: always just out of reach. */
void moss_step(game_state *s)
{
    moss_t *m = &s->moss;
    const char_tuning *t = body_tuning(&m->b);
    fx lead = fx_max(s->players[0].b.x, s->players[1].b.x);
    fx dist = m->b.x - lead;
    fx target;
    int move = 1, jump = 0;

    if (dist < FX(MOSS_NEAR) && dist > FX(-MOSS_BEHIND) && !m->slip) {
        m->slip = MOSS_SLIP_TICKS;
        m->b.vx = fx_mul(t->run_max, MOSS_SLIP_MUL);
        if (m->b.ground) {
            m->b.vy = -MOSS_SLIP_HOP;
            m->b.ground = 0;
        }
        drop_sound_item(s, m->b.x - FX(30), m->b.y - FX(20));
        game_emit(s, EV_TEXT, STR_ALMOST, 0, m->b.x, m->b.y - FX(140));
        game_emit(s, EV_SOUND, SFX_ALMOST, 0, m->b.x, m->b.y);
    }

    if (m->slip) {
        m->slip--;
        move = 1;
    } else if (dist > FX(MOSS_FAR)) {
        move = 0;
        m->wait++;
        if (m->wait > MOSS_WAIT_LOOK_TICKS &&
            rng_chance(&s->rng, MOSS_LOOK_BACK_CHANCE_NUM, MOSS_LOOK_BACK_CHANCE_DEN))
            m->b.dir = -1;
    } else {
        m->wait = 0;
        move = 1;
    }
    if (move == 1) m->b.dir = 1;
    if (m->b.ground && rng_chance(&s->rng, MOSS_JUMP_CHANCE_NUM, MOSS_JUMP_CHANCE_DEN)) jump = 1;

    if (dist < FX(MOSS_RUN_DIST)) target = t->run_max;
    else if (dist < FX(MOSS_HURRY_DIST)) target = fx_mul(t->walk_max, MOSS_HURRY_MUL);
    else target = t->walk_max;
    m->b.hold = target > t->walk_max ? (RUN_HOLD_MS / STEP_MS) + 1 : 0;

    body_step(s, &m->b, move, jump);
    if (move == 1 && !m->slip) m->b.vx = fx_min(m->b.vx, target);

    if (m->b.x > FX(s->level_length + MOSS_END_SLACK)) {
        if (!m->escaped) game_emit(s, EV_TEXT, STR_ESCAPED, 0, m->b.x - FX(100), FX(200));
        m->escaped = 1;
        m->b.x = FX(s->level_length + MOSS_END_SLACK);
        m->b.vx = 0;
    }
}

/* ------------------------------------------------------------------ projectiles step */

static int near_creature(const creature_t *e, fx x, fx y, int radius)
{
    return e->active && !e->gone && fx_within(e->x - x, (e->y - FX(14)) - y, FX(radius));
}

static int near_moss(const game_state *s, fx x, fx y, int radius)
{
    return fx_within(s->moss.b.x - x, (s->moss.b.y - FX(MOSS_HIT_Y)) - y, FX(radius));
}

void projectiles_step(game_state *s)
{
    int i, j;
    for (i = 0; i < MAX_PROJECTILES; i++) {
        projectile_t *p = &s->projectiles[i];
        int done = 0;
        if (!p->active) continue;
        p->t++;
        if (p->type == PROJ_KEY) {
            if (p->t > KEY_RETURN_TICKS) {
                const body_t *o = &s->players[p->owner].b;
                fx dx = o->x - p->x, dy = (o->y - FX(KEY_HAND_Y)) - p->y;
                fx d = fx_hypot(dx, dy);
                if (d < FX_ONE) d = FX_ONE;
                p->vx = (fx)(((int64_t)dx * KEY_RETURN_SPEED) / d);
                p->vy = (fx)(((int64_t)dy * KEY_RETURN_SPEED) / d);
                if (d < FX(KEY_CATCH_RADIUS)) done = 1;
            } else {
                p->vy += KEY_GRAVITY;
            }
            p->x += p->vx;
            p->y += p->vy;
            for (j = 0; j < MAX_CREATURES; j++)
                if (near_creature(&s->creatures[j], p->x, p->y, KEY_HIT_RADIUS)) creature_scare(s, &s->creatures[j]);
            if (near_moss(s, p->x, p->y, MOSS_KEY_RADIUS)) moss_scare(s);
            if (p->t > KEY_MAX_TICKS) done = 1;
        } else if (p->type == PROJ_CONE) {
            p->vy += CONE_GRAVITY;
            p->x += p->vx;
            p->y += p->vy;
            for (j = 0; j < MAX_CREATURES; j++) {
                creature_t *e = &s->creatures[j];
                if (near_creature(e, p->x, p->y, CONE_HIT_RADIUS)) {
                    creature_stun(s, e, STUN_FALL);
                    if (e->type == CREATURE_CROW) creature_scare(s, e);
                    done = 1;
                }
            }
            if (near_moss(s, p->x, p->y, CONE_MOSS_RADIUS)) {
                moss_scare(s);
                done = 1;
            }
            if (p->y > FX(s->ground_y + 4) || p->t > CONE_MAX_TICKS) done = 1;
        } else {
            p->vy += SEED_GRAVITY;
            p->vx = fx_mul(p->vx, SEED_DRAG);
            p->x += p->vx;
            p->y += p->vy;
            for (j = 0; j < MAX_CREATURES; j++) {
                creature_t *e = &s->creatures[j];
                if (e->stun <= 0 && near_creature(e, p->x, p->y, SEED_HIT_RADIUS)) creature_stun(s, e, STUN_SLEEP);
            }
            if (p->t > p->life) done = 1;
        }
        if (done) p->active = 0;
    }
}

/* ------------------------------------------------------------------ stolen sounds and pickups */

void sound_items_step(game_state *s)
{
    int i, k;
    fx rest = FX(s->ground_y - SOUND_REST_ABOVE_GROUND);
    for (i = 0; i < MAX_SOUND_ITEMS; i++) {
        sound_item_t *it = &s->sound_items[i];
        if (!it->active) continue;
        it->vy += GRAVITY;
        it->x += it->vx;
        it->y += it->vy;
        it->vx = fx_mul(it->vx, SOUND_DRAG);
        if (it->y > rest) {
            it->y = rest;
            it->vy = 0;
            it->vx = 0;
        }
        it->t++;
        if (it->t <= SOUND_PICKUP_DELAY) continue;
        for (k = 0; k < NUM_PLAYERS; k++) {
            const body_t *b = &s->players[k].b;
            if (feet_dx(b->x, it->x) < FX(SOUND_PICKUP_DX) &&
                fx_abs(b->y - FX(SOUND_PICKUP_Y) - it->y) < FX(SOUND_PICKUP_DY)) {
                it->active = 0;
                s->sounds_found++;
                game_emit(s, EV_TEXT, STR_SOUND_FOUND, 0, it->x, it->y - FX(30));
                game_emit(s, EV_SOUND, SFX_SOUND_FOUND, it->kind, it->x, it->y);
                break;
            }
        }
    }
}

void pickups_step(game_state *s)
{
    int i, k;
    for (i = 0; i < MAX_PICKUPS; i++) {
        pickup_t *f = &s->pickups[i];
        if (!f->active) continue;
        for (k = 0; k < NUM_PLAYERS; k++) {
            player_t *p = &s->players[k];
            if (f->kind == PICKUP_BERRY) {
                if (feet_dx(p->b.x, f->x) < FX(BERRY_DX) && fx_abs(p->b.y - f->y) < FX(BERRY_DY) &&
                    p->horses < MAX_HORSES) {
                    f->active = 0;
                    p->horses++;
                    game_emit(s, EV_TEXT, STR_BERRY, 0, f->x, f->y - FX(40));
                    game_emit(s, EV_SOUND, SFX_BERRY, k, f->x, f->y);
                    break;
                }
            } else if (feet_dx(p->b.x, f->x) < FX(FLOWER_DX) && fx_abs(p->b.y - f->y) < FX(FLOWER_DY)) {
                int bit = 1 << f->flower;
                f->active = 0;
                game_emit(s, EV_TEXT, STR_FLOWER_0 + f->flower, (s->flowers & bit) ? 1 : 0, f->x, f->y - FX(60));
                game_emit(s, EV_SOUND, SFX_FLOWER, f->flower, f->x, f->y);
                s->flowers |= bit;
                if (s->flowers == (1 << FLOWER_KINDS) - 1) {
                    s->players[0].horses = MAX_HORSES;
                    s->players[1].horses = MAX_HORSES;
                    s->flowers = 0;
                    game_emit(s, EV_TEXT, STR_ALL_FLOWERS, 0,
                              (s->players[0].b.x + s->players[1].b.x) / 2, FX(160));
                    game_emit(s, EV_SOUND, SFX_ALL_FLOWERS, 0, f->x, f->y);
                }
                break;
            }
        }
    }
}

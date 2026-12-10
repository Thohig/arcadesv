/*
 * Berget (region 5): stones Lasse lifts, plates and gates, and caves whose roof falls.
 *
 * Stones. Lasse lifts the stone at his feet with ↓ on the ground and carries it over his head;
 * attack throws it, ↓ on the ground sets it down in front of him, ↓ in the air lets it fall
 * straight down. A knock makes him drop it. A stone that lies carries from above like a log:
 * a step to climb, and stones stand on stones. A thrown stone knocks a creature over. The map
 * can tell a bot where a stone is wanted (goal_x).
 *
 * Plates and gates. A gate is a wall from its top to the ground that nobody walks through (the
 * players and the stones; Mosslurven slips through). A gate with a plate opens while something
 * presses the plate: a player standing on it, or a stone lying on it. A gate without a plate is
 * a cliff: it is climbed by standing on a stone, or from his shoulders.
 *
 * Caves. In the vittror's tunnels the roof does not like noise: a belly flop, a stone landing
 * hard or the steel key flying under it, and it creaks, and a moment later rocks fall. A rock
 * that falls on a player costs a dalahäst. Then it is still again for a while.
 */
#include "game.h"

void stones_init(game_state *s, const level_t *lv)
{
    int i;
    s->stone_count = lv->stone_count;
    for (i = 0; i < lv->stone_count; i++) {
        stone_t *st = &s->stones[i];
        st->x = FX(lv->stones[i].x);
        st->y = FX(lv->stones[i].y);
        st->goal_x = lv->stones[i].goal_x;
        st->holder = -1;
    }
    s->gate_count = lv->gate_count;
    for (i = 0; i < lv->gate_count; i++) {
        s->gates[i].x = lv->gates[i].x;
        s->gates[i].top = lv->gates[i].top;
        s->gates[i].plate = -1;
    }
    s->plate_count = lv->plate_count;
    for (i = 0; i < lv->plate_count; i++) {
        s->plates[i] = lv->plates[i];
        if (lv->plates[i].gate >= 0 && lv->plates[i].gate < s->gate_count) s->gates[lv->plates[i].gate].plate = i;
    }
    s->cave_count = lv->cave_count;
    for (i = 0; i < lv->cave_count; i++) {
        cave_t *c = &s->caves[i];
        c->x0 = lv->caves[i].x0;
        c->x1 = lv->caves[i].x1;
        c->roof = lv->caves[i].roof;
    }
}

int stone_held(const game_state *s, int idx)
{
    int i;
    for (i = 0; i < s->stone_count; i++)
        if (s->stones[i].holder == idx) return 1;
    return 0;
}

static int over_stone(const stone_t *st, fx x) { return fx_abs(x - st->x) < FX(STONE_W / 2 + PLATFORM_EDGE); }

/* the top of a lying stone under x that a body falling from old_y to y lands on, or 0 */
fx stone_landing(const game_state *s, const void *self, fx x, fx old_y, fx y)
{
    int i;
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        fx top = st->y - FX(STONE_H);
        if ((const void *)st == self || st->holder >= 0 || !over_stone(st, x)) continue;
        if (old_y <= top + FX_ONE && y >= top) return top;
    }
    return 0;
}

int body_on_stone(const game_state *s, const body_t *b)
{
    int i;
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        if (st->holder < 0 && over_stone(st, b->x) && fx_abs(b->y - (st->y - FX(STONE_H))) < FX_ONE) return 1;
    }
    return 0;
}

int gate_closed(const game_state *s, int g)
{
    return s->gates[g].open < GATE_OPEN_TICKS;
}

/* Keeps a body of half width hw out of the closed gates, on the side it came from. 1 if it
   was stopped. */
int gates_block(const game_state *s, fx *x, fx y, fx old_x, int32_t hw)
{
    int g, hit = 0;
    for (g = 0; g < s->gate_count; g++) {
        const gate_t *gt = &s->gates[g];
        fx left = FX(gt->x - GATE_W / 2 - hw), right = FX(gt->x + GATE_W / 2 + hw);
        /* an open gate is up out of the way; over the top of a cliff one walks on */
        if (!gate_closed(s, g) || y <= FX(gt->top) + FX_ONE) continue;
        if (*x <= left || *x >= right) continue;
        *x = old_x <= FX(gt->x) ? left : right;
        hit = 1;
    }
    return hit;
}

void cave_disturb(game_state *s, fx x, fx y)
{
    int i, j;
    for (i = 0; i < s->cave_count; i++) {
        cave_t *c = &s->caves[i];
        if (x < FX(c->x0) || x > FX(c->x1) || y < FX(c->roof) || c->phase != CAVE_STILL) continue;
        c->phase = CAVE_CREAK;
        c->t = 0;
        /* where the rocks will come down: spread along the tunnel, and over where the two
           stand now; who runs while it creaks gets away */
        for (j = 0; j < CAVE_ROCKS; j++) {
            int32_t w = c->x1 - c->x0, rx = c->x0 + w * (2 * j + 1) / (2 * CAVE_ROCKS) + rng_range(&s->rng, -20, 21);
            if (j < NUM_PLAYERS) {
                fx px = s->players[j].b.x;
                if (px >= FX(c->x0) && px <= FX(c->x1)) rx = FX_INT(px) + rng_range(&s->rng, -10, 11);
            }
            c->rock_x[j] = rx;
        }
        game_emit(s, EV_TEXT, STR_CAVE_CREAK, 0, x, FX(c->roof + 40));
        game_emit(s, EV_SHAKE, 3, 0, 0, 0);
        game_emit(s, EV_SOUND, SFX_POUND, 0, x, FX(c->roof));
    }
}

int in_cave(const game_state *s, fx x)
{
    int i;
    for (i = 0; i < s->cave_count; i++)
        if (x >= FX(s->caves[i].x0) && x <= FX(s->caves[i].x1)) return i;
    return -1;
}

void stone_drop(game_state *s, int idx)
{
    int i;
    for (i = 0; i < s->stone_count; i++) {
        stone_t *st = &s->stones[i];
        if (st->holder != idx) continue;
        st->holder = -1;
        st->vx = s->players[idx].b.vx / 2;
        st->vy = 0;
        st->ground = 0;
    }
}

/* Lasse's hands: lift, carry, throw and set down. Returns the input left for his other moves. */
input_t stone_hands(game_state *s, int idx, input_t k, int32_t prev)
{
    player_t *p = &s->players[idx];
    int i, down = (k & IN_DOWN) && !(prev & IN_DOWN), attack = (k & IN_ATTACK) && !(prev & IN_ATTACK);
    if (idx != PLAYER_LASSE || !s->stone_count) return k;
    for (i = 0; i < s->stone_count; i++) {
        stone_t *st = &s->stones[i];
        if (st->holder != idx) continue;
        if (attack) {
            st->holder = -1;
            st->vx = p->b.vx / 2 + STONE_THROW_VX * p->b.dir;
            st->vy = -STONE_THROW_VY;
            st->ground = 0;
            st->thrown = 1;
            game_emit(s, EV_SOUND, SFX_THROW, idx, st->x, st->y);
        } else if (down && p->b.ground) {
            /* set down in front of him, on what he stands on */
            fx nx = p->b.x + FX(STONE_PUT) * p->b.dir, old = p->b.x;
            int g;
            /* close to a cliff it is set right against it, a step to climb from */
            for (g = 0; g < s->gate_count; g++) {
                fx face = FX(s->gates[g].x) - FX(GATE_W / 2 + STONE_W / 2) * p->b.dir;
                if (fx_abs(nx - face) < FX(STONE_W)) nx = face;
            }
            gates_block(s, &nx, p->b.y, old, STONE_W / 2);
            st->holder = -1;
            st->x = nx;
            st->y = p->b.y - FX(2); /* just over the floor: it settles this step */
            st->vx = st->vy = 0;
            st->ground = 0;
            game_emit(s, EV_SOUND, SFX_SLIDE, idx, st->x, p->b.y);
        } else if (down) {
            st->holder = -1;
            st->vx = p->b.vx / 2;
            st->vy = 0;
            st->ground = 0;
        }
        return (input_t)(k & ~(IN_ATTACK | IN_DOWN));
    }
    if (!down || !p->b.ground || p->resting || p->bubble || p->horse || p->hurt > 0 || p->seed > 0 ||
        lantern_held(s, idx) || s->players[PLAYER_MAJKEN].riding)
        return k;
    for (i = 0; i < s->stone_count; i++) {
        stone_t *st = &s->stones[i];
        if (st->holder >= 0 || !st->ground || fx_abs(st->x - p->b.x) > FX(STONE_REACH) || fx_abs(st->y - p->b.y) > FX(6))
            continue;
        if (body_on_stone(s, &s->players[PLAYER_MAJKEN].b) && over_stone(st, s->players[PLAYER_MAJKEN].b.x)) continue;
        st->holder = idx;
        st->thrown = 0;
        game_emit(s, EV_SOUND, SFX_POUND, idx, st->x, st->y);
        if (!s->stone_lifted) {
            s->stone_lifted = 1;
            game_emit(s, EV_TEXT, STR_STONE_LIFTED, idx, p->b.x, p->b.y - FX(170));
        }
        return (input_t)(k & ~IN_DOWN);
    }
    return k;
}

static void stone_fall(game_state *s, stone_t *st)
{
    fx old_y = st->y, old_x = st->x, top, ground = FX(s->ground_y);
    int i, landed = 0;
    st->vy += GRAVITY;
    st->x += st->vx;
    st->y += st->vy;
    st->x = fx_clamp(st->x, FX(LEFT_LIMIT), FX(s->level_length));
    if (gates_block(s, &st->x, st->y, old_x, STONE_W / 2)) st->vx = -st->vx / 3;
    if (st->vy >= 0) {
        if (st->y >= ground) { st->y = ground; landed = 1; }
        for (i = 0; i < s->platform_count; i++) {
            const platform_t *p = &s->platforms[i];
            if (st->x > FX(p->x) && st->x < FX(p->x + p->w) && old_y <= FX(p->y + 1) && st->y >= FX(p->y)) {
                st->y = FX(p->y);
                landed = 1;
            }
        }
        if ((top = stone_landing(s, st, st->x, old_y, st->y)) != 0) {
            st->y = top;
            landed = 1;
        }
    }
    if (landed) {
        if (st->vy > STONE_LOUD) {
            game_emit(s, EV_SOUND, SFX_POUND, 0, st->x, st->y);
            game_emit(s, EV_SHAKE, 2, 0, 0, 0);
            cave_disturb(s, st->x, st->y);
        }
        st->vy = 0;
        st->vx = 0;
        st->ground = 1;
        st->thrown = 0;
    } else {
        st->ground = 0;
    }
}

/* is a lying stone still carried by what it lies on? (a stone under it may have been lifted) */
static int stone_supported(const game_state *s, const stone_t *st)
{
    int i;
    if (st->y >= FX(s->ground_y)) return 1;
    for (i = 0; i < s->platform_count; i++) {
        const platform_t *p = &s->platforms[i];
        if (st->x > FX(p->x) && st->x < FX(p->x + p->w) && st->y == FX(p->y)) return 1;
    }
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *o = &s->stones[i];
        if (o != st && o->holder < 0 && over_stone(o, st->x) && st->y == o->y - FX(STONE_H)) return 1;
    }
    return 0;
}

static void stones_move(game_state *s)
{
    int i, j;
    for (i = 0; i < s->stone_count; i++) {
        stone_t *st = &s->stones[i];
        if (st->holder >= 0) {
            const player_t *p = &s->players[st->holder];
            if (p->resting || p->bubble || p->horse) {
                stone_drop(s, st->holder);
                continue;
            }
            st->x = p->b.x;
            st->y = p->b.y - FX(STONE_CARRY_Y);
            continue;
        }
        if (st->ground && stone_supported(s, st)) continue;
        st->ground = 0;
        stone_fall(s, st);
        if (st->thrown)
            for (j = 0; j < MAX_CREATURES; j++) {
                creature_t *e = &s->creatures[j];
                if (e->active && e->stun <= 0 && fx_abs(e->x - st->x) < FX(STONE_HIT_DX) && fx_abs(e->y - FX(10) - (st->y - FX(STONE_H / 2))) < FX(STONE_HIT_DY)) {
                    creature_stun(s, e, STUN_FALL);
                    if (CREATURE_FLIES(e)) creature_scare(s, e);
                }
            }
    }
}

static void plates_gates_step(game_state *s)
{
    int g, i, k;
    for (g = 0; g < s->gate_count; g++) {
        gate_t *gt = &s->gates[g];
        int pressed = 0;
        const plate_t *pl;
        if (gt->plate < 0) continue;
        pl = &s->plates[gt->plate];
        for (i = 0; i < s->stone_count && !pressed; i++) {
            const stone_t *st = &s->stones[i];
            if (st->holder < 0 && st->ground && st->x >= FX(pl->x0) && st->x <= FX(pl->x1) && st->y >= FX(s->ground_y) - FX_ONE) pressed = 1;
        }
        for (k = 0; k < NUM_PLAYERS && !pressed; k++) {
            const body_t *b = &s->players[k].b;
            if (b->ground && b->x >= FX(pl->x0) && b->x <= FX(pl->x1) && b->y >= FX(s->ground_y) - FX_ONE) pressed = 1;
        }
        if (pressed && gt->open < GATE_OPEN_TICKS) {
            if (gt->open == 0) game_emit(s, EV_SOUND, SFX_PIP, 0, FX(gt->x), FX(gt->top));
            gt->open++;
        } else if (!pressed && gt->open > 0) {
            gt->open -= 2;
            if (gt->open < 0) gt->open = 0;
        }
    }
}

static void caves_step(game_state *s)
{
    int i, j, k;
    for (i = 0; i < s->cave_count; i++) {
        cave_t *c = &s->caves[i];
        c->t++;
        switch (c->phase) {
        case CAVE_CREAK:
            if (c->t >= CAVE_CREAK_TICKS) {
                for (j = 0; j < CAVE_ROCKS; j++) {
                    c->rock_y[j] = FX(c->roof) - FX(rng_range(&s->rng, 0, 80));
                    c->rock_vy[j] = 0;
                }
                c->phase = CAVE_FALL;
                c->t = 0;
            }
            break;
        case CAVE_FALL: {
            int falling = 0;
            for (j = 0; j < CAVE_ROCKS; j++) {
                if (c->rock_y[j] >= FX(s->ground_y)) continue;
                falling = 1;
                c->rock_vy[j] += GRAVITY;
                c->rock_y[j] += c->rock_vy[j];
                for (k = 0; k < NUM_PLAYERS; k++) {
                    const player_t *p = &s->players[k];
                    if (fx_abs(p->b.x - FX(c->rock_x[j])) < FX(CAVE_ROCK_DX) && c->rock_y[j] > p->b.y - FX(CAVE_ROCK_HEAD) &&
                        c->rock_y[j] < p->b.y) {
                        player_hurt(s, k, FX(c->rock_x[j]));
                        c->rock_y[j] = FX(s->ground_y);
                    }
                }
                if (c->rock_y[j] >= FX(s->ground_y)) {
                    c->rock_y[j] = FX(s->ground_y);
                    game_emit(s, EV_SOUND, SFX_POUND, 0, FX(c->rock_x[j]), c->rock_y[j]);
                }
            }
            if (!falling && c->t > CAVE_LIE_TICKS) {
                c->phase = CAVE_REST;
                c->t = 0;
            }
            break;
        }
        case CAVE_REST:
            if (c->t >= CAVE_REST_TICKS) c->phase = CAVE_STILL;
            break;
        default:
            break;
        }
    }
    /* the steel key flying under a roof */
    for (j = 0; j < MAX_PROJECTILES; j++) {
        const projectile_t *p = &s->projectiles[j];
        if (p->active && p->type == PROJ_KEY) cave_disturb(s, p->x, p->y);
    }
}

void stones_step(game_state *s)
{
    if (!s->stone_count && !s->gate_count && !s->cave_count) return;
    stones_move(s);
    plates_gates_step(s);
    caves_step(s);
}

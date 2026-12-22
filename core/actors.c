/*
 * Players, Mosslurven, small creatures, projectiles, stolen sounds and pickups.
 * Ported from the prototype: playerActions(), mossAI(), combat(), berryCheck() and flowerCheck().
 */
#include "game.h"

static void magpie_drop(game_state *s, creature_t *e); /* Kullen's magpie lets its flower fall */

/* how far apart two feet are sideways (round the loop in a bonus level) */
static fx feet_dx(const game_state *s, fx a, fx b) { return fx_abs(game_dx(s, a, b)); }

/* ------------------------------------------------------------------ projectiles */

int count_projectiles(const game_state *s, int type)
{
    int i, n = 0;
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (s->projectiles[i].active && s->projectiles[i].type == type) n++;
    return n;
}

projectile_t *new_projectile(game_state *s, int type, int owner, fx x, fx y, fx vx, fx vy)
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
            p->lead = 0;
            return p;
        }
    }
    return 0;
}

/* The key's swing: a projectile that stays in his hand (its vx: only the side he swings to). */
static void throw_key(game_state *s, int idx)
{
    body_t *b = &s->players[idx].b;
    new_projectile(s, PROJ_KEY, idx, b->x + FX(18) * b->dir, b->y - FX(KEY_HAND_Y), b->dir, 0);
    game_emit(s, EV_SOUND, SFX_THROW, 0, b->x, b->y);
}

/* Stina's willow whistle: a sound wave straight ahead */
static void blow_wave(game_state *s, int idx)
{
    body_t *b = &s->players[idx].b;
    new_projectile(s, PROJ_WAVE, idx, b->x + FX(16) * b->dir, b->y - FX(WAVE_HAND_Y), WAVE_SPEED * b->dir, 0);
    game_emit(s, EV_SOUND, SFX_WHISTLE, 0, b->x, b->y);
}

static void blow_dandelion(game_state *s, int idx)
{
    body_t *b = &s->players[idx].b;
    int i;
    /* the lead seed: straight ahead */
    projectile_t *p = new_projectile(s, PROJ_SEED, idx, b->x + FX(18) * b->dir, b->y - FX(SEED_HAND_Y), SEED_LEAD_SPEED * b->dir, 0);
    if (p) {
        p->life = SEED_LEAD_TICKS;
        p->lead = 1;
    }
    for (i = 1; i < SEED_COUNT; i++) {
        fx y = b->y - FX(SEED_HAND_Y) + rng_fx(&s->rng, FX(-10), FX(6));
        fx vx = rng_fx(&s->rng, VEL(160), VEL(300)) * b->dir;
        fx vy = rng_fx(&s->rng, VEL(-60), VEL(10));
        p = new_projectile(s, PROJ_SEED, idx, b->x + FX(18) * b->dir, y, vx, vy);
        if (p) p->life = rng_range(&s->rng, SEED_MIN_LIFE, SEED_MAX_LIFE + 1);
    }
    game_emit(s, EV_SOUND, SFX_BLOW, 0, b->x, b->y);
}

/* ------------------------------------------------------------------ creatures */

/* Dandelion seeds drift to a will-o'-wisp's light like moths, so a blow reaches one hanging
   over the water: towards the nearest awake one in reach, a little every step. */
static void seed_to_light(game_state *s, projectile_t *p)
{
    int j, best = -1;
    fx bd = FX(SEED_LIGHT_REACH);
    for (j = 0; j < MAX_CREATURES; j++) {
        const creature_t *e = &s->creatures[j];
        fx d;
        if (!e->active || e->gone || e->stun > 0 || !CREATURE_LIGHT(e)) continue;
        d = fx_abs(e->x - p->x) + fx_abs(e->y - p->y);
        if (d < bd) {
            bd = d;
            best = j;
        }
    }
    if (best >= 0) {
        const creature_t *e = &s->creatures[best];
        /* a spring towards the light, with its own drag so the seed settles instead of circling */
        p->vx = p->vx - p->vx / SEED_LIGHT_DAMP + (e->x - p->x) / SEED_LIGHT_SPRING;
        p->vy = p->vy - p->vy / SEED_LIGHT_DAMP + (e->y - p->y) / SEED_LIGHT_SPRING - SEED_GRAVITY;
    }
}

static int flower_kinds(int32_t flowers)
{
    int n = 0;
    for (; flowers; flowers &= flowers - 1) n++;
    return n;
}

/* every other player in the level is already catching their breath */
static int others_resting(const game_state *s, int idx)
{
    int k;
    for (k = 0; k < s->player_count; k++)
        if (k != idx && !s->players[k].resting) return 0;
    return 1;
}

/* a player (not resting, not in a bubble) where a creature's touch would reach */
static int creature_touches_player(const game_state *s, const creature_t *e)
{
    int k;
    for (k = 0; k < s->player_count; k++) {
        const player_t *p = &s->players[k];
        if (p->resting || p->bubble) continue;
        if (feet_dx(s, p->b.x, e->x) < FX(TOUCH_DX) && fx_abs((p->b.y - FX(30)) - (e->y - FX(12))) < FX(TOUCH_DY)) return 1;
    }
    return 0;
}

void creature_stun(game_state *s, creature_t *e, int kind)
{
    if (e->gone) return;
    if (CREATURE_LIGHT(e)) {
        if (kind != STUN_SLEEP) return; /* only the seeds reach a light */
        /* lulled, it lets go of what it lured with, as the steel once scared it out */
        if (!s->bonus.on && e->stun <= 0 && rng_chance(&s->rng, SCARE_FLOWER_CHANCE, 100)) drop_flower(s, e->x); /* (a bonus level has no flowers, as in creature_scare) */
    }
    if (e->type == CREATURE_OWL && e->hop != OWL_PERCHED) e->hop = OWL_RISING; /* knocked out of its dive */
    magpie_drop(s, e);
    e->stun = kind != STUN_SLEEP ? STUN_FALL_TICKS : CREATURE_LIGHT(e) ? WISP_SLEEP_TICKS : STUN_SLEEP_TICKS;
    e->stun_kind = kind;
    game_emit(s, EV_SOUND, SFX_STUN, kind, e->x, e->y);
}

void drop_flower(game_state *s, fx x)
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

int creature_add(game_state *s, int type, fx x)
{
    int i;
    for (i = 0; i < MAX_CREATURES; i++) {
        creature_t *e = &s->creatures[i];
        if (e->active) continue;
        *e = (creature_t){ 0 };
        e->active = 1;
        e->type = type;
        e->x = e->home_x = x;
        e->y = e->base_y = FX(s->ground_y);
        e->platform = -1;
        e->dir = 1;
        e->held = 1;
        return i;
    }
    return -1;
}

int creature_there(const game_state *s, int slot)
{
    return slot >= 0 && s->creatures[slot].active && !s->creatures[slot].gone;
}

void creature_scare(game_state *s, creature_t *e)
{
    fx mid;
    if (e->gone || CREATURE_LIGHT(e)) return;
    magpie_drop(s, e);
    if (s->bonus.on) {
        creature_stun(s, e, STUN_FALL); /* it cannot run off a picture that loops */
        return;
    }
    mid = players_mid_x(s);
    e->gone = 1;
    e->vy = -SCARE_HOP;
    e->vx = (e->x < mid ? -1 : 1) * SCARE_PUSH;
    game_emit(s, EV_SOUND, SFX_SCARE, e->type, e->x, e->y);
    if (rng_chance(&s->rng, SCARE_FLOWER_CHANCE, 100)) drop_flower(s, e->x);
}

const creature_def CREATURE_DEFS[CREATURE_KINDS] = {
    [CREATURE_VITTRA] = { MOVE_PATROL, 0, 0 },
    [CREATURE_FROG] = { MOVE_HOP, 0, 0 },
    [CREATURE_CROW] = { MOVE_WAVE, 1, 0 },
    [CREATURE_WISP] = { MOVE_HOVER, 1, 1 },
    [CREATURE_CAT] = { MOVE_CHASE, 0, 0 },
    [CREATURE_BADGER] = { MOVE_DIG, 0, 0 },
    [CREATURE_OWL] = { MOVE_PERCH, 1, 0 },
    [CREATURE_VATTE] = { MOVE_PATROL, 0, 0 },
    [CREATURE_MAGPIE] = { MOVE_WAVE, 1, 0 },
};

/* Kullen's magpie (fas 3): it hurts no one, but who it touches loses a flower to it (wait is
   the flower + 1), and it flies higher with it. Hit by a cone, a stone, a key or a flop, it
   lets the flower fall where it is. */
static void magpie_drop(game_state *s, creature_t *e)
{
    int i;
    if (e->type != CREATURE_MAGPIE || e->wait <= 0) return;
    for (i = 0; i < MAX_PICKUPS; i++) {
        pickup_t *p = &s->pickups[i];
        if (p->active) continue;
        p->active = 1;
        p->kind = PICKUP_FLOWER;
        p->flower = e->wait - 1;
        p->x = e->x;
        p->y = FX(s->ground_y);
        break;
    }
    e->wait = 0;
    e->base_y += FX(MAGPIE_LIFT);
    game_emit(s, EV_TEXT, STR_MAGPIE_DROP, 0, e->x, e->y - FX(60));
}

static void magpie_steal(game_state *s, creature_t *e, int k)
{
    int f;
    if (e->wait > 0 || !s->flowers || e->stun > 0) return;
    for (f = FLOWER_KINDS - 1; f >= 0 && !(s->flowers & (1 << f)); f--) { }
    s->flowers &= ~(1 << f);
    e->wait = f + 1;
    e->base_y -= FX(MAGPIE_LIFT);
    game_emit(s, EV_SOUND, SFX_SCARE, e->type, e->x, e->y);
    game_emit(s, EV_TEXT, s->magpie_tip ? STR_MAGPIE_STOLE : STR_MAGPIE_TIP, 0, e->x, e->y - FX(60));
    s->magpie_tip = 1;
}

/* Berget's vätte (fas 3): a stone creature that curls up (hop 1) when a player comes near.
   Curled, cones and stones glance off it; only a belly flop's shockwave opens it. Uncurled,
   further off, Majken's cone stuns it as any vittra. */
int vatte_curled(const creature_t *e) { return e->type == CREATURE_VATTE && e->hop; }

static int vatte_curls(const game_state *s, const creature_t *e)
{
    int k;
    for (k = 0; k < s->player_count; k++) {
        const player_t *p = &s->players[k];
        if (p->resting || p->bubble) continue;
        if (fx_abs(p->b.x - e->x) < FX(VATTE_CURL_DX) && fx_abs(p->b.y - e->y) < FX(VATTE_CURL_DX)) return 1;
    }
    return 0;
}

static void move_patrol(game_state *s, creature_t *e)
{
    fx centre, limit;
    if (e->type == CREATURE_VATTE) {
        int was = e->hop;
        e->hop = vatte_curls(s, e);
        if (e->hop && !was) game_emit(s, EV_SOUND, SFX_TUMBLE, 0, e->x, e->y);
        if (e->hop) return; /* a stone: it does not move */
    }
    e->x += (e->type == CREATURE_VATTE ? VATTE_SPEED : VITTRA_SPEED) * e->dir;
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
}

static void move_hop(game_state *s, creature_t *e)
{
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
}

static void move_hover(creature_t *e)
{
    /* unsigned: t grows all level, and the angle wraps round the circle (fx_sin reads it so) */
    uint32_t a = (uint32_t)WISP_ANGLE_STEP * (uint32_t)e->t;
    e->x = e->home_x + WISP_RX * fx_sin((fx)a);
    e->y = e->base_y + WISP_RY * fx_sin((fx)(2u * a));
    e->dir = fx_sin((fx)(a + (uint32_t)FX(64))) >= 0 ? 1 : -1; /* the way it is drifting */
}

/* Tomtens katt: runs after the nearest player on the ground (round the loop), and now and then
   sits down and washes a paw. Whoever is up on a wreath it does not go for. */
static void move_chase(game_state *s, creature_t *e)
{
    int k, best = -1;
    fx bd = 0;
    int32_t phase = e->t % (CAT_RUN_TICKS + CAT_SIT_TICKS);
    if (s->bonus.on && s->night_region == 6) {
        /* Kullen's bonus level: it goes for the round's strawberries, and takes one it reaches */
        for (k = 0; k < MAX_PICKUPS; k++) {
            const pickup_t *f = &s->pickups[k];
            fx d;
            if (!f->active || f->kind != PICKUP_BERRY || f->flower == 1 || f->y < FX(s->ground_y - 10)) continue;
            d = fx_abs(game_dx(s, f->x, e->x));
            if (best < 0 || d < bd) { best = k; bd = d; }
        }
        if (best < 0) return;
        if (bd <= BONUS_CAT_SPEED) {
            bonus_stolen(s, &s->pickups[best]);
            return;
        }
        e->dir = game_dx(s, s->pickups[best].x, e->x) < 0 ? -1 : 1;
        e->x += BONUS_CAT_SPEED * e->dir;
        return;
    }
    if (phase >= CAT_RUN_TICKS) return; /* sitting */
    for (k = 0; k < s->player_count; k++) {
        const player_t *p = &s->players[k];
        fx d = fx_abs(game_dx(s, p->b.x, e->x));
        if (p->resting || p->bubble || p->b.y < FX(s->ground_y - 40)) continue;
        if (best < 0 || d < bd) {
            best = k;
            bd = d;
        }
    }
    if (best < 0) return; /* nobody on the ground: it waits */
    if (bd > FX(4)) {
        e->dir = game_dx(s, s->players[best].b.x, e->x) < 0 ? -1 : 1;
        e->x += CAT_SPEED * e->dir;
    }
}

/* ---------- the badger and its holes ---------- */
int hole_at(const game_state *s, fx x)
{
    int i;
    for (i = 0; i < MAX_HOLES; i++)
        if (s->hole_age[i] && fx_abs(x - FX(s->hole_x[i])) < FX(HOLE_W / 2)) return i;
    return -1;
}

static void dig(game_state *s, creature_t *e)
{
    int i, slot = 0;
    int32_t x = FX_INT(e->x);
    for (i = 0; i < MAX_HOLES; i++)
        if (s->hole_age[i] && s->hole_x[i] - x < HOLE_SPACING && x - s->hole_x[i] < HOLE_SPACING) return;
    for (i = 0; i < s->water_count; i++)
        if (x > s->waters[i].x0 - HOLE_SPACING && x < s->waters[i].x1 + HOLE_SPACING) return;
    if (x < 200 || x > s->level_length - 200) return; /* never at the start or the end */
    /* a free place, or the oldest hole caves in for the new one */
    for (i = 0; i < MAX_HOLES; i++) {
        if (!s->hole_age[i]) { slot = i; break; }
        if (s->hole_age[i] > s->hole_age[slot]) slot = i;
    }
    s->hole_x[slot] = x;
    s->hole_age[slot] = 1;
    game_emit(s, EV_SOUND, SFX_RUSTLE, 0, e->x, e->y);
    if (!(s->hole_tips & 1)) {
        s->hole_tips |= 1;
        game_emit(s, EV_TEXT, STR_HOLE_TIP, 0, e->x, FX(s->ground_y - 60));
    }
}

/* The owl. On its branch it watches who stands still under the open sky (owls_watch); after
   OWL_STILL it hoots, spreads its wings, and dives at the spot where that one stood. Whoever
   moves on in time, or stands under a platform, is not there when it comes. Then it flies back
   up and rests a while. */
static void move_perch(game_state *s, creature_t *e)
{
    int k, best = -1;
    switch (e->hop) {
    case OWL_PERCHED:
        e->x = e->home_x;
        e->y = e->base_y;
        if (e->wait > 0) { e->wait--; return; }
        for (k = 0; k < s->player_count; k++) {
            const player_t *p = &s->players[k];
            if (p->still < OWL_STILL || fx_abs(p->b.x - e->home_x) > FX(OWL_RANGE)) continue;
            if (best < 0 || p->still > s->players[best].still) best = k;
        }
        if (best < 0) return;
        /* where that one stands now is where it will dive */
        e->hop = OWL_WARNING;
        e->wait = OWL_WARN;
        e->vx = s->players[best].b.x;
        e->vy = s->players[best].b.y - FX(24);
        e->dir = e->vx < e->x ? -1 : 1;
        game_emit(s, EV_SOUND, SFX_HOOT, best, e->x, e->y);
        if (!s->owl_tip) {
            s->owl_tip = 1;
            game_emit(s, EV_TEXT, STR_OWL_TIP, 0, e->x, e->y);
        }
        return;
    case OWL_WARNING: {
        fx dx, dy, d;
        int32_t n;
        if (--e->wait > 0) return;
        dx = e->vx - e->x;
        dy = e->vy - e->y;
        d = fx_abs(dx) > fx_abs(dy) ? fx_abs(dx) + fx_abs(dy) / 2 : fx_abs(dy) + fx_abs(dx) / 2; /* about the distance */
        n = d / OWL_DIVE_SPEED + 1;
        e->vx = dx / n;
        e->vy = dy / n;
        e->wait = n + TICKS(200); /* and a little past the spot */
        e->hop = OWL_DIVING;
        return;
    }
    case OWL_DIVING:
        e->x += e->vx;
        e->y += e->vy;
        if (e->y > FX(s->ground_y - 14)) e->y = FX(s->ground_y - 14); /* skims the ground */
        if (--e->wait <= 0) e->hop = OWL_RISING;
        return;
    default: { /* OWL_RISING: back up to the branch */
        fx dx = e->home_x - e->x, dy = e->base_y - e->y;
        fx d = fx_abs(dx) > fx_abs(dy) ? fx_abs(dx) : fx_abs(dy);
        if (d <= OWL_RISE_SPEED) {
            e->x = e->home_x;
            e->y = e->base_y;
            e->hop = OWL_PERCHED;
            e->wait = OWL_REST;
            e->dir = -e->dir;
            return;
        }
        e->x += (fx)((int64_t)dx * OWL_RISE_SPEED / d);
        e->y += (fx)((int64_t)dy * OWL_RISE_SPEED / d);
        e->dir = dx < 0 ? -1 : 1;
        return;
    }
    }
}

/* The chases' bushes: the short way along the ground. Lasse pushes through at full speed
   and leaves it swaying; Majken creeps through, so she does better over the logs above. */
/* Myren's gungfly on dry land (fas 3): who stands still on one for QUAG_SINK sinks into it
   and wades up out of it, like the badger's hole; who keeps going crosses it dry. */
int quag_at(const game_state *s, fx x)
{
    int i;
    for (i = 0; i < s->quag_count; i++)
        if (x >= FX(s->quag_x0[i]) && x <= FX(s->quag_x1[i])) return i;
    /* a moss mat from Mosslurven's moss ball sinks one the same way */
    for (i = 0; i < s->trap_count; i++)
        if (s->trap_kind[i] == TRAP_BALL && s->trap_state[i] > 0 && fx_abs(x - FX(s->trap_x[i])) <= FX(MOSSMAT_W / 2))
            return MAX_QUAGS + i;
    return -1;
}

/* Mosslurven's traps (fas 3). A trip wire: who walks over it on the ground trips and lies a
   while, and it snaps; a jump goes over it, and Majken's cone shoots it off. A moss ball: as he
   runs past its place he drops it, and it lies there as a moss mat for MOSSMAT_LIFE, sinking
   one who stands still on it like the bog's gungfly. */
void traps_shot(game_state *s, fx x, fx y)
{
    int i;
    for (i = 0; i < s->trap_count; i++)
        if (s->trap_kind[i] == TRAP_WIRE && s->trap_state[i] == 1 && fx_abs(x - FX(s->trap_x[i])) < FX(TRIP_SHOT_DX) &&
            y > FX(s->ground_y - 40)) {
            s->trap_state[i] = 0;
            game_emit(s, EV_SOUND, SFX_PIP, 0, x, y);
        }
}

void traps_step(game_state *s)
{
    int i, k;
    for (i = 0; i < s->trap_count; i++) {
        fx tx = FX(s->trap_x[i]);
        if (s->trap_kind[i] == TRAP_BALL) {
            if (s->trap_state[i] > 0 && ++s->trap_state[i] > MOSSMAT_LIFE) s->trap_state[i] = -1;
            if (s->trap_state[i] == 0 && !s->moss.escaped && s->moss.b.x > tx) {
                s->trap_state[i] = 1;
                game_emit(s, EV_SOUND, SFX_TUMBLE, 0, tx, FX(s->ground_y));
                if (!(s->trap_tip & 2)) {
                    s->trap_tip |= 2;
                    game_emit(s, EV_TEXT, STR_MOSSBALL_TIP, 0, tx, FX(s->ground_y - 150));
                }
            }
            continue;
        }
        if (s->trap_state[i] != 1) continue;
        for (k = 0; k < s->player_count; k++) {
            player_t *p = &s->players[k];
            if (p->stuck > 0 || p->resting || p->bubble || p->horse || p->riding || !p->b.ground ||
                p->b.y != FX(s->ground_y))
                continue;
            if (fx_abs(p->b.x - tx) >= FX(8)) continue;
            s->trap_state[i] = 0; /* it snaps */
            p->stuck = TRIP_STUCK;
            p->slide = 0;
            p->b.vx = 0;
            game_emit(s, EV_SOUND, SFX_TUMBLE, k, p->b.x, p->b.y);
            if (!(s->trap_tip & 1)) {
                s->trap_tip |= 1;
                game_emit(s, EV_TEXT, STR_TRIP_TIP, 0, p->b.x, p->b.y - FX(150));
            }
            break;
        }
    }
}

void quags_step(game_state *s)
{
    int i;
    if (!s->quag_count && !s->trap_count) return;
    for (i = 0; i < s->player_count; i++) {
        player_t *p = &s->players[i];
        if (p->stuck > 0 || quag_at(s, p->b.x) < 0 || p->resting || p->bubble || p->horse || p->riding ||
            !p->b.ground || p->b.y != FX(s->ground_y) || p->b.vx != 0) {
            p->sink = 0;
            continue;
        }
        if (!s->quag_tip && p->sink == TICKS(300)) {
            s->quag_tip = 1;
            game_emit(s, EV_TEXT, STR_QUAG_TIP, 0, p->b.x, p->b.y - FX(150));
        }
        if (++p->sink < QUAG_SINK) continue;
        p->sink = 0;
        p->stuck = QUAG_STUCK;
        p->slide = 0;
        game_emit(s, EV_SOUND, SFX_TUMBLE, i, p->b.x, p->b.y);
    }
}

/* Tjärnen's fog banks (fas 3): the platforms in one are there, but the shells draw them only
   near a player, so the one in front shows the other the way. The core only says the tip. */
int fog_hides(const game_state *s, fx x)
{
    int i, k;
    for (i = 0; i < s->fog_count; i++) {
        if (x < FX(s->fog_x0[i]) || x > FX(s->fog_x1[i])) continue;
        /* Stina's lantern shows them twice as far (docs/FIGURER.md) */
        for (k = 0; k < s->player_count; k++)
            if (fx_abs(s->players[k].b.x - x) < FX(s->players[k].b.type == CHAR_STINA ? 2 * FOG_SEE : FOG_SEE)) return 0;
        return 1;
    }
    return 0;
}

void fog_step(game_state *s)
{
    int i, k;
    if (s->fog_tip) return;
    for (i = 0; i < s->fog_count; i++)
        for (k = 0; k < s->player_count; k++)
            if (s->players[k].b.x > FX(s->fog_x0[i] - 60) && s->players[k].b.x < FX(s->fog_x1[i])) {
                s->fog_tip = 1;
                game_emit(s, EV_TEXT, STR_FOG_TIP, 0, s->players[k].b.x, FX(140));
                return;
            }
}

void bushes_step(game_state *s)
{
    int k, i;
    for (i = 0; i < s->bush_count; i++)
        if (s->bush_shake[i] > 0) s->bush_shake[i]--;
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        if (p->resting || p->bubble || p->riding || p->b.y < FX(s->ground_y - 30)) continue;
        for (i = 0; i < s->bush_count; i++) {
            if (p->b.x < FX(s->bush_x0[i] - BODY_HALF_W) || p->b.x > FX(s->bush_x1[i] + BODY_HALF_W)) continue;
            if (!s->bush_tip) {
                s->bush_tip = 1;
                game_emit(s, EV_TEXT, STR_BUSH_TIP, 0, FX((s->bush_x0[i] + s->bush_x1[i]) / 2), FX(s->ground_y - 160));
            }
            if (player_can(s, k, CAN_BREAK)) {
                if (fx_abs(p->b.vx) > BUSH_CREEP && !s->bush_shake[i]) game_emit(s, EV_SOUND, SFX_RUSTLE, k, p->b.x, p->b.y);
                if (fx_abs(p->b.vx) > BUSH_CREEP) s->bush_shake[i] = BUSH_SHAKE;
            } else {
                p->b.vx = fx_clamp(p->b.vx, -BUSH_CREEP, BUSH_CREEP);
            }
        }
    }
}

/* Who stands still on the ground with nothing over the head, and for how long (the owl). */
void owls_watch(game_state *s)
{
    int k, i;
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        int covered = 0;
        if (!p->b.ground || fx_abs(p->b.vx) > OWL_MOVING || p->resting || p->bubble || p->horse || p->riding) {
            p->still = 0;
            continue;
        }
        for (i = 0; i < s->platform_count && !covered; i++) {
            const platform_t *pl = &s->platforms[i];
            int32_t feet = FX_INT(p->b.y);
            covered = p->b.x >= FX(pl->x) && p->b.x <= FX(pl->x + pl->w) && pl->y < feet - 40 && pl->y > feet - OWL_COVER;
        }
        p->still = covered ? 0 : p->still + 1;
    }
}

static void move_dig(game_state *s, creature_t *e)
{
    int32_t phase = e->t % (BADGER_DIG_EVERY + BADGER_DIG_TICKS);
    if (phase >= BADGER_DIG_EVERY) { /* digging */
        if (phase == BADGER_DIG_EVERY + BADGER_DIG_TICKS - 1) dig(s, e);
        return;
    }
    e->x += BADGER_SPEED * e->dir;
    if (fx_abs(e->x - e->home_x) > FX(BADGER_RANGE) || over_water(s, e->x + FX(16) * e->dir) >= 0) {
        e->dir = -e->dir;
        e->x += BADGER_SPEED * e->dir;
    }
}

void holes_fill(game_state *s, fx x, int32_t reach)
{
    int i, k, filled = 0;
    for (i = 0; i < MAX_HOLES; i++) {
        if (!s->hole_age[i] || fx_abs(x - FX(s->hole_x[i])) >= FX(reach)) continue;
        s->hole_age[i] = 0;
        filled = 1;
        for (k = 0; k < s->player_count; k++) /* whoever sat in it is out */
            if (s->players[k].stuck > 0 && hole_at(s, s->players[k].b.x) < 0) s->players[k].stuck = 0;
    }
    if (filled && !(s->hole_tips & 2)) {
        s->hole_tips |= 2;
        game_emit(s, EV_TEXT, STR_HOLE_FILLED, 0, x, FX(s->ground_y - 60));
    }
}

/* Walking into a hole, one falls in and climbs out a moment later (no horse is lost). */
void holes_step(game_state *s)
{
    int i, h;
    for (i = 0; i < MAX_HOLES; i++)
        if (s->hole_age[i] && s->hole_age[i] < 0x7fffffff) s->hole_age[i]++;
    for (i = 0; i < s->player_count; i++) {
        player_t *p = &s->players[i];
        if (p->stuck > 0) {
            if (--p->stuck == 0) {
                p->hole_out = hole_at(s, p->b.x) + 1;
                p->b.vy = -RESPAWN_HOP; /* a little hop up out of it */
                p->b.ground = 0;
                p->b.coyote = 0; /* (and no jump on top of the hop) */
                p->b.jbuf = 0;
            }
            continue;
        }
        h = hole_at(s, p->b.x);
        if (h < 0) { p->hole_out = 0; continue; }
        if (h + 1 == p->hole_out || p->resting || p->bubble || p->horse || p->riding || !p->b.ground ||
            p->b.y != FX(s->ground_y))
            continue;
        p->stuck = HOLE_STUCK;
        p->b.x = FX(s->hole_x[h]);
        p->b.vx = 0;
        p->slide = 0;
        game_emit(s, EV_SOUND, SFX_TUMBLE, i, p->b.x, p->b.y);
    }
}

static void move_wave(creature_t *e)
{
    e->x += CROW_SPEED * e->dir;
    e->y = e->base_y + CROW_AMPLITUDE * fx_sin((fx)((uint32_t)CROW_ANGLE_STEP * (uint32_t)e->t)); /* wraps, as move_hover */
    if (fx_abs(e->x - e->home_x) > FX(CROW_RANGE)) e->dir = -e->dir;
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
        } else if (e->held && e->stun <= 0) {
            /* a meeting moves it (troll.c, encounter.c) */
        } else if (e->stun > 0) {
            /* it does not get up under someone's feet: whoever walks past it is not hurt */
            if (e->stun > 1 || !creature_touches_player(s, e))
                if (--e->stun == 0) e->stun_kind = STUN_NONE;
        } else if (s->easy && (s->tick & 1)) {
            /* the easy setting: the väsen move at half the speed (their clock too: a badger's dig
               and a wisp's circle run on e->t) */
            e->t--;
        } else {
            switch (CREATURE_DEFS[e->type].move) {
            case MOVE_PATROL: move_patrol(s, e); break;
            case MOVE_HOP: move_hop(s, e); break;
            case MOVE_WAVE: move_wave(e); break;
            case MOVE_HOVER: move_hover(e); break;
            case MOVE_CHASE: move_chase(s, e); break;
            case MOVE_DIG: move_dig(s, e); break;
            case MOVE_PERCH: move_perch(s, e); break;
            default: break;
            }
        }
        if (s->bonus.on) e->x = game_wrap(s, e->x);
        /* a creature on the ground turns at the edge of a pit */
        if (s->pit_count && !CREATURE_FLIES(e) && e->platform < 0 && !e->gone && pit_at(s, e->x) >= 0) {
            e->dir = -e->dir;
            e->vx = -e->vx;
            while (pit_at(s, e->x) >= 0) e->x += FX(4) * e->dir;
        }

        /* Touching a player. */
        for (k = 0; k < s->player_count; k++) {
            player_t *p = &s->players[k];
            if (e->gone) break;
            /* down on it from above (a belly flop too): it falls asleep, and one bounces up (core/hinder.c) */
            if (!e->held && p->slide <= 0 && stomps_on(s, p, e)) {
                creature_stomp(s, k, e);
                continue;
            }
            if (feet_dx(s, p->b.x, e->x) < FX(TOUCH_DX) &&
                fx_abs((p->b.y - FX(30)) - (e->y - FX(12))) < FX(TOUCH_DY)) {
                /* a meeting's thief or choir is no fighter: whoever runs into it scares it off */
                if (p->horse || (e->held && e->stun <= 0)) { creature_scare(s, e); continue; }
                if (p->burrow || p->resting || p->bubble) continue;
                if (e->stun > 0) continue;
                if (e->type == CREATURE_MAGPIE) { magpie_steal(s, e, k); continue; } /* no harm, only theft */
                /* närkamp (docs/FIGURER.md): standing his ground and facing it, he knocks it over */
                if (player_can(s, k, CAN_BLOCK) && p->b.ground && p->hurt <= 0 && !p->resting && !p->bubble && !CREATURE_LIGHT(e) &&
                    game_dx(s, e->x, p->b.x) * p->b.dir >= 0) {
                    creature_stun(s, e, STUN_FALL);
                    e->x += p->b.dir * FX(TOUCH_DX); /* out of his way */
                    p->b.vx = 0;
                    continue;
                }
                if (s->bonus.on && p->hurt <= 0 && !p->resting && !p->bubble) {
                    bonus_hurt(s, k);
                    if (e->type == CREATURE_CAT) e->t = CAT_RUN_TICKS; /* pleased with itself: it sits a while */
                }
                player_hurt(s, k, e->x);
            }
        }
    }
}

/* ------------------------------------------------------------------ players */

/* A knock: pushed away and blinking; it costs a horse when `costs` (not a fall into a hölje). */
static void knock(game_state *s, int idx, fx from_x, int costs)
{
    player_t *p = &s->players[idx];
    if (p->hurt > 0 || p->resting || p->bubble || s->lost || p->horse || p->burrow) return;
    p->hurt = HURT_TICKS;
    p->grace = 0;
    p->b.vx = (p->b.x < from_x ? -1 : 1) * (HURT_PUSH * figure_push(p->b.type) / 100);
    p->b.vy = -HURT_HOP;
    p->b.ground = 0;
    p->b.coyote = 0; /* thrown back, not a ledge just left: no jump out of it */
    p->b.jbuf = 0;
    p->pound = 0;
    p->slide = 0;
    if (s->bonus.on) return; /* a bonus level takes no horses (bonus_hurt took the strawberries) */
    if (s->dream) return; /* a dream takes nothing: back on the bank, and Mosslurven comes closer */
    if (!costs) return; /* a hölje only sends one back to the bank (docs/planer/PLAN_DROMBRON.md) */
    if (s->kulle.on) return; /* on the top no one is to lose: a knock only pushes */
    if (s->scroll) { /* the dawn chase cannot be lost: a knock costs a little of the night */
        s->night += NIGHT_OF(s, DAWN_HURT_NIGHT);
        if (s->night > s->night_full) s->night = s->night_full;
        game_emit(s, EV_SOUND, SFX_HURT, idx, p->b.x, p->b.y);
        return;
    }
    p->horses--;
    p->regen = 0;
    if (s->night_region == 1 && !(s->learn_tips & 2)) { /* Trädgården: what a horse is, the first time one goes */
        s->learn_tips |= 2;
        game_emit(s, EV_TEXT, STR_TIP_HORSE, 0, p->b.x, p->b.y - FX(170));
    }
    seed_let_go(s, idx); /* the knock blows the seed away */
    lantern_put_down(s, idx); /* and drops the lantern */
    stone_drop(s, idx); /* and the stone */
    game_emit(s, EV_SOUND, SFX_HURT, idx, p->b.x, p->b.y);
    if (p->horses <= 0) {
        /*
         * Out of horses: the figure catches its breath for a while, out of the game, and then
         * appears next to the other one (designdokumentet). If the other one is already
         * catching its breath, both are out: game over, and the level starts over.
         */
        p->horses = 0;
        if (s->spare > 0) {
            /* a spare horse won in a bonus level comes running */
            s->spare--;
            p->horses = 1;
            game_emit(s, EV_TEXT, STR_SPARE_HORSE, 0, p->b.x, p->b.y - FX(150));
            game_emit(s, EV_SOUND, SFX_NEIGH, idx, p->b.x, p->b.y);
            return;
        }
        if (others_resting(s, idx)) {
            s->lost = 1;
            game_emit(s, EV_TEXT, STR_BOTH_OUT, 0, s->camera_x + FX(VIEW_W / 2), FX(160));
            game_emit(s, EV_LOST, 0, 0, 0, 0);
            return;
        }
        p->resting = REST_TICKS;
        p->attack = p->blow = 0;
        if (p->riding) { /* out of breath on his shoulders: she is off them, not resting up there */
            p->riding = 0;
            p->remount = REMOUNT_TICKS;
        }
        if (s->flowers) {
            int have[FLOWER_KINDS], n = 0, f;
            for (f = 0; f < FLOWER_KINDS; f++)
                if (s->flowers & (1 << f)) have[n++] = f;
            s->flowers &= ~(1 << have[rng_range(&s->rng, 0, n)]);
        }
        game_emit(s, EV_TEXT, p->b.type == CHAR_LASSE ? STR_LASSE_RESPAWN : p->b.type == CHAR_STINA ? STR_STINA_RESPAWN : STR_MAJKEN_RESPAWN, 0,
                  p->b.x, p->b.y - FX(150));
    }
}

void player_hurt(game_state *s, int idx, fx from_x) { knock(s, idx, from_x, 1); }

static void shockwave(game_state *s, player_t *p)
{
    int i;
    game_emit(s, EV_SHAKE, 0, 10, p->b.x, p->b.y);
    game_emit(s, EV_SHOCKWAVE, 0, 0, p->b.x, p->b.y);
    game_emit(s, EV_SOUND, SFX_POUND, 0, p->b.x, p->b.y);
    /* it scares nothing off (each figure has one attack, docs/FIGURER.md), but it opens a curled
       vätte and knocks it over: a stone near players that nothing else gets at (Berget) */
    for (i = 0; i < MAX_CREATURES; i++) {
        creature_t *e = &s->creatures[i];
        if (e->active && !e->gone && e->type == CREATURE_VATTE && fx_abs(e->x - p->b.x) < FX(POUND_RADIUS) &&
            fx_abs(e->y - p->b.y) < FX(POUND_HEIGHT)) {
            e->hop = 0;
            creature_stun(s, e, STUN_FALL);
        }
    }
    holes_fill(s, p->b.x, HOLE_FILL_REACH);
    if (s->stone_count) stones_pound(s, p->b.x, p->b.y);
}

void player_landed(game_state *s, player_t *p)
{
    if (p->pound) {
        p->pound = 0;
        shockwave(s, p);
        cave_disturb(s, p->b.x, p->b.y);
    }
}

static int pressed(input_t now, int32_t prev, int bit) { return (now & bit) && !(prev & bit); }

/* Off the ground's rules (on the horse, on his shoulders, floating, resting): no late jump and
   no saved one, so nothing goes off when she sits down or he lands. */
static void no_jump_help(player_t *p) { p->b.coyote = p->b.jbuf = p->b.glide = 0; }

/* Both hands on a seed's stalk, or the lantern in one hand: no throwing, shooting, blowing,
   belly flop or slide. Attack lets go of it (and does nothing else that step); the lantern is
   set down where one stands. */
static input_t hands(game_state *s, int idx, input_t k)
{
    player_t *p = &s->players[idx];
    if (pressed(k, p->prev_input, IN_DOWN) && !lantern_held(s, idx) && p->seed <= 0 && chime_ring(s, idx)) k = (input_t)(k & ~IN_DOWN);
    k = stone_hands(s, idx, k, p->prev_input);
    if (lantern_held(s, idx)) {
        if (pressed(k, p->prev_input, IN_ATTACK)) lantern_put_down(s, idx);
        return (input_t)(k & ~(IN_ATTACK | IN_DOWN));
    }
    if (p->seed <= 0) return k;
    if (pressed(k, p->prev_input, IN_ATTACK)) seed_let_go(s, idx);
    return (input_t)(k & ~(IN_ATTACK | IN_DOWN));
}

static int index_of(const game_state *s, const player_t *p) { return (int)(p - s->players); }
/* The shoulders: the one who carries p, and the one riding on p (0: nobody). With two, the other. */
static player_t *carrier_of(game_state *s, const player_t *p) { return &s->players[player_carrier(s, index_of(s, p))]; }
static player_t *rider_of(game_state *s, const player_t *p)
{
    int r = player_rider(s, index_of(s, p));
    return r >= 0 ? &s->players[r] : 0;
}

/* The shoulder throw: the one who carries throws the other high and far ahead instead of the key. */
static void shoulder_throw(game_state *s, player_t *l)
{
    player_t *m = rider_of(s, l);
    if (!m) return;
    m->riding = 0;
    m->remount = REMOUNT_TICKS;
    m->b.vx = l->b.vx / 4 + SHOULDER_THROW_VX * l->b.dir;
    m->b.vy = -SHOULDER_THROW_VY;
    m->b.dir = l->b.dir;
    m->b.ground = 0;
    m->b.coast = 1;
    l->attack = KEY_ATTACK_TICKS;
    l->cool = KEY_COOLDOWN;
    game_emit(s, EV_SOUND, SFX_THROW, index_of(s, l), l->b.x, l->b.y);
    game_emit(s, EV_TEXT, STR_SHOULDER_THROW, 0, l->b.x, l->b.y - FX(150));
}

/* KIT_KEY: the steel key, his one attack, and the belly flop (Lasse) */
static void key_actions(game_state *s, player_t *p, input_t in)
{
    int attack = pressed(in, p->prev_input, IN_ATTACK);
    int carrying = rider_of(s, p) != 0;
    if (attack && carrying && p->cool <= 0) {
        shoulder_throw(s, p);
    } else if (attack && p->cool <= 0 && count_projectiles(s, PROJ_KEY) == 0) {
        p->attack = KEY_ATTACK_TICKS;
        p->cool = KEY_COOLDOWN;
        throw_key(s, index_of(s, p));
    }
    if (pressed(in, p->prev_input, IN_DOWN) && !p->b.ground && !p->pound && !carrying) {
        p->pound = 1;
        p->b.vy = POUND_SPEED;
        p->b.vx = fx_mul(p->b.vx, POUND_VX_KEEP);
    }
}

/* a player's dandelion puff whose lead seed is still out */
static int lead_out(const game_state *s, int idx)
{
    int i;
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (s->projectiles[i].active && s->projectiles[i].lead && s->projectiles[i].owner == idx) return 1;
    return 0;
}

/* KIT_SLING: the dandelion, her one attack, and the slide tackle (Majken) */
static void sling_actions(game_state *s, player_t *p, input_t in)
{
    int attack = pressed(in, p->prev_input, IN_ATTACK);
    const char_tuning *t = body_tuning(&p->b);
    if (attack && p->cool <= 0 && !lead_out(s, index_of(s, p))) {
        p->blow = BLOW_TICKS;
        p->cool = BLOW_COOLDOWN;
        blow_dandelion(s, index_of(s, p));
    }
    if (pressed(in, p->prev_input, IN_DOWN) && p->b.ground && !p->riding && !p->horse && /* (carried, the ground and speed are the carrier's) */
        fx_abs(p->b.vx) > fx_mul(t->walk_max, SLIDE_MIN_SPEED_MUL) && p->slide <= 0 && p->cool <= 0) {
        p->slide = SLIDE_TICKS;
        p->cool = SLIDE_COOLDOWN;
        p->b.vx = fx_mul(t->run_max, SLIDE_SPEED_MUL) * p->b.dir;
        game_emit(s, EV_SOUND, SFX_SLIDE, 0, p->b.x, p->b.y);
    }
}

/* KIT_WHISTLE: the sound wave, her one attack (Stina) */
static void whistle_actions(game_state *s, player_t *p, input_t in)
{
    int attack = pressed(in, p->prev_input, IN_ATTACK);
    if (attack && p->cool <= 0 && count_projectiles(s, PROJ_WAVE) == 0) {
        p->attack = WAVE_ATTACK_TICKS;
        p->cool = WAVE_COOLDOWN;
        blow_wave(s, index_of(s, p));
    }
}

/* The kit of one without the key: one carrying the other throws her up instead (as Lasse does) */
static void small_kit(game_state *s, player_t *p, input_t in)
{
    if (pressed(in, p->prev_input, IN_ATTACK) && p->cool <= 0 && rider_of(s, p) &&
        player_can(s, index_of(s, p), CAN_CARRY)) {
        shoulder_throw(s, p);
        return;
    }
    if (player_can(s, index_of(s, p), KIT_WHISTLE)) whistle_actions(s, p, in);
    else sling_actions(s, p, in);
}

/* Left before (or fallen back out of) deep water, with no pads in it: he who carries wades only
   with somebody on his shoulders, so once he is over he does not come back for her, and with
   everybody he can carry over it already he does not get over himself. The one to float to, or
   -1. (Not over the water: that one may be on the way on a moving platform. One out of breath or
   in a bubble is nowhere yet: wait and see where she ends up.) */
static int left_by_deep(const game_state *s, int i)
{
    int w, k, c = who_can(s, CAN_CARRY);
    fx x = s->players[i].b.x;
    if (c < 0 || s->encounter) return -1;
    for (w = 0; w < s->water_count; w++) {
        const water_t *wa = &s->waters[w];
        if (x < FX(wa->x0 - BUBBLE_DEEP) || x >= FX(wa->x0) || water_holje(s, w)) continue;
        for (k = 0; k < s->player_count; k++) {
            const player_t *q = &s->players[k];
            if (k != i && (i == c || k == c) && (q->resting || q->bubble || q->b.x < FX(wa->x1))) break;
        }
        if (k < s->player_count) continue;
        for (k = 0; k < s->lily_count; k++)
            if (s->lilies[k].x >= wa->x0 && s->lilies[k].x < wa->x1) break;
        if (k == s->lily_count) return i == c ? player_ahead(s, i) : c;
    }
    return -1;
}

/*
 * A player left outside the picture for a while floats back to the other one in a bubble
 * (designdokumentet). While floating there is no gravity, no input and no harm.
 */
static int bubble_step(game_state *s, int i)
{
    player_t *p = &s->players[i];
    int to = player_ahead(s, i), deep = left_by_deep(s, i); /* with three: the nearest one ahead who is there */
    const body_t *o;
    if (deep >= 0) to = deep; /* (not to another one left there) */
    if (to < 0) {
        if (!p->bubble) return 0; /* nobody to float to */
        to = player_other(s, i);
    }
    o = &s->players[to].b;
    /* outside the narrowest picture (the Mac's); over the network, too far behind the other,
       who is then the one going on */
    fx left = game_seen_left(s) - FX(BUBBLE_MARGIN);
    fx right = game_seen_left(s) + FX(VIEW_SEEN_W + BUBBLE_MARGIN);
    if (!p->bubble) {
        int out = s->split ? o->x - p->b.x > FX(SPLIT_BUBBLE) : (p->b.x < left || p->b.x > right);
        p->outside = out || deep >= 0 ? p->outside + 1 : 0;
        if (p->outside < BUBBLE_DELAY || s->players[to].bubble || s->players[to].burrow) return 0;
        if (crack_between(s, p->b.x, o->x)) return 0; /* not past a heap: it waits there for her */
        if (s->shelf_count && ((p->b.x > FX(s->shelves[0].x) && p->b.x < FX(s->shelves[0].x + s->shelves[0].w)) ||
                               (o->x > FX(s->shelves[0].x) && o->x < FX(s->shelves[0].x + s->shelves[0].w))))
            return 0; /* the split ways: each on its own way, nobody floated onto the other's */
        p->bubble = 1;
        p->outside = 0;
        p->slide = p->pound = p->attack = p->blow = 0;
    }
    {
        fx tx = o->x - FX(RESPAWN_OFFSET) * o->dir, ty = o->y - FX(BUBBLE_ABOVE);
        int w;
        if (s->players[to].resting || s->players[to].bubble) {
            /* the other is not there but floats along with this one (after each other they would
               climb for ever): let go right here, by a pit on the edge before it */
            w = pit_at(s, p->b.x);
            tx = w >= 0 ? FX(s->pit_x0[w] - PIT_EDGE_BACK) : p->b.x;
            ty = FX(s->ground_y - BUBBLE_ABOVE);
        } else if (pit_at(s, tx) >= 0 || over_water(s, tx) >= 0) {
            tx = o->x; /* not let go over the pit (core/hinder.c) or the water behind */
        }
        w = over_water(s, tx);
        if (w >= 0) /* the nearest bank */
            tx = tx - FX(s->waters[w].x0) < FX(s->waters[w].x1) - tx ? FX(s->waters[w].x0 - WATER_BANK) : FX(s->waters[w].x1 + WATER_BANK);
        fx dx = tx - p->b.x, dy = ty - p->b.y, d = fx_hypot(dx, dy);
        if (d < FX(BUBBLE_ARRIVE) || d < BUBBLE_SPEED) {
            p->b.x = tx;
            p->b.y = ty;
            p->b.vx = 0;
            p->b.vy = 0;
            p->b.ground = 0;
            p->bubble = 0;
            if (p->hurt < BUBBLE_GRACE) { /* let go: safe until down (and no find, secret.c) */
                p->grace = BUBBLE_GRACE - p->hurt; /* (but not knocked: it may land on Bäckahästen, horse.c) */
                p->hurt = BUBBLE_GRACE;
            }
            return 1;
        }
        p->b.vx = (fx)(((int64_t)dx * BUBBLE_SPEED) / d);
        p->b.vy = (fx)(((int64_t)dy * BUBBLE_SPEED) / d);
        p->b.x += p->b.vx;
        p->b.y += p->b.vy;
        p->b.ground = 0;
        p->b.dir = dx < 0 ? -1 : 1;
    }
    return 1;
}

/*
 * In the water: out on the bank before the water, a horse poorer (unless the figure is still
 * blinking from the last knock, as after catching its breath). A hölje has no bottom to wade
 * on, and takes no horse: it only puts one back on the bank.
 */
static void fell_in(game_state *s, int idx)
{
    player_t *p = &s->players[idx];
    int w = over_water(s, p->b.x), holje = water_holje(s, w);
    fx surface = FX(s->ground_y + WATER_BELOW);
    if (w < 0 || (p->b.wade && !holje) || p->b.y < surface + FX(WATER_SINK)) return;
    game_emit(s, EV_SPLASH, 0, idx, p->b.x, surface);
    game_emit(s, EV_SOUND, SFX_SPLASH, idx, p->b.x, surface);
    p->b.x = FX(s->waters[w].x0 - WATER_BANK);
    p->b.y = FX(s->ground_y);
    p->b.vx = p->b.vy = 0;
    p->b.ground = 1;
    p->slide = p->pound = 0;
    /* pushed back from the water, away from it */
    knock(s, idx, p->b.x + FX(1), !holje);
}

/*
 * Network play: the rubber band. Further than SPLIT_PULL from the other player, running away
 * from them gets slower, down to a stop at SPLIT_FAR. Towards them is always free, and a leap
 * off a horse or a throw (coasting) is not held back.
 */
static void rubber_band(game_state *s, int i, fx old_x)
{
    body_t *b = &s->players[i].b;
    const body_t *o = &s->players[player_other(s, i)].b;
    fx d = b->x - o->x, away = b->x - old_x, room, allowed;
    if (!s->split || b->coast || (d > 0) != (away > 0) || away == 0) return;
    if (fx_abs(d) <= FX(SPLIT_PULL)) return;
    /* the step may take it this far: its own speed, scaled down over the band */
    room = FX(SPLIT_FAR) - fx_abs(d - away);
    if (room < 0) room = 0;
    allowed = (fx)((int64_t)fx_abs(away) * room / FX(SPLIT_FAR - SPLIT_PULL));
    if (allowed >= fx_abs(away)) return;
    b->x = old_x + (away > 0 ? allowed : -allowed); /* (its speed stays: it strains against the band) */
}

/* ------------------------------------------------------------------ together */

/* Lasse can carry her: not knocked, floating, out of breath or in a belly flop. */
static int can_carry(const player_t *l) { return !l->resting && !l->bubble && !l->burrow && l->hurt <= l->grace && !l->pound; }

/* Off his shoulders: a little hop to the side, and a moment before she can sit down again. */
static void get_off(game_state *s, player_t *m, fx vx, fx vy)
{
    m->riding = 0;
    m->remount = REMOUNT_TICKS;
    m->b.vx = vx;
    m->b.vy = vy;
    m->b.ground = 0;
}

/* Falling onto the one who can carry from above: she sits down on his shoulders. */
static void try_mount(game_state *s, player_t *m)
{
    const player_t *l = carrier_of(s, m);
    int up = figure_shoulder(l->b.type);
    fx seat = l->b.y - FX(up);
    if (!player_can(s, index_of(s, l), CAN_CARRY)) return;
    if (m->riding || m->remount > 0 || m->hurt > m->grace || m->b.ground || m->b.vy < 0 || !can_carry(l) || stone_held(s, index_of(s, l))) return;
    if (player_rider(s, index_of(s, l)) >= 0) return; /* one on the shoulders at a time: no tower */
    if (fx_abs(m->b.x - l->b.x) > FX(MOUNT_DX)) return;
    if (m->b.y < l->b.y - FX(MOUNT_TOP - SHOULDER_Y + up) || m->b.y > l->b.y - FX(MOUNT_LOW)) return;
    m->riding = 1;
    m->b.x = l->b.x - FX(SHOULDER_BACK) * l->b.dir;
    m->b.y = seat;
    m->b.vx = l->b.vx;
    m->b.vy = l->b.vy;
    m->b.ground = l->b.ground;
    m->b.coast = 0;
    m->slide = m->pound = 0;
    game_emit(s, EV_SOUND, SFX_BERRY, index_of(s, m), m->b.x, seat);
}

/*
 * On his shoulders she goes where he goes. A jump takes her high up from there, ↓ takes her
 * down, and she can still shoot. If he is knocked, floats away or runs out of breath, she falls
 * off; if she is hit, so does she.
 */
static int shoulder_step(game_state *s, player_t *m, input_t k)
{
    const player_t *l = carrier_of(s, m);
    int move = ((k & IN_RIGHT) ? 1 : 0) - ((k & IN_LEFT) ? 1 : 0);
    if (!m->riding) return 0;
    if (!can_carry(l) || m->hurt > m->grace || m->resting) {
        get_off(s, m, m->hurt > m->grace ? m->b.vx : l->b.vx, m->hurt > m->grace ? m->b.vy : -GET_OFF_HOP);
        return 0;
    }
    m->b.x = l->b.x - FX(SHOULDER_BACK) * l->b.dir;
    m->b.y = l->b.y - FX(figure_shoulder(l->b.type));
    m->b.vx = l->b.vx;
    m->b.vy = l->b.vy;
    m->b.ground = l->b.ground;
    m->b.landed = 0;
    m->b.hold = l->b.hold;
    m->outside = 0;
    if (move) m->b.dir = move;
    if (pressed(k, m->prev_input, IN_JUMP)) {
        get_off(s, m, l->b.vx, -SHOULDER_JUMP);
        game_emit(s, EV_SOUND, SFX_JUMP, m->b.type, m->b.x, m->b.y);
    } else if (pressed(k, m->prev_input, IN_DOWN)) {
        get_off(s, m, l->b.vx + GET_OFF_VX * (move ? move : m->b.dir), -GET_OFF_HOP);
    }
    return 1;
}

/* The one who carries wades through deep water while he carries her, and on until he is out of it. */
static void carry_wading(game_state *s, player_t *l)
{
    int carrying = rider_of(s, l) != 0;
    int in_water = over_water(s, l->b.x) >= 0 && l->b.y > FX(s->ground_y + WATER_BELOW);
    if (carrying) l->wading = 1;
    else if (!in_water) l->wading = 0;
    l->b.wade = l->wading ? LASSE_WADE_DEPTH : 0;
}

void players_step(game_state *s, const input_t *in)
{
    int i;
    for (i = 0; i < s->player_count; i++) {
        player_t *p = &s->players[i];
        input_t k = in[i];
        int move = ((k & IN_RIGHT) ? 1 : 0) - ((k & IN_LEFT) ? 1 : 0);
        int lure = rade_lure(s, i), resist = 0;
        int32_t hurt_before = p->hurt;
        if (p->hurt <= 0) p->grace = 0;
        p->crawl = 0; /* set again below, on her own two feet */
        if (lure) {
            /* Skogsrået draws them to her: they walk, and can only hold back a little */
            resist = (lure > 0 ? (k & IN_LEFT) : (k & IN_RIGHT)) != 0;
            k = 0;
            move = lure;
        }
        if (p->resting) {
            /* invisible, carried along with the other player until it is back (with three, the
               nearest who is not resting: the others help one up) */
            const player_t *helper = &s->players[player_helper(s, i)];
            const body_t *o = &helper->b;
            p->b.x = o->x - FX(RESPAWN_OFFSET) * o->dir;
            if (pit_at(s, p->b.x) >= 0) p->b.x = o->x; /* not back into the pit behind (core/hinder.c) */
            p->b.y = helper->burrow ? FX(s->ground_y) : o->y; /* (not down in the burrow with the helper: on the ground over it) */
            p->b.vx = p->b.vy = 0;
            p->b.ground = helper->burrow ? 1 : o->ground;
            p->pound = 0;
            p->outside = 0;
            p->hurt = p->grace = 0;
            if (!s->lost && --p->resting == 0) {
                p->horses = MAX_HORSES;
                p->hurt = HURT_TICKS; /* blinks a moment, safe */
                p->b.vy = -RESPAWN_HOP;
                p->b.ground = 0;
                p->b.dir = o->dir;
            }
            no_jump_help(p);
            p->prev_input = k;
            continue;
        }
        if (p->remount > 0) p->remount--;
        if (burrow_step(s, i)) {
            /* in a burrow (core/hinder.c): under the ground, on the way to its end */
            if (p->cool > 0) p->cool--;
            no_jump_help(p);
            p->prev_input = k;
            continue;
        }
        if (p->horse) {
            /* on Bäckahästen: it decides where to go; jump to get off, and throw or shoot */
            if (pressed(k, p->prev_input, IN_JUMP)) horse_jump_off(s, i);
            else if (pressed(k, p->prev_input, IN_DOWN)) horse_calm_press(s, i);
            if (p->cool > 0) p->cool--;
            if (player_can(s, i, KIT_KEY)) key_actions(s, p, k & IN_ATTACK);
            else small_kit(s, p, k & IN_ATTACK);
            if (p->attack > 0) p->attack--;
            if (p->blow > 0) p->blow--;
            if (p->hurt > 0) p->hurt--;
            no_jump_help(p);
            p->prev_input = k;
            continue;
        }
        if (p->riding) {
            shoulder_step(s, p, k);
            if (p->cool > 0) p->cool--;
            if (player_can(s, i, KIT_KEY)) key_actions(s, p, hands(s, i, k));
            else small_kit(s, p, hands(s, i, k));
            if (p->attack > 0) p->attack--;
            if (p->blow > 0) p->blow--;
            if (p->hurt > 0) p->hurt--;
            no_jump_help(p);
            p->prev_input = k;
            continue;
        }
        if (bubble_step(s, i)) {
            if (p->hurt > 0) p->hurt--;
            if (p->cool > 0) p->cool--;
            no_jump_help(p);
            p->prev_input = k;
            continue;
        }
        if (s->burrow_count && player_can(s, i, CAN_CRAWL) && p->b.ground && fx_abs(p->b.y - FX(s->ground_y)) < FX_ONE &&
            pressed(k, p->prev_input, IN_DOWN) && p->hurt <= p->grace && p->slide <= 0 && p->stuck <= 0 && !lure &&
            !lantern_held(s, i) && p->seed <= 0 && !stone_held(s, i) && !rider_of(s, p) &&
            burrow_mouth(s, p->b.x) >= 0) {
            burrow_enter(s, i, burrow_mouth(s, p->b.x)); /* down the burrow (core/hinder.c) */
            p->prev_input = k;
            continue;
        }
        if (p->stuck > 0) { /* in the badger's hole: only throwing and shooting until out */
            move = 0;
            k &= ~(input_t)(IN_JUMP | IN_DOWN);
            p->b.jbuf = 0;
        }
        if (p->slide > 0) move = p->b.dir;
        if (p->hurt > p->grace) move = 0; /* (knocked; let go by the bubble one steers as ever) */
        if (player_can(s, i, CAN_CARRY)) carry_wading(s, p);
        /* down on all fours: holding ↓ on the ground, and always under a heap */
        if (player_can(s, i, CAN_CRAWL) && p->b.ground && p->slide <= 0 && !lure &&
            ((k & IN_DOWN) || under_crack(s, p->b.x)) && !(pressed(k, p->prev_input, IN_DOWN) && fx_abs(p->b.vx) > fx_mul(body_tuning(&p->b)->walk_max, SLIDE_MIN_SPEED_MUL)))
            p->crawl = 1; /* (pressed running, it is the slide) */
        {
            fx top = -body_tuning(&p->b)->jump;
            int carrying = player_can(s, i, CAN_CARRY) && rider_of(s, p);
            fx old_x = p->b.x;
            /* a new press is kept a few steps (JUMP_BUFFER_STEPS), so it is made on landing */
            int tap = pressed(k, p->prev_input, IN_JUMP), no_jump = p->slide > 0 || p->crawl;
            int lifted = on_held_stone(s, i);
            if (lure || no_jump) p->b.jbuf = 0;
            /* under a seed, holding jump in the air glides (heavier with her on his shoulders) */
            p->b.glide = (k & IN_JUMP) && !lure && seed_carried(s, i) ? (carrying ? 2 : 1) : 0;
            if (body_step(s, &p->b, move, ((k & IN_JUMP) || p->b.jbuf > 0) && !no_jump)) p->b.jbuf = 0;
            else if (tap && !no_jump) p->b.jbuf = JUMP_BUFFER_STEPS;
            else if (p->b.jbuf > 0) p->b.jbuf--;
            rubber_band(s, i, old_x);
            if (p->crawl) p->b.vx = fx_clamp(p->b.vx, -(CRAWL_SPEED - ACCEL_GROUND), CRAWL_SPEED - ACCEL_GROUND); /* as the lure: this is the pace */
            /* pressing on: up over the top it goes on at once; low, through a heap's crack; sliding,
               under a gärdesgård */
            gates_block(s, &p->b.x, p->b.y, old_x, BODY_HALF_W, !player_can(s, i, CAN_CRAWL) ? 0 : p->slide > 0 ? 2 : p->crawl ? (figure_size(p->b.type) == 0 ? 2 : 1) : 0); /* (small Stina crawls under a gärdesgård too) */
            stone_push(s, i, move, old_x); /* CAN_PUSH: a stone stops her, and she pushes it */
            if (lure) {
                /* body_step has already added one step of speed: take it off, so this is the pace */
                fx most = (resist ? RADE_RESIST_SPEED : RADE_LURE_SPEED) - ACCEL_GROUND;
                p->b.vx = fx_clamp(p->b.vx, -most, most);
            }
            if (carrying && p->b.vy == top + GRAVITY) p->b.vy = fx_mul(top, CARRY_JUMP_MUL) + GRAVITY; /* just jumped */
            if (lifted && p->b.vy == top + GRAVITY && top > -HELD_STONE_JUMP) p->b.vy = -HELD_STONE_JUMP + GRAVITY; /* he lifts her */
            if (player_can(s, i, CAN_CARRY) && p->b.ground && body_wading(s, &p->b))
                p->b.vx = fx_clamp(p->b.vx, -LASSE_WADE_SPEED, LASSE_WADE_SPEED);
            if (p->b.spring) {
                /* a fly agaric throws one up, higher with jump held (core/hinder.c) */
                fx up = (k & IN_JUMP) ? MUSH_BOUNCE_HELD : MUSH_BOUNCE;
                if (carrying) up = fx_mul(up, MUSH_CARRY_MUL);
                s->mush_squash[p->b.spring - 1] = MUSH_SQUASH;
                p->b.vy = -up;
                p->b.ground = 0;
                p->b.coyote = 0;
                p->b.jbuf = 0;
                p->b.coast = 0;
                game_emit(s, EV_SOUND, SFX_JUMP, p->b.type, p->b.x, p->b.y);
                if (!(s->hinder_tips & HTIP_MUSH)) {
                    s->hinder_tips |= HTIP_MUSH;
                    game_emit(s, EV_TEXT, STR_MUSH_BOUNCE, 0, p->b.x, p->b.y - FX(150));
                }
            }
            if (player_can(s, i, CAN_RIDE)) try_mount(s, p);
        }
        if (p->b.landed) player_landed(s, p);
        fell_in(s, i);
        if (s->pit_count) pit_fall(s, i);

        if (p->cool > 0) p->cool--;
        /* knocked out of the water or the pit in this very step: no belly flop or shot on top of it */
        if (p->resting || p->bubble || p->hurt > hurt_before) ;
        else if (player_can(s, i, KIT_KEY)) key_actions(s, p, hands(s, i, k));
        else small_kit(s, p, hands(s, i, under_crack(s, p->b.x) ? (input_t)(k & ~IN_ATTACK) : k)); /* no room to shoot in there */

        if (p->attack > 0) p->attack--;
        if (p->blow > 0) p->blow--;
        if (p->slide > 0) stones_slide_into(s, p->b.x, p->b.y, who_can(s, KIT_KEY) < 0);
        if (p->slide > 0) p->slide--;
        if (p->hurt > 0) p->hurt--;
        p->prev_input = k;
    }
}

/* ------------------------------------------------------------------ Mosslurven */

/* What Mosslurven drops here: the sound of the region's meeting, so what is seen matches the music
   it brings (Skogen the cowbell, Myren the whistle, the rest his small bells). */
static int32_t sound_kind_here(const game_state *s)
{
    static const int8_t kinds[NIGHT_REGIONS] = { SOUND_BELL, SOUND_COWBELL, SOUND_BELL, SOUND_WHISTLE, SOUND_BELL, SOUND_BELL };
    return kinds[(s->night_region >= 1 && s->night_region <= NIGHT_REGIONS ? s->night_region : 1) - 1];
}

void drop_sound_item(game_state *s, fx x, fx y)
{
    int i;
    for (i = 0; i < MAX_SOUND_ITEMS; i++) {
        sound_item_t *it = &s->sound_items[i];
        if (!it->active) {
            it->active = 1;
            s->sounds_dropped++;
            it->kind = sound_kind_here(s);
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
    if (s->chase.on) {
        chase_hit(s);
        return;
    }
    if (s->kulle.on) { /* steel or a cone in his pile: out he comes, away from the nearest */
        int who = 0, k;
        for (k = 1; k < s->player_count; k++)
            if (fx_abs(s->players[k].b.x - m->b.x) < fx_abs(s->players[who].b.x - m->b.x)) who = k;
        kulle_flush(s, who);
        return;
    }
    if (m->escaped || m->sink) return; /* down in the moss, or gone: nobody there to scare */
    if (m->scare_cool > 0) return;
    m->scare_cool = MOSS_SCARE_COOLDOWN;
    m->scare = MOSS_SCARE_TICKS;
    m->hide = 0;
    m->b.vy = -MOSS_SCARE_HOP;
    m->b.ground = 0;
    drop_sound_item(s, m->b.x - FX(20), m->b.y - FX(30));
    game_emit(s, EV_TEXT, STR_MOSS_SCARED, 0, m->b.x, m->b.y - FX(150));
    game_emit(s, EV_SOUND, SFX_SCARE, 99, m->b.x, m->b.y);
}

/*
 * The end of a level (designdokumentet, "Jakten: alltid nästan"): at the catch point he stops
 * and looks back, waiting a second too long. The first player to come close almost has him,
 * but he slips away, drops a stolen sound and is gone in the mist. A moment later the level
 * is done; any stolen sounds still lying about are picked up then.
 */
static void moss_ending(game_state *s)
{
    moss_t *m = &s->moss;
    int k;
    if (m->ending == 1) {
        m->b.dir = -1;
        body_step(s, &m->b, 0, 0);
        for (k = 0; k < s->player_count; k++) {
            const body_t *b = &s->players[k].b;
            /* close to him on the ground, or past him (a jump over his head also counts) */
            int near = fx_abs(b->x - m->b.x) < FX(CATCH_REACH) && fx_abs(b->y - m->b.y) < FX(60);
            if (s->players[k].bubble || s->players[k].resting || !(near || b->x > m->b.x)) continue;
            m->ending = 2;
            m->ending_t = 0;
            m->catcher = k;
            m->b.dir = 1;
            m->b.vx = CATCH_RUN;
            if (m->b.ground) {
                m->b.vy = -MOSS_SLIP_HOP;
                m->b.ground = 0;
            }
            drop_sound_item(s, m->b.x - FX(30), m->b.y - FX(20));
            if (s->night_region == 5 && s->level_id != 0x54) { /* Berget: deep in the mountain he loses the church bell (in 5-1; by the split ways it is gone) */
                int i;
                for (i = 0; i < MAX_SOUND_ITEMS; i++)
                    if (s->sound_items[i].active && s->sound_items[i].t == 0) s->sound_items[i].kind = SOUND_CHURCHBELL;
            }
            game_emit(s, EV_TEXT, s->players[k].b.type == CHAR_MAJKEN ? STR_CATCH_MAJKEN : s->players[k].b.type == CHAR_STINA ? STR_CATCH_STINA : STR_CATCH_LASSE, 0, m->b.x, m->b.y - FX(150));
            game_emit(s, EV_SOUND, SFX_ALMOST, 1, m->b.x, m->b.y);
            break;
        }
        return;
    }
    m->ending_t++;
    if (!m->escaped && (m->sink || ((m->ending_t >= CATCH_VANISH_TICKS - MOSS_SINK_TICKS || m->b.x >= FX(s->level_length)) &&
                                     m->b.ground && !body_wading(s, &m->b)))) {
        /* he dives down into the moss as he runs, until only the mushroom shows, then nothing */
        m->b.x += CATCH_RUN;
        m->b.vx = CATCH_RUN;
        if (++m->sink >= MOSS_SINK_TICKS) {
            m->escaped = 1;
            game_emit(s, EV_TEXT, STR_ESCAPED, 0, m->b.x - FX(100), FX(200));
        }
    } else if (!m->escaped) {
        m->b.hold = (RUN_HOLD_MS / STEP_MS) + 1;
        body_step(s, &m->b, 1, 0);
        m->b.vx = CATCH_RUN;
        if (m->ending_t >= CATCH_VANISH_TICKS + 2 * MOSS_SINK_TICKS) { /* no ground to sink into */
            m->escaped = 1;
            m->b.vx = 0;
            game_emit(s, EV_TEXT, STR_ESCAPED, 0, m->b.x - FX(100), FX(200));
        }
    }
    if (m->ending_t == CLEAR_TICKS) {
        int i;
        for (i = 0; i < MAX_SOUND_ITEMS; i++)
            if (s->sound_items[i].active) {
                s->sound_items[i].active = 0;
                s->sounds_found++;
            }
        s->cleared = 1;
        game_emit(s, EV_CLEAR, 0, 0, 0, 0);
    }
}

/* The rubber band: always just out of reach. */
void moss_step(game_state *s)
{
    moss_t *m = &s->moss;
    const char_tuning *t = body_tuning(&m->b);
    fx lead = s->players[player_front(s)].b.x;
    fx dist = m->b.x - lead;
    fx target;
    int move = 1, jump = 0;

    if (m->ending) {
        moss_ending(s);
        return;
    }
    /* also in the middle of a leap: past the catch point he must not get away for good
       (found by the playtest bot, tools/prov/playtest.c) */
    if (m->b.x >= FX(s->catch_x)) {
        m->ending = 1;
        m->slip = 0;
        moss_ending(s);
        return;
    }

    /* one thrown at him from the other's shoulders: he leaps away again, even in mid-leap */
    { /* any who can ride: in the trio Stina is thrown too */
        int k;
        for (k = 0; k < s->player_count; k++) {
            const body_t *f = &s->players[k].b;
            if (!player_can(s, k, CAN_RIDE)) continue;
            if (f->coast && !f->ground && m->slip && fx_abs(f->x - m->b.x) < FX(MOSS_NEAR) && fx_abs(f->y - m->b.y) < FX(90))
                m->slip = 0;
        }
    }
    if (dist < FX(MOSS_NEAR) && dist > FX(-MOSS_BEHIND) && !m->slip) {
        int k;
        m->slip = MOSS_SLIP_TICKS;
        m->b.vx = fx_mul(t->run_max, MOSS_SLIP_MUL);
        /* faster than any player near, also one thrown from the other's shoulders (found by
           test_moss_cannot_be_caught: she came down on him as fast as he leapt) */
        for (k = 0; k < s->player_count; k++) {
            const body_t *b = &s->players[k].b;
            fx v = fx_mul(b->vx, MOSS_SLIP_MUL);
            if (fx_abs(b->x - m->b.x) < FX(2 * MOSS_NEAR) && v > m->b.vx) m->b.vx = v;
        }
        if (m->b.ground) {
            m->b.vy = -MOSS_SLIP_HOP;
            m->b.ground = 0;
        }
        m->tired = 0;
        if (!m->drop_cool) {
            m->drop_cool = MOSS_DROP_COOLDOWN;
            drop_sound_item(s, m->b.x - FX(30), m->b.y - FX(20));
        }
        game_emit(s, EV_TEXT, STR_ALMOST, 0, m->b.x, m->b.y - FX(140));
        game_emit(s, EV_SOUND, SFX_ALMOST, 0, m->b.x, m->b.y);
    }

    if (m->slip) {
        /* a leap away tires him: then the players can come close again (question 10) */
        if (--m->slip == 0) m->tired = MOSS_TIRED_TICKS;
        move = 1;
    } else if (dist > FX(MOSS_FAR)) {
        move = 0;
        m->wait++;
        if (m->hide || (m->wait > MOSS_HIDE_AFTER && m->b.ground && !m->scare && !body_wading(s, &m->b))) {
            /* down in the moss, peeking back at them; the great tit gives him away */
            m->hide++;
            m->b.dir = -1;
            if (m->hide >= MOSS_HIDE_IN && (m->hide - MOSS_HIDE_IN) % MOSS_PIP_EVERY == 0) {
                game_emit(s, EV_SOUND, SFX_PIP, 0, m->b.x, m->b.y);
                game_emit(s, EV_TEXT, STR_PIP, 0, m->b.x, m->b.y - FX(110));
            }
        } else if (m->wait > MOSS_WAIT_LOOK_TICKS &&
                   rng_chance(&s->rng, MOSS_LOOK_BACK_CHANCE_NUM, MOSS_LOOK_BACK_CHANCE_DEN)) {
            m->b.dir = -1;
        }
    } else {
        m->wait = 0;
        move = 1;
    }
    if (m->hide && move) {
        /* up out of the moss and away, with a pip */
        m->hide = 0;
        if (m->b.ground) {
            m->b.vy = -MOSS_SLIP_HOP / 2;
            m->b.ground = 0;
        }
        game_emit(s, EV_SOUND, SFX_PIP, 0, m->b.x, m->b.y);
    }
    if (move == 1) m->b.dir = 1;
    if (m->b.ground && !m->hide && rng_chance(&s->rng, MOSS_JUMP_CHANCE_NUM, MOSS_JUMP_CHANCE_DEN)) jump = 1;
    /* a pit just ahead: over it in one leap */
    if (m->b.ground && move == 1 && s->pit_count && pit_at(s, m->b.x + FX(24)) >= 0 && pit_at(s, m->b.x) < 0) jump = 1;

    if (dist < FX(MOSS_RUN_DIST)) target = t->run_max;
    else if (dist < FX(MOSS_HURRY_DIST)) target = fx_mul(t->walk_max, MOSS_HURRY_MUL);
    else target = t->walk_max;
    if (m->tired && dist < FX(MOSS_RUN_DIST)) {
        m->tired--;
        target = fx_min(target, MOSS_TIRED_SPEED);
    }
    if (m->drop_cool) m->drop_cool--;
    m->b.hold = target > t->walk_max ? (RUN_HOLD_MS / STEP_MS) + 1 : 0;

    body_step(s, &m->b, move, jump);
    if (m->b.landed && !m->slip && !m->tired) m->tired = MOSS_TIRED_TICKS; /* every jump tires him too */
    if (move == 1 && !m->slip) m->b.vx = fx_min(m->b.vx, target);
    /* wading through the tarn is slow, unless he leaps away */
    if (!m->slip && m->b.ground && body_wading(s, &m->b)) m->b.vx = fx_min(m->b.vx, MOSS_WADE_SPEED);

    if (m->b.x > FX(s->level_length + MOSS_END_SLACK)) {
        if (!m->escaped) game_emit(s, EV_TEXT, STR_ESCAPED, 0, m->b.x - FX(100), FX(200));
        m->escaped = 1;
        m->b.x = FX(s->level_length + MOSS_END_SLACK);
        m->b.vx = 0;
    }
}

/* ------------------------------------------------------------------ projectiles step */

static int near_creature(const game_state *s, const creature_t *e, fx x, fx y, int radius)
{
    fx dx = game_dx(s, e->x, x);
    return e->active && !e->gone && fx_within(dx, (e->y - FX(14)) - y, FX(radius));
}

/* Stina's wave and a light: the sound carries up to one hanging over it (Myren's wisps hang high) */
static int wave_reaches_light(const game_state *s, const creature_t *e, fx x, fx y, int radius)
{
    fx dy = y - e->y;
    return e->active && !e->gone && fx_abs(game_dx(s, e->x, x)) < FX(radius) && dy > -FX(radius) && dy < FX(WAVE_LIGHT_UP);
}

static int near_moss(const game_state *s, fx x, fx y, int radius)
{
    return fx_within(s->moss.b.x - x, (s->moss.b.y - FX(MOSS_HIT_Y)) - y, FX(radius));
}

/* The swing's blow: what is in front of him, between his feet and KEY_REACH_UP above them. */
static int in_swing(const game_state *s, const body_t *o, int dir, fx x, fx y)
{
    fx ahead = game_dx(s, x, o->x) * dir;
    return ahead >= -FX(KEY_REACH_BACK) && ahead <= FX(KEY_REACH) && y <= o->y + FX(8) && y >= o->y - FX(KEY_REACH_UP);
}

static void key_swing_hit(game_state *s, const body_t *o, int dir, int owner)
{
    int j, k;
    for (j = 0; j < MAX_CREATURES; j++) {
        creature_t *e = &s->creatures[j];
        if (e->active && !e->gone && in_swing(s, o, dir, e->x, e->y - FX(14))) creature_scare(s, e);
    }
    if (in_swing(s, o, dir, s->moss.b.x, s->moss.b.y - FX(MOSS_HIT_Y))) moss_scare(s);
    /* Skogsrået, the lights and the troll's bell: where the swing goes, high to low */
    for (k = 0; k < 4; k++) {
        fx x = o->x + dir * FX(18 + (KEY_REACH - 18) * k / 3), y = o->y - FX(KEY_HAND_Y + 30 - (KEY_HAND_Y + 30 - KEY_THROW_Y + 10) * k / 3);
        if (rade_hit(s, x, y, owner) || ring_hit(s, x, y, owner) || troll_bell_hit(s, x, y)) break;
    }
    for (k = 0; k < 4 && s->roller_count; k++) /* and a rolling stone breaks on the steel */
        if (rollers_key(s, o->x + dir * FX(18 + (KEY_REACH - 18) * k / 3), o->y - FX(ROLL_R))) break;
}

/* The dandelion's lead seed: what a shot hits, spent on the first; Näcken's notes it blows away
   on its way, all it passes (one puff at a time is slower than the cones were) */
static int seed_lead_hits(game_state *s, projectile_t *p)
{
    int j;
    for (j = 0; j < MAX_PROJECTILES; j++) {
        projectile_t *n = &s->projectiles[j];
        if (n->active && (n->type == PROJ_NOTE || n->type == PROJ_MOSS) && fx_within(n->x - p->x, n->y - p->y, FX(NOTE_SHOT_RADIUS))) {
            n->active = 0;
            game_emit(s, EV_SOUND, SFX_STUN, p->owner, p->x, p->y);
        }
    }
    if (s->trap_count) traps_shot(s, p->x, p->y);
    if (near_moss(s, p->x, p->y, SEED_MOSS_RADIUS)) {
        moss_scare(s);
        return 1;
    }
    return rade_hit(s, p->x, p->y, p->owner) || ring_hit(s, p->x, p->y, p->owner) || troll_bell_hit(s, p->x, p->y);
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
            /* the swing goes with his hand, from over his head to in front of his feet */
            const body_t *o = &s->players[p->owner].b;
            int dir = p->vx < 0 ? -1 : 1;
            p->x = o->x + dir * (FX(18) + FX(KEY_REACH - 18) * p->t / KEY_SWING_TICKS);
            p->y = o->y - FX(KEY_HAND_Y) + FX(KEY_HAND_Y - KEY_THROW_Y) * p->t / KEY_SWING_TICKS;
            if (p->t == KEY_SWING_HIT) key_swing_hit(s, o, dir, p->owner);
            if (p->t >= KEY_SWING_TICKS) done = 1;
        } else if (p->type == PROJ_WAVE) {
            /* Stina's sound wave: straight ahead, the first thing it meets falls over a short while;
               it spreads as it goes, so one blown in a jump still reaches the ground */
            int reach = WAVE_HIT_RADIUS + WAVE_HIT_GROW * (p->t < WAVE_TICKS ? p->t : WAVE_TICKS) / WAVE_TICKS;
            p->x += p->vx;
            for (j = 0; j < MAX_CREATURES && !done; j++) {
                creature_t *e = &s->creatures[j];
                if (CREATURE_LIGHT(e) ? e->stun > 0 || !wave_reaches_light(s, e, p->x, p->y, reach) /* through a sleeping light */
                                      : !near_creature(s, e, p->x, p->y, reach))
                    continue;
                done = 1;
                if (CREATURE_LIGHT(e)) { /* a light is lulled, and glows */
                    creature_stun(s, e, STUN_SLEEP);
                    continue;
                }
                if (vatte_curled(e)) continue; /* the stone does not hear */
                creature_stun(s, e, STUN_FALL);
                if (e->stun > WAVE_STUN_TICKS) e->stun = WAVE_STUN_TICKS;
                if (CREATURE_FLIES(e)) creature_scare(s, e);
            }
            if (!done && s->trap_count) traps_shot(s, p->x, p->y);
            if (!done && near_moss(s, p->x, p->y, WAVE_MOSS_RADIUS)) {
                moss_scare(s);
                done = 1;
            }
            if (!done && (rade_hit(s, p->x, p->y, p->owner) || ring_hit(s, p->x, p->y, p->owner) || troll_bell_hit(s, p->x, p->y)))
                done = 1;
            if (!done && s->roller_count && rollers_key(s, p->x, p->y)) done = 1; /* a rolling stone shakes apart */
            for (j = 0; j < MAX_PROJECTILES && !done; j++) {
                projectile_t *n = &s->projectiles[j];
                if (n->active && (n->type == PROJ_NOTE || n->type == PROJ_MOSS) && fx_within(n->x - p->x, n->y - p->y, FX(NOTE_SHOT_RADIUS))) {
                    n->active = 0; /* a note of Näcken's drowned out */
                    done = 1;
                    game_emit(s, EV_SOUND, SFX_STUN, p->owner, p->x, p->y);
                }
            }
            if (p->t > WAVE_TICKS) done = 1;
        } else if (p->type == PROJ_NOTE) {
            /* it floats at the player it was sent at, wavering */
            p->x += p->vx;
            p->y += p->vy + (((p->t >> 3) & 1) ? FX_ONE / 2 : -FX_ONE / 2);
            for (j = 0; j < s->player_count && !done; j++) {
                player_t *q = &s->players[j];
                if (q->resting || q->bubble) continue;
                if (fx_abs(q->b.x - p->x) < FX(NOTE_HIT_DX) && fx_abs(q->b.y - FX(40) - p->y) < FX(NOTE_HIT_DY)) {
                    player_hurt(s, j, p->x);
                    q->b.vx = 0; /* a note stings, it does not push anyone into the tarn */
                    done = 1;
                }
            }
            if (p->t > NOTE_LIFE || p->x < FX(-40)) done = 1;
        } else if (p->type == PROJ_MOSS) {
            /* Mosslurven's moss, thrown back in the chase: it stings until it lands */
            if (p->y < FX(s->ground_y)) {
                p->vy += MOSSBALL_GRAVITY;
                p->x += p->vx;
                p->y += p->vy;
                if (p->y >= FX(s->ground_y)) {
                    p->y = FX(s->ground_y);
                    p->vx = p->vy = 0;
                }
                for (j = 0; j < s->player_count && !done && p->vy != 0; j++) {
                    player_t *q = &s->players[j];
                    if (q->resting || q->bubble || q->hurt > 0) continue;
                    if (fx_abs(q->b.x - p->x) < FX(MOSSBALL_HIT_DX) && fx_abs(q->b.y - FX(30) - p->y) < FX(MOSSBALL_HIT_DY)) {
                        player_hurt(s, j, p->x);
                        done = 1;
                    }
                }
            }
            if (p->t > MOSSBALL_LIFE) done = 1;
        } else {
            /* the dandelion: the lead seed goes straight, the others float and drift to a light */
            if (!p->lead) {
                p->vy += SEED_GRAVITY;
                seed_to_light(s, p);
            }
            p->vx = fx_mul(p->vx, SEED_DRAG);
            p->x += p->vx;
            p->y += p->vy;
            for (j = 0; j < MAX_CREATURES; j++) {
                creature_t *e = &s->creatures[j];
                if (!near_creature(s, e, p->x, p->y, SEED_HIT_RADIUS)) continue;
                if (p->lead && vatte_curled(e)) { /* it glances off the stone */
                    done = 1;
                    game_emit(s, EV_SOUND, SFX_PIP, 0, e->x, e->y);
                    if (!s->vatte_tip) { s->vatte_tip = 1; game_emit(s, EV_TEXT, STR_VATTE_TIP, 0, e->x, e->y - FX(120)); }
                    continue;
                }
                if (e->stun <= 0) creature_stun(s, e, STUN_SLEEP);
                if (p->lead && !CREATURE_LIGHT(e)) done = 1;
            }
            if (p->lead && !done) done = seed_lead_hits(s, p);
            if (p->t > p->life) done = 1;
        }
        if (s->bonus.on) p->x = game_wrap(s, p->x);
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
        for (k = 0; k < s->player_count; k++) {
            const body_t *b = &s->players[k].b;
            if (s->players[k].resting) continue;
            if (feet_dx(s, b->x, it->x) < FX(SOUND_PICKUP_DX) &&
                fx_abs(b->y - FX(SOUND_PICKUP_Y) - it->y) < FX(SOUND_PICKUP_DY)) {
                it->active = 0;
                s->sounds_found++;
                s->sounds_here++;
                game_emit(s, EV_TEXT, it->kind == SOUND_CHURCHBELL ? STR_CHURCHBELL_FOUND : STR_SOUND_FOUND, 0, it->x,
                          it->y - FX(30));
                game_emit(s, EV_SOUND, SFX_SOUND_FOUND, it->kind, it->x, it->y);
                break;
            }
        }
    }
}

void pickups_step(game_state *s)
{
    int i, k, j;
    for (i = 0; i < MAX_PICKUPS; i++) {
        pickup_t *f = &s->pickups[i];
        if (!f->active) continue;
        for (k = 0; k < s->player_count; k++) {
            player_t *p = &s->players[k];
            /* on Bäckahästen's back the rider reaches down to the ground the horse runs on */
            fx feet = p->b.y + (p->horse ? FX(HORSE_BACK) : 0);
            if (p->resting) continue;
            if (f->kind == PICKUP_BERRY && s->bonus.on) {
                if (bonus_lit(s) && feet_dx(s, p->b.x, f->x) < FX(BERRY_DX) && fx_abs(feet - f->y) < FX(BERRY_DY)) {
                    bonus_berry(s, k, f);
                    break;
                }
            } else if (f->kind == PICKUP_BERRY) {
                if (feet_dx(s, p->b.x, f->x) < FX(BERRY_DX) && fx_abs(feet - f->y) < FX(BERRY_DY)) {
                    /* always taken: a horse to the one who picked it, or to another one who
                       lost one (the one with fewest), or else a spare horse for later, or else
                       only eaten */
                    player_t *o = 0;
                    string_id said = STR_BERRY;
                    for (j = 0; j < s->player_count; j++) {
                        player_t *q = &s->players[j];
                        if (j == k || q->resting || q->horses <= 0 || q->horses >= MAX_HORSES) continue;
                        if (!o || q->horses < o->horses) o = q;
                    }
                    f->active = 0;
                    if (p->horses < MAX_HORSES) p->horses++;
                    else if (o) o->horses++;
                    else if (s->spare < BONUS_SPARE_MAX) { s->spare++; said = STR_BERRY_SPARE; }
                    else said = STR_BERRY_FULL;
                    game_emit(s, EV_TEXT, said, 0, f->x, f->y - FX(40));
                    game_emit(s, EV_SOUND, SFX_BERRY, k, f->x, f->y);
                    break;
                }
            } else if (feet_dx(s, p->b.x, f->x) < FX(FLOWER_DX) && fx_abs(feet - f->y) < FX(FLOWER_DY)) {
                int bit = 1 << f->flower;
                f->active = 0;
                if (!(s->flowers_seen & bit)) game_emit(s, EV_SOUND, SFX_MOOD_CHEER, k, f->x, f->y); /* a new kind here */
                s->flowers_seen |= bit;
                game_emit(s, EV_TEXT, STR_FLOWER_0 + f->flower, (s->flowers & bit) ? 1 : 0, f->x, f->y - FX(60));
                game_emit(s, EV_SOUND, SFX_FLOWER, f->flower, f->x, f->y);
                s->flowers |= bit;
                if (s->night_region == 1 && !(s->learn_tips & 4) && !s->bouquet) { /* Trädgården: what the flowers are for */
                    s->learn_tips |= 4;
                    game_emit(s, EV_TEXT, STR_TIP_FLOWER, 0, f->x, f->y - FX(120));
                }
                if (!s->bouquet && flower_kinds(s->flowers) >= BONUS_FLOWERS) {
                    /* enough kinds to open the region's bonus level once the level is done */
                    s->bouquet = 1;
                    game_emit(s, EV_TEXT, STR_BONUS_FLOWERS, 0, players_mid_x(s), FX(190));
                }
                if (s->flowers == (1 << FLOWER_KINDS) - 1) {
                    s->bouquet = 1;
                    for (j = 0; j < s->player_count; j++) s->players[j].horses = MAX_HORSES;
                    s->flowers = 0;
                    game_emit(s, EV_TEXT, STR_ALL_FLOWERS, 0,
                              players_mid_x(s), FX(160));
                    game_emit(s, EV_SOUND, SFX_ALL_FLOWERS, 0, f->x, f->y);
                }
                break;
            }
        }
    }
}

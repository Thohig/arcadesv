/*
 * Berget (region 5): stones Lasse lifts, plates and gates, and caves whose roof falls.
 *
 * Stones. Lasse lifts the stone at his feet with ↓ on the ground and carries it over his head;
 * attack throws it, ↓ on the ground sets it down in front of him, ↓ in the air lets it fall
 * straight down. A knock makes him drop it. A stone that lies carries from above like a log:
 * a step to climb, and stones stand on stones. A thrown stone knocks a creature over. The map
 * can tell a bot where a stone is wanted (goal_x).
 *
 * Majken cannot lift a stone, but she pushes one: she leans on it a moment, and then it goes
 * slowly ahead of her along the ground, unless something stops it or stands on it. Lasse walks
 * past stones as before. She may stand on a stone while he lifts it: then he carries her up on
 * it (the tower), and from up there she jumps higher than from his shoulders. With her on it he
 * does not throw it; setting it down sets her down too.
 *
 * Plates and gates. A gate is a wall from its top to the ground that nobody walks through (the
 * players and the stones; Mosslurven slips through). A gate with a plate opens while something
 * presses the plate: a player standing on it, or a stone lying on it. A plate may lie up on a
 * ledge, and a latched plate keeps its gate open for good once it is all the way up. A gate
 * without a plate is a cliff: it is climbed by standing on a stone, or from his shoulders.
 *
 * Caves. In the vittror's tunnels the roof does not like noise: a belly flop, a stone landing
 * hard or the steel key flying under it, and it creaks, and a moment later rocks fall. A rock
 * that falls on a player costs a dalahäst. Then it is still again for a while.
 */
#include "game.h"
#include "campaign.h"

/* "It is stuck": said when someone tries to lift or push a wedged stone, now and then. */
static void stone_stuck_say(game_state *s, stone_t *st, int idx)
{
    if (st->stuck_said > 0) return;
    st->stuck_said = STONE_STUCK_SAY;
    game_emit(s, EV_TEXT, STR_STONE_STUCK, 0, st->x, st->y - FX(120));
    game_emit(s, EV_SOUND, SFX_PIP, idx, st->x, st->y);
}

void stones_init(game_state *s, const level_t *lv)
{
    int i;
    s->stone_count = lv->stone_count;
    for (i = 0; i < lv->stone_count; i++) {
        stone_t *st = &s->stones[i];
        st->x = FX(lv->stones[i].x);
        st->y = FX(lv->stones[i].y);
        st->goal_x = lv->stones[i].goal_x;
        st->stuck = lv->stones[i].stuck;
        st->holder = -1;
        st->home_x = st->x;
        st->home_y = st->y;
    }
    s->gate_count = lv->gate_count;
    for (i = 0; i < lv->gate_count; i++) {
        s->gates[i].x = lv->gates[i].x;
        s->gates[i].top = lv->gates[i].top;
        s->gates[i].crack = lv->gates[i].crack;
        s->gates[i].fence = lv->gates[i].fence;
        s->gates[i].bottom = lv->gates[i].bottom;
        s->gates[i].plate = -1;
    }
    s->plate_count = lv->plate_count;
    for (i = 0; i < lv->plate_count; i++) {
        s->plates[i] = lv->plates[i];
        if (lv->plates[i].gate >= 0 && lv->plates[i].gate < s->gate_count) s->gates[lv->plates[i].gate].plate = i;
    }
    s->trap_count = lv->trap_count;
    for (i = 0; i < lv->trap_count; i++) {
        s->trap_x[i] = lv->trap_x[i];
        s->trap_kind[i] = lv->trap_kind[i];
        s->trap_state[i] = lv->trap_kind[i] == TRAP_WIRE ? 1 : 0;
    }
    s->quag_count = lv->quag_count;
    for (i = 0; i < lv->quag_count; i++) {
        s->quag_x0[i] = lv->quag_x0[i];
        s->quag_x1[i] = lv->quag_x1[i];
    }
    s->fog_count = lv->fog_count;
    for (i = 0; i < lv->fog_count; i++) {
        s->fog_x0[i] = lv->fog_x0[i];
        s->fog_x1[i] = lv->fog_x1[i];
    }
    s->bush_count = lv->bush_count;
    for (i = 0; i < lv->bush_count; i++) {
        s->bush_x0[i] = lv->bush_x0[i];
        s->bush_x1[i] = lv->bush_x1[i];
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

/* A lying stone carries anything from above; a carried one only the one who can push stones
   (or stands in for that, figure.c). */
static int carries(const game_state *s, const stone_t *st, const body_t *who)
{
    int k;
    if (st->holder < 0) return 1;
    for (k = 0; k < s->player_count; k++)
        if (who == &s->players[k].b) return player_can(s, k, CAN_PUSH);
    return 0;
}

/* Is player idx standing on a stone the other holds up? */
int on_held_stone(const game_state *s, int idx)
{
    const body_t *b = &s->players[idx].b;
    int i;
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        if (st->holder >= 0 && st->holder != idx && b->ground && over_stone(st, b->x) && fx_abs(b->y - (st->y - FX(STONE_H))) < FX_ONE) return 1;
    }
    return 0;
}

/* the top of a stone under x that `who` (or the stone `self`) falling from old_y to y lands on, or 0 */
fx stone_landing(const game_state *s, const stone_t *self, const body_t *who, fx x, fx old_y, fx y)
{
    int i;
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        fx top = st->y - FX(STONE_H);
        if (st == self || !carries(s, st, who) || !over_stone(st, x)) continue;
        if (old_y <= top + FX_ONE && y >= top) return top;
    }
    return 0;
}

int body_on_stone(const game_state *s, const body_t *b)
{
    int i;
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        if (carries(s, st, b) && over_stone(st, b->x) && fx_abs(b->y - (st->y - FX(STONE_H))) < FX_ONE) return 1;
    }
    return 0;
}

/* Is Majken standing on a stone whose middle was at x and its top at top? */
static int majken_on(const game_state *s, fx x, fx top)
{
    int k = who_can(s, CAN_PUSH);
    const player_t *m = &s->players[k < 0 ? 0 : k];
    return k >= 0 && m->b.ground && !m->riding && !m->bubble && !m->resting && !m->horse &&
           fx_abs(m->b.x - x) < FX(STONE_W / 2 + PLATFORM_EDGE) && fx_abs(m->b.y - top) < FX_ONE;
}

/* The stone moved from (x, top): Majken standing on it goes with it. */
static void carry_majken(game_state *s, const stone_t *st, fx x, fx top)
{
    body_t *b;
    fx old;
    if (!majken_on(s, x, top)) return;
    b = &s->players[who_can(s, CAN_PUSH)].b;
    old = b->x;
    b->x += st->x - x;
    b->y = st->y - FX(STONE_H);
    gates_block(s, &b->x, b->y, old, BODY_HALF_W, 0);
}

int gate_closed(const game_state *s, int g)
{
    return s->gates[g].open < GATE_OPEN_TICKS;
}

/* Keeps a body of half width hw out of the closed gates, on the side it came from. 1 if it
   was stopped. A low body (low 1: Majken crawling or sliding) goes through a heap's crack; only
   her slide tackle (low 2) gets under a gärdesgård's lowest rail. */
int gates_block(const game_state *s, fx *x, fx y, fx old_x, int32_t hw, int low)
{
    int g, hit = 0;
    for (g = 0; g < s->gate_count; g++) {
        const gate_t *gt = &s->gates[g];
        int32_t half = gt->crack ? gt->crack : GATE_W / 2;
        fx left = FX(gt->x - half - hw), right = FX(gt->x + half + hw);
        /* an open gate is up out of the way; over the top of a cliff one walks on */
        if (!gate_closed(s, g) || y <= FX(gt->top) + FX_ONE || (low && gt->crack) || (low == 2 && gt->fence)) continue;
        if (gt->bottom && y > FX(gt->bottom) + FX_ONE) continue; /* under a gate up on a shelf */
        if (*x <= left || *x >= right) continue;
        *x = old_x <= FX(gt->x) ? left : right;
        hit = 1;
    }
    return hit;
}

/* Is x under a closed heap (its crack)? There Majken cannot stand up. */
int under_crack(const game_state *s, fx x)
{
    int g;
    for (g = 0; g < s->gate_count; g++) {
        const gate_t *gt = &s->gates[g];
        if (gt->crack && gate_closed(s, g) && x > FX(gt->x - gt->crack - BODY_HALF_W) && x < FX(gt->x + gt->crack + BODY_HALF_W)) return 1;
    }
    return 0;
}

/*
 * Kullen's sound places: a stand that held one of the stolen sounds. ↓ standing at it (on the
 * ground, by it) plays the sound the two have brought back: its gate rises for good, and the
 * instrument is heard in the music from then on. 1 if one was played (the ↓ is used up).
 */
static int32_t chime_sound(int32_t gives)
{
    switch (gives) {
    case GIVES_BELL: return SFX_JINGLE;
    case GIVES_COWBELL: return SFX_COWBELL;
    case GIVES_FIDDLE: return SFX_FIDDLE;
    case GIVES_WHISTLE: return SFX_WHISTLE;
    case GIVES_LUR: return SFX_LUR;
    default: return SFX_SOUND_FOUND;
    }
}

int chime_ring(game_state *s, int idx)
{
    const body_t *b = &s->players[idx].b;
    int i;
    if (!b->ground) return 0;
    for (i = 0; i < s->plate_count; i++) {
        plate_t *pl = &s->plates[i];
        if (!pl->chime || pl->rung || b->x < FX(pl->x0) || b->x > FX(pl->x1) || fx_abs(b->y - FX(pl->y)) > FX_ONE) continue;
        pl->rung = 1;
        s->chimes |= pl->chime;
        game_emit(s, EV_SOUND, chime_sound(pl->chime), idx, b->x, b->y);
        game_emit(s, EV_TEXT, STR_CHIME_RUNG, 0, FX((pl->x0 + pl->x1) / 2), b->y - FX(150));
        return 1;
    }
    return 0;
}

/* Is a closed heap between a and b? */
int crack_between(const game_state *s, fx a, fx b)
{
    int g;
    fx lo = a < b ? a : b, hi = a < b ? b : a;
    for (g = 0; g < s->gate_count; g++)
        if (s->gates[g].crack && gate_closed(s, g) && FX(s->gates[g].x) > lo && FX(s->gates[g].x) < hi) return 1;
    return 0;
}

static void cave_creak(game_state *s, cave_t *c, fx x)
{
    int j;
    {
        c->phase = CAVE_CREAK;
        c->t = 0;
        /* where the rocks will come down: spread along the tunnel, and over where the two
           stand now; who runs while it creaks gets away */
        for (j = 0; j < CAVE_ROCKS; j++) {
            int32_t w = c->x1 - c->x0, rx = c->x0 + w * (2 * j + 1) / (2 * CAVE_ROCKS) + rng_range(&s->rng, -20, 21);
            if (j < s->player_count) {
                fx px = s->players[j].b.x;
                if (px >= FX(c->x0) && px <= FX(c->x1)) rx = FX_INT(px) + rng_range(&s->rng, -10, 11);
            }
            c->rock_x[j] = rx;
        }
        game_emit(s, EV_TEXT, STR_CAVE_CREAK, 0, x, FX(c->roof + 40));
        game_emit(s, EV_SHAKE, 3, 0, 0, 0);
        game_emit(s, EV_SOUND, s->night_region == 6 ? SFX_CLATTER : SFX_POUND, 0, x, FX(c->roof));
    }
}

/* Noise under a roof: a stomp, a landing stone, the steel key flying. In Berget's bonus
   level the roof does not listen: it comes down in time with the music (caves_step). */
void cave_disturb(game_state *s, fx x, fx y)
{
    int i;
    if (s->bonus.on && s->night_region == 5) return;
    for (i = 0; i < s->cave_count; i++) {
        cave_t *c = &s->caves[i];
        if (x < FX(c->x0) || x > FX(c->x1) || y < FX(c->roof) || c->phase != CAVE_STILL) continue;
        cave_creak(s, c, x);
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
    if (!player_can(s, idx, CAN_LIFT) || !s->stone_count) return k;
    for (i = 0; i < s->stone_count; i++) {
        stone_t *st = &s->stones[i];
        if (st->holder != idx) continue;
        if (attack && majken_on(s, st->x, st->y - FX(STONE_H))) {
            /* not with her on it */
        } else if (attack) {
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
            gates_block(s, &nx, p->b.y, old, STONE_W / 2, 0);
            {
                fx x0 = st->x, top0 = st->y - FX(STONE_H);
                st->holder = -1;
                st->x = nx;
                st->y = p->b.y - FX(2); /* just over the floor: it settles this step */
                st->vx = st->vy = 0;
                st->ground = 0;
                carry_majken(s, st, x0, top0); /* she comes down with it */
            }
            game_emit(s, EV_SOUND, SFX_SLIDE, idx, st->x, p->b.y);
        } else if (down) {
            st->holder = -1;
            st->vx = p->b.vx / 2;
            st->vy = 0;
            st->ground = 0;
        }
        return (input_t)(k & ~(IN_ATTACK | IN_DOWN));
    }
    if (!down || !p->b.ground || p->resting || p->bubble || p->horse || p->hurt > p->grace || p->seed > 0 ||
        lantern_held(s, idx) || player_rider(s, idx) >= 0)
        return k;
    for (i = 0; i < s->stone_count; i++) {
        stone_t *st = &s->stones[i];
        if (st->holder >= 0 || !st->ground || fx_abs(st->x - p->b.x) > FX(STONE_REACH) || fx_abs(st->y - p->b.y) > FX(6))
            continue;
        if (st->stuck) {
            stone_stuck_say(s, st, idx);
            return (input_t)(k & ~IN_DOWN);
        }
        st->holder = idx;
        st->thrown = 0;
        game_emit(s, EV_SOUND, SFX_POUND, idx, st->x, st->y);
        if (majken_on(s, st->x, st->y - FX(STONE_H))) {
            /* the tower: she stands on it, and he lifts her too (stones_move takes her up) */
            s->stone_lifted = 1;
            game_emit(s, EV_TEXT, STR_STONE_TOWER, 0, p->b.x, p->b.y - FX(200));
        } else if (st->bell) {
            game_emit(s, EV_TEXT, STR_BELL_LIFTED, 0, p->b.x, p->b.y - FX(170));
        } else if (!s->stone_lifted) {
            s->stone_lifted = 1;
            game_emit(s, EV_TEXT, STR_STONE_LIFTED, 0, p->b.x, p->b.y - FX(170));
        }
        return (input_t)(k & ~IN_DOWN);
    }
    return k;
}

/* A belly flop beside a wedged stone knocks it loose (actors.c's shockwave calls this). */
void stones_pound(game_state *s, fx x, fx y)
{
    int i;
    for (i = 0; i < s->stone_count; i++) {
        stone_t *st = &s->stones[i];
        if (!st->stuck || fx_abs(st->x - x) > FX(STONE_LOOSEN_DX) || fx_abs(st->y - y) > FX(STONE_LOOSEN_DY)) continue;
        st->stuck = 0;
        game_emit(s, EV_TEXT, STR_STONE_LOOSE, 0, st->x, st->y - FX(120));
        game_emit(s, EV_SOUND, SFX_SLIDE, 0, st->x, st->y);
    }
}

/* Without the key (Majken and Stina), or once someone has been by it STONE_HELP_TICKS: a slide
   tackle into a wedged stone knocks it loose */
void stones_slide_into(game_state *s, fx x, fx y, int no_key)
{
    int i;
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        if (!no_key && st->stuck_t < STONE_HELP_TICKS) continue;
        if (st->stuck && st->holder < 0 && fx_abs(st->x - x) <= FX(STONE_W / 2 + BODY_HALF_W + 4) && fx_abs(st->y - y) <= FX(STONE_H + STONE_LOOSEN_DY))
            stones_pound(s, st->x, st->y);
    }
}

/* Can the stone go dx along the ground? Not into a gate or another stone, nor with something on it. */
static int stone_can_slide(const game_state *s, const stone_t *st, fx dx)
{
    fx nx = st->x + dx, top = st->y - FX(STONE_H);
    int i;
    if (nx < FX(LEFT_LIMIT + STONE_W / 2) || nx > FX(s->level_length)) return 0;
    {
        fx gx = nx;
        if (gates_block(s, &gx, st->y, st->x, STONE_W / 2, 0)) return 0;
    }
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *o = &s->stones[i];
        if (o == st || o->holder >= 0) continue;
        if (fx_abs(o->x - nx) < FX(STONE_W) && o->y > top && o->y - FX(STONE_H) < st->y) return 0; /* beside it */
        if (over_stone(st, o->x) && fx_abs(o->y - top) < FX_ONE) return 0; /* on it */
    }
    for (i = 0; i < s->player_count; i++) {
        const body_t *b = &s->players[i].b;
        if (b->ground && over_stone(st, b->x) && fx_abs(b->y - top) < FX_ONE) return 0;
    }
    return 1;
}

/*
 * Majken beside a lying stone: it stops her like a wall up to its top. Leaning on it with her
 * hands free she pushes it, after a moment, slowly ahead of her. old_x is where she was before
 * this step: one already inside it (it came down on her) walks out of it.
 */
void stone_push(game_state *s, int idx, int move, fx old_x)
{
    player_t *p = &s->players[idx];
    body_t *b = &p->b;
    const fx reach = FX(STONE_W / 2 + BODY_HALF_W);
    int i, leaning = 0;
    if (!player_can(s, idx, CAN_PUSH) || !s->stone_count) return;
    for (i = 0; i < s->stone_count; i++) {
        stone_t *st = &s->stones[i];
        int side;
        if (st->holder >= 0 || !st->ground) continue;
        if (b->y <= st->y - FX(STONE_H) + FX(2) || b->y > st->y + FX_ONE) continue; /* over it, or below it */
        if (fx_abs(b->x - st->x) >= reach || fx_abs(old_x - st->x) < reach - FX(2)) continue;
        side = old_x < st->x ? -1 : 1; /* the side she is on */
        b->x = st->x + reach * side;
        if (b->vx * side < 0) b->vx = 0;
        if (move != -side || !b->ground || p->seed > 0 || lantern_held(s, idx) || p->hurt > p->grace) continue;
        leaning = 1;
        if (st->stuck) {
            if (++p->push >= STONE_PUSH_DELAY) stone_stuck_say(s, st, idx);
            continue;
        }
        if (++p->push < STONE_PUSH_DELAY || !stone_can_slide(s, st, STONE_PUSH_SPEED * -side)) continue;
        if (p->push == STONE_PUSH_DELAY) game_emit(s, EV_SOUND, SFX_SLIDE, idx, st->x, st->y);
        st->x += STONE_PUSH_SPEED * -side;
        b->x = st->x + reach * side;
        b->vx = STONE_PUSH_SPEED * -side;
    }
    if (!leaning) p->push = 0;
}

static void stone_fall(game_state *s, stone_t *st)
{
    fx old_y = st->y, old_x = st->x, top, ground = FX(s->ground_y);
    int i, landed = 0;
    if (pit_at(s, st->x) >= 0) { /* a pit (core/hinder.c): no ground; gone down it, it lies where it lay */
        ground = FX(30000);
        if (st->y > FX(s->ground_y + PIT_DEEP)) {
            st->x = st->home_x;
            st->y = st->home_y;
            st->vx = st->vy = 0;
            st->ground = 1;
            st->thrown = 0;
            return;
        }
    }
    st->vy += GRAVITY;
    st->x += st->vx;
    st->y += st->vy;
    st->x = fx_clamp(st->x, FX(LEFT_LIMIT), FX(s->level_length));
    if (gates_block(s, &st->x, st->y, old_x, STONE_W / 2, 0)) st->vx = -st->vx / 3;
    if (st->vy >= 0) {
        if (st->y >= ground) { st->y = ground; landed = 1; }
        for (i = 0; i < s->platform_count; i++) {
            const platform_t *p = &s->platforms[i];
            if (st->x > FX(p->x) && st->x < FX(p->x + p->w) && old_y <= FX(p->y + 1) && st->y >= FX(p->y)) {
                st->y = FX(p->y);
                landed = 1;
            }
        }
        if ((top = stone_landing(s, st, 0, st->x, old_y, st->y)) != 0) {
            st->y = top;
            landed = 1;
        }
    }
    if (landed) {
        if (st->vy > STONE_LOUD && st->bell) {
            troll_ring(s, st->x); /* the church bell, landing hard */
        } else if (st->vy > STONE_LOUD) {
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
    if (st->y >= FX(s->ground_y)) return pit_at(s, st->x) < 0;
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
            fx x0 = st->x, top0 = st->y - FX(STONE_H);
            if (p->resting || p->bubble || p->horse) {
                stone_drop(s, st->holder);
                continue;
            }
            st->x = p->b.x;
            st->y = p->b.y - FX(STONE_CARRY_Y);
            carry_majken(s, st, x0, top0);
            continue;
        }
        if (st->ground && stone_supported(s, st)) continue;
        st->ground = 0;
        stone_fall(s, st);
        if (st->thrown)
            for (j = 0; j < MAX_CREATURES; j++) {
                creature_t *e = &s->creatures[j];
                if (e->active && e->stun <= 0 && !vatte_curled(e) && fx_abs(e->x - st->x) < FX(STONE_HIT_DX) && fx_abs(e->y - FX(10) - (st->y - FX(STONE_H / 2))) < FX(STONE_HIT_DY)) {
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
        if (pl->latch && gt->open >= GATE_OPEN_TICKS) continue; /* up for good */
        if (pl->chime) pressed = pl->rung; /* a sound place: played, not pressed */
        for (i = 0; i < s->stone_count && !pressed && !pl->chime; i++) {
            const stone_t *st = &s->stones[i];
            if (st->holder < 0 && st->ground && st->x >= FX(pl->x0) && st->x <= FX(pl->x1) && fx_abs(st->y - FX(pl->y)) <= FX_ONE) pressed = 1;
        }
        for (k = 0; k < s->player_count && !pressed && !pl->chime; k++) {
            const body_t *b = &s->players[k].b;
            if (b->ground && b->x >= FX(pl->x0) && b->x <= FX(pl->x1) && fx_abs(b->y - FX(pl->y)) <= FX_ONE) pressed = 1;
        }
        if (pressed && gt->open < GATE_OPEN_TICKS) {
            if (gt->open == 0) game_emit(s, EV_SOUND, SFX_PIP, 0, FX(gt->x), FX(gt->top));
            gt->open++;
            if (pl->latch && gt->open == GATE_OPEN_TICKS && !pl->chime)
                game_emit(s, EV_TEXT, gt->crack ? STR_HEAP_UP : gt->fence ? STR_FENCE_OPEN : STR_ROOTS_GONE, 0, FX(gt->x), FX(gt->top - 30));
        } else if (!pressed && gt->open > 0) {
            gt->open -= 2;
            if (gt->open < 0) gt->open = 0;
        }
    }
}

static void caves_step(game_state *s)
{
    int i, j, k;
    int beat = s->bonus.on && s->night_region == 5;
    int32_t period = CAVE_BONUS_PERIOD;
    for (i = 0; i < s->cave_count; i++) {
        cave_t *c = &s->caves[i];
        c->t++;
        /* in a bonus level the roof creaks for a bar and comes down on the first beat of every
           CAVE_BEAT_TICKS, the next cave a bar later (Berget's: on Kullen the stolen things still fall
   at a noise) */
        if (beat && c->phase == CAVE_STILL &&
            (s->tick + i * CAVE_BEAT_BAR) % period == period - CAVE_BEAT_BAR)
            cave_creak(s, c, FX((c->x0 + c->x1) / 2));
        switch (c->phase) {
        case CAVE_CREAK:
            if (beat ? (s->tick + i * CAVE_BEAT_BAR) % period == 0 : c->t >= CAVE_CREAK_TICKS) {
                for (j = 0; j < CAVE_ROCKS; j++) {
                    c->rock_y[j] = FX(c->roof) - FX(rng_range(&s->rng, 0, 80));
                    c->rock_vy[j] = 0;
                }
                c->phase = CAVE_FALL;
                c->t = 0;
                if (s->bonus.on && s->night_region == 6) bonus_rain(s, c->x0, c->x1); /* Kullen's: strawberries too */
            }
            break;
        case CAVE_FALL: {
            int falling = 0;
            for (j = 0; j < CAVE_ROCKS; j++) {
                if (c->rock_y[j] >= FX(s->ground_y)) continue;
                falling = 1;
                c->rock_vy[j] += GRAVITY;
                c->rock_y[j] += c->rock_vy[j];
                for (k = 0; k < s->player_count; k++) {
                    const player_t *p = &s->players[k];
                    if (fx_abs(p->b.x - FX(c->rock_x[j])) < FX(CAVE_ROCK_DX) && c->rock_y[j] > p->b.y - FX(CAVE_ROCK_HEAD) &&
                        c->rock_y[j] < p->b.y) {
                        player_hurt(s, k, FX(c->rock_x[j]));
                        c->rock_y[j] = FX(s->ground_y);
                    }
                }
                if (c->rock_y[j] >= FX(s->ground_y)) {
                    c->rock_y[j] = FX(s->ground_y);
                    game_emit(s, EV_SOUND, s->night_region == 6 ? SFX_CLATTER : SFX_POUND, 0, FX(c->rock_x[j]), c->rock_y[j]);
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
    int i;
    if (!s->stone_count && !s->gate_count && !s->cave_count) return;
    for (i = 0; i < s->stone_count; i++) {
        stone_t *st = &s->stones[i];
        int k;
        if (st->stuck_said > 0) st->stuck_said--;
        if (!st->stuck || st->stuck_t >= STONE_HELP_TICKS) continue;
        for (k = 0; k < s->player_count; k++)
            if (!s->players[k].resting && !s->players[k].bubble && fx_abs(s->players[k].b.x - st->x) < FX(STONE_HELP_NEAR)) {
                st->stuck_t++;
                break;
            }
    }
    stones_move(s);
    plates_gates_step(s);
    caves_step(s);
}

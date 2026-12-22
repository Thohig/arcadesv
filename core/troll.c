/*
 * Bergtrollet, the meeting in Berget 5-2: one picture before Bergaporten, the gate into the
 * mountain where the mine cart waits.
 *
 * The troll is big and slow, and cannot bear the sound of a bell. It walks at the nearest player
 * and makes its moves in a fixed order: it stamps, and rocks fall from the roof where the two
 * stand (who runs while the foot is up gets away); it rolls a boulder along the ground, to be
 * jumped; and it bends down and roars, its ears free. Whoever touches it is knocked back and
 * loses a dalahäst.
 *
 * The church bell Mosslurven dropped in 5-1 lies at the start of the picture. It is a stone
 * that rings (stone.c carries it): only Lasse lifts it, and with it in his arms he cannot throw
 * the key. It rings when steel or a cone hits it, or when it lands hard. Rung close to the troll
 * while it roars, it makes it hold its ears and back a step towards the gate. Rung far from it,
 * or while it does not roar, it only makes it laugh. Lasse carries and sets down, Majken rings;
 * alone with the computer one can do both, slower. After three rings it flees into the mountain
 * and drops the birch-bark horn (näverluren) Mosslurven had left with it.
 *
 * From the first ring it gets angrier: it rolls a second boulder after the first, and a vittra
 * comes for the bell and drags it off towards the left edge. One player scares her (a cone
 * knocks her down a while; steel, running into her, a slide or a belly flop drives her off),
 * the other rings. With three (docs/planer/PLAN_TRE.md) two vittror come from the first ring,
 * and the third player keeps them away.
 *
 * Losing all horses starts the meeting over, as in a level.
 */
#include "game.h"

static const int32_t MIN_X[TROLL_HITS] = TROLL_MIN_X;
static const int32_t WALK[TROLL_HITS] = TROLL_WALK_TICKS;
static const fx BOULDER_SPEED[TROLL_HITS] = TROLL_BOULDER_SPEED;
static const int32_t ROAR[TROLL_HITS] = TROLL_ROAR_TICKS;

/* its moves, in order, again and again: it stamps and rolls before each roar */
static const int32_t MOVES[] = { TROLL_STOMP, TROLL_ROLL, TROLL_ROAR };
#define MOVE_COUNT ((int32_t)(sizeof MOVES / sizeof MOVES[0]))

static int level(const troll_t *t) { return t->hits < TROLL_HITS ? t->hits : TROLL_HITS - 1; }

static void say(game_state *s, string_id id) { game_emit(s, EV_TEXT, id, 0, s->troll.x, FX(s->ground_y - TROLL_H - 30)); }

static void phase(game_state *s, int32_t p)
{
    s->troll.phase = p;
    s->troll.t = 0;
}

int troll_bell(const game_state *s)
{
    int i;
    for (i = 0; i < s->stone_count; i++)
        if (s->stones[i].bell) return i;
    return -1;
}

void troll_init(game_state *s)
{
    troll_t *t = &s->troll;
    stone_t *b;
    t->on = 1;
    t->x = FX(TROLL_HOME_X);
    t->face = -1;
    t->vittra = t->vittra2 = -1;
    phase(s, TROLL_WALK);
    /* the church bell, where Mosslurven dropped it */
    if (s->stone_count < MAX_STONES) {
        b = &s->stones[s->stone_count++];
        b->x = FX(TROLL_BELL_X);
        b->y = FX(s->ground_y);
        b->ground = 1;
        b->holder = -1;
        b->bell = 1;
    }
    /* Mosslurven has gone into the mountain already */
    s->moss.escaped = 1;
    s->moss.b.x = FX(30000 / 2);
}

/* the player nearest the troll, or -1 */
static int nearest(const game_state *s)
{
    int k, best = -1;
    fx bd = 0;
    for (k = 0; k < s->player_count; k++) {
        const player_t *p = &s->players[k];
        fx d = fx_abs(p->b.x - s->troll.x);
        if (p->resting || p->bubble) continue;
        if (best < 0 || d < bd) {
            best = k;
            bd = d;
        }
    }
    return best;
}

void troll_ring(game_state *s, fx x)
{
    troll_t *t = &s->troll;
    if (!t->on) return;
    t->rang = TROLL_RING_SHOW;
    game_emit(s, EV_SOUND, SFX_BELL, 0, x, FX(s->ground_y));
    if (t->phase == TROLL_ROAR && fx_abs(x - t->x) < FX(TROLL_RING_NEAR)) {
        /* by its ears: it holds them, and backs a step towards the gate */
        t->hits++;
        game_emit(s, EV_SHAKE, 5, 0, 0, 0);
        if (t->hits >= TROLL_HITS) {
            t->hits = TROLL_HITS;
            phase(s, TROLL_FLEE);
            say(s, STR_TROLL_FLEES);
            t->face = 1;
            drop_sound_item(s, t->x, FX(s->ground_y - 110));
            {
                int i;
                for (i = 0; i < MAX_SOUND_ITEMS; i++)
                    if (s->sound_items[i].active && s->sound_items[i].t == 0) s->sound_items[i].kind = SOUND_LUR;
            }
        } else {
            phase(s, TROLL_EARS);
            say(s, STR_TROLL_EARS);
            if (t->hits == 1) t->vittra_away = TROLL_VITTRA_FIRST; /* angrier: she comes soon */
            if (t->hits == 1) t->vittra2_away = TROLL_VITTRA2_FIRST;
        }
        return;
    }
    if (t->phase != TROLL_EARS && t->phase != TROLL_FLEE && t->laugh_cool == 0) {
        say(s, t->phase == TROLL_ROAR ? STR_TROLL_FAR : STR_TROLL_LAUGH);
        t->laugh_cool = TROLL_LAUGH_COOL;
    }
}

int troll_bell_hit(game_state *s, fx x, fx y)
{
    int i = s->troll.on ? troll_bell(s) : -1;
    const stone_t *b;
    if (i < 0) return 0;
    b = &s->stones[i];
    if (b->holder >= 0) return 0; /* in Lasse's arms it does not swing */
    /* from the side, or from above as a key or a cone comes down on it */
    if (fx_abs(x - b->x) > FX(TROLL_BELL_HIT) || y < b->y - FX(STONE_H + TROLL_BELL_HIT) || y > b->y + FX(4)) return 0;
    troll_ring(s, b->x);
    return 1;
}

/* the rocks the stamp brings down, over where the two stand now */
static void stomp(game_state *s)
{
    troll_t *t = &s->troll;
    int j;
    for (j = 0; j < TROLL_ROCKS; j++) {
        int32_t x = rng_range(&s->rng, 40, s->level_length - 40);
        if (j < s->player_count && !s->players[j].resting) x = FX_INT(s->players[j].b.x) + rng_range(&s->rng, -10, 11);
        t->rock_x[j] = x;
        t->rock_y[j] = -FX(rng_range(&s->rng, 60, 160)); /* high up under the roof: time to run */
        t->rock_vy[j] = 0;
    }
    t->rocks = 1;
    game_emit(s, EV_SHAKE, 6, 0, 0, 0);
    game_emit(s, EV_SOUND, SFX_POUND, 0, t->x, FX(s->ground_y));
}

static void rocks_step(game_state *s)
{
    troll_t *t = &s->troll;
    int j, k, falling = 0;
    if (!t->rocks) return;
    for (j = 0; j < TROLL_ROCKS; j++) {
        if (t->rock_y[j] >= FX(s->ground_y)) continue;
        falling = 1;
        t->rock_vy[j] += GRAVITY;
        t->rock_y[j] += t->rock_vy[j];
        for (k = 0; k < s->player_count; k++) {
            const player_t *p = &s->players[k];
            if (fx_abs(p->b.x - FX(t->rock_x[j])) < FX(CAVE_ROCK_DX) && t->rock_y[j] > p->b.y - FX(CAVE_ROCK_HEAD) &&
                t->rock_y[j] < p->b.y) {
                player_hurt(s, k, FX(t->rock_x[j]));
                t->rock_y[j] = FX(s->ground_y);
            }
        }
        if (t->rock_y[j] >= FX(s->ground_y)) {
            t->rock_y[j] = FX(s->ground_y);
            game_emit(s, EV_SOUND, SFX_POUND, 0, FX(t->rock_x[j]), t->rock_y[j]);
        }
    }
    if (!falling && t->phase != TROLL_STOMP) t->rocks = 0;
}

static void roll(game_state *s, int32_t *on, fx *x, fx *turn, fx speed)
{
    int k;
    if (!*on) return;
    *x -= speed;
    *turn -= speed * 256 / (2 * 3 * TROLL_BOULDER_R);
    for (k = 0; k < s->player_count; k++) {
        const player_t *p = &s->players[k];
        if (p->resting || p->bubble || p->hurt > 0) continue;
        if (fx_abs(p->b.x - *x) < FX(TROLL_BOULDER_R + 6) && p->b.y > FX(s->ground_y - 2 * TROLL_BOULDER_R + 4))
            player_hurt(s, k, *x);
    }
    if (*x < -FX(2 * TROLL_BOULDER_R)) *on = 0;
}

static void boulder_step(game_state *s)
{
    troll_t *t = &s->troll;
    roll(s, &t->boulder, &t->boulder_x, &t->boulder_turn, BOULDER_SPEED[level(t)]);
    /* the second one slower: a different time to jump, not the same jump twice */
    roll(s, &t->boulder2, &t->boulder2_x, &t->boulder2_turn, BOULDER_SPEED[level(t)] * TROLL_BOULDER2_PCT / 100);
}

/* From the first ring: the vittra after the bell. She walks to it lying on the ground, takes it
   and drags it to the left edge; knocked down she lets go, scared off she comes again later.
   `other_drags`: the trio's other vittra has the bell already, and this one only follows. */
static void one_vittra(game_state *s, int32_t *slot, int32_t *away, int32_t *drag, int other_drags)
{
    troll_t *t = &s->troll;
    int bi = troll_bell(s);
    creature_t *e;
    stone_t *b;
    if (t->hits < 1 || t->phase == TROLL_FLEE || bi < 0) return;
    b = &s->stones[bi];
    if (!creature_there(s, *slot)) {
        if (*slot >= 0) { /* scared off: she lets go, and comes again */
            *slot = -1;
            *drag = 0;
            *away = TROLL_VITTRA_AWAY;
        }
        if (*away > 0 && --*away > 0) return;
        *slot = creature_add(s, CREATURE_VITTRA, FX(6));
        if (*slot >= 0) say(s, STR_TROLL_VITTRA);
        return;
    }
    e = &s->creatures[*slot];
    if (e->stun > 0 || b->holder >= 0 || !b->ground) {
        *drag = 0; /* knocked down, or Lasse has it: she lets go */
        return;
    }
    if (!*drag) {
        e->dir = b->x > e->x ? 1 : -1;
        if (fx_abs(b->x - e->x) >= FX(TROLL_VITTRA_GRAB) || !other_drags) e->x += e->dir * TROLL_VITTRA_SPEED;
        if (fx_abs(b->x - e->x) < FX(TROLL_VITTRA_GRAB) && !other_drags) {
            *drag = 1;
            say(s, STR_TROLL_VITTRA_BELL);
        }
    } else if (e->x > FX(14)) {
        e->dir = -1;
        e->x -= TROLL_VITTRA_DRAG;
        b->x = e->x + FX(TROLL_VITTRA_GRAB);
    }
}

/* The loose bell does not get past the troll, where nobody could fetch or ring it: thrown at the
   troll it hits the body and falls down before its feet (landing, it rings). One that lies there
   the troll may step over, but drags along by its feet: always within a swing of the key. */
static void stop_bell(game_state *s)
{
    int i = troll_bell(s);
    stone_t *b;
    fx most;
    if (i < 0) return;
    b = &s->stones[i];
    most = s->troll.x + (b->ground ? FX(KEY_REACH - TROLL_W / 2 - 16) : -FX(TROLL_W / 2 + STONE_W / 2));
    if (b->holder >= 0 || b->x <= most) return;
    b->x = most;
    b->vx = 0;
}

/* whoever touches the troll is knocked back from it */
static void touch(game_state *s)
{
    troll_t *t = &s->troll;
    int k;
    if (t->phase == TROLL_FLEE) return;
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        if (p->resting || p->bubble) continue;
        if (fx_abs(p->b.x - t->x) < FX(TROLL_W / 2) && p->b.y > FX(s->ground_y - TROLL_H + 40)) {
            if (p->hurt <= 0) player_hurt(s, k, t->x);
            p->b.vx = (p->b.x < t->x ? -1 : 1) * TROLL_PUSH;
            if (p->b.x > t->x - FX(TROLL_W / 2)) p->b.x = t->x - FX(TROLL_W / 2); /* nobody gets behind it */
        }
    }
}

void troll_step(game_state *s)
{
    troll_t *t = &s->troll;
    int n, k;
    if (!t->on) return;
    t->t++;
    if (t->laugh_cool > 0) t->laugh_cool--;
    if (t->rang > 0) t->rang--;
    /* the picture is one: nobody walks out of it */
    for (k = 0; k < s->player_count; k++) {
        body_t *b = &s->players[k].b;
        if (b->x > FX(s->level_length - 16)) {
            b->x = FX(s->level_length - 16);
            if (b->vx > 0) b->vx = 0;
        }
    }
    n = nearest(s);
    switch (t->phase) {
    case TROLL_WALK: {
        /* slowly at the nearest player, but no further out than it dares */
        fx lo = FX(MIN_X[level(t)]), hi = FX(TROLL_HOME_X);
        if (n >= 0) t->face = s->players[n].b.x < t->x ? -1 : 1;
        if (n >= 0 && fx_abs(s->players[n].b.x - t->x) > FX(TROLL_W)) t->x += t->face * TROLL_SPEED;
        t->x = fx_clamp(t->x, lo, hi);
        if (t->t >= WALK[level(t)]) {
            int32_t m = MOVES[t->move % MOVE_COUNT];
            t->move++;
            phase(s, m);
            if (m == TROLL_ROAR) {
                say(s, STR_TROLL_ROARS);
                game_emit(s, EV_SOUND, SFX_ROAR, 0, t->x, FX(s->ground_y));
            }
        }
        break;
    }
    case TROLL_STOMP:
        if (t->t == TROLL_STOMP_UP) stomp(s);
        if (t->t >= TROLL_STOMP_TICKS) phase(s, TROLL_WALK);
        break;
    case TROLL_ROLL:
        if (t->t == TROLL_ROLL_UP && !t->boulder) {
            t->boulder = 1;
            t->boulder_x = t->x - FX(TROLL_W / 2 + TROLL_BOULDER_R);
            t->boulder_turn = 0;
            game_emit(s, EV_SOUND, SFX_POUND, 0, t->boulder_x, FX(s->ground_y));
        }
        /* angrier from the first ring: a second one after it */
        if (t->hits >= TROLL_TWO_BOULDERS && t->t == TROLL_ROLL_UP + TROLL_BOULDER_GAP && !t->boulder2) {
            t->boulder2 = 1;
            t->boulder2_x = t->x - FX(TROLL_W / 2 + TROLL_BOULDER_R);
            t->boulder2_turn = 0;
            game_emit(s, EV_SOUND, SFX_POUND, 0, t->boulder2_x, FX(s->ground_y));
        }
        if (t->t >= TROLL_ROLL_TICKS + (t->hits >= TROLL_TWO_BOULDERS ? TROLL_BOULDER_GAP : 0)) phase(s, TROLL_WALK);
        break;
    case TROLL_ROAR:
        if (t->t >= ROAR[level(t)]) phase(s, TROLL_WALK);
        break;
    case TROLL_EARS:
        /* it backs, its hands over its ears */
        if (t->x < FX(TROLL_HOME_X) && t->t < TICKS(1000)) t->x += FX(TROLL_BACK) / TICKS(1000);
        if (t->t >= TROLL_EARS_TICKS) phase(s, TROLL_WALK);
        break;
    case TROLL_FLEE:
        /* into the mountain through its gate */
        t->x += TROLL_SPEED * 3;
        if (t->t >= TROLL_FLEE_TICKS && !s->cleared) {
            int i;
            for (i = 0; i < MAX_SOUND_ITEMS; i++)
                if (s->sound_items[i].active) {
                    s->sound_items[i].active = 0;
                    s->sounds_found++;
                }
            s->cleared = 1;
            game_emit(s, EV_CLEAR, 0, 0, 0, 0);
        }
        break;
    default:
        break;
    }
    rocks_step(s);
    boulder_step(s);
    one_vittra(s, &t->vittra, &t->vittra_away, &t->vittra_drag, t->vittra2_drag);
    if (s->player_count > 2) one_vittra(s, &t->vittra2, &t->vittra2_away, &t->vittra2_drag, t->vittra_drag);
    touch(s);
    stop_bell(s);
}

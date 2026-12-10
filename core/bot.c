/* The computer player. See bot.h. */
#include <string.h>
#include "bot.h"

const bot_persona BOT_EXPERIENCED = { "van", 4, 3, 1, 1, 0, 0, 0 };
const bot_persona BOT_BEGINNER = { "nybörjare", 12, 20, 0, 1, 8, 0, 0 };
const bot_persona BOT_GREEDY = { "girig", 6, 8, 2, 1, 0, 0, 0 };
const bot_persona BOT_CHILD = { "barn", 12, 25, 0, 0, 8, 0, 0 };
const bot_persona BOT_COMPANION = { "medspelare", 6, 3, 1, 1, 0, -70, 110 };

#define SEE_AHEAD 160 /* creatures closer than this in front count as a danger */
#define ATTACK_RANGE 260
#define JUMP_AT 70 /* jump over a creature this far in front */
#define PARTNER_LEAD 320 /* wait when this far ahead of the other player */
#define FOLLOW_SLACK 80 /* a follower walks on when this much further behind than its stop */
#define PICKUP_RANGE 220

void bot_init(bot_t *b, const bot_persona *persona, int idx, uint32_t seed)
{
    memset(b, 0, sizeof *b);
    b->persona = persona;
    b->idx = idx;
    b->last_danger = -1;
    b->target = -1;
    b->ignore_x = -100000;
    rng_seed(&b->rng, seed * 2654435761u + (uint32_t)idx + 1u);
}

static fx absx(fx v) { return v < 0 ? -v : v; }

/* Would this creature touch a player standing at x, y (the touch test in actors.c)? */
static int in_the_way(const creature_t *e, fx y)
{
    return absx((y - FX(30)) - (e->y - FX(12))) < FX(34 + 10);
}

static int guarded(const game_state *s, const pickup_t *f)
{
    int i;
    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &s->creatures[i];
        if (e->active && !e->gone && e->stun <= 0 && e->type != CREATURE_CROW && absx(e->x - f->x) < FX(90) &&
            absx(e->y - f->y) < FX(20))
            return 1;
    }
    return 0;
}

/* Is there a pickup next to this creature that a greedy player wants? */
static int wanted_near(const game_state *s, const player_t *p, const creature_t *e)
{
    int i;
    for (i = 0; i < MAX_PICKUPS; i++) {
        const pickup_t *f = &s->pickups[i];
        int want = f->kind == PICKUP_BERRY ? p->horses < MAX_HORSES : !(s->flowers & (1 << f->flower));
        if (f->active && want && absx(e->x - f->x) < FX(90) && absx(e->y - f->y) < FX(20)) return 1;
    }
    return 0;
}

static int cones_out(const game_state *s, int idx)
{
    int i, n = 0;
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (s->projectiles[i].active && s->projectiles[i].owner == idx && s->projectiles[i].type != PROJ_SEED) n++;
    return n;
}

static input_t decide(bot_t *b, const game_state *s)
{
    const bot_persona *ps = b->persona;
    const player_t *p = &s->players[b->idx];
    const player_t *o = &s->players[1 - b->idx];
    const body_t *me = &p->b;
    input_t in = 0;
    int i, danger = -1, move = 1, no_jump = 0, guard = -1;
    fx near = FX(30000);

    if (p->resting || p->bubble || s->cleared) return 0;

    /* stay with the other player, and stop now and then if the persona dawdles */
    if (ps->lead < 0) {
        fx gap = me->x - o->b.x;
        if (o->resting) b->waiting = 0;
        else if (gap > FX(ps->lead)) b->waiting = 1;
        else if (gap < FX(ps->lead - FOLLOW_SLACK)) b->waiting = 0;
        if (b->waiting) move = 0;
    } else if (!o->resting && me->x - o->b.x > FX(ps->lead ? ps->lead : PARTNER_LEAD)) {
        move = 0;
    }
    if (b->dawdle > 0) {
        b->dawdle--;
        move = 0;
    } else if (ps->dawdle_pct && rng_chance(&b->rng, (uint32_t)ps->dawdle_pct, 100 * STEPS_PER_SECOND)) {
        b->dawdle = rng_range(&b->rng, STEPS_PER_SECOND / 2, 2 * STEPS_PER_SECOND);
    }

    /* the nearest creature in front that can hurt */
    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &s->creatures[i];
        fx dx = e->x - me->x;
        if (!e->active || e->gone || s->freeze > 0) continue;
        if (dx < FX(-20) || dx > FX(ATTACK_RANGE)) continue;
        /* a follower leaves what is in front of the other player to them */
        if (ps->lead < 0 && !o->resting && e->x > o->b.x) continue;
        /* stunned is harmless only if it lasts until we are past it (about 4 px per step) */
        if (e->stun > FX_INT(dx) / 4 + 15) continue;
        /* one up on a log: safe to walk under, but do not jump into it */
        if (e->type != CREATURE_CROW && e->y < me->y - FX(40)) {
            if (dx > FX(-70) && dx < FX(110)) no_jump = 1;
            if (guard < 0 && dx > FX(30) && e->stun <= 0 && wanted_near(s, p, e)) guard = i;
            continue;
        }
        if (!in_the_way(e, me->y) && e->type != CREATURE_CROW) continue;
        if (e->type == CREATURE_CROW && absx(e->y - me->y) > FX(110)) continue;
        if (dx < near) {
            near = dx;
            danger = i;
        }
    }
    /* a new danger may be overlooked */
    if (danger >= 0 && danger != b->last_danger && rng_chance(&b->rng, (uint32_t)ps->miss_pct, 100))
        b->ignore_x = FX_INT(s->creatures[danger].x);
    b->last_danger = danger;
    if (danger >= 0 && FX_INT(s->creatures[danger].x) == b->ignore_x) danger = -1;

    if (danger >= 0) {
        const creature_t *e = &s->creatures[danger];
        int can_attack = ps->attack && p->cool == 0 && !p->attack;
        if (b->idx == PLAYER_MAJKEN && cones_out(s, b->idx) >= CONE_MAX) can_attack = 0;
        if (b->idx == PLAYER_LASSE && cones_out(s, b->idx) >= 1) can_attack = 0; /* the key is out */
        if (e->type == CREATURE_CROW) {
            /* a crow low in front: Lasse throws the key up at it, Majken waits for it to rise */
            if (in_the_way(e, me->y) && near < FX(120)) {
                if (can_attack && b->idx == PLAYER_LASSE) in |= IN_ATTACK;
                else move = 0;
            }
        } else if (can_attack && near < FX(ps->attack_range ? ps->attack_range : ATTACK_RANGE) && near > FX(30)) {
            in |= IN_ATTACK;
        } else if (b->idx == PLAYER_MAJKEN && ps->attack && me->ground && me->hold > (RUN_HOLD_MS / STEP_MS) &&
                   near < FX(90) && p->cool == 0) {
            in |= IN_DOWN; /* slide tackle through it */
        } else if (near < FX(JUMP_AT) && me->ground) {
            b->jump_hold = 14;
        } else if (b->idx == PLAYER_LASSE && !me->ground && me->vy > 0 && near < FX(SEE_AHEAD)) {
            in |= IN_DOWN; /* belly flop onto it */
        }
    }

    /* pickups: berries when hurt, and with greed every flower; only what one jump reaches */
    if (ps->greed) {
        const char_tuning *t = body_tuning(me);
        int32_t v = FX_INT(t->jump * STEPS_PER_SECOND), reach = v * v / (2 * 980) - 6, target = -1;
        for (i = 0; i < MAX_PICKUPS; i++) {
            const pickup_t *f = &s->pickups[i];
            fx dx = f->x - me->x;
            int want = f->kind == PICKUP_BERRY ? p->horses < MAX_HORSES : ps->greed >= 2 && !(s->flowers & (1 << f->flower));
            if (!f->active || !want || dx < FX(-60) || dx > FX(PICKUP_RANGE)) continue;
            if (f->y < me->y - FX(reach) || (b->skip[i / 32] & (1u << (i % 32)))) continue;
            if (guarded(s, f)) continue; /* an awake creature next to it */
            target = i;
            if (b->target != i) {
                b->target = i;
                b->target_t = 0;
            } else if (++b->target_t > 3 * STEPS_PER_SECOND) {
                b->skip[i / 32] |= 1u << (i % 32); /* give up on it */
                continue;
            }
            if (f->y < me->y - FX(20) && dx < FX(90) && dx > FX(10) && me->ground) b->jump_hold = 18; /* up on its log */
            if (dx < FX(-6)) {
                in |= IN_LEFT;
                move = 0;
            }
            break;
        }
        if (target < 0) b->target = -1;
    }

    /* not getting anywhere: jump */
    if (move && me->x > b->best_x + FX(2)) {
        b->best_x = me->x;
        b->stuck = 0;
    } else if (move && ++b->stuck > STEPS_PER_SECOND && me->ground) {
        b->jump_hold = 14;
        b->stuck = 0;
    }

    if (move && !(in & IN_LEFT)) in |= IN_RIGHT;
    if (no_jump && me->ground) b->jump_hold = 0;
    /* greedy: clear a creature off its log by jumping and throwing up at it */
    if (guard >= 0 && ps->greed >= 2 && ps->attack) {
        fx dx = s->creatures[guard].x - me->x, h = FX(s->ground_y) - me->y;
        int ready = p->cool == 0 && !p->attack && cones_out(s, b->idx) < (b->idx == PLAYER_MAJKEN ? CONE_MAX : 1);
        /* stand still about 120 px away and jump straight up, so nothing on the ground is skipped */
        if (dx < FX(150)) in &= (input_t)~IN_RIGHT;
        if (dx < FX(80)) in |= IN_LEFT;
        if (me->ground && ready && dx >= FX(80) && dx < FX(150)) b->jump_hold = 14;
        if (!me->ground && ready && h > FX(30) && h < FX(62)) in |= IN_ATTACK;
    }
    if (b->jump_hold > 0) {
        b->jump_hold--;
        if (b->jump_hold > 0) in |= IN_JUMP;
    }
    if ((in & IN_DOWN) && (in & IN_ATTACK)) in &= (input_t)~IN_DOWN; /* never the watch or the dandelion by mistake */
    return in;
}

input_t bot_input(bot_t *b, const game_state *s)
{
    int delay = b->persona->reaction;
    input_t now = decide(b, s), out;
    if (delay < 1) delay = 1;
    if (delay > BOT_MAX_DELAY) delay = BOT_MAX_DELAY;
    /* what it decided `delay` steps ago; holding a direction is not delayed, reacting is */
    out = b->queue[(b->head + BOT_MAX_DELAY - delay) % BOT_MAX_DELAY];
    b->queue[b->head] = now;
    b->head = (b->head + 1) % BOT_MAX_DELAY;
    return (input_t)((out & (IN_JUMP | IN_ATTACK | IN_DOWN)) | (now & (IN_LEFT | IN_RIGHT)));
}

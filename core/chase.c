/*
 * The chase over the meadow (Trädgården's meeting): Mosslurven runs for the forest at the end
 * of the level with the music box under his arm. Close behind him he is faster than both
 * players, far ahead he slows to a walk, so they keep him in sight but cannot run him down.
 * He throws moss back at the nearest player (a hit costs a dalahäst; Majken's cones shoot it
 * down); at three players, at the two nearest at a time. A key, a cone or a belly flop that reaches him makes him stumble and drop a stolen
 * sound, three times at most. At the forest edge he is gone, as always just out of reach,
 * and the level is done. It cannot be lost but by running out of horses.
 */
#include "game.h"

static const int32_t THROW_EVERY[CHASE_HITS] = CHASE_THROW_TICKS;

void chase_init(game_state *s)
{
    s->chase.on = 1;
    s->chase.throw_t = CHASE_FIRST_THROW;
}

/* the nearest player still in the game behind him, but `skip`, or -1 */
static int target_player(const game_state *s, int skip)
{
    int k, best = -1;
    fx bd = 0;
    for (k = 0; k < s->player_count; k++) {
        const player_t *p = &s->players[k];
        fx d = s->moss.b.x - p->b.x;
        if (k == skip || p->resting || p->bubble || d < FX(60)) continue;
        if (best < 0 || d < bd) {
            best = k;
            bd = d;
        }
    }
    return best;
}

static void throw_moss(game_state *s, int k)
{
    const moss_t *m = &s->moss;
    const body_t *p = &s->players[k].b;
    fx x = m->b.x - FX(16), y = m->b.y - FX(56);
    /* it comes down by the player after about CHASE_FLIGHT steps, aimed a little ahead of them */
    fx vx = (p->x + fx_mul(p->vx, FX(CHASE_FLIGHT)) - x) / CHASE_FLIGHT;
    vx = fx_clamp(vx, CHASE_THROW_VX_MIN, -VEL(40));
    if (!new_projectile(s, PROJ_MOSS, -1, x, y, vx, CHASE_THROW_VY)) return;
    s->chase.pose = CHASE_POSE_TICKS;
    game_emit(s, EV_SOUND, SFX_THROW, 99, x, y);
}

void chase_hit(game_state *s)
{
    moss_t *m = &s->moss;
    chase_t *c = &s->chase;
    if (m->ending || c->stumble || c->hits >= CHASE_HITS) return;
    c->hits++;
    c->stumble = CHASE_STUMBLE_TICKS;
    m->scare = CHASE_STUMBLE_TICKS;
    m->b.vx = 0;
    if (m->b.ground) {
        m->b.vy = -MOSS_SCARE_HOP / 2;
        m->b.ground = 0;
    }
    drop_sound_item(s, m->b.x - FX(20), m->b.y - FX(30));
    game_emit(s, EV_TEXT, c->hits == CHASE_HITS ? STR_CHASE_GIVES : STR_CHASE_HIT, 0, m->b.x, m->b.y - FX(150));
    game_emit(s, EV_SOUND, SFX_SCARE, 99, m->b.x, m->b.y);
}

void chase_step(game_state *s)
{
    moss_t *m = &s->moss;
    chase_t *c = &s->chase;
    const char_tuning *t = body_tuning(&m->b);
    fx lead = s->players[player_front(s)].b.x, dist = m->b.x - lead, target;
    int k;

    if (m->ending) {
        moss_step(s); /* slipping away into the moss: the end of every level */
        return;
    }
    if (m->b.x >= FX(s->catch_x)) {
        /* the forest edge: no waiting a second too long this time */
        c->in_forest = 1;
        m->ending = 2;
        m->ending_t = 0;
        m->catcher = -1;
        m->b.dir = 1;
        game_emit(s, EV_TEXT, s->scroll ? STR_CHASE_HILLTOP : STR_CHASE_FOREST, 0, m->b.x, m->b.y - FX(150));
        moss_step(s);
        return;
    }
    if (c->stumble) {
        c->stumble--;
        body_step(s, &m->b, 0, 0);
        return;
    }
    if (!c->running) {
        /* he waits, looking back, until someone comes */
        m->b.dir = -1;
        body_step(s, &m->b, 0, 0);
        if (dist > FX(CHASE_START)) return;
        c->running = 1;
        game_emit(s, EV_TEXT, STR_ALMOST, 0, m->b.x, m->b.y - FX(140));
        game_emit(s, EV_SOUND, SFX_ALMOST, 0, m->b.x, m->b.y);
    }

    /* on the hill the piles of stolen things come down behind him as he runs past */
    if (s->scroll) cave_disturb(s, m->b.x, m->b.y);

    if (dist < FX(CHASE_NEAR)) target = CHASE_RUN;
    else if (dist > FX(CHASE_FAR)) target = CHASE_WALK;
    else target = s->scroll ? DAWN_TROT : CHASE_TROT;
    if (c->pose) target = fx_min(target, CHASE_WALK); /* he slows down to throw */
    m->b.dir = 1;
    m->b.hold = target > t->walk_max ? (RUN_HOLD_MS / STEP_MS) + 1 : 0;
    body_step(s, &m->b, 1, m->b.ground && (pit_at(s, m->b.x + FX(40)) >= 0 || /* over a pit (core/hinder.c) */
                                           rng_chance(&s->rng, MOSS_JUMP_CHANCE_NUM, MOSS_JUMP_CHANCE_DEN)));
    m->b.vx = fx_min(m->b.vx, target);

    if (c->pose) c->pose--;
    if (c->throw_t > 0) c->throw_t--;
    if (c->throw_t == 0 && c->hits < CHASE_HITS && dist < FX(CHASE_FAR) && (k = target_player(s, -1)) >= 0) {
        throw_moss(s, k);
        /* the trio: at two at a time, the nearest and the next (docs/planer/PLAN_TRE.md) */
        if (s->player_count > 2 && (k = target_player(s, k)) >= 0) throw_moss(s, k);
        c->throw_t = THROW_EVERY[c->hits];
    }
}

/*
 * The dawn chase (Kullen 6-2): the picture moves on by itself, and whoever is left at its left
 * edge is pushed along by the dawn light, dropping a flower now and then.
 */
void chase_dawn(game_state *s)
{
    fx left = game_seen_left(s) + FX(DAWN_EDGE);
    int k;
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        if (p->shoved > 0) p->shoved--;
        if (p->resting || p->bubble || p->riding || p->b.x >= left) continue;
        p->b.x = left;
        if (p->b.vx < 0) p->b.vx = 0;
        if (!s->chase.on) {
            /* the glide: the wind carries one left behind on; who has fallen to the forest floor
               pays a little of the night, once each time (held at the edge, nothing more) */
            int again = p->shoved > 0;
            p->shoved = DAWN_SHOVE_TICKS;
            if (again || p->b.y < FX(s->ground_y)) continue; /* gliding a little behind is free */
            s->night += NIGHT_OF(s, GLIDE_SHOVE_NIGHT);
            game_emit(s, EV_TEXT, s->horse.home ? STR_HORSE_SHOVE : STR_GLIDE_SHOVE, 0, p->b.x + FX(160), p->b.y - FX(150));
            game_emit(s, EV_SOUND, SFX_ALMOST, k, p->b.x, p->b.y);
            continue;
        }
        if (p->shoved > 0) continue;
        p->shoved = DAWN_SHOVE_TICKS;
        if (s->flowers) {
            s->flowers &= s->flowers - 1; /* the first kind picked falls */
            game_emit(s, EV_TEXT, STR_DAWN_FLOWER, 0, p->b.x + FX(160), p->b.y - FX(150));
        } else {
            game_emit(s, EV_TEXT, STR_DAWN_SHOVE, 0, p->b.x + FX(160), p->b.y - FX(150));
        }
        game_emit(s, EV_SOUND, SFX_ALMOST, k, p->b.x, p->b.y);
    }
}

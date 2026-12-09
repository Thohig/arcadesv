/* Walking, running, jumping and landing. A port of physics() in the prototype, at a fixed step. */
#include "game.h"

const char_tuning CHAR_TUNING[CHAR_COUNT] = {
    { VEL(LASSE_WALK), VEL(LASSE_RUN), VEL(LASSE_JUMP) },
    { VEL(MAJKEN_WALK), VEL(MAJKEN_RUN), VEL(MAJKEN_JUMP) },
    { VEL(MOSS_WALK), VEL(MOSS_RUN), VEL(MOSS_JUMP) },
};

const char_tuning *body_tuning(const body_t *b) { return &CHAR_TUNING[b->type]; }

void body_init(body_t *b, int32_t type, fx x, fx y)
{
    b->x = x;
    b->y = y;
    b->vx = 0;
    b->vy = 0;
    b->dir = 1;
    b->ground = 1;
    b->hold = 0;
    b->type = type;
    b->landed = 0;
}

static int over_platform(const platform_t *p, fx x)
{
    return x > FX(p->x - PLATFORM_EDGE) && x < FX(p->x + p->w + PLATFORM_EDGE);
}

int body_on_platform(const game_state *s, const body_t *b)
{
    int i;
    for (i = 0; i < s->platform_count; i++) {
        const platform_t *p = &s->platforms[i];
        if (over_platform(p, b->x) && fx_abs(b->y - FX(p->y)) < FX_ONE) return 1;
    }
    return 0;
}

/* move: -1, 0 or 1. Running starts when a direction has been held for RUN_HOLD_MS. */
void body_step(game_state *s, body_t *b, int move, int want_jump)
{
    const char_tuning *t = body_tuning(b);
    fx old_y, ground = FX(s->ground_y);
    int landed = 0, i;

    b->landed = 0;
    if (move != 0) {
        fx target;
        b->hold++;
        b->dir = move;
        target = (b->hold * STEP_MS > RUN_HOLD_MS) ? t->run_max : t->walk_max;
        b->vx = fx_approach(b->vx, target * move, b->ground ? ACCEL_GROUND : ACCEL_AIR);
    } else {
        b->hold = 0;
        b->vx = fx_approach(b->vx, 0, b->ground ? DECEL_GROUND : DECEL_AIR);
    }

    if (want_jump && b->ground) {
        b->vy = -t->jump;
        b->ground = 0;
        game_emit(s, EV_SOUND, SFX_JUMP, b->type, b->x, b->y);
    }

    b->vy += GRAVITY;
    old_y = b->y;
    b->x += b->vx;
    b->y += b->vy;
    b->x = fx_clamp(b->x, FX(LEFT_LIMIT), FX(s->level_length + PLAYER_RIGHT_SLACK));

    /* Logs only carry from above: land if we were above the top last step and are at or below it now. */
    if (b->vy >= 0) {
        if (b->y >= ground) {
            b->y = ground;
            landed = 1;
        }
        for (i = 0; i < s->platform_count; i++) {
            const platform_t *p = &s->platforms[i];
            if (over_platform(p, b->x) && old_y <= FX(p->y + 1) && b->y >= FX(p->y)) {
                b->y = FX(p->y);
                landed = 1;
            }
        }
    }

    if (landed) {
        if (!b->ground) b->landed = b->vy > 0 ? b->vy : 1;
        b->vy = 0;
        b->ground = 1;
    } else if (b->ground && b->vy > LEAVE_GROUND_SPEED) {
        b->ground = 0;
    }

    /* Walked off the end of a log. */
    if (b->ground && b->y < ground && !body_on_platform(s, b)) b->ground = 0;
}

/* Walking, running, jumping and landing. A port of physics() in the prototype, at a fixed step. */
#include "game.h"

const char_tuning CHAR_TUNING[CHAR_COUNT] = {
    { VEL(LASSE_WALK), VEL(LASSE_RUN), VEL(LASSE_JUMP) },
    { VEL(MAJKEN_WALK), VEL(MAJKEN_RUN), VEL(MAJKEN_JUMP) },
    { VEL(MOSS_WALK), VEL(MOSS_RUN), VEL(MOSS_JUMP) },
    { VEL(STINA_WALK), VEL(STINA_RUN), VEL(STINA_JUMP) },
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
    b->wade = 0;
    b->coast = 0;
    b->coyote = 0;
    b->jbuf = 0;
    b->glide = 0;
}

int in_wind(const game_state *s, const body_t *b)
{
    int i;
    for (i = 0; i < s->wind_count; i++) {
        const wind_t *w = &s->winds[i];
        if (b->x > FX(w->x0) && b->x < FX(w->x1) && b->y > FX(w->y0) && b->y < FX(w->y1)) return i;
    }
    return -1;
}

static int over_platform(const platform_t *p, fx x)
{
    return x > FX(p->x - PLATFORM_EDGE) && x < FX(p->x + p->w + PLATFORM_EDGE);
}

static int over_lily(const lily_t *l, fx x) { return x > FX(l->x - PLATFORM_EDGE) && x < FX(l->x + l->w + PLATFORM_EDGE); }

static fx lily_top(const game_state *s, const lily_t *l) { return FX(s->ground_y + WATER_BELOW + l->depth); }
/* Does the pad carry a foot now? A moss mat carries until it gives way. */
static int lily_carries(const lily_t *l)
{
    if (l->beat == LILY_HOLE) return 0; /* no pad: only the mark of a hölje */
    return l->depth <= (l->beat == LILY_SOFT ? GUNGFLY_HOLD_DEPTH : LILY_SOLID_DEPTH);
}

int body_on_platform(const game_state *s, const body_t *b)
{
    int i;
    for (i = 0; i < s->platform_count; i++) {
        const platform_t *p = &s->platforms[i];
        if (over_platform(p, b->x) && fx_abs(b->y - FX(p->y)) < FX_ONE) return 1;
    }
    for (i = 0; i < s->lily_count; i++) {
        const lily_t *l = &s->lilies[i];
        if (lily_carries(l) && over_lily(l, b->x) && fx_abs(b->y - lily_top(s, l)) < FX_ONE) return 1;
    }
    return body_on_stone(s, b);
}

int over_water(const game_state *s, fx x)
{
    int i;
    for (i = 0; i < s->water_count; i++)
        if (x > FX(s->waters[i].x0) && x < FX(s->waters[i].x1)) return i;
    return -1;
}

int water_holje(const game_state *s, int w)
{
    int i;
    if (w < 0 || w >= s->water_count) return 0;
    for (i = 0; i < s->lily_count; i++) {
        const lily_t *l = &s->lilies[i];
        if ((l->beat == LILY_MIST || l->beat == LILY_HOLE) && l->x >= s->waters[w].x0 && l->x < s->waters[w].x1) return 1;
    }
    return 0;
}

/* steps into the pad's own cycle: 0 is its beat, when it starts to go under */
static int32_t lily_phase(int32_t tick, int32_t beat)
{
    const int32_t bar = MUSIC_STEPS_PER_ROW * MUSIC_ROWS_PER_BAR;
    int32_t t = (tick - beat * MUSIC_STEPS_PER_ROW * MUSIC_ROWS_PER_BEAT) % bar;
    return t < 0 ? t + bar : t;
}

int32_t lily_depth(int32_t tick, int32_t beat)
{
    int32_t t;
    if (beat == LILY_SOFT || beat == LILY_MIST) return 0; /* a moss mat starts up; it sinks under a foot (lilies_step) */
    if (beat == LILY_HOLE) return LILY_DEPTH; /* no pad: as if under */
    t = lily_phase(tick, beat);
    if (t < LILY_SINK_STEPS) return LILY_DEPTH * t / LILY_SINK_STEPS;
    t -= LILY_SINK_STEPS;
    if (t < LILY_UNDER_STEPS) return LILY_DEPTH;
    t -= LILY_UNDER_STEPS;
    if (t < LILY_RISE_STEPS) return LILY_DEPTH * (LILY_RISE_STEPS - t) / LILY_RISE_STEPS;
    return 0;
}

/* A pad's tempo: twice the beat in a bonus level, and in Näcken's own water from his first hit,
   when he plays faster (the pads on the way out keep the beat, for who starts over) */
int32_t lily_tempo(const game_state *s, const lily_t *l)
{
    if (s->bonus.on) return 2;
    return s->encounter && s->nack.hits >= 1 && s->water_count >= 2 && l->x >= s->waters[1].x0 ? 2 : 1;
}

int lily_trembles(const game_state *s, const lily_t *l)
{
    if (l->beat == LILY_SOFT) return l->depth > 0 && l->depth <= GUNGFLY_HOLD_DEPTH; /* sinking under a foot */
    if (l->beat == LILY_MIST || l->beat == LILY_HOLE) return 0; /* the mist holds still */
    return lily_phase(s->tick * lily_tempo(s, l), l->beat) >= MUSIC_STEPS_PER_ROW * MUSIC_ROWS_PER_BAR - LILY_WARN_STEPS;
}

/* A moss mat: deeper under a foot until it gives way, and up again when nobody is on it. */
static void moss_mat_step(game_state *s, lily_t *l)
{
    int k, on = 0;
    for (k = 0; k < s->player_count; k++) {
        const body_t *b = &s->players[k].b;
        if (b->ground && over_lily(l, b->x) && fx_abs(b->y - lily_top(s, l)) < FX_ONE && !player_can(s, k, CAN_FLOAT)) on = 1; /* Stina is too light */
    }
    if (on && lily_carries(l)) {
        if (s->tick % (s->bonus.on ? GUNGFLY_BONUS_SINK_EVERY : GUNGFLY_SINK_EVERY) == 0) l->depth++;
        if (!lily_carries(l)) l->depth = LILY_DEPTH; /* it gives way */
    } else if (!on && l->depth > 0 && s->tick % GUNGFLY_RISE_EVERY == 0) {
        l->depth--;
    }
}

/* The pads move with the beat, and carry whoever stands on them. */
void lilies_step(game_state *s)
{
    int i, k;
    for (i = 0; i < s->lily_count; i++) {
        lily_t *l = &s->lilies[i];
        int32_t was = l->depth;
        if (l->beat == LILY_MIST || l->beat == LILY_HOLE) continue; /* the mist neither sinks nor follows the beat */
        if (l->beat == LILY_SOFT) {
            moss_mat_step(s, l);
            if (l->depth == was || was > GUNGFLY_HOLD_DEPTH) continue;
            for (k = 0; k < s->player_count; k++) {
                body_t *b = &s->players[k].b;
                if (b->ground && over_lily(l, b->x) && fx_abs(b->y - FX(s->ground_y + WATER_BELOW + was)) < FX_ONE)
                    b->y += FX(l->depth - was);
            }
            continue;
        }
        l->depth = lily_depth(s->tick * lily_tempo(s, l), l->beat);
        if (s->encounter) {
            /* only while Näcken plays: in the silence they come up and stay; the pad that went out
               to him carries its rider all the way home before it goes under */
            int32_t want = nack_pads_sink(s) && !(i == s->nack.pad && l->x != s->nack.pad_home) ? l->depth : 0;
            l->depth = want > was + LILY_FOLLOW ? was + LILY_FOLLOW : want < was - LILY_FOLLOW ? was - LILY_FOLLOW : want;
        }
        if (l->depth == was || was > LILY_SOLID_DEPTH) continue;
        for (k = 0; k < s->player_count; k++) {
            body_t *b = &s->players[k].b;
            if (b->ground && over_lily(l, b->x) && fx_abs(b->y - FX(s->ground_y + WATER_BELOW + was)) < FX_ONE)
                b->y += FX(l->depth - was);
        }
    }
}

/* move: -1, 0 or 1. Running starts when a direction has been held for RUN_HOLD_MS. */
/* Where the ground carries a body at its x: over water only one that wades (Mosslurven, and
   Lasse with Majken on his shoulders), and nobody else (a very low floor). */
static fx floor_at(const game_state *s, const body_t *b)
{
    /* a pit has no ground, but Mosslurven leaps them (moss_step) and never falls in */
    if (b->type != CHAR_MOSS && pit_at(s, b->x) >= 0) return FX(30000);
    if (over_water(s, b->x) < 0) return FX(s->ground_y);
    /* a hölje has no bottom: nobody wades there but Mosslurven */
    if (b->type != CHAR_MOSS && water_holje(s, over_water(s, b->x))) return FX(30000);
    return b->wade ? FX(s->ground_y + WATER_BELOW + b->wade) : FX(30000);
}

int body_wading(const game_state *s, const body_t *b)
{
    int w = over_water(s, b->x);
    return b->wade && w >= 0 && (b->type == CHAR_MOSS || !water_holje(s, w));
}

int body_step(game_state *s, body_t *b, int move, int want_jump)
{
    const char_tuning *t = body_tuning(b);
    fx old_y, old_x, ground;
    int landed = 0, i, jumped = 0;
    /* Lasse and Majken may jump a moment after walking off an edge (coyote time) */
    int forgiving = b->type != CHAR_MOSS, was_ground = b->ground;

    b->landed = 0;
    b->spring = 0;
    if (move != 0) {
        fx target;
        b->hold++;
        b->dir = move;
        target = (b->hold * STEP_MS > RUN_HOLD_MS) ? t->run_max : t->walk_max;
        if (!(b->coast && !b->ground)) b->vx = fx_approach(b->vx, target * move, b->ground ? ACCEL_GROUND : ACCEL_AIR);
    } else if (b->coast && !b->ground) {
        b->hold = 0;
    } else {
        b->hold = 0;
        b->vx = fx_approach(b->vx, 0, b->ground ? DECEL_GROUND : DECEL_AIR);
    }

    if (want_jump && (b->ground || (forgiving && b->coyote > 0))) {
        b->vy = -t->jump;
        b->ground = 0;
        b->coyote = 0;
        jumped = 1;
        game_emit(s, EV_SOUND, SFX_JUMP, b->type, b->x, b->y);
    }

    if (b->glide && !b->ground) {
        /* under the seed: an updraft lifts, otherwise a slow fall; going up from a jump it
           only starts once the jump has turned */
        int w = in_wind(s, b), heavy = b->glide > 1;
        if (w >= 0) {
            fx lift = VEL(s->winds[w].lift);
            b->vy = fx_approach(b->vy, heavy ? -lift / 2 : -lift, WIND_ACC);
        } else if (b->vy >= 0) {
            b->vy += GLIDE_GRAVITY;
            if (b->vy > (heavy ? GLIDE_FALL_CARRY : GLIDE_FALL)) b->vy = heavy ? GLIDE_FALL_CARRY : GLIDE_FALL;
        } else {
            b->vy += GRAVITY;
        }
        b->vx = fx_clamp(b->vx, -GLIDE_SPEED, GLIDE_SPEED);
    } else {
        b->vy += GRAVITY;
    }
    old_y = b->y;
    old_x = b->x;
    b->x += b->vx;
    b->y += b->vy;
    if (s->bonus.on) b->x = game_wrap(s, b->x); /* the picture loops */
    else b->x = fx_clamp(b->x, FX(LEFT_LIMIT), FX(s->level_length + PLAYER_RIGHT_SLACK));
    /* down in a pit, its walls hold one in: nobody climbs out of it sideways */
    if (s->pit_count && b->type != CHAR_MOSS && b->y > FX(s->ground_y + 2)) {
        int w = pit_at(s, old_x);
        if (w >= 0) {
            fx lo = FX(s->pit_x0[w] + PIT_LIP) + 1, hi = FX(s->pit_x1[w] - PIT_LIP) - 1;
            if (b->x < lo || b->x > hi) {
                b->x = fx_clamp(b->x, lo, hi);
                b->vx = 0;
            }
        }
    }
    ground = floor_at(s, b);

    /* A shelf of rock is a roof: a head going up into it from below stops there. */
    if (b->vy < 0) {
        for (i = 0; i < s->shelf_count; i++) {
            const shelf_t *sh = &s->shelves[i];
            fx under = FX(sh->y + sh->h + SHELF_HEAD);
            if (b->x > FX(sh->x) && b->x < FX(sh->x + sh->w) && old_y >= under && b->y < under) {
                b->y = under;
                b->vy = 0;
            }
        }
        if (s->nest_count) nests_bump(s, b, old_y); /* a nest box is a roof too, and a head shakes it */
    }

    /* Logs only carry from above: land if we were above the top last step and are at or below it now. */
    if (b->vy >= 0) {
        /* the ground carries everywhere but over water, where only Mosslurven wades (and he
           steps up on the bank again) */
        if (b->y >= ground) {
            b->y = ground;
            landed = 1;
        }
        for (i = 0; i < s->lily_count; i++) {
            const lily_t *l = &s->lilies[i];
            fx top = lily_top(s, l);
            if (lily_carries(l) && over_lily(l, b->x) && old_y <= top + FX_ONE && b->y >= top) {
                b->y = top;
                landed = 1;
            }
        }
        for (i = 0; i < s->platform_count; i++) {
            const platform_t *p = &s->platforms[i];
            if (over_platform(p, b->x) && old_y <= FX(p->y + 1) && b->y >= FX(p->y)) {
                b->y = FX(p->y);
                landed = 1;
            }
        }
        if (s->stone_count) {
            fx top = stone_landing(s, 0, b, b->x, old_y, b->y);
            if (top) {
                b->y = top;
                landed = 1;
            }
        }
        if (s->mush_count && b->type != CHAR_MOSS) {
            /* a fly agaric's cap: players_step throws the one who lands on it up */
            int which = -1;
            fx top = mush_landing(s, b->x, old_y, b->y, &which);
            if (top) {
                b->y = top;
                landed = 1;
                b->spring = which + 1;
            }
        }
    }

    if (landed) {
        if (!b->ground) b->landed = b->vy > 0 ? b->vy : 1;
        b->coast = 0;
        b->vy = 0;
        b->ground = 1;
    } else if (b->ground && b->vy > LEAVE_GROUND_SPEED) {
        b->ground = 0;
    }

    /* Walked off the end of a log, or off the bank, or a pad went under. */
    if (b->ground && b->y < ground && !body_on_platform(s, b))
        b->ground = 0;

    /* Full on the ground. In the air it runs out a step at a time, counted from the first step
       that starts in the air; going up (a jump, a knock, a hop off) leaves none. */
    if (!forgiving) b->coyote = 0;
    else if (b->ground) b->coyote = COYOTE_STEPS;
    else if (b->vy < 0) b->coyote = 0;
    else if (!was_ground && b->coyote > 0) b->coyote--;
    return jumped;
}

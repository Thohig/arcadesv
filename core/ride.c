/*
 * The ride levels (färdbanor): the stream carries both players forward on a raft each, and the
 * picture looks down the stream from behind. Left and right change lane, jump hops, down ducks.
 * A rock or a log is hopped over, a low branch ducked under, and a whirlpool can only be
 * steered around. A crash costs a little of the night and plays a gag, never a dalahäst: the
 * ride can not be lost, only be slow.
 */
#include "game.h"

static const string_id CRASH_TEXT[RIDE_KINDS] = { STR_RIDE_ROCK, STR_RIDE_BRANCH, STR_RIDE_WHIRL, STR_RIDE_LOG, STR_NONE };

fx ride_lane_x(int32_t lane) { return FX((lane - 1) * RIDE_LANE_W); }

void ride_init(game_state *s, const level_t *lv)
{
    int i;
    s->ride = 1;
    s->obstacle_count = lv->obstacle_count > MAX_OBSTACLES ? MAX_OBSTACLES : lv->obstacle_count;
    for (i = 0; i < s->obstacle_count; i++) {
        s->obstacles[i] = lv->obstacles[i];
        s->obstacles[i].gone = 0;
    }
    for (i = 0; i < NUM_PLAYERS; i++) {
        raft_t *r = &s->rafts[i];
        r->lane = i == PLAYER_LASSE ? 0 : 2;
        r->lx = ride_lane_x(r->lane);
    }
    s->ride_moss_lane = 1;
}

static int pressed(input_t in, int32_t prev, int bit) { return (in & bit) && !(prev & bit); }

/* Whether the thing hits the raft (it is in the raft's lane): what the raft does decides. */
static int in_lane(const raft_t *r, const obstacle_t *o)
{
    return o->type == RIDE_LOG || fx_abs(r->lx - ride_lane_x(o->lane)) < FX(RIDE_HIT_HALF);
}

static void crash(game_state *s, int k, int type)
{
    raft_t *r = &s->rafts[k];
    fx x = r->lx, y = FX(0);
    r->crash = RIDE_CRASH_TICKS;
    r->crash_type = type;
    r->crashes++;
    r->duck = 0;
    if (r->h > 0 && type != RIDE_BRANCH) r->h = 0;
    r->vh = type == RIDE_LOG || type == RIDE_ROCK ? RIDE_HOP / 2 : 0;
    s->night += NIGHT_OF(s, RIDE_CRASH_NIGHT);
    if (s->night > s->night_full) s->night = s->night_full;
    game_emit(s, EV_TEXT, CRASH_TEXT[type], k, x, y);
    game_emit(s, EV_SOUND, type == RIDE_WHIRL ? SFX_SPLASH : SFX_HURT, k, x, y);
    game_emit(s, EV_SHAKE, 4, k, x, y);
}

static void raft_step(game_state *s, int k, input_t in)
{
    raft_t *r = &s->rafts[k];
    player_t *p = &s->players[k];
    fx target;
    if (r->crash > 0) {
        r->crash--;
    } else {
        if (pressed(in, p->prev_input, IN_LEFT) && r->lane > 0) r->lane--;
        if (pressed(in, p->prev_input, IN_RIGHT) && r->lane < RIDE_LANES - 1) r->lane++;
        r->duck = (in & IN_DOWN) && r->h == 0;
        if (pressed(in, p->prev_input, IN_JUMP) && r->h == 0 && !r->duck) {
            r->vh = RIDE_HOP;
            game_emit(s, EV_SOUND, SFX_JUMP, k, r->lx, 0);
        }
    }
    p->prev_input = in;
    target = ride_lane_x(r->lane);
    if (r->lx < target) r->lx = fx_min(r->lx + RIDE_STEER, target);
    else if (r->lx > target) r->lx = fx_max(r->lx - RIDE_STEER, target);
    if (r->h > 0 || r->vh > 0) {
        r->h += r->vh;
        r->vh -= RIDE_GRAVITY;
        if (r->h <= 0) {
            r->h = 0;
            r->vh = 0;
        }
    }
}

/* What the stream brings past the rafts between z0 and z1 this step. */
static void meet(game_state *s, fx z0, fx z1)
{
    int i, k;
    for (i = 0; i < s->obstacle_count; i++) {
        obstacle_t *o = &s->obstacles[i];
        fx oz = FX(o->z);
        int whirl = o->type == RIDE_WHIRL && z1 > oz && z0 < oz + FX(RIDE_WHIRL_LEN);
        if (o->gone || (!whirl && !(z0 < oz && z1 >= oz))) continue;
        for (k = 0; k < NUM_PLAYERS; k++) {
            raft_t *r = &s->rafts[k];
            if (!in_lane(r, o)) continue;
            if (o->type == RIDE_BELL) {
                o->gone = 1;
                r->bells++;
                s->sounds_found++;
                game_emit(s, EV_TEXT, STR_SOUND_FOUND, k, r->lx, 0);
                game_emit(s, EV_SOUND, SFX_SOUND_FOUND, k, r->lx, 0);
                break;
            }
            if (r->crash > 0) continue; /* still spinning from the last one */
            if (o->type == RIDE_ROCK || o->type == RIDE_LOG) {
                if (r->h < FX(RIDE_CLEAR)) crash(s, k, o->type);
            } else if (o->type == RIDE_BRANCH) {
                if (!r->duck) crash(s, k, o->type);
            } else if (o->type == RIDE_WHIRL) {
                if (r->h == 0) crash(s, k, o->type);
            }
        }
    }
}

void ride_step(game_state *s, const input_t in[NUM_PLAYERS])
{
    fx z0 = s->ride_z;
    int k;
    for (k = 0; k < NUM_PLAYERS; k++) raft_step(s, k, in[k]);
    if (s->ride_z < FX(s->level_length)) {
        s->ride_z += RIDE_SPEED;
        meet(s, z0, s->ride_z);
        if (s->ride_z >= FX(s->level_length)) game_emit(s, EV_TEXT, STR_RIDE_END, 0, 0, 0);
    } else if (!s->cleared && ++s->ride_end >= RIDE_END_TICKS) {
        s->cleared = 1;
        game_emit(s, EV_CLEAR, 0, 0, 0, 0);
    }

    /* Mosslurven on his leaf ahead, drifting from lane to lane now and then */
    if (rng_chance(&s->rng, 1, 90)) s->ride_moss_lane = rng_range(&s->rng, 0, RIDE_LANES);
    {
        fx t = ride_lane_x(s->ride_moss_lane);
        if (s->ride_moss_lx < t) s->ride_moss_lx = fx_min(s->ride_moss_lx + RIDE_STEER / 3, t);
        else if (s->ride_moss_lx > t) s->ride_moss_lx = fx_max(s->ride_moss_lx - RIDE_STEER / 3, t);
    }
}

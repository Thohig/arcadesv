/*
 * The ride levels (färdbanor): the stream carries both players forward on a raft each, and the
 * picture looks down the stream from behind. Left and right change lane, jump hops, down ducks.
 * A rock or a log is hopped over, a low branch ducked under, and a whirlpool can only be
 * steered around. A crash costs a little of the night, plays a gag, and costs the one whose
 * task it was a dalahäst, but never the last: the ride can not be lost, only be slow and dear.
 *
 * The mine cart (VEHICLE_CART, Berget 5-3) is one vehicle for both, on three tracks. It changes
 * track only at a switch, and Majken sets the switches: at each the cart takes the main track in
 * the middle, or a side track: left and right move her pick one step, and each switch sets it
 * back to the main track (Lasse's left and right do nothing). A track may end in fallen stone, so
 * the choice matters, and the stolen sounds hang on the side tracks. Lasse is tall: a low beam
 * hits him unless he ducks, while Majken goes free. A gap in the rails is cleared only if both
 * hop. A vittra on the rails is scared off by the key or a cone thrown ahead; otherwise the cart
 * runs into it. A crash stops the cart for both, and on a side track it jumps the rails onto the
 * main track: the sound further along that side track is lost.
 *
 * On every ride something comes from above now and then (RIDE_DROP): a branch over the
 * barrow, a dragonfly over the stream, a bat in the mine. Majken shoots it away if she is in
 * time (attack, anywhere ahead within CART_SHOOT); otherwise whoever is in its lane is hit.
 *
 * And someone follows (ride_chase): a fox by the barrow, a näck under the stream, a vittra on a
 * track of its own in the mine. Every crash brings it nearer, and it falls behind again slowly.
 * When it is upon them it takes one of the sounds found on this ride, and falls back.
 */
#include "game.h"

static const string_id CRASH_TEXT[RIDE_KINDS] = { STR_RIDE_ROCK, STR_RIDE_BRANCH, STR_RIDE_WHIRL, STR_RIDE_LOG, STR_NONE,
                                                  STR_NONE, STR_CART_BEAM, STR_CART_GAP, STR_CART_VITTRA,
                                                  STR_BARROW_FENCE, STR_BARROW_HEN, STR_BARROW_LINE, STR_DROP_HIT };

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
    s->ride_cart = lv->vehicle == VEHICLE_CART || lv->vehicle == VEHICLE_BARROW;
    s->ride_barrow = lv->vehicle == VEHICLE_BARROW;
    for (i = 0; i < NUM_PLAYERS; i++) {
        raft_t *r = &s->rafts[i];
        r->lane = s->ride_cart ? 1 : i == PLAYER_LASSE ? 0 : 2; /* both in the cart, on the middle track */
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

static void crash(game_state *s, int k, int type, int quiet);

/* A crash brings the one behind nearer; upon them, it takes a sound found on this ride. */
static void chase_nearer(game_state *s, int k)
{
    int was = s->ride_chase, i;
    fx x = s->rafts[k].lx;
    s->ride_chase += RIDE_CHASE_CRASH;
    if (s->ride_chase >= RIDE_CHASE_FULL) {
        int from = -1;
        for (i = 0; i < NUM_PLAYERS; i++)
            if (s->rafts[i].bells > 0 && (from < 0 || s->rafts[i].bells > s->rafts[from].bells)) from = i;
        if (from >= 0) {
            s->rafts[from].bells--;
            if (s->sounds_found > 0) s->sounds_found--;
            game_emit(s, EV_TEXT, STR_CHASE_GRAB, from, x, 0);
            game_emit(s, EV_SOUND, SFX_ALMOST, from, x, 0);
        } else {
            game_emit(s, EV_TEXT, STR_CHASE_NIP, k, x, 0);
        }
        s->ride_chase = RIDE_CHASE_FULL / 4;
    } else if (was < RIDE_CHASE_FULL / 2 && s->ride_chase >= RIDE_CHASE_FULL / 2) {
        game_emit(s, EV_TEXT, s->ride_barrow ? STR_CHASE_NEAR_FOX : s->ride_cart ? STR_CHASE_NEAR_VITTRA : STR_CHASE_NEAR_NACK, k, x, 0);
    }
}

/* A crash costs a dalahäst, never the last one. */
static void lose_horse(game_state *s, int k)
{
    player_t *p = &s->players[k];
    if (p->horses > 1) p->horses--;
}

/* The cart: a crash stops it for both, and costs the night once and a dalahäst of the one
   whose task it was (who: Lasse steers, hops and ducks the beams; Majken ducks the lines). */
static void cart_crash(game_state *s, int type, int who)
{
    int k;
    if (s->rafts[0].crash > 0) return; /* still stopped from the last one */
    crash(s, PLAYER_LASSE, type, 0);
    crash(s, PLAYER_MAJKEN, type, 1); /* quiet: the night and the gag only once */
    lose_horse(s, who);
    chase_nearer(s, who);
    for (k = 0; k < NUM_PLAYERS; k++) {
        s->rafts[k].crash_type = type;
        if (!s->ride_barrow) s->rafts[k].lane = 1; /* a side track is only half laid: a crash there ends on the main track */
    }
}

static void crash(game_state *s, int k, int type, int quiet)
{
    raft_t *r = &s->rafts[k];
    fx x = r->lx, y = FX(0);
    r->crash = RIDE_CRASH_TICKS;
    r->crash_type = type;
    r->crashes++;
    r->duck = 0;
    if (r->h > 0 && type != RIDE_BRANCH) r->h = 0;
    r->vh = type == RIDE_LOG || type == RIDE_ROCK ? RIDE_HOP / 2 : 0;
    if (quiet) return;
    s->night += NIGHT_OF(s, RIDE_CRASH_NIGHT);
    if (s->night > s->night_full) s->night = s->night_full;
    game_emit(s, EV_TEXT, s->ride_cart && type == RIDE_ROCK ? STR_CART_RAS : CRASH_TEXT[type], k, x, y);
    game_emit(s, EV_SOUND, type == RIDE_WHIRL ? SFX_SPLASH : SFX_HURT, k, x, y);
    game_emit(s, EV_SHAKE, 4, k, x, y);
    if (!s->ride_cart) { /* (the cart's: cart_crash, by whose task it was) */
        lose_horse(s, k);
        chase_nearer(s, k); /* after the gag, so its text is the one seen */
    }
}

/* Majken's shot at the nearest thing from above ahead, in any lane: 1 if one was hit. */
static int shoot_drop(game_state *s, int k)
{
    int i;
    for (i = 0; i < s->obstacle_count; i++) {
        obstacle_t *o = &s->obstacles[i];
        fx d = FX(o->z) - s->ride_z;
        if (o->type != RIDE_DROP || o->gone || d < 0 || d > FX(CART_SHOOT)) continue;
        o->gone = 1;
        game_emit(s, EV_SOUND, SFX_SHOOT, k, s->rafts[k].lx, 0);
        game_emit(s, EV_TEXT, STR_DROP_SHOT, k, ride_lane_x(o->lane), 0);
        game_emit(s, EV_SOUND, SFX_SCARE, k, ride_lane_x(o->lane), 0);
        return 1;
    }
    return 0;
}

static void raft_step(game_state *s, int k, input_t in)
{
    raft_t *r = &s->rafts[k];
    player_t *p = &s->players[k];
    fx target;
    if (r->crash > 0) {
        r->crash--;
    } else if (s->ride_cart) {
        if (s->ride_barrow) {
            /* the wheelbarrow: Lasse steers it from lane to lane, and his hop lifts it with
               Majken in it; she only ducks (and shoots) */
            int i, lane = s->rafts[0].lane;
            if (k == PLAYER_LASSE && pressed(in, p->prev_input, IN_LEFT) && lane > 0) lane--;
            if (k == PLAYER_LASSE && pressed(in, p->prev_input, IN_RIGHT) && lane < RIDE_LANES - 1) lane++;
            for (i = 0; i < NUM_PLAYERS; i++) s->rafts[i].lane = lane;
            r->duck = (in & IN_DOWN) && r->h == 0;
            if (k == PLAYER_LASSE && pressed(in, p->prev_input, IN_JUMP) && r->h == 0 && !r->duck) {
                for (i = 0; i < NUM_PLAYERS; i++) s->rafts[i].vh = RIDE_HOP;
                game_emit(s, EV_SOUND, SFX_JUMP, k, r->lx, 0);
            }
        } else {
            /* Majken sets the next switch; anyone throws ahead at a vittra on the rails */
            if (k == PLAYER_MAJKEN && pressed(in, p->prev_input, IN_LEFT) && s->cart_choice > -1) s->cart_choice--;
            if (k == PLAYER_MAJKEN && pressed(in, p->prev_input, IN_RIGHT) && s->cart_choice < 1) s->cart_choice++;
            r->duck = (in & IN_DOWN) && r->h == 0;
            if (pressed(in, p->prev_input, IN_JUMP) && r->h == 0 && !r->duck) {
                r->vh = RIDE_HOP;
                game_emit(s, EV_SOUND, SFX_JUMP, k, r->lx, 0);
            }
        }
        if (pressed(in, p->prev_input, IN_ATTACK) && !(k == PLAYER_MAJKEN && shoot_drop(s, k))) {
            int i;
            game_emit(s, EV_SOUND, k == PLAYER_LASSE ? SFX_THROW : SFX_SHOOT, k, r->lx, 0);
            for (i = 0; i < s->obstacle_count; i++) {
                obstacle_t *o = &s->obstacles[i];
                fx d = FX(o->z) - s->ride_z;
                if ((o->type != RIDE_VITTRA && o->type != RIDE_HEN) || o->gone || o->lane != r->lane || d < 0 || d > FX(CART_SHOOT)) continue;
                o->gone = 1;
                game_emit(s, EV_TEXT, o->type == RIDE_HEN ? STR_BARROW_SCARED : STR_CART_SCARED, k, ride_lane_x(o->lane), 0);
                game_emit(s, EV_SOUND, SFX_SCARE, k, ride_lane_x(o->lane), 0);
                break;
            }
        }
    } else {
        if (k == PLAYER_MAJKEN && pressed(in, p->prev_input, IN_ATTACK) && !shoot_drop(s, k))
            game_emit(s, EV_SOUND, SFX_SHOOT, k, r->lx, 0);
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
            if (s->ride_cart && k == PLAYER_LASSE) game_emit(s, EV_SOUND, SFX_RAIL, k, r->lx, 0);
        }
    }
}

/* What the tunnel brings past the cart between z0 and z1 this step. */
static void cart_meet(game_state *s, fx z0, fx z1)
{
    int i, k, lane = s->rafts[0].lane;
    for (i = 0; i < s->obstacle_count; i++) {
        obstacle_t *o = &s->obstacles[i];
        fx oz = FX(o->z);
        if (o->gone || !(z0 < oz && z1 >= oz)) continue;
        if (o->type == RIDE_SWITCH) {
            /* the track Majken chose: the main track in the middle, or a side track */
            int to = 1 + s->cart_choice;
            if (to != lane) {
                game_emit(s, EV_TEXT, STR_CART_SWITCH, PLAYER_MAJKEN, ride_lane_x(to), 0);
                game_emit(s, EV_SOUND, SFX_SWITCH, PLAYER_MAJKEN, ride_lane_x(to), 0);
            }
            for (k = 0; k < NUM_PLAYERS; k++) s->rafts[k].lane = to;
            lane = to;
            s->cart_choice = 0;
            continue;
        }
        if (o->type != RIDE_BEAM && o->type != RIDE_LINE && o->lane != lane) continue; /* a beam goes over the whole tunnel */
        if (o->type == RIDE_BELL) {
            o->gone = 1;
            s->rafts[PLAYER_MAJKEN].bells++;
            s->sounds_found++;
            game_emit(s, EV_TEXT, STR_SOUND_FOUND, PLAYER_MAJKEN, ride_lane_x(lane), 0);
            game_emit(s, EV_SOUND, SFX_SOUND_FOUND, PLAYER_MAJKEN, ride_lane_x(lane), 0);
        } else if (o->type == RIDE_ROCK) { /* fallen stone: Majken chose the track */
            cart_crash(s, o->type, s->ride_barrow ? PLAYER_LASSE : PLAYER_MAJKEN);
        } else if (o->type == RIDE_VITTRA) {
            cart_crash(s, o->type, PLAYER_LASSE);
        } else if (o->type == RIDE_BEAM) {
            if (!s->rafts[PLAYER_LASSE].duck) cart_crash(s, o->type, PLAYER_LASSE);
        } else if (o->type == RIDE_GAP) {
            if (s->rafts[0].h < FX(RIDE_CLEAR) || s->rafts[1].h < FX(RIDE_CLEAR))
                cart_crash(s, o->type, s->rafts[PLAYER_LASSE].h < FX(RIDE_CLEAR) ? PLAYER_LASSE : PLAYER_MAJKEN);
        } else if (o->type == RIDE_FENCE) { /* Lasse lifts the barrow over it */
            if (s->rafts[PLAYER_LASSE].h < FX(RIDE_CLEAR)) cart_crash(s, o->type, PLAYER_LASSE);
        } else if (o->type == RIDE_HEN) {
            cart_crash(s, o->type, PLAYER_LASSE);
        } else if (o->type == RIDE_LINE) { /* Majken sits high in the barrow: she ducks */
            if (!s->rafts[PLAYER_MAJKEN].duck) cart_crash(s, o->type, PLAYER_MAJKEN);
        } else if (o->type == RIDE_DROP) { /* she did not shoot it in time */
            cart_crash(s, o->type, PLAYER_MAJKEN);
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
                if (r->h < FX(RIDE_CLEAR)) crash(s, k, o->type, 0);
            } else if (o->type == RIDE_BRANCH) {
                if (!r->duck) crash(s, k, o->type, 0);
            } else if (o->type == RIDE_WHIRL) {
                if (r->h == 0) crash(s, k, o->type, 0);
            } else if (o->type == RIDE_DROP) {
                crash(s, k, o->type, 0); /* neither a hop nor a duck: only another lane, or her shot */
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
        /* a crashed cart stands still until it is set going again */
        if (!s->ride_cart || s->rafts[0].crash <= 0) s->ride_z += RIDE_SPEED;
        if (s->ride_cart) cart_meet(s, z0, s->ride_z);
        else meet(s, z0, s->ride_z);
        if (s->ride_z >= FX(s->level_length)) game_emit(s, EV_TEXT, STR_RIDE_END, 0, 0, 0);
    } else if (!s->cleared && ++s->ride_end >= RIDE_END_TICKS) {
        s->cleared = 1;
        game_emit(s, EV_CLEAR, 0, 0, 0, 0);
    }

    if (s->ride_chase > 0 && !s->cleared) s->ride_chase -= RIDE_CHASE_EASE;

    /* Mosslurven on his leaf ahead, drifting from lane to lane now and then */
    if (rng_chance(&s->rng, 1, 90)) s->ride_moss_lane = rng_range(&s->rng, 0, RIDE_LANES);
    {
        fx t = ride_lane_x(s->ride_moss_lane);
        if (s->ride_moss_lx < t) s->ride_moss_lx = fx_min(s->ride_moss_lx + RIDE_STEER / 3, t);
        else if (s->ride_moss_lx > t) s->ride_moss_lx = fx_max(s->ride_moss_lx - RIDE_STEER / 3, t);
    }
}

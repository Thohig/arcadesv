/*
 * The helper: Mosslurven's tit takes pity on the players. When they have not got on for
 * HELP_AFTER (the lead has not passed its furthest point by HELP_GOT_ON, and in a meeting nobody
 * has hit), it flies from his head (from the picture's edge when he is out of sight), sits on
 * what holds them up (a gate, a stone, or above the lead) and the HUD shows its tip. After HELP_SHOW_AFTER it flies to the spot that solves it (the
 * plate that opens the gate, the crack's foot, the stone) and chirps there. As soon as they get
 * on it flies back to him.
 *
 * It is part of the game state and stepped alike in every version, so lockstep and cross play
 * do not care whether a player has turned it off: that shell only does not draw it, show its
 * tip or play its chirps (their arg is HELP_PIP).
 */
#include "game.h"

static int lead_of(const game_state *s) { return player_front(s); }

static int32_t meeting_hits(const game_state *s)
{
    return s->nack.hits + s->rade.hits + s->ring.hits + s->troll.hits + s->kulle.hits;
}

static int in_meeting(const game_state *s)
{
    return s->encounter || s->rade.meet || s->ring.meet || s->troll.on || s->kulle.on;
}

/* no help here: the rides, the chases, bonus levels, dreams and the catch at the end move on by themselves */
static int no_help(const game_state *s)
{
    return s->ride || s->bonus.on || s->dream || s->chase.on || s->dawn || s->cleared || s->moss.ending ||
           (s->kulle.on && s->kulle.phase >= KULLE_SIT);
}

/* what holds them up, and where to perch and to show */
static void pick(game_state *s)
{
    helper_t *h = &s->helper;
    const player_t *lp = &s->players[lead_of(s)];
    fx lead = lp->b.x;
    int i, best = -1;
    fx best_d = 0;
    h->spot_x = h->spot_y = 0;
    h->perch_x = lead + FX(60);
    h->perch_y = lp->b.y - FX(170);
    if (in_meeting(s)) { /* the meeting's own tip, said again */
        h->tip = s->encounter ? STR_NACK_TIP : s->rade.meet ? STR_RADE_MEET_TIP : s->ring.meet ? STR_RING_TIP
               : s->troll.on ? STR_TROLL_TIP : STR_KULLE_TIP;
        return;
    }
    /* the nearest closed gate ahead (or just behind) */
    for (i = 0; i < s->gate_count; i++) {
        const gate_t *gt = &s->gates[i];
        fx d = FX(gt->x) - lead;
        if (!gate_closed(s, i) || d < FX(-120) || d > FX(HELP_LOOK)) continue;
        if (gt->bottom && lp->b.y > FX(gt->bottom) + FX(1)) continue; /* up on the shelf, and they are below */
        if (!gt->bottom && s->shelf_count && lp->b.y < FX(s->shelves[0].y) + FX(1) &&
            gt->x > s->shelves[0].x && gt->x < s->shelves[0].x + s->shelves[0].w)
            continue; /* down under the shelf, and the lead is up on it */
        if (best < 0 || fx_abs(d) < best_d) { best = i; best_d = fx_abs(d); }
    }
    if (best >= 0) {
        const gate_t *gt = &s->gates[best];
        h->perch_x = FX(gt->x);
        h->perch_y = FX(gt->top);
        if (gt->crack || gt->fence) {
            h->tip = gt->fence ? STR_FENCE_TIP : STR_CRACK_TIP;
            h->spot_x = FX(gt->x);
            h->spot_y = FX(gt->bottom ? gt->bottom : s->ground_y) - FX(10);
        } else if (gt->plate >= 0 && gt->plate < s->plate_count) {
            const plate_t *pl = &s->plates[gt->plate];
            h->tip = pl->chime ? STR_CHIME_TIP : pl->latch && pl->y < s->ground_y ? STR_TOWER_TIP : STR_HELP_PLATE;
            h->spot_x = FX((pl->x0 + pl->x1) / 2);
            h->spot_y = FX(pl->y);
        } else {
            h->tip = STR_HELP_HIGH;
        }
        return;
    }
    if (s->shelf_count && lead > FX(s->shelves[0].x - 300) && lead < FX(s->shelves[0].x + s->shelves[0].w)) {
        h->tip = STR_SPLIT_TIP;
        return;
    }
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        if (st->holder < 0 && fx_abs(st->x - lead) < FX(HELP_LOOK)) {
            h->tip = STR_STONE_TIP;
            h->perch_x = st->x;
            h->perch_y = st->y - FX(STONE_H);
            h->spot_x = st->x;
            h->spot_y = st->y - FX(STONE_H);
            return;
        }
    }
    /* a hölje with no bridge (the brave setting, docs/planer/PLAN_DROMBRON.md): only the dream gets them over */
    for (i = 0; i < s->water_count; i++) {
        const water_t *w = &s->waters[i];
        int k, marked = 0;
        if (lead < FX(w->x0 - HELP_LOOK) || lead > FX(w->x1)) continue;
        for (k = 0; k < s->lily_count; k++)
            if (s->lilies[k].beat == LILY_HOLE && s->lilies[k].x >= w->x0 && s->lilies[k].x < w->x1) marked = 1;
        if (!marked) continue;
        h->tip = STR_HOLJE_TIP;
        h->perch_x = FX((w->x0 + w->x1) / 2);
        h->perch_y = FX(s->ground_y - 120);
        return;
    }
    h->tip = STR_HELP_STUCK;
}

/* Where it comes from and goes back to: his head while he is in the picture, else the picture's
   edge on his side (in a meeting he is parked far off, and far ahead he is out of sight). */
static fx home_x(const game_state *s)
{
    fx lo = s->camera_x, hi = s->camera_x;
    int k;
    for (k = 0; k < s->player_count; k++) { /* a picture each (split): out of sight in all of them */
        fx v = game_view_target(s, k);
        if (v < lo) lo = v;
        if (v > hi) hi = v;
    }
    return fx_clamp(s->moss.b.x, lo - FX(HELP_EDGE), hi + FX(VIEW_W + HELP_EDGE));
}

static int fly_to(helper_t *h, fx tx, fx ty)
{
    fx dx = tx - h->x, dy = ty - h->y;
    fx d = fx_abs(dx) > fx_abs(dy) ? fx_abs(dx) + fx_abs(dy) / 2 : fx_abs(dy) + fx_abs(dx) / 2;
    if (d <= HELP_FLY) {
        h->x = tx;
        h->y = ty;
        return 1;
    }
    h->x += (fx)((int64_t)dx * HELP_FLY / d);
    h->y += (fx)((int64_t)dy * HELP_FLY / d);
    if (dx) h->dir = dx > 0 ? 1 : -1;
    return 0;
}

static void set_phase(helper_t *h, int32_t phase)
{
    h->phase = phase;
    h->t = 0;
}

void helper_step(game_state *s)
{
    helper_t *h = &s->helper;
    fx lead = s->players[lead_of(s)].b.x;
    int32_t hits = meeting_hits(s);
    int got_on = 0;
    if (lead > h->best + FX(HELP_GOT_ON) || hits != h->marks) got_on = 1;
    h->marks = hits;
    if (got_on || no_help(s)) {
        h->still = 0;
        h->best = lead;
    } else {
        h->still++;
    }
    h->t++;
    switch (h->phase) {
    case HELP_AWAY:
        if (h->still >= (s->easy ? EASY_HELP_AFTER : HELP_AFTER)) {
            pick(s);
            h->x = home_x(s);
            h->y = s->moss.b.y - FX(115);
            h->dir = h->perch_x < h->x ? -1 : 1;
            set_phase(h, HELP_IN);
        }
        break;
    case HELP_IN:
        if (fly_to(h, h->perch_x, h->perch_y)) {
            set_phase(h, HELP_TIP);
            h->dir = lead < h->x ? -1 : 1;
            game_emit(s, EV_SOUND, SFX_PIP, HELP_PIP, h->x, h->y);
        }
        break;
    case HELP_TIP:
        if (h->still >= (s->easy ? EASY_HELP_SHOW_AFTER : HELP_SHOW_AFTER) && h->spot_x) {
            set_phase(h, HELP_SHOW);
        }
        break;
    case HELP_SHOW:
        if (fly_to(h, h->spot_x, h->spot_y) && h->t % HELP_PIP_EVERY == 0)
            game_emit(s, EV_SOUND, SFX_PIP, HELP_PIP, h->x, h->y);
        break;
    case HELP_OUT:
        if (fly_to(h, home_x(s), s->moss.b.y - FX(115)) || h->t > TICKS(4000)) set_phase(h, HELP_AWAY);
        break;
    }
    if ((h->phase == HELP_IN || h->phase == HELP_TIP || h->phase == HELP_SHOW) && h->still == 0) {
        set_phase(h, HELP_OUT); /* they got on: back to his head */
    }
}

string_id helper_tip(const game_state *s)
{
    const helper_t *h = &s->helper;
    if (h->phase == HELP_TIP) return (string_id)h->tip;
    if (h->phase == HELP_SHOW) return h->x == h->spot_x && h->y == h->spot_y && (h->t / TICKS(4000)) % 2 ? STR_HELP_SHOW : (string_id)h->tip;
    return STR_NONE;
}

/*
 * Skogsrået, the forest's woman (Skogen, region 2), and the paths that look right and lead wrong.
 *
 * In 2-1 she waits at the stops of the map's "rade" layer. When the leading player has passed a
 * stop she rises out of the trees behind them and sings, and the player nearest her who has
 * strayed from the other is drawn to her: they walk to her, slowly, and can do nothing else
 * (holding the other way only slows them). The other player frees them by taking their hand;
 * steel or a cone makes her turn, and her back is hollow like a rotten stump: she flees, and
 * drops a flower. Whoever reaches her loses a dalahäst. She gives up after a while and waits
 * at the next stop.
 *
 * The meeting (2-2) is one picture. She looks at the nearest player and draws them, and steel
 * at her front only makes her laugh: one player holds her eyes while the other comes round
 * behind her. Now and then she turns to listen to the forest, her back to the players. Three
 * hits in the back, and she flees for good and drops the cowbell Mosslurven left with her.
 * After the first hit she comes back with a false twin of leaves across the clearing, which always
 * looks the other way: one back is always free to hit, but the twin's is only leaves. It
 * flickers, and its feet do not touch the moss. Hit, it blows apart, and she turns to look at
 * whoever was fooled. Each time she comes back, so does it. With three (docs/planer/PLAN_TRE.md)
 * she sings for two at a time from the first hit, and anyone free may take a drawn one's hand.
 *
 * A wrong path (the map's "paths" layer) is a box: whoever follows it past its right edge with
 * the feet inside it has walked in a ring and is back where it began, on the ground.
 */
#include "game.h"

static const int32_t SPOT[RADE_HITS] = RADE_SPOTS;
static const int32_t LISTEN_EVERY[RADE_HITS] = RADE_LISTEN_EVERY;
static const int32_t LISTEN[RADE_HITS] = RADE_LISTEN_TICKS;
static const int32_t LOOK[RADE_HITS] = RADE_LOOK_TICKS;

#define RADE_ALONE 110 /* she draws only a player at least this far from the other */

int rade_meeting(const game_state *s) { return s->rade.meet; }

void rade_init(game_state *s, const level_t *lv)
{
    rade_t *r = &s->rade;
    int i, n;
    r->victim = r->victim2 = -1;
    r->face = -1;
    n = lv->wrong_count > MAX_WRONG_PATHS ? MAX_WRONG_PATHS : lv->wrong_count;
    s->wrong_count = n;
    for (i = 0; i < n; i++) s->wrongs[i] = lv->wrongs[i];
    if (lv->kind == LEVEL_RADE) {
        r->meet = 1;
        r->phase = RADE_SING;
        r->x = FX(SPOT[0]);
        r->listen_t = LISTEN_EVERY[0];
        /* Mosslurven has slipped past already */
        s->moss.escaped = 1;
        s->moss.b.x = FX(30000 / 2);
        return;
    }
    n = lv->rade_count > MAX_RADE_STOPS ? MAX_RADE_STOPS : lv->rade_count;
    r->count = n;
    for (i = 0; i < n; i++) r->stop_x[i] = lv->rade_x[i];
    r->phase = n ? RADE_AWAY : RADE_GONE;
    r->t = RADE_REST; /* the first stop may come at once */
}

static int present(const game_state *s, int k)
{
    const player_t *p = &s->players[k];
    return !p->resting && !p->bubble && !p->burrow;
}

/* someone drawn to her: either of the two she may draw at once */
static int drawn(const rade_t *r, int k) { return k >= 0 && (r->victim == k || r->victim2 == k); }
static int drawing(const rade_t *r) { return r->victim >= 0 || r->victim2 >= 0; }

/* may she draw player k now */
static int drawable(const game_state *s, int k)
{
    const player_t *p = &s->players[k];
    int j;
    if (!present(s, k) || p->riding || p->horse || s->rade.free_t[k] || drawn(&s->rade, k)) return 0;
    /* together they are safe: she takes one who has strayed from the others. Only one who is
       there counts (with three, a resting one's body is kept just behind its helper) */
    for (j = 0; j < s->player_count; j++)
        if (j != k && present(s, j) && fx_abs(s->players[j].b.x - p->b.x) < FX(RADE_ALONE)) return 0;
    return 1;
}

/* the player nearest her, or -1 */
static int nearest(const game_state *s)
{
    int k, best = -1;
    fx bd = 0;
    for (k = 0; k < s->player_count; k++) {
        fx d = fx_abs(s->players[k].b.x - s->rade.x);
        if (!present(s, k) || s->players[k].riding) continue;
        if (best < 0 || d < bd) {
            best = k;
            bd = d;
        }
    }
    return best;
}

static int side_of(const game_state *s, fx x) { return x < s->rade.x ? -1 : 1; }

static void phase(game_state *s, int p)
{
    s->rade.phase = p;
    s->rade.t = 0;
    if (p != RADE_SING) s->rade.victim = s->rade.victim2 = -1;
}

static void say(game_state *s, string_id id) { game_emit(s, EV_TEXT, id, 0, s->rade.x, FX(s->ground_y - 160)); }

int rade_lure(const game_state *s, int idx)
{
    const rade_t *r = &s->rade;
    fx d;
    if (!drawn(r, idx) || r->phase != RADE_SING) return 0;
    d = r->x - s->players[idx].b.x;
    return d > 0 ? 1 : d < 0 ? -1 : 0;
}

/* who takes drawn player v's hand: the other (with three, anyone free near), or -1 */
static int hand_of(const game_state *s, int v)
{
    const player_t *p = &s->players[v];
    int j;
    if (s->player_count <= 2) {
        const player_t *o;
        j = player_nearest(s, v);
        o = &s->players[j];
        return present(s, j) && (o->riding || (fx_abs(o->b.x - p->b.x) < FX(RADE_HAND_DX) && fx_abs(o->b.y - p->b.y) < FX(RADE_HAND_DY))) ? j : -1;
    }
    for (j = 0; j < s->player_count; j++) {
        const player_t *o = &s->players[j];
        if (j == v || !present(s, j) || drawn(&s->rade, j)) continue;
        if ((o->riding && player_carrier(s, j) == v) || (fx_abs(o->b.x - p->b.x) < FX(RADE_HAND_DX) && fx_abs(o->b.y - p->b.y) < FX(RADE_HAND_DY)))
            return j;
    }
    return -1;
}

/* she sings: the one she draws walks to her; the other may take their hand. `slot` is the
   victim she sings for (the trio's meeting has two). */
static void sing_for(game_state *s, int32_t *slot, int32_t other)
{
    rade_t *r = &s->rade;
    int k, v = *slot;
    if (v >= 0) {
        player_t *p = &s->players[v];
        if (!present(s, v) || p->riding || fx_abs(p->b.x - r->x) >= 2 * FX(RADE_REACH)) {
            /* gone, up on the other's shoulders, or carried far from her (by the wind, 2-2) */
            *slot = -1;
        } else if (hand_of(s, v) >= 0) { /* on the shoulders, the hand is held */
            *slot = -1;
            r->free_t[v] = RADE_FREE_TICKS;
            game_emit(s, EV_TEXT, STR_RADE_HAND, 0, p->b.x, p->b.y - FX(110));
        } else if (fx_abs(p->b.x - r->x) < FX(RADE_TOUCH)) {
            /* she has them: a dalahäst, and they are thrown back from her */
            *slot = -1;
            r->free_t[v] = RADE_FREE_TICKS;
            player_hurt(s, v, r->x);
            p->b.vx = side_of(s, p->b.x) * RADE_PUSH;
            say(s, STR_RADE_HAS);
        }
        return;
    }
    for (k = 0; k < s->player_count; k++) {
        const player_t *p = &s->players[k];
        if (!drawable(s, k) || fx_abs(p->b.x - r->x) >= FX(RADE_REACH)) continue;
        if (r->meet && side_of(s, p->b.x) != r->face) continue; /* in the meeting: the one she looks at */
        if (k == other || (v >= 0 && fx_abs(p->b.x - r->x) >= fx_abs(s->players[v].b.x - r->x))) continue;
        v = k;
    }
    if (v < 0) return;
    *slot = v;
    game_emit(s, EV_TEXT, s->players[v].b.type == CHAR_LASSE ? STR_RADE_LURE_LASSE : s->players[v].b.type == CHAR_STINA ? STR_RADE_LURE_STINA : STR_RADE_LURE_MAJKEN, 0, s->players[v].b.x,
              s->players[v].b.y - FX(110));
    game_emit(s, EV_SOUND, SFX_SING, 0, r->x, FX(s->ground_y));
}

static void sing(game_state *s)
{
    rade_t *r = &s->rade;
    sing_for(s, &r->victim, r->victim2);
    /* the trio's meeting, from the first hit: she sings for two at a time */
    if (r->meet && r->hits >= 1 && s->player_count > 2) sing_for(s, &r->victim2, r->victim);
}

static void level_step(game_state *s)
{
    rade_t *r = &s->rade;
    fx lead = s->players[player_front(s)].b.x;
    int n;
    switch (r->phase) {
    case RADE_AWAY:
        if (r->stop >= r->count) {
            phase(s, RADE_GONE);
            break;
        }
        /* a stop the players have run far past is skipped */
        if (lead > FX(r->stop_x[r->stop] + RADE_SHOW + 2 * RADE_REACH)) {
            r->stop++;
            break;
        }
        if (r->t < RADE_REST || lead < FX(r->stop_x[r->stop] + RADE_SHOW)) break;
        r->x = FX(r->stop_x[r->stop]);
        n = nearest(s);
        r->face = n >= 0 ? side_of(s, s->players[n].b.x) : -1;
        phase(s, RADE_RISE);
        say(s, STR_RADE_SING);
        game_emit(s, EV_SOUND, SFX_SING, 0, r->x, FX(s->ground_y));
        break;
    case RADE_RISE:
        if (r->t >= RADE_RISE_TICKS) phase(s, RADE_SING);
        break;
    case RADE_SING:
        if (r->victim >= 0) r->face = side_of(s, s->players[r->victim].b.x);
        else if ((n = nearest(s)) >= 0) r->face = side_of(s, s->players[n].b.x);
        sing(s);
        if (r->t >= RADE_SING_TICKS && !drawing(r)) phase(s, RADE_FLEE); /* she gives up */
        break;
    case RADE_FLEE:
        r->x -= r->face * RADE_FLEE_SPEED; /* away from the players, her back to them */
        if (r->t >= RADE_FLEE_TICKS) {
            r->stop++;
            phase(s, RADE_AWAY);
        }
        break;
    default:
        break;
    }
}

static void meeting_step(game_state *s)
{
    rade_t *r = &s->rade;
    int h = r->hits < RADE_HITS ? r->hits : RADE_HITS - 1, n = nearest(s), k;
    /* the clearing is one picture: nobody walks out of it */
    for (k = 0; k < s->player_count; k++) {
        body_t *b = &s->players[k].b;
        if (b->x > FX(s->level_length - 16)) {
            b->x = FX(s->level_length - 16);
            if (b->vx > 0) b->vx = 0;
        }
    }
    switch (r->phase) {
    case RADE_SING:
        if (--r->listen_t <= 0 && !drawing(r)) {
            /* she turns to listen to the forest: her back to the nearest player */
            r->face = n >= 0 ? -side_of(s, s->players[n].b.x) : -r->face;
            phase(s, RADE_LISTEN);
            say(s, STR_RADE_LISTEN);
            break;
        }
        if (!drawing(r) && n >= 0 && r->t >= LOOK[h] && side_of(s, s->players[n].b.x) != r->face) {
            phase(s, RADE_TURN); /* she turns to look at whoever is nearest */
            break;
        }
        sing(s);
        break;
    case RADE_LISTEN:
        if (r->t >= LISTEN[h]) {
            r->listen_t = LISTEN_EVERY[h];
            phase(s, RADE_TURN);
        }
        break;
    case RADE_TURN:
        if (r->t >= RADE_TURN_TICKS) {
            if (n >= 0) r->face = side_of(s, s->players[n].b.x);
            phase(s, RADE_SING);
        }
        break;
    case RADE_HURT:
        /* into the trees, and out again by the next spot */
        if (r->t < RADE_FLEE_TICKS) r->x -= r->face * RADE_FLEE_SPEED;
        if (r->t >= RADE_HURT_TICKS) {
            r->x = FX(SPOT[h]);
            r->twin_x = FX(s->level_length - SPOT[h]);
            if (!r->twin && r->hits == 1) say(s, STR_RADE_TWIN);
            r->twin = 1;
            r->face = n >= 0 ? side_of(s, s->players[n].b.x) : -1;
            r->listen_t = LISTEN_EVERY[h];
            phase(s, RADE_RISE);
        }
        break;
    case RADE_RISE:
        if (r->t >= RADE_RISE_TICKS) phase(s, RADE_SING);
        break;
    case RADE_GIVEN:
        r->twin = 0;
        r->x -= r->face * RADE_FLEE_SPEED;
        if (r->t >= RADE_GIVE_TICKS && !s->cleared) {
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
}

void rade_step(game_state *s)
{
    rade_t *r = &s->rade;
    int k;
    if (!r->count && !r->meet) return;
    for (k = 0; k < s->player_count; k++)
        if (r->free_t[k] > 0) r->free_t[k]--;
    if (r->laugh_cool > 0) r->laugh_cool--;
    r->t++;
    if (r->meet) meeting_step(s);
    else level_step(s);
}

int rade_hit(game_state *s, fx x, fx y, int owner)
{
    rade_t *r = &s->rade;
    int from;
    if (!r->count && !r->meet) return 0;
    if (r->meet && r->twin && r->phase != RADE_HURT && r->phase != RADE_GIVEN && fx_abs(x - r->twin_x) <= FX(RADE_HIT_RADIUS) &&
        fx_abs(y - FX(s->ground_y - RADE_HIT_Y)) <= FX(RADE_HIT_RADIUS + 20)) {
        /* the false one: it blows apart, and she turns to whoever was fooled */
        r->twin = 0;
        game_emit(s, EV_TEXT, STR_RADE_SKEN, 0, r->twin_x, FX(s->ground_y - 160));
        game_emit(s, EV_SOUND, SFX_SCARE, 0, r->twin_x, FX(s->ground_y));
        if (owner >= 0 && owner < s->player_count && (r->phase == RADE_SING || r->phase == RADE_LISTEN) && !drawing(r) &&
            side_of(s, s->players[owner].b.x) != r->face) {
            r->listen_t = LISTEN_EVERY[r->hits < RADE_HITS ? r->hits : RADE_HITS - 1];
            phase(s, RADE_TURN);
        }
        return 1;
    }
    if (r->phase != RADE_SING && r->phase != RADE_RISE && r->phase != RADE_LISTEN) return 0;
    if (fx_abs(x - r->x) > FX(RADE_HIT_RADIUS) || fx_abs(y - FX(s->ground_y - RADE_HIT_Y)) > FX(RADE_HIT_RADIUS + 20))
        return 0;
    if (!r->meet) {
        /* steel or a cone: she turns, and her back is hollow; she flees */
        r->face = owner >= 0 && owner < s->player_count ? side_of(s, s->players[owner].b.x) : r->face;
        phase(s, RADE_FLEE);
        say(s, STR_RADE_TURNED);
        game_emit(s, EV_SOUND, SFX_SCARE, 0, r->x, FX(s->ground_y));
        drop_flower(s, r->x);
        return 1;
    }
    from = owner >= 0 && owner < s->player_count ? side_of(s, s->players[owner].b.x) : r->face;
    if (from == r->face) {
        /* at her front: she sees it come */
        if (r->laugh_cool == 0) {
            say(s, STR_RADE_LAUGH);
            r->laugh_cool = RADE_LAUGH_COOL;
        }
        return 1;
    }
    r->hits++;
    game_emit(s, EV_SOUND, SFX_SCARE, 0, r->x, FX(s->ground_y));
    game_emit(s, EV_SHAKE, 6, 0, 0, 0);
    r->face = from; /* she spins round to the one who hit her, and flees from them */
    if (r->hits >= RADE_HITS) {
        int i;
        r->hits = RADE_HITS;
        phase(s, RADE_GIVEN);
        say(s, STR_RADE_GIVES);
        drop_sound_item(s, r->x, FX(s->ground_y - 90));
        for (i = 0; i < MAX_SOUND_ITEMS; i++)
            if (s->sound_items[i].active && s->sound_items[i].t == 0) s->sound_items[i].kind = SOUND_COWBELL;
    } else {
        phase(s, RADE_HURT);
        say(s, STR_RADE_HIT);
    }
    return 1;
}

void wrong_paths_step(game_state *s, const fx old_x[NUM_PLAYERS])
{
    int i, k;
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        body_t *b = &p->b;
        if (!present(s, k) || p->riding || p->horse) continue;
        for (i = 0; i < s->wrong_count; i++) {
            const wrong_path_t *w = &s->wrongs[i];
            if (old_x[k] >= FX(w->x1) || b->x < FX(w->x1) || b->y < FX(w->y0) || b->y > FX(w->y1)) continue;
            /* round in a ring, and back where the path began */
            b->x = FX(w->x0);
            b->y = FX(s->ground_y);
            b->vx = 0;
            b->vy = -WRONG_HOP;
            b->ground = 0;
            p->slide = 0;
            p->pound = 0;
            game_emit(s, EV_TEXT, STR_WRONG_PATH, 0, b->x, b->y - FX(150));
            game_emit(s, EV_SOUND, SFX_PIP, 0, b->x, b->y);
            break;
        }
    }
}

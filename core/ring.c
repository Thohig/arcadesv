/*
 * Lyktgubbarnas ringdans, the meeting in Myren (4-2): one dark picture on the bog.
 *
 * Five lantern men dance in a ring. One of them carries the whistle Mosslurven left with them:
 * before each dance it rings and glows (RING_SHOW), so the players can see which it is. Then
 * the ring turns and now and then two of them change places through the middle (RING_DANCE),
 * and the players must keep their eyes on the right one. When the dance stops they hover still
 * (RING_STOP), and the players hit the one they believe in with steel or a cone. To hover they
 * glide out of the ring into a row, in the order they stood from left to right, with room
 * between them: in the flat ring a cone thrown from the side met the false ones in front first.
 * A blow that reaches two counts for the nearer.
 *
 * The lantern helps: in its light a lantern man shows his face, and the false ones grin. But
 * the one carrying it has only one hand free and cannot throw, so one lights the way and the
 * other strikes. The right one three times, and they scatter and drop the whistle. A wrong one
 * laughs, and they dance again; so does a dance nobody strikes in. The night is the price.
 * From the first hit the ring now and then turns back the other way as two change places.
 *
 * Three players (docs/planer/PLAN_TRE.md): two lantern men carry whistles, and both must be hit
 * in the same stop. The one with the lantern shows them, the two others strike.
 */
#include "game.h"

static const int32_t DANCE[RING_HITS] = RING_DANCE_TICKS;
static const int32_t SWAP_EVERY[RING_HITS] = RING_SWAP_EVERY;
static const int32_t SWAP[RING_HITS] = RING_SWAP_TICKS;
static const fx SPIN[RING_HITS] = RING_SPIN;

int ring_meeting(const game_state *s) { return s->ring.meet; }

static void phase(game_state *s, int32_t p)
{
    s->ring.phase = p;
    s->ring.t = 0;
}

static void say(game_state *s, string_id id)
{
    game_emit(s, EV_TEXT, id, 0, FX(RING_CX), FX(s->ground_y - 230));
}

void ring_init(game_state *s, const level_t *lv)
{
    ring_t *r = &s->ring;
    int i;
    if (lv->kind != LEVEL_RING) return;
    r->meet = 1;
    r->right = rng_range(&s->rng, 0, RING_LIGHTS);
    for (i = 0; i < RING_LIGHTS; i++) r->slot[i] = i;
    r->swap_a = r->swap_b = r->picked = -1;
    r->dir = 1;
    phase(s, RING_SHOW);
    /* Mosslurven has slipped past already */
    s->moss.escaped = 1;
    s->moss.b.x = FX(30000 / 2);
}

/* a slot's place on the ring at angle base: its x, and y over the ground */
static void slot_pos(const ring_t *r, int32_t slot, fx *x, fx *y)
{
    fx a = r->base + FX(256) / RING_LIGHTS * slot;
    *x = FX(RING_CX) + fx_mul(RING_RX, fx_sin(a));
    *y = FX(RING_CY) + fx_mul(RING_RY, fx_sin(a + FX(64))); /* the front of the ring is lower */
}

/* its place in the row they hover in: the order they stand in the ring, from the left */
static fx row_x(const ring_t *r, int i)
{
    fx x, y, xj;
    int j, rank = 0;
    slot_pos(r, r->slot[i], &x, &y);
    for (j = 0; j < RING_LIGHTS; j++) {
        if (j == i) continue;
        slot_pos(r, r->slot[j], &xj, &y);
        if (xj < x || (xj == x && j < i)) rank++;
    }
    return FX(RING_CX + (rank - RING_LIGHTS / 2) * RING_ROW_GAP);
}

void ring_light(const game_state *s, int i, fx *x, fx *y)
{
    const ring_t *r = &s->ring;
    slot_pos(r, r->slot[i], x, y);
    if (r->row > 0) {
        /* out of the ring into the row, eased at both ends */
        fx k = fx_mul(fx_mul(r->row, r->row), FX(3) - 2 * r->row);
        *x += fx_mul(row_x(r, i) - *x, k);
    }
    if (r->swap_a >= 0 && (i == r->swap_a || i == r->swap_b)) {
        /* changing places through the middle: from the other one's slot to its own, one high
           over, the other a little under */
        fx fx0, fy0, k = (fx)(((int64_t)r->swap_t << FX_SHIFT) / SWAP[r->hits]);
        fx arc = fx_sin(fx_mul(k, FX(128)));
        slot_pos(r, r->slot[i == r->swap_a ? r->swap_b : r->swap_a], &fx0, &fy0);
        *x = fx0 + fx_mul(*x - fx0, k);
        *y = fy0 + fx_mul(*y - fy0, k) + (i == r->swap_a ? -fx_mul(FX(RING_SWAP_LIFT), arc) : fx_mul(FX(RING_SWAP_LIFT / 3), arc));
    }
}

int ring_whistle(const game_state *s, int i)
{
    const ring_t *r = &s->ring;
    /* the trio's second whistle: two places on from the first, so never its neighbour */
    return i == r->right || (s->player_count > 2 && i == (r->right + 2) % RING_LIGHTS);
}

int ring_revealed(const game_state *s, int i)
{
    fx x, y, hx;
    if (!s->ring.meet || s->lantern_holder < 0) return 0;
    hx = s->players[s->lantern_holder].b.x;
    ring_light(s, i, &x, &y);
    return fx_abs(x - hx) <= FX(RING_SEE);
}

void ring_step(game_state *s)
{
    ring_t *r = &s->ring;
    int h;
    if (!r->meet) return;
    if (r->laugh_cool > 0) r->laugh_cool--;
    r->t++;
    /* hovering to be picked they stand in a row; to show and dance, in the ring */
    if (r->phase == RING_STOP || r->phase == RING_RIGHT || r->phase == RING_WRONG || r->phase == RING_GIVEN) {
        r->row += FX_ONE / RING_ROW_TICKS;
        if (r->row > FX_ONE) r->row = FX_ONE;
    } else if (r->row > 0) {
        r->row -= FX_ONE / RING_ROW_TICKS;
        if (r->row < 0) r->row = 0;
    }
    h = r->hits < RING_HITS ? r->hits : RING_HITS - 1;
    switch (r->phase) {
    case RING_SHOW:
        if (r->t == 1) {
            game_emit(s, EV_SOUND, SFX_PIP, 0, FX(RING_CX), FX(RING_CY));
            if (r->hits == 0) say(s, STR_RING_SHOW);
        }
        if (r->t >= RING_SHOW_TICKS) {
            r->next_swap = SWAP_EVERY[h] / 2;
            phase(s, RING_DANCE);
        }
        break;
    case RING_DANCE:
        r->base += SPIN[h] * r->dir;
        r->turned++;
        if (r->swap_a >= 0) {
            if (++r->swap_t >= SWAP[h]) r->swap_a = r->swap_b = -1;
        } else if (--r->next_swap <= 0 && r->t < DANCE[h] - SWAP[h]) {
            /* two neighbours on the ring change places */
            int sa = rng_range(&s->rng, 0, RING_LIGHTS), sb = (sa + 1) % RING_LIGHTS, i, t;
            for (i = 0; i < RING_LIGHTS; i++) {
                if (r->slot[i] == sa) r->swap_a = i;
                else if (r->slot[i] == sb) r->swap_b = i;
            }
            t = r->slot[r->swap_a];
            r->slot[r->swap_a] = r->slot[r->swap_b];
            r->slot[r->swap_b] = t;
            r->swap_t = 0;
            r->next_swap = SWAP_EVERY[h];
            if (r->hits >= 1 && rng_chance(&s->rng, RING_TURN_PCT, 100)) {
                r->dir = -r->dir; /* and the ring turns back */
                if (r->turned > TICKS(4000)) say(s, STR_RING_TURN);
                r->turned = 0;
                game_emit(s, EV_SOUND, SFX_PIP, 0, FX(RING_CX), FX(RING_CY));
            }
        }
        if (r->t >= DANCE[h] && r->swap_a < 0) {
            game_emit(s, EV_SOUND, SFX_PIP, 0, FX(RING_CX), FX(RING_CY));
            phase(s, RING_STOP);
        }
        break;
    case RING_STOP:
        if (r->t >= RING_STOP_TICKS) {
            r->picked = -1; /* (the trio: one whistle hit is not enough) */
            say(s, STR_RING_ON);
            phase(s, RING_SHOW);
        }
        break;
    case RING_RIGHT:
    case RING_WRONG:
        if (r->t >= RING_PICK_TICKS) {
            r->picked = -1;
            if (r->phase == RING_WRONG) r->right = rng_range(&s->rng, 0, RING_LIGHTS);
            phase(s, RING_SHOW);
        }
        break;
    case RING_GIVEN:
        if (r->t >= RING_GIVE_TICKS && !s->cleared) {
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

int ring_hit(game_state *s, fx x, fx y, int owner)
{
    ring_t *r = &s->ring;
    int i, hit = -1;
    int64_t best = 0;
    (void)owner;
    if (!r->meet || r->phase == RING_GIVEN) return 0;
    for (i = 0; i < RING_LIGHTS; i++) {
        /* the nearest of those it reaches, not the first in the list */
        fx lx, ly;
        int64_t d;
        ring_light(s, i, &lx, &ly);
        if (!fx_within(lx - x, ly - y, FX(RING_HIT_RADIUS))) continue;
        d = (int64_t)(lx - x) * (lx - x) + (int64_t)(ly - y) * (ly - y);
        if (hit < 0 || d < best) { hit = i; best = d; }
    }
    if (hit < 0) return 0;
    if (r->phase != RING_STOP) {
        /* while they show or dance, steel only makes them laugh */
        if (r->laugh_cool == 0) {
            say(s, STR_RING_LAUGH);
            r->laugh_cool = RING_LAUGH_COOL;
        }
        return 1;
    }
    if (r->picked >= 0 && hit == r->picked) return 1; /* (the trio: that one is hit already) */
    if (s->player_count > 2 && ring_whistle(s, hit) && r->picked < 0) {
        /* the trio: one of the two whistles; the other too, before the stop ends */
        r->picked = hit;
        game_emit(s, EV_SOUND, SFX_PIP, 0, x, y);
        return 1;
    }
    r->picked = hit;
    if (!ring_whistle(s, hit)) {
        say(s, STR_RING_WRONG);
        game_emit(s, EV_SOUND, SFX_STUN, 0, x, y);
        phase(s, RING_WRONG);
        return 1;
    }
    r->hits++;
    game_emit(s, EV_SOUND, SFX_SCARE, 0, x, y);
    game_emit(s, EV_SHAKE, 4, 0, 0, 0);
    if (r->hits >= RING_HITS) {
        r->hits = RING_HITS;
        say(s, STR_RING_GIVES);
        drop_sound_item(s, x, y);
        for (i = 0; i < MAX_SOUND_ITEMS; i++)
            if (s->sound_items[i].active && s->sound_items[i].t == 0) s->sound_items[i].kind = SOUND_WHISTLE;
        phase(s, RING_GIVEN);
    } else {
        say(s, STR_RING_RIGHT);
        phase(s, RING_RIGHT);
    }
    return 1;
}

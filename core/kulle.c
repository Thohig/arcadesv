/*
 * Mot soluppgången, the end of the chase on the top of Kullen (6-3): one picture, and the only
 * real catch in the game. Up here Mosslurven cannot run any further. He hides in the piles of
 * stolen things round his nest, and the tit on his head gives him away, fluttering over the pile.
 *
 * Nothing here takes him: whoever stands by his pile a moment, or hits it with steel or a cone,
 * frightens him out, and he dashes away from them, to the pile furthest on the other side. The
 * other player waits there, and he runs straight into their arms: almost! He wriggles free and
 * hides again. With three (docs/planer/PLAN_TRE.md) he has five piles, and a moment into a dash
 * he turns round once and runs for the pile furthest the other way: two wait, one chases.
 * The third time he has no strength left: he sits down, tired, the music box in his
 * lap, and the sun comes up. What he throws from his piles pushes but takes no horses: here no
 * one is to lose.
 *
 * Then the finale (docs/planer/PLAN_SPELET.md, fas D): he is sad, and three gifts lie on the top, on the
 * side away from him. The hands take one by stopping at it, one at a time, and carried to him
 * it is given. Majken's bouquet makes him sneeze, the Dala horse is too small to ride; then
 * it lies at home again. The sheet with the music box's tune is right: it is played on all the
 * sounds found, he holds out the music box, and at the midsummer feast he dances.
 */
#include "game.h"

static const int32_t PILE[KULLE_PILES_TRIO] = KULLE_PILE_X;

int kulle_piles(const game_state *s) { return s->player_count > 2 ? KULLE_PILES_TRIO : KULLE_PILES; }

void kulle_init(game_state *s)
{
    kulle_t *k = &s->kulle;
    moss_t *m = &s->moss;
    k->on = 1;
    k->pile = KULLE_FIRST_PILE;
    k->phase = KULLE_HIDE;
    k->t = 0;
    k->from = -1;
    m->b.x = FX(PILE[k->pile]);
    m->escaped = 1; /* in the pile: not to be seen */
}

static void phase(kulle_t *k, int ph)
{
    k->phase = ph;
    k->t = 0;
}

int kulle_pile_x(int i) { return PILE[i]; }

int kulle_guest(const game_state *s, int i, int32_t *x, int32_t *dir, int32_t *front)
{
    const kulle_t *k = &s->kulle;
    int32_t home, from, sn, cs, angle;
    if (!k->on || k->phase != KULLE_DANCE || i < 0 || i >= KULLE_GUESTS) return 0;
    if (i == GUEST_NACK || i == GUEST_TROLL) {
        home = i == GUEST_NACK ? KULLE_NACK_X : KULLE_TROLL_X;
        *dir = i == GUEST_NACK ? 1 : -1;
        *front = 0;
    } else {
        /* the ring: a quarter of a turn apart, going round; seen from the side, those on the near
           half walk one way in front of the pole and those on the far half the other way */
        angle = (int32_t)((int64_t)FX(256) * k->t / KULLE_RING_TURN) + FX(64) * i;
        sn = fx_sin(angle);
        cs = fx_sin(angle + FX(64));
        home = KULLE_POLE_X + (int32_t)(((int64_t)cs * KULLE_RING_R) >> 16);
        *dir = sn > 0 ? -1 : 1;
        *front = sn > 0;
    }
    if (k->t < KULLE_GUESTS_IN) {
        /* coming in: from the edge nearest their place, the dancers by turns */
        int left = i == GUEST_NACK || (i != GUEST_TROLL && i % 2 == 0);
        from = left ? -80 : s->level_length + 80;
        *x = from + (home - from) * k->t / KULLE_GUESTS_IN;
        *dir = left ? 1 : -1;
        *front = 1;
        return 1;
    }
    *x = home;
    return 1;
}

int kulle_gift_held(const game_state *s, int idx)
{
    int g;
    for (g = 0; g < KULLE_GIFTS; g++)
        if (s->kulle.gift_holder[g] == idx) return g;
    return -1;
}

/* He is sad, and the three gifts lie on the side away from him, in an order of the night's own */
static void gifts_out(game_state *s)
{
    static const int32_t LEFT[KULLE_GIFTS] = KULLE_GIFT_X_LEFT, RIGHT[KULLE_GIFTS] = KULLE_GIFT_X_RIGHT;
    kulle_t *k = &s->kulle;
    const int32_t *at = FX_INT(s->moss.b.x) > s->level_length / 2 ? LEFT : RIGHT;
    int g, first = (int)(rng_next(&s->rng) % KULLE_GIFTS), turn = (int)(rng_next(&s->rng) & 1);
    for (g = 0; g < KULLE_GIFTS; g++) {
        int spot = turn ? (first + g) % KULLE_GIFTS : (first + KULLE_GIFTS - g) % KULLE_GIFTS;
        k->gift_home[g] = at[spot];
        k->gift_x[g] = FX(at[spot]);
        k->gift_holder[g] = -1;
    }
    k->given = -1;
    phase(k, KULLE_SAD);
    game_emit(s, EV_TEXT, STR_FINALE_SAD, 0, s->moss.b.x, s->moss.b.y - FX(150));
}

/* The hands take a gift by walking over it, and a gift carried to him is given */
static void gifts_step(game_state *s)
{
    kulle_t *k = &s->kulle;
    moss_t *m = &s->moss;
    int i, g;
    for (i = 0; i < s->player_count; i++) {
        const player_t *p = &s->players[i];
        int held = kulle_gift_held(s, i);
        if (k->gift_cool[i] > 0) k->gift_cool[i]--;
        if (p->resting || p->bubble || p->riding) continue;
        if (held >= 0) {
            k->gift_x[held] = p->b.x;
            if (fx_abs(p->b.x - m->b.x) < FX(KULLE_GIVE_R)) { /* given */
                k->gift_holder[held] = -1;
                k->gift_cool[i] = KULLE_GIFT_COOL;
                k->given = held;
                k->gift_x[held] = m->b.x;
                if (held == GIFT_NOTES) {
                    phase(k, KULLE_MELODY);
                    game_emit(s, EV_TEXT, STR_FINALE_MELODY, 0, m->b.x, m->b.y - FX(150));
                    game_emit(s, EV_SOUND, SFX_SOUND_FOUND, i, m->b.x, m->b.y);
                } else {
                    k->tries++;
                    phase(k, KULLE_WRONG);
                    game_emit(s, EV_TEXT, held == GIFT_BOUQUET ? STR_FINALE_BOUQUET : STR_FINALE_HORSE, 0, m->b.x, m->b.y - FX(150));
                    game_emit(s, EV_SOUND, held == GIFT_BOUQUET ? SFX_SNEEZE : SFX_TUMBLE, -1, m->b.x, m->b.y);
                }
                return;
            }
        }
        /* one gift at a time, carried all the way; it is taken by stopping at it (passing by does not) */
        if (held >= 0 || k->gift_cool[i] > 0 || !p->b.ground || fx_abs(p->b.vx) > VEL(20)) {
            k->stand[i] = 0;
            continue;
        }
        for (g = 0; g < KULLE_GIFTS; g++) {
            if (k->gift_holder[g] >= 0 || fx_abs(p->b.x - k->gift_x[g]) > FX(KULLE_GIFT_PICK)) continue;
            if (++k->stand[i] < KULLE_GIFT_STOP) break;
            k->stand[i] = 0;
            k->gift_holder[g] = i;
            k->gift_cool[i] = KULLE_GIFT_COOL;
            game_emit(s, EV_SOUND, SFX_FLOWER, i, p->b.x, p->b.y);
            break;
        }
    }
}

/* where he dashes when frightened out of pile `at` by someone at `from_x`: the pile furthest
   away on the other side of him, or, with none there, the furthest of all (of the first n) */
static int flee_to(int n, int at, fx from_x)
{
    int i, best = -1, dir = from_x <= FX(PILE[at]) ? 1 : -1;
    int32_t bd = 0;
    for (i = 0; i < n; i++) {
        int32_t d = (PILE[i] - PILE[at]) * dir;
        if (i != at && d > bd) {
            bd = d;
            best = i;
        }
    }
    if (best >= 0) return best;
    for (i = 0; i < n; i++) {
        int32_t d = PILE[i] - PILE[at];
        if (d < 0) d = -d;
        if (i != at && d > bd) {
            bd = d;
            best = i;
        }
    }
    return best;
}

int kulle_flee_to(const game_state *s, int at, fx from_x) { return flee_to(kulle_piles(s), at, from_x); }

/* the pile furthest from whichever player is nearer to it */
static int far_pile(const game_state *s)
{
    int i, j, best = 0;
    fx bd = -1;
    for (i = 0; i < kulle_piles(s); i++) {
        fx d = FX(30000);
        for (j = 0; j < s->player_count; j++) d = fx_min(d, fx_abs(s->players[j].b.x - FX(PILE[i])));
        if (d > bd) {
            bd = d;
            best = i;
        }
    }
    return best;
}

static void run_to(game_state *s, int pile, int from)
{
    kulle_t *k = &s->kulle;
    moss_t *m = &s->moss;
    k->target = pile;
    k->from = from;
    m->escaped = 0;
    m->hide = 0;
    m->b.dir = PILE[pile] > FX_INT(m->b.x) ? 1 : -1;
    phase(k, KULLE_RUN);
}

/* frightened out of his pile by player `who` (a hit, or standing there) */
void kulle_flush(game_state *s, int who)
{
    kulle_t *k = &s->kulle;
    if (!k->on || (k->phase != KULLE_HIDE && k->phase != KULLE_PEEK)) return;
    run_to(s, flee_to(kulle_piles(s), k->pile, s->players[who].b.x), who);
    game_emit(s, EV_TEXT, STR_KULLE_OUT, 0, s->moss.b.x, s->moss.b.y - FX(150));
    game_emit(s, EV_SOUND, SFX_SCARE, 99, s->moss.b.x, s->moss.b.y);
}

static void throw_moss(game_state *s)
{
    const moss_t *m = &s->moss;
    int k, best = -1;
    fx bd = 0, x = m->b.x, y = m->b.y - FX(70), vx;
    for (k = 0; k < s->player_count; k++) {
        fx d = fx_abs(s->players[k].b.x - x);
        if (s->players[k].resting) continue;
        if (best < 0 || d < bd) {
            best = k;
            bd = d;
        }
    }
    if (best < 0) return;
    vx = (s->players[best].b.x - x) / CHASE_FLIGHT;
    if (!new_projectile(s, PROJ_MOSS, -1, x, y, vx, CHASE_THROW_VY)) return;
    game_emit(s, EV_SOUND, SFX_THROW, 99, x, y);
}

void kulle_step(game_state *s)
{
    kulle_t *k = &s->kulle;
    moss_t *m = &s->moss;
    int i;
    if (!k->on) return;
    k->t++;
    switch (k->phase) {
    case KULLE_HIDE:
    case KULLE_PEEK:
        /* someone stands by his pile a while: out he comes */
        for (i = 0; i < s->player_count; i++) {
            const player_t *p = &s->players[i];
            int near = !p->resting && !p->bubble && fx_abs(p->b.x - FX(PILE[k->pile])) < FX(KULLE_FLUSH_R)
                       && fx_abs(p->b.vx) < VEL(40); /* standing there, not passing by */
            k->stand[i] = near ? k->stand[i] + 1 : 0;
            if (k->stand[i] >= KULLE_FLUSH_TICKS) {
                int j;
                for (j = 0; j < s->player_count; j++) k->stand[j] = 0;
                kulle_flush(s, i);
                return;
            }
        }
        if (k->phase == KULLE_HIDE && k->t >= KULLE_HIDE_TICKS) {
            phase(k, KULLE_PEEK); /* he peeks out, and now and then throws */
            m->escaped = 0;
            m->hide = 1;
            m->b.dir = s->players[0].b.x < m->b.x ? -1 : 1;
            if (++k->peeks % 2 == 0) throw_moss(s);
        } else if (k->phase == KULLE_PEEK) {
            m->hide++;
            if (k->t >= KULLE_PEEK_TICKS) {
                phase(k, KULLE_HIDE);
                m->escaped = 1;
                m->hide = 0;
            }
        }
        body_step(s, &m->b, 0, 0);
        break;
    case KULLE_RUN: {
        fx goal = FX(PILE[k->target]);
        m->slip = 1;
        m->b.hold = (RUN_HOLD_MS / STEP_MS) + 1;
        body_step(s, &m->b, m->b.dir, 0);
        m->b.vx = m->b.dir * fx_min(fx_abs(m->b.vx), KULLE_RUN_SPEED);
        if (s->player_count > 2 && k->from >= 0 && k->t == KULLE_TURN_TICKS) {
            /* the trio: he turns round, once a dash, for the pile furthest the other way */
            int to = -1;
            int32_t bd = 0;
            for (i = 0; i < KULLE_PILES_TRIO; i++) {
                int32_t d = (PILE[i] - FX_INT(m->b.x)) * -m->b.dir;
                if (d > bd) {
                    bd = d;
                    to = i;
                }
            }
            if (to >= 0) {
                run_to(s, to, -3); /* (-3: turned; nobody has the first moment's grace) */
                game_emit(s, EV_SOUND, SFX_ALMOST, 0, m->b.x, m->b.y);
                break;
            }
        }
        /* straight into the arms of whoever waits on his way (not the one behind him) */
        for (i = 0; i < s->player_count; i++) {
            const player_t *p = &s->players[i];
            fx dx = p->b.x - m->b.x;
            if (p->resting || p->bubble || k->from == -2 || (i == k->from && k->t < KULLE_FROM_GRACE)) continue;
            if (fx_abs(dx) < FX(KULLE_CATCH_R) && (dx > 0) == (m->b.dir > 0) && p->b.y > m->b.y - FX(60)) {
                k->hits++;
                k->catcher = i;
                m->slip = 0;
                m->b.vx = 0;
                if (k->hits >= KULLE_HITS) {
                    phase(k, KULLE_SIT);
                    m->b.dir = -m->b.dir; /* he turns to them, and sits down */
                    game_emit(s, EV_TEXT, STR_KULLE_SIT, 0, m->b.x, m->b.y - FX(150));
                    game_emit(s, EV_SOUND, SFX_SUNRISE, 0, m->b.x, m->b.y);
                    return;
                }
                phase(k, KULLE_SLIP);
                m->b.vy = -MOSS_SCARE_HOP;
                m->b.ground = 0;
                k->target = far_pile(s); /* wriggles free, and off to the pile furthest from them both */
                m->b.dir = PILE[k->target] > FX_INT(m->b.x) ? 1 : -1;
                game_emit(s, EV_TEXT, STR_ALMOST, 0, m->b.x, m->b.y - FX(150));
                game_emit(s, EV_SOUND, SFX_ALMOST, 0, m->b.x, m->b.y);
                return;
            }
        }
        if ((m->b.dir > 0 && m->b.x >= goal) || (m->b.dir < 0 && m->b.x <= goal)) {
            m->b.x = goal;
            m->b.vx = 0;
            m->slip = 0;
            k->pile = k->target;
            phase(k, KULLE_HIDE);
            m->escaped = 1;
        }
        break;
    }
    case KULLE_SLIP:
        /* a leap free, a moment out of breath, then off to hide */
        body_step(s, &m->b, k->t < KULLE_SLIP_TICKS / 2 ? m->b.dir : 0, 0);
        if (k->t >= KULLE_SLIP_TICKS && m->b.ground) {
            k->from = -2; /* nobody stops him now: he is off to hide again */
            phase(k, KULLE_RUN);
        }
        break;
    case KULLE_SIT:
        body_step(s, &m->b, 0, 0);
        m->b.vx = 0;
        if (k->t >= KULLE_SIT_TICKS) gifts_out(s);
        break;
    case KULLE_SAD:
        body_step(s, &m->b, 0, 0);
        gifts_step(s);
        break;
    case KULLE_WRONG:
        body_step(s, &m->b, 0, 0);
        if (k->t == KULLE_WRONG_TICKS * 2 / 3) game_emit(s, EV_TEXT, STR_FINALE_AGAIN, 0, m->b.x, m->b.y - FX(150));
        if (k->t >= KULLE_WRONG_TICKS) {
            k->gift_x[k->given] = FX(k->gift_home[k->given]);
            k->given = -1;
            phase(k, KULLE_SAD);
        }
        break;
    case KULLE_MELODY:
        body_step(s, &m->b, 0, 0);
        if (k->t >= KULLE_MELODY_TICKS) {
            phase(k, KULLE_GIVE);
            game_emit(s, EV_TEXT, STR_FINALE_GIVE, 0, m->b.x, m->b.y - FX(150));
        }
        break;
    case KULLE_GIVE:
        body_step(s, &m->b, 0, 0);
        if (k->t >= KULLE_GIVE_TICKS) {
            phase(k, KULLE_DANCE);
            game_emit(s, EV_TEXT, STR_FINALE_DANCE, 0, m->b.x, m->b.y - FX(150));
            game_emit(s, EV_SOUND, SFX_ALL_FLOWERS, -1, m->b.x, m->b.y);
        }
        break;
    case KULLE_DANCE:
        body_step(s, &m->b, 0, 0);
        m->b.vx = 0;
        if (k->t == KULLE_GUESTS_IN) game_emit(s, EV_TEXT, STR_FINALE_GUESTS, 0, FX(KULLE_POLE_X), FX(s->ground_y - 300));
        if (k->t >= KULLE_DANCE_TICKS && !s->cleared) {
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

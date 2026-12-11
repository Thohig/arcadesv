/*
 * Mot soluppgången, the end of the chase on the top of Kullen (6-3): one picture, and the only
 * real catch in the game. Up here Mosslurven cannot run any further. He hides in the piles of
 * stolen things round his nest, and the tit on his head gives him away, fluttering over the pile.
 *
 * Nothing here takes him: whoever stands by his pile a moment, or hits it with steel or a cone,
 * frightens him out, and he dashes away from them, to the pile furthest on the other side. The
 * other player waits there, and he runs straight into their arms: almost! He wriggles free and
 * hides again. The third time he has no strength left: he sits down, tired, the music box in his
 * lap, and the sun comes up. What he throws from his piles pushes but takes no horses: here no
 * one is to lose.
 */
#include "game.h"

static const int32_t PILE[KULLE_PILES] = KULLE_PILE_X;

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

int kulle_pile_x(int i) { return PILE[i]; }

/* where he dashes when frightened out of pile `at` by someone at `from_x`: the pile furthest
   away on the other side of him, or, with none there, the furthest of all */
int kulle_flee_to(int at, fx from_x)
{
    int i, best = -1, dir = from_x <= FX(PILE[at]) ? 1 : -1;
    int32_t bd = 0;
    for (i = 0; i < KULLE_PILES; i++) {
        int32_t d = (PILE[i] - PILE[at]) * dir;
        if (i != at && d > bd) {
            bd = d;
            best = i;
        }
    }
    if (best >= 0) return best;
    for (i = 0; i < KULLE_PILES; i++) {
        int32_t d = PILE[i] - PILE[at];
        if (d < 0) d = -d;
        if (i != at && d > bd) {
            bd = d;
            best = i;
        }
    }
    return best;
}

/* the pile furthest from whichever player is nearer to it */
static int far_pile(const game_state *s)
{
    int i, j, best = 0;
    fx bd = -1;
    for (i = 0; i < KULLE_PILES; i++) {
        fx d = FX(30000);
        for (j = 0; j < NUM_PLAYERS; j++) d = fx_min(d, fx_abs(s->players[j].b.x - FX(PILE[i])));
        if (d > bd) {
            bd = d;
            best = i;
        }
    }
    return best;
}

static void phase(kulle_t *k, int ph)
{
    k->phase = ph;
    k->t = 0;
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
    run_to(s, kulle_flee_to(k->pile, s->players[who].b.x), who);
    game_emit(s, EV_TEXT, STR_KULLE_OUT, 0, s->moss.b.x, s->moss.b.y - FX(150));
    game_emit(s, EV_SOUND, SFX_SCARE, 99, s->moss.b.x, s->moss.b.y);
}

static void throw_moss(game_state *s)
{
    const moss_t *m = &s->moss;
    int k, best = -1;
    fx bd = 0, x = m->b.x, y = m->b.y - FX(70), vx;
    for (k = 0; k < NUM_PLAYERS; k++) {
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
        for (i = 0; i < NUM_PLAYERS; i++) {
            const player_t *p = &s->players[i];
            int near = !p->resting && !p->bubble && fx_abs(p->b.x - FX(PILE[k->pile])) < FX(KULLE_FLUSH_R)
                       && fx_abs(p->b.vx) < VEL(40); /* standing there, not passing by */
            k->stand[i] = near ? k->stand[i] + 1 : 0;
            if (k->stand[i] >= KULLE_FLUSH_TICKS) {
                k->stand[0] = k->stand[1] = 0;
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
        /* straight into the arms of whoever waits on his way (not the one behind him) */
        for (i = 0; i < NUM_PLAYERS; i++) {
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
                    game_emit(s, EV_SOUND, SFX_ALMOST, 0, m->b.x, m->b.y);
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
        if (k->t >= KULLE_SIT_TICKS && !s->cleared) {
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

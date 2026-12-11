/*
 * Tomten in Trädgården (1-1): the farm's gnome shows the players the moss trail and teaches the
 * controls one at a time. In the first level of each later region he waits once more, near the
 * start, with a tip on what that region is about. He waits at a stop of the level (the map's "tomte" layer) with a tip,
 * which the HUD shows while the leading player is near him. When the players have passed him
 * he trots on to his next stop, so the tips come in the order the level needs them. Stops the
 * players have already run past are skipped on the way.
 */
#include "game.h"

void tomte_init(game_state *s, const level_t *lv)
{
    tomte_t *t = &s->tomte;
    int i, n = lv->tomte_count > MAX_TOMTE_STOPS ? MAX_TOMTE_STOPS : lv->tomte_count;
    t->count = n;
    for (i = 0; i < n; i++) {
        t->stop_x[i] = lv->tomte_x[i];
        t->tip[i] = lv->tomte_tip[i];
    }
    if (n) {
        t->x = FX(t->stop_x[0]);
        t->dir = -1;
    }
}

static fx lead_x(const game_state *s) { return fx_max(s->players[0].b.x, s->players[1].b.x); }

void tomte_step(game_state *s)
{
    tomte_t *t = &s->tomte;
    if (!t->count) return;
    t->t++;
    if (t->walk) {
        fx d = FX(t->stop_x[t->stop]) - t->x;
        if (fx_abs(d) <= TOMTE_SPEED) {
            t->x = FX(t->stop_x[t->stop]);
            t->walk = 0;
            t->t = 0;
            t->dir = -1; /* turned to the players */
        } else {
            t->dir = d > 0 ? 1 : -1;
            t->x += t->dir * TOMTE_SPEED;
        }
        return;
    }
    if (t->stop + 1 < t->count && lead_x(s) > t->x + FX(TOMTE_PASS)) {
        t->stop++;
        t->walk = 1;
        t->t = 0;
    }
}

string_id tomte_tip(const game_state *s)
{
    const tomte_t *t = &s->tomte;
    if (!t->count || t->walk || fx_abs(lead_x(s) - t->x) > FX(TOMTE_READ)) return STR_NONE;
    return (string_id)(STR_TOMTE_0 + t->tip[t->stop]);
}

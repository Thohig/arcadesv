/* The computer plays a figure left alone. See takeover.h. */
#include <string.h>
#include "takeover.h"

void takeover_reset(takeover_t *t) { memset(t->idle, 0, sizeof t->idle), memset(t->on, 0, sizeof t->on); }

int takeover_step(takeover_t *t, const game_state *g, int in_level, input_t in[NUM_PLAYERS], uint32_t seed)
{
    return takeover_step_people(t, g, in_level, in, seed, (1 << NUM_PLAYERS) - 1);
}

int takeover_lead(const takeover_t *t, int people, int now)
{
    int i;
    if (now >= 0 && now < NUM_PLAYERS && ((people >> now) & 1) && t->idle[now] < TAKEOVER_STEPS) return now;
    for (i = 0; i < NUM_PLAYERS; i++)
        if (((people >> i) & 1) && t->idle[i] < TAKEOVER_STEPS) return i;
    return now;
}

int takeover_step_people(takeover_t *t, const game_state *g, int in_level, input_t in[NUM_PLAYERS], uint32_t seed, int people)
{
    int i, bits = 0;
    for (i = 0; i < g->player_count; i++) {
        if (!((people >> i) & 1)) { /* the computer's own place */
            t->idle[i] = 0;
            t->on[i] = 0;
        } else if (in[i]) { /* the player is back: its keys at once */
            t->idle[i] = 0;
            t->on[i] = 0;
        } else if (in_level && t->idle[i] < TAKEOVER_STEPS * 4) {
            t->idle[i]++;
        }
    }
    for (i = 0; i < g->player_count; i++) {
        /* only while another one plays: when nobody presses anything, the game just waits */
        int j, others = 0;
        if (!((people >> i) & 1)) continue;
        for (j = 0; j < g->player_count; j++)
            if (j != i && ((people >> j) & 1) && t->idle[j] < TAKEOVER_STEPS) others = 1;
        if (!t->on[i] && in_level && t->idle[i] >= TAKEOVER_STEPS && others) {
            bot_init(&t->bot[i], t->persona ? t->persona : &BOT_COMPANION, i, seed ^ (uint32_t)(i * 0x9e3779b9u));
            t->on[i] = 1;
        }
        if (t->on[i]) {
            bot_follow(&t->bot[i], takeover_lead(t, people & ((1 << g->player_count) - 1) & ~(1 << i), t->bot[i].follow));
            in[i] = in_level ? bot_input(&t->bot[i], g) : 0;
            bits |= 1 << i;
        }
    }
    return bits;
}

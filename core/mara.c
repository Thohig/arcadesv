/*
 * Maran (docs/planer/PLAN_SPELET.md, "Maran"): when both players have stood still on the ground for
 * MARA_TICKS in a platform level, she rides them into a dream. The first time they stand still
 * a while in a level her shadow gallops once over the sky, a hint long before she comes. The level is the one they are
 * in, mirrored (level_mirror), so they run back towards its start, and Mosslurven, bigger and
 * darker, hunts them from behind with a rubber band that keeps him just behind the last one.
 * Who is caught wakes (the water only puts one back on the bank); who reaches the start finds
 * a dream voice. Either way
 * the campaign puts the level back as it was (campaign.c) and Maran does not come again in that
 * region. Nothing in the dream costs a horse or the night.
 */
#include "game.h"

/* Before the players move: counts the stillness; a key, a jump, a step resets it. */
void mara_watch(game_state *s, const input_t in[NUM_PLAYERS])
{
    int k, still = s->mara_ok && !s->dream && !s->cleared && !s->dawn && !s->lost;
    if (s->mara_glimpse > 0) s->mara_glimpse--;
    for (k = 0; k < NUM_PLAYERS && still; k++) {
        const player_t *p = &s->players[k];
        if (in[k] || !p->b.ground || p->hurt > 0 || p->resting || p->bubble) still = 0;
    }
    if (!still) {
        s->mara_t = 0;
        return;
    }
    s->mara_t++;
    if (s->mara_t == MARA_GLIMPSE_AT && !s->mara_glimpsed) {
        s->mara_glimpsed = 1;
        s->mara_glimpse = MARA_GLIMPSE_TICKS;
        game_emit(s, EV_SOUND, SFX_NEIGH, -1, s->camera_x + FX(VIEW_W / 2), FX(s->ground_y - 200));
    }
    if (s->mara_t == MARA_WARN_TICKS) {
        game_emit(s, EV_SOUND, SFX_NEIGH, -1, s->camera_x + FX(VIEW_W / 2), FX(s->ground_y - 200));
        game_emit(s, EV_TEXT, STR_MARA_NEAR, 0, s->camera_x + FX(VIEW_W / 2), FX(s->ground_y - 200));
    }
    if (s->mara_t == MARA_TICKS) s->mara_rides = 1;
}

/* The last player: the one Mosslurven hunts */
static int last_player(const game_state *s)
{
    return s->players[0].b.x <= s->players[1].b.x ? 0 : 1;
}

void dream_init(game_state *s)
{
    moss_t *m = &s->moss;
    int i;
    s->dream = 1;
    s->mara_ok = 0;
    for (i = 0; i < MAX_CREATURES; i++) s->creatures[i].active = 0;
    for (i = 0; i < MAX_PICKUPS; i++) s->pickups[i].active = 0;
    s->catch_x = 0;
    m->b.x = FX(DREAM_MOSS_START);
    m->b.y = FX(s->ground_y);
    m->b.vx = 0;
    m->b.vy = 0;
    game_emit(s, EV_TEXT, STR_DREAM_BEGINS, 0, s->players[0].b.x + FX(60), FX(s->ground_y - 150));
}

void dream_step(game_state *s)
{
    moss_t *m = &s->moss;
    int k, last = last_player(s);
    const body_t *pb = &s->players[last].b;
    fx gap, target, dy;
    if (s->dream_end) return;
    s->dream_t++;
    /* at the start of the level (now its far end): a dream voice */
    for (k = 0; k < NUM_PLAYERS; k++)
        if (s->players[k].b.x >= FX(s->level_length - DREAM_GOAL)) {
            s->dream_end = DREAM_REACHED;
            game_emit(s, EV_SOUND, SFX_SOUND_FOUND, k, s->players[k].b.x, s->players[k].b.y);
            return;
        }
    if (s->dream_t < DREAM_WAIT_TICKS) return;
    /* who fell in comes up on the bank: he fades back, a dream is fair */
    for (k = 0; k < NUM_PLAYERS; k++)
        if (s->players[k].hurt >= HURT_TICKS - 2 && m->b.x > s->players[k].b.x - FX(DREAM_FAR)) {
            m->b.x = s->players[k].b.x - FX(DREAM_FAR);
            m->b.vx = 0;
        }
    /* the rubber band: far behind he races, close he runs a little slower than they do */
    gap = pb->x - m->b.x;
    target = gap > FX(DREAM_FAR) ? DREAM_RACE : DREAM_RUN;
    for (k = 0; k < s->water_count; k++) /* he will not over the water: they have time on the pads */
        if (m->b.x > FX(s->waters[k].x0 - DREAM_FAR) && pb->x < FX(s->waters[k].x1 + 60))
            target = m->b.x > FX(s->waters[k].x0 - DREAM_BANK_KEEP) ? 0 : DREAM_WADE; /* room on the bank */
    m->b.vx += m->b.vx < target ? DREAM_ACCEL : -DREAM_ACCEL;
    m->b.x += m->b.vx;
    m->b.dir = 1;
    /* he floats at the last one's height: a dream does not mind the ground */
    dy = pb->y - m->b.y;
    m->b.y += dy / 8;
    for (k = 0; k < NUM_PLAYERS; k++) {
        const body_t *b = &s->players[k].b;
        if (s->players[k].hurt > 0) continue; /* blinking from the water: not caught */
        if (fx_abs(b->x - m->b.x) < FX(DREAM_CATCH) && fx_abs(b->y - m->b.y) < FX(60)) {
            s->dream_end = DREAM_CAUGHT;
            game_emit(s, EV_SOUND, SFX_ROAR, -1, m->b.x, m->b.y);
            return;
        }
    }
}

/* The figures' abilities. See figure.h. */
#include "figure.h"
#include "game.h"

static const uint32_t ABILITIES[CHAR_COUNT] = {
    [CHAR_LASSE] = CAN_CARRY | CAN_LIFT | CAN_BREAK | KIT_KEY,
    [CHAR_MAJKEN] = CAN_RIDE | CAN_PUSH | CAN_CRAWL | KIT_SLING,
    [CHAR_MOSS] = 0,
};

int figure_can(int32_t type, uint32_t what)
{
    return type >= 0 && type < CHAR_COUNT && (ABILITIES[type] & what) != 0;
}

int figure_size(int32_t type) { return type == CHAR_LASSE ? 2 : type == CHAR_MAJKEN ? 1 : 0; }

int32_t pair_figure(int32_t pair, int idx)
{
    (void)pair; /* one pair so far */
    return idx == 0 ? CHAR_LASSE : CHAR_MAJKEN;
}

int player_can(const game_state *s, int idx, uint32_t what)
{
    return idx >= 0 && idx < NUM_PLAYERS && figure_can(s->players[idx].b.type, what);
}

int who_can(const game_state *s, uint32_t what)
{
    int k;
    for (k = 0; k < NUM_PLAYERS; k++)
        if (player_can(s, k, what)) return k;
    return -1;
}

int big_one(const game_state *s)
{
    return figure_size(s->players[0].b.type) >= figure_size(s->players[1].b.type) ? 0 : 1;
}

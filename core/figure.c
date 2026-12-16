/* The figures' abilities. See figure.h. */
#include "figure.h"
#include "game.h"

static const uint32_t ABILITIES[CHAR_COUNT] = {
    [CHAR_LASSE] = CAN_CARRY | CAN_LIFT | CAN_BREAK | KIT_KEY | CAN_BLOCK,
    [CHAR_MAJKEN] = CAN_RIDE | CAN_PUSH | CAN_CRAWL | KIT_SLING,
    [CHAR_MOSS] = 0,
    [CHAR_STINA] = CAN_RIDE | CAN_CRAWL | CAN_FLOAT | KIT_WHISTLE,
};

/* the roles every level needs someone for: one of the two stands in */
#define BIG_ROLES (CAN_CARRY | CAN_LIFT)
#define SMALL_ROLES (CAN_RIDE | CAN_PUSH)

static uint32_t abilities(int32_t type) { return type >= 0 && type < CHAR_COUNT ? ABILITIES[type] : 0; }

int figure_can(int32_t type, uint32_t what) { return (abilities(type) & what) != 0; }

int figure_push(int32_t type) { return type == CHAR_LASSE ? 50 : type == CHAR_STINA ? 150 : 100; }

int figure_size(int32_t type) { return type == CHAR_LASSE ? 2 : type == CHAR_MAJKEN ? 1 : 0; }

int figure_shoulder(int32_t type) { return type == CHAR_LASSE ? SHOULDER_Y : SHOULDER_Y_SMALL; }

int32_t pair_figure(int32_t pair, int idx)
{
    /* the third column is the one who sleeps in the hammock: never in the level for a pair */
    static const int32_t FIGS[PAIR_COUNT + 1][NUM_PLAYERS] = {
        { CHAR_LASSE, CHAR_MAJKEN, CHAR_STINA }, { CHAR_LASSE, CHAR_STINA, CHAR_MAJKEN }, { CHAR_MAJKEN, CHAR_STINA, CHAR_LASSE },
        { CHAR_LASSE, CHAR_MAJKEN, CHAR_STINA }, /* PAIR_ALL */
    };
    if (pair < 0 || pair > PAIR_ALL) pair = PAIR_LASSE_MAJKEN;
    if (idx < 0 || idx >= NUM_PLAYERS) idx = 0;
    return FIGS[pair][idx];
}

int pair_players(int32_t pair) { return pair == PAIR_ALL ? 3 : 2; }

int player_can(const game_state *s, int idx, uint32_t what)
{
    uint32_t all = 0, mine;
    int k, big;
    if (idx < 0 || idx >= s->player_count) return 0;
    mine = abilities(s->players[idx].b.type);
    for (k = 0; k < s->player_count; k++) all |= abilities(s->players[k].b.type);
    big = big_one(s);
    if (BIG_ROLES & ~all) {
        /* nobody carries: the biggest does, and lifts, and leaves riding and pushing to the others */
        if (idx == big) mine = (mine | BIG_ROLES) & ~SMALL_ROLES;
        else mine |= SMALL_ROLES;
    } else if (idx != big) {
        mine |= SMALL_ROLES & ~all; /* nobody pushes: the smaller do */
    }
    return (mine & what) != 0;
}

int who_can(const game_state *s, uint32_t what)
{
    int k;
    for (k = 0; k < s->player_count; k++)
        if (player_can(s, k, what)) return k;
    return -1;
}

int big_one(const game_state *s)
{
    int k, big = 0;
    for (k = 1; k < s->player_count; k++)
        if (figure_size(s->players[k].b.type) > figure_size(s->players[big].b.type)) big = k;
    return big;
}

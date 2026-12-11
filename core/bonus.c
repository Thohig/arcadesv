/*
 * The bonus levels: one picture that loops, an hourglass of a minute, and midsummer
 * strawberries in rounds (docs/PLAN_SPELET.md, fas D).
 *
 * A level that is cleared with all seven flowers in the bouquet opens the region's bonus level
 * (campaign.c). There the night stands still and nobody can lose: a creature's touch takes no
 * horse, but knocks the last BONUS_LOSE strawberries one picked away. A round is BONUS_ROUND
 * strawberries at spots of the map (its berries); when the last of a round is picked the next
 * comes, at other spots; one not all picked in BONUS_ROUND_TICKS gives way to the next. What is won: a whole round gives a new voice in the music, and every
 * BONUS_HORSE_EVERY strawberries the two pick together a spare horse, which comes running to
 * the first one out of horses in a later level.
 *
 * The picture loops: whoever runs out to the right comes in from the left. Everything that
 * moves is taken round with game_wrap, and distances are measured the short way round with
 * game_dx. The camera stands still, at the level's left edge.
 *
 * Trädgården's: the maypole in the middle turns, and the wreaths on its arms swing round it.
 * They are platforms that carry whoever stands on them; up there Tomtens katt cannot reach.
 */
#include "game.h"

fx game_wrap(const game_state *s, fx x)
{
    fx w;
    if (!s->bonus.on) return x;
    w = FX(s->level_length);
    while (x < 0) x += w;
    while (x >= w) x -= w;
    return x;
}

fx game_dx(const game_state *s, fx a, fx b)
{
    fx d = a - b, w;
    if (!s->bonus.on) return d;
    w = FX(s->level_length);
    while (d >= w / 2) d -= w;
    while (d < -w / 2) d += w;
    return d;
}

/* A new round: BONUS_ROUND strawberries at spots picked by chance, none twice. */
static void new_round(game_state *s)
{
    bonus_t *b = &s->bonus;
    int32_t used = 0;
    int i, n = b->spot_count < BONUS_ROUND ? b->spot_count : BONUS_ROUND;
    for (i = 0; i < MAX_PICKUPS; i++) s->pickups[i].active = 0;
    for (i = 0; i < n; i++) {
        pickup_t *f = &s->pickups[i];
        int k = rng_range(&s->rng, 0, b->spot_count);
        while (used & (1 << k)) k = (k + 1) % b->spot_count;
        used |= 1 << k;
        f->active = 1;
        f->kind = PICKUP_BERRY;
        f->flower = 0;
        f->x = FX(b->spot_x[k]);
        f->y = FX(b->spot_y[k]);
    }
    b->left = n;
    b->next = 0;
    b->round_t = BONUS_ROUND_TICKS;
}

/* how high wreath i hangs, in BONUS_WREATH_STEP: the next one up is a quarter turn on */
static const int32_t WREATH_LEVEL[MAX_WREATHS] = { 1, 3, 2, 4 };

/* where wreath i is: its platform's left edge */
static int32_t wreath_x(const game_state *s, int i) { return bonus_wreath_x(s, i, 0); }

int32_t bonus_wreath_x(const game_state *s, int i, int32_t ahead)
{
    const bonus_t *b = &s->bonus;
    fx a = b->turn + FX(256) / BONUS_WREATH_ROUND * ahead + FX(256) / b->wreath_count * i;
    return b->pole_x - BONUS_WREATH_W / 2 + FX_ROUND(fx_mul(FX(BONUS_WREATH_RX), fx_sin(a)));
}

void bonus_init(game_state *s, const level_t *lv)
{
    bonus_t *b = &s->bonus;
    int i;
    if (lv->kind != LEVEL_BONUS) return;
    b->on = 1;
    b->t = BONUS_TICKS;
    for (i = 0; i < lv->pickup_count && b->spot_count < MAX_BONUS_SPOTS; i++) {
        if (lv->pickups[i].kind != PICKUP_BERRY) continue;
        b->spot_x[b->spot_count] = lv->pickups[i].x;
        b->spot_y[b->spot_count] = lv->pickups[i].y;
        b->spot_count++;
    }
    /* Mosslurven is far away: this is a moment's rest from the chase */
    s->moss.escaped = 1;
    s->moss.b.x = FX(30000 / 2);
    s->night = 0;
    if (lv->region == 1) {
        /* the maypole in the middle, with a wreath on each of its four arms, each at its own
           height (two at one height would pass through each other at the pole): a jump above the
           one before, the next one up a quarter turn round */
        b->pole_x = s->level_length / 2;
        b->wreath_count = MAX_WREATHS;
        b->wreath_first = s->platform_count;
        for (i = 0; i < MAX_WREATHS && s->platform_count < MAX_PLATFORMS; i++) {
            platform_t *p = &s->platforms[s->platform_count++];
            p->w = BONUS_WREATH_W;
            p->y = s->ground_y - BONUS_WREATH_STEP * WREATH_LEVEL[i];
            p->x = 0;
        }
        b->wreath_count = s->platform_count - b->wreath_first;
        for (i = 0; i < b->wreath_count; i++) s->platforms[b->wreath_first + i].x = wreath_x(s, i);
    }
    new_round(s);
    game_emit(s, EV_TEXT, STR_BONUS_START, 0, FX(s->level_length / 2), FX(160));
}

/* who stands on platform p (feet on its top, inside it) */
static int stands_on(const game_state *s, const body_t *b, const platform_t *p)
{
    return b->ground && b->y == FX(p->y) && b->x > FX(p->x - PLATFORM_EDGE) && b->x < FX(p->x + p->w + PLATFORM_EDGE);
}

void bonus_step(game_state *s)
{
    bonus_t *b = &s->bonus;
    int i, k;
    if (!b->on) return;
    /* the maypole turns, and the wreaths carry along whoever stands on them */
    if (b->wreath_count > 0) {
        b->turn += FX(256) / BONUS_WREATH_ROUND;
        if (b->turn >= FX(256)) b->turn -= FX(256);
        for (i = 0; i < b->wreath_count; i++) {
            platform_t *p = &s->platforms[b->wreath_first + i];
            int32_t nx = wreath_x(s, i);
            for (k = 0; k < NUM_PLAYERS; k++)
                if (stands_on(s, &s->players[k].b, p)) s->players[k].b.x += FX(nx - p->x);
            p->x = nx;
        }
    }
    if (b->over) {
        if (++b->over >= BONUS_END_TICKS && !s->cleared) {
            s->cleared = 1;
            game_emit(s, EV_CLEAR, 0, 0, 0, 0);
        }
        return;
    }
    if (b->next > 0 && --b->next == 0) new_round(s);
    else if (b->next == 0 && b->left > 0 && --b->round_t <= 0) new_round(s); /* the ones left wither: no voice */
    if (--b->t <= 0) {
        b->t = 0;
        b->over = 1;
        for (i = 0; i < MAX_PICKUPS; i++) s->pickups[i].active = 0;
        game_emit(s, EV_TEXT, STR_BONUS_TIME, 0, FX(s->level_length / 2), FX(160));
        game_emit(s, EV_SOUND, SFX_PIP, 0, FX(s->level_length / 2), FX(s->ground_y));
    }
}

void bonus_berry(game_state *s, int idx, pickup_t *f)
{
    bonus_t *b = &s->bonus;
    int32_t together;
    f->active = 0;
    b->berries[idx]++;
    game_emit(s, EV_SOUND, SFX_BERRY, idx, f->x, f->y);
    together = b->berries[0] + b->berries[1];
    if (together / BONUS_HORSE_EVERY > b->horses && s->spare + b->horses < BONUS_SPARE_MAX) {
        b->horses++;
        game_emit(s, EV_TEXT, STR_BONUS_HORSE, 0, f->x, f->y - FX(40));
    }
    if (--b->left <= 0) {
        b->rounds++;
        b->next = BONUS_NEXT_ROUND;
        game_emit(s, EV_TEXT, STR_BONUS_ROUND, 0, FX(s->level_length / 2), FX(160));
        game_emit(s, EV_SOUND, SFX_ALL_FLOWERS, 0, f->x, f->y);
    }
}

void bonus_hurt(game_state *s, int idx)
{
    bonus_t *b = &s->bonus;
    player_t *p = &s->players[idx];
    int32_t n = b->berries[idx] < BONUS_LOSE ? b->berries[idx] : BONUS_LOSE;
    if (n > 0) {
        b->berries[idx] -= n;
        game_emit(s, EV_TEXT, STR_BONUS_LOST, 0, p->b.x, p->b.y - FX(150));
    }
}

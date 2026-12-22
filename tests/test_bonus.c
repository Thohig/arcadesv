/* The bonus levels (core/bonus.c): the loop, the hourglass, the strawberries in rounds, the
   maypole's wreaths, Tomtens katt, and the way there and back in the campaign. */
#include <stdio.h>
#include <string.h>
#include "test.h"
#include "campaign.h"
#include "bot.h"

static level_t L;
static game_state S;
static campaign_t C;

static void bonus(uint32_t seed)
{
    CHECK(BONUS_LEVELS[0].data != 0);
    CHECK(level_load(&L, BONUS_LEVELS[0].data, *BONUS_LEVELS[0].size) == 0);
    game_init(&S, &L, seed);
}

static void no_creatures(void)
{
    int i;
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0;
}

static int lying(void)
{
    int i, n = 0;
    for (i = 0; i < MAX_PICKUPS; i++) n += S.pickups[i].active;
    return n;
}

static void test_bonus_level(void)
{
    int i, cats = 0;
    bonus(1);
    CHECK(L.kind == LEVEL_BONUS && L.region == 1);
    CHECK(S.bonus.on && S.bonus.t == BONUS_TICKS && !S.bonus.over);
    CHECK(S.bonus.spot_count >= 2 * BONUS_ROUND);
    CHECK(lying() == BONUS_ROUND && S.bonus.left == BONUS_ROUND);
    CHECK(S.bonus.wreath_count == MAX_WREATHS && S.bonus.pole_x == S.level_length / 2);
    for (i = 0; i < MAX_CREATURES; i++) cats += S.creatures[i].active && S.creatures[i].type == CREATURE_CAT;
    CHECK(cats == 1);
    CHECK(S.moss.escaped);
    /* the wreaths swing round the pole, each at its own height, a jump above the one below */
    for (i = 0; i < S.bonus.wreath_count; i++) {
        const platform_t *p = &S.platforms[S.bonus.wreath_first + i];
        CHECK(p->y < S.ground_y && (S.ground_y - p->y) % BONUS_WREATH_STEP == 0);
        CHECK(p->x + p->w / 2 >= S.bonus.pole_x - BONUS_WREATH_RX - 1 && p->x + p->w / 2 <= S.bonus.pole_x + BONUS_WREATH_RX + 1);
    }
}

/* out to the right, in from the left; and the night stands still */
static void test_bonus_loop(void)
{
    int n;
    bonus(2);
    no_creatures();
    S.players[0].b.x = FX(S.level_length - 20);
    step_n(&S, IN_RIGHT, 0, 30);
    CHECK(S.players[0].b.x >= 0 && S.players[0].b.x < FX(200));
    S.players[1].b.x = FX(10);
    step_n(&S, 0, IN_LEFT, 30);
    CHECK(S.players[1].b.x > FX(S.level_length - 200) && S.players[1].b.x < FX(S.level_length));
    CHECK(game_dx(&S, FX(5), FX(S.level_length - 5)) == FX(10));
    for (n = 0; n < 100; n++) step_n(&S, 0, 0, 1);
    CHECK(S.night == 0 && !S.dawn);
}

/* a wreath carries whoever stands on it round the pole */
static void test_bonus_wreath(void)
{
    const platform_t *p;
    fx x0;
    int i;
    bonus(3);
    no_creatures();
    p = &S.platforms[S.bonus.wreath_first];
    S.players[0].b.x = FX(p->x + p->w / 2);
    S.players[0].b.y = FX(p->y);
    S.players[0].b.vy = 0;
    S.players[0].b.ground = 1;
    S.players[1].b.x = FX(20);
    x0 = S.players[0].b.x;
    for (i = 0; i < 25; i++) step_n(&S, 0, 0, 1);
    CHECK(S.players[0].b.y == FX(p->y)); /* still on it */
    CHECK(fx_abs(S.players[0].b.x - x0) > FX(20)); /* and carried along */
    CHECK(S.players[0].b.x >= FX(p->x - PLATFORM_EDGE) && S.players[0].b.x <= FX(p->x + p->w + PLATFORM_EDGE));
}

/* seven make a round, the next comes at other spots; every tenth together a spare horse */
static void test_bonus_rounds(void)
{
    int n, i;
    bonus(4);
    no_creatures();
    for (n = 0; n < 2 * BONUS_ROUND + 1; n++) {
        pickup_t *f = 0;
        for (i = 0; i < MAX_PICKUPS && !f; i++)
            if (S.pickups[i].active) f = &S.pickups[i];
        if (!f) {
            step_n(&S, 0, 0, BONUS_NEXT_ROUND);
            n--;
            continue;
        }
        S.players[n % 2].b.x = f->x;
        S.players[n % 2].b.y = f->y;
        S.players[1 - n % 2].b.x = FX(5); /* the other one away from every spot */
        S.players[1 - n % 2].b.y = FX(S.ground_y);
        step_n(&S, 0, 0, 1);
        CHECK(!f->active);
    }
    CHECK(S.bonus.berries[0] + S.bonus.berries[1] == 2 * BONUS_ROUND + 1);
    CHECK(S.bonus.rounds == 2);
    CHECK(S.bonus.horses == (2 * BONUS_ROUND + 1) / BONUS_HORSE_EVERY);
    CHECK(S.players[0].horses == MAX_HORSES && S.players[1].horses == MAX_HORSES);
}

/* the cat takes no horse, but knocks the last strawberries away */
static void test_bonus_cat(void)
{
    int i, hurt = 0;
    bonus(5);
    S.bonus.berries[0] = 5;
    S.players[0].b.dir = -1; /* it comes at his back (in front he would knock it over) */
    for (i = 0; i < MAX_CREATURES; i++)
        if (S.creatures[i].active) {
            S.creatures[i].x = S.players[0].b.x + FX(10);
            S.creatures[i].t = 0; /* running */
        }
    for (i = 0; i < 10; i++) {
        step_n(&S, 0, 0, 1);
        hurt |= S.players[0].hurt > 0;
    }
    CHECK(hurt);
    CHECK(S.bonus.berries[0] == 5 - BONUS_LOSE);
    CHECK(S.players[0].horses == MAX_HORSES);
    /* a key only knocks it over: it stays in the picture */
    for (i = 0; i < MAX_CREATURES; i++)
        if (S.creatures[i].active) {
            creature_scare(&S, &S.creatures[i]);
            CHECK(!S.creatures[i].gone && S.creatures[i].stun > 0);
        }
}

/* the hourglass runs out: the strawberries go, and a moment later the level is done */
static void test_bonus_time(void)
{
    bonus(6);
    no_creatures();
    step_n(&S, 0, 0, BONUS_TICKS);
    CHECK(S.bonus.over && S.bonus.t == 0 && lying() == 0 && !S.cleared);
    step_n(&S, 0, 0, BONUS_END_TICKS);
    CHECK(S.cleared && !S.lost && !S.dawn);
}

/* a spare horse comes running to one out of horses, in a later level */
static void test_spare_horse(void)
{
    flat_level(&L);
    game_init(&S, &L, 7);
    S.spare = 1;
    S.players[0].horses = 1;
    player_hurt(&S, 0, S.players[0].b.x + FX(10));
    CHECK(S.players[0].horses == 1 && !S.players[0].resting && S.spare == 0);
    S.players[0].hurt = 0;
    player_hurt(&S, 0, S.players[0].b.x + FX(10));
    CHECK(S.players[0].resting);
}

/* two computer players pick strawberries all round the picture, up on the wreaths too */
static void test_bonus_bots(void)
{
    int seed, picked = 0, high = 0;
    for (seed = 1; seed <= 4; seed++) {
        bot_t a, b;
        bonus((uint32_t)seed);
        bot_init(&a, &BOT_EXPERIENCED, PLAYER_LASSE, (uint32_t)seed);
        bot_init(&b, &BOT_EXPERIENCED, PLAYER_MAJKEN, (uint32_t)seed);
        while (!S.cleared) {
            input_t in[NUM_PLAYERS];
            in[0] = bot_input(&a, &S);
            in[1] = bot_input(&b, &S);
            game_step(&S, in);
            if (S.players[0].b.y < FX(S.ground_y - 60) || S.players[1].b.y < FX(S.ground_y - 60)) high = 1;
        }
        picked += S.bonus.berries[0] + S.bonus.berries[1];
        CHECK(S.bonus.rounds >= 1); /* half a minute is enough for a whole round */
    }
    CHECK(picked >= 4 * 5);
    CHECK(high); /* they got up on the wreaths */
}

static void turn(void)
{
    input_t none[NUM_PLAYERS] = { 0, 0 }, jump[NUM_PLAYERS] = { IN_JUMP, 0 };
    int i;
    for (i = 0; i < TICKS(700); i++) campaign_step(&C, none);
    campaign_step(&C, jump);
    campaign_step(&C, none);
}

/* a full bouquet opens the bonus level once, between the level and the next one's page */
static void test_bonus_campaign(void)
{
    input_t none[NUM_PLAYERS] = { 0, 0 };
    int n = 0, night;
    campaign_new(&C, 11);
    turn(); /* the first page */
    turn(); /* Trädgården's */
    CHECK(C.mode == CAMP_PLAY && C.progress.level == 0);
    C.game.bouquet = 1;
    C.game.cleared = 1;
    C.game.night = 500;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_BONUS_TRADGARDEN && C.bonus == 1);
    CHECK(C.progress.level == 1 && (C.progress.bonus_open & 1));
    night = C.progress.night;
    CHECK(night >= 500);
    CHECK(campaign_scene_level(&C) == LEVEL_COUNT);
    turn();
    CHECK(C.mode == CAMP_BONUS && C.game.bonus.on && C.game.night == 0);
    C.game.bonus.rounds = 2;
    C.game.bonus.horses = 1;
    C.game.bonus.t = 1;
    while (C.mode == CAMP_BONUS && n++ < BONUS_END_TICKS + 10) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[1].page && C.bonus == 0);
    CHECK(C.progress.voices == 2 && C.progress.spare == 1 && C.progress.night == night); /* the night stood still */
    turn();
    CHECK(C.mode == CAMP_PLAY && C.progress.level == 1 && C.game.spare == 1 && C.game.night - night <= 1);
    /* the same again: it is open already, so on to the next page */
    C.game.bouquet = 1;
    C.game.cleared = 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[2].page);
}

/* from the title, and back there with the save kept */
static void test_bonus_from_title(void)
{
    input_t none[NUM_PLAYERS] = { 0, 0 };
    progress_t p;
    int n = 0;
    memset(&p, 0, sizeof p);
    p.level = p.region_level = 3;
    CHECK(campaign_play_bonus(&C, &p, 1, 5) == -1); /* not open */
    p.bonus_open = 1;
    p.voices = 4;
    CHECK(campaign_play_bonus(&C, &p, 1, 5) == 0);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_BONUS_TRADGARDEN);
    turn();
    CHECK(C.mode == CAMP_BONUS);
    C.game.bonus.rounds = 1;
    C.game.bonus.t = 1;
    while (C.mode == CAMP_BONUS && n++ < BONUS_END_TICKS + 10) campaign_step(&C, none);
    CHECK(C.mode == CAMP_TITLE && C.progress.voices == 5 && C.progress.level == 3);
}

/* the other regions' bonus levels: each is the region's, loops with the region's things, and two
   computer players pick strawberries there in the minute */
static void test_region_bonus(void)
{
    int r, k;
    for (r = 2; r <= NIGHT_REGIONS; r++) {
        bot_t a, b;
        const level_info *li = &BONUS_LEVELS[r - 1];
        CHECK(li->data != 0 && li->region == r && li->id == r * 16);
        CHECK(level_load(&L, li->data, *li->size) == 0 && L.kind == LEVEL_BONUS && L.length == 613);
        game_init(&S, &L, 3);
        CHECK(S.bonus.on && S.bonus.spot_count >= BONUS_ROUND && lying() == BONUS_ROUND);
        if (r == 2) CHECK(S.seed_count == 2 && S.wind_count == 2);
        if (r == 3) CHECK(S.water_count == 1 && S.lily_count == 4);
        if (r == 4) CHECK(S.dark && S.water_count == 1);
        if (r == 5) CHECK(S.gate_count == 2 && S.stone_count == 2 && S.cave_count == 1);
        if (r == 6) CHECK(S.cave_count == 2);
        bot_init(&a, &BOT_EXPERIENCED, 0, 3);
        bot_init(&b, &BOT_EXPERIENCED, 1, 10);
        for (k = 0; k < TICKS(62000) && !S.cleared; k++) {
            input_t in[2];
            in[0] = bot_input(&a, &S);
            in[1] = bot_input(&b, &S);
            game_step(&S, in);
            CHECK(!S.lost && S.night == 0);
            if (S.lost) break;
        }
        CHECK(S.bonus.over && S.bonus.berries[0] + S.bonus.berries[1] > 0);
    }
}

/* Tjärnen's: the pads go under on twice the beat */
static void test_bonus_lilies(void)
{
    int k, n0 = 0, n1 = 0;
    CHECK(level_load(&L, BONUS_LEVELS[2].data, *BONUS_LEVELS[2].size) == 0);
    game_init(&S, &L, 1);
    for (k = 0; k < 400; k++) {
        if (S.lilies[0].depth == lily_depth(S.tick * 2, S.lilies[0].beat)) n0++;
        if (S.lilies[0].depth == lily_depth(S.tick, S.lilies[0].beat)) n1++;
        game_step(&S, (input_t[2]){ 0, 0 });
    }
    CHECK(n0 >= 399 && n1 < 399);
}

/* a round not all picked gives way to the next, and gives no voice */
static void test_bonus_round_wither(void)
{
    int k;
    bonus(4);
    no_creatures();
    for (k = 0; k < BONUS_ROUND_TICKS + 2; k++) game_step(&S, (input_t[2]){ 0, 0 });
    CHECK(S.bonus.rounds == 0 && S.bonus.left == BONUS_ROUND && S.bonus.round_t > BONUS_ROUND_TICKS - 5);
}

/* Berget's bonus: the roofs come down on the beat, whatever the players do, and a stomp under
   one does not bring it down early */
static void test_bonus_rocks_beat(void)
{
    int k, i, falls = 0, off_beat = 0;
    CHECK(level_load(&L, BONUS_LEVELS[4].data, *BONUS_LEVELS[4].size) == 0);
    game_init(&S, &L, 2);
    CHECK(S.cave_count > 0);
    no_creatures();
    cave_disturb(&S, FX((S.caves[0].x0 + S.caves[0].x1) / 2), FX(S.ground_y - 10));
    CHECK(S.caves[0].phase == CAVE_STILL);
    for (k = 0; k < 3 * CAVE_BONUS_PERIOD; k++) {
        int32_t was[MAX_CAVES];
        for (i = 0; i < S.cave_count; i++) was[i] = S.caves[i].phase;
        game_step(&S, (input_t[2]){ 0, 0 });
        for (i = 0; i < S.cave_count; i++)
            if (was[i] == CAVE_CREAK && S.caves[i].phase == CAVE_FALL) {
                falls++;
                if ((S.tick - 1 + i * CAVE_BEAT_BAR) % CAVE_BEAT_TICKS != 0 && (S.tick + i * CAVE_BEAT_BAR) % CAVE_BEAT_TICKS != 0) off_beat++; /* still on the music's beat */
            }
    }
    CHECK(falls >= 2 * S.cave_count && off_beat == 0);
}

/* Skogen's: the strawberries show, and can be picked, only on the beat */
static void test_bonus_beat(void)
{
    int i, f = -1;
    CHECK(level_load(&L, BONUS_LEVELS[1].data, *BONUS_LEVELS[1].size) == 0);
    game_init(&S, &L, 4);
    no_creatures();
    for (i = 0; i < MAX_PICKUPS && f < 0; i++)
        if (S.pickups[i].active) f = i;
    CHECK(f >= 0);
    while (bonus_lit(&S)) step_n(&S, 0, 0, 1);
    S.players[0].b.x = S.pickups[f].x;
    S.players[0].b.y = S.pickups[f].y;
    step_n(&S, 0, 0, 1);
    CHECK(S.pickups[f].active && S.bonus.berries[0] == 0); /* dark: not there to pick */
    while (!bonus_lit(&S)) {
        S.players[0].b.x = S.pickups[f].x;
        S.players[0].b.y = S.pickups[f].y;
        step_n(&S, 0, 0, 1);
    }
    S.players[0].b.x = S.pickups[f].x;
    S.players[0].b.y = S.pickups[f].y;
    step_n(&S, 0, 0, 1);
    CHECK(!S.pickups[f].active && S.bonus.berries[0] == 1);
}

/* Kullen's: Tomtens katt takes the round's strawberries lying on the ground */
static void test_bonus_cat_steals(void)
{
    int i, cat = -1, left;
    CHECK(level_load(&L, BONUS_LEVELS[5].data, *BONUS_LEVELS[5].size) == 0);
    game_init(&S, &L, 5);
    for (i = 0; i < MAX_CREATURES; i++)
        if (S.creatures[i].active && S.creatures[i].type == CREATURE_CAT) cat = i;
    CHECK(cat >= 0);
    S.players[0].b.x = S.players[1].b.x = FX(5);
    left = S.bonus.left;
    step_n(&S, 0, 0, 20 * STEPS_PER_SECOND);
    CHECK(S.bonus.left < left || S.bonus.next > 0); /* it took some, or the whole round */
    CHECK(S.bonus.berries[0] == 0 && S.bonus.berries[1] == 0);
}

/* Berget's: each new round lays the stones back where they lay */
static void test_bonus_stones_back(void)
{
    fx x0;
    CHECK(level_load(&L, BONUS_LEVELS[4].data, *BONUS_LEVELS[4].size) == 0);
    game_init(&S, &L, 6);
    CHECK(S.stone_count > 0);
    x0 = S.stones[0].x;
    S.stones[0].x += FX(120);
    S.bonus.left = 1;
    S.bonus.next = 1;
    step_n(&S, 0, 0, 1);
    CHECK(S.stones[0].x == x0);
}

/* Kullen's: a shelf that comes down rains strawberries outside the round, and wakes a vittra */
static void test_bonus_rain(void)
{
    int k, i, rain = 0, vittror = 0, left, had;
    CHECK(level_load(&L, BONUS_LEVELS[5].data, *BONUS_LEVELS[5].size) == 0);
    game_init(&S, &L, 3);
    CHECK(S.cave_count > 0);
    for (i = 0; i < MAX_CREATURES; i++)
        if (S.creatures[i].active && S.creatures[i].type == CREATURE_VITTRA) vittror--;
    /* the two well away from the shelf, so no strawberry falls into a hand */
    for (k = 0; k < S.player_count; k++) S.players[k].b.x = FX(S.caves[0].x1 + 200 + 60 * k);
    cave_disturb(&S, FX((S.caves[0].x0 + S.caves[0].x1) / 2), FX(S.ground_y - 10));
    for (k = 0; k < CAVE_CREAK_TICKS + 2 && S.caves[0].phase != CAVE_FALL; k++) game_step(&S, (input_t[2]){ 0, 0 });
    CHECK(S.caves[0].phase == CAVE_FALL);
    for (i = 0; i < MAX_PICKUPS; i++)
        if (S.pickups[i].active && S.pickups[i].flower == 1) {
            rain++;
            CHECK(S.pickups[i].x >= FX(S.caves[0].x0) && S.pickups[i].x <= FX(S.caves[0].x1));
        }
    for (i = 0; i < MAX_CREATURES; i++)
        if (S.creatures[i].active && S.creatures[i].type == CREATURE_VITTRA) vittror++;
    CHECK(rain == BONUS_RAIN && vittror == 1);
    /* picking one of them leaves the round as it was */
    left = S.bonus.left;
    had = S.bonus.berries[0];
    for (i = 0; i < MAX_PICKUPS; i++)
        if (S.pickups[i].active && S.pickups[i].flower == 1) {
            bonus_berry(&S, 0, &S.pickups[i]);
            break;
        }
    CHECK(S.bonus.left == left && S.bonus.berries[0] == had + 1);
    /* the next round comes: the rain lies where it fell, and the round is laid out anew */
    S.bonus.next = 1;
    game_step(&S, (input_t[2]){ 0, 0 });
    rain = 0;
    for (i = 0; i < MAX_PICKUPS; i++)
        if (S.pickups[i].active && S.pickups[i].flower == 1) rain++;
    /* (one of the new round may have been laid in a hand) */
    CHECK(rain == BONUS_RAIN - 1 && S.bonus.left >= BONUS_ROUND - 1 && lying() == S.bonus.left + BONUS_RAIN - 1);
    /* when the time is up it is gone with the rest */
    S.bonus.t = 1;
    game_step(&S, (input_t[2]){ 0, 0 });
    CHECK(S.bonus.over && lying() == 0);
}

/* the easy setting holds in a bonus level too */
static void test_bonus_easy(void)
{
    progress_t p;
    memset(&p, 0, sizeof p);
    p.level = p.region_level = 3;
    p.bonus_open = 1;
    CHECK(campaign_play_bonus(&C, &p, 1, 5) == 0);
    campaign_set_easy(&C, 1);
    turn();
    CHECK(C.mode == CAMP_BONUS && C.easy && C.game.easy == 1);
    CHECK(campaign_play_bonus(&C, &p, 1, 5) == 0);
    turn();
    CHECK(C.mode == CAMP_BONUS && !C.game.easy);
}

/* Myren's: half the wisps hang over strawberries on firm ground, the others over the pool */
static void test_bonus_wisps(void)
{
    int k, i, j = 0, over_berry = 0, over_pool = 0;
    CHECK(level_load(&L, BONUS_LEVELS[3].data, *BONUS_LEVELS[3].size) == 0);
    game_init(&S, &L, 4);
    for (k = 0; k < 5 * STEPS_PER_SECOND; k++) game_step(&S, (input_t[2]){ 0, 0 });
    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &S.creatures[i];
        int near = 0, m;
        if (!e->active || e->type != CREATURE_WISP) continue;
        for (m = 0; m < MAX_PICKUPS; m++) {
            const pickup_t *f = &S.pickups[m];
            if (f->active && fx_abs(game_dx(&S, f->x, e->home_x)) < FX(4) && over_water(&S, f->x) < 0) near = 1;
        }
        if (j % 2 == 0) over_berry += near;
        else {
            over_pool += over_water(&S, e->home_x) >= 0;
            for (m = 0; m < MAX_PICKUPS; m++) /* and no strawberry under it */
                CHECK(!S.pickups[m].active || fx_abs(game_dx(&S, S.pickups[m].x, e->home_x)) >= FX(20));
        }
        j++;
    }
    CHECK(j == 3 && over_berry == 2 && over_pool == 1);
}

/* Kullen's: the cat takes the last strawberry of a round, and the next round still comes */
static void test_bonus_cat_takes_last(void)
{
    int i, f = -1, rounds;
    CHECK(level_load(&L, BONUS_LEVELS[5].data, *BONUS_LEVELS[5].size) == 0);
    game_init(&S, &L, 3);
    no_creatures();
    for (i = 0; i < MAX_PICKUPS; i++)
        if (S.pickups[i].active && S.pickups[i].flower != 1) {
            if (f < 0) f = i;
            else S.pickups[i].active = 0; /* the players picked the others */
        }
    CHECK(f >= 0);
    S.bonus.left = 1;
    rounds = S.bonus.rounds;
    bonus_stolen(&S, &S.pickups[f]);
    step_n(&S, 0, 0, 2);
    CHECK(S.bonus.left > 0 && lying() > 0 && S.bonus.rounds == rounds); /* a new round, and no voice */
}

/* the trio: Stina's strawberries count toward the spare horses too */
static void test_bonus_trio_horses(void)
{
    int i;
    carry_t c;
    CHECK(level_load(&L, BONUS_LEVELS[0].data, *BONUS_LEVELS[0].size) == 0);
    memset(&c, 0, sizeof c);
    c.pair = PAIR_ALL;
    game_init_carry(&S, &L, 4, &c);
    CHECK(S.player_count == 3);
    no_creatures();
    S.bonus.berries[2] = BONUS_HORSE_EVERY - 1;
    for (i = 0; i < MAX_PICKUPS && !S.pickups[i].active; i++) {}
    CHECK(i < MAX_PICKUPS);
    bonus_berry(&S, 2, &S.pickups[i]);
    CHECK(S.bonus.berries[2] == BONUS_HORSE_EVERY && S.bonus.horses == 1);
}

const test_case BONUS_TESTS[] = {
    { "Kullen's bonus: the cat takes a round's last strawberry, and the next round comes", test_bonus_cat_takes_last },
    { "the trio's bonus: the third one's strawberries win spare horses", test_bonus_trio_horses },
    { "Kullen's bonus: a shelf rains strawberries and wakes a vittra", test_bonus_rain },
    { "the easy setting in a bonus level", test_bonus_easy },
    { "Skogen bonus: strawberries on the beat", test_bonus_beat },
    { "Kullen bonus: the cat steals strawberries", test_bonus_cat_steals },
    { "Berget bonus: stones laid back each round", test_bonus_stones_back },
    { "Myren's bonus: every other wisp leads out over the pool", test_bonus_wisps },
    { "Berget's bonus: the roofs fall on the beat", test_bonus_rocks_beat },
    { "the other regions' bonus levels", test_region_bonus },
    { "Tjärnen's bonus: the pads on twice the beat", test_bonus_lilies },
    { "a round not picked in time withers", test_bonus_round_wither },
    { "the bonus level in Trädgården", test_bonus_level },
    { "the bonus level loops, and the night stands still", test_bonus_loop },
    { "a wreath carries whoever stands on it", test_bonus_wreath },
    { "strawberries in rounds, and spare horses", test_bonus_rounds },
    { "the cat knocks strawberries away, not horses", test_bonus_cat },
    { "the hourglass runs out", test_bonus_time },
    { "a spare horse comes running", test_spare_horse },
    { "two computer players pick strawberries", test_bonus_bots },
    { "a full bouquet opens the bonus level", test_bonus_campaign },
    { "a bonus level again from the title", test_bonus_from_title },
    { 0, 0 },
};

/* Skogen (region 2): Skogsrået and the paths that lead wrong (core/rade.c). */
#include <string.h>
#include "test.h"
#include "bot.h"
#include "campaign.h"

static level_t L;
static game_state S;

static void forest(int nth, uint32_t seed)
{
    int k = first_level_of(2) + nth, i;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, seed);
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0; /* only her */
}

static int said(string_id id)
{
    int i;
    for (i = 0; i < S.event_count; i++)
        if (S.events[i].type == EV_TEXT && S.events[i].id == (int32_t)id) return 1;
    return 0;
}

static int flowers_lying(void)
{
    int i, n = 0;
    for (i = 0; i < MAX_PICKUPS; i++)
        if (S.pickups[i].active && S.pickups[i].kind == PICKUP_FLOWER) n++;
    return n;
}

static void test_forest_levels(void)
{
    forest(0, 1);
    CHECK(L.region == 2 && L.background == 2 && L.kind == LEVEL_PLATFORM);
    CHECK(LEVELS[first_level_of(2)].page == PAGE_SKOGEN && LEVELS[first_level_of(2) + 1].page == PAGE_FROET && LEVELS[first_level_of(2) + 2].page == PAGE_RADET);
    CHECK(L.rade_count == 3 && S.rade.count == 3 && S.rade.phase == RADE_AWAY && !S.rade.meet);
    CHECK(L.wrong_count == 3 && S.wrong_count == 3 && S.wrongs[0].x0 == 1300 && S.wrongs[0].x1 == 1900);
    CHECK(L.seed_count == 2 && S.seed_count == 2 && S.seeds[0].x == 1960 && S.seeds[0].y == 380);
    CHECK(L.wind_count == 2 && S.winds[0].x0 == 2000 && S.winds[0].y0 == 110 && S.winds[0].x1 == 2120 && S.winds[0].lift == 130);
    forest(2, 1);
    CHECK(L.kind == LEVEL_RADE && S.rade.meet && S.rade.phase == RADE_SING && S.moss.escaped);
    CHECK(game_hud_message(&S) == STR_RADE_MEET_TIP);
    /* the order of the game: Trädgården, Skogen, Tjärnen */
    CHECK(first_level_of(1) < first_level_of(2) && first_level_of(2) < first_level_of(3));
}

/* following a path of logs to its end: round in a ring, back where it began */
static void test_wrong_path(void)
{
    int n = 0;
    forest(0, 2);
    S.players[1].b.x = FX(1700); /* Majken below on the ground */
    S.players[0].b.x = FX(1860);
    S.players[0].b.y = FX(236);
    S.players[0].b.ground = 1;
    while (S.players[0].b.x > FX(1500) && n++ < 200) step_n(&S, IN_RIGHT, IN_RIGHT, 1);
    CHECK(S.players[0].b.x < FX(1320) && said(STR_WRONG_PATH));
    printf("    back at x %.0f after %.1f s on the path\n", px(S.players[0].b.x), (double)n / STEPS_PER_SECOND);
    /* below it, on the ground, the way is right */
    n = 0;
    while (S.players[1].b.x < FX(2000) && n++ < 400) step_n(&S, 0, IN_RIGHT, 1);
    CHECK(S.players[1].b.x >= FX(2000));
}

/* she rises behind the leader and draws the one who has strayed */
static void rade_ready(uint32_t seed)
{
    int n = 0;
    forest(0, seed);
    S.moss.b.x = FX(2900);
    S.players[0].b.x = FX(2150 + RADE_SHOW + 10); /* Lasse ahead */
    S.players[1].b.x = FX(2050); /* Majken behind, by her stop */
    step_n(&S, 0, 0, 1);
    CHECK(S.rade.phase == RADE_RISE && S.rade.x == FX(2150) && S.rade.face == -1);
    while (S.rade.victim < 0 && n++ < 200) step_n(&S, 0, 0, 1);
    CHECK(S.rade.phase == RADE_SING && S.rade.victim == PLAYER_MAJKEN);
    CHECK(rade_lure(&S, PLAYER_MAJKEN) == 1 && rade_lure(&S, PLAYER_LASSE) == 0);
    CHECK(game_hud_message(&S) == STR_RADE_TIP);
}

static void test_rade_draws(void)
{
    int n = 0;
    fx x0;
    rade_ready(3);
    x0 = S.players[1].b.x;
    /* she walks to her even jumping and attacking, and holding back only slows her */
    step_n(&S, 0, IN_LEFT | IN_JUMP | IN_ATTACK, STEPS_PER_SECOND);
    CHECK(S.players[1].b.x > x0 && S.players[1].b.ground && count_projectiles(&S, PROJ_SEED) == 0);
    printf("    holding back: %.0f px in 1 s\n", px(S.players[1].b.x - x0));
    CHECK(S.players[1].b.x - x0 < FX(30));
    while (S.players[1].horses == MAX_HORSES && n++ < 20 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    printf("    she has her after %.1f s more\n", (double)n / STEPS_PER_SECOND);
    CHECK(S.players[1].horses == MAX_HORSES - 1 && S.rade.victim < 0 && S.rade.free_t[1] > 0);
    CHECK(S.players[1].b.x < S.rade.x); /* thrown back from her */
}

static void test_rade_hand(void)
{
    int n = 0;
    rade_ready(4);
    while (S.rade.victim >= 0 && n++ < 10 * STEPS_PER_SECOND) step_n(&S, IN_LEFT, 0, 1);
    CHECK(S.rade.victim < 0 && S.players[1].horses == MAX_HORSES && S.rade.free_t[1] > 0);
    printf("    Lasse took her hand after %.1f s\n", (double)n / STEPS_PER_SECOND);
    /* together they are safe */
    step_n(&S, 0, 0, RADE_FREE_TICKS + 5);
    CHECK(S.rade.victim < 0);
}

static void test_rade_steel(void)
{
    int n = 0, f0;
    rade_ready(5);
    f0 = flowers_lying();
    S.players[0].b.x = S.rade.x + FX(45); /* the key is swung close */
    step_n(&S, IN_LEFT, 0, 1);
    step_n(&S, IN_ATTACK, 0, 1);
    while (S.rade.phase == RADE_SING && n++ < 3 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.rade.phase == RADE_FLEE && S.rade.victim < 0 && flowers_lying() == f0 + 1);
    step_n(&S, 0, 0, RADE_FLEE_TICKS + 1);
    CHECK(S.rade.phase == RADE_AWAY && S.rade.stop == 1);
}

/* the meeting: steel at her front makes her laugh, in her back it counts */
static void test_rade_meeting(void)
{
    int n = 0, i;
    forest(2, 6);
    S.rade.listen_t = 100000;
    S.players[0].b.x = FX(250);
    S.players[1].b.x = FX(450); /* behind her */
    S.rade.free_t[0] = 100000; /* Lasse stands his ground: she does not draw him */
    step_n(&S, IN_RIGHT, IN_LEFT, 1);
    CHECK(S.rade.face == -1);
    step_n(&S, IN_ATTACK, 0, 1);
    while (S.rade.laugh_cool == 0 && n++ < 2 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.rade.hits == 0 && S.rade.laugh_cool > 0);
    S.players[0].b.x = FX(250);
    S.players[1].b.x = FX(450);
    n = 0;
    step_n(&S, 0, IN_LEFT, 1);
    step_n(&S, 0, IN_ATTACK, 1);
    while (S.rade.hits == 0 && n++ < 2 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.rade.hits == 1 && S.rade.phase == RADE_HURT);
    /* out again by the next spot */
    n = 0;
    while (S.rade.phase != RADE_SING && n++ < 10 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.rade.x == FX(220));
    /* twice more in the back, and she flees with the cowbell */
    for (i = 0; i < 2; i++) {
        S.rade.phase = RADE_SING;
        S.rade.face = -1;
        S.players[1].b.x = S.rade.x + FX(100);
        CHECK(rade_hit(&S, S.rade.x, FX(L.ground_y - RADE_HIT_Y), PLAYER_MAJKEN));
    }
    CHECK(S.rade.hits == RADE_HITS && S.rade.phase == RADE_GIVEN);
    n = 0;
    while (!S.cleared && n++ < 10 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.cleared && S.sounds_found == 1);
}

/* after the first hit, a false twin of leaves stands across the clearing, looking the other way:
   its back counts for nothing, it blows apart, and she turns to look at whoever was fooled */
static void test_rade_twin(void)
{
    int n = 0;
    forest(2, 6);
    CHECK(!S.rade.twin);
    S.rade.listen_t = 100000;
    S.players[0].b.x = FX(250);
    S.players[1].b.x = FX(450);
    CHECK(rade_hit(&S, S.rade.x, FX(L.ground_y - RADE_HIT_Y), PLAYER_MAJKEN) && S.rade.hits == 1);
    while (S.rade.phase != RADE_SING && n++ < 10 * STEPS_PER_SECOND) step_n(&S, 0, 0, 1);
    CHECK(S.rade.twin && S.rade.twin_x == FX(L.length - 220));
    S.rade.face = -1;
    S.players[1].b.x = S.rade.x + FX(100); /* Majken behind her, so the twin looks at her */
    S.rade.victim = -1;
    CHECK(rade_hit(&S, S.rade.twin_x, FX(L.ground_y - RADE_HIT_Y), PLAYER_MAJKEN));
    CHECK(!S.rade.twin && S.rade.hits == 1 && S.rade.phase == RADE_TURN);
}

/* now and then she turns to listen to the forest: her back to the nearest player */
static void test_rade_listens(void)
{
    forest(2, 7);
    S.rade.listen_t = 2;
    step_n(&S, 0, 0, 2);
    CHECK(S.rade.phase == RADE_LISTEN && S.rade.face == 1 && S.rade.victim < 0);
    S.players[0].b.x = FX(200);
    CHECK(rade_hit(&S, S.rade.x, FX(L.ground_y - RADE_HIT_Y), PLAYER_LASSE) && S.rade.hits == 1);
}

/* a game saved before Skogen came between Trädgården and Tjärnen goes on where it was */
/* A save as the versions before 3 wrote it: seven words, the levels by their places. */
static void old_pack(uint8_t b[PROGRESS_BYTES_OLD], int32_t level, int32_t region_level, int32_t version)
{
    int32_t v[7];
    int i;
    memset(v, 0, sizeof v);
    v[0] = level; v[1] = 1000; v[3] = region_level; v[6] = version;
    memcpy(b, "MSNS", 4);
    for (i = 0; i < 7; i++) {
        b[4 + i * 4] = (uint8_t)((uint32_t)v[i] >> 24);
        b[5 + i * 4] = (uint8_t)((uint32_t)v[i] >> 16);
        b[6 + i * 4] = (uint8_t)((uint32_t)v[i] >> 8);
        b[7 + i * 4] = (uint8_t)v[i];
    }
}

static void test_old_save(void)
{
    progress_t p, q;
    uint8_t b[PROGRESS_BYTES];
    old_pack(b, 2, 2, 1); /* Tjärnen 3-1 then */
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES_OLD) == 0 && q.level == first_level_of(3) && q.region_level == first_level_of(3));
    old_pack(b, 1, 1, 1);
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES_OLD) == 0 && LEVELS[q.level].id == 0x12 && q.region_level == q.level); /* the chase, 1-3 since the wheelbarrow */
    old_pack(b, 4, 4, 2);
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES_OLD) == 0 && q.level == first_level_of(3) && q.bonus_open == 0);
    /* version 3 keeps the levels by their ids, and the bonus levels */
    memset(&p, 0, sizeof p);
    p.level = 7;
    p.region_level = 7;
    p.bonus_open = 1;
    p.voices = 5;
    p.spare = 2;
    progress_pack(&p, b);
    CHECK(b[7] == LEVELS[7].id);
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == 0 && memcmp(&p, &q, sizeof p) == 0);
}

/* the computer players get through both levels */
static void test_forest_bots(void)
{
    static const bot_persona *const P[][2] = { { &BOT_EXPERIENCED, &BOT_EXPERIENCED }, { &BOT_BEGINNER, &BOT_COMPANION },
                                              { &BOT_CHILD, &BOT_COMPANION } };
    int lvl, p;
    for (lvl = 0; lvl < 2; lvl++)
        for (p = 0; p < 3; p++) {
            bot_t b[2];
            int k, n = 0, k2 = first_level_of(2) + lvl, rings = 0, has = 0;
            CHECK(level_load(&L, LEVELS[k2].data, *LEVELS[k2].size) == 0);
            game_init(&S, &L, 21 + p);
            for (k = 0; k < 2; k++) bot_init(&b[k], P[p][k], k, 21 + p);
            while (!S.cleared && !S.lost && n++ < 5 * 60 * STEPS_PER_SECOND) {
                input_t in[2];
                for (k = 0; k < 2; k++) in[k] = bot_input(&b[k], &S);
                game_step(&S, in);
                rings += said(STR_WRONG_PATH);
                has += said(STR_RADE_HAS);
            }
            printf("    2-%d %s + %s: %s after %d s, %d + %d horses, %d rings, caught %d times, %d hits\n", lvl + 1,
                   P[p][0]->name, P[p][1]->name, S.cleared ? "done" : S.lost ? "lost" : "not done", n / STEPS_PER_SECOND,
                   (int)S.players[0].horses, (int)S.players[1].horses, rings, has, (int)S.rade.hits);
            if (p == 0) CHECK(S.cleared);
        }
}

/* ---------------------------------------------------------------- the giant dandelion seed */

static int projectiles_out(void)
{
    int i, n = 0;
    for (i = 0; i < MAX_PROJECTILES; i++) n += S.projectiles[i].active;
    return n;
}

/* a flat level with one seed just right of Lasse, and nobody else about */
static void seed_ground(void)
{
    int i;
    flat_level(&L);
    game_init(&S, &L, 1);
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0;
    S.seed_count = 1;
    S.seeds[0].x = px(S.players[0].b.x) + 30;
    S.seeds[0].y = L.ground_y;
    S.seeds[0].regrow = 0;
}

/* Lasse jumps (holding jump `hold` steps, or until he lands) and falls back; the fastest fall
   on the way, and the steps in the air */
static fx fall_after_jump(int hold, int steps, int *air)
{
    fx most = 0;
    int i, landed = 0;
    *air = 0;
    for (i = 0; i < steps; i++) {
        if (i > 0 && S.players[0].b.ground) landed = 1;
        step_n(&S, i < hold && !landed ? IN_JUMP : 0, 0, 1);
        if (S.players[0].b.vy > most) most = S.players[0].b.vy;
        if (!S.players[0].b.ground) (*air)++;
    }
    return most;
}

/* blinking after the bubble let go one takes a seed as ever; knocked, one does not */
static void test_seed_in_bubble_grace(void)
{
    seed_ground();
    S.seeds[0].x = px(S.players[0].b.x);
    S.players[0].hurt = HURT_TICKS;
    step_n(&S, 0, 0, 3);
    CHECK(S.players[0].seed == 0 && S.seeds[0].regrow == 0);
    S.players[0].hurt = S.players[0].grace = BUBBLE_GRACE;
    step_n(&S, 0, 0, 1);
    CHECK(S.players[0].hurt > 0 && S.players[0].seed > 0 && S.seeds[0].regrow > 0);
}

static void test_seed_take_and_glide(void)
{
    int air_glide, air_plain;
    fx fall;
    seed_ground();
    step_n(&S, IN_RIGHT, 0, 20);
    CHECK(S.players[0].seed > 0 && S.seeds[0].regrow > 0);
    CHECK(S.players[1].seed == 0);
    step_n(&S, 0, 0, 10);
    /* holding jump: the fall never goes over GLIDE_FALL, and the jump lasts much longer */
    fall = fall_after_jump(200, 200, &air_glide);
    CHECK(fall <= GLIDE_FALL);
    CHECK(S.players[0].b.ground);
    fall = fall_after_jump(1, 200, &air_plain); /* let go of jump at once: an ordinary jump */
    CHECK(fall > GLIDE_FALL * 3);
    CHECK(air_glide > air_plain * 3 / 2);
    /* without a seed holding jump changes nothing */
    S.players[0].seed = 0;
    S.seeds[0].regrow = SEED_REGROW_TICKS; /* (he stands by it) */
    fall = fall_after_jump(200, 200, &air_glide);
    CHECK(air_glide <= air_plain + 1 && fall > GLIDE_FALL * 3);
    /* the seed opens again after a while, and runs out after SEED_CARRY_TICKS */
    step_n(&S, 0, 0, SEED_REGROW_TICKS);
    CHECK(S.seeds[0].regrow == 0 || S.players[0].seed > 0);
    S.players[0].seed = 5;
    S.players[0].b.x += FX(200); /* away from the seed, or he takes the new one */
    step_n(&S, 0, 0, 4);
    CHECK(S.players[0].seed == 1);
    step_n(&S, 0, 0, 1);
    CHECK(S.players[0].seed == 0 && said(STR_SEED_GONE));
}

/* In 2-1: take the seed, glide up the updraft and over onto the treetop with the berry. */
static void test_seed_treetop(void)
{
    int i, up = 0;
    forest(0, 1);
    S.players[0].b.x = FX(1900);
    S.players[1].b.x = FX(1870);
    for (i = 0; i < 600 && !(S.players[0].b.ground && S.players[0].b.y == FX(160)); i++) {
        fx x = S.players[0].b.x;
        input_t k = 0;
        if (S.players[0].seed == 0) k = IN_RIGHT; /* to the seed */
        else if (!up && S.players[0].b.y > FX(130)) /* into the wind, gliding, and keep in it */
            k = IN_JUMP | (x < FX(2040) ? IN_RIGHT : x > FX(2070) ? IN_LEFT : 0);
        else {
            up = 1;
            k = IN_RIGHT | (x < FX(2150) ? IN_JUMP : 0); /* over the treetop, then down onto it */
        }
        step_n(&S, k, 0, 1);
    }
    CHECK(S.players[0].b.ground && S.players[0].b.y == FX(160));
    CHECK(px(S.players[0].b.x) > 2100 && px(S.players[0].b.x) < 2240);
}

/* A downdraft (negative lift) presses a glider down faster than a plain glide. */
static void test_seed_downdraft(void)
{
    fx plain, pressed;
    seed_ground();
    S.players[0].seed = SEED_CARRY_TICKS;
    S.players[0].b.y = FX(150);
    S.players[0].b.ground = 0;
    step_n(&S, IN_JUMP, 0, 40);
    plain = S.players[0].b.vy;
    seed_ground();
    S.wind_count = 1;
    S.winds[0].x0 = px(S.players[0].b.x) - 60;
    S.winds[0].x1 = px(S.players[0].b.x) + 60;
    S.winds[0].y0 = 100;
    S.winds[0].y1 = L.ground_y + 10;
    S.winds[0].lift = -130;
    S.players[0].seed = SEED_CARRY_TICKS;
    S.players[0].b.y = FX(150);
    S.players[0].b.ground = 0;
    step_n(&S, IN_JUMP, 0, 40);
    pressed = S.players[0].b.vy;
    CHECK(pressed > plain);
    CHECK(pressed <= VEL(130) + FX_ONE / 8);
}

static void test_seed_wind(void)
{
    int i;
    fx top = FX(1000);
    seed_ground();
    S.wind_count = 1;
    S.winds[0].x0 = px(S.players[0].b.x) - 40;
    S.winds[0].x1 = px(S.players[0].b.x) + 40;
    S.winds[0].y0 = 120;
    S.winds[0].y1 = L.ground_y + 10;
    S.winds[0].lift = 80;
    S.players[0].seed = SEED_CARRY_TICKS;
    /* gliding in the updraft lifts him to its top, far over a jump's height */
    for (i = 0; i < 300; i++) {
        step_n(&S, IN_JUMP, 0, 1);
        if (S.players[0].b.y < top) top = S.players[0].b.y;
    }
    CHECK(px(top) < 140);
    CHECK(px(S.players[0].b.y) > 100 && px(S.players[0].b.y) < 150); /* hovers at the top */
    /* letting go of jump: down he comes */
    step_n(&S, 0, 0, 100);
    CHECK(S.players[0].b.ground);
    /* with Majken on his shoulders it lifts half as fast */
    S.players[1].riding = 1;
    S.players[1].seed = SEED_CARRY_TICKS;
    S.players[0].seed = 0;
    top = S.players[0].b.y;
    step_n(&S, IN_JUMP, 0, 60);
    CHECK(S.players[0].b.glide == 2 && S.players[0].b.vy >= -VEL(40) - FX_ONE / 8);
    CHECK(S.players[0].b.y < top);
}

static void test_seed_hands(void)
{
    seed_ground();
    S.players[0].seed = SEED_CARRY_TICKS;
    step_n(&S, IN_ATTACK, 0, 1); /* attack lets go, and throws nothing */
    CHECK(S.players[0].seed == 0 && projectiles_out() == 0);
    CHECK(said(STR_SEED_GONE));
    step_n(&S, 0, 0, 30);
    step_n(&S, IN_ATTACK, 0, 1); /* empty hands throw again */
    CHECK(projectiles_out() == 1);
    /* a knock blows it away */
    S.players[1].seed = SEED_CARRY_TICKS;
    player_hurt(&S, 1, S.players[1].b.x + FX(10));
    CHECK(S.players[1].seed == 0);
    /* nobody can take a seed while hurt, and Mosslurven glides never */
    CHECK(S.moss.b.glide == 0);
}

const test_case FOREST_TESTS[] = {
    { "Skogen's levels load", test_forest_levels },
    { "a path that leads wrong goes in a ring", test_wrong_path },
    { "Skogsrået draws the one who strayed", test_rade_draws },
    { "a hand frees the one she draws", test_rade_hand },
    { "steel makes her turn and flee", test_rade_steel },
    { "the meeting: only her back counts", test_rade_meeting },
    { "the meeting: her false twin is only leaves", test_rade_twin },
    { "the meeting: she listens to the forest", test_rade_listens },
    { "an old save goes on where it was", test_old_save },
    { "the computer gets through Skogen", test_forest_bots },
    { "a giant dandelion seed: taking it and gliding", test_seed_take_and_glide },
    { "a giant dandelion seed: taken while blinking out of a bubble", test_seed_in_bubble_grace },
    { "an updraft lifts the one gliding", test_seed_wind },
    { "a downdraft presses the one gliding down", test_seed_downdraft },
    { "2-1: up to the treetop under the seed", test_seed_treetop },
    { "both hands on the seed's stalk", test_seed_hands },
    { 0, 0 }
};

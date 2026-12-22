/* Myren (region 4): the dark, the lantern (core/bog.c), the quaking moss mats and the
   will-o'-wisps. */
#include <string.h>
#include "test.h"
#include "campaign.h"
#include "bot.h"

static level_t L;
static game_state S;

static void bog(uint32_t seed)
{
    int k = first_level_of(4), i;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, seed);
    for (i = 0; i < MAX_CREATURES; i++) S.creatures[i].active = 0;
}

static int said(string_id id)
{
    int i;
    for (i = 0; i < S.event_count; i++)
        if (S.events[i].type == EV_TEXT && S.events[i].id == (int32_t)id) return 1;
    return 0;
}

static int first_mat(void)
{
    int i;
    for (i = 0; i < S.lily_count; i++)
        if (S.lilies[i].beat == LILY_SOFT) return i;
    return -1;
}

static void test_bog_level(void)
{
    int k = first_level_of(4), i, mats = 0, wisps = 0;
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, 1);
    CHECK(L.region == 4 && L.background == 5 && L.kind == LEVEL_PLATFORM && LEVELS[k].page == PAGE_MYREN);
    CHECK(L.dark && S.dark && L.lantern_x == 270 && L.lantern_y == 380);
    CHECK(S.lantern_holder == -1 && S.lantern_x == FX(270) && S.lantern_y == FX(380));
    for (i = 0; i < S.lily_count; i++)
        if (S.lilies[i].beat == LILY_SOFT && S.lilies[i].depth == 0) mats++;
    for (i = 0; i < MAX_CREATURES; i++)
        if (S.creatures[i].active && S.creatures[i].type == CREATURE_WISP) wisps++;
    CHECK(mats == S.lily_count && mats >= 8);
    CHECK(wisps >= 4 && S.water_count == 4 && L.check_count == 2);
    /* after Tjärnen, and a level without dark has no lantern */
    CHECK(first_level_of(3) < first_level_of(4));
    level_load(&L, LEVELS[0].data, *LEVELS[0].size);
    game_init(&S, &L, 1);
    CHECK(!S.dark && S.lantern_holder == -2);
}

/* standing on a moss mat: it sinks, then gives way and the figure goes in; empty, it comes up */
static void test_moss_mat(void)
{
    int m, t = 0, fell = 0, under = 0;
    bog(3);
    m = first_mat();
    CHECK(m >= 0);
    S.players[0].b.x = FX(S.lilies[m].x + 35);
    S.players[0].b.y = FX(L.ground_y + WATER_BELOW);
    S.players[0].b.ground = 1;
    S.players[1].b.x = FX(100);
    step_n(&S, 0, 0, 1);
    CHECK(S.players[0].b.ground);
    while (t < 200 && !fell) {
        step_n(&S, 0, 0, 1);
        t++;
        if (S.players[0].horses < MAX_HORSES) fell = 1;
        if (S.lilies[m].depth == LILY_DEPTH) under = 1;
        if (t == 40) CHECK(S.lilies[m].depth > 2 && S.lilies[m].depth <= GUNGFLY_HOLD_DEPTH && S.players[0].b.ground);
        if (t == 40) CHECK(lily_trembles(&S, &S.lilies[m]));
    }
    /* about 1.6 s to stand on it */
    CHECK(fell && t > 60 && t < 110);
    CHECK(under);
    /* the figure is out of the water again (a horse poorer); the mat comes up */
    step_n(&S, 0, 0, 3 * STEPS_PER_SECOND);
    CHECK(S.lilies[m].depth == 0 && S.players[0].horses == MAX_HORSES - 1);
}

/* hopping on in time: a mat holds a moment, so one who keeps going gets across. The bot is the
   player here: it never waits on a mat, it only picks its hop */
static void test_moss_mat_crossing(void)
{
    bot_t a, b;
    int n = 0;
    bog(4);
    bot_init(&a, &BOT_EXPERIENCED, PLAYER_LASSE, 1);
    bot_init(&b, &BOT_EXPERIENCED, PLAYER_MAJKEN, 2);
    S.players[0].b.x = FX(S.waters[0].x0 - 60);
    S.players[1].b.x = FX(S.waters[0].x0 - 100);
    while (S.players[1].b.x < FX(S.waters[0].x1 + 40) && n++ < 1500) {
        input_t in[NUM_PLAYERS];
        in[0] = bot_input(&a, &S);
        in[1] = bot_input(&b, &S);
        game_step(&S, in);
    }
    CHECK(S.players[0].b.x >= FX(S.waters[0].x1 + 40) && S.players[1].b.x >= FX(S.waters[0].x1 + 40));
    CHECK(S.players[0].horses == MAX_HORSES && S.players[1].horses == MAX_HORSES);
}

/* blinking after the bubble let go one takes the lantern as ever; knocked, one does not */
static void test_lantern_in_bubble_grace(void)
{
    bog(5);
    S.tomte.count = 0;
    S.players[0].b.x = FX(250);
    S.players[1].b.x = FX(80);
    S.players[0].hurt = HURT_TICKS;
    step_n(&S, IN_RIGHT, 0, 1);
    CHECK(S.lantern_holder == -1);
    S.players[0].hurt = S.players[0].grace = BUBBLE_GRACE;
    step_n(&S, IN_RIGHT, 0, 1);
    CHECK(S.players[0].hurt > 0 && S.lantern_holder == PLAYER_LASSE);
}

/* the lantern: taken with empty hands, carried, set down with attack, dropped by a knock */
static void test_lantern(void)
{
    int i, keys = 0;
    bog(5);
    S.tomte.count = 0; /* (his tip near the start would cover the lantern's) */
    S.players[0].b.x = FX(250);
    S.players[1].b.x = FX(80);
    step_n(&S, IN_RIGHT, 0, 1);
    CHECK(S.lantern_holder == PLAYER_LASSE && said(STR_LANTERN_TAKEN));
    CHECK(game_hud_message(&S) == STR_LANTERN_TIP);
    step_n(&S, IN_RIGHT, 0, 30);
    CHECK(S.lantern_x == S.players[0].b.x && S.lantern_y == S.players[0].b.y);
    /* the hand holds the lantern: no key; attack sets it down where he stands */
    step_n(&S, IN_ATTACK, 0, 1);
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (S.projectiles[i].active) keys++;
    CHECK(keys == 0 && S.lantern_holder == -1 && S.lantern_x == S.players[0].b.x);
    /* Majken takes it up; a knock makes her drop it */
    S.players[0].b.x = FX(700);
    S.players[1].b.x = S.lantern_x;
    step_n(&S, 0, 0, 1);
    CHECK(S.lantern_holder == PLAYER_MAJKEN);
    player_hurt(&S, PLAYER_MAJKEN, S.players[1].b.x + FX(20));
    CHECK(S.lantern_holder == -1);
    /* not taken while hurt and blinking */
    step_n(&S, 0, 0, 2);
    CHECK(S.lantern_holder == -1);
    /* the one who set it down takes it again only after walking away from it */
    bog(7);
    S.players[0].b.x = FX(270);
    S.players[1].b.x = FX(80);
    step_n(&S, 0, 0, 1);
    CHECK(S.lantern_holder == PLAYER_LASSE);
    step_n(&S, IN_ATTACK, 0, 1);
    step_n(&S, 0, 0, 10);
    CHECK(S.lantern_holder == -1);
    step_n(&S, IN_RIGHT, 0, 20);
    step_n(&S, IN_LEFT, 0, 20);
    CHECK(S.lantern_holder == PLAYER_LASSE);
}

/* the will-o'-wisp hangs in the air in a figure eight round its place */
static void test_wisp(void)
{
    creature_t *e = &S.creatures[0];
    fx minx = FX(9999), maxx = 0, miny = FX(9999), maxy = 0;
    int i;
    bog(6);
    e->active = 1;
    e->type = CREATURE_WISP;
    e->x = e->home_x = FX(2000);
    e->y = e->base_y = FX(290);
    e->platform = -1;
    S.players[0].b.x = FX(300);
    S.players[1].b.x = FX(200);
    for (i = 0; i < 300; i++) {
        step_n(&S, 0, 0, 1);
        if (e->x < minx) minx = e->x;
        if (e->x > maxx) maxx = e->x;
        if (e->y < miny) miny = e->y;
        if (e->y > maxy) maxy = e->y;
    }
    CHECK(maxx - minx > FX(2 * WISP_RX - 4) && maxx - minx <= FX(2 * WISP_RX) + FX_ONE);
    CHECK(maxy - miny > FX(2 * WISP_RY - 4) && maxy - miny <= FX(2 * WISP_RY) + FX_ONE);
    CHECK(CREATURE_FLIES(e) && CREATURE_DEFS[CREATURE_WISP].move == MOVE_HOVER);
    creature_stun(&S, e, STUN_FALL); /* only light: a knock goes through it */
    CHECK(e->stun == 0);
    creature_stun(&S, e, STUN_SLEEP);
    CHECK(e->stun > 0);
}

/* Steel goes through a will-o'-wisp; Majken's dandelion seeds drift up to it and put it
   to sleep, even hanging high over the water. */
static void test_wisp_only_seeds(void)
{
    creature_t *e = &S.creatures[0];
    int i, slept = 0;
    bog(6);
    e->active = 1;
    e->type = CREATURE_WISP;
    e->x = e->home_x = FX(860);
    e->y = e->base_y = FX(240);
    e->platform = -1;
    S.players[PLAYER_LASSE].b.x = FX(700); /* away from the lantern: free hands */
    S.players[PLAYER_MAJKEN].b.x = FX(720);
    S.players[PLAYER_LASSE].b.dir = S.players[PLAYER_MAJKEN].b.dir = 1;
    step_n(&S, IN_ATTACK, 0, 1); /* the key */
    step_n(&S, 0, 0, 60);
    CHECK(e->active && !e->gone && e->stun == 0);
    step_n(&S, 0, IN_ATTACK, 1); /* the dandelion */
    for (i = 0; i < 80 && !slept; i++) {
        step_n(&S, 0, 0, 1);
        if (e->stun > 0 && e->stun_kind == STUN_SLEEP) slept = 1;
    }
    CHECK(slept);
}

static void ring(uint32_t seed)
{
    int k = first_level_of(4) + 2; /* 4-3 since the ride on Bäckahästen */
    CHECK(level_load(&L, LEVELS[k].data, *LEVELS[k].size) == 0);
    game_init(&S, &L, seed);
}

static void run_to(int32_t phase)
{
    int n = 0;
    while (S.ring.phase != phase && n++ < 2000) step_n(&S, 0, 0, 1);
}

/* the ring dance: one picture in the dark, five lantern men, all within reach */
static void test_ring_level(void)
{
    int i, n;
    ring(1);
    CHECK(L.kind == LEVEL_RING && L.dark && LEVELS[first_level_of(4) + 1].page == PAGE_HASTEN && LEVELS[first_level_of(4) + 2].page == PAGE_RING);
    CHECK(S.ring.meet && S.ring.phase == RING_SHOW && S.ring.right >= 0 && S.ring.right < RING_LIGHTS && S.moss.escaped);
    CHECK(S.lantern_holder == -1);
    /* through the show and the dance, every lantern man stays in the picture at hand height */
    for (n = 0; n < 1200; n++) {
        step_n(&S, 0, 0, 1);
        for (i = 0; i < RING_LIGHTS; i++) {
            fx x, y;
            ring_light(&S, i, &x, &y);
            if (x < FX(120) || x > FX(540) || y < FX(L.ground_y - 110) || y > FX(L.ground_y - 2)) {
                CHECK(0);
                return;
            }
        }
    }
    /* the places stay a permutation through the swaps */
    {
        int seen = 0;
        for (i = 0; i < RING_LIGHTS; i++) seen |= 1 << S.ring.slot[i];
        CHECK(seen == (1 << RING_LIGHTS) - 1);
    }
}

/* hovering still they stand in a row with room between: from the gap beside each, a cone
   flying at it meets that one first, and a blow that reaches two counts for the nearer */
static void test_ring_row(void)
{
    uint32_t seed;
    for (seed = 1; seed <= 12; seed++) {
        int i, j, side, n;
        fx lx[RING_LIGHTS], ly[RING_LIGHTS];
        ring(seed);
        run_to(RING_STOP);
        step_n(&S, 0, 0, RING_ROW_TICKS + 1);
        CHECK(S.ring.phase == RING_STOP && S.ring.row == FX_ONE);
        for (i = 0; i < RING_LIGHTS; i++) ring_light(&S, i, &lx[i], &ly[i]);
        for (i = 0; i < RING_LIGHTS; i++)
            for (j = i + 1; j < RING_LIGHTS; j++) CHECK(fx_abs(lx[i] - lx[j]) >= FX(RING_ROW_GAP) - FX_ONE);
        for (i = 0; i < RING_LIGHTS; i++)
            for (side = -1; side <= 1; side += 2) {
                int got = -1;
                for (n = 0; n <= RING_BOT_THROW && got < 0; n += 2) {
                    fx x = lx[i] + side * FX(RING_BOT_THROW - n);
                    int64_t best = 0;
                    for (j = 0; j < RING_LIGHTS; j++) {
                        int64_t d = (int64_t)(lx[j] - x) * (lx[j] - x) + (int64_t)(ly[j] - ly[i]) * (ly[j] - ly[i]);
                        if (fx_within(lx[j] - x, ly[j] - ly[i], FX(RING_HIT_RADIUS)) && (got < 0 || d < best)) { got = j; best = d; }
                    }
                }
                CHECK(got == i);
            }
        /* the right one, struck where it hangs, counts */
        CHECK(ring_hit(&S, lx[S.ring.right], ly[S.ring.right], PLAYER_MAJKEN) && S.ring.phase == RING_RIGHT);
        /* back into the ring to show and dance */
        run_to(RING_DANCE);
        step_n(&S, 0, 0, RING_ROW_TICKS + 1);
        CHECK(S.ring.row == 0);
    }
}

/* only while they hover still does a pick count; a wrong one laughs and the dance starts again */
static void test_ring_picks(void)
{
    fx x, y;
    int wrong;
    ring(2);
    ring_light(&S, S.ring.right, &x, &y);
    CHECK(ring_hit(&S, x, y, PLAYER_LASSE) && S.ring.hits == 0 && S.ring.phase == RING_SHOW);
    CHECK(!ring_hit(&S, FX(10), FX(100), PLAYER_LASSE));
    run_to(RING_STOP);
    CHECK(S.ring.phase == RING_STOP && game_hud_message(&S) == STR_RING_TIP);
    wrong = (S.ring.right + 1) % RING_LIGHTS;
    ring_light(&S, wrong, &x, &y);
    CHECK(ring_hit(&S, x, y, PLAYER_MAJKEN) && S.ring.phase == RING_WRONG && S.ring.hits == 0 && S.ring.picked == wrong);
    run_to(RING_STOP);
    ring_light(&S, S.ring.right, &x, &y);
    CHECK(ring_hit(&S, x, y, PLAYER_MAJKEN) && S.ring.phase == RING_RIGHT && S.ring.hits == 1);
    /* a dance nobody picks in starts again */
    run_to(RING_STOP);
    step_n(&S, 0, 0, RING_STOP_TICKS + 1);
    CHECK(S.ring.phase == RING_SHOW || S.ring.phase == RING_DANCE);
}

/* the right one three times: they scatter, the whistle is found and the level is done */
static void test_ring_given(void)
{
    int k, n = 0;
    ring(3);
    for (k = 0; k < RING_HITS; k++) {
        fx x, y;
        run_to(RING_STOP);
        ring_light(&S, S.ring.right, &x, &y);
        CHECK(ring_hit(&S, x, y, PLAYER_LASSE));
    }
    CHECK(S.ring.phase == RING_GIVEN && S.ring.hits == RING_HITS);
    for (k = 0; k < MAX_SOUND_ITEMS; k++)
        if (S.sound_items[k].active) CHECK(S.sound_items[k].kind == SOUND_WHISTLE);
    while (!S.cleared && n++ < 400) step_n(&S, 0, 0, 1);
    CHECK(S.cleared && S.sounds_found == 1);
}

/* the lantern shows a face only close to its bearer */
static void test_ring_lantern(void)
{
    int i, shown = 0;
    fx x, y;
    ring(4);
    CHECK(!ring_revealed(&S, 0));
    run_to(RING_STOP);
    S.lantern_holder = PLAYER_LASSE;
    ring_light(&S, 2, &x, &y);
    S.players[0].b.x = x;
    for (i = 0; i < RING_LIGHTS; i++) shown += ring_revealed(&S, i);
    CHECK(ring_revealed(&S, 2) && shown <= 2);
}

/* from the first hit the ring now and then turns back the other way */
static void test_ring_turns(void)
{
    int n, back = 0;
    ring(4);
    S.ring.hits = 1;
    for (n = 0; n < 4 && !back; n++) {
        int i;
        run_to(RING_DANCE);
        for (i = 0; i < 30 * STEPS_PER_SECOND && S.ring.phase == RING_DANCE; i++) {
            step_n(&S, 0, 0, 1);
            if (S.ring.dir < 0) back = 1;
        }
        run_to(RING_SHOW);
    }
    CHECK(back);
    ring(4); /* before the first hit, never */
    run_to(RING_DANCE);
    for (n = 0; n < 30 * STEPS_PER_SECOND && S.ring.phase == RING_DANCE; n++) {
        step_n(&S, 0, 0, 1);
        CHECK(S.ring.dir == 1);
    }
}

/* ------------------------------------------------ the dream bridge (docs/planer/PLAN_DROMBRON.md) */

static campaign_t BC;

/* Myren 4-1 from its page, in the brave setting (brave) or not, with the bridge or not */
static void bog_campaign(int brave, int bridge, uint32_t seed)
{
    progress_t p;
    input_t none[2] = { 0, 0 }, jump[2] = { IN_JUMP, 0 };
    int i;
    memset(&p, 0, sizeof p);
    p.level = p.region_level = first_level_of(4);
    p.brave = brave;
    p.matches = brave ? BRAVE_MATCHES : 0;
    p.bridge = bridge;
    CHECK(campaign_continue(&BC, &p, seed) == 0);
    CHECK(BC.mode == CAMP_PAGE && BC.page == PAGE_MYREN);
    CHECK(campaign_page_more(&BC) == (brave ? STR_STORY_MYREN_BRAVE : STR_NONE));
    campaign_step(&BC, none); /* the key from the menu let go */
    campaign_step(&BC, jump);
    campaign_step(&BC, none);
    CHECK(BC.mode == CAMP_PLAY);
    for (i = 0; i < MAX_CREATURES; i++) BC.game.creatures[i].active = 0;
    for (i = 0; i < 60; i++) campaign_step(&BC, none); /* down on the ground */
}

/* the hölje: the last water of 4-1, and how many of its pads are of a kind */
static int holje_of(const game_state *g)
{
    int w;
    for (w = 0; w < g->water_count; w++)
        if (water_holje(g, w)) return w;
    return -1;
}
static int pads_in(const game_state *g, int w, int32_t beat)
{
    int i, n = 0;
    for (i = 0; i < g->lily_count; i++)
        if (g->lilies[i].beat == beat && g->lilies[i].x >= g->waters[w].x0 && g->lilies[i].x < g->waters[w].x1) n++;
    return n;
}

/* the water the map marks as the hölje (level_t.holje's bits), also where the game plays it as
   an ordinary one (the usual setting) */
static int holje_water(void)
{
    int w;
    for (w = 0; w < BC.game.water_count; w++)
        if ((BC.level.holje >> w) & 1) return w;
    return -1;
}
/* runs the two right from the bank before the hölje for a while: how far over the far one got */
static int32_t try_over(int carried, int jumping)
{
    game_state *g = &BC.game;
    int w = holje_of(g) >= 0 ? holje_of(g) : holje_water(), k, t;
    CHECK(w >= 0);
    if (w < 0) return 0;
    input_t in[NUM_PLAYERS] = { 0 };
    fx furthest = 0;
    for (k = 0; k < BC.game.player_count; k++) {
        g->players[k].b.x = FX(g->waters[w].x0 - 120 - 30 * k);
        g->players[k].b.y = FX(g->ground_y);
        g->players[k].b.vx = g->players[k].b.vy = 0;
        g->players[k].b.ground = 1;
        g->players[k].hurt = 0;
    }
    in[1] = 0;
    if (carried) { /* Majken on Lasse's shoulders */
        g->players[1].b.x = g->players[0].b.x;
        g->players[1].b.y = g->players[0].b.y - FX(120);
        g->players[1].b.ground = 0;
        for (t = 0; t < 60 && !g->players[1].riding; t++) campaign_step(&BC, in);
        CHECK(g->players[1].riding);
    }
    for (t = 0; t < 8 * STEPS_PER_SECOND; t++) {
        in[0] = (input_t)(IN_RIGHT | (jumping && t % 25 < 12 ? IN_JUMP : 0));
        in[1] = carried ? 0 : in[0];
        if (carried && holje_of(g) >= 0 && over_water(g, g->players[0].b.x) == w) CHECK(!body_wading(g, &g->players[0].b));
        campaign_step(&BC, in);
        for (k = 0; k < g->player_count; k++)
            if (g->players[k].b.x > furthest) furthest = g->players[k].b.x;
    }
    return FX_INT(furthest) - g->waters[w].x1;
}

/* In the brave setting the hölje has no pads, and nobody gets over: not jumping, not Lasse with
   Majken on his shoulders. Who falls in comes up on the bank with every horse. */
static void test_holje_brave(void)
{
    int w, k;
    bog_campaign(1, 0, 3);
    w = holje_of(&BC.game);
    CHECK(w == BC.game.water_count - 1 && BC.game.waters[w].x0 == 4400 && BC.game.waters[w].x1 == 4820);
    CHECK(BC.level.holje == 1 << w);
    CHECK(pads_in(&BC.game, w, LILY_HOLE) == 4 && pads_in(&BC.game, w, LILY_SOFT) == 0 && pads_in(&BC.game, w, LILY_MIST) == 0);
    CHECK(pads_in(&BC.game, 0, LILY_SOFT) == 3); /* the other pools are as before */
    CHECK(try_over(1, 0) < 0);
    CHECK(try_over(0, 1) < 0);
    for (k = 0; k < BC.game.player_count; k++) CHECK(BC.game.players[k].horses == MAX_HORSES);
    CHECK(BC.game.mara_ok);
}

/* In the usual setting 4-1 is as its map has it: moss mats in the hölje, and over */
static void test_holje_usual(void)
{
    static level_t raw;
    int k = first_level_of(4), i;
    bog_campaign(0, 0, 5);
    CHECK(level_load(&raw, LEVELS[k].data, *LEVELS[k].size) == 0);
    CHECK(raw.holje == 1 << 3 && BC.level.lily_count == raw.lily_count);
    for (i = 0; i < raw.lily_count; i++) CHECK(BC.level.lilies[i].beat == raw.lilies[i].beat && raw.lilies[i].beat == LILY_SOFT);
    CHECK(holje_of(&BC.game) < 0);
    CHECK(try_over(1, 0) > 0); /* Lasse wades over with her */
}

/* In Maran's dream the mist lies over the hölje: pads that carry, never sink nor tremble */
static void test_holje_dream(void)
{
    input_t none[2] = { 0, 0 };
    game_state *g = &BC.game;
    int w, m = -1, i;
    bog_campaign(1, 0, 7);
    g->mara_rides = 1;
    campaign_step(&BC, none);
    CHECK(BC.dreaming && g->dream);
    w = holje_of(g);
    CHECK(w == 0 && g->waters[0].x0 == g->level_length - 4820 && BC.level.holje == 1);
    CHECK(pads_in(g, w, LILY_MIST) == 4 && pads_in(g, w, LILY_HOLE) == 0);
    for (i = 0; i < g->lily_count && m < 0; i++)
        if (g->lilies[i].beat == LILY_MIST) m = i;
    g->players[0].b.x = FX(g->lilies[m].x + 35);
    g->players[0].b.y = FX(g->ground_y + WATER_BELOW);
    g->players[0].b.ground = 1;
    for (i = 0; i < 4 * STEPS_PER_SECOND && BC.dreaming; i++) {
        campaign_step(&BC, none);
        CHECK(g->lilies[m].depth == 0 && !lily_trembles(g, &g->lilies[m]));
    }
    CHECK(g->players[0].b.ground && g->players[0].b.y == FX(g->ground_y + WATER_BELOW));
}

const test_case BOG_TESTS[] = {
    { "the dream bridge: no way over the hölje awake in the brave setting", test_holje_brave },
    { "the dream bridge: 4-1 as before in the usual setting", test_holje_usual },
    { "the dream bridge: mist pads over the hölje in the dream", test_holje_dream },
    { "the ring dance turns back from the first hit", test_ring_turns },
    { "Myren 4-2: the ring dance stays in the picture", test_ring_level },
    { "the ring dance: picks count only when they stop", test_ring_picks },
    { "the ring dance: they hover in a row, none in the way", test_ring_row },
    { "the ring dance: three right picks give the whistle", test_ring_given },
    { "the ring dance: the lantern shows faces close by", test_ring_lantern },
    { "Myren 4-1: dark, a lantern, moss mats and will-o'-wisps", test_bog_level },
    { "a moss mat sinks under a foot and gives way", test_moss_mat },
    { "a moss mat holds long enough to hop across", test_moss_mat_crossing },
    { "the lantern: taken, carried, set down, dropped", test_lantern },
    { "the lantern: taken while blinking out of a bubble", test_lantern_in_bubble_grace },
    { "the will-o'-wisp hovers in a figure eight", test_wisp },
    { "steel goes through a will-o'-wisp, the seeds lull it", test_wisp_only_seeds },
    { 0, 0 }
};

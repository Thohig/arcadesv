/* The end of a level, the bubble, and the game around the levels (campaign.c). */
#include <string.h>
#include "test.h"
#include "campaign.h"
#include "bot.h"

static game_state S;
static level_t LV;
static campaign_t C;

static int had_event(int type, int id)
{
    int i;
    for (i = 0; i < S.event_count; i++)
        if (S.events[i].type == type && S.events[i].id == id) return 1;
    return 0;
}

static void test_level_goal(void)
{
    load_tjarnen(&LV);
    game_init(&S, &LV, 1);
    CHECK(LV.kind == LEVEL_PLATFORM);
    CHECK(S.catch_x == LV.length - CATCH_BEFORE_END); /* no catch_x in the map: the default */
}

/* He waits at the catch point; the first player to come close almost has him. */
static void test_near_capture(void)
{
    int i, caught = -1, cleared_at = -1, sank_at = -1;
    flat_level(&LV);
    game_init(&S, &LV, 3);
    S.moss.b.x = FX(S.catch_x - 20);
    S.players[1].b.x = FX(S.catch_x - 400);
    S.players[0].b.x = FX(S.catch_x - 600);
    for (i = 0; i < 20 * STEPS_PER_SECOND && cleared_at < 0; i++) {
        step_n(&S, IN_RIGHT, IN_RIGHT, 1);
        if (caught < 0 && had_event(EV_TEXT, STR_CATCH_MAJKEN)) caught = i;
        if (had_event(EV_CLEAR, 0)) cleared_at = i;
        if (S.moss.ending == 1) CHECK(S.moss.b.dir == -1); /* looks back at them */
        if (S.moss.sink == 1) sank_at = i;
    }
    /* he runs off, then dives down into the moss */
    CHECK(sank_at > caught);
    CHECK(S.moss.sink == MOSS_SINK_TICKS);
    CHECK(caught >= 0); /* Majken was in front */
    CHECK(S.moss.catcher == PLAYER_MAJKEN);
    CHECK(S.moss.escaped);
    CHECK(S.cleared);
    CHECK(cleared_at - caught == CLEAR_TICKS);
    CHECK(S.sounds_found >= 1); /* the stolen sound he dropped */
    for (i = 0; i < MAX_SOUND_ITEMS; i++) CHECK(!S.sound_items[i].active);
}

/* What he drops follows the region; in Berget the catch costs him the church bell. */
static void test_dropped_sounds(void)
{
    int i, bell = 0;
    flat_level(&LV);
    game_init(&S, &LV, 3);
    S.night_region = 2;
    drop_sound_item(&S, FX(300), FX(200));
    CHECK(S.sound_items[0].active && S.sound_items[0].kind == SOUND_COWBELL);
    game_init(&S, &LV, 3);
    S.night_region = 5;
    S.moss.b.x = FX(S.catch_x - 20);
    S.players[1].b.x = FX(S.catch_x - 400);
    S.players[0].b.x = FX(S.catch_x - 600);
    for (i = 0; i < 20 * STEPS_PER_SECOND && !S.cleared; i++) {
        int j;
        step_n(&S, IN_RIGHT, IN_RIGHT, 1);
        for (j = 0; j < MAX_SOUND_ITEMS; j++)
            if (S.sound_items[j].active && S.sound_items[j].kind == SOUND_CHURCHBELL) bell = 1;
        if (had_event(EV_TEXT, STR_CHURCHBELL_FOUND)) bell |= 2;
    }
    CHECK(S.cleared && bell == 3); /* dropped and picked up */
}

/* "Nästan!" right before the catch point: the leap must not carry him past it for good. */
static void test_near_capture_after_a_leap(void)
{
    int i;
    flat_level(&LV);
    game_init(&S, &LV, 3);
    S.moss.b.x = FX(S.catch_x - 40);
    S.players[1].b.x = FX(S.catch_x - 90); /* inside his near zone: he leaps away */
    S.players[0].b.x = FX(S.catch_x - 300);
    step_n(&S, 0, 0, 2 * STEPS_PER_SECOND);
    CHECK(S.moss.ending == 1); /* waiting at the catch point, in sight */
    CHECK(!S.moss.escaped);
    for (i = 0; i < 20 * STEPS_PER_SECOND && !S.cleared; i++) step_n(&S, IN_RIGHT, IN_RIGHT, 1);
    CHECK(S.cleared);
}

static void test_bubble(void)
{
    int i, bubbled = 0;
    flat_level(&LV);
    game_init(&S, &LV, 1);
    /* Majken runs ahead; Lasse stays behind until he is outside the picture. */
    for (i = 0; i < 20 * STEPS_PER_SECOND && !bubbled; i++) {
        step_n(&S, 0, IN_RIGHT, 1);
        if (S.players[0].bubble) bubbled = i;
    }
    CHECK(bubbled > 0);
    CHECK(S.players[0].b.x < S.camera_x - FX(BUBBLE_MARGIN));
    step_n(&S, IN_LEFT | IN_ATTACK, 0, 1); /* no input while floating */
    CHECK(S.players[0].bubble);
    for (i = 0; i < 10 * STEPS_PER_SECOND && S.players[0].bubble; i++) step_n(&S, 0, 0, 1);
    CHECK(!S.players[0].bubble);
    CHECK(fx_abs(S.players[0].b.x - S.players[1].b.x) <= FX(RESPAWN_OFFSET + 1));
    step_n(&S, 0, 0, STEPS_PER_SECOND);
    CHECK(S.players[0].b.ground); /* drops down next to her */
}

static void turn_page(void)
{
    input_t none[2] = { 0, 0 }, jump[2] = { IN_JUMP, 0 };
    int i;
    for (i = 0; i < STEPS_PER_SECOND; i++) campaign_step(&C, none);
    campaign_step(&C, jump);
    campaign_step(&C, none);
}

static void test_campaign_flow(void)
{
    input_t none[2] = { 0, 0 }, jump[2] = { 0, IN_JUMP };
    int saves;
    campaign_new(&C, 42);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_INTRO);
    campaign_step(&C, jump); /* still held from the menu: let go first */
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_INTRO);
    campaign_step(&C, none);
    campaign_step(&C, jump); /* the first page, from the menu: turns at once */
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[0].page);
    campaign_step(&C, none);
    campaign_step(&C, jump); /* a page that came from play: too soon, it stays a moment */
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[0].page);
    turn_page();
    CHECK(C.mode == CAMP_PLAY);
    CHECK(C.game.level_length == C.level.length);
    campaign_step(&C, none);

    /* the level is done: on to the next level's page, which is saved */
    C.game.night = NIGHT_PERCENT(30);
    C.game.sounds_found = 4;
    C.game.cleared = 1;
    saves = C.saves;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[1].page && C.progress.level == 1);
    CHECK(C.progress.night == NIGHT_PERCENT(30) + 1 && C.progress.sounds == 4); /* + the step itself */
    CHECK(C.saves == saves + 1);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.ride_barrow && C.game.night == NIGHT_PERCENT(30) + 2); /* + one step of the wheelbarrow */

    /* on to the chase, Trädgården's third */
    C.game.night = NIGHT_PERCENT(40);
    C.game.cleared = 1;
    campaign_step(&C, none);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.progress.level == 2 && C.game.chase.on);

    /* the last level of Trädgården is done: Skogen starts at its own hour, with its own night */
    C.game.night = NIGHT_PERCENT(90);
    C.game.cleared = 1;
    campaign_step(&C, none);
    CHECK(C.progress.level == 3 && LEVELS[3].region == 2 && C.progress.night == 0);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.night_region == 2 && C.game.night == 1);
    CHECK(game_night_percent(&C.game) == 16); /* a sixth of the way through the night */

    /* the last level leads to the end page, then back to the title */
    C.progress.level = LEVEL_COUNT - 1;
    C.game.cleared = 1;
    saves = C.saves;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_END);
    CHECK(C.saves == saves); /* nothing new to continue from */
    turn_page();
    CHECK(C.mode == CAMP_OVER);
}

static void test_campaign_reread(void)
{
    input_t none[2] = { 0, 0 };
    int saves, i;
    campaign_new(&C, 5);
    turn_page();
    campaign_reread_page(&C); /* only during a level */
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[0].page);
    turn_page();
    CHECK(C.mode == CAMP_PLAY);
    for (i = 0; i < 3 * STEPS_PER_SECOND; i++) campaign_step(&C, none);
    saves = C.saves;
    campaign_reread_page(&C);
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[0].page);
    CHECK(C.saves == saves + 1);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.tick < 5); /* the level from its start */
}

/* The computer as the other player waits for the person instead of running ahead. */
static void test_companion_waits(void)
{
    static game_state g;
    bot_t bot;
    int i, most = -10000, gap = 0;
    load_tjarnen(&LV);
    game_init(&g, &LV, 3);
    bot_init(&bot, &BOT_COMPANION, PLAYER_MAJKEN, 3);
    for (i = 0; i < MAX_CREATURES; i++) g.creatures[i].active = 0; /* only the following is tested */
    for (i = 0; i < 20 * STEPS_PER_SECOND; i++) {
        input_t in[2];
        in[0] = i < 5 * STEPS_PER_SECOND ? IN_RIGHT : 0; /* the person walks a little, then stands */
        in[1] = bot_input(&bot, &g);
        game_step(&g, in);
        gap = FX_INT(g.players[1].b.x - g.players[0].b.x);
        if (i > 2 * STEPS_PER_SECOND && gap > most) most = gap;
    }
    CHECK(most < 0); /* once under way it keeps behind the person */
    CHECK(gap > -150 && gap < -20); /* and has caught up, stopping some 40 px behind */
}

static void test_campaign_dawn(void)
{
    input_t none[2] = { 0, 0 };
    int i;
    campaign_new(&C, 7);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY);
    C.game.night = NIGHT_FULL - 1;
    C.game.sounds_found = 2;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_DAWN);
    for (i = 0; i < 3 * STEPS_PER_SECOND; i++) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_DAWN);
    /* back to where the region began, with the night as young as then */
    CHECK(C.progress.level == C.progress.region_level);
    CHECK(C.progress.night == 0 && C.progress.sounds == 0);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.night == 1); /* turn_page takes one more step */
}

static void test_campaign_lost(void)
{
    input_t none[2] = { 0, 0 };
    int i;
    campaign_new(&C, 11);
    turn_page();
    turn_page();
    C.game.night = NIGHT_PERCENT(20);
    C.game.lost = 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_LOST);
    for (i = 0; i < 3 * STEPS_PER_SECOND; i++) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[C.progress.level].page);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.night == 1 && !C.game.lost); /* the night as it was */
}

static void test_campaign_continue(void)
{
    progress_t p, bad;
    memset(&p, 0, sizeof p);
    p.level = 1; /* the second level of Trädgården: its night goes on */
    p.night = NIGHT_PERCENT(40);
    p.sounds = 3;
    p.region_night = NIGHT_PERCENT(10);
    p.region_sounds = 1;
    CHECK(campaign_continue(&C, &p, 9) == 0);
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[1].page && C.progress.region_night == 0);
    {
        input_t none[2] = { 0, 0 }, attack[2] = { IN_ATTACK, 0 };
        campaign_step(&C, none);
        campaign_step(&C, attack); /* from the menu: the first press turns it */
        campaign_step(&C, none);
    }
    CHECK(C.mode == CAMP_PLAY && C.game.night == NIGHT_PERCENT(40) + 1 && C.game.sounds_found == 3);

    {
        uint8_t b[PROGRESS_BYTES];
        progress_t q;
        progress_pack(&p, b);
        CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == 0);
        CHECK(memcmp(&p, &q, sizeof p) == 0);
        b[0] = 'X';
        CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == -1);
    }
    bad = p;
    bad.level = LEVEL_COUNT; /* from a newer version, or broken */
    CHECK(campaign_continue(&C, &bad, 9) == -1);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_INTRO);
}

static int camp_said(int id)
{
    int i;
    for (i = 0; i < C.game.event_count; i++)
        if (C.game.events[i].type == EV_TEXT && C.game.events[i].id == id) return 1;
    return 0;
}

/* both out of horses in a level, and the moment after it */
static void lose(void)
{
    input_t none[2] = { 0, 0 };
    int i;
    C.game.lost = 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_LOST || C.mode == CAMP_OUT);
    for (i = 0; i < 3 * STEPS_PER_SECOND; i++) campaign_step(&C, none);
}

/* The brave setting (docs/planer/PLAN_MODIGT.md): each game over lights a match; with the box
   empty the next sends the chase back to the region's start with a full box. */
static void test_campaign_brave(void)
{
    input_t none[2] = { 0, 0 };
    int k;
    campaign_new(&C, 17);
    campaign_set_easy(&C, 1);
    campaign_set_brave(&C, 1);
    CHECK(C.progress.brave && C.progress.matches == BRAVE_MATCHES && !C.easy && campaign_matches(&C) == BRAVE_MATCHES);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.progress.level == 0);
    /* three game overs: a match each, and the level again from its page */
    for (k = BRAVE_MATCHES - 1; k >= 0; k--) {
        lose();
        CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[0].page && C.progress.matches == k);
        turn_page();
        CHECK(C.mode == CAMP_PLAY);
    }
    /* the fourth: the box is empty */
    C.game.lost = 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_OUT);
    for (k = 0; k < 3 * STEPS_PER_SECOND; k++) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_MATCHES_OUT);
    CHECK(C.progress.level == C.progress.region_level && C.progress.matches == BRAVE_MATCHES && C.progress.brave);
    CHECK(campaign_page_title(PAGE_MATCHES_OUT) == STR_STORY_MATCHES_TITLE && campaign_page_text(PAGE_MATCHES_OUT) == STR_STORY_MATCHES);
    turn_page();
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[C.progress.level].page);
    turn_page();
    CHECK(C.mode == CAMP_PLAY);
    /* not on again in the chase once turned off: the box is not filled that way */
    campaign_set_brave(&C, 0);
    CHECK(!C.progress.brave && campaign_matches(&C) == -1);
    campaign_set_brave(&C, 1);
    CHECK(!C.progress.brave);
}

/* the text when a match is lit, as the level starts again */
static void test_campaign_brave_text(void)
{
    input_t none[2] = { 0, 0 }, attack[2] = { IN_ATTACK, 0 };
    campaign_new(&C, 19);
    campaign_set_brave(&C, 1);
    turn_page();
    turn_page();
    int i;
    lose();
    CHECK(C.mode == CAMP_PAGE && C.match_told);
    for (i = 0; i < STEPS_PER_SECOND; i++) campaign_step(&C, none);
    campaign_step(&C, attack);
    CHECK(C.mode == CAMP_PLAY && camp_said(STR_MATCH_LEFT2));
    campaign_step(&C, none);
}

/* in the brave setting dawn takes no match, and the easy setting turns it off */
static void test_campaign_brave_dawn(void)
{
    input_t none[2] = { 0, 0 };
    int i;
    campaign_new(&C, 21);
    campaign_set_brave(&C, 1);
    turn_page();
    turn_page();
    C.game.night = NIGHT_FULL - 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_DAWN);
    for (i = 0; i < 3 * STEPS_PER_SECOND; i++) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_DAWN && C.progress.matches == BRAVE_MATCHES);
    campaign_set_easy(&C, 1);
    CHECK(!C.progress.brave && C.easy);
}

/* a hidden music box gives a match, up to BRAVE_MATCHES_MAX, told when its page is turned */
static void test_campaign_brave_secret(void)
{
    input_t none[2] = { 0, 0 };
    campaign_new(&C, 23);
    campaign_set_brave(&C, 1);
    turn_page();
    turn_page();
    C.game.secret_found = 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_SECRET1 && C.progress.matches == BRAVE_MATCHES + 1);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && !C.match_gift);
    C.progress.matches = BRAVE_MATCHES_MAX;
    C.secrets_shown = 0;
    C.game.secret_found = 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.progress.matches == BRAVE_MATCHES_MAX && !C.match_gift);
}

/* a music box's match is given once a chase: found, saved and continued, the box is not there again */
static void test_campaign_brave_secret_saved(void)
{
    input_t none[2] = { 0, 0 };
    uint8_t b[PROGRESS_BYTES];
    progress_t q;
    int bit = 1 << (LEVELS[0].region - 1);
    campaign_new(&C, 23);
    campaign_set_brave(&C, 1);
    turn_page();
    turn_page();
    CHECK(C.game.secret_x > 0);
    C.game.secret_found = 1;
    campaign_step(&C, none);
    CHECK(C.progress.matches == BRAVE_MATCHES + 1 && (C.progress.secrets & bit));
    progress_pack(&C.progress, b);
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == 0 && q.secrets == C.progress.secrets);
    CHECK(campaign_continue(&C, &q, 24) == 0 && (C.secrets_shown & bit));
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.secret_x == 0 && C.progress.matches == BRAVE_MATCHES + 1);
}

/* the brave setting turned off after a game over: no match told of, and no region start */
static void test_campaign_brave_off_after_loss(void)
{
    input_t none[2] = { 0, 0 };
    int k;
    campaign_new(&C, 19);
    campaign_set_brave(&C, 1);
    turn_page();
    turn_page();
    lose();
    CHECK(C.mode == CAMP_PAGE && C.match_told);
    campaign_set_brave(&C, 0);
    CHECK(!C.match_told);
    /* with the box empty: turned off before the region starts over, it is the usual game over */
    campaign_new(&C, 19);
    campaign_set_brave(&C, 1);
    turn_page();
    turn_page();
    C.progress.matches = 0;
    C.game.lost = 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_OUT);
    campaign_set_brave(&C, 0);
    for (k = 0; k < 3 * STEPS_PER_SECOND; k++) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[C.progress.level].page);
    CHECK(!C.progress.brave && C.progress.matches == 0 && !C.match_told);
}

/* the setting and the matches are saved, and a save from before has the usual setting */
static void test_campaign_brave_saved(void)
{
    uint8_t b[PROGRESS_BYTES];
    progress_t p, q;
    memset(&p, 0, sizeof p);
    p.brave = 1;
    p.matches = 4;
    p.mara = 5;
    p.bonus_open = 3;
    progress_pack(&p, b);
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == 0 && memcmp(&p, &q, sizeof p) == 0);
    p.brave = p.matches = 0;
    progress_pack(&p, b);
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == 0 && !q.brave && !q.matches);
    CHECK(campaign_continue(&C, &q, 5) == 0 && campaign_matches(&C) == -1);
}

/* ------------------------------------------------ the dream bridge (docs/planer/PLAN_DROMBRON.md) */

/* Myren 4-1 in the brave setting, playing */
static void brave_myren(uint32_t seed)
{
    progress_t p;
    input_t none[2] = { 0, 0 };
    int i;
    memset(&p, 0, sizeof p);
    p.level = p.region_level = first_level_of(4);
    p.brave = 1;
    p.matches = BRAVE_MATCHES;
    CHECK(campaign_continue(&C, &p, seed) == 0);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.level.holje && C.game.mara_ok);
    for (i = 0; i < MAX_CREATURES; i++) C.game.creatures[i].active = 0;
    for (i = 0; i < 60; i++) campaign_step(&C, none);
}

/* the pads of the level being played and of the level as loaded, in its hölje, of a kind */
static int holje_pads(const game_state *g, int32_t beat)
{
    int i, n = 0;
    for (i = 0; i < g->lily_count; i++)
        if (g->lilies[i].beat == beat && g->lilies[i].x >= 4400 && g->lilies[i].x < 4820) n++;
    return n;
}
static int level_pads(int32_t beat)
{
    int i, n = 0;
    for (i = 0; i < C.level.lily_count; i++)
        if (C.level.lilies[i].beat == beat && C.level.lilies[i].x >= 4400 && C.level.lilies[i].x < 4820) n++;
    return n;
}

/* into the dream (Maran comes), and out of it: reached the level's start, or caught */
static void dream_through(int reach)
{
    input_t none[2] = { 0, 0 };
    int k;
    C.game.mara_rides = 1;
    campaign_step(&C, none);
    CHECK(C.dreaming);
    if (reach) C.game.players[1].b.x = FX(C.game.level_length - DREAM_GOAL + 4);
    else C.game.dream_end = DREAM_CAUGHT;
    for (k = 0; k < 3 && C.dreaming; k++) campaign_step(&C, none);
    CHECK(!C.dreaming);
}

/* a dream that reaches the start of 4-1 lays the bridge: mist pads in the hölje from then on */
static void test_campaign_bridge(void)
{
    int bit = 1 << (LEVELS[first_level_of(4)].region - 1);
    brave_myren(31);
    CHECK(!C.progress.bridge && holje_pads(&C.game, LILY_HOLE) == 4 && level_pads(LILY_HOLE) == 4);
    dream_through(1);
    CHECK(C.progress.bridge && (C.progress.mara & bit) && camp_said(STR_DREAM_BRIDGE) && C.progress.voices == 1);
    CHECK(holje_pads(&C.game, LILY_MIST) == 4 && holje_pads(&C.game, LILY_HOLE) == 0 && level_pads(LILY_MIST) == 4);
    CHECK(!C.game.mara_ok && C.mode == CAMP_PLAY);
    /* R: the level from its start, with the bridge */
    campaign_restart_level(&C);
    CHECK(holje_pads(&C.game, LILY_MIST) == 4 && !C.game.mara_ok);
}

/* a dream that ends caught lays no bridge, and Maran may come again */
static void test_campaign_bridge_again(void)
{
    input_t none[2] = { 0, 0 };
    int k, bit = 1 << (LEVELS[first_level_of(4)].region - 1);
    brave_myren(33);
    dream_through(0);
    CHECK(!C.progress.bridge && !(C.progress.mara & bit) && camp_said(STR_DREAM_WOKE));
    CHECK(C.game.mara_ok && holje_pads(&C.game, LILY_HOLE) == 4);
    for (k = 0; k < MARA_TICKS + 2 && !C.dreaming; k++) campaign_step(&C, none);
    CHECK(C.dreaming);
    /* the usual setting: once a region, as before */
    campaign_new(&C, 35);
    C.progress.level = C.progress.region_level = first_level_of(4);
    turn_page(); /* the first page, then the level's */
    turn_page();
    CHECK(C.mode == CAMP_PLAY && holje_pads(&C.game, LILY_SOFT) == 4);
    for (k = 0; k < 60; k++) campaign_step(&C, none);
    dream_through(0);
    CHECK(!C.progress.bridge && (C.progress.mara & bit) && !C.game.mara_ok);
}

/* the bridge stays: after a game over, a dawn, an empty box and a save */
static void test_campaign_bridge_stays(void)
{
    uint8_t b[PROGRESS_BYTES];
    progress_t q;
    input_t none[2] = { 0, 0 };
    int k;
    brave_myren(37);
    dream_through(1);
    CHECK(C.progress.bridge);
    lose(); /* a match: the level again from its page */
    CHECK(C.mode == CAMP_PAGE && C.progress.matches == BRAVE_MATCHES - 1);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && holje_pads(&C.game, LILY_MIST) == 4 && !C.game.mara_ok);
    C.game.night = C.game.night_full - 1; /* dawn: back to the region's start, 4-1 */
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_DAWN);
    for (k = 0; k < 3 * STEPS_PER_SECOND; k++) campaign_step(&C, none);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.progress.level == first_level_of(4) && holje_pads(&C.game, LILY_MIST) == 4);
    C.progress.matches = 0; /* the box empty: back to the region's start */
    C.game.lost = 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_OUT);
    for (k = 0; k < 3 * STEPS_PER_SECOND; k++) campaign_step(&C, none);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.progress.bridge && holje_pads(&C.game, LILY_MIST) == 4);
    /* saved and read back */
    progress_pack(&C.progress, b);
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == 0 && q.bridge == 1 && memcmp(&q, &C.progress, sizeof q) == 0);
    CHECK(campaign_continue(&C, &q, 39) == 0);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && holje_pads(&C.game, LILY_MIST) == 4);
    /* a save from before the bridge has none, and a save without it is read without it */
    q.bridge = 0;
    progress_pack(&q, b);
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == 0 && !q.bridge);
    /* the brave setting turned off: the moss mats are back */
    campaign_set_brave(&C, 0);
    CHECK(holje_pads(&C.game, LILY_SOFT) == 4 && level_pads(LILY_SOFT) == 4);
}

/* the tit's tip by a hölje with no bridge */
static void test_campaign_bridge_tip(void)
{
    input_t none[2] = { 0, 0 };
    int k;
    brave_myren(41);
    C.game.players[0].b.x = FX(4300);
    C.game.players[1].b.x = FX(4280);
    C.game.helper.still = HELP_AFTER - 1;
    C.game.helper.best = C.game.players[0].b.x;
    for (k = 0; k < 15 * STEPS_PER_SECOND && C.game.helper.phase != HELP_TIP; k++) campaign_step(&C, none);
    CHECK(C.game.helper.phase == HELP_TIP && helper_tip(&C.game) == STR_HOLJE_TIP);
}

/* Two campaigns with the same seed and input stay identical: what cross-play relies on. */
static void test_campaign_deterministic(void)
{
    static campaign_t a, b;
    rng_t r;
    int i;
    campaign_new(&a, 1234);
    campaign_new(&b, 1234);
    rng_seed(&r, 99);
    for (i = 0; i < 120 * STEPS_PER_SECOND; i++) {
        input_t in[2];
        in[0] = (input_t)((rng_next(&r) & 31u) | IN_RIGHT);
        in[1] = (input_t)((rng_next(&r) & 31u) | IN_RIGHT);
        campaign_step(&a, in);
        campaign_step(&b, in);
    }
    CHECK(a.mode == b.mode && a.t == b.t);
    CHECK(game_hash(&a.game) == game_hash(&b.game));
}

/* Trädgården 1-1 has a lantern half way: passing it lights it, and a game over after that
   starts again there, with all the horses and the night as late as it got. */
static void test_campaign_lantern(void)
{
    input_t none[2] = { 0, 0 };
    int i, k, ev = 0;
    campaign_new(&C, 13);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.level.check_count == 1 && C.level.check_x[0] == 2900);
    CHECK(C.check_next == 0 && !C.has_check);
    for (k = 0; k < C.game.player_count; k++) C.game.players[k].b.x = FX(2950 + k * 30);
    campaign_step(&C, none);
    CHECK(C.check_next == 1 && C.has_check);
    for (i = 0; i < C.game.event_count; i++)
        if (C.game.events[i].type == EV_TEXT && C.game.events[i].id == STR_CHECKPOINT) ev = 1;
    CHECK(ev);
    /* the lantern is lit only once */
    campaign_step(&C, none);
    CHECK(C.check_next == 1);
    C.game.night = NIGHT_PERCENT(40);
    C.game.players[0].horses = 0;
    C.game.lost = 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_LOST);
    for (i = 0; i < 3 * STEPS_PER_SECOND; i++) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PLAY && !C.game.lost);
    CHECK(C.game.players[0].b.x >= FX(2900) && C.game.players[0].b.x < FX(3100));
    CHECK(C.game.players[0].horses == MAX_HORSES && C.game.players[1].horses == MAX_HORSES);
    CHECK(C.game.night >= NIGHT_PERCENT(40)); /* the night is not given back */
    CHECK(C.progress.level == 0);
    /* R plays the level from its start again: the lantern goes out */
    campaign_restart_level(&C);
    CHECK(C.check_next == 0 && !C.has_check && C.game.players[0].b.x < FX(500));
}

/* a music box found after the lantern was lit is not there again after a game over at it */
static void test_campaign_lantern_secret(void)
{
    input_t none[2] = { 0, 0 };
    int k;
    campaign_new(&C, 13);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.secret_x > 0);
    for (k = 0; k < C.game.player_count; k++) C.game.players[k].b.x = FX(2950 + k * 30);
    campaign_step(&C, none);
    CHECK(C.has_check && C.check.secret_x > 0 && !C.check.secret_found);
    C.game.secret_found = 1;
    campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_SECRET1);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.secret_found == 2);
    lose();
    CHECK(C.mode == CAMP_PLAY && C.game.players[0].b.x >= FX(2900));
    CHECK(C.game.secret_x == 0 && !C.game.secret_found); /* gone, as after R */
}

/* R in the brave setting is a new try as a game over is: a match, and with none left the box is empty */
static void test_campaign_brave_restart(void)
{
    input_t none[2] = { 0, 0 };
    int k;
    campaign_new(&C, 19);
    turn_page();
    turn_page();
    campaign_restart_level(&C); /* the usual setting: nothing to pay */
    CHECK(C.mode == CAMP_PLAY && campaign_matches(&C) == -1 && C.progress.matches == 0);
    campaign_new(&C, 19);
    campaign_set_brave(&C, 1);
    turn_page();
    turn_page();
    C.game.players[0].horses = 1;
    campaign_restart_level(&C);
    CHECK(C.mode == CAMP_PLAY && C.progress.matches == BRAVE_MATCHES - 1 && C.game.players[0].horses == MAX_HORSES);
    CHECK(camp_said(STR_MATCH_LEFT2) && !C.match_told);
    C.progress.matches = 0;
    campaign_restart_level(&C);
    CHECK(C.mode == CAMP_OUT && C.progress.matches == 0);
    CHECK(C.game.lost); /* the picture stands still, as when the last horse went */
    for (k = 0; k < 3 * STEPS_PER_SECOND; k++) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_MATCHES_OUT && C.progress.matches == BRAVE_MATCHES);
}

/* R in Maran's dream starts the dream over, as when it began: they sleep on, and wake where
   they fell asleep with what they had then. Not the waking level from its start, which would
   give the horses and the night back. */
static void test_campaign_restart_in_dream(void)
{
    input_t none[2] = { 0, 0 }, right[2] = { IN_RIGHT, IN_RIGHT };
    int bit = 1 << (LEVELS[first_level_of(4)].region - 1), k;
    fx x0, x1, moss, awake_x;
    int32_t night, saves;
    brave_myren(41);
    C.game.players[0].horses = 1;
    C.game.night += NIGHT_PERCENT(10);
    awake_x = C.game.players[0].b.x;
    C.game.mara_rides = 1;
    campaign_step(&C, none);
    CHECK(C.dreaming && C.mode == CAMP_PLAY && C.game.dream && !campaign_restart_costs(&C));
    night = C.game.night; /* the dream's: as late as when they fell asleep */
    CHECK(night == C.awake.night && night >= NIGHT_PERCENT(10));
    x0 = C.game.players[0].b.x;
    x1 = C.game.players[1].b.x;
    moss = C.game.moss.b.x;
    for (k = 0; k < 2 * STEPS_PER_SECOND; k++) campaign_step(&C, right);
    CHECK(C.dreaming && C.game.players[0].b.x > x0 + FX(50) && C.game.dream_t > 0);
    C.progress.matches = 0; /* an empty box is no end here */
    saves = C.saves;
    campaign_restart_level(&C);
    CHECK(C.mode == CAMP_PLAY && C.dreaming && C.game.dream && !C.game.lost && !C.game.dream_end);
    CHECK(C.progress.matches == 0 && !C.match_told && C.saves > saves);
    CHECK(C.game.tick == 0 && C.game.dream_t == 0 && camp_said(STR_DREAM_BEGINS));
    CHECK(C.game.players[0].b.x == x0 && C.game.players[1].b.x == x1 && C.game.moss.b.x == moss);
    CHECK(C.game.night == night && !C.game.mara_ok && C.level.length == C.game.level_length);
    CHECK(holje_pads(&C.game, LILY_HOLE) == 0 && !C.progress.bridge); /* the dream's level still: its mist */
    /* caught in the dream begun again: awake where they stood, with the one horse and no bridge */
    C.game.dream_end = DREAM_CAUGHT;
    for (k = 0; k < 3 && C.dreaming; k++) campaign_step(&C, none);
    CHECK(!C.dreaming && !C.game.dream && C.mode == CAMP_PLAY && camp_said(STR_DREAM_WOKE));
    CHECK(C.game.players[0].horses == 1 && C.game.players[0].b.x == awake_x && C.game.night >= night);
    CHECK(!C.progress.bridge && !(C.progress.mara & bit) && C.game.mara_ok && holje_pads(&C.game, LILY_HOLE) == 4);
    /* and a dream begun again can lay the bridge as the first could */
    C.game.mara_rides = 1;
    campaign_step(&C, none);
    CHECK(C.dreaming);
    campaign_restart_level(&C);
    C.game.players[1].b.x = FX(C.game.level_length - DREAM_GOAL + 4);
    for (k = 0; k < 3 && C.dreaming; k++) campaign_step(&C, none);
    CHECK(!C.dreaming && C.progress.bridge && camp_said(STR_DREAM_BRIDGE) && holje_pads(&C.game, LILY_MIST) == 4);
    CHECK(C.game.players[0].horses == 1);

    /* the usual setting: the same, and Maran has still been in the region */
    campaign_new(&C, 43);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.mara_ok);
    C.game.players[1].horses = 2;
    awake_x = C.game.players[1].b.x;
    C.game.mara_rides = 1;
    campaign_step(&C, none);
    CHECK(C.dreaming && (C.progress.mara & 1));
    x0 = C.game.players[0].b.x;
    for (k = 0; k < STEPS_PER_SECOND; k++) campaign_step(&C, right);
    campaign_restart_level(&C);
    CHECK(C.mode == CAMP_PLAY && C.dreaming && C.game.dream && C.game.tick == 0 && C.game.players[0].b.x == x0);
    CHECK(campaign_matches(&C) == -1 && (C.progress.mara & 1));
    C.game.players[1].b.x = FX(C.game.level_length - DREAM_GOAL + 4);
    for (k = 0; k < 3 && C.dreaming; k++) campaign_step(&C, none);
    CHECK(!C.dreaming && C.progress.voices == 1 && camp_said(STR_DREAM_VOICE));
    CHECK(C.game.players[1].horses == 2 && C.game.players[1].b.x == awake_x && !C.game.mara_ok);
}

/* brave: where nobody can lose, R takes no match, and an empty box is no end; and the shells'
   pause menu is told where it takes one */
static void test_campaign_brave_restart_free(void)
{
    progress_t p;
    int32_t saves;
    /* the usual setting, and a page: nothing to pay */
    campaign_new(&C, 41);
    CHECK(!campaign_restart_costs(&C));
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY && !campaign_restart_costs(&C));
    /* in Maran's dream: the dream again, for nothing */
    brave_myren(41);
    CHECK(campaign_restart_costs(&C));
    C.game.mara_rides = 1;
    campaign_step(&C, (input_t[2]){ 0, 0 });
    CHECK(C.dreaming && C.mode == CAMP_PLAY && !campaign_restart_costs(&C));
    C.progress.matches = 0;
    campaign_restart_level(&C);
    CHECK(C.mode == CAMP_PLAY && C.dreaming && C.game.dream && !C.game.lost && C.progress.matches == 0 && !C.match_told);
    /* awake again it costs one, and the shells see it to save it */
    C.game.dream_end = DREAM_CAUGHT;
    campaign_step(&C, (input_t[2]){ 0, 0 });
    CHECK(!C.dreaming && campaign_restart_costs(&C));
    C.progress.matches = 2;
    saves = C.saves;
    campaign_restart_level(&C);
    CHECK(C.mode == CAMP_PLAY && C.progress.matches == 1 && C.saves > saves);
    CHECK(campaign_restart_costs(&C));
    campaign_set_brave(&C, 0); /* down to the usual setting: free again */
    CHECK(!campaign_restart_costs(&C));
    /* the top of Kullen, with the box empty */
    memset(&p, 0, sizeof p);
    p.level = LEVEL_COUNT - 1;
    p.region_level = first_level_of(6);
    p.brave = 1;
    CHECK(campaign_continue(&C, &p, 43) == 0);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.kulle.on && LEVELS[C.progress.level].id == 0x63);
    CHECK(!campaign_restart_costs(&C));
    campaign_restart_level(&C);
    CHECK(C.mode == CAMP_PLAY && C.game.kulle.on && !C.game.lost && C.progress.matches == 0 && !C.match_told);
    C.progress.matches = 2;
    campaign_restart_level(&C);
    CHECK(C.mode == CAMP_PLAY && C.progress.matches == 2);
}

/* the page turned, and nothing after it: what the level's first step said is still there */
static void turn_page_only(void)
{
    input_t none[2] = { 0, 0 }, jump[2] = { IN_JUMP, 0 };
    int i;
    for (i = 0; i < STEPS_PER_SECOND; i++) campaign_step(&C, none);
    campaign_step(&C, jump);
}

/* "Läs sidan igen" is a new try as R is: in the brave setting it takes a match where R does,
   and with the box empty it is out. It was R for nothing, with every horse back. */
static void test_campaign_brave_reread(void)
{
    input_t none[2] = { 0, 0 };
    progress_t p;
    int32_t saves;
    int k;
    /* the usual setting: nothing to pay */
    campaign_new(&C, 19);
    turn_page();
    turn_page();
    campaign_reread_page(&C);
    CHECK(C.mode == CAMP_PAGE && campaign_matches(&C) == -1 && C.progress.matches == 0 && !C.match_told);
    /* brave: a match, taken as the row is chosen (the shells save it then), and told when the level starts */
    campaign_new(&C, 19);
    campaign_set_brave(&C, 1);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY && campaign_restart_costs(&C));
    C.game.players[0].horses = 1;
    saves = C.saves;
    campaign_reread_page(&C);
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[0].page && !C.page_back);
    CHECK(C.progress.matches == BRAVE_MATCHES - 1 && C.saves > saves && C.match_told);
    campaign_reread_page(&C); /* only during a level: the page costs nothing more */
    CHECK(C.mode == CAMP_PAGE && C.progress.matches == BRAVE_MATCHES - 1);
    turn_page_only();
    CHECK(C.mode == CAMP_PLAY && C.game.tick < 5 && C.game.players[0].horses == MAX_HORSES);
    CHECK(camp_said(STR_MATCH_LEFT2) && !C.match_told && C.progress.matches == BRAVE_MATCHES - 1);
    /* the box empty: out, as with R, and no page before it */
    C.progress.matches = 0;
    saves = C.saves;
    campaign_reread_page(&C);
    CHECK(C.mode == CAMP_OUT && C.progress.matches == 0 && C.game.lost && C.saves == saves);
    for (k = 0; k < 3 * STEPS_PER_SECOND; k++) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_MATCHES_OUT && C.progress.matches == BRAVE_MATCHES);
    /* down to the usual setting it is free again */
    campaign_new(&C, 19);
    campaign_set_brave(&C, 1);
    turn_page();
    turn_page();
    campaign_set_brave(&C, 0);
    campaign_reread_page(&C);
    CHECK(C.mode == CAMP_PAGE && campaign_matches(&C) == -1);
    /* the top of Kullen, where nobody can lose: free, also with the box empty */
    memset(&p, 0, sizeof p);
    p.level = LEVEL_COUNT - 1;
    p.region_level = first_level_of(6);
    p.brave = 1;
    CHECK(campaign_continue(&C, &p, 43) == 0);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.kulle.on && !campaign_restart_costs(&C));
    campaign_reread_page(&C);
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[LEVEL_COUNT - 1].page && C.progress.matches == 0 && !C.match_told);
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.kulle.on && !C.game.lost);
    C.progress.matches = 2;
    campaign_reread_page(&C);
    CHECK(C.mode == CAMP_PAGE && C.progress.matches == 2);
}

/* "Läs sidan igen" in Maran's dream: the page, and then the dream from its start, as R there.
   Not the waking level from its start, which gave the horses and the night back for nothing. */
static void test_campaign_reread_in_dream(void)
{
    input_t none[2] = { 0, 0 }, right[2] = { IN_RIGHT, IN_RIGHT };
    int bit = 1 << (LEVELS[first_level_of(4)].region - 1), k;
    fx x0, x1, awake_x;
    int32_t night, saves;
    brave_myren(41);
    C.game.players[0].horses = 1;
    C.game.night += NIGHT_PERCENT(10);
    awake_x = C.game.players[0].b.x;
    C.game.mara_rides = 1;
    campaign_step(&C, none);
    CHECK(C.dreaming && C.mode == CAMP_PLAY && C.game.dream && !campaign_restart_costs(&C));
    night = C.game.night;
    x0 = C.game.players[0].b.x;
    x1 = C.game.players[1].b.x;
    for (k = 0; k < 2 * STEPS_PER_SECOND; k++) campaign_step(&C, right);
    CHECK(C.dreaming && C.game.players[0].b.x > x0 + FX(50) && C.game.dream_t > 0);
    C.progress.matches = 0; /* an empty box is no end here */
    saves = C.saves;
    campaign_reread_page(&C);
    CHECK(C.mode == CAMP_PAGE && C.page == LEVELS[C.progress.level].page && C.dreaming);
    CHECK(C.progress.matches == 0 && !C.match_told && C.saves > saves && !C.game.lost);
    turn_page_only();
    CHECK(C.mode == CAMP_PLAY && C.dreaming && C.game.dream && !C.game.dream_end && !C.page_back);
    CHECK(C.game.tick == 0 && C.game.dream_t == 0 && camp_said(STR_DREAM_BEGINS));
    CHECK(C.game.players[0].b.x == x0 && C.game.players[1].b.x == x1 && C.game.night == night);
    CHECK(C.level.length == C.game.level_length && holje_pads(&C.game, LILY_HOLE) == 0 && !C.progress.bridge);
    /* caught in it: awake where they stood, with the one horse they had */
    C.game.dream_end = DREAM_CAUGHT;
    for (k = 0; k < 3 && C.dreaming; k++) campaign_step(&C, none);
    CHECK(!C.dreaming && C.mode == CAMP_PLAY && camp_said(STR_DREAM_WOKE));
    CHECK(C.game.players[0].horses == 1 && C.game.players[0].b.x == awake_x && C.game.night >= night);
    CHECK(!(C.progress.mara & bit) && C.game.mara_ok && holje_pads(&C.game, LILY_HOLE) == 4);
    /* another page in the dream (the hidden music box's, the network's) goes back where it was */
    C.game.mara_rides = 1;
    campaign_step(&C, none);
    CHECK(C.dreaming);
    for (k = 0; k < STEPS_PER_SECOND; k++) campaign_step(&C, right);
    x0 = C.game.players[0].b.x;
    campaign_net_page(&C);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_NET && C.dreaming);
    turn_page_only();
    CHECK(C.mode == CAMP_PLAY && C.dreaming && C.game.tick > 0 && C.game.players[0].b.x == x0);

    /* the usual setting: the same */
    campaign_new(&C, 43);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.game.mara_ok);
    C.game.players[1].horses = 2;
    awake_x = C.game.players[1].b.x;
    C.game.mara_rides = 1;
    campaign_step(&C, none);
    CHECK(C.dreaming && (C.progress.mara & 1));
    x0 = C.game.players[0].b.x;
    for (k = 0; k < STEPS_PER_SECOND; k++) campaign_step(&C, right);
    campaign_reread_page(&C);
    CHECK(C.mode == CAMP_PAGE && C.dreaming && campaign_matches(&C) == -1);
    turn_page_only();
    CHECK(C.mode == CAMP_PLAY && C.dreaming && C.game.dream && C.game.tick == 0 && C.game.players[0].b.x == x0);
    C.game.dream_end = DREAM_CAUGHT;
    for (k = 0; k < 3 && C.dreaming; k++) campaign_step(&C, none);
    CHECK(!C.dreaming && C.game.players[1].horses == 2 && C.game.players[1].b.x == awake_x);
}

/* a save's words are whatever the file or the other machine held: none of them runs over */
static void test_progress_broken(void)
{
    uint8_t b[PROGRESS_BYTES];
    progress_t p, q;
    int v;
    memset(&p, 0, sizeof p);
    p.level = p.region_level = 1;
    p.sounds = 3;
    for (v = 0; v < 3; v++) { /* an old save with a place far outside the levels */
        progress_pack(&p, b);
        b[4] = 0x7f; b[5] = b[6] = b[7] = 0xff;
        b[4 + 6 * 4 + 3] = (uint8_t)v;
        CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == -1);
        progress_pack(&p, b);
        b[4 + 3 * 4] = 0x7f; b[5 + 3 * 4] = b[6 + 3 * 4] = b[7 + 3 * 4] = 0xff;
        b[4 + 6 * 4 + 3] = (uint8_t)v;
        CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == -1);
    }
    progress_pack(&p, b); /* more sounds than there are */
    b[4 + 2 * 4] = 0x7f; b[5 + 2 * 4] = b[6 + 2 * 4] = b[7 + 2 * 4] = 0xff;
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == -1);
    progress_pack(&p, b);
    CHECK(progress_unpack(&q, b, PROGRESS_BYTES) == 0 && q.sounds == 3);
    p.sounds = 0x7fffffff;
    CHECK(campaign_continue(&C, &p, 9) == -1 && C.mode == CAMP_PAGE && C.page == PAGE_INTRO);
}

/* the network game breaks in a level: its page, and when turned the level goes on where it was */
static void test_net_page(void)
{
    input_t none[2] = { 0, 0 }, run[2] = { IN_RIGHT, IN_RIGHT };
    int32_t tick, saves, i;
    fx x;
    campaign_new(&C, 7);
    turn_page();
    turn_page();
    CHECK(C.mode == CAMP_PLAY);
    for (i = 0; i < 3 * STEPS_PER_SECOND; i++) campaign_step(&C, run);
    tick = C.game.tick;
    x = C.game.players[0].b.x;
    saves = C.saves;
    campaign_net_page(&C);
    CHECK(C.mode == CAMP_PAGE && C.page == PAGE_NET && campaign_page_text(PAGE_NET) == STR_STORY_NET);
    for (i = 0; i < 3 * STEPS_PER_SECOND; i++) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PAGE && C.game.tick == tick); /* the level waits */
    turn_page();
    CHECK(C.mode == CAMP_PLAY && C.page_back == 0);
    CHECK(C.game.tick >= tick && C.game.tick < tick + 3 && C.game.players[0].b.x >= x - FX(4)); /* not started over */
    CHECK(C.saves == saves); /* nothing saved */
    C.mode = CAMP_PAGE;
    campaign_net_page(&C); /* not on a page */
    CHECK(C.page_back == 0);
}

/* The partner in a network game is gone, and the easy setting turned on: a game over at a lantern
   lit before that, or waking from a dream begun before it, does not bring the old rules back. */
static void test_settings_after_restore(void)
{
    input_t none[2] = { 0, 0 };
    int i, k;
    campaign_new(&C, 13);
    campaign_set_split(&C, 1);
    turn_page();
    turn_page();
    for (k = 0; k < C.game.player_count; k++) C.game.players[k].b.x = FX(2950 + k * 30);
    campaign_step(&C, none);
    CHECK(C.has_check && C.check.split && !C.check.easy);
    campaign_set_split(&C, 0);
    campaign_set_easy(&C, 1);
    C.game.lost = 1;
    for (i = 0; i < 4 * STEPS_PER_SECOND; i++) campaign_step(&C, none);
    CHECK(C.mode == CAMP_PLAY && C.game.players[0].b.x >= FX(2900));
    CHECK(!C.game.split && C.game.easy);
    /* the dream */
    campaign_set_split(&C, 1);
    campaign_set_easy(&C, 0);
    C.game.mara_rides = 1;
    campaign_step(&C, none);
    CHECK(C.dreaming && C.awake.split);
    campaign_set_split(&C, 0);
    campaign_set_easy(&C, 1);
    C.game.dream_end = DREAM_CAUGHT;
    for (k = 0; k < 3 && C.dreaming; k++) campaign_step(&C, none);
    CHECK(!C.dreaming && !C.game.split && C.game.easy);
}

/* He loses the church bell in 5-1; by the split ways after it (0x54) he has only his small bells. */
static void test_one_church_bell(void)
{
    static const int32_t IDS[2] = { 0x51, 0x54 };
    int l, i, j, k;
    for (l = 0; l < 2; l++) {
        int dropped = 0, bell = 0;
        for (k = 0; k < LEVEL_COUNT && LEVELS[k].id != IDS[l]; k++) ;
        campaign_new(&C, 5);
        C.progress.level = C.progress.region_level = k;
        turn_page();
        turn_page();
        CHECK(C.mode == CAMP_PLAY && C.game.level_id == IDS[l]);
        for (i = 0; i < MAX_CREATURES; i++) C.game.creatures[i].active = 0;
        C.game.moss.b.x = FX(C.game.catch_x - 20);
        C.game.players[0].b.x = FX(C.game.catch_x - 300);
        C.game.players[1].b.x = FX(C.game.catch_x - 340);
        for (i = 0; i < 20 * STEPS_PER_SECOND && !dropped; i++) {
            input_t run[2] = { IN_RIGHT, IN_RIGHT };
            campaign_step(&C, run);
            for (j = 0; j < MAX_SOUND_ITEMS && C.game.moss.ending == 2; j++)
                if (C.game.sound_items[j].active) {
                    dropped = 1;
                    bell |= C.game.sound_items[j].kind == SOUND_CHURCHBELL;
                }
        }
        CHECK(dropped && bell == (IDS[l] == 0x51));
    }
}

/* The other just past a lake's far bank, or out in the middle of it: the bubble lets go over
   ground, and the one in it loses nothing. */
static void test_bubble_by_water(void)
{
    static const int32_t AT[3] = { 2405, 2425, 2250 };
    int c, i, bubbled;
    for (c = 0; c < 3; c++) {
        player_t *p = &S.players[1];
        flat_level(&LV);
        LV.water_count = 1;
        LV.waters[0].x0 = 1900;
        LV.waters[0].x1 = 2400;
        if (c == 2) { /* a log he stands on */
            LV.platform_count = 1;
            LV.platforms[0].x = 2200;
            LV.platforms[0].w = 100;
            LV.platforms[0].y = 370;
        }
        game_init(&S, &LV, 1);
        S.moss.b.x = FX(3900);
        S.players[0].b.x = FX(AT[c]);
        if (c == 2) S.players[0].b.y = FX(370);
        p->b.x = FX(1300);
        S.camera_x = FX(1900);
        for (i = bubbled = 0; i < 8 * STEPS_PER_SECOND; i++) {
            step_n(&S, 0, 0, 1);
            if (p->bubble && !bubbled) bubbled = 1;
            if (!p->bubble && bubbled == 1) {
                CHECK(over_water(&S, p->b.x) < 0);
                bubbled = 2;
            }
        }
        CHECK(bubbled == 2 && p->horses == MAX_HORSES);
        CHECK(p->b.ground && fx_abs(p->b.x - S.players[0].b.x) < FX(300));
    }
}

/* Floating back when the other loses the last horse: the two do not chase each other up into the
   sky. The bubble lets go where it is, on firm ground, and the other wakes there. */
static void test_bubble_to_resting(void)
{
    int c, k, i;
    for (c = 0; c < 3; c++)
        for (k = 0; k < 2; k++) {
            player_t *p = &S.players[k], *o = &S.players[1 - k];
            fx top = FX(1000);
            flat_level(&LV);
            if (c == 1) { /* up out of a pit */
                LV.pit_count = 1;
                LV.pit_x0[0] = 640;
                LV.pit_x1[0] = 720;
            } else if (c == 2) {
                LV.water_count = 1;
                LV.waters[0].x0 = 500;
                LV.waters[0].x1 = 900;
            }
            game_init(&S, &LV, 1);
            S.moss.b.x = FX(3900);
            p->b.x = FX(680);
            p->b.y = FX(c == 1 ? LV.ground_y + PIT_DEEP : 330);
            p->b.ground = 0;
            p->bubble = 1;
            o->b.x = FX(1200);
            step_n(&S, 0, 0, 3);
            o->horses = 1;
            player_hurt(&S, 1 - k, o->b.x + FX(10));
            CHECK(o->resting && p->bubble);
            for (i = 0; i < 6 * STEPS_PER_SECOND; i++) {
                step_n(&S, 0, 0, 1);
                if (p->b.y < top) top = p->b.y;
                if (o->b.y < top) top = o->b.y;
            }
            CHECK(top > FX(LV.ground_y - BUBBLE_ABOVE - 100));
            CHECK(!p->bubble && !o->resting && p->b.ground && o->b.ground);
            CHECK(p->horses == MAX_HORSES && o->horses == MAX_HORSES);
            CHECK(fx_abs(p->b.x - o->b.x) < FX(80) && fx_abs(p->b.x - FX(680)) < FX(260));
        }
}

const test_case CAMPAIGN_TESTS[] = {
    { "a music box's match once a chase, also after a continue", test_campaign_brave_secret_saved },
    { "the brave setting turned off after a game over", test_campaign_brave_off_after_loss },
    { "a broken network game gets its page, and the level goes on", test_net_page },
    { "a level's goal section and catch point", test_level_goal },
    { "the near-capture ends the level", test_near_capture },
    { "what he drops follows the region, the church bell in Berget", test_dropped_sounds },
    { "the near-capture also comes after a leap past the catch point", test_near_capture_after_a_leap },
    { "the settings now, not the lantern's or the sleeper's", test_settings_after_restore },
    { "the church bell is dropped once in Berget", test_one_church_bell },
    { "the bubble does not let go over water", test_bubble_by_water },
    { "a bubble and a resting partner stay in the picture", test_bubble_to_resting },
    { "a player left outside floats back in a bubble", test_bubble },
    { "pages, level and the end page", test_campaign_flow },
    { "the level's page again, then the level from its start", test_campaign_reread },
    { "the computer companion follows the person", test_companion_waits },
    { "dawn sends the players back to the region's start", test_campaign_dawn },
    { "both out of horses: the level starts over", test_campaign_lost },
    { "a lantern passed: a game over starts again there", test_campaign_lantern },
    { "continue from a saved checkpoint", test_campaign_continue },
    { "a broken save: no place or count runs over", test_progress_broken },
    { "a music box found past a lantern stays found after a game over", test_campaign_lantern_secret },
    { "brave: R costs a match too", test_campaign_brave_restart },
    { "brave: R is free in the dream and on the top of Kullen", test_campaign_brave_restart_free },
    { "R in the dream starts the dream over, not the level", test_campaign_restart_in_dream },
    { "brave: the page again costs a match as R does", test_campaign_brave_reread },
    { "the page again in the dream starts the dream over, not the level", test_campaign_reread_in_dream },
    { "brave: a match a game over, then the region's start", test_campaign_brave },
    { "brave: a lit match is told when the level starts", test_campaign_brave_text },
    { "brave: dawn takes no match, easy turns it off", test_campaign_brave_dawn },
    { "brave: a hidden music box gives a match", test_campaign_brave_secret },
    { "brave: the setting and the matches are saved", test_campaign_brave_saved },
    { "two campaigns with the same input stay identical", test_campaign_deterministic },
    { "the dream bridge: a dream that reaches the start lays it", test_campaign_bridge },
    { "the dream bridge: a dream that is caught, and Maran comes again", test_campaign_bridge_again },
    { "the dream bridge: it stays after a game over, dawn, an empty box and a save", test_campaign_bridge_stays },
    { "the dream bridge: the tit's tip by the hölje", test_campaign_bridge_tip },
    { 0, 0 }
};

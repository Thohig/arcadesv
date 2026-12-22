/* The meeting with Näcken (core/encounter.c): the silence, the key, the notes and the bell. */
#include <string.h>
#include "test.h"
#include "bot.h"
#include "campaign.h"

static level_t L;
static game_state S;

static void meeting(uint32_t seed)
{
    level_load(&L, LEVELS[first_level_of(3) + 3].data, *LEVELS[first_level_of(3) + 3].size);
    game_init(&S, &L, seed);
}

/* steps until Näcken is in phase `ph` (at most n steps); returns the steps taken */
static int until_phase(int ph, int n)
{
    int i;
    for (i = 0; i < n && S.nack.phase != ph; i++) step_n(&S, 0, 0, 1);
    return i;
}

/* Lasse on the islet, facing Näcken, out of reach of the notes for the test */
static void lasse_on_islet(void)
{
    S.players[PLAYER_LASSE].b.x = FX(370);
    S.players[PLAYER_LASSE].b.dir = 1;
}

static void clear_notes(void)
{
    int i;
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (S.projectiles[i].type == PROJ_NOTE) S.projectiles[i].active = 0;
}

static void test_meeting_level(void)
{
    meeting(1);
    CHECK(L.kind == LEVEL_ENCOUNTER && L.region == 3 && LEVELS[first_level_of(3) + 3].page == PAGE_NACKEN);
    CHECK(S.encounter && S.moss.escaped && S.nack.phase == NACK_PLAY && nack_playing(&S));
    CHECK(L.water_count == 2 && L.lily_count == 3 && S.nack.pad == 2);
    CHECK(game_hud_message(&S) == STR_NACK_TIP);
    CHECK(L.waters[0].x1 < NACK_X - NACK_HIT_DX - 150 && L.length <= 613); /* all of it in the picture the Mac shows */ /* the key can not reach him from the bank side */
}

/* He plays, then falls silent at the start of a bar; the pads come up and stay up */
static void test_meeting_silence(void)
{
    int n, i, deepest = 0;
    meeting(2);
    n = until_phase(NACK_SILENT, 20 * STEPS_PER_SECOND);
    CHECK(S.nack.phase == NACK_SILENT && n >= TICKS(8000) - 1 && S.tick % (MUSIC_STEPS_PER_ROW * MUSIC_ROWS_PER_BAR) == 0);
    CHECK(!nack_playing(&S));
    step_n(&S, 0, 0, 10);
    for (i = 0; i < 2 * STEPS_PER_SECOND; i++) {
        int k;
        step_n(&S, 0, 0, 1);
        for (k = 0; k < S.lily_count; k++)
            if (S.lilies[k].depth > deepest) deepest = S.lilies[k].depth;
    }
    CHECK(deepest == 0);
    /* nobody throws: he plays again */
    until_phase(NACK_PLAY, 5 * STEPS_PER_SECOND);
    CHECK(S.nack.phase == NACK_PLAY && S.nack.hits == 0);
}

/* Lasse on the pad by the islet: it carries him out in the silence */
static void lasse_on_pad(void)
{
    const lily_t *l = &S.lilies[S.nack.pad];
    S.players[PLAYER_LASSE].b.x = FX(l->x + l->w / 2);
    S.players[PLAYER_LASSE].b.y = FX(L.ground_y + WATER_BELOW);
    S.players[PLAYER_LASSE].b.dir = 1;
}

/* the key is swung close: from the islet it does not reach him; in the silence the pad waits
   by the islet until he steps on, carries him out, and the swing from it binds him */
static void test_meeting_key(void)
{
    int i;
    meeting(3);
    until_phase(NACK_SILENT, 20 * STEPS_PER_SECOND);
    clear_notes();
    lasse_on_islet();
    step_n(&S, IN_ATTACK, 0, 1);
    for (i = 0; i < STEPS_PER_SECOND / 2; i++) { step_n(&S, 0, 0, 1); clear_notes(); }
    CHECK(S.nack.hits == 0 && S.lilies[S.nack.pad].x == S.nack.pad_home); /* nobody on it: it waits */
    lasse_on_pad();
    for (i = 0; i < STEPS_PER_SECOND && !(S.players[PLAYER_LASSE].b.dir > 0 && FX(NACK_X) - S.players[PLAYER_LASSE].b.x < FX(KEY_REACH + 40)); i++) {
        step_n(&S, 0, 0, 1);
        clear_notes();
    }
    CHECK(S.lilies[S.nack.pad].x > S.nack.pad_home); /* carried out */
    step_n(&S, IN_ATTACK, 0, 1);
    for (i = 0; i < STEPS_PER_SECOND && S.nack.hits == 0; i++) step_n(&S, 0, 0, 1);
    CHECK(S.nack.hits == 2 && S.nack.phase == NACK_HURT);
}

/* he slows and lowers the bow before the silence: no notes then, but the fiddle still plays */
static void test_meeting_bow(void)
{
    int i, notes = 0;
    meeting(6);
    until_phase(NACK_BOW, 20 * STEPS_PER_SECOND);
    CHECK(S.nack.phase == NACK_BOW && nack_playing(&S) && nack_pads_sink(&S));
    for (i = 0; i < NACK_BOW_TICKS - 1; i++) {
        int k;
        step_n(&S, 0, 0, 1);
        for (k = 0; k < MAX_PROJECTILES; k++)
            if (S.projectiles[k].active && S.projectiles[k].type == PROJ_NOTE && S.projectiles[k].t == 1) notes++;
    }
    CHECK(notes == 0 && S.nack.phase == NACK_BOW);
    until_phase(NACK_SILENT, 2 * STEPS_PER_SECOND);
    CHECK(S.nack.phase == NACK_SILENT && !nack_pads_sink(&S));
}

/* the pad drifts out to him in the silence and carries Lasse; a key from it binds him twice */
static void test_meeting_pad(void)
{
    int i;
    lily_t *l;
    meeting(7);
    l = &S.lilies[S.nack.pad];
    until_phase(NACK_SILENT, 20 * STEPS_PER_SECOND);
    clear_notes();
    S.players[PLAYER_LASSE].b.x = FX(l->x + l->w / 2);
    S.players[PLAYER_LASSE].b.y = FX(L.ground_y + WATER_BELOW);
    S.players[PLAYER_LASSE].b.dir = 1;
    step_n(&S, 0, 0, 5);
    CHECK(nack_on_pad(&S, PLAYER_LASSE));
    step_n(&S, 0, 0, STEPS_PER_SECOND);
    CHECK(l->x > S.nack.pad_home + 30 && nack_on_pad(&S, PLAYER_LASSE)); /* carried out */
    step_n(&S, IN_ATTACK, 0, 1);
    for (i = 0; i < STEPS_PER_SECOND && S.nack.hits == 0; i++) step_n(&S, 0, 0, 1);
    CHECK(S.nack.hits == 2 && S.nack.phase == NACK_HURT);
    /* it goes home again */
    step_n(&S, 0, 0, 3 * STEPS_PER_SECOND);
    CHECK(l->x == S.nack.pad_home);
}

/* a note costs a dalahäst; a cone shoots it down */
static void test_meeting_notes(void)
{
    int i, horses;
    meeting(4);
    horses = S.players[PLAYER_MAJKEN].horses;
    new_projectile(&S, PROJ_NOTE, NUM_PLAYERS, S.players[PLAYER_MAJKEN].b.x - FX(30), S.players[PLAYER_MAJKEN].b.y - FX(40),
                   VEL(120), 0);
    step_n(&S, 0, 0, 20);
    CHECK(S.players[PLAYER_MAJKEN].horses == horses - 1);

    meeting(4);
    S.players[PLAYER_MAJKEN].b.dir = 1;
    new_projectile(&S, PROJ_NOTE, NUM_PLAYERS, S.players[PLAYER_MAJKEN].b.x + FX(200), S.players[PLAYER_MAJKEN].b.y - FX(30),
                   VEL(-100), 0);
    step_n(&S, 0, IN_ATTACK, 1);
    for (i = 0; i < STEPS_PER_SECOND; i++) step_n(&S, 0, 0, 1);
    CHECK(S.players[PLAYER_MAJKEN].horses == horses);
}

/* three hits: the bell, and the meeting is done a moment later */
static void test_meeting_bell(void)
{
    int sounds, i;
    meeting(5);
    sounds = S.sounds_found;
    S.nack.hits = NACK_HITS - 1;
    S.nack.choir_away = 60 * STEPS_PER_SECOND; /* the frogs under all along */
    until_phase(NACK_SILENT, 20 * STEPS_PER_SECOND);
    clear_notes();
    lasse_on_pad();
    step_n(&S, 0, 0, STEPS_PER_SECOND); /* out to him */
    step_n(&S, IN_ATTACK, 0, 1);
    until_phase(NACK_GIVEN, STEPS_PER_SECOND);
    CHECK(S.nack.phase == NACK_GIVEN);
    {
        int hops = 0;
        for (i = 0; i < NACK_GIVE_TICKS / 2; i++) {
            step_n(&S, 0, 0, 1);
            if (S.players[PLAYER_MAJKEN].b.vy < 0) hops = 1;
        }
        CHECK(hops && nack_playing(&S)); /* he plays for a dance */
    }
    step_n(&S, 0, 0, NACK_GIVE_TICKS);
    CHECK(S.cleared && S.sounds_found == sounds + 1);
}

/* From the first hit the frog choir keeps his time: no silence while it sings; one frog
   knocked down and they all dive, and the silence can come again. */
static void test_meeting_choir(void)
{
    int i, sung = 0, c;
    meeting(6);
    S.nack.hits = 1;
    S.players[PLAYER_LASSE].b.x = S.players[PLAYER_MAJKEN].b.x = FX(340); /* on the islet, away from them */
    step_n(&S, 0, 0, 2);
    CHECK(nack_choir_sings(&S));
    for (i = 0; i < 20 * STEPS_PER_SECOND && !S.nack.choir_tires; i++) {
        clear_notes();
        step_n(&S, 0, 0, 1);
        CHECK(S.nack.phase != NACK_SILENT);
        if (S.nack.phase == NACK_BOW) sung = 1;
    }
    CHECK(sung && S.nack.choir_tires); /* he lowered the bow, and played a round more */
    c = S.nack.choir[1];
    creature_stun(&S, &S.creatures[c], STUN_FALL); /* a cone */
    step_n(&S, 0, 0, 1);
    CHECK(!nack_choir_sings(&S) && S.nack.choir_away > 0);
    for (i = 0; i < NACK_FROGS; i++) CHECK(S.nack.choir[i] < 0);
    for (i = 0; i < 20 * STEPS_PER_SECOND && S.nack.phase != NACK_SILENT; i++) {
        clear_notes();
        step_n(&S, 0, 0, 1);
    }
    CHECK(S.nack.phase == NACK_SILENT);
    for (i = 0; i < NACK_FROG_AWAY + 10; i++) step_n(&S, 0, 0, 1);
    CHECK(nack_choir_sings(&S)); /* up again */
    /* running into one scares them too, and costs no horse */
    {
        int horses = S.players[PLAYER_MAJKEN].horses;
        S.players[PLAYER_MAJKEN].b.x = S.creatures[S.nack.choir[0]].x;
        S.players[PLAYER_MAJKEN].b.y = FX(S.ground_y);
        S.players[PLAYER_MAJKEN].hurt = 0;
        step_n(&S, 0, 0, 2);
        CHECK(!nack_choir_sings(&S) && S.players[PLAYER_MAJKEN].horses == horses);
    }
}

/* left alone, the choir holds off one silence, and then tires and dives by itself */
static void test_meeting_choir_tires(void)
{
    int i;
    meeting(7);
    S.nack.hits = 1;
    S.players[PLAYER_LASSE].b.x = S.players[PLAYER_MAJKEN].b.x = FX(340);
    for (i = 0; i < 40 * STEPS_PER_SECOND && S.nack.phase != NACK_SILENT; i++) {
        clear_notes();
        step_n(&S, 0, 0, 1);
    }
    CHECK(S.nack.phase == NACK_SILENT && !nack_choir_sings(&S) && S.nack.choir_away > 0);
}

/* the computer players win the meeting */
static void test_meeting_bot(void)
{
    static const bot_persona *const P[][2] = { { &BOT_EXPERIENCED, &BOT_EXPERIENCED }, { &BOT_BEGINNER, &BOT_COMPANION },
                                              { &BOT_CHILD, &BOT_COMPANION } };
    int p;
    for (p = 0; p < 3; p++) {
        bot_t b[2];
        int k, n = 0;
        meeting(9);
        for (k = 0; k < 2; k++) bot_init(&b[k], P[p][k], k, 9);
        while (!S.cleared && !S.lost && n++ < 3 * 60 * STEPS_PER_SECOND) {
            input_t in[2];
            for (k = 0; k < 2; k++) in[k] = bot_input(&b[k], &S);
            game_step(&S, in);
        }
        printf("    %s + %s: %s after %d s, %d + %d horses left\n", P[p][0]->name, P[p][1]->name,
               S.cleared ? "won" : S.lost ? "lost" : "not done", n / STEPS_PER_SECOND, (int)S.players[0].horses,
               (int)S.players[1].horses);
        if (p == 0) CHECK(S.cleared);
    }
}

/* the tit in a meeting: Mosslurven is parked far off there, so it comes from the picture's edge
   and is there with the meeting's tip in a few seconds */
static void test_meeting_helper(void)
{
    int n = 0;
    meeting(5);
    CHECK(S.moss.b.x > FX(S.level_length + 1000));
    step_n(&S, 0, 0, 1);
    S.helper.best = S.players[player_front(&S)].b.x;
    S.helper.still = HELP_AFTER - 1;
    while (S.helper.phase != HELP_TIP && n++ < 60 * STEPS_PER_SECOND) {
        step_n(&S, 0, 0, 1);
        if (S.helper.phase == HELP_IN && n == 2)
            CHECK(S.helper.x <= S.camera_x + FX(VIEW_W + HELP_EDGE) && S.helper.x >= S.camera_x - FX(HELP_EDGE));
    }
    CHECK(S.helper.phase == HELP_TIP && helper_tip(&S) == STR_NACK_TIP);
    CHECK(n < 5 * STEPS_PER_SECOND);
    /* and when they get on it is off the same way, not a long flight after him */
    S.nack.hits++;
    step_n(&S, 0, 0, 1);
    CHECK(S.helper.phase == HELP_OUT);
    for (n = 0; S.helper.phase == HELP_OUT && n < 10 * STEPS_PER_SECOND; n++) step_n(&S, 0, 0, 1);
    CHECK(S.helper.phase == HELP_AWAY && n < 4 * STEPS_PER_SECOND);
    CHECK(S.helper.x == S.camera_x + FX(VIEW_W + HELP_EDGE));
}

/* a picture each (network play): in sight of the one in front he is in sight, far as the picture
   between them is from him, and the tit flies from his head */
static void test_split_helper(void)
{
    int n;
    flat_level(&L);
    game_init(&S, &L, 5);
    S.split = 1;
    S.players[0].b.x = FX(1000);
    S.players[1].b.x = FX(2000);
    S.moss.b.x = FX(2300);
    step_n(&S, 0, 0, 1);
    CHECK(S.moss.b.x > S.camera_x + FX(VIEW_W + HELP_EDGE)); /* out of the picture between them */
    CHECK(S.moss.b.x < game_view_target(&S, 1) + FX(VIEW_W)); /* in hers */
    S.helper.best = S.players[player_front(&S)].b.x;
    S.helper.still = HELP_AFTER - 1;
    for (n = 0; n < 5 && S.helper.phase != HELP_IN; n++) step_n(&S, 0, 0, 1);
    CHECK(S.helper.phase == HELP_IN && S.helper.t <= 1);
    CHECK(fx_abs(S.helper.x - S.moss.b.x) < FX(20));
    /* one picture: from its edge, as before */
    game_init(&S, &L, 5);
    S.players[0].b.x = FX(1000);
    S.players[1].b.x = FX(2000);
    S.moss.b.x = FX(2300);
    step_n(&S, 0, 0, 1);
    S.helper.best = S.players[player_front(&S)].b.x;
    S.helper.still = HELP_AFTER - 1;
    for (n = 0; n < 5 && S.helper.phase != HELP_IN; n++) step_n(&S, 0, 0, 1);
    CHECK(S.helper.phase == HELP_IN && S.helper.x <= S.camera_x + FX(VIEW_W + HELP_EDGE) + FX(20) && S.helper.x < S.moss.b.x - FX(50));
}

/* Skogsrået with three: two who stand together are safe also while the third rests (its body is
   kept by its helper, and is nobody to stray from) */
static void test_rade_trio_resting(void)
{
    static const input_t none[NUM_PLAYERS] = { 0 };
    carry_t c;
    rade_t *r = &S.rade;
    int k, lv = -1, rest;
    for (k = 0; k < LEVEL_COUNT; k++)
        if (LEVELS[k].id == 0x22) lv = k;
    CHECK(lv >= 0);
    if (lv < 0) return;
    for (rest = 1; rest >= 0; rest--) {
        CHECK(level_load(&L, LEVELS[lv].data, *LEVELS[lv].size) == 0);
        memset(&c, 0, sizeof c);
        c.pair = PAIR_ALL;
        game_init_carry(&S, &L, 3, &c);
        CHECK(S.player_count == 3 && r->meet);
        r->phase = RADE_SING;
        r->t = 0;
        r->x = FX(330);
        r->face = 1;
        r->listen_t = TICKS(60000);
        S.players[0].b.x = FX(390);
        S.players[1].b.x = FX(440);
        S.players[2].b.x = rest ? FX(100) : FX(480); /* resting, or awake and with them */
        if (rest) {
            S.players[2].horses = 0;
            S.players[2].resting = TICKS(2000);
        }
        for (k = 0; k < 3; k++) game_step(&S, none);
        CHECK(r->phase == RADE_SING);
        CHECK(r->victim < 0 && r->victim2 < 0); /* the two are together: nobody is drawn */
    }
    /* one alone with the two others resting is drawn */
    S.players[1].horses = S.players[2].horses = 0;
    S.players[1].resting = S.players[2].resting = TICKS(2000);
    for (k = 0; k < 3 && r->victim < 0; k++) game_step(&S, none);
    CHECK(r->victim == 0);
}

const test_case ENCOUNTER_TESTS[] = {
    { "the meeting level loads", test_meeting_level },
    { "the tit comes with the tip in a meeting too", test_meeting_helper },
    { "the tit flies from his head when one picture of two has him", test_split_helper },
    { "Skogsrået with three: together is safe while the third rests", test_rade_trio_resting },
    { "Näcken falls silent and the pads stay up", test_meeting_silence },
    { "the key binds him in the silence, swung from the pad", test_meeting_key },
    { "the frog choir keeps Näcken's time", test_meeting_choir },
    { "the frog choir tires after one round", test_meeting_choir_tires },
    { "he lowers the bow before the silence", test_meeting_bow },
    { "the pad drifts out and binds him twice", test_meeting_pad },
    { "notes hurt, cones shoot them down", test_meeting_notes },
    { "three hits give back a bell", test_meeting_bell },
    { "the computer wins the meeting", test_meeting_bot },
    { 0, 0 }
};

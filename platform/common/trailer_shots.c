/*
 * The trailer's shots (trailer_shots.h). Level ids are the fixed ids of campaign.c, not the
 * file names: 0x12 is 1-3 (the chase with the badger), 0x43 is 4-2 (the ride), 0x53 5-3 (the cart). The long version follows the proposal of 2026-12-11:
 * Mosslurven at the glass, the quiet garden and the theft, a shot of each region with its new
 * creature while the music grows an instrument at a time, a ride and a meeting, the two players
 * together, Maran and her dream, the dawn, the gift and the feast, and the title.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "trailer_shots.h"
#include "campaign.h"

#define G1 GIVES_BELL
#define G2 (G1 | GIVES_COWBELL)
#define G3 (G2 | GIVES_FIDDLE)
#define G4 (G3 | GIVES_WHISTLE)
#define G5 (G4 | GIVES_LUR)

static const trailer_shot_t LONG_SHOTS[] = {
    { 0x11, 0, 0, 100, S_KNOCK, 0, "En midsommarnatt …", 0, 0, 0 },
    { 0x11, 0, 0, 80, S_STILL, 0, "… försvann alla ljud.", 0, 0, 0 },
    { 0x12, 0, 40, 90, S_PLAY, 0, "Mosslurven tog dem.", 0, 0, 0 },
    { 0x12, 1850, 40, 75, S_PLAY, G1, "Grävlingen gräver hål i vägen", 0, 0, 0 },
    { 0x21, 2650, 60, 75, S_PLAY, G1, "Ugglan vakar i gläntan", 0, 0, 0 },
    { 0x31, 2620, 60, 75, S_PLAY, G2, "Dimman döljer stigen", 0, 0, 0 },
    { 0x41, 2450, 60, 75, S_PLAY, G2, "Irrbloss och gungfly", 0, 0, 0 },
    { 0x51, 3450, 60, 75, S_PLAY, G3, "Vättarna blir till sten", 0, 0, 0 },
    { 0x61, 2800, 60, 75, S_PLAY, G3, "Skatorna snor blommor", 0, 0, 0 },
    { 0x43, 0, 580, 75, S_PLAY, G4, "Bäckahästen skenar", 0, 0, 0 },
    { 0x33, 0, 300, 75, S_PLAY, G4, "Näcken spelar falskt", 0, 0, 0 },
    { 0x53, 0, 500, 100, S_PLAY, G5, "Två spelare – vid samma tangentbord eller över nätet", 0, 0, 0 },
    { 0x21, 0, 0, 75, S_MARA, 0, "Stå inte still för länge …", 0, 0, 0 },
    { 0x21, 0, 40, 75, S_DREAM, 0, 0, 0, 0, 0 },
    { 0x62, 0, 300, 100, S_PLAY, G5, "I gryningen …", 0, 0, 0 },
    { 0x63, 0, 0, 200, S_FINALE, 0, "… ingen strid. Bara rätt gåva.", 0, 0, 0 },
    { 0x63, 0, 0, 150, S_FEAST, GIVES_ALL, 0, 0, 0, 0 },
    { 0x63, 0, 0, 175, S_TITLE, GIVES_ALL, 0, 0, 0, 0 },
};

static const trailer_shot_t SHORT_SHOTS[] = {
    { 0x11, 0, 0, 60, S_KNOCK, 0, "En midsommarnatt försvann alla ljud …", 0, 0, 0 },
    { 0x12, 1850, 40, 40, S_PLAY, G1, 0, 0, 0, 0 },
    { 0x31, 2620, 60, 40, S_PLAY, G2, 0, 0, 0, 0 },
    { 0x51, 3450, 60, 40, S_PLAY, G3, 0, 0, 0, 0 },
    { 0x43, 0, 600, 40, S_PLAY, G4, 0, 0, 0, 0 },
    { 0x63, 0, 0, 70, S_FEAST, GIVES_ALL, 0, 0, 0, 0 },
    { 0x63, 0, 0, 85, S_TITLE, GIVES_ALL, 0, 0, 0, 0 },
};

#define COUNT(a) ((int)(sizeof a / sizeof a[0]))

int trailer_count(int version) { return version == 3 ? trailer3_count() : version == 2 ? trailer2_count() : version ? COUNT(SHORT_SHOTS) : COUNT(LONG_SHOTS); }

const trailer_shot_t *trailer_shot(int version, int s)
{
    if (s < 0 || s >= trailer_count(version)) return 0;
    if (version == 3) return trailer3_shot(s);
    if (version == 2) return trailer2_shot(s);
    return version ? &SHORT_SHOTS[s] : &LONG_SHOTS[s];
}

int trailer_level_index(int32_t id)
{
    int k;
    for (k = 0; k < LEVEL_COUNT; k++)
        if (LEVELS[k].id == id) return k;
    fprintf(stderr, "ingen bana %02x\n", (unsigned)id);
    exit(1);
}

void trailer_inputs(bot_t bots[NUM_PLAYERS], const game_state *g, const trailer_shot_t *sh, input_t in[NUM_PLAYERS])
{
    const trailer_key_t *kk;
    int k;
    for (k = 0; k < g->player_count; k++)
        in[k] = sh->special == S_STILL || sh->special == S_MARA || sh->special == S_KNOCK ? 0 : bot_input(&bots[k], g);
    /* the script, over the computer (its bot still sees the step, so it plays on from there) */
    for (kk = sh->keys; kk && kk->steps > 0; kk++)
        if (g->tick >= kk->at && g->tick < kk->at + kk->steps && kk->player >= 0 && kk->player < g->player_count)
            in[kk->player] = (input_t)kk->keys;
}

int trailer_start(game_state *g, level_t *lv, bot_t bots[NUM_PLAYERS], const trailer_shot_t *sh)
{
    input_t none[NUM_PLAYERS] = { 0 };
    carry_t carry;
    int which = trailer_level_index(sh->id), i, k;
    if (level_load(lv, LEVELS[which].data, *LEVELS[which].size) != 0) exit(1);
    if (sh->special == S_DREAM) level_mirror(lv);
    if (sh->pair) {
        memset(&carry, 0, sizeof carry);
        carry.pair = sh->pair;
        game_init_carry(g, lv, 11, &carry);
    } else {
        game_init(g, lv, 11); /* (the first trailer, as it always was) */
    }
    if (sh->special == S_DREAM) dream_init(g);
    for (i = 0; i < g->player_count; i++) bot_init(&bots[i], &BOT_EXPERIENCED, i, 5 + i);
    if (sh->x > 0) {
        /* put down at the creature the shot is about, with Mosslurven ahead */
        for (k = 0; k < g->player_count; k++) {
            g->players[k].b.x = FX(sh->x - 40 * k);
            g->players[k].b.vx = 0;
        }
        if (g->moss.b.x < FX(sh->x + 300)) g->moss.b.x = FX(sh->x + 520); /* (in a chase he is ahead already) */
        g->camera_x = FX(sh->x - 300);
    }
    if (sh->special == S_FINALE || sh->special == S_FEAST || sh->special == S_TITLE) {
        g->kulle.phase = KULLE_SIT;
        g->kulle.t = KULLE_SIT_TICKS - 1;
        g->moss.escaped = 0;
        g->moss.b.x = FX(kulle_pile_x(2));
        g->players[0].b.x = FX(260);
        g->players[1].b.x = FX(200);
        game_step(g, none);
        if (sh->special != S_FINALE) {
            g->kulle.phase = KULLE_DANCE;
            g->kulle.given = GIFT_NOTES;
            g->kulle.t = sh->special == S_TITLE ? KULLE_GUESTS_IN + 60 : 0;
            g->moss.b.x = FX(KULLE_POLE_X + 60);
        }
    }
    if (sh->special == S_MARA) {
        g->mara_ok = 1;
        g->mara_t = TICKS(9000);
    }
    for (i = 0; i < sh->start; i++) {
        input_t in[NUM_PLAYERS];
        trailer_inputs(bots, g, sh, in);
        game_step(g, in);
    }
    return which;
}

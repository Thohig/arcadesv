/*
 * The second trailer's game shots, "Välj två" (docs/planer/PLAN_TRAILER2.md, tools/trailer/trailer2.c): version 2
 * of trailer_shots.h. Frames are counted at TRAILER_FPS (25) as in the first trailer; the web and
 * tools/trailer/trailer2.c play them a step a picture at 50. Where in the levels things happen was found
 * with `msnt_trailer2 sok`; `start` is game steps played before the shot is filmed.
 * tools/trailer/klipp.txt cuts them in by number: keep the numbers when a shot is changed.
 */
#include "trailer_shots.h"
#include "campaign.h"

#define LM PAIR_LASSE_MAJKEN
#define LS PAIR_LASSE_STINA
#define MS PAIR_MAJKEN_STINA
#define G1 GIVES_BELL
#define G2 (G1 | GIVES_COWBELL)
#define G3 (G2 | GIVES_FIDDLE)
#define G4 (G3 | GIVES_WHISTLE)
#define G5 (G4 | GIVES_LUR)

/* Stina (player 1) blows her whistle at the will-o'-wisps of Myren 4-1 (↓ + attack: only the wave) */
static const trailer_key_t STINA_CALL[] = {
    { 246, 5, 1, IN_DOWN }, /* she stops, on the ground at x 946 ... */
    { 251, 30, 1, IN_DOWN | IN_ATTACK }, /* ... and blows: the light at x 1060 is lulled */
    { 0, 0, 0, 0 },
};

/* Majken (player 1) waits for Lasse, walks back and jumps up on his shoulders, in 1-1: the
   computer no longer does it by itself there since her one attack is the dandelion */
static const trailer_key_t MAJKEN_UP[] = {
    { 691, 9, 1, 0 },
    { 700, 25, 1, IN_LEFT },
    { 725, 6, 1, IN_JUMP | IN_LEFT },
    { 731, 80, 1, 0 }, /* and sits */
    { 0, 0, 0, 0 },
};

static const trailer_shot_t SHOTS[] = {
    /* akt 2: what each one can do */
    /* 0 */ { 0x11, 0, 690, 40, S_PLAY, 0, 0, LM, MAJKEN_UP, 0 }, /* Lasse: Majken up on his shoulders, the gate */
    /* 1 */ { 0x51, 0, 190, 45, S_PLAY, 0, 0, LM, 0, 0 }, /* Lasse lifts a stone (Berget) */
    /* 2 */ { 0x11, 0, 670, 45, S_PLAY, 0, 0, MS, 0, 0 }, /* Majken slides under a gärdesgård */
    /* 3 */ { 0x31, 0, 160, 38, S_PLAY, 0, 0, LM, 0, 0 }, /* Majken's dandelion */
    /* 4 */ { 0x11, 0, 760, 40, S_PLAY, 0, 0, LS, 0, 0 }, /* Stina crawls under a gärdesgård */
    /* 5 */ { 0x41, 0, 200, 45, S_PLAY, 0, 0, LS, STINA_CALL, 0 }, /* the whistle lulls a will-o'-wisp */
    /* akt 2: the three pairs together */
    /* 6 */ { 0x33, 0, 50, 33, S_PLAY, 0, 0, LM, 0, 0 }, /* Lasse + Majken */
    /* 7 */ { 0x23, 0, 655, 33, S_PLAY, 0, 0, LS, 0, 0 }, /* Lasse + Stina */
    /* 8 */ { 0x51, 0, 795, 36, S_PLAY, 0, 0, MS, 0, 0 }, /* Majken + Stina */
    /* akt 3: the chase, a shot a region while the music grows */
    /* 9 */ { 0x12, 1850, 40, 38, S_PLAY, G1, 0, LM, 0, 0 },
    /* 10 */ { 0x21, 2650, 60, 38, S_PLAY, G1, 0, LS, 0, 0 },
    /* 11 */ { 0x31, 2620, 60, 38, S_PLAY, G2, 0, MS, 0, 0 },
    /* 12 */ { 0x41, 2450, 60, 38, S_PLAY, G2, 0, LM, 0, 0 },
    /* 13 */ { 0x51, 3450, 60, 38, S_PLAY, G3, 0, LS, 0, 0 },
    /* 14 */ { 0x61, 2800, 60, 43, S_PLAY, G4, 0, MS, 0, 0 }, /* the magpies */
    /* 15 */ { 0x61, 0, 1140, 33, S_PLAY, G4, 0, LM, 0, 0 }, /* his trap: the moss ball */
    /* 16 */ { 0x11, 0, 1470, 65, S_PLAY, G5, 0, LM, 0, 0 }, /* he slips away at the last moment */
    /* 17 */ { 0x21, 0, 150, 25, S_DREAM, 0, 0, LM, 0, TF_NO_VEIL }, /* Maran's dream, mirrored */
    /* akt 4: the same steps on both computers */
    /* 18 */ { 0x51, 0, 150, 225, S_PLAY, G5, 0, LM, 0, 0 },
    /* akt 5: he sits down at last, the music box plays; the title over the feast */
    /* 19 */ { 0x63, 0, 0, 100, S_FINALE, 0, 0, LM, 0, 0 },
    /* 20 */ { 0x63, 0, 0, 75, S_FEAST, GIVES_ALL, 0, LM, 0, 0 },
};

int trailer2_count(void) { return (int)(sizeof SHOTS / sizeof SHOTS[0]); }

const trailer_shot_t *trailer2_shot(int s) { return s >= 0 && s < trailer2_count() ? &SHOTS[s] : 0; }

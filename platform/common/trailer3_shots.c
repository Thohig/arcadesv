/*
 * The third trailer's game shots, "Papperteatern" (docs/planer/PLAN_TRAILER3.md): version 3 of
 * trailer_shots.h. All in the Christmas night (the web films them with jul=1, and the sound is
 * made with the Christmas instruments); the web films them in 2,5D. Frames are counted at
 * TRAILER_FPS (25) as in the other trailers, and played a step a picture at 50.
 * tools/trailer/klipp3.txt cuts them in by number: keep the numbers when a shot is changed.
 */
#include "trailer_shots.h"
#include "campaign.h"

#define LM PAIR_LASSE_MAJKEN
#define LS PAIR_LASSE_STINA
#define MS PAIR_MAJKEN_STINA

/* Stina (player 1) blows the long tone (↓ + attack) at the will-o'-wisps of Myren 4-1, as in
   the second trailer */
static const trailer_key_t STINA_CALL[] = {
    { 246, 5, 1, IN_DOWN },
    { 251, 30, 1, IN_DOWN | IN_ATTACK },
    { 0, 0, 0, 0 },
};

static const trailer_shot_t SHOTS[] = {
    /* akt 2: the flat picture that comes apart, and the sweep from SVG to 2,5D */
    /* 0 */ { 0x21, 0, 0, 125, S_PLAY, 0, 0, LS, 0, 0 }, /* Skogen from its start: the layers come apart */
    /* 1 */ { 0x21, 1500, 40, 100, S_PLAY, 0, 0, LS, 0, 0 }, /* Skogen: the sweep */
    /* akt 3: the light */
    /* 2 */ { 0x22, 0, 120, 100, S_PLAY, 0, 0, LS, 0, 0 }, /* snow on the depth in Skogen */
    /* 3 */ { 0x31, 0, 160, 100, S_PLAY, 0, 0, LS, 0, TF_QUIET }, /* Stina's lantern at Tjärnen */
    /* 4 */ { 0x41, 0, 200, 100, S_PLAY, 0, 0, LS, STINA_CALL, TF_QUIET }, /* Myren: mist and will-o'-wisps */
    /* 5 */ { 0x42, 0, 300, 100, S_PLAY, 0, 0, LM, 0, 0 }, /* the lantern men's ring dance */
    /* 6 */ { 0x61, 0, 0, 100, S_PLAY, 0, 0, MS, 0, TF_QUIET }, /* the Gnome at the hill */
    /* 7 */ { 0x11, 0, 40, 100, S_PLAY, 0, 0, LM, 0, 0 }, /* Trädgården in the snow */
    /* akt 5: the feast round the tree, under the title */
    /* 8 */ { 0x63, 0, 0, 250, S_FEAST, GIVES_ALL, 0, LM, 0, TF_QUIET },
};

int trailer3_count(void) { return (int)(sizeof SHOTS / sizeof SHOTS[0]); }

const trailer_shot_t *trailer3_shot(int s) { return s >= 0 && s < trailer3_count() ? &SHOTS[s] : 0; }

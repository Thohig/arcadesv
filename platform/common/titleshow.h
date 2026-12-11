/*
 * The title screen's little play: Mosslurven teases the players and the camera. He hides in
 * the moss and peeks out; when the camera comes closer he leaps off the other way, and when
 * it whips after him he is gone and pops up behind its back. He dances at it, slips away from
 * it again, comes right up to the glass and knocks on it, and sneaks back into the moss. Then
 * it starts over.
 *
 * Shared by the Mac and SDL (scene.c) and the web page (msnt_title_show in web_api.c), so the
 * play is the same everywhere. Only a function of time: nothing is kept between calls.
 *
 * Units are world units (prototype pixels): the view is 900 wide and 460 high, and of it the
 * middle SEEN_W (613, from x = 143.5 when the camera is at rest) is what is seen. `cam` moves
 * the camera to the right of its rest.
 */
#ifndef MSNT_TITLESHOW_H
#define MSNT_TITLESHOW_H

#include <stdint.h>

#define TITLE_SHOW_MS 24000 /* one round of the play */

typedef enum {
    TS_GONE = 0, /* not in the picture */
    TS_HIDE, /* down in the moss: k (0..1000) of the way down; at 1000 he peeks out */
    TS_JUMP, /* in the air; vy < 0 going up */
    TS_FLEE, /* leaping away with the music box pressed to his chest */
    TS_WALK, /* sneaking */
    TS_DANCE, /* stepping from foot to foot at the camera */
    TS_IDLE, /* standing, breathing (a grin, close up) */
    TS_KNOCK /* close up: he leans in and knocks his nose on the glass; k (0..1000) of the knock */
} title_pose;

typedef struct {
    int32_t cam; /* the camera, to the right of its rest */
    int32_t pose; /* title_pose */
    int32_t x, y; /* his feet, in world units (y down; the ground is at 380) */
    int32_t dir; /* -1 facing left, 1 right */
    int32_t vx, vy; /* units a second: the walk and leap cycles, up or down in a jump */
    int32_t k; /* TS_HIDE: how far down; TS_KNOCK: the swing; 0..1000 */
    /* close up at the glass: `big` is his size in percent (0: not close up), and then x and y
       are his feet in units from the seen part's left edge and the top */
    int32_t big;
    /* the knocks: how many have landed in this round of knocking, where the last one hit (seen
       part's units) and how long ago, in ms (-1: none yet) */
    int32_t knocks, knock_x, knock_y, knock_ms;
} title_show_t;

void title_show(int32_t ms, title_show_t *t);

/* The play's sounds (SFX_*) whose moments fall after `from` and up to `to`, in the same ms as
   title_show (the play repeats): writes at most `max` to `ids` and returns how many. */
int title_show_sounds(int32_t from, int32_t to, int32_t *ids, int max);

#endif

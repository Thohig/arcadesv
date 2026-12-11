/* The title screen's little play: see titleshow.h. */
#include <string.h>
#include "titleshow.h"
#include "game.h"

#define GROUND_Y 380

/* t from a to b, eased in and out, as 0..1000 */
static int32_t ease(int32_t t, int32_t a, int32_t b)
{
    int32_t u;
    if (t <= a) return 0;
    if (t >= b) return 1000;
    u = (t - a) * 1000 / (b - a);
    return u * u / 1000 * (3000 - 2 * u) / 1000;
}

/* straight from v0 to v1 while t goes from a to b */
static int32_t lerp(int32_t t, int32_t a, int32_t b, int32_t v0, int32_t v1)
{
    if (t <= a) return v0;
    if (t >= b) return v1;
    return v0 + (v1 - v0) * (t - a) / (b - a);
}

/* The camera: where it rests, looks closer, whips after him, turns to him, lunges and gives up. */
static const int32_t CAM[][2] = {
    { 0, 0 }, { 2000, 0 }, { 3400, 120 }, { 4300, 120 }, { 5300, -260 }, { 8400, -260 }, { 10000, 20 },
    { 11000, 20 }, { 11600, 170 }, { 13000, 170 }, { 14000, 60 }, { 17600, 60 }, { 19000, 0 }, { TITLE_SHOW_MS, 0 },
};

static int32_t camera(int32_t ms)
{
    int i;
    for (i = 1; i < (int)(sizeof CAM / sizeof CAM[0]); i++)
        if (ms < CAM[i][0]) return CAM[i - 1][1] + (CAM[i][1] - CAM[i - 1][1]) * ease(ms, CAM[i - 1][0], CAM[i][0]) / 1000;
    return 0;
}

/* a jump from (x0) to (x1) between a and b, `h` high at the top */
static void jump(title_show_t *t, int32_t ms, int32_t a, int32_t b, int32_t x0, int32_t x1, int32_t h)
{
    int32_t u = (ms - a) * 1000 / (b - a); /* 0..1000 */
    t->pose = TS_JUMP;
    t->x = lerp(ms, a, b, x0, x1);
    t->y = GROUND_Y - 4 * h * u / 1000 * (1000 - u) / 1000;
    t->vx = (x1 - x0) * 1000 / (b - a);
    t->vy = u < 500 ? -1 : 1;
}

/* a run from x0 to x1 between a and b */
static void run(title_show_t *t, int32_t ms, int32_t a, int32_t b, int32_t x0, int32_t x1, int pose)
{
    t->pose = pose;
    t->x = lerp(ms, a, b, x0, x1);
    t->vx = (x1 - x0) * 1000 / (b - a);
    t->dir = x1 < x0 ? -1 : 1;
}

/* Close up at the glass, from 14000 to 17600: up from under the bottom edge on the right,
   three knocks with his nose (he leans in and grows a little as he comes at the glass), a grin,
   and down again. */
#define KNOCK_AT 14000
#define KNOCK_END 17600
static const int32_t KNOCKS[3] = { 15000, 15450, 15900 };
#define KNOCK_SWING 260 /* ms of one swing; the knuckles hit half way */

static void close_up(title_show_t *t, int32_t ms)
{
    int i;
    int32_t rise = ease(ms, KNOCK_AT, KNOCK_AT + 600) - ease(ms, KNOCK_END - 600, KNOCK_END);
    t->big = 230;
    t->dir = -1; /* facing into the picture, at the glass */
    t->x = 500;
    t->y = 560 + 300 - 300 * rise / 1000; /* his feet far under the bottom edge: only his top shows */
    t->pose = TS_IDLE;
    for (i = 0; i < 3; i++) {
        int32_t s = ms - (KNOCKS[i] - KNOCK_SWING / 2);
        if (s >= 0 && s < KNOCK_SWING) {
            int32_t lean;
            t->pose = TS_KNOCK;
            t->k = s * 1000 / KNOCK_SWING;
            lean = t->k < 500 ? t->k * 2 : (1000 - t->k) * 2; /* 0..1000..0, at the glass half way */
            t->x -= 18 * lean / 1000;
            t->big += 20 * lean / 1000;
        }
        if (ms >= KNOCKS[i]) {
            t->knocks = i + 1;
            t->knock_ms = ms - KNOCKS[i];
        }
    }
    /* where his nose meets the glass (at 250 %, leaning in) */
    t->knock_x = 500 - 18 - 111;
    t->knock_y = 560 - 249;
}

void title_show(int32_t ms, title_show_t *t)
{
    memset(t, 0, sizeof *t);
    ms %= TITLE_SHOW_MS;
    if (ms < 0) ms += TITLE_SHOW_MS;
    t->cam = camera(ms);
    t->y = GROUND_Y;
    t->dir = -1;
    t->knock_ms = -1;
    if (ms < 3400) { /* in the moss on the right, peeking; the camera comes closer to look */
        t->pose = TS_HIDE;
        t->x = 620;
        t->k = 1000;
    } else if (ms < 3800) { /* found out: up and away, the other way */
        jump(t, ms, 3400, 3800, 620, 560, 70);
    } else if (ms < 5600) { /* off to the left, faster than the camera can follow */
        run(t, ms, 3800, 5600, 560, -520, TS_FLEE);
    } else if (ms < 6400) { /* the camera finds nothing */
        t->pose = TS_GONE;
    } else if (ms < 8000) { /* behind its back, at the right edge */
        t->pose = TS_HIDE;
        t->x = 470;
        t->k = 1000;
    } else if (ms < 8400) {
        jump(t, ms, 8000, 8400, 470, 470, 50);
    } else if (ms < 11000) { /* dancing at the camera as it turns to him */
        t->pose = TS_DANCE;
        t->x = 470;
    } else if (ms < 12200) { /* it lunges at him: he slips off the other way */
        run(t, ms, 11000, 12200, 470, -250, TS_FLEE);
    } else if (ms < KNOCK_AT) {
        t->pose = TS_GONE;
    } else if (ms < KNOCK_END) { /* right at the glass: knock, knock, knock */
        close_up(t, ms);
    } else if (ms < 19000) {
        t->pose = TS_GONE;
    } else if (ms < 22600) { /* sneaking back in, in plain sight */
        run(t, ms, 19000, 22600, -80, 620, TS_WALK);
    } else { /* and down into the moss again */
        t->pose = TS_HIDE;
        t->x = 620;
        t->dir = 1;
        t->k = lerp(ms, 22600, 23200, 0, 1000);
    }
}

/* The play's sounds, at their moments in a round */
static const int32_t CUES[][2] = {
    { 3350, SFX_RUSTLE }, /* found out: up out of the moss */
    { 3400, SFX_JUMP },
    { 7950, SFX_RUSTLE }, /* behind its back */
    { 8000, SFX_JUMP },
    { 8300, SFX_GIGGLE },
    { 11050, SFX_GIGGLE }, /* he slips off from the lunge */
    { 15000, SFX_KNOCK }, /* knock, knock, knock on the glass */
    { 15450, SFX_KNOCK },
    { 15900, SFX_KNOCK },
    { 16500, SFX_GIGGLE }, /* and a grin */
    { 22650, SFX_RUSTLE }, /* down into the moss again */
};

int title_show_sounds(int32_t from, int32_t to, int32_t *ids, int max)
{
    int32_t round;
    int n = 0, i;
    if (to <= from || from < 0) return 0;
    if (to - from > TITLE_SHOW_MS) from = to - TITLE_SHOW_MS;
    for (round = from / TITLE_SHOW_MS; round <= to / TITLE_SHOW_MS; round++)
        for (i = 0; i < (int)(sizeof CUES / sizeof CUES[0]) && n < max; i++) {
            int32_t at = round * TITLE_SHOW_MS + CUES[i][0];
            if (at > from && at <= to) ids[n++] = CUES[i][1];
        }
    return n;
}

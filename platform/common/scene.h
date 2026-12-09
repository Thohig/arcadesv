/*
 * Draws the game state into an 8-bit surface. Shared by every shell (SDL, web, Mac), so the
 * game looks the same everywhere. For now everything is placeholder shapes; the sprite and
 * background pipeline (tools/build_assets.py) replaces them in a later step.
 *
 * The scene also keeps presentation-only state (floating texts, screen shake, effects). That
 * state is not part of the deterministic core.
 */
#ifndef MSNT_SCENE_H
#define MSNT_SCENE_H

#include "game.h"
#include "render8.h"

#define SCENE_MAX_TEXTS 16

/* World to screen: the prototype view (900 world units wide) fills 640 pixels. */
#define VIEW_SCALE_NUM 32
#define VIEW_SCALE_DEN 45
#define VIEW_TOP (-215) /* world y at the top of the screen; world y 460 is the bottom */

typedef struct {
    char text[96];
    fx x, y;
    int ms; /* time left */
} scene_text;

typedef struct {
    scene_text texts[SCENE_MAX_TEXTS];
    int shake_ms, shake_strength;
    int watch_ms;
    fx watch_x, watch_y;
    int shock_ms;
    fx shock_x, shock_y;
    int clock_ms; /* running time, for blinking and small animations */
    int debug;
    int fps;
} scene_t;

typedef enum { OVERLAY_NONE = 0, OVERLAY_TITLE, OVERLAY_PAUSE } scene_overlay;

void scene_init(scene_t *sc);
/* Call after every game_step to pick up its events. */
void scene_take_events(scene_t *sc, const game_state *s);
/* Advance presentation timers by real time. */
void scene_update(scene_t *sc, int ms);
void scene_draw(scene_t *sc, const game_state *s, surface8 *dst, scene_overlay overlay);
const rgb8 *scene_palette(void); /* 256 entries */

#endif

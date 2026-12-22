/*
 * Draws the game state into an 8-bit surface. Shared by every shell (SDL, web, Mac), so the
 * game looks the same everywhere. The pictures are the prototype's, captured by
 * tools/bilder/capture_art.py and packed by tools/bilder/build_assets.py.
 *
 * The scene also keeps presentation-only state (floating texts, screen shake, effects). That
 * state is not part of the deterministic core.
 */
#ifndef MSNT_SCENE_H
#define MSNT_SCENE_H

#include "game.h"
#include "render8.h"
#include "menu.h"
#include "strings.h"

#define SCENE_MAX_TEXTS 16

/* World to screen: the picture (world y 0..460) fills the 480 rows, so 613 of the
   prototype's 900 world units fit across; the view is centred on the core's camera. The
   plaques lie over the top of the picture. */
#define VIEW_SCALE_NUM 24
#define VIEW_SCALE_DEN 23
#define VIEW_TOP 0 /* world y at the top of the screen */

typedef struct {
    char text[144]; /* the longest floating text is 97 bytes in UTF-8 */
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
    int splash_ms, splash_big;
    fx splash_x, splash_y;
    int clock_ms; /* running time, for blinking and small animations */
    int debug;
    int low_detail; /* three merged background layers instead of six, for slow Macs */
    int jul; /* the Christmas night (docs/JUL.md): snow on the ground and in the air */
    int clean; /* no plaques, messages or level name: for the trailer (tools/trailer/trailer.c) */
    char net_line[96]; /* over the network: whom with, or a broken connection ("" for nothing) */
    int drawn_ms; /* clock_ms at the last draw */
    /* the title play's sounds that came due at the last draw (SFX_*), for the shell to play */
    int32_t title_sfx[4];
    int title_sfx_n;
    /*
     * Above the pictures the screen is one flat sky colour with the plaques on it, and almost
     * nothing there changes. scene_draw redraws only the rows that something was drawn over in
     * the previous frame, and marks in `changed` the rows that may differ from the previous
     * frame, so a shell can copy less to the screen. This needs the same pixel buffer
     * every frame; call scene_invalidate when its contents are unknown.
     */
    int full; /* redraw everything next frame */
    int band; /* rows above this are the flat sky */
    uint8_t touched[SCREEN_H]; /* rows drawn over in the last frame */
    uint32_t hud_sig; /* what the plaques showed last frame */
    /* the medallion's own timers, on the scene's clock (never the game's) */
    int gui_flowers, pop_flower, pop_ms; /* the flower last picked hops for a moment */
    int matches1; /* the brave setting (docs/planer/PLAN_MODIGT.md): its matches + 1, set by the shell; 0: off */
    int name_level, name_ms; /* "Bana 2-3" shows for three seconds as a level starts */
    int tip_id, tip_ms; /* Tomten's tip shown and since when (a long one goes after 12 s) */
    int tips_level, tips_n, tips_id[8], tips_ms[8]; /* the tips shown in this level, and when first */
    uint8_t changed[SCREEN_H]; /* 1: the row may differ from the previous frame */
    int32_t phase[CHAR_COUNT]; /* walk cycle of each character, 1/65536 strides */
    int fps;
    const menu_t *menu; /* drawn when the overlay is not OVERLAY_NONE */
    uint32_t page_shown; /* what scene_draw_page last drew, 0 if something else */
    uint32_t page_menu_sig; /* and the menu over it then (menu_sig) */
    int level; /* the level shown (scene_set_level): its name in the corner, its pictures; -1: none */
    /* the great tit on Mosslurven's head (only for the picture) */
    int tit_set, tit_x, tit_y, tit_dir, tit_pip_ms, tit_away_ms;
    /* the figures' moods (only the picture): who picked something cheers; Mosslurven standing */
    int cheer_ms, cheer_x, moss_still_ms;
    /* network play: this machine's own picture (game_view_target), eased step by step */
    int view_on;
    fx view_x;
    /* the lanterns along the level (scene_set_lanterns); the first `lanterns_lit` are lit */
    int lantern_count, lanterns_lit;
    int lantern_x[MAX_CHECKPOINTS];
    /* the player's records (records.h), set by the shell: the wreath by the level's name, and
       on the page after a level the flowers missed in it ("" none) */
    int wreath;
    char page_note[320]; /* (RECORDS_LINE_MAX) */
    /* a sentence after the story page's text (campaign_page_more), set by the shell; 0 none */
    int page_more;
    /* the companion points at a plate or gate (bot_t.point_x; 0 none), set by the shell */
    int point_who, point_x;
    /* Maran's dream: when it began and when they woke (the scene's clock), for the veil */
    int dream_was, dream_ms, wake_ms, veil_on;
    /* the game's clock and dream as last seen: a level that starts is told by them (scene.c) */
    int32_t seen_tick, seen_dream;
} scene_t;

typedef enum { OVERLAY_NONE = 0, OVERLAY_TITLE, OVERLAY_PAUSE } scene_overlay;

void scene_init(scene_t *sc);
/* The play comes on the screen (from a page, the title): the last picture's texts and effects
   go. What belongs to a level's start (its name, Tomten's tips, the dream) the scene resets
   by itself, when the game it is shown starts a level. */
void scene_init_level(scene_t *sc);
/* Network play: after every step, follow player `me` with a picture of its own (snap: at once,
   as when a level starts). Off when the game has no picture each (game_state.split). */
void scene_follow_view(scene_t *sc, const game_state *s, int me, int snap);
/* Call after every game_step to pick up its events. */
void scene_take_events(scene_t *sc, const game_state *s);
/* Advance presentation timers by real time. */
void scene_update(scene_t *sc, int ms);
void scene_draw(scene_t *sc, const game_state *s, surface8 *dst, scene_overlay overlay);
/* The level's lanterns (level_t.check_x) and how many are lit (campaign_t.check_next). */
void scene_set_lanterns(scene_t *sc, int count, const int32_t *x, int lit);
void scene_invalidate(scene_t *sc); /* the next scene_draw draws every row */
/* A story page (campaign.h), or with page -1 only its picture (behind the title). Draws only
   when the page or overlay changes; `changed` says what to copy. */
void scene_draw_page(scene_t *sc, surface8 *dst, int page, scene_overlay overlay);
/* The level about to be played or being played: its pictures, its name in the corner, and its
   region's palette. Call it when its page is shown, so the palette changes behind the page. */
void scene_set_level(scene_t *sc, int level);
/* The level to show behind the title (0) or the end (1): its region holds their pictures. */
int scene_title_level(int end);
const rgb8 *scene_palette(void); /* 256 entries: the palette of the region shown */
unsigned scene_palette_serial(void); /* changes when scene_palette does: set the screen's colours again */

/* a figure's name (core/figure.h's CHAR_*): the shells name the one in a place by it */
string_id scene_fig_name(int32_t type);

#endif

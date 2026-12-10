/*
 * The game around the levels: story pages, the order of the levels, the night that carries
 * on from level to level, and what happens at dawn.
 *
 * Like the rest of the core it is deterministic and driven only by the players' input, so
 * every shell (and later both ends of a network game) goes through it in step. The title
 * screen and the pause are the shells' own business; they start a campaign with
 * campaign_new or campaign_continue and then call campaign_step 50 times a second.
 *
 *   page (story) --turn--> level --near-capture--> next level's page ... --> the end page
 *                            \--dawn--> dawn page --> the region's first level again
 *
 * Inside a long level the lanterns of the map's "checkpoints" layer light up as the players pass
 * them: a game over then starts again at the last one lit, as the level was then, instead of
 * from the page before the level. The night that went meanwhile is not given back.
 */
#ifndef MSNT_CAMPAIGN_H
#define MSNT_CAMPAIGN_H

#include "game.h"

typedef enum { PAGE_INTRO = 0, PAGE_TJARNEN, PAGE_DAWN, PAGE_END, PAGE_BACKEN, PAGE_NACKEN, PAGE_TRADGARDEN, PAGE_JAKT, PAGE_SKOGEN, PAGE_RADET, PAGE_MYREN, PAGE_RING, PAGE_BERGET, PAGE_COUNT } story_page;

/* One entry of the game's level list (assets/levels/levels.c). */
typedef struct {
    const uint8_t *data;
    const size_t *size; /* a pointer: the generated sizes are not constant expressions in C */
    int32_t region; /* 1..6 */
    int32_t page; /* story_page shown before the level */
    int32_t gives; /* GIVES_*: the instruments the music gains once the level is done */
} level_info;

/* The music grows with the meetings, not with how many sounds were found: each meeting gives
   one instrument for the rest of the night (music.c). */
#define GIVES_BELL (1 << SOUND_BELL)
#define GIVES_WHISTLE (1 << SOUND_WHISTLE)
#define GIVES_COWBELL (1 << SOUND_COWBELL)
#define GIVES_CHURCHBELL (1 << SOUND_CHURCHBELL)
#define GIVES_FIDDLE (1 << 8)
/* the instruments of every level before `level` */
int32_t campaign_instruments(int32_t level);

typedef enum {
    CAMP_PAGE = 0, /* a story page; jump or attack turns it */
    CAMP_PLAY, /* in a level */
    CAMP_DAWN, /* the night ran out: the level stays on screen a moment */
    CAMP_OVER, /* the last page was turned: back to the title */
    CAMP_LOST /* both ran out of horses: the level stays on screen a moment, then starts over */
} campaign_mode;

/* What is saved between sessions: enough to continue at the last level's page. */
typedef struct {
    int32_t level; /* index in the level list */
    int32_t night, sounds; /* when that level starts */
    int32_t region_level, region_night, region_sounds; /* where dawn sends you back to */
} progress_t;

typedef struct {
    int32_t mode;
    int32_t t; /* steps in this mode */
    int32_t page;
    int32_t level_loaded; /* index of the level in `level`, or -1 */
    int32_t saves; /* counts up whenever `progress` should be saved */
    uint32_t seed;
    int32_t split; /* network play: game_state.split in every level */
    input_t prev[NUM_PLAYERS];
    progress_t progress;
    level_t level;
    game_state game; /* the level being played (valid in CAMP_PLAY and CAMP_DAWN) */
    int32_t check_next; /* the next lantern of the level to light; those before it are lit */
    int32_t has_check; /* `check` holds the level as it was at the last lantern */
    game_state check;
} campaign_t;

extern const level_info LEVELS[];
extern const int32_t LEVEL_COUNT;

void campaign_new(campaign_t *c, uint32_t seed);
/* Continues at a saved checkpoint. Returns 0, or -1 if the progress is not usable (then it
   starts a new game). */
int campaign_continue(campaign_t *c, const progress_t *saved, uint32_t seed);
void campaign_step(campaign_t *c, const input_t in[NUM_PLAYERS]);
/* Plays the current level again from its start (R in the shells). */
void campaign_restart_level(campaign_t *c);
/* Network play, after campaign_new or campaign_continue: a picture each (game_state.split). */
void campaign_set_split(campaign_t *c, int on);
/* Shows the current level's page again; the level starts over when it is turned. */
void campaign_reread_page(campaign_t *c);

/* The saved progress as a small block of bytes, the same on every machine. */
#define PROGRESS_BYTES 32
void progress_pack(const progress_t *p, uint8_t out[PROGRESS_BYTES]);
int progress_unpack(progress_t *p, const uint8_t in[PROGRESS_BYTES]); /* 0, or -1 if not a save */

string_id campaign_page_title(int page);
string_id campaign_page_text(int page);
/* A level's name as the player sees it, "3-2": the region and its number in the region. */
void campaign_level_name(int level, char out[8]);

#endif

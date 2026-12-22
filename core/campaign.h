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
 *                            \--near-capture with a full bouquet, the first time in the region-->
 *                                the bonus page --> the bonus level --> next level's page
 *
 * Inside a long level the lanterns of the map's "checkpoints" layer light up as the players pass
 * them: a game over then starts again at the last one lit, as the level was then, instead of
 * from the page before the level. The night that went meanwhile is not given back.
 *
 * In the brave setting each game over lights a match from a box of three. With the box empty
 * the next one sends the chase back to the region's start, as dawn does, with a full box.
 */
#ifndef MSNT_CAMPAIGN_H
#define MSNT_CAMPAIGN_H

#include "game.h"

typedef enum { PAGE_INTRO = 0, PAGE_TJARNEN, PAGE_DAWN, PAGE_END, PAGE_BACKEN, PAGE_NACKEN, PAGE_TRADGARDEN, PAGE_JAKT, PAGE_SKOGEN, PAGE_RADET, PAGE_MYREN, PAGE_RING, PAGE_BERGET, PAGE_BONUS_TRADGARDEN, PAGE_TROLLET, PAGE_GRUVAN, PAGE_KULLEN, PAGE_GRYNING, PAGE_SOLUPPGANG, PAGE_KARRAN, PAGE_FROET, PAGE_HASTEN, PAGE_BONUS_SKOGEN, PAGE_BONUS_TJARNEN, PAGE_BONUS_MYREN, PAGE_BONUS_BERGET, PAGE_BONUS_KULLEN, PAGE_BATEN, PAGE_GANGARNA, PAGE_NET,
    PAGE_SECRET1, PAGE_SECRET2, PAGE_SECRET3, PAGE_SECRET4, PAGE_SECRET5, PAGE_SECRET6,
    PAGE_MATCHES_OUT, /* the brave setting: the box of matches is empty, back to the region's start */
    PAGE_COUNT } story_page;

/* One entry of the game's level list (assets/levels/levels.c). */
typedef struct {
    const uint8_t *data;
    const size_t *size; /* a pointer: the generated sizes are not constant expressions in C */
    int32_t region; /* 1..6 */
    int32_t page; /* story_page shown before the level */
    int32_t gives; /* GIVES_*: the instruments the music gains once the level is done */
    int32_t id; /* what a save calls the level: given once (region * 16 + the n-th level made in it)
                   and never changed, so a level put in between never moves an old save */
} level_info;

/* The music grows with the meetings, not with how many sounds were found: each meeting gives
   one instrument for the rest of the night (music.c). */
#define GIVES_BELL (1 << SOUND_BELL)
#define GIVES_WHISTLE (1 << SOUND_WHISTLE)
#define GIVES_COWBELL (1 << SOUND_COWBELL)
#define GIVES_CHURCHBELL (1 << SOUND_CHURCHBELL)
#define GIVES_LUR (1 << SOUND_LUR) /* näverluren, from Bergtrollet */
#define GIVES_FIDDLE (1 << 8)
/* the instruments of every level before `level` */
int32_t campaign_instruments(int32_t level);

typedef enum {
    CAMP_PAGE = 0, /* a story page; jump or attack turns it */
    CAMP_PLAY, /* in a level */
    CAMP_DAWN, /* the night ran out: the level stays on screen a moment */
    CAMP_OVER, /* the last page was turned: back to the title */
    CAMP_LOST, /* both ran out of horses: the level stays on screen a moment, then starts over */
    CAMP_BONUS, /* in a bonus level */
    CAMP_TITLE, /* a bonus level played again from the title is over: back to the title, the save kept */
    CAMP_OUT /* the brave setting: both ran out of horses with no match left; then PAGE_MATCHES_OUT */
} campaign_mode;

/* What is saved between sessions: enough to continue at the last level's page. */
typedef struct {
    int32_t level; /* index in the level list */
    int32_t night, sounds; /* when that level starts */
    int32_t region_level, region_night, region_sounds; /* where dawn sends you back to */
    int32_t bonus_open; /* bit r - 1: region r's bonus level is open (it can be played from the title) */
    int32_t voices; /* whole rounds picked in the bonus levels: voices in the music */
    int32_t spare; /* spare horses won there, not yet used */
    int32_t mara; /* bit r - 1: Maran has come in region r (she comes once a region) */
    int32_t brave; /* the brave setting (docs/planer/PLAN_MODIGT.md): a game over costs a match */
    int32_t matches; /* in the brave setting: the matches left in the box, 0..BRAVE_MATCHES_MAX */
    int32_t bridge; /* the brave setting: the dream bridge lies over the hölje in Myren 4-1 (PLAN_DROMBRON.md) */
    int32_t secrets; /* bit r - 1: region r's hidden music box was found in this chase (its match given once) */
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
    int32_t bonus; /* the region of the bonus level on its page or being played; 0: none */
    int32_t page_back; /* a page shown in the middle of a level (PAGE_NET): the mode it goes back to; 0 none */
    int32_t easy; /* the easy setting (campaign_set_easy); never in network play */
    int32_t pair; /* the figures who play (PAIR_*, figure.h); 0: Lasse and Majken */
    int32_t secrets_shown; /* bit r - 1: region r's hidden music box was found in this chase */
    int32_t bonus_only; /* played again from the title: back there after it */
    int32_t bonus_last; /* opened by the last level: the end page after it */
    game_state check;
    int32_t match_gift; /* a hidden music box gave a match: told when its page is turned */
    int32_t match_told; /* a match was lit and the level starts from its page: told then */
    int32_t dreaming; /* in Maran's dream: `level` is mirrored, and `awake` is the level as it was */
    game_state awake;
} campaign_t;

extern const level_info LEVELS[];
extern const int32_t LEVEL_COUNT;
extern const level_info BONUS_LEVELS[]; /* NIGHT_REGIONS of them; data 0 where there is none yet */

void campaign_new(campaign_t *c, uint32_t seed);
/* the figures who play (PAIR_*, figure.h), after campaign_new or campaign_continue */
void campaign_set_pair(campaign_t *c, int32_t pair);
/* Continues at a saved checkpoint. Returns 0, or -1 if the progress is not usable (then it
   starts a new game). */
int campaign_continue(campaign_t *c, const progress_t *saved, uint32_t seed);
/* in: one input for each who plays (pair_players) */
void campaign_step(campaign_t *c, const input_t *in);
/* Plays the current level again from its start (R in the shells). In the brave setting it costs
   a match, as a game over does, and with the box empty it is CAMP_OUT; not where nobody can lose
   (the top of Kullen). In Maran's dream, in every setting, it is the dream that starts over, as
   when it began: they sleep on, and it costs nothing. */
void campaign_restart_level(campaign_t *c);
/* 1 when campaign_restart_level would take a match now (the pause menu says so). */
int campaign_restart_costs(const campaign_t *c);
/* Network play, after campaign_new or campaign_continue: a picture each (game_state.split). */
void campaign_set_split(campaign_t *c, int on);
/* Shows the current level's page again; the level starts over when it is turned. A new try on
   the terms of campaign_restart_level: where that takes a match (campaign_restart_costs) this
   does, and with the box empty it is CAMP_OUT with no page; in Maran's dream the page is turned
   back into the dream from its start, for nothing. */
void campaign_reread_page(campaign_t *c);
/* The other machine is gone for good in a network game: a page on it, and when it is turned the
   level goes on where it was (the computer plays the other figure; the shell sees to that). Only
   in a level. */
void campaign_net_page(campaign_t *c);
/* The easy setting (for small children), from now on and in the level being played. It turns
   the brave setting off. */
void campaign_set_easy(campaign_t *c, int on);
/* The brave setting (docs/planer/PLAN_MODIGT.md): a box of BRAVE_MATCHES matches, one lit at
   each game over, and when it is empty the region starts over. It is turned on only on the
   first page of a new chase (campaign_new), and turns the easy setting off; it can be turned
   off at any time, and then not on again in that chase. */
void campaign_set_brave(campaign_t *c, int on);
/* The matches left in the brave setting, or -1 when it is off. */
int campaign_matches(const campaign_t *c);
/* From the title: region's bonus level again, if the saved progress has it open (its page
   first). Afterwards the mode is CAMP_TITLE, with the voices won added to the progress. Returns
   0, or -1 if it is not open. */
int campaign_play_bonus(campaign_t *c, const progress_t *saved, int region, uint32_t seed);
/* The bonus levels that exist, and where they come after the levels in the shells' picture
   lists: the levels are 0..LEVEL_COUNT - 1, then the bonus levels in region order. */
int campaign_bonus_count(void);
int campaign_bonus_region(int k); /* the region of the k-th bonus level, or 0 */
/* The level whose pictures the shell shows: in a level that level, in a bonus level (or on its
   page) LEVEL_COUNT + its place among the bonus levels, otherwise the saved level. */
int campaign_scene_level(const campaign_t *c);

/* The saved progress as a small block of bytes, the same on every machine. Saves from before
   the bonus levels are PROGRESS_BYTES_OLD long, and can still be read. */
#define PROGRESS_BYTES 40
#define PROGRESS_BYTES_OLD 32
void progress_pack(const progress_t *p, uint8_t out[PROGRESS_BYTES]);
int progress_unpack(progress_t *p, const uint8_t *in, int32_t len); /* 0, or -1 if not a save */

string_id campaign_page_title(int page);
string_id campaign_page_text(int page);
/* A sentence the shells put after the page's text, or STR_NONE: in the brave setting the page
   before Myren 4-1 tells of the dream (docs/planer/PLAN_DROMBRON.md). */
string_id campaign_page_more(const campaign_t *c);
/* A level's name as the player sees it, "3-2": the region and its number in the region. */
void campaign_level_name(int level, char out[8]);

#endif

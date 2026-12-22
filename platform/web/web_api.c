/*
 * The game core as WebAssembly for the browser version. The page (platform/web/index.html)
 * draws everything in the prototype's style, but every rule is computed here by the same C
 * code as on the Mac. That is what makes cross-play possible: given the same seed and the
 * same input each step, both sides compute exactly the same game.
 *
 * Each frame the page calls msnt_step() for every 20 ms step and then reads a snapshot: one
 * array of int32 values whose layout is described by the SNAP_* constants below. The page
 * keeps the same constants in its SNAP object; msnt_layout() lets it check that they match.
 * Positions and speeds are 16.16 fixed point in world units (prototype pixels).
 */
#include <string.h>
#include "game.h"
#include "campaign.h"
#include "bot.h"
#include "lockstep.h"
#include "relay_addr.h"
#include "titleshow.h"
#include "trailer_shots.h"
#include "film.h"
#include "takeover.h"

/* The page plays the pairs and the trio (docs/planer/PLAN_TRE.md): three places in the snapshot.
   With a pair the third is never in a level, and its place in the snapshot is nought. */
#define WEB_PLAYERS 3
#include "records.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define API EMSCRIPTEN_KEEPALIVE
#else
#define API
#endif

enum {
    SNAP_VERSION = 13,
    /* header */
    SNAP_H_TICK = 0, SNAP_H_CAMERA, SNAP_H_NIGHT, SNAP_H_FREEZE, SNAP_H_FLOWERS, SNAP_H_SOUNDS, SNAP_H_DAWN,
    SNAP_H_EVENTS, SNAP_H_LENGTH, SNAP_H_GROUND, SNAP_H_PLATFORMS, SNAP_H_NIGHT_LABEL, SNAP_H_HUD_MESSAGE,
    SNAP_H_NIGHT_PERCENT, SNAP_H_HASH, SNAP_H_WATERS, SNAP_H_LILIES, SNAP_H_RIDE, SNAP_H_RIDE_Z, SNAP_H_RIDE_END, SNAP_H_MOSS_LX,
    SNAP_H_OBSTACLES, SNAP_H_NACK, SNAP_H_NACK_T, SNAP_H_HORSE, SNAP_H_HORSE_X, SNAP_H_HORSE_Y, SNAP_H_HORSE_T,
    SNAP_H_TOMTE, SNAP_H_TOMTE_X, SNAP_H_TOMTE_T, SNAP_H_CHASE, SNAP_H_RADE, SNAP_H_RADE_X, SNAP_H_RADE_T,
    SNAP_H_RADE_INFO, SNAP_H_SEEDS, SNAP_H_LANTERN, SNAP_H_LANTERN_X, SNAP_H_LANTERN_Y,
    SNAP_HEADER = 40,
    /* players: x y vx vy dir ground horses hurt cool attack blow slide pound landed hold bubble resting */
    SNAP_PLAYER = 18,
    /* moss: x y vx vy dir ground slip scare escaped landed wait ending */
    SNAP_MOSS = 14,
    /* creatures: active type x y dir t stun stun_kind gone base_y */
    SNAP_CREATURE = 12,
    /* projectiles: active type owner x y vx vy t life */
    SNAP_PROJ = 10,
    /* sound items: active kind x y t */
    SNAP_SOUND = 6,
    /* pickups: active kind flower x y */
    SNAP_PICKUP = 6,
    /* events: type id arg x y */
    SNAP_EVENT = 6,
    /* platforms: x y w */
    SNAP_PLATFORM = 4,
    /* water: x0 x1 */
    SNAP_WATER = 2,
    /* lily pads: x w depth trembles */
    SNAP_LILY = 4,
    /* rafts on a ride: lane lx h duck crash crash_type crashes bells */
    SNAP_RAFT = 8,
    /* things in the stream: z lane type gone */
    SNAP_OBST = 4,

    OFF_PLAYERS = SNAP_HEADER,
    OFF_MOSS = OFF_PLAYERS + WEB_PLAYERS * SNAP_PLAYER,
    OFF_CREATURES = OFF_MOSS + SNAP_MOSS,
    OFF_PROJ = OFF_CREATURES + MAX_CREATURES * SNAP_CREATURE,
    OFF_SOUNDS = OFF_PROJ + MAX_PROJECTILES * SNAP_PROJ,
    OFF_PICKUPS = OFF_SOUNDS + MAX_SOUND_ITEMS * SNAP_SOUND,
    OFF_EVENTS = OFF_PICKUPS + MAX_PICKUPS * SNAP_PICKUP,
    OFF_PLATFORMS = OFF_EVENTS + MAX_EVENTS * SNAP_EVENT,
    OFF_WATERS = OFF_PLATFORMS + MAX_PLATFORMS * SNAP_PLATFORM,
    OFF_LILIES = OFF_WATERS + MAX_WATERS * SNAP_WATER,
    OFF_RAFTS = OFF_LILIES + MAX_LILIES * SNAP_LILY,
    OFF_OBST = OFF_RAFTS + WEB_PLAYERS * SNAP_RAFT,
    SNAP_SIZE = OFF_OBST + MAX_OBSTACLES * SNAP_OBST
};

static int help_on = 1; /* the setting "Hjälp när vi fastnar" */
static campaign_t camp;
#define state (camp.game)
static uint8_t progress_buf[PROGRESS_BYTES];
static int32_t snap[SNAP_SIZE];
static int32_t layout[20];

/* Loads the first level without the campaign: for the page's first picture and the demos. */
API int msnt_init(uint32_t seed)
{
    if (level_load(&camp.level, LEVELS[0].data, *LEVELS[0].size) != 0) return -1;
    game_init(&state, &camp.level, seed);
    camp.mode = CAMP_PLAY;
    return 0;
}

/* The campaign (core/campaign.h): a new game, or continue from the bytes in msnt_progress(). */
API void msnt_new(uint32_t seed) { campaign_new(&camp, seed); }
/* the figures who play (PAIR_*, core/figure.h): after msnt_new or msnt_continue */
API void msnt_set_pair(int pair) { campaign_set_pair(&camp, pair); }
/* the menu's pair, for the how-to pages and the tips before a game starts (no game changes) */
API void msnt_text_pair(int pair) { str_set_pair(pair); }
/* the texts' language (core/strings.h's LANG_*: 0 Swedish, 1 English); the game plays the same */
API void msnt_language(int lang) { str_set_language((language)lang); }
API int msnt_text_pair_now(void) { return str_pair(); }
API int msnt_pair(void) { return camp.pair; }
/* the figure in player slot i of the level being played (CHAR_*: 0 Lasse, 1 Majken, 3 Stina) */
API int msnt_player_figure(int i) { return i >= 0 && i < WEB_PLAYERS ? state.players[i].b.type : 0; }
/* the players in the level being played: 2, or 3 for the trio */
API int msnt_player_count(void) { return state.player_count; }
API int msnt_continue(uint32_t seed, int len) /* len: the bytes in the buffer (an older save is shorter) */
{
    progress_t p;
    if (progress_unpack(&p, progress_buf, len) != 0) {
        campaign_new(&camp, seed);
        return -1;
    }
    return campaign_continue(&camp, &p, seed);
}
API void msnt_restart_level(void) { campaign_restart_level(&camp); }
/* The level list, for the title menu's level picker (a help while the game is made). */
API int msnt_level_count(void) { return LEVEL_COUNT; }
API int msnt_level_id(int i) { return i >= 0 && i < LEVEL_COUNT ? LEVELS[i].id : -1; }
/* Maran: 1 in her dream; and how near she is, 0..1000 from the hooves until she rides them in */
API int msnt_dream(void) { return camp.dreaming && state.dream; }
API int msnt_mara(void)
{
    if (state.mara_t < MARA_WARN_TICKS) return 0;
    return (int)((int64_t)(state.mara_t - MARA_WARN_TICKS) * 1000 / (MARA_TICKS - MARA_WARN_TICKS));
}
/* Skogsrået's false twin in the meeting: where it stands, or -1 */
API int msnt_rade_twin(void) { return state.rade.twin ? FX_INT(state.rade.twin_x) : -1; }
/* How near the one behind on a ride is, 0..1000 */
API int msnt_ride_chase(void) { return (int)((int64_t)state.ride_chase * 1000 / RIDE_CHASE_FULL); }
/* Maran's early glimpse: how far her shadow has galloped over the sky, 0..1000, or -1 */
API int msnt_mara_glimpse(void)
{
    if (state.mara_glimpse <= 0) return -1;
    return (int)((int64_t)(MARA_GLIMPSE_TICKS - state.mara_glimpse) * 1000 / MARA_GLIMPSE_TICKS);
}
API int msnt_level_region(int i) { return i >= 0 && i < LEVEL_COUNT ? LEVELS[i].region : campaign_bonus_region(i - LEVEL_COUNT); }
/* The levels and then the bonus levels: the pictures tools/bilder/capture_art.py draws. */
API int msnt_art_level_count(void) { return LEVEL_COUNT + campaign_bonus_count(); }
/* Region r's bonus level again, from the bytes in the progress buffer (len of them). */
API int msnt_play_bonus(int region, uint32_t seed, int len)
{
    progress_t p;
    if (progress_unpack(&p, progress_buf, len) != 0) return -1;
    return campaign_play_bonus(&camp, &p, region, seed);
}
/* The bonus level going on (core/bonus.c): 0 on, 1 hourglass steps left, 2 steps since it ran
   out, 3 whole rounds, 4 strawberries of the round still lying, 5 and 6 Lasse's and Majken's
   (places 0 and 1), 7 spare horses won, 8 the maypole's x (0: none), 9 wreaths, 10 the first wreath's platform,
   11 the maypole's turn (fx, 256 a round), 12 the saved voices, 13 spare horses carried in,
   14 the strawberries of place 2 (Stina in the trio). */
API int msnt_bonus(int k)
{
    const bonus_t *b = &state.bonus;
    switch (k) {
    case 0: return b->on;
    case 1: return b->t;
    case 2: return b->over;
    case 3: return b->rounds;
    case 4: return b->left;
    case 5: return b->berries[0];
    case 6: return b->berries[1];
    case 7: return b->horses;
    case 8: return b->pole_x;
    case 9: return b->wreath_count;
    case 10: return b->wreath_first;
    case 11: return b->turn;
    case 12: return camp.progress.voices;
    case 13: return state.spare;
    case 14: return b->berries[2];
    default: return 0;
    }
}
/* Where wreath i is now: k 0 its left edge, 1 its top, 2 its width. */
API int msnt_wreath(int i, int k)
{
    const platform_t *p;
    if (i < 0 || i >= state.bonus.wreath_count) return 0;
    p = &state.platforms[state.bonus.wreath_first + i];
    return k == 0 ? p->x : k == 1 ? p->y : p->w;
}
API int msnt_spare(void) { return state.spare; }
/* The name of region r's bonus level: the title of its page. */
API int msnt_bonus_title(int r) { return r >= 1 && r <= NIGHT_REGIONS && BONUS_LEVELS[r - 1].data ? campaign_page_title(BONUS_LEVELS[r - 1].page) : STR_NONE; }
API void msnt_reread_page(void) { campaign_reread_page(&camp); }

/* Who the people play: bit i set for player place i. The computer (core/bot.c) plays the places
   in the level that are not set, staying with the first person. One person alone is steered by
   every key set; with more, each key set its own place. 0 and every place set: nobody else. */
static int humans = 3, solo;
static bot_t companion[NUM_PLAYERS];
/* two at one keyboard: the computer plays a figure left alone (takeover.h) */
static takeover_t takeover;
static int taken;
/* how much the computer helps (BOT_AID_*, the book's question): every figure it plays */
static int aid = BOT_AID_HELP;
API int msnt_takeover(void) { return taken; }
API void msnt_humans(int mask, uint32_t seed)
{
    int k, first = -1;
    takeover_reset(&takeover);
    taken = 0;
    humans = mask & ((1 << NUM_PLAYERS) - 1);
    for (k = 0; k < NUM_PLAYERS; k++)
        if ((humans >> k) & 1) { first = k; break; }
    for (k = 0; k < NUM_PLAYERS; k++) {
        bot_init(&companion[k], bot_aid_persona(aid), k, seed); /* (bot_init mixes in the place) */
        if (first >= 0) bot_follow(&companion[k], first);
    }
    solo = humans != 0 && (humans & (humans - 1)) == 0 ? first + 1 : 0; /* one person: their place + 1 */
}
/* The pairs' old way: 0 two, 1 one plays Lasse (place 0), 2 one plays Majken (place 1). */
/* the computer's help, at once for the figures it plays now too */
API void msnt_aid(int a)
{
    int k;
    aid = a >= 0 && a < BOT_AID_COUNT ? a : BOT_AID_HELP;
    takeover.persona = bot_aid_persona(aid);
    for (k = 0; k < NUM_PLAYERS; k++) {
        companion[k].persona = takeover.persona;
        if (takeover.on[k]) takeover.bot[k].persona = takeover.persona;
    }
}
API void msnt_players(int players, uint32_t seed) { msnt_humans(players == 1 ? 1 : players == 2 ? 2 : 3, seed); }
/* the places the computer plays now (bits): those of the people who are not there, and a
   figure the computer took over (msnt_takeover) */
static int bots_now(void) { return ((1 << state.player_count) - 1) & ~humans; }
/* The ids of the strings the page shows itself, in the order of STR_NAMES in index.html, so
   the page never has to know the numbers. The menu strings follow STR_MENU_CONTINUE in the
   order of core/strings.h. */
/* ---- the player's own records (platform/common/records.h): the page keeps the bytes in
   localStorage. msnt_records_buffer holds them; msnt_records_load reads n of them back. */
static records_t records;
static uint8_t records_buf[RECORDS_BYTES];
static int records_dirty;
static char records_missed[RECORDS_LINE_MAX], records_line_buf[RECORDS_LINES][RECORDS_LINE_MAX];
static int records_wreath;
static void records_web_step(void)
{
    char missed[RECORDS_LINE_MAX];
    int got = records_step(&records, &camp, missed);
    if (got & RECORDS_CLEARED) memcpy(records_missed, missed, sizeof missed);
    else if (camp.mode == CAMP_PLAY && !state.cleared) records_missed[0] = 0;
    records_wreath = state.level_id && (records_mark(&records, state.level_id) & RECORDS_WREATH) != 0;
    if (got & RECORDS_CHANGED) records_dirty = 1;
}
API uint8_t *msnt_records_buffer(void) { return records_buf; }
API int msnt_records_load(int n) { return records_unpack(&records, records_buf, n); }
/* 1: the records changed since the last call, and msnt_records_buffer holds them packed */
API int msnt_records_changed(void)
{
    if (!records_dirty) return 0;
    records_dirty = 0;
    records_pack(&records, records_buf);
    return RECORDS_BYTES;
}
API const char *msnt_records_missed(void) { return records_missed; } /* on the page after a level */
API int msnt_records_wreath(void) { return records_wreath; }
/* the pause menu's lines: how many, then each */
API int msnt_records_lines(void) { return records_lines(&records, &camp, records_line_buf); }
API const char *msnt_records_line(int k) { return k >= 0 && k < RECORDS_LINES ? records_line_buf[k] : ""; }
/* the hidden music box of the level (px; 0 none), and 1 once it was reached */
API int msnt_secret_x(void) { return state.secret_x; }
API int msnt_secret_found(void) { return state.secret_found != 0; }
/* the easy setting; over the network the chase never has it */
API void msnt_easy(int on) { campaign_set_easy(&camp, on); }
API int msnt_easy_on(void) { return camp.easy; }
/* the brave setting (docs/planer/PLAN_MODIGT.md): on only as a new chase begins, off at any time */
API void msnt_brave(int on) { campaign_set_brave(&camp, on); }
API int msnt_matches(void) { return campaign_matches(&camp); } /* -1: the setting is off */

static const int32_t string_ids[] = { STR_ALREADY_HAVE, STR_CREATURE_SLEEP, STR_CREATURE_FALL, STR_CREATURE_SCARED,
                                      STR_PAGE_NEXT, STR_TITLE, STR_KEYS_LASSE, STR_KEYS_MAJKEN, STR_MENU_CONTINUE,
                                      STR_LEVEL, STR_MENU_KEY_RESET, STR_MENU_KEY_PRESS,
                                      STR_MENU_KEY_TAKEN, STR_KEY_LEFT, STR_KEY_SPACE,
                                      STR_MENU_WEB_KEYS, STR_NAME_LASSE, STR_NAME_MAJKEN,
                                      STR_BONUS_VOICES, STR_BONUS_SPARES, STR_MENU_PLAY, STR_MENU_SETTINGS,
                                      STR_SPLASH_SUB, STR_SPLASH_PRESS, STR_END_TITLE, STR_END_SOUNDS, STR_END_VOICES,
                                      STR_END_THANKS, STR_TITLE_KNOCK, STR_NET_INVITE, STR_MENU_HELPER_ON,
                                      STR_MENU_HELPER_OFF, STR_MENU_EASY_ON, STR_MENU_EASY_OFF, STR_REC_SECRETS,
                                      STR_DREAM_BEGINS, STR_DREAM_WOKE, STR_MENU_JUL_AUTO, STR_MENU_JUL_ON, STR_MENU_JUL_OFF,
                                      STR_NAME_STINA, STR_BOOK_TITLE,
                                      STR_NET_LIST, STR_NET_WAITED, STR_NET_MINUTES, STR_NET_JUST_NOW, STR_NET_TAKEN,
                                      STR_NET_QUICK, STR_NET_INVITE_CODE, STR_NET_INVITE_OPEN, STR_NET_SEEN_AS, STR_NET_SEEKING,
                                      STR_NET_QUICK_NO, STR_NET_HIDDEN_LEFT, STR_NET_QUICK_ASK, STR_NET_QUICK_WAIT, STR_NET_QUICK_BOT,
                                      STR_BOOK_JUL_PRE, STR_BOOK_LANG_PRE, STR_BOOK_EASY_BRAVE, STR_BOOK_PAIR_ALL, STR_TOMTE_0, STR_TOMTE_1, STR_TOMTE_3, STR_BERRY_FULL,
                                      STR_MENU_RESTART_MATCH, STR_MENU_REREAD_MATCH };
API const int32_t *msnt_string_ids(void) { return string_ids; }
API int msnt_mode(void) { return camp.mode; }
API int msnt_page(void) { return camp.page; }
API int msnt_page_title(int page) { return campaign_page_title(page); }
API int msnt_page_text(int page) { return campaign_page_text(page); }
/* a sentence after the page's text (the brave setting before Myren 4-1), or STR_NONE */
API int msnt_page_more(void) { return campaign_page_more(&camp); }
API int msnt_level(void) { return campaign_scene_level(&camp); } /* LEVEL_COUNT and up: a bonus level */
/* The loaded level's background (1 skymning ... 6 bjorkhage, as in index.html's BG_NAMES). */
API int msnt_background(void) { return camp.level.background; }
API int msnt_region(void) { return camp.level.region; }
API int msnt_level_kind(void) { return camp.level.kind; }
/* the paths that lead wrong in the loaded level: x0, y0, x1, y1 of path i */
API int msnt_wrong_count(void) { return camp.level.wrong_count; }
API int msnt_wrong(int i, int k)
{
    const wrong_path_t *w;
    if (i < 0 || i >= camp.level.wrong_count) return 0;
    w = &camp.level.wrongs[i];
    return k == 0 ? w->x0 : k == 1 ? w->y0 : k == 2 ? w->x1 : w->y1;
}
/* The giant dandelion seeds and the updrafts (Skogen): k picks x, y (and x1, y1, lift). */
API int msnt_seed_count(void) { return camp.level.seed_count; }
API int msnt_seed(int i, int k)
{
    if (i < 0 || i >= camp.level.seed_count) return 0;
    return k == 0 ? camp.level.seeds[i].x : camp.level.seeds[i].y;
}
/* Berget (stone.c). what -1 the split ways' shelves, 0 stones, 1 gates, 2 plates, 3 caves, 4 + cave: that cave's rocks.
   i -1 gives the count. Stones: k 0 x, 1 y (16.16), 2 holder (-1 lying), 3 the church bell, 4 wedged. Gates: 0 x, 1 top,
   2 open (0..GATE_OPEN_TICKS), 3 plate (-1 a cliff), 4 GATE_OPEN_TICKS, 5 a heap's crack, 6 a gärdesgård, 7 its bottom up on a shelf (0: the ground). Plates: 0 x0, 1 x1,
   2 pressed (its gate rising or open), 3 its top (the ground, or a ledge). Caves: 0 x0, 1 x1, 2 roof, 3 phase, 4 steps in it.
   Rocks: 0 x, 1 y (16.16), 2 falling. */
/* the dawn chase: where the dawn light at the picture's left edge reaches, in world x, or -1 */
API int msnt_dawn(void)
{
    if (!state.scroll || !state.chase.running || state.moss.ending) return -1;
    return FX_INT(game_seen_left(&state) + FX(DAWN_EDGE));
}

/* Mot soluppgången (6-3): k 0 on, 1 phase, 2 the pile he is in, 3 how many piles, 4 pile i's x;
   the finale: 5 gift i's x, 6 who carries gift i (-1: none), 7 the gift given (-1), 8 steps in the phase;
   the feast: 9 guest i's x, 10 the way it faces, 11 in front of the pole, 12 the pole's x */
API int msnt_kulle(int k, int i)
{
    const kulle_t *q = &state.kulle;
    if (k == 0) return q->on;
    if (k == 1) return q->phase;
    if (k == 2) return q->pile;
    if (k == 3) return kulle_piles(&state); /* (five in the trio) */
    if (k == 5) return i >= 0 && i < KULLE_GIFTS ? FX_INT(q->gift_x[i]) : 0;
    if (k == 6) return i >= 0 && i < KULLE_GIFTS ? q->gift_holder[i] : -1;
    if (k == 7) return q->given;
    if (k == 8) return q->t;
    if (k >= 9 && k <= 11) { /* the feast: guest i's x, the way it faces, in front of the pole; -9999 when none */
        int32_t x, dir, front;
        if (!kulle_guest(&state, i, &x, &dir, &front)) return -9999;
        return k == 9 ? x : k == 10 ? dir : front;
    }
    if (k == 12) return KULLE_POLE_X;
    return i >= 0 && i < kulle_piles(&state) ? kulle_pile_x(i) : 0;
}

/* For testing from the console (MSNT_DEBUG.place), as MSNT_SHOT_X in the SDL shell: both players
   stand at x (Majken 40 behind). Never called by the game. */
API void msnt_debug_place(int x)
{
    int k;
    for (k = 0; k < state.player_count; k++) {
        state.players[k].b.x = FX(x - 40 * k);
        state.players[k].b.vx = 0;
    }
}

/* For testing from the console (MSNT_DEBUG.finale), as MSNT_SHOT_FINALE in the SDL shell: puts
   the top's finale in phase ph (a kulle_phase from KULLE_SIT), t steps into it. Never called
   by the game. */
API void msnt_debug_finale(int ph, int t)
{
    kulle_t *k = &state.kulle;
    if (!k->on || ph < KULLE_SIT) return;
    k->phase = KULLE_SIT;
    k->t = KULLE_SIT_TICKS - 1;
    state.moss.escaped = 0;
    state.moss.b.x = FX(kulle_pile_x(2));
    if (ph > KULLE_SAD) {
        k->phase = ph;
        k->given = ph >= KULLE_MELODY ? GIFT_NOTES : GIFT_HORSE;
    }
    k->t = t;
}

/* The shared vehicles (ride.c): k 0 one for both, 1 the switch picked, 2 the wheelbarrow, 3 the
   rowing boat, 4 its speed and 5 its turning (16.16 a step), 6 + i player i's oar (steps left of
   the stroke shown; the trio's third has none) */
API int msnt_cart(int k)
{
    if (k == 3) return state.ride_boat;
    if (k == 4) return state.boat_v;
    if (k == 5) return state.boat_vx;
    if (k >= 6 && k < 6 + NUM_PLAYERS) return state.rafts[k - 6].oar;
    return k == 0 ? state.ride_cart : k == 1 ? state.cart_choice : k == 2 ? state.ride_barrow : 0;
}

/* Bergtrollet (troll.c): k 0 on, 1 phase, 2 steps in it, 3 rings, 4 x (16.16), 5 face, 6 steps
   since the bell rang (down from TROLL_RING_SHOW), 7 boulder rolling, 8 its x (16.16), 9 its
   turn (16.16, 256 a turn), 10 rocks, 15 TROLL_ROCKS, 16 + j rock j's x, 24 + j its y (16.16). */
/* the badger's hole i: its centre x in px, or -1 */
API int msnt_hole(int i) { return i >= 0 && i < MAX_HOLES && state.hole_age[i] ? state.hole_x[i] : -1; }
API int msnt_hole_count(void) { return MAX_HOLES; }

/* Mosslurven's traps: their count (i < 0), or trap i's x (k 0), kind (k 1: 0 wire, 1 ball)
   or state (k 2: wire 1 taut; ball > 0 lying, steps). */
API int msnt_trap(int i, int k) { return i < 0 ? state.trap_count : k == 0 ? state.trap_x[i] : k == 1 ? state.trap_kind[i] : state.trap_state[i]; }

/* Myren's quags: their count (i < 0), or quag i's left (k 0) or right (k 1) edge. */
API int msnt_quag(int i, int k) { return i < 0 ? state.quag_count : k ? state.quag_x1[i] : state.quag_x0[i]; }

/* The platform game's obstacles (core/hinder.c), for drawing: msnt_hinder(what, -1, 0) is how many
   there are of `what`, and msnt_hinder(what, i, k) field k of the i:th.
   0 fly agarics: x, foot y, squash steps
   1 pits: x0, x1
   2 moving logs: platform, kind (MOVER_*), state (FALL_*), steps in it, x0, y0
   3 seesaws: x, y, w, tilt in thousandths (1000: the left half down), steps since it threw, its left half's platform
   4 nest boxes: x, bottom y, used, bump steps, what it gives
   5 rolling stones: rolling, x, y, turn (0..255), and the place it rolls from
   6 falling cones: x, y where it hangs, state (PINE_*), steps in it, y now
   7 burrows: x0 (its mouth), x1 (its end), looted
   8 (count only) the map's own logs: the platforms before the shelves, boxes and seesaws
   9 players: in a burrow (its index + 1), steps in it */
API int msnt_hinder(int what, int i, int k)
{
    const game_state *s = &state;
    if (i < 0) {
        switch (what) {
        case 0: return s->mush_count;
        case 1: return s->pit_count;
        case 2: return s->mover_count;
        case 3: return s->seesaw_count;
        case 4: return s->nest_count;
        case 5: return s->roller_count;
        case 6: return s->pine_count;
        case 7: return s->burrow_count;
        case 8: return s->log_count;
        case 9: return WEB_PLAYERS;
        default: return 0;
        }
    }
    switch (what) {
    case 0:
        if (i >= s->mush_count) return 0;
        return k == 0 ? s->mush_x[i] : k == 1 ? s->mush_y[i] : s->mush_squash[i];
    case 1:
        if (i >= s->pit_count) return 0;
        return k ? s->pit_x1[i] : s->pit_x0[i];
    case 2: {
        const mover_t *m = &s->movers[i];
        if (i >= s->mover_count) return 0;
        return k == 0 ? m->plat : k == 1 ? m->kind : k == 2 ? m->phase : k == 3 ? m->t : k == 4 ? m->x0 : m->y0;
    }
    case 3: {
        const seesaw_t *w = &s->seesaws[i];
        if (i >= s->seesaw_count) return 0;
        return k == 0 ? w->x : k == 1 ? w->y : k == 2 ? w->w : k == 3 ? (int)((int64_t)w->tilt * 1000 / FX_ONE) : k == 4 ? w->thrown : w->plat;
    }
    case 4: {
        const nest_t *n = &s->nests[i];
        if (i >= s->nest_count) return 0;
        return k == 0 ? n->x : k == 1 ? n->y : k == 2 ? n->used : k == 3 ? n->bump : n->gives;
    }
    case 5: {
        const roller_t *r = &s->rollers[i];
        if (i >= s->roller_count) return 0;
        return k == 0 ? r->on : k == 1 ? FX_ROUND(r->rx) : k == 2 ? FX_ROUND(r->ry) : k == 3 ? (FX_INT(r->turn) & 255) : r->x;
    }
    case 6: {
        const pine_t *c = &s->pines[i];
        if (i >= s->pine_count) return 0;
        return k == 0 ? c->x : k == 1 ? c->y : k == 2 ? c->phase : k == 3 ? c->t : FX_ROUND(c->fy);
    }
    case 7:
        if (i >= s->burrow_count) return 0;
        return k == 0 ? s->burrow_x0[i] : k == 1 ? s->burrow_x1[i] : s->burrow_looted[i];
    case 9:
        if (i >= WEB_PLAYERS) return 0;
        return k ? s->players[i].burrow_t : s->players[i].burrow;
    default:
        return 0;
    }
}

/* Tjärnen's fog banks: their count (i < 0), or bank i's left (k 0) or right (k 1) edge. */
API int msnt_fog(int i, int k) { return i < 0 ? state.fog_count : k ? state.fog_x1[i] : state.fog_x0[i]; }

/* Skogen's bonus level: are the strawberries showing (on the beat)? 1 elsewhere. */
API int msnt_bonus_lit(void) { return bonus_lit(&state); }

/* Over the bog: steps left of the horse bolting (0: it gallops as it should), and the calming presses. */
API int msnt_horse_bolt(int k) { return k ? state.horse.calm : state.horse.bolt; }

/* The chases' bushes: k 0 the left end, 1 the right end, 2 steps left of swaying; -1: none. */
API int msnt_bush(int i, int k)
{
    if (i < 0 || i >= state.bush_count) return -1;
    return k == 0 ? state.bush_x0[i] : k == 1 ? state.bush_x1[i] : state.bush_shake[i];
}

API int msnt_troll(int k)
{
    const troll_t *t = &state.troll;
    switch (k) {
    case 0: return t->on;
    case 1: return t->phase;
    case 2: return t->t;
    case 3: return t->hits;
    case 4: return t->x;
    case 5: return t->face;
    case 6: return t->rang;
    case 7: return t->boulder;
    case 8: return t->boulder_x;
    case 9: return t->boulder_turn;
    case 10: return t->rocks;
    case 11: return t->boulder2;
    case 12: return t->boulder2_x;
    case 13: return t->boulder2_turn;
    case 15: return TROLL_ROCKS;
    default:
        if (k >= 16 && k < 16 + TROLL_ROCKS) return t->rock_x[k - 16];
        if (k >= 24 && k < 24 + TROLL_ROCKS) return t->rock_y[k - 24];
        return 0;
    }
}

API int msnt_berget(int what, int i, int k)
{
    const game_state *s = &state;
    if (what == -1) { /* the split ways' shelves of rock: k 0 x, 1 y (its top), 2 w, 3 h */
        const shelf_t *sh;
        if (i < 0) return s->shelf_count;
        if (i >= s->shelf_count) return 0;
        sh = &s->shelves[i];
        return k == 0 ? sh->x : k == 1 ? sh->y : k == 2 ? sh->w : sh->h;
    }
    if (what == 0) {
        const stone_t *st;
        if (i < 0) return s->stone_count;
        if (i >= s->stone_count) return 0;
        st = &s->stones[i];
        return k == 0 ? st->x : k == 1 ? st->y : k == 2 ? st->holder : k == 4 ? st->stuck : st->bell;
    }
    if (what == 1) {
        const gate_t *g;
        if (i < 0) return s->gate_count;
        if (i >= s->gate_count) return 0;
        g = &s->gates[i];
        return k == 0 ? g->x : k == 1 ? g->top : k == 2 ? g->open : k == 3 ? g->plate : k == 5 ? g->crack : k == 6 ? g->fence : k == 7 ? g->bottom : GATE_OPEN_TICKS;
    }
    if (what == 2) {
        const plate_t *p;
        if (i < 0) return s->plate_count;
        if (i >= s->plate_count) return 0;
        p = &s->plates[i];
        if (k == 3) return p->y;
        if (k == 4) return p->chime;
        if (k == 5) return p->rung;
        return k == 0 ? p->x0 : k == 1 ? p->x1 : p->gate >= 0 && p->gate < s->gate_count && s->gates[p->gate].open > 0;
    }
    if (what == 3) {
        const cave_t *c;
        if (i < 0) return s->cave_count;
        if (i >= s->cave_count) return 0;
        c = &s->caves[i];
        return k == 0 ? c->x0 : k == 1 ? c->x1 : k == 2 ? c->roof : k == 3 ? c->phase : c->t;
    }
    if (what >= 4 && what - 4 < s->cave_count) {
        const cave_t *c = &s->caves[what - 4];
        if (i < 0) return CAVE_ROCKS;
        if (i >= CAVE_ROCKS) return 0;
        return k == 0 ? FX(c->rock_x[i]) : k == 1 ? c->rock_y[i] : c->phase == CAVE_FALL && c->rock_y[i] < FX(s->ground_y);
    }
    return 0;
}
/* Lyktgubbarnas ringdans (Myren 4-2): -1 if none, else phase + 8 * hits + 64 * (picked + 1) */
API int msnt_ring_state(void)
{
    const ring_t *r = &state.ring;
    return r->meet ? r->phase + 8 * r->hits + 64 * (r->picked + 1) : -1;
}
/* lantern man i: k 0 x, 1 y (16.16); 2 his face: 0 hidden, 1 grins (a false one in the
   lantern's light), 2 the right one shows (ringing before the dance, in the lantern's light,
   just picked or giving); the trio has two right ones (ring_whistle) */
API int msnt_ring_light(int i, int k)
{
    const ring_t *r = &state.ring;
    fx x, y;
    if (!r->meet || i < 0 || i >= RING_LIGHTS) return 0;
    ring_light(&state, i, &x, &y);
    if (k == 0) return x;
    if (k == 1) return y;
    if (ring_whistle(&state, i) && (r->phase == RING_SHOW || r->phase == RING_RIGHT || r->phase == RING_GIVEN || ring_revealed(&state, i)))
        return 2;
    return ring_revealed(&state, i) || (r->phase == RING_WRONG && i == r->picked) ? 1 : 0;
}
/* 1 if lily pad i is a quaking moss mat (Myren) */
API int msnt_lily_soft(int i) { return i >= 0 && i < state.lily_count && state.lilies[i].beat == LILY_SOFT; }
/* lily pad i's kind: 0 a pad on the beat, 1 a moss mat, 2 a mist pad of the dream bridge, 3 the
   mark of a hölje with no bridge (no pad: not drawn) (docs/planer/PLAN_DROMBRON.md) */
API int msnt_lily_kind(int i)
{
    int32_t b = i >= 0 && i < state.lily_count ? state.lilies[i].beat : 0;
    return b == LILY_SOFT ? 1 : b == LILY_MIST ? 2 : b == LILY_HOLE ? 3 : 0;
}
/* the hölje in the level being played: 0 none, 1 with no bridge, 2 with the bridge of mist (the
   page draws the level again when it changes) */
API int msnt_holje(void)
{
    int i, k = 0;
    for (i = 0; i < state.lily_count; i++) {
        if (state.lilies[i].beat == LILY_HOLE) k |= 1;
        if (state.lilies[i].beat == LILY_MIST) k |= 2;
    }
    return k & 2 ? 2 : k;
}
API int msnt_lantern_count(void) { return camp.level.check_count; }
API int msnt_lantern(int i) { return i >= 0 && i < camp.level.check_count ? camp.level.check_x[i] : 0; }
API int msnt_lanterns_lit(void) { return camp.check_next; } /* the first this many are lit */
API int msnt_wind_count(void) { return camp.level.wind_count; }
API int msnt_wind(int i, int k)
{
    const wind_t *w;
    if (i < 0 || i >= camp.level.wind_count) return 0;
    w = &camp.level.winds[i];
    return k == 0 ? w->x0 : k == 1 ? w->y0 : k == 2 ? w->x1 : k == 3 ? w->y1 : w->lift;
}
/* The trailer (platform/common/trailer_shots.h), filmed from this page by tools/trailer/record.swift:
   version 0 the long one, 1 the short one, 2 the second trailer's game shots ("Välj två"), 3 the
   third's ("Papperteatern"). Shot
   s's frames at TRAILER_FPS (k 0), its special (k 1), its level id (k 2), its flags (TF_*, k 3)
   and its caption (msnt_trailer_caption); msnt_trailer_start(v, s) puts its level on
   screen as the shot starts, and msnt_trailer_step() plays one step of it. */
static bot_t trailer_bots[NUM_PLAYERS];
static const trailer_shot_t *trailer_now;
API int msnt_trailer_count(int v) { return trailer_count(v); }
API int msnt_trailer_info(int v, int s, int k)
{
    const trailer_shot_t *sh = trailer_shot(v, s);
    return !sh ? 0 : k == 0 ? sh->frames : k == 1 ? sh->special : k == 3 ? sh->flags : sh->id;
}
API const char *msnt_trailer_caption(int v, int s)
{
    const trailer_shot_t *sh = trailer_shot(v, s);
    return sh && sh->caption ? sh->caption : "";
}
API int msnt_trailer_start(int v, int s)
{
    trailer_now = trailer_shot(v, s);
    if (!trailer_now) return -1;
    camp.level_loaded = trailer_start(&camp.game, &camp.level, trailer_bots, trailer_now);
    camp.bonus = 0;
    camp.dreaming = trailer_now->special == S_DREAM;
    camp.mode = CAMP_PLAY;
    return camp.level_loaded;
}
API void msnt_trailer_step(void)
{
    input_t in[NUM_PLAYERS] = { 0 };
    if (!trailer_now) return;
    trailer_inputs(trailer_bots, &state, trailer_now, in);
    game_step(&state, in);
}

/* For tools/bilder/capture_art.py: level i on screen as it starts, so its pictures can be drawn. */
API int msnt_show_level(int i)
{
    int r = i >= LEVEL_COUNT ? campaign_bonus_region(i - LEVEL_COUNT) : 0;
    const level_info *li = r ? &BONUS_LEVELS[r - 1] : i >= 0 && i < LEVEL_COUNT ? &LEVELS[i] : 0;
    if (!li || level_load(&camp.level, li->data, *li->size) != 0) return -1;
    camp.level_loaded = r ? -1 : i;
    camp.bonus = r;
    game_init(&camp.game, &camp.level, 1);
    camp.mode = CAMP_PLAY;
    return 0;
}
/* Counts up whenever the progress should be saved; msnt_progress() then holds the bytes. */
API int msnt_saves(void) { return camp.saves; }
/* The title screen's play at `ms` (platform/common/titleshow.h): the fields of title_show_t. */
/* the title play's sounds between two moments: their count, the ids at msnt_title_sfx_ids */
static int32_t title_sfx[8];
API int msnt_title_sounds(int from, int to) { return title_show_sounds(from, to, title_sfx, 8); }
API const int32_t *msnt_title_sfx_ids(void) { return title_sfx; }
API const int32_t *msnt_title_show(int ms)
{
    static title_show_t t;
    title_show(ms, &t);
    return &t.cam;
}
/* for the end screen: the sounds brought home and the voices won in the bonus levels */
API int msnt_end_sounds(void) { return camp.progress.sounds; }
API int msnt_end_voices(void) { return camp.progress.voices; }
API uint8_t *msnt_progress(void)
{
    progress_pack(&camp.progress, progress_buf);
    return progress_buf;
}
API uint8_t *msnt_progress_buffer(void) { return progress_buf; } /* to fill before msnt_continue */

/* The film of the whole game (film.h, index.html?film): from msnt_film(1) on, the computer
   plays both figures and turns the pages, whatever keys msnt_step is given. */
static film_t film;
static int film_on;
API void msnt_film(int on) { film_on = on; film_init(&film); }
API int msnt_film_steps(void) { return film.steps; } /* steps played since msnt_film(1) */
/* One fixed step. Inputs are IN_* bitmasks for player places 0, 1 and 2 (the keyboard's two key
   sets are 0 and 1; a game pad or the third place's own keys 2). */
API void msnt_step3(int a, int b, int c)
{
    input_t in[NUM_PLAYERS] = { 0 };
    int k, bots, playing = camp.mode == CAMP_PLAY || camp.mode == CAMP_DAWN || camp.mode == CAMP_LOST || camp.mode == CAMP_OUT || camp.mode == CAMP_BONUS;
    in[0] = (input_t)a;
    in[1] = (input_t)b;
    in[2] = (input_t)c;
    bots = bots_now();
    if (film_on) {
        film_inputs(&film, &camp, in);
    } else {
        if (solo) { /* every key set steers the person's figure */
            input_t all = 0;
            for (k = 0; k < NUM_PLAYERS; k++) all |= in[k];
            for (k = 0; k < NUM_PLAYERS; k++) in[k] = 0;
            in[solo - 1] = all;
            taken = 0;
        } else { /* two or more people: a figure one of them left alone, also beside the computer's own */
            taken = takeover_step_people(&takeover, &state, playing, in, (uint32_t)state.tick * 2654435761u, humans & ~bots);
            for (k = 0; k < state.player_count; k++) /* the computer's own stay with one who plays */
                if ((bots >> k) & 1) bot_follow(&companion[k], takeover_lead(&takeover, humans & ~bots, companion[k].follow));
        }
        for (k = 0; k < state.player_count; k++)
            if ((bots >> k) & 1) in[k] = playing ? bot_input(&companion[k], &state) : 0;
    }
    campaign_step(&camp, in);
    records_web_step();
}
/* The pairs' step: Lasse's and Majken's keys (places 0 and 1). */
API void msnt_step(int lasse, int majken) { msnt_step3(lasse, majken, 0); }

API uint32_t msnt_hash(void) { return game_hash(&state); }
/* the companion shows the way: the plate or gate it points at (px; 0 none) */
API int msnt_bot_point(void)
{
    int k, bots = bots_now();
    for (k = 0; k < state.player_count; k++)
        if (((bots >> k) & 1) && companion[k].point_x) return companion[k].point_x;
    return 0;
}

/* The relay on the internet, by number ("" when there is none yet): relay_addr.h */
API const char *msnt_relay_ip(void) { return MSNT_RELAY_IP; }

/* Network play in lockstep (platform/net/lockstep.h). The page moves the bytes through
   msnt_net_buf(): msnt_net_feed(n) after filling it, msnt_net_take() to empty it. */
static net_session net;
static uint8_t net_buf[NET_OUT_MAX];
static uint32_t fingerprint;
API uint8_t *msnt_net_buf(void) { return net_buf; }
API void msnt_net_open(int host, int delay)
{
    if (!fingerprint) fingerprint = net_fingerprint();
    net_init(&net, host, delay, fingerprint);
}
API void msnt_net_feed(int count) { net_feed(&net, net_buf, count < NET_OUT_MAX ? count : NET_OUT_MAX); }
API int msnt_net_take(void) { return net_take(&net, net_buf, NET_OUT_MAX); }
API int msnt_net_status(void) { return net.status; }
API int msnt_net_started(void) { return net.started; }
API int msnt_net_me(void) { return net.me; }
/* The host starts: a new chase, or one from the bytes in msnt_progress_buffer() (cont). */
API void msnt_net_host_start(int cont, int host_player, uint32_t seed, int pair)
{
    net_start st;
    memset(&st, 0, sizeof st);
    st.seed = seed;
    st.pair = (uint8_t)((pair >= 0 && pair < PAIR_COUNT) || pair == PAIR_ALL ? pair : 0);
    st.cont = (uint8_t)(cont != 0);
    st.host_player = (uint8_t)(host_player ? PLAYER_MAJKEN : PLAYER_LASSE);
    memcpy(st.progress, progress_buf, NET_START_BYTES);
    net_start_game(&net, &st);
}
/* The trio over the network (PLAN_TRE.md, phase 10): both machines play its third, Stina, with
   the computer alike, from the start's seed, asked once a step before the step (lockstep.h). */
static bot_t net_trio;
/* Both sides, once started: the same campaign from the same start. */
API void msnt_net_begin(void)
{
    solo = 0;
    humans = 3;
    bot_init(&net_trio, &BOT_COMPANION, 2, net.start.seed ^ 0x7e1a7u);
    bot_follow(&net_trio, PLAYER_LASSE);
    if (net.start.cont) {
        memcpy(progress_buf, net.start.progress, PROGRESS_BYTES);
        msnt_continue(net.start.seed, PROGRESS_BYTES);
    } else {
        campaign_new(&camp, net.start.seed);
    }
    campaign_set_pair(&camp, net.start.pair); /* the host's choice */
    campaign_set_split(&camp, 1); /* a picture each */
}
/* Where this machine's own picture should be (core/game.c, game_view_target), in fixed point. */
API int32_t msnt_view_target(void) { return game_view_target(&state, net.me); }
/* This machine's keys for a step ahead; 0 if it is as far ahead as it may be. */
API int msnt_net_local(int keys) { return net_local(&net, (input_t)keys); }
/* This machine's figure when its player is away (the tab hidden): the computer's keys, sent
   over the net as if pressed, so both machines play the same game. on 0: the player is back. */
static bot_t net_bot;
static int net_bot_on;
API int msnt_net_bot(int on)
{
    if (!on) { net_bot_on = 0; return 0; }
    if (!net_bot_on) bot_init(&net_bot, bot_aid_persona(aid), net.me, (uint32_t)state.tick * 2654435761u ^ 0x5eedu);
    net_bot_on = 1;
    return camp.mode == CAMP_PLAY || camp.mode == CAMP_DAWN || camp.mode == CAMP_LOST || camp.mode == CAMP_OUT || camp.mode == CAMP_BONUS ? bot_input(&net_bot, &state) : 0;
}
/* One step, if both players' keys for it are here. */
API int msnt_net_step(void)
{
    input_t in[NUM_PLAYERS] = { 0 };
    if (!net_ready(&net)) return 0;
    net_next(&net, in);
    if (state.player_count > 2) /* the trio's third: the computer's, the same on both machines */
        in[2] = camp.mode == CAMP_PLAY || camp.mode == CAMP_DAWN || camp.mode == CAMP_LOST || camp.mode == CAMP_OUT || camp.mode == CAMP_BONUS ? bot_input(&net_trio, &state) : 0;
    campaign_step(&camp, in);
    net_after_step(&net, game_hash(&state));
    records_web_step();
    return 1;
}
API void msnt_net_bye(void) { net_bye(&net); }
/* Picking up a dropped connection (lockstep.h): the relay's token, and whether the other is away. */
API const char *msnt_net_token(void) { return net.token; }
/* this build, for the relay: only equal builds are listed for each other (docs/planer/PLAN_MEDSPELARE.md) */
API uint32_t msnt_net_fingerprint(void) { static uint32_t f; return f ? f : (f = net_fingerprint()); }
API int msnt_net_peer_lost(void) { return net.peer_lost; }
API uint32_t msnt_net_sim(void) { return net.sim; }
API void msnt_net_reconnected(void) { net_reconnected(&net); }
/* The games went apart: tell the relay, with the level it happened on. */
/* The other did not come back: this machine plays on alone, the computer as the other figure
   (players 1: this one is Lasse, 2: Majken), with one picture again. */
API void msnt_net_alone(int players, uint32_t seed)
{
    msnt_players(players, seed);
    campaign_set_split(&camp, 0);
    campaign_net_page(&camp); /* a page on it first; the level goes on when it is turned */
}
API void msnt_net_report(void) { net_report(&net, (uint32_t)msnt_level_id(camp.progress.level)); }

API uint32_t msnt_selftest(uint32_t seed, int32_t steps)
{
    static level_t lv;
    if (level_load(&lv, LEVELS[0].data, *LEVELS[0].size) != 0) return 0;
    return game_selftest(&lv, seed, steps);
}
API uint32_t msnt_selftest_level(int level, uint32_t seed, int32_t steps)
{
    static level_t lv;
    int r = level >= LEVEL_COUNT ? campaign_bonus_region(level - LEVEL_COUNT) : 0;
    const level_info *li = r ? &BONUS_LEVELS[r - 1] : level >= 0 && level < LEVEL_COUNT ? &LEVELS[level] : 0;
    if (!li || level_load(&lv, li->data, *li->size) != 0) return 0;
    return game_selftest(&lv, seed, steps);
}

API const char *msnt_string(int id) { return str_get((string_id)id); }
/* a room's made-up name from its code, like "Mossiga Gläntan" (the same in every version) */
API const char *msnt_room_name(int code)
{
    static char buf[40];
    str_room_name(code, buf, (int)sizeof buf);
    return buf;
}

/* Offsets and strides, so the page can check that its SNAP constants match this build. */
API const int32_t *msnt_layout(void)
{
    int32_t v[] = { SNAP_VERSION, SNAP_SIZE, OFF_PLAYERS, SNAP_PLAYER, OFF_MOSS, SNAP_MOSS, OFF_CREATURES,
                    SNAP_CREATURE, OFF_PROJ, SNAP_PROJ, OFF_SOUNDS, SNAP_SOUND, OFF_PICKUPS, SNAP_PICKUP,
                    OFF_EVENTS, OFF_PLATFORMS, OFF_WATERS, OFF_LILIES, OFF_RAFTS, OFF_OBST };
    memcpy(layout, v, sizeof v);
    return layout;
}

static void body(int32_t *o, const body_t *b)
{
    o[0] = b->x; o[1] = b->y; o[2] = b->vx; o[3] = b->vy; o[4] = b->dir; o[5] = b->ground;
}

/* Fills the snapshot and returns a pointer to it. Events are those of the last step. */
API const int32_t *msnt_snapshot(void)
{
    const game_state *s = &state;
    int i;
    int32_t *o;
    memset(snap, 0, sizeof snap);
    snap[SNAP_H_TICK] = s->tick;
    snap[SNAP_H_CAMERA] = s->camera_x;
    snap[SNAP_H_NIGHT] = game_night_permille(s); /* the clock face: per mille of the whole night */
    snap[SNAP_H_FREEZE] = 0; /* (the pocket watch's freeze is gone) */
    snap[SNAP_H_FLOWERS] = s->flowers;
    snap[SNAP_H_SOUNDS] = s->sounds_found;
    snap[SNAP_H_DAWN] = s->dawn;
    snap[SNAP_H_EVENTS] = s->event_count;
    snap[SNAP_H_LENGTH] = s->level_length;
    snap[SNAP_H_GROUND] = s->ground_y;
    snap[SNAP_H_PLATFORMS] = s->platform_count;
    snap[SNAP_H_WATERS] = s->water_count;
    snap[SNAP_H_LILIES] = s->lily_count;
    snap[SNAP_H_NIGHT_LABEL] = game_night_label(s);
    snap[SNAP_H_HUD_MESSAGE] = game_hud_message_help(s, help_on);
    snap[SNAP_H_NIGHT_PERCENT] = game_night_percent(s);
    snap[SNAP_H_HASH] = (int32_t)game_hash(s);
    snap[SNAP_H_RIDE] = s->ride;
    snap[SNAP_H_RIDE_Z] = s->ride_z;
    snap[SNAP_H_RIDE_END] = s->ride_end;
    snap[SNAP_H_MOSS_LX] = s->ride_moss_lx;
    snap[SNAP_H_OBSTACLES] = s->obstacle_count;
    /* Näcken: -1 outside a meeting */
    snap[SNAP_H_NACK] = s->encounter ? s->nack.phase + 8 * s->nack.hits : -1; /* phase, and hits * 8 */
    snap[SNAP_H_NACK_T] = s->nack.t;
    /* Bäckahästen: state + 1 (0: no horse), x, y, steps in the state */
    snap[SNAP_H_HORSE] = s->horse.home ? s->horse.phase + 1 : 0;
    snap[SNAP_H_HORSE_X] = s->horse.x;
    snap[SNAP_H_HORSE_Y] = s->horse.y;
    snap[SNAP_H_HORSE_T] = s->horse.t;
    /* Tomten: -1 none, else 1 if walking, + 2 facing right; the chase: -1 none, else hits,
       + 8 throwing, + 16 stumbling */
    snap[SNAP_H_TOMTE] = s->tomte.count ? s->tomte.walk + (s->tomte.dir > 0 ? 2 : 0) : -1;
    snap[SNAP_H_TOMTE_X] = s->tomte.x;
    snap[SNAP_H_TOMTE_T] = s->tomte.t;
    snap[SNAP_H_CHASE] = s->chase.on ? s->chase.hits + (s->chase.pose ? 8 : 0) + (s->chase.stumble ? 16 : 0) : -1;
    /* Skogsrået: -1 none, else phase + 16 * hits; info: 1 facing right, + 2 * (the one she
       draws + 1), + 8 in the meeting */
    snap[SNAP_H_RADE] = s->rade.count || s->rade.meet ? s->rade.phase + 16 * s->rade.hits : -1;
    snap[SNAP_H_RADE_X] = s->rade.x;
    snap[SNAP_H_RADE_T] = s->rade.t;
    snap[SNAP_H_RADE_INFO] = (s->rade.face > 0) + 2 * (s->rade.victim + 1) + 8 * s->rade.meet;
    /* the giant dandelion seeds standing now: bit i for spot i */
    snap[SNAP_H_SEEDS] = 0;
    for (i = 0; i < s->seed_count; i++)
        if (s->seeds[i].regrow == 0) snap[SNAP_H_SEEDS] |= 1 << i;
    /* Myren: 0 not dark; else 1 + (who carries the lantern + 2: 0 none, 1 lying, 2 Lasse, 3 Majken) */
    snap[SNAP_H_LANTERN] = s->dark ? 1 + s->lantern_holder + 2 : 0;
    snap[SNAP_H_LANTERN_X] = s->lantern_x;
    snap[SNAP_H_LANTERN_Y] = s->lantern_y;
    for (i = 0; i < WEB_PLAYERS; i++) {
        const raft_t *r = &s->rafts[i];
        o = snap + OFF_RAFTS + i * SNAP_RAFT;
        o[0] = r->lane; o[1] = r->lx; o[2] = r->h; o[3] = r->duck; o[4] = r->crash; o[5] = r->crash_type;
        o[6] = r->crashes; o[7] = r->bells;
    }
    for (i = 0; i < s->obstacle_count; i++) {
        const obstacle_t *b = &s->obstacles[i];
        o = snap + OFF_OBST + i * SNAP_OBST;
        o[0] = b->z; o[1] = b->lane; o[2] = b->type; o[3] = b->gone;
    }

    for (i = 0; i < WEB_PLAYERS; i++) {
        const player_t *p = &s->players[i];
        o = snap + OFF_PLAYERS + i * SNAP_PLAYER;
        body(o, &p->b);
        o[6] = p->horses; o[7] = p->hurt; o[8] = p->cool; o[9] = p->attack; o[10] = p->blow;
        o[11] = p->slide; o[12] = p->pound; o[13] = p->b.landed; o[14] = p->b.hold; o[15] = p->bubble;
        o[16] = p->resting;
        /* together, on the horse, carrying a giant dandelion seed and gliding under it */
        o[17] = p->riding | (p->wading << 1) | (p->b.coast << 2) | (p->horse << 3) | ((p->seed > 0) << 4) | ((p->b.glide > 0) << 5) | (p->crawl << 6) | ((p->stuck > 0) << 7) |
                (player_sits(s, i) << 8);
    }
    o = snap + OFF_MOSS;
    body(o, &s->moss.b);
    o[6] = s->moss.slip; o[7] = s->moss.scare; o[8] = s->moss.escaped; o[9] = s->moss.b.landed; o[10] = s->moss.wait;
    o[11] = s->moss.ending; o[12] = s->moss.hide; o[13] = s->moss.sink;

    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &s->creatures[i];
        o = snap + OFF_CREATURES + i * SNAP_CREATURE;
        o[0] = e->active; o[1] = e->type; o[2] = e->x; o[3] = e->y; o[4] = e->dir; o[5] = e->t;
        o[6] = e->stun; o[7] = e->stun_kind; o[8] = e->gone; o[9] = e->base_y;
        o[10] = e->hop; /* the frog's steps on the ground; the owl's OWL_*; the vätte curled */
        o[11] = e->type == CREATURE_MAGPIE ? e->wait : 0; /* the magpie's stolen flower + 1 */
    }
    for (i = 0; i < MAX_PROJECTILES; i++) {
        const projectile_t *p = &s->projectiles[i];
        o = snap + OFF_PROJ + i * SNAP_PROJ;
        o[0] = p->active; o[1] = p->type; o[2] = p->owner; o[3] = p->x; o[4] = p->y; o[5] = p->vx; o[6] = p->vy;
        o[7] = p->t; o[8] = p->life;
    }
    for (i = 0; i < MAX_SOUND_ITEMS; i++) {
        const sound_item_t *it = &s->sound_items[i];
        o = snap + OFF_SOUNDS + i * SNAP_SOUND;
        o[0] = it->active; o[1] = it->kind; o[2] = it->x; o[3] = it->y; o[4] = it->t;
    }
    for (i = 0; i < MAX_PICKUPS; i++) {
        const pickup_t *p = &s->pickups[i];
        o = snap + OFF_PICKUPS + i * SNAP_PICKUP;
        o[0] = p->active; o[1] = p->kind; o[2] = p->flower; o[3] = p->x; o[4] = p->y;
    }
    for (i = 0; i < s->event_count; i++) {
        const game_event *e = &s->events[i];
        o = snap + OFF_EVENTS + i * SNAP_EVENT;
        o[0] = e->type; o[1] = e->id; o[2] = e->arg; o[3] = e->x; o[4] = e->y;
    }
    for (i = 0; i < s->platform_count; i++) {
        o = snap + OFF_PLATFORMS + i * SNAP_PLATFORM;
        o[0] = s->platforms[i].x; o[1] = s->platforms[i].y; o[2] = s->platforms[i].w;
    }
    for (i = 0; i < s->water_count; i++) {
        o = snap + OFF_WATERS + i * SNAP_WATER;
        o[0] = s->waters[i].x0; o[1] = s->waters[i].x1;
    }
    for (i = 0; i < s->lily_count; i++) {
        const lily_t *l = &s->lilies[i];
        o = snap + OFF_LILIES + i * SNAP_LILY;
        o[0] = l->x; o[1] = l->w; o[2] = l->depth; o[3] = lily_trembles(s, l);
    }
    return snap;
}

/* ---------------------------------------------------------------- sound effects */

/* The effects for the page: 16-bit samples at the rate it asks for (sfx.h), turned into Web
   Audio buffers once at start. */
#include "sfx.h"
#include "music.h"

static int16_t sfx_buffer[48000 * 2]; /* two seconds at the highest rate */
static sfx_gate gate;
static int32_t gate_rate = 65536;

API int msnt_sfx_count(void) { return SFX_COUNT; }
typedef char sfx_steps_as_index_html[SFX_STEP_GRASS == 37 && SFX_STEP_WATER == 41 ? 1 : -1]; /* (its SFX_STEP_*) */
API int msnt_sfx_rate(void) { return SFX_RATE; } /* the music's rate */
API int msnt_sfx_hq_rate(void) { return SFX_HQ_RATE; }

API int msnt_sfx_length(int id, int rate)
{
    int n = sfx_length_at(id, rate);
    return n > (int)(sizeof sfx_buffer / sizeof sfx_buffer[0]) ? (int)(sizeof sfx_buffer / sizeof sfx_buffer[0]) : n;
}

/* Renders sound `id` at `rate` and returns a pointer to msnt_sfx_length(id, rate) samples. */
API const int16_t *msnt_sfx(int id, int rate)
{
    int n = sfx_length_at(id, rate);
    if (n <= 0 || n > (int)(sizeof sfx_buffer / sizeof sfx_buffer[0])) return sfx_buffer;
    sfx_render16(id, rate, sfx_buffer);
    return sfx_buffer;
}

/* Effect `id` is about to start at `now_ms`: its gain, 0..256 (0: skip it, it just played);
   msnt_sfx_pitch() then gives its playback speed in 1/65536. Never touches the game. */
API int msnt_sfx_play(int id, unsigned now_ms, unsigned seed)
{
    if (!gate.rng) sfx_gate_init(&gate, seed);
    return sfx_gate_play(&gate, id, now_ms, &gate_rate);
}
API int msnt_sfx_pitch(void) { return gate_rate; }

/* ---------------------------------------------------------------- music (music.h) */

static music_t music;
static uint8_t music_buffer[4096];
static int music_ready;

/*
 * Renders `n` samples of the music (at msnt_sfx_rate()). `running`: the page is stepping a
 * level; `ahead`: samples until the first of them is heard, counted from the core's last step;
 * `paused`: the pause menu is open in a level.
 */
/* The helper, Mosslurven's tit (core/helper.c): k 0 phase (HELP_*), 1 x, 2 y, 3 dir, 4 at its spot
   (it has arrived where it shows) */
API int32_t msnt_helper(int k)
{
    const helper_t *h = &camp.game.helper;
    switch (k) {
    case 0: return h->phase;
    case 1: return FX_INT(h->x);
    case 2: return FX_INT(h->y);
    case 3: return h->dir;
    case 4: return h->phase == HELP_TIP || (h->phase == HELP_SHOW && h->x == h->spot_x && h->y == h->spot_y);
    }
    return 0;
}
/* The setting "Hjälp när vi fastnar": off, the tip is not in the HUD line (nor the tit drawn, on the page) */
API void msnt_help_on(int on) { help_on = on; }

/* The setting "Musik": MUSIC_ALWAYS, MUSIC_SOMETIMES or MUSIC_OFF (music.h). */
API void msnt_music_mode(int mode) { music_set_mode(&music, mode); }
/* the Christmas night (docs/JUL.md): its texts and its music; the game plays the same */
API void msnt_jul(int on)
{
    str_set_jul(on);
    music_set_jul(&music, on);
}
/* ---------------------------------------------------------------- the web's own music (music_hq.h) */

#include "music_hq.h"
static music_hq hq;
static float hq_buffer[2 * 4096];
static int hq_ready;
static float wsfx_buffer[48000 * 6]; /* the longest of the page's own sounds at 48 kHz */

/*
 * The web's music: `n` stereo frames (interleaved) at `rate`, the page's own. What plays is
 * decided as for the Mac's music (music_track, the music_t above, never rendered here), and the
 * tune for the place, the layers and the region's sounds by music_hq.c. `ahead`: frames until
 * the first of them is heard, counted from the core's last step.
 */
API const float *msnt_music_hq(int n, int rate, int running, int ahead, int paused)
{
    if (!music_ready) {
        music_init(&music);
        music_ready = 1;
    }
    if (!hq_ready || hq.rate != (rate < 22050 ? 22050 : rate > 48000 ? 48000 : rate)) {
        hq_init(&hq, rate);
        hq_ready = 1;
    }
    if (n > 4096) n = 4096;
    if (paused) {
        memset(hq_buffer, 0, sizeof(float) * 2 * (size_t)n);
        return hq_buffer;
    }
    music_track(&music, &camp, 0, 0); /* the decisions only: never rendered, never following the clock */
    hq_track(&hq, &music, &camp, running, ahead);
    hq_render(&hq, hq_buffer, n);
    return hq_buffer;
}
/* the rate the web's music was built for (the page's, clamped to 22050..48000) */
API int msnt_music_hq_rate(void) { return hq.rate; }
/* A mood the core sent (SFX_MOOD_FEAR: 1): the danger drone comes in for a while. */
API void msnt_music_mood(int kind) { if (hq_ready) hq_mood(&hq, kind); }
/* The tune that plays (HQ_*), for the page's room. */
API int msnt_music_song(void) { return hq_ready ? hq_song(&hq) : 0; }
/* The page's own sounds (HQS_*): their count, length at `rate` and samples. */
API int msnt_wsfx_count(void) { return HQS_COUNT; }
API int msnt_wsfx_length(int id, int rate)
{
    int n = hq_sfx_length(id, rate);
    return n > (int)(sizeof wsfx_buffer / sizeof wsfx_buffer[0]) ? (int)(sizeof wsfx_buffer / sizeof wsfx_buffer[0]) : n;
}
API const float *msnt_wsfx(int id, int rate)
{
    int n = hq_sfx_length(id, rate);
    if (n <= 0 || n > (int)(sizeof wsfx_buffer / sizeof wsfx_buffer[0])) return wsfx_buffer;
    hq_sfx_render(id, rate, wsfx_buffer);
    return wsfx_buffer;
}

API const uint8_t *msnt_music(int n, int running, int ahead, int paused)
{
    if (!music_ready) {
        music_init(&music);
        music_ready = 1;
    }
    if (n > (int)sizeof music_buffer) n = (int)sizeof music_buffer;
    music.paused = paused;
    music_track(&music, &camp, running, ahead);
    music_render(&music, music_buffer, n);
    return music_buffer;
}

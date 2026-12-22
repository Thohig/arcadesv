/*
 * The title menu and the pause menu, shared by the SDL and Mac shells (the web page has the
 * same choices in HTML). The menu only keeps the choice and the settings it shows; the shell
 * reads its own keys, passes them in as menu_key values and does what the chosen item says.
 * scene.c draws it.
 *
 *   splash: the title screen (the name, the picture of the theft, "Tryck på en tangent").
 *          Any key opens the title menu; Esc there comes back here. The shell passes every
 *          key as MK_OK.
 *   title: Spela (opens the book), Ljud, Musik, the update (Mac), Avsluta
 *   book:  "Innan natten börjar" (docs/planer/PLAN_MENY.md), a page of the story book where Tomten's
 *          questions are answered by filling in the story, a row each: in the Christmas time
 *          (jul_season) the story's first words (julnatt or midsommarnatt: the setting jul), the
 *          saved chase (go on, start over, or a bonus level first; only with a saved chase),
 *          the pair, how many play (two here, one with the computer, or over the network), who
 *          you are (one, or over the network), the friend (over the network: a code given or
 *          got, a Mac near), the courage (the easy setting; not over the network), the help
 *          when they are stuck (help_off), then Tangentkort and Vänd blad side by side. ← →
 *          change the word, OK goes on (the first time to the next row not yet answered) and
 *          Vänd blad returns MI_CONTINUE, MI_NEW, MI_BONUS (bonus_region) or MI_NET (net_then:
 *          the item to do at once on the net screen, or 0). Starting over asks first. The
 *          answers are kept with the settings, so next time only Vänd blad is needed.
 *   pause: Fortsätt, Börja om banan, Läs sidan igen, Tangentkort, Ljud, Musik, Hjälp,
 *          Till titeln, Avsluta
 *          There is no settings screen: the detail level is chosen by the shell (F2 by hand),
 *          fullscreen is the key F, and the rest is asked in the book.
 *   end:   the end screen after the last page: end_sounds and end_voices, set by the shell.
 *          Any key goes on to the title screen.
 *   keys:  the five keys of each figure (two columns), Standardtangenter, Tillbaka. Choosing a
 *          key waits for the next key pressed: the shell passes it to menu_bind, or -1 if it
 *          may not be a game key (Shift, Command, Esc, R, F1, F2, M, F). A key already used by
 *          another action swaps places with the old key, so no key does two things.
 *
 *   net:   Vänta på en medspelare (AppleTalk), Spela med <namn> for each Mac found,
 *          Relä: <adress> (typed in), Tillbaka. Only in shells that can play over the network.
 *          Over the network the pause menu has only Fortsätt, Ljud, Musik, Hjälp, Tangentkort
 *          and Till titeln. Opened from the book, Esc goes back there.
 *
 * Items a shell cannot offer (no sound, no fullscreen) are left out.
 */
#ifndef MSNT_MENU_H
#define MSNT_MENU_H

#include <stdint.h>

typedef enum { MENU_CLOSED = 0, MENU_TITLE, MENU_PAUSE, MENU_KEYS, MENU_ASK_NEW, MENU_NET, MENU_BOOK, MENU_SPLASH,
               MENU_END } menu_screen;

typedef enum {
    MI_NONE = -1,
    MI_CONTINUE = 0, /* title: continue the saved chase */
    MI_NEW, /* title: a new chase (after asking, if one is saved) */
    MI_RESUME, /* pause: back to the game */
    MI_RESTART, /* pause: the level from its start */
    MI_REREAD, /* pause: the level's page again */
    MI_PLAYERS, /* two people, or one with the computer as the other */
    MI_SOUND,
    MI_UPDATE, /* the title: fetch the new version (the Mac shell; menu_t.update) */
    MI_MUSIC, /* settings: always, now and then, never (music.h, MUSIC_*) */
    MI_KEYS, /* pause and book: the keys card (the keys screen) */
    MI_TITLE, /* pause: to the title */
    MI_QUIT,
    MI_YES, /* "a new chase?" */
    MI_NO,
    MI_BACK, /* from the keys screen */
    MI_NET, /* title: to the network screen */
    MI_NET_INVITE, /* net: get a code from the relay and wait for someone to join with it */
    MI_NET_CODE, /* net: the code typed in; OK joins the one waiting with it */
    MI_NET_HOST, /* net: wait for another Mac to join (AppleTalk) */
    MI_NET_LEAVE, /* net: back to the title (returned, so the shell stops looking) */
    MI_KEY_RESET, /* keys: back to the shell's default keys */
    MI_BONUS, /* returned by the book: the bonus level of region bonus_region again */
    MI_PLAY, /* title: opens the book; never returned */
    MI_HELPER, /* pause and book: the tit comes with a tip when they are stuck (help_off) */
    MI_EASY, /* book: the easy setting for small children (easy); never over the network */
    MI_JUL, /* book, in the Christmas time: the Christmas night (jul: JUL_AUTO) or midsummer (JUL_OFF) */
    MI_PAIR, /* book: the figures who play (PAIR_*, core/figure.h) */
    MI_BOOK_SAVED, /* book: the saved chase: go on, start over, or a bonus level first (book_start) */
    MI_BOOK_HOW, /* book: how many play (book_how) */
    MI_BOOK_ME, /* book: who you are, one alone or over the network (book_me) */
    MI_BOOK_FRIEND, /* book: where the friend is (book_friend) */
    MI_BOOK_TURN, /* book: Vänd blad */
    MI_NET_QUICK, /* net: quick play, with whoever has waited longest (only when net_list_ok) */
    MI_NET_OPEN, /* net: invite, seen in everyone's list (only when net_list_ok) */
    MI_NET_PEER, /* net: play with the Mac found first; MI_NET_PEER + i for the others */
    MI_BIND = MI_NET_PEER + 6, /* keys: MI_BIND + player * KA_COUNT + action (6: MENU_NET_PEERS) */
    MI_COUNT = MI_BIND + 10
} menu_item;

/* What a key does, in the order of the keys screen. */
typedef enum { KA_LEFT = 0, KA_RIGHT, KA_JUMP, KA_DOWN, KA_ATTACK, KA_COUNT } key_action;

typedef enum { MK_UP = 1, MK_DOWN, MK_LEFT, MK_RIGHT, MK_OK, MK_BACK } menu_keycode;

typedef enum { PLAYERS_TWO = 0, PLAYERS_LASSE, PLAYERS_MAJKEN, PLAYERS_COUNT } players_mode;

/* The book's answers: how many play, and where the friend is (the web page has the same) */
enum { BOOK_HOW_TWO = 0, BOOK_HOW_ONE, BOOK_HOW_NET, BOOK_HOW_TV, BOOK_HOWS };
enum { BOOK_FRIEND_INVITE = 0, BOOK_FRIEND_CODE, BOOK_FRIEND_QUICK, BOOK_FRIEND_LIST, BOOK_FRIEND_NEAR, BOOK_FRIENDS };
/* book_start: 0 go on with the saved chase, 1 start over, 1 + r region r's bonus level first */
enum { BOOK_START_GO = 0, BOOK_START_NEW = 1 };

#define MENU_MAX_ITEMS 16
#define MENU_NET_PEERS 6 /* (MI_BIND above leaves room for them) */
#define MENU_NAME_MAX 72 /* (a name from the relay, 24 bytes, where it plays and the room's name) */

typedef struct {
    int screen, from; /* `from`: where the keys screen and the question go back to */
    int sel;
    int items[MENU_MAX_ITEMS];
    int count;
    /* set by the shell before menu_open; the menu changes the settings when they are chosen */
    int can_continue; /* a chase is saved */
    int bonus_open; /* the saved chase's open bonus levels: bit r - 1 for region r */
    int bonus_region; /* the one MI_BONUS plays (the menu keeps it among the open ones) */
    int in_level; /* the pause came during a level (not on a page) */
    int restart_costs; /* and there the level from its start takes a match (campaign_restart_costs): the row says so */
    int players; /* players_mode: PLAYERS_LASSE is player slot 0, PLAYERS_MAJKEN slot 1, whoever plays there */
    int pair; /* PAIR_* (core/figure.h): the figures who play a new chase */
    int sound; /* 1 on, 0 off, -1 the shell has no sound */
    int update, update_pct; /* MENU_UPDATE_*: a new version of the program, and how much has come */
    int music; /* MUSIC_ALWAYS 0, MUSIC_SOMETIMES 1 or MUSIC_OFF 2 (music.h): shown with the sound */
    int help_off; /* 1: the helper (core/helper.c) is not drawn, heard or read here */
    int easy; /* the courage: 0 the usual, 1 the easy setting (campaign_set_easy), 2 the brave setting
                 (campaign_set_brave, docs/planer/PLAN_MODIGT.md) */
    int jul; /* JUL_AUTO or JUL_OFF (strings.h; JUL_ON from older settings is read as JUL_AUTO): the shell asks str_jul_on with the date */
    int jul_season; /* set by the shell: the date is in the Christmas time (str_jul_on(JUL_AUTO, ...)) */
    /* the pause menu's lines about the level (records_lines), set by the shell before menu_open */
    int rec_lines;
    char rec[3][320]; /* (RECORDS_LINE_MAX) */
    int low_detail; /* 1 low, 0 full, -1 not offered: the shell chooses it, F2 by hand */
    int can_fullscreen, can_quit; /* can_fullscreen: the key F, named in the book */
    int fullscreen; /* kept with the settings for the shell that has it */
    /* network play: set by the shell */
    int can_net; /* the shell can play over the network */
    int net_on; /* a chase over the network is going on: the pause menu changes nothing */
    int net_msg; /* string_id shown on the net screen, or 0 */
    int net_peers; /* Macs found */
    char net_peer[MENU_NET_PEERS][MENU_NAME_MAX];
    char net_code[5]; /* the code typed in to join with */
    char net_invite[5]; /* the code the relay gave this machine to invite with, or "" */
    int net_list_ok; /* the relay answered the list: quick play and an open invite are offered */
    char net_seen[MENU_NAME_MAX]; /* waiting open or in quick play: the made-up name the list shows */
    int net_seeking; /* quick play, waiting: the seconds waited + 1, or 0 */
    uint32_t net_rev; /* the shell counts it up when the peers or the message change */
    /* the keys: the shell's own key codes, set by the shell before menu_settings_unpack */
    int keys[2][KA_COUNT];
    int key_defaults[2][KA_COUNT];
    const char *(*key_name)(int code); /* the shell's name for a key (UTF-8) */
    int binding; /* the MI_BIND item waiting for a key, or 0 */
    int key_msg; /* string_id shown on the keys screen, or 0 */
    /* the book (MENU_BOOK); its answers are kept with the settings */
    int book_how; /* BOOK_HOW_* */
    int book_me; /* the place in the pair (0 or 1) of the one playing here, alone or over the network */
    int book_friend; /* BOOK_FRIEND_* */
    int book_start; /* BOOK_START_* or 1 + a region; only with a saved chase */
    int book_known; /* the book has been answered once: its rows are never blank again */
    int book_asked; /* the rows answered this time (bit: menu_item - MI_PAIR), while not book_known */
    int book_friends; /* set by the shell: bit BOOK_FRIEND_* for the ways it offers */
    int saved_region; /* set by the shell: the region of the saved chase (1..6) */
    int net_then; /* the item to do at once on the net screen the book opened, or 0 */
    int keys_from; /* where the keys screen goes back to */
    int end_sounds, end_voices; /* shown on the end screen: set by the shell before menu_open */
} menu_t;

void menu_open(menu_t *m, int screen);
/* Returns the item chosen or changed; the menu has already changed its own settings and
   screen (MI_PLAYERS, MI_SOUND and MI_JUL hold the new value in the menu). */
int menu_key(menu_t *m, int key);
const char *menu_label(const menu_t *m, int item);
/* A typed character while the relay address is chosen: digits, '.' and ':', or 8 to erase.
   Returns 1 if the menu took it. */
int menu_type(menu_t *m, int ch);
/* The net screen again, after the peers changed, keeping the chosen item. */
void menu_net_refresh(menu_t *m);
enum { MENU_UPDATE_NONE = 0, MENU_UPDATE_AVAILABLE, MENU_UPDATE_FETCHING, MENU_UPDATE_DONE, MENU_UPDATE_FAILED };
/* the title menu again after menu_t.update changed (the item comes or goes) */
void menu_title_refresh(menu_t *m);
uint32_t menu_sig(const menu_t *m); /* changes whenever the menu looks different; compare all 32 bits */
/* The key pressed while a key is chosen on the keys screen (m->binding), or -1 for a key that
   may not be a game key. Returns MI_BIND if the key was taken (the shell saves the settings). */
int menu_bind(menu_t *m, int code);
/* The book's row `item` as the story tells it: the beginning (`pre`, before the word chosen),
   the word chosen (menu_label) and Tomten's question for it (string_id). */
void menu_book_pre(const menu_t *m, int item, char *pre, int n);
int menu_book_ask(const menu_t *m, int item);
/* The words after the word chosen on the row (the first row's story goes on), or STR_NONE. */
int menu_book_post(const menu_t *m, int item);
/* The shell's own keys named under the book (F helskärm, M ljud), or STR_NONE. */
int menu_book_keys(const menu_t *m);
/* `src` with {L0}..{L4} and {M0}..{M4} replaced by the names of Lasse's and Majken's keys for
   that key_action (Tomten's tips name the keys as they are now). */
void menu_expand_keys(const menu_t *m, const char *src, char *out, int n);
/* The shell's default keys, as keys and as key_defaults. */
void menu_set_default_keys(menu_t *m, const int keys[2][KA_COUNT]);

/*
 * The settings kept between runs (the web page keeps the same in localStorage): "MSNV",
 * version, players, sound and detail, one byte each, two zero bytes, and the ten keys
 * (Lasse's five, then Majken's, in key_action order) as big-endian 16-bit shell key codes, the
 * easy setting, Jul, the pair (byte 32; settings without it are Lasse and Majken) and the
 * book's answers: how many, who you are, the friend and whether it was answered (33-36), and
 * fullscreen (37; settings without it: a window). A
 * setting the shell does not offer, or a detail level nobody chose by hand, is stored as 0xFF
 * and left alone when read back. Version 1 files (8 bytes, no keys) still load.
 */
#define MENU_SETTINGS_BYTES 38
#define MENU_SETTINGS_V1_BYTES 8
#define MENU_SETTINGS_V2_BYTES 32 /* before the pair (byte 32) */
#define MENU_SETTINGS_PAIR_BYTES 33 /* before the book (bytes 33-36) */
#define MENU_SETTINGS_BOOK_BYTES 37 /* before fullscreen (byte 37) */
void menu_settings_pack(const menu_t *m, int detail_chosen, uint8_t b[MENU_SETTINGS_BYTES]);
/* `n`: bytes in `b`. -1 if `b` is not a settings file; otherwise 1 if it held a detail level
   chosen by hand. */
int menu_settings_unpack(menu_t *m, const uint8_t *b, int n);

#endif

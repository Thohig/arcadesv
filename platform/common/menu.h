/*
 * The title menu and the pause menu, shared by the SDL and Mac shells (the web page has the
 * same choices in HTML). The menu only keeps the choice and the settings it shows; the shell
 * reads its own keys, passes them in as menu_key values and does what the chosen item says.
 * scene.c draws it.
 *
 *   title: Fortsätt jakten, Ny jakt (asks first if a chase is saved), Spelare, Ljud,
 *          Detaljnivå, Helskärm, Tangenter, Avsluta
 *   pause: Fortsätt, Börja om banan, Läs sidan igen, Spelare, Ljud, Detaljnivå, Helskärm,
 *          Tangenter, Till titeln, Avsluta
 *
 * Items a shell cannot offer (no sound, no fullscreen) are left out.
 */
#ifndef MSNT_MENU_H
#define MSNT_MENU_H

#include <stdint.h>

typedef enum { MENU_CLOSED = 0, MENU_TITLE, MENU_PAUSE, MENU_KEYS, MENU_ASK_NEW } menu_screen;

typedef enum {
    MI_NONE = -1,
    MI_CONTINUE = 0, /* title: continue the saved chase */
    MI_NEW, /* title: a new chase (after asking, if one is saved) */
    MI_RESUME, /* pause: back to the game */
    MI_RESTART, /* pause: the level from its start */
    MI_REREAD, /* pause: the level's page again */
    MI_PLAYERS, /* two people, or one with the computer as the other */
    MI_SOUND,
    MI_DETAIL,
    MI_FULLSCREEN,
    MI_KEYS,
    MI_TITLE, /* pause: to the title */
    MI_QUIT,
    MI_YES, /* "a new chase?" */
    MI_NO,
    MI_BACK, /* from the keys screen */
    MI_COUNT
} menu_item;

typedef enum { MK_UP = 1, MK_DOWN, MK_LEFT, MK_RIGHT, MK_OK, MK_BACK } menu_keycode;

typedef enum { PLAYERS_TWO = 0, PLAYERS_LASSE, PLAYERS_MAJKEN, PLAYERS_COUNT } players_mode;

#define MENU_MAX_ITEMS 12

typedef struct {
    int screen, from; /* `from`: where the keys screen and the question go back to */
    int sel;
    int items[MENU_MAX_ITEMS];
    int count;
    /* set by the shell before menu_open; the menu changes the settings when they are chosen */
    int can_continue; /* a chase is saved */
    int in_level; /* the pause came during a level (not on a page) */
    int players; /* players_mode */
    int sound; /* 1 on, 0 off, -1 the shell has no sound */
    int low_detail; /* 1 low, 0 full, -1 not offered */
    int can_fullscreen, can_quit;
} menu_t;

void menu_open(menu_t *m, int screen);
/* Returns the item chosen or changed; the menu has already changed its own settings and
   screen (MI_PLAYERS, MI_SOUND and MI_DETAIL hold the new value in the menu). */
int menu_key(menu_t *m, int key);
const char *menu_label(const menu_t *m, int item);
uint32_t menu_sig(const menu_t *m); /* changes whenever the menu looks different */

/*
 * The settings kept between runs (the web page keeps the same in localStorage): "MSNV",
 * version, players, sound and detail, one byte each. A setting the shell does not offer, or
 * a detail level nobody chose by hand, is stored as 0xFF and left alone when read back.
 */
#define MENU_SETTINGS_BYTES 8
void menu_settings_pack(const menu_t *m, int detail_chosen, uint8_t b[MENU_SETTINGS_BYTES]);
/* -1 if `b` is not a settings file; otherwise 1 if it held a detail level chosen by hand */
int menu_settings_unpack(menu_t *m, const uint8_t b[MENU_SETTINGS_BYTES]);

#endif

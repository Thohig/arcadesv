#include <string.h>
#include "test.h"
#include "menu.h"

/* The settings kept between runs come back as they were, and what was not chosen stays. */
static void test_menu_settings(void)
{
    menu_t m, back;
    uint8_t b[MENU_SETTINGS_BYTES];
    memset(&m, 0, sizeof m);
    m.players = PLAYERS_MAJKEN;
    m.sound = 0;
    m.low_detail = 1;
    menu_settings_pack(&m, 1, b);
    memset(&back, 0, sizeof back);
    back.sound = 1;
    CHECK(menu_settings_unpack(&back, b) == 1);
    CHECK(back.players == PLAYERS_MAJKEN && back.sound == 0 && back.low_detail == 1);

    /* a detail level nobody chose, and a shell without sound */
    menu_settings_pack(&m, 0, b);
    memset(&back, 0, sizeof back);
    back.sound = -1;
    CHECK(menu_settings_unpack(&back, b) == 0);
    CHECK(back.low_detail == 0 && back.sound == -1 && back.players == PLAYERS_MAJKEN);

    b[0] = 'X'; /* not a settings file */
    CHECK(menu_settings_unpack(&back, b) == -1);
}

/* Changing the players setting in the menu goes round the three choices. */
static void test_menu_players(void)
{
    menu_t m;
    int i;
    memset(&m, 0, sizeof m);
    m.sound = -1;
    m.low_detail = -1;
    menu_open(&m, MENU_TITLE);
    for (i = 0; i < m.count && m.items[i] != MI_PLAYERS; i++) menu_key(&m, MK_DOWN);
    CHECK(m.items[m.sel] == MI_PLAYERS);
    CHECK(menu_key(&m, MK_RIGHT) == MI_PLAYERS && m.players == PLAYERS_LASSE);
    CHECK(menu_key(&m, MK_RIGHT) == MI_PLAYERS && m.players == PLAYERS_MAJKEN);
    CHECK(menu_key(&m, MK_RIGHT) == MI_PLAYERS && m.players == PLAYERS_TWO);
}

const test_case MENU_TESTS[] = {
    { "the menu's settings are kept between runs", test_menu_settings },
    { "the players setting goes round its choices", test_menu_players },
    { 0, 0 }
};

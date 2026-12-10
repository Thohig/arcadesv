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

/* The net screen: found Macs, the relay address typed in, and back to the title. */
static void test_menu_net(void)
{
    menu_t m;
    int i;
    memset(&m, 0, sizeof m);
    m.sound = 1;
    m.low_detail = -1;
    menu_open(&m, MENU_TITLE);
    for (i = 0; i < m.count; i++) CHECK(m.items[i] != MI_NET); /* the shell cannot */
    m.can_net = 1;
    menu_open(&m, MENU_TITLE);
    while (m.items[m.sel] != MI_NET) menu_key(&m, MK_DOWN);
    CHECK(menu_key(&m, MK_OK) == MI_NET && m.screen == MENU_NET);
    CHECK(m.count == 3 && m.items[0] == MI_NET_HOST && m.items[1] == MI_NET_RELAY);

    /* two Macs found, the relay row stays chosen */
    menu_key(&m, MK_DOWN);
    strcpy(m.net_peer[0], "Kalles Mac");
    strcpy(m.net_peer[1], "Skolans");
    m.net_peers = 2;
    menu_net_refresh(&m);
    CHECK(m.count == 5 && m.items[m.sel] == MI_NET_RELAY);
    CHECK(strcmp(menu_label(&m, MI_NET_PEER + 1), "Spela med Skolans") == 0);

    /* typing: digits, dots and a colon; anything else is left to the shell */
    CHECK(menu_type(&m, '1') && menu_type(&m, '0') && menu_type(&m, '.') && menu_type(&m, '2'));
    CHECK(!menu_type(&m, 'x'));
    CHECK(menu_type(&m, 8) && strcmp(m.net_relay, "10.") == 0);
    CHECK(strcmp(menu_label(&m, MI_NET_RELAY), "Relä: 10._") == 0);
    CHECK(menu_key(&m, MK_OK) == MI_NET_RELAY);
    menu_key(&m, MK_UP); /* another row: typing goes elsewhere */
    CHECK(!menu_type(&m, '5'));

    CHECK(menu_key(&m, MK_BACK) == MI_NET_LEAVE && m.screen == MENU_TITLE && m.items[m.sel] == MI_NET);

    /* over the network the pause menu changes nothing in the chase */
    m.net_on = 1;
    menu_open(&m, MENU_PAUSE);
    for (i = 0; i < m.count; i++) CHECK(m.items[i] != MI_RESTART && m.items[i] != MI_PLAYERS);
    CHECK(strcmp(menu_label(&m, MI_TITLE), "Till titeln") == 0);
}

const test_case MENU_TESTS[] = {
    { "the net screen: Macs found, the relay typed in", test_menu_net },
    { "the menu's settings are kept between runs", test_menu_settings },
    { "the players setting goes round its choices", test_menu_players },
    { 0, 0 }
};

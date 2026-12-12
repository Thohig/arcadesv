#include <string.h>
#include "test.h"
#include "menu.h"
#include "strings.h"
#include "records.h"
#include "campaign.h"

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
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_BYTES) == 1);
    CHECK(back.players == PLAYERS_MAJKEN && back.sound == 0 && back.low_detail == 1);

    /* a detail level nobody chose, and a shell without sound */
    menu_settings_pack(&m, 0, b);
    memset(&back, 0, sizeof back);
    back.sound = -1;
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_BYTES) == 0);
    CHECK(back.low_detail == 0 && back.sound == -1 && back.players == PLAYERS_MAJKEN);

    b[0] = 'X'; /* not a settings file */
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_BYTES) == -1);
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
    while (m.items[m.sel] != MI_SETTINGS) menu_key(&m, MK_DOWN);
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_SETTINGS);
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
    CHECK(m.count == 4 && m.items[0] == MI_NET_INVITE && m.items[1] == MI_NET_CODE && m.items[2] == MI_NET_HOST && m.items[3] == MI_NET_LEAVE);

    /* the code: four digits, nothing else */
    menu_key(&m, MK_DOWN);
    CHECK(menu_type(&m, '4') && menu_type(&m, '8') && menu_type(&m, '2') && menu_type(&m, '1') && !menu_type(&m, '7'));
    CHECK(!menu_type(&m, '.') && strcmp(m.net_code, "4821") == 0);
    CHECK(strcmp(menu_label(&m, MI_NET_CODE), "Gå med, kod: 4821_") == 0);
    CHECK(menu_key(&m, MK_OK) == MI_NET_CODE);
    strcpy(m.net_invite, "1234");
    CHECK(strcmp(menu_label(&m, MI_NET_INVITE), "Din kod: 1234 (Sköna Lunden)") == 0);
    { /* every version makes the same made-up name from the same code; nobody picks one */
        char a1[40], a2[40], b1[40];
        str_room_name(1234, a1, sizeof a1);
        str_room_name(1234, a2, sizeof a2);
        str_room_name(1235, b1, sizeof b1);
        CHECK(strcmp(a1, a2) == 0 && strcmp(a1, b1) != 0 && strchr(a1, ' ') != NULL);
        str_room_name(1234, a1, 6); /* a short buffer stays a string */
        CHECK(strlen(a1) == 5);
    }
    m.net_invite[0] = 0;
    menu_key(&m, MK_DOWN);

    /* two Macs found, the AppleTalk row stays chosen */
    strcpy(m.net_peer[0], "Kalles Mac");
    strcpy(m.net_peer[1], "Skolans");
    m.net_peers = 2;
    menu_net_refresh(&m);
    CHECK(m.count == 6 && m.items[m.sel] == MI_NET_HOST);
    CHECK(strcmp(menu_label(&m, MI_NET_PEER + 1), "Spela med Skolans") == 0);

    CHECK(!menu_type(&m, '5')); /* only the code row takes digits */
    menu_key(&m, MK_UP);
    CHECK(menu_type(&m, 8) && strcmp(m.net_code, "482") == 0);

    CHECK(menu_key(&m, MK_BACK) == MI_NET_LEAVE && m.screen == MENU_TITLE && m.items[m.sel] == MI_NET);

    /* over the network the pause menu changes nothing in the chase */
    m.net_on = 1;
    menu_open(&m, MENU_PAUSE);
    for (i = 0; i < m.count; i++) CHECK(m.items[i] != MI_RESTART && m.items[i] != MI_PLAYERS);
    CHECK(strcmp(menu_label(&m, MI_TITLE), "Till titeln") == 0);
}

static const int KEYS[2][KA_COUNT] = { { 'a', 'd', 'w', 's', 'e' }, { 300, 301, 302, 303, 304 } };

/* The keys screen: a key is chosen, a key in use swaps places, a reserved key is refused,
   Esc gives up, and the defaults come back. The keys are kept between runs. */
static void test_menu_keys(void)
{
    menu_t m, back;
    uint8_t b[MENU_SETTINGS_BYTES];
    int i;
    memset(&m, 0, sizeof m);
    m.sound = 1;
    m.low_detail = -1;
    menu_set_default_keys(&m, KEYS);
    menu_open(&m, MENU_SETTINGS);
    while (m.items[m.sel] != MI_KEYS) menu_key(&m, MK_DOWN);
    menu_key(&m, MK_OK);
    CHECK(m.screen == MENU_KEYS && m.count == 2 * KA_COUNT + 2 && m.items[0] == MI_BIND);

    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN); /* Lasse's jump */
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.binding == MI_BIND + KA_JUMP && m.key_msg == STR_MENU_KEY_PRESS);
    CHECK(menu_key(&m, MK_DOWN) == MI_NONE && m.items[m.sel] == MI_BIND + KA_JUMP); /* waits */
    CHECK(menu_bind(&m, -1) == MI_NONE && m.binding && m.key_msg == STR_MENU_KEY_TAKEN);
    CHECK(menu_bind(&m, 'k') == MI_BIND && !m.binding && m.keys[0][KA_JUMP] == 'k');
    CHECK(m.items[m.sel] == MI_BIND + KA_DOWN); /* on to the next key */

    /* Majken's left given Lasse's down key: they swap */
    menu_key(&m, MK_RIGHT);
    menu_key(&m, MK_UP);
    menu_key(&m, MK_UP);
    menu_key(&m, MK_UP);
    CHECK(m.items[m.sel] == MI_BIND + KA_COUNT + KA_LEFT);
    menu_key(&m, MK_OK);
    CHECK(menu_bind(&m, 's') == MI_BIND && m.keys[1][KA_LEFT] == 's' && m.keys[0][KA_DOWN] == 300);

    menu_key(&m, MK_OK); /* Esc while waiting gives up, and stays on the keys screen */
    CHECK(menu_key(&m, MK_BACK) == MI_NONE && !m.binding && m.screen == MENU_KEYS);

    /* kept between runs */
    menu_settings_pack(&m, 0, b);
    memset(&back, 0, sizeof back);
    menu_set_default_keys(&back, KEYS);
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_BYTES) == 0);
    CHECK(memcmp(back.keys, m.keys, sizeof m.keys) == 0);

    /* a file where one key does two things keeps the defaults; so does a version 1 file */
    b[12] = 0; /* Lasse's right is 'a' too */
    b[13] = 'a';
    memset(&back, 0, sizeof back);
    menu_set_default_keys(&back, KEYS);
    menu_settings_unpack(&back, b, MENU_SETTINGS_BYTES);
    CHECK(memcmp(back.keys, KEYS, sizeof KEYS) == 0);
    b[4] = 1;
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_V1_BYTES) == 0);
    b[4] = 2;
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_V1_BYTES) == -1); /* too short */

    while (m.items[m.sel] != MI_KEY_RESET) menu_key(&m, MK_DOWN);
    CHECK(menu_key(&m, MK_OK) == MI_KEY_RESET && memcmp(m.keys, KEYS, sizeof KEYS) == 0);
    for (i = 0; i < m.count && m.items[i] != MI_BACK; i++) {}
    CHECK(i == m.count - 1);
    CHECK(menu_key(&m, MK_BACK) == MI_NONE && m.screen == MENU_SETTINGS && m.items[m.sel] == MI_KEYS);
}

static const char *test_key_name(int code)
{
    static const char *const N[] = { "?", "A", "D", "W", "S", "E", "←", "→", "↑", "↓", "Enter", "J" };
    return code >= 0 && code < 12 ? N[code] : "?";
}

/* Tomten's tips name the keys as they are now; every {..} in a text is one that can be filled. */
static void test_menu_expand_keys(void)
{
    static const int keys[2][KA_COUNT] = { { 1, 2, 3, 4, 5 }, { 6, 7, 8, 9, 10 } };
    menu_t m;
    char out[256];
    int id;
    memset(&m, 0, sizeof m);
    m.key_name = test_key_name;
    menu_set_default_keys(&m, keys);
    menu_expand_keys(&m, "Pappa går med {L0} {L1} och Majken med {M0} {M1}, {M4}.", out, (int)sizeof out);
    CHECK(strcmp(out, "Pappa går med A D och Majken med ← →, Enter.") == 0);
    m.binding = MI_BIND + KA_COUNT + KA_ATTACK; /* Majken shoots with J now */
    menu_bind(&m, 11);
    menu_expand_keys(&m, "{M4}{L9}{X0}{L", out, (int)sizeof out);
    CHECK(strcmp(out, "J{L9}{X0}{L") == 0);
    menu_expand_keys(&m, "{L0}{L0}{L0}", out, 3);
    CHECK(strlen(out) == 2);
    for (id = 1; id < STR_COUNT; id++) {
        menu_expand_keys(&m, str_get((string_id)id), out, (int)sizeof out);
        CHECK(strchr(out, '{') == NULL);
    }
}

/* "Så spelar man" from the title: pages turn both ways and wrap, and Esc goes back to it. */
/* The title screen leads to the menu; Spela continues or starts; the settings go back where
   they came from; the end screen leads to the title screen. */
static void test_menu_title(void)
{
    menu_t m;
    memset(&m, 0, sizeof m);
    m.sound = 1;
    m.low_detail = -1;
    menu_open(&m, MENU_SPLASH);
    CHECK(m.count == 0 && menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_TITLE);
    CHECK(m.items[0] == MI_PLAY && m.items[1] == MI_PAIR && m.items[2] == MI_PLAYERS && m.items[3] == MI_HOWTO && m.items[4] == MI_SETTINGS && m.count == 5);
    CHECK(menu_key(&m, MK_OK) == MI_NEW); /* nothing saved: a new chase */
    m.can_continue = 1;
    menu_open(&m, MENU_TITLE);
    CHECK(m.items[1] == MI_NEW && menu_key(&m, MK_OK) == MI_CONTINUE);
    menu_key(&m, MK_UP); /* Inställningar */
    CHECK(m.items[m.sel] == MI_SETTINGS && menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_SETTINGS);
    CHECK(m.items[0] == MI_PLAYERS && m.items[m.count - 1] == MI_BACK);
    CHECK(menu_key(&m, MK_BACK) == MI_NONE && m.screen == MENU_TITLE && m.items[m.sel] == MI_SETTINGS);
    CHECK(menu_key(&m, MK_BACK) == MI_NONE && m.screen == MENU_SPLASH);

    m.in_level = 1; /* from the pause menu, back to it */
    menu_open(&m, MENU_PAUSE);
    while (m.items[m.sel] != MI_SETTINGS) menu_key(&m, MK_DOWN);
    menu_key(&m, MK_OK);
    while (m.items[m.sel] != MI_BACK) menu_key(&m, MK_DOWN);
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_PAUSE && m.items[m.sel] == MI_SETTINGS);

    menu_open(&m, MENU_END);
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_SPLASH);
}

static void test_menu_howto(void)
{
    menu_t m;
    int i, at = -1;
    memset(&m, 0, sizeof m);
    m.sound = m.low_detail = -1;
    menu_open(&m, MENU_TITLE);
    for (i = 0; i < m.count; i++)
        if (m.items[i] == MI_HOWTO) at = i;
    CHECK(at >= 0);
    m.sel = at;
    menu_key(&m, MK_OK);
    CHECK(m.screen == MENU_HOWTO && m.howto_page == 0 && m.items[m.sel] == MI_HOWTO_NEXT);
    menu_key(&m, MK_OK);
    CHECK(m.howto_page == 1);
    menu_key(&m, MK_LEFT);
    menu_key(&m, MK_LEFT);
    CHECK(m.howto_page == HOWTO_PAGES - 1);
    menu_key(&m, MK_BACK);
    CHECK(m.screen == MENU_TITLE && m.items[m.sel] == MI_HOWTO);
    m.in_level = 1;
    menu_open(&m, MENU_PAUSE);
    for (at = -1, i = 0; i < m.count; i++)
        if (m.items[i] == MI_HOWTO) at = i;
    CHECK(at >= 0);
    for (i = 0; i < HOWTO_PAGES; i++) CHECK(str_get((string_id)(STR_HOWTO_0 + 2 * i))[0] != 0);
}

/* The records: the easy setting is kept, and the flowers of a level are remembered, saved and
   shown, with the wreath once everything was found. */
static void test_records(void)
{
    static campaign_t c;
    records_t r, back;
    menu_t m;
    uint8_t b[RECORDS_BYTES], sb[MENU_SETTINGS_BYTES];
    char missed[RECORDS_LINE_MAX], lines[RECORDS_LINES][RECORDS_LINE_MAX];
    int i, n;
    memset(&m, 0, sizeof m);
    m.easy = 1;
    menu_settings_pack(&m, 1, sb);
    memset(&m, 0, sizeof m);
    CHECK(menu_settings_unpack(&m, sb, MENU_SETTINGS_BYTES) >= 0 && m.easy == 1);
    m.jul = JUL_OFF; /* the Christmas setting is kept too, and older settings follow the date */
    menu_settings_pack(&m, 1, sb);
    m.jul = JUL_AUTO;
    CHECK(menu_settings_unpack(&m, sb, MENU_SETTINGS_BYTES) >= 0 && m.jul == JUL_OFF);
    sb[11 + 4 * KA_COUNT] = 0;
    CHECK(menu_settings_unpack(&m, sb, MENU_SETTINGS_BYTES) >= 0 && m.jul == JUL_AUTO);
    /* "Välj två": the pair is kept, settings from before it are Lasse and Majken, and one
       player is named by the figure in that slot */
    m.pair = PAIR_MAJKEN_STINA;
    menu_settings_pack(&m, 1, sb);
    m.pair = PAIR_LASSE_MAJKEN;
    CHECK(menu_settings_unpack(&m, sb, MENU_SETTINGS_BYTES) >= 0 && m.pair == PAIR_MAJKEN_STINA);
    CHECK(menu_settings_unpack(&m, sb, MENU_SETTINGS_V2_BYTES) >= 0 && m.pair == PAIR_LASSE_MAJKEN);
    m.pair = PAIR_LASSE_STINA;
    m.players = PLAYERS_MAJKEN;
    CHECK(strstr(menu_label(&m, MI_PLAYERS), "Stina") != NULL && strstr(menu_label(&m, MI_PAIR), "Lasse och Stina") != NULL);
    menu_open(&m, MENU_TITLE);
    while (m.items[m.sel] != MI_PAIR) menu_key(&m, MK_DOWN);
    CHECK(menu_key(&m, MK_RIGHT) == MI_PAIR && m.pair == PAIR_MAJKEN_STINA && menu_key(&m, MK_OK) == MI_PAIR && m.pair == PAIR_LASSE_MAJKEN);
    m.players = PLAYERS_TWO;

    memset(&r, 0, sizeof r);
    campaign_new(&c, 7);
    for (i = 0; i < 400 && c.mode != CAMP_PLAY; i++) campaign_step(&c, (input_t[NUM_PLAYERS]){ (i & 1) ? IN_JUMP : 0, 0 });
    CHECK(c.mode == CAMP_PLAY && c.game.level_id == LEVELS[0].id);
    /* nothing picked: the menu names kinds still lying here, and where */
    n = records_lines(&r, &c, lines);
    CHECK(n == 1 && strstr(lines[0], str_get(STR_REC_AT_START)) != 0);
    c.game.flowers_seen = 0x05;
    CHECK(records_step(&r, &c, missed) == RECORDS_CHANGED);
    CHECK(records_mark(&r, LEVELS[0].id) == 0x05);
    CHECK(records_step(&r, &c, missed) == 0);
    /* cleared with every kind and every sound: the wreath, and nothing missed */
    c.game.flowers_seen = 0x7f;
    c.game.cleared = 1;
    for (i = 0; i < MAX_PICKUPS; i++) c.game.pickups[i].active = 0;
    CHECK(records_step(&r, &c, missed) == (RECORDS_CHANGED | RECORDS_CLEARED) && missed[0] == 0);
    CHECK(records_mark(&r, LEVELS[0].id) == (0x7f | RECORDS_WREATH));
    CHECK(records_step(&r, &c, missed) == 0); /* the same clear only once */
    c.game.secret_found = 2;
    records_step(&r, &c, missed);
    CHECK(records_secret_count(&r) == 1);
    records_pack(&r, b);
    CHECK(records_unpack(&back, b, RECORDS_BYTES) == 0);
    CHECK(records_mark(&back, LEVELS[0].id) == (0x7f | RECORDS_WREATH) && back.secrets == r.secrets);
    b[0] = 'X';
    CHECK(records_unpack(&back, b, RECORDS_BYTES) != 0 && back.count == 0);
}

const test_case MENU_TESTS[] = {
    { "the records: flowers per level, the wreath, the boxes, and the easy setting kept", test_records },
    { "the title screen, Spela, the settings and the end screen", test_menu_title },
    { "Så spelar man: pages, and back to the menu", test_menu_howto },
    { "Tomten's tips name the keys chosen", test_menu_expand_keys },
    { "the keys screen: choose, swap, refuse, reset, keep", test_menu_keys },
    { "the net screen: Macs found, the relay typed in", test_menu_net },
    { "the menu's settings are kept between runs", test_menu_settings },
    { "the players setting goes round its choices", test_menu_players },
    { 0, 0 }
};

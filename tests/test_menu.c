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

/* The book: Spela opens it, the first time its rows are blank and OK goes from row to row,
   ← → change the words, Vänd blad begins, and the answers are kept for next time. */
static void test_menu_book(void)
{
    menu_t m, back;
    uint8_t b[MENU_SETTINGS_BYTES];
    int i;
    memset(&m, 0, sizeof m);
    m.sound = -1;
    m.low_detail = -1;
    menu_open(&m, MENU_TITLE);
    CHECK(m.items[0] == MI_PLAY && menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_BOOK);
    /* nothing saved, no network, not Christmas: who, how many, the courage, the help, Tangentkort, Vänd blad */
    CHECK(m.count == 6 && m.items[0] == MI_PAIR && m.items[1] == MI_BOOK_HOW && m.items[2] == MI_EASY && m.items[3] == MI_HELPER &&
          m.items[4] == MI_KEYS && m.items[5] == MI_BOOK_TURN);
    CHECK(strcmp(menu_label(&m, MI_PAIR), str_get(STR_BOOK_BLANK)) == 0); /* blank, the first time */
    CHECK(menu_book_ask(&m, MI_PAIR) == STR_BOOK_ASK_PAIR);
    CHECK(menu_key(&m, MK_RIGHT) == MI_PAIR && m.pair == PAIR_LASSE_STINA && strstr(menu_label(&m, MI_PAIR), "Stina") != NULL);
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.items[m.sel] == MI_BOOK_HOW); /* on to the next row */
    CHECK(menu_key(&m, MK_RIGHT) == MI_NONE && m.book_how == BOOK_HOW_ONE);
    /* alone: who you are comes in, as one of the pair */
    CHECK(m.count == 7 && m.items[2] == MI_BOOK_ME && m.items[m.sel] == MI_BOOK_HOW);
    CHECK(menu_key(&m, MK_RIGHT) == MI_NONE && m.book_how == BOOK_HOW_TWO && m.count == 6); /* no network here */
    menu_key(&m, MK_LEFT);
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.items[m.sel] == MI_BOOK_ME);
    CHECK(strcmp(menu_label(&m, MI_BOOK_ME), str_get(STR_BOOK_BLANK)) == 0);
    menu_key(&m, MK_RIGHT);
    CHECK(m.book_me == 1 && strcmp(menu_label(&m, MI_BOOK_ME), "Stina.") == 0);
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.items[m.sel] == MI_EASY);
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.items[m.sel] == MI_HELPER); /* Tangentkort is no question */
    CHECK(strcmp(menu_label(&m, MI_HELPER), str_get(STR_BOOK_BLANK)) == 0);
    CHECK(menu_book_ask(&m, MI_HELPER) == STR_BOOK_ASK_HELPER);
    CHECK(menu_key(&m, MK_RIGHT) == MI_HELPER && m.help_off == 1 && strcmp(menu_label(&m, MI_HELPER), str_get(STR_BOOK_HELPER_OFF)) == 0);
    CHECK(menu_key(&m, MK_OK) == MI_NEW); /* all answered: Vänd blad, and nothing was saved */
    CHECK(m.book_known && m.players == PLAYERS_MAJKEN);

    /* kept: next time nothing is blank and OK anywhere turns the page */
    menu_settings_pack(&m, 0, b);
    memset(&back, 0, sizeof back);
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_BYTES) == 0);
    CHECK(back.book_known && back.book_how == BOOK_HOW_ONE && back.book_me == 1 && back.pair == PAIR_LASSE_STINA);
    back.sound = back.low_detail = -1;
    back.can_continue = 1;
    back.saved_region = 3;
    back.bonus_open = 1 << 1; /* Skogen's bonus level */
    menu_open(&back, MENU_TITLE);
    menu_key(&back, MK_OK);
    CHECK(back.items[0] == MI_BOOK_SAVED && strcmp(menu_label(&back, MI_PAIR), str_get(STR_BOOK_PAIR1)) == 0);
    {
        char pre[160];
        menu_book_pre(&back, MI_BOOK_SAVED, pre, (int)sizeof pre);
        CHECK(strstr(pre, "vid Tjärnen") != NULL);
    }
    CHECK(menu_key(&back, MK_OK) == MI_CONTINUE);
    /* the saved chase's row: go on, start over (asks first), Skogen's bonus level, and round */
    menu_open(&back, MENU_BOOK);
    menu_key(&back, MK_RIGHT);
    CHECK(back.book_start == BOOK_START_NEW && menu_key(&back, MK_OK) == MI_NONE && back.screen == MENU_ASK_NEW);
    CHECK(menu_key(&back, MK_OK) == MI_NONE && back.screen == MENU_BOOK && back.items[back.sel] == MI_BOOK_TURN); /* Nej */
    back.sel = 0;
    menu_key(&back, MK_RIGHT);
    CHECK(back.book_start == 1 + 2 && strcmp(menu_label(&back, MI_BOOK_SAVED), str_get(STR_BOOK_SAVED_BONUS2)) == 0);
    CHECK(menu_key(&back, MK_OK) == MI_BONUS && back.bonus_region == 2);
    menu_open(&back, MENU_BOOK);
    menu_key(&back, MK_RIGHT);
    CHECK(back.book_start == BOOK_START_GO);
    menu_key(&back, MK_LEFT);
    menu_key(&back, MK_LEFT);
    CHECK(back.book_start == BOOK_START_NEW);
    menu_key(&back, MK_OK);
    menu_key(&back, MK_DOWN); /* Ja */
    CHECK(back.items[back.sel] == MI_YES && menu_key(&back, MK_OK) == MI_NEW);
    /* Esc goes back to the title, on Spela */
    menu_open(&back, MENU_BOOK);
    CHECK(menu_key(&back, MK_BACK) == MI_NONE && back.screen == MENU_TITLE && back.items[back.sel] == MI_PLAY);

    /* settings from before the book follow the players setting */
    b[4] = 2;
    memset(&back, 0, sizeof back);
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_PAIR_BYTES) == 0);
    CHECK(back.book_how == BOOK_HOW_ONE && back.book_me == 1 && !back.book_known);
    for (i = 0; i < m.count; i++) CHECK(menu_label(&m, m.items[i])[0] != 0);
}

/* The net screen: found Macs, the relay address typed in, and back to the title. */
static void test_menu_net(void)
{
    menu_t m;
    int i;
    memset(&m, 0, sizeof m);
    m.sound = 1;
    m.low_detail = -1;
    m.book_known = 1;
    menu_open(&m, MENU_BOOK);
    while (m.items[m.sel] != MI_BOOK_HOW) menu_key(&m, MK_DOWN);
    menu_key(&m, MK_LEFT); /* round: no network in this shell */
    CHECK(m.book_how == BOOK_HOW_ONE);
    m.can_net = 1;
    m.book_friends = 1 << BOOK_FRIEND_INVITE | 1 << BOOK_FRIEND_CODE | 1 << BOOK_FRIEND_NEAR;
    menu_key(&m, MK_RIGHT);
    CHECK(m.book_how == BOOK_HOW_NET && m.items[m.count - 4] == MI_BOOK_FRIEND && m.items[m.count - 5] == MI_BOOK_ME);
    for (i = 0; i < m.count; i++) CHECK(m.items[i] != MI_EASY); /* never over the network */
    m.sel = m.count - 4;
    menu_key(&m, MK_RIGHT);
    CHECK(m.book_friend == BOOK_FRIEND_CODE);
    menu_key(&m, MK_RIGHT);
    CHECK(m.book_friend == BOOK_FRIEND_NEAR); /* (no quick play or list on a Mac) */
    menu_key(&m, MK_RIGHT);
    CHECK(m.book_friend == BOOK_FRIEND_INVITE);
    /* Vänd blad with a code to give: the net screen, and the invitation at once */
    CHECK(menu_key(&m, MK_OK) == MI_NET && m.screen == MENU_NET && m.net_then == MI_NET_INVITE && m.items[m.sel] == MI_NET_INVITE);
    CHECK(m.count == 4 && m.items[0] == MI_NET_INVITE && m.items[1] == MI_NET_CODE && m.items[2] == MI_NET_HOST && m.items[3] == MI_NET_LEAVE);
    m.net_then = 0;
    m.sel = 0;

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

    /* a relay with the list: quick play and an open invite, the code row stays chosen */
    m.net_list_ok = 1;
    menu_net_refresh(&m);
    CHECK(m.count == 8 && m.items[0] == MI_NET_QUICK && m.items[2] == MI_NET_OPEN && m.items[m.sel] == MI_NET_HOST);
    CHECK(strcmp(menu_label(&m, MI_NET_QUICK), "Snabbspel") == 0);
    CHECK(strcmp(menu_label(&m, MI_NET_INVITE), "Bjud in – bara med koden") == 0);
    CHECK(strcmp(menu_label(&m, MI_NET_OPEN), "Bjud in – synas för alla") == 0);
    strcpy(m.net_seen, "Sömniga Myran");
    CHECK(strcmp(menu_label(&m, MI_NET_OPEN), "Du syns för alla som Sömniga Myran") == 0);
    m.net_seeking = 43;
    CHECK(strcmp(menu_label(&m, MI_NET_QUICK), "Söker en medspelare … 0:42") == 0);
    m.net_seeking = 0;
    m.net_seen[0] = 0;
    m.net_list_ok = 0;
    menu_net_refresh(&m);
    CHECK(m.count == 6 && m.items[m.sel] == MI_NET_HOST);

    CHECK(!menu_type(&m, '5')); /* only the code row takes digits */
    menu_key(&m, MK_UP);
    CHECK(menu_type(&m, 8) && strcmp(m.net_code, "482") == 0);

    CHECK(menu_key(&m, MK_BACK) == MI_NET_LEAVE && m.screen == MENU_BOOK && m.items[m.sel] == MI_BOOK_TURN);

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
    menu_open(&m, MENU_PAUSE);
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
    CHECK(menu_key(&m, MK_BACK) == MI_NONE && m.screen == MENU_PAUSE && m.items[m.sel] == MI_KEYS);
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

/* The title screen leads to the menu; Spela continues or starts; the sound is in the title and
   the pause menu (there is no settings screen); the end screen leads to the title screen. */
static void test_menu_title(void)
{
    menu_t m;
    memset(&m, 0, sizeof m);
    m.sound = 1;
    m.low_detail = -1;
    menu_open(&m, MENU_SPLASH);
    CHECK(m.count == 0 && menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_TITLE);
    CHECK(m.items[0] == MI_PLAY && m.items[1] == MI_SOUND && m.items[2] == MI_MUSIC && m.count == 3); /* (and Avsluta, the update where there are) */
    m.book_known = 1;
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_BOOK);
    CHECK(menu_key(&m, MK_OK) == MI_NEW); /* nothing saved: a new chase */
    m.can_continue = 1;
    menu_open(&m, MENU_BOOK);
    CHECK(m.items[0] == MI_BOOK_SAVED && menu_key(&m, MK_OK) == MI_CONTINUE);
    menu_open(&m, MENU_TITLE);
    menu_key(&m, MK_DOWN); /* Ljud */
    CHECK(menu_key(&m, MK_OK) == MI_SOUND && m.sound == 0 && m.screen == MENU_TITLE);
    CHECK(menu_key(&m, MK_BACK) == MI_NONE && m.screen == MENU_SPLASH);
    m.sound = -1; /* a shell without sound: only Spela */
    menu_open(&m, MENU_TITLE);
    CHECK(m.count == 1 && m.items[0] == MI_PLAY);
    m.sound = 1;

    m.in_level = 1; /* the pause menu: the keys card, the sound and the help, nothing more */
    menu_open(&m, MENU_PAUSE);
    {
        static const int want[] = { MI_RESUME, MI_RESTART, MI_REREAD, MI_KEYS, MI_SOUND, MI_MUSIC, MI_HELPER, MI_TITLE };
        int i;
        CHECK(m.count == 8);
        for (i = 0; i < 8 && i < m.count; i++) CHECK(m.items[i] == want[i]);
    }
    /* the level from its start: the row says when it takes a match, in both languages, and is
       no longer than the row under it */
    CHECK(strcmp(menu_label(&m, MI_RESTART), str_get(STR_MENU_RESTART)) == 0);
    {
        uint32_t sig = menu_sig(&m);
        int lang;
        m.restart_costs = 1;
        CHECK(menu_sig(&m) != sig);
        for (lang = 0; lang < LANG_COUNT; lang++) {
            str_set_language((language)lang);
            CHECK(strcmp(menu_label(&m, MI_RESTART), str_get(STR_MENU_RESTART_MATCH)) == 0);
            CHECK(strcmp(str_get(STR_MENU_RESTART_MATCH), str_get(STR_MENU_RESTART)) != 0);
            CHECK(strstr(str_get(STR_MENU_RESTART_MATCH), lang == LANG_SV ? "sticka" : "match") != NULL);
            CHECK(strlen(str_get(STR_MENU_RESTART_MATCH)) <= strlen(str_get(STR_MENU_REREAD)));
            /* and the page again, a new try on the same terms */
            CHECK(strcmp(menu_label(&m, MI_REREAD), str_get(STR_MENU_REREAD_MATCH)) == 0);
            CHECK(strcmp(str_get(STR_MENU_REREAD_MATCH), str_get(STR_MENU_REREAD)) != 0);
            CHECK(strstr(str_get(STR_MENU_REREAD_MATCH), lang == LANG_SV ? "sticka" : "match") != NULL);
        }
        str_set_language(LANG_SV);
        m.restart_costs = 0;
        CHECK(strcmp(menu_label(&m, MI_REREAD), str_get(STR_MENU_REREAD)) == 0);
    }
    while (m.items[m.sel] != MI_HELPER) menu_key(&m, MK_DOWN);
    CHECK(menu_key(&m, MK_OK) == MI_HELPER && m.help_off == 1 && strcmp(menu_label(&m, MI_HELPER), str_get(STR_MENU_HELPER_OFF)) == 0);

    menu_open(&m, MENU_END);
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_SPLASH);
}

/* The pause menu's Tangentkort: the keys screen, and back to the pause. */
static void test_menu_keycard(void)
{
    menu_t m;
    memset(&m, 0, sizeof m);
    m.sound = m.low_detail = -1;
    m.in_level = 1;
    menu_open(&m, MENU_PAUSE);
    while (m.items[m.sel] != MI_KEYS) menu_key(&m, MK_DOWN);
    CHECK(strcmp(menu_label(&m, MI_KEYS), str_get(STR_MENU_KEYCARD)) == 0);
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_KEYS);
    CHECK(menu_key(&m, MK_BACK) == MI_NONE && m.screen == MENU_PAUSE && m.items[m.sel] == MI_KEYS);
    m.net_on = 1;
    menu_open(&m, MENU_PAUSE);
    while (m.items[m.sel] != MI_KEYS) menu_key(&m, MK_DOWN);
    CHECK(m.items[m.sel] == MI_KEYS);
}

/* What was under Inställningar is in the book now: the first words in the Christmas time,
   Tangentkort beside Vänd blad, the shell's keys under the page; fullscreen is kept. */
static void test_menu_book_settings(void)
{
    menu_t m, back;
    uint8_t b[MENU_SETTINGS_BYTES];
    char pre[160];
    memset(&m, 0, sizeof m);
    m.sound = 1;
    m.low_detail = -1;
    m.book_known = 1;
    m.jul = JUL_ON; /* (an older setting) */
    m.jul_season = 1;
    menu_open(&m, MENU_BOOK);
    CHECK(m.items[0] == MI_JUL && m.jul == JUL_AUTO); /* "always" is gone: by the date */
    menu_book_pre(&m, MI_JUL, pre, (int)sizeof pre);
    CHECK(strcmp(pre, "Det var") == 0 && strcmp(menu_label(&m, MI_JUL), "julnatt,") == 0);
    CHECK(menu_book_post(&m, MI_JUL) == STR_BOOK_JUL_POST && menu_book_post(&m, MI_PAIR) == STR_NONE);
    CHECK(menu_book_ask(&m, MI_JUL) == STR_BOOK_ASK_JUL);
    m.sel = 0;
    CHECK(menu_key(&m, MK_RIGHT) == MI_JUL && m.jul == JUL_OFF && strcmp(menu_label(&m, MI_JUL), "midsommarnatt,") == 0);
    CHECK(menu_key(&m, MK_LEFT) == MI_JUL && m.jul == JUL_AUTO);
    m.jul_season = 0; /* in the summer the story begins as always */
    menu_open(&m, MENU_BOOK);
    CHECK(m.items[0] != MI_JUL);

    /* Tangentkort and Vänd blad side by side: ← → go between them; Tangentkort and back */
    CHECK(m.items[m.count - 2] == MI_KEYS && m.items[m.count - 1] == MI_BOOK_TURN);
    m.sel = m.count - 1;
    CHECK(menu_key(&m, MK_LEFT) == MI_NONE && m.items[m.sel] == MI_KEYS);
    CHECK(menu_book_ask(&m, MI_KEYS) == STR_BOOK_ASK_KEYS && strcmp(menu_label(&m, MI_KEYS), str_get(STR_MENU_KEYCARD)) == 0);
    CHECK(menu_key(&m, MK_OK) == MI_NONE && m.screen == MENU_KEYS);
    CHECK(menu_key(&m, MK_BACK) == MI_NONE && m.screen == MENU_BOOK && m.items[m.sel] == MI_KEYS);
    CHECK(menu_key(&m, MK_RIGHT) == MI_NONE && m.items[m.sel] == MI_BOOK_TURN);

    /* the shell's keys named under the page */
    CHECK(menu_book_keys(&m) == STR_BOOK_KEYS_M);
    m.can_fullscreen = 1;
    CHECK(menu_book_keys(&m) == STR_BOOK_KEYS_FM);
    m.sound = -1;
    CHECK(menu_book_keys(&m) == STR_BOOK_KEYS_F);
    m.can_fullscreen = 0;
    CHECK(menu_book_keys(&m) == STR_NONE);

    /* fullscreen is kept; settings from before it are a window, and their book still loads */
    m.fullscreen = 1;
    menu_settings_pack(&m, 0, b);
    memset(&back, 0, sizeof back);
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_BYTES) == 0 && back.fullscreen == 1 && back.book_known == 1);
    memset(&back, 0, sizeof back);
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_BOOK_BYTES) == 0 && back.fullscreen == 0 && back.book_known == 1);
    b[11 + 4 * KA_COUNT] = JUL_ON; /* "Jul: alltid" from before: by the date now */
    CHECK(menu_settings_unpack(&back, b, MENU_SETTINGS_BYTES) == 0 && back.jul == JUL_AUTO);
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
    m.easy = 2; /* the brave setting (docs/planer/PLAN_MODIGT.md) is kept too */
    menu_settings_pack(&m, 1, sb);
    m.easy = 0;
    CHECK(menu_settings_unpack(&m, sb, MENU_SETTINGS_BYTES) >= 0 && m.easy == 2);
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
    m.book_known = 1;
    CHECK(strstr(menu_label(&m, MI_PAIR), "Lasse och lilla Stina") != NULL);
    menu_open(&m, MENU_BOOK);
    while (m.items[m.sel] != MI_PAIR) menu_key(&m, MK_DOWN);
    CHECK(menu_key(&m, MK_RIGHT) == MI_PAIR && m.pair == PAIR_MAJKEN_STINA && menu_key(&m, MK_RIGHT) == MI_PAIR && m.pair == PAIR_ALL);
    CHECK(strstr(menu_label(&m, MI_PAIR), "alla tre") != NULL && m.items[m.sel] == MI_PAIR); /* the trio, then round again */
    CHECK(menu_key(&m, MK_RIGHT) == MI_PAIR && m.pair == PAIR_LASSE_MAJKEN);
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

/* The signature changes with the last key bound and with every net_rev, and only as a whole:
   the one who draws by it keeps all 32 bits (scene_draw_page). */
static void test_menu_sig(void)
{
    menu_t m;
    uint32_t was;
    int k;
    memset(&m, 0, sizeof m);
    was = menu_sig(&m);
    m.keys[1][KA_COUNT - 1] = 40; /* (Return to Space is 40 to 44: far less than a bit of what was kept before) */
    CHECK(menu_sig(&m) != was);
    was = menu_sig(&m);
    m.keys[1][KA_COUNT - 1] = 44;
    CHECK(menu_sig(&m) != was);
    for (k = 0; k < 8; k++) { /* a digit typed, a message, the seconds of a search */
        was = menu_sig(&m);
        m.net_rev++;
        CHECK(menu_sig(&m) != was);
    }
}

const test_case MENU_TESTS[] = {
    { "the menu's signature follows the last key and net_rev", test_menu_sig },
    { "the records: flowers per level, the wreath, the boxes, and the easy setting kept", test_records },
    { "the title screen, Spela, the settings and the end screen", test_menu_title },
    { "the pause menu's Tangentkort", test_menu_keycard },
    { "the settings asked in the book", test_menu_book_settings },
    { "Tomten's tips name the keys chosen", test_menu_expand_keys },
    { "the keys screen: choose, swap, refuse, reset, keep", test_menu_keys },
    { "the net screen from the book: Macs found, the code typed in", test_menu_net },
    { "the menu's settings are kept between runs", test_menu_settings },
    { "the book: Tomten's questions, Vänd blad, the answers kept", test_menu_book },
    { 0, 0 }
};

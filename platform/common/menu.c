/* The title and pause menus: see menu.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu.h"
#include "strings.h"
#include "figure.h"
#include "tuning.h"

static void add(menu_t *m, int item)
{
    if (m->count < MENU_MAX_ITEMS) m->items[m->count++] = item;
}

static void settings(menu_t *m)
{
    add(m, MI_PLAYERS);
    if (m->sound >= 0) add(m, MI_SOUND);
    if (m->sound >= 0) add(m, MI_MUSIC);
    add(m, MI_HELPER);
    if (!m->net_on) add(m, MI_EASY);
    add(m, MI_JUL);
    if (m->low_detail >= 0) add(m, MI_DETAIL);
    if (m->can_fullscreen) add(m, MI_FULLSCREEN);
    add(m, MI_KEYS);
}

/* the next open bonus level that way (the regions are 1..6) */
static void next_bonus(menu_t *m, int dir)
{
    int k, r = m->bonus_region;
    for (k = 0; k < 6; k++) {
        r = (r - 1 + 6 + dir) % 6 + 1;
        if (m->bonus_open & (1 << (r - 1))) {
            m->bonus_region = r;
            return;
        }
    }
}

void menu_open(menu_t *m, int screen)
{
    /* the screens under the title and the pause menu go back to the one they came from */
    if ((screen == MENU_SETTINGS || screen == MENU_ASK_NEW || screen == MENU_HOWTO) && (m->screen == MENU_TITLE || m->screen == MENU_PAUSE))
        m->from = m->screen;
    if (screen == MENU_KEYS && m->screen != MENU_KEYS) m->keys_from = m->screen;
    m->screen = screen;
    m->count = 0;
    m->sel = 0;
    if (screen == MENU_TITLE) str_set_pair(m->pair); /* out of a game: the menu's pair again */
    switch (screen) {
    case MENU_TITLE:
        add(m, MI_PLAY);
        if (m->can_continue) add(m, MI_NEW);
        add(m, MI_PAIR);
        add(m, MI_PLAYERS);
        if (m->can_continue && m->bonus_open) {
            if (!(m->bonus_open & (1 << (m->bonus_region - 1)))) next_bonus(m, 1);
            add(m, MI_BONUS);
        }
        if (m->can_net) add(m, MI_NET);
        add(m, MI_HOWTO);
        add(m, MI_SETTINGS);
        if (m->update) add(m, MI_UPDATE);
        if (m->can_quit) add(m, MI_QUIT);
        break;
    case MENU_SETTINGS:
        settings(m);
        add(m, MI_BACK);
        break;
    case MENU_PAUSE:
        add(m, MI_RESUME);
        if (m->net_on) { /* over the network nothing may change the chase on one machine only */
            if (m->sound >= 0) add(m, MI_SOUND);
            if (m->sound >= 0) add(m, MI_MUSIC);
            add(m, MI_HELPER);
            add(m, MI_KEYS);
            add(m, MI_HOWTO);
            add(m, MI_TITLE);
            break;
        }
        if (m->in_level) {
            add(m, MI_RESTART);
            add(m, MI_REREAD);
        }
        add(m, MI_HOWTO);
        add(m, MI_SETTINGS);
        add(m, MI_TITLE);
        if (m->can_quit) add(m, MI_QUIT);
        break;
    case MENU_KEYS: {
        int i;
        for (i = 0; i < 2 * KA_COUNT; i++) add(m, MI_BIND + i);
        add(m, MI_KEY_RESET);
        add(m, MI_BACK);
        m->binding = 0;
        m->key_msg = 0;
        break;
    }
    case MENU_HOWTO:
        add(m, MI_HOWTO_NEXT);
        add(m, MI_BACK);
        break;
    case MENU_ASK_NEW:
        add(m, MI_NO);
        add(m, MI_YES);
        break;
    case MENU_NET: {
        int i;
        add(m, MI_NET_INVITE);
        add(m, MI_NET_CODE);
        add(m, MI_NET_HOST);
        for (i = 0; i < m->net_peers && i < MENU_NET_PEERS; i++) add(m, MI_NET_PEER + i);
        add(m, MI_NET_LEAVE);
        break;
    }
    default:
        break;
    }
}

static void open_at(menu_t *m, int screen, int item)
{
    int i;
    menu_open(m, screen);
    for (i = 0; i < m->count; i++)
        if (m->items[i] == item) m->sel = i;
}

/* back to the title or the pause, with the item that led away chosen */
static void go_back(menu_t *m, int item) { open_at(m, m->from ? m->from : MENU_TITLE, item); }

/* from a screen with a Tillbaka row or Esc */
static void back(menu_t *m)
{
    if (m->screen == MENU_KEYS) open_at(m, m->keys_from ? m->keys_from : MENU_SETTINGS, MI_KEYS);
    else if (m->screen == MENU_HOWTO) go_back(m, MI_HOWTO);
    else if (m->screen == MENU_SETTINGS) go_back(m, MI_SETTINGS);
    else if (m->screen == MENU_ASK_NEW) go_back(m, MI_NEW);
}

static int change(menu_t *m, int item, int dir)
{
    if (m->screen == MENU_HOWTO) { /* ← → turn the pages */
        m->howto_page = (m->howto_page + HOWTO_PAGES + dir) % HOWTO_PAGES;
        return MI_NONE;
    }
    switch (item) {
    case MI_PLAYERS: m->players = (m->players + PLAYERS_COUNT + dir) % PLAYERS_COUNT; return item;
    case MI_PAIR:
        m->pair = (m->pair + PAIR_COUNT + dir) % PAIR_COUNT;
        str_set_pair(m->pair); /* the how-to pages show the pair chosen */
        return item;
    case MI_SOUND: m->sound = !m->sound; return item;
    case MI_MUSIC: m->music = (m->music + 3 + dir) % 3; return item;
    case MI_HELPER: m->help_off = !m->help_off; return item;
    case MI_EASY: m->easy = !m->easy; return item;
    case MI_JUL: m->jul = (m->jul + 3 + dir) % 3; return item;
    case MI_DETAIL: m->low_detail = !m->low_detail; return item;
    case MI_BONUS: next_bonus(m, dir); return MI_NONE;
    default:
        if (item >= MI_BIND && item < MI_BIND + 2 * KA_COUNT) {
            /* left and right go to the same action of the other figure */
            int i = item - MI_BIND, j = (i + KA_COUNT) % (2 * KA_COUNT), k;
            for (k = 0; k < m->count; k++)
                if (m->items[k] == MI_BIND + j) m->sel = k;
        }
        return MI_NONE;
    }
}

int menu_key(menu_t *m, int key)
{
    int item;
    if (m->screen == MENU_SPLASH) { /* any key: the menu */
        menu_open(m, MENU_TITLE);
        return MI_NONE;
    }
    if (m->screen == MENU_END) { /* any key: the title screen */
        menu_open(m, MENU_SPLASH);
        return MI_NONE;
    }
    if (m->screen == MENU_CLOSED || m->count == 0) return MI_NONE;
    if (m->binding) { /* waiting for a key: only Esc, which gives up */
        if (key == MK_BACK) {
            m->binding = 0;
            m->key_msg = 0;
        }
        return MI_NONE;
    }
    item = m->items[m->sel];
    switch (key) {
    case MK_UP: m->sel = (m->sel + m->count - 1) % m->count; return MI_NONE;
    case MK_DOWN: m->sel = (m->sel + 1) % m->count; return MI_NONE;
    case MK_LEFT: return change(m, item, -1);
    case MK_RIGHT: return change(m, item, 1);
    case MK_BACK:
        if (m->screen == MENU_PAUSE) return MI_RESUME;
        if (m->screen == MENU_TITLE) menu_open(m, MENU_SPLASH);
        else if (m->screen == MENU_NET) {
            go_back(m, MI_NET);
            return MI_NET_LEAVE;
        } else back(m);
        return MI_NONE;
    case MK_OK:
        break;
    default:
        return MI_NONE;
    }
    switch (item) {
    case MI_PLAYERS:
    case MI_PAIR:
    case MI_SOUND:
    case MI_MUSIC:
    case MI_HELPER:
    case MI_EASY:
    case MI_JUL:
    case MI_DETAIL:
        return change(m, item, 1);
    case MI_KEY_RESET:
        memcpy(m->keys, m->key_defaults, sizeof m->keys);
        m->key_msg = 0;
        return MI_KEY_RESET;
    case MI_KEYS:
        menu_open(m, MENU_KEYS);
        return MI_NONE;
    case MI_SETTINGS:
        menu_open(m, MENU_SETTINGS);
        return MI_NONE;
    case MI_PLAY:
        return m->can_continue ? MI_CONTINUE : MI_NEW;
    case MI_BACK:
        back(m);
        return MI_NONE;
    case MI_HOWTO:
        m->howto_page = 0;
        menu_open(m, MENU_HOWTO);
        return MI_NONE;
    case MI_HOWTO_NEXT:
        m->howto_page = (m->howto_page + 1) % HOWTO_PAGES;
        return MI_NONE;
    case MI_NO:
        go_back(m, MI_NEW);
        return MI_NONE;
    case MI_NEW:
        if (m->can_continue) {
            menu_open(m, MENU_ASK_NEW);
            return MI_NONE;
        }
        return MI_NEW;
    case MI_YES:
        return MI_NEW;
    case MI_NET:
        m->from = MENU_TITLE;
        m->net_msg = 0;
        menu_open(m, MENU_NET);
        return MI_NET;
    case MI_NET_LEAVE:
        go_back(m, MI_NET);
        return MI_NET_LEAVE;
    default:
        if (item >= MI_BIND && item < MI_BIND + 2 * KA_COUNT) {
            m->binding = item;
            m->key_msg = STR_MENU_KEY_PRESS;
            return MI_NONE;
        }
        return item;
    }
}

static const char *key_name(const menu_t *m, int code)
{
    static char buf[8];
    if (m->key_name) return m->key_name(code);
    snprintf(buf, sizeof buf, "%d", code);
    return buf;
}

void menu_expand_keys(const menu_t *m, const char *src, char *out, int n)
{
    int k = 0;
    while (*src && k < n - 1) {
        if (src[0] == '{' && (src[1] == 'L' || src[1] == 'M') && src[2] >= '0' && src[2] < '0' + KA_COUNT && src[3] == '}') {
            const char *name = key_name(m, m->keys[src[1] == 'M'][src[2] - '0']);
            while (*name && k < n - 1) out[k++] = *name++;
            src += 4;
        } else {
            out[k++] = *src++;
        }
    }
    out[k] = 0;
}

int menu_bind(menu_t *m, int code)
{
    int i, p, a, old;
    if (!m->binding) return MI_NONE;
    if (code < 0) {
        m->key_msg = STR_MENU_KEY_TAKEN;
        return MI_NONE;
    }
    i = m->binding - MI_BIND;
    p = i / KA_COUNT;
    a = i % KA_COUNT;
    old = m->keys[p][a];
    for (i = 0; i < 2 * KA_COUNT; i++) /* a key in use swaps places with the old one */
        if (m->keys[i / KA_COUNT][i % KA_COUNT] == code) m->keys[i / KA_COUNT][i % KA_COUNT] = old;
    m->keys[p][a] = code;
    m->binding = 0;
    m->key_msg = 0;
    if (m->sel + 1 < m->count && m->items[m->sel + 1] >= MI_BIND && m->items[m->sel + 1] < MI_BIND + 2 * KA_COUNT) m->sel++;
    return MI_BIND;
}

void menu_set_default_keys(menu_t *m, const int keys[2][KA_COUNT])
{
    memcpy(m->keys, keys, sizeof m->keys);
    memcpy(m->key_defaults, keys, sizeof m->key_defaults);
}

const char *menu_label(const menu_t *m, int item)
{
    static const string_id players[PLAYERS_COUNT] = { STR_MENU_PLAYERS_TWO, STR_MENU_PLAYERS_LASSE, STR_MENU_PLAYERS_MAJKEN };
    string_id id = STR_NONE;
    switch (item) {
    case MI_CONTINUE: id = STR_MENU_CONTINUE; break;
    case MI_NEW: id = STR_MENU_NEW; break;
    case MI_PLAY: id = STR_MENU_PLAY; break;
    case MI_SETTINGS: id = STR_MENU_SETTINGS; break;
    case MI_RESUME: id = STR_MENU_RESUME; break;
    case MI_RESTART: id = STR_MENU_RESTART; break;
    case MI_REREAD: id = STR_MENU_REREAD; break;
    case MI_PLAYERS:
        if (m->players > PLAYERS_TWO && m->players < PLAYERS_COUNT && m->pair > 0 && m->pair < PAIR_COUNT) {
            /* one, as the figure in that slot of the pair */
            static char one[64];
            int32_t f = pair_figure(m->pair, m->players == PLAYERS_MAJKEN);
            snprintf(one, sizeof one, "%s%s", str_get(STR_MENU_PLAYERS_AS),
                     str_get(f == CHAR_LASSE ? STR_NAME_LASSE : f == CHAR_STINA ? STR_NAME_STINA : STR_NAME_MAJKEN));
            return one;
        }
        id = players[m->players >= 0 && m->players < PLAYERS_COUNT ? m->players : 0];
        break;
    case MI_PAIR: id = (string_id)(STR_MENU_PAIR0 + (m->pair >= 0 && m->pair < PAIR_COUNT ? m->pair : 0)); break;
    case MI_SOUND: id = m->sound ? STR_MENU_SOUND_ON : STR_MENU_SOUND_OFF; break;
    case MI_MUSIC: id = m->music == 0 ? STR_MENU_MUSIC_ALWAYS : m->music == 2 ? STR_MENU_MUSIC_OFF : STR_MENU_MUSIC_SOMETIMES; break;
    case MI_HELPER: id = m->help_off ? STR_MENU_HELPER_OFF : STR_MENU_HELPER_ON; break;
    case MI_EASY: id = m->easy ? STR_MENU_EASY_ON : STR_MENU_EASY_OFF; break;
    case MI_JUL: id = m->jul == JUL_ON ? STR_MENU_JUL_ON : m->jul == JUL_OFF ? STR_MENU_JUL_OFF : STR_MENU_JUL_AUTO; break;
    case MI_DETAIL: id = m->low_detail ? STR_MENU_DETAIL_LOW : STR_MENU_DETAIL_FULL; break;
    case MI_FULLSCREEN: id = STR_MENU_FULLSCREEN; break;
    case MI_KEYS: id = STR_MENU_KEYS; break;
    case MI_TITLE: id = STR_MENU_TITLE; break;
    case MI_QUIT: id = STR_MENU_QUIT; break;
    case MI_YES: id = STR_MENU_YES; break;
    case MI_NO: id = STR_MENU_NO; break;
    case MI_BACK: id = STR_MENU_BACK; break;
    case MI_NET: id = STR_MENU_NET; break;
    case MI_NET_HOST: id = STR_MENU_NET_HOST; break;
    case MI_NET_LEAVE: id = STR_MENU_BACK; break;
    case MI_KEY_RESET: id = STR_MENU_KEY_RESET; break;
    case MI_HOWTO: id = STR_MENU_HOWTO; break;
    case MI_HOWTO_NEXT: id = STR_MENU_HOWTO_NEXT; break;
    case MI_BONUS: {
        /* the bonus levels' names, by region (the title of their story page) */
        static const string_id names[6] = { STR_STORY_BONUS_TRADGARDEN_TITLE, STR_STORY_BONUS_SKOGEN_TITLE, STR_STORY_BONUS_TJARNEN_TITLE,
                                            STR_STORY_BONUS_MYREN_TITLE, STR_STORY_BONUS_BERGET_TITLE, STR_STORY_BONUS_KULLEN_TITLE };
        static char bonus[80];
        int r = m->bonus_region >= 1 && m->bonus_region <= 6 ? m->bonus_region : 1, k, open = 0;
        for (k = 0; k < 6; k++) open += (m->bonus_open >> k) & 1;
        /* and how many are open: the others wait for five kinds of flowers in their region */
        snprintf(bonus, sizeof bonus, "%s%s (%d/6)", str_get(STR_MENU_BONUS), str_get(names[r - 1]), open);
        return bonus;
    }
    case MI_UPDATE: {
        static char buf[64];
        if (m->update == MENU_UPDATE_FETCHING) {
            snprintf(buf, sizeof buf, "%s%d %%", str_get(STR_UPDATE_FETCHING), m->update_pct);
            return buf;
        }
        id = m->update == MENU_UPDATE_DONE ? STR_UPDATE_DONE : m->update == MENU_UPDATE_FAILED ? STR_UPDATE_FAILED : STR_UPDATE_AVAILABLE;
        break;
    }
    case MI_NET_INVITE:
        if (m->net_invite[0]) { /* the code to give the other one */
            static char buf[80];
            char room[40];
            str_room_name(atoi(m->net_invite), room, (int)sizeof room);
            snprintf(buf, sizeof buf, "%s%s (%s)", str_get(STR_NET_CODE), m->net_invite, room);
            return buf;
        }
        return str_get(STR_NET_INVITE);
    case MI_NET_CODE: {
        static char buf[48];
        int chosen = m->count && m->items[m->sel] == MI_NET_CODE;
        snprintf(buf, sizeof buf, "%s%s%s", str_get(STR_NET_JOIN), m->net_code, chosen ? "_" : "");
        return buf;
    }
    default:
        if (item >= MI_NET_PEER && item < MI_NET_PEER + MENU_NET_PEERS) {
            static char buf[64];
            snprintf(buf, sizeof buf, "%s%s", str_get(STR_MENU_NET_WITH), m->net_peer[item - MI_NET_PEER]);
            return buf;
        }
        if (item >= MI_BIND && item < MI_BIND + 2 * KA_COUNT) {
            /* "Hoppa: W"; the keys screen shows whose column it is */
            static char buf[64];
            int i = item - MI_BIND;
            snprintf(buf, sizeof buf, "%s: %s", str_get((string_id)(STR_KEY_LEFT + i % KA_COUNT)),
                     m->binding == item ? "_" : key_name(m, m->keys[i / KA_COUNT][i % KA_COUNT]));
            return buf;
        }
        break;
    }
    if (item == MI_TITLE && m->net_on) id = STR_MENU_NET_TITLE; /* nothing is saved */
    return str_get(id);
}

int menu_type(menu_t *m, int ch)
{
    size_t n = strlen(m->net_code);
    /* the code to join with: four digits */
    if (m->screen != MENU_NET || !m->count || m->items[m->sel] != MI_NET_CODE) return 0;
    if (ch == 8 || ch == 127) {
        if (n) m->net_code[n - 1] = 0;
    } else if (ch >= '0' && ch <= '9' && n < 4) {
        m->net_code[n] = (char)ch;
        m->net_code[n + 1] = 0;
    } else {
        return 0;
    }
    m->net_rev++;
    return 1;
}

void menu_net_refresh(menu_t *m)
{
    int item = m->count ? m->items[m->sel] : MI_NONE, i;
    if (m->screen != MENU_NET) return;
    menu_open(m, MENU_NET);
    for (i = 0; i < m->count; i++)
        if (m->items[i] == item) m->sel = i;
    m->net_rev++;
}

void menu_title_refresh(menu_t *m)
{
    int item = m->count ? m->items[m->sel] : MI_NONE, i;
    if (m->screen == MENU_TITLE) {
        menu_open(m, MENU_TITLE);
        for (i = 0; i < m->count; i++)
            if (m->items[i] == item) m->sel = i;
    }
    m->net_rev++;
}

uint32_t menu_sig(const menu_t *m)
{
    uint32_t k = (uint32_t)m->binding * 31u + (uint32_t)m->key_msg * 7u + (uint32_t)m->howto_page * 1009u +
                 (uint32_t)m->bonus_region * 40503u + (uint32_t)m->pair * 7919u;
    int i;
    for (i = 0; i < 2 * KA_COUNT; i++) k = k * 2654435761u + (uint32_t)m->keys[i / KA_COUNT][i % KA_COUNT];
    return ((uint32_t)m->screen | (uint32_t)m->sel << 4 | (uint32_t)m->count << 9 | (uint32_t)m->players << 14 |
            (uint32_t)(m->sound + 1 + 3 * m->music + 9 * m->help_off) << 16 | (uint32_t)(m->low_detail + 1) << 18 | (uint32_t)m->can_continue << 20 |
            ((uint32_t)m->in_level << 21 ^ m->net_rev << 22)) ^ (k << 23 | k >> 9);
}

#define SETTINGS_VERSION 2
#define UNSET 0xFF

void menu_settings_pack(const menu_t *m, int detail_chosen, uint8_t b[MENU_SETTINGS_BYTES])
{
    int i;
    b[0] = 'M';
    b[1] = 'S';
    b[2] = 'N';
    b[3] = 'V';
    b[4] = SETTINGS_VERSION;
    b[5] = (uint8_t)m->players;
    b[6] = m->sound >= 0 ? (uint8_t)m->sound : UNSET;
    b[7] = m->low_detail >= 0 && detail_chosen ? (uint8_t)m->low_detail : UNSET;
    b[8] = (uint8_t)(m->music + 1); /* (0: saved before there was a choice) */
    b[9] = (uint8_t)m->help_off; /* (0 in older settings: on) */
    for (i = 0; i < 2 * KA_COUNT; i++) {
        int code = m->keys[i / KA_COUNT][i % KA_COUNT];
        b[10 + 2 * i] = (uint8_t)(code >> 8);
        b[11 + 2 * i] = (uint8_t)code;
    }
    for (i = 10 + 4 * KA_COUNT; i < MENU_SETTINGS_BYTES; i++) b[i] = 0;
    b[10 + 4 * KA_COUNT] = (uint8_t)m->easy; /* (0 in older settings: off) */
    b[11 + 4 * KA_COUNT] = (uint8_t)m->jul; /* (0 in older settings: by the date) */
    b[MENU_SETTINGS_V2_BYTES] = (uint8_t)m->pair; /* (not in older settings: Lasse and Majken) */
}

int menu_settings_unpack(menu_t *m, const uint8_t *b, int n)
{
    int version, i, j;
    if (n < MENU_SETTINGS_V1_BYTES || b[0] != 'M' || b[1] != 'S' || b[2] != 'N' || b[3] != 'V') return -1;
    version = b[4];
    if (version < 1 || version > SETTINGS_VERSION || (version >= 2 && n < MENU_SETTINGS_V2_BYTES)) return -1;
    if (b[5] < PLAYERS_COUNT) m->players = b[5];
    if (b[6] <= 1 && m->sound >= 0) m->sound = b[6];
    if (b[8] >= 1 && b[8] <= 3) m->music = b[8] - 1;
    m->help_off = b[9] == 1;
    m->easy = n >= MENU_SETTINGS_V2_BYTES && version >= 2 && b[10 + 4 * KA_COUNT] == 1;
    m->jul = n >= MENU_SETTINGS_V2_BYTES && version >= 2 && b[11 + 4 * KA_COUNT] <= JUL_OFF ? b[11 + 4 * KA_COUNT] : JUL_AUTO;
    m->pair = n >= MENU_SETTINGS_BYTES && version >= 2 && b[MENU_SETTINGS_V2_BYTES] < PAIR_COUNT ? b[MENU_SETTINGS_V2_BYTES] : PAIR_LASSE_MAJKEN;
    str_set_pair(m->pair);
    if (version >= 2) {
        int keys[2 * KA_COUNT], ok = 1;
        for (i = 0; i < 2 * KA_COUNT; i++) {
            keys[i] = b[10 + 2 * i] << 8 | b[11 + 2 * i];
            for (j = 0; j < i; j++)
                if (keys[j] == keys[i]) ok = 0; /* a key doing two things: keep the defaults */
        }
        if (ok)
            for (i = 0; i < 2 * KA_COUNT; i++) m->keys[i / KA_COUNT][i % KA_COUNT] = keys[i];
    }
    if (b[7] <= 1 && m->low_detail >= 0) {
        m->low_detail = b[7];
        return 1;
    }
    return 0;
}

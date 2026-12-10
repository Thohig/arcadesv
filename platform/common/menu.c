/* The title and pause menus: see menu.h. */
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "strings.h"

static void add(menu_t *m, int item)
{
    if (m->count < MENU_MAX_ITEMS) m->items[m->count++] = item;
}

static void settings(menu_t *m)
{
    add(m, MI_PLAYERS);
    if (m->sound >= 0) add(m, MI_SOUND);
    if (m->low_detail >= 0) add(m, MI_DETAIL);
    if (m->can_fullscreen) add(m, MI_FULLSCREEN);
    add(m, MI_KEYS);
}

void menu_open(menu_t *m, int screen)
{
    if (screen == MENU_KEYS || screen == MENU_ASK_NEW) {
        if (m->screen != MENU_KEYS && m->screen != MENU_ASK_NEW) m->from = m->screen;
    }
    m->screen = screen;
    m->count = 0;
    m->sel = 0;
    switch (screen) {
    case MENU_TITLE:
        if (m->can_continue) add(m, MI_CONTINUE);
        add(m, MI_NEW);
        if (m->can_net) add(m, MI_NET);
        settings(m);
        if (m->can_quit) add(m, MI_QUIT);
        break;
    case MENU_PAUSE:
        add(m, MI_RESUME);
        if (m->net_on) { /* over the network nothing may change the chase on one machine only */
            if (m->sound >= 0) add(m, MI_SOUND);
            add(m, MI_KEYS);
            add(m, MI_TITLE);
            break;
        }
        if (m->in_level) {
            add(m, MI_RESTART);
            add(m, MI_REREAD);
        }
        settings(m);
        add(m, MI_TITLE);
        if (m->can_quit) add(m, MI_QUIT);
        break;
    case MENU_KEYS:
        add(m, MI_BACK);
        break;
    case MENU_ASK_NEW:
        add(m, MI_NO);
        add(m, MI_YES);
        break;
    case MENU_NET: {
        int i;
        add(m, MI_NET_HOST);
        for (i = 0; i < m->net_peers && i < MENU_NET_PEERS; i++) add(m, MI_NET_PEER + i);
        add(m, MI_NET_RELAY);
        add(m, MI_NET_LEAVE);
        break;
    }
    default:
        break;
    }
}

/* back to the title or the pause, with the item that led away chosen */
static void go_back(menu_t *m, int item)
{
    int i;
    menu_open(m, m->from ? m->from : MENU_TITLE);
    for (i = 0; i < m->count; i++)
        if (m->items[i] == item) m->sel = i;
}

static int change(menu_t *m, int item, int dir)
{
    switch (item) {
    case MI_PLAYERS: m->players = (m->players + PLAYERS_COUNT + dir) % PLAYERS_COUNT; return item;
    case MI_SOUND: m->sound = !m->sound; return item;
    case MI_DETAIL: m->low_detail = !m->low_detail; return item;
    default: return MI_NONE;
    }
}

int menu_key(menu_t *m, int key)
{
    int item;
    if (m->screen == MENU_CLOSED || m->count == 0) return MI_NONE;
    item = m->items[m->sel];
    switch (key) {
    case MK_UP: m->sel = (m->sel + m->count - 1) % m->count; return MI_NONE;
    case MK_DOWN: m->sel = (m->sel + 1) % m->count; return MI_NONE;
    case MK_LEFT: return change(m, item, -1);
    case MK_RIGHT: return change(m, item, 1);
    case MK_BACK:
        if (m->screen == MENU_KEYS) go_back(m, MI_KEYS);
        else if (m->screen == MENU_ASK_NEW) go_back(m, MI_NEW);
        else if (m->screen == MENU_PAUSE) return MI_RESUME;
        else if (m->screen == MENU_NET) {
            go_back(m, MI_NET);
            return MI_NET_LEAVE;
        }
        return MI_NONE;
    case MK_OK:
        break;
    default:
        return MI_NONE;
    }
    switch (item) {
    case MI_PLAYERS:
    case MI_SOUND:
    case MI_DETAIL:
        return change(m, item, 1);
    case MI_KEYS:
        menu_open(m, MENU_KEYS);
        return MI_NONE;
    case MI_BACK:
        go_back(m, MI_KEYS);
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
        return item;
    }
}

const char *menu_label(const menu_t *m, int item)
{
    static const string_id players[PLAYERS_COUNT] = { STR_MENU_PLAYERS_TWO, STR_MENU_PLAYERS_LASSE, STR_MENU_PLAYERS_MAJKEN };
    string_id id = STR_NONE;
    switch (item) {
    case MI_CONTINUE: id = STR_MENU_CONTINUE; break;
    case MI_NEW: id = STR_MENU_NEW; break;
    case MI_RESUME: id = STR_MENU_RESUME; break;
    case MI_RESTART: id = STR_MENU_RESTART; break;
    case MI_REREAD: id = STR_MENU_REREAD; break;
    case MI_PLAYERS: id = players[m->players >= 0 && m->players < PLAYERS_COUNT ? m->players : 0]; break;
    case MI_SOUND: id = m->sound ? STR_MENU_SOUND_ON : STR_MENU_SOUND_OFF; break;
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
    case MI_NET_RELAY: {
        static char buf[64];
        int chosen = m->count && m->items[m->sel] == MI_NET_RELAY;
        snprintf(buf, sizeof buf, "%s%s%s", str_get(STR_MENU_NET_RELAY), m->net_relay, chosen ? "_" : "");
        return buf;
    }
    default:
        if (item >= MI_NET_PEER && item < MI_NET_PEER + MENU_NET_PEERS) {
            static char buf[64];
            snprintf(buf, sizeof buf, "%s%s", str_get(STR_MENU_NET_WITH), m->net_peer[item - MI_NET_PEER]);
            return buf;
        }
        break;
    }
    if (item == MI_TITLE && m->net_on) id = STR_MENU_NET_TITLE; /* nothing is saved */
    return str_get(id);
}

int menu_type(menu_t *m, int ch)
{
    size_t n = strlen(m->net_relay);
    if (m->screen != MENU_NET || !m->count || m->items[m->sel] != MI_NET_RELAY) return 0;
    if (ch == 8 || ch == 127) {
        if (n) m->net_relay[n - 1] = 0;
    } else if (((ch >= '0' && ch <= '9') || ch == '.' || ch == ':') && n < MENU_RELAY_MAX) {
        m->net_relay[n] = (char)ch;
        m->net_relay[n + 1] = 0;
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

uint32_t menu_sig(const menu_t *m)
{
    return (uint32_t)m->screen | (uint32_t)m->sel << 4 | (uint32_t)m->count << 8 | (uint32_t)m->players << 12 |
           (uint32_t)(m->sound + 1) << 14 | (uint32_t)(m->low_detail + 1) << 16 | (uint32_t)m->can_continue << 18 |
           ((uint32_t)m->in_level << 19 ^ m->net_rev << 20);
}

#define SETTINGS_VERSION 1
#define UNSET 0xFF

void menu_settings_pack(const menu_t *m, int detail_chosen, uint8_t b[MENU_SETTINGS_BYTES])
{
    b[0] = 'M';
    b[1] = 'S';
    b[2] = 'N';
    b[3] = 'V';
    b[4] = SETTINGS_VERSION;
    b[5] = (uint8_t)m->players;
    b[6] = m->sound >= 0 ? (uint8_t)m->sound : UNSET;
    b[7] = m->low_detail >= 0 && detail_chosen ? (uint8_t)m->low_detail : UNSET;
}

int menu_settings_unpack(menu_t *m, const uint8_t b[MENU_SETTINGS_BYTES])
{
    if (b[0] != 'M' || b[1] != 'S' || b[2] != 'N' || b[3] != 'V' || b[4] != SETTINGS_VERSION) return -1;
    if (b[5] < PLAYERS_COUNT) m->players = b[5];
    if (b[6] <= 1 && m->sound >= 0) m->sound = b[6];
    if (b[7] <= 1 && m->low_detail >= 0) {
        m->low_detail = b[7];
        return 1;
    }
    return 0;
}

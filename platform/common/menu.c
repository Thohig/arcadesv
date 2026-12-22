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

static void sound_rows(menu_t *m)
{
    if (m->sound >= 0) add(m, MI_SOUND);
    if (m->sound >= 0) add(m, MI_MUSIC);
}

/* the ways the friend can be found here: the shell's, or at least a code given */
static int friend_ok(const menu_t *m, int f) { return f >= 0 && f < BOOK_FRIENDS && (m->book_friends ? (m->book_friends >> f) & 1 : f == BOOK_FRIEND_INVITE); }

/* the answers kept from last time, made to fit what can be chosen now */
static void book_fit(menu_t *m)
{
    int r;
    if (m->pair < 0 || m->pair > PAIR_ALL) m->pair = 0;
    if (m->book_how < 0 || m->book_how >= BOOK_HOWS || m->book_how == BOOK_HOW_TV || (m->book_how == BOOK_HOW_NET && !m->can_net))
        m->book_how = BOOK_HOW_TWO;
    if (m->book_me != 1) m->book_me = 0;
    if (!friend_ok(m, m->book_friend)) {
        int f;
        for (f = 0; f < BOOK_FRIENDS && !friend_ok(m, f); f++) {}
        m->book_friend = f < BOOK_FRIENDS ? f : BOOK_FRIEND_INVITE;
    }
    r = m->book_start - 1;
    if (!m->can_continue || m->book_start < 0 || (r >= 1 && (r > 6 || !(m->bonus_open & (1 << (r - 1)))))) m->book_start = BOOK_START_GO;
    if (m->jul != JUL_OFF) m->jul = JUL_AUTO; /* (the book has only these two) */
}

void menu_open(menu_t *m, int screen)
{
    /* the screens under the title and the pause menu go back to the one they came from */
    if (screen == MENU_ASK_NEW && (m->screen == MENU_TITLE || m->screen == MENU_PAUSE || m->screen == MENU_BOOK))
        m->from = m->screen;
    if (screen == MENU_KEYS && m->screen != MENU_KEYS) m->keys_from = m->screen;
    m->screen = screen;
    m->count = 0;
    m->sel = 0;
    if (screen == MENU_TITLE) str_set_pair(m->pair); /* out of a game: the menu's pair again */
    switch (screen) {
    case MENU_TITLE:
        add(m, MI_PLAY);
        sound_rows(m);
        if (m->update) add(m, MI_UPDATE);
        if (m->can_quit) add(m, MI_QUIT);
        break;
    case MENU_PAUSE:
        add(m, MI_RESUME);
        if (m->net_on) { /* over the network nothing may change the chase on one machine only */
            sound_rows(m);
            add(m, MI_HELPER);
            add(m, MI_KEYS);
            add(m, MI_TITLE);
            break;
        }
        if (m->in_level) {
            add(m, MI_RESTART);
            add(m, MI_REREAD);
        }
        add(m, MI_KEYS);
        sound_rows(m);
        add(m, MI_HELPER);
        add(m, MI_TITLE);
        if (m->can_quit) add(m, MI_QUIT);
        break;
    case MENU_BOOK:
        book_fit(m);
        str_set_pair(m->pair); /* the pair's names in the story */
        if (m->jul_season) add(m, MI_JUL); /* the story's first words */
        if (m->can_continue && m->book_how != BOOK_HOW_NET) add(m, MI_BOOK_SAVED);
        add(m, MI_PAIR);
        add(m, MI_BOOK_HOW);
        if (m->book_how == BOOK_HOW_ONE || m->book_how == BOOK_HOW_NET) add(m, MI_BOOK_ME);
        if (m->book_how == BOOK_HOW_NET) add(m, MI_BOOK_FRIEND);
        else add(m, MI_EASY);
        add(m, MI_HELPER);
        add(m, MI_KEYS); /* beside Vänd blad */
        add(m, MI_BOOK_TURN);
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
    case MENU_ASK_NEW:
        add(m, MI_NO);
        add(m, MI_YES);
        break;
    case MENU_NET: {
        int i;
        if (m->net_list_ok) add(m, MI_NET_QUICK);
        add(m, MI_NET_INVITE);
        if (m->net_list_ok) add(m, MI_NET_OPEN);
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

/* back to the title, the pause or the book, with the item that led away chosen (in the book: Vänd blad) */
static void go_back(menu_t *m, int item)
{
    int to = m->from ? m->from : MENU_TITLE;
    open_at(m, to, to == MENU_BOOK ? MI_BOOK_TURN : item);
}

/* from a screen with a Tillbaka row or Esc */
static void back(menu_t *m)
{
    if (m->screen == MENU_KEYS) open_at(m, m->keys_from ? m->keys_from : MENU_PAUSE, MI_KEYS);
    else if (m->screen == MENU_ASK_NEW) go_back(m, MI_NEW);
}

/* the book's row of `item` as a bit of book_asked */
static int book_bit(int item)
{
    return item >= MI_PAIR && item <= MI_BOOK_FRIEND ? 1 << (item - MI_PAIR) : item == MI_EASY ? 1 << 8 : item == MI_HELPER ? 1 << 9 : 0;
}

/* the next answer of the saved chase: go on, start over, then the open bonus levels */
static void next_start(menu_t *m, int dir)
{
    int k;
    for (k = 0; k < 8; k++) {
        int r;
        m->book_start = (m->book_start + 8 + dir) % 8;
        r = m->book_start - 1;
        if (m->book_start <= BOOK_START_NEW || (m->bonus_open & (1 << (r - 1)))) return;
    }
}

/* how many play: two, one, then over the network where the shell can */
static void next_how(menu_t *m, int dir)
{
    int n = m->can_net ? 3 : 2;
    m->book_how = (m->book_how + n + dir) % n;
}

static void next_friend(menu_t *m, int dir)
{
    int k;
    for (k = 0; k < BOOK_FRIENDS; k++) {
        m->book_friend = (m->book_friend + BOOK_FRIENDS + dir) % BOOK_FRIENDS;
        if (friend_ok(m, m->book_friend)) return;
    }
}

/* the book again, its rows maybe changed, with `item` still chosen */
static void book_again(menu_t *m, int item) { open_at(m, MENU_BOOK, item); }

static int change(menu_t *m, int item, int dir)
{
    if (m->screen == MENU_BOOK) {
        m->book_asked |= book_bit(item);
        switch (item) {
        case MI_BOOK_SAVED: next_start(m, dir); return MI_NONE;
        case MI_BOOK_HOW: next_how(m, dir); book_again(m, item); return MI_NONE;
        case MI_BOOK_ME: m->book_me = !m->book_me; return MI_NONE;
        case MI_BOOK_FRIEND: next_friend(m, dir); return MI_NONE;
        case MI_JUL: m->jul = m->jul == JUL_OFF ? JUL_AUTO : JUL_OFF; return item;
        case MI_KEYS: /* Tangentkort and Vänd blad stand side by side */
        case MI_BOOK_TURN: {
            int k;
            for (k = 0; k < m->count; k++)
                if (m->items[k] == (item == MI_KEYS ? MI_BOOK_TURN : MI_KEYS)) m->sel = k;
            return MI_NONE;
        }
        default: break;
        }
    }
    switch (item) {
    case MI_PLAYERS: m->players = (m->players + PLAYERS_COUNT + dir) % PLAYERS_COUNT; return item;
    case MI_PAIR:
        m->pair = (m->pair + PAIR_ALL + 1 + dir) % (PAIR_ALL + 1); /* the pairs, then the trio */
        str_set_pair(m->pair); /* the how-to pages show the pair chosen */
        if (m->screen == MENU_BOOK) book_again(m, item);
        return item;
    case MI_SOUND: m->sound = !m->sound; return item;
    case MI_MUSIC: m->music = (m->music + 3 + dir) % 3; return item;
    case MI_HELPER: m->help_off = !m->help_off; return item;
    case MI_EASY: { /* lite pirriga, modiga som bergtroll, modigast i hela socknen */
        static const int ORDER[3] = { 1, 0, 2 };
        int k = m->easy == 1 ? 0 : m->easy == 2 ? 2 : 1;
        m->easy = ORDER[(k + 3 + (dir < 0 ? -1 : 1)) % 3];
        return item;
    }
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

/* Vänd blad: the answers become the settings, and the chase begins (or the net screen opens) */
static int book_turn(menu_t *m)
{
    m->book_known = 1;
    m->players = m->book_how == BOOK_HOW_ONE || m->book_how == BOOK_HOW_NET ? PLAYERS_LASSE + m->book_me : PLAYERS_TWO;
    if (m->book_how == BOOK_HOW_NET) {
        int at = m->book_friend == BOOK_FRIEND_CODE ? MI_NET_CODE : m->book_friend == BOOK_FRIEND_NEAR ? MI_NET_HOST : MI_NET_INVITE;
        m->net_then = m->book_friend == BOOK_FRIEND_INVITE ? MI_NET_INVITE : 0;
        m->net_msg = 0;
        m->from = MENU_BOOK;
        open_at(m, MENU_NET, at);
        return MI_NET;
    }
    if (m->can_continue && m->book_start == BOOK_START_NEW) {
        menu_open(m, MENU_ASK_NEW); /* (from the book) */
        return MI_NONE;
    }
    if (m->can_continue && m->book_start > BOOK_START_NEW) {
        m->bonus_region = m->book_start - 1;
        return MI_BONUS;
    }
    return m->can_continue ? MI_CONTINUE : MI_NEW;
}

/* OK on a row of the book: the first time, on to the next row not yet answered; then Vänd blad */
static int book_ok(menu_t *m, int item)
{
    int k;
    if (item == MI_KEYS) {
        menu_open(m, MENU_KEYS); /* (and back to the book) */
        return MI_NONE;
    }
    m->book_asked |= book_bit(item);
    if (item != MI_BOOK_TURN && !m->book_known)
        for (k = 0; k < m->count; k++)
            if (book_bit(m->items[k]) && !(m->book_asked & book_bit(m->items[k]))) {
                m->sel = k;
                return MI_NONE;
            }
    return book_turn(m);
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
        else if (m->screen == MENU_BOOK) open_at(m, MENU_TITLE, MI_PLAY);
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
    if (m->screen == MENU_BOOK) return book_ok(m, item);
    switch (item) {
    case MI_PLAYERS:
    case MI_PAIR:
    case MI_SOUND:
    case MI_MUSIC:
    case MI_HELPER:
    case MI_EASY:
        return change(m, item, 1);
    case MI_KEY_RESET:
        memcpy(m->keys, m->key_defaults, sizeof m->keys);
        m->key_msg = 0;
        return MI_KEY_RESET;
    case MI_KEYS:
        menu_open(m, MENU_KEYS);
        return MI_NONE;
    case MI_PLAY:
        m->book_asked = 0;
        m->from = MENU_TITLE;
        menu_open(m, MENU_BOOK);
        return MI_NONE;
    case MI_BACK:
        back(m);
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
    case MI_NET_INVITE:
    case MI_NET_HOST:
    case MI_NET_QUICK:
    case MI_NET_OPEN:
        m->net_then = 0;
        return item;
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
    case MI_RESUME: id = STR_MENU_RESUME; break;
    case MI_RESTART: id = m->restart_costs ? STR_MENU_RESTART_MATCH : STR_MENU_RESTART; break;
    case MI_REREAD: id = m->restart_costs ? STR_MENU_REREAD_MATCH : STR_MENU_REREAD; break;
    case MI_PLAYERS:
        id = players[m->players >= 0 && m->players < PLAYERS_COUNT ? m->players : 0];
        break;
    case MI_PAIR: id = m->pair == PAIR_ALL ? STR_BOOK_PAIR_ALL : (string_id)(STR_BOOK_PAIR0 + (m->pair >= 0 && m->pair < PAIR_COUNT ? m->pair : 0)); break;
    case MI_BOOK_SAVED:
        id = m->book_start == BOOK_START_GO ? STR_BOOK_SAVED_GO : m->book_start == BOOK_START_NEW || m->book_start > 7 ? STR_BOOK_SAVED_NEW
           : (string_id)(STR_BOOK_SAVED_BONUS1 + m->book_start - 2);
        break;
    case MI_BOOK_HOW: id = (string_id)(STR_BOOK_HOW_TWO + (m->book_how >= 0 && m->book_how < BOOK_HOWS ? m->book_how : 0)); break;
    case MI_BOOK_ME: {
        int32_t f = pair_figure(m->pair >= 0 && m->pair <= PAIR_ALL ? m->pair : 0, m->book_me == 1); /* (the trio: Lasse or Majken; the computer plays Stina) */
        static char me[48];
        snprintf(me, sizeof me, "%s.", str_get(f == CHAR_LASSE ? STR_NAME_LASSE : f == CHAR_STINA ? STR_NAME_STINA : STR_NAME_MAJKEN));
        if (!m->book_known && !(m->book_asked & book_bit(item))) return str_get(STR_BOOK_BLANK);
        return me;
    }
    case MI_BOOK_FRIEND: id = (string_id)(STR_BOOK_FRIEND_INVITE + (m->book_friend >= 0 && m->book_friend < BOOK_FRIENDS ? m->book_friend : 0)); break;
    case MI_BOOK_TURN: id = STR_BOOK_TURN; break;
    case MI_SOUND: id = m->sound ? STR_MENU_SOUND_ON : STR_MENU_SOUND_OFF; break;
    case MI_MUSIC: id = m->music == 0 ? STR_MENU_MUSIC_ALWAYS : m->music == 2 ? STR_MENU_MUSIC_OFF : STR_MENU_MUSIC_SOMETIMES; break;
    case MI_HELPER:
        if (m->screen == MENU_BOOK) id = m->help_off ? STR_BOOK_HELPER_OFF : STR_BOOK_HELPER_ON;
        else id = m->help_off ? STR_MENU_HELPER_OFF : STR_MENU_HELPER_ON;
        break;
    case MI_EASY:
        if (m->screen == MENU_BOOK) id = m->easy == 2 ? STR_BOOK_EASY_BRAVE : m->easy ? STR_BOOK_EASY_ON : STR_BOOK_EASY_OFF;
        else id = m->easy == 2 ? STR_MENU_BRAVE_ON : m->easy ? STR_MENU_EASY_ON : STR_MENU_EASY_OFF;
        break;
    case MI_JUL: id = m->jul == JUL_OFF ? STR_BOOK_JUL_OFF : STR_BOOK_JUL_ON; break;
    case MI_KEYS: id = STR_MENU_KEYCARD; break;
    case MI_TITLE: id = STR_MENU_TITLE; break;
    case MI_QUIT: id = STR_MENU_QUIT; break;
    case MI_YES: id = STR_MENU_YES; break;
    case MI_NO: id = STR_MENU_NO; break;
    case MI_BACK: id = STR_MENU_BACK; break;
    case MI_NET: id = STR_MENU_NET; break;
    case MI_NET_HOST: id = STR_MENU_NET_HOST; break;
    case MI_NET_LEAVE: id = STR_MENU_BACK; break;
    case MI_KEY_RESET: id = STR_MENU_KEY_RESET; break;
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
        return str_get(m->net_list_ok ? STR_NET_INVITE_CODE : STR_NET_INVITE);
    case MI_NET_QUICK:
        if (m->net_seeking) { /* "Söker en medspelare … 0:42" */
            static char buf[64];
            int t = m->net_seeking - 1;
            snprintf(buf, sizeof buf, "%s%d:%02d", str_get(STR_NET_SEEKING), t / 60, t % 60);
            return buf;
        }
        return str_get(STR_NET_QUICK);
    case MI_NET_OPEN:
        if (m->net_seen[0] && !m->net_seeking) {
            static char buf[96];
            snprintf(buf, sizeof buf, "%s%s", str_get(STR_NET_SEEN_AS), m->net_seen);
            return buf;
        }
        return str_get(STR_NET_INVITE_OPEN);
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
    /* the first time, a row of the book is blank until it is answered */
    if (m->screen == MENU_BOOK && !m->book_known && book_bit(item) && !(m->book_asked & book_bit(item))) id = STR_BOOK_BLANK;
    return str_get(id);
}

void menu_book_pre(const menu_t *m, int item, char *pre, int n)
{
    string_id id = item == MI_BOOK_SAVED ? STR_BOOK_SAVED_PRE : item == MI_PAIR ? STR_BOOK_PAIR_PRE : item == MI_BOOK_HOW ? STR_BOOK_HOW_PRE
                 : item == MI_BOOK_ME ? STR_BOOK_ME_PRE : item == MI_BOOK_FRIEND ? STR_BOOK_FRIEND_PRE : item == MI_EASY ? STR_BOOK_EASY_PRE
                 : item == MI_JUL ? STR_BOOK_JUL_PRE : item == MI_HELPER ? STR_BOOK_HELPER_PRE : STR_NONE;
    if (n <= 0) return;
    if (item == MI_BOOK_SAVED) { /* and where they fell asleep */
        int r = m->saved_region >= 1 && m->saved_region <= 6 ? m->saved_region : 1;
        snprintf(pre, (size_t)n, "%s%s", str_get(id), str_get((string_id)(STR_BOOK_WHERE1 + r - 1)));
        return;
    }
    snprintf(pre, (size_t)n, "%s", id == STR_NONE ? "" : str_get(id));
}

int menu_book_ask(const menu_t *m, int item)
{
    (void)m;
    switch (item) {
    case MI_BOOK_SAVED: return STR_BOOK_ASK_SAVED;
    case MI_PAIR: return STR_BOOK_ASK_PAIR;
    case MI_BOOK_HOW: return STR_BOOK_ASK_HOW;
    case MI_BOOK_ME: return STR_BOOK_ASK_ME;
    case MI_BOOK_FRIEND: return STR_BOOK_ASK_FRIEND;
    case MI_EASY: return STR_BOOK_ASK_EASY;
    case MI_JUL: return STR_BOOK_ASK_JUL;
    case MI_HELPER: return STR_BOOK_ASK_HELPER;
    case MI_KEYS: return STR_BOOK_ASK_KEYS;
    default: return STR_BOOK_ASK_TURN;
    }
}

int menu_book_post(const menu_t *m, int item)
{
    (void)m;
    return item == MI_JUL ? STR_BOOK_JUL_POST : STR_NONE;
}

int menu_book_keys(const menu_t *m)
{
    if (m->can_fullscreen) return m->sound >= 0 ? STR_BOOK_KEYS_FM : STR_BOOK_KEYS_F;
    return m->sound >= 0 ? STR_BOOK_KEYS_M : STR_NONE;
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

typedef char net_peers_fit[MI_BIND - MI_NET_PEER >= MENU_NET_PEERS ? 1 : -1]; /* (menu.h) */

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
    uint32_t k = (uint32_t)m->binding * 31u + (uint32_t)m->key_msg * 7u + (uint32_t)m->easy * 1009u +
                 (uint32_t)m->bonus_region * 40503u + (uint32_t)m->pair * 7919u + (uint32_t)m->book_how * 104729u +
                 (uint32_t)m->book_me * 15485863u + (uint32_t)m->book_friend * 3571u + (uint32_t)m->book_start * 524287u +
                 (uint32_t)m->book_asked * 2147483647u + (uint32_t)m->book_known * 86028121u +
                 (uint32_t)m->jul * 433494437u + (uint32_t)m->restart_costs * 2750159u;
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
    b[MENU_SETTINGS_PAIR_BYTES] = (uint8_t)m->book_how; /* (not in older settings: from players) */
    b[MENU_SETTINGS_PAIR_BYTES + 1] = (uint8_t)m->book_me;
    b[MENU_SETTINGS_PAIR_BYTES + 2] = (uint8_t)m->book_friend;
    b[MENU_SETTINGS_PAIR_BYTES + 3] = (uint8_t)m->book_known;
    b[MENU_SETTINGS_BOOK_BYTES] = (uint8_t)(m->fullscreen == 1); /* (not in older settings: a window) */
}

int menu_settings_unpack(menu_t *m, const uint8_t *b, int n)
{
    int version, i, j;
    if (n < MENU_SETTINGS_V1_BYTES || b[0] != 'M' || b[1] != 'S' || b[2] != 'N' || b[3] != 'V') return -1;
    version = b[4];
    if (version < 1 || version > SETTINGS_VERSION || (version >= 2 && n < MENU_SETTINGS_V2_BYTES)) return -1;
    if (b[5] < PLAYERS_COUNT) m->players = b[5];
    if (b[6] <= 1 && m->sound >= 0) m->sound = b[6];
    if (n > 8 && b[8] >= 1 && b[8] <= 3) m->music = b[8] - 1; /* (an old version 1 has only 8 bytes) */
    m->help_off = n > 9 && b[9] == 1;
    m->easy = n >= MENU_SETTINGS_V2_BYTES && version >= 2 && b[10 + 4 * KA_COUNT] <= 2 ? b[10 + 4 * KA_COUNT] : 0;
    m->jul = n >= MENU_SETTINGS_V2_BYTES && version >= 2 && b[11 + 4 * KA_COUNT] == JUL_OFF ? JUL_OFF : JUL_AUTO; /* (JUL_ON: no longer chosen) */
    m->pair = n >= MENU_SETTINGS_PAIR_BYTES && version >= 2 && b[MENU_SETTINGS_V2_BYTES] <= PAIR_ALL ? b[MENU_SETTINGS_V2_BYTES] : PAIR_LASSE_MAJKEN;
    str_set_pair(m->pair);
    if (n >= MENU_SETTINGS_BOOK_BYTES && version >= 2) {
        m->book_how = b[MENU_SETTINGS_PAIR_BYTES] < BOOK_HOWS ? b[MENU_SETTINGS_PAIR_BYTES] : BOOK_HOW_TWO;
        m->book_me = b[MENU_SETTINGS_PAIR_BYTES + 1] == 1;
        m->book_friend = b[MENU_SETTINGS_PAIR_BYTES + 2] < BOOK_FRIENDS ? b[MENU_SETTINGS_PAIR_BYTES + 2] : BOOK_FRIEND_INVITE;
        m->book_known = b[MENU_SETTINGS_PAIR_BYTES + 3] == 1;
    } else { /* from before the book: as the players setting said */
        m->book_how = m->players == PLAYERS_TWO ? BOOK_HOW_TWO : BOOK_HOW_ONE;
        m->book_me = m->players == PLAYERS_MAJKEN;
    }
    m->fullscreen = n >= MENU_SETTINGS_BYTES && version >= 2 && b[MENU_SETTINGS_BOOK_BYTES] == 1;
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

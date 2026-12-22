/* Network play in lockstep. See lockstep.h. */
#include <string.h>
#include "lockstep.h"
#include "game.h"
#include "campaign.h"

enum { T_HELLO = 1, T_START = 2, T_KEYS = 3, T_HASH = 4, T_BYE = 5, T_RESUME = 6 };

uint32_t net_fingerprint(void)
{
    static level_t lv;
    if (level_load(&lv, LEVELS[0].data, *LEVELS[0].size) != 0) return 0;
    return game_selftest(&lv, 12345, 300) ^ (NET_PROTOCOL * 0x9e3779b9u) ^ (NET_RULES * 0x85ebca6bu);
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

/* One frame out: type and payload. */
static void send(net_session *n, int type, const uint8_t *payload, int len)
{
    if (n->out_n + len + 2 > NET_OUT_MAX) {
        n->status = NET_BROKEN; /* the shell does not take what it should send */
        return;
    }
    n->out[n->out_n++] = (uint8_t)(len + 1);
    n->out[n->out_n++] = (uint8_t)type;
    if (len) memcpy(n->out + n->out_n, payload, (size_t)len);
    n->out_n += len;
}

void net_init(net_session *n, int host, int delay, uint32_t fingerprint)
{
    uint8_t p[5];
    memset(n, 0, sizeof *n);
    n->host = host;
    n->delay = delay < 1 ? 1 : delay > NET_WINDOW / 4 ? NET_WINDOW / 4 : delay;
    n->fingerprint = fingerprint;
    /* the first `delay` steps have no keys from anyone */
    n->local_next = n->remote_next = (uint32_t)n->delay;
    n->status = NET_HELLO_WAIT;
    p[0] = NET_PROTOCOL;
    put32(p + 1, fingerprint);
    send(n, T_HELLO, p, 5);
}

static void begin(net_session *n, const net_start *st)
{
    n->start = *st;
    n->started = 1;
    n->me = n->host ? st->host_player : 1 - st->host_player;
    if (n->status == NET_START_WAIT) n->status = NET_RUNNING; /* (the host waits for the hello) */
}

static void send_start(net_session *n)
{
    uint8_t p[6 + NET_START_BYTES + 1];
    put32(p, n->start.seed);
    p[4] = n->start.cont;
    p[5] = n->start.host_player;
    memcpy(p + 6, n->start.progress, NET_START_BYTES);
    p[6 + NET_START_BYTES] = n->start.pair;
    send(n, T_START, p, (int)sizeof p);
}

void net_start_game(net_session *n, const net_start *st)
{
    if (!n->host || n->started) return;
    n->start = *st;
    send_start(n);
    begin(n, st);
}

/* The other side's keys from the step this side has got to, once more. */
static void ask_again(net_session *n)
{
    uint8_t p[4];
    if (n->status != NET_RUNNING && n->status != NET_START_WAIT && n->status != NET_HELLO_WAIT) return;
    n->resuming = 1;
    put32(p, n->remote_next);
    send(n, T_RESUME, p, 4);
}

static void check_hashes(net_session *n)
{
    int i, j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            if (n->hash_step[i] && n->hash_step[i] == n->peer_hash_step[j] && n->hash[i] != n->peer_hash[j] &&
                n->status == NET_RUNNING) {
                n->status = NET_DESYNC;
                n->desync_step = n->hash_step[i];
            }
}

static void message(net_session *n, const uint8_t *m, int len)
{
    int type = m[0];
    m++;
    len--;
    switch (type) {
    case T_HELLO:
        if (len < 5) break;
        n->peer_fingerprint = get32(m + 1);
        if (m[0] != NET_PROTOCOL || n->peer_fingerprint != n->fingerprint) n->status = NET_MISMATCH;
        else if (n->status == NET_HELLO_WAIT) n->status = n->started ? NET_RUNNING : NET_START_WAIT;
        return;
    case T_START: {
        net_start st;
        if (len < 6 + NET_START_BYTES || n->host) break;
        if (n->started) return; /* sent again after a dropped connection */
        st.seed = get32(m);
        st.cont = m[4];
        st.host_player = m[5] ? 1 : 0;
        memcpy(st.progress, m + 6, NET_START_BYTES);
        /* the pair came later, at the end: a start without it is Lasse and Majken */
        st.pair = len > 6 + NET_START_BYTES && m[6 + NET_START_BYTES] <= 3 ? m[6 + NET_START_BYTES] : 0; /* (3: the trio) */
        begin(n, &st);
        return;
    }
    case T_KEYS:
        /* the keys for one step; they come in order, one step after the other (after a dropped
           connection some come again: those are known already) */
        if (len >= 5 && get32(m) < n->remote_next) return;
        /* keys sent before the other side had our question: the answer brings them again */
        if (len >= 5 && n->resuming && get32(m) > n->remote_next) return;
        if (len < 5 || get32(m) != n->remote_next || n->remote_next >= n->sim + NET_WINDOW) break;
        n->resuming = 0;
        n->remote[n->remote_next % NET_WINDOW] = m[4];
        n->remote_next++;
        return;
    case T_HASH:
        if (len < 8) break;
        memmove(n->peer_hash_step + 1, n->peer_hash_step, 3 * sizeof(uint32_t));
        memmove(n->peer_hash + 1, n->peer_hash, 3 * sizeof(uint32_t));
        n->peer_hash_step[0] = get32(m);
        n->peer_hash[0] = get32(m + 4);
        check_hashes(n);
        return;
    case T_BYE:
        if (n->status != NET_DESYNC && n->status != NET_MISMATCH) n->status = NET_GONE;
        return;
    case T_RESUME: {
        /* the other side has this machine's keys up to `from`: the rest again */
        uint32_t from, s;
        uint8_t p[5];
        if (len < 4) break;
        from = get32(m);
        if (from > n->local_next || n->local_next - from >= NET_WINDOW) break;
        /* the hello and the start too, in case they were lost on the way */
        p[0] = NET_PROTOCOL;
        put32(p + 1, n->fingerprint);
        send(n, T_HELLO, p, 5);
        if (n->host && n->started) send_start(n);
        for (s = from; s < n->local_next; s++) {
            put32(p, s);
            p[4] = n->local[s % NET_WINDOW];
            send(n, T_KEYS, p, 5);
        }
        return;
    }
    case NET_RELAY_LOST:
        n->peer_lost = 1;
        return;
    case NET_RELAY_BACK:
        /* (its own connection is whole: nothing half came over it) */
        n->peer_lost = 0;
        ask_again(n);
        return;
    case NET_RELAY_TOKEN:
        if (len > NET_TOKEN_LEN) len = NET_TOKEN_LEN;
        memcpy(n->token, m, (size_t)len);
        n->token[len] = 0;
        return;
    default:
        break;
    }
    n->status = NET_BROKEN;
}

void net_feed(net_session *n, const uint8_t *bytes, int count)
{
    while (count > 0) {
        int take = NET_IN_MAX - n->in_n, used = 0;
        if (take > count) take = count;
        memcpy(n->in + n->in_n, bytes, (size_t)take);
        n->in_n += take;
        bytes += take;
        count -= take;
        /* every whole frame */
        while (n->in_n - used >= 1 && n->in_n - used >= 1 + n->in[used]) {
            int len = n->in[used];
            if (len == 0) {
                n->status = NET_BROKEN;
                return;
            }
            message(n, n->in + used + 1, len);
            used += 1 + len;
        }
        memmove(n->in, n->in + used, (size_t)(n->in_n - used));
        n->in_n -= used;
    }
}

int net_take(net_session *n, uint8_t *buf, int max)
{
    int k = n->out_n < max ? n->out_n : max;
    memcpy(buf, n->out, (size_t)k);
    memmove(n->out, n->out + k, (size_t)(n->out_n - k));
    n->out_n -= k;
    return k;
}

int net_local(net_session *n, input_t keys)
{
    uint8_t p[5];
    if (n->status != NET_RUNNING || n->local_next > n->sim + (uint32_t)n->delay) return 0;
    n->local[n->local_next % NET_WINDOW] = keys;
    put32(p, n->local_next);
    p[4] = keys;
    send(n, T_KEYS, p, 5);
    n->local_next++;
    return 1;
}

int net_ready(const net_session *n)
{
    /* (the other side said goodbye: the steps whose keys came before it are still to be played) */
    return (n->status == NET_RUNNING || (n->status == NET_GONE && n->started)) && n->local_next > n->sim && n->remote_next > n->sim;
}

void net_next(net_session *n, input_t in[2])
{
    int i = (int)(n->sim % NET_WINDOW);
    in[n->me] = n->sim < (uint32_t)n->delay ? 0 : n->local[i];
    in[1 - n->me] = n->sim < (uint32_t)n->delay ? 0 : n->remote[i];
    n->sim++;
}

void net_after_step(net_session *n, uint32_t hash)
{
    uint8_t p[8];
    if (n->sim % NET_HASH_EVERY) return;
    memmove(n->hash_step + 1, n->hash_step, 3 * sizeof(uint32_t));
    memmove(n->hash + 1, n->hash, 3 * sizeof(uint32_t));
    n->hash_step[0] = n->sim;
    n->hash[0] = hash;
    put32(p, n->sim);
    put32(p + 4, hash);
    send(n, T_HASH, p, 8);
    check_hashes(n);
}

void net_bye(net_session *n) { send(n, T_BYE, 0, 0); }

void net_reconnected(net_session *n)
{
    n->in_n = 0; /* half a frame from the old connection */
    n->out_n = 0; /* and what did not get out: whatever the other side lacks it asks for again */
    n->peer_lost = 0; /* (the relay's word that the other is back went to the old connection; if it is still away the relay says so again) */
    ask_again(n);
}

void net_report(net_session *n, uint32_t where)
{
    uint8_t p[24];
    uint32_t mine = 0, theirs = 0;
    int i;
    for (i = 0; i < 4; i++) {
        if (n->hash_step[i] == n->desync_step) mine = n->hash[i];
        if (n->peer_hash_step[i] == n->desync_step) theirs = n->peer_hash[i];
    }
    put32(p, n->desync_step);
    put32(p + 4, mine);
    put32(p + 8, theirs);
    put32(p + 12, n->fingerprint);
    put32(p + 16, where);
    put32(p + 20, (uint32_t)n->host);
    send(n, NET_REPORT, p, (int)sizeof p);
}

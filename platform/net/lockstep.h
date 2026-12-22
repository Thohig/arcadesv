/*
 * Network play in lockstep (docs/planer/PLAN_SPELET.md, decision 5): both machines run the whole game
 * and send each other only their key presses, one byte a step. A step is simulated when both
 * players' keys for it are known; each side's keys are scheduled `delay` steps ahead, so a
 * short trip over the network does not stall the game. Every NET_HASH_EVERY steps both sides
 * send game_hash and compare: they must agree, since the core computes bit for bit the same on
 * every machine.
 *
 * This file knows nothing about the wire. The shell moves bytes: net_feed() with what came in,
 * net_take() for what should go out. The same bytes go over a TCP stream, a WebSocket, a WebRTC
 * data channel or AppleTalk (ADSP): all keep order and lose nothing.
 *
 * Frames: u8 length of what follows, u8 type, payload; big-endian numbers.
 *
 * Through the relay (tools/relay/relay.mjs) a dropped connection can be picked up again: the
 * relay keeps the other one waiting a while, the shell connects anew with the token the relay
 * gave, and net_reconnected() asks the other side for the keys that were lost on the way (only
 * whole frames ever cross the relay, and keys are sent again from the step the other side has).
 * The relay's own frames have types from NET_RELAY_LOST up; the game never sends those.
 */
#ifndef MSNT_LOCKSTEP_H
#define MSNT_LOCKSTEP_H

#include <stdint.h>
#include "input.h"

#define NET_PROTOCOL 3 /* 2: the progress grew with the bonus levels; 3: picking up a dropped connection */
/* Raised when the core computes differently in a way the fingerprint's short self-test does not
   see, so that old and new builds never meet and part mid-hunt. 1: the texts with arg 0 (2026-12-13).
   2: a third place in the game's state (three players, docs/planer/PLAN_TRE.md, 2026-12-16).
   3: the trio over the network, its third played by the computer on both machines alike (the
   same day: an older build would take the trio's start for Lasse and Majken). 4: the computer
   players start each level afresh, Stina's strawberries count, and the other fixes of the bug
   hunt (2026-12-16). 5: the bubble by water, the troll's bell and the other fixes of the second
   bug hunt (2026-12-22). 6: the bubble fetches who is left before deep water (the same day).
   7: and Lasse, when the others are over it (the same day). 8: the grace when the bubble lets
   go, no coyote jump out of a knock and the other fixes of the third bug hunt (the same day).
   9: that grace only keeps a knock away: one steers, lifts and picks up as ever during it (the
   same day). */
#define NET_RULES 9
#define NET_WINDOW 64 /* steps of keys kept; the delay must be well below this */
#define NET_HASH_EVERY 50
#define NET_START_BYTES 40 /* the host's progress bytes (campaign.h, PROGRESS_BYTES) */
#define NET_OUT_MAX 2048
#define NET_IN_MAX 512
#define NET_TOKEN_LEN 16 /* the relay's token for connecting again */

/* frames the relay sends (types it never passes on from a player, and one it keeps) */
#define NET_RELAY_LOST 0x41 /* the other one's connection broke: the relay holds the game */
#define NET_RELAY_BACK 0x42 /* the other one is back */
#define NET_RELAY_TOKEN 0x43 /* this machine's token, to connect again with */
#define NET_REPORT 0x50 /* to the relay: the games went apart (net_report); it is logged there */

typedef enum {
    NET_HELLO_WAIT = 0, /* waiting for the other side's hello */
    NET_START_WAIT,     /* the guest waits for the host to start */
    NET_RUNNING,
    NET_DESYNC,         /* the hashes differed: a bug, the game stops */
    NET_MISMATCH,       /* the other side runs another version of the game */
    NET_GONE,           /* the other side said goodbye (net_ready may still be 1) */
    NET_BROKEN          /* bytes that make no sense */
} net_status;

typedef struct {
    uint32_t seed;
    uint8_t cont; /* 0: a new game, 1: continue from `progress` */
    uint8_t host_player; /* the player the host plays (PLAYER_LASSE or PLAYER_MAJKEN) */
    uint8_t progress[NET_START_BYTES];
    uint8_t pair; /* the figures who play (PAIR_*, core/figure.h); 0 Lasse and Majken. PAIR_ALL: the
                     trio, whose third (place 2) both machines let the computer play, alike:
                     bot_t from the start's seed, asked once a step before the step */
} net_start;

typedef struct {
    int32_t status;
    int32_t host;
    int32_t me; /* the player this machine plays */
    int32_t delay;
    uint32_t fingerprint, peer_fingerprint;
    uint32_t sim; /* the next step to simulate */
    uint32_t local_next; /* the next step that needs this machine's keys */
    uint32_t remote_next; /* the next step whose keys the other side has not sent yet */
    input_t local[NET_WINDOW], remote[NET_WINDOW];
    uint32_t hash_step[4], hash[4], peer_hash_step[4], peer_hash[4];
    net_start start;
    int32_t started;
    uint32_t desync_step;
    int32_t peer_lost; /* the relay says the other one's connection broke; it may come back */
    int32_t resuming; /* keys were asked for again: until they come, later ones may come first */
    char token[NET_TOKEN_LEN + 1]; /* from the relay: "" when it gives none */
    uint8_t out[NET_OUT_MAX];
    int32_t out_n;
    uint8_t in[NET_IN_MAX];
    int32_t in_n;
} net_session;

/* `fingerprint` names the build: both sides must have the same (net_fingerprint()). */
void net_init(net_session *n, int host, int delay, uint32_t fingerprint);
uint32_t net_fingerprint(void); /* a short self-test of the core: equal builds give equal numbers */

/* The host starts the game; the guest gets the same start (n->start once n->started). */
void net_start_game(net_session *n, const net_start *st);

void net_feed(net_session *n, const uint8_t *bytes, int count);
int net_take(net_session *n, uint8_t *buf, int max); /* bytes to send; returns how many */

/* Once per tick of the shell's clock: this machine's keys, for a step `delay` ahead. Returns 1
   if they were used, 0 if this side is already as far ahead as it may be. */
int net_local(net_session *n, input_t keys);
/* Both players' keys for the next step known? Then net_next fills them in and counts it. Also
   after the other side's goodbye (NET_GONE), for the steps whose keys came before it: the shell
   plays those first, and acts on NET_GONE only when this is 0. */
int net_ready(const net_session *n);
void net_next(net_session *n, input_t in[2]);
/* After simulating a step: its hash, checked against the other side's every NET_HASH_EVERY. */
void net_after_step(net_session *n, uint32_t hash);
void net_bye(net_session *n);

/* After connecting anew with the token: what came half over the old connection is dropped, and
   the other side is asked for its keys from the step this side has got to. peer_lost is cleared:
   the relay says again (NET_RELAY_LOST, right after) if the other one is still away. */
void net_reconnected(net_session *n);
/* The games went apart (NET_DESYNC): tell the relay, with `where` (the level's id, say), so the
   step, both hashes and the build can be looked up there. */
void net_report(net_session *n, uint32_t where);

#endif

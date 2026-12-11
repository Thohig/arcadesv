/*
 * Network play in lockstep (docs/PLAN_SPELET.md, decision 5): both machines run the whole game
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
 */
#ifndef MSNT_LOCKSTEP_H
#define MSNT_LOCKSTEP_H

#include <stdint.h>
#include "input.h"

#define NET_PROTOCOL 2 /* 2: the progress grew with the bonus levels */
#define NET_WINDOW 64 /* steps of keys kept; the delay must be well below this */
#define NET_HASH_EVERY 50
#define NET_START_BYTES 40 /* the host's progress bytes (campaign.h, PROGRESS_BYTES) */
#define NET_OUT_MAX 2048
#define NET_IN_MAX 512

typedef enum {
    NET_HELLO_WAIT = 0, /* waiting for the other side's hello */
    NET_START_WAIT,     /* the guest waits for the host to start */
    NET_RUNNING,
    NET_DESYNC,         /* the hashes differed: a bug, the game stops */
    NET_MISMATCH,       /* the other side runs another version of the game */
    NET_GONE,           /* the other side said goodbye */
    NET_BROKEN          /* bytes that make no sense */
} net_status;

typedef struct {
    uint32_t seed;
    uint8_t cont; /* 0: a new game, 1: continue from `progress` */
    uint8_t host_player; /* the player the host plays (PLAYER_LASSE or PLAYER_MAJKEN) */
    uint8_t progress[NET_START_BYTES];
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
/* Both players' keys for the next step known? Then net_next fills them in and counts it. */
int net_ready(const net_session *n);
void net_next(net_session *n, input_t in[2]);
/* After simulating a step: its hash, checked against the other side's every NET_HASH_EVERY. */
void net_after_step(net_session *n, uint32_t hash);
void net_bye(net_session *n);

#endif

/*
 * The Mac's network links for play in lockstep (platform/net/lockstep.h): a stream of bytes in
 * order, with nothing lost, either
 *   - over AppleTalk to another Mac: it is found with NBP (type "MSNT") and the bytes go over
 *     ADSP, so no relay is needed; or
 *   - over TCP to the relay (tools/relay/relay.mjs) with MacTCP, which Open Transport also
 *     offers, to play with the web version or the SDL shell.
 * Only one link at a time. Everything here polls: nothing runs at interrupt time.
 */
#ifndef MSNT_MACNET_H
#define MSNT_MACNET_H

#include <stdint.h>

#define LINK_NAME_MAX 32
#define LINK_PEERS 4

typedef enum { LINK_NONE = 0, LINK_WAITING, LINK_OPEN, LINK_FAILED } link_state;

/* AppleTalk. The return values below are 0, or a string_id that says what is wrong. */
int at_start(void); /* opens AppleTalk and starts looking for other Macs */
int at_peers(char names[LINK_PEERS][LINK_NAME_MAX]); /* the Macs found so far (polls the lookup) */
int at_host(void); /* show this Mac to the others and wait for one of them */
int at_join(int peer); /* ask a Mac found to play */

/* TCP to the relay: "192.168.1.20" or "192.168.1.20:8661"; the relay answers with a byte. */
/* to the relay at address ('1.2.3.4' or '1.2.3.4:port'), into room: "*" asks for a code to
   invite with; join only joins someone already waiting there (tools/relay/relay.mjs) */
int tcp_join(const char *address, const char *room, int join);
/* the same game again after a dropped connection, with the relay's token (lockstep.h) */
int tcp_rejoin(const char *address, const char *token);
/* any other line to the relay, without its newline: the list ("MSNT - list v3 build=…"), an
   open wait ("MSNT * open v3 kind=mac build=…") or quick play ("MSNT - quick v3 kind=mac build=…") */
int tcp_line(const char *address, const char *line);
/* those who wait with a code on this Mac's network: the relay answers and closes */
int tcp_near(const char *address);
/* the newest Mac version the relay has: it answers 12 bytes (build, size, CRC-32) and closes */
int tcp_version(const char *address);
/* that version itself: the same 12 bytes, then the MacBinary file, then it closes */
int tcp_fetch(const char *address, uint32_t build);

int link_poll(void); /* link_state */
int link_is_host(void); /* AppleTalk: 1 for the Mac that waited. TCP: decided by the relay. */
int link_is_tcp(void);
int link_read(uint8_t *buf, int max); /* bytes that have come, without waiting */
int link_write(const uint8_t *buf, int n);
void link_close(void); /* takes this Mac out of the others' lists */
void link_drop(void); /* the same, but the Macs found so far stay listed (and no goodbye waits) */
void link_stop_looking(void);
void link_quit(void); /* before the program ends: nothing may be left that the system writes to */

#endif

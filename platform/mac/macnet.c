/* The Mac's network links: see macnet.h.
 *
 * Retro68's Multiverse.h has MacTCP's parameter block (TCPiopb) but nothing for AppleTalk, so
 * the NBP and ADSP blocks are laid out here after Inside Macintosh: Networking, in the 68k
 * alignment the drivers expect. All calls go to the drivers with PBControl: .MPP (NBP),
 * .DSP (ADSP) and .IPP (MacTCP, or Open Transport's MacTCP compatibility).
 */
#include <stdio.h>
#include <string.h>

#include <MacTypes.h>
#include <Devices.h>
#include <MacMemory.h>
#include <ToolUtils.h>
#include <Resources.h>
#include <Events.h>

#include "macnet.h"
#include "strings.h"

#pragma pack(push, 2)

/* ---------------------------------------------------------------- AppleTalk blocks */

typedef struct {
    uint16_t net;
    uint8_t node, socket;
} at_addr;

enum { MPP_REFNUM = -10, NBP_REGISTER = 253, NBP_REMOVE = 252, NBP_LOOKUP = 251 };

typedef struct { /* MPPParamBlock, NBP calls */
    Ptr qLink;
    short qType, ioTrap;
    Ptr ioCmdAddr;
    Ptr ioCompletion;
    OSErr ioResult;
    long userData;
    short reqTID, ioRefNum, csCode;
    char interval, count;
    Ptr nbpPtr; /* the names table entry, or the entity name */
    union {
        struct {
            Ptr retBuffPtr;
            short retBuffSize, maxToGet, numGotten;
        } lookup;
        char verifyFlag;
    } parm;
} nbp_pb;

typedef struct { /* NamesTableEntry: it stays in the system's list while registered */
    Ptr qNext;
    at_addr address;
    char filler;
    char entity[99];
} nte_t;

enum {
    DSP_INIT = 255, DSP_REMOVE = 254, DSP_OPEN = 253, DSP_STATUS = 247, DSP_READ = 246, DSP_WRITE = 245,
    OC_REQUEST = 1, OC_PASSIVE = 2,
    CCB_SIZE = 242, ATTN_SIZE = 570, DSP_QUEUE = 2048,
    S_CLOSING = 5, S_CLOSED = 6, E_CLOSED = 0x80, E_TEARDOWN = 0x40
};

typedef struct { /* DSPParamBlock */
    Ptr qLink;
    short qType, ioTrap;
    Ptr ioCmdAddr;
    Ptr ioCompletion;
    OSErr ioResult;
    StringPtr ioNamePtr;
    short ioVRefNum, ioCRefNum, csCode;
    long qStatus;
    short ccbRefNum;
    union {
        struct {
            Ptr ccbPtr, userRoutine;
            uint16_t sendQSize;
            Ptr sendQueue;
            uint16_t recvQSize;
            Ptr recvQueue, attnPtr;
            uint8_t localSocket, filler1;
        } init;
        struct {
            uint16_t localCID, remoteCID;
            at_addr remoteAddress, filterAddress;
            uint32_t sendSeq;
            uint16_t sendWindow;
            uint32_t recvSeq, attnSendSeq, attnRecvSeq;
            uint8_t ocMode, ocInterval, ocMaximum, filler2;
        } open;
        struct {
            uint8_t abort, filler3;
        } close;
        struct {
            uint16_t reqCount, actCount;
            Ptr dataPtr;
            uint8_t eom, flush;
        } io;
        struct {
            Ptr statusCCB;
            uint16_t sendQPending, sendQFree, recvQPending, recvQFree;
        } status;
    } u;
} dsp_pb;

typedef struct { /* the start of ADSP's connection control block (TRCCB) */
    Ptr ccbLink;
    uint16_t refNum, state;
    uint8_t userFlags, localSocket;
} ccb_head;

#pragma pack(pop)

/* The drivers read these blocks at fixed offsets (Inside Macintosh: Networking). */
#include <stddef.h>
#define AT_OFFSET(type, field, at) typedef char check_##type##_##at[offsetof(type, field) == (at) ? 1 : -1]
AT_OFFSET(nbp_pb, csCode, 26);
AT_OFFSET(nbp_pb, nbpPtr, 30);
AT_OFFSET(nbp_pb, parm, 34);
AT_OFFSET(nbp_pb, parm.lookup.numGotten, 42);
AT_OFFSET(nte_t, entity, 9);
AT_OFFSET(dsp_pb, qStatus, 28);
AT_OFFSET(dsp_pb, ccbRefNum, 32);
AT_OFFSET(dsp_pb, u, 34);
AT_OFFSET(dsp_pb, u.init.localSocket, 58);
AT_OFFSET(dsp_pb, u.open.remoteAddress, 38);
AT_OFFSET(dsp_pb, u.open.ocMode, 64);
AT_OFFSET(dsp_pb, u.status.recvQPending, 42);
AT_OFFSET(ccb_head, userFlags, 8);
AT_OFFSET(TCPiopb, tcpStream, 28);
AT_OFFSET(TCPiopb, csParam, 32);
typedef char check_nte_size[sizeof(nte_t) == 108 ? 1 : -1];

/* ---------------------------------------------------------------- state */

static struct {
    int kind; /* 0 none, 1 AppleTalk, 2 TCP */
    int state, host;
    /* AppleTalk */
    short dsp_ref;
    int at_open;
    Ptr ccb, sendq, recvq, attn;
    short ccb_ref;
    int dsp_inited;
    dsp_pb open_pb;
    nte_t *nte; /* registered while not 0 */
    char my_entity[100];
    /* looking for others */
    int looking;
    nbp_pb look_pb;
    char look_entity[16];
    char look_buf[1024];
    int peers;
    char peer_name[LINK_PEERS][LINK_NAME_MAX];
    at_addr peer_addr[LINK_PEERS];
    unsigned long look_at;
    /* TCP */
    short ipp_ref;
    StreamPtr stream;
    Ptr tcp_buf;
    TCPiopb tcp_open_pb, send_pb;
    wdsEntry wds[2];
    uint8_t sending[1024];
    uint8_t out[4096];
    int out_n;
} L;

/* a packed entity name: object, type and zone, each a Pascal string */
static int entity(char *e, const char *object, const char *type, const char *zone)
{
    const char *parts[3];
    int n = 0, i;
    parts[0] = object;
    parts[1] = type;
    parts[2] = zone;
    for (i = 0; i < 3; i++) {
        int len = (int)strlen(parts[i]);
        if (len > 31) len = 31;
        e[n++] = (char)len;
        memcpy(e + n, parts[i], (size_t)len);
        n += len;
    }
    return n;
}

/* This Mac's name for the others on AppleTalk: made up once per run, like "Glada Ekorren", as the
   relay makes them up over the internet. Nobody picks a name. In Mac Roman, as NBP names are. */
static void my_name(char *out, int max)
{
    static const char *const ADJ[12] = { "Glada", "Snabba", "Modiga", "S\x9Amniga", "Lustiga", "Kloka",
                                         "Busiga", "Tysta", "Pigga", "Sn\x8Alla", "Nyfikna", "Lilla" };
    static const char *const NOUN[12] = { "Ekorren", "Igelkotten", "Grodan", "Ugglan", "R\x8Aven", "Haren",
                                          "\x80lgen", "Fj\x8Arilen", "Humlan", "Trasten", "Gr\x8Avlingen", "Skatan" };
    static unsigned long pick;
    if (!pick) pick = (unsigned long)TickCount() * 2654435761UL | 1UL;
    snprintf(out, (size_t)max, "%s %s", ADJ[(pick >> 8) % 12], NOUN[(pick >> 16) % 12]);
}

/* ---------------------------------------------------------------- AppleTalk */

int at_start(void)
{
    if (!L.at_open) {
        short mpp;
        if (OpenDriver("\p.MPP", &mpp) != noErr) return STR_MENU_NET_NO_APPLETALK;
        if (OpenDriver("\p.DSP", &L.dsp_ref) != noErr) return STR_MENU_NET_NO_APPLETALK;
        L.at_open = 1;
    }
    L.looking = 1;
    L.look_at = 0;
    return 0;
}

/* the lookup runs by itself; a new one starts two seconds after the last */
int at_peers(char names[LINK_PEERS][LINK_NAME_MAX])
{
    int i;
    if (L.looking && L.look_pb.ioResult <= 0 && L.look_at && TickCount() >= L.look_at) {
        /* a lookup has finished: read the tuples (address, enumerator, entity name) */
        const uint8_t *p = (const uint8_t *)L.look_buf;
        int found = L.look_pb.ioResult == noErr ? L.look_pb.parm.lookup.numGotten : 0, k = 0;
        for (i = 0; i < found && k < LINK_PEERS; i++) {
            at_addr a;
            int len;
            memcpy(&a, p, 4);
            p += 5;
            len = p[0];
            if (len > LINK_NAME_MAX - 1) len = LINK_NAME_MAX - 1;
            memcpy(L.peer_name[k], p + 1, (size_t)len);
            L.peer_name[k][len] = 0;
            L.peer_addr[k] = a;
            p += 1 + p[0];
            p += 1 + p[0]; /* type */
            p += 1 + p[0]; /* zone */
            if (!L.nte) k++; /* (while this Mac waits it does not look) */
        }
        L.peers = k;
        L.look_at = 0;
    }
    if (L.looking && !L.nte && !L.look_at && L.look_pb.ioResult <= 0 && L.kind == 0) {
        memset(&L.look_pb, 0, sizeof L.look_pb);
        entity(L.look_entity, "=", "MSNT", "*");
        L.look_pb.ioRefNum = MPP_REFNUM;
        L.look_pb.csCode = NBP_LOOKUP;
        L.look_pb.interval = 4; /* 4 x 8 ticks between tries */
        L.look_pb.count = 3;
        L.look_pb.nbpPtr = L.look_entity;
        L.look_pb.parm.lookup.retBuffPtr = L.look_buf;
        L.look_pb.parm.lookup.retBuffSize = sizeof L.look_buf;
        L.look_pb.parm.lookup.maxToGet = LINK_PEERS + 1;
        if (PBControlAsync((ParmBlkPtr)&L.look_pb) != noErr) L.look_pb.ioResult = 0;
        L.look_at = TickCount() + 120;
    }
    for (i = 0; i < L.peers; i++) memcpy(names[i], L.peer_name[i], LINK_NAME_MAX);
    return L.peers;
}

/* a connection end of ADSP, with its queues */
static int dsp_init(void)
{
    dsp_pb pb;
    if (!L.ccb) {
        L.ccb = NewPtrClear(CCB_SIZE);
        L.sendq = NewPtrClear(DSP_QUEUE);
        L.recvq = NewPtrClear(DSP_QUEUE);
        L.attn = NewPtrClear(ATTN_SIZE);
        if (!L.ccb || !L.sendq || !L.recvq || !L.attn) return STR_MENU_NET_NO_APPLETALK;
    }
    memset(&pb, 0, sizeof pb);
    pb.ioCRefNum = L.dsp_ref;
    pb.csCode = DSP_INIT;
    pb.u.init.ccbPtr = L.ccb;
    pb.u.init.sendQSize = DSP_QUEUE;
    pb.u.init.sendQueue = L.sendq;
    pb.u.init.recvQSize = DSP_QUEUE;
    pb.u.init.recvQueue = L.recvq;
    pb.u.init.attnPtr = L.attn;
    if (PBControlSync((ParmBlkPtr)&pb) != noErr) return STR_MENU_NET_NO_APPLETALK;
    L.ccb_ref = pb.ccbRefNum;
    L.dsp_inited = 1;
    return pb.u.init.localSocket; /* (not 0: sockets start at 1) */
}

int at_host(void)
{
    nbp_pb pb;
    char name[LINK_NAME_MAX];
    int socket;
    if (!L.at_open && at_start()) return STR_MENU_NET_NO_APPLETALK;
    link_close();
    L.looking = 1;
    socket = dsp_init();
    if (!L.dsp_inited) return socket;
    /* show this Mac to the others */
    L.nte = (nte_t *)NewPtrClear(sizeof(nte_t));
    if (!L.nte) return STR_MENU_NET_NO_APPLETALK;
    my_name(name, sizeof name);
    L.nte->address.socket = (uint8_t)socket;
    entity(L.nte->entity, name, "MSNT", "*");
    entity(L.my_entity, name, "MSNT", "*");
    memset(&pb, 0, sizeof pb);
    pb.ioRefNum = MPP_REFNUM;
    pb.csCode = NBP_REGISTER;
    pb.interval = 2;
    pb.count = 2;
    pb.nbpPtr = (Ptr)L.nte;
    pb.parm.verifyFlag = 1;
    if (PBControlSync((ParmBlkPtr)&pb) != noErr) {
        DisposePtr((Ptr)L.nte);
        L.nte = 0;
        link_close();
        return STR_MENU_NET_NO_APPLETALK;
    }
    /* and wait for one of them to open the connection */
    memset(&L.open_pb, 0, sizeof L.open_pb);
    L.open_pb.ioCRefNum = L.dsp_ref;
    L.open_pb.csCode = DSP_OPEN;
    L.open_pb.ccbRefNum = L.ccb_ref;
    L.open_pb.u.open.ocMode = OC_PASSIVE;
    L.open_pb.u.open.ocMaximum = 255; /* wait as long as it takes */
    PBControlAsync((ParmBlkPtr)&L.open_pb);
    L.kind = 1;
    L.host = 1;
    L.state = LINK_WAITING;
    return 0;
}

int at_join(int peer)
{
    int r;
    if (peer < 0 || peer >= L.peers) return STR_MENU_NET_NO_REPLY;
    link_close();
    r = dsp_init();
    if (!L.dsp_inited) return r;
    memset(&L.open_pb, 0, sizeof L.open_pb);
    L.open_pb.ioCRefNum = L.dsp_ref;
    L.open_pb.csCode = DSP_OPEN;
    L.open_pb.ccbRefNum = L.ccb_ref;
    L.open_pb.u.open.ocMode = OC_REQUEST;
    L.open_pb.u.open.remoteAddress = L.peer_addr[peer];
    L.open_pb.u.open.ocInterval = 6; /* x 10 ticks */
    L.open_pb.u.open.ocMaximum = 5;
    PBControlAsync((ParmBlkPtr)&L.open_pb);
    L.kind = 1;
    L.host = 0;
    L.state = LINK_WAITING;
    return 0;
}

/* the other end has closed the connection, or it is torn down */
static int at_closed(void)
{
    const ccb_head *c = (const ccb_head *)L.ccb;
    return c->state == S_CLOSING || c->state == S_CLOSED || (c->userFlags & (E_CLOSED | E_TEARDOWN)) != 0;
}

/* bytes in ADSP's queues: 0 those received and not yet read, 1 those not yet sent and
   acknowledged; -1 when ADSP cannot say */
static int at_pending(int sent)
{
    dsp_pb pb;
    memset(&pb, 0, sizeof pb);
    pb.ioCRefNum = L.dsp_ref;
    pb.ccbRefNum = L.ccb_ref;
    pb.csCode = DSP_STATUS;
    if (PBControlSync((ParmBlkPtr)&pb) != noErr) return -1;
    return sent ? pb.u.status.sendQPending : pb.u.status.recvQPending;
}

static int at_poll(void)
{
    if (L.state == LINK_WAITING) {
        if (L.open_pb.ioResult > 0) return LINK_WAITING;
        L.state = L.open_pb.ioResult == noErr ? LINK_OPEN : LINK_FAILED;
    }
    /* the other end may have closed with bytes still to read (its last keys and its goodbye) */
    if (L.state == LINK_OPEN && at_closed() && at_pending(0) <= 0) L.state = LINK_FAILED;
    return L.state;
}

static int at_read(uint8_t *buf, int max)
{
    dsp_pb pb;
    int n;
    memset(&pb, 0, sizeof pb);
    pb.ioCRefNum = L.dsp_ref;
    pb.ccbRefNum = L.ccb_ref;
    pb.csCode = DSP_STATUS;
    if (PBControlSync((ParmBlkPtr)&pb) != noErr) {
        L.state = LINK_FAILED;
        return 0;
    }
    n = pb.u.status.recvQPending;
    if (n <= 0) return 0;
    if (n > max) n = max;
    memset(&pb, 0, sizeof pb);
    pb.ioCRefNum = L.dsp_ref;
    pb.ccbRefNum = L.ccb_ref;
    pb.csCode = DSP_READ;
    pb.u.io.reqCount = (uint16_t)n;
    pb.u.io.dataPtr = (Ptr)buf;
    if (PBControlSync((ParmBlkPtr)&pb) != noErr) {
        L.state = LINK_FAILED;
        return 0;
    }
    if (!pb.u.io.actCount && at_closed()) L.state = LINK_FAILED; /* (closed, and nothing more to be had) */
    return pb.u.io.actCount;
}

static int at_write(const uint8_t *buf, int n)
{
    dsp_pb pb;
    if (at_closed()) return 0; /* nobody to write to; at_poll ends the link once the rest is read */
    memset(&pb, 0, sizeof pb);
    pb.ioCRefNum = L.dsp_ref;
    pb.ccbRefNum = L.ccb_ref;
    pb.csCode = DSP_WRITE;
    pb.u.io.reqCount = (uint16_t)n;
    pb.u.io.dataPtr = (Ptr)buf;
    pb.u.io.flush = 1; /* send now: every step counts */
    if (PBControlSync((ParmBlkPtr)&pb) != noErr) {
        L.state = LINK_FAILED;
        return 0;
    }
    return n;
}

static void at_close(void)
{
    if (L.nte) { /* out of the others' lists: the entry must not outlive this program */
        nbp_pb pb;
        memset(&pb, 0, sizeof pb);
        pb.ioRefNum = MPP_REFNUM;
        pb.csCode = NBP_REMOVE;
        pb.nbpPtr = L.my_entity;
        PBControlSync((ParmBlkPtr)&pb);
        DisposePtr((Ptr)L.nte);
        L.nte = 0;
    }
    if (L.dsp_inited) { /* ends the connection and any open still waiting */
        dsp_pb pb;
        memset(&pb, 0, sizeof pb);
        pb.ioCRefNum = L.dsp_ref;
        pb.ccbRefNum = L.ccb_ref;
        pb.csCode = DSP_REMOVE;
        pb.u.close.abort = 1;
        PBControlSync((ParmBlkPtr)&pb);
        L.dsp_inited = 0;
    }
}

/* ---------------------------------------------------------------- MacTCP */

static int parse_address(const char *s, uint32_t *ip, uint16_t *port)
{
    uint32_t a = 0, part = 0;
    int parts = 0, digits = 0;
    *port = 8661;
    for (;; s++) {
        if (*s >= '0' && *s <= '9') {
            part = part * 10 + (uint32_t)(*s - '0');
            if (++digits > 3 || part > 255) return -1;
        } else if (*s == '.' || *s == ':' || *s == 0) {
            if (!digits) return -1;
            a = a << 8 | part;
            parts++;
            part = 0;
            digits = 0;
            if (*s != '.') break;
            if (parts == 4) return -1;
        } else {
            return -1;
        }
    }
    if (parts != 4) return -1;
    if (*s == ':') {
        uint32_t p = 0;
        for (s++; *s >= '0' && *s <= '9'; s++) p = p * 10 + (uint32_t)(*s - '0');
        if (*s || p == 0 || p > 65535) return -1;
        *port = (uint16_t)p;
    }
    *ip = a;
    return 0;
}

static void tcp_call(TCPiopb *pb, int cs)
{
    pb->ioCRefNum = L.ipp_ref;
    pb->csCode = (short)cs;
    pb->tcpStream = L.stream;
}

static char hello[160]; /* the line the relay reads first: its room and kind, or a token */

static int tcp_open(const char *address);

int tcp_join(const char *address, const char *room, int join)
{
    /* no name: the relay makes up every name */
    snprintf(hello, sizeof hello, "MSNT %s%s v3 kind=mac\n", room, join ? " join" : "");
    return tcp_open(address);
}

int tcp_rejoin(const char *address, const char *token)
{
    snprintf(hello, sizeof hello, "MSNT - v3 token=%s\n", token);
    return tcp_open(address);
}

int tcp_line(const char *address, const char *line)
{
    snprintf(hello, sizeof hello, "%s\n", line);
    return tcp_open(address);
}

int tcp_near(const char *address)
{
    snprintf(hello, sizeof hello, "MSNT - near\n");
    return tcp_open(address);
}

int tcp_version(const char *address)
{
    snprintf(hello, sizeof hello, "MSNT - version\n");
    return tcp_open(address);
}

int tcp_fetch(const char *address, uint32_t build)
{
    snprintf(hello, sizeof hello, "MSNT - update %lu\n", (unsigned long)build);
    return tcp_open(address);
}

static int tcp_open(const char *address)
{
    uint32_t ip;
    uint16_t port;
    TCPiopb pb;
    if (parse_address(address, &ip, &port) != 0) return STR_MENU_NET_BAD_ADDRESS;
    link_drop(); /* (the Macs found so far stay in the list) */
    if (!L.ipp_ref && OpenDriver("\p.IPP", &L.ipp_ref) != noErr) {
        L.ipp_ref = 0;
        return STR_MENU_NET_NO_TCP;
    }
    if (!L.tcp_buf && !(L.tcp_buf = NewPtrClear(16384))) return STR_MENU_NET_NO_TCP;
    memset(&pb, 0, sizeof pb);
    tcp_call(&pb, TCPCreate);
    pb.tcpStream = 0;
    pb.csParam.create.rcvBuff = L.tcp_buf;
    pb.csParam.create.rcvBuffLen = 16384;
    if (PBControlSync((ParmBlkPtr)&pb) != noErr) return STR_MENU_NET_NO_TCP;
    L.stream = pb.tcpStream;
    memset(&L.tcp_open_pb, 0, sizeof L.tcp_open_pb);
    tcp_call(&L.tcp_open_pb, TCPActiveOpen);
    L.tcp_open_pb.csParam.open.ulpTimeoutValue = 10;
    L.tcp_open_pb.csParam.open.ulpTimeoutAction = 1; /* give up */
    L.tcp_open_pb.csParam.open.validityFlags = timeoutValue | timeoutAction;
    L.tcp_open_pb.csParam.open.commandTimeoutValue = 10;
    L.tcp_open_pb.csParam.open.remoteHost = ip;
    L.tcp_open_pb.csParam.open.remotePort = port;
    PBControlAsync((ParmBlkPtr)&L.tcp_open_pb);
    L.kind = 2;
    L.state = LINK_WAITING;
    L.out_n = 0;
    L.send_pb.ioResult = 0;
    return 0;
}

/* what is waiting goes out, one send at a time (MacTCP sends from our buffer, not a copy) */
static void tcp_flush(void)
{
    int n = L.out_n < (int)sizeof L.sending ? L.out_n : (int)sizeof L.sending;
    if (!n || L.send_pb.ioResult > 0 || L.state != LINK_OPEN) return;
    if (L.send_pb.ioResult < 0) {
        L.state = LINK_FAILED;
        return;
    }
    memcpy(L.sending, L.out, (size_t)n);
    memmove(L.out, L.out + n, (size_t)(L.out_n - n));
    L.out_n -= n;
    L.wds[0].length = (uint16_t)n;
    L.wds[0].ptr = (Ptr)L.sending;
    L.wds[1].length = 0;
    L.wds[1].ptr = 0;
    memset(&L.send_pb, 0, sizeof L.send_pb);
    tcp_call(&L.send_pb, TCPSend);
    L.send_pb.csParam.send.pushFlag = 1;
    L.send_pb.csParam.send.wdsPtr = (Ptr)L.wds;
    PBControlAsync((ParmBlkPtr)&L.send_pb);
}

static int tcp_poll(void)
{
    TCPiopb pb;
    if (L.state == LINK_WAITING) {
        if (L.tcp_open_pb.ioResult > 0) return LINK_WAITING;
        if (L.tcp_open_pb.ioResult != noErr) return L.state = LINK_FAILED;
        L.state = LINK_OPEN;
        L.send_pb.ioResult = 0;
        L.out_n = (int)strlen(hello); /* the relay's room: the line it reads first */
        memcpy(L.out, hello, (size_t)L.out_n);
    }
    if (L.state != LINK_OPEN) return L.state;
    memset(&pb, 0, sizeof pb);
    tcp_call(&pb, TCPStatus);
    if (PBControlSync((ParmBlkPtr)&pb) != noErr || pb.csParam.status.connectionState != TCPSEstablished) {
        /* the other end may have closed with bytes still to read */
        if (pb.ioResult != noErr || pb.csParam.status.amtUnreadData == 0) L.state = LINK_FAILED;
    }
    tcp_flush();
    return L.state;
}

static int tcp_read(uint8_t *buf, int max)
{
    TCPiopb pb;
    int n;
    memset(&pb, 0, sizeof pb);
    tcp_call(&pb, TCPStatus);
    if (PBControlSync((ParmBlkPtr)&pb) != noErr) return 0;
    n = pb.csParam.status.amtUnreadData;
    if (n <= 0) return 0;
    if (n > max) n = max;
    memset(&pb, 0, sizeof pb);
    tcp_call(&pb, TCPRcv);
    pb.csParam.receive.commandTimeoutValue = 1;
    pb.csParam.receive.rcvBuff = (Ptr)buf;
    pb.csParam.receive.rcvBuffLen = (uint16_t)n;
    if (PBControlSync((ParmBlkPtr)&pb) != noErr) return 0;
    return pb.csParam.receive.rcvBuffLen;
}

static void tcp_close(void)
{
    TCPiopb pb;
    if (!L.stream) return;
    memset(&pb, 0, sizeof pb);
    tcp_call(&pb, TCPAbort); /* also ends an open or a send still going */
    PBControlSync((ParmBlkPtr)&pb);
    memset(&pb, 0, sizeof pb);
    tcp_call(&pb, TCPRelease); /* MacTCP must not keep a buffer in this program's memory */
    PBControlSync((ParmBlkPtr)&pb);
    L.stream = 0;
}

/* ---------------------------------------------------------------- the link */

int link_poll(void)
{
    if (L.kind == 1) return at_poll();
    if (L.kind == 2) return tcp_poll();
    return LINK_NONE;
}

int link_is_host(void) { return L.host; }
int link_is_tcp(void) { return L.kind == 2; }

int link_read(uint8_t *buf, int max)
{
    if (L.state != LINK_OPEN) return 0;
    return L.kind == 1 ? at_read(buf, max) : L.kind == 2 ? tcp_read(buf, max) : 0;
}

int link_write(const uint8_t *buf, int n)
{
    if (L.state != LINK_OPEN || n <= 0) return 0;
    if (L.kind == 1) return at_write(buf, n);
    if (L.out_n + n > (int)sizeof L.out) {
        L.state = LINK_FAILED; /* the relay takes nothing: something is wrong */
        return 0;
    }
    memcpy(L.out + L.out_n, buf, (size_t)n);
    L.out_n += n;
    tcp_flush();
    return n;
}

void link_close(void)
{
    if (L.kind == 2) {
        /* give the last bytes (a goodbye) a moment to go */
        unsigned long until = TickCount() + 30;
        while (L.state == LINK_OPEN && (L.out_n || L.send_pb.ioResult > 0) && TickCount() < until) tcp_flush();
    } else if (L.kind == 1 && L.state == LINK_OPEN && L.dsp_inited) {
        /* the same over AppleTalk: removing the connection end throws away what is not sent yet */
        unsigned long until = TickCount() + 30;
        while (!at_closed() && at_pending(1) > 0 && TickCount() < until) {
        }
    }
    at_close();
    tcp_close();
    L.kind = 0;
    L.state = LINK_NONE;
    L.host = 0;
    L.peers = 0;
}

void link_drop(void)
{
    at_close();
    tcp_close();
    L.kind = 0;
    L.state = LINK_NONE;
    L.host = 0;
}

void link_quit(void)
{
    unsigned long until = TickCount() + 300;
    link_close();
    L.looking = 0;
    /* a lookup still going writes into this program's memory: let it end first */
    while (L.look_pb.ioResult > 0 && TickCount() < until) {
    }
    if (L.tcp_buf) DisposePtr(L.tcp_buf);
    L.tcp_buf = 0;
}

void link_stop_looking(void)
{
    L.looking = 0;
    L.peers = 0;
}

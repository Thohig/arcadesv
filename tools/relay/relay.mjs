#!/usr/bin/env node
// The relay for network play (docs/NATVERK.md). It pairs two players and passes their bytes on;
// it computes nothing, since both machines run the whole game in lockstep (platform/net/).
//
//   node tools/relay/relay.mjs [site folder] [--port 8660] [--tcp 8661] [--origins a,b] [--no-site]
//
// - http://<this machine>:8660/ serves the web version (build-web/site), so a browser on the
//   same wifi reaches the game and the relay at one address, without https. --no-site (on a
//   server on the internet, behind Caddy) serves nothing but /health.
// - WebSocket at /net?room=name for the web version.
// - Plain TCP on 8661 for the Mac and the SDL shell: first the line "MSNT name\n".
//
// Rooms. The first two players in a room are paired. Each then gets one byte: 1 if it came first
// (the host, who starts the game) or 2. After that every byte goes to the other one, as it came.
// When one leaves, the other is disconnected. Codes, for playing over the internet:
// - The room "*" asks for a code: the relay picks four free digits and sends 4 and the four
//   digits (ASCII) at once; the pairing byte follows when someone joins.
// - "join" (?join=1, or "MSNT 1234 join") only joins someone already waiting: if nobody waits
//   in that room the relay sends 0 and closes.
// - ?v=2 (the web version): the pairing byte is followed by one more, 1 if the other plays on
//   a Mac or the SDL shell (a 640x480 picture), 0 in a browser.
//
// Version 3 (?v=3, or "MSNT 1234 join v3 kind=mac") adds, when both players have it:
// - names: the pairing byte is followed by the other's kind (0 web, 1 Mac, 2 SDL), the length
//   of its name and the name (UTF-8, at most 24 bytes). Nobody picks a name: the relay makes one
//   up for everyone, like "Glada Ekorren", and a name= sent by an older version is not used.
//   The rooms' names ("Mossiga Gläntan") are made from their codes by the games themselves.
// - nearby players: ?near=1 (or "MSNT - near") answers at once with those who wait with a code
//   from the same public address (the same home network, most often): a count, then for each
//   the four digits, its kind, the length of its name and the name. Then the relay closes.
// - a dropped connection: the relay reads the game's frames (lockstep.h: a length byte, then
//   that many bytes) and passes on only whole ones. Right after the pairing it sends each a
//   token in a frame of its own (0x43). When one's connection breaks without the game's
//   goodbye (type 5), the other gets the frame 0x41 and the game is held for HOLD_MAX; the one
//   who dropped connects again with ?token=… (or "MSNT - v3 token=…"), gets 3, and the other
//   gets 0x42. A token not known (any more) gets 0. A game both have dropped from is held too, but
//   at most HELD_EMPTY_MAX such games at a time: past that it ends when the second one drops.
// - reports: a frame of type 0x50 (lockstep.c, net_report) is not passed on but written to the
//   log, and to the file given with --reports: when and where the games went apart, their
//   hashes and the build. No addresses or names. At most two from each player of a game and
//   REPORTS_PER_MIN a minute in all, and nothing more to a file that has grown to REPORTS_FILE_MAX.
//
// Waiting open to all (docs/planer/PLAN_MEDSPELARE.md), with v=3. Nothing here reaches a client that
// does not ask for it. On the TCP line (the Mac) the same words come without "=1":
// "MSNT - list v3 build=…", "MSNT * open v3 kind=mac build=…", "MSNT - quick v3 kind=mac build=…".
// - build=<hex>: the core's fingerprint (net_fingerprint). Only equal builds are listed for each
//   other, since unequal ones refuse to play together anyway.
// - room=*&open=1&build=…: the wait is listed. After 4 and the code the relay sends 5, the length
//   of the made-up name and the name, the one the list shows. At most OPEN_PER_IP open from one
//   address and OPEN_WAIT_MAX long; a wait that may not be open (too many, no build) waits as
//   with only the code, and gets no 5.
// - list=1&build=…: answers at once with LIST_MARK (0xA1, so that a page can tell this relay from
//   an older one, which would take list=1 for the room "msnt"), a count, and for each of at most
//   LIST_MAX open waits with that build, longest first: the four digits, its kind, flags (1: quick
//   play), seconds waited (2 bytes, big endian), the length of its name and the name. Then it
//   closes. One joins with the code, as always.
// - quick=1&build=…: quick play (quickPlay below). Paired at once with the one who has waited
//   longest, open or quick, with the same build and from another address, as when joining with
//   its code; or else it waits open itself, as with room=*&open=1 but quick (flag 1). 0 for an
//   older version, no build or OPEN_PER_IP open already; 503 past QUICK_PER_HOUR tries an hour.
// - list=1 and near=1 together: at most ASK_PER_S a second from one address (ASK_BURST at once),
//   else 503 (on TCP: closed with no answer).
//
// Phones as game pads for a big screen (?pad=…, text frames; platform/web/pad.html). Apart from
// the rooms above, and the relay computes nothing here either:
// - The screen asks with ?pad=tv and gets "c" and four free digits.
// - A phone comes with ?pad=1234. It gets "s1" or "s2" (its place: Pappa, Majken), or "x" (no
//   such screen) or "f" (two phones there already) and is closed. The screen gets "j1"/"j2".
// - A phone may name itself with &id= (16 to 64 random letters and digits, made by pad.html and
//   told to nobody). One that comes again with the same id gets the place it had, even if its
//   old connection has not been noticed gone: that one gets "r" and is closed, the screen gets
//   "1-l" for each button it held, and no "l1". Without an id: the first free place.
// - What a phone sends (at most 8 letters, a few dozen a second) goes to the screen with the
//   phone's place in front: "1+l". "p" is only a ping and goes nowhere.
// - The screen may send "P1" (the game stands still) or "P0" (it goes on): every phone gets it,
//   and so does one that comes later, for its Paus/Fortsätt button. Nothing else from the screen.
// - A phone that nothing comes from for PAD_SILENT has left. The relay pings it (a WebSocket
//   ping, which the browser itself answers) so that a page whose timers are slowed down stays.
// - A phone that leaves: the screen gets "l1"/"l2". A screen that leaves: the phones get "e".
//
// The Mac version's updates: the relay fetches the newest Mac version from the site (--mac-url,
// a folder with version.txt: "build size crc32 file") every half hour, checks its size and
// CRC-32, and keeps it in memory. "MSNT - version" answers 12 bytes (build, size, CRC-32, big
// endian; all 0 if it has none) and closes; "MSNT - update <build>" the same 12 bytes and then
// the MacBinary file, if that build is still the newest (else 12 zero bytes). The Mac cannot
// fetch https itself. --mac-url none turns it off.
// An old Mac's own browser cannot open https pages either: /mac is a plain page it can show,
// with the BinHex file (/mac/midsommarnattens-tjuv.hqx) to fetch, also on a relay with --no-site.
//
// A few limits keep a relay open to the internet in check (below): connections per address (IPv6
// per /64, the phones' too), bytes a second (pings too), what is kept before the pairing (EARLY_MAX) and what
// may wait to go out to one who does not read (SENDQ_MAX). Nothing else is stored.
// Node only: no packages.
import http from 'node:http';
import net from 'node:net';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import crypto from 'node:crypto';

const args = process.argv.slice(2);
const opt = (name, def) => { const i = args.indexOf(name); return i >= 0 ? args.splice(i, 2)[1] : def; };
const flag = name => { const i = args.indexOf(name); if (i >= 0) args.splice(i, 1); return i >= 0; };
const HTTP_PORT = +opt('--port', process.env.MSNT_PORT || 8660), TCP_PORT = +opt('--tcp', process.env.MSNT_TCP || 8661);
const HTTP_HOST = opt('--listen', process.env.MSNT_LISTEN || ''); // 127.0.0.1 behind Caddy
const ORIGINS = (opt('--origins', process.env.MSNT_ORIGINS || '')).split(',').map(s => s.trim()).filter(Boolean);
const NO_SITE = flag('--no-site') || process.env.MSNT_NO_SITE === '1';
const REPORTS = opt('--reports', process.env.MSNT_REPORTS || '');
const MAC_URL = opt('--mac-url', process.env.MSNT_MAC_URL || 'https://thohig.github.io/arcadesv/mac/');
const SITE = path.resolve(args[0] || new URL('../../build-web/site', import.meta.url).pathname);

// MSNT_TIME_SCALE shortens every time limit below, only for tools/relay/relay_test.mjs
const T = +process.env.MSNT_TIME_SCALE || 1;
const MAX_CONNS = 400, MAX_PER_IP = 12; // MAX_PER_IP counts the phones' and screens' connections too
const WAIT_MAX = 30 * 60e3 * T, IDLE_MAX = 120e3 * T;
// MSNT_BYTES_PER_S raises the rate, only for tools/relay/relay_test.mjs (a send queue filled at once)
const BYTES_PER_S = +process.env.MSNT_BYTES_PER_S || 16384, BYTES_BURST = Math.max(65536, BYTES_PER_S);
// at most this much kept from one who has no partner yet, and waiting to go out to one who does
// not read: past it the connection is closed, so that nobody can fill the relay's memory
const EARLY_MAX = 65536, SENDQ_MAX = 256 * 1024;
const SHUT_AFTER = 2000; // a socket the relay has closed its half of: let go after this, whatever the other end does
const HOLD_MAX = 60e3 * T, NEAR_MAX = 8;
// held games nobody is in any more: no connection stands for them, so MAX_CONNS does not bound them
const HELD_EMPTY_MAX = 256;
// reports (0x50) written: from each player of a game, a minute from all games together, and the
// size past which nothing more goes to the --reports file (the log gets them still)
const REPORTS_PER_SEAT = 2, REPORTS_PER_MIN = 60, REPORTS_FILE_MAX = 4 << 20;
// waiting open to all (docs/planer/PLAN_MEDSPELARE.md): at most 2 a public address, 10 minutes, 8 in
// the list; the list and the nearby list asked for at most 3 times a second (6 at once)
const OPEN_PER_IP = 2, OPEN_WAIT_MAX = 10 * 60e3 * T, LIST_MAX = 8, LIST_MARK = 0xA1;
const ASK_PER_S = 3, ASK_BURST = 6;
// quick play: at most 30 tries an hour from one address
const QUICK_PER_HOUR = 30, HOUR = 3600e3 * T;
// codes guessed wrong (a join or a phone with nobody there, or waiting in a four-digit room one was
// not given): at most 10 a minute from one address, else 503 (on TCP: 0); so that nobody can try
// the 9000 codes. The Mac version's file: at most 6 times an hour from one address.
const MISS_PER_MIN = 10, MAC_PER_HOUR = 6;
const isCode = room => /^\d{4}$/.test(room);
const F_BYE = 5, F_LOST = 0x41, F_BACK = 0x42, F_TOKEN = 0x43, F_REPORT = 0x50;
const KINDS = { web: 0, mac: 1, sdl: 2 };

// ---------- pairing ----------
const waiting = new Map(); // room -> a player alone in it
const players = new Set();
const perIp = new Map();
let pairs = 0;
const log = m => console.log(new Date().toISOString().slice(11, 19), m);
// The address limits count by: IPv4 per address, IPv6 per /64 (one home network, or one server,
// has a whole /64 of its own to pick from)
function netKey(a) {
  a = String(a || '?').replace(/^::ffff:(?=\d+\.)/i, '').split('%')[0].toLowerCase();
  if (!a.includes(':')) return a;
  const [l, r] = a.split('::'), L = l ? l.split(':') : [];
  const all = r === undefined ? L : [...L, ...Array(Math.max(0, 8 - L.length - (r ? r.split(':').length : 0))).fill('0'), ...(r ? r.split(':') : [])];
  return all.slice(0, 4).map(h => (parseInt(h, 16) || 0).toString(16)).join(':') + '::/64';
}
const ipTake = ip => { if ((perIp.get(ip) || 0) >= MAX_PER_IP) return false; perIp.set(ip, (perIp.get(ip) || 0) + 1); return true; };
const ipFree = ip => { const n = (perIp.get(ip) || 1) - 1; if (n) perIp.set(ip, n); else perIp.delete(ip); };
// a write, unless too much already waits to go out (a reader that does not read): then closed
function sendOrDrop(sock, d) {
  if (sock.destroyed) return;
  if (sock.writableLength > SENDQ_MAX) { log('a connection does not read: closed'); sock.destroy(); return; }
  sock.write(d);
}
// The last words to a WebSocket, and then it is closed. The HTTP server leaves an upgraded socket
// half open, and one whose other end never closes its half would stay here for ever, counted
// nowhere: so it is let go after a moment, when the words have had time to go out.
function shut(sock, last) {
  if (sock.destroyed || sock.shutting) return;
  sock.shutting = true;
  if (last) sock.end(last); else sock.end();
  sock.on('end', () => sock.destroy());
  setTimeout(() => sock.destroy(), SHUT_AFTER).unref();
}
const roomName = s => (s || 'msnt').replace(/[^\w*-]/g, '').slice(0, 24) || 'msnt';
// everyone's name is made up, like "Glada Ekorren"; nobody picks one. 25 words and 30 beings of the
// meadow and the forest: 750 names, none longer than 20 letters (24 bytes in the frames), only
// letters the games' font has, and none of the game's own figures or creatures (Näcken, kråkorna …)
const ADJ = ['Glada', 'Snabba', 'Modiga', 'Sömniga', 'Lustiga', 'Kloka', 'Busiga', 'Tysta', 'Pigga', 'Snälla', 'Nyfikna', 'Lilla',
  'Mossiga', 'Daggiga', 'Gröna', 'Ludna', 'Kvicka', 'Blyga', 'Vilda', 'Lugna', 'Prickiga', 'Mjuka', 'Raska', 'Rufsiga', 'Yra'];
const NOUN = ['Ekorren', 'Igelkotten', 'Grodan', 'Ugglan', 'Räven', 'Haren', 'Älgen', 'Fjärilen', 'Humlan', 'Trasten', 'Grävlingen', 'Skatan',
  'Göken', 'Bävern', 'Tranan', 'Lärkan', 'Myran', 'Snigeln', 'Nyckelpigan', 'Sländan', 'Abborren', 'Gäddan', 'Mullvaden',
  'Svanen', 'Bofinken', 'Rådjuret', 'Ödlan', 'Lommen', 'Rödhaken', 'Hackspetten'];
const madeUp = () => `${ADJ[crypto.randomInt(ADJ.length)]} ${NOUN[crypto.randomInt(NOUN.length)]}`;
const nameBytes = p => Buffer.from(p.pname || (p.pname = madeUp()), 'utf8');
// the one who comes second never gets the same name as the one waiting
const unlike = (p, o) => { nameBytes(o); for (let i = 0; i < 20 && nameBytes(p) && p.pname === o.pname; i++) p.pname = madeUp(); };
const games = new Map(); // token -> the game a held or playing v3 pair is in
let held = 0;
const emptyGames = new Set(); // the held games both have dropped from, at most HELD_EMPTY_MAX

function freeCode() {
  for (let i = 0; i < 200; i++) {
    const c = String(1000 + crypto.randomInt(9000));
    if (!waiting.has(c)) return c;
  }
  return null;
}

// ---------- the big screen's phones (?pad=) ----------
const pads = new Map(); // code -> { tv, phones: [null, null], ids: whose each place is, or was last }
const PAD_MAX = 200, PAD_IDLE = 30 * 60e3, PAD_PER_S = 60;
const PAD_SILENT = 50e3 * T, PAD_PING = 20e3 * T; // the phones
let padConns = 0;
function freePadCode() {
  for (let i = 0; i < 200; i++) {
    const c = String(1000 + crypto.randomInt(9000));
    if (!pads.has(c)) return c;
  }
  return null;
}
// c: a connection with send(text), close(); want: 'tv' or a code; id: the phone's own, or null
function padArrive(c, want, id) {
  if (want === 'tv') {
    const code = freePadCode();
    if (!code) { c.send('x'); c.close(); return; }
    const room = { tv: c, phones: [null, null], ids: [null, null] };
    pads.set(code, room);
    c.send('c' + code);
    // its pings, and whether the game stands still (P1) or goes on (P0), for the phones' Paus button
    c.onText = t => {
      if (t !== 'P1' && t !== 'P0') return;
      room.paused = t;
      for (const ph of room.phones) if (ph) ph.send(t);
    };
    c.onGone = () => {
      room.closed = true;
      pads.delete(code);
      for (const ph of room.phones) if (ph) { ph.send('e'); ph.close(); }
    };
    log(`skärm ${code}`);
    return;
  }
  const room = pads.get(String(want).replace(/\D/g, '').slice(0, 4));
  if (!room) { miss(c.ip); c.send('x'); c.close(); return; }
  let slot = id ? room.ids.indexOf(id) : -1; // the place it had, free or held by its old connection
  if (slot < 0) slot = room.phones.indexOf(null);
  if (slot < 0) { c.send('f'); c.close(); return; }
  const old = room.phones[slot], held = new Set(); // the buttons down
  room.phones[slot] = c;
  room.ids[slot] = id;
  c.send('s' + (slot + 1));
  if (room.paused) c.send(room.paused);
  if (old) { // its buttons up, and it says no more
    old.onText = () => {};
    old.letGo();
    old.send('r');
    old.close();
  } else room.tv.send('j' + (slot + 1));
  c.letGo = () => { for (const k of held) room.tv.send((slot + 1) + '-' + k); };
  let budget = PAD_PER_S, at = Date.now();
  c.onText = t => {
    const now = Date.now();
    budget = Math.min(PAD_PER_S, budget + (now - at) * PAD_PER_S / 1000);
    at = now;
    if (budget < 1) return; // too many: dropped
    budget--;
    if (t === 'p' || !/^[+-]?[a-z]{1,7}$/.test(t)) return;
    if (t[0] === '+') held.add(t[1]);
    else if (t[0] === '-') held.delete(t[1]);
    room.tv.send((slot + 1) + t);
  };
  c.onGone = () => {
    if (room.phones[slot] !== c) return;
    room.phones[slot] = null;
    if (!room.closed) room.tv.send('l' + (slot + 1));
  };
}
// A WebSocket of text frames for the pads (the players' own above are binary)
function padSocket(req, sock, key, want, ip, id) {
  if (padConns >= PAD_MAX || !ipTake(ip)) { shut(sock, 'HTTP/1.1 503 Service Unavailable\r\n\r\n'); return; }
  padConns++;
  const accept = crypto.createHash('sha1').update(key + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  sock.write(`HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ${accept}\r\n\r\n`);
  sock.setNoDelay(true);
  const frame = (op, d) => sendOrDrop(sock, Buffer.concat([Buffer.from([0x80 | op, d.length]), d]));
  let gone = false, idle = null;
  const c = {
    ip,
    send: t => frame(1, Buffer.from(t, 'utf8')),
    close: () => { frame(8, Buffer.alloc(0)); shut(sock); },
    onText: () => {}, onGone: () => {},
  };
  const touch = () => { clearTimeout(idle); idle = setTimeout(() => sock.destroy(), want === 'tv' ? PAD_IDLE : PAD_SILENT); };
  touch();
  const ping = want === 'tv' ? null : setInterval(() => { if (sock.writable) frame(9, Buffer.alloc(0)); }, PAD_PING);
  let buf = Buffer.alloc(0), tokens = BYTES_BURST, filled = Date.now();
  sock.on('data', d => {
    buf = Buffer.concat([buf, d]);
    for (;;) {
      if (buf.length < 2) return;
      const op = buf[0] & 15, masked = buf[1] & 128, n = buf[1] & 127;
      if (n > 125) { sock.destroy(); return; } // a pad's words are short
      const at = masked ? 6 : 2;
      if (buf.length < at + n) return;
      // the same bytes a second as a player, counted on whole frames (the pings too)
      const now = Date.now();
      tokens = Math.min(BYTES_BURST, tokens + (now - filled) * BYTES_PER_S / 1000) - at - n;
      filled = now;
      if (tokens < 0) { sock.destroy(); return; }
      const body = Buffer.from(buf.subarray(at, at + n));
      if (masked) for (let i = 0; i < n; i++) body[i] ^= buf[2 + (i & 3)];
      buf = buf.subarray(at + n);
      touch();
      if (op === 1) c.onText(body.toString('utf8'));
      else if (op === 8) { shut(sock); return; }
      else if (op === 9) frame(10, body);
    }
  });
  const end = () => { if (gone) return; gone = true; padConns--; ipFree(ip); clearTimeout(idle); clearInterval(ping); c.onGone(); };
  // the HTTP server leaves an upgraded socket half open: a browser gone without a close frame
  // (a crashed tab, or Caddy letting go) would otherwise stay here
  sock.on('end', () => sock.destroy());
  sock.on('close', end);
  sock.on('error', () => {});
  padArrive(c, want, id);
}

// A player: send(bytes), close(), and onData/onClose set here.
function arrive(room, p, join) {
  if (room === '*') {
    const code = freeCode();
    if (!code) { p.send(Buffer.from([0])); p.close(); return; }
    room = code;
    p.invited = true;
    p.send(Buffer.concat([Buffer.from([4]), Buffer.from(code, 'latin1')]));
    // open to all: listed under its made-up name, which it is told (5, length, name). Too many
    // open from one address, or no build: it waits as with only the code, and is not told.
    if (p.wantOpen && p.v >= 3 && p.build && openFrom(p.ip) < OPEN_PER_IP) {
      p.open = true;
      nameBytes(p);
      for (let i = 0; i < 20 && [...waiting.values()].some(w => w !== p && w.open && w.pname === p.pname); i++) p.pname = madeUp(); // (not twice in the list)
      const nb = nameBytes(p);
      p.send(Buffer.concat([Buffer.from([5, nb.length]), nb]));
    }
  }
  const other = waiting.get(room);
  if (!other || other.closed) {
    if (join || (isCode(room) && !p.invited)) miss(p.ip);
    if (join) { // nobody waits with that code
      log(`${p.name} found nobody in "${room}"`);
      p.send(Buffer.from([0]));
      p.close();
      return;
    }
    waiting.set(room, p);
    p.room = room;
    p.onClose = () => { if (waiting.get(room) === p) waiting.delete(room); };
    log(`${p.name} waits in "${room}"`);
    return;
  }
  waiting.delete(room);
  pairs++;
  log(`${other.name} and ${p.name} play in "${room}"`);
  unlike(p, other);
  const hello = (role, me, o) => me.v >= 3 ? Buffer.concat([Buffer.from([role, KINDS[o.kind] || 0, nameBytes(o).length]), nameBytes(o)])
    : me.v >= 2 ? Buffer.from([role, o.kind !== 'web' ? 1 : 0]) : Buffer.from([role]);
  other.send(hello(1, other, p));
  p.send(hello(2, p, other));
  if (other.v >= 3 && p.v >= 3) { startGame(room, other, p); return; }
  other.mate = p; p.mate = other;
  for (const [a, b] of [[other, p], [p, other]]) {
    a.onData = d => b.send(d);
    a.onClose = () => { log(`${a.name} left "${room}"`); b.close(); };
    for (const d of a.early) b.send(d); // anything sent before the pairing
    a.early = null;
  }
}

// ---------- version 3: whole frames, a game held for a dropped connection, reports ----------
const frameOf = (type, body = Buffer.alloc(0)) => Buffer.concat([Buffer.from([body.length + 1, type]), body]);

function startGame(room, a, b) {
  const g = { room, seat: [a, b], token: [], since: [0, 0], reports: [0, 0] };
  for (let i = 0; i < 2; i++) {
    const t = crypto.randomBytes(12).toString('base64url').slice(0, 16);
    g.token[i] = t;
    games.set(t, g);
  }
  for (let i = 0; i < 2; i++) seat(g, i, g.seat[i]);
  for (let i = 0; i < 2; i++) g.seat[i].send(frameOf(F_TOKEN, Buffer.from(g.token[i], 'latin1')));
}

// p takes seat i of the game: its whole frames go to the other seat, while that one is there
function seat(g, i, p) {
  g.seat[i] = p;
  g.since[i] = 0;
  p.game = g; p.seatNo = i;
  p.mate = g.seat[1 - i];
  if (p.mate) p.mate.mate = p;
  let buf = Buffer.alloc(0);
  p.onData = d => {
    buf = buf.length ? Buffer.concat([buf, d]) : d;
    let at = 0;
    while (buf.length - at >= 1 && buf.length - at >= 1 + buf[at]) {
      const n = buf[at];
      if (!n) { p.close(); return; }
      const f = buf.subarray(at, at + 1 + n), type = f[1];
      at += 1 + n;
      if (type === F_REPORT) report(g, p, f.subarray(2));
      else if (type >= F_LOST && type <= F_TOKEN) continue; // the relay's own: not from a player
      else {
        if (type === F_BYE) p.bye = true;
        const o = g.seat[1 - i];
        if (o && !o.closed) o.send(Buffer.from(f));
      }
    }
    buf = buf.subarray(at);
  };
  p.onClose = () => {
    if (g.seat[i] !== p) return; // (taken over by a new connection)
    const o = g.seat[1 - i];
    if (p.bye || p.replaced) { endGame(g, `${p.name} left "${g.room}"`); return; }
    // both gone: held all the same, until the sweep below lets it go; but not more such games than
    // HELD_EMPTY_MAX, since nothing else bounds how many a client could leave behind
    if (!o && emptyGames.size >= HELD_EMPTY_MAX) { endGame(g, `both dropped in "${g.room}"`); return; }
    g.seat[i] = null;
    g.since[i] = Date.now();
    held++;
    log(`${p.name} dropped in "${g.room}": held`);
    if (!o) emptyGames.add(g);
    else if (!o.closed) o.send(frameOf(F_LOST));
  };
  const early = p.early;
  p.early = null;
  if (early) for (const d of early) p.onData(d);
}

function endGame(g, why) {
  if (g.over) return;
  g.over = true;
  log(why);
  for (const t of g.token) games.delete(t);
  emptyGames.delete(g);
  for (let i = 0; i < 2; i++) {
    if (g.since[i]) held--;
    g.since[i] = 0;
    const q = g.seat[i];
    g.seat[i] = null;
    if (q && !q.closed) q.close();
  }
}

// a connection with a token: the seat it had, if the game still holds it
function comeBack(token, p) {
  const g = games.get(token);
  if (!g || g.over) { p.send(Buffer.from([0])); p.close(); return; }
  const i = g.token.indexOf(token), old = g.seat[i];
  if (old && !old.closed) { old.replaced = true; old.onClose = null; old.close(); } // (the old one had not been noticed gone)
  if (g.since[i]) held--;
  emptyGames.delete(g);
  p.send(Buffer.from([3]));
  seat(g, i, p);
  log(`${p.name} came back to "${g.room}"`);
  const o = g.seat[1 - i];
  if (o && !o.closed) o.send(frameOf(F_BACK));
  else p.send(frameOf(F_LOST)); // the other is away too
}

let reportsAt = 0, reportsNow = 0; // the minute being counted, and the reports written in it
let reportsBytes = 0; // the size of the --reports file, with what has been added to it
if (REPORTS) try { reportsBytes = fs.statSync(REPORTS).size; } catch { /* not there yet */ }
function report(g, p, b) {
  if (b.length < 24) return;
  // a game goes apart once, and each side says so once: more than that is not written anywhere
  if (g.reports[p.seatNo] >= REPORTS_PER_SEAT) return;
  g.reports[p.seatNo]++;
  // and a new game costs only two connections: so not more a minute from all of them either
  const now = Date.now();
  if (now - reportsAt > 60e3 * T) { reportsAt = now; reportsNow = 0; }
  if (++reportsNow > REPORTS_PER_MIN) {
    if (reportsNow === REPORTS_PER_MIN + 1) log(`more than ${REPORTS_PER_MIN} reports a minute: the rest are not written`);
    return;
  }
  const u = k => b.readUInt32BE(k);
  const kinds = g.seat.map(q => q ? q.kind : '?');
  const r = { time: new Date().toISOString(), step: u(0), hash: u(4).toString(16), other_hash: u(8).toString(16),
    build: u(12).toString(16), level: '0x' + u(16).toString(16), host: u(20) === 1, kinds };
  log(`report: ${JSON.stringify(r)}`);
  if (!REPORTS || reportsBytes >= REPORTS_FILE_MAX) return;
  const line = JSON.stringify(r) + '\n';
  reportsBytes += Buffer.byteLength(line);
  if (reportsBytes >= REPORTS_FILE_MAX) log(`${REPORTS} is full (${REPORTS_FILE_MAX} bytes): reports go only to the log from now on`);
  fs.appendFile(REPORTS, line, () => {});
}

// those who wait with a code from the same address, for the nearby list
function nearby(ip) {
  const out = [];
  for (const [room, w] of waiting) {
    if (out.length >= NEAR_MAX) break;
    if (w.closed || w.ip !== ip || !w.invited || w.v < 3) continue;
    const nb = nameBytes(w);
    out.push(Buffer.concat([Buffer.from(room, 'latin1'), Buffer.from([KINDS[w.kind] || 0, nb.length]), nb]));
  }
  return Buffer.concat([Buffer.from([out.length]), ...out]);
}

// ---------- waiting open to all, and the list of them ----------
const openFrom = ip => { let n = 0; for (const w of waiting.values()) if (w.open && !w.closed && w.ip === ip) n++; return n; };
// the core's fingerprint (net_fingerprint), in hex: only equal builds are listed for each other
const buildOf = s => /^[0-9a-f]{1,8}$/i.test(s || '') ? s.toLowerCase().replace(/^0+(?=.)/, '') : null;
// Those who wait open with the same build, longest first: LIST_MARK, a count, then for each the
// four digits, its kind, flags (1: quick play), seconds waited (2 bytes) and its name. Made
// again at most once a second for each build.
const lists = new Map(); // build -> { at, buf }
function listing(build) {
  if (!build) return Buffer.from([LIST_MARK, 0]);
  const now = Date.now(), had = lists.get(build);
  if (had && now - had.at < 1000) return had.buf;
  const rows = [...waiting].filter(([, w]) => w.open && !w.closed && w.build === build)
    .sort((a, b) => a[1].since - b[1].since).slice(0, LIST_MAX)
    .map(([room, w]) => {
      const nb = nameBytes(w), s = Math.min(65535, Math.floor((now - w.since) / 1000));
      return Buffer.concat([Buffer.from(room, 'latin1'), Buffer.from([KINDS[w.kind] || 0, w.quick ? 1 : 0, s >> 8, s & 255, nb.length]), nb]);
    });
  const buf = Buffer.concat([Buffer.from([LIST_MARK, rows.length]), ...rows]);
  if (lists.size > 64) lists.clear();
  lists.set(build, { at: now, buf });
  return buf;
}
// Quick play: paired at once with the one who has waited longest, open or in the queue, with the
// same build and from another address; or else it waits open itself, as quick (flag 1 in the list).
// The one who waited is the host, as always. 0 and closed when it cannot (an older version, no
// build, or already OPEN_PER_IP open from its address).
function quickPlay(p) {
  if (p.v < 3 || !p.build) { p.send(Buffer.from([0])); p.close(); return; }
  let best = null;
  for (const [room, w] of waiting)
    if (w.open && !w.closed && w.build === p.build && w.ip !== p.ip && (!best || w.since < best[1].since)) best = [room, w];
  if (best) { arrive(best[0], p, true); return; }
  if (openFrom(p.ip) >= OPEN_PER_IP) { p.send(Buffer.from([0])); p.close(); return; }
  p.quick = true;
  p.wantOpen = true;
  arrive('*', p, false);
}
// at most n times an hour from one address: map is ip -> the times of its tries this last hour
function perHour(map, ip, n) {
  const now = Date.now(), t = (map.get(ip) || []).filter(at => now - at < HOUR);
  map.set(ip, t);
  if (t.length >= n) return false;
  t.push(now);
  return true;
}
const quicks = new Map(), macGets = new Map();
const quickOk = ip => perHour(quicks, ip, QUICK_PER_HOUR);
// codes guessed wrong: missOk before trying one, miss when nobody was there
const misses = new Map(); // ip -> { tokens, at }
function missLeft(ip) {
  const now = Date.now(), m = misses.get(ip) || { tokens: MISS_PER_MIN, at: now };
  m.tokens = Math.min(MISS_PER_MIN, m.tokens + (now - m.at) * MISS_PER_MIN / (60e3 * T));
  m.at = now;
  misses.set(ip, m);
  return m;
}
const missOk = ip => missLeft(ip).tokens >= 1;
const miss = ip => { missLeft(ip).tokens--; };

// the list and the nearby list: a few times a second from one address at most
const asks = new Map(); // ip -> { tokens, at }
function askOk(ip) {
  const now = Date.now(), a = asks.get(ip) || { tokens: ASK_BURST, at: now };
  a.tokens = Math.min(ASK_BURST, a.tokens + (now - a.at) * ASK_PER_S / 1000);
  a.at = now;
  asks.set(ip, a);
  if (a.tokens < 1) return false;
  a.tokens--;
  return true;
}

// Returns null when this address may not connect now.
function player(name, ip, kind) {
  if (players.size >= MAX_CONNS || !ipTake(ip)) return null;
  const now = Date.now();
  const p = { name, ip, kind, v: 1, pname: '', room: null, mate: null, closed: false, early: [], onData: null, onClose: null,
    since: now, last: now, tokens: BYTES_BURST, filled: now };
  players.add(p);
  // n bytes came from it: false, and closed, when that is more than it may send
  p.spend = n => {
    const t = Date.now();
    p.tokens = Math.min(BYTES_BURST, p.tokens + (t - p.filled) * BYTES_PER_S / 1000);
    p.filled = t;
    if ((p.tokens -= n) >= 0) return true;
    log(`${p.name} sends too much`);
    p.close();
    return false;
  };
  p.data = d => {
    if (!p.spend(d.length)) return;
    p.last = p.filled;
    if (p.onData) p.onData(d);
    else if (p.early) {
      if ((p.earlyBytes = (p.earlyBytes || 0) + d.length) > EARLY_MAX) { log(`${p.name} sends too much before the pairing`); p.close(); return; }
      p.early.push(d);
    }
  };
  p.gone = () => {
    if (p.closed) return;
    p.closed = true;
    players.delete(p);
    ipFree(ip);
    if (p.onClose) p.onClose();
  };
  return p;
}

// Let go of a player alone too long, and of a pair where nothing has come for a while.
setInterval(() => {
  const now = Date.now();
  for (const p of players) {
    if (p.game) { // a v3 game: quiet both ways, or held for one who has not come back
      const g = p.game, o = g.seat[1 - p.seatNo];
      if (o && now - Math.max(p.last, o.last) > IDLE_MAX) endGame(g, `"${g.room}" let go (quiet)`);
      else if (g.since[1 - p.seatNo] && now - g.since[1 - p.seatNo] > HOLD_MAX) endGame(g, `"${g.room}" let go (did not come back)`);
      continue;
    }
    if (p.mate ? now - Math.max(p.last, p.mate.last) > IDLE_MAX : now - p.since > (p.open ? OPEN_WAIT_MAX : WAIT_MAX)) {
      log(`${p.name} let go (${p.mate ? 'quiet' : 'waited too long'})`);
      p.close();
    }
  }
  for (const g of emptyGames) // a game where both dropped
    if (now - Math.max(g.since[0], g.since[1]) > HOLD_MAX) endGame(g, `"${g.room}" let go (nobody came back)`);
  for (const [ip, a] of asks) if (now - a.at > ASK_BURST / ASK_PER_S * 1000) asks.delete(ip); // (full again)
  for (const map of [quicks, macGets]) for (const [ip, t] of map) if (!t.length || now - t[t.length - 1] > HOUR) map.delete(ip);
  for (const [ip, m] of misses) if (now - m.at > 60e3 * T) misses.delete(ip); // (full again)
}, Math.max(10, 5e3 * T)).unref();

// ---------- the Mac version's updates ----------
const CRC_TABLE = Array.from({ length: 256 }, (_, i) => { let c = i; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; });
const crc32 = b => { let c = 0xFFFFFFFF; for (let i = 0; i < b.length; i++) c = CRC_TABLE[(c ^ b[i]) & 0xFF] ^ (c >>> 8); return (c ^ 0xFFFFFFFF) >>> 0; };
let macRelease = null; // { build, size, crc, data, hqx }
let macFetching = 0; // files being sent now
const MAC_SENDS_MAX = 4;
function macHead(r) {
  const h = Buffer.alloc(12);
  if (r) { h.writeUInt32BE(r.build, 0); h.writeUInt32BE(r.size, 4); h.writeUInt32BE(r.crc, 8); }
  return h;
}
async function macCheck() {
  if (MAC_URL === 'none') return;
  try {
    const base = MAC_URL.endsWith('/') ? MAC_URL : MAC_URL + '/';
    const v = await fetch(base + 'version.txt', { cache: 'no-store' });
    if (!v.ok) return;
    const [build, size, crc, file] = (await v.text()).trim().split(/\s+/);
    const b = +build, s = +size, c = parseInt(crc, 16) >>> 0;
    if (!(b > 0) || !(s > 128) || !/^[\w.-]+$/.test(file || '') || (macRelease && macRelease.build > b)) return;
    const hqxUrl = base + file.replace(/\.bin$/, '.hqx');
    if (macRelease && macRelease.build === b) { // the same build: only its .hqx again, if that did not come last time
      if (macRelease.hqx) return;
      const h = await fetch(hqxUrl, { cache: 'no-store' });
      if (h.ok) { macRelease.hqx = Buffer.from(await h.arrayBuffer()); log(`Mac version ${b}: the .hqx for /mac came now`); }
      return;
    }
    const f = await fetch(base + file, { cache: 'no-store' });
    if (!f.ok) return;
    const data = Buffer.from(await f.arrayBuffer());
    if (data.length !== s || crc32(data) !== c) { log(`Mac version ${b}: the file does not match version.txt`); return; }
    const h = await fetch(hqxUrl, { cache: 'no-store' });
    const hqx = h.ok ? Buffer.from(await h.arrayBuffer()) : null;
    macRelease = { build: b, size: s, crc: c, data, hqx };
    log(`Mac version ${b} (${s} bytes) ready to hand out${hqx ? '' : ', but not its .hqx for /mac: asked for again next time'}`);
  } catch (e) { log(`Mac version: ${e.message}`); }
}
macCheck();
setInterval(macCheck, 30 * 60e3 * T).unref();
// the page for an old Mac's browser: HTML 3.2, the letters as entities, nothing it cannot show
const MAC_PAGE = `<html><head><title>Midsommarnattens tjuv</title></head>
<body bgcolor="#f4eedf" text="#2a2420" link="#a8322a" vlink="#a8322a">
<h1><i>Midsommarnattens tjuv</i></h1>
<p>En saga om en midsommarnatt, f&ouml;r en eller tv&aring;. F&ouml;r Macar med PowerPC och Mac OS 7.5 till 9.</p>
<p><b><a href="/mac/midsommarnattens-tjuv.hqx">H&auml;mta spelet (BinHex, ungef&auml;r 10 MB)</a></b></p>
<ol>
<li>H&auml;mta filen. Dubbelklicka p&aring; den om den inte packas upp av sig sj&auml;lv: StuffIt Expander packar upp spelet.</li>
<li>Dra <i>Midsommarnattens tjuv</i> till h&aring;rddisken och dubbelklicka.</li>
</ol>
<p>Det beh&ouml;vs minst 7 MB ledigt minne (helst 8) och 12 MB p&aring; h&aring;rddisken.
F&ouml;r spel &ouml;ver n&auml;tet: MacTCP eller Open Transport.</p>
<p>Spelet fr&aring;gar sj&auml;lv efter nya versioner, i titelmenyn.</p>
</body></html>
`;
function macPage(u, res, ip) {
  if (u.pathname === '/mac' || u.pathname === '/mac/') {
    res.writeHead(200, { 'Content-Type': 'text/html; charset=iso-8859-1', 'Cache-Control': 'no-store' });
    res.end(macRelease && macRelease.hqx ? MAC_PAGE : MAC_PAGE.replace(/<p><b>.*<\/b><\/p>/, '<p>Spelet finns inte h&auml;r just nu. F&ouml;rs&ouml;k igen om en stund.</p>'));
    return true;
  }
  if (u.pathname === '/mac/midsommarnattens-tjuv.hqx' && macRelease && macRelease.hqx) {
    if (!perHour(macGets, ip, MAC_PER_HOUR)) {
      res.writeHead(429, { 'Content-Type': 'text/plain; charset=iso-8859-1', 'Retry-After': '3600' });
      res.end(Buffer.from('F\xf6r m\xe5nga h\xe4mtningar. F\xf6rs\xf6k igen om en timme.', 'latin1'));
      return true;
    }
    res.writeHead(200, { 'Content-Type': 'application/mac-binhex40', 'Content-Length': macRelease.hqx.length,
      'Content-Disposition': 'attachment; filename="midsommarnattens-tjuv.hqx"' });
    res.end(macRelease.hqx);
    return true;
  }
  return false;
}
function macSend(sock, want, ip) {
  const r = macRelease && macRelease.build === want && macFetching < MAC_SENDS_MAX && perHour(macGets, ip, MAC_PER_HOUR) ? macRelease : null;
  if (!r) { sock.end(macHead(null)); return; }
  macFetching++;
  sock.once('close', () => macFetching--);
  sock.write(macHead(r));
  sock.end(r.data);
}

// ---------- TCP: the Mac and the SDL shell ----------
net.createServer(sock => {
  sock.setNoDelay(true);
  const ip = netKey(sock.remoteAddress);
  const p = player(`tcp ${ip}`, ip, 'mac');
  if (!p) { sock.destroy(); return; }
  p.send = d => sendOrDrop(sock, d);
  p.close = () => sock.destroy();
  let head = Buffer.alloc(0);
  sock.on('data', d => {
    if (head) {
      head = Buffer.concat([head, d]);
      const nl = head.indexOf(10);
      if (nl < 0) { if (head.length > 64) sock.destroy(); return; }
      const line = head.subarray(0, nl).toString('latin1').trim().split(/\s+/);
      const rest = head.subarray(nl + 1);
      head = null;
      if (line[0] !== 'MSNT') { sock.destroy(); return; }
      const w = line.slice(2), kv = k => { const e = w.find(x => x.startsWith(k + '=')); return e ? e.slice(k.length + 1) : null; };
      if (w.includes('near')) { if (askOk(ip)) p.send(nearby(ip)); sock.end(); return; }
      if (w.includes('list')) { if (askOk(ip)) p.send(listing(buildOf(kv('build')))); sock.end(); return; }
      if (w[0] === 'version') { sock.end(macHead(macRelease)); return; }
      if (w[0] === 'update') { macSend(sock, +w[1], ip); return; }
      if (w.includes('v3')) p.v = 3;
      if (kv('kind') === 'sdl') p.kind = 'sdl';
      p.build = buildOf(kv('build'));
      p.wantOpen = w.includes('open');
      if (kv('token') && p.v >= 3) comeBack(kv('token'), p);
      else if (w.includes('quick')) {
        if (!quickOk(ip)) { p.send(Buffer.from([0])); sock.end(); return; } // (the web gets 503)
        quickPlay(p);
      }
      else if ((w.includes('join') || isCode(roomName(line[1]))) && !missOk(ip)) { p.send(Buffer.from([0])); sock.end(); return; }
      else arrive(roomName(line[1]), p, w.includes('join'));
      if (rest.length) p.data(rest);
      return;
    }
    p.data(d);
  });
  sock.on('close', p.gone);
  sock.on('error', () => {});
}).listen(TCP_PORT);

// ---------- HTTP: the web site, the WebSocket at /net, and /health ----------
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.mjs': 'text/javascript',
  '.wasm': 'application/wasm', '.css': 'text/css', '.png': 'image/png', '.svg': 'image/svg+xml', '.json': 'application/json' };
// behind Caddy every connection comes from this machine: the real address is in the header
const clientIp = req => {
  const a = req.socket.remoteAddress || '?';
  const local = a === '127.0.0.1' || a === '::1' || a === '::ffff:127.0.0.1';
  return local && req.headers['x-forwarded-for'] ? String(req.headers['x-forwarded-for']).split(',')[0].trim() : a;
};
// a request target that is not a URL (e.g. 'http://[' or '//x:99999/net') must not stop the relay
const parseUrl = s => { try { return new URL(s, 'http://x'); } catch { return null; } };
const server = http.createServer((req, res) => {
  const u = parseUrl(req.url);
  if (!u) { res.writeHead(400).end(); return; }
  if (u.pathname === '/health') {
    // (server/msnt-relay-update reads connections and held here: it starts the relay anew only when both are 0)
    let paired = 0;
    for (const p of players) if (p.mate) paired++;
    res.writeHead(200, { 'Content-Type': 'application/json', 'Cache-Control': 'no-store', 'Access-Control-Allow-Origin': '*' });
    res.end(JSON.stringify({ ok: true, waiting: waiting.size, open: [...waiting.values()].filter(w => w.open).length, quick: [...waiting.values()].filter(w => w.quick).length, playing: paired / 2, held, connections: players.size + padConns, pairs_since_start: pairs, mac_build: macRelease ? macRelease.build : 0, screens: pads.size }));
    return;
  }
  if (macPage(u, res, netKey(clientIp(req)))) return;
  if (NO_SITE) { res.writeHead(404).end('Reläet för Midsommarnattens tjuv'); return; }
  let name;
  try { name = decodeURIComponent(u.pathname); } catch { res.writeHead(400).end(); return; }
  if (name.includes('\0')) { res.writeHead(400).end(); return; } // (fs throws on it)
  let f = path.join(SITE, path.normalize(name).replace(/^(\.\.[/\\])+/, ''));
  if (!f.startsWith(SITE)) { res.writeHead(403).end(); return; }
  if (f.endsWith(path.sep) || (fs.existsSync(f) && fs.statSync(f).isDirectory())) f = path.join(f, 'index.html');
  fs.readFile(f, (err, data) => {
    if (err) { res.writeHead(404).end('saknas'); return; }
    res.writeHead(200, { 'Content-Type': TYPES[path.extname(f)] || 'application/octet-stream', 'Cache-Control': 'no-cache' });
    res.end(data);
  });
});
server.on('upgrade', (req, sock) => {
  sock.on('error', () => {}); // first: a reset on a socket answered at once (near, list, 403) must not stop the relay
  const u = parseUrl(req.url);
  const key = req.headers['sec-websocket-key'], origin = req.headers.origin;
  if (!u || u.pathname !== '/net' || !key) { sock.destroy(); return; }
  const near = u.searchParams.get('near') === '1', list = u.searchParams.get('list') === '1';
  if (ORIGINS.length && origin && !ORIGINS.includes(origin)) {
    shut(sock, 'HTTP/1.1 403 Forbidden\r\n\r\n');
    return;
  }
  const ip = netKey(clientIp(req));
  const pad = u.searchParams.get('pad');
  const guess = pad ? pad !== 'tv' : !u.searchParams.get('token') && (u.searchParams.get('join') === '1' || isCode(roomName(u.searchParams.get('room'))));
  if (guess && !missOk(ip)) { shut(sock, 'HTTP/1.1 503 Service Unavailable\r\n\r\n'); return; }
  if (pad) {
    const id = u.searchParams.get('id');
    padSocket(req, sock, key, pad, ip, /^[\w-]{16,64}$/.test(id || '') ? id : null); // (a short one could be guessed)
    return;
  }
  if ((near || list) && !askOk(ip)) { shut(sock, 'HTTP/1.1 503 Service Unavailable\r\n\r\n'); return; }
  const quick = u.searchParams.get('quick') === '1';
  if (quick && !quickOk(ip)) { shut(sock, 'HTTP/1.1 503 Service Unavailable\r\n\r\n'); return; }
  const p = near || list ? { closed: false } : player(`web ${ip}`, ip, 'web');
  if (!p) { shut(sock, 'HTTP/1.1 503 Service Unavailable\r\n\r\n'); return; }
  const accept = crypto.createHash('sha1').update(key + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  sock.write(`HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ${accept}\r\n\r\n`);
  sock.setNoDelay(true);
  p.v = +u.searchParams.get('v') || 1;
  p.build = buildOf(u.searchParams.get('build'));
  p.wantOpen = u.searchParams.get('open') === '1';
  const frame = (op, d) => {
    const n = d.length, h = n < 126 ? Buffer.from([0x80 | op, n])
      : n < 65536 ? Buffer.from([0x80 | op, 126, n >> 8, n & 255])
      : Buffer.concat([Buffer.from([0x80 | op, 127, 0, 0, 0, 0]), Buffer.from([n >>> 24, (n >> 16) & 255, (n >> 8) & 255, n & 255])]);
    sendOrDrop(sock, Buffer.concat([h, d]));
  };
  p.send = d => frame(2, d);
  p.close = () => { frame(8, Buffer.alloc(0)); shut(sock); };
  if (near) { p.send(nearby(ip)); p.close(); return; }
  if (list) { p.send(listing(p.build)); p.close(); return; }
  let buf = Buffer.alloc(0);
  sock.on('data', d => {
    buf = Buffer.concat([buf, d]);
    for (;;) {
      if (buf.length < 2) return;
      const op = buf[0] & 15, masked = buf[1] & 128;
      let n = buf[1] & 127, at = 2;
      if (n === 126) { if (buf.length < 4) return; n = buf.readUInt16BE(2); at = 4; }
      else if (n === 127) { if (buf.length < 10) return; n = Number(buf.readBigUInt64BE(2)); at = 10; }
      if (n > 1 << 16 || (op >= 8 && n > 125)) { sock.destroy(); return; } // (a ping or a close is short: RFC 6455)
      const mask = masked ? buf.subarray(at, at + 4) : null;
      if (masked) at += 4;
      if (buf.length < at + n) return;
      const body = Buffer.from(buf.subarray(at, at + n));
      buf = buf.subarray(at + n);
      if (mask) for (let i = 0; i < n; i++) body[i] ^= mask[i & 3];
      if (op === 2 || op === 0) p.data(body);
      else if (op === 8) { shut(sock); return; }
      // pings, and frames that are not the game's, count whole against the bytes a second too
      else if (!p.spend(at + n)) { sock.destroy(); return; }
      else if (op === 9) frame(10, body);
    }
  });
  sock.on('close', p.gone);
  sock.on('end', () => sock.destroy()); // (half open, as for the pads above)
  sock.on('error', () => {});
  const token = u.searchParams.get('token');
  if (token && p.v >= 3) comeBack(token, p);
  else if (quick) quickPlay(p);
  else arrive(roomName(u.searchParams.get('room')), p, u.searchParams.get('join') === '1');
});
server.listen(HTTP_PORT, HTTP_HOST || undefined, () => {
  let ips = [];
  try { // (a locked-down service may not read the network cards: then only the ports are shown)
    ips = Object.values(os.networkInterfaces()).flat().filter(a => a && a.family === 'IPv4' && !a.internal).map(a => a.address);
  } catch { /* nothing to show */ }
  console.log(`Reläet för Midsommarnattens tjuv`);
  if (!NO_SITE) console.log(`  Webben:   ${ips.map(ip => `http://${ip}:${HTTP_PORT}/`).join('  ') || `http://localhost:${HTTP_PORT}/`}`);
  else console.log(`  WebSocket: port ${HTTP_PORT}${HTTP_HOST ? ` på ${HTTP_HOST}` : ''} (/net), hälsa på /health`);
  console.log(`  Mac, SDL: ${ips[0] || 'localhost'} port ${TCP_PORT}`);
  if (!NO_SITE) console.log(`  Spelet:   ${SITE}`);
  if (ORIGINS.length) console.log(`  Webbsidor som får ansluta: ${ORIGINS.join(', ')}`);
});

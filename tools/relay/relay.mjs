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
// A few limits keep a relay open to the internet in check (below). Nothing is stored.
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
const SITE = path.resolve(args[0] || new URL('../../build-web/site', import.meta.url).pathname);

const MAX_CONNS = 400, MAX_PER_IP = 12;
const WAIT_MAX = 30 * 60e3, IDLE_MAX = 120e3;
const BYTES_PER_S = 16384, BYTES_BURST = 65536;

// ---------- pairing ----------
const waiting = new Map(); // room -> a player alone in it
const players = new Set();
const perIp = new Map();
let pairs = 0;
const log = m => console.log(new Date().toISOString().slice(11, 19), m);
const roomName = s => (s || 'msnt').replace(/[^\w*-]/g, '').slice(0, 24) || 'msnt';

function freeCode() {
  for (let i = 0; i < 200; i++) {
    const c = String(1000 + crypto.randomInt(9000));
    if (!waiting.has(c)) return c;
  }
  return null;
}

// A player: send(bytes), close(), and onData/onClose set here.
function arrive(room, p, join) {
  if (room === '*') {
    const code = freeCode();
    if (!code) { p.send(Buffer.from([0])); p.close(); return; }
    room = code;
    p.send(Buffer.concat([Buffer.from([4]), Buffer.from(code, 'latin1')]));
  }
  const other = waiting.get(room);
  if (!other || other.closed) {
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
  other.send(other.v2 ? Buffer.from([1, p.kind === 'tcp' ? 1 : 0]) : Buffer.from([1]));
  p.send(p.v2 ? Buffer.from([2, other.kind === 'tcp' ? 1 : 0]) : Buffer.from([2]));
  other.mate = p; p.mate = other;
  for (const [a, b] of [[other, p], [p, other]]) {
    a.onData = d => b.send(d);
    a.onClose = () => { log(`${a.name} left "${room}"`); b.close(); };
    for (const d of a.early) b.send(d); // anything sent before the pairing
    a.early = null;
  }
}

// Returns null when this address may not connect now.
function player(name, ip, kind) {
  if (players.size >= MAX_CONNS || (perIp.get(ip) || 0) >= MAX_PER_IP) return null;
  perIp.set(ip, (perIp.get(ip) || 0) + 1);
  const now = Date.now();
  const p = { name, ip, kind, v2: false, room: null, mate: null, closed: false, early: [], onData: null, onClose: null,
    since: now, last: now, tokens: BYTES_BURST, filled: now };
  players.add(p);
  p.data = d => {
    const t = Date.now();
    p.tokens = Math.min(BYTES_BURST, p.tokens + (t - p.filled) * BYTES_PER_S / 1000);
    p.filled = p.last = t;
    if ((p.tokens -= d.length) < 0) { log(`${p.name} sends too much`); p.close(); return; }
    if (p.onData) p.onData(d); else if (p.early && p.early.length < 64) p.early.push(d);
  };
  p.gone = () => {
    if (p.closed) return;
    p.closed = true;
    players.delete(p);
    const n = (perIp.get(ip) || 1) - 1;
    if (n) perIp.set(ip, n); else perIp.delete(ip);
    if (p.onClose) p.onClose();
  };
  return p;
}

// Let go of a player alone too long, and of a pair where nothing has come for a while.
setInterval(() => {
  const now = Date.now();
  for (const p of players) {
    if (p.mate ? now - Math.max(p.last, p.mate.last) > IDLE_MAX : now - p.since > WAIT_MAX) {
      log(`${p.name} let go (${p.mate ? 'quiet' : 'waited too long'})`);
      p.close();
    }
  }
}, 10e3).unref();

// ---------- TCP: the Mac and the SDL shell ----------
net.createServer(sock => {
  sock.setNoDelay(true);
  const ip = sock.remoteAddress || '?';
  const p = player(`tcp ${ip}`, ip, 'tcp');
  if (!p) { sock.destroy(); return; }
  p.send = d => { if (!sock.destroyed) sock.write(d); };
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
      arrive(roomName(line[1]), p, line[2] === 'join');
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
const server = http.createServer((req, res) => {
  const u = new URL(req.url, 'http://x');
  if (u.pathname === '/health') {
    let paired = 0;
    for (const p of players) if (p.mate) paired++;
    res.writeHead(200, { 'Content-Type': 'application/json', 'Cache-Control': 'no-store', 'Access-Control-Allow-Origin': '*' });
    res.end(JSON.stringify({ ok: true, waiting: waiting.size, playing: paired / 2, connections: players.size, pairs_since_start: pairs }));
    return;
  }
  if (NO_SITE) { res.writeHead(404).end('Reläet för Midsommarnattens tjuv'); return; }
  let f = path.join(SITE, path.normalize(decodeURIComponent(u.pathname)).replace(/^(\.\.[/\\])+/, ''));
  if (!f.startsWith(SITE)) { res.writeHead(403).end(); return; }
  if (f.endsWith(path.sep) || (fs.existsSync(f) && fs.statSync(f).isDirectory())) f = path.join(f, 'index.html');
  fs.readFile(f, (err, data) => {
    if (err) { res.writeHead(404).end('saknas'); return; }
    res.writeHead(200, { 'Content-Type': TYPES[path.extname(f)] || 'application/octet-stream', 'Cache-Control': 'no-cache' });
    res.end(data);
  });
});
server.on('upgrade', (req, sock) => {
  const u = new URL(req.url, 'http://x');
  const key = req.headers['sec-websocket-key'], origin = req.headers.origin;
  if (u.pathname !== '/net' || !key) { sock.destroy(); return; }
  if (ORIGINS.length && origin && !ORIGINS.includes(origin)) {
    sock.end('HTTP/1.1 403 Forbidden\r\n\r\n');
    return;
  }
  const ip = clientIp(req);
  const p = player(`web ${ip}`, ip, 'web');
  if (!p) { sock.end('HTTP/1.1 503 Service Unavailable\r\n\r\n'); return; }
  const accept = crypto.createHash('sha1').update(key + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  sock.write(`HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ${accept}\r\n\r\n`);
  sock.setNoDelay(true);
  p.v2 = u.searchParams.get('v') === '2';
  const frame = (op, d) => {
    const n = d.length, h = n < 126 ? Buffer.from([0x80 | op, n])
      : n < 65536 ? Buffer.from([0x80 | op, 126, n >> 8, n & 255])
      : Buffer.concat([Buffer.from([0x80 | op, 127, 0, 0, 0, 0]), Buffer.from([n >>> 24, (n >> 16) & 255, (n >> 8) & 255, n & 255])]);
    if (!sock.destroyed) sock.write(Buffer.concat([h, d]));
  };
  p.send = d => frame(2, d);
  p.close = () => { frame(8, Buffer.alloc(0)); sock.end(); };
  let buf = Buffer.alloc(0);
  sock.on('data', d => {
    buf = Buffer.concat([buf, d]);
    for (;;) {
      if (buf.length < 2) return;
      const op = buf[0] & 15, masked = buf[1] & 128;
      let n = buf[1] & 127, at = 2;
      if (n === 126) { if (buf.length < 4) return; n = buf.readUInt16BE(2); at = 4; }
      else if (n === 127) { if (buf.length < 10) return; n = Number(buf.readBigUInt64BE(2)); at = 10; }
      if (n > 1 << 16) { sock.destroy(); return; }
      const mask = masked ? buf.subarray(at, at + 4) : null;
      if (masked) at += 4;
      if (buf.length < at + n) return;
      const body = Buffer.from(buf.subarray(at, at + n));
      buf = buf.subarray(at + n);
      if (mask) for (let i = 0; i < n; i++) body[i] ^= mask[i & 3];
      if (op === 2 || op === 0) p.data(body);
      else if (op === 8) { sock.end(); return; }
      else if (op === 9) frame(10, body);
    }
  });
  sock.on('close', p.gone);
  sock.on('error', () => {});
  arrive(roomName(u.searchParams.get('room')), p, u.searchParams.get('join') === '1');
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

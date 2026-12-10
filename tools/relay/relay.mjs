#!/usr/bin/env node
// The relay for network play (docs/NATVERK.md). It pairs two players and passes their bytes on;
// it computes nothing, since both machines run the whole game in lockstep (platform/net/).
//
//   node tools/relay/relay.mjs [site folder] [--port 8660] [--tcp 8661]
//
// - http://<this machine>:8660/ serves the web version (build-web/site), so a browser on the
//   same wifi reaches the game and the relay at one address, without https.
// - WebSocket at /net?room=name for the web version.
// - Plain TCP on 8661 for the Mac and the SDL shell: first the line "MSNT name\n".
//
// The first two players in a room are paired. Each then gets one byte: 1 if it came first (the
// host, who starts the game) or 2. After that every byte goes to the other one, as it came.
// When one leaves, the other is disconnected. Node only: no packages to install.
import http from 'node:http';
import net from 'node:net';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import crypto from 'node:crypto';

const args = process.argv.slice(2);
const opt = (name, def) => { const i = args.indexOf(name); return i >= 0 ? args.splice(i, 2)[1] : def; };
const HTTP_PORT = +opt('--port', 8660), TCP_PORT = +opt('--tcp', 8661);
const SITE = path.resolve(args[0] || new URL('../../build-web/site', import.meta.url).pathname);

// ---------- pairing ----------
const waiting = new Map(); // room -> a player alone in it
let pairs = 0;
// A player: send(bytes), close(), and onData/onClose set here.
function arrive(room, p) {
  const other = waiting.get(room);
  if (!other || other.closed) {
    waiting.set(room, p);
    p.onClose = () => { if (waiting.get(room) === p) waiting.delete(room); };
    log(`${p.name} waits in "${room}"`);
    return;
  }
  waiting.delete(room);
  pairs++;
  log(`${other.name} and ${p.name} play in "${room}"`);
  other.send(Buffer.from([1]));
  p.send(Buffer.from([2]));
  for (const [a, b] of [[other, p], [p, other]]) {
    a.onData = d => b.send(d);
    a.onClose = () => { log(`${a.name} left "${room}"`); b.close(); };
    for (const d of a.early) b.send(d); // anything sent before the pairing
    a.early = null;
  }
}
const log = m => console.log(new Date().toISOString().slice(11, 19), m);
const roomName = s => (s || 'msnt').replace(/[^\w-]/g, '').slice(0, 24) || 'msnt';

function player(name) {
  const p = { name, closed: false, early: [], onData: null, onClose: null };
  p.data = d => { if (p.onData) p.onData(d); else if (p.early) p.early.push(d); };
  p.gone = () => { if (p.closed) return; p.closed = true; if (p.onClose) p.onClose(); };
  return p;
}

// ---------- TCP: the Mac and the SDL shell ----------
net.createServer(sock => {
  sock.setNoDelay(true);
  const p = player(`tcp ${sock.remoteAddress}`);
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
      arrive(roomName(line[1]), p);
      if (rest.length) p.data(rest);
      return;
    }
    p.data(d);
  });
  sock.on('close', p.gone);
  sock.on('error', () => {});
}).listen(TCP_PORT);

// ---------- HTTP: the web site, and the WebSocket at /net ----------
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.mjs': 'text/javascript',
  '.wasm': 'application/wasm', '.css': 'text/css', '.png': 'image/png', '.svg': 'image/svg+xml', '.json': 'application/json' };
const server = http.createServer((req, res) => {
  const u = new URL(req.url, 'http://x');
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
  const key = req.headers['sec-websocket-key'];
  if (u.pathname !== '/net' || !key) { sock.destroy(); return; }
  const accept = crypto.createHash('sha1').update(key + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  sock.write(`HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ${accept}\r\n\r\n`);
  sock.setNoDelay(true);
  const p = player(`web ${sock.remoteAddress}`);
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
      if (n > 1 << 20) { sock.destroy(); return; }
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
  arrive(roomName(u.searchParams.get('room')), p);
});
server.listen(HTTP_PORT, () => {
  const ips = Object.values(os.networkInterfaces()).flat().filter(a => a && a.family === 'IPv4' && !a.internal).map(a => a.address);
  console.log(`Reläet för Midsommarnattens tjuv`);
  console.log(`  Webben:   ${ips.map(ip => `http://${ip}:${HTTP_PORT}/`).join('  ') || `http://localhost:${HTTP_PORT}/`}`);
  console.log(`  Mac, SDL: ${ips[0] || 'localhost'} port ${TCP_PORT}`);
  console.log(`  Spelet:   ${SITE}`);
});

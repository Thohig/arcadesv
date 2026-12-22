#!/usr/bin/env node
// A test of the relay (tools/relay/relay.mjs) as it works today, over WebSocket and TCP, so that
// new things in it can be checked against the old ways (docs/planer/PLAN_MEDSPELARE.md, step 1).
//
//   node tools/relay/relay_test.mjs
//
// It starts its own relay on free ports, with no site and no Mac updates, and stops it at the
// end. Node only: no packages. The relay trusts X-Forwarded-For from 127.0.0.1 (it sits behind
// Caddy), so a WebSocket here can pretend to come from another home network.
import { test, before, after } from 'node:test';
import assert from 'node:assert/strict';
import { spawn, spawnSync } from 'node:child_process';
import net from 'node:net';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import crypto from 'node:crypto';
import http from 'node:http';

const RELAY = new URL('./relay.mjs', import.meta.url).pathname;
const F_BYE = 5, F_LOST = 0x41, F_BACK = 0x42, F_TOKEN = 0x43, F_REPORT = 0x50;
const NAME = /^\p{L}+ \p{L}+$/u; // a made-up name, like "Glada Ekorren"

let relay, fast, httpPort, tcpPort, dir, reports;
const open = new Set(); // every connection a test made, closed after it

const freePort = () => new Promise(res => {
  const s = net.createServer().listen(0, '127.0.0.1', () => { const p = s.address().port; s.close(() => res(p)); });
});

async function startRelay(extra, env = {}) {
  const http = await freePort(), tcp = await freePort();
  const r = spawn(process.execPath, [RELAY, ...extra, '--no-site', '--mac-url', 'none', '--port', String(http), '--tcp', String(tcp)], // (extra first: the relay takes the first of each)
    { stdio: ['ignore', 'pipe', 'inherit'], env: { ...process.env, ...env } });
  r.http = http; r.tcp = tcp; r.log = '';
  await new Promise((res, rej) => {
    r.stdout.on('data', d => { r.log += d; if (r.log.includes('Mac, SDL:')) res(); });
    r.on('exit', c => rej(new Error(`the relay stopped (${c})`)));
  });
  r.stdout.resume();
  return r;
}
// the relay the connections below go to
const use = r => { httpPort = r.http; tcpPort = r.tcp; };

before(async () => {
  dir = fs.mkdtempSync(path.join(os.tmpdir(), 'msnt-relay-'));
  reports = path.join(dir, 'reports.jsonl');
  relay = await startRelay(['--reports', reports]);
  // a second relay where every time limit is 500 times shorter (10 minutes are 1.2 s)
  fast = await startRelay([], { MSNT_TIME_SCALE: '0.002' });
  use(relay);
});
after(() => {
  for (const c of open) c.destroy();
  for (const r of [relay, fast]) if (r) r.kill();
  fs.rmSync(dir, { recursive: true, force: true });
});
// each test closes what it opened, so that the next starts with no one waiting
const done = async () => {
  for (const c of open) c.destroy();
  open.clear();
  await sleep(100);
  for (const r of [relay, fast]) assert.equal(r.exitCode, null, 'a relay stopped');
};
const sleep = ms => new Promise(r => setTimeout(r, ms));

// ---------- a connection: bytes come into a queue, read in exact counts ----------
class Conn {
  constructor(sock) {
    this.sock = sock;
    this.inbox = Buffer.alloc(0);
    this.texts = []; // a pad's text frames
    this.closed = false;
    this.wake = () => {};
    open.add(this);
    sock.on('close', () => { this.closed = true; this.wake(); });
    sock.on('error', () => {});
  }
  got(d) { this.inbox = Buffer.concat([this.inbox, d]); this.wake(); }
  async until(ok, ms, what) {
    const end = Date.now() + ms;
    while (!ok()) {
      const left = end - Date.now();
      if (left <= 0) throw new Error(`timed out waiting for ${what}`);
      await new Promise(r => { this.wake = r; setTimeout(r, Math.min(left, 50)); });
    }
  }
  // exactly n bytes, as they came
  async read(n, ms = 2000) {
    await this.until(() => this.inbox.length >= n || this.closed, ms, `${n} bytes`);
    if (this.inbox.length < n) throw new Error(`closed after ${this.inbox.length} of ${n} bytes`);
    const b = this.inbox.subarray(0, n);
    this.inbox = this.inbox.subarray(n);
    return [...b];
  }
  // a game frame: the length byte, then that many bytes
  async frame(ms) { const [n] = await this.read(1, ms); return [n, ...await this.read(n, ms)]; }
  // what a v3 player gets at the pairing: its role, the other's kind and name
  async hello() {
    const [role, kind, n] = await this.read(3);
    return { role, kind, name: Buffer.from(await this.read(n)).toString('utf8') };
  }
  async nothing(ms = 300) { await sleep(ms); assert.equal(this.inbox.length, 0, `nothing expected, got ${[...this.inbox]}`); }
  async gone(ms = 2000) { await this.until(() => this.closed, ms, 'the close'); }
  async text(ms = 2000) { await this.until(() => this.texts.length, ms, 'a text'); return this.texts.shift(); }
  destroy() { this.sock.destroy(); }
}

// Plain TCP, like the Mac and the SDL shell: first the line "MSNT …"
function tcp(line) {
  return new Promise((res, rej) => {
    const sock = net.connect(tcpPort, '127.0.0.1', () => {
      const c = new Conn(sock);
      sock.on('data', d => c.got(d));
      c.send = b => sock.write(Buffer.from(b));
      if (line !== null) sock.write(line + '\n');
      res(c);
    });
    sock.on('error', rej);
  });
}

// A WebSocket to /net?query, written by hand so that X-Forwarded-For can be set.
// Resolves with the HTTP status when the relay does not upgrade (c.status).
function ws(query, ip) {
  return new Promise((res, rej) => {
    const sock = net.connect(httpPort, '127.0.0.1');
    const key = crypto.randomBytes(16).toString('base64');
    sock.on('connect', () => sock.write(`GET /net?${query} HTTP/1.1\r\nHost: x\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n`
      + `Sec-WebSocket-Key: ${key}\r\nSec-WebSocket-Version: 13\r\n${ip ? `X-Forwarded-For: ${ip}\r\n` : ''}\r\n`));
    sock.on('error', rej);
    let buf = Buffer.alloc(0), c = null;
    const frames = () => {
      for (;;) {
        if (buf.length < 2) return;
        const op = buf[0] & 15;
        let n = buf[1] & 127, at = 2;
        if (n === 126) { if (buf.length < 4) return; n = buf.readUInt16BE(2); at = 4; }
        else if (n === 127) { if (buf.length < 10) return; n = Number(buf.readBigUInt64BE(2)); at = 10; }
        if (buf.length < at + n) return;
        const body = buf.subarray(at, at + n);
        buf = buf.subarray(at + n);
        if (op === 2) c.got(body);
        else if (op === 1) { c.texts.push(body.toString('utf8')); c.wake(); }
        else if (op === 8) sock.end();
        else if (op === 9 && c.pong) c.pong(body); // (a browser answers by itself; a dead phone does not)
        else if (op === 10) { c.pongs.push(Buffer.from(body)); c.wake(); }
      }
    };
    sock.on('data', d => {
      buf = Buffer.concat([buf, d]);
      if (!c) {
        const end = buf.indexOf('\r\n\r\n');
        if (end < 0) return;
        const status = +buf.subarray(0, end).toString('latin1').split(' ')[1];
        c = new Conn(sock);
        c.status = status;
        buf = buf.subarray(end + 4);
        const send = (op, d) => {
          const b = Buffer.from(d), mask = crypto.randomBytes(4);
          const h = b.length < 126 ? Buffer.from([0x80 | op, 0x80 | b.length]) : Buffer.from([0x80 | op, 0x80 | 126, b.length >> 8, b.length & 255]);
          for (let i = 0; i < b.length; i++) b[i] ^= mask[i & 3];
          if (!sock.destroyed) sock.write(Buffer.concat([h, mask, b]));
        };
        c.send = d => send(2, d);
        c.sendPong = d => send(10, d);
        c.sendPing = d => send(9, d);
        c.pongs = []; // the relay's answers to sendPing
        c.sendText = t => send(1, Buffer.from(t, 'utf8'));
        res(c);
      }
      frames();
    });
  });
}

// One who invites (room "*") and one who joins with the code, both version 3.
async function pairV3({ hostIp, joinIp } = {}) {
  const host = await ws('room=*&v=3', hostIp);
  const [four, ...digits] = await host.read(5);
  assert.equal(four, 4);
  const code = String.fromCharCode(...digits);
  const guest = await ws(`room=${code}&join=1&v=3`, joinIp);
  const h = await host.hello(), g = await guest.hello();
  const ht = await host.frame(), gt = await guest.frame();
  return { host, guest, code, h, g, hostToken: Buffer.from(ht.slice(2)).toString('latin1'), guestToken: Buffer.from(gt.slice(2)).toString('latin1'), ht, gt };
}

// ---------- the tests ----------
test('a code: "*" gives four digits, join pairs, the first is the host', async () => {
  const { code, h, g, ht, gt, hostToken, guestToken } = await pairV3();
  assert.match(code, /^[1-9]\d{3}$/);
  assert.equal(h.role, 1);
  assert.equal(g.role, 2);
  assert.equal(h.kind, 0); // the other plays on the web
  assert.equal(g.kind, 0);
  assert.match(h.name, NAME);
  assert.match(g.name, NAME);
  assert.notEqual(h.name, g.name); // never the same name in one game
  assert.equal(ht[0], 17); assert.equal(ht[1], F_TOKEN);
  assert.equal(gt[0], 17); assert.equal(gt[1], F_TOKEN);
  assert.notEqual(hostToken, guestToken);
  await done();
});

test('v3: whole frames go across, both ways', async () => {
  const { host, guest } = await pairV3();
  host.send([3, 1, 0xAA, 0xBB]);
  assert.deepEqual(await guest.frame(), [3, 1, 0xAA, 0xBB]);
  guest.send([2, 3, 7, 1, 4]); // two frames in one send
  assert.deepEqual(await host.frame(), [2, 3, 7]);
  assert.deepEqual(await host.frame(), [1, 4]);
  await done();
});

test('v3: half a frame waits for the rest', async () => {
  const { host, guest } = await pairV3();
  host.send([3, 1]);
  await guest.nothing();
  host.send([0xAA, 0xBB]);
  assert.deepEqual(await guest.frame(), [3, 1, 0xAA, 0xBB]);
  await done();
});

test("v3: the relay's own frames are not taken from a player", async () => {
  const { host, guest } = await pairV3();
  host.send([1, F_LOST, 1, F_BACK, 17, F_TOKEN, ...Buffer.alloc(16, 65)]);
  await guest.nothing();
  host.send([1, 9]);
  assert.deepEqual(await guest.frame(), [1, 9]);
  await done();
});

test('join with nobody waiting gets 0 and is closed', async () => {
  const c = await ws('room=9999&join=1&v=3');
  assert.deepEqual(await c.read(1), [0]);
  await c.gone();
  await done();
});

test('a name sent by an older version is not used', async () => {
  const host = await ws('room=*&v=3&name=Kalle');
  const [, ...digits] = await host.read(5);
  const guest = await ws(`room=${String.fromCharCode(...digits)}&join=1&v=3&name=Kalle`);
  const h = await host.hello(), g = await guest.hello();
  assert.match(h.name, NAME);
  assert.match(g.name, NAME);
  assert.ok(!h.name.includes('Kalle') && !g.name.includes('Kalle'));
  await done();
});

test('version 1 (no v): one byte, then every byte as it came', async () => {
  const a = await ws('room=gamla');
  const b = await ws('room=gamla');
  assert.deepEqual(await a.read(1), [1]);
  assert.deepEqual(await b.read(1), [2]);
  a.send([9, 8, 7]); // not frames: passed on as they are
  assert.deepEqual(await b.read(3), [9, 8, 7]);
  await b.nothing(100);
  await done();
});

test('version 2: the pairing byte and whether the other has a 640x480 picture', async () => {
  const a = await ws('room=tva&v=2');
  const mac = await tcp('MSNT tva');
  assert.deepEqual(await a.read(2), [1, 1]); // the other is on a Mac
  assert.deepEqual(await mac.read(1), [2]); // an old Mac: one byte
  mac.send([5, 5]);
  assert.deepEqual(await a.read(2), [5, 5]);
  await done();
});

test('v3 with an older one: names only to the v3 side, no tokens, bytes as they came', async () => {
  const host = await ws('room=*&v=3');
  const [, ...digits] = await host.read(5);
  const old = await ws(`room=${String.fromCharCode(...digits)}&join=1&v=2`);
  const h = await host.hello();
  assert.equal(h.role, 1);
  assert.match(h.name, NAME);
  assert.deepEqual(await old.read(2), [2, 0]);
  host.send([0xFE]); // not a whole frame, and still passed on
  assert.deepEqual(await old.read(1), [0xFE]);
  await host.nothing(100);
  await done();
});

test('TCP v3: the Mac invites, the web joins, each sees the other\'s kind', async () => {
  const mac = await tcp('MSNT * v3');
  const [four, ...digits] = await mac.read(5);
  assert.equal(four, 4);
  const web = await ws(`room=${String.fromCharCode(...digits)}&join=1&v=3`);
  const m = await mac.hello(), w = await web.hello();
  assert.equal(m.role, 1); assert.equal(m.kind, 0); // the other is on the web
  assert.equal(w.role, 2); assert.equal(w.kind, 1); // the other is on a Mac
  assert.equal((await mac.frame())[1], F_TOKEN);
  assert.equal((await web.frame())[1], F_TOKEN);
  await done();
});

test('TCP v3 kind=sdl, and a join line like the Mac\'s', async () => {
  const web = await ws('room=*&v=3');
  const [, ...digits] = await web.read(5);
  const sdl = await tcp(`MSNT ${String.fromCharCode(...digits)} join v3 kind=sdl`);
  assert.equal((await web.hello()).kind, 2);
  assert.equal((await sdl.hello()).kind, 0);
  await done();
});

test('TCP: a line that is not MSNT is closed', async () => {
  const c = await tcp('GET / HTTP/1.0');
  await c.gone();
  await done();
});

test('TCP: version with no Mac release answers 12 zero bytes', async () => {
  const c = await tcp('MSNT - version');
  assert.deepEqual(await c.read(12), Array(12).fill(0));
  await c.gone();
  await done();
});

test('nearby: those who wait with a code from the same address, and nobody else', async () => {
  const home = '10.1.1.1', away = '10.2.2.2';
  const w = await ws('room=*&v=3', home);
  const [, ...digits] = await w.read(5);
  const code = String.fromCharCode(...digits);
  await ws('room=privat&v=3', home); // waits in a named room: not invited with a code, not listed
  await ws('room=*&v=2', home); // an older version: not listed
  const near = await ws('near=1&v=3', home);
  const [count, ...rest] = await near.read(1 + 6);
  assert.equal(count, 1);
  assert.equal(String.fromCharCode(...rest.slice(0, 4)), code);
  assert.equal(rest[4], 0); // the web
  const name = Buffer.from(await near.read(rest[5])).toString('utf8');
  assert.match(name, NAME);
  await near.gone();
  const other = await ws('near=1&v=3', away);
  assert.deepEqual(await other.read(1), [0]);
  await done();
});

test('nearby over TCP: the Mac\'s "MSNT - near"', async () => {
  const w = await ws('room=*&v=3'); // from 127.0.0.1, like the TCP connection below
  const [, ...digits] = await w.read(5);
  const mac = await tcp('MSNT - near');
  const [count, ...rest] = await mac.read(7);
  assert.equal(count, 1);
  assert.equal(String.fromCharCode(...rest.slice(0, 4)), String.fromCharCode(...digits));
  await mac.read(rest[5]);
  await mac.gone();
  await done();
});

test('a dropped connection: held, the other told, back with the token', async () => {
  const { host, guest, guestToken } = await pairV3();
  guest.destroy(); // gone without the game's goodbye
  assert.deepEqual(await host.frame(), [1, F_LOST]);
  const back = await ws(`token=${guestToken}&v=3`);
  assert.deepEqual(await back.read(1), [3]);
  assert.deepEqual(await host.frame(), [1, F_BACK]);
  host.send([2, 1, 42]);
  assert.deepEqual(await back.frame(), [2, 1, 42]);
  back.send([1, 6]);
  assert.deepEqual(await host.frame(), [1, 6]);
  await done();
});

test('a dropped Mac comes back over TCP with its token', async () => {
  const web = await ws('room=*&v=3');
  const [, ...digits] = await web.read(5);
  const mac = await tcp(`MSNT ${String.fromCharCode(...digits)} join v3`);
  await web.hello(); await mac.hello();
  await web.frame();
  const token = Buffer.from((await mac.frame()).slice(2)).toString('latin1');
  mac.destroy();
  assert.deepEqual(await web.frame(), [1, F_LOST]);
  const back = await tcp(`MSNT - v3 token=${token}`);
  assert.deepEqual(await back.read(1), [3]);
  assert.deepEqual(await web.frame(), [1, F_BACK]);
  await done();
});

test('a token not known gets 0', async () => {
  const c = await ws('token=intedenhar0000000&v=3');
  assert.deepEqual(await c.read(1), [0]);
  await c.gone();
  await done();
});

test('both dropped at once: held all the same, and both come back with their tokens', async () => {
  const heldNow = async () => (await (await fetch(`http://127.0.0.1:${httpPort}/health`)).json()).held;
  const { host, guest, hostToken, guestToken } = await pairV3();
  const had = await heldNow(); // (games the tests above left are held for their minute too)
  host.destroy(); guest.destroy(); // as when Caddy is loaded again
  await sleep(150);
  assert.equal(await heldNow(), had + 2);
  const h = await ws(`token=${hostToken}&v=3`);
  assert.deepEqual(await h.read(1), [3]);
  assert.deepEqual(await h.frame(), [1, F_LOST]); // the other is still away
  const g = await ws(`token=${guestToken}&v=3`);
  assert.deepEqual(await g.read(1), [3]);
  assert.deepEqual(await h.frame(), [1, F_BACK]);
  h.send([2, 1, 42]);
  assert.deepEqual(await g.frame(), [2, 1, 42]);
  g.send([1, 6]);
  assert.deepEqual(await h.frame(), [1, 6]);
  assert.equal(await heldNow(), had);
  await done();
});

test('both dropped and nobody back: let go after a minute', async () => {
  use(fast);
  try {
    const { host, guest, hostToken, guestToken } = await pairV3();
    host.destroy(); guest.destroy();
    await sleep(600); // 0.12 s, and the sweep
    assert.equal((await (await fetch(`http://127.0.0.1:${httpPort}/health`)).json()).held, 0);
    for (const t of [hostToken, guestToken]) assert.deepEqual(await (await ws(`token=${t}&v=3`)).read(1), [0]);
    await done();
  } finally { use(relay); }
});

test("the game's goodbye ends the game for both", async () => {
  const { host, guest, guestToken } = await pairV3();
  guest.send([1, F_BYE]);
  assert.deepEqual(await host.frame(), [1, F_BYE]);
  guest.destroy();
  await host.gone();
  const back = await ws(`token=${guestToken}&v=3`); // the game is over: not held
  assert.deepEqual(await back.read(1), [0]);
  await done();
});

test('a report is not passed on but written to the file', async () => {
  const { host, guest } = await pairV3();
  const body = Buffer.alloc(24);
  body.writeUInt32BE(1234, 0); body.writeUInt32BE(0xAB, 4); body.writeUInt32BE(0xCD, 8);
  body.writeUInt32BE(0x1F, 12); body.writeUInt32BE(0x34, 16); body.writeUInt32BE(1, 20);
  host.send([25, F_REPORT, ...body]);
  await guest.nothing();
  let line = '';
  for (let i = 0; i < 20 && !line; i++) { await sleep(50); line = fs.existsSync(reports) ? fs.readFileSync(reports, 'utf8').trim().split('\n').pop() : ''; }
  const r = JSON.parse(line);
  assert.equal(r.step, 1234);
  assert.equal(r.hash, 'ab');
  assert.equal(r.other_hash, 'cd');
  assert.equal(r.level, '0x34');
  assert.equal(r.host, true);
  assert.deepEqual(r.kinds, ['web', 'web']);
  assert.ok(!line.includes('127.0.0.1') && !line.includes('Ekorren'), 'no addresses, no names');
  await done();
});

test('at most two reports from each player of a game are written', async () => {
  const lines = () => fs.existsSync(reports) ? fs.readFileSync(reports, 'utf8').split('\n').filter(Boolean).length : 0;
  const { host, guest } = await pairV3();
  const had = lines(), one = [25, F_REPORT, ...Buffer.alloc(24, 1)];
  for (let i = 0; i < 40; i++) host.send(one);
  guest.send(one);
  host.send([1, 9]); // the game goes on as before
  assert.deepEqual(await guest.frame(), [1, 9]);
  await sleep(300);
  assert.equal(lines() - had, 3);
  await done();
});

test('reports from many games: at most 60 a minute are written', async () => {
  const file = path.join(dir, 'many.jsonl');
  const r = await startRelay(['--reports', file]);
  use(r);
  try {
    const one = [25, F_REPORT, ...Buffer.alloc(24, 1)];
    for (let n = 0; n < 17; n++) { // 4 from each game: 68
      const { host, guest } = await pairV3({ hostIp: `10.8.${n}.1`, joinIp: `10.8.${n}.2` });
      for (let i = 0; i < 2; i++) { host.send(one); guest.send(one); }
      host.send([1, 9]);
      assert.deepEqual(await guest.frame(), [1, 9]);
      guest.send([1, 9]);
      assert.deepEqual(await host.frame(), [1, 9]);
    }
    await sleep(300);
    assert.equal(fs.readFileSync(file, 'utf8').split('\n').filter(Boolean).length, 60);
    assert.equal(r.log.split('\n').filter(l => l.includes('report: {')).length, 60); // the log no more than the file
    await done();
  } finally { use(relay); r.kill(); }
});

test('a reports file that has grown to its limit gets nothing more', async () => {
  const file = path.join(dir, 'full.jsonl'), LIMIT = 4 << 20;
  fs.writeFileSync(file, '');
  fs.truncateSync(file, LIMIT - 100); // room for a part of one line: that one is the last
  const r = await startRelay(['--reports', file]);
  use(r);
  try {
    const { host, guest } = await pairV3();
    const one = [25, F_REPORT, ...Buffer.alloc(24, 1)];
    for (let i = 0; i < 2; i++) { host.send(one); guest.send(one); }
    host.send([1, 9]);
    assert.deepEqual(await guest.frame(), [1, 9]);
    guest.send([1, 9]);
    assert.deepEqual(await host.frame(), [1, 9]);
    await sleep(300);
    const size = fs.statSync(file).size;
    assert.ok(size >= LIMIT && size < LIMIT + 400, `one line past the limit, not four (${size})`);
    assert.equal(r.log.split('\n').filter(l => l.includes('report: {')).length, 4); // the log has them all
    await done();
  } finally { use(relay); r.kill(); }
});

// n games that both players have dropped from, a few at a time; gives their tokens
async function dropBoth(n, net) {
  const out = [];
  for (let at = 0; at < n; at += 16) {
    const some = await Promise.all(Array.from({ length: Math.min(16, n - at) }, (_, k) =>
      pairV3({ hostIp: `10.${net}.${(at + k) >> 4}.${1 + 2 * ((at + k) & 15)}`, joinIp: `10.${net}.${(at + k) >> 4}.${2 + 2 * ((at + k) & 15)}` })));
    for (const g of some) { g.host.destroy(); g.guest.destroy(); open.delete(g.host); open.delete(g.guest); out.push(g); }
  }
  return out;
}
const heldAt = async r => (await (await fetch(`http://127.0.0.1:${r.http}/health`)).json()).held;
const settled = async (r, want) => { for (let i = 0; i < 40 && await heldAt(r) !== want; i++) await sleep(50); return heldAt(r); };

test('games both dropped from: at most 256 are held, the rest end at once', async () => {
  const r = await startRelay([]);
  use(r);
  try {
    const first = await dropBoth(256, 20);
    assert.equal(await settled(r, 512), 512);
    const more = await dropBoth(8, 21);
    assert.equal(await settled(r, 512), 512);
    for (const g of more) for (const t of [g.hostToken, g.guestToken]) assert.deepEqual(await (await ws(`token=${t}&v=3`)).read(1), [0]);
    await done();
    // one comes back to a held game: a place for one more, and none for its own when it drops again
    const h = await ws(`token=${first[0].hostToken}&v=3`);
    assert.deepEqual(await h.read(1), [3]);
    assert.deepEqual(await h.frame(), [1, F_LOST]);
    assert.equal(await heldAt(r), 511);
    const [one] = await dropBoth(1, 22);
    assert.equal(await settled(r, 513), 513);
    h.destroy();
    assert.equal(await settled(r, 512), 512);
    assert.deepEqual(await (await ws(`token=${first[0].guestToken}&v=3`)).read(1), [0]);
    // the held ones are there still, for both
    const a = await ws(`token=${one.hostToken}&v=3`), b = await ws(`token=${first[255].guestToken}&v=3`);
    assert.deepEqual(await a.read(1), [3]);
    assert.deepEqual(await b.read(1), [3]);
    const h2 = await (await fetch(`http://127.0.0.1:${r.http}/health`)).json();
    assert.equal(h2.held, 510);
    assert.equal(h2.connections, 2);
    await done();
  } finally { use(relay); r.kill(); }
});

test('games both dropped from and let go after their minute leave their places to new ones', async () => {
  const r = await startRelay([], { MSNT_TIME_SCALE: '0.1' }); // a minute is 6 s
  use(r);
  try {
    await dropBoth(200, 23);
    assert.equal(await settled(r, 400), 400);
    await sleep(6000);
    assert.equal(await settled(r, 0), 0);
    await dropBoth(260, 24);
    assert.equal(await settled(r, 512), 512);
    await done();
  } finally { use(relay); r.kill(); }
});

test('pings count against the bytes a second, and a long one is not taken', async () => {
  const a = await ws('room=*&v=3', '10.6.6.1');
  await a.read(5);
  a.sendPing([1, 2, 3]);
  await a.until(() => a.pongs.length, 2000, 'a pong');
  assert.deepEqual([...a.pongs[0]], [1, 2, 3]);
  for (let i = 0; i < 700; i++) a.sendPing(Buffer.alloc(125)); // 90 KB: more than the 64 KB at once
  await a.gone();
  assert.ok(a.pongs.length < 600, `answered ${a.pongs.length} pings`);
  const b = await ws('room=*&v=3', '10.6.6.2');
  await b.read(5);
  b.sendPing(Buffer.alloc(126));
  await b.gone();
  assert.equal(b.pongs.length, 0);
  // a screen's and a phone's pings too
  const tv = await ws('pad=tv', '10.6.6.3');
  await tv.text();
  for (let i = 0; i < 700; i++) tv.sendPing(Buffer.alloc(125));
  await tv.gone();
  await done();
});

test('a socket turned away or answered at once is let go, also when its other end stays open', async () => {
  const ip = '10.6.7.1', socks = [];
  let closed = 0, got503 = 0;
  for (let i = 0; i < 10; i++) { // the nearby list: six answered, then 503
    const s = net.connect({ port: httpPort, host: '127.0.0.1', allowHalfOpen: true }, () => s.write('GET /net?near=1&v=3 HTTP/1.1\r\nHost: x\r\n'
      + `Upgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: ${crypto.randomBytes(16).toString('base64')}\r\n`
      + `Sec-WebSocket-Version: 13\r\nX-Forwarded-For: ${ip}\r\n\r\n`));
    s.once('data', d => { if (String(d).startsWith('HTTP/1.1 503')) got503++; });
    s.on('error', () => {});
    s.on('close', () => closed++); // (never ends its own half: only the relay can close it)
    socks.push(s);
  }
  try {
    await sleep(2500);
    // to a socket the relay has let go a reset comes back, seen at the next write
    for (let i = 0; i < 40 && closed < socks.length; i++) { for (const s of socks) if (!s.destroyed) s.write('x'); await sleep(50); }
    assert.ok(got503 >= 3, `${got503} turned away`);
    assert.equal(closed, socks.length);
  } finally { for (const s of socks) s.destroy(); }
  await done();
});

test('at most 12 connections from one address', async () => {
  const ip = '10.3.3.3';
  for (let i = 0; i < 12; i++) assert.equal((await ws(`room=grans${i}&v=3`, ip)).status, 101);
  assert.equal((await ws('room=grans99&v=3', ip)).status, 503);
  assert.equal((await ws('room=grans99&v=3', '10.3.3.4')).status, 101); // another address still may
  await done();
});

test('IPv6: the 12 connections are counted per /64', async () => {
  for (let i = 0; i < 12; i++) assert.equal((await ws(`room=sex${i}&v=3`, `2001:db8:1:2::${i + 1}`)).status, 101);
  assert.equal((await ws('room=sex99&v=3', '2001:db8:1:2:ffff:abcd:1:2')).status, 503); // the same home network
  assert.equal((await ws('room=sex99&v=3', '2001:0db8:0001:0002::99')).status, 503); // written out in full
  assert.equal((await ws('room=sex99&v=3', '2001:db8:1:3::1')).status, 101); // another /64 still may
  await done();
});

test("the phones' and screens' connections count against the 12 from one address", async () => {
  const ip = '10.6.6.6';
  for (let i = 0; i < 10; i++) assert.equal((await ws('pad=tv', ip)).status, 101);
  for (let i = 0; i < 2; i++) assert.equal((await ws(`room=padgrans${i}&v=3`, ip)).status, 101);
  assert.equal((await ws('pad=tv', ip)).status, 503);
  assert.equal((await ws('room=padgrans9&v=3', ip)).status, 503);
  assert.equal((await ws('pad=tv', '10.6.6.7')).status, 101);
  await done();
});

test('at most 64 KB kept from one who has no partner yet', async () => {
  const c = await tcp('MSNT tidig');
  c.send(Buffer.alloc(60000));
  await sleep(700); // (the bytes a second fill up again)
  assert.equal(c.closed, false);
  c.send(Buffer.alloc(8000));
  await c.gone();
  await done();
});

test('one who does not read is closed, and its partner with it', async () => {
  const r = await startRelay([], { MSNT_BYTES_PER_S: '100000000' });
  use(r);
  try {
    const a = await tcp('MSNT lasarinte');
    const b = await tcp('MSNT lasarinte');
    b.sock.pause(); // reads nothing more
    assert.deepEqual(await a.read(1), [1]);
    const chunk = Buffer.alloc(65536);
    for (let i = 0; i < 400 && !a.closed; i++) { a.send(chunk); await sleep(5); }
    await a.gone(5000);
    assert.match(r.log, /does not read/);
    assert.equal(r.exitCode, null);
  } finally {
    for (const c of open) c.destroy();
    open.clear();
    r.kill();
    use(relay);
  }
});

test('phones as game pads: the screen, a phone, its keys and its leaving', async () => {
  const tv = await ws('pad=tv');
  const c = await tv.text();
  assert.match(c, /^c\d{4}$/);
  const phone = await ws(`pad=${c.slice(1)}`);
  assert.equal(await phone.text(), 's1');
  assert.equal(await tv.text(), 'j1');
  phone.sendText('+l');
  assert.equal(await tv.text(), '1+l');
  tv.sendText('P1');
  assert.equal(await phone.text(), 'P1');
  phone.destroy();
  assert.equal(await tv.text(), 'l1');
  assert.equal(await (await ws('pad=0000')).text(), 'x');
  await done();
});

// what pad.html makes up for itself
const padId = () => crypto.randomBytes(16).toString('hex');
// a phone that has come to the screen: its place
const padIn = async (code, id) => { const c = await ws(`pad=${code}${id ? `&id=${id}` : ''}`); return { c, got: await c.text() }; };

test('a phone that lost contact silently gets its own place back, and nobody hears it leave', async () => {
  const tv = await ws('pad=tv'), code = (await tv.text()).slice(1), idA = padId(), idB = padId();
  const a = await padIn(code, idA), b = await padIn(code, idB);
  assert.deepEqual([a.got, b.got, await tv.text(), await tv.text()], ['s1', 's2', 'j1', 'j2']);
  b.c.sendText('+l');
  b.c.sendText('+j');
  b.c.sendText('-j');
  assert.deepEqual([await tv.text(), await tv.text(), await tv.text()], ['2+l', '2+j', '2-j']);
  // B's old connection stays open here, as when the phone went from wifi to mobile data
  const b2 = await padIn(code, idB);
  assert.equal(b2.got, 's2');
  assert.equal(await tv.text(), '2-l'); // the button it held is let go
  assert.equal(await b.c.text(), 'r'); // (another tab with the same id would stop there)
  await b.c.gone();
  b2.c.sendText('+a');
  assert.equal(await tv.text(), '2+a');
  // and with both places taken a stranger still gets nowhere, with any id, a short one or none
  for (const id of [padId(), 'x', '', idB.slice(0, 31), `${idB}0`]) assert.equal((await padIn(code, id)).got, 'f');
  await sleep(100);
  assert.deepEqual(tv.texts, []);
  await done();
});

test('a phone alone that comes back gets the same place, also once its old connection is gone', async () => {
  const tv = await ws('pad=tv'), code = (await tv.text()).slice(1), idA = padId(), idB = padId();
  const a = await padIn(code, idA);
  assert.equal(a.got, 's1');
  assert.equal((await padIn(code, idA)).got, 's1');
  const b = await padIn(code, idB);
  assert.equal(b.got, 's2');
  for (const c of [...open]) if (c !== tv) c.destroy(); // both leave; the second is back first
  await sleep(100);
  assert.deepEqual(tv.texts.sort(), ['j1', 'j2', 'l1', 'l2']);
  assert.equal((await padIn(code, idB)).got, 's2');
  assert.equal((await padIn(code)).got, 's1'); // an older pad.html, with no id: the free place
  assert.equal((await padIn(code, idA)).got, 'f'); // its place went to a new phone
  await done();
});

test('ids too short to be safe are not used', async () => {
  const tv = await ws('pad=tv'), code = (await tv.text()).slice(1);
  assert.equal((await padIn(code, 'abc')).got, 's1');
  assert.equal((await padIn(code, 'abc')).got, 's2');
  await done();
});

test('a silent phone is let go within a minute and the screen told; one whose browser answers pings stays', async () => {
  const r = await startRelay([], { MSNT_TIME_SCALE: '0.01' }); // 50 s are 0.5 s
  use(r);
  try {
    const tv = await ws('pad=tv'), code = (await tv.text()).slice(1);
    const a = await padIn(code), b = await padIn(code); // (no ids: an older pad.html is let go too)
    // A's page is in the background and sends no 'p', but its browser answers the relay's pings
    a.c.pong = d => a.c.sendPong(d);
    assert.deepEqual([await tv.text(), await tv.text()], ['j1', 'j2']);
    assert.equal(await tv.text(1500), 'l2');
    await b.c.gone();
    await sleep(700);
    assert.equal(a.c.closed, false);
    assert.deepEqual(tv.texts, []); // (and the screen itself, as quiet, stays)
    a.c.sendText('+l');
    assert.equal(await tv.text(), '1+l');
    await done();
  } finally { r.kill(); use(relay); }
});

test('a browser gone without a close frame stops waiting at once', async () => {
  const health = async () => (await fetch(`http://127.0.0.1:${httpPort}/health`)).json();
  const before = await health();
  const w = await ws('room=*&v=3', '10.4.4.4');
  await w.read(5);
  assert.equal((await health()).waiting, before.waiting + 1);
  w.destroy(); // only the TCP goodbye, as when a tab crashes or Caddy lets go
  await sleep(200);
  const h = await health();
  assert.equal(h.waiting, before.waiting);
  assert.equal(h.connections, before.connections);
  await done();
});

test('a reset while the relay answers the nearby list does not stop it', async () => {
  for (let i = 0; i < 20; i++) {
    const s = net.connect(httpPort, '127.0.0.1', () => s.write(`GET /net?${i & 1 ? 'list=1&build=1' : 'near=1'}&v=3 HTTP/1.1\r\nHost: x\r\n`
      + `Upgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: ${crypto.randomBytes(16).toString('base64')}\r\n`
      + `Sec-WebSocket-Version: 13\r\nX-Forwarded-For: 10.5.0.${i}\r\n\r\n`));
    s.on('error', () => {});
    s.on('data', () => s.resetAndDestroy());
  }
  await sleep(300);
  assert.equal(relay.exitCode, null);
  assert.equal((await fetch(`http://127.0.0.1:${httpPort}/health`)).status, 200);
  await done();
});

// ---------- step 2 (docs/planer/PLAN_MEDSPELARE.md): waiting open to all, and the list ----------
let askers = 0;
const asker = () => `10.100.${++askers >> 8}.${askers & 255}`; // a new address for each list asked for
const freshBuild = () => crypto.randomBytes(4).toString('hex').replace(/^0+/, '') || '1'; // a list nobody else has asked for
async function list(build, ip = asker()) {
  const c = await ws(`list=1&v=3${build ? `&build=${build}` : ''}`, ip);
  if (c.status !== 101) return { status: c.status };
  const [mark, n] = await c.read(2), rows = [];
  for (let k = 0; k < n; k++) {
    const h = await c.read(9);
    rows.push({ code: String.fromCharCode(...h.slice(0, 4)), kind: h[4], flags: h[5], secs: h[6] << 8 | h[7], name: Buffer.from(await c.read(h[8])).toString('utf8') });
  }
  await c.gone();
  return { status: 101, mark, rows };
}
// one who invites open to all: the code, then 5 and its own name
async function openWait(build, ip) {
  const c = await ws(`room=*&v=3&open=1&build=${build}`, ip);
  const [four, ...digits] = await c.read(5);
  assert.equal(four, 4);
  const [five, n] = await c.read(2);
  assert.equal(five, 5);
  return { c, code: String.fromCharCode(...digits), name: Buffer.from(await c.read(n)).toString('utf8') };
}

test('open: told its name, and listed for the same build from anywhere', async () => {
  const b = freshBuild();
  const w = await openWait(b, '10.7.0.1');
  assert.match(w.name, NAME);
  const l = await list(b);
  assert.equal(l.mark, 0xA1);
  assert.deepEqual(l.rows, [{ code: w.code, kind: 0, flags: 0, secs: 0, name: w.name }]);
  assert.deepEqual((await list(freshBuild())).rows, []); // another build sees nobody
  assert.deepEqual((await list(null)).rows, []); // no build: no list
  assert.deepEqual((await list(b.toUpperCase().padStart(8, '0'))).rows.map(r => r.code), [w.code]); // the same number, written otherwise
  await done();
});

test('not listed: only the code, no build, an older version, a named room', async () => {
  const b = freshBuild(), ip = '10.7.0.2';
  const priv = await ws(`room=*&v=3&build=${b}`, ip);
  await priv.read(5);
  const nob = await ws('room=*&v=3&open=1', ip);
  await nob.read(5);
  const v2 = await ws(`room=*&v=2&open=1&build=${b}`, ip);
  await v2.read(5);
  const named = await ws(`room=gladan&v=3&open=1&build=${b}`, ip);
  for (const c of [priv, nob, v2, named]) await c.nothing(100); // none is told a name
  assert.deepEqual((await list(b)).rows, []);
  const h = await (await fetch(`http://127.0.0.1:${httpPort}/health`)).json();
  assert.equal(h.open, 0);
  await done();
});

test('joining from the list: the one listed is the host, under the name in the list', async () => {
  const b = freshBuild();
  const w = await openWait(b, '10.7.0.3');
  const [row] = (await list(b)).rows;
  const guest = await ws(`room=${row.code}&join=1&v=3`, '10.7.0.4');
  const h = await w.c.hello(), g = await guest.hello();
  assert.equal(h.role, 1);
  assert.equal(g.role, 2);
  assert.equal(g.name, row.name);
  assert.notEqual(h.name, row.name);
  await sleep(1100); // the list is made again at most once a second
  assert.deepEqual((await list(b)).rows, []);
  const late = await ws(`room=${row.code}&join=1&v=3`, '10.7.0.5'); // someone else was first
  assert.deepEqual(await late.read(1), [0]);
  await done();
});

test('the list: longest waiting first, with the seconds waited', async () => {
  const b = freshBuild();
  const first = await openWait(b, '10.7.0.6');
  await sleep(1100);
  const second = await openWait(b, '10.7.0.7');
  const { rows } = await list(b);
  assert.deepEqual(rows.map(r => r.code), [first.code, second.code]);
  assert.ok(rows[0].secs >= 1 && rows[1].secs === 0, JSON.stringify(rows));
  await done();
});

test('at most 2 open from one address; a third waits with only the code', async () => {
  const b = freshBuild(), ip = '10.7.0.8';
  await openWait(b, ip);
  await openWait(b, ip);
  const third = await ws(`room=*&v=3&open=1&build=${b}`, ip);
  await third.read(5);
  await third.nothing();
  assert.equal((await list(b)).rows.length, 2);
  await done();
});

test('at most 8 in the list', async () => {
  const b = freshBuild();
  for (let i = 0; i < 10; i++) await openWait(b, `10.8.0.${i >> 1}`);
  assert.equal((await list(b)).rows.length, 8);
  const h = await (await fetch(`http://127.0.0.1:${httpPort}/health`)).json();
  assert.equal(h.open, 10);
  await done();
});

test('the list and the nearby list: a few times a second from one address', async () => {
  const ip = '10.9.0.1', b = freshBuild();
  for (let i = 0; i < 6; i++) assert.equal((await list(b, ip)).status, 101);
  assert.equal((await list(b, ip)).status, 503);
  assert.equal((await ws('near=1&v=3', ip)).status, 503); // the same count
  assert.equal((await list(b, '10.9.0.2')).status, 101); // another address may
  await sleep(400); // a little more than one more
  assert.equal((await list(b, ip)).status, 101);
  await done();
});

// the time limits, on the relay where they are 500 times shorter
test('an open wait ends after 10 minutes, one with only the code after 30', async () => {
  use(fast);
  try {
    const b = freshBuild();
    const o = await openWait(b, '10.10.0.1');
    const priv = await ws('room=*&v=3', '10.10.0.1');
    await priv.read(5);
    await o.c.gone(2000); // 1.2 s
    assert.equal(priv.closed, false);
    await priv.gone(4000); // 3.6 s
    await done();
  } finally { use(relay); }
});

test('a game held for one who dropped: let go after a minute', async () => {
  use(fast);
  try {
    const { host, guest, guestToken } = await pairV3();
    guest.destroy();
    assert.deepEqual(await host.frame(), [1, F_LOST]);
    await host.gone(1000); // 0.12 s
    const back = await ws(`token=${guestToken}&v=3`);
    assert.deepEqual(await back.read(1), [0]);
    await done();
  } finally { use(relay); }
});

test('a game where nothing comes either way: let go after two minutes', async () => {
  use(fast);
  try {
    const { host, guest } = await pairV3();
    await host.gone(1000); // 0.24 s
    await guest.gone(1000);
    await done();
  } finally { use(relay); }
});

// ---------- step 3: quick play ----------
// one who presses Snabbspel and waits: the code, then 5 and its name
async function quickWait(build, ip) {
  const c = await ws(`quick=1&v=3&build=${build}`, ip);
  const [four, ...digits] = await c.read(5);
  assert.equal(four, 4);
  const [five, n] = await c.read(2);
  assert.equal(five, 5);
  return { c, code: String.fromCharCode(...digits), name: Buffer.from(await c.read(n)).toString('utf8') };
}

test('quick play: the first waits, the second is paired with it at once', async () => {
  const b = freshBuild();
  const first = await quickWait(b, '10.11.0.1');
  assert.match(first.name, NAME);
  const [row] = (await list(b)).rows;
  assert.equal(row.code, first.code);
  assert.equal(row.flags, 1); // quick play
  const second = await ws(`quick=1&v=3&build=${b}`, '10.11.0.2');
  const h = await first.c.hello(), g = await second.hello();
  assert.equal(h.role, 1); // the one who waited is the host
  assert.equal(g.role, 2);
  assert.equal(g.name, first.name);
  assert.equal((await first.c.frame())[1], F_TOKEN);
  assert.equal((await second.frame())[1], F_TOKEN);
  first.c.send([2, 1, 9]);
  assert.deepEqual(await second.frame(), [2, 1, 9]);
  await done();
});

// the Mac's list over TCP: the same bytes as for the web, then closed
async function tcpList(build) {
  const c = await tcp(`MSNT - list v3 build=${build}`);
  const [mark, n] = await c.read(2), rows = [];
  for (let k = 0; k < n; k++) {
    const h = await c.read(9);
    rows.push({ code: String.fromCharCode(...h.slice(0, 4)), kind: h[4], flags: h[5], name: Buffer.from(await c.read(h[8])).toString('utf8') });
  }
  await c.gone();
  return { mark, rows };
}

test('TCP: the Mac reads the list, waits open as a Mac, and the web joins from the list', async () => {
  const b = freshBuild();
  const w = await openWait(b, '10.12.0.1');
  const l = await tcpList(b);
  assert.equal(l.mark, 0xA1);
  assert.deepEqual(l.rows, [{ code: w.code, kind: 0, flags: 0, name: w.name }]);
  w.c.destroy();
  const mac = await tcp(`MSNT * open v3 kind=mac build=${b.toUpperCase()}`);
  const [four, ...digits] = await mac.read(5);
  assert.equal(four, 4);
  const [five, n] = await mac.read(2);
  assert.equal(five, 5);
  const name = Buffer.from(await mac.read(n)).toString('utf8');
  assert.match(name, NAME);
  const code = String.fromCharCode(...digits);
  await sleep(1100); // (the list for a build is made again at most once a second)
  const row = (await list(b)).rows.find(r => r.code === code);
  assert.deepEqual(row && { kind: row.kind, flags: row.flags, name: row.name }, { kind: 1, flags: 0, name });
  const web = await ws(`room=${code}&join=1&v=3`, '10.12.0.2');
  const m = await mac.hello(), g = await web.hello();
  assert.equal(m.role, 1); assert.equal(g.role, 2);
  assert.equal(g.kind, 1); assert.equal(g.name, name);
  await done();
});

test('TCP: quick play from the Mac, paired with one waiting open, or waiting itself', async () => {
  const b = freshBuild();
  const w = await openWait(b, '10.12.0.3');
  const mac = await tcp(`MSNT - quick v3 kind=mac build=${b}`);
  const m = await mac.hello(), h = await w.c.hello();
  assert.equal(m.role, 2); assert.equal(m.name, w.name);
  assert.equal(h.role, 1); assert.equal(h.kind, 1);
  const b2 = freshBuild();
  const alone = await tcp(`MSNT - quick v3 kind=mac build=${b2}`);
  const [four] = await alone.read(5);
  assert.equal(four, 4);
  const [five, n] = await alone.read(2);
  assert.equal(five, 5);
  await alone.read(n);
  await sleep(50);
  const [row] = (await list(b2)).rows;
  assert.equal(row.kind, 1); assert.equal(row.flags, 1);
  const none = await tcp('MSNT - quick v3 kind=mac'); // no build: 0
  assert.deepEqual(await none.read(1), [0]);
  await done();
});

test('quick play takes the one who has waited longest, open or quick', async () => {
  const b = freshBuild();
  const older = await openWait(b, '10.11.0.3');
  const newer = await quickWait(b, '10.11.0.3'); // (the same address: it waits too)
  const c = await ws(`quick=1&v=3&build=${b}`, '10.11.0.5');
  assert.equal((await older.c.hello()).role, 1);
  assert.equal((await c.hello()).role, 2);
  await newer.c.nothing();
  await done();
});

test('quick play never pairs the same address, another build, or a private wait', async () => {
  const b = freshBuild(), ip = '10.11.0.6';
  const mine = await openWait(b, ip);
  const other = await openWait(freshBuild(), '10.11.0.7');
  const priv = await ws(`room=*&v=3&build=${b}`, '10.11.0.8');
  await priv.read(5);
  const me = await quickWait(b, ip); // waits itself instead
  for (const c of [mine.c, other.c, priv]) await c.nothing(100);
  const { rows } = await list(b);
  assert.deepEqual(rows.map(r => [r.code, r.flags]), [[mine.code, 0], [me.code, 1]]);
  const h = await (await fetch(`http://127.0.0.1:${httpPort}/health`)).json();
  assert.equal(h.quick, 1);
  await done();
});

test('quick play gets 0: an older version, no build, or two open already from the address', async () => {
  const b = freshBuild(), ip = '10.11.0.9';
  for (const q of [`quick=1&v=2&build=${b}`, 'quick=1&v=3']) {
    const c = await ws(q, '10.11.0.10');
    assert.deepEqual(await c.read(1), [0]);
    await c.gone();
  }
  await openWait(b, ip);
  await quickWait(b, ip);
  const third = await ws(`quick=1&v=3&build=${b}`, ip);
  assert.deepEqual(await third.read(1), [0]);
  await done();
});

test('quick play: at most 30 tries an hour from one address', async () => {
  const ip = '10.11.0.11';
  for (let i = 0; i < 30; i++) {
    const c = await ws(`quick=1&v=3&build=${freshBuild()}`, ip);
    assert.equal(c.status, 101);
    c.destroy();
  }
  assert.equal((await ws(`quick=1&v=3&build=${freshBuild()}`, ip)).status, 503);
  assert.equal((await ws(`quick=1&v=3&build=${freshBuild()}`, '10.11.0.12')).status, 101); // another address may
  assert.equal((await ws('room=*&v=3', ip)).status, 101); // and the address may still invite
  await done();
});

test('a quick wait ends after 10 minutes', async () => {
  use(fast);
  try {
    const q = await quickWait(freshBuild(), '10.11.0.13');
    await q.c.gone(2000); // 1.2 s
    await done();
  } finally { use(relay); }
});

// ---------- step 4: more made-up names ----------
test('the words for names: 750 names, short, in the font, none of the game\'s own', () => {
  const src = fs.readFileSync(RELAY, 'utf8');
  const words = k => [...src.match(new RegExp(`const ${k} = \\[([^\\]]*)\\]`))[1].matchAll(/'([^']+)'/g)].map(m => m[1]);
  const adj = words('ADJ'), noun = words('NOUN');
  assert.equal(adj.length, 25);
  assert.equal(noun.length, 30);
  assert.equal(new Set(adj).size, adj.length);
  assert.equal(new Set(noun).size, noun.length);
  for (const a of adj) for (const n of noun) {
    const name = `${a} ${n}`;
    assert.ok(name.length <= 20, name);
    assert.ok(Buffer.byteLength(name) <= 24, name);
    assert.match(name, /^[A-Za-zåäöÅÄÖ]+ [A-Za-zåäöÅÄÖ]+$/); // tools/bilder/build_font.py has these
  }
  for (const own of ['Näcken', 'Tomten', 'Maran', 'Mosslurven', 'Lasse', 'Majken', 'Stina', 'Kråkan', 'Vittran', 'Talgoxen', 'Bäckahästen', 'Skogsrået', 'Trollet', 'Bergtrollet'])
    assert.ok(!noun.includes(own), own);
});

test('those waiting open never share a name', async () => {
  const b = freshBuild(), names = [];
  for (let i = 0; i < 40; i++) names.push((await openWait(b, `10.12.0.${i >> 1}`)).name);
  assert.equal(new Set(names).size, 40, names.join(', '));
  await done();
});

// ---------- codes guessed wrong, and the Mac version's file ----------
test('at most 10 codes guessed wrong a minute from one address', async () => {
  const ip = '10.7.7.7';
  for (let i = 0; i < 10; i++) {
    const c = await ws('room=1234&join=1&v=3', ip);
    assert.equal(c.status, 101);
    assert.deepEqual(await c.read(1), [0]);
  }
  assert.equal((await ws('room=1234&join=1&v=3', ip)).status, 503);
  assert.equal((await ws('pad=4321', ip)).status, 503); // a phone guesses too
  assert.equal((await ws('room=*&v=3', ip)).status, 101); // asking for a code of one's own is no guess
  assert.equal((await ws('room=1234&join=1&v=3', '10.7.7.70')).status, 101); // another address still may
  await done();
});

test("a phone's code guessed wrong counts, and so does waiting in a four-digit room one was not given", async () => {
  for (let i = 0; i < 10; i++) assert.equal(await (await ws('pad=0000', '10.7.7.8')).text(), 'x');
  assert.equal((await ws('pad=0000', '10.7.7.8')).status, 503);
  assert.equal((await ws('room=1234&join=1&v=3', '10.7.7.8')).status, 503);
  for (let i = 0; i < 10; i++) assert.equal((await ws(`room=${5000 + i}&v=3`, '10.7.7.9')).status, 101);
  assert.equal((await ws('room=5999&v=3', '10.7.7.9')).status, 503);
  await done();
});

test("the Mac version's file: at most 6 times an hour from one address, over http and over TCP", async () => {
  const bin = crypto.randomBytes(300), hqx = Buffer.from('(This file must be converted with BinHex 4.0)\n');
  let crc = 0xFFFFFFFF;
  for (const b of bin) { crc ^= b; for (let k = 0; k < 8; k++) crc = crc & 1 ? 0xEDB88320 ^ (crc >>> 1) : crc >>> 1; }
  crc = (crc ^ 0xFFFFFFFF) >>> 0;
  const files = { '/version.txt': `7 ${bin.length} ${crc.toString(16)} midsommarnattens-tjuv.bin\n`,
    '/midsommarnattens-tjuv.bin': bin, '/midsommarnattens-tjuv.hqx': hqx };
  const site = http.createServer((q, s) => files[q.url] ? s.end(files[q.url]) : s.writeHead(404).end());
  const port = await new Promise(res => site.listen(0, '127.0.0.1', () => res(site.address().port)));
  const r = await startRelay(['--mac-url', `http://127.0.0.1:${port}/`]);
  use(r);
  try {
    const health = async () => (await fetch(`http://127.0.0.1:${r.http}/health`)).json();
    for (let i = 0; i < 50 && (await health()).mac_build !== 7; i++) await sleep(50);
    const get = () => fetch(`http://127.0.0.1:${r.http}/mac/midsommarnattens-tjuv.hqx`, { headers: { 'X-Forwarded-For': '10.8.8.8' } });
    for (let i = 0; i < 6; i++) assert.equal((await get()).status, 200);
    assert.equal((await get()).status, 429);
    assert.equal((await fetch(`http://127.0.0.1:${r.http}/mac/midsommarnattens-tjuv.hqx`, { headers: { 'X-Forwarded-For': '10.8.8.9' } })).status, 200);
    for (let i = 0; i < 6; i++) {
      const c = await tcp('MSNT - update 7');
      assert.equal(Buffer.from(await c.read(12)).readUInt32BE(0), 7);
      assert.equal((await c.read(bin.length)).length, bin.length);
    }
    const c = await tcp('MSNT - update 7');
    assert.deepEqual(await c.read(12), Array(12).fill(0));
    await c.gone();
  } finally {
    for (const c of open) c.destroy();
    open.clear();
    r.kill();
    site.close();
    use(relay);
  }
});

test("the Mac version's .hqx that did not come is asked for again", async () => {
  const bin = crypto.randomBytes(300), hqx = Buffer.from('(This file must be converted with BinHex 4.0)\n');
  let crc = 0xFFFFFFFF, there = false, asked = 0;
  for (const b of bin) { crc ^= b; for (let k = 0; k < 8; k++) crc = crc & 1 ? 0xEDB88320 ^ (crc >>> 1) : crc >>> 1; }
  crc = (crc ^ 0xFFFFFFFF) >>> 0;
  const site = http.createServer((q, s) => {
    if (q.url === '/version.txt') s.end(`7 ${bin.length} ${crc.toString(16)} midsommarnattens-tjuv.bin\n`);
    else if (q.url === '/midsommarnattens-tjuv.bin') { asked++; s.end(bin); }
    else if (q.url === '/midsommarnattens-tjuv.hqx' && there) s.end(hqx);
    else s.writeHead(503).end(); // (as in the middle of a deploy)
  });
  const port = await new Promise(res => site.listen(0, '127.0.0.1', () => res(site.address().port)));
  // the half hour between two looks is 3.6 s here
  const r = await startRelay(['--mac-url', `http://127.0.0.1:${port}/`], { MSNT_TIME_SCALE: '0.002' });
  try {
    const health = async () => (await fetch(`http://127.0.0.1:${r.http}/health`)).json();
    const get = () => fetch(`http://127.0.0.1:${r.http}/mac/midsommarnattens-tjuv.hqx`);
    for (let i = 0; i < 50 && (await health()).mac_build !== 7; i++) await sleep(50);
    assert.equal((await health()).mac_build, 7);
    assert.equal((await get()).status, 404);
    assert.match(await (await fetch(`http://127.0.0.1:${r.http}/mac`)).text(), /finns inte h&auml;r just nu/);
    there = true;
    let status = 404;
    for (let i = 0; i < 100 && status !== 200; i++) { await sleep(100); status = (await get()).status; }
    assert.equal(status, 200);
    assert.match(await (await fetch(`http://127.0.0.1:${r.http}/mac`)).text(), /H&auml;mta spelet/);
    assert.equal(asked, 1); // (the game itself was not fetched again)
  } finally {
    r.kill();
    site.close();
  }
});

test('/health', async () => {
  const r = await fetch(`http://127.0.0.1:${httpPort}/health`);
  const h = await r.json();
  for (const k of ['ok', 'waiting', 'playing', 'held', 'connections', 'pairs_since_start', 'mac_build', 'screens']) assert.ok(k in h, k);
  assert.equal(h.ok, true);
  assert.equal(h.mac_build, 0);
  assert.ok(h.pairs_since_start > 0);
  await done();
});

// ---------- the update on the server (tools/relay/server/msnt-relay-update) ----------
// The script as it is, with its folder, its source and the relay's /health given here, and a
// systemctl of our own that only notes the restart.
const UPDATE = new URL('./server/msnt-relay-update', import.meta.url).pathname;
const hasSh = ['sh', 'curl', 'cmp'].every(c => spawnSync('sh', ['-c', `command -v ${c}`]).status === 0);
function updater(healthUrl) {
  const d = fs.mkdtempSync(path.join(dir, 'update-')), bin = path.join(d, 'bin'), at = path.join(d, 'opt');
  fs.mkdirSync(bin); fs.mkdirSync(at);
  fs.writeFileSync(path.join(bin, 'systemctl'), `#!/bin/sh\necho "$@" >> "${path.join(d, 'restarts')}"\n`, { mode: 0o755 });
  fs.writeFileSync(path.join(at, 'relay.mjs'), '// the old one\n');
  fs.writeFileSync(path.join(d, 'new.mjs'), '// the new one\n');
  const u = {
    since: path.join(at, 'ny-sedan'),
    async run() { // (not spawnSync: the test's own server must be able to answer meanwhile)
      const r = spawn('sh', [UPDATE], { stdio: ['ignore', 'ignore', 'pipe'], env: { ...process.env, PATH: `${bin}${path.delimiter}${process.env.PATH}`,
        MSNT_RELAY_DIR: at, MSNT_RELAY_URL: `file://${path.join(d, 'new.mjs')}`, MSNT_RELAY_HEALTH: healthUrl } });
      let err = '';
      r.stderr.on('data', x => { err += x; });
      assert.equal(await new Promise(res => r.on('close', res)), 0, err);
    },
    restarts: () => fs.existsSync(path.join(d, 'restarts')) ? fs.readFileSync(path.join(d, 'restarts'), 'utf8').trim().split('\n') : [],
    current: () => fs.readFileSync(path.join(at, 'relay.mjs'), 'utf8'),
  };
  return u;
}

test('the update waits for a game held for those who dropped, also with no connection left', { skip: !hasSh && 'no sh, curl or cmp here' }, async () => {
  const r = await startRelay([], { MSNT_TIME_SCALE: '0.03' }); // a minute is 1.8 s
  use(r);
  try {
    const u = updater(`http://127.0.0.1:${r.http}/health`);
    const { host, guest, hostToken } = await pairV3();
    host.destroy(); guest.destroy();
    await sleep(150);
    const h = await (await fetch(`http://127.0.0.1:${r.http}/health`)).json();
    assert.equal(h.connections, 0);
    assert.equal(h.held, 2);
    await u.run();
    assert.deepEqual(u.restarts(), []);
    assert.equal(u.current(), '// the old one\n');
    assert.ok(fs.existsSync(u.since)); // the day it may wait at most has begun
    // one is back, the other still away: a connection, and held too
    const back = await ws(`token=${hostToken}&v=3`);
    assert.deepEqual(await back.read(1), [3]);
    await u.run();
    assert.deepEqual(u.restarts(), []);
    back.destroy();
    // nobody came back: the relay lets the game go after its minute, and the next run changes it
    assert.equal(await settled(r, 0), 0);
    await u.run();
    assert.deepEqual(u.restarts(), ['restart msnt-relay']);
    assert.equal(u.current(), '// the new one\n');
    assert.ok(!fs.existsSync(u.since));
    open.clear();
  } finally { use(relay); r.kill(); }
});

test('the update: at once when nobody plays or the relay does not answer, after a day all the same', { skip: !hasSh && 'no sh, curl or cmp here' }, async () => {
  const answers = body => new Promise(res => {
    const s = http.createServer((req, rs) => rs.end(body)).listen(0, '127.0.0.1', () => res(s));
  });
  const verdict = async body => {
    const s = await answers(body);
    try { const u = updater(`http://127.0.0.1:${s.address().port}/health`); await u.run(); return u.restarts().length === 1; } finally { s.close(); }
  };
  // the relay's own answer with nobody there, and the same from an older relay with no "held"
  const idle = await (await fetch(`http://127.0.0.1:${httpPort}/health`)).json();
  assert.equal(await verdict(JSON.stringify({ ...idle, connections: 0, held: 0 })), true);
  assert.equal(await verdict('{"ok":true,"waiting":0,"playing":0,"connections":0,"pairs_since_start":3}'), true);
  assert.equal(await verdict('{"ok":true,"connections":0}'), true);
  assert.equal(await verdict(JSON.stringify({ ...idle, connections: 0, held: 10 })), false);
  assert.equal(await verdict(JSON.stringify({ ...idle, connections: 3, held: 0 })), false);
  assert.equal(await verdict('{"ok":true,"waiting":0,"playing":1,"connections":2,"pairs_since_start":3}'), false);
  // no answer at all: changed at once
  const u = updater(`http://127.0.0.1:${await freePort()}/health`);
  await u.run();
  assert.deepEqual(u.restarts(), ['restart msnt-relay']);
  // held for more than a day (never so with a relay that lets go after a minute): changed all the same
  const s = await answers(JSON.stringify({ ...idle, connections: 0, held: 2 }));
  try {
    const w = updater(`http://127.0.0.1:${s.address().port}/health`);
    await w.run();
    assert.deepEqual(w.restarts(), []);
    fs.writeFileSync(w.since, String(Math.floor(Date.now() / 1000) - 86401));
    await w.run();
    assert.deepEqual(w.restarts(), ['restart msnt-relay']);
  } finally { s.close(); }
});

test('a request target that is not a URL is turned away, and the relay goes on', async () => {
  const raw = text => new Promise(res => {
    let got = '';
    const s = net.connect(httpPort, '127.0.0.1', () => s.write(text));
    s.on('data', d => { got += d; });
    s.on('error', () => {});
    s.on('close', () => res(got));
    setTimeout(() => s.destroy(), 1000);
  });
  assert.match(await raw('GET http://[ HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n'), /^HTTP\/1.1 400/);
  await raw('GET //x:99999/net HTTP/1.1\r\nHost: x\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n'
    + 'Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n');
  const h = await (await fetch(`http://127.0.0.1:${httpPort}/health`)).json();
  assert.equal(h.ok, true);
});

test('a null byte in the path is turned away by a relay that serves the site, and it goes on', async () => {
  fs.writeFileSync(path.join(dir, 'index.html'), 'hej');
  // (startRelay gives --no-site: an own start here)
  const p = await freePort(), t = await freePort();
  const r = spawn(process.execPath, [RELAY, dir, '--mac-url', 'none', '--port', String(p), '--tcp', String(t)], { stdio: ['ignore', 'pipe', 'ignore'] });
  try {
    await new Promise((res, rej) => { let l = ''; r.stdout.on('data', d => { l += d; if (l.includes('Spelet:')) res(); }); r.on('exit', () => rej(new Error('stopped'))); });
    for (const f of ['/%00', '/a%00b.html']) assert.equal((await fetch(`http://127.0.0.1:${p}${f}`)).status, 400);
    assert.equal(await (await fetch(`http://127.0.0.1:${p}/`)).text(), 'hej');
  } finally { r.kill(); }
});

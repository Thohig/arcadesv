#!/usr/bin/env node
// A test of the relay (tools/relay/relay.mjs) as it works today, over WebSocket and TCP, so that
// new things in it can be checked against the old ways (docs/PLAN_MEDSPELARE.md, step 1).
//
//   node tools/relay/relay_test.mjs
//
// It starts its own relay on free ports, with no site and no Mac updates, and stops it at the
// end. Node only: no packages. The relay trusts X-Forwarded-For from 127.0.0.1 (it sits behind
// Caddy), so a WebSocket here can pretend to come from another home network.
import { test, before, after } from 'node:test';
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import net from 'node:net';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import crypto from 'node:crypto';

const RELAY = new URL('./relay.mjs', import.meta.url).pathname;
const F_BYE = 5, F_LOST = 0x41, F_BACK = 0x42, F_TOKEN = 0x43, F_REPORT = 0x50;
const NAME = /^\p{L}+ \p{L}+$/u; // a made-up name, like "Glada Ekorren"

let relay, httpPort, tcpPort, dir, reports;
const open = new Set(); // every connection a test made, closed after it

const freePort = () => new Promise(res => {
  const s = net.createServer().listen(0, '127.0.0.1', () => { const p = s.address().port; s.close(() => res(p)); });
});

before(async () => {
  httpPort = await freePort();
  tcpPort = await freePort();
  dir = fs.mkdtempSync(path.join(os.tmpdir(), 'msnt-relay-'));
  reports = path.join(dir, 'reports.jsonl');
  relay = spawn(process.execPath, [RELAY, '--no-site', '--mac-url', 'none', '--port', String(httpPort), '--tcp', String(tcpPort), '--reports', reports],
    { stdio: ['ignore', 'pipe', 'inherit'] });
  relay.log = '';
  await new Promise((res, rej) => {
    relay.stdout.on('data', d => { relay.log += d; if (relay.log.includes('Mac, SDL:')) res(); });
    relay.on('exit', c => rej(new Error(`the relay stopped (${c})`)));
  });
});
after(() => {
  for (const c of open) c.destroy();
  relay.kill();
  fs.rmSync(dir, { recursive: true, force: true });
});
// each test closes what it opened, so that the next starts with no one waiting
const done = async () => {
  for (const c of open) c.destroy();
  open.clear();
  await sleep(100);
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

test('at most 12 connections from one address', async () => {
  const ip = '10.3.3.3';
  for (let i = 0; i < 12; i++) assert.equal((await ws(`room=grans${i}&v=3`, ip)).status, 101);
  assert.equal((await ws('room=grans99&v=3', ip)).status, 503);
  assert.equal((await ws('room=grans99&v=3', '10.3.3.4')).status, 101); // another address still may
  await done();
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

test('/health', async () => {
  const r = await fetch(`http://127.0.0.1:${httpPort}/health`);
  const h = await r.json();
  for (const k of ['ok', 'waiting', 'playing', 'held', 'connections', 'pairs_since_start', 'mac_build', 'screens']) assert.ok(k in h, k);
  assert.equal(h.ok, true);
  assert.equal(h.mac_build, 0);
  assert.ok(h.pairs_since_start > 0);
  await done();
});

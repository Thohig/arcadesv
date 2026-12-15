// Films the second trailer's game shots ("Välj två", docs/planer/PLAN_TRAILER2.md) from the web page's
// trailer mode (index.html?trailer, version 2) in a headless Chromium: one film a shot,
// <out dir>/k07.mp4 and so on, a game step a picture at 50 a second, encoded as the pictures come
// by tools/film/encode_stream.swift. The page's clock is ours, as in tools/film/game.mjs: 20 ms
// a picture, so whatever the page animates by its clock moves with the game, and every film is
// the same every time.
//   node record2.mjs <chrome> <url> <encoder> <out dir> [shot …] [--size W H] [--version N]
//                    [--namn X] [--djup <from s> <s> <k0> <k1>]
// Without shots, all of them.
// The third trailer ("Papperteatern", docs/planer/PLAN_TRAILER3.md) films version 3 in 2,5D
// (url ?trailer&3d=1&jul=1): the page's Math.random is then seeded, so the 2,5D's snow and
// flicker are the same every time, and each shot waits for the level's 2,5D set before its
// first picture. --namn: the films' names, X07.mp4 (k07.mp4 if left out). --djup: the depth
// (MSNT_3D.depth) goes from k0 to k1 over the given seconds of the shot, k0 before them.
import { spawn } from 'node:child_process';
import { mkdirSync, rmSync } from 'node:fs';
import { join } from 'node:path';
import { tmpdir } from 'node:os';

const args = process.argv.slice(2);
let W = 1920, H = 1080;
const si = args.indexOf('--size');
if (si >= 0) { W = +args[si + 1]; H = +args[si + 2]; args.splice(si, 3); }
const opt = (name, n) => { const i = args.indexOf(name); if (i < 0) return null; const v = args.slice(i + 1, i + 1 + n); args.splice(i, n + 1); return v; };
const VERSION = +(opt('--version', 1) || [2])[0];
const NAME = (opt('--namn', 1) || ['k'])[0];
const DEPTH = (opt('--djup', 4) || []).map(Number); // [from s, s, k0, k1], or none
const [chrome, url, encoder, out, ...wanted] = args;
if (!out) { console.error('användning: node record2.mjs <chrome> <url> <kodare> <ut-mapp> [klipp …] [--size bredd höjd]'); process.exit(2); }
const FPS = 50, MS = 1000 / FPS;
const depthAt = f => {
  if (!DEPTH.length) return null;
  const [from, secs, k0, k1] = DEPTH, u = Math.max(0, Math.min(1, (f / FPS - from) / secs));
  return k0 + (k1 - k0) * u * u * (3 - 2 * u);
};
mkdirSync(out, { recursive: true });

const profile = join(tmpdir(), `msnt-trailer2-${process.pid}`);
const proc = spawn(chrome, ['--headless', '--enable-unsafe-swiftshader', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--hide-scrollbars',
  '--mute-audio', `--window-size=${W},${H}`, '--force-device-scale-factor=1', 'about:blank'], { stdio: ['ignore', 'ignore', 'pipe'] });
const wsUrl = await new Promise((ok, no) => {
  let buf = '';
  proc.stderr.on('data', d => { buf += d; const m = buf.match(/DevTools listening on (ws:\/\/\S+)/); if (m) ok(m[1]); });
  proc.on('exit', c => no(new Error(`chrome slutade (${c})`)));
});
const browser = new WebSocket(wsUrl);
await new Promise(r => browser.addEventListener('open', r, { once: true }));
let nextId = 1;
const waiting = new Map();
browser.addEventListener('message', ev => {
  const m = JSON.parse(ev.data);
  if (m.id && waiting.has(m.id)) { const w = waiting.get(m.id); waiting.delete(m.id); m.error ? w.no(new Error(m.error.message)) : w.ok(m.result); }
});
const send = (method, params = {}, sessionId) => new Promise((ok, no) => {
  const id = nextId++; waiting.set(id, { ok, no });
  browser.send(JSON.stringify({ id, method, params, sessionId }));
});
const { targetId } = await send('Target.createTarget', { url: 'about:blank' });
const { sessionId } = await send('Target.attachToTarget', { targetId, flatten: true });
const page = (m, p) => send(m, p, sessionId);
await page('Emulation.setDeviceMetricsOverride', { width: W, height: H, deviceScaleFactor: 1, mobile: false });
await page('Emulation.setFocusEmulationEnabled', { enabled: true });
await page('Page.enable');
// the page's clock, as tools/film/game.mjs keeps it (no Web Audio: the sound is msnt_trailer2's)
await page('Page.addScriptToEvaluateOnNewDocument', { source: `(() => {
  window.AudioContext = undefined; window.webkitAudioContext = undefined;
  if (${VERSION >= 3}) { // xorshift from a seed, as tools/bilder/jamfor_25d.mjs (2,5D's snow and flicker)
    let r = 1; window.__seedRandom = n => { r = n >>> 0 || 1; };
    Math.random = () => { r ^= r << 13; r >>>= 0; r ^= r >>> 17; r ^= r << 5; r >>>= 0; return r / 4294967296; };
  }
  const BASE = ${Date.UTC(2026, 5, 19, 20, 0, 0)};
  let now = 0, q = [], timers = [], nextId = 1;
  performance.now = () => now;
  const RealDate = Date;
  window.Date = class extends RealDate { constructor(...a) { super(...(a.length ? a : [BASE + now])); } static now() { return BASE + now; } };
  window.requestAnimationFrame = cb => { q.push(cb); return q.length; };
  window.cancelAnimationFrame = () => {};
  window.setTimeout = (fn, ms, ...a) => { const id = nextId++; timers.push({ id, at: now + Math.max(0, +ms || 0), fn, a }); return id; };
  window.setInterval = (fn, ms, ...a) => { const id = nextId++; timers.push({ id, at: now + Math.max(1, +ms || 1), fn, a, every: Math.max(1, +ms || 1) }); return id; };
  window.clearTimeout = window.clearInterval = id => { timers = timers.filter(t => t.id !== id); };
  window.__filmTick = ms => {
    const end = now + ms;
    for (;;) {
      timers.sort((x, y) => x.at - y.at || x.id - y.id);
      const t = timers[0];
      if (!t || t.at > end) break;
      now = Math.max(now, t.at);
      if (t.every) t.at += t.every; else timers.shift();
      try { typeof t.fn === 'function' ? t.fn(...t.a) : 0; } catch (e) { console.error(e); }
    }
    now = end;
    const cbs = q; q = [];
    for (const cb of cbs) cb(now);
    return cbs.length;
  };
})();` });
const js = async code => {
  const r = await page('Runtime.evaluate', { expression: code, awaitPromise: true, returnByValue: true });
  if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text);
  return r.result.value;
};
await page('Page.navigate', { url });
for (let i = 0; i < 600 && !(await js("typeof MSNT_TRAILER !== 'undefined'").catch(() => false)); i++) {
  await js('typeof __filmTick === "function" && __filmTick(50)').catch(() => 0);
  await new Promise(r => setTimeout(r, 100));
}
const count = await js(`MSNT_TRAILER.count(${VERSION})`);
const shots = wanted.length ? wanted.map(Number) : [...Array(count).keys()];
// a picture of the page, waiting out a capture that never comes back (it is tried again)
async function capture(frame) {
  for (let tries = 0; ; tries++) {
    const r = await Promise.race([page('Page.captureScreenshot', { format: 'jpeg', quality: 95 }), new Promise(r => setTimeout(r, 3000, null))]);
    if (r) return Buffer.from(r.data, 'base64');
    console.log(`  (bilden kom inte vid bild ${frame}, försök ${tries + 1})`);
  }
}
for (const s of shots) {
  const file = join(out, `${NAME}${String(s).padStart(2, '0')}.mp4`);
  const enc = spawn(encoder, [file, String(FPS), 'hevc', String(Math.round(40 * W * H / (1920 * 1080)))], { stdio: ['pipe', 'ignore', 'inherit'] });
  const encDone = new Promise(r => enc.on('exit', r));
  const write = buf => new Promise(r => {
    const h = Buffer.alloc(4); h.writeUInt32LE(buf.length);
    enc.stdin.write(h);
    if (enc.stdin.write(buf)) r(); else enc.stdin.once('drain', r);
  });
  if (VERSION >= 3) await js(`__seedRandom(${s + 17}), 1`);
  if (DEPTH.length) await js(`window.MSNT_3D && MSNT_3D.depth(${depthAt(0)}), 1`);
  const info = await js(`MSNT_TRAILER.start(${VERSION}, ${s})`);
  // the new level's pictures in before its first picture
  // (the page's own setTimeout is ours and stands still: the time limit is kept out here)
  await Promise.race([js(`Promise.all([...document.querySelectorAll('image')].map(i => i.href && i.href.baseVal ? new Promise(r => { const m = new Image(); m.onload = m.onerror = r; m.src = i.href.baseVal; }) : 0)).then(() => 1)`), new Promise(r => setTimeout(r, 4000))]);
  await new Promise(r => setTimeout(r, 300));
  // in 2,5D: the level's set loaded (it is asked for by the drawing) before picture 0
  if (await js('!!MSNT_TRAILER.ready')) {
    let n = 0;
    while (!(await js('MSNT_TRAILER.prepare(), MSNT_TRAILER.ready()'))) {
      if (++n > 300) throw new Error(`klipp ${s}: 2,5D kom aldrig igång`);
      await new Promise(r => setTimeout(r, 100));
    }
  }
  for (let f = 0; f < info.frames; f++) {
    const k = depthAt(f);
    await js(`${k == null ? '' : `MSNT_3D.depth(${k}), `}__filmTick(${MS}), MSNT_TRAILER.frame(${f}), 1`);
    await write(await capture(f));
  }
  enc.stdin.end();
  await encDone;
  console.log(`klipp ${s}: ${info.frames} bilder i ${file}`);
}
browser.close();
proc.kill();
try { rmSync(profile, { recursive: true, force: true }); } catch { /* (Chromium may still be writing to it) */ }
process.exit(0);

// Films the whole game in the web version (index.html?film) in a headless Chromium, as a person
// would see it: the title, the story book filled in with the keys, and then the whole chase
// played by the computer (platform/common/film.h) to the end screen. The page's clock is
// ours, 20 ms a picture, and its frame loop is called once a picture, so every picture
// is exactly one game step and the film is the same every time. The pictures go straight to
// tools/film/encode_stream.swift; nothing is kept on disk but the film.
//   node game.mjs <chrome> <url> <encoder> <out.mp4> [width height [scale]] [max pictures]
// (a lone number after width and height is the scale if it is at most 8: no film is that short)
// Writes <out.mp4>.json: the picture where the chase's first step is shown, for the sound.
import { spawn } from 'node:child_process';
import { writeFileSync, rmSync } from 'node:fs';
import { join } from 'node:path';
import { tmpdir } from 'node:os';

const [chrome, url, encoder, out, ...rest] = process.argv.slice(2);
if (!out) { console.error('användning: node game.mjs <chrome> <url> <kodare> <ut.mp4> [bredd höjd [skala]] [antal bilder]'); process.exit(2); }
let W = 1920, H = 1080, SCALE = 1;
if (rest.length >= 2 && +rest[0] && +rest[1]) { W = +rest[0]; H = +rest[1]; rest.splice(0, 2); if (rest.length >= 2 || (+rest[0] > 0 && +rest[0] <= 8)) SCALE = +rest.shift(); }
const limit = rest[0] ? +rest[0] : 400000; // pictures in all, the title and book included
const FPS = 50, MS = 1000 / FPS;

const enc = spawn(encoder, [out, String(FPS), 'hevc', String(Math.round(14 * W * H * SCALE * SCALE / (1920 * 1080)))], { stdio: ['pipe', 'inherit', 'inherit'] });
const encDone = new Promise(r => enc.on('exit', r));
const profile = join(tmpdir(), `msnt-film-${process.pid}`);
const proc = spawn(chrome, ['--headless', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--hide-scrollbars',
  '--mute-audio', '--enable-unsafe-swiftshader', `--window-size=${W},${H}`, `--force-device-scale-factor=${SCALE}`, 'about:blank'], { stdio: ['ignore', 'ignore', 'pipe'] });
const wsUrl = await new Promise((ok, no) => {
  let buf = '';
  proc.stderr.on('data', d => { buf += d; const m = buf.match(/DevTools listening on (ws:\/\/\S+)/); if (m) ok(m[1]); });
  proc.on('exit', c => no(new Error(`chrome slutade (${c})`)));
});
const browser = new WebSocket(wsUrl);
await new Promise(r => browser.addEventListener('open', r, { once: true }));
let nextId = 1;
const waiting = new Map(), listeners = new Map();
browser.addEventListener('message', ev => {
  const m = JSON.parse(ev.data);
  if (m.id && waiting.has(m.id)) { const w = waiting.get(m.id); waiting.delete(m.id); m.error ? w.no(new Error(m.error.message)) : w.ok(m.result); }
  else if (m.method && listeners.has(m.method)) { const l = listeners.get(m.method); listeners.delete(m.method); l(m.params); }
});
const send = (method, params = {}, sessionId) => new Promise((ok, no) => {
  const id = nextId++; waiting.set(id, { ok, no });
  browser.send(JSON.stringify({ id, method, params, sessionId }));
});
let frame = 0;
const dbg = process.env.FILM_DEBUG ? (...a) => console.log(...a) : () => {}; // FILM_DEBUG=1: every call
const { targetId } = await send('Target.createTarget', { url: 'about:blank' });
const { sessionId } = await send('Target.attachToTarget', { targetId, flatten: true });
const page = (m, p) => send(m, p, sessionId);
await page('Emulation.setDeviceMetricsOverride', { width: W, height: H, deviceScaleFactor: SCALE, mobile: false });
await page('Emulation.setFocusEmulationEnabled', { enabled: true });
await page('Page.enable');
// The page's clock is ours: performance.now, Date, its timers and its frame loop move 20 ms a
// picture when we say so, so every picture is exactly one game step however long a picture
// takes to make. (Chromium's own virtual time stops its screenshots once a menu opens.)
// A midsummer night in June, so the book does not ask about Christmas.
await page('Page.addScriptToEvaluateOnNewDocument', { source: `(() => {
  // no Web Audio: the film's sound is tools/film/film_mac.c's
  window.AudioContext = undefined; window.webkitAudioContext = undefined;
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
// a new background: its pictures in before the next picture is taken
const pictures = () => Promise.race([js(`Promise.all([...document.querySelectorAll('image')].map(i => i.href && i.href.baseVal ? new Promise(r => { const m = new Image(); m.onload = m.onerror = r; m.src = i.href.baseVal; }) : 0)).then(() => 1)`), new Promise(r => setTimeout(r, 4000, 0))]);
let bgSeen = '';
const advance = ms => js(`__filmTick(${ms})`);
const js = async code => {
  dbg('js', code.slice(0, 60));
  const r = await page('Runtime.evaluate', { expression: code, awaitPromise: true, returnByValue: true });
  if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text);
  return r.result.value;
};
await page('Page.navigate', { url });
for (let i = 0; i < 600 && !(await js("typeof MSNT_DEBUG !== 'undefined' && !!MSNT_DEBUG.core()").catch(() => false)); i++) await new Promise(r => setTimeout(r, 100));
await advance(500);

let firstStep = -1, firstStepAt = -1;
const write = buf => new Promise(r => {
  const h = Buffer.alloc(4); h.writeUInt32LE(buf.length);
  enc.stdin.write(h);
  if (enc.stdin.write(buf)) r(); else enc.stdin.once('drain', r);
});
const t0 = Date.now();
async function shoot() {
  dbg('advance', frame);
  const bg = await js(`__filmTick(${MS}), (document.getElementById("skyimg") || {}).getAttribute?.("href") || ""`);
  if (bg !== bgSeen) { bgSeen = bg; await pictures(); await new Promise(r => setTimeout(r, 300)); }
  dbg('shot');
  let data = null;
  for (let tries = 0; !data; tries++) {
    const r = await Promise.race([page('Page.captureScreenshot', { format: 'jpeg', quality: 93 }), new Promise(r => setTimeout(r, 3000, null))]);
    if (r) data = r.data;
    else console.log(`  (bilden kom inte vid bild ${frame}, försök ${tries + 1})`);
  }
  await write(Buffer.from(data, 'base64'));
  frame++;
}
const hold = async seconds => { for (let n = Math.round(seconds * FPS); n > 0; n--) await shoot(); };
const KEYS = { Enter: 13, Escape: 27, ArrowDown: 40, ArrowUp: 38, ArrowRight: 39, ArrowLeft: 37 };
// (as events in the page: Chromium's own key input waits for a frame, which never comes while
// the clock is paused)
async function key(k, after = 0.5) {
  const ev = t => dbg('key', t, k) || js(`window.dispatchEvent(new KeyboardEvent('${t}', { key: '${k}', code: '${k}', keyCode: ${KEYS[k]}, which: ${KEYS[k]}, bubbles: true, cancelable: true })), 1`);
  await ev('keydown');
  await shoot(); await shoot();
  await ev('keyup');
  await hold(after);
}
const menu = () => js('(() => { const m = MSNT_DEBUG.menu(); return { screen: m.screen, sel: m.sel, items: m.items, rows: (() => { const r = [...document.querySelectorAll("#start p.brow:not(.bfixed)")].map(p => p.innerText); let k = 0; return m.items.map(it => it === "keys" || it === "bturn" ? "" : r[k++] || ""); })() }; })()');
// the book: row `id` until its words match `want`
async function answer(id, want) {
  let m = await menu();
  const at = m.items.indexOf(id);
  if (at < 0) return console.log(`  (ingen rad ${id})`);
  while (m.sel !== at) { await key(m.sel < at ? 'ArrowDown' : 'ArrowUp', 0.35); m = await menu(); }
  const seen = [];
  for (let i = 0; i < 8 && !want.test(m.rows[m.items.indexOf(id)] || ''); i++) {
    await key('ArrowRight', 0.6); m = await menu(); seen.push(m.rows[m.items.indexOf(id)]);
  }
  console.log(`  ${id}: ${m.rows[m.items.indexOf(id)]}${want.test(m.rows[m.items.indexOf(id)] || '') ? '' : '   (hittade inte ' + want + '; såg ' + JSON.stringify(seen) + ')'}`);
  await hold(0.8);
}

// ---- the title and the book ----
console.log('titeln');
await hold(14);
await key('Enter', 2);
console.log('meny:', (await menu()).screen);
await key('Enter', 2.5);
console.log('sagoboken:', (await menu()).items.join(' '));
await answer('bhow', /samma tangentbord/);
await answer('easy', /modiga som bergtroll/);
await answer('helper', /talgox/);
// to the key card's row (it has no words to answer: Right would only move to Vänd blad), as film_mac.c
{ let m = await menu(); const at = m.items.indexOf('keys'); while (m.sel !== at) { await key(m.sel < at ? 'ArrowDown' : 'ArrowUp', 0.35); m = await menu(); } }
await hold(0.8);
await key('Enter', 4); // the key card
await key('Escape', 1.5);
{ let m = await menu(); const at = m.items.indexOf('bturn'); while (m.sel !== at) { await key(m.sel < at ? 'ArrowDown' : 'ArrowUp', 0.35); m = await menu(); } }
await hold(1.5);
await key('Enter', 0);

// ---- the chase, to the end screen ----
console.log('jakten börjar', await js('window.MSNT_3D ? "2,5D " + MSNT_3D.stats().active : "SVG"'));
const steps = () => js('MSNT_DEBUG.core()._msnt_film_steps()');
let endAt = -1, lastLog = 0;
while (frame < limit) {
  await shoot();
  if (firstStep < 0) { const s = await steps(); if (s > 0) { firstStep = s; firstStepAt = frame - 1; } }
  if (frame % 250 === 0) {
    const st = await js('(() => { const c = MSNT_DEBUG.core(); return { mode: c._msnt_mode(), level: c._msnt_level(), page: c._msnt_page(), steps: c._msnt_film_steps(), screen: MSNT_DEBUG.menu().screen, shown: document.getElementById("start").style.display }; })()');
    if (frame - lastLog >= 3000) {
      lastLog = frame;
      const el = (Date.now() - t0) / 1000;
      console.log(`${frame} bilder (${(frame / FPS / 60).toFixed(1)} min film, ${(el / 60).toFixed(0)} min, ${(frame / el).toFixed(1)}/s) läge ${st.mode} bana ${st.level} sida ${st.page} steg ${st.steps} (${frame - firstStepAt - st.steps + firstStep})`);
    }
    if (endAt < 0 && st.mode === 3) { endAt = frame; console.log(`slutet vid ${frame}`); }
  }
  if (endAt >= 0 && frame - endAt > 25 * FPS) break;
}
const lastSteps = await steps();
console.log(`${frame} bilder; första steget i bild ${firstStepAt}, steg ${firstStep}..${lastSteps}`);
writeFileSync(out + '.json', JSON.stringify({ fps: FPS, frames: frame, firstStepAt, firstStep, lastSteps, endAt }));
enc.stdin.end();
await encDone;
browser.close();
proc.kill();
try { rmSync(profile, { recursive: true, force: true, maxRetries: 10, retryDelay: 200 }); } catch {} // Chromium may still be writing to it
process.exit(0);

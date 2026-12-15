// A film that shows the old drawing (SVG) and the new (2,5D, docs/planer/PLAN_25D.md) side by side:
// the same scenes, the same steps. Two copies of the page (?film, so the computer plays both
// figures from seed 1) stand in a page of their own, one of them with &3d=0 (the SVG); the clock of both is
// ours, 20 ms a picture as in game.mjs, so both are always at the same step of the same game.
//   node jamfor_25d.mjs <chrome> <site url> <site dir> <encoder> <out.mp4>
import { spawn } from 'node:child_process';
import { writeFileSync, rmSync } from 'node:fs';
import { join } from 'node:path';
import { tmpdir } from 'node:os';

const [chrome, site, siteDir, encoder, out] = process.argv.slice(2);
if (!out) { console.error('användning: node jamfor_25d.mjs <chrome> <sajtens adress> <sajtens mapp> <kodare> <ut.mp4>'); process.exit(2); }
const W = 1920, H = 1080, FPS = 50, MS = 1000 / FPS;
// the scenes: level (index in the campaign), Christmas or not, seconds, and the words under them
const SCENES = [
  { level: 0, jul: false, s: 14, text: 'Trädgården 1-1, midsommarnatt' },
  { level: 3, jul: false, s: 16, text: 'Skogen 2-1, midsommarnatt' },
  { level: 3, jul: true, s: 14, text: 'Skogen 2-1, julnatt' },
  { level: 4, jul: false, s: 16, text: 'Glidflykten 2-2, midsommarnatt' },
  { level: 5, jul: true, s: 16, text: 'Skogsrået 2-3, julnatt' },
];

// the page that holds both
writeFileSync(join(siteDir, 'jamfor_25d.html'), `<!DOCTYPE html><html lang="sv"><head><meta charset="utf-8"><style>
html, body { margin: 0; width: ${W}px; height: ${H}px; overflow: hidden; background: #1d1a16; color: #f4eedf; font-family: Georgia, serif; }
.f { position: absolute; top: 290px; width: 952px; height: 536px; border: 0; background: #000; }
#a { left: 4px; } #b { left: 964px; }
.h { position: absolute; top: 210px; width: 960px; text-align: center; font-size: 44px; font-style: italic; }
#t { position: absolute; top: 880px; width: 100%; text-align: center; font-size: 40px; }
#u { position: absolute; top: 90px; width: 100%; text-align: center; font-size: 56px; }
</style></head><body><div id="u">Förr och nu: papperteatern</div>
<div class="h" style="left:4px">Förr: SVG</div><div class="h" style="left:964px">Nu: 2,5D</div>
<iframe class="f" id="a"></iframe><iframe class="f" id="b"></iframe><div id="t"></div></body></html>`);

const enc = spawn(encoder, [out, String(FPS), 'hevc', '14'], { stdio: ['pipe', 'inherit', 'inherit'] });
const encDone = new Promise(r => enc.on('exit', r));
const profile = join(tmpdir(), `msnt-jamfor-${process.pid}`);
const proc = spawn(chrome, ['--headless', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--hide-scrollbars', '--mute-audio',
  '--enable-unsafe-swiftshader', `--window-size=${W},${H}`, 'about:blank'], { stdio: ['ignore', 'ignore', 'pipe'] });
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
// the clock of every frame of the page is ours (as in game.mjs); a June night
await page('Page.addScriptToEvaluateOnNewDocument', { source: `(() => {
  window.AudioContext = undefined; window.webkitAudioContext = undefined;
  // two pages side by side: only one can have the focus, and the page pauses when it loses it
  const listen = window.addEventListener;
  window.addEventListener = function (type, ...rest) { if (type !== 'blur') return listen.call(this, type, ...rest); };
  // the same chance in both: the page's random decor is then the same on both sides
  let r = 1; window.__seedRandom = n => { r = n >>> 0 || 1; };
  Math.random = () => { r ^= r << 13; r >>>= 0; r ^= r >>> 17; r ^= r << 5; r >>>= 0; return r / 4294967296; };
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
const real = ms => new Promise(r => setTimeout(r, ms));
await page('Page.navigate', { url: site + 'jamfor_25d.html' });
await real(1500);
const both = code => js(`[a, b].map(f => { const w = f.contentWindow; return (${code}); })`);
const tick = () => both(`w.__filmTick(${MS})`);

let frame = 0;
const write = buf => new Promise(r => {
  const h = Buffer.alloc(4); h.writeUInt32LE(buf.length);
  enc.stdin.write(h);
  if (enc.stdin.write(buf)) r(); else enc.stdin.once('drain', r);
});
async function shoot() {
  await tick();
  let data = null;
  while (!data) {
    const r = await Promise.race([page('Page.captureScreenshot', { format: 'jpeg', quality: 92 }), real(4000).then(() => null)]);
    if (r) data = r.data; else console.log(`  (bilden kom inte vid bild ${frame})`);
  }
  await write(Buffer.from(data, 'base64'));
  frame++;
}
const t0 = Date.now();
for (const sc of SCENES) {
  console.log(sc.text);
  const q = `./?film&jul=${sc.jul ? 1 : 0}`;
  await js(`a.src = ${JSON.stringify(q + '&3d=0')}; b.src = ${JSON.stringify(q)}; t.textContent = ${JSON.stringify(sc.text)}; 1`);
  for (let i = 0; i < 600; i++) {
    await real(100);
    if (await both(`typeof w.MSNT_DEBUG !== 'undefined' && !!w.MSNT_DEBUG.core()`).then(r => r[0] && r[1]).catch(() => false)) break;
  }
  for (let i = 0; i < 25; i++) await tick();
  await both(`(w.__seedRandom(${sc.level + 7}), w.MSNT_DEBUG.startAtLevel(${sc.level}), 1)`);
  // to the level itself (the computer turns the story's page), and the 2,5D's pictures loaded
  let ready = false;
  for (let i = 0; i < 4000 && !ready; i++) {
    await tick();
    const s = await both(`[w.MSNT_DEBUG.core()._msnt_mode(), w.MSNT_DEBUG.core()._msnt_level(), w.MSNT_3D ? w.MSNT_3D.stats().active : typeof w.MSNT_3D]`);
    if (process.env.JAMFOR_DEBUG && i % 100 === 0) console.log('   ', i, JSON.stringify(s));
    if (s[0][0] === 1 && s[1][0] === 1) {
      if (s[1][2]) ready = true; else { await real(150); }
    }
  }
  if (!ready) console.log('  (2,5D kom aldrig igång)');
  for (let i = 0; i < 20; i++) { await tick(); await real(60); }
  for (let n = Math.round((+process.env.JAMFOR_SEK || sc.s) * FPS); n > 0; n--) await shoot(); // JAMFOR_SEK: a short trial
  const st = await both(`[w.MSNT_DEBUG.core()._msnt_level(), w.MSNT_DEBUG.core()._msnt_net_fingerprint ? 0 : 0, w.MSNT_3D ? w.MSNT_3D.stats().active : '-']`);
  console.log(`  ${frame} bilder, ${((Date.now() - t0) / 60000).toFixed(1)} min, ${JSON.stringify(st)}`);
}
enc.stdin.end();
await encDone;
browser.close();
proc.kill();
rmSync(profile, { recursive: true, force: true });
rmSync(join(siteDir, 'jamfor_25d.html'), { force: true });
console.log('klart', frame, 'bilder');
process.exit(0);

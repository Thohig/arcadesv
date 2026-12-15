// Films the web page's trailer mode (index.html?trailer) frame by frame in a headless Chromium
// and writes the pictures as JPEG files; tools/trailer/encode_web.swift puts them in an MP4 with
// the sound tools/trailer/trailer.c mixed for the same shots ("webb": a step a frame).
//   node record.mjs <chrome> <url> <out dir> [kort] [width height] [max frames]
// The page is driven, not played: MSNT_TRAILER.start(version, shot), then frame(f) once a picture,
// each one game step (1/50 s), and a screenshot after each. So the film is the same every time.
// (Not WebKit: it stops drawing a page nobody sees.)
import { spawn } from 'node:child_process';
import { mkdirSync, writeFileSync, rmSync } from 'node:fs';
import { join } from 'node:path';
import { tmpdir } from 'node:os';

const [chrome, url, out, ...rest] = process.argv.slice(2);
if (!out) { console.error('användning: node record.mjs <chrome> <url> <ut-mapp> [kort] [bredd höjd] [antal bilder]'); process.exit(2); }
let version = 0;
if (rest[0] === 'kort') { version = 1; rest.shift(); }
let W = 1920, H = 1080;
if (rest.length >= 2 && +rest[0] && +rest[1]) { W = +rest[0]; H = +rest[1]; rest.splice(0, 2); }
const limit = rest[0] ? +rest[0] : Infinity;

rmSync(out, { recursive: true, force: true });
mkdirSync(out, { recursive: true });
const profile = join(tmpdir(), `msnt-trailer-${process.pid}`);
const proc = spawn(chrome, ['--headless', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--hide-scrollbars',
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
await page('Page.enable');
await page('Page.navigate', { url });
// (with a time limit: a picture whose load is never reported must not stop the film)
const js = async (code, ms) => {
  if (ms) code = `Promise.race([${code}, new Promise(r => setTimeout(r, ${ms}))])`;
  const r = await page('Runtime.evaluate', { expression: code, awaitPromise: true, returnByValue: true });
  if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text);
  return r.result.value;
};
const sleep = ms => new Promise(r => setTimeout(r, ms));
for (let i = 0; i < 300 && !(await js("typeof MSNT_TRAILER !== 'undefined'").catch(() => false)); i++) await sleep(100);
const count = await js(`MSNT_TRAILER.count(${version})`);
console.log(`${count} klipp`);

let frame = 0;
shots: for (let s = 0; s < count; s++) {
  const info = await js(`MSNT_TRAILER.start(${version}, ${s})`);
  // the new level's pictures come in before its first frame
  await js(`Promise.all([...document.querySelectorAll('image')].map(i => i.href && i.href.baseVal ? new Promise(r => { const m = new Image(); m.onload = m.onerror = r; m.src = i.href.baseVal; }) : 0)).then(() => new Promise(r => setTimeout(r, 300)))`, 4000);
  console.log(`klipp ${s}: ${info.frames} bilder${info.caption ? ' – ' + info.caption : ''}`);
  for (let f = 0; f < info.frames; f++) {
    if (frame >= limit) break shots;
    await js(`MSNT_TRAILER.frame(${f})`);
    const { data } = await page('Page.captureScreenshot', { format: 'jpeg', quality: 92 });
    writeFileSync(join(out, String(frame).padStart(5, '0') + '.jpg'), Buffer.from(data, 'base64'));
    frame++;
  }
}
console.log(`${frame} bilder i ${out}`);
browser.close();
proc.kill();
rmSync(profile, { recursive: true, force: true });
process.exit(0);

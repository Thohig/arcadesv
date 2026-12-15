// The paper dolls of the third trailer ("Papperteatern", docs/planer/PLAN_TRAILER3.md): the game's
// own figures in the Christmas night, drawn by the web page (MSNT_DEBUG.figure) with the paper's
// white cut edge, as large PNGs with a clear background, for tools/trailer/blender/papperteater.py.
// Also the backdrops behind the dolls: a picture of a game shot (version 3) with no figures and no
// floating texts in it, 1920 x 1080.
//   node dockor.mjs <chrome> <url of the page (?trailer&jul=1&3d=0)> <out dir> <backdrop dir>
// One file a figure: lasse.png, majken.png, stina.png, moss.png (about 1200 pixels high); the
// backdrops dockorna.png (shot 2) and mosslurven.png (shot 5).
import { spawn } from 'node:child_process';
import { mkdirSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { tmpdir } from 'node:os';

const [chrome, url, out, fonder] = process.argv.slice(2);
if (!fonder) { console.error('användning: node dockor.mjs <chrome> <url> <ut-mapp> <fond-mapp>'); process.exit(2); }
mkdirSync(out, { recursive: true });
mkdirSync(fonder, { recursive: true });
const FONDER = [['dockorna', 2, 75], ['mosslurven', 5, 50]]; // name, shot, pictures played in
const W = 1000, H = 1300;
const profile = join(tmpdir(), `msnt-dockor-${process.pid}`);
const proc = spawn(chrome, ['--headless', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--hide-scrollbars', '--mute-audio',
  `--window-size=${W},${H}`, '--force-device-scale-factor=1', 'about:blank'], { stdio: ['ignore', 'ignore', 'pipe'] });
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
await page('Emulation.setDefaultBackgroundColorOverride', { color: { r: 0, g: 0, b: 0, a: 0 } });
const js = async code => {
  const r = await page('Runtime.evaluate', { expression: code, awaitPromise: true, returnByValue: true });
  if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text);
  return r.result.value;
};
await page('Page.navigate', { url });
for (let i = 0; i < 100 && !(await js("typeof MSNT_DEBUG !== 'undefined'").catch(() => false)); i++) await new Promise(r => setTimeout(r, 100));
await new Promise(r => setTimeout(r, 500));
// the backdrops: the shot played in, its figures and texts hidden
await page('Emulation.setDeviceMetricsOverride', { width: 1920, height: 1080, deviceScaleFactor: 1, mobile: false });
for (const [name, shot, n] of FONDER) {
  await js(`(() => {
    MSNT_TRAILER.start(3, ${shot});
    for (let f = 0; f < ${n}; f++) MSNT_TRAILER.frame(f);
    for (const c of MSNT_DEBUG.chars()) c.g.style.display = 'none';
    document.getElementById('msgs').style.display = 'none';
    return 1;
  })()`);
  await new Promise(r => setTimeout(r, 400));
  const shotPng = await page('Page.captureScreenshot', { format: 'png' });
  writeFileSync(join(fonder, `${name}.png`), Buffer.from(shotPng.data, 'base64'));
  await js(`(() => { for (const c of MSNT_DEBUG.chars()) c.g.style.display = ''; document.getElementById('msgs').style.display = ''; return 1; })()`);
  console.log(`fond ${name}`);
}
await page('Emulation.setDeviceMetricsOverride', { width: W, height: H, deviceScaleFactor: 1, mobile: false });
// a page of its own: nothing of the game, a clear background
await js(`(() => {
  document.head.insertAdjacentHTML('beforeend', '<style>html,body{background:transparent!important}body>*:not(#dock){visibility:hidden!important}</style>');
  const s = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  s.id = 'dock'; s.setAttribute('style', 'position:fixed;inset:0;width:${W}px;height:${H}px;visibility:visible');
  document.body.appendChild(s);
  return 1;
})()`);
for (const type of ['lasse', 'majken', 'stina', 'moss']) {
  // the figure with a white edge (the paper's), framed to its own size
  await js(`(() => {
    const s = document.getElementById('dock');
    s.innerHTML = '<defs><filter id="kant" x="-30%" y="-30%" width="160%" height="160%"><feMorphology in="SourceAlpha" operator="dilate" radius="3.2" result="d"/><feFlood flood-color="#fbf6ea"/><feComposite in2="d" operator="in" result="w"/><feMerge><feMergeNode in="w"/><feMergeNode in="SourceGraphic"/></feMerge></filter></defs><g id="fig" filter="url(#kant)">' + MSNT_DEBUG.figure('${type}') + '</g>';
    const b = document.getElementById('fig').getBBox(), m = 8;
    const w = b.width + 2 * m, h = b.height + 2 * m, k = Math.max(w / ${W}, h / ${H});
    s.setAttribute('viewBox', [b.x + b.width / 2 - ${W} * k / 2, b.y + b.height - ${H} * k + m, ${W} * k, ${H} * k].join(' '));
    return 1;
  })()`);
  await new Promise(r => setTimeout(r, 300));
  const shot = await page('Page.captureScreenshot', { format: 'png' });
  writeFileSync(join(out, `${type}.png`), Buffer.from(shot.data, 'base64'));
  console.log(`docka ${type}`);
}
browser.close();
proc.kill();
try { rmSync(profile, { recursive: true, force: true }); } catch { /* (Chromium may still be writing to it) */ }
process.exit(0);

// A small helper for the film (tools/film/make.sh): a tab in a headless Chromium started with
// --remote-debugging-port=$CDP_PORT. open(url, w, h) -> { ev, shot, close }
import { writeFileSync } from 'node:fs';
export async function open(url, w, h) {
  const t = await (await fetch('http://localhost:' + (process.env.CDP_PORT || 9336) + '/json/new?' + encodeURIComponent(url), { method: 'PUT' })).json();
  const ws = new WebSocket(t.webSocketDebuggerUrl);
  await new Promise(r => ws.onopen = r);
  let id = 0; const pend = {};
  ws.onmessage = e => { const m = JSON.parse(e.data); if (m.id && pend[m.id]) { pend[m.id](m); delete pend[m.id]; } };
  const send = (method, params = {}) => new Promise(r => { const i = ++id; pend[i] = r; ws.send(JSON.stringify({ id: i, method, params })); });
  await send('Emulation.setDeviceMetricsOverride', { width: w, height: h, deviceScaleFactor: 1, mobile: false });
  const ev = async x => { const r = await send('Runtime.evaluate', { expression: x, awaitPromise: true, returnByValue: true }); if (r.result.exceptionDetails) throw new Error(r.result.exceptionDetails.exception?.description || 'exc'); return r.result.result.value; };
  const shot = async (file, fmt = 'png', q = 90) => { const r = await send('Page.captureScreenshot', { format: fmt, quality: fmt === 'jpeg' ? q : undefined }); writeFileSync(file, Buffer.from(r.result.data, 'base64')); };
  const close = async () => { await fetch('http://localhost:' + (process.env.CDP_PORT || 9336) + '/json/close/' + t.id); };
  return { send, ev, shot, close };
}
// From the title menu: opens the story book and answers "how many" (the row bhow) with `how`:
// 'two', 'one', 'net' or 'tv'. The answer is read from the rows it brings (index.html's
// menuItems), so it is the same in every language. Throws if the menu is not as expected.
export const bookHow = (p, how) => p.ev(`(() => {
  const D = MSNT_DEBUG, need = (m, it) => { const i = m.items.indexOf(it); if (i < 0) throw new Error('ingen rad ' + it + ' i menyn ' + m.screen + ': ' + m.items.join(' ')); return i; };
  let m = D.menu();
  if (m.screen !== 'title') throw new Error('väntade titelmenyn, fick ' + m.screen);
  m.sel = need(m, 'play'); D.menuKey('ok');
  const is = () => { const has = it => D.menu().items.includes(it); return has('bfriend') ? 'net' : has('bme') ? 'one' : has('easy') ? 'two' : 'tv'; };
  for (let i = 0; i < 5; i++) { // at least once, so that the row is answered and drawn
    m = D.menu(); m.sel = need(m, 'bhow'); D.menuKey('right');
    if (is() === ${JSON.stringify(how)}) return D.menu().screen;
  }
  throw new Error('sagoboken har inget svar ' + ${JSON.stringify(how)} + ' (tv och nät behöver ett relä)');
})()`);
export const sleep = ms => new Promise(r => setTimeout(r, ms));

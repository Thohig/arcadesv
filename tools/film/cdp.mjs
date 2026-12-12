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
export const sleep = ms => new Promise(r => setTimeout(r, ms));

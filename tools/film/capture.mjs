// Films the game for the screens in the film (tools/film/make_rost.sh): the first picture, the story
// book with "in front of the tv, with a phone each" answered, and nine seconds of level 1-1 with both running and jumping.
//   node capture.mjs <out dir>
import { open, sleep, bookHow } from './cdp.mjs';
import { mkdirSync, writeFileSync } from 'node:fs';
const D = process.argv[2];
mkdirSync(D + '/game', { recursive: true });
const p = await open(process.env.SITE || 'http://127.0.0.1:8652/', 960, 540);
// the film tells of the midsummer night, whatever the date it is made on: the book's answer "midsommar"
await sleep(3000);
await p.ev(`localStorage.setItem('msnt-jul', '2'); location.reload(); 1`);
await sleep(5000);
await p.shot(D + '/splash.jpg', 'jpeg', 88);
await p.ev(`window.dispatchEvent(new KeyboardEvent('keydown',{key:'Enter'})); window.dispatchEvent(new KeyboardEvent('keyup',{key:'Enter'})); 1`);
await sleep(800);
await bookHow(p, 'tv');
await sleep(500);
await p.shot(D + '/menu.jpg', 'jpeg', 88);
// a chase: level 1-1, both running and jumping
await p.ev(`MSNT_DEBUG.startAtLevel(0); 1`); await sleep(1500);
const key = (k, t) => p.ev(`window.dispatchEvent(new KeyboardEvent('${t}',{key:'${k}'})); 1`);
for (let i = 0; i < 3; i++) { await key('w', 'keydown'); await key('ArrowUp', 'keydown'); await sleep(250); await key('w', 'keyup'); await key('ArrowUp', 'keyup'); await sleep(700); }
await sleep(1500);
await key('d', 'keydown'); await key('ArrowRight', 'keydown');
const t0 = Date.now(), times = [];
let n = 0, nextJump = 900;
while (Date.now() - t0 < 9000) {
  const t = Date.now() - t0;
  if (t > nextJump) { nextJump += 1300 + (n % 3) * 300; key('w', 'keydown'); setTimeout(() => key('w', 'keyup'), 260); setTimeout(() => { key('ArrowUp', 'keydown'); setTimeout(() => key('ArrowUp', 'keyup'), 240); }, 200); }
  await p.shot(`${D}/game/g${String(n).padStart(4, '0')}.jpg`, 'jpeg', 80);
  times.push(Date.now() - t0); n++;
}
writeFileSync(D + '/game/times.json', JSON.stringify(times));
console.log(n, 'bilder', (n / 9).toFixed(1), 'per s');
await p.close();

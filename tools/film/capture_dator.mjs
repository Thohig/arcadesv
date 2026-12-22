// Films the game for the screen in the film about playing at a computer (dator.html): the first
// picture, the story book with one player, nine seconds of level 1-1 played alone (the computer as
// Majken), and the pause. The two-player chase is capture.mjs's.
//   node capture_dator.mjs <out dir>
import { open, sleep, bookHow } from './cdp.mjs';
import { mkdirSync, writeFileSync } from 'node:fs';
const D = process.argv[2], SITE = process.env.SITE || 'http://127.0.0.1:8652/';
mkdirSync(D + '/solo', { recursive: true });
const p = await open(SITE, 960, 540);
await sleep(3000);
// (msnt-jul 2: the midsummer night, whatever the date the film is made on, as in capture.mjs)
await p.ev(`localStorage.setItem('msnt-players', '1'); localStorage.setItem('msnt-jul', '2'); location.reload(); 1`);
await sleep(5000);
await p.shot(D + '/splash.jpg', 'jpeg', 88);
const key = (k, t) => p.ev(`window.dispatchEvent(new KeyboardEvent('${t}',{key:'${k}'})); 1`);
const tap = async k => { await key(k, 'keydown'); await sleep(60); await key(k, 'keyup'); await sleep(300); };
await tap('Enter');
await sleep(500);
await bookHow(p, 'one');
await sleep(500);
await p.shot(D + '/settings.jpg', 'jpeg', 88);
// alone, as Lasse, with the arrows
await p.ev(`MSNT_DEBUG.startAtLevel(0); 1`); await sleep(1500);
for (let i = 0; i < 3; i++) { await tap('Enter'); await sleep(500); } // past the story page
await sleep(1000);
await key('ArrowRight', 'keydown');
const t0 = Date.now(), times = [];
let n = 0, nextJump = 900;
while (Date.now() - t0 < 9000) {
  const t = Date.now() - t0;
  if (t > nextJump) { nextJump += 1300 + (n % 3) * 300; key('ArrowUp', 'keydown'); setTimeout(() => key('ArrowUp', 'keyup'), 260); }
  await p.shot(`${D}/solo/g${String(n).padStart(4, '0')}.jpg`, 'jpeg', 80);
  times.push(Date.now() - t0); n++;
}
await key('ArrowRight', 'keyup');
writeFileSync(D + '/solo/times.json', JSON.stringify(times));
await tap('Escape'); await sleep(600);
await p.shot(D + '/pause.jpg', 'jpeg', 88);
await p.ev(`localStorage.setItem('msnt-players', '0'); 1`);
console.log(n, 'bilder');
await p.close();

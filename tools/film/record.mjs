// Records the film (telefoner.html) a picture at a time, 50 a second: FILM.frame(t), then a
// screenshot. The times of the voice come from times.json (made by make.sh).
//   node record.mjs <work dir> [page]   (pictures in <work dir>/frames; page: film.html or dator.html)
import { open, sleep } from './cdp.mjs';
import { readFileSync, mkdirSync, rmSync } from 'node:fs';
const F = process.argv[2], OUT = F + '/frames', times = JSON.parse(readFileSync(F + '/times.json', 'utf8'));
rmSync(OUT, { recursive: true, force: true }); mkdirSync(OUT);
const p = await open((process.env.SITE || 'http://127.0.0.1:8652/') + (process.argv[3] || 'film.html'), 1920, 1080);
await sleep(1500);
const end = await p.ev(`FILM.start(${JSON.stringify(times)})`);
const n = Math.ceil(end * 50);
for (let f = 0; f < n; f++) {
  await p.ev(`FILM.frame(${f / 50}); 1`);
  await p.shot(`${OUT}/${String(f).padStart(5, '0')}.jpg`, 'jpeg', 88);
  if (f % 500 === 0) console.log(f, '/', n);
}
console.log('klart', n);
await p.close();

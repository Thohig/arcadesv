// Runs the same self-test as tests/selftest.c, but in the WebAssembly build of the core.
// Usage: node tools/web_selftest.mjs build-web/site/core.js
// Output must match the native core_selftest output exactly: then both builds compute the
// same game, which is what cross-play between the web and Mac OS 7 relies on.
import { createRequire } from 'module';
import path from 'path';

const require = createRequire(import.meta.url);
const createMsnt = require(path.resolve(process.argv[2] || 'build-web/site/core.js'));
const SEEDS = [1, 2, 31, 1234, 0xdeadbeef];
const core = await createMsnt();
for (const seed of SEEDS) {
  const h = core._msnt_selftest(seed, 3 * 60 * 50) >>> 0;
  console.log(`seed ${seed}: ${h.toString(16).padStart(8, '0')}`);
}
for (const seed of SEEDS) {
  const h = core._msnt_selftest_level(1, seed, 60 * 50) >>> 0;
  console.log(`ride seed ${seed}: ${h.toString(16).padStart(8, '0')}`);
}
for (const seed of SEEDS) {
  const h = core._msnt_selftest_level(2, seed, 60 * 50) >>> 0;
  console.log(`meeting seed ${seed}: ${h.toString(16).padStart(8, '0')}`);
}

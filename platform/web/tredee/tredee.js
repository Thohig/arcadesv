// Midsommarnattens tjuv in 2,5D: the paper theatre (docs/planer/PLAN_25D.md).
//
// Only a new way to draw. The page (index.html) still steps the core, reads the snapshot, draws
// between steps and lays out the SVG; this file only reads what the page already shows and draws
// the landscape behind it in three.js. Nothing here touches the core, the network or what is saved.
//
// - The play plane is pinned: the part of the world the SVG shows (frameView, the same rule as for
//   a Mac in network play) is exactly the part this camera shows at depth 0. The camera's eye may
//   drift a little, which only moves the wings (kulisserna) behind the plane against each other.
// - The wings are the region's Blender layers (tools/bg_blender/regioner.py) and the page's own far
//   and near decor, as flats at the depth that gives the parallax the SVG has, drawn in the SVG's
//   order. Fog by depth, a paper grain, and a few lights in real time: windows and lanterns.
// - The figures stay in the SVG's play plane, in their place among its layers, but are drawn as
//   paper puppets: each pose of the existing SVG figure is made into a picture the first time it
//   is needed (white cut edge, pencil line, a little shadow and paper grain) and kept.
// Where 2,5D is not built yet (other regions, rides, title, pages), the SVG draws as before.
import * as THREE from '../three/three.module.js';

const NS = 'http://www.w3.org/2000/svg';
const SUPPORTED = new Set(['tradgarden', 'tradgarden_jul']); // the trial level: Trädgården (1-1)
const FACT = [0.08, 0.16, 0.28, 0.42, 0.6]; // the SVG layers' share of the camera (index.html, drawFrame)
const FAR_F = 0.3, NEAR_F = 0.6;           // #far and #near
const D = 1100;                            // the eye's distance to the play plane, in the SVG's units
const depthOf = f => f <= 0 ? 60 * D : D * (1 - f) / f; // behind the plane: moves f of the camera
const FOG = [0.20, 0.14, 0.09, 0.05, 0.0]; // l0..l4
const SWEEP_X = 26, SWEEP_Y = 14;          // how far the eye may drift (units at the play plane)
const MAX_LIGHTS = 12;

// ---------- the flats ----------
const FLAT_VS = `
varying vec2 vUv; varying vec3 vW;
void main() { vUv = uv; vec4 w = modelMatrix * vec4(position, 1.0); vW = w.xyz; gl_Position = projectionMatrix * viewMatrix * w; }`;
const FLAT_FS = `
uniform sampler2D map; uniform vec3 fogColor; uniform float fogAmt; uniform float opacity;
uniform vec3 eye; uniform float dist;
uniform vec4 lp[${MAX_LIGHTS}]; uniform vec4 lc[${MAX_LIGHTS}]; uniform int nl;
varying vec2 vUv; varying vec3 vW;
float hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
void main() {
  vec4 t = texture2D(map, vUv);
  if (t.a < 0.004) discard;
  vec3 c = t.rgb;
  // lights on stage, as the audience sees them: both projected onto the play plane
  vec2 P = eye.xy + (vW.xy - eye.xy) * dist / (dist - vW.z);
  vec3 L = vec3(0.0);
  for (int i = 0; i < ${MAX_LIGHTS}; i++) {
    if (i >= nl) break;
    vec2 Q = eye.xy + (lp[i].xy - eye.xy) * dist / (dist - lp[i].z);
    vec3 d = vec3((P - Q) / lp[i].w, (vW.z - lp[i].z) * 0.22 / lp[i].w);
    float f = max(0.0, 1.0 - dot(d, d));
    L += lc[i].rgb * lc[i].a * f * f;
  }
  c = c * (1.0 + L) + L * 0.06;
  c = mix(c, fogColor, fogAmt);
  c *= 1.0 + (hash(floor(gl_FragCoord.xy)) - 0.5) * 0.035; // paper grain
  gl_FragColor = vec4(c, t.a * opacity);
}`;
const STAR_VS = `
attribute float size; attribute float alpha; varying float vA;
void main() { vA = alpha; gl_PointSize = size; gl_Position = projectionMatrix * viewMatrix * modelMatrix * vec4(position, 1.0); }`;
const STAR_FS = `
varying float vA;
void main() { vec2 d = gl_PointCoord - 0.5; float r = dot(d, d) * 4.0; if (r > 1.0) discard; gl_FragColor = vec4(1.0, 0.984, 0.91, vA * (1.0 - r * r)); }`;

// A paper puppet cut out of a figure's picture: a white edge round what is solid (a faint glow, like
// the light of Tomten's lantern on the snow, gets none), a pencil line outside it, a little shadow
// behind and paper grain over it all. Runs in the worker (OffscreenCanvas) or on the page.
function makeGrain(mk) {
  const c = mk(96, 96), g = c.getContext('2d'), d = g.createImageData(96, 96);
  for (let i = 0; i < d.data.length; i += 4) { const v = 215 + Math.random() * 40; d.data[i] = v; d.data[i + 1] = v * 0.985; d.data[i + 2] = v * 0.96; d.data[i + 3] = 255; }
  g.putImageData(d, 0, 0);
  return c;
}
function cutOut(fig, W, H, R, mk, grain) {
  const f = mk(); f.getContext('2d').drawImage(fig, 0, 0);
  const px = f.getContext('2d').getImageData(0, 0, W, H).data;
  const solid = (r, g, b) => { const c = mk(), x = c.getContext('2d'), d = x.createImageData(W, H), q = d.data;
    for (let i = 3; i < q.length; i += 4) if (px[i] > 150) { q[i - 3] = r; q[i - 2] = g; q[i - 1] = b; q[i] = 255; }
    x.putImageData(d, 0, 0); return c; };
  const white = solid(251, 248, 239), pencil = solid(58, 52, 48);
  const ring = (dst, src, r) => { const g = dst.getContext('2d'); for (let k = 0; k < 12; k++) { const a = k * Math.PI / 6; g.drawImage(src, Math.cos(a) * r, Math.sin(a) * r); } g.drawImage(src, 0, 0); };
  const edge = 2.2 * R, line = edge + 0.8 * R;
  const back = mk(); ring(back, pencil, line);
  const out = mk(), g = out.getContext('2d');
  g.save(); g.shadowColor = 'rgba(12,10,24,0.38)'; g.shadowBlur = 5 * R; g.shadowOffsetX = 1.6 * R; g.shadowOffsetY = 2.2 * R;
  g.globalAlpha = 0.85; g.drawImage(back, 0, 0); g.restore();
  ring(out, white, edge);
  g.drawImage(f, 0, 0);
  const gr = mk(), gg = gr.getContext('2d');
  gg.fillStyle = gg.createPattern(grain, 'repeat'); gg.fillRect(0, 0, W, H);
  gg.globalCompositeOperation = 'destination-in'; gg.drawImage(out, 0, 0);
  g.globalCompositeOperation = 'multiply'; g.drawImage(gr, 0, 0);
  return out;
}

function loadImage(src) {
  return new Promise((ok, no) => { const i = new Image(); i.onload = () => ok(i); i.onerror = () => no(new Error('kunde inte ladda ' + src)); i.src = src; });
}
async function svgToCanvas(svgText, w, h) { // an SVG drawn at w × h pixels
  const url = URL.createObjectURL(new Blob([svgText], { type: 'image/svg+xml' }));
  try {
    const img = await loadImage(url);
    const c = document.createElement('canvas'); c.width = w; c.height = h;
    c.getContext('2d').drawImage(img, 0, 0, w, h);
    return c;
  } finally { URL.revokeObjectURL(url); }
}
function texOf(src) {
  const t = src instanceof HTMLCanvasElement ? new THREE.CanvasTexture(src) : new THREE.Texture(src);
  t.colorSpace = THREE.NoColorSpace; // the picture's own values, unconverted: as the SVG shows them
  t.generateMipmaps = true; t.minFilter = THREE.LinearMipmapLinearFilter; t.magFilter = THREE.LinearFilter;
  t.anisotropy = 4; t.needsUpdate = true;
  return t;
}

export function start(host) {
  const stage = host.stage, svg = host.svg;
  THREE.ColorManagement.enabled = false;
  const canvas = document.createElement('canvas');
  canvas.id = 'gl';
  stage.insertBefore(canvas, svg);
  let renderer;
  try {
    renderer = new THREE.WebGLRenderer({ canvas, antialias: false, alpha: false, powerPreference: 'default' });
  } catch (e) { canvas.remove(); throw e; }
  renderer.outputColorSpace = THREE.LinearSRGBColorSpace;
  const scene = new THREE.Scene();
  const camera = new THREE.PerspectiveCamera();
  camera.matrixAutoUpdate = true;
  const plane = new THREE.PlaneGeometry(1, 1);

  const lightPos = Array.from({ length: MAX_LIGHTS }, () => new THREE.Vector4());
  const lightCol = Array.from({ length: MAX_LIGHTS }, () => new THREE.Vector4());
  const shared = { eye: { value: new THREE.Vector3() }, dist: { value: D }, lp: { value: lightPos }, lc: { value: lightCol }, nl: { value: 0 },
    fogColor: { value: new THREE.Color(0, 0, 0) } };
  function flatMaterial(tex, fogAmt) {
    return new THREE.ShaderMaterial({
      uniforms: { ...shared, map: { value: tex }, fogAmt: { value: fogAmt }, opacity: { value: 1 } },
      vertexShader: FLAT_VS, fragmentShader: FLAT_FS, transparent: true, depthTest: false, depthWrite: false,
    });
  }
  // a flat: tiles of one picture at depth z, placed each frame from rectangles in the SVG's units
  function makeFlat(tex, fogAmt, order, tiles) {
    const mat = flatMaterial(tex, fogAmt), meshes = [];
    for (let i = 0; i < tiles; i++) { const m = new THREE.Mesh(plane, mat); m.renderOrder = order; m.frustumCulled = false; scene.add(m); meshes.push(m); }
    return { mat, meshes, dispose() { meshes.forEach(m => scene.remove(m)); mat.dispose(); tex.dispose(); } };
  }

  // the set of wings for one background and level
  let set = null, loading = null;
  async function buildSet(bg, levelSig) {
    const k = bg;
    const out = { bg, levelSig, flats: [], windows: [], ready: false };
    // the sky: a vector everywhere (docs/BAKGRUNDER.md), here drawn once at twice its size
    const skyText = await fetch(`bg/${k}/sky.svg`).then(r => r.text());
    const skyC = await svgToCanvas(skyText.replace(/<svg([^>]*)>/, (m, a) => `<svg${a.replace(/\s(width|height)="[^"]*"/g, '')} width="3600" height="920">`), 3600, 920);
    { const p = skyC.getContext('2d').getImageData(1800, 640, 1, 1).data; out.fog = [p[0] / 255, p[1] / 255, p[2] / 255]; }
    out.sky = makeFlat(texOf(skyC), 0, 0, 1);
    // l0..l4: the Blender layers (or the vector, where none is made)
    const imgs = await Promise.all([0, 1, 2, 3, 4].map(i => loadImage(`bg/${k}/${host.bgFile(k, `l${i}.png`)}`)));
    out.layers = imgs.map((img, i) => makeFlat(texOf(img), FOG[i], 2 + i, 4));
    // #far and #near: the page's own decor for this level, drawn once into pictures
    out.decor = [];
    for (const [id, f, order, fog] of [['far', FAR_F, 7, 0.06], ['near', NEAR_F, 8, 0.0]]) {
      const g = document.getElementById(id);
      if (!g || !g.childElementCount) continue;
      const clone = g.cloneNode(true);
      clone.querySelectorAll('.smoke').forEach(e => e.remove()); // its smoke rises by CSS: not in a still picture
      clone.removeAttribute('transform');
      const bb = g.getBBox(), x0 = Math.floor(bb.x) - 8, x1 = Math.ceil(bb.x + bb.width) + 8, CH = 1800, PX = 2;
      const inner = clone.innerHTML;
      for (let x = x0; x < x1; x += CH) {
        const w = Math.min(CH, x1 - x);
        const c = await svgToCanvas(`<svg xmlns="${NS}" width="${w * PX}" height="${460 * PX}" viewBox="${x} 0 ${w} 460">${inner}</svg>`, w * PX, 460 * PX);
        out.decor.push({ f, x, w, flat: makeFlat(texOf(c), fog, order, 1) });
      }
      // the windows of the farms are the lights of the far wings
      // (a window is a small warm yellow pane: #f6d77a, or as the Christmas night has coloured it)
      const warm = c => { const m = /^#([0-9a-f]{2})([0-9a-f]{2})([0-9a-f]{2})$/i.exec(c || ''); if (!m) return false;
        const [r, gg, b] = m.slice(1).map(h => parseInt(h, 16)); return r > 200 && gg > 170 && b < 160 && r - b > 70; };
      if (id === 'far') [...g.querySelectorAll('rect')].filter(r => warm(r.getAttribute('fill')) && +r.getAttribute('width') < 30).forEach(r => {
        out.windows.push({ u: +r.getAttribute('x') + +r.getAttribute('width') / 2, v: +r.getAttribute('y') + +r.getAttribute('height') / 2, f, t: Math.random() * 9 });
      });
    }
    out.flats = [out.sky, ...out.layers, ...out.decor.map(d => d.flat)];
    out.ready = true;
    return out;
  }
  function dropSet() { if (set) set.flats.forEach(f => f.dispose()); set = null; }

  // the stars: the SVG's own (index.html, polishStep), at the sky's depth
  const STARS = 70;
  const starGeo = new THREE.BufferGeometry();
  starGeo.setAttribute('position', new THREE.BufferAttribute(new Float32Array(STARS * 3), 3));
  starGeo.setAttribute('size', new THREE.BufferAttribute(new Float32Array(STARS), 1));
  starGeo.setAttribute('alpha', new THREE.BufferAttribute(new Float32Array(STARS), 1));
  const stars = new THREE.Points(starGeo, new THREE.ShaderMaterial({ vertexShader: STAR_VS, fragmentShader: STAR_FS, transparent: true, depthTest: false, depthWrite: false, blending: THREE.AdditiveBlending }));
  stars.renderOrder = 1; stars.frustumCulled = false; scene.add(stars);

  // ---------- the paper puppets ----------
  const puppets = new WeakMap();
  const figlitDef = (document.getElementById('figlit') || { outerHTML: '' }).outerHTML;
  const R = 2.2; // pixels per unit of the figure's own drawing
  let startedAt = -1, frameNo = 0, inFlight = 0, rasterMs = 0, rasterN = 0;
  // a pose is its transforms rounded: turns to 3° (6° on the small figures, Tomten and the tit), moves to
  // a unit, so that a pose seen again is a picture already made
  const QUANT = { rotate: (v, i, st) => i === 0 ? Math.round(v / st) * st : Math.round(v), scale: v => Math.round(v * 20) / 20, translate: v => Math.round(v) };
  const quant = (html, st) => html.replace(/transform="([^"]*)"/g, (m, t) => 'transform="' + t.replace(/(rotate|scale|translate)\(([^)]*)\)/g,
    (m2, f, a) => `${f}(${a.trim().split(/[\s,]+/).map((v, i) => QUANT[f](+v, i, st)).join(' ')})`) + '"');
  function puppetOf(fig) {
    let p = puppets.get(fig.host);
    if (p) return p;
    let src = fig.content;
    if (!src) { // a figure drawn straight into its group: its drawing is moved into one inside it
      src = document.createElementNS(NS, 'g');
      while (fig.host.firstChild) src.appendChild(fig.host.firstChild);
      fig.host.appendChild(src);
    }
    const bb = src.getBBox();
    if (!bb.width || !bb.height) return null;
    const mx = bb.width * 0.55 + 10, my = bb.height * 0.4 + 10; // room for arms, legs and the cut edge
    const box = { x: Math.floor(bb.x - mx), y: Math.floor(bb.y - my), w: Math.ceil(bb.width + 2 * mx), h: Math.ceil(bb.height + 2 * my) };
    const img = document.createElementNS(NS, 'image');
    img.setAttribute('x', box.x); img.setAttribute('y', box.y); img.setAttribute('width', box.w); img.setAttribute('height', box.h);
    img.setAttribute('preserveAspectRatio', 'none'); img.setAttribute('display', 'none');
    img.style.pointerEvents = 'none';
    src.after(img);
    p = { src, img, box, step: bb.height < 120 ? 6 : 3, cache: new Map(), want: '', shown: '' };
    puppets.set(fig.host, p);
    return p;
  }
  // the cutting runs in a worker where it can (OffscreenCanvas), so the frames are not held up by it
  let worker = null, jobs = new Map(), jobId = 0;
  try {
    if (typeof OffscreenCanvas === 'function' && typeof createImageBitmap === 'function') {
      const code = `${makeGrain}\n${cutOut}\nlet grain = null;
onmessage = async e => { const { id, bmp, W, H, R } = e.data;
  try { const mk = (w, h) => new OffscreenCanvas(w || W, h || H); if (!grain) grain = makeGrain(mk);
    const out = cutOut(bmp, W, H, R, mk, grain); bmp.close();
    postMessage({ id, blob: await out.convertToBlob({ type: 'image/png' }) });
  } catch (err) { postMessage({ id, error: String(err) }); } };`;
      const url = URL.createObjectURL(new Blob([code], { type: 'text/javascript' }));
      worker = new Worker(url);
      worker.onmessage = e => { const j = jobs.get(e.data.id); jobs.delete(e.data.id); if (j) e.data.blob ? j.ok(e.data.blob) : j.no(new Error(e.data.error)); };
    }
  } catch (e) { worker = null; }
  const mainGrain = makeGrain((w, h) => { const c = document.createElement('canvas'); c.width = w; c.height = h; return c; });
  async function rasterPuppet(p, key, inner) {
    const { box } = p, W = Math.ceil(box.w * R), H = Math.ceil(box.h * R);
    const lit = figlitDef ? ' filter="url(#figlit)"' : '';
    const src = `<svg xmlns="${NS}" width="${W}" height="${H}" viewBox="${box.x} ${box.y} ${box.w} ${box.h}"><defs>${figlitDef}</defs><g${lit}>${inner}</g></svg>`;
    const url = URL.createObjectURL(new Blob([src], { type: 'image/svg+xml' }));
    let img;
    try { img = await loadImage(url); } finally { URL.revokeObjectURL(url); }
    const t1 = performance.now();
    let blob;
    if (worker) {
      const bmp = await createImageBitmap(img);
      rasterMs += performance.now() - t1; rasterN++;
      const id = ++jobId;
      blob = await new Promise((ok, no) => { jobs.set(id, { ok, no }); worker.postMessage({ id, bmp, W, H, R }, [bmp]); });
    } else {
      const mk = (w, h) => { const c = document.createElement('canvas'); c.width = w || W; c.height = h || H; return c; };
      const out = cutOut(img, W, H, R, mk, mainGrain);
      rasterMs += performance.now() - t1; rasterN++;
      blob = await new Promise(ok => out.toBlob(ok, 'image/png'));
    }
    return URL.createObjectURL(blob);
  }
  function stepPuppet(fig, on) {
    const p = puppetOf(fig);
    if (!p) return;
    if (!on) { p.src.style.visibility = ''; p.img.setAttribute('display', 'none'); return; }
    const inner = p.src.innerHTML;
    // a figure clipped by the world (Mosslurven sinking into the moss) is drawn as before
    if (/clip-path|mask=/.test(inner)) { p.src.style.visibility = ''; p.img.setAttribute('display', 'none'); return; }
    const key = quant(inner, p.step);
    const hit = p.cache.get(key);
    if (hit) {
      p.cache.delete(key); p.cache.set(key, hit); // most recently used last
      if (p.shown !== hit) { p.img.setAttribute('href', hit); p.shown = hit; }
    } else if (!p.cache.has('?' + key) && inFlight < 2 && startedAt !== frameNo) {
      startedAt = frameNo;
      p.cache.set('?' + key, null); inFlight++;
      rasterPuppet(p, key, key).then(url => {
        p.cache.delete('?' + key); p.cache.set(key, url);
        while (p.cache.size > 360) { const [k0, u0] = p.cache.entries().next().value; p.cache.delete(k0); if (u0 && u0 !== p.shown) URL.revokeObjectURL(u0); }
        if (p.want === key) { p.img.setAttribute('href', url); p.shown = url; }
      }).catch(() => p.cache.delete('?' + key)).finally(() => { inFlight--; });
    }
    p.want = key;
    // until its first picture is made, the figure is drawn as before
    const ready = !!p.shown;
    p.src.style.visibility = ready ? 'hidden' : '';
    p.img.setAttribute('display', ready ? '' : 'none');
  }

  // ---------- each frame ----------
  let active = false, svgOnly = false, forced = null, eyeX = 0, eyeY = 0, lastCam = null, camV = 0, W = 0, H = 0, dpr = 1;
  const frameMs = []; let lastNow = 0;
  function setActive(on) {
    if (on === active) return;
    active = on;
    stage.classList.toggle('tredee', on);
    if (!on) for (const fig of host.state().figures) stepPuppet(fig, false);
  }
  function frame(now) {
    const c0 = performance.now();
    try { frame1(now); } finally { if (active) { cpuMs.push(performance.now() - c0); if (cpuMs.length > 600) cpuMs.shift(); } }
  }
  const cpuMs = [];
  function frame1(now) {
    frameNo++;
    if (lastNow) { frameMs.push(now - lastNow); if (frameMs.length > 600) frameMs.shift(); }
    lastNow = now;
    const st = host.state();
    const want = st.on && SUPPORTED.has(st.bg) && !svgOnly;
    const sig = st.bg + ' ' + st.level;
    if (want && (!set || set.levelSig !== sig) && (!loading || loading.sig !== sig)) {
      const l = loading = { sig };
      buildSet(st.bg, sig).then(s => { if (loading !== l) { s.flats.forEach(f => f.dispose()); return; } dropSet(); set = s; loading = null; })
        .catch(e => { console.warn('2,5D: ' + e.message); if (loading === l) loading = null; });
    }
    if (!want || !set || set.levelSig !== sig) { setActive(false); return; }
    setActive(true);
    for (const fig of st.figures) stepPuppet(fig, true);

    // the canvas follows the stage
    const cw = stage.clientWidth, ch = stage.clientHeight, r = Math.min(2, window.devicePixelRatio || 1);
    if (cw !== W || ch !== H || r !== dpr) { W = cw; H = ch; dpr = r; renderer.setPixelRatio(dpr); renderer.setSize(W, H, false); }
    // what the SVG shows: its viewBox, fitted into the stage (xMidYMid meet), and beyond (overflow)
    const vb = svg.viewBox.baseVal, vw = vb.width, vx = vb.x, k = Math.min(W / vw, H / 460);
    const cx = vx + vw / 2, cy = 230, hw = W / (2 * k), hh = H / (2 * k);

    // the eye drifts: a little behind the camera's way, a little up with the players; never the plane
    const dt = Math.min(0.1, frameMs.length ? frameMs[frameMs.length - 1] / 1000 : 1 / 60);
    if (lastCam !== null && Math.abs(st.camX - lastCam) < 200) camV += ((st.camX - lastCam) / Math.max(dt, 0.001) - camV) * Math.min(1, dt * 2);
    lastCam = st.camX;
    const t = now / 1000;
    let tx = 0, ty = 0;
    if (!st.calm) {
      tx = Math.max(-SWEEP_X, Math.min(SWEEP_X, -camV * 0.09 + Math.sin(t * 0.21) * 5));
      const py = st.players.length ? st.players.reduce((a, b) => a + b, 0) / st.players.length : st.ground;
      ty = Math.max(-SWEEP_Y, Math.min(SWEEP_Y, (py - st.ground) * 0.12 + Math.sin(t * 0.17) * 2.5));
    }
    eyeX += (tx - eyeX) * Math.min(1, dt * 1.4); eyeY += (ty - eyeY) * Math.min(1, dt * 1.4);
    if (forced) { eyeX = forced[0]; eyeY = forced[1]; } // MSNT_3D.sweep(x, y): the eye held still, for comparing pictures
    const ex = cx + eyeX, ey = -(cy + eyeY), n = 10;
    camera.position.set(ex, ey, D);
    camera.updateMatrixWorld();
    camera.projectionMatrix.makePerspective((cx - hw - ex) * n / D, (cx + hw - ex) * n / D, (-(cy - hh) - ey) * n / D, (-(cy + hh) - ey) * n / D, n, 200 * D);
    camera.projectionMatrixInverse.copy(camera.projectionMatrix).invert();
    shared.eye.value.set(ex, ey, D);
    shared.fogColor.value.setRGB(...set.fog);

    // a rectangle of the SVG (x, y, w, h) on a flat at the depth that moves f of the camera
    const place = (m, f, x, y, w, h) => {
      const s = (D + depthOf(f)) / D;
      m.position.set(cx + (x + w / 2 - cx) * s, -(cy + (y + h / 2 - cy) * s), -depthOf(f));
      m.scale.set(w * s, h * s, 1);
    };
    const toWorld = (f, x, y) => { const s = (D + depthOf(f)) / D; return [cx + (x - cx) * s, -(cy + (y - cy) * s), -depthOf(f)]; };
    place(set.sky.meshes[0], 0, vx - 40, 0, Math.max(1800, vw) + 80, 460);
    set.layers.forEach((L, i) => {
      const f = FACT[i], p = ((st.camX * f) % 1800 + 1800) % 1800, at = vx - (((vx + p) % 1800) + 1800) % 1800;
      L.meshes.forEach((m, j) => place(m, f, at + (j - 1) * 1800, 0, 1800, 460));
    });
    for (const d of set.decor) place(d.flat.meshes[0], d.f, d.x - st.camX * d.f, 0, d.w, 460);

    // stars
    const se = document.getElementById('stars');
    const starsOn = se && se.style.display !== 'none';
    stars.visible = starsOn;
    if (starsOn) {
      const P = starGeo.attributes.position.array, S = starGeo.attributes.size.array, A = starGeo.attributes.alpha.array;
      const cs = se.children, px = k * dpr;
      for (let i = 0; i < STARS; i++) {
        const c = cs[i];
        if (!c) { A[i] = 0; continue; }
        const w = toWorld(0, +c.getAttribute('cx'), +c.getAttribute('cy'));
        P[i * 3] = w[0]; P[i * 3 + 1] = w[1]; P[i * 3 + 2] = w[2];
        S[i] = Math.max(1.5, 2 * +c.getAttribute('r') * px + 1); A[i] = +(c.getAttribute('opacity') || 1);
      }
      starGeo.attributes.position.needsUpdate = starGeo.attributes.size.needsUpdate = starGeo.attributes.alpha.needsUpdate = true;
    }

    // lights: the farms' windows, Tomten's lantern, the lanterns, the hand lantern
    const lights = [];
    const warmth = st.jul ? 0.55 : 0.28;
    for (const [i, wdw] of set.windows.entries()) {
      const x = wdw.u - st.camX * wdw.f;
      if (x < cx - hw - 80 || x > cx + hw + 80) continue;
      const fl = 1 + Math.sin(t * 6.3 + wdw.t) * 0.07 + Math.sin(t * 13.7 + i) * 0.05;
      const w = toWorld(wdw.f, x, wdw.v);
      lights.push([w[0], w[1], w[2], 22, 1.0, 0.72, 0.38, warmth * fl]);
    }
    for (const el of st.lamps) {
      if (!el.isConnected || el.closest('[display="none"]') || getComputedStyle(el).display === 'none') continue;
      const b = el.getBBox(), m = el.getCTM();
      if (!m || !b.width) continue;
      const lx = m.a * (b.x + b.width / 2) + m.c * (b.y + b.height / 2) + m.e, ly = m.b * (b.x + b.width / 2) + m.d * (b.y + b.height / 2) + m.f;
      const fl = 1 + Math.sin(t * 9.1 + lx) * 0.06 + Math.sin(t * 15.3) * 0.04;
      lights.push([lx, -ly, 0, 230, 1.0, 0.8, 0.46, 0.75 * fl]);
    }
    lights.sort((a, b) => Math.abs(a[0] - cx) - Math.abs(b[0] - cx));
    shared.nl.value = Math.min(MAX_LIGHTS, lights.length);
    for (let i = 0; i < shared.nl.value; i++) { const l = lights[i]; lightPos[i].set(l[0], l[1], l[2], l[3]); lightCol[i].set(l[4], l[5], l[6], l[7]); }

    renderer.setClearColor(st.skyColour || '#0d1830');
    renderer.render(scene, camera);
  }

  const api = {
    frame,
    get active() { return active; },
    sweep(x, y) { forced = x == null ? null : [+x, +y || 0]; },
    svgOnly(on) { svgOnly = !!on; }, // the SVG drawing in the same page, for comparing the same moment
    // for testing from outside (window.MSNT_3D): frame times, the puppets' pictures, the eye
    stats() {
      const a = frameMs.slice(-300), avg = a.reduce((x, y) => x + y, 0) / Math.max(1, a.length);
      const sorted = [...a].sort((x, y) => x - y);
      return { active, fps: avg ? 1000 / avg : 0, avgMs: avg, p95Ms: sorted[Math.floor(sorted.length * 0.95)] || 0, frames: a.length,
        cpuMs: cpuMs.length ? cpuMs.reduce((x, y) => x + y, 0) / cpuMs.length : 0, lights: shared.nl.value, puppetPictures: rasterN, puppetMsEach: rasterN ? rasterMs / rasterN : 0, eye: [eyeX, eyeY], gl: renderer.info.render };
    },
  };
  return api;
}

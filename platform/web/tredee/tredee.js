// Midsommarnattens tjuv in 2,5D: the paper theatre (docs/planer/PLAN_25D.md).
//
// Only a new way to draw. The page (index.html) still steps the core, reads the snapshot, draws
// between steps and lays out the SVG; this file only reads what the page already shows and draws
// the landscape behind it in three.js. Nothing here touches the core, the network or what is saved.
//
// - The camera follows the players as a camera on a stage would, never steered by them: a framing a
//   little closer than the SVG's, always inside what the SVG shows (the play plane's groups get the
//   same framing), and an eye that drifts, which moves the wings (kulisserna) against each other.
//   2,5D plays on the network only with the web (no Mac), so the Mac's view is no limit.
// - The wings are the region's Blender layers (tools/bilder/bg_blender/regioner.py) and the page's own far
//   and near decor, as flats at the depth that gives the parallax the SVG has, drawn in the SVG's
//   order. Fog by depth, a paper grain, and a few lights in real time: windows and lanterns.
// - The figures stay in the SVG's play plane, in their place among its layers, but are drawn as
//   paper puppets: an SVG filter on the existing figure gives it a white cut edge, a pencil line and
//   a little shadow, live, so that every pose is the right one.
// - The title and the end are wings like the levels', with the framing held still (the menu and
//   Mosslurven at the glass stay where the SVG has them). Marans dröm is the level's wings in the
//   dream's colours. In the mine cart the tunnel is the SVG's own (a Blender picture in perspective):
//   no wings behind it, only the puppets and the lamps' light on them.
// Where 2,5D is not built (the story pages, ?capture), the SVG draws as before.
import * as THREE from '../three/three.module.min.js';

const NS = 'http://www.w3.org/2000/svg';
// every region's backgrounds, the bonus levels' too, the title's and the end's, midsommar and jul
const SUPPORTED = { has: k => /^((tradgarden|skogen|tjarnen|myren|berget|kullen)(_bonus)?|titel|slut)(_jul)?$/.test(k || '') };
// the dream's colours (index.html, #svg.dream): the canvas lies behind the SVG, so it gets them itself
const DREAM = 'hue-rotate(190deg) saturate(0.5) brightness(0.6) contrast(1.15)';
const FACT = [0.08, 0.16, 0.28, 0.42, 0.6]; // the SVG layers' share of the camera (index.html, drawFrame)
const FAR_F = 0.3, NEAR_F = 0.6;           // #far and #near
const D = 1100;                            // the eye's distance to the play plane, in the SVG's units
const depthOf = f => f <= 0 ? 60 * D : D * (1 - f) / f; // behind the plane: moves f of the camera
const FOG = [0.20, 0.14, 0.09, 0.05, 0.0]; // l0..l4
const SWEEP_X = 70, SWEEP_Y = 24;          // how far the eye may drift (units at the play plane)
const FIT_X = 40, FIT_UP = 120, FIT_DOWN = 12; // what of a figure round its x and feet the framing keeps in the picture
const ZOOM_MIN = 1.04, ZOOM_MAX = 1.16;    // the framing: always a little closer than the SVG, never farther
// the sky and the layers go on above their top (y 0) with their top row, so that a lower eye never
// shows their upper edge: trunks go on up, the open sky stays open (the texture's repeat is read by
// FLAT_VS as uvY, as a ShaderMaterial does not apply it by itself; ClampToEdge gives the top row)
const UP = 160;
const LAMP_R = 190;                        // how far a lamp lights the puppets (units at the play plane)
// the kinds of light: how far it lights the wings (r) and the puppets (pr), its colour, and how
// strong it is on each. A lamp is the hand lantern, Tomten's and the level's lanterns; Stina's
// lantern is small and glows mostly in the dark; a firefly is a speck that blinks.
const LAMP_KINDS = {
  lamp: { r: 230, col: [1.0, 0.8, 0.46], a: 0.75, pr: LAMP_R, pa: 1 },
  stina: { r: 150, col: [1.0, 0.82, 0.5], a: 0.6, pr: 130, pa: 0.7 },
  fly: { r: 75, col: [1.0, 0.95, 0.6], a: 0.6, pr: 70, pa: 0.45 },
  // a will-o'-wisp and the ring's false lantern men: a cool green; the right one is golden
  wisp: { r: 140, col: [0.62, 1.0, 0.8], a: 0.55, pr: 120, pa: 0.3 },
  gold: { r: 170, col: [1.0, 0.86, 0.45], a: 0.7, pr: 140, pa: 0.8 },
  // the dream bridge's mist pads over the hölje (Myren 4-1): a pale, faint light low on the water
  mist: { r: 110, col: [0.86, 0.92, 1.0], a: 0.4, pr: 90, pa: 0.25 },
};
const MAX_FLIES = 5; // the brightest fireflies only, so that they never crowd out the lanterns
const upTex = t => { t.wrapT = THREE.ClampToEdgeWrapping; t.repeat.set(1, (460 + UP) / 460); return t; };
const MAX_LIGHTS = 12;
// The mist (the SVG's #mist, two pale bands that drift): in the regions by water and on the hill, as
// bands at four depths, each drifting its own way. [f, y, height, opacity, drift units/s]
const MIST_BG = /^(tjarnen|myren|kullen|titel|slut)/;
const MIST = [[0.16, 296, 40, 0.30, 5], [0.28, 312, 48, 0.34, -3.5], [0.42, 330, 54, 0.38, 7], [0.6, 346, 60, 0.4, -4.5]];
// Snow and leaves in depth: the SVG's weather (index.html, weatherStep) stays in front; these fall
// behind the play plane, in two groups (between the layers l2 and l3, and in front of l4)
const WEATHER_BACK = [0.29, 0.4], WEATHER_MID = [0.45, 0.78];
// The paper puppets come in three kinds (docs/planer/PLAN_25D.md, Steg 6):
// - svg: the SVG filter below (white edge by feMorphology, pencil, shadow): the finest, and cheap in
//   Chromium, but Safari draws SVG filters without the graphics card: in full screen 10-12 frames/s
// - css: CSS drop-shadows round the figure, which Safari draws on the graphics card: nearly the same
// - off: the figures as in the SVG (the lamps' light on them stays)
// Safari starts with css, the others with svg; under MIN_FPS for a while the kind steps down: in
// Safari css → off, elsewhere svg → off (Chromium draws the css kind 3-10 times slower than the
// svg filter: Glidflykten 2-2 4,7 frames/s against 54).
// For measuring (with ?fps): &dockor=svg|css|0 holds a kind; &dpr=1 draws the canvas at that many
// pixels per CSS pixel at most.
const Q = new URLSearchParams(location.search);
const SAFARI = /^((?!chrome|chromium|android|crios|fxios).)*safari/i.test(navigator.userAgent);
const PAPER_Q = { svg: 'svg', css: 'css', 0: 'off' }[Q.get('dockor')] || null;
const MIN_FPS = 45;
const DPR_MAX = Math.max(0.5, Math.min(2, +Q.get('dpr') || 2));

// ---------- the flats ----------
const FLAT_VS = `
uniform float uvY;
varying vec2 vUv; varying vec3 vW;
void main() { vUv = vec2(uv.x, uv.y * uvY); vec4 w = modelMatrix * vec4(position, 1.0); vW = w.xyz; gl_Position = projectionMatrix * viewMatrix * w; }`;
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
// a snowflake (a soft disc) or a leaf (a pointed oval with an ink edge, turned), in its own colour
const WX_VS = `
attribute float size; attribute float alpha; attribute float rot; attribute vec3 col; varying float vA; varying float vR; varying vec3 vC;
void main() { vA = alpha; vR = rot; vC = col; gl_PointSize = size; gl_Position = projectionMatrix * viewMatrix * modelMatrix * vec4(position, 1.0); }`;
const WX_FS = `
uniform int leaf; varying float vA; varying float vR; varying vec3 vC;
void main() {
  vec2 d = gl_PointCoord - 0.5;
  if (leaf == 0) { float r = dot(d, d) * 4.0; if (r > 1.0) discard; gl_FragColor = vec4(vC, vA * (1.0 - r * r)); return; }
  float c = cos(vR), s = sin(vR);
  vec2 q = vec2(c * d.x - s * d.y, s * d.x + c * d.y) / vec2(0.5, 0.2);
  float e = dot(q, q) + abs(q.x) * abs(q.y) * 0.6;
  if (e > 1.0) discard;
  gl_FragColor = vec4(mix(vC, vec3(0.16, 0.14, 0.13), smoothstep(0.55, 0.95, e) * 0.8), vA);
}`;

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

// one mist band, 1800 units wide and tiling: soft pale blots, thick in the middle, thin at the top
let mistC = null;
function mistCanvas() {
  if (mistC) return mistC;
  const W = 900, H = 40, c = document.createElement('canvas'); c.width = W; c.height = H;
  const g = c.getContext('2d');
  let seed = 7; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
  for (let i = 0; i < 26; i++) {
    const x = rnd() * W, y = H * (0.45 + rnd() * 0.2), rx = 50 + rnd() * 110, ry = H * (0.22 + rnd() * 0.18), o = 0.25 + rnd() * 0.35;
    for (const dx of [-W, 0, W]) {
      g.save(); g.translate(x + dx, y); g.scale(rx / ry, 1);
      const gr = g.createRadialGradient(0, 0, 0, 0, 0, ry);
      gr.addColorStop(0, `rgba(244,238,223,${o})`); gr.addColorStop(1, 'rgba(244,238,223,0)');
      g.fillStyle = gr; g.beginPath(); g.arc(0, 0, ry, 0, Math.PI * 2); g.fill(); g.restore();
    }
  }
  return (mistC = c);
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
      uniforms: { ...shared, map: { value: tex }, uvY: { value: tex.repeat.y }, fogAmt: { value: fogAmt }, opacity: { value: 1 } },
      vertexShader: FLAT_VS, fragmentShader: FLAT_FS, transparent: true, depthTest: false, depthWrite: false,
    });
  }
  // a flat: tiles of one picture at depth z, placed each frame from rectangles in the SVG's units.
  // In the scene only from show() on (when its set is the one drawn), so a set still loading, or
  // one that failed, never draws; `made` collects it, so a failed build can free all it made.
  function makeFlat(tex, fogAmt, order, tiles, made) {
    const mat = flatMaterial(tex, fogAmt), meshes = [];
    for (let i = 0; i < tiles; i++) { const m = new THREE.Mesh(plane, mat); m.renderOrder = order; m.frustumCulled = false; meshes.push(m); }
    const f = { mat, meshes, show() { meshes.forEach(m => scene.add(m)); }, dispose() { meshes.forEach(m => scene.remove(m)); mat.dispose(); tex.dispose(); } };
    if (made) made.push(f);
    return f;
  }

  // the set of wings for one background and level
  let set = null, loading = null, failed = null;
  async function buildSet(bg, levelSig) {
    const made = [];
    try { return await buildSet1(bg, levelSig, made); } catch (e) { made.forEach(f => f.dispose()); throw e; }
  }
  let sliceIndex = null; // bg/skivor.json, asked for once
  async function buildSet1(bg, levelSig, made) {
    const k = bg;
    const out = { bg, levelSig, flats: [], windows: [], ready: false };
    // the sky: a vector everywhere (docs/BAKGRUNDER.md), here drawn once at twice its size
    const skyText = await fetch(`bg/${k}/sky.svg`).then(r => r.text());
    const skyC = await svgToCanvas(skyText.replace(/<svg([^>]*)>/, (m, a) => `<svg${a.replace(/\s(width|height)="[^"]*"/g, '')} width="3600" height="920">`), 3600, 920);
    { const p = skyC.getContext('2d').getImageData(1800, 640, 1, 1).data; out.fog = [p[0] / 255, p[1] / 255, p[2] / 255]; }
    out.sky = makeFlat(upTex(texOf(skyC)), 0, 0, 1, made);
    // l0..l4: the Blender layers (or the vector, where none is made)
    // a layer made in slices (regioner.py --skivor) stands in that many wings, spread in depth round its own
    // (which layers, and in how many: one file for all the sets, gathered by platform/web/skivor.cmake)
    sliceIndex = sliceIndex || fetch('bg/skivor.json').then(r => r.ok ? r.json() : {}).catch(() => ({}));
    const slices = (await sliceIndex)[k] || {};
    out.layers = [];
    await Promise.all([0, 1, 2, 3, 4].map(async i => {
      const n = slices[`l${i}`] | 0;
      if (n < 2) { out.layers.push({ i, f: FACT[i], flat: makeFlat(upTex(texOf(await loadImage(`bg/${k}/${host.bgFile(k, `l${i}.png`)}`))), FOG[i], 2 + i, 4, made) }); return; }
      const imgs = await Promise.all(Array.from({ length: n }, (_, j) => loadImage(`bg/${k}/l${i}_s${j}.webp`)));
      const prev = i ? FACT[i - 1] : FACT[0] / 2, next = i < 4 ? FACT[i + 1] : 0.8;
      imgs.forEach((img, j) => {
        const u = j / (n - 1) - 0.5; // -0.5 the back slice .. 0.5 the front
        const f = u < 0 ? FACT[i] + u * 0.7 * (FACT[i] - prev) : FACT[i] + u * 0.7 * (next - FACT[i]);
        const fog = FOG[i] + (u < 0 ? -u * 0.7 * ((i ? FOG[i - 1] : FOG[0] + 0.05) - FOG[i]) : -u * 0.7 * (FOG[i] - (i < 4 ? FOG[i + 1] : 0)));
        out.layers.push({ i, f, flat: makeFlat(upTex(texOf(img)), Math.max(0, fog), 2 + i + j / n, 4, made) });
      });
    }));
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
        out.decor.push({ f, x, w, flat: makeFlat(texOf(c), fog, order, 1, made) });
      }
      // the windows of the farms are the lights of the far wings
      // (a window is a small warm yellow pane: #f6d77a, or as the Christmas night has coloured it)
      const warm = c => { const m = /^#([0-9a-f]{2})([0-9a-f]{2})([0-9a-f]{2})$/i.exec(c || ''); if (!m) return false;
        const [r, gg, b] = m.slice(1).map(h => parseInt(h, 16)); return r > 200 && gg > 170 && b < 160 && r - b > 70; };
      if (id === 'far') [...g.querySelectorAll('rect')].filter(r => warm(r.getAttribute('fill')) && +r.getAttribute('width') < 30).forEach(r => {
        out.windows.push({ u: +r.getAttribute('x') + +r.getAttribute('width') / 2, v: +r.getAttribute('y') + +r.getAttribute('height') / 2, f, t: Math.random() * 9 });
      });
    }
    // the mist bands: one soft band, tiled along each depth
    out.mist = [];
    if (MIST_BG.test(k)) {
      const mc = mistCanvas();
      MIST.forEach(([f, y, h, a, drift], i) => {
        const li = FACT.findIndex(x => x >= f - 1e-6), fog = FOG[Math.max(0, li)];
        const flat = makeFlat(texOf(mc), fog, 2 + Math.max(0, li) + 0.95, 3, made);
        flat.mat.uniforms.opacity.value = a;
        out.mist.push({ f, y, h, drift, off: i * 517, flat });
      });
    }
    out.flats = [out.sky, ...out.layers.map(l => l.flat), ...out.decor.map(d => d.flat), ...out.mist.map(m => m.flat)];
    out.ready = true;
    return out;
  }
  function dropSet() { if (set) set.flats.forEach(f => f.dispose()); set = null; }
  let wantSig = null; // the set the page shows now (frame1)

  // the stars: the SVG's own (index.html, polishStep), at the sky's depth
  const STARS = 70;
  const starGeo = new THREE.BufferGeometry();
  starGeo.setAttribute('position', new THREE.BufferAttribute(new Float32Array(STARS * 3), 3));
  starGeo.setAttribute('size', new THREE.BufferAttribute(new Float32Array(STARS), 1));
  starGeo.setAttribute('alpha', new THREE.BufferAttribute(new Float32Array(STARS), 1));
  const stars = new THREE.Points(starGeo, new THREE.ShaderMaterial({ vertexShader: STAR_VS, fragmentShader: STAR_FS, transparent: true, depthTest: false, depthWrite: false, blending: THREE.AdditiveBlending }));
  stars.renderOrder = 1; stars.frustumCulled = false; scene.add(stars);

  // snow and leaves in depth (two groups, see WEATHER_BACK and WEATHER_MID)
  const WX_N = 110;
  function wxGroup([f0, f1], order) {
    const geo = new THREE.BufferGeometry();
    geo.setAttribute('position', new THREE.BufferAttribute(new Float32Array(WX_N * 3), 3));
    for (const [n, w] of [['size', 1], ['alpha', 1], ['rot', 1], ['col', 3]]) geo.setAttribute(n, new THREE.BufferAttribute(new Float32Array(WX_N * w), w));
    const mat = new THREE.ShaderMaterial({ uniforms: { leaf: { value: 0 } }, vertexShader: WX_VS, fragmentShader: WX_FS, transparent: true, depthTest: false, depthWrite: false });
    const pts = new THREE.Points(geo, mat);
    pts.renderOrder = order; pts.frustumCulled = false; pts.visible = false; scene.add(pts);
    const parts = Array.from({ length: WX_N }, () => ({ f: f0 + Math.random() * (f1 - f0), x: Math.random() * 1400, y: Math.random() * 470, v: 0.5 + Math.random(), t: Math.random() * 9, r: Math.random() * 6 }));
    return { geo, mat, pts, parts };
  }
  const wx = [wxGroup(WEATHER_BACK, 4.95), wxGroup(WEATHER_MID, 8.5)];
  const SNOW_COL = [0.984, 0.988, 1.0], LEAF_COLS = [[0.784, 0.604, 0.227], [0.541, 0.416, 0.165]];

  // ---------- the wings in front: the stage's edges ----------
  // Dark cut-outs at the picture's bottom corners, in front of the play plane (so in the SVG, before
  // the weather and the HUD): grass, ferns, reeds or stones, each region its own. They stand on the
  // stage, not in the level: they do not scroll, they only move a little against the eye. They reach
  // no higher than about the ground, so they hide nothing of the game. (Branches hanging in at the
  // top were tried: they stood behind the HUD's horses in the corners.)
  const wingsEl = document.createElementNS(NS, 'g');
  wingsEl.id = 'tdWings'; wingsEl.style.pointerEvents = 'none'; wingsEl.style.display = 'none';
  const weatherEl = document.getElementById('weather');
  weatherEl ? weatherEl.before(wingsEl) : svg.appendChild(wingsEl);
  let wingsKey = null;

  // ---------- the paper puppets ----------
  // The cut-out as a filter on the live figure: what is solid (alpha over a half: a faint glow, like the
  // light of Tomten's lantern on the snow, gets no edge) gets a white edge and a pencil line outside
  // it, and a soft shadow behind. (Paper grain on the figures, feTurbulence, cost a third of the
  // frames on an M4; the wings have their grain.) A figure that has the moonlight (figlit)
  // gets both in one filter. In the figure's own units, so the edge is as thick on every screen.
  const CUT = `
    <feComponentTransfer in="SourceAlpha" result="solid"><feFuncA type="discrete" tableValues="0 0 0 1 1 1"/></feComponentTransfer>
    <feMorphology in="solid" operator="dilate" radius="2.2" result="cut"/>
    <feMorphology in="solid" operator="dilate" radius="3" result="pen"/>
    <feGaussianBlur in="pen" stdDeviation="2.4" result="blur"/><feOffset in="blur" dx="1.6" dy="2.2" result="off"/>
    <feFlood flood-color="#0c0a18" flood-opacity="0.33"/><feComposite in2="off" operator="in" result="shadow"/>
    <feFlood flood-color="#3a3430" flood-opacity="0.85"/><feComposite in2="pen" operator="in" result="pencil"/>
    <feFlood flood-color="#fbf8ef"/><feComposite in2="cut" operator="in" result="white"/>
    <feMerge><feMergeNode in="shadow"/><feMergeNode in="pencil"/><feMergeNode in="white"/><feMergeNode in="FIG"/></feMerge>`;
  const lit = document.getElementById('figlit');
  const defs = document.createElementNS(NS, 'defs');
  defs.innerHTML = `<filter id="tdPaper" x="-25%" y="-25%" width="150%" height="150%" color-interpolation-filters="sRGB">${CUT.replace('in="FIG"', 'in="SourceGraphic"')}</filter>`
    + (lit ? `<filter id="tdPaperLit" x="-25%" y="-25%" width="150%" height="150%" color-interpolation-filters="sRGB">${lit.innerHTML.replace(/<feComposite in="lit2" in2="SourceAlpha" operator="in"\/?>(<\/feComposite>)?/, '<feComposite in="lit2" in2="SourceAlpha" operator="in" result="litFig"/>')}${CUT.replace('in="FIG"', 'in="litFig"')}</filter>` : '');
  svg.prepend(defs);
  // the css kind: a white edge from four hard shadows, the pencil round it and the soft shadow behind
  const CSS_CUT = 'drop-shadow(1.6px 0 0 #fbf8ef) drop-shadow(-1.6px 0 0 #fbf8ef) drop-shadow(0 1.6px 0 #fbf8ef) drop-shadow(0 -1.6px 0 #fbf8ef)'
    + ' drop-shadow(0 0 0.6px #3a3430) drop-shadow(0 0 0.4px #3a3430) drop-shadow(1.6px 2.2px 2.4px rgba(12,10,24,0.33))';
  let paperKind = PAPER_Q || (SAFARI ? 'css' : 'svg');
  let figLit = true; // the page's FIG_LIT (host.state().figLit)
  const puppets = new WeakMap();
  const glowCss = q => q ? ` brightness(${(1 + 0.42 * q).toFixed(3)}) sepia(${(0.38 * q).toFixed(3)}) saturate(${(1 + 0.3 * q).toFixed(3)})` : '';
  // A CSS shadow follows every bit of the figure, also a faint glow (Tomten's lantern, a hand
  // lantern): it got a white disc round it. The SVG filter cuts only what is over half solid. So with
  // the css kind the figure's faint parts that reach out of it (a glow, a shadow on the ground: under
  // half opaque and over FAINT_MIN units wide) are hidden; the lamps' light on the wings stays.
  const FAINT_MIN = 12;
  function faintParts(el) {
    return [...el.querySelectorAll('circle, ellipse, rect, path')].filter(e => {
      const op = (e.getAttribute('opacity') ?? 1) * (e.getAttribute('fill-opacity') ?? 1);
      if (!(op < 0.5 || e.classList.contains('glow'))) return false;
      try { const b = e.getBBox(); return b.width > FAINT_MIN || b.height > FAINT_MIN; } catch (x) { return false; }
    });
  }
  function hideFaint(el, p, hide) {
    if (hide && !p.faint) p.faint = faintParts(el);
    if (p.faint) for (const e of p.faint) e.style.visibility = hide ? 'hidden' : '';
    if (!hide) p.faint = null; // (found again next time: a figure may have been drawn anew)
  }
  // the figure's filter attribute and CSS filter for its state (on, the kind, the lamps' light)
  function applyPuppet(el, p) {
    const on = p.on && el.isConnected, q = on ? p.glow || 0 : 0, k = on ? paperKind : 'off';
    // the moonlight only while the page still wants it: it takes it away for good when slow (figLitWatch)
    const orig = p.orig === 'url(#figlit)' && !figLit ? null : p.orig;
    const sig = k + ' ' + q + ' ' + orig;
    if (p.sig === sig) return;
    p.sig = sig;
    const svgPaper = orig == null ? 'url(#tdPaper)' : 'url(#tdPaperLit)';
    const attr = k === 'svg' ? svgPaper : orig;
    if (el.getAttribute('filter') !== attr) attr == null ? el.removeAttribute('filter') : el.setAttribute('filter', attr);
    // (a CSS filter takes the place of the attribute, so the moonlight goes in front of the shadows)
    hideFaint(el, p, k === 'css');
    const own = k === 'svg' ? svgPaper : orig, css = k === 'css' ? ' ' + CSS_CUT : '';
    el.style.filter = css || q ? `${own ? own.replace(/"/g, '') : ''}${css}${glowCss(q)}`.trim() : '';
  }
  function stepPuppet(fig, on) {
    const el = fig.content || fig.host;
    let p = puppets.get(el);
    if (!p) {
      p = { orig: el.getAttribute('filter') };
      // a figure with a filter of its own other than the moonlight is left as it is
      p.skip = !(p.orig == null || (p.orig === 'url(#figlit)' && lit));
      puppets.set(el, p);
    }
    if (p.skip) return;
    p.on = on;
    if (!on) p.glow = 0;
    applyPuppet(el, p);
  }
  // The lamps' light on the puppets: a figure near a lantern (Tomten's, the hand lantern, the ones on
  // the level) is drawn brighter and warmer, flickering with the light on the wings. A CSS filter after
  // the paper filter, set only when the light changes by a step, as each change draws the figure anew.
  // where a figure's middle is in the SVG (with the framing in it), or null
  // an element's matrix to the SVG's own units: getCTM stops at the nearest viewport, and the bonus
  // levels draw in a 4:3 <svg> of their own inside the page's, so it would give that one's units
  function toSvgUnits(el) {
    const s = svg.getScreenCTM(), m = el.getScreenCTM();
    return s && m ? s.inverse().multiply(m) : null;
  }
  function figAt(fig) {
    const el = fig.content || fig.host;
    if (!el.isConnected) return null;
    const b = el.getBBox(), m = toSvgUnits(el);
    if (!m || !b.width) return null;
    return [m.a * (b.x + b.width / 2) + m.c * (b.y + b.height / 2) + m.e, m.b * (b.x + b.width / 2) + m.d * (b.y + b.height / 2) + m.f];
  }
  function lightPuppet(fig, at, pts) {
    const el = fig.content || fig.host;
    const p = puppets.get(el);
    if (!p || p.skip || !el.isConnected) return;
    let L = 0;
    for (const [lx, ly, a, k] of pts) { const K = LAMP_KINDS[k || 'lamp']; const d = Math.hypot(at[0] - lx, (at[1] - ly) * 1.3) / K.pr; if (d < 1) L += a * K.pa * (1 - d) * (1 - d); }
    const q = Math.round(Math.min(1, L) * 20) / 20; // in steps of 5 %
    if (q === (p.glow || 0)) return;
    p.glow = q;
    applyPuppet(el, p);
  }
  // Too slow (under MIN_FPS for SLOW_S seconds of play, not counting a hidden page or a level being
  // set up): the puppets step down to off, for the rest of the page's life (css only where it was the start).
  // (not in the first SETTLE_S seconds after a set of wings is built: pictures are still decoded then)
  const SLOW_S = 4, SETTLE_S = 8;
  let slowFor = 0, settled = 0;
  function watchSpeed(dt) {
    settled += dt;
    if (PAPER_Q || paperKind === 'off' || dt > 0.25 || settled < SETTLE_S) { slowFor = 0; return; }
    const a = frameMs.slice(-120);
    if (a.length < 120) return;
    const fps = 1000 * a.length / a.reduce((x, y) => x + y, 0);
    slowFor = fps < MIN_FPS ? slowFor + dt : 0;
    if (slowFor < SLOW_S) return;
    slowFor = 0; frameMs.length = 0;
    paperKind = 'off';
    console.info(`2,5D: ${fps.toFixed(0)} bilder/s, dockorna ritas nu i SVG`);
  }

  // the lamps that are seen, where the SVG shows them (the framing in it), and their flicker
  // (a lamp is an element, or { el, kind, a }: a is its strength, 1 if left out)
  // each point is [x, y, strength with its flicker, kind]
  function lampsOf(st, t) {
    const pts = [], flies = [];
    if (st.dream) return { pts }; // Marans dröm is dark: no lantern lights the wings or the puppets
    for (const lamp of st.lamps) {
      const el = lamp.el || lamp, kind = lamp.kind || 'lamp', a = lamp.a == null ? 1 : lamp.a;
      if (!el || a <= 0.05 || !el.isConnected || el.closest('[display="none"]') || getComputedStyle(el).display === 'none') continue;
      const b = el.getBBox(), m = toSvgUnits(el);
      if (!m || !b.width) continue;
      const lx = m.a * (b.x + b.width / 2) + m.c * (b.y + b.height / 2) + m.e, ly = m.b * (b.x + b.width / 2) + m.d * (b.y + b.height / 2) + m.f;
      if (kind === 'fly') { flies.push([lx, ly, a, kind]); continue; } // a firefly's blink is its flicker
      pts.push([lx, ly, st.calm ? a : a * (1 + Math.sin(t * 9.1 + lx) * 0.06 + Math.sin(t * 15.3) * 0.04), kind]);
    }
    flies.sort((p, q) => q[2] - p[2]);
    pts.push(...flies.slice(0, MAX_FLIES));
    return { pts };
  }

  // ---------- each frame ----------
  let active = false, svgOnly = false, forced = null, eyeX = 0, eyeY = 0, lastCam = null, camV = 0, W = 0, H = 0, dpr = 1;
  let zoom = 1, panX = 0, panY = 0;
  let depthK = 1; // MSNT_3D.depth: 0 the SVG's flat picture, 1 the paper theatre (the trailer turns it)
  const frameMs = []; let lastNow = 0;
  // the play plane's groups (not the HUD, the screen's tints and fades or the weather): each in a
  // group of its own that the framing moves, in its place, so the order of the layers is the same.
  // Not the floating texts (#msgs): the page keeps them below the HUD's lines, and the framing's
  // zoom would lift them into the level's name and the tips (seen in the bonus levels)
  const camGroups = ['ride', 'world', 'fg', 'front', 'nightair'].map(id => document.getElementById(id)).filter(Boolean).map(el => {
    const g = document.createElementNS(NS, 'g');
    g.setAttribute('class', 'tdCam');
    el.before(g); g.appendChild(el);
    return g;
  });
  const frameSvg = tf => { for (const g of camGroups) tf ? g.setAttribute('transform', tf) : g.removeAttribute('transform'); };
  function setActive(on) {
    if (on === active) return;
    active = on;
    stage.classList.toggle('tredee', on);
    if (!on) { for (const fig of host.state().figures) stepPuppet(fig, false); frameSvg(null); zoom = 1; panX = panY = 0; wingsEl.style.display = 'none'; }
  }
  // a fault here must never stop the game: the SVG takes over for good
  let broken = false;
  function frame(now) {
    if (broken) return;
    const c0 = performance.now();
    try { frame1(now); } catch (e) {
      broken = true; console.warn('2,5D: ' + (e && e.message));
      try { setActive(false); } catch (e2) { stage.classList.remove('tredee'); }
    } finally { if (active) { cpuMs.push(performance.now() - c0); if (cpuMs.length > 600) cpuMs.shift(); } }
  }
  const cpuMs = [];
  function frame1(now) {
    if (lastNow) { frameMs.push(now - lastNow); if (frameMs.length > 600) frameMs.shift(); }
    lastNow = now;
    const st = host.state();
    figLit = st.figLit !== false;
    if (active) watchSpeed(Math.min(1, (frameMs[frameMs.length - 1] || 16) / 1000));
    const bare = !!st.bare;
    const want = st.on && (bare || SUPPORTED.has(st.bg)) && !svgOnly;
    const levelKey = st.level + (st.dream ? ' dröm' : '') + (st.still ? ' stilla' : ''), sig = st.bg + ' ' + levelKey;
    wantSig = sig;
    if (set && set.levelSig === sig && loading) loading = null; // back to the set shown before another one loaded: that one is not wanted
    if (want && !bare && (!set || set.levelSig !== sig) && (!loading || loading.sig !== sig) && !(failed && failed.sig === sig && performance.now() < failed.until)) {
      const l = loading = { sig };
      buildSet(st.bg, sig).then(s => {
        if (loading !== l || wantSig !== l.sig) { s.flats.forEach(f => f.dispose()); if (loading === l) loading = null; return; }
        dropSet(); set = s; set.levelKey = levelKey; set.flats.forEach(f => f.show()); loading = null; failed = null; settled = 0;
      }).catch(e => { // tried again after a while, longer each time: not every frame
        console.warn('2,5D: ' + e.message);
        if (loading === l) loading = null;
        const wait = failed && failed.sig === l.sig ? Math.min(60e3, failed.wait * 2) : 2000;
        failed = { sig: l.sig, wait, until: performance.now() + wait };
      });
    }
    // the landscape that turns in the middle of a level (the page's bgSwap): the old wings stay
    // until the new ones are ready, never the flat SVG in between
    const turning = set && set.levelSig !== sig && set.levelKey === levelKey && loading && loading.sig === sig;
    if (!want || (!bare && (!set || (set.levelSig !== sig && !turning)))) { setActive(false); return; }
    setActive(true);
    const dreamF = st.dream ? DREAM : '';
    if (canvas.style.filter !== dreamF) canvas.style.filter = dreamF;

    // the canvas follows the stage
    const cw = stage.clientWidth, ch = stage.clientHeight, r = Math.min(DPR_MAX, window.devicePixelRatio || 1);
    if (cw !== W || ch !== H || r !== dpr) { W = cw; H = ch; dpr = r; renderer.setPixelRatio(dpr); renderer.setSize(W, H, false); }
    // what the SVG shows: its viewBox, fitted into the stage (xMidYMid meet), and beyond (overflow)
    const vb = svg.viewBox.baseVal, vw = vb.width, vx = vb.x, k = Math.min(W / vw, H / 460);
    const cx = vx + vw / 2, cy = 230, hw = W / (2 * k), hh = H / (2 * k);
    // the puppets: only the figures in sight (and a little beyond) are cut out, as a filter costs
    // also where it is not seen; the others are drawn as in the SVG
    const seen = [];
    for (const fig of st.figures) {
      const at = figAt(fig), on = depthK > 0 && !!at && at[0] > cx - hw - 160 && at[0] < cx + hw + 160; // (flat: no paper edge)
      stepPuppet(fig, on);
      if (on) seen.push([fig, at]);
    }

    // The camera. Never steered by the players, but it follows them as a camera on a stage would:
    // - the framing: a little closer than the SVG (zoom), closest when they stand still and farther
    //   when they run, moved towards them and ahead of where they run; always inside what the SVG
    //   shows, so no edge and nothing more of the level is seen. The play plane follows it.
    // - the eye: drifts behind the camera's way and up with the players, which moves the wings
    //   against each other (the depth).
    const dt = Math.min(0.1, frameMs.length ? frameMs[frameMs.length - 1] / 1000 : 1 / 60);
    if (lastCam !== null && Math.abs(st.camX - lastCam) < 200) camV += ((st.camX - lastCam) / Math.max(dt, 0.001) - camV) * Math.min(1, dt * 2);
    lastCam = st.camX;
    const t = now / 1000;
    let tx = 0, ty = 0, tz = 1, tpx = 0, tpy = 0;
    if (st.still) { // the title and the end: only the eye's slow drift
      tx = Math.sin(t * 0.21) * 14; ty = Math.sin(t * 0.17) * 5;
    } else if (!st.calm) {
      const ps = st.players.length ? st.players : [{ x: cx, y: st.ground }]; // (x where the SVG shows them)
      const mx = ps.reduce((a, p) => a + p.x, 0) / ps.length, my = ps.reduce((a, p) => a + p.y, 0) / ps.length;
      const run = Math.min(1, Math.abs(camV) / 260);
      tz = ZOOM_MAX - (ZOOM_MAX - ZOOM_MIN) * run + Math.sin(t * 0.13) * 0.01;
      tpx = (mx - cx) * 0.5 + Math.sign(camV) * run * 60;
      tpy = (my - 60 - cy) * 0.5;
      tx = Math.max(-SWEEP_X, Math.min(SWEEP_X, -camV * 0.22 + Math.sin(t * 0.21) * 10));
      ty = Math.max(-SWEEP_Y, Math.min(SWEEP_Y, (my - st.ground) * 0.2 + Math.sin(t * 0.17) * 4));
    }
    if (depthK < 1) { tz = 1 + (tz - 1) * depthK; tpx *= depthK; tpy *= depthK; tx *= depthK; ty *= depthK; } // the camera's moves go with the depth
    const k1 = Math.min(1, dt * 1.2);
    zoom += (tz - zoom) * k1; panX += (tpx - panX) * k1; panY += (tpy - panY) * k1;
    eyeX += (tx - eyeX) * Math.min(1, dt * 1.4); eyeY += (ty - eyeY) * Math.min(1, dt * 1.4);
    if (depthK === 0) { zoom = 1; panX = panY = eyeX = eyeY = 0; } // flat: exactly the SVG's picture
    if (forced) { eyeX = forced[0]; eyeY = forced[1]; if (forced[2]) { zoom = forced[2]; panX = forced[3] || 0; panY = forced[4] || 0; } } // MSNT_3D.sweep: held still, for comparing pictures
    if (!forced && !st.still && st.players.length) { // every player in the picture: less zoom, or the pan towards them
      const xs = st.players.map(p => p.x), ys = st.players.map(p => p.y);
      const x0 = Math.min(...xs) - FIT_X, x1 = Math.max(...xs) + FIT_X, y0 = Math.min(...ys) - FIT_UP, y1 = Math.max(...ys) + FIT_DOWN;
      zoom = Math.max(1, Math.min(zoom, 2 * hw / Math.max(1, x1 - x0), 2 * hh / Math.max(1, y1 - y0)));
      const ww = hw / zoom, wh = hh / zoom;
      panX = Math.max(x1 - ww - cx, Math.min(x0 + ww - cx, panX));
      panY = Math.max(y1 - wh - cy, Math.min(y0 + wh - cy, panY));
    }
    const mxp = (1 - 1 / zoom) * hw, myp = (1 - 1 / zoom) * hh;
    panX = Math.max(-mxp, Math.min(mxp, panX)); panY = Math.max(-myp, Math.min(myp, panY));
    const wcx = cx + panX, wcy = cy + panY, whw = hw / zoom, whh = hh / zoom;
    frameSvg(zoom === 1 && !panX && !panY ? null : `translate(${cx.toFixed(2)} ${cy}) scale(${zoom.toFixed(4)}) translate(${(-wcx).toFixed(2)} ${(-wcy).toFixed(2)})`);
    const ex = wcx + eyeX, ey = -(wcy + eyeY), n = 10;
    camera.position.set(ex, ey, D);
    camera.updateMatrixWorld();
    camera.projectionMatrix.makePerspective((wcx - whw - ex) * n / D, (wcx + whw - ex) * n / D, (-(wcy - whh) - ey) * n / D, (-(wcy + whh) - ey) * n / D, n, 200 * D);
    camera.projectionMatrixInverse.copy(camera.projectionMatrix).invert();
    shared.eye.value.set(ex, ey, D);
    if (bare) { // the mine cart: the puppets and their lamps; the tunnel in front of the canvas hides it
      wingsEl.style.display = 'none';
      const lampPts = lampsOf(st, t).pts;
      for (const [fig, at] of seen) lightPuppet(fig, at, lampPts);
      return;
    }
    shared.fogColor.value.setRGB(...set.fog);

    // a rectangle of the SVG (x, y, w, h) on a flat at the depth that moves f of the camera
    const dep = f => depthOf(f) * depthK;
    const place = (m, f, x, y, w, h) => {
      const s = (D + dep(f)) / D;
      m.position.set(cx + (x + w / 2 - cx) * s, -(cy + (y + h / 2 - cy) * s), -dep(f));
      m.scale.set(w * s, h * s, 1);
    };
    const toWorld = (f, x, y) => { const s = (D + dep(f)) / D; return [cx + (x - cx) * s, -(cy + (y - cy) * s), -dep(f)]; };
    // in a ride (the rafts, the boat, the barrow) the SVG lifts the far layers and hides the near ones
    place(set.sky.meshes[0], 0, vx - 40, -UP - (st.ride ? 60 : 0), Math.max(1800, vw) + 80, 460 + UP);
    for (const { i, f, flat } of set.layers) {
      const p = ((st.camX * f) % 1800 + 1800) % 1800, at = vx - (((vx + p) % 1800) + 1800) % 1800, show = !(st.ride && i >= 3);
      flat.meshes.forEach((m, j) => { m.visible = show; if (show) place(m, f, at + (j - 1) * 1800, -UP - (st.ride ? 120 : 0), 1800, 460 + UP); });
    }
    for (const d of set.decor) place(d.flat.meshes[0], d.f, d.x - st.camX * d.f, 0, d.w, 460);
    // the mist bands, drifting (not with less motion)
    for (const m of set.mist) {
      const p = ((st.camX * m.f + m.off - (st.calm ? 0 : t * m.drift)) % 1800 + 1800) % 1800, at = vx - (((vx + p) % 1800) + 1800) % 1800;
      m.flat.meshes.forEach((mesh, j) => place(mesh, m.f, at + (j - 1) * 1800, m.y - m.h / 2, 1800, m.h));
    }
    weatherFrame(st, dt, t, vx, vw, k, toWorld);
    wingsFrame(st, cx, hw);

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
    const lamps = lampsOf(st, t), lampPts = lamps.pts;
    // (the SVG's place has the framing in it: back to the play plane for the wings)
    for (const [lx, ly, fl, k] of lampPts) { const K = LAMP_KINDS[k]; lights.push([wcx + (lx - cx) / zoom, -(wcy + (ly - cy) / zoom), 0, K.r, ...K.col, K.a * fl]); }
    for (const [fig, at] of seen) lightPuppet(fig, at, lampPts);
    lights.sort((a, b) => Math.abs(a[0] - cx) - Math.abs(b[0] - cx));
    shared.nl.value = Math.min(MAX_LIGHTS, lights.length);
    for (let i = 0; i < shared.nl.value; i++) { const l = lights[i]; lightPos[i].set(l[0], l[1], l[2], l[3]); lightCol[i].set(l[4], l[5], l[6], l[7]); }

    renderer.setClearColor(st.skyColour || '#0d1830');
    // the scene ends where the SVG's does (y 0 to 460 of the play plane): above and below, the
    // page's own colour, as in the SVG, and no wing's upper edge
    const yTop = Math.max(0, Math.floor(H / 2 + (0 - wcy) * zoom * k)), yBot = Math.min(H, Math.ceil(H / 2 + (460 - wcy) * zoom * k));
    renderer.setScissorTest(false); renderer.clear();
    renderer.setScissor(0, H - yBot, W, Math.max(0, yBot - yTop)); renderer.setScissorTest(true);
    renderer.render(scene, camera);
    renderer.setScissorTest(false);
  }

  // snow (the Christmas night) and leaves (Skogen's gusts) in depth, as the SVG's weather shows them
  function weatherFrame(st, dt, t, vx, vw, k, toWorld) {
    const w = st.weather || {}, kind = w.shown && !st.still && !st.dream ? w.kind : 0;
    const on = kind === 4 || kind === 1;
    for (const g of wx) g.pts.visible = on;
    if (!on) return;
    const span = vw + 240, x0 = vx - 120, px = k * zoom * dpr, fogC = set.fog;
    for (const g of wx) {
      g.mat.uniforms.leaf.value = kind === 1 ? 1 : 0;
      if (g.kind !== kind) { // a new kind: the flakes anywhere, the leaves waiting to the left
        g.kind = kind;
        for (const p of g.parts) { p.x = kind === 4 ? Math.random() * 1400 : -20 - Math.random() * 320; p.y = kind === 4 ? Math.random() * 470 : 70 + Math.random() * 220; }
      }
      const P = g.geo.attributes.position.array, S = g.geo.attributes.size.array, A = g.geo.attributes.alpha.array, R = g.geo.attributes.rot.array, C = g.geo.attributes.col.array;
      g.parts.forEach((p, i) => {
        const near = (p.f - 0.29) / 0.5, fogK = 0.45 * (1 - near); // the far ones paler, nearer the fog
        let xs, ys = p.y, a = 0;
        if (kind === 4) { // falling slowly, swaying; the far flakes slower
          if (!st.calm) { p.t += dt; p.y += (26 + 30 * p.v) * (0.45 + 0.55 * near) * dt; p.x += Math.sin(p.t * (0.8 + p.v)) * 10 * dt; }
          if (p.y > 470) { p.y = -10; p.x = Math.random() * 1400; }
          xs = x0 + (((p.x - st.camX * p.f) % span) + span) % span; ys = p.y;
          a = (i < 70 ? 0.85 : 0) * (1 - 0.35 * (1 - near));
          S[i] = Math.max(1.2, (1.6 + (i % 3) * 0.8) * (0.55 + 0.6 * near) * px);
          const col = SNOW_COL; for (let c = 0; c < 3; c++) C[i * 3 + c] = col[c] + (fogC[c] - col[c]) * fogK;
        } else { // leaves: only in a gust, from the left; a few, slower than the SVG's near ones
          if (i >= 16) { A[i] = 0; return; }
          if (w.blowing) { p.t += dt; p.x += 260 * p.v * (0.5 + 0.5 * near) * dt; p.y += (Math.sin(p.t * 3) * 30 + 18) * dt; p.r += dt * 2.2 * p.v; }
          else if (p.x < 0 || p.x > vw + 40) { p.x = -20 - Math.random() * 320; p.y = 70 + Math.random() * 220; }
          else { p.x += 260 * p.v * (0.5 + 0.5 * near) * dt; p.y += 18 * dt; p.r += dt * 2.2; } // the last ones fly out
          xs = vx + p.x; ys = p.y;
          a = p.x > -10 && p.x < vw + 20 ? 1 : 0;
          S[i] = Math.max(3, 11 * (0.55 + 0.6 * near) * px);
          const col = LEAF_COLS[i % 2]; for (let c = 0; c < 3; c++) C[i * 3 + c] = col[c] + (fogC[c] - col[c]) * fogK;
        }
        const wp = toWorld(p.f, xs, ys);
        P[i * 3] = wp[0]; P[i * 3 + 1] = wp[1]; P[i * 3 + 2] = wp[2];
        A[i] = a; R[i] = p.r;
      });
      for (const n of ['position', 'size', 'alpha', 'rot', 'col']) g.geo.attributes[n].needsUpdate = true;
    }
  }

  // the wings' pictures: what stands at the bottom corners, by region
  const WING_KIND = { tradgarden: 'grass', skogen: 'fern', tjarnen: 'reed', myren: 'reed', berget: 'stone', kullen: 'grass' };
  function wingArt(bottom, jul, seed) {
    let sd = seed; const rnd = (a = 0, b = 1) => a + (b - a) * ((sd = (sd * 16807) % 2147483647) / 2147483647);
    // paper cut-outs in the region's own dark greens and greys (the wings get the puppets' white edge)
    const F = { grass: '#36522f', fern: '#2e4a30', reed: '#3d4a2c', stone: '#4b505a' }[bottom] || '#36522f', E = '#2a2420', SNOW = '#eef2f8';
    let b = '';
    if (bottom === 'grass' || bottom === 'fern' || bottom === 'reed') {
      const n = bottom === 'reed' ? 12 : bottom === 'fern' ? 5 : 26;
      for (let i = 0; i < n; i++) {
        const x = rnd(-10, bottom === 'reed' ? 60 : 90), u = (x + 10) / 100;
        if (bottom === 'grass') { const H = rnd(14, 36) * (1 - u * 0.6), bend = rnd(-8, 12); b += `<path d="M${(x - 2.2).toFixed(1)} 4 Q${(x + bend / 2).toFixed(1)} ${(-H / 2).toFixed(1)} ${(x + bend).toFixed(1)} ${(-H).toFixed(1)} Q${(x + bend / 2 + 1).toFixed(1)} ${(-H / 2).toFixed(1)} ${(x + 2.2).toFixed(1)} 4 Z" fill="${F}"/>`; }
        else if (bottom === 'fern') { // a frond arching out from one of two clumps, its leaflets smaller towards the tip
          const bx = i % 2 ? 8 : 52, H = rnd(34, 56), out = rnd(-1, 1) * 46, x1 = bx + out * 0.25, y1 = -H, x2 = bx + out, y2 = -H * rnd(0.35, 0.6);
          b += `<path d="M${bx} 4 Q${x1.toFixed(1)} ${y1.toFixed(1)} ${x2.toFixed(1)} ${y2.toFixed(1)}" stroke="${F}" stroke-width="1.6" fill="none"/>`;
          for (let j = 2; j < 10; j++) {
            const tt = j / 10, mx = (1 - tt) ** 2 * bx + 2 * (1 - tt) * tt * x1 + tt * tt * x2, my = (1 - tt) ** 2 * 4 + 2 * (1 - tt) * tt * y1 + tt * tt * y2;
            const tx = 2 * (1 - tt) * (x1 - bx) + 2 * tt * (x2 - x1), ty = 2 * (1 - tt) * (y1 - 4) + 2 * tt * (y2 - y1), ang = Math.atan2(ty, tx) * 180 / Math.PI, r = 8 * (1 - tt) + 2.5;
            for (const side of [-1, 1]) b += `<ellipse cx="${mx.toFixed(1)}" cy="${my.toFixed(1)}" rx="${r.toFixed(1)}" ry="1.9" transform="rotate(${(ang + side * 62).toFixed(0)} ${mx.toFixed(1)} ${my.toFixed(1)}) translate(${(r * 0.9).toFixed(1)} 0)" fill="${F}" stroke="${E}" stroke-width="0.5"/>`;
          } }
        else { const H = rnd(36, 74) * (1 - u * 0.4), lean = rnd(-4, 8); b += `<path d="M${x.toFixed(1)} 4 Q${(x + lean / 3).toFixed(1)} ${(-H / 2).toFixed(1)} ${(x + lean).toFixed(1)} ${(-H).toFixed(1)}" stroke="${F}" stroke-width="2.2" fill="none"/>`;
          if (i % 3 === 0) b += `<rect x="${(x + lean - 2.8).toFixed(1)}" y="${(-H + 2).toFixed(1)}" width="5.6" height="14" rx="2.8" fill="#6a4428" stroke="${E}" stroke-width="0.6" transform="rotate(${(lean * 0.8).toFixed(0)} ${(x + lean).toFixed(1)} ${(-H).toFixed(1)})"/>`; }
      }
      if (jul) b += `<path d="M-14 6 Q30 -4 ${bottom === 'reed' ? 64 : 96} 6 Z" fill="${SNOW}" opacity="0.9"/>`;
    } else if (bottom === 'stone') {
      b += `<path d="M-14 6 L-12 -18 L6 -30 L30 -26 L44 -10 L48 6 Z" fill="${F}" stroke="${E}" stroke-width="1"/><path d="M40 6 L48 -12 L66 -16 L80 -4 L82 6 Z" fill="${F}" stroke="${E}" stroke-width="1"/>`;
      if (jul) b += `<path d="M-12 -18 L6 -30 L30 -26 L36 -20 Q12 -24 -12 -14 Z" fill="${SNOW}" opacity="0.9"/>`;
    }
    return b;
  }
  // where the wings stand: at the edges of what the stage shows, moving a little against the eye
  function wingsFrame(st, cx, hw) {
    const region = (st.bg || '').split('_')[0], kinds = WING_KIND[region];
    const show = !!kinds && !st.still && depthK > 0;
    wingsEl.style.display = show ? '' : 'none';
    if (!show) return;
    wingsEl.style.opacity = depthK < 1 ? depthK.toFixed(3) : '';
    const key = region + (st.jul ? ' jul' : '') + ' ' + paperKind;
    if (wingsKey !== key) {
      wingsKey = key;
      const cut = paperKind === 'svg' ? ' filter="url(#tdPaper)"' : paperKind === 'css' ? ` style="filter:${CSS_CUT}"` : '';
      wingsEl.innerHTML = `<g><g transform="translate(0 460)"${cut}>${wingArt(kinds, st.jul, 1234)}</g></g><g><g transform="translate(0 460)"${cut}>${wingArt(kinds, st.jul, 4321)}</g></g>`;
    }
    const dx = -eyeX * 0.45, dy = -eyeY * 0.25;
    const [l, r] = wingsEl.children;
    l.setAttribute('transform', `translate(${(cx - hw + dx).toFixed(1)} ${dy.toFixed(1)})`);
    r.setAttribute('transform', `translate(${(cx + hw + dx).toFixed(1)} ${dy.toFixed(1)}) scale(-1 1)`);
  }

  const api = {
    frame,
    get active() { return active; },
    sweep(x, y, z, px, py) { forced = x == null ? null : [+x, +y || 0, +z || 0, +px || 0, +py || 0]; }, // the eye, and the framing (zoom 1: as the SVG)
    svgOnly(on) { svgOnly = !!on; }, // the SVG drawing in the same page, for comparing the same moment
    depth(k) { depthK = Math.max(0, Math.min(1, +k)); }, // 0 flat as the SVG, 1 the paper theatre (the trailer Papperteatern)
    // for testing from outside (window.MSNT_3D): frame times, the renderer's time, the eye
    stats() {
      const a = frameMs.slice(-300), avg = a.reduce((x, y) => x + y, 0) / Math.max(1, a.length);
      const sorted = [...a].sort((x, y) => x - y);
      return { active, fps: avg ? 1000 / avg : 0, avgMs: avg, p95Ms: sorted[Math.floor(sorted.length * 0.95)] || 0, frames: a.length,
        paper: paperKind, cpuMs: cpuMs.length ? cpuMs.reduce((x, y) => x + y, 0) / cpuMs.length : 0, lights: shared.nl.value, eye: [eyeX, eyeY], zoom, pan: [panX, panY], gl: renderer.info.render };
    },
  };
  return api;
}

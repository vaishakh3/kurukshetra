// Procedural PBR textures generated at load (the build ships offline, with no downloaded texture packs).
import * as THREE from 'three';
let seed = 7; const rnd = () => (seed = (seed * 1664525 + 1013904223) >>> 0) / 4294967296;
// tileable value noise, several octaves
export function fbm(n, oct = 6, base = 4, gain = 0.5) {
  const out = new Float32Array(n * n); let amp = 1, tot = 0;
  for (let o = 0; o < oct; o++) {
    const c = base << o; if (c > n) break; const g = new Float32Array(c * c); for (let i = 0; i < c * c; i++) g[i] = rnd();
    const s = n / c;
    for (let y = 0; y < n; y++) { const fy = y / s, y0 = fy | 0, ty = fy - y0, sy = ty * ty * (3 - 2 * ty), y1 = (y0 + 1) % c;
      for (let x = 0; x < n; x++) { const fx = x / s, x0 = fx | 0, tx = fx - x0, sx = tx * tx * (3 - 2 * tx), x1 = (x0 + 1) % c;
        out[y * n + x] += amp * ((g[y0 * c + x0] * (1 - sx) + g[y0 * c + x1] * sx) * (1 - sy) + (g[y1 * c + x0] * (1 - sx) + g[y1 * c + x1] * sx) * sy); } }
    tot += amp; amp *= gain;
  }
  for (let i = 0; i < n * n; i++) out[i] /= tot; return out;
}
function tex(n, fill, srgb, repeat) {
  const cv = document.createElement('canvas'); cv.width = cv.height = n; const x = cv.getContext('2d'), im = x.createImageData(n, n); fill(im.data); x.putImageData(im, 0, 0);
  const t = new THREE.CanvasTexture(cv); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.repeat.set(repeat, repeat); t.anisotropy = 16; if (srgb) t.colorSpace = THREE.SRGBColorSpace; return t;
}
export function normalFrom(h, n, strength, repeat = 1) {
  return tex(n, d => { for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) {
    const i = y * n + x, dx = (h[y * n + (x + 1) % n] - h[y * n + (x + n - 1) % n]) * strength, dy = (h[((y + 1) % n) * n + x] - h[((y + n - 1) % n) * n + x]) * strength, l = 1 / Math.hypot(dx, dy, 1);
    d[i * 4] = (-dx * l * 0.5 + 0.5) * 255; d[i * 4 + 1] = (dy * l * 0.5 + 0.5) * 255; d[i * 4 + 2] = (l * 0.5 + 0.5) * 255; d[i * 4 + 3] = 255; } }, false, repeat);
}
// trodden dry earth: cracks, pebbles, fine grit. Albedo is near-neutral so vertex colours carry the hue.
export function earth(repeat) {
  const n = 1024, a = fbm(n, 7, 4, 0.55), b = fbm(n, 6, 16, 0.6), c = fbm(n, 3, 128, 0.7), h = new Float32Array(n * n), al = new Float32Array(n * n);
  for (let i = 0; i < n * n; i++) { const crack = Math.max(0, 1 - Math.abs(b[i] - 0.5) * 26); const peb = Math.max(0, c[i] - 0.66) * 3; h[i] = a[i] * 0.9 + b[i] * 0.35 - crack * 0.16 + peb * 0.5 + (rnd() - 0.5) * 0.03; al[i] = 0.72 + (a[i] - 0.5) * 0.5 + (b[i] - 0.5) * 0.25 - crack * 0.22 + peb * 0.25 + (rnd() - 0.5) * 0.06; }
  const map = tex(n, d => { for (let i = 0; i < n * n; i++) { const v = Math.max(0, Math.min(1, al[i])) * 255; d[i * 4] = v; d[i * 4 + 1] = v * 0.97; d[i * 4 + 2] = v * 0.92; d[i * 4 + 3] = 255; } }, true, repeat);
  return { map, normalMap: normalFrom(h, n, 9, repeat) };
}
// heavy woven canvas with hanging folds and weathering (u runs around the tent, v up)
export function canvasCloth(folds = 14) {
  const n = 512, a = fbm(n, 6, 4, 0.55), h = new Float32Array(n * n), al = new Float32Array(n * n);
  for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) { const i = y * n + x, fold = Math.sin((x / n) * Math.PI * 2 * folds + a[i] * 5) * (0.35 + 0.65 * (1 - y / n)), weave = (Math.sin(x * 1.6) + Math.sin(y * 1.6)) * 0.02;
    h[i] = fold * 0.5 + a[i] * 0.4 + weave; al[i] = 0.80 + fold * 0.07 + (a[i] - 0.5) * 0.35 - Math.max(0, y / n - 0.82) * 1.4 * a[i] + weave; }
  const map = tex(n, d => { for (let i = 0; i < n * n; i++) { const v = Math.max(0, Math.min(1, al[i])) * 255; d[i * 4] = v; d[i * 4 + 1] = v * 0.975; d[i * 4 + 2] = v * 0.93; d[i * 4 + 3] = 255; } }, true, 1);
  return { map, normalMap: normalFrom(h, n, 5, 1) };
}
// rough timber
export function wood() {
  const n = 256, a = fbm(n, 5, 4, 0.5), h = new Float32Array(n * n);
  for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) { const i = y * n + x; h[i] = Math.sin(x * 0.5 + a[i] * 14) * 0.5 + a[i]; }
  const map = tex(n, d => { for (let i = 0; i < n * n; i++) { const v = (0.62 + h[i] * 0.22) * 255; d[i * 4] = v; d[i * 4 + 1] = v * 0.95; d[i * 4 + 2] = v * 0.9; d[i * 4 + 3] = 255; } }, true, 1);
  return { map, normalMap: normalFrom(h, n, 3, 1) };
}
// furrowed bark: long ridges running up the trunk, dark in the cracks
export function bark() {
  const n = 256, a = fbm(n, 5, 6, 0.55), b = fbm(n, 4, 3, 0.5), h = new Float32Array(n * n);
  for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) { const i = y * n + x, j = (y >> 3) * n + ((x + ((b[i] * 22) | 0)) & (n - 1)); const r = 1 - Math.abs(2 * a[j] - 1); h[i] = Math.pow(r, 2.2) * 0.8 + a[i] * 0.2; }
  const map = tex(n, d => { for (let i = 0; i < n * n; i++) { const v = (0.3 + h[i] * 0.7) * 255; d[i * 4] = v; d[i * 4 + 1] = v * 0.93; d[i * 4 + 2] = v * 0.86; d[i * 4 + 3] = 255; } }, true, 1);
  return { map, normalMap: normalFrom(h, n, 5, 1) };
}
// a clump of dry grass blades on an alpha card
export function grassCard() {
  // fine tapering blades, a few bent over and a few carrying seed: broad even strokes read as stiff oversized leaves near the camera.
  // Colour and coverage are separate maps: with both in one, the empty texels blend in as black at distance and far clumps turn into dark lumps.
  const mk = () => { const c = document.createElement('canvas'); c.width = c.height = 512; return c; }, cv = mk(), av = mk(), x = cv.getContext('2d'), y = av.getContext('2d');
  x.fillStyle = 'hsl(48,36%,50%)'; x.fillRect(0, 0, 512, 512); y.fillStyle = '#000'; y.fillRect(0, 0, 512, 512); y.fillStyle = '#fff';
  for (let i = 0; i < 190; i++) {
    const bx = 256 + (rnd() + rnd() - 1) * 215, hgt = (110 + rnd() * 340) * (1 - 0.45 * ((bx - 256) / 215) ** 2), lean = (rnd() - 0.5) * 170 + (bx - 256) * 0.25, w = 1.6 + rnd() * 2.6, bend = rnd() < 0.18 ? 0.5 + rnd() * 0.5 : 0, l = 34 + rnd() * 34;
    const tx = bx + lean, ty = 512 - hgt + bend * hgt * 0.35, mx = bx + lean * (0.2 + bend * 0.5), my = 512 - hgt * (0.6 + bend * 0.5);
    x.fillStyle = x.strokeStyle = `hsl(${38 + rnd() * 24},${28 + rnd() * 26}%,${l}%)`; x.lineWidth = 3;
    for (const c of [x, y]) { c.beginPath(); c.moveTo(bx - w, 512); c.quadraticCurveTo(mx - w * 0.6, my, tx, ty); c.quadraticCurveTo(mx + w * 0.6, my, bx + w, 512); c.fill(); if (c === x) c.stroke(); }
    if (rnd() < 0.12 && !bend) { x.fillStyle = `hsl(${34 + rnd() * 10},45%,${l + 10}%)`; for (let s = 0; s < 7; s++) { const ex = tx + (rnd() - 0.5) * 7 - lean * 0.012 * s; for (const c of [x, y]) { c.beginPath(); c.ellipse(ex, ty + s * 6, c === x ? 4 : 2.6, c === x ? 5.6 : 4.2, lean * 0.004, 0, 6.283); c.fill(); } } }
  }
  const t = new THREE.CanvasTexture(cv); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8; const a = new THREE.CanvasTexture(av); a.anisotropy = 8; return { map: t, alphaMap: a };
}
// short directional coat hair (normal only)
export function hairCoat() { const n = 256, a = fbm(n, 6, 8, 0.6), h = new Float32Array(n * n); for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) h[y * n + x] = Math.sin(x * 1.3 + a[y * n + x] * 9) * 0.3 + a[y * n + x]; const t = normalFrom(h, n, 2.5, 6); return t; }
// combed hair: fine ridges running along the strand (v), gathered into locks, so a highlight breaks into hairs instead of lying on a black sheet
export function hairStrands() { const n = 512, a = fbm(n, 5, 6, 0.55), h = new Float32Array(n * n); for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) { const w = a[(y >> 3) * n + x] * 5; h[y * n + x] = Math.sin(x * 0.9 + w) * 0.5 + Math.sin(x * 0.123 + a[(y >> 4) * n + ((x * 3) % n)] * 3) * 0.9; } const t = normalFrom(h, n, 3, 1); t.repeat.set(9, 1); return t; }
// roughness variation for handled metal: green channel carries roughness
export function metalWear() { const n = 256, a = fbm(n, 6, 4, 0.6); const t = tex(n, d => { for (let i = 0; i < n * n; i++) { const v = (0.35 + a[i] * 0.55 + (rnd() - 0.5) * 0.08) * 255; d[i * 4] = 255; d[i * 4 + 1] = v; d[i * 4 + 2] = 255; d[i * 4 + 3] = 255; } }, false, 3); return t; }
// a spray of small leaves on twigs, for canopy cards
export function leafCard() {
  const cv = document.createElement('canvas'); cv.width = cv.height = 512; const x = cv.getContext('2d');
  for (let t = 0; t < 9; t++) { let px = 256 + (rnd() - 0.5) * 60, py = 256 + (rnd() - 0.5) * 60; const a0 = rnd() * 6.283; x.strokeStyle = '#3a2c1c'; x.lineWidth = 3;
    for (let k = 0; k < 16; k++) { const a = a0 + (rnd() - 0.5) * 1.1, nx = px + Math.cos(a) * 15, ny = py + Math.sin(a) * 15; x.beginPath(); x.moveTo(px, py); x.lineTo(nx, ny); x.stroke(); px = nx; py = ny;
      for (let l = 0; l < 5; l++) { const la = a + (rnd() - 0.5) * 2.6, ll = 13 + rnd() * 12; x.save(); x.translate(px + (rnd() - 0.5) * 12, py + (rnd() - 0.5) * 12); x.rotate(la); x.fillStyle = `hsl(${68 + rnd() * 30},${28 + rnd() * 22}%,${16 + rnd() * 22}%)`; x.beginPath(); x.ellipse(ll * 0.5, 0, ll * 0.5, ll * 0.2, 0, 0, 6.283); x.fill(); x.restore(); } } }
  const t = new THREE.CanvasTexture(cv); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8; return t;
}

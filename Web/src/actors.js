import * as THREE from 'three';
import { wood, hairCoat, hairStrands, metalWear } from './textures.js';
const DET = {};
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import * as SkeletonUtils from 'three/addons/utils/SkeletonUtils.js';
import * as BufferGeometryUtils from 'three/addons/utils/BufferGeometryUtils.js';

const loader = new GLTFLoader(), _sv = new THREE.Vector3(); const cache = {};
// pale hair cards: lossy texture compression leaves black under transparent texels, which shows as dark fringes; repaint the colour and keep the alpha
function bleed(t, rgb) { const im = t.image, c = document.createElement('canvas'); c.width = im.width; c.height = im.height; const x = c.getContext('2d'); x.drawImage(im, 0, 0); const d = x.getImageData(0, 0, c.width, c.height), p = d.data;
  for (let i = 0; i < p.length; i += 4) { const k = 0.82 + 0.18 * ((i * 2654435761 >>> 24) / 255); p[i] = rgb[0] * k; p[i + 1] = rgb[1] * k; p[i + 2] = rgb[2] * k; } x.putImageData(d, 0, 0);
  const n = new THREE.CanvasTexture(c); n.colorSpace = THREE.SRGBColorSpace; n.flipY = t.flipY; n.wrapS = t.wrapS; n.wrapT = t.wrapT; n.anisotropy = 8; return n; }
export async function loadAssets(names, onProgress) {
  let n = 0; await Promise.all(names.map(async k => { cache[k] = (await loader.loadAsync(`./assets/${k}.glb`)).scene; onProgress?.(++n / names.length); }));
  if (cache.chariot_far) { const M = {}; cache.chariot.traverse(o => { if (o.isMesh) M[o.material.name] = o.material; }); cache.chariot_far.traverse(o => { if (o.isMesh && M[o.material.name]) o.material = M[o.material.name]; }); }   // the far copy carries no textures of its own
  for (const s of Object.values(cache)) s.traverse(o => {
    if (!o.isMesh) return; o.castShadow = true; o.receiveShadow = true; let m = o.material; const nm = m.name || ''; if (m.map) m.map.anisotropy = 8;
    if (/hair|long01|short0|braid|ponytail|eyebrow|eyelash|feather/i.test(nm)) { m.transparent = false; m.alphaTest = /eyelash/i.test(nm) ? 0.3 : 0.12; if (/eyelash/i.test(nm)) { m.color.setHex(0x060505); m.envMapIntensity = 0; m.roughness = 1; } m.alphaToCoverage = true; m.depthWrite = true; m.side = THREE.DoubleSide; m.roughness = Math.max(m.roughness, 0.45); m.metalness = 0; if ('anisotropy' in m) m.anisotropy = 0; if (/hair|long01|short0|braid|ponytail/i.test(nm)) m.envMapIntensity = 0.3; if (/^Krishna(\.long01|_Hair)/.test(nm)) { if (/long01/.test(nm)) m.color.multiplyScalar(0.42); DET.ks ||= hairStrands(); m.normalMap = DET.ks; const lg = /long01/.test(nm); m.normalScale.set(lg ? 0.12 : 0.22, lg ? 0.12 : 0.22); m.roughness = lg ? 0.6 : 0.46;   /* the long back fall is one broad surface: a strong strand map there glints as white stripes */ m.envMapIntensity = 0.4; }   /* oiled black hair: combed strands that catch the sky, not a matt black sheet */  if (/Horse_Hair/.test(nm)) { m.alphaTest = 0.5; m.roughness = 0.7; } if (/ManeHair/.test(nm) && m.map?.image) { m.map = bleed(m.map, [200, 192, 176]); o.receiveShadow = false; m.alphaTest = 0.3; } }
    else if (/(high|low)-poly$/i.test(nm)) { m.roughness = 0.12; m.metalness = 0; m.envMapIntensity = 1.5; if (m.map) { m.emissive = new THREE.Color(0xffffff); m.emissiveMap = m.map; m.emissiveIntensity = /krishna/i.test(nm) ? 0.1 : 0.24; }   /* against his dark skin the lit whites stared */ if ('clearcoat' in m) { m.clearcoat = 1; m.clearcoatRoughness = 0.03; } o.castShadow = false; }   // wet eyes: a glossy coat, so they catch the sky
    else if (/body$/i.test(nm)) { const p = new THREE.MeshPhysicalMaterial(); THREE.MeshStandardMaterial.prototype.copy.call(p, m); p.name = nm; p.transparent = false; p.alphaTest = 0; p.depthWrite = true; p.sheen = 0.12; p.sheenRoughness = 0.45; p.sheenColor = new THREE.Color(0.36, 0.20, 0.14); p.specularIntensity = 0.42; if (p.normalMap) p.normalScale.set(1.35, 1.35); p.roughness *= 0.93;   /* skin, not wax: the tighter, brighter highlight made shoulders and cheeks look oiled */ if (!/krishna|ghatotkacha/i.test(nm)) p.color.multiply(new THREE.Color(0.93, 1.0, 1.12)); skinScatter(p, /krishna/i.test(nm) ? [0.35, 0.42, 1.0] : [1.0, 0.30, 0.16]); o.material = p; }
    else if (/^Chariot_(CarvedWood|Wood)|Quiver|BowWood/.test(nm)) { DET.w ||= wood(); if (!m.normalMap) { m.normalMap = DET.w.normalMap; m.normalScale.set(0.8, 0.8); } if (/Carved/.test(nm)) m.color.setRGB(0.5, 0.42, 0.36); m.roughness = 0.62; m.envMapIntensity = 0.7; }
    else if (/Horse_Coat/.test(nm)) { if (!m.normalMap) { DET.h ||= hairCoat(); m.color.setRGB(0.86, 0.86, 0.86); m.normalMap = DET.h; m.normalScale.set(0.06, 0.06); } m.roughness = 0.5; m.metalness = 0; m.envMapIntensity = 0.3; if ('sheen' in m) m.sheen = 0; }   /* a pale coat in the body's own shadow took the sky's blue from the environment map */
    else if (/ScaleArmour|_Scale$/.test(nm)) { m.color.multiplyScalar(/^Cast_/.test(nm) ? 0.8 : 1.7); m.metalness = /^Cast_/.test(nm) ? 1 : 0.85; m.roughness = Math.min(1, m.roughness * 0.9); m.envMapIntensity = 1.7; if (m.normalMap) m.normalScale.set(1.4, 1.4); }
    else if (/Bronze|Gold|Metal/.test(nm) && !m.roughnessMap) { DET.m ||= metalWear(); m.roughnessMap = DET.m; m.metalnessMap = null; m.roughness = Math.min(1, m.roughness * 1.25); m.metalness = 1; m.envMapIntensity = 1.5; }
    else if (m.transparent) { m.transparent = false; m.alphaTest = 0.35; m.depthWrite = true; m.side = THREE.DoubleSide; }
  });
  for (const s of Object.values(cache)) mergeSkinned(s);
}
// Skin is not chalk: light that enters near the shadow line comes back out warm, and the grazing edge picks up the sky.
// skinned shadow passes are the main cost: only figures near the camera cast
function lodShadow(a, on) { if (a._sh === on) return; a._sh = on; (a.model || a.group).traverse(o => { if (o.isSkinnedMesh) o.castShadow = on && !/Hair|Eye|Lash|Brow/i.test(o.material.name); }); }
function skinScatter(m, tint) {
  m.onBeforeCompile = sh => {
    sh.uniforms.uScatter = { value: new THREE.Color(...tint) };
    sh.fragmentShader = sh.fragmentShader.replace('#include <common>', '#include <common>\nuniform vec3 uScatter;').replace('#include <lights_fragment_end>', `#include <lights_fragment_end>
      #if NUM_DIR_LIGHTS > 0
      { float ndl = dot(normal, directionalLights[0].direction); float band = smoothstep(-0.5, 0.1, ndl) * (1.0 - smoothstep(0.05, 0.6, ndl));
        reflectedLight.directDiffuse += directionalLights[0].color * diffuseColor.rgb * uScatter * band * 0.13;
        float rim = pow(1.0 - saturate(dot(normal, normalize(vViewPosition))), 3.5); reflectedLight.indirectDiffuse += diffuseColor.rgb * rim * 0.22 * smoothstep(-0.3, 0.6, normal.y); }
      #endif`);
  };
  m.customProgramCacheKey = () => 'skin' + tint.join();
}
// Draw calls, not triangles, are what the browser pays for: fold every skinned mesh that shares a material and a skeleton into one.
function mergeSkinned(root) {
  const groups = new Map(); root.updateMatrixWorld(true);
  root.traverse(o => { if (!o.isSkinnedMesh || Array.isArray(o.material) || /Helm/.test(o.name) || Object.keys(o.geometry.morphAttributes).length) return;
    const k = o.material.uuid + '|' + o.skeleton.bones.length + '|' + o.skeleton.bones[0]?.uuid + '|' + o.bindMatrix.elements.map(v => v.toFixed(4)).join(','); (groups.get(k) || groups.set(k, []).get(k)).push(o); });
  for (const list of groups.values()) { if (list.length < 2) continue;
    try {
      const keep = ['position', 'normal', 'uv', 'skinIndex', 'skinWeight'].filter(a => list.every(o => o.geometry.attributes[a]));
      const flat = (g, a) => { const t = g.attributes[a]; if (!t) return; const n = t.itemSize, f = new Float32Array(t.count * n); for (let i = 0; i < t.count; i++) for (let j = 0; j < n; j++) f[i * n + j] = t.getComponent(i, j); g.setAttribute(a, new THREE.BufferAttribute(f, n)); };
      const gs = list.map(o => { let g = o.geometry.clone(); for (const a of Object.keys(g.attributes)) if (!keep.includes(a)) g.deleteAttribute(a); if (!g.index) g = BufferGeometryUtils.mergeVertices(g);
        const si = g.attributes.skinIndex, u = new Uint16Array(si.count * 4); for (let i = 0; i < si.count; i++) for (let j = 0; j < 4; j++) u[i * 4 + j] = si.getComponent(i, j); g.setAttribute('skinIndex', new THREE.BufferAttribute(u, 4));
        for (const a of ['position', 'normal', 'uv', 'skinWeight']) flat(g, a); g.morphAttributes = {}; return g; });
      const m = BufferGeometryUtils.mergeGeometries(gs, false); if (!m) continue; list[0].geometry = m; for (const o of list.slice(1)) o.parent.remove(o);
    } catch (e) { console.info('merge skipped', list[0].name, e.message); }
  }
}
export const asset = k => cache[k];
const D = Math.PI / 180, _e = new THREE.Euler(), _q = new THREE.Quaternion(), _q2 = new THREE.Quaternion(), ID = new THREE.Quaternion();

// A rig posed by per-bone rotations given in model axes (X = the figure's left, Y up, Z forward), each applied on top of its parent's posed
// orientation. No authored clips exist yet, so every motion in this build is procedural.
export class Rig {
  constructor(model) {
    this.model = model; model.updateMatrixWorld(true); const inv = new THREE.Matrix4().copy(model.matrixWorld).invert(); this.bones = []; this.byName = {};
    model.traverse(o => { if (o.isBone) { const m = new THREE.Matrix4().multiplyMatrices(inv, o.matrixWorld); const b = { o, name: o.name, restW: new THREE.Quaternion().setFromRotationMatrix(m), A: new THREE.Quaternion(), W: new THREE.Quaternion(), cur: null, parent: null }; this.bones.push(b); this.byName[o.name] = b; } });
    for (const b of this.bones) { b.parent = b.o.parent?.isBone ? this.byName[b.o.parent.name] : null; if (!b.parent) { b.parentW = new THREE.Quaternion(); b.o.parent.updateMatrixWorld(); b.parentW.setFromRotationMatrix(new THREE.Matrix4().multiplyMatrices(inv, b.o.parent.matrixWorld)); } }
    this.target = {}; this.add = {}; this.addQ = {}; this.rate = 7;
  }
  set(pose, rate) { this.target = pose; if (rate) this.rate = rate; }
  apply(dt) {
    const k = Math.min(1, dt * this.rate);
    for (const b of this.bones) {
      const tg = this.target[b.name], ad = this.add[b.name], aq = this.addQ[b.name];
      if (tg || b.cur || ad || aq) {
        b.cur = b.cur || [0, 0, 0]; const g = tg || [0, 0, 0]; for (let i = 0; i < 3; i++) b.cur[i] += (g[i] - b.cur[i]) * k;
        const a = ad || [0, 0, 0]; _e.set((b.cur[0] + a[0]) * D, (b.cur[1] + a[1]) * D, (b.cur[2] + a[2]) * D, 'XYZ'); _q.setFromEuler(_e);
        b.A.copy(_q); if (b.parent) b.A.multiply(b.parent.A); if (aq) b.A.multiply(aq);   // addQ turns about an axis given in the rest pose, so it follows the limb
      } else b.A.copy(b.parent ? b.parent.A : ID);
      b.W.copy(b.A).multiply(b.restW);
      _q2.copy(b.parent ? b.parent.W : b.parentW).invert(); b.o.quaternion.copy(_q2).multiply(b.W);
    }
    this.add = {}; this.addQ = {};
  }
}

const ARM = 38;
export const POSES = {
  // relaxed contrapposto: weight on the right leg, left knee soft, hips and shoulders counter-tilted, hands slightly turned in
  stand: { upperarm_l: [8, 0, -ARM + 2], upperarm_r: [4, 0, ARM], lowerarm_l: [14, 0, 0], lowerarm_r: [26, 0, 0], thigh_l: [-6, 0, -7], thigh_r: [0, 0, 5], calf_l: [12, 0, 0], pelvis: [0, 4, 3], spine_01: [2, -3, -2], spine_03: [1, -2, -2], foot_l: [0, 14, 0], foot_r: [0, -8, 0] },
  bow: { upperarm_l: [4, 0, -ARM + 6], lowerarm_l: [4, 0, 0] },
  // fists low in front of the ribs, elbows hanging, knuckles up: a driver holding four horses, not offering his palms
  reins: { upperarm_l: [8, 0, -ARM + 2], upperarm_r: [8, 0, ARM - 2], lowerarm_l: [-66, -10, 0], lowerarm_r: [-66, 10, 0], spine_02: [5, 0, 0], thigh_l: [-8, 0, -6], thigh_r: [-8, 0, 6], calf_l: [14, 0, 0], calf_r: [14, 0, 0] },
  rail: { upperarm_l: [-12, 0, -ARM + 8], upperarm_r: [-36, 0, ARM - 8], lowerarm_l: [-34, 0, 0], lowerarm_r: [-10, 0, 0], spine_01: [7, 0, 0], thigh_l: [-14, 0, -4], thigh_r: [-14, 0, 4], calf_l: [26, 0, 0], calf_r: [26, 0, 0] },
  sit: { thigh_l: [-84, 0, 6], thigh_r: [-84, 0, -6], calf_l: [84, 0, 0], calf_r: [84, 0, 0], upperarm_l: [-22, 0, -ARM + 10], upperarm_r: [-22, 0, ARM - 10], lowerarm_l: [-10, -26, 0], lowerarm_r: [-10, 26, 0], spine_02: [11, 0, 0], head: [7, 0, 0] },   // hands come to rest on the knees
  slumpGround: { thigh_l: [-82, 0, 12], thigh_r: [-66, 0, -14], calf_l: [14, 0, 0], calf_r: [58, 0, 0], foot_l: [-20, 0, 0], upperarm_l: [-14, 0, -ARM + 4], upperarm_r: [-20, 0, ARM - 4], lowerarm_l: [-24, 0, 0], lowerarm_r: [-36, 0, 0], spine_01: [18, 0, 4], spine_03: [20, 0, 0], head: [30, 0, 8] },
  slump: { thigh_l: [-84, 0, 6], thigh_r: [-84, 0, -6], calf_l: [84, 0, 0], calf_r: [84, 0, 0], upperarm_l: [-8, 0, -ARM], upperarm_r: [-8, 0, ARM], lowerarm_l: [-30, 0, 0], lowerarm_r: [-30, 0, 0], spine_01: [16, 0, 0], spine_03: [16, 0, 0], head: [28, 0, 0] },
  brace: { thigh_l: [-46, 0, 0], thigh_r: [8, 0, 0], calf_l: [58, 0, 0], calf_r: [34, 0, 0], upperarm_l: [-78, 0, -ARM + 30], lowerarm_l: [-70, 30, 0], upperarm_r: [-30, 0, ARM - 10], lowerarm_r: [-60, 0, 0], spine_01: [12, 0, 0] },
  evade: { thigh_l: [-20, 0, 22], thigh_r: [-58, 0, 0], calf_l: [30, 0, 0], calf_r: [80, 0, 0], upperarm_l: [10, 0, -ARM - 10], upperarm_r: [-20, 0, ARM + 14], spine_01: [18, 0, -14], head: [0, 0, 10] },
  strike: { upperarm_r: [-120, 0, ARM - 30], lowerarm_r: [-50, 0, 0], upperarm_l: [-20, 0, -ARM], lowerarm_l: [-40, 0, 0], thigh_l: [-34, 0, 0], calf_l: [40, 0, 0], thigh_r: [14, 0, 0], spine_01: [16, 0, 0] },
  discus: { upperarm_r: [-150, 0, ARM - 40], lowerarm_r: [-28, 0, 0], upperarm_l: [10, 0, -ARM + 6], spine_02: [-5, 0, 0] },
  windup: { upperarm_r: [40, 0, ARM - 60], lowerarm_r: [-80, 0, 0], upperarm_l: [-30, 0, -ARM], lowerarm_l: [-40, 0, 0], spine_02: [-8, -24, 0], thigh_r: [10, 0, 0] },
  embrace: { upperarm_l: [-60, 0, -ARM + 12], lowerarm_l: [-42, -42, 0], upperarm_r: [-60, 0, ARM - 12], lowerarm_r: [-42, 42, 0], spine_01: [6, 0, 0] },
  embrace_big: { upperarm_l: [-34, 0, -ARM + 8], lowerarm_l: [-52, -46, 0], upperarm_r: [-34, 0, ARM - 8], lowerarm_r: [-52, 46, 0], spine_01: [14, 0, 0], neck_01: [16, 0, 0] },
  restrain: { upperarm_l: [-46, 0, -ARM + 20], lowerarm_l: [-40, 0, 38], upperarm_r: [-46, 0, ARM - 20], lowerarm_r: [-40, 0, -38], spine_01: [12, 0, 0], thigh_l: [-24, 0, 0], calf_l: [30, 0, 0], thigh_r: [14, 0, 0], calf_r: [10, 0, 0] },
  support: { upperarm_l: [-10, 0, -ARM + 46], lowerarm_l: [-60, 0, 30], upperarm_r: [0, 0, ARM], lowerarm_r: [-20, 0, 0], spine_01: [4, 0, 8] },
  leaning: { upperarm_r: [0, 0, ARM - 62], lowerarm_r: [-40, 0, 0], upperarm_l: [0, 0, -ARM], lowerarm_l: [-30, 0, 0], spine_01: [10, 0, -10], head: [18, 0, 0] },
  point: { upperarm_r: [-80, 0, ARM - 20], lowerarm_r: [-8, 0, 0], upperarm_l: [0, 0, -ARM], lowerarm_l: [-14, 0, 0] },
  work: { upperarm_l: [-22, 0, -ARM + 8], upperarm_r: [-22, 0, ARM - 8], lowerarm_l: [-66, 0, -30], lowerarm_r: [-66, 0, 30], head: [22, 0, 0], spine_02: [8, 0, 0] },
  // Bhishma's gesture: left hand held up, right thumb working the crease of the glove
  glove: { upperarm_l: [-14, 0, -ARM + 6], lowerarm_l: [-74, 0, -42], upperarm_r: [-14, 0, ARM - 6], lowerarm_r: [-68, 0, 42], head: [16, 0, 0] },
  lie: { upperarm_l: [0, 0, -ARM + 20], upperarm_r: [0, 0, ARM - 10], thigh_r: [-20, 0, 0], calf_r: [40, 0, 0] },
  spear: { upperarm_r: [-30, 0, ARM - 6], lowerarm_r: [-80, 0, 0], upperarm_l: [8, 0, -ARM + 2], lowerarm_l: [0, 20, 0], thigh_l: [-5, 0, -6], thigh_r: [0, 0, 5], calf_l: [10, 0, 0], foot_l: [0, 12, 0], foot_r: [0, -8, 0] },
};
const FINGERS = ['index', 'middle', 'ring', 'pinky']; const TH = (new URLSearchParams(globalThis.location?.search || '').get('th') || '1.0,0.7').split(',').map(Number); let SPLAY = +(new URLSearchParams(globalThis.location?.search || '').get('splay') ?? 1);
const mix = (a, b) => ({ ...POSES.stand, ...a, ...b });

export class Human {
  constructor(kind, { scale = 1, tints = {}, name = kind, hide = null } = {}) { this.wide = kind === 'krishna';
    this.group = new THREE.Group(); this.group.name = name; this.model = SkeletonUtils.clone(asset(kind)); this.group.add(this.model); this.model.scale.setScalar(scale); this.scale = scale;
    { this.model.updateMatrixWorld(true); let hb = null; const loose = []; this.model.traverse(o => { if (o.isBone && o.name === 'head') hb = o; if (o.isMesh && !o.isSkinnedMesh && /eyebrow|eyelash|poly|teeth|tongue|braid|ponytail|long0|longhair|short0/i.test(o.name)) loose.push(o); }); if (hb) for (const o of loose) hb.attach(o); }   // MPFB face parts export unskinned: pin them to the head bone
    this.model.traverse(o => {
      if (!o.isMesh) return; o.frustumCulled = false; if (hide && hide.test(o.name)) o.visible = false; const c = tints[o.material.name.replace(/_Scale|_Chased/, "")] ?? (o.material.name === "Cast_Upper" ? 0xb9a680 : undefined);   // undyed cloth by default, not stark white
      if (c !== undefined) { o.material = o.material.clone(); o.material.color.set(c); }
    });
    this.faceMesh = null; this.model.traverse(o => { if (o.isMesh && o.morphTargetDictionary && 'jawOpen' in o.morphTargetDictionary) this.faceMesh = o; }); this.blinkAt = 1 + Math.random() * 4; this.talking = false; this.jaw = 0;
    this.rig = new Rig(this.model); this.pose = 'stand'; this.rig.set(mix({})); this.phase = Math.random() * 6; this.speed = 0; this.t = Math.random() * 10;
    this.pos = this.group.position; this.yaw = 0; this.lookYaw = 0; this.lean = 0; this.dy = 0; this.pitch = 0; this.far = false; this._skip = 0;
    this.walkTo = null; this.props = [];
    // each hand's knuckle line in the rest pose, in model axes: fingers curl about it, the thumb folds across the palm about the finger direction
    this.curl = {}; this.fq = {}; const inv = new THREE.Matrix4().copy(this.model.matrixWorld).invert(), P = n => this.rig.byName[n] ? this.rig.byName[n].o.getWorldPosition(new THREE.Vector3()).applyMatrix4(inv) : null;
    for (const sd of ['l', 'r']) { const i1 = P('index_01_' + sd), p1 = P('pinky_01_' + sd), m1 = P('middle_01_' + sd), m2 = P('middle_02_' + sd); if (!i1 || !p1 || !m2) continue; const k = p1.clone().sub(i1).normalize(), d = m2.clone().sub(m1).normalize(); if (sd === 'r') k.negate(); const t1 = P('thumb_01_' + sd), t2 = P('thumb_02_' + sd), i2 = P('index_02_' + sd); this.curl[sd] = { k, d, n: new THREE.Vector3().crossVectors(k, d).normalize(), ta: t1 && t2 && i2 ? new THREE.Vector3().crossVectors(t2.clone().sub(t1), i2.clone().sub(t1)).normalize() : null }; /* ta: the axis that swings the thumb over toward the forefinger */ this.fq[sd] = Array.from({ length: 16 }, () => new THREE.Quaternion()); }
  }
  setPose(p) { if (this.pose === p) return; this.pose = p; this.rig.set(mix(POSES[p] || {}));
    this.model.traverse(o => { const i = o.morphTargetDictionary?.Seated; if (i !== undefined) o.morphTargetInfluences[i] = p === 'sit' ? 1 : 0; }); }   // seated, the lower cloth lies on the thighs instead of ballooning
  hold(obj, bone, pos = [0, 0, 0], rot = [0, 0, 0]) { const b = this.rig.byName[bone].o; b.add(obj); obj.position.set(...pos); obj.rotation.set(...rot); obj.scale.multiplyScalar(1 / 1); return obj; }
  face(x, z) { this.yaw = Math.atan2(x - this.pos.x, z - this.pos.z); }
  update(dt, cam) {
    this.t += dt; const g = this.group;
    if (cam) { const d2 = g.position.distanceToSquared(cam); lodShadow(this, d2 < 30 * 30); const far = d2 > 150 * 150; if (far !== this._far) { this._far = far; this.model.visible = !far; } if (far) return; }
    if (this.walkTo) {
      const dx = this.walkTo.x - this.pos.x, dz = this.walkTo.z - this.pos.z, d = Math.hypot(dx, dz), sp = this.walkTo.speed || 1.4;
      if (d < 0.15) { const done = this.walkTo.done; this.walkTo = null; this.speed = 0; done?.(); } else { this.yaw = Math.atan2(dx, dz); const st = Math.min(d, sp * dt); this.pos.x += dx / d * st; this.pos.z += dz / d * st; this.speed = sp; if (this.ground) this.pos.y = this.ground(this.pos.x, this.pos.z); }
    }
    let dyaw = this.yaw - g.rotation.y; dyaw = Math.atan2(Math.sin(dyaw), Math.cos(dyaw)); g.rotation.y += dyaw * Math.min(1, dt * 9);
    this.model.rotation.x += (this.pitch - this.model.rotation.x) * Math.min(1, dt * 6); this.model.position.y -= this._bob || 0; this._bob = 0; this.model.position.y += (this.dy - this.model.position.y) * Math.min(1, dt * 6);
    if (cam) { const d2 = g.position.distanceToSquared(cam); this.far = d2 > 90 * 90; if (d2 > 30 * 30 && (this._skip = (this._skip + 1) % (d2 > 70 * 70 ? 6 : 3)) !== 0) return; }
    const a = this.rig.add, s = this.speed;
    if (s > 0.05) {
      const run = Math.min(1, s / 4.2), lw = this.wide ? 0.68 : 1, amp = (20 + 22 * run) * lw;   /* a long wrap shortens the stride */ this.phase += dt * (3.2 + s * 1.9) / Math.max(0.6, this.scale); const sn = Math.sin(this.phase), cs = Math.cos(this.phase);
      a.thigh_l = [-sn * amp - 4, 0, 0]; a.thigh_r = [sn * amp - 4, 0, 0]; a.calf_l = [Math.max(0, cs) * (34 + 30 * run) * lw + 6, 0, 0]; a.calf_r = [Math.max(0, -cs) * (34 + 30 * run) * lw + 6, 0, 0];
      // the arm swings from the shoulder and the elbow closes as it comes forward; the foot lands on the heel and leaves from the toe
      if (this.pose === 'stand' || this.pose === 'bow') { const ab = this.wide ? 9 : 0;   /* a long wrap swings wide of the hips, so the arms are carried clear of it */ a.upperarm_r = [-sn * amp * 0.62, 0, -ab]; if (this.pose === 'stand') a.upperarm_l = [sn * amp * 0.62, 0, ab]; a.lowerarm_l = [-10 - 16 * run - Math.max(0, -sn) * (20 + 30 * run), 0, 0]; a.lowerarm_r = [-10 - 16 * run - Math.max(0, sn) * (20 + 30 * run), 0, 0]; a.clavicle_l = [0, sn * 3, 0]; a.clavicle_r = [0, sn * 3, 0]; }
      a.foot_l = [-sn * 15 - Math.max(0, cs) * 10, 0, 0]; a.foot_r = [sn * 15 - Math.max(0, -cs) * 10, 0, 0];
      a.pelvis = [0, -sn * 5, cs * 2.5]; a.spine_01 = [3 + 8 * run, sn * 4, -cs * 1.5]; a.spine_03 = [0, sn * 6, -cs * 1.5]; a.head = [-2 - 3 * run, -sn * 5, 0]; this._bob = Math.abs(cs) * 0.025 * this.scale; this.model.position.y += this._bob;
      const st = Math.floor(this.phase / Math.PI); if (st !== this._st) { this._st = st; this.onStep?.(); }
    } else { const br = Math.sin(this.t * 1.3), sw = Math.sin(this.t * 0.31 + this.phase); a.spine_02 = [br * 1.4, sw * 1.5, 0]; a.spine_03 = [br * 1.2 + 1, 0, sw * 1.2]; if (this.pose === 'stand' || this.pose === 'bow') { a.pelvis = [0, 0, sw * 2.2]; a.thigh_l = [-2, 0, -sw * 2.2 + 2]; a.thigh_r = [-2, 0, -sw * 2.2 - 2]; a.clavicle_l = [0, 0, -br * 0.8]; a.clavicle_r = [0, 0, br * 0.8]; } }
    if (this.faceMesh && !this.far) { const f = this.faceMesh.morphTargetInfluences, d = this.faceMesh.morphTargetDictionary; this.blinkAt -= dt; const b = this.blinkAt < 0.14 ? Math.sin(Math.max(0, this.blinkAt) / 0.14 * Math.PI) : 0; if (this.blinkAt < 0) this.blinkAt = 2 + Math.random() * 4; f[d.eyeBlinkLeft] = f[d.eyeBlinkRight] = b;
      const tj = this.talking ? Math.max(0, Math.sin(this.t * 11) * 0.5 + Math.sin(this.t * 17.3) * 0.35) * 0.32 : 0; this.jaw += (tj - this.jaw) * Math.min(1, dt * 18); f[d.jawOpen] = this.jaw; if (d.mouthFunnel !== undefined) f[d.mouthFunnel] = this.jaw * 0.5 * (0.5 + 0.5 * Math.sin(this.t * 5)); if (d.browInnerUp !== undefined) f[d.browInnerUp] = this.talking ? 0.15 + 0.1 * Math.sin(this.t * 2.1) : 0; }
    if (!this.far) for (const sd of ['l', 'r']) { const c = this.curl[sd]; if (!c) continue; const g = this.grip?.[sd] || 0, Q = this.fq[sd], aq = this.rig.addQ;
      // a resting hand is half closed, more so toward the little finger; a gripping one is a fist
      // the fingers also close toward the middle finger: the rest pose has them splayed like a rake
      FINGERS.forEach((fn, i) => { const amt = (0.30 + i * 0.09) * (1 - g) + 1.05 * g + Math.sin(this.t * 0.7 + i) * 0.015; const tip = 0.5 + 0.35 * g, q = Q.slice(4 + i * 3, 7 + i * 3); q[0].setFromAxisAngle(c.n, [0.13, 0.03, -0.07, -0.17][i] * SPLAY * (sd === 'l' ? 1 : -1)).multiply(Q[0].setFromAxisAngle(c.k, amt * 1.1)); q[1].setFromAxisAngle(c.k, amt * (0.85 + 0.4 * g)); q[2].setFromAxisAngle(c.k, amt * tip); aq[fn + '_01_' + sd] = q[0]; aq[fn + '_02_' + sd] = q[1]; aq[fn + '_03_' + sd] = q[2]; });
      Q[3].setFromAxisAngle(c.d, (sd === 'l' ? 1 : -1) * (0.25 + 0.5 * g)); aq['thumb_01_' + sd] = Q[3]; aq['thumb_02_' + sd] = Q[3];
      // in a fist the thumb folds over the forefinger; left straight it stuck out past the knuckles
      if (g > 0 && c.ta) { Q[1].setFromAxisAngle(c.ta, TH[0] * g).multiply(Q[3]); aq['thumb_01_' + sd] = Q[1]; Q[2].setFromAxisAngle(c.ta, TH[1] * g); aq['thumb_02_' + sd] = Q[2]; aq['thumb_03_' + sd] = Q[2]; } }
    // speaking moves more than the jaw: the head nods on the stresses and a free hand comes up and turns as the thought does
    this.talkK = (this.talkK || 0) + ((this.talking ? 1 : 0) - (this.talkK || 0)) * Math.min(1, dt * 3);
    if (this.talkK > 0.02 && s < 0.05) { const k = this.talkK, w = this.t + this.phase, e = 0.5 + 0.5 * Math.sin(w * 0.9), b = Math.sin(w * 2.3) * Math.sin(w * 0.7); a.head = [(a.head?.[0] || 0) + k * (2 + 3.5 * Math.sin(w * 3.1) * e), k * 4 * Math.sin(w * 0.8), k * 2.5 * Math.sin(w * 0.53)];
      if (this.pose === 'stand') { a.upperarm_r = [-k * (10 + 12 * e), 0, -k * 4]; a.lowerarm_r = [-k * (34 + 26 * e + 8 * b), k * 14 * b, 0]; a.spine_03 = [(a.spine_03?.[0] || 0) + k * 2 * b, k * 3 * Math.sin(w * 0.6), a.spine_03?.[2] || 0]; } }
    a.head = [(a.head?.[0] || 0) + this.lean, (a.head?.[1] || 0) + this.lookYaw / D * 0.6, a.head?.[2] || 0]; a.neck_01 = [0, this.lookYaw / D * 0.4, 0];
    this.rig.apply(dt);
    if (this.reach) for (const sd of ['l', 'r']) { const T = this.reach[sd]; if (T) this.armTo(sd, typeof T === 'function' ? T() : T); }
  }
  // two-bone reach: close or open the elbow until the hand is the right distance from the shoulder, then swing the whole arm onto the target
  // a point on this body's surface in world space: sx across (to its left), h up (at scale 1), f forward
  at(sx, h, f, out = new THREE.Vector3()) { const yw = this.group.rotation.y, c = Math.cos(yw), sn = Math.sin(yw), k = this.scale; return out.set(this.pos.x + (c * sx + sn * f) * k, this.pos.y + h * k, this.pos.z + (-sn * sx + c * f) * k); }
  armTo(sd, T) {
    const B = n => this.rig.byName[n + '_' + sd]?.o, up = B('upperarm'), lo = B('lowerarm'), ha = B('hand'); if (!up || !lo || !ha) return; this.group.updateMatrixWorld(true);
    const S = up.getWorldPosition(_ik[0]), E = lo.getWorldPosition(_ik[1]), H = ha.getWorldPosition(_ik[2]), la = S.distanceTo(E), lb = E.distanceTo(H), d = Math.min(S.distanceTo(T), (la + lb) * 0.985);
    const turn = (bone, q) => { bone.parent.getWorldQuaternion(_iq[1]); bone.quaternion.premultiply(_iq[2].copy(_iq[1]).invert().multiply(q).multiply(_iq[1])); bone.updateMatrixWorld(true); };
    const e1 = _ik[3].copy(S).sub(E).normalize(), e2 = _ik[4].copy(H).sub(E).normalize(), cur = Math.acos(THREE.MathUtils.clamp(e1.dot(e2), -1, 1)), want = Math.acos(THREE.MathUtils.clamp((la * la + lb * lb - d * d) / (2 * la * lb), -1, 1));
    const ax = _ik[5].crossVectors(e1, e2); if (ax.lengthSq() < 1e-6) ax.set(1, 0, 0).applyQuaternion(this.group.quaternion); ax.normalize(); turn(lo, _iq[0].setFromAxisAngle(ax, want - cur));
    ha.getWorldPosition(H); turn(up, _iq[0].setFromUnitVectors(e1.copy(H).sub(S).normalize(), e2.copy(T).sub(S).normalize()));
  }
}
const _ik = [0, 1, 2, 3, 4, 5].map(() => new THREE.Vector3()), _iq = [0, 1, 2].map(() => new THREE.Quaternion());

export class Horse {
  constructor() {
    this.group = new THREE.Group(); this.model = SkeletonUtils.clone(asset('horse')); this.group.add(this.model); this.model.traverse(o => { if (o.isMesh) o.frustumCulled = false; });
    this.rig = new Rig(this.model); this.phase = Math.random() * 6; this.speed = 0; this.t = Math.random() * 9; this.off = Math.random();
    // no two horses of a team alike: size, coat shade (warm cream to cool grey), mane shade and head carriage differ a little
    const r = Math.random, sz = 0.97 + r() * 0.07, sh = 0.86 + r() * 0.14, warm = r() * 0.07 - 0.03; this.model.scale.multiplyScalar(sz); this.carry = r() * 9 - 4; this.turn = r() * 8 - 4;
    const own = {}; this.model.traverse(o => { if (o.isMesh && /Horse_(Coat|Hair)/.test(o.material.name)) { const m = own[o.material.name] ||= o.material.clone(), hair = /Hair/.test(m.name); if (!m.userData.varied) { m.userData.varied = true; m.color.multiplyScalar(hair ? 0.8 + r() * 0.2 : sh); m.color.r *= 1 + warm; m.color.b *= 1 - warm; } o.material = m; } });
  }
  update(dt, cam) {
    this.t += dt; const a = this.rig.add, s = this.speed; if (cam) { const d2 = this.group.getWorldPosition(_v).distanceToSquared(cam); lodShadow(this, d2 < 40 * 40); if (d2 > 120 * 120) return; }
    if (s > 0.2) {
      // Authored gaits, as joint curves over one stride: a diagonal two-beat trot, and above half speed a four-beat transverse gallop
      // (near hind, off hind, near fore, off fore, then all four gathered under the body). Stance sweeps the straight limb back; swing folds it and carries it forward.
      const k = Math.min(1, s / 9), gal = k > 0.5, w = Math.min(1, s / 2.5); this.phase += dt * (5 + s * 0.9); const ph = this.phase / (Math.PI * 2);
      const duty = gal ? 0.34 : 0.46, off = gal ? { hL: 0, hR: 0.10, fL: 0.36, fR: 0.48 } : { fL: 0, hR: 0, fR: 0.5, hL: 0.5 };
      const F = gal ? [-36, 28, 66] : [-20, 17, 58], Hd = gal ? [-32, 26, 46] : [-17, 16, 40];
      const leg = (side, front) => { let u = (ph - off[(front ? 'f' : 'h') + side]) % 1; if (u < 0) u += 1; const [fw, bk, fl] = front ? F : Hd; let sw, fold = 0;
        if (u < duty) sw = fw + (bk - fw) * (u / duty); else { const t = (u - duty) / (1 - duty), e = t * t * (3 - 2 * t); sw = bk + (fw - bk) * e; fold = (gal ? (t < 0.78 ? Math.pow(Math.sin(Math.PI * t / 0.78), 1.4) : 0) : Math.sin(Math.PI * Math.pow(t, 0.8))) * fl; }   /* at the gallop the limb is straight again well before it lands: it reaches, it does not stay tucked */
        sw *= w; fold *= w;
        if (front) { a['b_fthigh' + side] = [sw * 0.22, 0, 0]; a['b_fknee' + side] = [sw * 0.8, 0, 0]; a['b_ffet' + side] = [fold, 0, 0]; a['b_fhoof' + side] = [fold * 0.45, 0, 0]; }
        else { a['b_hstifle' + side] = [sw, 0, 0]; a['b_hhock' + side] = [fold * 0.5, 0, 0]; a['b_hfet' + side] = [-fold * 0.95, 0, 0]; a['b_hhoof' + side] = [fold * 0.7, 0, 0]; } };
      leg('L', true); leg('R', true); leg('L', false); leg('R', false);
      const c2 = Math.PI * 2;
      if (gal) { const fx = Math.cos(c2 * (ph - 0.9));   /* the back: rounded as the limbs gather in the air, stretched flat at full reach; the neck drives forward and down with it */
        a.b_belly = [5 * fx, 0, 0]; a.b_chest = [-4 * fx, 0, 0]; a.b_hthighL = a.b_hthighR = [-7 * fx, 0, 0]; a.b_neck1 = [10 + 9 * Math.sin(c2 * (ph - 0.40)), 0, 0]; a.b_neck2 = [4 * Math.sin(c2 * (ph - 0.46)), 0, 0]; a.b_head = [-5 - 6 * Math.sin(c2 * (ph - 0.40)), 0, 0]; a.b_tail1 = [34, Math.sin(this.t * 3) * 6, 0]; a.b_tail2 = [18 + 6 * Math.sin(c2 * ph), 0, 0];
        this.model.position.y = 0.02 + 0.06 * Math.max(0, Math.sin(c2 * (ph - 0.66))); this.model.rotation.x = -0.028 * Math.cos(c2 * (ph - 0.17)); }
      else { a.b_belly = a.b_chest = a.b_hthighL = a.b_hthighR = a.b_neck2 = [0, 0, 0]; a.b_neck1 = [3 * w * Math.sin(c2 * 2 * ph), 0, 0]; a.b_head = [0, 0, 0]; a.b_tail1 = [12 * w, 0, 0]; a.b_tail2 = [6 * w, Math.sin(this.t * 3) * 8, 0];
        this.model.position.y = 0.03 * w * Math.abs(Math.sin(c2 * ph + 0.6)); this.model.rotation.x = 0; }
      const st = Math.floor(this.phase / (Math.PI / 2)); if (st !== this._st) { this._st = st; this.onHoof?.(); }
    } else {
      for (const b in a) if (/^b_[fh](thigh|knee|fet|hoof|stifle|hock)|^b_tail1|^b_(belly|chest|neck2)$/.test(b)) { const v = a[b]; v[0] *= Math.max(0, 1 - dt * 8); v[1] = 0; }   // settle out of the stride
      const n = Math.sin(this.t * 0.5 + this.off * 6); a.b_neck1 = [n * 4 + (n > 0.9 ? 14 : 0), Math.sin(this.t * 0.31 + this.off * 9) * 6, 0]; a.b_tail2 = [0, Math.sin(this.t * 1.7 + this.off * 5) * 14, 0];
      a.b_head = [Math.sin(this.t * 0.9 + this.off * 3) * 4, 0, 0]; this.model.position.y = 0; this.model.rotation.x = 0;
      if (this.off > 0.6) a.b_hhockL = [Math.max(0, Math.sin(this.t * 0.4)) * 10, 0, 0];
      if (this.drink) { a.b_neck1 = [this.drink * (1 + n * 0.05), 0, 0]; a.b_head = [this.drink * 0.3, 0, 0]; }
    }
    if (a.b_neck1) { a.b_neck1[0] += this.carry * (s > 0.2 ? 0.5 : 1); a.b_neck1[1] += s > 0.2 ? this.turn * 0.4 : this.turn; }
    this.rig.apply(dt);
  }
}
const _v = new THREE.Vector3();

// War elephant. Walks in the lateral sequence (hind, then fore on the same side); `rear` lifts the forehand and throws the trunk up, `fall` brings it down on its side.
// elephant hide: a net of cracks, projected from three sides in the rest pose so it needs no UVs and stays put as the skin moves
let _crack = null;
// thin creases between flat plates: wide soft ones read as cobblestones
function crackTex() {
  if (_crack) return _crack; const n = 256, k = 14, d = new Uint8Array(n * n * 4), pts = []; let sd = 4411; const r = () => (sd = (sd * 16807) % 2147483647) / 2147483647;
  for (let i = 0; i < k * k; i++) pts.push([(i % k + r()) / k, (Math.floor(i / k) + r()) / k]);
  for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) { const u = x / n, v = y / n, cx = Math.floor(u * k), cy = Math.floor(v * k); let f1 = 9, f2 = 9;
    for (let j = -1; j <= 1; j++) for (let i = -1; i <= 1; i++) { const p = pts[((cy + j + k) % k) * k + (cx + i + k) % k]; let dx = Math.abs(p[0] - u), dy = Math.abs(p[1] - v); dx = Math.min(dx, 1 - dx); dy = Math.min(dy, 1 - dy); const dd = Math.hypot(dx, dy); if (dd < f1) { f2 = f1; f1 = dd; } else if (dd < f2) f2 = dd; }
    const h = Math.min(1, (f2 - f1) * k * 5.5), o = (y * n + x) * 4; d[o] = d[o + 1] = d[o + 2] = Math.round(255 * Math.pow(h, 0.6)); d[o + 3] = 255; }
  _crack = new THREE.DataTexture(d, n, n); _crack.wrapS = _crack.wrapT = THREE.RepeatWrapping; _crack.magFilter = THREE.LinearFilter; _crack.minFilter = THREE.LinearMipmapLinearFilter; _crack.generateMipmaps = true; _crack.anisotropy = 4; _crack.needsUpdate = true; return _crack;
}
function hidePatch(m) {
  if (m.userData.hide) return; m.userData.hide = true; m.roughness = 0.92; m.metalness = 0; m.envMapIntensity = 0.25; m.color.multiplyScalar(0.62);
  m.onBeforeCompile = sh => { sh.uniforms.tCrack = { value: crackTex() };
    sh.vertexShader = sh.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vRest; varying vec3 vRestN;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvRest = position; vRestN = normal;');
    sh.fragmentShader = sh.fragmentShader.replace('#include <common>', `#include <common>
      varying vec3 vRest; varying vec3 vRestN; uniform sampler2D tCrack;
      float hideH(vec3 p) { vec3 w = pow(abs(normalize(vRestN)), vec3(4.0)); w /= (w.x + w.y + w.z);
        // creases run round the limbs and body, so the net is drawn out sideways; a finer net sits inside the coarse one
        float a = texture2D(tCrack, p.yz * vec2(6.4, 2.6)).r * w.x + texture2D(tCrack, p.xz * 4.0).r * w.y + texture2D(tCrack, p.xy * vec2(2.6, 6.4)).r * w.z;
        float b = texture2D(tCrack, p.yz * vec2(1.5, 0.7) + 0.3).r * w.x + texture2D(tCrack, p.xz * 0.9 + 0.3).r * w.y + texture2D(tCrack, p.xy * vec2(0.7, 1.5) + 0.3).r * w.z;
        return a * 0.6 + b * 0.4; }`)
      .replace('#include <color_fragment>', '#include <color_fragment>\nfloat hH = hideH(vRest); diffuseColor.rgb *= mix(0.80, 1.03, hH);')
      .replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>
      { vec3 dpx = dFdx(-vViewPosition), dpy = dFdy(-vViewPosition); float hx = dFdx(hH), hy = dFdy(hH); vec3 r1 = cross(dpy, normal), r2 = cross(normal, dpx); float det = dot(dpx, r1);
        vec3 g = sign(det) * (hx * r1 + hy * r2) * 0.008; normal = normalize(abs(det) * normal - g); }`); };
  m.customProgramCacheKey = () => 'hide2'; m.needsUpdate = true;
}
export class Elephant {
  constructor({ scale = 1 } = {}) {
    this.group = new THREE.Group(); this.model = SkeletonUtils.clone(asset('elephant')); this.group.add(this.model); this.model.scale.setScalar(scale); this.scale = scale; this.model.traverse(o => { if (o.isMesh) { o.frustumCulled = false; if (/^Elephant(_Ears)?$/.test(o.name)) hidePatch(o.material); } });
    this.rig = new Rig(this.model); this.rig.rate = 3; this.pos = this.group.position; this.yaw = 0; this.speed = 0; this.phase = Math.random() * 6; this.t = Math.random() * 9; this.off = Math.random(); this.walkTo = null; this.rear = 0; this.fall = 0; this.rearK = 0; this.fallK = 0; this.swing = 0; this.swingK = 0; this.side = 1;
  }
  face(x, z) { this.yaw = Math.atan2(x - this.pos.x, z - this.pos.z); }
  update(dt, cam) {
    this.t += dt; const g = this.group, a = this.rig.add, ez = t => t * t * (3 - 2 * t);
    this.rearK += (this.rear - this.rearK) * Math.min(1, dt * 3.4); this.fallK = Math.min(1, Math.max(0, this.fallK + (this.fall ? dt / 1.5 : -dt))); this.swingK += (this.swing - this.swingK) * Math.min(1, dt * 5);
    if (this.walkTo && !this.fall) { const dx = this.walkTo.x - this.pos.x, dz = this.walkTo.z - this.pos.z, d = Math.hypot(dx, dz), sp = this.walkTo.speed || 1.6;
      if (d < 0.4) { const done = this.walkTo.done; this.walkTo = null; this.speed = 0; done?.(); } else { this.yaw = Math.atan2(dx, dz); const st = Math.min(d, sp * dt); this.pos.x += dx / d * st; this.pos.z += dz / d * st; this.speed = sp; if (this.ground) this.pos.y = this.ground(this.pos.x, this.pos.z); } } else if (!this.walkTo) this.speed = 0;
    let dy = this.yaw - g.rotation.y; dy = Math.atan2(Math.sin(dy), Math.cos(dy)); g.rotation.y += dy * Math.min(1, dt * 1.6);
    if (cam) { const d2 = g.position.distanceToSquared(cam); lodShadow(this, d2 < 60 * 60); if (d2 > 220 * 220) return; }
    const s = this.fall ? 0 : this.speed, k = Math.min(1, s / 5), f = ez(this.fallK), r = this.rearK;
    if (s > 0.1) { this.phase += dt * (1.5 + s * 0.75) / this.scale; const amp = 13 + 13 * k;
      const leg = (nm, o) => { const p = this.phase + o, sn = Math.sin(p), lift = Math.max(0, Math.cos(p)); a['b_' + nm.replace('*', 'thigh')] = [sn * amp, 0, 0]; a['b_' + nm.replace('*', 'knee')] = [(nm[0] === 'f' ? 1 : -1) * lift * amp * 1.5, 0, 0]; a['b_' + nm.replace('*', 'foot')] = [(nm[0] === 'f' ? -1 : 1) * lift * amp * 0.6, 0, 0]; };
      leg('h*L', 0); leg('f*L', -1.2); leg('h*R', Math.PI); leg('f*R', Math.PI - 1.2);
      this.model.position.y = Math.abs(Math.sin(this.phase)) * 0.04 * (1 + k); a.b_hip = [0, 0, Math.sin(this.phase) * 2.2]; a.b_chest = [0, 0, -Math.sin(this.phase - 1.2) * 2.2];
      const st = Math.floor((this.phase + 0.6) / (Math.PI / 2)); if (st !== this._st) { this._st = st; this.onStep?.(); }
    } else this.model.position.y = 0;
    // head, ears, trunk and tail never quite stop
    const w = this.t + this.off * 7, nod = Math.sin(this.phase * 2) * 2.5 * (s > 0.1 ? 1 : 0);
    a.b_neck = [nod - r * 16 + this.swingK * 10, Math.sin(w * 0.33) * 5 + this.swingK * this.side * 22, this.swingK * this.side * 10]; a.b_head = [Math.sin(w * 0.5) * 3 - r * 26 - this.swingK * 14, Math.sin(w * 0.27) * 4 + this.swingK * this.side * 16, 0];
    const flap = Math.max(0, Math.sin(w * 1.1)) ** 3 * 26 + k * 12 + r * 30; a.b_earL = [0, flap, 0]; a.b_earR = [0, -flap, 0];
    for (let i = 1; i <= 5; i++) a['b_trunk' + i] = [-r * (22 + i * 9) + Math.sin(w * 0.8 - i * 0.5) * (3 + i) + k * i * 3 - this.swingK * i * 7, Math.sin(w * 0.47 - i * 0.6) * (3 + i * 2.2) * (1 - r) + this.swingK * this.side * i * 5, 0];
    a.b_tail1 = [0, Math.sin(w * 1.9) * 16, 0]; a.b_tail2 = [0, Math.sin(w * 1.9 - 0.6) * 18, 0];
    if (r > 0.02 && !f) { a.b_fthighL = [-r * 48, 0, 0]; a.b_fthighR = [-r * 34, 0, 0]; a.b_fkneeL = [r * 70, 0, 0]; a.b_fkneeR = [r * 52, 0, 0]; a.b_hthighL = [r * 20, 0, 0]; a.b_hthighR = [r * 20, 0, 0]; a.b_hkneeL = [-r * 14, 0, 0]; a.b_hkneeR = [-r * 14, 0, 0]; }
    if (f) { const kn = ez(Math.min(1, this.fallK * 2.2)), ro = ez(Math.max(0, this.fallK * 1.7 - 0.7));   // the forehand buckles first, then the weight goes over
      a.b_fthighL = [-kn * 40, 0, 0]; a.b_fthighR = [-kn * 46, 0, 0]; a.b_fkneeL = [kn * 110, 0, 0]; a.b_fkneeR = [kn * 118, 0, 0]; a.b_hthighL = [-ro * 30, 0, 0]; a.b_hthighR = [-ro * 36, 0, 0]; a.b_hkneeL = [ro * 62, 0, 0]; a.b_hkneeR = [ro * 70, 0, 0];
      a.b_neck = [kn * 18, 0, ro * this.side * 14]; a.b_head = [kn * 14, 0, 0]; this.model.rotation.set(kn * 0.16 * (1 - ro), 0, this.side * ro * 1.32); this.model.position.y = -kn * 0.55 * this.scale + ro * 0.75 * this.scale;
      if (ro > 0.9 && !this._down) { this._down = true; this.onDown?.(); }
    } else { this.model.rotation.set(-r * 0.42, 0, 0); if (r > 0.02) this.model.position.y += r * 0.5 * this.scale; }
    this.rig.apply(dt);
  }
}

export class Chariot {
  constructor({ horses = 4, driver = null, canopy = true, far = false, emblem = null } = {}) {
    this.group = new THREE.Group(); this.model = asset(far ? 'chariot_far' : 'chariot').clone(true); this.group.add(this.model);
    this.wheels = []; this.model.traverse(o => { if (o.name === 'Wheel_L' || o.name === 'Wheel_R') this.wheels.push(o); if (o.name === 'Chariot_Banner') this.banner = o; if (/^Chariot_(Staff|StaffMetal)$/.test(o.name)) (this.staff ||= []).push(o); if (!canopy && /^Chariot_(Canopy|Posts|PostRings)/.test(o.name)) o.visible = false; });
    if (this.banner) { this.banner.visible = false; const f = this.banner = far ? pennant('plain', '#7a1c12', '#c9a04a', 1.7, 0.9) : emblem ? pennant(emblem[0], emblem[1], emblem[2], 2.5, 1.25, true) : pennant('kapi', '#c2410c', '#f0c463', 2.5, 1.25, true); f.position.set(-0.62, 4.26, -0.92); f.rotation.y = Math.PI / 2; this.model.add(f); (this.staff ||= []).push(f); f.userData.wave(0); }
    this.horses = []; const xs = horses === 4 ? [-1.32, -0.44, 0.44, 1.32] : horses ? [-0.5, 0.5] : [];   /* no team: a wrecked car */
    for (const x of xs) { const h = new Horse(); h.group.position.set(x, 0, 3.0); h.group.scale.setScalar(0.92); this.group.add(h.group); this.horses.push(h); }
    this.pos = this.group.position; this.yaw = 0; this.speed = 0; this.path = null; this.maxSpeed = 9; this.seats = { driver: new THREE.Vector3(0.27, 0.87, 0.36), rider: new THREE.Vector3(-0.24, 0.87, -0.42) }; this.t = 0; this.jolt = 0;
  }
  drive(points, { speed = 9, done = null } = {}) { this.path = points.map(p => new THREE.Vector3(p[0], 0, p[1])); this.maxSpeed = speed; this.done = done; }
  stop() { this.path = null; }
  // Thin the standard out as the camera closes on it, so it never stands as a bar across the riders.
  ghostStaff(cam) {
    if (!this.staff) return; const p = _sv.set(-0.62, 0, -0.92).applyMatrix4(this.group.matrixWorld), d = Math.hypot(cam.x - p.x, cam.z - p.z), c = this.group.position;
    // and it thins when it stands between the camera and the riders: seen from behind at any range it cut the frame in two
    const ax = p.x - cam.x, az = p.z - cam.z, bx = c.x - cam.x, bz = c.z - cam.z, db = Math.hypot(bx, bz), ang = Math.abs(Math.atan2(ax * bz - az * bx, ax * bx + az * bz));
    const k = Math.max(0, Math.min(1, (d - 4.6) / 1.4, d < db + 0.6 && db < 16 ? (ang - 0.05) / 0.16 : 1));
    if (k === this._sk) return; this._sk = k;
    for (const o of this.staff) { if (!o.userData.own) { o.material = o.material.clone(); o.material.alphaHash = true; o.userData.own = true; } o.material.opacity = k; o.visible = k > 0.02; o.castShadow = k > 0.5; }
  }
  seat(name, out = new THREE.Vector3()) { return out.copy(this.seats[name]).applyMatrix4(this.group.matrixWorld); }
  // dust thrown up behind the hooves and wheels when the car is moving fast
  kickDust(dt, ground) {
    const sc = this.group.parent; if (!sc) return;
    if (!this.dust) { const cv = document.createElement('canvas'); cv.width = cv.height = 64; const x = cv.getContext('2d'), gr = x.createRadialGradient(32, 32, 2, 32, 32, 32); gr.addColorStop(0, 'rgba(255,255,255,0.9)'); gr.addColorStop(0.5, 'rgba(255,255,255,0.35)'); gr.addColorStop(1, 'rgba(255,255,255,0)'); x.fillStyle = gr; x.fillRect(0, 0, 64, 64);
      const tex = new THREE.CanvasTexture(cv); this.dust = []; this.dustAt = 0; this.dustN = 0;
      for (let i = 0; i < 60; i++) { const p = new THREE.Sprite(new THREE.SpriteMaterial({ map: tex, color: 0xa88660, transparent: true, opacity: 0, depthWrite: false })); p.visible = false; p.userData.life = 0; this.dust.push(p); } }
    for (const p of this.dust) { if (p.parent !== sc) sc.add(p); if (p.userData.life <= 0) { p.visible = false; continue; } p.userData.life -= dt; const k = 1 - p.userData.life / 1.6; p.position.y += dt * 0.5; const s = 0.9 + k * 3.4; p.scale.set(s, s, s); p.material.opacity = 0.62 * Math.sin(Math.min(1, k * 4) * Math.PI / 2) * (1 - k); }
    this.dustAt -= dt; if (this.speed < 3.5 || this.dustAt > 0) return; this.dustAt = 0.04;
    const p = this.dust[this.dustN++ % this.dust.length], side = (this.dustN % 3) - 1, back = this.dustN % 2 ? -0.3 : 2.6 + (this.dustN % 5) * 0.5, sn = Math.sin(this.yaw), cs = Math.cos(this.yaw);
    const x = this.pos.x + sn * back + cs * side * 0.9, z = this.pos.z + cs * back - sn * side * 0.9; p.position.set(x, ground(x, z) + 0.25, z); p.userData.life = 1.6; p.visible = true;
  }
  update(dt, ground, cam) {
    this.kickDust(dt, ground);
    this.t += dt; let target = 0;
    if (this.path?.length) {
      const p = this.path[0], dx = p.x - this.pos.x, dz = p.z - this.pos.z, d = Math.hypot(dx, dz), last = this.path.length === 1;
      const want = Math.atan2(dx, dz); let dy = want - this.yaw; dy = Math.atan2(Math.sin(dy), Math.cos(dy));
      const turn = Math.min(1, Math.abs(dy) / 0.9); target = this.maxSpeed * (1 - 0.65 * turn); if (last) target = Math.min(target, Math.max(1.2, d * 0.8));
      this.yaw += Math.sign(dy) * Math.min(Math.abs(dy), dt * (0.5 + this.speed * 0.11)); this.roll = (this.roll || 0) + (-Math.sign(dy) * turn * 0.05 * Math.min(1, this.speed / 5) - (this.roll || 0)) * dt * 3;
      const past = last && d < 4 && d > (this._ld ?? 1e9) + 1e-4; this._ld = last ? d : 1e9;   // the car has gone by the last mark: stop there, never circle back for it
      if (d < (last ? 0.8 : 5) || past) { this._ld = 1e9; this.path.shift(); if (!this.path.length) { const f = this.done; this.done = null; this.path = null; f?.(); } }
    } else this.roll = (this.roll || 0) * (1 - Math.min(1, dt * 3));
    this.speed += (target - this.speed) * Math.min(1, dt * (target > this.speed ? 0.9 : 1.8)); if (this.speed < 0.03) this.speed = 0;
    this.pos.x += Math.sin(this.yaw) * this.speed * dt; this.pos.z += Math.cos(this.yaw) * this.speed * dt;
    const y0 = ground(this.pos.x, this.pos.z), yf = ground(this.pos.x + Math.sin(this.yaw) * 3, this.pos.z + Math.cos(this.yaw) * 3);
    this.pos.y = y0; this.jolt *= (1 - Math.min(1, dt * 5)); const rough = this.speed > 1 ? (Math.sin(this.t * 23) * 0.006 + Math.sin(this.t * 37) * 0.004) * Math.min(1, this.speed / 6) : 0;
    this.group.rotation.set(-Math.atan2(yf - y0, 3) + rough + this.jolt * 0.05, this.yaw, (this.roll || 0) + rough * 0.7, 'YXZ');
    for (const w of this.wheels) w.rotation.x += this.speed * dt / 0.72;
    for (const h of this.horses) { h.speed = this.speed; h.update(dt, cam); }
    if (this.banner && this.model.visible) { this.banner.rotation.y = Math.PI / 2 + Math.sin(this.t * 0.7) * 0.22 * Math.max(0, 1 - this.speed * 0.2); this.banner.userData.wave(this.t, 1 + Math.min(1.2, this.speed * 0.12)); }
  }
}

// A standard: pole and cloth with a simple painted emblem. The emblem is how Arjuna finds people at distance.
const EMBLEMS = {
  palm(c) { c.fillRect(120, 70, 16, 150); for (let i = 0; i < 7; i++) { c.save(); c.translate(128, 78); c.rotate((-1.25 + i * 0.42)); c.beginPath(); c.ellipse(0, -42, 9, 46, 0, 0, 7); c.fill(); c.restore(); } },
  altar(c) { c.fillRect(70, 170, 116, 26); c.fillRect(86, 146, 84, 24); c.beginPath(); c.ellipse(128, 104, 30, 36, 0, 0, 7); c.fill(); c.fillRect(116, 54, 24, 20); c.lineWidth = 7; c.beginPath(); c.arc(128, 128, 96, -0.9, 0.9); c.stroke(); },
  bull(c) { c.beginPath(); c.ellipse(128, 150, 62, 44, 0, 0, 7); c.fill(); c.lineWidth = 14; c.beginPath(); c.arc(128, 96, 56, Math.PI * 1.05, Math.PI * 1.95); c.stroke(); },
  furrow(c) { c.lineWidth = 12; for (let i = 0; i < 4; i++) { c.beginPath(); c.moveTo(50, 80 + i * 32); c.quadraticCurveTo(128, 60 + i * 32, 206, 92 + i * 32); c.stroke(); } },
  lion(c) { c.beginPath(); for (let i = 0; i < 12; i++) { const a = i / 12 * 6.283; c.lineTo(128 + Math.cos(a) * 76, 128 + Math.sin(a) * 76); c.lineTo(128 + Math.cos(a + 0.26) * 52, 128 + Math.sin(a + 0.26) * 52); } c.fill(); },
  moon(c) { c.beginPath(); c.arc(128, 128, 64, 0, 7); c.fill(); c.globalCompositeOperation = 'destination-out'; c.beginPath(); c.arc(156, 110, 56, 0, 7); c.fill(); c.globalCompositeOperation = 'source-over'; c.beginPath(); c.arc(84, 190, 14, 0, 7); c.arc(172, 190, 14, 0, 7); c.fill(); },
  horse(c) { c.beginPath(); c.ellipse(128, 140, 70, 34, 0, 0, 7); c.fill(); c.fillRect(170, 70, 22, 70); c.fillRect(72, 160, 14, 60); c.fillRect(170, 160, 14, 60); },
  // Hanuman in profile, striding with the mace on his shoulder: Arjuna's kapi-dhvaja.
  kapi(c) {
    c.lineCap = c.lineJoin = 'round'; const L = (w, ...p) => { c.lineWidth = w; c.beginPath(); c.moveTo(p[0], p[1]); for (let i = 2; i < p.length; i += 2) c.lineTo(p[i], p[i + 1]); c.stroke(); };
    c.beginPath(); c.ellipse(124, 132, 27, 40, 0.18, 0, 7); c.fill();                                             // chest
    c.beginPath(); c.arc(140, 78, 21, 0, 7); c.fill(); c.beginPath(); c.ellipse(158, 86, 13, 10, 0.2, 0, 7); c.fill();   // head and muzzle
    c.beginPath(); c.moveTo(124, 62); c.lineTo(140, 36); c.lineTo(156, 62); c.fill();                             // crown
    L(17, 116, 160, 96, 196, 78, 226); L(17, 132, 164, 158, 194, 150, 228); L(12, 78, 228, 100, 228); L(12, 150, 228, 174, 228);   // legs and feet
    L(13, 142, 112, 176, 122, 190, 96);                                                                           // arm to the mace
    L(8, 190, 110, 196, 52); c.beginPath(); c.ellipse(197, 44, 17, 20, 0, 0, 7); c.fill();                        // mace
    L(12, 110, 118, 84, 140, 90, 160);                                                                            // back arm
    c.lineWidth = 9; c.beginPath(); c.moveTo(104, 162); c.bezierCurveTo(46, 176, 30, 110, 54, 70); c.bezierCurveTo(66, 48, 92, 56, 84, 76); c.stroke();   // tail
  },
  // Karna's elephant-girth: a knotted rope in a loop.
  girth(c) { c.lineWidth = 16; c.beginPath(); c.ellipse(128, 128, 78, 50, 0, 0, 7); c.stroke(); for (let i = 0; i < 10; i++) { const a = i / 10 * 6.283; c.beginPath(); c.arc(128 + Math.cos(a) * 78, 128 + Math.sin(a) * 50, 13, 0, 7); c.fill(); } c.fillRect(120, 178, 16, 46); },
  plain() {},
};
// A dhvaja: a long swallow-tailed pennant of dyed cloth, bordered and painted, flown from the hoist. Returns the mesh; mesh.userData.wave(t) moves the cloth.
export function pennant(emblem, cloth = '#8a1f14', ink = '#e8c468', w = 2.6, h = 1.5, lit = false) {
  const mend = /_mend$/.test(emblem); emblem = emblem.replace(/_mend$/, '');
  const cv = document.createElement('canvas'); cv.width = 512; cv.height = 256; const c = cv.getContext('2d'); c.fillStyle = cloth; c.fillRect(0, 0, 512, 256);
  for (let y = 0; y < 256; y += 3) { c.fillStyle = `rgba(0,0,0,${0.05 + 0.05 * Math.sin(y * 1.7)})`; c.fillRect(0, y, 512, 1); }                    // weave
  for (let x = 0; x < 512; x += 4) { c.fillStyle = `rgba(255,240,200,${0.03 + 0.03 * Math.sin(x * 0.9)})`; c.fillRect(x, 0, 1, 256); }
  const g = c.createLinearGradient(0, 0, 512, 0); g.addColorStop(0, 'rgba(0,0,0,0)'); g.addColorStop(1, 'rgba(0,0,0,.28)'); c.fillStyle = g; c.fillRect(0, 0, 512, 256);   // sun-faded toward the fly
  c.fillStyle = ink; c.fillRect(0, 0, 512, 20); c.fillRect(0, 236, 512, 20); c.fillRect(0, 0, 16, 256);                                             // woven border
  c.fillStyle = cloth; for (let x = 12; x < 512; x += 22) { c.beginPath(); c.arc(x, 10, 4.5, 0, 7); c.arc(x, 246, 4.5, 0, 7); c.fill(); }
  c.fillStyle = c.strokeStyle = ink; c.lineWidth = 4; c.beginPath(); c.arc(150, 128, 98, 0, 7); c.stroke(); c.lineWidth = 2; c.beginPath(); c.arc(150, 128, 90, 0, 7); c.stroke();
  c.save(); c.translate(150 - 128 * 0.7, 128 - 128 * 0.7); c.scale(0.7, 0.7); EMBLEMS[emblem](c); c.restore();
  // a tear sewn shut in dark red thread, low on the fly: a patch shaped like a crooked leaf, with the stitches showing
  if (mend) { c.save(); c.translate(400, 196); c.rotate(-0.35); c.fillStyle = '#6a1210'; c.beginPath(); c.moveTo(-46, 4); c.quadraticCurveTo(-14, -30, 40, -10); c.quadraticCurveTo(52, 6, 30, 16); c.quadraticCurveTo(-8, 26, -46, 4); c.fill(); c.strokeStyle = '#2a0808'; c.lineWidth = 2.5; c.setLineDash([5, 5]); c.stroke(); c.setLineDash([]); c.beginPath(); c.moveTo(-40, 4); c.quadraticCurveTo(-4, -6, 36, -4); c.stroke(); c.restore(); }
  c.fillStyle = c.strokeStyle = ink; for (let i = 0; i < 3; i++) { c.lineWidth = 5; c.beginPath(); c.moveTo(280 + i * 70, 128); c.quadraticCurveTo(300 + i * 70, 100, 330 + i * 70, 128); c.quadraticCurveTo(300 + i * 70, 156, 280 + i * 70, 128); c.stroke(); }   // leaf sprigs along the fly
  const tex = new THREE.CanvasTexture(cv); tex.colorSpace = THREE.SRGBColorSpace; tex.anisotropy = 4;
  const geo = new THREE.PlaneGeometry(w, h, 18, 6); geo.translate(w / 2, 0, 0); const p = geo.attributes.position;
  for (let i = 0; i < p.count; i++) { const u = p.getX(i) / w, v = p.getY(i) / h; p.setXYZ(i, p.getX(i) - w * 0.34 * u * u * (1 - 2 * Math.abs(v)), p.getY(i) * (1 - 0.32 * u), 0); }
  const m = new THREE.Mesh(geo, new THREE.MeshStandardMaterial({ map: tex, side: THREE.DoubleSide, roughness: 0.92 })); m.castShadow = true;
  const base = p.array.slice(), ph = Math.random() * 6;
  m.userData.wave = (t, wind = 1) => { for (let i = 0; i < p.count; i++) { const x = base[i * 3], y = base[i * 3 + 1], u = x / w;
    p.setZ(i, (Math.sin(x * 2.3 - t * 3.4 * wind + ph) * 0.17 + Math.sin(x * 5.2 - t * 5.6 * wind + ph) * 0.05 + Math.sin(y * 4 + x * 3 - t * 4.3) * 0.035) * u * (0.6 + 0.4 * wind));
    p.setY(i, y - 0.16 * u * u * h * (1.6 - Math.min(1.4, wind)) + Math.sin(x * 2.3 - t * 3.4 * wind + ph + 1.2) * 0.03 * u); } p.needsUpdate = true; if (lit) geo.computeVertexNormals(); };
  return m;
}
export function standard(emblem, cloth = '#8a1f14', ink = '#e8c468', height = 6.5, size = 2.2) {
  const g = new THREE.Group(), pole = new THREE.Mesh(new THREE.CylinderGeometry(0.036, 0.05, height, 8), new THREE.MeshStandardMaterial({ color: 0x5a3c22, roughness: 0.75 })); pole.position.y = height / 2; pole.castShadow = true; g.add(pole);
  const flag = pennant(emblem, cloth, ink, size * 1.45, size * 0.8); flag.position.y = height - size * 0.45; g.add(flag);
  // a turned bronze finial: collar, bulb and a short leaf point
  const top = new THREE.Mesh(new THREE.LatheGeometry([[0.05, 0], [0.062, 0.02], [0.05, 0.05], [0.04, 0.07], [0.075, 0.13], [0.07, 0.17], [0.034, 0.22], [0.04, 0.25], [0.022, 0.33], [0, 0.42]].map(v => new THREE.Vector2(v[0], v[1])), 16), new THREE.MeshStandardMaterial({ color: 0x8a5f22, metalness: 1, roughness: 0.48, envMapIntensity: 0.55 })); top.position.y = height; top.castShadow = true; g.add(top);
  g.userData.wave = flag.userData.wave;
  return g;
}

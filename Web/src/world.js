import * as THREE from 'three';
import { earth, canvasCloth, wood, bark, grassCard, leafCard } from './textures.js';
function tuftGeo() { const a = new THREE.PlaneGeometry(0.62, 0.5); a.translate(0, 0.25, 0); const b = a.clone(); b.rotateY(Math.PI / 2); const p = [...a.attributes.position.array, ...b.attributes.position.array], u = [...a.attributes.uv.array, ...b.attributes.uv.array], n = new Array(24).fill(0).map((_, i) => i % 3 === 1 ? 1 : 0), g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(p, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(u, 2)); g.setAttribute('normal', new THREE.Float32BufferAttribute(n, 3)); g.setIndex([0, 2, 1, 2, 3, 1, 4, 6, 5, 6, 7, 5]); return g; }
import { mergeGeometries, mergeVertices } from 'three/addons/utils/BufferGeometryUtils.js';
import { standard, asset, Chariot } from './actors.js';

// ---- Places (x: Arjuna's right is +x when he faces the Kuru line; the Pandava camp is at +z, the Kuru line at -z) ----
export const P = {
  start: [2, 286], ila: [9, 262], yard: [-13, 232], chariot: [3, 196], gate: [0, 170],
  bhima: [-46, 118], king: [38, 124], between: [0, 4],
  bhishma: [0, -96], drona: [34, -100], kripa: [-36, -102], shalya: [70, -104],
  left: [-128, 70], channelTop: [-168, 96], vasu: [-200, 14], cart: [-150, 104], trees: [-176, 132], rejoin: [-134, 92],
};
const sm = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
export const channelX = z => -176 - 22 * sm(90, 20, z) + 5 * Math.sin(z * 0.09);
export function ground(x, z) {
  let h = Math.sin(x * 0.021 + 1.3) * Math.cos(z * 0.017) * 0.7 + Math.sin(x * 0.07 + z * 0.05) * 0.16 + Math.sin(z * 0.11 - x * 0.03) * 0.09;
  h -= 1.6 * sm(-90, -150, x) * sm(190, 130, z);                                   // the low ground on the left
  const m = sm(118, 100, z) * sm(-4, 10, z), d = Math.abs(x - channelX(z)); h -= 2.3 * m * sm(6.5, 2.0, d);   // the dry channel
  const c = Math.hypot(x, z - 240); h *= sm(40, 90, c) * 0.85 + 0.15;                // the camp is trampled flat
  return h;
}
const rnd = (s => () => (s = (s * 16807) % 2147483647) / 2147483647)(7);
// fold a static prop's children that share a material into one mesh each (one draw call instead of many)
function bake(g) { const by = new Map(); for (const o of [...g.children]) { if (!o.isMesh || o.children.length) continue; const k = o.material.uuid + (o.castShadow ? 'c' : '') + (o.receiveShadow ? 'r' : ''); (by.get(k) || by.set(k, []).get(k)).push(o); }
  for (const l of by.values()) { if (l.length < 2) continue; const gs = l.map(o => { o.updateMatrix(); let x = o.geometry.clone().applyMatrix4(o.matrix); if (x.index) x = x.toNonIndexed(); for (const k of Object.keys(x.attributes)) if (!['position', 'normal', 'uv'].includes(k)) x.deleteAttribute(k); return x; }); if (!gs.every(x => !!x.attributes.uv === !!gs[0].attributes.uv)) continue;
    const m = new THREE.Mesh(mergeGeometries(gs), l[0].material); m.castShadow = l[0].castShadow; m.receiveShadow = l[0].receiveShadow; for (const o of l) g.remove(o); g.add(m); } return g; }
const M = (c, r = 0.9, m = 0) => new THREE.MeshStandardMaterial({ color: c, roughness: r, metalness: m });

export const SKIES = {
  dawn: { cl: 0.25, band: 0.3, top: 0x5a88b4, hor: 0xf6c66e, sun: 0xffc088, sunI: 2.6, amb: 0xc8b07a, ambI: 3.4, env: 0.12, fog: 0xdcc08c, dens: 0.0026, dir: [0.75, 0.22, 0.45], exp: 1.0 },
  morning: { cl: 0.6, band: 0.4, top: 0x4c92cc, hor: 0xf2e2b6, sun: 0xffe0b0, sunI: 3.7, amb: 0xc2bca8, ambI: 1.15, fog: 0xe6d2b0, dens: 0.0030, dir: [0.6, 0.5, 0.4], exp: 1.0 },
  battle: { cl: 0.58, top: 0x2f6fc4, hor: 0xbcc6d2, sun: 0xffe2b4, sunI: 4.4, amb: 0x8ea2c6, ambI: 0.85, fog: 0xb9b6ac, dens: 0.0030, dir: [0.55, 0.50, 0.42], exp: 0.84 },
  dusk: { cl: 0.5, band: 0.38, top: 0x4e6e98, hor: 0xf4b25c, sun: 0xffa868, sunI: 3.5, amb: 0xb09a78, ambI: 1.4, fog: 0xd0a06a, dens: 0.0030, dir: [-0.8, 0.16, 0.3], exp: 1.05 },
  other: { cl: 0.9, top: 0x2c2450, hor: 0xb4583e, sun: 0xff8458, sunI: 2.5, amb: 0x8a6aa0, ambI: 1.3, fog: 0x6c4852, dens: 0.015, dir: [-0.9, 0.09, 0.2], exp: 0.9 },
  maya: { cl: 0.55, top: 0x12060c, hor: 0x5a1410, sun: 0xd0503a, sunI: 1.6, amb: 0x6a3238, ambI: 2.0, env: 0.08, fog: 0x1c0a0c, dens: 0.016, dir: [0.35, 0.7, 0.3], exp: 0.95 },
  night: { cl: 0.25, top: 0x070c18, hor: 0x16223a, sun: 0x9ab4e4, sunI: 1.5, amb: 0x4a5e8c, ambI: 2.4, env: 0.08, fog: 0x0a101c, dens: 0.014, dir: [0.35, 0.7, 0.3], exp: 0.95 },
  memory: { cl: 0.0, top: 0xd9c9a0, hor: 0xffe9bc, sun: 0xfff0c8, sunI: 3.0, amb: 0xd8c8a8, ambI: 1.2, fog: 0xffe6b4, dens: 0.016, dir: [0.4, 0.6, 0.5], exp: 1.1 },
  vast: { cl: 0.0, top: 0xfff6dc, hor: 0xffffff, sun: 0xffffff, sunI: 4.0, amb: 0xffffff, ambI: 2.0, fog: 0xfffbea, dens: 0.05, dir: [0, 1, 0.1], exp: 1.3 },
};

export class World {
  constructor(scene, renderer, settings) {
    this.scene = scene; this.renderer = renderer; this.s = settings; this.t = 0; this.flags = []; this.fires = []; this.sky = { ...SKIES.dawn }; this.skyFrom = null; this.colliders = [];
    // sky dome
    this.skyMat = new THREE.ShaderMaterial({ side: THREE.BackSide, depthWrite: false, fog: false, uniforms: { top: { value: new THREE.Color() }, hor: { value: new THREE.Color() }, sunC: { value: new THREE.Color() }, sunD: { value: new THREE.Vector3() }, cl: { value: 0 }, t: { value: 0 }, band: { value: 0.55 } },
      vertexShader: 'varying vec3 d; void main(){ d = normalize(position); gl_Position = projectionMatrix * modelViewMatrix * vec4(position,1.0); }',
      fragmentShader: `varying vec3 d; uniform vec3 top, hor, sunC, sunD; uniform float cl, t, band;
        float h(vec2 p){ return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
        float n2(vec2 p){ vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(h(i), h(i + vec2(1, 0)), f.x), mix(h(i + vec2(0, 1)), h(i + vec2(1, 1)), f.x), f.y); }
        float fbm(vec2 p){ float a = 0.5, v = 0.0; for (int i = 0; i < 5; i++) { v += a * n2(p); p = mat2(1.6, 1.2, -1.2, 1.6) * p; a *= 0.5; } return v; }
        void main(){ vec3 n = normalize(d); vec3 sd = normalize(sunD); float hh = clamp(n.y, 0.0, 1.0); vec3 c = mix(hor, top, pow(hh, band)); float s = max(dot(n, sd), 0.0);
          c += sunC * (pow(s, 12.0) * 0.28 + pow(s, 3.0) * 0.05);
          // high streaked cloud, thicker toward the horizon, lit warm on the side facing the sun
          vec2 q = n.xz / (n.y + 0.16) * vec2(0.55, 1.1) + vec2(t * 0.004, 0.0); float f = fbm(q * 1.3 + fbm(q * 0.6) * 0.8); float dens = smoothstep(1.0 - cl * 0.62, 1.0 - cl * 0.62 + 0.34, f) * smoothstep(0.0, 0.22, n.y);
          vec3 lit = mix(mix(hor, vec3(1.0), 0.45), sunC * 1.25, pow(s, 2.0) * 0.8 + 0.15); vec3 shade = mix(top, hor, 0.55) * 0.82; float edge = smoothstep(0.0, 0.5, f - (1.0 - cl * 0.62));
          c = mix(c, mix(lit, shade, edge * 0.75), dens * 0.85);
          c += sunC * pow(s, 300.0) * 1.6 * (1.0 - dens * 0.7);
          // two ranges of low hills far off, lost in haze
          float az = atan(n.x, n.z); float r1 = 0.012 + 0.030 * fbm(vec2(az * 3.0, 1.7)) * (0.6 + 0.4 * sin(az * 2.0 + 1.0)); float r2 = 0.006 + 0.022 * fbm(vec2(az * 5.0 + 9.0, 4.2));
          vec3 hz = mix(hor, top, 0.35); c = mix(c, mix(hor, hz * 0.78, 0.5), smoothstep(r1 + 0.002, r1 - 0.001, n.y) * 0.75 * step(cl, 0.99) * step(0.01, cl)); c = mix(c, mix(hor, hz * 0.6, 0.6), smoothstep(r2 + 0.0015, r2 - 0.001, n.y) * 0.8 * step(0.01, cl));
          c = mix(c, hor, smoothstep(0.004, -0.02, n.y)); gl_FragColor = vec4(c, 1.0); }` });
    this.dome = new THREE.Mesh(new THREE.SphereGeometry(2500, 32, 16), this.skyMat); this.dome.renderOrder = -10; scene.add(this.dome);
    this.sun = new THREE.DirectionalLight(0xffffff, 2); this.sun.castShadow = true; const sh = this.sun.shadow; sh.mapSize.set(settings.quality === 'high' ? 4096 : 2048, settings.quality === 'high' ? 4096 : 2048);
    sh.camera.left = sh.camera.bottom = -34; sh.camera.right = sh.camera.top = 34; sh.camera.near = 1; sh.camera.far = 260; sh.bias = -0.0004; sh.normalBias = 0.04;
    scene.add(this.sun, this.sun.target); this.hemi = new THREE.HemisphereLight(0xffffff, 0xa38866, 1); scene.add(this.hemi);
    scene.fog = new THREE.FogExp2(0xffffff, 0.005);
    this.buildGround(); this.buildCamp(); this.buildField(); this.buildLeft(); this.buildKuruCamp(); this.mergeStatic(); this.buildDust(); this.applySky(this.sky);
  }
  buildGround() {
    const N = 300, S = 1500, g = new THREE.PlaneGeometry(S, S, N, N); g.rotateX(-Math.PI / 2); const p = g.attributes.position, col = new Float32Array(p.count * 3), c = new THREE.Color();
    for (let i = 0; i < p.count; i++) {
      const x = p.getX(i), z = p.getZ(i) + 60; p.setZ(i, z); p.setY(i, ground(x, z));
      const n = Math.sin(x * 0.13) * Math.sin(z * 0.11) * 0.5 + Math.sin(x * 0.031 + z * 0.047) * 0.5, camp = sm(85, 40, Math.hypot(x, z - 240));
      const grass = sm(0.25, 0.8, n) * (1 - camp) * sm(60, 140, Math.abs(z - 10)); const ch = sm(120, 100, z) * sm(-6, 8, z) * sm(5, 1.5, Math.abs(x - channelX(z)));
      const n2 = Math.sin(x * 0.37 + z * 0.21) * Math.sin(z * 0.29 - x * 0.17), rut = sm(0.6, 0.95, Math.sin(z * 0.9 + Math.sin(x * 0.05) * 3)) * sm(100, 60, Math.abs(z - 10)) * 0.5; const tr = sm(0.1, 0.7, Math.sin(x * 0.071 + 1.3) * Math.sin(z * 0.083 + x * 0.019) + n2 * 0.4) * sm(120, 50, Math.abs(z - 10)) * 0.16; c.setRGB(0.53 + n * 0.10 + n2 * 0.05 - rut * 0.08 - tr, 0.385 + n * 0.075 + n2 * 0.04 - rut * 0.065 - tr * 0.85, 0.245 + n * 0.05 + n2 * 0.025 - rut * 0.05 - tr * 0.65); c.lerp(new THREE.Color(0.46, 0.42, 0.24), grass * 0.7); c.lerp(new THREE.Color(0.45, 0.34, 0.24), camp * 0.6); c.lerp(new THREE.Color(0.74, 0.66, 0.52), ch);
      col[i * 3] = c.r; col[i * 3 + 1] = c.g; col[i * 3 + 2] = c.b;
    }
    g.setAttribute('color', new THREE.BufferAttribute(col, 3)); g.computeVertexNormals();
    const e = earth(S / 3.2); this.woodTex = wood(); this.clothTex = canvasCloth();
    const gm = new THREE.MeshStandardMaterial({ map: e.map, normalMap: e.normalMap, normalScale: new THREE.Vector2(1.4, 1.4), vertexColors: true, roughness: 0.96, metalness: 0 });
    // break up the tiling: the same texture sampled again at two rotated, larger scales and blended by distance
    gm.onBeforeCompile = sh => { sh.fragmentShader = sh.fragmentShader.replace('#include <map_fragment>', `
      vec2 uvA = vMapUv; vec2 uvB = mat2(0.80, -0.60, 0.60, 0.80) * vMapUv * 0.173 + 0.37; vec2 uvC = mat2(0.28, 0.96, -0.96, 0.28) * vMapUv * 0.031 + 0.11;
      float gd = clamp(vViewPosition.z / 60.0, 0.0, 1.0);
      vec3 ta = texture2D(map, uvA).rgb, tb = texture2D(map, uvB).rgb, tc = texture2D(map, uvC).rgb;
      vec3 near = ta * (0.55 + 0.9 * tb.g); vec3 far = mix(tb, vec3(dot(tb, vec3(0.333))), 0.3) * 1.05;
      diffuseColor.rgb *= mix(near, far, gd) * (0.62 + 0.62 * tc.g) * 1.25;`); };
    const m = new THREE.Mesh(g, gm); m.receiveShadow = true; this.scene.add(m);
    // scattered stones and dry tufts
    let stoneGeo = new THREE.IcosahedronGeometry(0.22, 1); stoneGeo.deleteAttribute('uv'); stoneGeo.deleteAttribute('normal'); stoneGeo = mergeVertices(stoneGeo, 1e-4); { // a weathered field stone: a lumpy rounded form, not a faceted solid
      const p = stoneGeo.attributes.position, v = new THREE.Vector3(); for (let i = 0; i < p.count; i++) { v.fromBufferAttribute(p, i); const n = v.clone().normalize(), k = 1 + 0.22 * Math.sin(n.x * 3.1 + 1.3) * Math.sin(n.y * 2.7 + 0.4) + 0.14 * Math.sin(n.z * 5.3 + n.x * 4.1) + 0.06 * Math.sin(n.y * 11 + n.z * 9); v.copy(n).multiplyScalar(0.22 * k); p.setXYZ(i, v.x, v.y, v.z); } stoneGeo.computeVertexNormals(); }
    const stone = new THREE.InstancedMesh(stoneGeo, M(0x6f5f4c, 1), 2600), tuft = new THREE.InstancedMesh(tuftGeo(), new THREE.MeshStandardMaterial({ ...grassCard(), alphaTest: 0.3, side: THREE.DoubleSide, roughness: 1, color: 0x9a8c6c }), 44000), o = new THREE.Object3D();
    for (let i = 0; i < 2600; i++) { const x = rnd() * 600 - 320, z = rnd() * 520 - 180, big = rnd() < 0.04 ? 1.5 : 1; o.position.set(x, ground(x, z) - 0.02 * big, z); o.scale.set((0.4 + rnd() * 1.6) * big, (0.35 + rnd() * 0.4) * big, (0.4 + rnd() * 1.6) * big); o.rotation.set(rnd() * 3, rnd() * 3, 0); if (Math.abs(x - 26) < 5 && Math.abs(z - 236) < 3) o.scale.setScalar(0.001);   // nothing lies under the Day 5 bench
      o.updateMatrix(); stone.setMatrixAt(i, o.matrix); }
    // dry grass grows in clumps, thinner where the camp and the armies have trodden it
    for (let i = 0; i < 44000;) { const cx = rnd() * 600 - 320, cz = rnd() * 520 - 180, camp = Math.hypot(cx, cz - 244) < 70, n = camp ? 4 : 14 + Math.floor(rnd() * 44), sp = 1.5 + rnd() * 5, k = 0.7 + rnd() * 0.9;
      for (let j = 0; j < n && i < 44000; j++, i++) { const a = rnd() * 6.283, r = Math.sqrt(rnd()) * sp, x = cx + Math.cos(a) * r, z = cz + Math.sin(a) * r, f = 1 - r / sp * 0.5; o.scale.set(k * f * (0.7 + rnd() * 0.9), k * f * (0.6 + rnd() * 1.5), k * f * (0.7 + rnd() * 0.9)); o.position.set(x, ground(x, z), z); o.rotation.set(0, rnd() * 6, 0); o.updateMatrix(); tuft.setMatrixAt(i, o.matrix); } }
    stone.receiveShadow = true; this.scene.add(stone);
    // short straw stubble lies in broad drifts over the plain, so the earth between the clumps is not bare
    { const N = 150000, stub = new THREE.InstancedMesh(tuftGeo(), new THREE.MeshStandardMaterial({ ...grassCard(), alphaTest: 0.3, side: THREE.DoubleSide, roughness: 1, color: 0xb0a484 }), N); let i = 0;
      for (let q = 0; q < N * 6 && i < N; q++) { const x = rnd() * 520 - 280, z = rnd() * 440 - 160; { const cd = Math.hypot(x, z - 244); if (cd < 30 || (cd < 80 && rnd() > (cd - 30) / 50 * 0.8)) continue; }   // trodden bare in the heart of the camp, thinning in from its edge
        const dn = Math.sin(x * 0.043 + 1.7) * Math.sin(z * 0.051 + x * 0.013) + 0.5 * Math.sin(x * 0.19 + z * 0.11) * Math.sin(z * 0.23 - x * 0.07); if (dn < 0.05 + rnd() * 0.35) continue;
        o.position.set(x, ground(x, z) - 0.02, z); o.scale.set(1.1 + rnd() * 1.0, 0.3 + rnd() * 0.4, 1.1 + rnd() * 1.0); o.rotation.set(0, rnd() * 6, 0); o.updateMatrix(); stub.setMatrixAt(i++, o.matrix); }
      stub.count = i; stub.receiveShadow = true; stub.instanceMatrix.needsUpdate = true; stub.computeBoundingSphere(); this.scene.add(stub); }
    tuft.receiveShadow = true; tuft.instanceMatrix.needsUpdate = true; tuft.computeBoundingSphere(); this.scene.add(tuft);
    // thorn scrub: low clumps of leaf sprays, kept off the lines the chariot drives and where the ranks stand
    const sprays = []; for (let i = 0; i < 7; i++) { const c = new THREE.PlaneGeometry(1, 0.8); c.translate(0, 0.36, 0); c.rotateX((rnd() - 0.5) * 0.9); c.rotateY(i * 0.9 + rnd()); c.translate((rnd() - 0.5) * 0.5, 0, (rnd() - 0.5) * 0.5); const N = c.attributes.normal; for (let v = 0; v < 4; v++) N.setXYZ(v, 0, 1, 0); sprays.push(c); }
    const bush = new THREE.InstancedMesh(mergeGeometries(sprays), new THREE.MeshStandardMaterial({ map: leafCard(), alphaTest: 0.4, side: THREE.DoubleSide, roughness: 0.95, color: 0xb0a070 }), 900);
    for (let i = 0; i < 900;) { const x = rnd() * 640 - 340, z = rnd() * 560 - 200; if (Math.abs(x) < 14 || Math.hypot(x, z - 244) < 62 || (z > 100 && z < 140 && x > -170 && x < 170) || (z < -96 && z > -140) || (x < -100 && x > -215 && z > 0 && z < 125)) continue;
      const k = 0.7 + rnd() * 1.5; o.position.set(x, ground(x, z) - 0.03, z); o.rotation.set(0, rnd() * 6, 0); o.scale.set(k * (0.8 + rnd() * 0.6), k * (0.7 + rnd() * 0.5), k * (0.8 + rnd() * 0.6)); o.updateMatrix(); bush.setMatrixAt(i++, o.matrix); }
    bush.castShadow = true; bush.receiveShadow = true; bush.computeBoundingSphere(); this.scene.add(bush);
    // small things underfoot: gravel everywhere, and spent arrows standing in the ground between the lines once the fighting has begun
    let sd = 90210; const r2 = () => { sd = (sd + 0x6D2B79F5) | 0; let t = Math.imul(sd ^ (sd >>> 15), 1 | sd); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
    const grit = new THREE.InstancedMesh(stoneGeo, M(0x7a6a56, 1), 16000);
    for (let i = 0; i < 16000;) { const cx = r2() * 600 - 320, cz = r2() * 520 - 180, n = 6 + Math.floor(r2() * 30), sp = 0.6 + r2() * 3; for (let j = 0; j < n && i < 16000; j++, i++) { const a2 = r2() * 6.283, rr = Math.sqrt(r2()) * sp, x = cx + Math.cos(a2) * rr, z = cz + Math.sin(a2) * rr, k = 0.08 + r2() * r2() * 0.3; o.position.set(x, ground(x, z) - 0.01, z); o.scale.set(k * (0.7 + r2()), k * 0.5, k * (0.7 + r2())); o.rotation.set(0, r2() * 6, 0); o.updateMatrix(); grit.setMatrixAt(i, o.matrix); } }
    grit.receiveShadow = true; grit.computeBoundingSphere(); this.scene.add(grit);
    const shaft = new THREE.CylinderGeometry(0.009, 0.009, 0.7, 5); shaft.translate(0, 0.35, 0); const fl = [0, 1, 2].map(i => { const f = new THREE.PlaneGeometry(0.024, 0.11); f.translate(0.016, 0.63, 0); f.rotateY(i * 2.094); return f; });
    const tintG = (g2, c) => { const n = g2.attributes.position.count, a3 = new Float32Array(n * 3); for (let i = 0; i < n; i++) a3.set(c, i * 3); g2.setAttribute('color', new THREE.BufferAttribute(a3, 3)); return g2; };
    const arrowG = mergeGeometries([tintG(shaft, [0.30, 0.21, 0.12]), ...fl.map(f => tintG(f, [0.20, 0.18, 0.16]))]);
    const spent = this.spent = new THREE.InstancedMesh(arrowG, new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 0.9, side: THREE.DoubleSide }), 5200);
    for (let i = 0; i < 5200;) { const cx = r2() * 520 - 280, cz = r2() * 170 - 80, n = 5 + Math.floor(r2() * 40), sp = 2 + r2() * 9, dir = r2() < 0.5 ? 0 : Math.PI;   // a volley falls together, all leaning back the way it came
      for (let j = 0; j < n && i < 5200; j++, i++) { const a2 = r2() * 6.283, rr = Math.sqrt(r2()) * sp, x = cx + Math.cos(a2) * rr, z = cz + Math.sin(a2) * rr; o.position.set(x, ground(x, z) - 0.06, z); o.scale.setScalar(0.9 + r2() * 0.3); o.rotation.set(0.35 + r2() * 0.5, dir + (r2() - 0.5) * 0.5, 0, 'YXZ'); o.updateMatrix(); spent.setMatrixAt(i, o.matrix); } }
    // wreckage left where cars broke: a wheel lying or leaning, a snapped pole, a split shield; nothing here stops the feet
    const wk = this.wreck = new THREE.Group(), wdM = M(0x35241a, 0.9), tyM = M(0x55504a, 0.6, 0.8), hdM = M(0x6a4a2c, 0.85);
    const wheelG = mergeGeometries([new THREE.TorusGeometry(0.55, 0.045, 6, 24), new THREE.CylinderGeometry(0.09, 0.09, 0.2, 10).rotateX(Math.PI / 2), ...[0, 1, 2, 3].map(i => new THREE.BoxGeometry(1.06, 0.045, 0.04).rotateZ(i * Math.PI / 4))].map(g2 => g2.index ? g2.toNonIndexed() : g2));
    const poleG = new THREE.CylinderGeometry(0.04, 0.05, 2.6, 7).rotateZ(Math.PI / 2), shG = new THREE.SphereGeometry(0.36, 14, 6, 0, Math.PI * 1.55, 0, 0.6).scale(1, 0.35, 1);
    const wdG = [], hdG = [], bake = (g2, list) => { o.updateMatrix(); list.push(g2.clone().applyMatrix4(o.matrix)); }; shG.deleteAttribute('uv'); const wG = wheelG.clone(), pG = poleG.toNonIndexed(), sG = shG.toNonIndexed(); for (const g2 of [wG, pG]) g2.deleteAttribute('uv');
    for (let i = 0; i < 130; i++) { const x = -110 + r2() * 270, z = -78 + r2() * 170, y = ground(x, z), lean = r2() < 0.35; o.scale.setScalar(1);
      o.position.set(x, y + (lean ? 0.42 : 0.05), z); o.rotation.set(lean ? -0.5 - r2() * 0.4 : -Math.PI / 2 + (r2() - 0.5) * 0.12, r2() * 6.28, 0, 'YXZ'); bake(wG, wdG);
      if (r2() < 0.6) { const px = x + 0.8 + r2() * 1.2, pz = z + (r2() - 0.5) * 2; o.position.set(px, ground(px, pz) + 0.05, pz); o.rotation.set(0, r2() * 6.28, 0); bake(pG, wdG); }
      for (let j = 0, n = Math.floor(r2() * 4); j < n; j++) { const sx = x + (r2() - 0.5) * 6, sz = z + (r2() - 0.5) * 6; o.position.set(sx, ground(sx, sz) - 0.14, sz); o.rotation.set(0, r2() * 6.28, 0); bake(sG, hdG); } }
    wk.add(new THREE.Mesh(mergeGeometries(wdG), wdM), new THREE.Mesh(mergeGeometries(hdG), hdM));
    wk.traverse(m2 => { if (m2.isMesh) { m2.castShadow = true; m2.receiveShadow = true; } }); wk.name = 'wreck'; wk.visible = false; this.scene.add(wk);
    o.rotation.order = 'XYZ'; spent.castShadow = true; spent.computeBoundingSphere(); spent.visible = false; this.scene.add(spent);
  }
  // Fold every static prop (tents, carts, trees, stakes) into a few meshes per 90 m cell and material.
  // The scene had ~1,100 small static meshes; drawn three times a frame (colour, shadow, AO) they kept the CPU, not the GPU, busy.
  mergeStatic() {
    const by = new Map(), gone = [], mk = m => (m.type !== 'MeshStandardMaterial' || m.customProgramCacheKey !== THREE.Material.prototype.customProgramCacheKey) ? m.uuid : [m.color.getHex(), m.roughness, m.metalness, m.map?.uuid, m.normalMap?.uuid, m.side, m.alphaTest, m.transparent, m.opacity, m.emissive.getHex(), m.normalScale.x].join();
    for (const g of this.scene.children) { if (g.type !== 'Group' || g.name || g.userData.wave || !g.children.length || !g.children.every(o => o.type === 'Mesh' && !o.children.length && !Array.isArray(o.material) && !Object.keys(o.userData).length && !o.material.transparent)) continue;
      g.updateMatrixWorld(true); const cell = Math.round(g.position.x / 90) + ',' + Math.round(g.position.z / 90);
      for (const o of g.children) { let x = o.geometry.clone().applyMatrix4(o.matrixWorld); if (x.index) x = x.toNonIndexed(); for (const k of Object.keys(x.attributes)) if (!['position', 'normal', 'uv'].includes(k)) x.deleteAttribute(k); if (!x.attributes.uv) x.setAttribute('uv', new THREE.BufferAttribute(new Float32Array(x.attributes.position.count * 2), 2));
        const k = cell + '|' + mk(o.material) + (o.castShadow ? 'c' : '') + (o.receiveShadow ? 'r' : '') + (o.customDepthMaterial?.uuid || ''); (by.get(k) || by.set(k, { gs: [], o }).get(k)).gs.push(x); }
      gone.push(g); }
    for (const g of gone) this.scene.remove(g);
    for (const { gs, o } of by.values()) { const m = new THREE.Mesh(mergeGeometries(gs), o.material); m.castShadow = o.castShadow; m.receiveShadow = o.receiveShadow; if (o.customDepthMaterial) m.customDepthMaterial = o.customDepthMaterial; m.matrixAutoUpdate = false; this.scene.add(m); for (const x of gs) x.dispose(); }
  }
  place(obj, x, z, yaw = 0, dy = 0) { obj.position.set(x, ground(x, z) + dy, z); obj.rotation.y = yaw; this.scene.add(obj); return obj; }
  tent(x, z, s = 1, colour = 0xd8c8a6) {
    // sagging canvas over a centre pole: lathe profile with pulled-out guy points, a door flap, ropes and pegs
    const g = new THREE.Group(), R = 2.6 * s, Hh = 3.1 * s, seg = 40, rows = 14, geo = new THREE.BufferGeometry(), pos = [], uv = [], idx = [], door = 0.34;
    for (let j = 0; j <= rows; j++) { const t = j / rows, sag = Math.sin(t * Math.PI) * 0.16; const wall = t < 0.3; const rr = wall ? R * (1 - 0.02 * t / 0.3) : R * 0.98 * (1 - (t - 0.3) / 0.7) * (1 - sag) + 0.03; const y = wall ? t / 0.3 * 1.15 * s : 1.15 * s + (t - 0.3) / 0.7 * (Hh - 1.15 * s) - sag * 0.25 * s * (1 - t);
      for (let i = 0; i <= seg; i++) { const a = i / seg * Math.PI * 2, pull = 1 + 0.045 * Math.cos(a * 8) * (wall ? 1 : Math.max(0, 1 - (t - 0.3) * 2.2)), open = wall && Math.abs(a - Math.PI) < door ? 0.6 + 0.4 * Math.abs(a - Math.PI) / door : 1; pos.push(Math.sin(a) * rr * pull * open, y, Math.cos(a) * rr * pull * open); uv.push(i / seg, t); } }
    for (let j = 0; j < rows; j++) for (let i = 0; i < seg; i++) { const a0 = (i + 0.5) / seg * Math.PI * 2; if (j < 4 && Math.abs(a0 - Math.PI) < door * 0.55) continue; const p = j * (seg + 1) + i; idx.push(p, p + 1, p + seg + 1, p + 1, p + seg + 2, p + seg + 1); }
    geo.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3)); geo.setAttribute('uv', new THREE.Float32BufferAttribute(uv, 2)); geo.setIndex(idx); geo.computeVertexNormals();
    const cloth = new THREE.Mesh(geo, new THREE.MeshStandardMaterial({ color: colour, map: this.clothTex.map, normalMap: this.clothTex.normalMap, normalScale: new THREE.Vector2(1.6, 1.6), roughness: 0.92, side: THREE.DoubleSide })); cloth.castShadow = cloth.receiveShadow = true;
    const wm = new THREE.MeshStandardMaterial({ color: 0x6a4a30, map: this.woodTex.map, normalMap: this.woodTex.normalMap, roughness: 0.85 });
    const band = new THREE.Mesh(new THREE.CylinderGeometry(R * 1.035, R * 1.035, 0.2 * s, seg, 1, true, Math.PI + door, Math.PI * 2 - door * 2), new THREE.MeshStandardMaterial({ color: 0x7a2416, map: this.clothTex.map, roughness: 0.9, side: THREE.DoubleSide })); band.position.y = 1.12 * s;
    const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.06, Hh + 0.6 * s, 8), wm); pole.position.y = (Hh + 0.6 * s) / 2; const inside = new THREE.Mesh(new THREE.CircleGeometry(R * 0.95, 20), new THREE.MeshStandardMaterial({ color: 0x1a120c, roughness: 1 })); inside.rotation.x = -Math.PI / 2; inside.position.y = 0.02;
    const fl = new THREE.Mesh(new THREE.PlaneGeometry(0.7, 0.3, 6, 1), new THREE.MeshStandardMaterial({ color: 0xa83a1a, side: THREE.DoubleSide, roughness: 0.9 })); fl.position.set(0.36, Hh + 0.42 * s, 0); const fp = fl.geometry.attributes.position; for (let i = 0; i < fp.count; i++) fp.setZ(i, Math.sin(fp.getX(i) * 9) * 0.04); fl.geometry.computeVertexNormals();
    const rope = new THREE.MeshStandardMaterial({ color: 0x9a8562, roughness: 1 });
    for (let i = 0; i < 8; i++) { const a = i / 8 * Math.PI * 2; if (Math.abs(a - Math.PI) < 0.2) continue; const top = new THREE.Vector3(Math.sin(a) * R * 1.03, 1.15 * s, Math.cos(a) * R * 1.03), end = new THREE.Vector3(Math.sin(a) * (R + 1.3 * s), 0.05, Math.cos(a) * (R + 1.3 * s)), r = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, top.distanceTo(end), 4), rope); r.position.copy(top).lerp(end, 0.5); r.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), end.clone().sub(top).normalize()); const peg = new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.015, 0.3, 5), wm); peg.position.copy(end); peg.rotation.set(Math.cos(a) * 0.4, 0, -Math.sin(a) * 0.4); peg.castShadow = true; g.add(r, peg); }
    pole.castShadow = true; g.add(cloth, band, pole, fl, inside); bake(g); this.colliders.push([x, z, 2.5 * s]); return this.place(g, x, z, rnd() * 6);
  }
  cart(x, z, yaw = 0, tipped = false) {
    const g = new THREE.Group(), wood = M(0x4a3120, 0.8), bed = new THREE.Mesh(new THREE.BoxGeometry(1.5, 0.14, 2.6), wood); bed.position.y = 0.8;
    for (const sx of [-0.72, 0.72]) { const side = new THREE.Mesh(new THREE.BoxGeometry(0.08, 0.5, 2.6), wood); side.position.set(sx, 1.1, 0); g.add(side); const w = new THREE.Mesh(new THREE.CylinderGeometry(0.62, 0.62, 0.1, 14), wood); w.rotation.z = Math.PI / 2; w.position.set(sx * 1.2, 0.62, 0.1); g.add(w); }
    const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.05, 2.4, 6), wood); pole.rotation.x = Math.PI / 2 - 0.2; pole.position.set(0, 0.6, 2.4); g.add(bed, pole); g.traverse(o => { if (o.isMesh) o.castShadow = o.receiveShadow = true; });
    bake(g);
    this.colliders.push([x, z, 1.5]); this.place(g, x, z, yaw); if (tipped) { g.rotation.z = 1.15; g.position.y += 0.55; } return g;
  }
  fire(x, z, lit = true) {   // far fires burn without a light of their own
    const g = new THREE.Group(); for (let i = 0; i < 5; i++) { const l = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.06, 0.9, 5), M(0x2a1a10)); l.rotation.set(1.2, i * 1.3, 0); l.position.y = 0.12; g.add(l); }
    this.flameMat ||= new THREE.ShaderMaterial({ uniforms: { t: { value: 0 }, gain: { value: 1 } }, transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, side: THREE.DoubleSide, toneMapped: false,
      vertexShader: 'varying vec2 vUv; varying float vO; void main(){ vUv = uv; vec4 w = modelMatrix * vec4(0.0, 0.0, 0.0, 1.0); vO = fract(w.x * 0.37 + w.z * 0.61) * 20.0; gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.0); }',
      fragmentShader: `uniform float t, gain; varying vec2 vUv; varying float vO;
        float h(vec2 p){ return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
        float n(vec2 p){ vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(h(i), h(i + vec2(1, 0)), f.x), mix(h(i + vec2(0, 1)), h(i + vec2(1, 1)), f.x), f.y); }
        void main(){ vec2 u = vUv; float tt = t + vO; float f = n(vec2(u.x * 4.0, u.y * 3.0 - tt * 2.6)) * 0.6 + n(vec2(u.x * 9.0 + 3.0, u.y * 7.0 - tt * 4.4)) * 0.4;
          float x = abs(u.x - 0.5 + (f - 0.5) * 0.22 * u.y) * 2.0; float w = (1.0 - u.y) * (0.55 + 0.45 * f); float a = smoothstep(w, w * 0.35, x) * smoothstep(1.0, 0.25, u.y + (1.0 - f) * 0.5) * smoothstep(0.0, 0.08, u.y);
          vec3 c = mix(vec3(1.0, 0.22, 0.03), vec3(1.0, 0.78, 0.32), clamp(a * 1.4 - u.y * 0.9, 0.0, 1.0)); gl_FragColor = vec4(c * a * 2.2 * gain, a); }` });
    const fl = new THREE.Group(); for (let i = 0; i < 3; i++) { const q = new THREE.Mesh(new THREE.PlaneGeometry(0.75, 1.1), this.flameMat); q.rotation.y = i * Math.PI / 3; q.position.y = 0.5; fl.add(q); } fl.position.y = 0.08; g.add(fl);
    const stone = new THREE.MeshStandardMaterial({ color: 0x5a544c, roughness: 1 }); for (let i = 0; i < 9; i++) { const a = i / 9 * 6.283 + rnd() * 0.3, sg0 = new THREE.IcosahedronGeometry(0.11 + rnd() * 0.06, 2); sg0.deleteAttribute('uv'); sg0.deleteAttribute('normal'); const sg = mergeVertices(sg0, 1e-4), sp = sg.attributes.position; for (let j = 0; j < sp.count; j++) { const k = 1 + 0.16 * Math.sin(sp.getX(j) * 31 + i) * Math.sin(sp.getY(j) * 27 + i * 2) + 0.1 * Math.sin(sp.getZ(j) * 43); sp.setXYZ(j, sp.getX(j) * k, sp.getY(j) * k, sp.getZ(j) * k); } sg.computeVertexNormals(); const st = new THREE.Mesh(sg, stone);   /* worn river stones, not cut twelve-sided blocks */ st.position.set(Math.cos(a) * 0.52, 0.06, Math.sin(a) * 0.52); st.rotation.set(rnd() * 3, rnd() * 3, 0); st.scale.y = 0.7; g.add(st); }
    const ash = new THREE.Mesh(new THREE.CircleGeometry(0.5, 14), new THREE.MeshStandardMaterial({ color: 0x1a1512, roughness: 1, emissive: 0xff5a1a, emissiveIntensity: 0.25 })); ash.rotation.x = -Math.PI / 2; ash.position.y = 0.025; g.add(ash);
    const li = lit ? new THREE.PointLight(0xff8a3c, 6, 14, 1.8) : null; if (li) { li.position.y = 0.8; g.add(li); } this.fires.push({ fl, li, o: rnd() * 9 }); return this.place(g, x, z);
  }
  pot(x, z, s = 1) {   // a thrown water jar: belly, shoulder, neck and rolled lip, with a slip band
    this._potG ||= new THREE.LatheGeometry([[0, 0], [0.1, 0], [0.2, 0.08], [0.27, 0.22], [0.28, 0.32], [0.24, 0.44], [0.15, 0.52], [0.11, 0.56], [0.115, 0.61], [0.15, 0.64], [0.14, 0.655], [0.1, 0.63]].map(v => new THREE.Vector2(v[0], v[1])), 28);
    if (!this._potM) { const cv = document.createElement('canvas'); cv.width = 256; cv.height = 128; const c = cv.getContext('2d'); c.fillStyle = '#9a5634'; c.fillRect(0, 0, 256, 128); for (let i = 0; i < 900; i++) { c.fillStyle = `rgba(${Math.random() < 0.5 ? '40,20,10' : '220,150,110'},${Math.random() * 0.12})`; c.fillRect(Math.random() * 256, Math.random() * 128, 2 + Math.random() * 14, 1 + Math.random() * 2); } c.fillStyle = '#e2d2b4'; c.fillRect(0, 44, 256, 3); c.fillRect(0, 54, 256, 2); c.fillStyle = '#3a1c10'; c.fillRect(0, 48, 256, 5); c.fillStyle = 'rgba(30,14,8,0.35)'; c.fillRect(0, 0, 256, 22); const t = new THREE.CanvasTexture(cv); t.colorSpace = THREE.SRGBColorSpace; t.wrapS = THREE.RepeatWrapping; this._potM = new THREE.MeshStandardMaterial({ map: t, roughness: 0.78 }); }
    const m = new THREE.Mesh(this._potG, this._potM); m.scale.setScalar(s); m.rotation.z = (rnd() - 0.5) * 0.08; m.castShadow = m.receiveShadow = true; return this.place(m, x, z, rnd() * 6, 0); }
  buildKuruCamp() {   // the other camp, behind the Kaurava line: darker cloth, one lane kept clear down the middle
    const [cx, cz] = [0, -250];
    for (let i = 0; i < 64; i++) { const a = rnd() * 6.283, r = 14 + rnd() * 58, x = cx + Math.cos(a) * r * 1.5, z = cz + Math.sin(a) * r * 0.8; if (Math.abs(x) < 10 || z > -200) continue; this.tent(x, z, 0.8 + rnd() * 0.6, [0xb8a98c, 0xa8967a, 0x9c8a74, 0xc2b092][i % 4]); }
    this.tent(-13, -280, 1.8, 0xc8b48a); this.tent(14, -282, 1.5, 0xb4a07c); for (const [x, z] of [[-5, -250], [8, -262], [-9, -226], [9, -240]]) this.fire(x, z);
    for (let i = 0; i < 8; i++) { const x = (rnd() < 0.5 ? -1 : 1) * (7 + rnd() * 5), z = -215 - rnd() * 60; this.pot(x, z, 0.8 + rnd() * 0.5); } this.cart(-12, -236, 1.0); this.cart(12, -256, 2.4);
  }
  buildCamp() {
    const [cx, cz] = [0, 244];
    for (let i = 0; i < 84; i++) { const a = rnd() * 6.283, r = 22 + rnd() * 62, x = cx + Math.cos(a) * r * 1.5, z = cz + Math.sin(a) * r + 10; if (Math.abs(x) < 9 && z < 290) continue; if (Math.hypot(x - 32, z - 244) < 22) continue;   /* the Day 5 bench and the ground Satyaki walks to it */ if (Math.hypot(x - P.yard[0], z - P.yard[1]) < 13 || Math.hypot(x - P.ila[0], z - P.ila[1]) < 8) continue; this.tent(x, z, 0.8 + rnd() * 0.6, [0xd8c8a6, 0xcdb894, 0xc9b9a0, 0xb99a78][i % 4]); }
    this.tent(-14, 292, 1.7, 0xe3d2ac); this.tent(16, 296, 1.5, 0xdcc9a0);
    for (const [x, z, s] of [[-11, 280, 1.1], [13, 284, 1.0], [-13, 266, 0.9], [22, 276, 1.2], [-24, 280, 1.0], [-10, 250, 1.0], [30, 258, 1.1], [-26, 258, 1.2], [18, 228, 1.0], [-28, 222, 1.0], [12, 216, 0.9], [-14, 204, 1.0], [46, 230, 1.0], [-36, 244, 1.1], [-34, 270, 0.9], [36, 222, 1.0]]) this.tent(x, z, s, [0xd8c8a6, 0xcdb894, 0xc9b9a0][Math.round(x + z) % 3]);
    for (const [x, z] of [[-6, 276], [12, 270], [-18, 250], [20, 240], [-8, 214], [24, 212]]) this.fire(x, z);
    for (let i = 0; i < 14; i++) { const x = rnd() * 60 - 30, z = 205 + rnd() * 85; if (Math.abs(x) > 5) this.pot(x, z, 0.8 + rnd() * 0.6); }
    this.cart(15, 250, 0.6); this.cart(-22, 268, 2.2); this.cart(26, 226, 1.2);
    // the wider camp: cook fires between the tent rows, water jars by them, and baggage carts drawn up along the lanes
    for (const [x, z] of [[-44, 236], [46, 250], [-52, 262], [58, 232], [-66, 248], [72, 262], [40, 284], [-42, 288], [-78, 232], [86, 246], [-30, 302], [28, 306]]) { this.fire(x, z, false); for (let k = 0; k < 3; k++) this.pot(x + rnd() * 5 - 2.5, z + rnd() * 5 - 2.5, 0.7 + rnd() * 0.6); }
    for (const [x, z, y] of [[-40, 252, 0.4], [44, 268, 2.6], [-58, 240, 1.4], [62, 250, 0.2], [38, 216, 1.9], [-36, 210, 2.9], [-70, 266, 0.9], [78, 238, 2.2]]) this.cart(x, z, y);
    for (let i = 0; i < 30; i++) { const x = rnd() * 150 - 75, z = 205 + rnd() * 95; if (Math.abs(x) > 34) this.pot(x, z, 0.7 + rnd() * 0.7); }
    // the rope line where Ila keeps the roll: posts, a rope, red threads and small bells
    const [ix, iz] = P.ila, rope = new THREE.Group(), post = new THREE.MeshStandardMaterial({ color: 0x8a6a48, map: this.woodTex.map, normalMap: this.woodTex.normalMap, roughness: 0.9 }), red = M(0xa01818, 0.8), brass = M(0xc9a040, 0.35, 0.9); this.bells = [];
    for (let i = 0; i < 6; i++) { const p = new THREE.Mesh(new THREE.CylinderGeometry(0.06, 0.075, 1.5, 12), post); p.position.set(i * 2.4 - 6, 0.75, 0); p.castShadow = true; rope.add(p); }
    const line = new THREE.Mesh(new THREE.CylinderGeometry(0.015, 0.015, 12, 4), M(0xcbb890)); line.rotation.z = Math.PI / 2; line.position.set(0, 1.42, 0); rope.add(line);
    for (let i = 0; i < 22; i++) { const x = -5.6 + i * 0.52, th = new THREE.Mesh(new THREE.CylinderGeometry(0.008, 0.008, 0.26, 3), red); th.position.set(x, 1.29, 0); const b = new THREE.Mesh(new THREE.ConeGeometry(0.035, 0.07, 8), brass); b.position.set(x, 1.13, 0); rope.add(th, b); this.bells.push(b); }
    this.place(rope, ix + 1.2, iz - 1.1, 0.25); this.rope = rope; this.gapMark = new THREE.Vector3(ix + 5.5, 0, iz - 0.2);
    // practice yard: a ring of posts, two straw targets
    for (let i = 0; i < 12; i++) { const a = i / 12 * 6.283, p = new THREE.Mesh(new THREE.CylinderGeometry(0.065, 0.085, 1.1, 12), post); p.castShadow = true; this.place(p, P.yard[0] + Math.cos(a) * 7, P.yard[1] + Math.sin(a) * 7, 0, 0.55); }
    { // coiled straw-rope butts on three-legged stands, with painted rings and a few arrows left in them
      const cv = document.createElement('canvas'); cv.width = cv.height = 256; const c = cv.getContext('2d'); c.fillStyle = '#8f7038'; c.fillRect(0, 0, 256, 256);
      for (let r = 126; r > 2; r -= 7) { c.beginPath(); c.arc(128, 128, r, 0, 6.283); c.fillStyle = r < 22 ? '#7a1f14' : r > 62 && r < 78 ? '#3d2a18' : (r / 7) % 2 ? '#b7964f' : '#a8853f'; c.fill(); c.lineWidth = 1.5; c.strokeStyle = 'rgba(40,26,10,0.55)'; c.stroke();
        for (let a = 0; a < 6.283; a += 5 / r) { c.strokeStyle = 'rgba(60,40,14,0.35)'; c.beginPath(); c.moveTo(128 + Math.cos(a) * r, 128 + Math.sin(a) * r); c.lineTo(128 + Math.cos(a + 2 / r) * (r - 6), 128 + Math.sin(a + 2 / r) * (r - 6)); c.stroke(); } }
      const tx = new THREE.CanvasTexture(cv); tx.colorSpace = THREE.SRGBColorSpace; tx.anisotropy = 8;
      const face = new THREE.MeshStandardMaterial({ map: tx, roughness: 1 }), rim = M(0x8a6c36, 1), shaft = M(0x6a4a26, 0.8), fl = M(0xd8cfb8, 0.9);
      for (const dx of [-3, 3]) { const g = new THREE.Group(), butt = new THREE.Mesh(new THREE.CylinderGeometry(0.6, 0.6, 0.22, 28), [rim, face, face]); butt.rotation.x = Math.PI / 2; butt.position.y = 1.2; butt.castShadow = true; g.add(butt);
        for (const [lx, lz] of [[-0.5, 0.05], [0.5, 0.05], [0, -0.85]]) { const leg = new THREE.Mesh(new THREE.CylinderGeometry(0.035, 0.045, 1.9, 6), post); leg.position.set(lx * 0.5, 0.9, -0.14 + lz * 0.5); leg.rotation.set(-lz * 0.5 - (lz > 0 ? 0.06 : 0), 0, lx * 0.5); leg.castShadow = true; g.add(leg); }
        for (const [ax, ay] of dx < 0 ? [[0.08, 0.05], [-0.21, 0.17], [0.3, -0.26]] : [[-0.05, -0.1], [0.24, 0.2]]) { const ar = new THREE.Mesh(new THREE.CylinderGeometry(0.008, 0.008, 0.62, 5), shaft); ar.rotation.x = Math.PI / 2 + ay * 0.3; ar.rotation.z = ax * 0.4; ar.position.set(ax, 1.2 + ay, 0.38); g.add(ar);
          const f = new THREE.Mesh(new THREE.BoxGeometry(0.05, 0.004, 0.13), fl), f2 = f.clone(); f2.rotation.z = Math.PI / 2; f.position.set(ax, 1.2 + ay + 0.02, 0.62); f2.position.copy(f.position); g.add(f, f2); }
        this.place(g, P.yard[0] + dx, P.yard[1] - 6.2, 0, 0); } }
    // horse lines near the chariot
    // the picket line by the chariot: posts with a rope run through
    for (let i = 0; i < 5; i++) { const p = new THREE.Mesh(new THREE.CylinderGeometry(0.065, 0.085, 1.3, 12), post); this.place(p, 12 + i * 2.2, 200, 0, 0.65); }
    { const r = new THREE.Mesh(new THREE.CylinderGeometry(0.018, 0.018, 9.2, 6), M(0xb8a47c)); r.rotation.z = Math.PI / 2; this.place(r, 16.4, 200, 0, 1.12); }
  }
  // Ranks are instanced low figures; only people Arjuna speaks to or recognises are full characters.
  ranks(all, cloth, metal) { const s = [...all].sort((a, b) => a[0] - b[0]), out = []; for (let i = 0; i < s.length; i += 120) for (const v of ['', '_b']) { const part = s.slice(i, i + 120).filter((_, j) => ((j * 7 + 3) % 5 < 2) === (v === '_b')); if (!part.length) continue; const far = this.rankBlock(part, cloth, metal, 'rank' + v), near = this.rankBlock(part, cloth, metal, 'rank_near' + v, far); near.visible = false; (this.rankLod ||= []).push({ far, near }); out.push(far); } return out; }
  // blocks of men for one day's scene; returns the call that takes them off the field again
  dayRanks(list, cloth, metal) { const n0 = (this.rankLod ||= []).length; this.ranks(list, cloth, metal); const mine = this.rankLod.splice(n0); this.rankLod.push(...mine); return () => { for (const b of mine) { this.scene.remove(b.far, b.near); const i = this.rankLod.indexOf(b); if (i >= 0) this.rankLod.splice(i, 1); } }; }
  hostBlock(x0, x1, z0, rows, yaw, skip = () => false) { const out = []; for (let r = 0; r < rows; r++) for (let x = x0; x <= x1; x += 2.3) { const xx = x + (r % 2) * 1.1 + Math.sin(x * 1.7 + r) * 0.4, zz = z0 + r * 2.6 * (yaw ? 1 : -1) + Math.sin(x * 0.13) * 2.5; if (!skip(xx, zz)) out.push([xx, zz, yaw]); } return out; }
  rankBlock(list, cloth, metal, key = 'rank', like = null, bare = false) {
    // a domed shield with a boss, not a flat disc
    const shield = new THREE.LatheGeometry([[0.27, 0], [0.26, 0.02], [0.2, 0.05], [0.1, 0.075], [0.07, 0.085], [0.05, 0.12], [0, 0.13]].map(v => new THREE.Vector2(v[0], v[1])), 12); shield.rotateX(Math.PI / 2); shield.translate(0.2, 1.13, 0.325); const spear = new THREE.CylinderGeometry(0.016, 0.016, 2.7, 4); spear.translate(-0.238, 1.35, 0.275); const tip = new THREE.ConeGeometry(0.04, 0.22, 4); tip.translate(-0.238, 2.81, 0.275);   // shield on the left fist, spear in the right: they were the wrong way round and stood off the hands
    const mc = new THREE.Color(metal); const paint = (g, r, gg, b, tm = 0) => { const n = g.attributes.position.count, a = new Float32Array(n * 3), t = new Float32Array(n).fill(tm); for (let i = 0; i < n; i++) { a[i * 3] = r; a[i * 3 + 1] = gg; a[i * 3 + 2] = b; } if (tm < 0) { const P = g.attributes.position; for (let i = 0; i < n; i++) { const y = P.getY(i), z = P.getZ(i); if (y > 1.72 || (y > 1.58 && z < -0.035)) { a[i * 3] = 0.02; a[i * 3 + 1] = 0.017; a[i * 3 + 2] = 0.015; } } t.fill(0); } { const P = g.attributes.position, N = g.attributes.normal; for (let i = 0; i < n; i++) { const k = (0.62 + 0.38 * Math.min(1, P.getY(i) / 1.5)) * (0.8 + 0.2 * (N ? N.getY(i) * 0.5 + 0.5 : 1)); a[i * 3] *= k; a[i * 3 + 1] *= k; a[i * 3 + 2] *= k; } } g.setAttribute('color', new THREE.BufferAttribute(a, 3)); g.setAttribute('tintMask', new THREE.BufferAttribute(t, 1)); return g.index ? g.toNonIndexed() : g; };
    const sk = [0.155, 0.098, 0.068], parts = []; const src = asset(key); src.updateMatrixWorld(true);
    src.traverse(m => { if (!m.isMesh) return; const g = m.geometry.clone().applyMatrix4(m.matrixWorld); for (const k of Object.keys(g.attributes)) if (k !== 'position' && k !== 'normal') g.deleteAttribute(k); const nm = m.material.name;
      parts.push(/Skin/.test(nm) ? paint(g, ...sk, -1) : /Metal/.test(nm) ? paint(g, mc.r * 0.32, mc.g * 0.32, mc.b * 0.32, 2) : /Coat/.test(nm) ? paint(g, 0.3, 0.27, 0.25, 1) : /Leather/.test(nm) ? paint(g, 0.05, 0.03, 0.02, 0) : paint(g, 0.6, 0.6, 0.6, 1)); });   // the coat is a darker shade of the company's cloth, so a man is not one flat colour from neck to knee
    for (const g of [shield, spear, tip]) g.deleteAttribute('uv');
    const geo = bare ? mergeGeometries(parts) : mergeGeometries([...parts, paint(shield, mc.r * 0.22, mc.g * 0.2, mc.b * 0.18, 0), paint(spear, 0.25, 0.17, 0.1, 0), paint(tip, 0.3, 0.3, 0.31, 0)]);
    const mat = new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 0.7, side: THREE.DoubleSide });
    // tintMask 2 marks the man's own metal: the corselet below the helm gets rows of rounded scales drawn in, since at this budget the modelled scales decimate to a flat band
    mat.onBeforeCompile = sh => { sh.vertexShader = 'attribute float tintMask;\nvarying vec3 vLp;\nvarying float vSc;\n' + sh.vertexShader.replace('#include <color_vertex>', '#include <color_vertex>\n vLp = position; vSc = step(1.5, tintMask);\n#ifdef USE_INSTANCING_COLOR\n vColor.rgb = color.rgb * mix(vec3(1.0), instanceColor.rgb, tintMask > 1.5 ? 0.0 : tintMask);\n#endif');
      sh.fragmentShader = 'varying vec3 vLp;\nvarying float vSc;\n' + sh.fragmentShader.replace('#include <color_fragment>', '#include <color_fragment>\n if (vSc > 0.5 && vLp.y > 0.9 && vLp.y < 1.5) { float h = vLp.y / 0.034, row = floor(h); vec2 f = vec2(fract(atan(vLp.x, vLp.z) * 8.0 + mod(row, 2.0) * 0.5) - 0.5, fract(h)); float d = length(vec2(f.x * 1.9, f.y * 1.05)); float sc = mix(1.18, 0.55, smoothstep(0.8, 1.0, d)) * (0.85 + 0.25 * f.y); diffuseColor.rgb *= mix(1.0, sc, smoothstep(45.0, 18.0, length(vViewPosition))); }'); };
    const im = new THREE.InstancedMesh(geo, mat, list.length), o = new THREE.Object3D(), c = new THREE.Color(), base = new THREE.Color(cloth);
    list.forEach(([x, z, yaw], i) => { o.position.set(x, ground(x, z), z); o.rotation.y = yaw + (rnd() - 0.5) * 0.3; const s = 0.94 + rnd() * 0.14; o.scale.set(s, s, s); o.updateMatrix(); im.setMatrixAt(i, o.matrix); c.copy(base).offsetHSL((rnd() - 0.5) * 0.04, (rnd() - 0.5) * 0.1, (rnd() - 0.5) * 0.16); im.setColorAt(i, c); });
    if (like) { im.instanceMatrix = like.instanceMatrix; im.instanceColor = like.instanceColor; } im.castShadow = false; im.computeBoundingSphere(); im.boundingSphere.radius += 3; this.scene.add(im); return im;
  }
  flag(emblem, x, z, cloth, ink, h = 6.5, size = 2.2) { const f = standard(emblem, cloth, ink, h, size); this.place(f, x, z, rnd() * 0.6 - 0.3); this.flags.push(f); return f; }
  buildField() {
    const pandava = [], kuru = [], avoid = (x, z, list, r) => list.some(([a, b]) => Math.hypot(x - a, z - b) < r);
    const pk = [P.bhima, P.king, [0, 150], [0, 130], [0, 110]];
    for (let r = 0; r < 7; r++) for (let i = 0; i < 110; i++) { const x = -165 + i * 3.0 + rnd() * 0.9, z = 108 + r * 3.4 + Math.sin(i * 0.11) * 5 + rnd() * 0.8; if (Math.abs(x) < 7 || avoid(x, z, pk, 6) || (x < -96 && rnd() < 0.5)) continue; pandava.push([x, z, Math.PI]); }
    for (let r = 0; r < 9; r++) for (let i = 0; i < 150; i++) { const x = -225 + i * 3.0 + rnd() * 0.9, z = -104 - r * 3.4 + Math.sin(i * 0.09) * 6 + rnd() * 0.8; if (avoid(x, z, [P.bhishma, P.drona, P.kripa, P.shalya], 7)) continue; kuru.push([x, z, 0]); }
    this.ranks(pandava, 0xb0623a, 0xb08a4a); this.ranks(kuru, 0x5a6478, 0x8a8f98);
    // the fallen: men of both sides lie in knots where the lines met, once the fighting has begun; no man lies through another, and each lies along the slope under him, head to heel
    { let sd = 5521; const r = () => (sd = (sd * 16807) % 2147483647) / 2147483647, lists = [[], [], [], []], all = [], o = new THREE.Object3D();
      for (let c = 0; c < 48; c++) { const cx = -100 + r() * 250, cz = -70 + r() * 150, n = 3 + Math.floor(r() * 6); for (let j = 0; j < n; j++) { const a2 = r() * 6.283, d = Math.sqrt(r()) * 5; const x = cx + Math.cos(a2) * d, z = cz + Math.sin(a2) * d, k = Math.floor(r() * 4); if (all.some(([px, pz]) => Math.hypot(px - x, pz - z) < 1.5) || [[112, -18, 13], [84, 22, 8], [2, 34, 14], [44, 80, 4]].some(([px, pz, pr]) => Math.hypot(px - x, pz - z) < pr)) continue;   /* and none where the Day 5 scenes are staged: a commander stood on a dead man */ all.push([x, z]); lists[k].push([x, z, 0]); } }
      this.fallen = lists.map((list, k) => { const im = this.rankBlock(list, k > 1 ? 0x5a6478 : 0xb0623a, k > 1 ? 0x8a8f98 : 0xb08a4a, 'fallen_' + 'abcd'[k], null, true);   // two poses to each side: a and c lie on their backs, b and d face down
        list.forEach(([x, z], i) => { const up = k === 0 || k === 2; const yw = r() * 6.283, sg = up ? -1 : 1, g0 = ground(x, z), sl = Math.atan2(ground(x + sg * Math.sin(yw) * 1.6, z + sg * Math.cos(yw) * 1.6) - g0, 1.6); o.position.set(x, g0 + (up ? 0.13 : 0.17), z); o.rotation.set(sg * (Math.PI / 2 - sl), yw, (r() - 0.5) * 0.5, 'YXZ'); o.scale.setScalar(0.96 + r() * 0.1); o.updateMatrix(); im.setMatrixAt(i, o.matrix); const c = new THREE.Color(); im.getColorAt(i, c); c.lerp(new THREE.Color(0.36, 0.25, 0.17), 0.4 + r() * 0.25); im.setColorAt(i, c); });
        im.instanceColor.needsUpdate = true; im.instanceMatrix.needsUpdate = true; im.computeBoundingSphere(); im.receiveShadow = true; im.visible = false; return im; });
      // what they carried lies where it dropped: a shield by one man, a spear by the next
      const col = (g, c) => { g = g.toNonIndexed(); const n = g.attributes.position.count, a = new Float32Array(n * 3), k = new THREE.Color(c); for (let i = 0; i < n; i++) k.toArray(a, i * 3); g.setAttribute('color', new THREE.BufferAttribute(a, 3)); g.deleteAttribute('uv'); return g; };
      const L = pts => new THREE.LatheGeometry(pts.map(v => new THREE.Vector2(v[0], v[1])), 14);
      const shG = mergeGeometries([col(L([[0.34, 0], [0.33, 0.02], [0.26, 0.055], [0.14, 0.085], [0.07, 0.095]]), 0x4a2f1c), col(new THREE.TorusGeometry(0.34, 0.014, 5, 18).rotateX(Math.PI / 2), 0x7a5a26), col(L([[0.085, 0.09], [0.075, 0.105], [0.045, 0.135], [0, 0.145]]), 0x7a5a26)]);
      const spG = mergeGeometries([col(new THREE.CylinderGeometry(0.017, 0.019, 2.5, 5).rotateZ(Math.PI / 2), 0x2e1d10), col(L([[0.012, 0], [0.03, 0.08], [0.02, 0.2], [0, 0.3]]).scale(1, 1, 0.3).rotateZ(-Math.PI / 2).translate(1.25, 0, 0), 0x5a5856)]);
      const mat = new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 0.7, metalness: 0.15 }), sh = all.filter(() => r() < 0.4), sp = all.filter(() => r() < 0.45);
      for (const [g, list, y] of [[shG, sh, 0.02], [spG, sp, 0.035]]) { const im = new THREE.InstancedMesh(g, mat, list.length); list.forEach(([x0, z0], i) => { const a2 = r() * 6.283, d = 0.7 + r() * 0.9, x = x0 + Math.cos(a2) * d, z = z0 + Math.sin(a2) * d, yw = r() * 6.283, g0 = ground(x, z); o.position.set(x, g0 + y, z); o.rotation.set((ground(x, z + 0.5) - g0) * -2 + (g === shG ? (r() - 0.5) * 0.25 : 0), yw, (ground(x + 0.5, z) - g0) * 2, 'YXZ'); o.scale.setScalar(1); o.updateMatrix(); im.setMatrixAt(i, o.matrix); }); im.instanceMatrix.needsUpdate = true; im.computeBoundingSphere(); im.castShadow = im.receiveShadow = true; im.visible = false; this.scene.add(im); this.fallen.push(im); } }
    // small pennants through the ranks, and chariots standing in the lines
    for (let i = 0; i < 26; i++) { this.flag('plain', -160 + i * 12.5 + rnd() * 5, 112 + rnd() * 18, ['#a8431f', '#c07a2a', '#8a2a1a'][i % 3], '#e8c468', 4.2, 1.0); this.flag('plain', -200 + i * 16 + rnd() * 5, -112 - rnd() * 22, ['#3a4a6a', '#5a3a5a', '#2f4f4a'][i % 3], '#c8c8d0', 4.4, 1.0); }
    this.parked = []; const park = (x, z, yaw) => { const c = new Chariot({ horses: 2, far: true }); c.pos.set(x, ground(x, z), z); c.yaw = yaw; c.group.rotation.y = yaw; this.scene.add(c.group); this.parked.push(c); return c; };
    this.kuruCars = { bhishma: park(P.bhishma[0], P.bhishma[1], 0), drona: park(P.drona[0], P.drona[1], 0), kripa: park(P.kripa[0], P.kripa[1], 0), shalya: park(P.shalya[0], P.shalya[1], 0) };
    // the royal parasol over each commander's car: white cloth on ribs, a gold fringe and finial
    const chhatra = (c, fringe) => { const g = new THREE.Group(), gold = M(0xc9a040, 0.35, 0.9), cloth = new THREE.MeshStandardMaterial({ color: 0xf0e8d6, map: this.clothTex.map, normalMap: this.clothTex.normalMap, roughness: 0.9, side: THREE.DoubleSide });
      const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.035, 2.9, 8), M(0x4a2c18, 0.6)); pole.position.y = 1.45;
      const pts = []; for (let i = 0; i <= 10; i++) { const u = i / 10; pts.push(new THREE.Vector2(0.02 + u * 1.05, 0.34 * (1 - u * u) - 0.05 * Math.sin(u * Math.PI))); } const top = new THREE.Mesh(new THREE.LatheGeometry(pts, 24), cloth); top.position.y = 2.72;
      const tp = top.geometry.attributes.position; for (let i = 0; i < tp.count; i++) { const a = Math.atan2(tp.getZ(i), tp.getX(i)), r = Math.hypot(tp.getX(i), tp.getZ(i)); tp.setY(i, tp.getY(i) - 0.035 * Math.abs(Math.sin(a * 6)) * r); } top.geometry.computeVertexNormals();
      const valance = new THREE.Mesh(new THREE.CylinderGeometry(1.07, 1.07, 0.16, 24, 1, true), new THREE.MeshStandardMaterial({ color: fringe, roughness: 0.85, side: THREE.DoubleSide })); valance.position.y = 2.64;
      const rim = new THREE.Mesh(new THREE.TorusGeometry(1.07, 0.014, 5, 24), gold); rim.rotation.x = Math.PI / 2; rim.position.y = 2.56;
      const fin = new THREE.Mesh(new THREE.SphereGeometry(0.07, 10, 8), gold); fin.position.y = 3.1; const spike = new THREE.Mesh(new THREE.ConeGeometry(0.03, 0.22, 8), gold); spike.position.y = 3.26;
      g.add(pole, top, valance, rim, fin, spike); g.traverse(o => { if (o.isMesh) o.castShadow = true; }); g.position.set(0.0, 0.85, -0.55); c.group.add(g); return g; };
    chhatra(this.kuruCars.bhishma, 0xb8892f); chhatra(this.kuruCars.drona, 0xd8a23a); chhatra(this.kuruCars.kripa, 0x7a2f4a); chhatra(this.kuruCars.shalya, 0x2f5a4a);
    // reserves standing further back, in blocks with lanes between them
    const resP = [], resK = []; for (let b = 0; b < 7; b++) for (let r = 0; r < 4; r++) for (let i = 0; i < 12; i++) { resP.push([-150 + b * 46 + i * 2.6 + rnd() * 0.6, 146 + r * 3 + rnd() * 0.6 + (b % 2) * 5, Math.PI]); }
    for (let b = 0; b < 9; b++) for (let r = 0; r < 5; r++) for (let i = 0; i < 12; i++) { resK.push([-205 + b * 48 + i * 2.6 + rnd() * 0.6, -152 - r * 3 - rnd() * 0.6 - (b % 2) * 6, 0]); }
    this.ranks(resP.filter(([x]) => Math.abs(x) > 9), 0xa8703a, 0xb08a4a); this.ranks(resK, 0x4a5468, 0x8a8f98);
    for (const [x, z] of [[-70, -110], [110, -108], [-120, -112]]) park(x, z, 0); for (const [x, z] of [[-80, 122], [80, 124]]) park(x, z, Math.PI);
    this.standards = {
      bhishma: this.flag('palm', P.bhishma[0] + 1.6, P.bhishma[1] - 1, '#e9e4d6', '#b8892f', 9, 3.2), drona: this.flag('altar', P.drona[0] + 1.6, P.drona[1] - 1, '#d8a23a', '#3a2412', 8, 2.8),
      kripa: this.flag('bull', P.kripa[0] + 1.6, P.kripa[1] - 1, '#7a2f4a', '#e8dcc0', 7.5, 2.6), shalya: this.flag('furrow', P.shalya[0] + 1.6, P.shalya[1] - 1, '#2f5a4a', '#e8c468', 7.5, 2.6),
      bhima: this.flag('lion', P.bhima[0] + 2, P.bhima[1] + 1, '#8a1f14', '#e8c468', 8, 2.8), king: this.flag('moon', P.king[0] + 2, P.king[1] + 1, '#e8dcc0', '#b8892f', 8, 2.8),
    };
  }
  tree(x, z, s = 1) {
    // trunk and forked limbs, then a canopy of leaf-spray cards gathered round the limb ends
    this.leafMat ||= new THREE.MeshStandardMaterial({ map: leafCard(), alphaTest: 0.4, side: THREE.DoubleSide, roughness: 0.85 }); this.barkMat ||= (() => { const w = bark(); w.map.repeat.set(2, 1); w.normalMap.repeat.set(2, 1); return new THREE.MeshStandardMaterial({ map: w.map, normalMap: w.normalMap, color: 0xb09c86, roughness: 0.95 }); })();
    const g = new THREE.Group(), limbs = [], ends = [], up = new THREE.Vector3(0, 1, 0), q = new THREE.Quaternion();
    // the trunk flares into roots, is fluted and leans a little, not a straight pipe
    const limb = (p, d, len, r, depth) => { const e = p.clone().addScaledVector(d, len), c = new THREE.CylinderGeometry(r * 0.62, r, len, depth ? 6 : 12, depth ? 1 : 6, true); c.translate(0, len / 2, 0); if (!depth) { const P = c.attributes.position, ph = rnd() * 6; for (let i = 0; i < P.count; i++) { const y = P.getY(i) / len, an = Math.atan2(P.getZ(i), P.getX(i)), f = 1 + 0.6 * Math.pow(1 - y, 8) * (0.75 + 0.25 * Math.sin(an * 5 + ph)) + 0.06 * Math.sin(an * 3 + y * 7 + ph), w = 0.35 * r * Math.sin(y * 3.1 + ph) * y * (1 - y) * 4; P.setXYZ(i, P.getX(i) * f + w, P.getY(i), P.getZ(i) * f); } c.computeVertexNormals(); } c.applyQuaternion(q.setFromUnitVectors(up, d)); c.translate(p.x, p.y, p.z); limbs.push(c);
      if (depth >= 3) { ends.push(e); return; } const n = depth ? 2 + (rnd() < 0.4) : 3 + (rnd() < 0.5); for (let i = 0; i < n; i++) { const a = rnd() * 6.283, sp = 0.45 + rnd() * 0.45; limb(e, new THREE.Vector3(d.x + Math.cos(a) * sp, d.y * 0.75 + 0.25, d.z + Math.sin(a) * sp).normalize(), len * (0.58 + rnd() * 0.2), r * 0.6, depth + 1); } };
    limb(new THREE.Vector3(), new THREE.Vector3((rnd() - 0.5) * 0.16, 1, (rnd() - 0.5) * 0.16).normalize(), 2.3 * s, 0.26 * s, 0);
    const tr = new THREE.Mesh(mergeGeometries(limbs), this.barkMat); tr.castShadow = true; g.add(tr);
    const cards = [], m4 = new THREE.Matrix4(), e3 = new THREE.Euler(), sc = new THREE.Vector3(), pp = new THREE.Vector3();
    for (const e of ends) for (let i = 0; i < 7; i++) { const c = new THREE.PlaneGeometry(1, 1), k = (1.3 + rnd() * 1.1) * s; pp.set(e.x + (rnd() - 0.5) * 1.5 * s, e.y + (rnd() - 0.3) * 1.1 * s, e.z + (rnd() - 0.5) * 1.5 * s); e3.set(rnd() * 3.14, rnd() * 6.283, rnd() * 3.14); c.applyMatrix4(m4.compose(pp, q.setFromEuler(e3), sc.set(k, k, k)));
      const N = c.attributes.normal; for (let v = 0; v < 4; v++) { const P = c.attributes.position; pp.set(P.getX(v), P.getY(v) - 4.2 * s, P.getZ(v)).normalize(); N.setXYZ(v, pp.x, pp.y * 0.6 + 0.4, pp.z); } cards.push(c); }
    const lf = new THREE.Mesh(mergeGeometries(cards), this.leafMat); lf.castShadow = true; lf.customDepthMaterial = this.leafDepth ||= new THREE.MeshDepthMaterial({ depthPacking: THREE.RGBADepthPacking, map: this.leafMat.map, alphaTest: 0.4 }); g.add(lf);
    this.colliders.push([x, z, 0.5 * s]); return this.place(g, x, z, rnd() * 6);
  }
  buildLeft() {
    for (let i = 0; i < 26; i++) { const a = rnd() * 6.283, r = 3 + rnd() * 20; this.tree(P.trees[0] + Math.cos(a) * r - 6, P.trees[1] + Math.sin(a) * r + 8, 0.8 + rnd() * 0.7); }
    this.tallTree = this.tree(P.trees[0] + 4, P.trees[1] - 3, 2.0);
    this.tipCart = this.cart(P.cart[0], P.cart[1], 0.5, true);
    for (let i = 0; i < 6; i++) { const sk = new THREE.Mesh(new THREE.SphereGeometry(0.3, 8, 6), M(0x3a2a20, 0.6)); sk.scale.set(1.3, 0.35, 0.8); this.place(sk, P.cart[0] + rnd() * 3 - 1.5, P.cart[1] + rnd() * 3 - 2.4, rnd() * 3, 0.08); }
    const wet = new THREE.Mesh(new THREE.CircleGeometry(2.6, 20), new THREE.MeshStandardMaterial({ color: 0x4a3a2c, roughness: 0.25, transparent: true, opacity: 0.75 })); wet.rotation.x = -Math.PI / 2; this.place(wet, P.cart[0] + 0.5, P.cart[1] - 1.2, 0, 0.03);
    // debris of the broken company: dropped shields, spears, a fallen standard
    const wd = M(0x3a2412), hide = M(0x5a3a22, 0.8), brz = M(0x8a5f22, 0.45, 1), irn = M(0x6e6c68, 0.45, 1);
    // a dropped shield is a shallow dome of hide with a bronze rim and boss, not a grey disc
    const L = pts => new THREE.LatheGeometry(pts.map(v => new THREE.Vector2(v[0], v[1])), 20);
    const domeG = L([[0.34, 0], [0.33, 0.02], [0.26, 0.055], [0.14, 0.085], [0.07, 0.095]]), rimG = new THREE.TorusGeometry(0.34, 0.014, 6, 24).rotateX(Math.PI / 2), bossG = L([[0.085, 0.09], [0.075, 0.105], [0.045, 0.135], [0, 0.145]]);
    const headG = L([[0.012, 0], [0.03, 0.08], [0.02, 0.2], [0, 0.3]]).scale(1, 1, 0.3);
    for (let i = 0; i < 40; i++) { const x = -112 - rnd() * 70, z = 40 + rnd() * 70; if (rnd() < 0.5) { const s = new THREE.Group(); s.add(new THREE.Mesh(domeG, hide), new THREE.Mesh(rimG, brz), new THREE.Mesh(bossG, brz)); s.children.forEach(c => { c.castShadow = true; }); this.place(s, x, z, rnd() * 6, 0.02); s.rotation.x = (rnd() - 0.5) * 0.3; } else { const s = new THREE.Mesh(new THREE.CylinderGeometry(0.02, 0.02, 2.8, 4), wd); const hd = new THREE.Mesh(headG, irn); hd.position.y = 1.4; s.add(hd); this.place(s, x, z, rnd() * 6, 0.04); s.rotation.z = Math.PI / 2 - rnd() * 0.2; } }
    const fallen = standard('horse', '#b08a3a', '#3a2412', 5, 2); this.place(fallen, -142, 66, 1); fallen.rotation.z = 1.35; this.flags.push(fallen);
    const loose = [];
    for (let i = 0; i < 46; i++) { const x = -110 - rnd() * 44, z = 60 + rnd() * 52; loose.push([x, z, rnd() * 6]); } this.ranks(loose, 0xb08a3a, 0x8a7a4a);
    const kal = []; for (let r = 0; r < 4; r++) for (let i = 0; i < 26; i++) kal.push([-232 + i * 2.6 + rnd(), -22 - r * 3 + rnd(), 0.3]); this.ranks(kal, 0x6a2f2a, 0x4a4a52);
  }
  buildDust() {
    const n = this.s.quality === 'low' ? 500 : 1400, g = new THREE.BufferGeometry(), p = new Float32Array(n * 3); for (let i = 0; i < n * 3; i++) p[i] = (rnd() - 0.5) * (i % 3 === 1 ? 14 : 70); g.setAttribute('position', new THREE.BufferAttribute(p, 3));
    const cv = document.createElement('canvas'); cv.width = cv.height = 64; const c = cv.getContext('2d'), gr = c.createRadialGradient(32, 32, 0, 32, 32, 32); gr.addColorStop(0, 'rgba(255,255,255,.9)'); gr.addColorStop(1, 'rgba(255,255,255,0)'); c.fillStyle = gr; c.fillRect(0, 0, 64, 64);
    this.dustMat = new THREE.PointsMaterial({ map: new THREE.CanvasTexture(cv), size: 0.22, transparent: true, opacity: 0.35, depthWrite: false, color: 0xf2d9b0, sizeAttenuation: true });
    this.dust = new THREE.Points(g, this.dustMat); this.dust.frustumCulled = false; this.scene.add(this.dust); this.dustAmount = 0.3;
    // large soft dust sheets for battle haze
    this.plumes = []; const pm = new THREE.SpriteMaterial({ map: this.dustMat.map, color: 0xd8b888, transparent: true, opacity: 0.0, depthWrite: false, fog: true });
    for (let i = 0; i < 26; i++) { const s = new THREE.Sprite(pm.clone()); { const w = 22 + rnd() * 26; s.scale.set(w, w * 0.34, 1); }; s.userData = { a: rnd() * 6.283, r: 34 + rnd() * 90, h: 0.8 + rnd() * 2.6, v: 0.02 + rnd() * 0.05 }; this.scene.add(s); this.plumes.push(s); }
  }
  // what a battle leaves on the ground shows only once there has been one: not at dawn, and not on the first morning before the conches
  litter(on = !this.noLitter) { this.noLitter = !on; const v = on && !['dawn', 'morning', 'memory', 'vast'].includes(this.skyName); for (const m of [this.spent, this.wreck, ...(this.fallen || [])]) if (m) m.visible = v; }
  setSky(name, sec = 4) { this.skyName = name; this.litter(); this.skyFrom = { ...this.sky }; this.skyTo = SKIES[name]; this.skyT = 0; this.skyDur = Math.max(0.01, sec); this.skyName = name; }
  applySky(s) {
    this.skyMat.uniforms.top.value.set(s.top); this.skyMat.uniforms.hor.value.set(s.hor); this.skyMat.uniforms.sunC.value.set(s.sun); this.skyMat.uniforms.sunD.value.set(...s.dir); this.skyMat.uniforms.cl.value = s.cl ?? 0; this.skyMat.uniforms.band.value = s.band ?? 0.55;
    this.sun.color.set(s.sun); this.sun.intensity = s.sunI; this.hemi.color.set(s.amb); this.hemi.intensity = s.ambI * 0.52; this.envDirty = true; this.scene.fog.color.set(s.fog); this.scene.fog.density = s.dens; this.renderer.toneMappingExposure = s.exp; this.sunDir = new THREE.Vector3(...s.dir).normalize();
  }
  updateEnv() {
    if (!this.pmrem) { this.pmrem = new THREE.PMREMGenerator(this.renderer); this.envScene = new THREE.Scene(); this.envScene.add(new THREE.Mesh(this.dome.geometry, this.skyMat)); }
    const rt = this.pmrem.fromScene(this.envScene, 0, 1, 3000); this.envRT?.dispose(); this.envRT = rt; this.scene.environment = rt.texture; this.scene.environmentIntensity = (this.skyTo || SKIES[this.skyName])?.env ?? 0.85; this.envDirty = false; this.envAt = this.t;
  }
  update(dt, cam) {
    this.t += dt; if (this.envDirty && (this.envAt === undefined || this.t - this.envAt > 1.5 || !this.skyTo)) this.updateEnv();
    if (this.skyTo) {
      this.skyT += dt / this.skyDur; const k = Math.min(1, this.skyT), a = this.skyFrom, b = this.skyTo, o = {}, c1 = new THREE.Color(), c2 = new THREE.Color();
      for (const key of Object.keys(b)) { if (key === 'dir') o.dir = a.dir.map((v, i) => v + (b.dir[i] - v) * k); else if (b[key] > 100) o[key] = c1.set(a[key]).lerp(c2.set(b[key]), k).getHex(); else { const v0 = a[key] ?? (key === 'band' ? 0.55 : b[key]); o[key] = v0 + (b[key] - v0) * k; } }  if (b.band === undefined && a.band !== undefined) o.band = a.band + (0.55 - a.band) * k;
      this.sky = o; this.applySky(o); if (k >= 1) this.skyTo = null;
    }
    this.dome.position.copy(cam.position); const f = cam.position; this.sun.target.position.copy(this.focus || f); this.sun.position.copy(this.sun.target.position).addScaledVector(this.sunDir, 120);
    for (const fl of this.flags) if (fl.position.distanceToSquared(f) < 320 * 320) fl.userData.wave(this.t);
    if (this.flameMat) this.flameMat.uniforms.t.value = this.t; this.skyMat.uniforms.t.value = this.t;
    if (cam) for (const b of this.rankLod || []) { const sp = b.far.boundingSphere, n = cam.position.distanceTo(sp.center) < sp.radius + 40; b.near.visible = n && !this.noRanks; b.far.visible = !n && !this.noRanks; }
    for (const fi of this.fires) { const k = 0.8 + Math.sin(this.t * 11 + fi.o) * 0.12 + Math.sin(this.t * 23 + fi.o) * 0.08; if (fi.li) fi.li.intensity = 6 * k; fi.fl.scale.set(k, 0.8 + k * 0.4, k); }
    const p = this.dust.geometry.attributes.position; this.dust.position.set(f.x, f.y, f.z); this.dustMat.opacity = 0.06 + this.dustAmount * 0.18; this.dustMat.color.set(this.scene.fog.color);
    for (let i = 0; i < p.count; i++) { let x = p.getX(i) + dt * (0.6 + this.dustAmount * 2), y = p.getY(i) + dt * 0.08 * Math.sin(i + this.t); if (x > 35) x -= 70; p.setX(i, x); p.setY(i, y); } p.needsUpdate = true;
    for (const s of this.plumes) { const u = s.userData; u.a += dt * u.v; s.position.set(f.x + Math.cos(u.a) * u.r, ground(f.x, f.z) + u.h, f.z + Math.sin(u.a) * u.r); s.material.opacity += ((this.dustAmount > 0.5 ? 0.11 * this.dustAmount : 0) - s.material.opacity) * Math.min(1, dt); s.material.color.set(this.scene.fog.color); }
  }
}

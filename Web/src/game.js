import * as THREE from 'three';
import { core, t, lines, Intent, getLang } from './core.js';
import voiced from '../public/voice/en/index.json';
import { Human, Chariot, Elephant, asset, POSES } from './actors.js';
import { World, ground, P } from './world.js';
const _q = new THREE.Quaternion(), _q2 = new THREE.Quaternion(), _e = new THREE.Euler();
const _pv = new THREE.Matrix4(), _fr = new THREE.Frustum(), _sp = new THREE.Sphere();

export const CANCEL = Symbol('cancel');
const V = (x, y, z) => new THREE.Vector3(x, y, z), _a = V(), _b = V(), _c = V();
// the quilted coat under a man's armour is dyed in his company's colour; undyed it read as a fleece vest on every soldier
export const TINT = {
  driver: ['visoka', 1.0, { Cast_Upper: 0x5a3a2a, Cast_Lower: 0xb8a888, Cast_Wrap: 0x3a2a20 }], kunti: ['manika', 1.02, { Cast_Upper: 0xe8e2d4, Cast_Lower: 0xe2dccc, Cast_Wrap: 0xd8d2c2 }],
  dhritarashtra: ['virata', 1.03, { Cast_Metal: 0x8a7a4a, Cast_Upper: 0x3a2a3a, Cast_Lower: 0xd8d0bc, Cast_Wrap: 0x4a2a2a }], sanjaya: ['girika', 1.0, { Cast_Upper: 0xd8ccb0, Cast_Lower: 0xe2d8c0, Cast_Wrap: 0x7a5a2a }],
  ila: ['youth', 1.17, { Cast_Upper: 0xb8553a, Cast_Lower: 0xd8c9a8, Cast_Wrap: 0xa01818 }], nakula: ['nakula', 1.0, { Cast_Upper: 0x3f5f8a, Cast_Lower: 0xd8cdb4, Cast_Wrap: 0x8a6a2a }],
  boy1: ['man', 0.74, { Cast_Upper: 0xb08a4a, Cast_Lower: 0xcbb890, Cast_Wrap: 0x7a4a2a }], boy2: ['man', 0.7, { Cast_Upper: 0x7a8a5a, Cast_Lower: 0xc8b898, Cast_Wrap: 0x5a3a2a }],
  bhima: ['bhima', 1.0, { Cast_Upper: 0x8a1f14, Cast_Lower: 0xd0b890, Cast_Wrap: 0xb8892f }], yudhishthira: ['yudhishthira', 1.0, { Cast_Upper: 0xe8dcc0, Cast_Lower: 0xf0e8d4, Cast_Wrap: 0xb8892f }],
  bhishma: ['elder', 1.0, { Cast_Metal: 0xd8dae0, Cast_Upper: 0xcfc4a8, Cast_Lower: 0xf0ece0, Cast_Wrap: 0xb8892f }], ghatotkacha: ['ghatotkacha', 1.24, { Cast_Lower: 0x3a2a30, Cast_Wrap: 0x7a1414, Cast_Leather: 0x2a1a14 }],
  drona: ['drona', 1.0, { Cast_Metal: 0xb89048, Cast_Upper: 0xc9b48a, Cast_Lower: 0xe8dcc0, Cast_Wrap: 0xd8a23a }],
  kripa: ['kripa', 1.0, { Cast_Metal: 0x8a8f98, Cast_Upper: 0x5a3040, Cast_Lower: 0x7a2f4a, Cast_Wrap: 0xe8dcc0 }], shalya: ['shalya', 1.0, { Cast_Metal: 0x9a8a5a, Cast_Upper: 0x2a4a3e, Cast_Lower: 0x2f5a4a, Cast_Wrap: 0xe8c468 }],
  child: ['boy', 0.78, { Cast_Upper: 0xe8c468, Cast_Lower: 0xe8dcc0, Cast_Wrap: 0xa01818 }], dhruva: ['man', 0.95, { Cast_Upper: 0x8a6a2a, Cast_Lower: 0xc8b898, Cast_Wrap: 0x5a3a2a }],
  mitra: ['man', 0.97, { Cast_Upper: 0x5a6a7a, Cast_Lower: 0xb8a888, Cast_Wrap: 0x4a3a2a }], vasu: ['soldier', 1.0, { Cast_Metal: 0xb08a3a, Cast_Upper: 0x8a2a1a, Cast_Lower: 0xc8a860, Cast_Wrap: 0xa01818 }],
  rival: ['soldier', 1.07, { Cast_Metal: 0x3a3a42, Cast_Upper: 0x3a2a2a, Cast_Lower: 0x6a2f2a, Cast_Wrap: 0x2a2a2a }], guard: ['soldier', 1.0, { Cast_Metal: 0xb08a4a, Cast_Upper: 0x7a3a22, Cast_Lower: 0xb0623a, Cast_Wrap: 0x8a2a1a }],
  hari: ['soldier', 1.0, { Cast_Metal: 0xb08a3a, Cast_Upper: 0x8a5a22, Cast_Lower: 0xc9a23a, Cast_Wrap: 0x6a1210 }], kanu: ['boy', 0.9, { Cast_Upper: 0xc9a23a, Cast_Lower: 0xcbb890, Cast_Wrap: 0x6a1210 }],
  kalinga: ['soldier', 1.0, { Cast_Metal: 0x4a4a52, Cast_Upper: 0x3a2420, Cast_Lower: 0x6a2f2a, Cast_Wrap: 0x1a1a1a }], kalingaking: ['shalya', 1.04, { Cast_Metal: 0xc9a23a, Cast_Upper: 0x5a1a1a, Cast_Lower: 0x6a1a1a, Cast_Wrap: 0xe8c468 }],
  satyaki: ['satyaki', 1.03, { Cast_Upper: 0x2f5a4a, Cast_Lower: 0xe0d4b8, Cast_Wrap: 0xc9a23a, Cast_Metal: 0xa8905a }], bhurishravas: ['shalya', 1.06, { Cast_Metal: 0x5a5a66, Cast_Upper: 0x3a2a4a, Cast_Lower: 0x4a2a5a, Cast_Wrap: 0xd8d0c0 }],
  son0: ['soldier', 0.98, { Cast_Metal: 0x9a8a5a, Cast_Upper: 0x2f4a40, Cast_Lower: 0xe0d4b8, Cast_Wrap: 0x2f5a4a }], son1: ['man', 0.96, { Cast_Upper: 0x2f5a4a, Cast_Lower: 0xd8cdb4, Cast_Wrap: 0xc9a23a }], son2: ['nakula', 0.97, { Cast_Upper: 0x3a6a52, Cast_Lower: 0xe0d4b8, Cast_Wrap: 0x8a6a2a }],
  sudha: ['youth', 1.14, { Cast_Upper: 0x2f5a4a, Cast_Lower: 0xd8c9a8, Cast_Wrap: 0xc9a23a }], chitra: ['boy', 0.84, { Cast_Upper: 0x2f5a4a, Cast_Lower: 0xcbb890, Cast_Wrap: 0xc9a23a }],
  sworn: ['soldier', 1.0, { Cast_Metal: 0x6a6048, Cast_Upper: 0xb8a878, Cast_Lower: 0xa89a6a, Cast_Wrap: 0x5a4a2a }], susharma: ['shalya', 1.04, { Cast_Metal: 0x8a7a4a, Cast_Upper: 0xb8a878, Cast_Lower: 0xa89a6a, Cast_Wrap: 0x7a1a14 }], satyajit: ['dhrishtadyumna', 1.0, { Cast_Upper: 0x1f4a5a, Cast_Lower: 0xe0d0a8, Cast_Wrap: 0x7a1a14, Cast_Metal: 0xb89a4a }], bhagadatta: ['virata', 1.04, { Cast_Metal: 0xc9a23a, Cast_Upper: 0x5a2a5a, Cast_Lower: 0xe8dcc0, Cast_Wrap: 0xc9a23a }],
  karna: ['karna', 1.04, { Cast_Metal: 0xd8b24a, Cast_Upper: 0x8a5a1a, Cast_Lower: 0xe8dcc0, Cast_Wrap: 0xa82a14 }],
  abhimanyu: ['abhimanyu', 1.0, { Cast_Metal: 0xc9a23a, Cast_Upper: 0x2a3f7a, Cast_Lower: 0xefe4c8, Cast_Wrap: 0xb01818 }], jayadratha: ['jayadratha', 1.03, { Cast_Metal: 0x9a9aa0, Cast_Upper: 0x3a2a4a, Cast_Lower: 0xc8b898, Cast_Wrap: 0x8a8a90 }], sumitra: ['visoka', 1.0, { Cast_Upper: 0x6a4a2a, Cast_Lower: 0xd8c9a8, Cast_Wrap: 0x2a3f7a }], roha: ['youth', 1.0, { Cast_Upper: 0x8a1f14, Cast_Lower: 0xc8b898, Cast_Wrap: 0x5a3a2a }],
  vetra: ['vetra', 1.02, { Cast_Metal: 0xb08a4a, Cast_Upper: 0x7a3a22, Cast_Lower: 0xb0623a, Cast_Wrap: 0x8a2a1a }], harita: ['harita', 0.98, { Cast_Upper: 0x4a4a32, Cast_Lower: 0x8a7a5a, Cast_Wrap: 0x3a2a1a }], kuvala: ['kuvala', 0.97, { Cast_Upper: 0xd8c9a8, Cast_Lower: 0xe0d4b8, Cast_Wrap: 0x2f4a6a }],
  shikhandi: ['shikhandi', 1.0, { Cast_Metal: 0xb89a4a, Cast_Upper: 0x7a1a14, Cast_Lower: 0xe0d0a8, Cast_Wrap: 0x1f4a5a }],
  iravan: ['iravan', 1.0, { Cast_Upper: 0x1f5a52, Cast_Lower: 0xe2d8c0, Cast_Wrap: 0xc9a23a, Cast_Metal: 0xb89a4a }], manika: ['manika', 1.0, { Cast_Upper: 0x3a5a4a, Cast_Lower: 0x8a9a80, Cast_Wrap: 0x2a3a34 }], alambusha: ['alambusha', 1.22, { Cast_Lower: 0x2a2228, Cast_Wrap: 0x4a1a4a, Cast_Leather: 0x1a1414 }], tura: ['man', 1.0, { Cast_Upper: 0x1f5a52, Cast_Lower: 0xcbb890, Cast_Wrap: 0x2a3a34 }],
  shankha: ['shankha', 1.0, { Cast_Upper: 0x2f4a6a, Cast_Lower: 0xe0d4b8, Cast_Wrap: 0xc9a23a, Cast_Metal: 0xb8a070 }], girika: ['girika', 0.95, { Cast_Upper: 0x8a7a5a, Cast_Lower: 0xbfae88, Cast_Wrap: 0x5a4a3a }], virata: ['virata', 1.0, { Cast_Metal: 0xb89a4a, Cast_Upper: 0x6a2a1e, Cast_Lower: 0xe6dcc4, Cast_Wrap: 0x2f4a6a }], arjuna_npc: ['arjuna', 1.0, {}],
  dhrishtadyumna: ['dhrishtadyumna', 1.04, { Cast_Upper: 0x7a1a14, Cast_Lower: 0xe0d0a8, Cast_Wrap: 0xc9a23a, Cast_Metal: 0xc9a23a }], visoka: ['visoka', 0.97, { Cast_Upper: 0x6a4a2a, Cast_Lower: 0xcbb890, Cast_Wrap: 0x8a1f14 }],
  vcaptain: ['soldier', 1.0, { Cast_Metal: 0x9a8a5a, Cast_Upper: 0x2f4a40, Cast_Lower: 0xe0d4b8, Cast_Wrap: 0x2f5a4a }], runner: ['man', 0.98, { Cast_Upper: 0x8a1f14, Cast_Lower: 0xcbb890, Cast_Wrap: 0x4a3a2a }],
  duhshasana: ['jayadratha', 1.03, { Cast_Metal: 0x9a7a3a, Cast_Upper: 0x3a1a2a, Cast_Lower: 0x5a2a1a, Cast_Wrap: 0xa8843a }],
  duryodhana: ['jayadratha', 1.05, { Cast_Metal: 0xe0b840, Cast_Upper: 0x5a1420, Cast_Lower: 0x7a1a1a, Cast_Wrap: 0xe8c468 }], sahadeva: ['nakula', 0.99, { Cast_Upper: 0x4a6a4a, Cast_Lower: 0xd8cdb4, Cast_Wrap: 0x8a6a2a }], dhruva: ['vetra', 0.98, { Cast_Metal: 0x4a4a52, Cast_Upper: 0x3a2420, Cast_Lower: 0x6a2f2a, Cast_Wrap: 0x1a1a1a }], kdriver: ['visoka', 1.0, { Cast_Upper: 0x5a2a20, Cast_Lower: 0xc8b890, Cast_Wrap: 0x2a1a14 }],
  indrasena: ['visoka', 1.0, { Cast_Upper: 0xd8c8a0, Cast_Lower: 0xe8dcc0, Cast_Wrap: 0xb8892f }], conchman: ['man', 1.0, { Cast_Upper: 0xe0d4b8, Cast_Lower: 0xd8c8a0, Cast_Wrap: 0xa82a14 }], mahout: ['man', 0.96, { Cast_Upper: 0x4a5a3a, Cast_Lower: 0xa89a6a, Cast_Wrap: 0x3a2a1a }],
  camp: ['man', 1.0, { Cast_Upper: 0xa87a4a, Cast_Lower: 0xcbb890, Cast_Wrap: 0x7a4a2a }],
};
const INTENT_TEXT = ['Come alongside', 'Hold here', 'Take us around', 'Bring me back', 'Let me down'];

export class Game {
  constructor({ renderer, scene, camera, input, ui, sound, settings }) {
    Object.assign(this, { renderer, scene, camera, input, ui, sound, s: settings });
    this.world = new World(scene, renderer, settings); this.cast = {}; this.runId = 0; this.waiters = []; this.time = 0; this.paused = false; this.fresh = true;
    this.player = new Human('arjuna', { name: 'arjuna' }); scene.add(this.player.group); this.player.onStep = () => this.sound.step(this.carrying ? 0.09 : 0.06);
    this.bow = asset('gandiva').clone(true); this.player.model.add(this.bow); this.player.group.updateMatrixWorld(true);
    { const pl = this.player; pl.setPose('bow'); pl.rig.rate = 1e6; pl.rig.apply(1); pl.rig.rate = 7; pl.group.updateMatrixWorld(true); const h = pl.rig.byName.middle_01_l.o; h.getWorldPosition(_a); this.bow.position.copy(pl.model.worldToLocal(_a)); this.bow.rotation.set(0.16, 0.25, 0.06); pl.rig.byName.hand_l.o.attach(this.bow); this.player.grip = { l: 1 }; }
    this.krishna = new Human('krishna', { name: 'krishna' }); scene.add(this.krishna.group); this.cast.krishna = this.krishna; this.cast.arjuna = this.player;
    this.chariot = new Chariot({ horses: 4, canopy: false }); scene.add(this.chariot.group); this.chariot.horses[1].onHoof = () => { if (this.chariot.speed > 1) this.sound.hoof(0.10 + Math.min(0.14, this.chariot.speed * 0.012)); };
    // reins: flat leather straps from the driver's fists to each bit, hanging in a shallow curve that pulls straighter at speed
    const rm = new THREE.MeshStandardMaterial({ color: 0x3a2414, roughness: 0.8, side: THREE.DoubleSide }), RN = 12; this.reins = this.chariot.horses.map(() => { const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(new Float32Array((RN + 1) * 6), 3)); const ix = []; for (let i = 0; i < RN; i++) ix.push(i * 2, i * 2 + 1, i * 2 + 2, i * 2 + 1, i * 2 + 3, i * 2 + 2); g.setIndex(ix); const l = new THREE.Mesh(g, rm); l.frustumCulled = false; l.castShadow = false; scene.add(l); return l; });
    this.riding = false; this.krishnaDrives = true; this.mode = 'foot'; this.camYaw = Math.PI; this.camPitch = 0.12; this.camDist = 4.4; this.cine = null; this.control = true; this.moveScale = 1; this.crouch = false;
    this.look = null; this.interacts = []; this.bounds = null; this.askCard = null; this.speaker = null; this.shake = 0; this.marker = this.makeMarker(); this.ambient = [];
    this.camPos = V(0, 3, 300); this.camLook = V(0, 1.5, 290); camera.position.copy(this.camPos);
  }
  makeMarker() {
    const g = new THREE.Group(), m = new THREE.Mesh(new THREE.CylinderGeometry(0.28, 0.28, 9, 14, 1, true), new THREE.MeshBasicMaterial({ color: 0xffe2a0, transparent: true, opacity: 0.1, depthWrite: false, side: THREE.DoubleSide, fog: false })); m.position.y = 4.5;
    const r = new THREE.Mesh(new THREE.RingGeometry(0.7, 0.9, 28), new THREE.MeshBasicMaterial({ color: 0xffe2a0, transparent: true, opacity: 0.6, depthWrite: false, fog: false })); r.rotation.x = -Math.PI / 2; r.position.y = 0.06; g.add(m, r); g.visible = false; this.scene.add(g); return g;
  }
  // ---------- script plumbing ----------
  cancelAll() { this.runId++; const w = this.waiters; this.waiters = []; w.forEach(r => r.reject(CANCEL)); }
  frame() { return new Promise((resolve, reject) => this.waiters.push({ resolve, reject })); }
  // pairs of men fighting hand to hand at the given spots, until the day's props are cleared
  melee(tag, spots) { const tok = this.meleeTok = {};
    spots.forEach(([x, z, yaw = 0], i) => { const sn = Math.sin(yaw) * 0.8, cs = Math.cos(yaw) * 0.8, m = [this.spawn(tag + 'a' + i, x - sn, z - cs, { role: 'guard' }), this.spawn(tag + 'b' + i, x + sn, z + cs, { role: 'rival' })];
      m[0].face(m[1].pos.x, m[1].pos.z); m[1].face(m[0].pos.x, m[0].pos.z); for (const h of m) { if (!h.spearProp) h.spearProp = this.give(h, 'spear'); h.setPose('spear'); }
      (async () => { try { await this.wait((i * 0.47) % 1.6); for (let k = i; this.meleeTok === tok; k++) { const a = m[k % 2], b = m[1 - k % 2]; a.setPose('windup'); await this.wait(0.7); a.setPose('strike'); b.setPose('brace'); await this.wait(0.6); a.setPose('spear'); b.setPose('spear'); await this.wait(0.5 + (i % 3) * 0.3); } } catch { } })(); });
    (this.dayProps ||= []).push(() => { if (this.meleeTok === tok) this.meleeTok = null; }); }
  async wait(sec) { let e = 0; while (e < sec) e += await this.frame(); }
  async until(pred) { while (!pred()) await this.frame(); }
  // ---------- cast ----------
  spawn(id, x, z, { face = null, pose = 'stand', role = id } = {}) {
    let h = this.cast[id]; if (!h) { const [kind, scale, tints, hid] = TINT[role]; h = this.cast[id] = new Human(kind, { scale, tints, name: id, hide: hid || null }); this.scene.add(h.group); h.ground = ground; }
    h.pos.set(x, ground(x, z), z); if (face) { h.face(face[0], face[1]); h.group.rotation.y = h.yaw; } h.setPose(pose); h.group.visible = true; return h;
  }
  elephant(x, z, { face = null, scale = 1, rider = null } = {}) {
    const e = new Elephant({ scale }); e.ground = ground; e.pos.set(x, ground(x, z), z); if (face) { e.face(...face); e.group.rotation.y = e.yaw; } this.scene.add(e.group); (this.elephants ||= []).push(e);
    e.onStep = () => { const d = e.pos.distanceTo(this.camera.position); if (d < 45) { this.sound.hoof(0.5 * (1 - d / 45)); if (d < 16 && e.speed > 3) this.shake = Math.max(this.shake, 0.18); } };
    if (rider) { e.rider = this.spawn(rider, x, z, { pose: 'sit', role: rider.replace(/\d+$/, '') }); e.rider.ground = null; e.rider.dy = -0.5; }
    return e;
  }
  despawn(...ids) { for (const id of ids) { const h = this.cast[id]; if (h && id !== 'krishna' && id !== 'arjuna') { this.scene.remove(h.group); delete this.cast[id]; } } }
  giveBow(h, scale = 0.94) {   // a plain war bow in the left hand, hung the way the player's is
    if (h.bowProp) return h.bowProp; const b = h.bowProp = asset('gandiva').clone(true); b.scale.multiplyScalar(scale); b.traverse(o => { if (o.isMesh) { o.material = o.material.clone(); o.material.color?.multiplyScalar(0.6); o.material.metalness = Math.min(o.material.metalness ?? 0, 0.3); } });
    h.model.add(b); const was = h.pose; h.setPose('bow'); h.rig.rate = 1e6; h.rig.apply(1); h.rig.rate = 7; h.group.updateMatrixWorld(true); h.rig.byName.middle_01_l.o.getWorldPosition(_a); b.position.copy(h.model.worldToLocal(_a)); b.rotation.set(0.16, 0.25, 0.06); h.rig.byName.hand_l.o.attach(b); h.grip = { l: 1 }; if (was) h.setPose(was); return b;
  }
  give(h, kind, low) {
    const m = { staff: [0.02, 1.25, 0x5a3a20, 0.2], mace: [0.03, 1.35, 0x2c2622, 0.42], spear: [0.02, 2.4, 0x4a3120, 0.6], sword: [0.014, 0.85, 0xc8c8d0, 0.3] }[kind], mesh = new THREE.Mesh(new THREE.CylinderGeometry(m[0], m[0], m[1], 12), new THREE.MeshStandardMaterial({ color: m[2], roughness: 0.6, metalness: kind === 'mace' ? 0.7 : 0 }));
    if (kind === 'mace') {   // a gada: a fluted bronze head turned on a lathe, with collars, a finial and a pommel
      const bronze = new THREE.MeshStandardMaterial({ color: 0xa87a34, roughness: 0.38, metalness: 1, envMapIntensity: 1.4 }), prof = [[0, -0.2], [0.05, -0.2], [0.062, -0.17], [0.05, -0.145], [0.085, -0.11], [0.135, -0.05], [0.15, 0.02], [0.135, 0.09], [0.09, 0.15], [0.05, 0.185], [0.058, 0.205], [0.03, 0.225], [0.022, 0.27], [0, 0.3]].map(v => new THREE.Vector2(v[0], v[1]));
      const lg = new THREE.LatheGeometry(prof, 40), q = lg.attributes.position; for (let i = 0; i < q.count; i++) { const x = q.getX(i), y = q.getY(i), z = q.getZ(i), r = Math.hypot(x, z); if (r > 0.07 && y > -0.13 && y < 0.17) { const k = 1 + 0.13 * Math.pow(Math.abs(Math.cos(Math.atan2(z, x) * 4)), 0.6) * Math.min(1, (r - 0.07) / 0.05); q.setX(i, x * k); q.setZ(i, z * k); } } lg.computeVertexNormals();
      const hd = new THREE.Mesh(lg, bronze); hd.position.y = 0.72; hd.castShadow = true; mesh.add(hd);
      for (const [y, r] of [[-0.66, 0.05], [-0.3, 0.036], [0.2, 0.04]]) { const c = new THREE.Mesh(new THREE.TorusGeometry(r, 0.012, 8, 20), bronze); c.rotation.x = Math.PI / 2; c.position.y = y; mesh.add(c); }
      const pm = new THREE.Mesh(new THREE.SphereGeometry(0.055, 14, 10), bronze); pm.position.y = -0.69; pm.scale.y = 0.8; mesh.add(pm);
    }
    if (kind === 'spear') {   // a leaf blade on a bronze socket, a bound grip, and a butt spike
      const iron = new THREE.MeshStandardMaterial({ color: 0x5e5c5a, roughness: 0.5, metalness: 1, envMapIntensity: 0.6 }), bronze = new THREE.MeshStandardMaterial({ color: 0xa87a34, roughness: 0.4, metalness: 1 });
      const bl = new THREE.Mesh(new THREE.LatheGeometry([[0, 0], [0.016, 0], [0.02, 0.05], [0.05, 0.14], [0.04, 0.26], [0.012, 0.4], [0, 0.44]].map(v => new THREE.Vector2(v[0], v[1])), 16), iron); bl.scale.z = 0.22; bl.position.y = 1.2; bl.castShadow = true; mesh.add(bl);
      const so = new THREE.Mesh(new THREE.CylinderGeometry(0.024, 0.03, 0.12, 12), bronze); so.position.y = 1.17; mesh.add(so);
      const bt = new THREE.Mesh(new THREE.ConeGeometry(0.024, 0.14, 10), bronze); bt.rotation.x = Math.PI; bt.position.y = -1.27; mesh.add(bt);
      const gr = new THREE.Mesh(new THREE.CylinderGeometry(0.026, 0.026, 0.3, 10), new THREE.MeshStandardMaterial({ color: 0x7a2418, roughness: 0.9 })); gr.position.y = -0.5; mesh.add(gr);
    }
    mesh.castShadow = true; h.group.updateMatrixWorld(true); const b = h.rig.byName.hand_r.o; b.getWorldPosition(_a); h.model.add(mesh); mesh.position.copy(h.model.worldToLocal(_a)); mesh.position.y += (low ? -m[3] * 0.9 : m[3]) / h.scale; mesh.rotation.z = (low ? 172 : -50) * Math.PI / 180; mesh.scale.setScalar(1 / h.scale); b.attach(mesh); return mesh;
  }
  // play a chapter as someone other than Arjuna; resetStage gives the body back
  playAs(id, x, z) {
    if (!this.arjuna) this.arjuna = this.player; if (this.player !== this.arjuna && this.player.group.name === id) return this.player;
    const h = this.spawn(id, x, z); h.ground = null; h.onStep = this.arjuna.onStep; this.arjuna.group.visible = false; this.player = h; this.riding = false; this.control = true;
    (this.dayProps ||= []).push(() => { this.player = this.arjuna; this.arjuna.group.visible = true; this.fovWarp = 0; }); return h;
  }
  resetStage() { this.world.noLitter = false;
    for (const f of this.dayProps || []) f(); this.dayProps = []; this.convo = null; for (const e of this.elephants || []) this.scene.remove(e.group); this.elephants = [];
    for (const id of Object.keys(this.cast)) this.despawn(id); for (const a of this.ambient) this.scene.remove(a.group); this.ambient = [];
    if (this.player) { this.player.seated = false; this.player.reach = null; this.player.lean = 0; } this.interacts = []; this.look = null; this.cine = null; this.riding = false; this.carrying = null; this.bounds = null; this.crouch = false; this.control = true; this.moveScale = 1; this.marker.visible = false; this.chariot.stop(); this.chariot.speed = 0;
    this.player.setPose('bow'); this.player.pitch = 0; this.player.dy = 0; this.bow.visible = true; this.ui.hideHud(); this.ui.setAsk(''); this.fresh = true; this.world.dustAmount = 0.3;
  }
  populateCamp() {
    if (this.ambient.length) return; const spots = [[-13, 214, 'stand'], [-14.2, 214.9, 'stand'], [-12.6, 215.8, 'stand'], [6, 211, 'stand'], [7.2, 211.8, 'stand'], [9, 205.5, 'work'], [-9, 206, 'stand'], [-10.2, 206.6, 'stand'], [-11, 198, 'stand'], [-12.3, 198.9, 'stand'], [-10.6, 199.6, 'stand'], [12, 194, 'work'], [17, 197.5, 'stand'], [18.2, 198.3, 'stand'], [-16, 190, 'work'], [9, 188, 'stand'], [10.1, 189, 'stand'], [-6, 277.5, 'sit'], [-7.4, 275.4, 'sit'], [12, 271.6, 'work'], [20, 241.4, 'sit'], [-18, 248.5, 'work'], [15, 251.6, 'work'], [-8, 215.5, 'sit'], [24.5, 213.2, 'stand'], [5, 204, 'stand'], [14, 201.5, 'work'],
      // knots of men round the evening fires, so the lanes between the tents are not empty
      [21.6, 242.6, 'sit'], [19, 243, 'sit'], [-9.5, 216.6, 'sit'], [-6.8, 217, 'stand'], [36, 250, 'sit'], [37.6, 251.4, 'sit'], [35.2, 252.2, 'stand'], [44, 228, 'work'], [46, 229.5, 'stand'], [-24, 262, 'sit'], [-25.6, 263.4, 'sit'], [30, 270, 'stand'], [31.3, 270.8, 'stand'],
      // the lanes that run down to the field: men at the last fires, at the carts and by the water jars
      [-12, 232, 'stand'], [-13.4, 232.8, 'stand'], [11, 224, 'work'], [26, 213.6, 'sit'], [23, 211.6, 'sit'], [-17, 251.6, 'sit'], [-19.6, 250.4, 'stand'], [-30, 236, 'work'], [33, 232, 'stand'], [34.2, 233.1, 'stand'], [-21, 206, 'stand'], [16, 262, 'work']];
    if (!this.campFires) { this.campFires = true; this.world.fire(36.9, 250.6); this.world.fire(-24.8, 262.6); }
    // a seated man sits on something: a split log laid across under his hips
    const logMat = new THREE.MeshStandardMaterial({ color: 0x6a5038, map: this.world.woodTex.map, normalMap: this.world.woodTex.normalMap, roughness: 0.9 }), endMat = new THREE.MeshStandardMaterial({ map: (() => { const c = document.createElement('canvas'); c.width = c.height = 128; const x = c.getContext('2d'); x.fillStyle = '#b08a5c'; x.fillRect(0, 0, 128, 128);
      for (let r = 60; r > 2; r -= 3.2) { x.strokeStyle = `rgba(74,48,24,${0.25 + 0.3 * Math.abs(Math.sin(r * 1.7))})`; x.lineWidth = 0.8 + Math.abs(Math.sin(r)) * 1.2; x.beginPath(); x.ellipse(62 + Math.sin(r) * 2, 66, r, r * 0.94, 0, 0, 6.3); x.stroke(); }
      x.strokeStyle = '#3a2614'; x.lineWidth = 7; x.beginPath(); x.arc(64, 64, 61, 0, 6.3); x.stroke(); x.strokeStyle = 'rgba(40,24,10,0.6)'; x.lineWidth = 1.2; for (const a of [0.4, 2.1, 3.9, 5.2]) { x.beginPath(); x.moveTo(64, 64); x.lineTo(64 + Math.cos(a) * 50, 64 + Math.sin(a) * 50); x.stroke(); }
      const tx = new THREE.CanvasTexture(c); tx.colorSpace = THREE.SRGBColorSpace; return tx; })(), roughness: 0.95 });   // sawn ends show the growth rings and drying cracks
    const seat = h => { const g = new THREE.Mesh(new THREE.CylinderGeometry(0.15 + (h.pos.x * 7 % 1 + 1) % 1 * 0.03, 0.17, 1.0 + (h.pos.z * 3 % 1 + 1) % 1 * 0.5, 24, 1), [logMat, endMat, endMat]); g.castShadow = g.receiveShadow = true; g.visible = false; this.scene.add(g); (this.dayProps ||= []).push(() => this.scene.remove(g));
      // laid once the sit pose has settled, across under the pelvis, its top just under the backs of the thighs
      setTimeout(() => { let pv = null; h.model.traverse(o => { if (o.isBone && o.name === 'pelvis') pv = o; }); const p = new THREE.Vector3(); if (pv) pv.getWorldPosition(p); else p.copy(h.pos); g.rotation.set(0, h.yaw, Math.PI / 2, 'YXZ'); g.position.set(p.x + Math.sin(h.yaw) * 0.08, Math.max(h.pos.y + 0.17, p.y - 0.40), p.z + Math.cos(h.yaw) * 0.08); g.visible = true; }, 1200); };
    spots.forEach(([x, z, pose], i) => { const [kind, sc, tn] = i % 3 === 2 ? TINT.guard : TINT.camp, h = new Human(kind, { scale: sc * (0.95 + (i % 4) * 0.03), tints: { ...tn, Cast_Upper: [0xa87a4a, 0x7a6a8a, 0x8a5a3a, 0x6a7a5a][i % 4] } }); h.pos.set(x, ground(x, z), z); h.yaw = h.group.rotation.y = i * 1.7; h.setPose(pose); if (pose === 'sit') { h.dy = -0.52; seat(h); } this.scene.add(h.group); this.ambient.push(h); });
    const routes = [[[-3, 282], [-3, 222]], [[6, 230], [22, 262]], [[-20, 240], [10, 208]], [[28, 206], [-26, 212]], [[-34, 226], [-8, 262]]];
    routes.forEach((r, i) => { const [kind, sc, tn] = TINT[i === 1 ? 'guard' : 'camp'], h = new Human(kind, { scale: sc, tints: tn }); h.ground = ground; h.pos.set(r[0][0], 0, r[0][1]); let k = 1; const go = () => { h.walkTo = { x: r[k][0], z: r[k][1], speed: 1.25, done: () => { k = 1 - k; setTimeout(go, 1500 + i * 900); } }; }; go(); this.scene.add(h.group); this.ambient.push(h); });
  }
  // ---------- placement ----------
  placePlayer(x, z, yaw = Math.PI) { this.riding = false; this.player.seated = false; this.player.pos.set(x, ground(x, z), z); this.player.yaw = this.player.group.rotation.y = yaw; this.camYaw = yaw; this.camPitch = 0.12; this.snapCam = true; }
  placeChariot(x, z, yaw = Math.PI) { const c = this.chariot; c.stop(); c.speed = 0; c.pos.set(x, ground(x, z), z); c.yaw = yaw; c.group.rotation.y = yaw; c.group.updateMatrixWorld(true); }
  mount(snap = true) { this.riding = true; this.player.setPose('bow'); this.player.speed = 0; if (snap) { this.camYaw = this.chariot.yaw; this.camPitch = 0.1; this.snapCam = true; } }
  dismount(side = -1) { const c = this.chariot; this.riding = false; const x = c.pos.x + Math.cos(c.yaw) * 1.9 * -side - Math.sin(c.yaw) * 1.2, z = c.pos.z - Math.sin(c.yaw) * 1.9 * -side - Math.cos(c.yaw) * 1.2; this.player.pos.set(x, ground(x, z), z); this.player.yaw = c.yaw; }
  // ---------- dialogue ----------
  async say(key, { hold = 0, who = null } = {}) {
    if (this.ui.titling) await this.ui.titling;   // the chapter title clears before anyone speaks: it lay across the speakers' faces
    const ln = lines[key] || {}, sp = who || ln.speaker, text = t(key), actor = this.cast[sp === 'child' ? 'child' : sp]; this.speaker = actor || null; if (actor) actor.talking = true; if (actor && actor !== this.player) this.convo = actor; this.sayT = 0;
    const src = ln.source ? `${ln.kind === 'paraphrase' ? 'Paraphrase' : 'After'} · ${ln.source.replace(/^BG /, 'Bhagavad Gita ')}` : '';
    let dur = (1.3 + text.length * 0.058) * this.s.textSpeed + hold, e = 0;
    // draft synthetic voice for the line, where one exists; the line holds until it has been spoken
    let vo = null;
    if (voiced[key] && getLang() === 'en' && this.s.volVoice > 0 && (this.s.gameSpeed || 1) <= 1.5) {
      vo = new Audio(`voice/en/${key}.mp3`); vo.volume = Math.min(1, this.s.volMaster * this.s.volVoice); let over = false;
      const d0 = dur; dur = Math.max(dur, 30);
      vo.onended = () => { over = true; }; vo.onerror = () => { dur = d0; }; vo.play().catch(() => { dur = d0; });
      this.voEnd = () => over;
    } else this.voEnd = null; this.input.consume('interact');
    this.ui.showSub(sp ? t('Speaker.' + sp) : '', text, src, this.s.autoAdvance ? '' : `${this.input.label('interact')} · continue`);
    while (true) { e += await this.frame(); if (e > 0.35 && this.input.consume('interact')) break; if (this.s.autoAdvance && (e > dur || (vo && this.voEnd() && e > 0.8))) break; }
    if (vo) vo.pause();
    this.ui.hideSub(); if (this.speaker) this.speaker.talking = false; this.speaker = null; await this.wait(0.12);
  }
  async sayAll(keys) { for (const k of keys) await this.say(k); }
  async choose(question, options) { const id = this.runId; this.control = false; this.ui.setPrompt(); try { return await this.ui.choose(question, options, () => id !== this.runId); } catch { throw CANCEL; } finally { this.control = true; } }
  objective(key, hintKey) { this.ui.setObjective(key ? t(key) : '', ''); this.hintKey = hintKey; this.hintAt = this.time + 40; }
  // Walk to a place and press interact. Shows a soft marker (and a stronger one when navigation assist is on).
  async reach(x, z, { radius = 2.2, prompt = '', auto = false, marker = true } = {}) {
    this.marker.position.set(x, ground(x, z), z); this.marker.visible = marker; this.navTarget = V(x, 0, z);
    try {
      while (true) {
        await this.frame(); const d = Math.hypot(this.player.pos.x - x, this.player.pos.z - z);
        if (d < radius) { if (auto) return; this.ui.setPrompt('interact', prompt); if (this.input.consume('interact')) return; } else this.ui.setPrompt();
      }
    } finally { this.marker.visible = false; this.navTarget = null; this.ui.setPrompt(); }
  }
  async npcWalk(h, x, z, speed = 1.5) { await new Promise((res, rej) => { h.walkTo = { x, z, speed, done: res }; this.waiters.push({ resolve: () => { }, reject: rej }); }); }
  shot(pos, look, { fov = 38 } = {}) { this.cine = { pos: V(...pos), look: V(...look), fov }; this.snapCam = true; }
  head(h, out = V()) { h.group.updateMatrixWorld(true); return h.rig.byName.head.o.getWorldPosition(out).setY(out.y + 0.08); }
  // Two people in profile. `toward` picks which side the camera stands on (defaults to the sun side so faces are lit).
  twoShot(a, b, { dist = 3.4, fov = 32, toward = null, up = 0.05, drift = 0.04, stand = null, low = 0.2, close = false } = {}) {
    if (stand && a === this.player) { a.pos.set(stand[0], ground(stand[0], stand[1]), stand[1]); a.group.position.copy(a.pos); a.face(b.pos.x, b.pos.z); a.group.rotation.y = a.yaw; b.face(a.pos.x, a.pos.z); }
    { const dx = a.pos.x - b.pos.x, dz = a.pos.z - b.pos.z, L = Math.hypot(dx, dz); if (!close && L > 0.05 && L < 1.3 && a === this.player && !this.riding) { a.pos.x = b.pos.x + dx / L * 1.3; a.pos.z = b.pos.z + dz / L * 1.3; a.pos.y = ground(a.pos.x, a.pos.z); a.group.position.copy(a.pos); } }
    const ha = this.head(a), hb = this.head(b), mid = ha.clone().add(hb).multiplyScalar(0.5), d = hb.clone().sub(ha).setY(0).normalize(), perp = V(-d.z, 0, d.x), pref = toward || this.world.sunDir;
    if (perp.dot(pref) < 0) perp.negate(); mid.lerpVectors(ha, hb, 0.58); const pos = mid.clone().addScaledVector(perp, dist * 0.93).addScaledVector(d, -dist * 0.36); pos.y += up; pos.y = Math.max(pos.y, ground(pos.x, pos.z) + 0.4);
    mid.y -= low; this.cine = { pos, look: mid, fov, drift: d.clone().multiplyScalar(drift) }; this.snapCam = true; this.clearPole();
  }
  // Over `from`'s shoulder at `to`.
  overShot(from, to, { back = 1.3, side = 0.75, fov = 30, toward = null, up = 0.22 } = {}) {
    const hf = this.head(from), ht = this.head(to), d = hf.clone().sub(ht).setY(0).normalize(), perp = V(-d.z, 0, d.x), pref = toward || this.world.sunDir; if (perp.dot(pref) < 0) perp.negate();
    const pos = hf.clone().addScaledVector(d, back).addScaledVector(perp, side); pos.y += up; this.cine = { pos, look: ht.clone(), fov, drift: perp.clone().multiplyScalar(0.03) }; this.snapCam = true; this.clearPole();
  }
  // The standard's pole stands at the car's rear corner; swing a staged camera round its subject until the pole is out of the line of sight.
  clearPole() {
    const k = this.cine, c = this.chariot; if (!k || !c) return; c.group.updateMatrixWorld(true); const p = V(-0.62, 0, -0.92).applyMatrix4(c.group.matrixWorld), o = k.pos.clone().sub(k.look);
    const blocked = q => { const ax = k.look.x - q.x, az = k.look.z - q.z, L = Math.hypot(ax, az) || 1, px = p.x - q.x, pz = p.z - q.z, t = (px * ax + pz * az) / L; if (t < 0.15 || t > L + 3) return false; const d = Math.abs(px * az - pz * ax) / L; return d < 0.1 + t * Math.tan(k.fov * 0.5 * Math.PI / 180) * 1.5; };
    if (!blocked(k.pos)) return;
    for (const a of [0.2, -0.2, 0.4, -0.4, 0.6, -0.6, 0.85, -0.85, 1.1, -1.1]) { const q = o.clone().applyAxisAngle(V(0, 1, 0), a).add(k.look); if (!blocked(q)) { k.pos.copy(q); return; } }
  }
  endShot() { this.cine = null; this.snapCam = true; }
  // ---------- recognition ----------
  // targets: [{id, at: Vector3|()=>Vector3}] ; returns when `done()` is true. onKnow(id) is called once per recognised person.
  async recognise(targets, { onKnow, done, known = new Set(), prompt = null }) {
    this.look = { targets, known, sel: '', dwell: 0 }; let busy = false;
    try {
      while (!done()) {
        const dt = await this.frame(); if (busy) continue; const cands = this.candidates(targets);
        if (this.input.consume('cycle')) core.lookCycle(cands, 1);
        const r = core.look(dt, cands); this.look.sel = r.selected; this.look.dwell = known.has(r.selected) ? 1 : r.dwell;
        if (r.selected && (r.recognised || (this.s.assist === 0 && r.dwell >= 1)) && !known.has(r.selected)) { known.add(r.selected); busy = true; this.sound.bell(0, 1320); await onKnow?.(r.selected); busy = false; }
        if (prompt) this.ui.setPrompt(prompt[0], prompt[1]());
      }
    } finally { this.look = null; core.lookRelease(); this.ui.setReticle(false); this.ui.setPrompt(); }
  }
  candidates(targets) {
    this.camera.getWorldDirection(_a); const out = [];
    for (const tg of targets) { const p = typeof tg.at === 'function' ? tg.at() : tg.at; _b.copy(p).sub(this.camera.position); const d = _b.length(); out.push({ id: tg.id, angle: _b.normalize().angleTo(_a) * 180 / Math.PI, distance: d, los: true }); }
    return out;
  }
  // ---------- Krishna: the request channel ----------
  // The world decides the verdict; the card always shows what Krishna is doing about it.
  async request(intent, target, label, { verdict = 0, reason = '' } = {}) {
    const r = core.ask(intent, target, this.time, verdict, reason); this.askReq = r; this.showAsk(label, r.state, r.reason); return r;
  }
  showAsk(label, state, reason) {
    const st = { Pending: 'Heard', Accepted: 'Accepted', Progressing: 'Under way', Deferred: 'Not yet', Completed: 'Done', Failed: 'Cannot', Superseded: 'Changed' }[state] || state;
    this.ui.setAsk(`<div class="k">Krishna · ${label}</div><div class="st">${st}${reason ? ' — ' + reason : ''}</div>`); clearTimeout(this._askT); if (state === 'Completed' || state === 'Failed') this._askT = setTimeout(() => this.ui.setAsk(''), 3500);
  }
  async driveTo(points, { speed = 9, req = null, label = '' } = {}) {
    if (req) { core.askProgress(req.id); this.showAsk(label, 'Progressing'); }
    await new Promise((res, rej) => { this.chariot.drive(points, { speed, done: res }); this.waiters.push({ resolve: () => { }, reject: rej }); });
    if (req) { core.askComplete(req.id); this.showAsk(label, 'Completed'); }
  }
  // ---------- the exchange: read the body, answer in the window ----------
  async exchange(pattern, { rival = null, first = false, hints = {}, allowSkip = true, onBeat = null } = {}) {
    const names = { brace: 'Brace', evade: 'Step aside', act: 'Act', call: 'Call' }, keyOf = { brace: 'brace', evade: 'evade', act: 'interact', call: 'call' };
    core.exStart(pattern, this.s.assist, first); this.inExchange = true; let slow = 0, fb = null, fbT = 0, winT = -1, res = null; const max = 3, prevControl = this.control; this.control = false; this.player.speed = 0;
    const winMs = Math.max(first ? 700 : 0, [900, 450, 300][this.s.assist]);
    try {
      while (true) {
        const dt = await this.frame(); if (slow > 0) slow -= dt;
        for (const a of ['brace', 'evade', 'act', 'call']) if (this.input.consume(keyOf[a])) { core.exPress(a); this.player.setPose(a === 'evade' ? 'evade' : 'brace'); this.poseT = 0.45; }
        if (this.input.consume('stillness') && core.exStillness()) { slow = 2.4; this.sound.tone(196, 1.6, { gain: 0.1 }); }
        const r = core.exTick(dt * 1000 * (slow > 0 ? 0.4 : 1) * (this.s.gameSpeed || 1)); const cur = pattern[Math.min(r.beat, pattern.length - 1)];
        for (const e of r.events) {
          if (e.kind === 'cue') { this.sound.cue(); rival?.setPose('windup'); winT = -1; onBeat?.(e.beat, 'cue'); }
          if (e.kind === 'window') { winT = 0; rival?.setPose('strike'); this.sound.whoosh(); onBeat?.(e.beat, 'window'); }
          if (e.kind === 'graded') { fb = e.grade; fbT = 0.9; winT = -1; rival?.setPose('spear'); if (e.grade === 'clean') { this.sound.clean(); this.sound.clash(); } else if (e.grade === 'imperfect') this.sound.clash(); else { this.sound.thud(); this.shake = 0.5; this.input.rumble(200, 0.9); } onBeat?.(e.beat, e.grade); }
          if (e.kind === 'staggered') { this.player.setPose('slump'); this.poseT = 1.0; }
          if (e.kind === 'stillness') this.sound.bell(0, 880);
        }
        if (this.poseT > 0 && (this.poseT -= dt) <= 0) this.player.setPose(this.carrying ? 'support' : 'bow');
        if (winT >= 0) winT += dt * 1000 * (slow > 0 ? 0.4 : 1); fbT -= dt;
        const showKey = this.s.assist < 2 || first, key = `<kbd>${this.input.label(keyOf[cur.answer])}</kbd>${names[cur.answer]}` + (cur.choice && cur.partial ? ` &nbsp; <kbd>${this.input.label(keyOf[cur.partial])}</kbd>${names[cur.partial]}` : '');   // a beat marked choice shows both answers: which one is right is the player's to read
        let act = '', cls = ''; if (fbT > 0) { act = { clean: 'Clean', imperfect: 'Held, barely', missed: 'Struck' }[fb]; cls = fb; } else if (r.phase === 'response') { act = showKey ? key : '!'; cls = 'now'; } else if (r.phase === 'anticipation') act = showKey ? `<span style="opacity:.55">${key}</span>` : ''; else if (r.phase === 'staggered') act = 'Breathe';
        this.ui.setEx({ cue: r.phase === 'anticipation' || r.phase === 'response' ? (hints[cur.cue] || cur.cue) : '', act, cls, bar: winT >= 0 ? 1 - Math.min(1, winT / winMs) : 0, composure: r.composure, max, still: r.stillness ? `<kbd>${this.input.label('stillness')}</kbd>Stillness — let it slow` : (slow > 0 ? 'Stillness' : (r.skipOffered && allowSkip ? `<kbd>${this.input.label('skip')}</kbd>Let this pass` : '')) });
        if (r.skipOffered && allowSkip && this.input.consume('skip')) { res = { skipped: true, clean: r.clean, staggers: r.staggers }; break; }
        if (r.finished) { res = { skipped: false, clean: r.clean, staggers: r.staggers, total: pattern.length }; break; }
      }
    } finally { this.ui.setEx(null); this.inExchange = false; this.control = prevControl; rival?.setPose('spear'); this.player.setPose(this.carrying ? 'support' : 'bow'); }
    return res;
  }
  // ---------- per-frame ----------
  update(dt) {
    this.time += dt; const inp = this.input, pl = this.player, c = this.chariot, cam = this.camera;
    const lk = (this.cine && !this.cine.free) ? { x: 0, y: 0 } : inp.takeLook(dt); this.camYaw -= lk.x; this.camPitch = Math.max(this.riding ? -0.22 : -0.5, Math.min(this.riding ? 0.5 : 0.9, this.camPitch + lk.y));
    c.update(dt, ground, cam.position);
    if (this.riding) {
      c.group.updateMatrixWorld(true); c.seat('rider', pl.pos); pl.yaw = c.yaw; pl.speed = 0; let d = this.camYaw - c.yaw; d = Math.atan2(Math.sin(d), Math.cos(d)); pl.lookYaw = Math.max(-1.1, Math.min(1.1, d));
      pl.model.rotation.z = c.group.rotation.z; if (this.inExchange !== true && pl.pose !== 'slump' && pl.pose !== 'sit') pl.setPose(c.speed > 4 ? 'rail' : 'bow');
    } else if (this.control && !this.cine) {
      const mv = inp.move(), l = Math.hypot(mv.x, mv.y), max = (this.carrying ? 1.7 : this.crouch ? 2.0 : 3.9) * this.moveScale;
      if (l > 0.1) { const ang = this.camYaw + Math.atan2(-mv.x, mv.y); pl.yaw = ang; const sp = max * Math.min(1, l); let nx = pl.pos.x + Math.sin(ang) * sp * dt, nz = pl.pos.z + Math.cos(ang) * sp * dt;
        for (const [cx, cz, r] of this.world.colliders) { const dx = nx - cx, dz = nz - cz, d = Math.hypot(dx, dz), rr = r + 0.35; if (d < rr && d > 0.001) { nx = cx + dx / d * rr; nz = cz + dz / d * rr; } }
        for (const h of Object.values(this.cast)) if (h !== pl && h !== this.carrying && h.group.visible) { const dx = nx - h.pos.x, dz = nz - h.pos.z, d = Math.hypot(dx, dz); if (d < 0.6 && d > 0.001) { nx = h.pos.x + dx / d * 0.6; nz = h.pos.z + dz / d * 0.6; } }
        { const dx = nx - c.pos.x, dz = nz - c.pos.z, d = Math.hypot(dx, dz); if (d < 1.5 && d > 0.001) { nx = c.pos.x + dx / d * 1.5; nz = c.pos.z + dz / d * 1.5; } }
        if (this.bounds) { const b = this.bounds(nx, nz); nx = b[0]; nz = b[1]; }
        pl.pos.x = nx; pl.pos.z = nz; pl.speed = sp; } else pl.speed = 0;
      pl.pos.y = ground(pl.pos.x, pl.pos.z); pl.lookYaw = 0; pl.model.rotation.z = 0; pl.dy = this.crouch ? -0.28 : 0; if (this.crouch && pl.pose === 'bow') pl.rig.add.spine_01 = [30, 0, 0];
    } else if (!this.riding) { if (!pl.walkTo) pl.speed = 0; if (!pl.seated) pl.pos.y = ground(pl.pos.x, pl.pos.z); }
    if (this.krishnaDrives) { c.group.updateMatrixWorld(true); c.seat('driver', this.krishna.pos); this.krishna.yaw = c.yaw + (this.krishnaYawOff || 0); this.krishna.setPose(this.krishnaPose || 'reins'); this.krishna.grip = this.krishnaPose ? null : { l: 1, r: 1 }; this.krishna.gripFwd = !this.krishnaPose; this.krishna.lookYaw = this.krishnaLook || 0; }
    if (this.carrying) { const m = this.carrying, y = pl.group.rotation.y; m.pos.set(pl.pos.x + Math.cos(y) * 0.42, pl.pos.y, pl.pos.z - Math.sin(y) * 0.42); m.yaw = y; m.speed = pl.speed; m.setPose('leaning'); }
    // whole-figure culling: the skinned meshes themselves are never frustum-culled (their bounds do not follow the pose)
    cam.updateMatrixWorld(); _pv.multiplyMatrices(cam.projectionMatrix, cam.matrixWorldInverse); _fr.setFromProjectionMatrix(_pv);
    const seen = (p, r, far = 170) => { _sp.center.copy(p); _sp.center.y += 1; _sp.radius = r; return p.distanceToSquared(cam.position) < far * far && _fr.intersectsSphere(_sp); };
    for (const h of Object.values(this.cast)) h.model.visible = seen(h.pos, 5); for (const h of this.ambient) h.model.visible = seen(h.pos, 5);
    for (const fl of this.world.flags) { const near = Math.hypot(fl.position.x - cam.position.x, fl.position.z - cam.position.z) < 3.6 && Math.abs(fl.rotation.z) < 0.5; if (near && fl.visible) { fl.visible = false; fl.userData.hid = true; } else if (!near && fl.userData.hid) { fl.visible = true; fl.userData.hid = false; } }   // a planted standard right at the lens stood as a bar down the frame
    c.ghostStaff(cam.position); for (const k of [c, ...Object.values(this.world.kuruCars || {})]) { const v = seen(k.pos, 12, 240); k.model.visible = v; for (const hs of k.horses) hs.model.visible = v; }
    pl.update(dt); for (const h of Object.values(this.cast)) if (h !== pl) h.update(dt, cam.position);
    for (const pl of new Set([this.player, ...Object.values(this.cast)])) { const sp = pl?.spearProp; if (sp?.userData.upright && sp.visible) { pl.group.updateMatrixWorld(true); sp.parent.getWorldQuaternion(_q).invert(); sp.quaternion.copy(_q).multiply(_q2.setFromEuler(_e.set(0.05, 0, -0.04))); sp.position.set(0, 0.1, 0).applyQuaternion(_q).divideScalar(pl.scale || 1); } }   // a carried spear stands upright in the hand, out of the conversation frame
    for (const h of this.ambient) h.update(dt, cam.position);
    for (const e of this.elephants || []) { e.model.visible = seen(e.pos, 9, 700); e.update(dt, cam.position); const r = e.rider; if (r) r.model.visible = e.model.visible && e.group.visible; if (r && !r.thrown) { e.group.updateMatrixWorld(true); _a.set(0, 3.16, -0.15).applyMatrix4(e.model.matrixWorld); r.pos.copy(_a); r.yaw = e.group.rotation.y; if (e.fallK > 0.55) { r.thrown = true; r.setPose('lie'); r.pitch = -Math.PI / 2; r.dy = 0.2; r.pos.set(_a.x + e.side * Math.cos(e.group.rotation.y) * 1.2, ground(_a.x, _a.z), _a.z); r.ground = null; } } }
    // reins from Krishna's hands to the bits
    const kh = this.krishna.rig.byName; this.reins.forEach((ln, i) => { const p = ln.geometry.attributes.position; if (!this.krishnaDrives) { ln.visible = false; return; } ln.visible = true; if (this.krishnaPose) _a.set(0.27 + (i - 1.5) * 0.025, 1.675, 0.71).applyMatrix4(c.group.matrixWorld); /* turned to speak, he has hitched the reins over the front rail */ else kh[i < 2 ? 'middle_01_l' : 'middle_01_r'].o.getWorldPosition(_a); c.horses[i].rig.byName.b_nose.o.getWorldPosition(_b); _b.y += 0.1;
      const dx = _b.x - _a.x, dz = _b.z - _a.z, L = Math.hypot(dx, dz) || 1, wx = -dz / L * 0.014, wz = dx / L * 0.014, sag = 0.2 / (1 + Math.abs(c.speed) * 0.25), n = p.count / 2 - 1;
      for (let j = 0; j <= n; j++) { const t = j / n, x = _a.x + dx * t, z = _a.z + dz * t, y = _a.y + (_b.y - _a.y) * t - Math.sin(t * Math.PI) * sag; p.setXYZ(j * 2, x - wx, y, z - wz); p.setXYZ(j * 2 + 1, x + wx, y, z + wz); } p.needsUpdate = true; ln.geometry.computeVertexNormals(); });
    if (this.camFollow && this.riding) { const y = this.chariot.yaw; if (this._fy != null) this.camYaw += Math.atan2(Math.sin(y - this._fy), Math.cos(y - this._fy)); this._fy = y; } else this._fy = null;   // on a long drive the view turns with the car
    this.updateCamera(dt); this.world.focus = this.riding ? c.pos : pl.pos; this.world.update(dt, cam);
    // HUD: reticle, objective hint, nav assist
    if (this.look && this.cine) this.ui.setReticle(false); else if (this.look) { const s = this.look.sel, known = s && this.look.known.has(s); this.ui.setReticle(true, s ? (known ? core.label(s) : (this.look.dwell > 0.05 ? '…' : '')) : '', s ? this.look.dwell : 0, !!known); }
    if (this.hintKey && (this.time > this.hintAt || inp.consume('hint'))) { this.ui.setObjective(this.ui.objective.querySelector('.o')?.textContent || '', t(this.hintKey)); this.hintKey = null; }
    if (this.navTarget && this.s.navAssist) { this.marker.children[0].material.opacity = 0.3 + 0.12 * Math.sin(this.time * 3); this.marker.children[0].scale.set(1.6, 3, 1.6); } else { this.marker.children[0].material.opacity = 0.09; this.marker.children[0].scale.set(1, 1, 1); } { const md = Math.hypot(this.camera.position.x - this.marker.position.x, this.camera.position.z - this.marker.position.z); this.marker.children[0].material.opacity *= Math.min(1, Math.max(0, (md - 2.5) / 6)); }
    const w = this.waiters; this.waiters = []; for (const r of w) r.resolve(dt);
  }
  updateCamera(dt) {
    const cam = this.camera, pl = this.player; let fov = 55;
    if (this.cine) { _a.copy(this.cine.pos); _b.copy(this.cine.look); fov = this.cine.fov; if (this.cine.drift && !this.s.reduceMotion) { const c = this.cine, L = c.drift.length() || 1, left = Math.max(0, 0.4 - (c.drifted || 0)), st = Math.min(left, L * dt * Math.min(1, left / 0.15)); c.drifted = (c.drifted || 0) + st; c.pos.addScaledVector(c.drift, st / L); } if (this.cine.track) _b.copy(this.cine.track()); }
    else if (this.riding) {
      const c = this.chariot; _c.set(0.35, 2.7, -0.5).applyMatrix4(c.group.matrixWorld); const d = 3.3, cp = Math.cos(this.camPitch);
      _a.set(_c.x - Math.sin(this.camYaw) * cp * d, _c.y + Math.sin(this.camPitch) * d * 0.5 + 0.1, _c.z - Math.cos(this.camYaw) * cp * d); _b.set(_c.x + Math.sin(this.camYaw) * 30, _c.y - Math.sin(this.camPitch) * 30 + 1.5, _c.z + Math.cos(this.camYaw) * 30); fov = 58;
    } else {
      const cp = Math.cos(this.camPitch), d = this.camDist * (this.carrying ? 1.1 : 1), sx = Math.cos(this.camYaw) * -0.55, sz = Math.sin(this.camYaw) * 0.55, hy = (this.crouch ? 1.25 : 1.55) * pl.scale;
      _b.set(pl.pos.x + sx, pl.pos.y + hy, pl.pos.z + sz); _a.set(_b.x - Math.sin(this.camYaw) * cp * d, _b.y + Math.sin(this.camPitch) * d, _b.z - Math.cos(this.camYaw) * cp * d);
      _a.y = Math.max(_a.y, ground(_a.x, _a.z) + 0.35); _b.addScaledVector(_c.set(Math.sin(this.camYaw), 0, Math.cos(this.camYaw)), 2).y += 0.1;
      // a spoken line between two people standing close is framed as a conversation: over the listener's shoulder onto the speaker's face.
      // Moving, or moving the camera, gives the view straight back.
      const o = this.convo, sp = this.speaker; this.sayT = sp && pl.speed < 0.05 && Math.abs(this.camYaw - (this._lcy ?? this.camYaw)) < 1e-4 ? (this.sayT || 0) + dt : 0; this._lcy = this.camYaw;
      if (sp && o && o.group.visible && this.sayT > 0.25 && !this.carrying) { const dx = o.pos.x - pl.pos.x, dz = o.pos.z - pl.pos.z, dd = Math.hypot(dx, dz);
        if (dd > 0.8 && dd < 7) { const ux = dx / dd, uz = dz / dd, from = sp === pl ? o : pl, to = sp === pl ? pl : o, sg = sp === pl ? -1 : 1, hf = 1.5 * from.scale, ht = 1.56 * to.scale;
          _b.set(to.pos.x, to.pos.y + ht, to.pos.z); _a.set(from.pos.x - sg * ux * 0.85 + uz * 0.55, from.pos.y + hf + 0.16, from.pos.z - sg * uz * 0.85 - ux * 0.55); _a.y = Math.max(_a.y, ground(_a.x, _a.z) + 0.5); fov = 34; this.talkCam = true;
          pl.yaw = Math.atan2(dx, dz); if (!o.walkTo) { let d = Math.atan2(-dx, -dz) - o.group.rotation.y; d = Math.atan2(Math.sin(d), Math.cos(d)); o.lookYaw = Math.max(-1, Math.min(1, d)); } } }
    }
    const cut = this.snapCam, k = this.snapCam ? 1 : Math.min(1, dt * (this.cine ? 3 : this.talkCam ? 4 : 14)); this.talkCam = false; this.snapCam = false; this.camPos.lerp(_a, k); this.camLook.lerp(_b, k); cam.position.copy(this.camPos);
    if (this.shake > 0 && !this.s.reduceMotion) { this.shake -= dt * 1.6; cam.position.x += (Math.random() - 0.5) * 0.12 * this.shake; cam.position.y += (Math.random() - 0.5) * 0.12 * this.shake; }
    cam.lookAt(this.camLook); if (cut) { for (const h of Object.values(this.cast)) h.model.visible = true; for (const h of this.ambient) h.model.visible = true; } fov += this.fovWarp || 0; if (Math.abs(cam.fov - fov) > 0.05) { cam.fov += (fov - cam.fov) * (cut ? 1 : Math.min(1, dt * 3)); cam.updateProjectionMatrix(); }   // on a cut the culling above used the old view: show everyone for this one frame
  }
}
export { V, P, ground, Intent, core, t };

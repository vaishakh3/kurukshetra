// Day 5 staging: "The Empty Bench", played as Satyaki. Every result is written by the C++ campaign core.
// The chapter's rule: three calls come at once; the order you answer them in is recorded. The sons' deaths are fixed.
import * as THREE from 'three';
import { V, P, ground, core, t } from './game.js';

const HINTS = { cut: 'His blade comes high: brace', thrust: 'He lunges: step aside', open: 'He is open: strike' };
const FIRE = [20, 240], BENCH = [26, 236], HOME = [40, 46], SONS = [84, 22], LINE = [2, 40], RUN = [44, 80], BHURI = [112, -18];
let woodTex;
// sawn plank: long grain lines, a few knots, worn pale along the sitting edge
function grain() {
  if (woodTex) return woodTex; const c = document.createElement('canvas'); c.width = 1024; c.height = 128; const x = c.getContext('2d'); let s = 7; const r = () => (s = (s * 16807) % 2147483647) / 2147483647;
  x.fillStyle = '#7a5332'; x.fillRect(0, 0, 1024, 128);
  for (let i = 0; i < 520; i++) { const y = r() * 128, w = 80 + r() * 500, x0 = r() * 1024 - 100; x.strokeStyle = `rgba(${r() < 0.5 ? '40,24,12' : '150,108,66'},${0.10 + r() * 0.22})`; x.lineWidth = 0.6 + r() * 1.6; x.beginPath(); x.moveTo(x0, y); x.bezierCurveTo(x0 + w * 0.3, y + (r() - 0.5) * 5, x0 + w * 0.7, y + (r() - 0.5) * 5, x0 + w, y + (r() - 0.5) * 3); x.stroke(); }
  for (let i = 0; i < 7; i++) { const kx = r() * 1024, ky = 20 + r() * 88; for (let j = 5; j > 0; j--) { x.strokeStyle = `rgba(36,20,10,${0.5 - j * 0.07})`; x.lineWidth = 1.2; x.beginPath(); x.ellipse(kx, ky, j * 3.4, j * 1.7, 0, 0, 6.283); x.stroke(); } x.fillStyle = 'rgba(30,16,8,0.7)'; x.beginPath(); x.ellipse(kx, ky, 2.6, 1.4, 0, 0, 6.283); x.fill(); }
  x.fillStyle = 'rgba(28,16,8,0.75)'; x.fillRect(0, 62, 1024, 3);   // the joint between the two planks
  woodTex = new THREE.CanvasTexture(c); woodTex.colorSpace = THREE.SRGBColorSpace; woodTex.wrapS = woodTex.wrapT = THREE.RepeatWrapping; woodTex.anisotropy = 8; return woodTex;
}
const wood = () => new THREE.MeshStandardMaterial({ map: grain(), color: 0xb89a7c, roughness: 0.82 });
function satyaki(g, x, z, face) { const s = g.playAs('satyaki', x, z); s.pos.set(x, ground(x, z), z); if (face) s.face(...face); s.setPose(s.spearProp?.visible ? 'spear' : 'stand'); s.grip = s.spearProp?.visible ? { r: 1 } : null; g.camDist = 4.8; return s; }
function bench(g, bowls) {
  const y = ground(...BENCH), b = new THREE.Group(), top = new THREE.Mesh(new THREE.BoxGeometry(7.5, 0.07, 0.42), wood()); top.position.y = 0.44; top.castShadow = top.receiveShadow = true; b.add(top); for (const sz of [-0.19, 0.19]) { const ap = new THREE.Mesh(new THREE.BoxGeometry(7.3, 0.15, 0.035), wood()); ap.position.set(0, 0.335, sz); ap.castShadow = true; b.add(ap); }   // apron boards under both edges of the plank
  // trestles: two splayed round legs pegged through the top at each station, and a rail lashed between the trestles
  const lm = new THREE.MeshStandardMaterial({ map: grain(), color: 0x9a7a5c, roughness: 0.9 });
  for (const x of [-3.3, -1.1, 1.1, 3.3]) for (const sz of [-1, 1]) { const l = new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.04, 0.47, 10), lm); l.position.set(x, 0.215, sz * 0.19); l.rotation.x = sz * 0.3; l.castShadow = true; b.add(l); const peg = new THREE.Mesh(new THREE.CylinderGeometry(0.022, 0.022, 0.012, 8), lm); peg.position.set(x, 0.478, sz * 0.12); b.add(peg); }
  const rail = new THREE.Mesh(new THREE.CylinderGeometry(0.022, 0.022, 6.6, 8), lm); rail.rotation.z = Math.PI / 2; rail.position.y = 0.16; rail.castShadow = true; b.add(rail);
  if (bowls) { const m = new THREE.MeshStandardMaterial({ color: 0x9a5a34, roughness: 0.7, side: THREE.DoubleSide }); for (let i = 0; i < 10; i++) { const o = new THREE.Mesh(new THREE.SphereGeometry(0.11, 12, 8, 0, Math.PI * 2, Math.PI / 2, Math.PI / 2), m); o.position.set(-3.33 + i * 0.74, 0.585, 0); o.castShadow = true; b.add(o); } }
  b.position.set(BENCH[0], y, BENCH[1]); g.scene.add(b); (g.dayProps ||= []).push(() => g.scene.remove(b)); return b;
}
const seat = i => [BENCH[0] - 3.33 + i * 0.74, BENCH[1]];
function beacon(g, p, color) { const m = new THREE.Mesh(new THREE.CylinderGeometry(0.5, 0.5, 26, 10, 1, true), new THREE.MeshBasicMaterial({ color, transparent: true, opacity: 0.28, depthWrite: false, fog: false, side: THREE.DoubleSide })); m.position.set(p[0], ground(...p) + 13, p[1]); g.scene.add(m); (g.dayProps ||= []).push(() => g.scene.remove(m)); return m; }
// the field around the scene: standing companies, tipped carts and men lying where they fell, so the ground is not bare
function dress(g, tag, comps, carts, dead) { const keep = [];
  comps.forEach(([x, z, n, face, role], c) => { for (let j = 0; j < n; j++) { const h = g.spawn(tag + c + '_' + j, x + (j % 4) * 1.7, z + Math.floor(j / 4) * 1.6 + (j % 2) * 0.4, { face, role }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; } });
  carts.forEach(([x, z, yaw, tip]) => { const c = g.world.cart(x, z, yaw, !!tip); g.scene.add(c); keep.push(c); });
  dead.forEach(([x, z, yaw, role], i) => { const h = g.spawn(tag + 'd' + i, x, z, { role }); h.yaw = yaw; h.setPose('lie'); h.pitch = -Math.PI / 2; keep.push(h); });
  (g.dayProps ||= []).push(() => { for (const o of keep) { if (o.isObject3D) g.scene.remove(o); else { o.pitch = 0; } } }); }
function field(g) {
  if (g.d5) return g.d5; const d = g.d5 = {};
  dress(g, 'f5', [[30, 54, 8, [40, -40], 'guard'], [46, 55, 8, [40, -40], 'guard'], [58, 40, 8, [70, -40], 'guard'], [18, 50, 8, [10, -40], 'guard'], [30, 14, 8, HOME, 'rival'], [48, 10, 8, HOME, 'rival'], [64, 2, 8, HOME, 'rival']],
    [[52, 60, 0.7], [24, 34, 2.2, 1], [62, 30, -0.6, 1], [70, 52, 1.9]], [[36, 30, 0.6, 'rival'], [45, 27, 2.4, 'guard'], [28, 42, 4.0, 'guard'], [55, 22, 1.2, 'rival'], [66, 36, 5.1, 'guard']]);
  { const W = g.world, near = (x, z, p, r) => Math.hypot(x - p[0], z - p[1]) < r, sk = (x, z) => near(x, z, RUN, 9) || near(x, z, HOME, 8) || near(x, z, LINE, 12) || near(x, z, SONS, 12) || near(x, z, BHURI, 14);
    const off = [W.dayRanks([...W.hostBlock(-30, 110, 58, 6, Math.PI, sk), ...W.hostBlock(-34, -8, 34, 4, Math.PI, sk), ...W.hostBlock(96, 130, 40, 4, Math.PI, sk)], 0xb0623a, 0xb08a4a), W.dayRanks([...W.hostBlock(-40, 130, -2, 8, 0, sk), ...W.hostBlock(14, 70, 16, 3, 0, sk)], 0x5a6478, 0x8a8f98)]; (g.dayProps ||= []).push(() => off.forEach(f => f())); }
  g.melee('m5', [[38, 36, 0.4], [50, 30, 2.0], [26, 28, 1.1], [60, 44, 2.8], [44, 44, 0.2], [32, 20, 1.7], [56, 16, 0.9], [20, 40, 2.4], [68, 26, 0.6], [42, 20, 1.3]]);
  d.sons = []; for (let i = 0; i < 10; i++) { const h = g.spawn('son' + i, SONS[0] - 4 + (i % 5) * 2, SONS[1] + (i > 4 ? 2 : 0), { face: BHURI, role: 'son' + (i % 3) }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; d.sons.push(h); }
  d.cap = g.spawn('vcaptain', LINE[0], LINE[1], { face: [LINE[0], -40] }); d.men = []; for (let i = 0; i < 8; i++) { const h = g.spawn('vr' + i, LINE[0] - 10 + i * 2.6, LINE[1] - 2 - (i % 2) * 1.5, { face: [LINE[0], -40], role: 'guard' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; d.men.push(h); }
  d.foes = []; for (let i = 0; i < 8; i++) { const h = g.spawn('foe' + i, LINE[0] - 10 + i * 2.8, LINE[1] - 16 - (i % 2) * 2, { face: LINE, role: 'rival' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; d.foes.push(h); }
  d.run = g.spawn('runner', ...RUN, { face: HOME }); d.bh = g.spawn('bhurishravas', ...BHURI, { face: SONS }); if (!d.bh.spearProp) d.bh.spearProp = g.give(d.bh, 'spear'); d.bh.spearProp.userData.upright = true; d.bh.grip = { r: 1 }; d.bh.setPose('spear');
  d.guard = []; for (let i = 0; i < 6; i++) { const h = g.spawn('bg' + i, BHURI[0] - 8 + i * 3.2, BHURI[1] - 6, { face: SONS, role: 'rival' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; d.guard.push(h); }
  (g.dayProps ||= []).push(() => { for (const h of [...d.sons, ...d.men]) { h.pitch = 0; h.dy = 0; if (h.spearProp) h.spearProp.visible = true; } g.d5 = null; g.camDist = 4.4; });
  return d;
}

export const beats = {
  async 'D05.Open'(g) {
    g.world.setSky('dawn', g.fresh ? 0 : 3); g.world.dustAmount = 0.35; g.sound.mood({ wind: 0.07, crowd: 0.05, drone: 0.05 }); g.populateCamp(); g.placeChariot(P.chariot[0], P.chariot[1], Math.PI);
    bench(g, false); const s = satyaki(g, BENCH[0] + 10, BENCH[1] + 9, BENCH); g.camYaw = Math.atan2(BENCH[0] - s.pos.x, BENCH[1] - s.pos.z); g.snapCam = true;
    const sons = []; for (let i = 0; i < 10; i++) { const p = seat(i), h = g.spawn('son' + i, p[0], p[1] - 0.06, { face: [p[0], p[1] + 5], role: 'son' + (i % 3) }); h.setPose('sit'); h.dy = -0.40; sons.push(h); }
    const sudha = g.spawn('sudha', BENCH[0] - 1, BENCH[1] - 3, { face: BENCH, pose: 'work' }), chitra = g.spawn('chitra', BENCH[0] + 4.6, BENCH[1] + 1.2, { face: BENCH });
    let jostle = true; (async () => { let T = 0; try { while (jostle) { T += await g.frame(); sons.forEach((h, i) => { h.group.rotation.y = h.yaw + Math.sin(T * (1.3 + i * 0.17) + i) * 0.35; h.pos.x = seat(i)[0] + Math.sin(T * 0.9 + i * 2) * 0.05; }); } } catch { } })();
    try { g.objective('D05.Open.Obj', 'D05.Open.Fallback'); g.say('D05.Open.Son.01').catch(() => { }); await g.reach(BENCH[0] + 0.6, BENCH[1] + 3.2, { radius: 2, prompt: 'Speak to your sons' }); await g.until(() => !g.speaker);
      g.control = false; s.face(...BENCH); g.shot([BENCH[0] + 5.2, ground(...BENCH) + 1.7, BENCH[1] + 6.4], [BENCH[0] - 0.6, ground(...BENCH) + 0.95, BENCH[1]], { fov: 40 });
      await g.sayAll(['D05.Open.Son.02', 'D05.Open.Son.03', 'D05.Open.Satyaki.01']); sudha.setPose('stand'); sudha.face(s.pos.x, s.pos.z); await g.sayAll(['D05.Open.Sudha.01', 'D05.Open.Son.04', 'D05.Open.Satyaki.02', 'D05.Open.Son.05']); g.endShot();
      chitra.face(s.pos.x, s.pos.z); s.face(chitra.pos.x, chitra.pos.z); g.twoShot(s, chitra, { dist: 3.4 }); await g.sayAll(['D05.Open.Chitra.01', 'D05.Open.Chitra.02']);
      const pick = await g.choose('', [{ id: 'promised_horses', text: t('D05.Open.Choice.Yes') }, { id: 'no_promise', text: t('D05.Open.Choice.No') }]); g.control = false; await g.say(pick === 'promised_horses' ? 'D05.Open.Satyaki.Yes' : 'D05.Open.Satyaki.No');
      g.endShot(); sons.forEach((h, i) => { h.setPose('stand'); h.walkTo = { x: h.pos.x - 6 - i, z: h.pos.z + 30, speed: 2 + (i % 3) * 0.2 }; }); g.shot([BENCH[0] + 4.4, ground(...BENCH) + 1.3, BENCH[1] + 3.6], [BENCH[0] - 1, ground(...BENCH) + 0.5, BENCH[1]], { fov: 40 }); await g.wait(1.6); chitra.walkTo = { x: BENCH[0] + 2.2, z: BENCH[1] + 0.9, speed: 1.2 }; await g.say('D05.Open.Chitra.03', { hold: 0.8 }); g.endShot(); await g.ui.fade(1, 1.2); g.control = true; core.complete(pick);
    } finally { jostle = false; }
  },
  async 'D05.Calls'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 0.9; g.sound.mood({ wind: 0.1, crowd: 0.16, drone: 0 }); const d = field(g), s = satyaki(g, HOME[0], HOME[1], [HOME[0], -40]); g.camYaw = Math.PI; g.snapCam = true;
    if (!s.spearProp) s.spearProp = g.give(s, 'spear'); s.spearProp.userData.upright = true; s.grip = { r: 1 }; s.setPose('spear'); await g.ui.fade(0, 1.2);
    const calls = { sons: { p: SONS, c: 0xffc860, who: d.sons[1] }, line: { p: LINE, c: 0xff7a4a, who: d.cap }, runner: { p: RUN, c: 0x9ad0ff, who: d.run } }, order = []; for (const k in calls) calls[k].b = beacon(g, calls[k].p, calls[k].c);
    // all three sound at once and keep sounding until answered
    let on = true; (async () => { let T = 0, n = 0; try { while (on) { T += await g.frame(); if (T > n * 1.5) { n++; if (!order.includes('sons')) g.sound.conch(0, 330, 0.5); if (!order.includes('line')) g.sound.drum(0); if (!order.includes('runner')) g.sound.bell(0, 880); } } } catch { } })();
    try { g.objective('D05.Calls.Obj', 'D05.Calls.Fallback'); await g.say('D05.Calls.Satyaki.01'); d.sons.forEach(h => { if (h !== d.sons[1]) h.walkTo = { x: BHURI[0] - 6 + Math.random() * 10, z: BHURI[1] + 6 + Math.random() * 4, speed: 1.1 }; });
      while (order.length < 3) {
        const left = Object.keys(calls).filter(k => !order.includes(k)), pref = typeof window !== 'undefined' && window.__d5first, nav = left.includes(pref) ? pref : left.sort((a, b) => Math.hypot(calls[a].p[0] - s.pos.x, calls[a].p[1] - s.pos.z) - Math.hypot(calls[b].p[0] - s.pos.x, calls[b].p[1] - s.pos.z))[0];
        g.navTarget = V(calls[nav].p[0], 0, calls[nav].p[1] + 1.5); g.ui.setPrompt(); let hit = null; await g.until(() => (hit = left.find(k => Math.hypot(s.pos.x - calls[k].p[0], s.pos.z - calls[k].p[1] - 1.5) < 3.2)));
        g.navTarget = null; g.control = false; const c = calls[hit], first = order.length === 0; order.push(hit); c.b.visible = false; c.who.face(s.pos.x, s.pos.z); s.face(c.who.pos.x, c.who.pos.z); g.twoShot(s, c.who, { dist: 3.8 });
        if (hit === 'line') { await g.say(first ? 'D05.Calls.Line.01' : 'D05.Calls.Line.Late'); if (first) { for (const f of d.foes) f.walkTo = { x: f.pos.x, z: f.pos.z - 30, speed: 2.4 }; } else { d.men.slice(0, 3).forEach(h => { h.setPose('lie'); h.pitch = -Math.PI / 2; h.dy = 0.2; if (h.spearProp) h.spearProp.visible = false; }); } }
        else if (hit === 'runner') await g.say(first ? 'D05.Calls.Runner.01' : 'D05.Calls.Runner.Late');
        else { await g.say(first ? 'D05.Calls.Son.01' : 'D05.Calls.Son.Late'); await g.sayAll(['D05.Calls.Satyaki.02', 'D05.Calls.Son.02']); d.sons[1].walkTo = { x: BHURI[0] - 2, z: BHURI[1] + 8, speed: 2.6 }; }
        g.endShot(); g.control = true; if (order.length < 3) g.objective('D05.Calls.Obj.Next', 'D05.Calls.Fallback');
      }
      on = false; g.objective('D05.Calls.Obj.Bhuri'); g.sound.conch(0, 196, 1.4); for (const h of d.sons) { h.walkTo = null; h.speed = 0; h.pos.set(BHURI[0] - 7 + Math.random() * 12, 0, BHURI[1] + 5 + Math.random() * 7); h.pos.y = ground(h.pos.x, h.pos.z); h.group.rotation.y = h.yaw = Math.random() * 6.28; h.setPose('lie'); h.pitch = -Math.PI / 2; h.dy = 0.2; if (h.spearProp) h.spearProp.visible = false; }
      d.bh.pos.set(BHURI[0], ground(BHURI[0], BHURI[1] + 3), BHURI[1] + 3); await g.reach(BHURI[0], BHURI[1] + 15, { radius: 2.6, auto: true }); g.control = false; d.bh.face(s.pos.x, s.pos.z); s.face(d.bh.pos.x, d.bh.pos.z);
      g.shot([BHURI[0] + 3.4, d.bh.pos.y + 0.8, BHURI[1] + 2.2], [s.pos.x - 1.5, s.pos.y + 0.9, s.pos.z], { fov: 44 }); await g.say('D05.Calls.Bhuri.01'); g.shot([s.pos.x + 2.6, s.pos.y + 1.9, s.pos.z + 4], [d.bh.pos.x, d.bh.pos.y + 0.4, d.bh.pos.z + 5], { fov: 42 }); await g.sayAll(['D05.Calls.Satyaki.03', 'D05.Calls.Bhuri.02']); g.endShot(); g.control = true; d.bh.walkTo = { x: s.pos.x, z: s.pos.z - 2.2, speed: 2.6 };
      const beat = (i, k) => { if (k === 'cue') { g.sound.drum(0); d.bh.setPose(i === 2 ? 'spear' : 'windup'); } else if (k === 'window') { if (i !== 2) { d.bh.setPose('strike'); g.sound.thud(); g.shake = 0.3; } } else { if (i === 2) { s.setPose('strike'); setTimeout(() => s.setPose('stand'), 450); } d.bh.setPose('spear'); } };
      await g.exchange([{ cue: 'cut', answer: 'brace', anticipationMs: 1300 }, { cue: 'thrust', answer: 'evade', anticipationMs: 1100 }, { cue: 'open', answer: 'act', anticipationMs: 1000 }, { cue: 'cut', answer: 'brace', partial: 'evade', anticipationMs: 850 }], { hints: HINTS, onBeat: beat, allowSkip: true });
      // fixed: he cannot win this today; Bhima takes him up
      g.control = false; s.setPose('slump'); if (s.spearProp) s.spearProp.visible = false; g.shake = 0.5; g.sound.thud(); g.placeChariot(s.pos.x + 24, s.pos.z + 30, Math.PI); const bh = g.spawn('bhima', s.pos.x + 22, s.pos.z + 28, { face: [s.pos.x, s.pos.z] }); if (!bh.maceProp) bh.maceProp = g.give(bh, 'mace'); bh.grip = { r: 1 };
      await g.npcWalk(bh, s.pos.x + 1.2, s.pos.z + 1.4, 4.2); d.bh.walkTo = { x: d.bh.pos.x, z: d.bh.pos.z - 8, speed: 1.4 }; bh.face(s.pos.x, s.pos.z); bh.setPose('support'); g.twoShot(s, bh, { dist: 4.6, fov: 38 }); await g.say('D05.Calls.Bhima.01');
      g.shot([s.pos.x + 2.2, s.pos.y + 1.6, s.pos.z + 3.6], [BHURI[0] - 1, s.pos.y + 0.3, BHURI[1] + 8], { fov: 36 }); await g.say('D05.Calls.Satyaki.04', { hold: 1.2 }); g.endShot(); await g.ui.fade(1, 1.6); bh.setPose('stand'); if (s.spearProp) s.spearProp.visible = true; g.control = true; core.complete(order[0] + '_first');
    } finally { on = false; g.navTarget = null; }
  },
  async 'D05.Bench'(g) {
    g.resetStage(); g.world.setSky('dusk', 0); g.world.dustAmount = 0.3; g.sound.mood({ wind: 0.08, crowd: 0.02, drone: 0.16 }); g.populateCamp(); g.placeChariot(P.chariot[0], P.chariot[1], 0); bench(g, true);
    const s = satyaki(g, BENCH[0] + 10, BENCH[1] + 9, BENCH); if (s.spearProp) s.spearProp.visible = false; s.grip = null; s.setPose('stand'); g.camYaw = Math.atan2(BENCH[0] - s.pos.x, BENCH[1] - s.pos.z); g.snapCam = true;
    const SU = [BENCH[0] - 7, BENCH[1] - 3], CH = [BENCH[0] + 4.2, BENCH[1] + 0.9], sudha = g.spawn('sudha', ...SU, { face: BENCH, pose: 'work' }), chitra = g.spawn('chitra', ...CH, { face: [s.pos.x, s.pos.z] });
    await g.ui.fade(0, 1.6); g.objective('D05.Bench.Obj'); g.say('D05.Bench.Satyaki.01').catch(() => { }); await g.reach(BENCH[0] - 1, BENCH[1] + 6, { radius: 2.4, auto: true }); await g.until(() => !g.speaker);
    const pick = await g.choose('Two people have not been told', [{ id: 'mother_first', text: t('D05.Bench.Choice.Mother'), note: t('D05.Bench.Choice.Mother.Note') }, { id: 'youngest_first', text: t('D05.Bench.Choice.Youngest'), note: t('D05.Bench.Choice.Youngest.Note') }]);
    const promised = (core.state().facts || []).includes('D05.Promised.Horses');
    const mother = async first => { g.objective(first ? 'D05.Bench.Obj' : 'D05.Bench.Obj.Other'); g.control = true; await g.reach(SU[0] + 1.3, SU[1] + 1, { radius: 1.8, prompt: 'Speak to Sudha' }); g.control = false; sudha.setPose('stand'); sudha.face(s.pos.x, s.pos.z); s.face(...SU); g.twoShot(s, sudha, { dist: 3.2 });
      if (first) await g.sayAll(['D05.Bench.Sudha.01', 'D05.Bench.Satyaki.Sudha', 'D05.Bench.Sudha.02']); else await g.say('D05.Bench.Sudha.Second'); g.endShot(); sudha.walkTo = { x: BENCH[0] - 3.2, z: BENCH[1] - 0.7, speed: 1 }; };
    const young = async first => { g.objective(first ? 'D05.Bench.Obj' : 'D05.Bench.Obj.Other'); g.control = true; await g.reach(CH[0] + 0.9, CH[1] + 1.2, { radius: 1.8, prompt: 'Speak to Chitra' }); g.control = false; chitra.face(s.pos.x, s.pos.z); s.face(...CH); g.twoShot(s, chitra, { dist: 3.2 });
      if (first) await g.sayAll(['D05.Bench.Chitra.01', 'D05.Bench.Satyaki.Chitra', 'D05.Bench.Chitra.02']); else await g.say('D05.Bench.Chitra.Second'); await g.sayAll(['D05.Bench.Chitra.Horses', promised ? 'D05.Bench.Satyaki.Horses' : 'D05.Bench.Satyaki.NoHorses']); g.endShot(); };
    if (pick === 'mother_first') { await mother(true); await young(false); } else { await young(true); await mother(false); }
    g.shot([BENCH[0] + 5, ground(...BENCH) + 1.5, BENCH[1] + 4.2], [BENCH[0] - 1.2, ground(...BENCH) + 0.5, BENCH[1]], { fov: 38 }); g.sound.bell(0, 1560); await g.wait(3); g.endShot(); await g.ui.fade(1, 1.6); g.control = true; core.complete(pick);
  },
};

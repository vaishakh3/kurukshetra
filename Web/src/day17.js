// Day 17 staging: "The Wheel in the Earth". Three raised hands. In the morning Bhima keeps the vow he made in the dice
// hall, seen from Arjuna's car and never in close view. At noon Karna and Arjuna meet; the serpent arrow takes the diadem,
// the wheel goes into the ground, and the last arrow waits for the player's own hand. Then the ride back between the
// armies, and dusk in camp. Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';
import { Chariot } from './actors.js';

const AC = [0, 10], KC = [7, -7], LEFT = [-17, -4], HOME = [-6, 276];
const spear = (g, h) => { if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; return h; };
const chest = h => V(h.pos.x, h.pos.y + 1.35, h.pos.z);
function shaft(g, a, b, col = 0xf4e6c0, ms = 140) { const d = b.clone().sub(a), L = d.length(), m = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, Math.min(L, 9), 4), new THREE.MeshBasicMaterial({ color: col })); m.position.copy(a).addScaledVector(d, 0.6); m.quaternion.setFromUnitVectors(V(0, 1, 0), d.normalize()); g.scene.add(m); setTimeout(() => g.scene.remove(m), ms); }
function setup(g, sky, dust = 0.3) { g.resetStage(); const d = g.d17 = { on: true }; g.world.setSky(sky, 0); g.world.noRanks = true; g.world.dustAmount = dust; g.krishnaDrives = false; g.placeChariot(60, 120, Math.PI);
  (g.dayProps ||= []).push(() => { d.on = false; g.d17 = null; g.krishnaDrives = true; g.world.noRanks = false; g.camDist = 4.4; }); return d; }
function car(g, x, z, yaw, opts = {}) { const c = new Chariot({ horses: 2, canopy: false, ...opts }); c.pos.set(x, ground(x, z), z); c.yaw = yaw; c.group.rotation.y = yaw; g.scene.add(c.group); c.update(0, ground, g.camera.position); c.group.updateMatrixWorld(true); (g.dayProps ||= []).push(() => g.scene.remove(c.group)); return c; }
const seat = (h, c, which) => { const p = c.seat(which); h.ground = null; h.seated = true; h.pos.set(p.x, p.y, p.z); return p; };
const press = async (g, key, min = 0) => { let s = 0; g.input.consume('interact'); for (;;) { s += await g.frame(); if (s < min) continue; g.ui.setPrompt('interact', t(key)); if (g.input.consume('interact')) break; } g.ui.setPrompt(); };
const stop = async (g, x, z, r = 2.4) => { await g.reach(x, z, { radius: r, auto: true }); g.control = false; g.ui.setPrompt(); };
function ranks(g, zK, zP, n = 16, gap = 5) { const out = []; for (let i = 0; i < n; i++) { const x = (i - (n - 1) / 2) * 2.4; if (Math.abs(x) < gap) continue; out.push(spear(g, g.spawn('kl' + i, x, zK - (i % 2) * 1.4, { face: [x, 100], role: 'rival' }))); out.push(spear(g, g.spawn('pf' + i, x, zP + (i % 2) * 1.4, { face: [x, -100], role: 'guard' }))); } return out; }
// the two hosts stopped behind their lines: cars, elephants and blocks of spearmen, so the duel is watched by armies and not by one thin row
function host(g, zK, zP) { let n = 0; for (const [z0, face, role, dir, tag] of [[zK, [0, 100], 'rival', -1, 'hk'], [zP, [0, -100], 'guard', 1, 'hp']]) for (let r = 0; r < 3; r++) for (const sd of [-1, 1]) {
  const z = z0 + dir * (7 + r * 9), x = sd * (9 + r * 4 + (n++ % 2) * 3), yaw = dir < 0 ? 0 : Math.PI;
  if ((r + (sd > 0)) % 2 === 0) g.elephant(x + sd * 7, z + dir * 3, { face, scale: 1.05 }); else { const c = car(g, x + sd * 6, z + dir * 2, yaw, { far: true, canopy: r === 1 }), p = c.seat('rider'), h = g.spawn(tag + r + sd + 'c', p.x, p.z, { face, role, pose: 'bow' }); h.ground = null; h.pos.y = p.y; g.giveBow(h); }
  for (let j = 0; j < 4; j++) spear(g, g.spawn(tag + r + sd + j, x + sd * (j * 1.9 - 3), z + (j % 2) * 1.3, { face, role })); } }
// both cars, both crews
function field(g) {
  const A = car(g, AC[0], AC[1], Math.PI, { horses: 4, canopy: true }), a = g.playAs('arjuna', AC[0], AC[1]), ap = seat(a, A, 'rider'); a.group.visible = true; a.face(...KC); g.giveBow(a); a.setPose('bow');
  const kr = g.spawn('krishna', 0, 0); seat(kr, A, 'driver'); kr.face(...KC); kr.setPose('reins');
  const K = car(g, KC[0], KC[1], 0, { emblem: ['girth', '#f1e6c8', '#8a1f14'] }), k = g.spawn('karna', 0, 0), kp = seat(k, K, 'rider'); k.face(...AC); g.giveBow(k); k.setPose('bow');
  const sh = g.spawn('shalya', 0, 0); seat(sh, K, 'driver'); sh.face(...AC); sh.setPose('reins');
  g.d17.K = K; return { A, a, ap, kr, K, k, kp, sh };
}

export const beats = {
  // morning: the first hand. Bhima and Duhshasana, from the car
  async 'D17.Open'(g) {
    setup(g, 'battle', 0.4); g.sound.mood({ wind: 0.16, crowd: 0.3, drone: 0.14 });
    const { A, a, ap, kr, K, k, sh } = field(g); K.pos.set(8, ground(8, -46), -46); K.group.position.copy(K.pos); K.group.updateMatrixWorld(true); seat(k, K, 'rider'); seat(sh, K, 'driver');
    const all = ranks(g, -16, 22, 18, 3); host(g, -18, 24);
    const b = g.spawn('bhima', LEFT[0] + 1.6, LEFT[1] + 2.2, { face: [LEFT[0] - 1.4, LEFT[1] - 1.6] }), du = g.spawn('duhshasana', LEFT[0] - 1.4, LEFT[1] - 1.6, { face: [LEFT[0] + 1.6, LEFT[1] + 2.2], role: 'duhshasana' }); const bm = g.give(b, 'mace'); g.give(du, 'mace'); const ly = ground(...LEFT);
    const onA = (fov = 30) => g.shot([ap.x - 2.6, ap.y + 1.75, ap.z - 1.5], [ap.x, ap.y + 1.5, ap.z], { fov }), onK = (fov = 30) => g.shot([kr.pos.x + 2.3, kr.pos.y + 1.5, kr.pos.z - 2.0], [kr.pos.x, kr.pos.y + 1.35, kr.pos.z], { fov }), far = (fov = 26) => g.shot([ap.x - 2.6, ap.y + 1.9, ap.z + 1.0], [LEFT[0], ly + 1.2, LEFT[1]], { fov: fov * 0.7 }), mid = () => g.shot([LEFT[0] + 6, ly + 1.7, LEFT[1] + 6.5], [LEFT[0], ly + 1.3, LEFT[1]], { fov: 34 });
    g.control = false; g.shot([ap.x + 3.4, ap.y + 2.0, ap.z + 5], [8, ap.y + 1.2, -46], { fov: 34 }); await g.ui.fade(0, 1.6);
    await g.say('D17.Open.Krishna.01'); onA(); await g.say('D17.Open.Arjuna.01'); onK(); await g.say('D17.Open.Krishna.02'); g.objective('D17.Open.Obj', 'D17.Open.Fallback');
    kr.lookYaw = 0.9; await g.say('D17.Open.Krishna.03'); kr.lookYaw = 0; a.face(...LEFT); all.forEach(h => h.face(...LEFT));
    mid(); b.setPose('point'); await g.say('D17.Open.Bhima.01'); g.shot([LEFT[0] + 0.6, ly + 1.7, LEFT[1] + 1.0], [du.pos.x, ly + 1.5, du.pos.z], { fov: 30 }); await g.say('D17.Open.Duh.01');
    onA(); await g.say('D17.Open.Arjuna.02'); far(30); await press(g, 'D17.Open.Raise'); a.setPose('point'); onA(26); await g.wait(1.4); onK(); await g.say('D17.Open.Krishna.04'); a.setPose('bow');
    // the fight is kept at the far end of the lens; its end is not shown
    far(22); for (let i = 0; i < 4; i++) { b.setPose('windup'); du.setPose(i % 2 ? 'evade' : 'strike'); await g.wait(0.5); b.setPose('strike'); g.sound.thud(); g.shake = 0.08; if (i === 3) du.setPose('slump'); await g.wait(0.6); }
    await g.ui.fade(1, 0.9); du.setPose('lie'); du.pitch = -Math.PI / 2; du.pos.set(LEFT[0] - 1.0, ly, LEFT[1] - 1.0); b.pos.set(LEFT[0] + 0.4, ly, LEFT[1] + 0.6); b.face(LEFT[0] + 6, LEFT[1] + 20); b.setPose('stand'); if (bm) bm.visible = false; g.sound.tone(72, 2.2, { type: 'sine', gain: 0.14, slide: 0.8 }); await g.wait(1.6);
    g.shot([LEFT[0] + 9, ly + 1.5, LEFT[1] + 12], [LEFT[0] + 0.4, ly + 1.4, LEFT[1] + 0.6], { fov: 30 }); await g.ui.fade(0, 1.4); b.setPose('point'); await g.say('D17.Open.Bhima.02'); b.setPose('stand');
    g.shot([ap.x + 4, ap.y + 2.6, ap.z + 7], [LEFT[0] / 2, ly + 1.2, 2], { fov: 46 }); await g.say('D17.Open.Arjuna.03'); await press(g, 'D17.Open.Breath', 2.5); onK(); await g.say('D17.Open.Krishna.05');
    await g.ui.fade(1, 1.2); a.ground = ground; g.endShot(); g.control = true; core.complete('arrived');
  },
  // noon: the second hand and the third
  async 'D17.Turn'(g) {
    setup(g, 'battle', 0.55); g.sound.mood({ wind: 0.18, crowd: 0.26, drone: 0.16 });
    const { A, a, ap, kr, K, k, kp, sh } = field(g); const all = ranks(g, -24, 20, 18, 5); host(g, -26, 22);
    const onA = (fov = 30) => g.shot([ap.x - 2.6, ap.y + 1.75, ap.z - 1.5], [ap.x, ap.y + 1.5, ap.z], { fov }), onKr = (fov = 30) => g.shot([kr.pos.x + 2.3, kr.pos.y + 1.5, kr.pos.z - 2.0], [kr.pos.x, kr.pos.y + 1.35, kr.pos.z], { fov }), onK = (fov = 30) => g.shot([k.pos.x + 1.5, k.pos.y + 1.7, k.pos.z + 4.0], [k.pos.x, k.pos.y + 1.5, k.pos.z], { fov }),
      over = () => g.shot([ap.x + 1.0, ap.y + 1.8, ap.z + 1.2], [k.pos.x - 0.6, k.pos.y + 0.9, k.pos.z], { fov: 18 })   /* a long lens past Arjuna's shoulder: Karna's car fills the frame */, side = () => g.shot([16, ap.y + 1.9, (AC[1] + KC[1]) / 2], [0, ap.y + 1.1, (AC[1] + KC[1]) / 2], { fov: 52 });
    const his = async (dx = 0.6) => { g.shot([k.pos.x - 2.6, k.pos.y + 1.6, k.pos.z + 3.4], [k.pos.x, k.pos.y + 1.4, k.pos.z], { fov: 30 }); k.setPose('windup'); await g.wait(0.7); k.setPose('bow'); g.sound.twang(); shaft(g, chest(k), chest(a).add(V(dx, 0.5, 0))); await g.wait(0.3); over(); };
    const mine = async to => { await press(g, 'D17.Turn.Loose'); a.setPose('windup'); await g.wait(0.3); a.setPose('bow'); g.sound.twang(); shaft(g, chest(a), to); g.sound.thud(); await g.wait(0.35); };
    g.control = false; side(); await g.ui.fade(0, 1.6); onK(); await g.say('D17.Turn.Karna.01'); onA(); await g.say('D17.Turn.Arjuna.01'); g.objective('D17.Turn.Obj', 'D17.Turn.Fallback');
    over(); for (let i = 0; i < 3; i++) { await his(i % 2 ? -0.7 : 0.7); await mine(chest(k).add(V(i % 2 ? 0.6 : -0.6, 0.4, 0))); }
    // the serpent arrow: the car is pressed down and it takes the diadem
    onK(24); k.setPose('windup'); g.sound.tone(180, 1.6, { type: 'sawtooth', gain: 0.05, slide: 1.6 }); await g.wait(1.0); onKr(); await g.say('D17.Turn.Krishna.01'); over(); await press(g, 'D17.Turn.Brace'); a.setPose('brace');
    const y0 = A.group.position.y; for (let s = 0; s < 0.35;) { s += await g.frame(); A.group.position.y = y0 - 0.3 * Math.min(1, s / 0.3); A.group.updateMatrixWorld(true); seat(a, A, 'rider'); seat(kr, A, 'driver'); }
    k.setPose('bow'); g.sound.twang(); shaft(g, chest(k), chest(a).add(V(0, 0.75, 0)), 0xe8402a, 260); g.shake = 0.3; g.sound.thud(); a.model.traverse(o => { if (/mukut|diadem|crown/i.test(o.name)) o.visible = false; }); await g.wait(0.7);
    for (let s = 0; s < 0.5;) { s += await g.frame(); A.group.position.y = y0 - 0.3 * (1 - Math.min(1, s / 0.5)); A.group.updateMatrixWorld(true); seat(a, A, 'rider'); seat(kr, A, 'driver'); }
    a.setPose('stand'); onA(26); await g.say('D17.Turn.Arjuna.02'); onKr(); await g.say('D17.Turn.Krishna.02'); a.setPose('bow'); over(); await his(0.5); await mine(chest(k).add(V(0.5, 0.3, 0))); await mine(chest(sh).add(V(-0.7, 0.2, 0)));
    // the wheel
    g.sound.thud(); g.shake = 0.2; const ky = K.pos.y; for (let s = 0; s < 1.2;) { s += await g.frame(); const u = Math.min(1, s / 1.2); K.group.rotation.z = -0.17 * u; K.group.position.y = ky - 0.16 * u;   /* K.pos is the group's own position: sink from the height it had, once */ K.group.updateMatrixWorld(true); seat(k, K, 'rider'); seat(sh, K, 'driver'); }
    g.shot([KC[0] + 4.6, ground(KC[0] + 4.6, KC[1] + 4.6) + 1.7, KC[1] + 4.6], [KC[0] + 0.6, ground(KC[0], KC[1]) + 0.9, KC[1]], { fov: 34 }); await g.say('D17.Turn.Shalya.01');
    const wx = KC[0] + 1.75, wz = KC[1] + 0.9; k.ground = ground; k.seated = false; k.pos.set(wx, ground(wx, wz), wz); k.face(KC[0], KC[1]); k.setPose('work'); if (k.bowProp) k.bowProp.visible = false; k.dy = -0.35; await g.wait(1.6);
    k.face(...AC); k.setPose('point'); g.shot([wx + 1.6, k.pos.y + 1.0, wz + 3.0], [wx, k.pos.y + 0.95, wz], { fov: 30 }); await g.say('D17.Turn.Karna.02'); onKr(); await g.say('D17.Turn.Krishna.03');
    g.shot([wx + 0.8, k.pos.y + 1.0, wz + 1.9], [wx, k.pos.y + 1.0, wz], { fov: 26 }); await g.say('D17.Turn.Karna.03'); onKr(); await g.say('D17.Turn.Krishna.04'); onA(); await g.say('D17.Turn.Arjuna.03'); onKr(26); await g.say('D17.Turn.Krishna.05');
    // the last arrow: nothing forces it; it waits for the player's hand
    const aim = () => g.shot([ap.x + 3.0, ap.y + 1.9, ap.z + 2.6], [wx, k.pos.y + 0.9, wz], { fov: 24 }); aim(); g.ui.setObjective(t('D17.Turn.Last.Obj'), t('D17.Turn.Last.Sub')); a.setPose('windup'); g.input.consume('interact'); let held = 0, said = false;
    for (;;) { held += await g.frame(); g.ui.setPrompt('interact', t('D17.Turn.Loose')); if (g.input.consume('interact')) break; if (held > 9 && !said) { said = true; g.ui.setPrompt(); onA(26); await g.say('D17.Turn.Arjuna.Wait'); aim(); g.input.consume('interact'); } }
    g.ui.setPrompt(); a.setPose('bow'); g.sound.twang(); shaft(g, chest(a), V(wx, k.pos.y + 1.0, wz), 0xfff0c0, 220); await g.wait(0.2); g.sound.thud(); await g.ui.fade(1, 0.5, '#e8dcc0'); k.setPose('lie'); k.pitch = -Math.PI / 2; k.dy = 0; k.pos.set(wx + 0.5, ground(wx + 0.5, wz + 1.2), wz + 1.2); g.sound.tone(98, 2.6, { type: 'sine', gain: 0.12, slide: 0.8 }); all.forEach(h => h.face(wx, wz)); await g.wait(2.0);
    a.setPose('stand'); if (a.bowProp) a.bowProp.visible = false; onKr(); await g.ui.fade(0, 1.8); await g.say('D17.Turn.Krishna.06'); onA(26); await g.say('D17.Turn.Arjuna.04');
    g.shot([wx + 5, k.pos.y + 1.6, wz + 8], [wx, k.pos.y + 0.4, wz + 0.6], { fov: 36 }); g.cine.drift = V(0, 0.02, 0.06); await g.wait(3.2); onKr(); await g.say('D17.Turn.Krishna.07');
    side(); const pick = await g.choose(t('D17.Turn.Choice'), [{ id: 'met_their_eyes', text: t('D17.Turn.Choice.Eyes'), note: t('D17.Turn.Choice.Eyes.Sub') }, { id: 'looked_ahead', text: t('D17.Turn.Choice.Ahead'), note: t('D17.Turn.Choice.Ahead.Sub') }]);
    // the ride back, along the gap between the two lines
    await g.ui.fade(1, 0.6); g.objective(''); const eyes = pick === 'met_their_eyes'; A.pos.set(-22, ground(-22, -4), -4); A.yaw = Math.PI / 2; all.forEach((h, i) => { const kau = i % 2 === 0, x = -16 + Math.floor(i / 2) * 2.6, z = kau ? -8.5 : 0.5; h.pos.set(x, ground(x, z), z); h.face(x, -4); });
    kr.face(100, -4); a.face(eyes ? -22 : 100, eyes ? -100 : -4); a.lookYaw = 0; g.ui.fade(0, 0.8);
    for (let s = 0; s < 9;) { const dt = await g.frame(); s += dt; A.speed = 2.6; A.update(dt, ground, g.camera.position); A.speed = 2.6; A.group.position.copy(A.pos); A.group.updateMatrixWorld(true); const p = seat(a, A, 'rider'); seat(kr, A, 'driver');
      if (eyes) { const sideK = s % 4.5 < 2.25; a.face(p.x + 1, sideK ? -100 : 100); g.shot([p.x - 1.3, p.y + 1.95, p.z + (sideK ? 1.1 : -1.1)], [p.x + 3.2, p.y + 1.3, sideK ? -8.5 : 0.5], { fov: 38 }); }
      else g.shot([p.x - 1.4, p.y + 1.9, p.z + 0.5], [p.x + 9, p.y + 1.1, p.z - 0.2], { fov: 40 }); }
    A.speed = 0; g.shot([A.pos.x + 5, A.pos.y + 1.7, A.pos.z + 1.8], [A.pos.x - 0.4, A.pos.y + 1.6, A.pos.z], { fov: 28 }); await g.say(eyes ? 'D17.Turn.Arjuna.Eyes' : 'D17.Turn.Arjuna.Ahead');
    await g.ui.fade(1, 1.6); a.ground = ground; g.endShot(); g.control = true; core.complete(pick);
  },
  // dusk: the camp
  async 'D17.Close'(g) {
    setup(g, 'dusk', 0.2); g.populateCamp?.(); g.sound.mood({ wind: 0.16, crowd: 0.05, drone: 0.1 }); const eyes = (core.state().values || {})['D17.RideBack'] === 'met_their_eyes';
    const a = g.playAs('arjuna', HOME[0] + 2, HOME[1] - 24); a.setPose('stand'); a.group.visible = true; a.model.traverse(o => { if (/mukut|diadem|crown/i.test(o.name)) o.visible = false; }); (g.dayProps ||= []).push(() => a.model.traverse(o => { if (/mukut|diadem|crown/i.test(o.name)) o.visible = true; }));
    const from = [HOME[0] + 2, HOME[1] - 24], y = g.spawn('yudhishthira', HOME[0] - 1.6, HOME[1] - 1.2, { face: from }), n = g.spawn('nakula', HOME[0] + 1.8, HOME[1] - 1.6, { face: from }), b = g.spawn('bhima', HOME[0] + 3.6, HOME[1] + 0.6, { face: [HOME[0] + 9, HOME[1] + 3], pose: 'sit' }), kr = g.spawn('krishna', HOME[0] - 3.2, HOME[1] - 2.6, { face: from }); b.dy = -0.45;
    g.control = false; g.shot([a.pos.x + 1.0, a.pos.y + 1.65, a.pos.z + 2.6], [a.pos.x, a.pos.y + 1.5, a.pos.z], { fov: 30 }); await g.ui.fade(0, 1.8); await g.wait(1.0);
    g.endShot(); g.control = true; g.camYaw = 0; g.snapCam = true; g.objective('D17.Close.Obj', 'D17.Close.Fallback'); await stop(g, HOME[0] + 0.2, HOME[1] - 4.8, 1.8);
    a.face(HOME[0], HOME[1] - 1.5); [y, n, kr].forEach(h => h.face(a.pos.x, a.pos.z)); const gy = a.pos.y, to = h => g.shot([a.pos.x + (h.pos.x > a.pos.x ? -0.5 : 0.5), gy + 1.7, a.pos.z - 1.6], [h.pos.x, h.pos.y + 1.5 + (h.dy || 0), h.pos.z], { fov: 28 }), onA = () => g.shot([HOME[0] + 0.1, gy + 1.68, HOME[1] - 2.2], [a.pos.x, gy + 1.5, a.pos.z], { fov: 26 });
    to(y); await g.say('D17.Close.Yudh.01'); onA(); await g.say('D17.Close.Arjuna.01'); to(n); await g.say('D17.Close.Nakula.01'); to(b); await g.say('D17.Close.Bhima.01');
    onA(); await g.say(eyes ? 'D17.Close.Arjuna.Eyes' : 'D17.Close.Arjuna.Ahead'); to(kr); await g.say('D17.Close.Krishna.01'); g.shot([a.pos.x + 3.0, gy + 1.8, a.pos.z - 3.6], [HOME[0], gy + 1.4, HOME[1] - 2.2], { fov: 38 }); g.cine.drift = V(0.03, 0, -0.05); await g.say('D17.Close.Yudh.02'); await g.wait(1.2);
    await g.ui.fade(1, 2); g.endShot(); g.control = true; core.complete('ended');
  },
};

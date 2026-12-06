// Day 18 staging: "Water Without Wind". Yudhishthira brings down Shalya, then searches a field that has almost nobody
// left on it: one spearman, two hunters, and a lake whose surface does not move although its reeds do. Bhima fights
// Duryodhana beside the water and breaks the rule to win. At dusk Arjuna steps down first and the car burns.
// Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';
import { Chariot } from './actors.js';
import { reeds } from './day08.js';

export const SH = [0, -10], SP = [-38, 26], HU = [-84, 62], SHORE = [-126, 90], LEVEL = -1.22, DUEL = [-119, 92], HOME = [-6, 276], CAR = [-4, 246];
export const press = async (g, key, min = 0) => { let s = 0; g.input.consume('interact'); for (;;) { s += await g.frame(); if (s < min) continue; g.ui.setPrompt('interact', t(key)); if (g.input.consume('interact')) break; } g.ui.setPrompt(); };
export const stop = async (g, x, z, r = 2.4) => { await g.reach(x, z, { radius: r, auto: true }); g.control = false; g.ui.setPrompt(); };
export const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => o.parent && o.parent.remove(o)); return o; };
let ASH; const ashMap = () => { if (ASH) return ASH; const c = document.createElement('canvas'); c.width = c.height = 128; const x = c.getContext('2d'), r = x.createRadialGradient(64, 64, 8, 64, 64, 64); r.addColorStop(0, '#fff'); r.addColorStop(0.6, '#999'); r.addColorStop(1, '#000'); x.fillStyle = r; x.fillRect(0, 0, 128, 128); return ASH = new THREE.CanvasTexture(c); };   // ash thins out at its edge
export const eye = h => V(h.pos.x, h.pos.y + 1.5 + (h.dy || 0), h.pos.z);
// a camera placed beside `from`, looking at `h`
export const to = (g, from, h, fov = 28) => { const dx = h.pos.x - from.pos.x, dz = h.pos.z - from.pos.z, L = Math.hypot(dx, dz) || 1; g.shot([from.pos.x - dx / L * 1.2 - dz / L * 0.7, from.pos.y + 1.72, from.pos.z - dz / L * 1.2 + dx / L * 0.7], eye(h).toArray(), { fov }); };
export const face2 = (a, b) => { a.face(b.pos.x, b.pos.z); b.face(a.pos.x, a.pos.z); };
function setup(g, sky, dust = 0.2) { g.resetStage(); const d = g.d18 = { on: true }; g.world.setSky(sky, 0); g.world.noRanks = true; g.world.dustAmount = dust; g.krishnaDrives = false; g.placeChariot(160, 150, Math.PI);
  (g.dayProps ||= []).push(() => { d.on = false; g.d18 = null; g.krishnaDrives = true; g.world.noRanks = false; g.camDist = 4.4; }); return d; }
function car(g, x, z, yaw, opts = {}) { const c = new Chariot({ horses: 2, canopy: false, ...opts }); c.pos.set(x, ground(x, z), z); c.yaw = yaw; c.group.rotation.y = yaw; g.scene.add(c.group); c.update(0, ground, g.camera.position); c.group.updateMatrixWorld(true); (g.dayProps ||= []).push(() => c.group.parent && c.group.parent.remove(c.group)); return c; }
// the lake: one flat sheet at a fixed level, so the low ground west of the shore is under it
export function lake(g, only = null) {
  const w = prop(g, new THREE.Mesh(new THREE.CircleGeometry(120, 64).rotateX(-Math.PI / 2), new THREE.MeshStandardMaterial({ color: 0x24322f, roughness: 0.04, metalness: 0.7, transparent: true, opacity: 0.9, envMapIntensity: 1.8 })));
  w.position.set(SHORE[0] - 118, LEVEL, SHORE[1] - 20); w.receiveShadow = true;
  for (const [dx, dz, R, n, s] of [[-3, -9, 5, 420, 2], [-2, 10, 6, 520, 5], [-7, 22, 7, 600, 7], [-6, -24, 7, 600, 11], [3, 17, 3, 160, 13]].filter((_, i) => !only || only.includes(i))) reeds(g, SHORE[0] + dx, SHORE[1] + dz, R, n, s);
  return w;
}

export const beats = {
  async 'D18.Open'(g) {
    // morning: the dart
    setup(g, 'battle', 0.3); g.sound.mood({ wind: 0.2, crowd: 0.14, drone: 0.12 });
    const y = g.playAs('yudhishthira', 0, 16); y.group.visible = true; y.face(...SH); const kr = g.spawn('krishna', -1.8, 17, { face: [0, 16] }), sa = g.spawn('sahadeva', 1.9, 16.6, { face: [0, 16] }); const dart = g.give(sa, 'spear'); sa.setPose('spear'); if (dart) dart.userData.upright = true;
    const C = car(g, SH[0] + 3.2, SH[1] - 3, 0, { emblem: ['girth', '#f1e6c8', '#3a4a6a'] }), sh = g.spawn('shalya', SH[0], SH[1], { face: [0, 16] }); g.giveBow(sh);
    for (let i = 0; i < 9; i++) { const x = (i - 4) * 3.4 + 1; if (Math.abs(x) < 5) continue; const h = g.spawn('kl' + i, x, SH[1] - 6 - (i % 2) * 2, { face: [0, 16], role: 'rival' }); h.spearProp ||= g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); }
    g.control = false; g.shot([2.6, y.pos.y + 1.8, 20], [-0.6, y.pos.y + 1.4, 12], { fov: 36 }); await g.ui.fade(0, 1.6);
    to(g, y, kr); await g.say('D18.Open.Krishna.01'); to(g, kr, y); await g.say('D18.Open.Yudh.01'); to(g, y, kr); await g.say('D18.Open.Krishna.02');
    to(g, y, sa, 34); await press(g, 'D18.Open.Take'); if (dart) dart.visible = false; sa.setPose('stand'); const yd = g.give(y, 'spear'); if (yd) yd.userData.upright = true; y.setPose('spear');
    g.endShot(); g.control = true; g.camYaw = Math.PI; g.snapCam = true; g.objective('D18.Open.Obj', 'D18.Open.Fallback'); await stop(g, SH[0], SH[1] + 9, 2);
    face2(y, sh); to(g, y, sh, 26); await g.say('D18.Open.Shalya.01'); to(g, sh, y, 26); await g.say('D18.Open.Yudh.02');
    g.shot([5.5, y.pos.y + 1.7, SH[1] + 5], [0, y.pos.y + 1.2, SH[1] + 4.5], { fov: 44 }); await press(g, 'D18.Open.Throw'); y.setPose('windup'); await g.wait(0.45); y.setPose('strike'); if (yd) yd.visible = false; g.sound.twang();
    { const m = prop(g, new THREE.Mesh(new THREE.CylinderGeometry(0.018, 0.018, 2.1, 5).rotateX(Math.PI / 2), new THREE.MeshStandardMaterial({ color: 0x5a3a20 }))), a = eye(y), b = V(sh.pos.x, sh.pos.y + 1.25, sh.pos.z); for (let u = 0; u < 1; u += (await g.frame()) / 0.28) { m.position.lerpVectors(a, b, u); m.lookAt(b); } m.position.copy(b).add(V(0, 0, 0.9)); m.lookAt(b); g.sound.thud(); g.shake = 0.12; sh.setPose('slump'); await g.wait(0.9); sh.setPose('lie'); sh.pitch = -Math.PI / 2; m.visible = false; }
    y.setPose('stand'); g.shot([-3.2, sh.pos.y + 1.0, SH[1] + 3.4], [0, sh.pos.y + 0.3, SH[1]], { fov: 34 }); g.cine.drift = V(0.04, 0.02, 0); await g.wait(1.4); await g.say('D18.Open.Yudh.03');
    await g.ui.fade(1, 1.2); g.cast && Object.keys(g.cast).filter(k => /^kl\d/.test(k)).forEach(k => (g.cast[k].group.visible = false)); sa.pos.set(y.pos.x + 1.6, y.pos.y, y.pos.z + 1.4); kr.pos.set(y.pos.x - 1.7, y.pos.y, y.pos.z + 1.6); sa.face(y.pos.x, y.pos.z); kr.face(y.pos.x, y.pos.z); y.face(sa.pos.x, sa.pos.z);
    g.sound.mood({ wind: 0.26, crowd: 0, drone: 0.08 }); g.world.dustAmount = 0.1; to(g, y, sa); await g.ui.fade(0, 1.4); await g.say('D18.Open.Sahadeva.01'); to(g, sa, y); await g.say('D18.Open.Yudh.04'); to(g, y, kr); await g.say('D18.Open.Krishna.03');
    // the search: testimony
    const sp = g.spawn('spearman', SP[0], SP[1], { face: [0, 6], pose: 'sit', role: 'rival' }); sp.dy = -0.45; const h1 = g.spawn('hunter1', HU[0], HU[1], { face: SP, role: 'camp' }), h2 = g.spawn('hunter2', HU[0] - 1.4, HU[1] + 1.0, { face: SP, role: 'mitra' });
    const voices = k => g.ui.setObjective(t('D18.Open.Search.Obj'), t(k)); g.endShot(); g.control = true; voices('D18.Open.Voices.3'); g.hintKey = 'D18.Open.Fallback';
    await g.ui.fade(1, 0.6); g.placePlayer(SP[0] + 16, SP[1] - 7, Math.PI / 2); g.ui.fade(0, 1.0); await g.reach(SP[0] + 1.6, SP[1] - 0.6, { radius: 2.2, prompt: t('D18.Open.Ask') }); g.control = false; g.ui.setPrompt();
    y.face(sp.pos.x, sp.pos.z); g.shot([sp.pos.x + 2.2, sp.pos.y + 1.0, sp.pos.z - 2.2], [sp.pos.x, sp.pos.y + 0.95, sp.pos.z], { fov: 30 }); await g.say('D18.Open.Spear.01'); await g.say('D18.Open.Spear.02');
    await g.ui.fade(1, 0.6); g.endShot(); g.control = true; g.placePlayer(HU[0] + 15, HU[1] - 8, Math.PI / 2); voices('D18.Open.Voices.2'); g.ui.fade(0, 1.0); await g.reach(HU[0] + 1.8, HU[1] - 0.4, { radius: 2.2, prompt: t('D18.Open.Ask') }); g.control = false; g.ui.setPrompt();
    face2(y, h1); h2.face(y.pos.x, y.pos.z); to(g, y, h1, 30); await g.say('D18.Open.Hunter.01'); h1.setPose('point'); h1.face(...SHORE); await g.say('D18.Open.Hunter.02'); h1.setPose('stand');
    // the lake: reflection and silence
    await g.ui.fade(1, 0.8); lake(g); const gy = ground(...SHORE); g.endShot(); g.control = true; g.placePlayer(SHORE[0] + 17, SHORE[1] + 2, Math.PI / 2); kr.pos.set(SHORE[0] + 3.4, ground(SHORE[0] + 3.4, SHORE[1] + 2.6), SHORE[1] + 2.6); kr.face(SHORE[0] - 30, SHORE[1]);
    const bh = g.spawn('bhima', SHORE[0] + 6, SHORE[1] - 3, { face: [SHORE[0] - 30, SHORE[1]] }), ar = g.spawn('arjuna', SHORE[0] + 6.5, SHORE[1] + 5.5, { face: [SHORE[0] - 30, SHORE[1]] }); ar.group.visible = true; ar.setPose('stand'); g.give(bh, 'mace');
    g.ui.setObjective(t('D18.Open.Lake.Obj'), t('D18.Open.Voices.0')); g.sound.mood({ wind: 0.34, crowd: 0, drone: 0.05 }); g.ui.fade(0, 1.4); await g.reach(SHORE[0] + 0.6, SHORE[1], { radius: 1.8, prompt: t('D18.Open.Look') }); g.control = false; g.ui.setPrompt();
    y.face(SHORE[0] - 30, SHORE[1]); g.shot([SHORE[0] + 0.2, gy + 1.75, SHORE[1] + 0.25], [SHORE[0] - 7, LEVEL, SHORE[1] + 0.2], { fov: 46 }); g.cine.drift = V(0, -0.015, 0); await g.wait(2.6); await g.say('D18.Open.Yudh.05');
    to(g, y, kr); await g.say('D18.Open.Krishna.04'); g.shot([SHORE[0] + 3.5, gy + 1.9, SHORE[1] - 3.2], [SHORE[0] - 9, LEVEL + 0.4, SHORE[1] + 1], { fov: 40 }); await press(g, 'D18.Open.Call'); y.setPose('point'); await g.say('D18.Open.Yudh.06'); y.setPose('stand');
    const DX = SHORE[0] - 10, du = g.spawn('duryodhana', DX, SHORE[1] + 1, { face: SHORE, role: 'duryodhana' }); du.ground = null; du.pos.y = LEVEL - 1.9; g.give(du, 'mace');
    g.shot([SHORE[0] - 1, LEVEL + 0.5, SHORE[1] - 2.6], [DX, LEVEL + 0.5, SHORE[1] + 1], { fov: 34 }); await g.say('D18.Open.Dur.01'); to(g, kr, y); await g.say('D18.Open.Yudh.07');
    g.shot([SHORE[0] + 1.5, gy + 1.5, SHORE[1] - 3.4], [DX, LEVEL + 0.6, SHORE[1] + 1], { fov: 34 }); g.sound.tone(110, 2.4, { type: 'sine', gain: 0.08, slide: 1.3 }); for (let u = 0; u < 1; u += (await g.frame()) / 3.2) du.pos.y = LEVEL - 1.9 + u * (ground(DX, SHORE[1] + 1) - LEVEL + 1.9); du.pos.y = ground(DX, SHORE[1] + 1); await g.wait(0.6);
    to(g, kr, y); await g.say('D18.Open.Yudh.08'); to(g, y, kr); await g.say('D18.Open.Krishna.05'); g.shot([SHORE[0] - 4.5, LEVEL + 1.5, SHORE[1] - 2.2], [DX, du.pos.y + 1.5, SHORE[1] + 1], { fov: 28 }); du.setPose('point'); du.face(bh.pos.x, bh.pos.z); await g.say('D18.Open.Dur.02');
    await g.ui.fade(1, 1.4); g.endShot(); g.control = true; core.complete('arrived');
  },
  // afternoon: the mace, beside the water
  async 'D18.Turn'(g) {
    setup(g, 'battle', 0.12); g.sound.mood({ wind: 0.3, crowd: 0, drone: 0.1 }); lake(g); const gy = ground(...DUEL);
    const b = g.playAs('bhima', DUEL[0] + 1.6, DUEL[1]); b.group.visible = true; const du = g.spawn('duryodhana', DUEL[0] - 1.6, DUEL[1], { role: 'duryodhana' }); face2(b, du); g.give(b, 'mace'); g.give(du, 'mace');
    const W = [[7, -5, 'yudhishthira'], [8, -1.5, 'krishna'], [8.2, 1.6, 'arjuna'], [7.4, 4.8, 'nakula'], [6.2, 7.6, 'sahadeva']].map(([dx, dz, id]) => g.spawn(id, DUEL[0] + dx, DUEL[1] + dz, { face: DUEL })), [y, kr, ar] = W; ar.group.visible = true; ar.setPose('stand');
    const wide = () => g.shot([DUEL[0] + 0.8, gy + 1.35, DUEL[1] - 6.6], [DUEL[0], gy + 1.2, DUEL[1]], { fov: 30 }), onD = (fov = 28) => g.shot([b.pos.x + 0.3, gy + 1.75, b.pos.z - 1.0], eye(du).toArray(), { fov }), onB = (fov = 28) => g.shot([du.pos.x - 0.3, gy + 1.75, du.pos.z - 1.0], eye(b).toArray(), { fov });
    g.control = false; wide(); await g.ui.fade(0, 1.6); onD(); await g.say('D18.Turn.Dur.01'); g.objective('D18.Turn.Obj', 'D18.Turn.Fallback');
    // he is quicker: every exchange ends with the player hit
    const exchange = async i => { wide(); await press(g, 'D18.Turn.Strike'); b.setPose('windup'); await g.wait(0.34); du.setPose('evade'); b.setPose('strike'); await g.wait(0.3); du.setPose('windup'); await g.wait(0.22); du.setPose('strike'); b.setPose('brace'); g.sound.thud(); g.shake = 0.14 + i * 0.03; await g.wait(0.5); b.setPose('stand'); du.setPose('stand'); };
    await exchange(0); await exchange(1); onB(); await g.say('D18.Turn.Bhima.01'); await exchange(2);
    to(g, ar, kr); await g.say('D18.Turn.Krishna.01'); to(g, kr, ar); ar.setPose('point'); ar.face(b.pos.x, b.pos.z); await g.say('D18.Turn.Arjuna.01'); onB(24); b.lookYaw = -0.8; await g.say('D18.Turn.Bhima.02'); b.lookYaw = 0; ar.setPose('stand');
    wide(); await press(g, 'D18.Turn.Low'); b.setPose('windup'); await g.wait(0.4); b.setPose('strike'); b.crouchK = 1; g.sound.thud(); g.shake = 0.3; g.sound.tone(64, 2.4, { type: 'sine', gain: 0.16, slide: 0.7 }); du.setPose('slump'); await g.wait(0.9); du.setPose('lie'); du.pitch = -Math.PI / 2; b.setPose('stand'); b.crouchK = 0; await g.wait(1.0);
    const low = () => g.shot([du.pos.x - 0.6, gy + 0.7, du.pos.z - 2.6], [du.pos.x, gy + 0.3, du.pos.z], { fov: 34 }); low(); await g.say('D18.Turn.Dur.02'); to(g, kr, y); y.setPose('point'); await g.say('D18.Turn.Yudh.01'); y.setPose('stand');
    b.pos.set(DUEL[0] + 1.9, gy, DUEL[1] + 1.2); b.face(du.pos.x, du.pos.z); to(g, y, kr); kr.lookYaw = 0.8; await g.say('D18.Turn.Krishna.02'); kr.lookYaw = 0; low(); g.cine.drift = V(0.02, 0.01, 0); await g.say('D18.Turn.Dur.03');
    { const mx = (du.pos.x + b.pos.x) / 2, mz = (du.pos.z + b.pos.z) / 2, ax = b.pos.x - du.pos.x, az = b.pos.z - du.pos.z, L = Math.hypot(ax, az) || 1, sg = (-az * (g.camera.position.x - mx) + ax * (g.camera.position.z - mz)) >= 0 ? 1 : -1, D = 3.2 + L * 1.1; g.shot([mx - az / L * D * sg, gy + 1.3, mz + ax / L * D * sg], [mx, gy + 0.7, mz], { fov: 42 }); }   /* square on to the pair from the side the camera is already on: the fallen king and Bhima over him both in frame */
    const pick = await g.choose(t('D18.Turn.Choice'), [{ id: 'stayed', text: t('D18.Turn.Choice.Stay'), note: t('D18.Turn.Choice.Stay.Sub') }, { id: 'walked_away', text: t('D18.Turn.Choice.Away'), note: t('D18.Turn.Choice.Away.Sub') }]);
    if (pick === 'stayed') {
      await g.ui.fade(1, 0.8); W.forEach(h => (h.group.visible = false)); b.pos.set(du.pos.x + 0.3, gy, du.pos.z + 1.5); b.face(SHORE[0] - 30, SHORE[1]); b.setPose('sit'); b.dy = -0.45; g.world.setSky('dusk', 0);
      { const mx = (du.pos.x + b.pos.x) / 2, mz = (du.pos.z + b.pos.z) / 2, dx = b.pos.x - du.pos.x, dz = b.pos.z - du.pos.z, L = Math.hypot(dx, dz) || 1, sgn = (-dz / L * (du.pos.x + 3.2 - mx) + dx / L * (du.pos.z + 4.2 - mz)) < 0 ? -1 : 1; g.shot([mx - dz / L * 5.2 * sgn, gy + 1.0, mz + dx / L * 5.2 * sgn], [mx, gy + 0.75, mz], { fov: 34 }); }   /* square on to the two of them, the standing man and the fallen one both whole in frame */ await g.ui.fade(0, 1.6); await g.say('D18.Turn.Stay.Bhima.01'); low(); await g.say('D18.Turn.Stay.Dur.01');
      g.shot([du.pos.x + 4.5, gy + 1.3, du.pos.z + 2.5], [SHORE[0] - 12, LEVEL, SHORE[1]], { fov: 40 }); g.cine.drift = V(0, 0.02, 0); await g.wait(1.6); await g.say('D18.Turn.Stay.Bhima.02'); await g.wait(1.0);
    } else {
      onB(26); await g.say('D18.Turn.Away.Bhima.01'); g.endShot(); g.control = true; g.camYaw = -Math.PI / 2; g.snapCam = true; W.forEach(h => (h.group.visible = false)); g.ui.setObjective(t('D18.Turn.Choice.Away'), ''); const far = g.reach(DUEL[0] + 22, DUEL[1] + 3, { radius: 2.5, auto: true });
      await g.wait(1.6); g.sound.tone(96, 3, { type: 'sine', gain: 0.05 }); const said = g.say('D18.Turn.Away.Dur.01'); await said; await far; g.control = false; g.ui.setPrompt();
      g.shot([b.pos.x + 2.4, b.pos.y + 1.7, b.pos.z + 1.2], eye(b).toArray(), { fov: 28 }); await g.say('D18.Turn.Away.Bhima.02');
    }
    b.dy = 0; await g.ui.fade(1, 1.6); g.endShot(); g.control = true; core.complete(pick);
  },
  // dusk: the car
  async 'D18.Close'(g) {
    setup(g, 'dusk', 0.15); g.populateCamp?.(); g.sound.mood({ wind: 0.18, crowd: 0.04, drone: 0.1 }); const stayed = (core.state().values || {})['D18.ByTheWater'] === 'stayed';
    const A = car(g, CAR[0], CAR[1], 0, { horses: 4 }), a = g.playAs('arjuna', CAR[0], CAR[1]); a.group.visible = true; const seat = (h, w) => { const p = A.seat(w); h.ground = null; h.seated = true; h.pos.set(p.x, p.y, p.z); return p; }, ap = seat(a, 'rider'); a.face(CAR[0], 400); g.giveBow(a); a.setPose('bow');
    const kr = g.spawn('krishna', 0, 0); seat(kr, 'driver'); kr.face(CAR[0], 400); kr.setPose('reins'); const cy = ground(...CAR);
    const onA = (fov = 30) => g.shot([ap.x + 2.6, ap.y + 1.75, ap.z + 1.6], [ap.x, ap.y + 1.5, ap.z], { fov }), onK = (fov = 30) => g.shot([kr.pos.x - 2.3, kr.pos.y + 1.5, kr.pos.z + 2.0], [kr.pos.x, kr.pos.y + 1.35, kr.pos.z], { fov }), whole = (d = 9) => g.shot([CAR[0] + d, cy + 2.4, CAR[1] + d * 0.5], [CAR[0], cy + 1.5, CAR[1] + 2], { fov: 40 });
    g.control = false; whole(); await g.ui.fade(0, 1.8); onK(); kr.lookYaw = -0.9; await g.say('D18.Close.Krishna.01'); onA(); await g.say('D18.Close.Arjuna.01'); onK(); await g.say('D18.Close.Krishna.02'); kr.lookYaw = 0;
    g.objective('D18.Close.Obj', 'D18.Close.Fallback'); whole(8); await press(g, 'D18.Close.Down'); await g.ui.fade(1, 0.4); a.seated = false; a.ground = ground; const AX = CAR[0] + 4.2, AZ = CAR[1] - 1.5; a.pos.set(AX, ground(AX, AZ), AZ); a.face(...CAR); a.setPose('stand'); await g.ui.fade(0, 0.5);
    await g.wait(0.8); kr.setPose('stand'); await g.wait(0.8); await g.ui.fade(1, 0.4); kr.seated = false; kr.pos.set(AX + 0.6, ground(AX + 0.6, AZ + 1.8), AZ + 1.8); kr.face(...CAR); if (A.banner) A.banner.visible = false; for (const hs of A.horses || []) if (hs.group) hs.group.visible = false; g.objective(''); await g.ui.fade(0, 0.5);
    g.shot([AX + 1.2, cy + 1.6, AZ - 2.2], [CAR[0], cy + 4.2, CAR[1]], { fov: 40 }); await g.say('D18.Close.Arjuna.02');
    // it burns from nothing: flames climb, the car darkens and settles, and ash is left
    const fm = g.world.flameMat.clone(); fm.uniforms.t = g.world.flameMat.uniforms.t; fm.uniforms.gain = { value: 0.42 };   // many small tongues over the whole car at a low gain, so the stacked flames stay orange and the car shows through them
    const fires = []; for (const [dx, dz, s, up = 0] of [[0, 0.2, 2.6, 0.8], [0.7, -0.5, 2.2, 1.0], [-0.7, 0.6, 2.2, 1.0], [0, 0, 2.0, 2.6], [0.6, 0.5, 1.6, 2.9], [-0.5, -0.4, 1.7, 2.8], [0.9, 0.3, 2.0, 0.2], [-0.9, -0.2, 2.0, 0.2], [1.0, -0.9, 1.5, 0.5], [-1.0, 1.0, 1.5, 0.5], [0.2, 1.7, 1.9, 0.6], [-0.3, 2.5, 1.6, 0.5], [0.2, 3.3, 1.5, 0.45], [-0.1, 4.1, 1.2, 0.4], [0, -1.2, 1.8, 0.4], [0.5, -1.0, 1.4, 1.5], [-0.6, 0.9, 1.5, 1.7]]) { const f = g.world.fire(CAR[0] + dx, CAR[1] + dz, false); f.position.y += up; f.traverse(o => { if (o.isMesh && o.material !== g.world.flameMat) o.visible = false; else if (o.isMesh) o.material = fm; }); f.scale.setScalar(0.01); f.userData.s = s; fires.push(f); (g.dayProps ||= []).push(() => f.parent && f.parent.remove(f)); }
    const mats = new Set(); A.group.traverse(o => { if (o.isMesh) { o.material = o.material.clone(); mats.add(o.material); } }); for (const hs of A.horses || []) hs.group?.traverse(o => { if (o.isMesh) { o.material = o.material.clone(); mats.add(o.material); } });
    const glow = prop(g, new THREE.PointLight(0xff7a2a, 0, 26, 1.6)); glow.position.set(CAR[0] + 1.5, cy + 2.2, CAR[1] - 1.2); whole(10); g.sound.tone(58, 6, { type: 'sawtooth', gain: 0.07, slide: 1.5 }); g.sound.mood({ wind: 0.3, crowd: 0.02, drone: 0.2 }); const black = new THREE.Color(0x0c0906);
    for (let u = 0; u < 1; u += (await g.frame()) / 6) { fires.forEach((f, i) => f.scale.setScalar(Math.max(0.01, f.userData.s * Math.min(1, u * 2.6 - i * 0.05) * (u > 0.6 ? 1 - (u - 0.6) * 1.3 : 1)))); glow.intensity = Math.min(1, u * 2.2) * (70 + 14 * Math.sin(u * 90)); mats.forEach(m => { if (m.color) m.color.lerp(black, 0.012); }); if (u > 0.55) { const w = (u - 0.55) / 0.45, k = 1 - w * 0.7; A.group.scale.y = k; A.group.rotation.z = 0.16 * w; for (const hs of A.horses || []) if (hs.group) hs.group.scale.y = k; } if (u > 0.18 && !fires.said) { fires.said = true; g.say('D18.Close.Arjuna.03'); } }
    mats.forEach(m => { if (m.color) m.color.copy(black); if ('metalness' in m) { m.metalness = 0; m.roughness = 1; } });   /* what is left is a black, slumped frame, not bare ground */ for (const hs of A.horses || []) if (hs.group) hs.group.visible = false; const ash = prop(g, new THREE.Mesh(new THREE.CircleGeometry(3.4, 28).rotateX(-Math.PI / 2), new THREE.MeshStandardMaterial({ color: 0x15110d, roughness: 1, transparent: true, depthWrite: false, alphaMap: ashMap() }))); ash.position.set(CAR[0], cy + 0.04, CAR[1] + 2); ash.scale.set(0.8, 1, 1.25); fires.forEach((f, i) => { f.scale.setScalar(i % 4 === 0 ? 0.7 : 0.01); f.position.y = cy + 0.1; }); glow.intensity = 14;
    await g.wait(1.2); a.face(kr.pos.x, kr.pos.z); kr.face(a.pos.x, a.pos.z); to(g, a, kr); await g.say('D18.Close.Krishna.03'); to(g, kr, a); await g.say('D18.Close.Arjuna.04'); to(g, a, kr); await g.say('D18.Close.Krishna.04');
    // the others come up
    await g.ui.fade(1, 0.8); const P = [['yudhishthira', 2.6, -2.2], ['bhima', 3.6, 0.4], ['nakula', 2.2, 2.6], ['sahadeva', 0.4, 3.6]].map(([id, dx, dz]) => g.spawn(id, AX + dx, AZ + dz, { face: [AX, AZ] })), [y, b] = P; a.face(y.pos.x, y.pos.z);
    g.shot([AX - 3.5, cy + 1.9, AZ - 4.2], [AX + 1.6, cy + 1.35, AZ + 0.6], { fov: 42 }); await g.ui.fade(0, 1.2); to(g, a, b); await g.say(stayed ? 'D18.Close.Bhima.Stay' : 'D18.Close.Bhima.Away'); to(g, a, y); await g.say('D18.Close.Yudh.01');
    kr.face(y.pos.x, y.pos.z); to(g, a, kr); await g.say('D18.Close.Krishna.05'); to(g, kr, a); await g.say('D18.Close.Arjuna.05'); to(g, a, kr, 24); await g.say('D18.Close.Krishna.06');
    g.shot([AX + 7, cy + 2.6, AZ - 7], [CAR[0], cy + 0.6, CAR[1] + 2], { fov: 44 }); g.cine.drift = V(0.03, 0.03, -0.04); await g.wait(3.0); await g.ui.fade(1, 2.2); g.endShot(); g.control = true; core.complete('ended');
  },
};

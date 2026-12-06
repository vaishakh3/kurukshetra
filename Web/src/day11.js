// Day 11 staging: "The Man They Must Bring Back". Yudhishthira inside a ring of guards that has to move with him; on the
// field the ring is opened man by man as Drona's car comes on, while a spearman asks to be judged. Closes as Arjuna.
// Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';
import { Chariot } from './actors.js';

const START = [4, 46], KCAR = [4, 4], DCAR = [0, -50], N = 10, R = 3.3;
const chest = (h, y = 1.3) => h.pos.clone().setY(h.pos.y + y);
function shaft(g, a, b) { const d = b.clone().sub(a), L = d.length(), m = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, Math.min(L, 9), 4), new THREE.MeshBasicMaterial({ color: 0xf4e6c0 })); m.position.copy(a).addScaledVector(d, 0.6); m.quaternion.setFromUnitVectors(V(0, 1, 0), d.normalize()); g.scene.add(m); setTimeout(() => g.scene.remove(m), 140); }
const spear = (g, h) => { if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; return h; };
function restore(g) { (g.dayProps ||= []).push(() => { g.d11 = null; g.camDist = 4.4; }); }

// the ring: N guards on a circle; slots are angles, re-spread evenly over whoever is still standing
function ring(g, cx, cz, n = N) {
  const d = g.d11 = { men: [], down: [] };
  for (let i = 0; i < n; i++) { const a = i / n * 6.283, h = spear(g, g.spawn('own' + i, cx + Math.sin(a) * R, cz + Math.cos(a) * R, { face: [cx + Math.sin(a) * 40, cz + Math.cos(a) * 40], role: 'guard' })); h.slot = a; d.men.push(h); }
  restore(g); return d;
}
function spread(d) { const m = d.men; m.sort((a, b) => a.slot - b.slot); m.forEach((h, i) => { h.slot = i / m.length * 6.283; }); }
// one step of the ring keeping its place round a centre; returns the widest gap between a man and his slot
function keep(d, cx, cz, moving) {
  let worst = 0;
  for (const h of d.men) { const tx = cx + Math.sin(h.slot) * R, tz = cz + Math.cos(h.slot) * R, gap = Math.hypot(tx - h.pos.x, tz - h.pos.z); worst = Math.max(worst, gap);
    if (gap > 0.3 && (moving || gap > 0.9)) h.walkTo = { x: tx, z: tz, speed: Math.min(4.4, 1.3 + gap * 1.4) }; else if (!h.walkTo) { h.speed = 0; h.face(cx + Math.sin(h.slot) * 40, cz + Math.cos(h.slot) * 40); } }
  return worst;
}
function fall(g, d, h, from) { shaft(g, from, chest(h)); g.sound.thud(); d.men.splice(d.men.indexOf(h), 1); d.down.push(h); h.walkTo = null; h.setPose('slump'); setTimeout(() => { h.setPose('lie'); h.pitch = -Math.PI / 2; h.dy = 0.2; if (h.spearProp) h.spearProp.visible = false; }, 700); }
function kingCar(g) { const c = new Chariot({ horses: 2, canopy: false, emblem: ['moon', '#f1e6c8', '#c9962c'] }); c.pos.set(KCAR[0], ground(...KCAR), KCAR[1]); c.yaw = Math.PI; c.group.rotation.y = Math.PI; g.scene.add(c.group); c.update(0, ground, g.camera.position); c.group.updateMatrixWorld(true); (g.dayProps ||= []).push(() => g.scene.remove(c.group)); return c; }
function dronaCar(g) {
  const K = g.world.kuruCars.drona, S = g.world.standards.drona, home = [K.pos.clone(), S && S.position.clone()];
  const place = z => { K.pos.set(DCAR[0], ground(DCAR[0], z), z); K.group.position.copy(K.pos); K.group.updateMatrixWorld(true); if (S) S.position.set(DCAR[0] + 1.6, ground(DCAR[0] + 1.6, z - 1), z - 1); const p = K.seat('rider'); dr.pos.set(p.x, p.y, p.z); for (let i = 0; i < esc.length; i++) { const e = esc[i], x = DCAR[0] + (i < 3 ? -4 - i * 2.2 : 4 + (i - 3) * 2.2), zz = z + 2 + (i % 2) * 1.6; e.pos.set(x, ground(x, zz), zz); } };
  const dr = g.spawn('drona', DCAR[0], DCAR[1], { face: [DCAR[0], 300], pose: 'bow' }); dr.ground = null; g.giveBow(dr);
  const esc = []; for (let i = 0; i < 6; i++) { const e = spear(g, g.spawn('kuru' + i, 0, DCAR[1], { face: [0, 300], role: 'rival' })); esc.push(e); }
  place(DCAR[1]); (g.dayProps ||= []).push(() => { K.pos.copy(home[0]); K.group.position.copy(K.pos); if (S) S.position.copy(home[1]); });
  return { K, dr, esc, z: DCAR[1], async to(z1, sec) { const z0 = this.z; for (let u = 0; u < 1; u += (await g.frame()) / sec) { this.z = z0 + (z1 - z0) * Math.min(1, u); place(this.z); } this.z = z1; place(z1); } };
}

export const beats = {
  // morning: the report, and the walk to the car inside the ring
  async 'D11.Open'(g) {
    g.resetStage(); g.world.setSky('morning', 0); g.world.dustAmount = 0.3; g.sound.mood({ wind: 0.1, crowd: 0.1, drone: 0.04 });
    g.placeChariot(START[0] - 9, START[1] - 2, Math.PI); kingCar(g);
    const y = g.playAs('yudhishthira', START[0], START[1]); y.setPose('stand'); if (y.bowProp) y.bowProp.visible = false;
    const d = ring(g, START[0], START[1]);
    const a = g.arjuna; a.group.visible = true; a.pos.set(START[0] - 1.6, ground(START[0] - 1.6, START[1] - 1.2), START[1] - 1.2); a.face(START[0], START[1]); a.setPose('stand');
    const k = g.krishna; g.krishnaDrives = false; k.ground = ground; k.pos.set(START[0] + 1.7, ground(START[0] + 1.7, START[1] - 1.0), START[1] - 1.0); k.face(START[0], START[1]); k.setPose('stand'); k.grip = null; k.walkTo = null;
    (g.dayProps ||= []).push(() => { g.krishnaDrives = true; g.krishna.ground = null; });
    const ha = g.spawn('harita', START[0] - 0.3, START[1] - 1.9, { face: START }), nk = g.spawn('nakula', START[0] + 0.9, START[1] + 1.6, { face: [START[0], -300] });
    y.face(ha.pos.x, ha.pos.z); g.control = false; g.shot([START[0] + 2.4, y.pos.y + 1.6, START[1] + 2.6], [START[0] - 0.4, y.pos.y + 1.35, START[1] - 1.2], { fov: 42 }); await g.ui.fade(0, 1.2);
    await g.sayAll(['D11.Open.Harita.01', 'D11.Open.Yudhishthira.01', 'D11.Open.Harita.02', 'D11.Open.Arjuna.01', 'D11.Open.Harita.03']);
    g.shot([START[0] + 0.6, y.pos.y + 1.55, START[1] + 1.4], [a.pos.x, a.pos.y + 1.45, a.pos.z], { fov: 30 }); await g.say('D11.Open.Arjuna.02');
    g.shot([START[0] - 1.6, y.pos.y + 1.55, START[1] - 2.2], [y.pos.x, y.pos.y + 1.45, y.pos.z], { fov: 30 }); await g.say('D11.Open.Yudhishthira.02');
    g.shot([START[0] + 2.4, y.pos.y + 1.6, START[1] + 2.6], [START[0] - 0.4, y.pos.y + 1.35, START[1] - 1.2], { fov: 42 }); await g.say('D11.Open.Krishna.01'); g.endShot();
    // the walk: the ring keeps its place round him; if he outpaces it he has to stand until it closes
    const ku = g.spawn('kuvala', START[0] + 1.2, 31, { face: [START[0], 60] }); ha.pos.set(START[0] - 1.4, ground(START[0] - 1.4, 17), 17); ha.face(START[0], 60);
    const ve = g.spawn('vetra', START[0] - 2.3, 16.6, { face: [START[0], 60] });
    g.camYaw = Math.PI; g.snapCam = true; g.camDist = 5.6; g.control = true; g.objective('D11.Open.Obj', 'D11.Open.Fallback');
    let on = true, held = false, warned = false, last = y.pos.clone();
    (async () => { try { while (on) { await g.frame(); const moving = y.pos.distanceTo(last) > 0.002; last.copy(y.pos); const w = keep(d, y.pos.x, y.pos.z, moving);
      nk.walkTo = Math.hypot(nk.pos.x - y.pos.x - 0.9, nk.pos.z - y.pos.z - 1.6) > 0.5 ? { x: y.pos.x + 0.9, z: y.pos.z + 1.6, speed: 2.4 } : null;
      if (!d.walk) continue;
      if (!held && w > 3.0) { held = true; g.control = false; g.ui.setObjective(t('D11.Open.Obj.Wait'), ''); if (!warned) { warned = true; g.say('D11.Open.Nakula.01').catch(() => { }); } }
      else if (held && w < 0.8) { held = false; g.control = true; g.objective('D11.Open.Obj', 'D11.Open.Fallback'); } } } catch { } })();
    const leg = async (x, z, r) => { d.walk = true; await g.reach(x, z, { radius: r, auto: true }); d.walk = false; held = false; g.control = false; await g.until(() => keep(d, y.pos.x, y.pos.z, true) < 1.0); };
    await leg(START[0], 33.4, 1.6); y.face(ku.pos.x, ku.pos.z);
    g.shot([y.pos.x - 2.0, y.pos.y + 1.6, y.pos.z + 1.8], [ku.pos.x, ku.pos.y + 1.4, ku.pos.z], { fov: 36 }); await g.sayAll(['D11.Open.Kuvala.01', 'D11.Open.Yudhishthira.03']); g.endShot(); g.control = true;
    await leg(START[0], 19.2, 1.6); y.face(ha.pos.x, ha.pos.z);
    g.shot([y.pos.x + 2.2, y.pos.y + 1.6, y.pos.z + 1.6], [(ha.pos.x + ve.pos.x) / 2, ha.pos.y + 1.4, ha.pos.z], { fov: 36 }); await g.say('D11.Open.Harita.04');
    g.shot([ve.pos.x + 0.9, ve.pos.y + 1.55, ve.pos.z + 1.9], [ve.pos.x, ve.pos.y + 1.5, ve.pos.z], { fov: 28 }); await g.say('D11.Open.Vetra.01');
    g.shot([y.pos.x + 2.2, y.pos.y + 1.6, y.pos.z + 1.6], [(ha.pos.x + ve.pos.x) / 2, ha.pos.y + 1.4, ha.pos.z], { fov: 36 }); await g.say('D11.Open.Yudhishthira.04'); g.endShot(); g.control = true;
    ha.walkTo = { x: KCAR[0] - 3.2, z: KCAR[1] + 5.5, speed: 2.2 }; ve.walkTo = { x: KCAR[0] - 4.0, z: KCAR[1] + 6.4, speed: 2.2 };
    await leg(KCAR[0] + 2.2, KCAR[1] + 2.4, 1.8); on = false; y.face(KCAR[0], -300);
    g.shot([y.pos.x + 3.6, y.pos.y + 2.2, y.pos.z + 6.2], [y.pos.x - 0.8, y.pos.y + 1.2, y.pos.z - 1], { fov: 40 }); await g.say('D11.Open.Yudhishthira.05');
    await g.ui.fade(1, 0.8); g.endShot(); g.control = true; core.complete('arrived');
  },
  // the field: the ring is opened a man at a time
  async 'D11.Turn'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 0.6; g.sound.mood({ wind: 0.1, crowd: 0.2, drone: 0.06 });
    g.placeChariot(60, 10, Math.PI); const c = kingCar(g), sp = c.seat('rider'), cx = KCAR[0], cz = KCAR[1], gy = ground(cx, cz);
    const y = g.playAs('yudhishthira', sp.x, sp.z); y.pos.set(sp.x, sp.y, sp.z); y.face(cx, -300); y.setPose('stand'); const ys = spear(g, y); ys.setPose('spear');
    const d = ring(g, cx, cz); const D = dronaCar(g), dr = D.dr;
    const nk = g.spawn('nakula', cx + 1.6, cz + 0.4, { face: [cx, -300] }); if (!nk.bowProp) g.giveBow(nk); nk.setPose('bow');
    const ha = g.spawn('harita', cx - 1.7, cz + 1.2, { face: [cx, -300] }), ve = g.spawn('vetra', cx - 1.5, cz + 1.7, { face: [cx, cz] });
    const hidV = [], wide = () => { hidV.splice(0).forEach(h => { h.group.visible = true; }); wide0(); }, wide0 = () => g.shot([cx + 3.0, gy + 5.2, cz + 9.6], [cx - 0.6, gy + 0.6, cz - 6], { fov: 44 }), over = () => g.shot([sp.x + 0.5, sp.y + 2.3, sp.z - 1.5], [DCAR[0], gy + 1.2, D.z], { fov: 44 });   /* from over the yoke, clear of the canopy poles and his spear */
    const word = async () => { over(); g.objective('D11.Turn.Obj', 'D11.Turn.Fallback'); for (;;) { await g.frame(); g.ui.setPrompt('interact', t('D11.Turn.Prompt')); if (g.input.consume('interact')) break; } g.ui.setPrompt(); g.sound.conch?.(0, 220, 0.5); spread(d); wide(); await g.until(() => keep(d, cx, cz, true) < 0.5); for (const h of d.men) h.walkTo = null; keep(d, cx, cz, false); };
    const front = () => d.men.reduce((b, h) => (h.pos.z < b.pos.z ? h : b));
    g.control = false; wide(); await g.ui.fade(0, 1); g.objective('D11.Turn.Obj', 'D11.Turn.Fallback');
    const onVe = () => { const dx = cx - ve.pos.x, dz = cz - ve.pos.z, L = Math.hypot(dx, dz) || 1; g.shot([ve.pos.x + dx / L * 1.5 - dz / L * 0.45, ve.pos.y + 1.6, ve.pos.z + dz / L * 1.5 + dx / L * 0.45], [ve.pos.x, ve.pos.y + 1.28, ve.pos.z], { fov: 36 }); for (const h of d.men) if (Math.hypot(h.pos.x - ve.pos.x, h.pos.z - ve.pos.z) < 1.7) { h.group.visible = false; hidV.push(h); } };   // in front of the king, so his head is not in the lens
    g.shot([DCAR[0] + 3.5, ground(...DCAR) + 1.4, DCAR[1] + 9], [DCAR[0], ground(...DCAR) + 1.5, DCAR[1]], { fov: 34 }); const l1 = g.say('D11.Turn.Nakula.01').catch(() => { }); await D.to(-34, 3.2); await l1;
    over(); await g.say('D11.Turn.Yudhishthira.01');
    wide(); dr.setPose('windup'); await g.wait(0.3); dr.setPose('bow'); g.sound.twang(); fall(g, d, front(), chest(dr)); g.shake = 0.15; await g.wait(0.9); await g.say('D11.Turn.Nakula.02'); await word();
    await D.to(-22, 2.6); dr.setPose('windup'); await g.wait(0.3); dr.setPose('bow'); g.sound.twang(); fall(g, d, front(), chest(dr)); g.shake = 0.15; await g.wait(0.9);
    // the man who wants his judgment now
    onVe(); await g.sayAll(['D11.Turn.Vetra.01', 'D11.Turn.Harita.01']);
    const pick = await g.choose('He is asking now', [{ id: 'judged_now', text: t('D11.Turn.Choice.Now'), note: t('D11.Turn.Choice.Now.Sub') }, { id: 'judged_at_night', text: t('D11.Turn.Choice.Night'), note: t('D11.Turn.Choice.Night.Sub') }]); g.control = false;
    if (pick === 'judged_now') { y.face(ve.pos.x, ve.pos.z); g.shot([cx - 2.5, gy + 1.5, cz + 0.9], [y.pos.x, y.pos.y + 1.4, y.pos.z], { fov: 32 }); await g.say('D11.Turn.Yudhishthira.Now');
      onVe(); await g.say('D11.Turn.Vetra.Now'); spear(g, ve); ve.slot = Math.PI; d.men.push(ve); spread(d); y.face(cx, -300); wide(); await g.until(() => keep(d, cx, cz, true) < 0.5); for (const h of d.men) h.walkTo = null; }
    else { g.shot([cx - 2.5, gy + 1.5, cz + 0.9], [y.pos.x, y.pos.y + 1.4, y.pos.z], { fov: 32 }); await g.say('D11.Turn.Yudhishthira.Night'); onVe(); await g.say('D11.Turn.Vetra.Night');
      g.shot([cx - 2.5, gy + 1.5, cz + 0.9], [y.pos.x, y.pos.y + 1.4, y.pos.z], { fov: 32 }); await g.say('D11.Turn.Yudhishthira.Night2'); ve.walkTo = { x: cx + 0.2, z: cz + 2.6, speed: 2 }; await word(); }
    // he is through
    await D.to(-11, 2.6); for (let n = 0; n < 2; n++) { dr.setPose('windup'); await g.wait(0.25); dr.setPose('bow'); g.sound.twang(); const f = front(); fall(g, d, f.name === 'vetra' ? d.men.find(h => h !== f) : f, chest(dr)); g.shake = 0.2; await g.wait(0.6); }
    g.sound.mood({ wind: 0.06, crowd: 0.3, drone: 0.14 });
    g.shot([cx - 2.6, gy + 1.9, cz + 1.6], [dr.pos.x, dr.pos.y + 1.2, dr.pos.z], { fov: 30 }); await g.say('D11.Turn.Drona.01');
    g.shot([cx + 0.8, sp.y + 1.5, cz - 3.0], [y.pos.x, y.pos.y + 1.4, y.pos.z], { fov: 30 }); await g.say('D11.Turn.Yudhishthira.02'); await g.say('D11.Turn.Nakula.03');
    // Arjuna is not away
    g.shot([DCAR[0] - 3.2, gy + 1.4, D.z + 5.5], [dr.pos.x, dr.pos.y + 1.1, dr.pos.z], { fov: 34 });
    for (let i = 0; i < 9; i++) { const to = V(DCAR[0] + (i % 3 - 1) * 1.4, gy + 0.2 + (i % 2) * 1.2, D.z + 1.5 + (i % 4) * 0.5); shaft(g, V(to.x + 26, to.y + 3, to.z + 9), to); if (i % 3 === 0) g.sound.thud(); if (i === 4) { const e = D.esc[3]; e.setPose('slump'); } await g.wait(0.13); }
    g.placeChariot(cx + 9, cz - 4, Math.PI * 0.82); { const ch = g.chariot, a = g.arjuna, p = ch.seat('rider'); a.group.visible = true; a.pos.set(p.x, p.y, p.z); a.yaw = ch.yaw; a.setPose('bow'); }
    g.shot([cx + 6.2, gy + 1.7, cz + 0.6], [cx + 9, gy + 1.9, cz - 4], { fov: 34 }); await g.say('D11.Turn.Arjuna.01');
    g.shot([DCAR[0] - 3.2, gy + 1.4, D.z + 5.5], [dr.pos.x, dr.pos.y + 1.1, dr.pos.z], { fov: 34 }); dr.setPose('stand'); await g.say('D11.Turn.Drona.02');
    g.world.setSky('dusk', 5); g.sound.mood({ wind: 0.1, crowd: 0.06, drone: 0.08 }); g.sound.conch?.(0, 174, 1.6); wide(); const l2 = g.say('D11.Turn.Krishna.01').catch(() => { }); await D.to(-40, 5); await l2;
    await g.ui.fade(1, 1.2); g.endShot(); g.control = true; core.complete(pick);
  },
  // dusk: Arjuna walks in to what is left of the ring
  async 'D11.Close'(g) {
    g.resetStage(); g.world.setSky('dusk', 0); g.world.dustAmount = 0.2; g.sound.mood({ wind: 0.1, crowd: 0.03, drone: 0.1 });
    const now = (core.state().values || {})['D11.Judgment'] === 'judged_now', cx = KCAR[0], cz = KCAR[1], gy = ground(cx, cz); kingCar(g);
    const d = ring(g, cx, cz, 6); d.men.forEach((h, i) => { if (i % 2) { h.setPose('stand'); } });
    for (let i = 0; i < 4; i++) { const x = cx - 2.4 + i * 1.5 + (i % 2) * 0.4, z = cz - 4.6 - (i % 2) * 0.9, h = g.spawn('dead' + i, x, z, { role: 'guard' }); h.yaw = 0.6 + i * 1.3; h.group.rotation.y = h.yaw; h.setPose('lie'); h.pitch = -Math.PI / 2; h.dy = 0.2; }
    const y = g.spawn('yudhishthira', cx - 3.6, cz - 0.4, { face: [cx - 2.4, cz - 5] }); y.setPose('stand'); if (y.bowProp) y.bowProp.visible = false;
    let ve;
    if (now) { const a = 2.5 / 6 * 6.283; ve = spear(g, g.spawn('vetra', cx + Math.sin(a) * R, cz + Math.cos(a) * R, { face: [cx + Math.sin(a) * 40, cz + Math.cos(a) * 40] })); }
    else { ve = g.spawn('vetra', cx - 6.0, cz + 2.4, { face: [cx - 3.6, cz - 0.4] }); ve.setPose('stand'); }
    g.placeChariot(cx + 12, cz + 8, Math.PI); g.placePlayer(cx + 9, cz + 9, Math.PI); g.player.setPose('stand'); g.bow.visible = true;
    const k = g.krishna; g.krishnaDrives = false; k.ground = ground; k.pos.set(cx - 4.7, ground(cx - 4.7, cz + 1.3), cz + 1.3); k.face(y.pos.x, y.pos.z); k.setPose('stand'); k.grip = null; k.walkTo = null;
    (g.dayProps ||= []).push(() => { g.krishnaDrives = true; g.krishna.ground = null; });
    g.camYaw = Math.PI * 0.8; g.snapCam = true; await g.ui.fade(0, 1.6); g.objective('D11.Close.Obj', 'D11.Close.Fallback');
    await g.reach(cx - 2.7, cz + 1.3, { radius: 1.5, auto: true }); g.control = false; const p = g.player; p.face(y.pos.x, y.pos.z); y.face(p.pos.x, p.pos.z);
    const two = () => g.shot([cx - 7.2, gy + 1.6, cz - 2.6], [(y.pos.x + p.pos.x) / 2, gy + 1.35, (y.pos.z + p.pos.z) / 2], { fov: 36 }), onY = () => g.shot([p.pos.x - 0.5, gy + 1.6, p.pos.z + 0.9], [y.pos.x, y.pos.y + 1.45, y.pos.z], { fov: 28 });
    g.shot([cx - 5.4, gy + 1.0, cz - 7.4], [cx - 1.2, gy + 0.6, cz - 3.6], { fov: 38 }); await g.say('D11.Close.Yudhishthira.01'); two(); await g.say('D11.Close.Arjuna.01'); onY(); await g.say('D11.Close.Yudhishthira.02');
    if (now) { await g.say('D11.Close.Yudhishthira.Now'); g.shot([ve.pos.x + 1.0, ve.pos.y + 1.55, ve.pos.z - 1.9], [ve.pos.x, ve.pos.y + 1.45, ve.pos.z], { fov: 30 }); ve.face(y.pos.x, y.pos.z); await g.say('D11.Close.Vetra.Now'); }
    else { ve.walkTo = { x: y.pos.x - 1.2, z: y.pos.z + 0.6, speed: 1.4 }; g.shot([cx - 7.4, gy + 1.5, cz - 2.8], [y.pos.x, gy + 1.3, y.pos.z], { fov: 36 }); await g.until(() => !ve.walkTo); ve.face(y.pos.x, y.pos.z); await g.say('D11.Close.Vetra.Night'); y.face(ve.pos.x, ve.pos.z); await g.say('D11.Close.Yudhishthira.Night'); y.setPose('sit'); y.dy = -0.42; ve.setPose('sit'); ve.dy = -0.42; await g.wait(1.2); }
    two(); await g.say('D11.Close.Arjuna.02'); g.shot([p.pos.x - 1.4, gy + 1.6, p.pos.z - 1.2], [k.pos.x, k.pos.y + 1.5, k.pos.z], { fov: 28 }); await g.say('D11.Close.Krishna.01');
    two(); await g.say('D11.Close.Arjuna.03'); g.shot([cx + 3.4, gy + 4.6, cz + 9.5], [cx - 0.6, gy + 0.8, cz - 2], { fov: 40 }); await g.say('D11.Close.Yudhishthira.03'); await g.wait(1.4);
    await g.ui.fade(1, 1.8); g.endShot(); g.control = true; core.complete('ended');
  },
};

// Day 14 staging: "The Sun's Edge". The sun is the clock: every leg of the road moves it, and the one thing that cannot be
// hurried (watering the horses at noon) is given its time. Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';
import { Chariot } from './actors.js';

const A0 = [4, 44], T = [0, -74], B = [0, -118], J = [0, -176];
const chest = (h, y = 1.3) => h.pos.clone().setY(h.pos.y + y);
const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; };
function shaft(g, a, b) { const d = b.clone().sub(a), L = d.length(), m = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, Math.min(L, 9), 4), new THREE.MeshBasicMaterial({ color: 0xf4e6c0 })); m.position.copy(a).addScaledVector(d, 0.6); m.quaternion.setFromUnitVectors(V(0, 1, 0), d.normalize()); g.scene.add(m); setTimeout(() => g.scene.remove(m), 140); }
const spear = (g, h) => { if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; return h; };
const sun = (g, n, obj = 'D14.Open.Obj') => g.ui.setObjective(t(obj), t('D14.Sun.' + n));
function down(g, h, from) { shaft(g, from, chest(h)); h.walkTo = null; h.fallen = true; h.setPose('slump'); setTimeout(() => { h.setPose('lie'); h.pitch = -Math.PI / 2; h.dy = 0.2; if (h.spearProp) h.spearProp.visible = false; }, 600); }
function line(g, tag, x, z, n, face) { const men = []; for (let i = 0; i < n; i++) men.push(spear(g, g.spawn(tag + i, x + (i - (n - 1) / 2) * 2.1, z + (i % 2) * 1.5, { face, role: 'rival' }))); return men; }
async function loose(g, men, n = 4) { for (;;) { await g.frame(); g.ui.setPrompt('interact', t('D14.Loose')); if (g.input.consume('interact')) break; } g.ui.setPrompt(); const a = g.player; a.setPose('windup'); await g.wait(0.3); a.setPose('bow'); g.sound.twang(); const c = g.chariot.pos, left = men.filter(h => !h.fallen).sort((p, q) => Math.abs(p.pos.x - c.x) - Math.abs(q.pos.x - c.x)).slice(0, n); for (const h of left) { down(g, h, chest(a)); await g.wait(0.08); } g.sound.thud(); await g.wait(0.4); }
function setup(g) { g.world.noRanks = true; (g.dayProps ||= []).push(() => { g.world.noRanks = false; g.camFollow = false; g.krishnaDrives = true; g.krishna.ground = null; g.krishna.grip = null; }); }
// the host on either side of the road: cars, elephants and blocks of spearmen, so the way through is a lane and not a plain
function car(g, x, z, face, tag) { const c = new Chariot({ horses: 2, canopy: tag.length % 2 === 0, far: true }), yaw = Math.atan2(face[0] - x, face[1] - z); c.pos.set(x, ground(x, z), z); c.yaw = yaw; c.group.rotation.y = yaw; g.scene.add(c.group); c.update(0, ground, g.camera.position); c.group.updateMatrixWorld(true); (g.dayProps ||= []).push(() => g.scene.remove(c.group)); const p = c.seat('rider'), h = g.spawn(tag, p.x, p.z, { face, role: 'rival', pose: 'bow' }); h.ground = null; h.pos.y = p.y; g.giveBow(h); return c; }
function host(g, zs, face, tag) { zs.forEach((z, i) => { for (const sd of [-1, 1]) { const x = sd * (15 + (i % 2) * 5), id = tag + i + (sd > 0 ? 'r' : 'l'); if ((i + (sd > 0)) % 3 === 0) g.elephant(x + sd * 6, z - 4, { face, scale: 1.05 }); else car(g, x + sd * 4, z - 3, face, id + 'c' + (i % 2 ? 'x' : '')); for (let j = 0; j < 5; j++) spear(g, g.spawn(id + j, x + sd * j * 1.9, z + (j % 2) * 1.4, { face, role: 'rival' })); } }); }
const ride = (g) => { g.endShot(); g.camYaw = g.chariot.yaw; g.snapCam = true; g.camFollow = true; };

export const beats = {
  // dawn to noon: round the teacher and through the lines, with the sun counted aloud
  async 'D14.Open'(g) {
    g.resetStage(); setup(g); g.world.setSky('dawn', 0); g.world.dustAmount = 0.3; g.sound.mood({ wind: 0.1, crowd: 0.2, drone: 0.08 });
    g.placeChariot(A0[0], A0[1], Math.PI); g.mount(false); const c = g.chariot, a = g.player, k = g.krishna; c.group.updateMatrixWorld(true); const gy = ground(...A0);
    const dc = car(g, 0, 10, A0, 'dcar'), dp = dc.seat('rider'), dr = g.spawn('drona', dp.x, dp.z, { face: A0, pose: 'bow' }); dr.ground = null; dr.pos.y = dp.y; g.giveBow(dr); host(g, [8, -24, -50], [A0[0], 40], 'ho'); const l0 = line(g, 'la', 0, 6, 9, A0), l1 = line(g, 'lb', 2, -26, 9, [2, 40]), l2 = line(g, 'lc', -2, -52, 9, [-2, 40]);
    const onK = () => g.shot([c.pos.x - 1.9, ground(c.pos.x, c.pos.z) + 1.9, c.pos.z - 2.6], [k.pos.x, k.pos.y + 1.25, k.pos.z], { fov: 28 }), onA = () => g.shot([c.pos.x + 1.9, ground(c.pos.x, c.pos.z) + 2.0, c.pos.z - 2.4], [a.pos.x, a.pos.y + 1.5, a.pos.z], { fov: 28 });
    g.control = false; g.shot([A0[0] + 3, gy + 2.4, A0[1] + 6], [A0[0] - 30, gy + 6, A0[1] - 60], { fov: 40 }); await g.ui.fade(0, 1.4); sun(g, 1);
    await g.say('D14.Open.Krishna.01'); onA(); await g.say('D14.Open.Arjuna.01'); onK(); await g.say('D14.Open.Krishna.02');
    ride(g); g.world.setSky('morning', 30); await g.driveTo([[A0[0], 32], [3, 22]], { speed: 8 }); g.camFollow = false;
    g.shot([c.pos.x + 2.4, gy + 2.2, c.pos.z + 2], [dr.pos.x, dr.pos.y + 1.45, dr.pos.z], { fov: 24 }); await g.say('D14.Open.Drona.01'); onA(); await g.say('D14.Open.Arjuna.02');
    ride(g); await g.driveTo([[9, 16], [10, 8], [5, 0]], { speed: 7 }); dr.face(c.pos.x, c.pos.z); g.say('D14.Open.Drona.02').catch(() => { }); await g.driveTo([[2, -8], [2, -14]], { speed: 8 }); await g.until(() => !g.speaker);
    sun(g, 2); g.say('D14.Open.Krishna.03').catch(() => { }); await loose(g, l1); await loose(g, l1, 3); g.world.setSky('battle', 25); await g.driveTo([[2, -30], [-2, -40]], { speed: 9 }); await g.until(() => !g.speaker);
    g.say('D14.Open.Arjuna.03').catch(() => { }); await loose(g, l2); await g.until(() => !g.speaker); sun(g, 3); g.say('D14.Open.Krishna.04').catch(() => { }); await loose(g, l2, 3);
    await g.driveTo([[-2, -56], [T[0], T[1] + 6], [T[0], T[1]]], { speed: 6 }); g.camFollow = false; await g.until(() => !g.speaker); onK(); await g.say('D14.Open.Krishna.05');
    await g.ui.fade(1, 0.9); g.endShot(); g.control = true; core.complete('arrived');
  },
  // noon: water out of dry ground, and the time a horse takes to drink
  async 'D14.Turn'(g) {
    g.resetStage(); setup(g); g.world.setSky('battle', 0); g.world.dustAmount = 0.5; g.sound.mood({ wind: 0.2, crowd: 0.08, drone: 0.06 });
    g.placeChariot(T[0], T[1], Math.PI); g.mount(false); const c = g.chariot, a = g.player, k = g.krishna; c.group.updateMatrixWorld(true); const gy = ground(...T), hz = T[1] - 4.2;
    const far = line(g, 'lw', 0, T[1] - 30, 11, T); host(g, [T[1] - 30, T[1] + 26], T, 'hw'); const HS = [[-2.6, 5.0, 0.5], [-0.9, 6.8, -0.3], [0.9, 5.0, 0.25], [2.4, 6.6, -0.6]]; (g.dayProps ||= []).push(() => c.horses.forEach((h, i) => { h.group.position.set([-1.32, -0.44, 0.44, 1.32][i], 0, 3.0); h.group.rotation.y = 0; h.drink = 0; }));
    const onK = () => g.shot([c.pos.x - 1.9, gy + 1.9, c.pos.z - 2.6], [k.pos.x, k.pos.y + 1.25, k.pos.z], { fov: 28 }), onA = () => g.shot([c.pos.x + 1.9, gy + 2.0, c.pos.z - 2.4], [a.pos.x, a.pos.y + 1.5, a.pos.z], { fov: 28 }), wide = () => g.shot([T[0] + 8, gy + 2.4, T[1] + 1.5], [T[0], gy + 0.9, T[1] - 5.5], { fov: 42 });
    g.control = false; onA(); await g.ui.fade(0, 1); sun(g, 3, 'D14.Turn.Obj'); await g.say('D14.Turn.Arjuna.01'); onK(); await g.say('D14.Turn.Krishna.01'); onA(); await g.say('D14.Turn.Arjuna.02');
    wide(); g.objective('D14.Turn.Obj', 'D14.Turn.Fallback'); for (;;) { await g.frame(); g.ui.setPrompt('interact', t('D14.Turn.Strike')); if (g.input.consume('interact')) break; } g.ui.setPrompt();
    a.setPose('windup'); await g.wait(0.3); a.setPose('bow'); g.sound.twang(); shaft(g, chest(a), V(T[0] + 1.5, gy, hz - 1.5)); g.sound.thud(); g.shake = 0.3;
    // the water rises round the horses' feet
    const pool = prop(g, new THREE.Mesh(new THREE.CircleGeometry(4.6, 40), new THREE.MeshStandardMaterial({ color: 0x2a3a3a, roughness: 0.05, metalness: 0.9, transparent: true, opacity: 0.8, envMapIntensity: 0.9 }))); pool.rotation.x = -Math.PI / 2; pool.position.set(T[0], gy + 0.05, T[1] - 5.9); pool.scale.setScalar(0.01);
    // the roof of arrows: posts and a lattice of shafts
    const roof = new THREE.Group(), reed = new THREE.MeshStandardMaterial({ color: 0x8a7448, roughness: 0.8 }); for (const [x, z] of [[-3.4, -3.4], [3.4, -3.4], [-3.4, 3.4], [3.4, 3.4]]) { for (let j = 0; j < 3; j++) { const p = new THREE.Mesh(new THREE.CylinderGeometry(0.02, 0.02, 3.3, 5), reed); p.position.set(x + j * 0.08, 1.65, z + (j % 2) * 0.08); p.rotation.z = (j - 1) * 0.04; roof.add(p); } }
    for (let i = 0; i < 46; i++) { const s = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, 7.2, 4), reed), u = i / 45 * 6.8 - 3.4; s.position.set(i % 2 ? u : 0, 3.3 + (i % 3) * 0.02, i % 2 ? 0 : u); s.rotation.set(i % 2 ? Math.PI / 2 : 0, 0, i % 2 ? 0 : Math.PI / 2); s.rotation.y = (i * 7 % 5 - 2) * 0.02; s.castShadow = true; roof.add(s); }
    roof.position.set(T[0], gy, T[1] - 5.9); roof.scale.y = 0.01; prop(g, roof); g.sound.tone(196, 2.4, { type: 'sine', gain: 0.08, slide: 1.5 });
    for (let u = 0; u < 1; u += (await g.frame()) / 3) { pool.scale.setScalar(Math.min(1, u)); roof.scale.y = Math.min(1, u * 1.4); } pool.scale.setScalar(1); roof.scale.y = 1;
    onK(); await g.say('D14.Turn.Krishna.02');
    // on foot: Krishna at the horses' heads
    g.endShot(); g.krishnaDrives = false; k.ground = ground; k.grip = null; c.horses.forEach((h, i) => { h.group.position.set(HS[i][0], 0, HS[i][1]); h.group.rotation.y = HS[i][2]; h.drink = i === 0 ? 0 : 42; }); k.pos.set(T[0] + 1.5, gy, T[1] - 8.0); k.face(T[0] + 2.6, T[1] - 7.7); k.setPose('work'); g.dismount(); a.pos.set(T[0] + 3.2, gy, T[1] + 0.5); a.face(T[0], hz); g.camYaw = Math.PI; g.snapCam = true; sun(g, 4, 'D14.Turn.Obj');
    wide(); await g.say('D14.Turn.Arjuna.03'); await g.say('D14.Turn.Krishna.03');
    g.shot([T[0] + 3.6, gy + 1.5, T[1] - 11.2], [T[0] + 0.6, gy + 1.05, T[1] - 6.2], { fov: 38 });   /* in under the roof: Krishna at the horses' heads over the water, not Arjuna's back at the frame edge */
    const pick = await g.choose('While they drink', [{ id: 'stayed_with_horses', text: t('D14.Turn.Choice.Stay'), note: t('D14.Turn.Choice.Stay.Sub') }, { id: 'kept_watch', text: t('D14.Turn.Choice.Watch'), note: t('D14.Turn.Choice.Watch.Sub') }]); g.endShot(); g.control = true; g.world.setSky('battle', 0);
    if (pick === 'stayed_with_horses') { await g.reach(T[0] + 3.3, T[1] - 6.9, { radius: 1.5, prompt: t('D14.Turn.Hold') }); g.control = false; a.pos.set(T[0] + 3.3, gy, T[1] - 6.9); a.face(T[0] + 2.9, T[1] - 6.0); a.setPose('support'); g.shot([T[0] + 5.4, gy + 1.6, T[1] - 3.4], [T[0] + 2.5, gy + 1.25, T[1] - 6.2], { fov: 36 }); await g.say('D14.Turn.Krishna.Stay'); await g.say('D14.Turn.Arjuna.Stay'); await g.wait(2.5); g.sound.thud(); await g.say('D14.Turn.Krishna.Stay2'); }
    else { g.say('D14.Turn.Arjuna.Watch').catch(() => { }); await g.reach(T[0] + 1, T[1] - 12.5, { radius: 1.6, prompt: t('D14.Turn.Stand') }); g.control = false; a.face(T[0], T[1] - 40); a.setPose('bow'); await g.until(() => !g.speaker); g.shot([T[0] + 3, gy + 1.7, hz - 4.6], [a.pos.x, gy + 1.4, a.pos.z], { fov: 36 }); await g.say('D14.Turn.Krishna.Watch'); g.shot([a.pos.x + 1.4, gy + 1.8, a.pos.z + 2.6], [T[0], gy + 1.2, T[1] - 34], { fov: 40 }); await g.wait(3.5); await g.say('D14.Turn.Arjuna.Watch2'); }
    // the time it takes
    wide(); g.cine.drift = V(-0.12, 0, 0); sun(g, 5, 'D14.Turn.Obj'); await g.wait(5); c.horses.forEach(h => { h.drink = 0; }); await g.say('D14.Turn.Krishna.04'); a.setPose('stand'); await g.say('D14.Turn.Arjuna.04'); await g.say('D14.Turn.Krishna.05');
    await g.ui.fade(1, 0.9); g.endShot(); g.control = true; core.complete(pick);
  },
  // afternoon to sunset: the arm, the covered sun, the shot
  async 'D14.Close'(g) {
    g.resetStage(); setup(g); g.world.setSky('battle', 0); g.world.dustAmount = 0.6; g.sound.mood({ wind: 0.1, crowd: 0.24, drone: 0.1 });
    const stay = (core.state().values || {})['D14.Water'] === 'stayed_with_horses'; g.placeChariot(B[0], B[1], Math.PI); g.mount(false); const c = g.chariot, a = g.player, k = g.krishna; c.group.updateMatrixWorld(true); const gy = ground(...B);
    const sx = B[0] + 5.5, sz = B[1] - 4.5, sa = g.spawn('satyaki', sx, sz, { face: [sx + 2, sz] }); sa.setPose('slump'); sa.dy = -0.62; const bu = g.spawn('bhurishravas', sx + 1.0, sz + 0.3, { face: [sx, sz] }); bu.setPose('strike');
    const sw = new THREE.Mesh(new THREE.BoxGeometry(0.05, 0.9, 0.012), new THREE.MeshStandardMaterial({ color: 0xb8b8c0, metalness: 1, roughness: 0.3 })); { const hnd = bu.rig.byName.hand_r.o; hnd.add(sw); sw.scale.setScalar(1 / bu.scale); sw.position.set(0, 0.5 / bu.scale, 0); (g.dayProps ||= []).push(() => sw.removeFromParent()); }
    host(g, [B[1] - 22, J[1] + 34, J[1] + 6], B, 'hc'); for (let i = 0; i < 6; i++) car(g, J[0] + (i - 2.5) * 5.5, J[1] + 5 + (i % 2) * 2, B, 'sx' + i); const six = line(g, 'six', J[0], J[1] + 9.5, 12, B), ja = g.spawn('jayadratha', J[0], J[1], { face: B }); for (let i = 0; i < 6; i++) spear(g, g.spawn('jg' + i, J[0] + (i - 2.5) * 1.6, J[1] + 2.5, { face: B, role: 'rival' }));
    const onK = () => g.shot([c.pos.x - 1.9, ground(c.pos.x, c.pos.z) + 1.9, c.pos.z - 2.6], [k.pos.x, k.pos.y + 1.25, k.pos.z], { fov: 28 }), onA = () => g.shot([c.pos.x + 1.9, ground(c.pos.x, c.pos.z) + 2.0, c.pos.z - 2.4], [a.pos.x, a.pos.y + 1.5, a.pos.z], { fov: 28 }), two = () => g.shot([sx - 2.2, gy + 1.5, sz + 3.2], [sx + 0.6, gy + 1.0, sz], { fov: 34 });
    g.control = false; two(); await g.ui.fade(0, 1); sun(g, 5, 'D14.Close.Obj'); await g.say('D14.Close.Krishna.01'); onA(); await g.say('D14.Close.Arjuna.01'); onK(); await g.say('D14.Close.Krishna.02');
    two(); g.objective('D14.Close.Obj', 'D14.Close.Fallback'); sun(g, 5, 'D14.Close.Obj'); for (;;) { await g.frame(); g.ui.setPrompt('interact', t('D14.Loose')); if (g.input.consume('interact')) break; } g.ui.setPrompt();
    a.setPose('windup'); await g.wait(0.3); a.setPose('bow'); g.sound.twang(); shaft(g, chest(a), chest(bu, 1.7)); g.sound.thud(); bu.setPose('stand'); bu.grip = null; { const fa = bu.rig.byName.lowerarm_r.o; fa.scale.setScalar(0.001); (g.dayProps ||= []).push(() => fa.scale.setScalar(1)); } g.scene.attach(sw); sw.position.set(sx + 1.5, gy + 0.03, sz + 1.0); sw.rotation.set(Math.PI / 2, 0, 0.6); (g.dayProps ||= []).push(() => g.scene.remove(sw)); bu.face(c.pos.x, c.pos.z); await g.wait(1);
    g.shot([sx - 0.8, gy + 1.6, sz + 2.0], [bu.pos.x, gy + 1.5, bu.pos.z], { fov: 28 }); await g.say('D14.Close.Bhurishravas.01'); onA(); await g.say('D14.Close.Arjuna.02');
    // he sits down to die; Satyaki gets up. Seen from the car, at a distance.
    g.shot([sx - 3, gy + 1.9, sz + 4.5], [sx + 2, gy + 0.8, sz - 0.4], { fov: 38 }); bu.walkTo = { x: sx + 4, z: sz - 1, speed: 1.2 }; await g.wait(2.6); bu.walkTo = null; bu.setPose('slump'); bu.dy = -0.62; await g.say('D14.Close.Krishna.03');
    sa.dy = 0; sa.setPose('stand'); await g.wait(0.8); sa.walkTo = { x: sx + 3.2, z: sz - 0.8, speed: 2.4 }; onK(); await g.say('D14.Close.Krishna.04'); g.shot([sx - 2, gy + 1.8, sz + 3.6], [sx + 3.4, gy + 0.9, sz - 0.8], { fov: 34 }); sa.setPose('strike'); await g.wait(0.7); g.sound.thud(); bu.setPose('lie'); bu.pitch = -Math.PI / 2; bu.dy = 0.2; sa.walkTo = null;
    g.world.setSky('dusk', 40); onA(); await g.say('D14.Close.Arjuna.03');
    // on, to the six
    ride(g); await g.driveTo([[B[0] - 2, B[1] - 14], [J[0], J[1] + 30], [J[0], J[1] + 22]], { speed: 10 }); g.camFollow = false; sun(g, 6, 'D14.Close.Obj');
    const jy = ground(J[0], J[1] + 22), far = () => g.shot([J[0] + 3, jy + 2.6, J[1] + 26], [J[0], jy + 1.2, J[1] + 4], { fov: 36 }); far(); await g.say('D14.Close.Krishna.05'); onA(); await g.say('D14.Close.Arjuna.04'); onK(); await g.say('D14.Close.Krishna.06');
    // the sun is covered
    g.shot([J[0] + 5, jy + 2.0, J[1] + 19.5], [J[0] - 60, jy + 20, J[1] + 40], { fov: 44 }); g.world.setSky('night', 3.5); g.sound.mood({ wind: 0.25, crowd: 0.02, drone: 0.14 }, 3); sun(g, 7, 'D14.Close.Obj'); await g.wait(4.2);
    for (const h of six) { h.setPose('stand'); } ja.walkTo = { x: J[0] + 1, z: J[1] + 15, speed: 2.2 }; far(); await g.wait(5.5); ja.walkTo = null; ja.setPose('point'); g.shot([ja.pos.x + 1.0, jy + 1.6, ja.pos.z + 2.4], [ja.pos.x, jy + 1.55, ja.pos.z], { fov: 28 }); await g.say('D14.Close.Jayadratha.01');
    g.world.setSky('dusk', 1.4); g.sound.mood({ wind: 0.1, crowd: 0.2, drone: 0.1 }, 1); sun(g, 8, 'D14.Close.Obj'); onK(); await g.say('D14.Close.Krishna.07');
    far(); for (;;) { await g.frame(); g.ui.setPrompt('interact', t('D14.Loose')); if (g.input.consume('interact')) break; } g.ui.setPrompt(); a.setPose('windup'); await g.wait(0.3); a.setPose('bow'); g.sound.twang(); shaft(g, chest(a), chest(ja, 1.6)); g.sound.thud(); g.shake = 0.3; g.shot([J[0] + 2.6, jy + 1.6, J[1] + 17.5], [ja.pos.x, jy + 1.0, ja.pos.z], { fov: 34 }); ja.setPose('slump'); await g.wait(0.6); ja.setPose('lie'); ja.pitch = -Math.PI / 2; ja.dy = 0.2; await g.wait(1.8);
    onA(); await g.say('D14.Close.Arjuna.05'); onK(); await g.say('D14.Close.Krishna.08'); onA(); await g.say(stay ? 'D14.Close.Arjuna.Stay' : 'D14.Close.Arjuna.Watch');
    g.sound.drum?.(); g.shot([J[0] + 5, jy + 3, J[1] + 30], [J[0] - 30, jy + 4, J[1] - 40], { fov: 42 }); await g.wait(1.2); await g.say('D14.Close.Krishna.09');
    await g.ui.fade(1, 1.8); g.endShot(); g.control = true; core.complete('ended');
  },
};

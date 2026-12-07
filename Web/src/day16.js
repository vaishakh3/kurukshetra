// Day 16 staging: "The Other Side of the Sun". Karna takes the army and walks down through the Kaurava camp, seen for
// the first time from inside; a spearman asks him for a gift. On the field he strips Nakula of bow, car and driver, and
// the encounter ends with a shot that is offered and must not be taken. At dusk Nakula walks back to his brothers.
// Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';
import { Chariot } from './actors.js';

const TENT = [0, -272], FIRE = [-5, -250], ASK = [4, -232], CAR = [0, -212], KF = [0, -34], NF = [0, -12], HOME = [-6, 276];
const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; };
const spear = (g, h) => { if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; return h; };
const chest = h => V(h.pos.x, h.pos.y + 1.35, h.pos.z);
function shaft(g, a, b) { const d = b.clone().sub(a), L = d.length(), m = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, Math.min(L, 9), 4), new THREE.MeshBasicMaterial({ color: 0xf4e6c0 })); m.position.copy(a).addScaledVector(d, 0.6); m.quaternion.setFromUnitVectors(V(0, 1, 0), d.normalize()); g.scene.add(m); setTimeout(() => g.scene.remove(m), 140); }
function setup(g, sky, dust = 0.3) { g.resetStage(); const d = g.d16 = { on: true }; g.world.setSky(sky, 0); g.world.noRanks = true; g.world.dustAmount = dust; g.krishnaDrives = false; g.placeChariot(60, 120, Math.PI);
  (g.dayProps ||= []).push(() => { d.on = false; g.d16 = null; g.krishnaDrives = true; g.world.noRanks = false; g.camDist = 4.4; }); return d; }
function car(g, x, z, yaw, opts = {}) { const c = new Chariot({ horses: 2, canopy: false, ...opts }); c.pos.set(x, ground(x, z), z); c.yaw = yaw; c.group.rotation.y = yaw; g.scene.add(c.group); c.update(0, ground, g.camera.position); c.group.updateMatrixWorld(true); (g.dayProps ||= []).push(() => g.scene.remove(c.group)); return c; }
const seat = (h, c, which) => { const p = c.seat(which); h.ground = null; h.seated = true; h.pos.set(p.x, p.y, p.z); return p; };
// the ring: a plain gold band, on the arm, in the hand or in a spear's binding
function ring(g) { const m = prop(g, new THREE.Mesh(new THREE.TorusGeometry(0.055, 0.012, 10, 28), new THREE.MeshStandardMaterial({ color: 0xe0b040, metalness: 1, roughness: 0.25 }))); m.castShadow = true; return m; }
function neckBow(g) { const b = new THREE.Group(), wood = new THREE.MeshStandardMaterial({ color: 0x5a3418, roughness: 0.5 }); const arc = new THREE.Mesh(new THREE.TorusGeometry(0.62, 0.02, 8, 40, 2.3), wood); arc.rotation.z = Math.PI / 2 - 1.15; const L = 2 * 0.62 * Math.sin(1.15), s = new THREE.Mesh(new THREE.CylinderGeometry(0.004, 0.004, L, 4), new THREE.MeshBasicMaterial({ color: 0xe8dcc0 })); s.position.x = 0.62 * Math.cos(1.15); b.add(arc, s); b.traverse(o => { o.castShadow = true; }); return prop(g, b); }
const press = async (g, key) => { for (;;) { await g.frame(); g.ui.setPrompt('interact', t(key)); if (g.input.consume('interact')) break; } g.ui.setPrompt(); };
const stop = async (g, x, z, r = 2.4) => { await g.reach(x, z, { radius: r, auto: true }); g.control = false; g.ui.setPrompt(); };
// the two hosts stopped behind their lines: cars, elephants and blocks of spearmen, so the duel is watched by armies and not by one thin row
function host(g, zK, zP) { let n = 0; for (const [z0, face, role, dir, tag] of [[zK, [0, 100], 'rival', -1, 'hk'], [zP, [0, -100], 'guard', 1, 'hp']]) for (let r = 0; r < 3; r++) for (const sd of [-1, 1]) {
  const z = z0 + dir * (7 + r * 9), x = sd * (9 + r * 4 + (n++ % 2) * 3), yaw = dir < 0 ? 0 : Math.PI;
  if ((r + (sd > 0)) % 2 === 0) g.elephant(x + sd * 7, z + dir * 3, { face, scale: 1.05 }); else { const c = car(g, x + sd * 6, z + dir * 2, yaw, { far: true, canopy: r === 1 }), p = c.seat('rider'), h = g.spawn(tag + r + sd + 'c', p.x, p.z, { face, role, pose: 'bow' }); h.ground = null; h.pos.y = p.y; g.giveBow(h); }
  for (let j = 0; j < 4; j++) spear(g, g.spawn(tag + r + sd + j, x + sd * (j * 1.9 - 3), z + (j % 2) * 1.3, { face, role })); } }
// a single taken from the side the other speaker stands on, never through him
const facing = (g, h, o, dist = 2.2, off = 0.75, fov = 30) => { const dx = o.pos.x - h.pos.x, dz = o.pos.z - h.pos.z, L = Math.hypot(dx, dz) || 1; g.shot([h.pos.x + dx / L * dist - dz / L * off, h.pos.y + 1.62, h.pos.z + dz / L * dist + dx / L * off], [h.pos.x, h.pos.y + 1.5, h.pos.z], { fov }); };
const on = (g, h, dx = 1.2, dz = 2.6, fov = 30, up = 0) => g.shot([h.pos.x + dx, h.pos.y + 1.65 + up, h.pos.z + dz], [h.pos.x, h.pos.y + 1.5 + up, h.pos.z], { fov });

export const beats = {
  // dawn in the Kaurava camp: the command, the fire, the man who asks
  async 'D16.Open'(g) {
    setup(g, 'dawn', 0.2); g.sound.mood({ wind: 0.12, crowd: 0.1, drone: 0.12 });
    const k = g.playAs('karna', TENT[0] + 1.2, TENT[1] + 5); k.setPose('stand'); const gy = k.pos.y, du = g.spawn('duryodhana', TENT[0] - 1.0, TENT[1] + 2.4, { face: [k.pos.x, k.pos.z] }); k.face(du.pos.x, du.pos.z);
    for (let i = 0; i < 6; i++) spear(g, g.spawn('kg' + i, TENT[0] + (i < 3 ? -4.5 : 4.5), TENT[1] + 3 + (i % 3) * 2.4, { face: [TENT[0], TENT[1] + 5 + (i % 3) * 2.4], role: 'rival' }));
    // the other camp awake: companies forming up, an elephant being readied and carts along both sides of the way down to the car
    { let n = 0; for (let u = 0.12; u < 0.95; u += 0.14) for (const sd of [-1, 1]) { const x = TENT[0] + (CAR[0] - TENT[0]) * u + sd * (9 + (n % 3) * 2.5), z = TENT[1] + 5 + (CAR[1] - TENT[1] - 5) * u, m = n++ % 4;
      if (m === 0) g.elephant(x + sd * 6, z, { face: [x, z + 40], scale: 1 }); if (m === 2) prop(g, g.world.cart(x + sd * 4, z + 2, n * 0.9, false));
      for (let j = 0; j < 5; j++) spear(g, g.spawn('cw' + n + '_' + j, x + sd * (j % 3) * 1.6, z + (j > 2) * 1.5, { face: [x - sd * 9, z + 1], role: 'rival' })); } }
    // the way itself: tents close on either hand, banked fires with men sitting at them, water pots, so the walk is a camp street and not open ground
    { const own = o => { (g.dayProps ||= []).push(() => o.parent && o.parent.remove(o)); return o; }; let n = 0; for (let z = TENT[1] + 12; z < CAR[1] - 6; z += 7.5) { const sd = n % 2 ? 1 : -1, x = sd * (6.2 + (n % 3) * 0.7);
      own(g.world.tent(x + sd * 2.5, z, 0.8 + (n % 3) * 0.08, n % 2 ? 0xcdbb98 : 0xd8c8a6)); own(g.world.pot(x - sd * 0.6, z + 2.2, 0.9));
      if (n % 2 === 0 && Math.abs(z - FIRE[1]) > 6) { const fx = -sd * 4.6, fz = z + 3; own(g.world.fire(fx, fz, false)); for (let j = 0; j < 2; j++) { const m = g.spawn('cs' + n + '_' + j, fx + (j ? 1.3 : -1.2), fz + (j ? 0.6 : -0.5), { face: [fx, fz], pose: 'sit', role: j ? 'rival' : 'son1' }); m.dy = -0.45; } } n++; } }
    const s1 = g.spawn('ksoldier', FIRE[0] - 1.5, FIRE[1] + 0.3, { face: FIRE, pose: 'sit', role: 'rival' }), s2 = g.spawn('ksoldier2', FIRE[0] + 0.4, FIRE[1] - 1.5, { face: FIRE, pose: 'sit', role: 'son1' }); s1.dy = s2.dy = -0.45;
    const dh = spear(g, g.spawn('dhruva', ASK[0], ASK[1], { face: [0, ASK[1]], role: 'dhruva' })), line4 = []; for (let i = 0; i < 7; i++) line4.push(spear(g, g.spawn('kl' + i, ASK[0] + 3.2 + (i % 2) * 1.6, ASK[1] - 6 + i * 2, { face: [0, ASK[1] - 6 + i * 2], role: 'rival' })));
    const C = car(g, CAR[0], CAR[1], 0, { emblem: ['girth', '#f1e6c8', '#8a1f14'] }), dv = g.spawn('kdriver', 0, 0, { role: 'kdriver' }); seat(dv, C, 'driver'); dv.face(CAR[0], 300); dv.setPose('reins');
    const r = ring(g); let ringOn = k; (async () => { try { for (;;) { await g.frame(); if (!g.d16) break; if (!ringOn) continue; const b = ringOn.rig.byName[ringOn === k ? 'lowerarm_l' : 'hand_r']; b.o.getWorldPosition(r.position); if (ringOn === k) { r.position.y += 0.1; r.scale.setScalar(0.92); r.rotation.set(Math.PI / 2, 0, 0); } else { r.position.y += 0.03; r.scale.setScalar(0.8); r.rotation.set(0.5, 0, 0.3); } } } catch { } })();
    g.control = false; g.shot([k.pos.x + 2.6, gy + 1.7, k.pos.z + 3.4], [TENT[0], gy + 1.5, TENT[1] + 3.4], { fov: 40 }); await g.ui.fade(0, 1.6);
    on(g, du, 1.4, 2.4); await g.say('D16.Open.Dur.01'); on(g, k, -1.3, -2.4); await g.say('D16.Open.Karna.01'); on(g, du, 1.4, 2.4); await g.say('D16.Open.Dur.02'); on(g, k, -1.3, -2.4); await g.say('D16.Open.Karna.02');
    k.face(0, 300); g.endShot(); g.control = true; g.camYaw = 0; g.snapCam = true; g.objective('D16.Open.Obj', 'D16.Open.Fallback');
    // the fire
    await stop(g, FIRE[0] + 2.6, FIRE[1] + 1.6); k.face(...FIRE); const fy = ground(...FIRE); g.shot([FIRE[0] + 1.6, fy + 1.1, FIRE[1] + 3.2], [FIRE[0] - 0.6, fy + 0.8, FIRE[1] - 0.4], { fov: 38 }); await g.say('D16.Open.Fire.01'); await g.say('D16.Open.Fire.02');
    s1.dy = s2.dy = 0; s1.setPose('stand'); s2.setPose('stand'); s1.face(k.pos.x, k.pos.z); s2.face(k.pos.x, k.pos.z); await g.say('D16.Open.Fire.03'); on(g, k, -1.4, -2.4); await g.say('D16.Open.Karna.03'); s1.setPose('sit'); s2.setPose('sit'); s1.dy = s2.dy = -0.45; s1.face(...FIRE); s2.face(...FIRE);
    k.face(0, 300); g.endShot(); g.control = true; g.objective('D16.Open.Obj', 'D16.Open.Fallback');
    // Dhruva
    await stop(g, ASK[0] - 2.4, ASK[1] - 0.4, 2.2); k.face(dh.pos.x, dh.pos.z); dh.face(k.pos.x, k.pos.z); const two = () => g.shot([ASK[0] - 1.6, gy + 1.6, ASK[1] + 3.6], [ASK[0] - 1.1, ground(...ASK) + 1.4, ASK[1] - 0.2], { fov: 34 }), onD = () => g.shot([k.pos.x + 0.5, k.pos.y + 1.7, k.pos.z + 1.5], [dh.pos.x, dh.pos.y + 1.5, dh.pos.z], { fov: 28 }), onK = () => g.shot([dh.pos.x - 0.5, dh.pos.y + 1.7, dh.pos.z + 1.6], [k.pos.x, k.pos.y + 1.5, k.pos.z], { fov: 28 });
    onD(); await g.say('D16.Open.Dhruva.01'); onK(); await g.say('D16.Open.Karna.04');
    two(); const pick = await g.choose(t('D16.Open.Choice'), [{ id: 'gave_it_openly', text: t('D16.Open.Choice.Open'), note: t('D16.Open.Choice.Open.Sub') }, { id: 'gave_it_unseen', text: t('D16.Open.Choice.Unseen'), note: t('D16.Open.Choice.Unseen.Sub') }]);
    if (pick === 'gave_it_openly') { two(); k.setPose('glove'); await g.wait(0.9); k.setPose('point'); dh.spearProp.visible = false; dh.setPose('windup'); dh.grip = null; ringOn = dh; await g.wait(0.6); line4.forEach(h => h.face(dh.pos.x, dh.pos.z)); onK(); await g.say('D16.Open.Karna.Open'); k.setPose('stand'); g.shot([ASK[0] - 4, gy + 1.9, ASK[1] + 5], [ASK[0] + 3, gy + 1.3, ASK[1] - 1], { fov: 42 }); await g.say('D16.Open.Dhruva.Open'); onK(); await g.say('D16.Open.Karna.Open.02'); }
    else { onK(); await g.say('D16.Open.Karna.Unseen'); onD(); await g.say('D16.Open.Dhruva.Unseen'); dh.face(dh.pos.x + 6, dh.pos.z); onK(); k.setPose('glove'); await g.say('D16.Open.Karna.Unseen.02'); k.setPose('stand'); ringOn = null; r.scale.setScalar(0.8); const sp = dh.spearProp.getWorldPosition(V()); r.position.set(sp.x, dh.pos.y + 1.52, sp.z); r.rotation.set(Math.PI / 2, 0, 0); g.shot([sp.x - 0.9, dh.pos.y + 1.6, sp.z + 1.1], [sp.x, dh.pos.y + 1.5, sp.z], { fov: 26 }); await g.wait(2.4); }
    k.face(0, 300); g.endShot(); g.control = true; g.objective('D16.Open.Obj', 'D16.Open.Fallback');
    await stop(g, CAR[0] + 2.4, CAR[1] - 1, 2); if (ringOn === k) { ringOn = null; r.visible = false; } const sp = seat(k, C, 'rider'); k.face(CAR[0], 300); g.shot([CAR[0] + 2.2, sp.y + 1.6, CAR[1] + 3.6], [CAR[0], sp.y + 1.45, CAR[1] + 0.4], { fov: 34 }); dv.lookYaw = 0.9; await g.say('D16.Open.Driver.01'); dv.lookYaw = 0; await g.say('D16.Open.Karna.05');
    await g.ui.fade(1, 1.2); k.ground = ground; g.endShot(); g.control = true; core.complete(pick);
  },
  // the field: bow, car, driver; then the shot that is offered
  async 'D16.Turn'(g) {
    setup(g, 'battle', 0.5); g.sound.mood({ wind: 0.16, crowd: 0.3, drone: 0.14 });
    const C = car(g, KF[0], KF[1], 0, { emblem: ['girth', '#f1e6c8', '#8a1f14'] }), k = g.playAs('karna', KF[0], KF[1]), sp = seat(k, C, 'rider'); k.face(...NF); g.giveBow(k); k.setPose('bow'); const dv = g.spawn('kdriver', 0, 0, { role: 'kdriver' }); seat(dv, C, 'driver'); dv.face(...NF); dv.setPose('reins');
    const N = car(g, NF[0], NF[1], Math.PI, { emblem: ['horse', '#8a1f14', '#e8c468'] }), n = g.spawn('nakula', 0, 0), np = seat(n, N, 'rider'); n.face(...KF); g.giveBow(n); n.setPose('bow'); const nd = g.spawn('ndriver', 0, 0, { role: 'indrasena' }); seat(nd, N, 'driver'); nd.face(...KF); nd.setPose('reins');
    for (let i = 0; i < 12; i++) { const x = (i - 5.5) * 2.6; if (Math.abs(x) < 4) continue; spear(g, g.spawn('kl' + i, x, KF[1] - 9 - (i % 2) * 1.4, { face: [x, 100], role: 'rival' })); spear(g, g.spawn('pf' + i, x, NF[1] + 9 + (i % 2) * 1.4, { face: [x, -100], role: 'guard' })); }
    const onK = (fov = 30) => g.shot([KF[0] + 1.5, sp.y + 1.7, KF[1] + 4.2], [sp.x, sp.y + 1.5, sp.z], { fov }), onN = (fov = 30) => g.shot([NF[0] - 1.5, np.y + 1.7, NF[1] - 4.2], [n.pos.x, n.pos.y + 1.5, n.pos.z], { fov }), over = () => g.shot([KF[0] + 1.5, sp.y + 2.5, KF[1] - 3.4], [n.pos.x, n.pos.y + 1.0, n.pos.z], { fov: 22 })   /* a long lens: at 40 degrees Nakula's car was a speck */, side = () => g.shot([7, sp.y + 2.7, KF[1] - 6.5], [-1.5, sp.y + 1.0, (KF[1] + NF[1]) / 2 + 4], { fov: 46 }); host(g, KF[1] - 11, NF[1] + 12);
    const loose = async to => { await press(g, 'D16.Turn.Loose'); k.setPose('windup'); await g.wait(0.3); k.setPose('bow'); g.sound.twang(); shaft(g, chest(k), to); g.sound.thud(); await g.wait(0.35); };
    g.control = false; side(); await g.ui.fade(0, 1.6); onN(); await g.say('D16.Turn.Nakula.01'); onK(); await g.say('D16.Turn.Karna.01'); g.objective('D16.Turn.Obj', 'D16.Turn.Fallback');
    over(); n.setPose('windup'); await g.wait(0.4); n.setPose('bow'); shaft(g, chest(n), chest(k).add(V(0.5, 0.4, 0))); g.sound.twang();
    await loose(chest(n)); n.bowProp.visible = false; n.setPose('evade'); await g.say('D16.Turn.Driver.01'); n.setPose('stand');
    await loose(chest(nd)); nd.setPose('slump'); nd.dy = -0.5; g.shake = 0.15; await loose(V(NF[0], np.y - 0.3, NF[1])); N.group.rotation.z = 0.2; N.group.position.y -= 0.12; N.group.updateMatrixWorld(true); side(); await g.say('D16.Turn.Driver.02');
    // on foot
    n.ground = ground; n.pos.set(NF[0] + 2.4, ground(NF[0] + 2.4, NF[1] + 1), NF[1] + 1); const sw = g.give(n, 'sword'); n.setPose('strike'); n.face(...KF); over(); await loose(chest(n).add(V(0.3, 0.2, 0))); sw.visible = false; n.setPose('evade'); await g.wait(0.5); n.setPose('stand'); n.face(n.pos.x + 3, n.pos.z + 20); n.walkTo = { x: NF[0] + 6, z: NF[1] + 7, speed: 4.6 }; await g.say('D16.Turn.Driver.03');
    await g.ui.fade(1, 0.5); n.walkTo = null; const nx = NF[0] + 6, nz = NF[1] + 7; n.pos.set(nx, ground(nx, nz), nz); C.pos.set(nx - 2.6, ground(nx - 2.6, nz - 4.5), nz - 4.5); C.yaw = 0.5; C.group.position.copy(C.pos); C.group.rotation.y = 0.5; C.group.updateMatrixWorld(true); const s2 = seat(k, C, 'rider'); seat(dv, C, 'driver'); k.face(nx, nz); dv.face(nx, nz); n.face(nx + 2, nz + 20); n.setPose('brace');
    /* from beyond Nakula: he stands braced in the foreground, and Karna's drawn bow is over his horses behind */ const hd = Math.hypot(nx - s2.x, nz - s2.z), hx = (nx - s2.x) / hd, hz = (nz - s2.z) / hd, aim = () => g.shot([nx + hx * 2.6 - hz * 1.3, n.pos.y + 1.55, nz + hz * 2.6 + hx * 1.3], [nx * 0.45 + s2.x * 0.55, n.pos.y + 1.6, nz * 0.45 + s2.z * 0.55], { fov: 32 }); aim(); await g.ui.fade(0, 0.5);
    // the hold: the prompt is real, and the way through is not to answer it
    g.ui.setObjective(t('D16.Turn.Hold.Obj'), t('D16.Turn.Hold.Sub')); k.setPose('windup'); let held = 0, broke = 0; g.input.consume('interact');
    while (held < 7 && broke < 3) { const dt = await g.frame(); held += dt; g.ui.setPrompt('interact', t('D16.Turn.Loose') + '  ' + '·'.repeat(Math.max(0, 7 - Math.floor(held)))); g.cine.pos.x += Math.sin(g.time * 23) * 0.0016 * held; if (g.input.consume('interact')) { broke++; held = 0; g.ui.setPrompt(); k.setPose('bow'); g.shake = 0.2; g.sound.tone(62, 0.7, { type: 'sine', gain: 0.2, slide: 0.7 }); onK(26); C.group.updateMatrixWorld(true); g.shot([s2.x + 1.2, s2.y + 1.7, s2.z + 2.6], [s2.x, s2.y + 1.5, s2.z], { fov: 28 }); await g.say(broke === 1 ? 'D16.Turn.Karna.Hold' : 'D16.Turn.Karna.Hold.02'); if (broke === 1) g.ui.toast(t('D16.Turn.Hold.Fallback'), 4000); k.setPose('windup'); aim(); g.input.consume('interact'); } }
    g.ui.setPrompt(); k.setPose('stand'); g.sound.tone(98, 1.8, { type: 'sine', gain: 0.1, slide: 0.8 }); await g.wait(1.2);
    // the bow about his neck
    k.ground = ground; k.seated = false; k.pos.set(nx - 0.9, ground(nx - 0.9, nz - 0.5), nz - 0.5); k.face(nx, nz); n.setPose('stand'); n.face(k.pos.x, k.pos.z); if (k.bowProp) k.bowProp.visible = false; const b = neckBow(g); b.position.set(nx, n.pos.y + 1.22, nz); b.rotation.set(0, n.yaw + Math.PI / 2, 0.5); k.setPose('point');
    const twoS = () => g.shot([nx + 0.6, n.pos.y + 1.6, nz + 3.4], [nx - 0.45, n.pos.y + 1.35, nz - 0.2], { fov: 32 }); twoS(); await g.say('D16.Turn.Karna.02'); k.setPose('stand'); g.shot([n.pos.x + 0.5, n.pos.y + 1.7, n.pos.z + 1.6], [k.pos.x, k.pos.y + 1.5, k.pos.z], { fov: 28 }); await g.say('D16.Turn.Karna.03');
    facing(g, n, k, 0.7, 1.7, 30); await g.say('D16.Turn.Nakula.02'); g.shot([n.pos.x + 0.5, n.pos.y + 1.7, n.pos.z + 1.6], [k.pos.x, k.pos.y + 1.5, k.pos.z], { fov: 28 }); await g.say('D16.Turn.Karna.04');
    b.visible = false; if (k.bowProp) k.bowProp.visible = true; n.face(nx, nz + 30); n.walkTo = { x: nx + 1, z: nz + 22, speed: 1.5 }; g.shot([nx + 2.4, n.pos.y + 1.5, nz + 9], [nx + 0.4, n.pos.y + 1.2, nz], { fov: 36 })   /* from ahead of him, Karna's car behind: the old view sat inside the team's yoke */; await g.wait(3);
    seat(k, C, 'rider'); k.face(nx, nz + 30); g.shot([s2.x + 2.0, s2.y + 1.6, s2.z + 2.8], [s2.x, s2.y + 1.45, s2.z + 0.3], { fov: 32 }); dv.lookYaw = 0.9; await g.say('D16.Turn.Driver.04'); dv.lookYaw = 0; await g.say('D16.Turn.Karna.05');
    await g.ui.fade(1, 1.6); k.ground = ground; g.endShot(); g.control = true; core.complete('let_go');
  },
  // dusk, the other camp: Nakula walks in with a line round his neck
  async 'D16.Close'(g) {
    setup(g, 'dusk', 0.2); g.populateCamp?.(); g.sound.mood({ wind: 0.16, crowd: 0.05, drone: 0.1 }); const open = (core.state().values || {})['D16.Gift'] === 'gave_it_openly';
    const n = g.playAs('nakula', HOME[0] + 2, HOME[1] - 26); n.setPose('stand'); const s = g.spawn('sahadeva', HOME[0] + 1.6, HOME[1] - 1.8, { face: [HOME[0] + 2, HOME[1] - 26] }), y = g.spawn('yudhishthira', HOME[0] - 1.4, HOME[1] - 1.2, { face: [HOME[0] + 2, HOME[1] - 26] });
    const mark = prop(g, new THREE.Mesh(new THREE.TorusGeometry(0.066, 0.004, 6, 24, 3.4), new THREE.MeshBasicMaterial({ color: 0x5a1410 }))); (async () => { try { for (;;) { await g.frame(); if (!g.d16) break; n.rig.byName.neck_01?.o.getWorldPosition(mark.position); mark.position.y += 0.03; mark.rotation.set(Math.PI / 2 - 0.25, 0, -n.yaw - 1.7 + Math.PI / 2); } } catch { } })();
    // the way in: tents, fires and men at them on either hand, so he walks through his own camp and not across bare ground
    for (let i = 0, z = HOME[1] - 30; z < HOME[1] - 7; z += 6, i++) { const sd = i % 2 ? 1 : -1, x = HOME[0] + 2 + sd * (6.5 + (i % 3) * 0.8); prop(g, g.world.tent(x + sd * 2.4, z, 0.8 + (i % 3) * 0.08, i % 2 ? 0xcdbb98 : 0xd8c8a6)); prop(g, g.world.pot(x - sd * 0.6, z + 2, 0.9));
      if (i % 2 === 0) { const fx = HOME[0] + 2 - sd * 4.8, fz = z + 3; prop(g, g.world.fire(fx, fz, false)); for (let j = 0; j < 2; j++) g.spawn('hc' + i + '_' + j, fx + (j ? 1.3 : -1.2), fz + (j ? 0.6 : -0.5), { face: [fx, fz], pose: 'sit', role: j ? 'guard' : 'son1' }).dy = -0.45; } }
    g.control = false; g.shot([n.pos.x + 1.0, n.pos.y + 1.65, n.pos.z + 2.6], [n.pos.x, n.pos.y + 1.5, n.pos.z], { fov: 30 }); await g.ui.fade(0, 1.8); await g.wait(1.2);
    g.endShot(); g.control = true; g.camYaw = 0; g.snapCam = true; g.objective('D16.Close.Obj', 'D16.Close.Fallback'); await stop(g, HOME[0] + 0.4, HOME[1] - 4.6, 1.8);
    n.face(HOME[0], HOME[1] - 1.5); s.face(n.pos.x, n.pos.z); y.face(n.pos.x, n.pos.z); const gy = n.pos.y, onN = () => g.shot([HOME[0] + 0.1, gy + 1.68, HOME[1] - 2.4], [n.pos.x, gy + 1.5, n.pos.z], { fov: 26 }), onS = () => g.shot([n.pos.x - 0.5, gy + 1.7, n.pos.z - 1.6], [s.pos.x, gy + 1.5, s.pos.z], { fov: 28 }), onY = () => g.shot([n.pos.x + 0.6, gy + 1.7, n.pos.z - 1.6], [y.pos.x, gy + 1.5, y.pos.z], { fov: 28 });
    onS(); await g.say('D16.Close.Sahadeva.01'); onN(); await g.say('D16.Close.Nakula.01'); onY(); await g.say('D16.Close.Yudh.01'); onN(); await g.say('D16.Close.Nakula.02'); onS(); await g.say('D16.Close.Sahadeva.02');
    onN(); await g.say(open ? 'D16.Close.Nakula.Open' : 'D16.Close.Nakula.Unseen'); onY(); await g.say('D16.Close.Yudh.02'); g.shot([n.pos.x + 2.6, gy + 1.7, n.pos.z - 3.2], [HOME[0], gy + 1.4, HOME[1] - 2.4], { fov: 36 }); g.cine.drift = V(0.03, 0, -0.05); await g.say('D16.Close.Nakula.03'); await g.wait(1.2);
    await g.ui.fade(1, 2); g.endShot(); g.control = true; core.complete('returned');
  },
};

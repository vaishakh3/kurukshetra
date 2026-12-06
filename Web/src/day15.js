// Day 15 staging: "What Was Heard". Yudhishthira walks to his car past the people who will each hear a different part of
// one sentence; he says it; the sentence is then heard again from Drona's car, from the conches and from the driver's
// seat, and the car that never touched the ground settles onto it. Drona's death is not shown.
// Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';
import { Chariot } from './actors.js';

const C0 = [6, 44], CONCH = [11, 30], ELE = [-9, 20], KC = [4, 6], DC = [2, -18], LIFT = 0.1;
const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; };
const spear = (g, h) => { if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; return h; };
function setup(g, sky) { g.resetStage(); const d = g.d15 = { on: true, conch: [] }; g.world.setSky(sky, 0); g.world.noRanks = true; g.world.dustAmount = 0.4; g.krishnaDrives = false;
  (async () => { try { while (d.on) { await g.frame(); for (const [h, m] of d.conch) { h.rig.byName.hand_r.o.getWorldPosition(m.position); m.position.y += 0.05; m.rotation.y = h.yaw; } } } catch { } })();
  (g.dayProps ||= []).push(() => { d.on = false; g.d15 = null; g.krishnaDrives = true; g.world.noRanks = false; g.camDist = 4.4; }); return d; }
// the king's car: it has always ridden a hand's breadth clear of the ground
function kingCar(g, lift) { const c = new Chariot({ horses: 2, canopy: true, emblem: ['moon', '#f1e6c8', '#c9962c'] }), gy = ground(...KC); c.pos.set(KC[0], gy, KC[1]); c.yaw = Math.PI; c.group.rotation.y = Math.PI; g.scene.add(c.group); c.update(0, ground, g.camera.position); c.group.position.y = gy + lift; c.group.updateMatrixWorld(true); (g.dayProps ||= []).push(() => g.scene.remove(c.group));
  const p = c.seat('driver'), dv = g.spawn('indrasena', p.x, p.z, { face: [KC[0], -300], pose: 'stand', role: 'indrasena' }); dv.ground = null; dv.pos.y = p.y; return { c, dv, gy }; }
// Drona's car is the one parked in the Kaurava line, brought forward for the day
function dronaCar(g, bow = true) { const K = g.world.kuruCars.drona, S = g.world.standards?.drona, home = [K.pos.clone(), S && S.position.clone()]; K.pos.set(DC[0], ground(...DC), DC[1]); K.group.position.copy(K.pos); K.group.updateMatrixWorld(true); if (S) S.position.set(DC[0] + 1.8, ground(DC[0] + 1.8, DC[1] - 1), DC[1] - 1);
  (g.dayProps ||= []).push(() => { K.pos.copy(home[0]); K.group.position.copy(K.pos); if (S) S.position.copy(home[1]); });
  const p = K.seat('rider'), dr = g.spawn('drona', p.x, p.z, { face: [KC[0], KC[1]], pose: bow ? 'bow' : 'stand' }); dr.ground = null; dr.pos.y = p.y; if (bow) { if (!dr.bowProp) dr.bowProp = g.giveBow(dr) || dr.bowProp; } return { K, dr }; }
function lines(g) { for (let i = 0; i < 14; i++) { const x = DC[0] + (i - 6.5) * 2.4; if (Math.abs(x - DC[0]) < 3) continue; spear(g, g.spawn('kf' + i, x, DC[1] - 7 - (i % 2) * 1.4, { face: [KC[0], KC[1]], role: 'rival' })); }
  for (let i = 0; i < 14; i++) { const x = KC[0] + (i - 6.5) * 2.4; if (Math.abs(x - KC[0]) < 4) continue; spear(g, g.spawn('pf' + i, x, KC[1] + 8 + (i % 2) * 1.4, { face: [DC[0], DC[1]], role: 'guard' })); } }
// the army the king walks through: companies, elephants and carts on both flanks of his path, so the walk is not across bare ground
function flanks(g) { let n = 0; for (let z = 14; z <= 50; z += 9) for (const sd of [-1, 1]) { const x = sd * (17 + (n % 3) * 3), m = n++ % 4;
  if (m === 1) g.elephant(x + sd * 7, z + 2, { face: [DC[0], DC[1]], scale: 1.05 }); if (m === 3) prop(g, g.world.cart(x + sd * 6, z + 3, n * 1.1, false));
  for (let j = 0; j < 6; j++) spear(g, g.spawn('fl' + n + '_' + j, x + sd * (j % 3) * 1.7, z + (j > 2) * 1.5, { face: [DC[0], DC[1]], role: 'guard' })); } }
function conchMen(g, d) { const out = []; for (let i = 0; i < 3; i++) { const h = g.spawn(i ? 'conch' + i : 'conchman', CONCH[0] + i * 1.3, CONCH[1] + (i % 2) * 0.7, { face: [KC[0], KC[1]], role: 'conchman' }); const m = prop(g, new THREE.Mesh(new THREE.ConeGeometry(0.06, 0.2, 10), new THREE.MeshStandardMaterial({ color: 0xf2ead8, roughness: 0.35 }))); m.rotation.x = Math.PI / 2; d.conch.push([h, m]); out.push(h); } return out; }
const blow = (g, men, on) => { for (const h of men) h.setPose(on ? 'windup' : 'stand'); if (on) { g.sound.conch(0, 233, 3.4); g.sound.conch(0.2, 311, 3.2); g.sound.conch(0.45, 196, 3); } };
function deadElephant(g) { const e = g.elephant(ELE[0], ELE[1], { face: [ELE[0] + 8, ELE[1] - 3] }); e.fall = 1; e.fallK = 1; return e; }
function puff(g, x, y, z) { const tex = (() => { const c = document.createElement('canvas'); c.width = c.height = 64; const k = c.getContext('2d'), gr = k.createRadialGradient(32, 32, 0, 32, 32, 32); gr.addColorStop(0, 'rgba(255,255,255,0.8)'); gr.addColorStop(1, 'rgba(255,255,255,0)'); k.fillStyle = gr; k.fillRect(0, 0, 64, 64); return new THREE.CanvasTexture(c); })();
  for (let i = 0; i < 6; i++) { const s = prop(g, new THREE.Sprite(new THREE.SpriteMaterial({ map: tex, color: 0xc8b090, transparent: true, opacity: 0.5, depthWrite: false }))); s.position.set(x + (Math.random() - 0.5) * 1.6, y + 0.15, z + (Math.random() - 0.5) * 1.6); s.scale.setScalar(0.5); (async () => { try { for (let u = 0; u < 1; u += (await g.frame()) / 2.4) { s.scale.setScalar(0.5 + u * 1.8); s.position.y += 0.004; s.material.opacity = 0.5 * (1 - u); } s.visible = false; } catch { } })(); } }
const listen = async (g, x, z) => { await g.reach(x, z, { radius: 2.6, prompt: t('D15.Listen') }); g.control = false; g.ui.setPrompt(); };

export const beats = {
  // morning: the counsel, and the walk past everyone who will hear a different part of it
  async 'D15.Open'(g) {
    const d = setup(g, 'morning'); g.sound.mood({ wind: 0.14, crowd: 0.22, drone: 0.1 }); const y = g.playAs('yudhishthira', C0[0], C0[1]); y.setPose('stand'); const gy = ground(...C0);
    const k = g.spawn('krishna', C0[0] - 1.6, C0[1] - 1.8, { face: C0 }); k.ground = ground; k.setPose('stand'); const a = g.spawn('arjuna', C0[0] + 1.7, C0[1] - 1.6, { face: C0 }), b = g.spawn('bhima', C0[0] + 0.2, C0[1] - 2.8, { face: C0 }); y.face(C0[0], C0[1] - 3);
    g.placeChariot(C0[0] + 12, C0[1] + 4, Math.PI); const men = conchMen(g, d), K = kingCar(g, LIFT), D = dronaCar(g); lines(g); flanks(g); const e = deadElephant(g); e.model.visible = false;
    const mh = g.spawn('mahout', ELE[0] + 2.6, ELE[1] + 1.2, { face: ELE, role: 'mahout' });
    const wide = () => g.shot([C0[0] + 0.4, gy + 1.8, C0[1] + 3.6], [C0[0], gy + 1.45, C0[1] - 2], { fov: 40 }), on = (h, dx = 1.4, dz = 2.6, fov = 30) => g.shot([h.pos.x + dx, h.pos.y + 1.65, h.pos.z + dz], [h.pos.x, h.pos.y + 1.5, h.pos.z], { fov });
    g.control = false; wide(); await g.ui.fade(0, 1.6);
    on(k, 1.0, 2.8); await g.say('D15.Open.Krishna.01'); on(a, -1.0, 2.8); await g.say('D15.Open.Arjuna.01'); on(b, 0.6, 3.2); await g.say('D15.Open.Bhima.01'); g.shot([C0[0] - 1.2, gy + 1.65, C0[1] - 2.6], [C0[0], gy + 1.5, C0[1]], { fov: 30 }); await g.say('D15.Open.Yudh.01');
    on(k, 1.0, 2.8); await g.say('D15.Open.Krishna.02'); g.shot([C0[0] - 1.2, gy + 1.65, C0[1] - 2.6], [C0[0], gy + 1.5, C0[1]], { fov: 30 }); await g.say('D15.Open.Yudh.02'); on(k, 1.0, 2.8); await g.say('D15.Open.Krishna.03');
    b.walkTo = { x: ELE[0] + 3.4, z: ELE[1] - 1.6, speed: 3.4 }; e.model.visible = true;
    g.endShot(); g.control = true; g.camYaw = Math.PI; g.snapCam = true; g.objective('D15.Open.Obj', 'D15.Open.Fallback');
    // the conches
    await listen(g, CONCH[0] - 1.6, CONCH[1] - 1.4); y.face(men[0].pos.x, men[0].pos.z); men.forEach(h => h.face(y.pos.x, y.pos.z)); on(men[0], -1.6, -2.4, 32); await g.say('D15.Open.Conch.01'); await g.say('D15.Open.Yudh.03'); await g.say('D15.Open.Conch.02'); men.forEach(h => h.face(KC[0], KC[1]));
    g.endShot(); g.control = true; g.objective('D15.Open.Obj', 'D15.Open.Fallback');
    // the elephant
    await listen(g, ELE[0] + 5.2, ELE[1] + 2.4); b.walkTo = null; b.pos.set(ELE[0] + 3.4, ground(ELE[0] + 3.4, ELE[1] - 1.6), ELE[1] - 1.6); b.face(DC[0], DC[1]); b.setPose('point'); y.face(ELE[0], ELE[1]);
    g.shot([ELE[0] + 8.5, ground(...ELE) + 1.9, ELE[1] + 3.6], [ELE[0] + 1.5, ground(...ELE) + 1.2, ELE[1] - 0.6], { fov: 44 }); g.sound.thud(); g.shake = 0.2; await g.say('D15.Open.Bhima.02'); b.setPose('stand');
    mh.setPose('slump'); mh.dy = -0.62; on(mh, 1.8, 2.2, 32); g.cine.pos.y -= 0.6; g.cine.look.y -= 0.6; await g.say('D15.Open.Mahout.01'); await g.say('D15.Open.Yudh.04');
    g.endShot(); g.control = true; g.objective('D15.Open.Obj', 'D15.Open.Fallback');
    // the car
    await listen(g, KC[0] + 2.6, KC[1] + 1.2); y.face(KC[0], KC[1]); g.shot([KC[0] + 3.4, K.gy + 0.5, KC[1] + 2.6], [KC[0] + 0.9, K.gy + 0.5, KC[1]], { fov: 30 }); await g.say('D15.Open.Indra.01');
    g.shot([KC[0] + 4.6, K.gy + 1.8, KC[1] + 4.4], [KC[0], K.gy + 1.5, KC[1]], { fov: 36 }); await g.say('D15.Open.Yudh.05'); await g.ui.fade(1, 1.2);
    g.endShot(); g.control = true; core.complete('arrived');
  },
  // the sentence, and the three places it was heard from
  async 'D15.Turn'(g) {
    const d = setup(g, 'battle'); g.sound.mood({ wind: 0.16, crowd: 0.12, drone: 0.14 }); const K = kingCar(g, LIFT), D = dronaCar(g), dr = D.dr, men = conchMen(g, d); lines(g); deadElephant(g);
    const sp = K.c.seat('rider'), y = g.playAs('yudhishthira', sp.x, sp.z); y.pos.set(sp.x, sp.y, sp.z); y.face(DC[0], DC[1]); y.setPose('stand');
    const a = g.spawn('arjuna', KC[0] + 9, KC[1] + 3, { face: DC }), k = g.spawn('krishna', KC[0] + 10.4, KC[1] + 3.6, { face: DC }); k.ground = ground; k.setPose('stand'); g.placeChariot(KC[0] + 16, KC[1] + 8, Math.PI);
    const dh = g.spawn('dhrishtadyumna', KC[0] - 8, KC[1] + 2, { face: DC }), b = g.spawn('bhima', ELE[0] + 3.4, ELE[1] - 1.6, { face: DC });
    const dy = dr.pos.y, onD = (fov = 30) => g.shot([DC[0] + 1.6, dy + 1.7, DC[1] + 4.2], [dr.pos.x, dy + 1.5, dr.pos.z], { fov }), onY = (fov = 30) => g.shot([KC[0] - 1.8, sp.y + 1.7, KC[1] - 4.4], [sp.x, sp.y + 1.5, sp.z], { fov }),
      between = () => g.shot([KC[0] + 15, K.gy + 2.4, (KC[1] + DC[1]) / 2 + 2], [KC[0] + 1, K.gy + 1.6, (KC[1] + DC[1]) / 2], { fov: 48 });
    const press = async key => { for (;;) { await g.frame(); g.ui.setPrompt('interact', t(key)); if (g.input.consume('interact')) break; } g.ui.setPrompt(); };
    g.control = false; between(); await g.ui.fade(0, 1.6); await g.wait(1.2); onD(); await g.say('D15.Turn.Drona.01');
    onY(); g.objective('D15.Turn.Obj', 'D15.Turn.Fallback'); await press('D15.Turn.Answer'); await g.say('D15.Turn.Yudh.Says'); await press('D15.Turn.Rest'); y.lean = 0.5; blow(g, men, true); g.say('D15.Turn.Yudh.Rest').catch(() => { }); await g.wait(2.2); await g.until(() => !g.speaker); blow(g, men, false);
    // heard again from Drona's car: the first four words, then conches
    await g.ui.fade(1, 0.5); g.ui.setObjective(t('D15.Ear.Drona'), t('D15.Ear.Drona.Sub')); g.shot([DC[0] - 1.2, dy + 1.75, DC[1] - 3.2], [KC[0], sp.y + 1.5, KC[1]], { fov: 34 }); y.lean = 0; await g.ui.fade(0, 0.5);
    await g.say('D15.Turn.Yudh.Says'); y.lean = 0.5; blow(g, men, true); await g.wait(3); blow(g, men, false); onD(); await g.say('D15.Turn.Drona.02'); if (dr.bowProp) dr.bowProp.visible = false; dr.setPose('sit'); dr.dy = -0.45; g.sound.thud(); await g.wait(1.8);
    // from the conches: nothing but their own breath
    await g.ui.fade(1, 0.5); g.ui.setObjective(t('D15.Ear.Conch'), t('D15.Ear.Conch.Sub')); const cy = ground(...CONCH); g.shot([CONCH[0] - 1.4, cy + 1.7, CONCH[1] + 3.4], [KC[0] + 2, cy + 1.6, KC[1]], { fov: 40 }); y.lean = 0; await g.ui.fade(0, 0.5);
    blow(g, men, true); await g.wait(3.2); blow(g, men, false); men[1].face(men[0].pos.x, men[0].pos.z); men[0].face(men[1].pos.x, men[1].pos.z); g.shot([CONCH[0] + 0.4, cy + 1.65, CONCH[1] - 2.6], [CONCH[0] + 0.6, cy + 1.5, CONCH[1] + 0.3], { fov: 32 }); await g.say('D15.Turn.Conch.03', { who: 'conch1' }); await g.say('D15.Turn.Conch.04');
    // from the driver's seat: all of it, and the wheels
    await g.ui.fade(1, 0.5); g.ui.setObjective(t('D15.Ear.Indra'), t('D15.Ear.Indra.Sub')); g.shot([KC[0] + 1.9, sp.y + 1.6, KC[1] - 2.4], [KC[0], sp.y + 1.45, KC[1]], { fov: 34 }); await g.ui.fade(0, 0.5);
    await g.say('D15.Turn.Yudh.Says'); y.lean = 0.5; blow(g, men, true); await g.say('D15.Turn.Yudh.Rest'); blow(g, men, false); y.lean = 0; K.dv.lookYaw = 0.9; await g.say('D15.Turn.Indra.02'); K.dv.lookYaw = 0;
    g.shot([KC[0] + 2.6, K.gy + 0.3, KC[1] + 1.8], [KC[0] + 0.9, K.gy + 0.45, KC[1] + 0.2], { fov: 30 }); await g.wait(1.4);
    for (let u = 0; u < 1; u += (await g.frame()) / 0.5) { const l = LIFT * (1 - Math.min(1, u * u)); K.c.group.position.y = K.gy + l; y.pos.y = sp.y - LIFT + l; K.dv.pos.y = K.c.seat('driver').y - 0; }
    K.c.group.position.y = K.gy; K.c.group.updateMatrixWorld(true); y.pos.y = sp.y - LIFT; K.dv.pos.y = K.c.seat('driver').y; g.sound.thud(); g.shake = 0.25; puff(g, KC[0] + 0.9, K.gy, KC[1] + 0.2); puff(g, KC[0] - 0.9, K.gy, KC[1] + 0.2); await g.wait(2.2);
    g.shot([KC[0] + 1.9, sp.y + 1.6, KC[1] - 2.4], [KC[0], sp.y + 1.45, KC[1]], { fov: 34 }); await g.say('D15.Turn.Indra.03'); await g.say('D15.Turn.Yudh.01');
    // Dhrishtadyumna goes; nobody can call him back
    g.ui.setObjective('', ''); between(); dh.setPose('stand'); dh.walkTo = { x: DC[0] - 1.6, z: DC[1] + 3, speed: 5.2 }; a.setPose('point'); a.walkTo = null; await g.say('D15.Turn.Arjuna.01'); a.setPose('stand'); a.walkTo = { x: DC[0] + 4, z: DC[1] + 8, speed: 4.6 };
    y.pos.set(KC[0] + 1.8, ground(KC[0] + 1.8, KC[1] - 2), KC[1] - 2); y.face(DC[0], DC[1]); g.endShot(); g.control = true; g.camYaw = Math.PI; g.snapCam = true; g.objective('D15.Turn.Down.Obj', 'D15.Turn.Down.Fallback'); g.say('D15.Turn.Yudh.02').catch(() => { });
    await g.reach(DC[0] + 1.5, DC[1] + 11, { radius: 3, auto: true }); g.control = false; await g.until(() => !g.speaker); g.sound.tone(52, 2.4, { type: 'sine', gain: 0.26, slide: 0.6 }); await g.ui.fade(1, 1.6, '#e8dcc0'); await g.wait(1.6);
    g.endShot(); g.control = true; core.complete('heard');
  },
  // dusk: the wheels in the dust, and what goes on the roll
  async 'D15.Close'(g) {
    const d = setup(g, 'dusk'); g.sound.mood({ wind: 0.2, crowd: 0.04, drone: 0.1 }); const K = kingCar(g, 0); dronaCar(g, false).dr.group.visible = false; deadElephant(g);
    const y = g.playAs('yudhishthira', KC[0] + 3, KC[1] + 20); y.setPose('stand'); const a = g.spawn('arjuna', KC[0] + 4.6, KC[1] + 17.4, { face: [y.pos.x, y.pos.z] }), k = g.spawn('krishna', KC[0] + 6.4, KC[1] + 18.6, { face: [y.pos.x, y.pos.z] }); k.ground = ground; k.setPose('stand'); y.face(a.pos.x, a.pos.z);
    g.placeChariot(KC[0] + 16, KC[1] + 22, Math.PI); const gy = ground(KC[0] + 3, KC[1] + 20), dp = K.c.seat('driver'); K.dv.pos.set(KC[0] + 2.0, K.gy, KC[1] + 2.2); K.dv.ground = ground; K.dv.face(KC[0] + 0.9, KC[1] + 0.2); K.dv.setPose('work');
    for (let i = 0; i < 8; i++) spear(g, g.spawn('pf' + i, KC[0] - 9 + i * 2.6, KC[1] + 28 + (i % 2) * 1.2, { face: [KC[0], KC[1]], role: 'guard' }));
    g.control = false; g.shot([y.pos.x - 2.4, gy + 1.7, y.pos.z + 1.6], [a.pos.x, gy + 1.5, a.pos.z], { fov: 32 }); await g.ui.fade(0, 1.8); await g.say('D15.Close.Arjuna.01'); a.face(a.pos.x + 4, a.pos.z - 9);
    g.shot([y.pos.x - 0.4, gy + 1.7, y.pos.z - 3.4], [k.pos.x, gy + 1.5, k.pos.z], { fov: 32 }); await g.say('D15.Close.Krishna.01');
    g.endShot(); g.control = true; g.camYaw = Math.PI; g.snapCam = true; g.objective('D15.Close.Obj', 'D15.Close.Fallback'); await g.reach(KC[0] + 4.4, KC[1] + 1.0, { radius: 1.6, auto: true }); g.control = false; y.face(KC[0] + 0.9, KC[1] + 0.2); K.dv.setPose('stand'); K.dv.face(y.pos.x, y.pos.z);
    const wheel = () => g.shot([KC[0] + 3.4, K.gy + 0.45, KC[1] - 2.2], [KC[0] + 0.9, K.gy + 0.5, KC[1] + 0.2], { fov: 34 }), onY = () => g.shot([KC[0] + 1.9, K.gy + 1.7, KC[1] - 1.0], [y.pos.x, K.gy + 1.5, y.pos.z], { fov: 30 }), onI = () => g.shot([KC[0] + 4.2, K.gy + 1.65, KC[1] - 0.2], [K.dv.pos.x, K.gy + 1.5, K.dv.pos.z], { fov: 30 });
    wheel(); await g.wait(1.5); onI(); await g.say('D15.Close.Indra.01'); onY(); await g.say('D15.Close.Yudh.01');
    const pick = await g.choose('The evening roll', [{ id: 'owned_it_aloud', text: t('D15.Close.Choice.Own'), note: t('D15.Close.Choice.Own.Sub') }, { id: 'carried_it_alone', text: t('D15.Close.Choice.Alone'), note: t('D15.Close.Choice.Alone.Sub') }]);
    if (pick === 'owned_it_aloud') { a.walkTo = null; a.pos.set(y.pos.x + 2.6, ground(y.pos.x + 2.6, y.pos.z - 1.4), y.pos.z - 1.4); a.face(y.pos.x, y.pos.z); y.face(a.pos.x, a.pos.z); const yo = () => g.shot([a.pos.x - 0.9, K.gy + 1.7, a.pos.z + 1.4], [y.pos.x, K.gy + 1.5, y.pos.z], { fov: 28 }); yo(); await g.say('D15.Close.Yudh.Own'); g.shot([y.pos.x - 0.6, K.gy + 1.7, y.pos.z + 1.6], [a.pos.x, K.gy + 1.5, a.pos.z], { fov: 28 }); await g.say('D15.Close.Arjuna.Own'); yo(); await g.say('D15.Close.Yudh.Own.02'); }
    else { onY(); await g.say('D15.Close.Yudh.Alone'); onI(); await g.say('D15.Close.Indra.Alone'); onY(); await g.say('D15.Close.Yudh.Alone.02'); }
    wheel(); g.cine.drift = V(0, 0.03, 0.08); await g.wait(1.6); g.sound.tone(196, 2.6, { type: 'sawtooth', gain: 0.07, slide: 0.7 }); g.sound.tone(294, 2.2, { type: 'sine', gain: 0.06, slide: 0.6 }); await g.wait(1.4); await g.say('D15.Close.Krishna.02'); await g.wait(1);
    await g.ui.fade(1, 2); g.endShot(); g.control = true; core.complete(pick);
  },
};

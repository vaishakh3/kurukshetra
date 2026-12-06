// Day 10 staging: "The Sky Above Bhishma". Opens as Shikhandi, on foot in front of Bhishma's car; turns to Arjuna on the car
// behind him at the moment Bhishma looks past Shikhandi's shoulder; closes as Arjuna at the bed of arrows.
// Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';

const STAND = [-3, -6], CAR = [0, -46], MARK = [-1.2, -27], BED = [0, -40];
const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; };
const chest = (h, y = 1.3) => h.pos.clone().setY(h.pos.y + y);
function shaft(g, a, b) { const d = b.clone().sub(a), L = d.length(), m = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, Math.min(L, 9), 4), new THREE.MeshBasicMaterial({ color: 0xf4e6c0 })); m.position.copy(a).addScaledVector(d, 0.6); m.quaternion.setFromUnitVectors(V(0, 1, 0), d.normalize()); g.scene.add(m); setTimeout(() => g.scene.remove(m), 140); }
const REED = new THREE.MeshStandardMaterial({ color: 0x4a3a26, roughness: 0.8 }), FLETCH = new THREE.MeshStandardMaterial({ color: 0x8f866c, roughness: 0.9, side: THREE.DoubleSide });
function arrowMesh(len = 0.86) { const a = new THREE.Group(), s = new THREE.Mesh(new THREE.CylinderGeometry(0.009, 0.009, len, 5), REED); a.add(s); for (let i = 0; i < 3; i++) { const f = new THREE.Mesh(new THREE.PlaneGeometry(0.022, 0.1), FLETCH); f.position.y = len / 2 - 0.08; f.rotation.y = i * 2.094; f.translateX(0.011); a.add(f); } a.traverse(o => { o.castShadow = true; }); return a; }
// an arrow through the body: it stands out in front and behind, so that when he lies back the points carry him
let seed = 7; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
function stick(h, n) {
  const k = 1 / (h.model.scale.x || 1); h.arrows ||= [];
  for (let i = 0; i < n; i++) { const a = arrowMesh(0.95), body = rnd() < 0.72, x = body ? (rnd() - 0.5) * 0.3 : (rnd() < 0.5 ? -1 : 1) * (0.07 + rnd() * 0.07), y = body ? 0.95 + rnd() * 0.5 : 0.25 + rnd() * 0.6;
    a.rotation.set(Math.PI / 2 + (rnd() - 0.5) * 0.3, 0, (rnd() - 0.5) * 0.3); a.position.set(x * k, y * k, -0.02 * k); a.scale.setScalar(k); h.model.add(a); h.arrows.push(a); }
}
function clearArrows(g, h) { (g.dayProps ||= []).push(() => { for (const a of h.arrows || []) a.removeFromParent(); h.arrows = null; }); }
function restore(g) { (g.dayProps ||= []).push(() => { g.krishnaDrives = true; g.krishna.ground = null; g.krishna.grip = null; g.camDist = 4.4; g.d10 = null; g.world.noRanks = false; }); }
// the field: Bhishma on his car under the palm, his guard drawn off to either side
function field(g) {
  const K = g.world.kuruCars.bhishma, S = g.world.standards.bhishma, home = [K.pos.clone(), S.position.clone()], d = g.d10 = { men: [], K };
  K.pos.set(CAR[0], ground(...CAR), CAR[1]); S.position.set(CAR[0] + 1.6, ground(CAR[0] + 1.6, CAR[1] - 1), CAR[1] - 1); K.group.updateMatrixWorld(true);
  const p = K.seat('rider'), bh = d.bhishma = g.spawn('bhishma', p.x, p.z, { face: [p.x, 300], pose: 'bow' }); bh.ground = null; bh.pos.y = p.y; g.giveBow(bh); clearArrows(g, bh);
  for (let i = 0; i < 8; i++) { const x = CAR[0] + (i < 4 ? -7 - i * 2.4 : 7 + (i - 4) * 2.4), z = CAR[1] + 3 + (i % 2) * 1.8, h = g.spawn('kuru' + i, x, z, { face: [x, 300], role: 'rival' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.setPose('spear'); d.men.push(h); }
  (g.dayProps ||= []).push(() => { K.pos.copy(home[0]); S.position.copy(home[1]); }); restore(g); return d;
}
// the bed: he lies on his back on the points, head to the east, a hand's breadth clear of the ground
function bed(g, d, x, z) {
  const bh = d.bhishma, gy = ground(x, z); bh.ground = null; bh.pos.set(x, gy, z); bh.yaw = -Math.PI / 2; bh.group.rotation.y = bh.yaw; bh.setPose('lie'); bh.pitch = -Math.PI / 2; bh.dy = 0.42; if (bh.bowProp) bh.bowProp.visible = false;
  // the points he rests on: a close thicket from the ground up to his back, from the shoulders to the heels
  for (let i = 0; i < 70; i++) { const a = arrowMesh(0.5), u = rnd(); a.position.set(x - 0.55 + u * 1.75, gy + 0.2, z + (rnd() - 0.5) * (u < 0.5 ? 0.42 : 0.3)); a.rotation.set(Math.PI + (rnd() - 0.5) * 0.3, rnd() * 3, (rnd() - 0.5) * 0.3); prop(g, a); }
  // the arrows that missed stand in the ground round him
  for (let i = 0; i < 46; i++) { const a = arrowMesh(0.8), ang = rnd() * 6.283, r = 1.2 + rnd() * 3.4; a.position.set(x + Math.cos(ang) * r * 1.3, gy + 0.3, z + Math.sin(ang) * r * 0.8); a.rotation.set(-0.5 - rnd() * 0.4, 0, (rnd() - 0.5) * 0.5); prop(g, a); }
}

export const beats = {
  // Shikhandi walks out and stands where Bhishma has to see him
  async 'D10.Open'(g) {
    g.resetStage(); g.world.setSky('morning', 0); g.world.dustAmount = 0.5; g.sound.mood({ wind: 0.12, crowd: 0.16, drone: 0.03 }); const d = field(g), bh = d.bhishma;
    g.placeChariot(STAND[0], STAND[1], Math.PI); const c = g.chariot; c.group.updateMatrixWorld(true);
    const s = g.playAs('shikhandi', STAND[0] + 2.2, STAND[1] - 2.5); s.pos.set(STAND[0] + 2.2, ground(STAND[0] + 2.2, STAND[1] - 2.5), STAND[1] - 2.5); s.face(c.pos.x, c.pos.z); s.setPose('stand'); if (!s.bowProp) g.giveBow(s);
    const a = g.arjuna; a.group.visible = true; { const p = c.seat('rider'); a.pos.set(p.x, p.y, p.z); a.yaw = Math.PI; a.setPose('bow'); a.lookYaw = -0.5; }
    (g.dayProps ||= []).push(() => { a.lookYaw = 0; });
    g.control = false; g.shot([s.pos.x + 2.2, s.pos.y + 1.5, s.pos.z - 3.4], [c.pos.x + 0.4, c.pos.y + 1.5, c.pos.z], { fov: 40 }); await g.ui.fade(0, 1.2);
    await g.sayAll(['D10.Open.Krishna.01', 'D10.Open.Shikhandi.01', 'D10.Open.Arjuna.01', 'D10.Open.Shikhandi.02', 'D10.Open.Krishna.02']); g.endShot();
    g.camYaw = Math.PI; g.snapCam = true; g.control = true; g.objective('D10.Open.Obj', 'D10.Open.Fallback');
    let on = true; (async () => { try { let T = 0; while (on) { T += await g.frame(); if (T > 2.2) { T = 0; bh.setPose('bow'); g.sound.twang(); shaft(g, chest(bh), V(bh.pos.x + 30, bh.pos.y, bh.pos.z + 60)); } } } catch { } })();
    await g.reach(MARK[0], MARK[1], { radius: 2.0, auto: true }); on = false;
    g.control = false; s.face(bh.pos.x, bh.pos.z); s.setPose('stand'); a.lookYaw = 0;
    g.shot([s.pos.x + 1.6, s.pos.y + 1.55, s.pos.z + 2.6], [bh.pos.x, bh.pos.y + 1.2, bh.pos.z], { fov: 34 }); await g.say('D10.Open.Shikhandi.03');
    bh.setPose('glove'); g.sound.bell(0, 440); g.shot([bh.pos.x + 1.8, bh.pos.y + 1.0, bh.pos.z + 4.6], [bh.pos.x, bh.pos.y + 1.3, bh.pos.z], { fov: 30 }); await g.say('D10.Open.Bhishma.01');
    g.shot([s.pos.x + 1.6, s.pos.y + 1.55, s.pos.z + 2.6], [bh.pos.x, bh.pos.y + 1.2, bh.pos.z], { fov: 34 }); await g.say('D10.Open.Shikhandi.04'); g.endShot();
    g.camYaw = Math.PI; g.snapCam = true; g.objective('D10.Open.Obj.Shoot', 'D10.Open.Fallback.Shoot');
    for (let n = 0; n < 3; n++) { for (;;) { await g.frame(); g.ui.setPrompt('interact', 'Loose'); if (g.input.consume('interact')) break; } g.ui.setPrompt();
      s.setPose('windup'); await g.wait(0.35); s.setPose('bow'); g.sound.twang(); shaft(g, chest(s), chest(bh)); await g.wait(0.15); g.sound.thud(); stick(bh, 1); await g.wait(0.5); }
    s.setPose('stand'); g.shot([s.pos.x - 1.4, s.pos.y + 1.5, s.pos.z - 2.6], [s.pos.x, s.pos.y + 1.45, s.pos.z], { fov: 32 }); await g.say('D10.Open.Shikhandi.05');
    g.shot([bh.pos.x + 1.8, bh.pos.y + 1.0, bh.pos.z + 4.6], [bh.pos.x, bh.pos.y + 1.3, bh.pos.z], { fov: 30 }); await g.say('D10.Open.Bhishma.02');
    // the legible switch: the view leaves Shikhandi along Bhishma's line of sight, and arrives at the car behind
    const from = V(s.pos.x + 0.5, s.pos.y + 1.7, s.pos.z - 1.6), to = V(c.pos.x + 0.3, c.pos.y + 2.3, c.pos.z - 3.2); g.shot(from.toArray(), [c.pos.x, c.pos.y + 1.7, c.pos.z], { fov: 36 });
    const line = g.say('D10.Open.Shikhandi.06').catch(() => { }); for (let u = 0; u < 1; u += (await g.frame()) / 3.2) { const e = u * u * (3 - 2 * u); g.cine.pos.lerpVectors(from, to, e); } await line;
    await g.ui.fade(1, 0.5); g.control = true; core.complete('stood_in_front');
  },
  // Arjuna, over Shikhandi's shoulder: each arrow is the player's to loose
  async 'D10.Turn'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 0.6; g.sound.mood({ wind: 0.1, crowd: 0.16, drone: 0.05 }); const d = field(g), bh = d.bhishma; bh.setPose('glove'); stick(bh, 3);
    g.placeChariot(STAND[0], STAND[1], Math.PI); g.mount(); g.krishnaPose = null; g.krishnaYawOff = 0; const c = g.chariot;
    const s = g.spawn('shikhandi', MARK[0], MARK[1], { face: CAR }); if (!s.bowProp) g.giveBow(s); s.setPose('bow');
    g.camYaw = Math.atan2(bh.pos.x - c.pos.x, bh.pos.z - c.pos.z); g.camPitch = 0.06; g.snapCam = true; g.control = false; await g.ui.fade(0, 0.8); g.objective('D10.Turn.Obj', 'D10.Turn.Fallback');
    await g.say('D10.Turn.Krishna.01');
    g.shot([bh.pos.x + 1.1, bh.pos.y + 1.25, bh.pos.z + 2.6], [bh.pos.x, bh.pos.y + 1.2, bh.pos.z], { fov: 26 }); await g.say(core.fact('Know.Gesture.Bhishma') ? 'D10.Turn.Arjuna.Gesture' : 'D10.Turn.Arjuna.NoGesture'); const aim = () => g.shot([c.pos.x + 1.5, c.pos.y + 2.5, c.pos.z + 3.4], [bh.pos.x * 0.6 + s.pos.x * 0.4, bh.pos.y + 1.3, bh.pos.z], { fov: 24 }); aim();   /* a long lens down the line: Arjuna's shoulder, Shikhandi, and the old man beyond him */
    const said = { 1: 'D10.Turn.Bhishma.01', 3: 'D10.Turn.Bhishma.02', 4: 'D10.Turn.Shikhandi.01', 6: 'D10.Turn.Bhishma.03' }; let nudged = false;
    for (let n = 1; n <= 7; n++) {
      let idle = 0; for (;;) { idle += await g.frame(); g.ui.setPrompt('interact', 'Loose'); if (g.input.consume('interact')) break; if (!nudged && idle > 7 && !g.speaker) { nudged = true; g.say('D10.Turn.Krishna.Wait').catch(() => { }); } }
      g.ui.setPrompt(); g.player.setPose('windup'); await g.wait(0.3); g.player.setPose('bow'); g.sound.twang(); const from = chest(g.player, 1.4);
      for (let i = 0; i < Math.min(n, 4); i++) { shaft(g, from, chest(bh, 0.9 + i * 0.15)); await g.wait(0.07); } g.sound.thud(); g.shake = 0.12 + n * 0.03; stick(bh, 2 + n); g.sound.mood({ wind: 0.1, crowd: Math.max(0, 0.16 - n * 0.022), drone: 0.05 + n * 0.02 });
      if (said[n]) { await g.until(() => !g.speaker); if (said[n].includes('Bhishma')) g.shot([bh.pos.x + 1.6, bh.pos.y + 1.0, bh.pos.z + 3.8], [bh.pos.x, bh.pos.y + 1.2, bh.pos.z], { fov: 30 }); await g.say(said[n]); aim(); } else await g.wait(0.4);
    }
    await g.until(() => !g.speaker); await g.say('D10.Turn.Arjuna.01');
    // he goes over the side of the car, head to the east, and does not touch the ground
    g.sound.mood({ wind: 0.04, crowd: 0, drone: 0.2 }); g.shot([BED[0] + 0.4, ground(...BED) + 1.1, BED[1] + 7.4], [BED[0] + 2.6, ground(...BED) + 0.6, BED[1] + 3.2], { fov: 36 });
    const line = g.say('D10.Turn.Krishna.02').catch(() => { }); bh.setPose('slump'); await g.wait(0.9); bed(g, d, BED[0] + 2.6, BED[1] + 3.2); g.sound.thud(); g.shake = 0.3; await line; g.sound.mood({ wind: 0.02, crowd: 0, drone: 0 });
    for (const h of d.men) { h.face(bh.pos.x, bh.pos.z); h.setPose('stand'); } await g.wait(1.6);
    g.shot([bh.pos.x + 0.4, bh.pos.y + 7, bh.pos.z + 9], [bh.pos.x, bh.pos.y + 0.4, bh.pos.z], { fov: 40 }); await g.say('D10.Turn.Shikhandi.02'); await g.wait(1.2); g.endShot();
    await g.ui.fade(1, 1.8); g.control = true; core.complete('fell');
  },
  // dusk at the bed of arrows
  async 'D10.Close'(g) {
    g.resetStage(); g.world.setSky('dusk', 0); g.world.dustAmount = 0.15; g.sound.mood({ wind: 0.1, crowd: 0, drone: 0.1 }); const d = field(g), bh = d.bhishma; stick(bh, 38);
    const bx = BED[0] + 2.6, bz = BED[1] + 3.2, by = ground(bx, bz); bed(g, d, bx, bz); const hx = bx - 0.95;   // his head lies to the east (-x here)
    for (const h of d.men) { h.setPose('stand'); h.face(bx, bz); }
    g.placeChariot(STAND[0] + 14, STAND[1] + 6, Math.PI); g.placePlayer(bx + 1, bz + 13, Math.PI); g.player.setPose('stand'); g.bow.visible = true;
    const ring = [['yudhishthira', 2.6, 3.4], ['bhima', 4.2, 2.6], ['nakula', -2.6, 3.6], ['shikhandi', 5.6, 4.6], ['drona', -2.2, -3.2], ['kripa', 0.4, -3.6], ['shalya', 3.0, -3.2]].map(([id, ox, oz]) => { const h = g.spawn(id, bx + ox, bz + oz, { face: [bx, bz] }); h.setPose('stand'); if (h.bowProp) h.bowProp.visible = false; if (h.maceProp) h.maceProp.visible = false; return h; });
    // both armies have stopped and stand round at a distance
    for (let i = 0; i < 22; i++) { const own = i < 11, j = own ? i : i - 11, ang = (own ? 0.25 : Math.PI + 0.25) + j * 0.26 + (rnd() - 0.5) * 0.08, r = 9.5 + (j % 3) * 1.5 + rnd(), X = bx + Math.cos(ang) * r * 1.25, Z = bz + Math.sin(ang) * r;
      const h = g.spawn((own ? 'own' : 'ring') + j, X, Z, { face: [bx, bz], role: own ? 'guard' : 'rival' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; }
    const k = g.krishna; g.krishnaDrives = false; k.ground = ground; k.pos.set(bx + 4.4, ground(bx + 4.4, bz + 5.6), bz + 5.6); k.face(bx, bz); k.setPose('stand'); k.grip = null; k.walkTo = null;
    g.camYaw = Math.PI; g.snapCam = true; g.camDist = 5; await g.ui.fade(0, 2); g.objective('D10.Close.Obj', 'D10.Close.Fallback');
    await g.reach(bx + 0.4, bz + 2.4, { radius: 1.8, auto: true }); g.control = false; g.player.face(bx, bz);
    const bedShot = () => g.shot([bx - 2.6, by + 1.3, bz + 2.6], [bx - 0.2, by + 0.5, bz], { fov: 34 }); bedShot(); await g.sayAll(['D10.Close.Bhishma.01', 'D10.Close.Bhishma.02']);
    g.shot([bx + 6.5, by + 1.7, bz + 6.5], [bx + 1.5, by + 1.0, bz + 1], { fov: 40 }); await g.say('D10.Close.Yudhishthira.01'); bedShot(); await g.say('D10.Close.Bhishma.03'); g.endShot();
    g.control = true; g.objective('D10.Close.Obj.Pillow', 'D10.Close.Fallback.Pillow'); await g.reach(hx - 0.5, bz + 1.5, { radius: 1.5, auto: true }); g.control = false; g.player.face(hx, bz); g.say('D10.Close.Arjuna.01').catch(() => { });
    g.shot([hx - 1.8, by + 1.1, bz + 2.4], [hx, by + 0.4, bz], { fov: 32 });
    for (let n = 0; n < 3; n++) { for (;;) { await g.frame(); g.ui.setPrompt('interact', 'Set an arrow'); if (g.input.consume('interact')) break; } g.ui.setPrompt();
      g.player.setPose('windup'); await g.wait(0.3); g.player.setPose('bow'); g.sound.twang(); const a = arrowMesh(0.8); a.position.set(hx - 0.3 + (n - 1) * 0.04, by + 0.2, bz + (n - 1) * 0.11); a.rotation.set((n - 1) * 0.28, 0, -0.5); prop(g, a); g.sound.thud(); await g.wait(0.5); }
    g.player.setPose('stand'); await g.until(() => !g.speaker); await g.say('D10.Close.Bhishma.04');
    g.shot([bx + 7.2, by + 1.6, bz + 6.6], [bx + 4.8, by + 1.35, bz + 5], { fov: 30 }); await g.sayAll(['D10.Close.Shikhandi.01', 'D10.Close.Krishna.01']); bedShot(); await g.say('D10.Close.Bhishma.05');
    g.objective('D10.Close.Obj.Choose'); g.shot([bx - 1.0, by + 2.6, bz + 6.5], [bx, by + 0.6, bz], { fov: 40 });
    const pick = await g.choose('He can see the sky', [{ id: 'sat_with_him', text: t('D10.Close.Choice.Sit'), note: t('D10.Close.Choice.Sit.Sub') }, { id: 'stood_apart', text: t('D10.Close.Choice.Stand'), note: t('D10.Close.Choice.Stand.Sub') }]); g.control = false;
    const p = g.player, [tx, tz] = pick === 'sat_with_him' ? [bx + 0.1, bz + 1.25] : [hx - 3.4, bz - 0.6]; p.setPose('walk'); p.face(tx, tz);
    for (let i = 0; i < 400; i++) { const dt = await g.frame(), dx = tx - p.pos.x, dz = tz - p.pos.z, L = Math.hypot(dx, dz); if (L < 0.08) break; const st = Math.min(L, 1.2 * dt); p.pos.x += dx / L * st; p.pos.z += dz / L * st; p.pos.y = ground(p.pos.x, p.pos.z); p.group.position.copy(p.pos); }
    p.face(bx, bz); if (pick === 'sat_with_him') { p.setPose('sit'); p.dy = -0.42; g.bow.visible = false; (g.dayProps ||= []).push(() => { p.dy = 0; g.bow.visible = true; }); } else p.setPose('stand');
    g.shot(pick === 'sat_with_him' ? [bx - 2.4, by + 0.9, bz + 3.4] : [bx + 2.2, by + 2.4, bz + 6.2], [(bx + p.pos.x) / 2, by + 0.6, (bz + p.pos.z) / 2], { fov: 38 });
    await g.sayAll(pick === 'sat_with_him' ? ['D10.Close.Arjuna.Sat', 'D10.Close.Bhishma.Sat'] : ['D10.Close.Arjuna.Stood', 'D10.Close.Bhishma.Stood']);
    g.shot([bx + 1, by + 9, bz + 13], [bx, by + 0.4, bz], { fov: 38 }); await g.say('D10.Close.Krishna.02'); await g.wait(2); g.endShot(); await g.ui.fade(1, 2); g.control = true; core.complete(pick);
  }
};

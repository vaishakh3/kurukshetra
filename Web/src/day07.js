// Day 7 staging: "A Teacher's Habit". Every result is written by the C++ campaign core; this file only stages and listens.
// The chapter's rule: Drona's count, learned at the butts in the morning (two low, a breath, one high), comes back on the field with one beat changed.
import * as THREE from 'three';
import { V, P, ground, core, t } from './game.js';
import { Chariot } from './actors.js';

const HINTS = { low: 'Low: his left shoulder drops', high: 'A breath, then high', breath: 'He takes the breath' };
const YARD = P.yard, BUTT = [YARD[0] - 3, YARD[1] - 6.2], STAND = [26, -4], DCAR = [30, -44], SCAR = [35.5, -2];
const chest = h => h.pos.clone().setY(h.pos.y + 1.4);
function shaft(g, a, b, col = 0xf4e6c0) { const d = b.clone().sub(a), L = d.length(), m = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, Math.min(L, 9), 4), new THREE.MeshBasicMaterial({ color: col })); m.position.copy(a).addScaledVector(d, 0.6); m.quaternion.setFromUnitVectors(V(0, 1, 0), d.normalize()); g.scene.add(m); setTimeout(() => g.scene.remove(m), 140); }
// Drona's car is brought forward of its line with an escort, and Shankha's car stands on Arjuna's right hand with the old king in it
function stage(g) {
  if (g.d7) return g.d7; const K = g.world.kuruCars.drona, S = g.world.standards.drona, home = [K.pos.clone(), S.position.clone()], d = g.d7 = { K, men: [] };
  K.pos.set(DCAR[0], ground(...DCAR), DCAR[1]); S.position.set(DCAR[0] + 1.6, ground(DCAR[0] + 1.6, DCAR[1] - 1), DCAR[1] - 1); K.group.updateMatrixWorld(true);
  const p = K.seat('rider'), dr = d.drona = g.spawn('drona', p.x, p.z, { face: [p.x, 300], pose: 'bow' }); dr.ground = null; dr.pos.y = p.y; g.giveBow(dr);
  for (let i = 0; i < 8; i++) { const x = DCAR[0] + (i < 4 ? -5 - i * 2.4 : 5 + (i - 4) * 2.4), z = DCAR[1] + 4 + (i % 2) * 1.8, h = g.spawn('kuru' + i, x, z, { face: [x, 300], role: 'rival' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; d.men.push(h); }
  const c = d.car = new Chariot({ horses: 2, canopy: false }); if (c.banner) c.banner.visible = false; c.pos.set(SCAR[0], ground(...SCAR), SCAR[1]); c.yaw = Math.PI; c.group.rotation.y = Math.PI; g.scene.add(c.group); c.update(0, ground, g.camera.position); c.group.updateMatrixWorld(true);
  const sp = c.seat('rider'), sh = d.shankha = g.spawn('shankha', sp.x, sp.z, { face: [sp.x, -300], pose: 'bow' }); sh.ground = null; sh.pos.y = sp.y; g.giveBow(sh);
  const vp = c.seat('driver'), vi = d.virata = g.spawn('virata', vp.x, vp.z, { face: [vp.x, -300], pose: 'reins' }); vi.ground = null; vi.pos.y = vp.y;
  for (let i = 0; i < 6; i++) { const x = SCAR[0] + 3 + (i % 3) * 2.2, z = SCAR[1] + 3 + (i > 2 ? 2 : 0), h = g.spawn('mat' + i, x, z, { face: [x, -300], role: 'guard' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; }
  (g.dayProps ||= []).push(() => { K.pos.copy(home[0]); S.position.copy(home[1]); g.scene.remove(c.group); g.krishnaPose = null; g.krishnaYawOff = 0; g.d7 = null; });
  return d;
}

export const beats = {
  async 'D07.Open'(g) {
    g.resetStage(); g.world.setSky('dawn', 0); g.world.dustAmount = 0.25; g.sound.mood({ wind: 0.08, crowd: 0.05, drone: 0.1 }); g.populateCamp(); g.placeChariot(P.chariot[0], P.chariot[1], Math.PI);
    g.placePlayer(YARD[0] + 9, YARD[1] + 16); g.camYaw = Math.atan2(YARD[0] - g.player.pos.x, YARD[1] - g.player.pos.z); g.snapCam = true;
    const sh = g.spawn('shankha', YARD[0] - 3, YARD[1] + 1.5, { face: BUTT, pose: 'bow' }); g.giveBow(sh); const gi = g.spawn('girika', BUTT[0] + 1.6, BUTT[1] + 1.2, { face: [YARD[0], YARD[1] + 4], pose: 'work' });
    g.objective('D07.Open.Obj', 'D07.Open.Fallback'); await g.reach(YARD[0] - 1.2, YARD[1] + 3.2, { radius: 2.4, prompt: 'Speak to Shankha' }); await g.until(() => !g.speaker);
    g.control = false; const s = g.player; sh.setPose('stand'); sh.face(s.pos.x, s.pos.z); s.face(sh.pos.x, sh.pos.z); g.twoShot(s, sh, { dist: 3.2 }); await g.sayAll(['D07.Open.Shankha.01', 'D07.Open.Arjuna.01', 'D07.Open.Shankha.02', 'D07.Open.Arjuna.02', 'D07.Open.Shankha.03']);
    gi.setPose('stand'); gi.face(sh.pos.x, sh.pos.z); g.twoShot(sh, gi, { dist: 3.4 }); await g.say('D07.Open.Girika.01'); g.endShot();
    // Shankha takes Drona's place at twelve paces with wrapped reeds; Arjuna stands where a pupil stood
    await g.ui.fade(1, 0.5); s.pos.set(YARD[0] + 4.6, ground(YARD[0] + 4.6, YARD[1]), YARD[1]); sh.pos.set(YARD[0] - 4.6, ground(YARD[0] - 4.6, YARD[1]), YARD[1]); s.face(sh.pos.x, sh.pos.z); sh.face(s.pos.x, s.pos.z); s.group.rotation.y = s.yaw; sh.setPose('bow'); s.setPose('bow');
    g.camYaw = Math.atan2(sh.pos.x - s.pos.x, sh.pos.z - s.pos.z) + 0.35; g.camPitch = 0.12; g.snapCam = true; await g.ui.fade(0, 0.5); g.objective('D07.Open.Obj.Drill'); g.say('D07.Open.Shankha.Count').catch(() => { });
    const beat = (b, k) => { if (k === 'cue') { sh.setPose('windup'); g.sound.drum(0); } else if (k === 'window') { sh.setPose('bow'); g.sound.twang(); const hi = b % 3 === 2; shaft(g, chest(sh), s.pos.clone().setY(s.pos.y + (hi ? 1.6 : 0.7)), 0xd8c898); } };
    const one = [{ cue: 'low', answer: 'brace', anticipationMs: 1100 }, { cue: 'low', answer: 'brace', anticipationMs: 700 }, { cue: 'high', answer: 'evade', anticipationMs: 1700 }];
    await g.exchange([...one, ...one], { first: true, hints: HINTS, onBeat: beat, allowSkip: true });
    sh.setPose('stand'); s.setPose('stand'); g.control = false; g.twoShot(s, sh, { dist: 5.2 }); await g.sayAll(['D07.Open.Shankha.04', 'D07.Open.Arjuna.03', 'D07.Open.Shankha.05']);
    g.shot([BUTT[0] + 2.6, ground(...BUTT) + 1.5, BUTT[1] + 3.4], [BUTT[0], ground(...BUTT) + 1.2, BUTT[1]], { fov: 34 }); await g.say('D07.Open.Girika.02'); g.endShot(); await g.ui.fade(1, 1.2); g.control = true; core.complete('arrived');
  },
  async 'D07.Turn'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 0.9; g.sound.mood({ wind: 0.1, crowd: 0.18, drone: 0.04 }); const d = stage(g);
    g.placeChariot(STAND[0] - 4, 70, Math.PI); g.mount(); g.camYaw = g.chariot.yaw; g.camPitch = 0.1; await g.ui.fade(0, 1.2);
    let on = true; (async () => { try { while (on) { const dt = await g.frame(); d.car.update(dt, ground, g.camera.position); } } catch { } })();
    try {
      g.objective('D07.Turn.Obj', 'D07.Turn.Fallback'); g.say('D07.Turn.Krishna.01').catch(() => { }); g.camFollow = true; await g.driveTo([[STAND[0] - 3, 40], [STAND[0], 12], STAND], { speed: 9 }); g.camFollow = false;
      await g.until(() => !g.speaker); g.camYaw = Math.atan2(DCAR[0] - g.chariot.pos.x, DCAR[1] - g.chariot.pos.z); g.camPitch = 0.04; await g.sayAll(['D07.Turn.Arjuna.01', 'D07.Turn.Krishna.02']);
      g.objective('D07.Turn.Obj.Stand'); for (let i = 0; i < 6; i++) g.sound.drum(i * 0.6);
      const car = (y = 1.0) => g.chariot.pos.clone().setY(g.chariot.pos.y + y); let grade3 = 'missed';
      const beat = (b, k) => {
        if (k === 'cue') { g.sound.drum(0); d.drona.setPose('windup'); }
        else if (k === 'window') { d.drona.setPose('bow'); g.sound.twang(); shaft(g, chest(d.drona), car(0.7)); if (b < 2) { g.chariot.jolt = 0.4; g.sound.thud(); } }
        else { if (b === 2) grade3 = k; if (k === 'clean') { g.sound.twang(); shaft(g, chest(g.player), chest(d.drona).setY(d.drona.pos.y + 3.5)); } else if (b === 2) { g.chariot.jolt = 0.9; g.shake = 0.6; g.sound.thud(); } } };
      await g.exchange([{ cue: 'low', answer: 'brace', anticipationMs: 1100 }, { cue: 'low', answer: 'brace', anticipationMs: 700 }, { cue: 'breath', answer: 'brace', partial: 'evade', choice: true, anticipationMs: 1700 }], { hints: HINTS, onBeat: beat, allowSkip: false });
      const seen = grade3 === 'clean'; g.control = false; d.drona.setPose('windup');
      await g.sayAll(seen ? ['D07.Turn.Arjuna.Seen', 'D07.Turn.Krishna.Seen'] : ['D07.Turn.Krishna.Old', 'D07.Turn.Arjuna.Old', 'D07.Turn.Krishna.Old2']);
      // the high one: the fourth shaft of the count goes to the next car
      const sh = d.shankha, c = d.car; g.shot([sh.pos.x + 1.2, sh.pos.y + 1.6, sh.pos.z - 4.2], [sh.pos.x - 0.2, sh.pos.y + 1.1, sh.pos.z], { fov: 40 }); await g.wait(0.7);
      d.drona.setPose('bow'); g.sound.twang(); shaft(g, chest(d.drona), sh.pos.clone().setY(sh.pos.y + 1.6)); await g.wait(0.14); g.sound.thud(); g.shake = 0.4; sh.setPose('brace'); d.virata.setPose('stand'); d.virata.face(sh.pos.x, sh.pos.z); await g.wait(0.55);
      // he goes over the side rail; the old king gets down after him
      { const bx = c.pos.x - 2.0, bz = c.pos.z + 0.5, gy = ground(bx, bz), vi = d.virata; sh.ground = ground; sh.pos.set(bx, gy, bz); sh.yaw = Math.PI * 0.62; sh.setPose('lie'); sh.pitch = -Math.PI / 2; sh.dy = 0.25; if (sh.bowProp) sh.bowProp.visible = false; g.sound.thud();
        vi.face(bx, bz); vi.setPose('rail'); d.kneel = () => { vi.ground = ground; vi.pos.set(bx - 0.9, gy, bz - 0.9); vi.face(bx - 1.3, bz + 0.3); vi.setPose('slump'); vi.dy = -0.42; };
        g.shot([bx - 3.4, gy + 1.0, bz + 2.4], [bx - 0.9, gy + 0.55, bz - 0.3], { fov: 36 }); await g.wait(0.6); }
      g.sound.conch(0, 196, 1.6); g.objective('D07.Turn.Obj.Cover'); await g.say('D07.Turn.Arjuna.02'); g.endShot();
      g.camYaw = Math.atan2(DCAR[0] - g.chariot.pos.x, DCAR[1] - g.chariot.pos.z); g.camPitch = 0.04; g.shot([DCAR[0] - 2.6, ground(...DCAR) + 2.3, DCAR[1] + 6.5], [d.drona.pos.x, d.drona.pos.y + 1.5, d.drona.pos.z], { fov: 34 });
      await g.sayAll(['D07.Turn.Drona.01', 'D07.Turn.Arjuna.03', 'D07.Turn.Drona.02']); g.endShot();
      d.kneel(); g.shot([c.pos.x - 5.4, ground(c.pos.x - 5, c.pos.z) + 1.0, c.pos.z + 2.9], [c.pos.x - 2.9, ground(c.pos.x - 3, c.pos.z) + 0.55, c.pos.z + 0.2], { fov: 36 }); await g.say('D07.Turn.Krishna.03'); g.endShot();
      g.player.setPose('bow'); for (let i = 0; i < 3; i++) { g.sound.twang(); shaft(g, chest(g.player), chest(d.men[i + 2])); await g.wait(0.5); }
      await g.ui.fade(1, 1.6); g.control = true; core.complete(seen ? 'recognised_change' : 'answered_old_rhythm');
    } finally { on = false; g.camFollow = false; }
  },
  async 'D07.Close'(g) {
    g.resetStage(); g.world.setSky('dusk', 0); g.world.dustAmount = 0.3; g.sound.mood({ wind: 0.09, crowd: 0.03, drone: 0.14 }); g.populateCamp(); g.placeChariot(P.chariot[0], P.chariot[1], 0);
    const s = g.playAs('girika', YARD[0] + 5, YARD[1] + 9); s.pos.set(YARD[0] + 5, ground(YARD[0] + 5, YARD[1] + 9), YARD[1] + 9); s.face(...BUTT); s.setPose('stand'); g.camYaw = Math.atan2(BUTT[0] - s.pos.x, BUTT[1] - s.pos.z); g.snapCam = true;
    const a = g.spawn('arjuna_e', YARD[0] + 9, YARD[1] + 14, { face: BUTT, role: 'arjuna_npc' }); a.group.visible = false;
    await g.ui.fade(0, 1.6); g.objective('D07.Close.Obj', 'D07.Close.Fallback'); await g.reach(BUTT[0] + 0.3, BUTT[1] + 1.3, { radius: 1.8, prompt: 'Draw the arrows' });
    g.control = false; s.face(...BUTT); s.setPose('work'); g.shot([BUTT[0] + 2.2, ground(...BUTT) + 1.5, BUTT[1] + 3.2], [BUTT[0], ground(...BUTT) + 1.2, BUTT[1]], { fov: 34 }); await g.say('D07.Close.Girika.01');
    a.group.visible = true; a.pos.set(BUTT[0] + 2.4, ground(BUTT[0] + 2.4, BUTT[1] + 3.6), BUTT[1] + 3.6); a.face(s.pos.x, s.pos.z); s.setPose('stand'); s.face(a.pos.x, a.pos.z); g.twoShot(s, a, { dist: 3.2 });
    const seen = (core.state().values || {})['D07.Rhythm'] === 'recognised_change';
    await g.sayAll(['D07.Close.Arjuna.01', 'D07.Close.Girika.02', seen ? 'D07.Close.Arjuna.Seen' : 'D07.Close.Arjuna.Old', 'D07.Close.Girika.03', 'D07.Close.Arjuna.02', 'D07.Close.Girika.04']);
    g.shot([BUTT[0] + 1.1, ground(...BUTT) + 1.45, BUTT[1] + 1.9], [BUTT[0] - 0.1, ground(...BUTT) + 1.3, BUTT[1]], { fov: 30 }); await g.say('D07.Close.Arjuna.03'); await g.wait(1.2); g.endShot(); await g.ui.fade(1, 1.8); g.control = true; core.complete('ended');
  },
};

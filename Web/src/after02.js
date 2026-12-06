// Aftermath 2 staging: "The Question". The blind king's hall, emptied. Sanjaya walks its length past a hundred seats made
// to one measure. The king asks whether there was a day he could have stopped it. The question is held in real time:
// answering and letting the silence stand are both recorded. Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';
import { press, prop, eye, to, face2 } from './day18.js';

const HX = 210, Z0 = 20, LEN = 46, HW = 6.5, KING = [HX, Z0 + LEN - 4];
const M = (c, r = 0.9, m = 0) => new THREE.MeshStandardMaterial({ color: c, roughness: r, metalness: m });
function hall(g) {
  g.resetStage(); const d = g.a02 = { on: true }; g.world.setSky('night', 0); g.world.noRanks = true; g.world.dustAmount = 0; g.world.litter?.(false); g.krishnaDrives = false; g.placeChariot(160, 150, Math.PI);
  (g.dayProps ||= []).push(() => { d.on = false; g.a02 = null; g.krishnaDrives = true; g.world.noRanks = false; g.world.litter?.(true); g.camDist = 4.4; });
  const cover = g.scene.children.filter(o => o.isInstancedMesh && o.visible && o.material && o.material.alphaTest === 0.3); cover.forEach(o => (o.visible = false)); g.dayProps.push(() => cover.forEach(o => (o.visible = true)));
  // a stone floor laid to the ground, so nobody floats or sinks on it
  const fg = new THREE.PlaneGeometry(HW * 2 + 2, LEN + 8, 14, 54).rotateX(-Math.PI / 2), fp = fg.attributes.position; for (let i = 0; i < fp.count; i++) fp.setY(i, ground(HX + fp.getX(i), Z0 + LEN / 2 + fp.getZ(i)) + 0.07); fg.computeVertexNormals();
  const floor = prop(g, new THREE.Mesh(fg, M(0x3a3028, 0.55))); floor.position.set(HX, 0, Z0 + LEN / 2); floor.receiveShadow = true;
  const gy = ground(HX, Z0 + LEN / 2), stone = M(0x4a4038, 0.85), dark = M(0x1a1512, 1), wood = M(0x4a3220, 0.7), gold = M(0xb8923a, 0.4, 0.9);
  const box = (w, h, dp, x, y, z, m = stone) => { const b = prop(g, new THREE.Mesh(new THREE.BoxGeometry(w, h, dp), m)); b.position.set(x, y, z); b.castShadow = b.receiveShadow = true; return b; };
  box(0.8, 14, LEN + 8, HX - HW - 0.4, gy + 4, Z0 + LEN / 2); box(0.8, 14, LEN + 8, HX + HW + 0.4, gy + 4, Z0 + LEN / 2); box(HW * 2 + 2, 14, 0.8, HX, gy + 4, Z0 - 3.6); box(HW * 2 + 2, 14, 0.8, HX, gy + 4, Z0 + LEN + 3.6); box(HW * 2 + 2, 0.6, LEN + 8, HX, gy + 8.6, Z0 + LEN / 2, dark);
  for (let i = 0; i < 8; i++) for (const sx of [-1, 1]) { const z = Z0 + 2 + i * 6, x = HX + sx * (HW - 1.2), p = prop(g, new THREE.Mesh(new THREE.CylinderGeometry(0.34, 0.4, 8.6, 16), stone)); p.position.set(x, ground(x, z) + 4.3, z); p.castShadow = true; const c = new THREE.Mesh(new THREE.BoxGeometry(1.0, 0.3, 1.0), stone); c.position.y = 4.2; p.add(c); const f = new THREE.Mesh(new THREE.BoxGeometry(0.95, 0.3, 0.95), stone); f.position.y = -4.2; p.add(f); }
  // a hundred seats to one measure along the left wall, in two ranks
  const sg = new THREE.BoxGeometry(0.62, 0.42, 0.62), bg = new THREE.BoxGeometry(0.62, 0.5, 0.08), seats = new THREE.InstancedMesh(sg, wood, 100), backs = new THREE.InstancedMesh(bg, wood, 100), mt = new THREE.Matrix4(); d.seats = [];
  for (let i = 0; i < 100; i++) { const r = i % 2, k = i >> 1, x = HX - HW + 0.9 + r * 0.95, z = Z0 + 0.6 + k * 0.84, y = ground(x, z) + 0.24 + (1 - r) * 0.22; mt.makeRotationY(Math.PI / 2).setPosition(x, y, z); seats.setMatrixAt(i, mt); mt.setPosition(x - 0.3, y + 0.44, z); backs.setMatrixAt(i, mt); d.seats.push([x, y, z]); }
  seats.castShadow = backs.castShadow = true; seats.receiveShadow = true; prop(g, seats); prop(g, backs);
  const lampAt = (x, y, z, power = 16, shadow = false) => { const grp = prop(g, new THREE.Group()); grp.position.set(x, y, z); const bowl = new THREE.Mesh(new THREE.CylinderGeometry(0.09, 0.04, 0.06, 12), gold); grp.add(bowl); const fl = new THREE.Mesh(new THREE.SphereGeometry(0.03, 8, 8), new THREE.MeshBasicMaterial({ color: 0xffd890 })); fl.scale.y = 2.2; fl.position.y = 0.08; grp.add(fl); const li = new THREE.PointLight(0xffa850, power, 30, 1.4); li.position.y = 0.25; if (shadow) { li.castShadow = true; li.shadow.mapSize.set(1024, 1024); li.shadow.bias = -0.002; } grp.add(li); grp.userData = { fl, li, power }; return grp; };
  const ds = d.seats[97]; d.seatLamp = lampAt(ds[0], ds[1] + 0.25, ds[2], 7); d.cloth = prop(g, new THREE.Mesh(new THREE.BoxGeometry(0.4, 0.05, 0.3), M(0x8a1f14, 0.9))); { const c = d.seats[60]; d.cloth.position.set(c[0], c[1] + 0.24, c[2]); }
  // the king's seat on a low step, under the one standing lamp
  const ky = ground(...KING); box(4.2, 0.3, 3.4, KING[0], ky + 0.15, KING[1] + 0.4, stone); const th = box(1.3, 0.5, 1.1, KING[0], ky + 0.55, KING[1] + 0.5, wood); const tb = box(1.3, 1.5, 0.14, KING[0], ky + 1.4, KING[1] + 1.05, wood); tb.material = wood;
  const st = prop(g, new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.08, 1.5, 10), gold)); st.position.set(KING[0] + 1.5, ky + 1.05, KING[1] + 0.2); d.lamp = lampAt(KING[0] + 1.5, ky + 1.83, KING[1] + 0.2, 26, true);
  for (const [i, sx] of [[1, 1], [3, -1], [5, 1]]) { const z = Z0 + 2 + i * 6, x = HX + sx * (HW - 1.75); lampAt(x, ground(x, z) + 2.1, z, 6); }
  d.flicker = () => { const w = 0.9 + Math.sin(g.time * 9.1) * 0.05 + Math.sin(g.time * 23.7) * 0.04; d.lamp.userData.li.intensity = d.lamp.userData.power * w; d.seatLamp.userData.li.intensity = 7 * (2 - w); d.lamp.userData.fl.scale.x = 0.9 + (w - 0.9) * 2; };
  (async () => { try { while (d.on) { await g.frame(); d.flicker(); } } catch (e) { } })();
  d.carry = lampAt(HX, gy - 20, Z0, 6); d.ky = ky; return d;
}
function people(g, d, sx, sz) {
  const k = g.spawn('dhritarashtra', KING[0], KING[1] + 0.25, { face: [HX, Z0] }); k.setPose('sit'); k.ground = null; k.seated = true; k.pos.y = d.ky + 0.42;
  const s = g.playAs('sanjaya', sx, sz); s.group.visible = true; s.setPose('stand'); s.face(...KING); if (g.bow) g.bow.visible = false; return [k, s];
}
const onK = (g, d, fov = 26) => g.shot([KING[0] - 1.1, d.ky + 1.55, KING[1] - 2.6], [KING[0], d.ky + 1.5, KING[1] + 0.25], { fov });
const onS = (g, d, s, fov = 28) => g.shot([KING[0] + 0.9, d.ky + 1.6, KING[1] - 0.6], eye(s).toArray(), { fov });
const down = (g, d) => g.shot([HX + 2.2, d.ky + 2.3, KING[1] - 9.5], [HX - 0.8, d.ky + 1.2, KING[1]], { fov: 40 });

export const beats = {
  async 'A02.Open'(g) {
    const d = hall(g); g.sound.mood({ wind: 0.03, crowd: 0, drone: 0.2 }); const [k, s] = people(g, d, HX, Z0 + 1.5);
    g.control = false; g.shot([HX + 1.6, ground(HX, Z0) + 2.0, Z0 - 1.2], [HX - 1.5, ground(HX, Z0) + 1.5, Z0 + 22], { fov: 46 }); g.cine.drift = V(0, 0, 0.12); await g.ui.fade(0, 2.4); await g.wait(2.2);
    g.endShot(); g.control = true; g.camYaw = 0; g.snapCam = true; g.objective('A02.Open.Obj', 'A02.Open.Fallback'); const half = g.reach(HX, Z0 + LEN * 0.45, { radius: 5, auto: true, marker: false }); await half; g.say('A02.Open.King.01');
    await g.reach(KING[0], KING[1] - 3.2, { radius: 1.8, auto: true }); g.control = false; g.ui.setPrompt(); s.face(...KING); onS(g, d, s); await g.say('A02.Open.Sanjaya.01');
    onK(g, d); await g.say('A02.Open.King.02'); const ds = d.seats[97]; g.shot([ds[0] + 3.4, ds[1] + 1.2, ds[2] - 7], [ds[0], ds[1] + 0.2, ds[2] - 1], { fov: 34 }); g.cine.drift = V(0, 0, 0.1); s.face(ds[0], ds[2]); await g.say('A02.Open.Sanjaya.02'); s.face(...KING);
    onK(g, d); await g.say('A02.Open.King.03'); onS(g, d, s); await g.say('A02.Open.Sanjaya.03'); onK(g, d, 22); await g.say('A02.Open.King.04'); g.endShot(); g.control = true; core.complete('arrived');
  },
  async 'A02.Turn'(g) {
    const d = hall(g); g.sound.mood({ wind: 0.02, crowd: 0, drone: 0.14 }); const [k, s] = people(g, d, KING[0], KING[1] - 3.2); g.control = false; g.objective('', 'A02.Turn.Fallback');
    down(g, d); await g.ui.fade(0, 1.2); onK(g, d); await g.say('A02.Turn.King.01'); onK(g, d, 20); await g.say('A02.Turn.King.02');
    // the held silence: the clock runs, the lamp is heard, and the prompt stays up the whole time
    g.objective('A02.Turn.Obj', 'A02.Turn.Fallback'); g.sound.mood({ wind: 0, crowd: 0, drone: 0.05 }); onS(g, d, s, 24); g.cine.drift = V(-0.012, 0, 0.012); g.input.consume('interact'); let e = 0, pick = null, said = 0; const cues = [[7, 'A02.Turn.King.Wait.01'], [15, 'A02.Turn.King.Wait.02'], [24, 'A02.Turn.King.Wait.03']];
    while (!pick) { e += await g.frame(); g.ui.setPrompt('interact', t('A02.Turn.Answer')); if (e > 0.6 && g.input.consume('interact') && !window.__miss) pick = 'answered';
      else if (said < 3 && e > cues[said][0]) { const key = cues[said][1]; said++; onK(g, d, 22 - said); g.ui.showSub(t('Speaker.dhritarashtra'), t(key), '', ''); k.talking = true; d.subAt = e; }
      else if (d.subAt != null && e > d.subAt + 4.2) { g.ui.hideSub(); k.talking = false; d.subAt = null; if (said >= 3) pick = 'waited'; else { onS(g, d, s, 24 - said * 2); g.cine.drift = V(-0.012, 0, 0.012); } } }
    g.ui.setPrompt(); g.ui.hideSub(); k.talking = false;
    if (pick === 'answered') { onS(g, d, s, 24); await g.say('A02.Turn.Sanjaya.Answer.01'); await g.say('A02.Turn.Sanjaya.Answer.02'); onK(g, d, 22); await g.say('A02.Turn.King.Answer.01'); }
    else { g.ui.toast(t('A02.Turn.Silence'), 3000); down(g, d); await g.wait(3); }
    core.complete(pick);
  },
  async 'A02.Close'(g) {
    const d = hall(g); g.sound.mood({ wind: 0.03, crowd: 0, drone: 0.18 }); const [k, s] = people(g, d, KING[0], KING[1] - 3.2), answered = (core.state().values || {})['A02.Answer'] === 'answered'; g.control = false; g.objective('', 'A02.Close.Fallback');
    onK(g, d, 22); await g.say(answered ? 'A02.Close.King.Answered' : 'A02.Close.King.Waited'); onS(g, d, s); await g.say('A02.Close.Sanjaya.01'); onK(g, d); await g.say('A02.Close.King.01');
    down(g, d); g.objective('A02.Close.Obj', 'A02.Close.Fallback'); await press(g, 'A02.Close.Lead'); await g.ui.fade(1, 0.6);
    // he stands, and they go down the hall along the seats; the king's hand passes over each back
    k.seated = false; k.ground = ground; k.setPose('stand'); const sx = d.seats[99][0] + 1.5; k.pos.set(sx, ground(sx, KING[1] - 5), KING[1] - 5); k.face(sx, Z0); g.placePlayer?.(sx + 0.9, KING[1] - 5.4, Math.PI); s.pos.set(sx + 0.9, ground(sx + 0.9, KING[1] - 5.4), KING[1] - 5.4); s.face(sx, Z0);
    g.endShot(); g.control = true; g.camYaw = Math.PI; g.snapCam = true; await g.ui.fade(0, 0.8); d.lead = true; (async () => { try { while (d.on) { await g.frame(); const yw = s.group.rotation.y; d.carry.position.set(s.pos.x + Math.sin(yw) * 0.3 + Math.cos(yw) * 0.28, s.pos.y + 1.12, s.pos.z + Math.cos(yw) * 0.3 - Math.sin(yw) * 0.28); } } catch (e) { } })();
    (async () => { try { while (d.on && d.lead) { await g.frame(); const tz = Math.min(KING[1] - 5, s.pos.z + 0.5); if (k.pos.z - tz > 0.4 && !k.walkTo) k.walkTo = { x: sx, z: tz, speed: 0.8, done: () => { } }; } } catch (e) { } })();
    const mid = Z0 + LEN * 0.5; await g.reach(sx + 0.9, mid + 5, { radius: 2.2, auto: true }); g.ui.setPrompt(); if (k.pos.z - s.pos.z > 2) { k.walkTo = null; k.pos.set(sx, ground(sx, s.pos.z + 0.6), s.pos.z + 0.6); }
    g.control = false; g.shot([sx + 3.2, d.ky + 1.7, k.pos.z - 4.6], [sx - 0.4, d.ky + 1.2, k.pos.z + 1], { fov: 34 }); await g.say('A02.Close.Sanjaya.02'); await g.say('A02.Close.King.02');
    g.shot([HX + 2.4, d.ky + 1.9, k.pos.z - 10], [sx + 0.4, d.ky + 1.0, k.pos.z], { fov: 38 }); g.cine.drift = V(0, 0.02, -0.05); d.lead = false; k.walkTo = { x: sx, z: Z0 + 6, speed: 0.55, done: () => { } }; s.walkTo = { x: sx + 0.9, z: Z0 + 5.6, speed: 0.55, done: () => { } };
    await g.wait(6.5); await g.ui.fade(1, 3); g.endShot(); k.walkTo = s.walkTo = null; g.control = true; core.complete('ended');
  },
};

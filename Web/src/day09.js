// Day 9 staging: "The Vow Strains", played as Arjuna. Every result is written by the C++ campaign core.
// The chapter's rule: one continuous moving event (Krishna walks at Bhishma with the whip and is held at the tenth step),
// and afterwards a walk in which nobody leads: the brothers move only as the player does, and keep abreast.
import * as THREE from 'three';
import { V, P, ground, core, t } from './game.js';

const STAND = [-5, -4], CAR = [0, -46], PATH_A = [-6, -70], PATH_B = [-6, -128], LAMP = [-6, -134];
const _h = new THREE.Vector3(), _h2 = new THREE.Vector3();
const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; };
function afoot(g, x, z, face) { const k = g.krishna; g.krishnaDrives = false; k.ground = ground; k.pos.set(x, ground(x, z), z); k.face(...face); k.gripFwd = false; k.lookYaw = 0; k.walkTo = null; return k; }
function restore(g) { (g.dayProps ||= []).push(() => { g.krishnaDrives = true; g.krishna.ground = null; g.krishna.grip = null; g.camDist = 4.4; g.d9 = null; g.world.noRanks = false; }); }
// the field: Bhishma on his car under the palm, his guard in front
function field(g) {
  const K = g.world.kuruCars.bhishma, S = g.world.standards.bhishma, home = [K.pos.clone(), S.position.clone()], d = g.d9 = { men: [] };
  K.pos.set(CAR[0], ground(...CAR), CAR[1]); S.position.set(CAR[0] + 1.6, ground(CAR[0] + 1.6, CAR[1] - 1), CAR[1] - 1); K.group.updateMatrixWorld(true);
  const p = K.seat('rider'), bh = d.bhishma = g.spawn('bhishma', p.x, p.z, { face: [p.x, 300], pose: 'bow' }); bh.ground = null; bh.pos.y = p.y; g.giveBow(bh);
  for (let i = 0; i < 8; i++) { const x = CAR[0] + (i < 4 ? -5 - i * 2.4 : 5 + (i - 4) * 2.4), z = CAR[1] + 4 + (i % 2) * 1.8, h = g.spawn('kuru' + i, x, z, { face: [x, 300], role: 'rival' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.setPose('spear'); d.men.push(h); }
  // the whip: a short stock and a plaited lash, in Krishna's right hand
  { const w = new THREE.Group(), stock = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.016, 0.62, 8), new THREE.MeshStandardMaterial({ color: 0x3a2414, roughness: 0.7 })); stock.position.y = 0.2; w.add(stock);
    const pts = []; for (let i = 0; i <= 14; i++) { const u = i / 14; pts.push(new THREE.Vector3(Math.sin(u * 2.2) * 0.22, 0.51 - u * u * 0.95 + u * 0.12, u * 0.38)); }
    const lash = new THREE.Mesh(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts), 28, 0.006, 5), new THREE.MeshStandardMaterial({ color: 0x1e140c, roughness: 0.9 })); lash.castShadow = true; w.add(lash);
    const hand = g.krishna.rig.byName.hand_r.o; hand.add(w); w.scale.setScalar(1 / g.krishna.scale); w.position.set(0, 0.06 / g.krishna.scale, 0.02 / g.krishna.scale); w.rotation.set(1.2, 0, 0); w.visible = false; d.whip = w; (g.dayProps ||= []).push(() => w.removeFromParent()); }
  (g.dayProps ||= []).push(() => { K.pos.copy(home[0]); S.position.copy(home[1]); }); restore(g); return d;
}
// the night: an unlit path, Bhishma seated by one lamp before his tent, and five who keep abreast
function night(g, back = false) {
  g.resetStage(); g.world.setSky('night', 0); g.world.dustAmount = 0.1; g.sound.mood({ wind: 0.16, crowd: 0.02, drone: 0.12 }); g.world.noLitter = true; restore(g); g.world.noRanks = true;
  const d = g.d9 = {}, [lx, lz] = LAMP, ly = ground(lx, lz);
  { const tent = new THREE.Group(), cloth = new THREE.MeshStandardMaterial({ color: 0x8a7a5c, roughness: 0.95, side: THREE.DoubleSide }); const body = new THREE.Mesh(new THREE.CylinderGeometry(3.4, 3.6, 2.2, 36, 1, true, 0.22, 5.84), cloth); body.position.y = 1.1; const roof = new THREE.Mesh(new THREE.ConeGeometry(3.9, 2.4, 28, 1, true), cloth); roof.position.y = 3.4;
    const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.05, 1.4, 8), new THREE.MeshStandardMaterial({ color: 0x4a3120 })); pole.position.y = 5.2; const pen = new THREE.Mesh(new THREE.PlaneGeometry(1.1, 0.5), new THREE.MeshStandardMaterial({ color: 0xd8dae0, side: THREE.DoubleSide })); pen.position.set(0.55, 5.6, 0); tent.add(body, roof, pole, pen); tent.rotation.y = -0.22; tent.position.set(lx, ly, lz - 5.5); tent.traverse(o => { o.castShadow = o.receiveShadow = true; }); prop(g, tent); }
  { const st = new THREE.Group(), br = new THREE.MeshStandardMaterial({ color: 0xb08a48, metalness: 0.6, roughness: 0.45, emissive: 0x2a1806 }); const stem = new THREE.Mesh(new THREE.CylinderGeometry(0.025, 0.05, 1.25, 10), br); stem.position.y = 0.62; const foot = new THREE.Mesh(new THREE.CylinderGeometry(0.06, 0.2, 0.08, 16), br); foot.position.y = 0.04; const bowl = new THREE.Mesh(new THREE.SphereGeometry(0.14, 16, 8, 0, 6.283, 1.6, 1.5), br); bowl.position.y = 1.36;
    const fl = new THREE.Mesh(new THREE.SphereGeometry(0.035, 8, 8), new THREE.MeshBasicMaterial({ color: 0xffd890 })); fl.scale.y = 2.2; fl.position.y = 1.33; const li = new THREE.PointLight(0xffa850, 22, 40, 1.3); li.position.y = 1.5; li.castShadow = true; li.shadow.mapSize.set(1024, 1024); li.shadow.bias = -0.002;
    st.add(stem, foot, bowl, fl, li); st.position.set(lx + 1.3, ly, lz - 0.6); prop(g, st); d.flame = fl; d.light = li; let on = true; (async () => { let T = 0; try { while (on) { T += await g.frame(); li.intensity = 21 + Math.sin(T * 9) * 1.4 + Math.sin(T * 23) * 0.8; fl.scale.y = 2.1 + Math.sin(T * 14) * 0.25; } } catch { } })(); (g.dayProps ||= []).push(() => { on = false; }); }
  { const moon = new THREE.PointLight(0x9fb6ee, 0, 34, 0.9), rim = new THREE.PointLight(0xc8d6ff, 0, 30, 1.0); g.scene.add(moon, rim); let on = true;   // moonlight on the walkers: the path has no lamp, but five men under a moon are not black shapes
    (async () => { try { while (on) { await g.frame(); const p = g.player?.pos; if (!p) continue; const near = Math.min(1, Math.hypot(p.x - lx, p.z - lz) / 14); moon.intensity = 46 * near; rim.intensity = 30 * near; moon.position.set(p.x - 5, p.y + 6.5, p.z + (back ? -7 : 7)); rim.position.set(p.x + 6, p.y + 4.5, p.z + (back ? 6 : -6)); } } catch { } })(); (g.dayProps ||= []).push(() => { on = false; g.scene.remove(moon, rim); }); }
  { const seat = new THREE.Mesh(new THREE.BoxGeometry(1.1, 0.42, 0.7), new THREE.MeshStandardMaterial({ color: 0x4a3322, roughness: 0.8 })); seat.position.set(lx, ly + 0.21, lz - 1.2); seat.castShadow = seat.receiveShadow = true; prop(g, seat); }
  const bh = d.bhishma = g.spawn('bhishma', lx, lz - 1.05, { face: [lx, lz + 40], pose: 'sit' }); bh.ground = null; bh.pos.y = ly - 0.08;
  const dir = back ? 1 : -1, z0 = back ? LAMP[1] + 4.6 : PATH_A[1], x0 = PATH_A[0];
  g.placePlayer(x0, z0, back ? 0 : Math.PI); g.player.setPose('stand'); g.bow.visible = false; g.player.grip = null;
  const k = afoot(g, x0 + 4.2, z0, [x0 + 4.2, z0 + dir * 40]); k.setPose('stand'); k.grip = null;
  d.line = [[g.spawn('yudhishthira', x0 - 1.4, z0, { face: [x0 - 1.4, z0 + dir * 40] }), -1.4], [g.spawn('bhima', x0 - 2.9, z0, { face: [x0 - 2.9, z0 + dir * 40] }), -2.9], [g.spawn('nakula', x0 + 1.4, z0, { face: [x0 + 1.4, z0 + dir * 40] }), 1.4], [g.spawn('sahadeva', x0 + 2.8, z0, { face: [x0 + 2.8, z0 + dir * 40], role: 'nakula' }), 2.8], [k, 4.2]];
  for (const [h] of d.line) { h.setPose('stand'); if (h.bowProp) h.bowProp.visible = false; if (h.maceProp) h.maceProp.visible = false; }
  return d;
}
// nobody leads: the line moves only while the player does, and each man keeps level with him
async function abreast(g, d, toZ, dir, onHalt) {
  const x0 = PATH_A[0]; g.marker.visible = false; g.navTarget = V(x0, 0, toZ); let still = 0, told = false;
  try { for (;;) { const dt = await g.frame(), p = g.player.pos, moving = g.player.speed > 0.3; still = moving ? 0 : still + dt;
    for (const [h, off] of d.line) { const tx = p.x + off, tz = p.z, gap = Math.hypot(tx - h.pos.x, tz - h.pos.z); if (gap > 0.35 && (moving || gap > 1.2)) h.walkTo = { x: tx, z: tz + dir * 0.3, speed: Math.min(3.2, 1.2 + gap) }; else { h.walkTo = null; h.speed = 0; h.face(h.pos.x, h.pos.z + dir * 40); } }
    if (!told && still > 2.5 && Math.abs(p.z - toZ) > 12 && onHalt) { told = true; onHalt(); }
    if ((p.z - toZ) * dir > -1.2) break; } } finally { g.navTarget = null; for (const [h] of d.line) { h.walkTo = null; h.speed = 0; } }
}

export const beats = {
  async 'D09.Open'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 0.9; g.sound.mood({ wind: 0.1, crowd: 0.18, drone: 0 }); const d = field(g), c = g.chariot, bh = d.bhishma;
    g.placeChariot(STAND[0], STAND[1], Math.PI); g.mount(); g.krishnaPose = null; g.krishnaYawOff = 0; await g.ui.fade(0, 1.2); g.objective('D09.Open.Obj', 'D09.Open.Fallback');
    g.control = false; await g.sayAll(['D09.Open.Krishna.01', 'D09.Open.Arjuna.01', 'D09.Open.Krishna.02', 'D09.Open.Arjuna.02', 'D09.Open.Krishna.03']);
    // he is down, with the whip, and already walking
    await g.ui.fade(1, 0.25); const k = afoot(g, STAND[0] + 1.7, STAND[1] - 5, CAR); k.setPose('stand'); k.grip = { r: 1 }; d.whip.visible = true; k.walkTo = { x: CAR[0] + 0.4, z: CAR[1] + 17, speed: 1.25 };
    g.placePlayer(STAND[0] + 1.3, STAND[1] + 2.2, Math.PI); g.player.setPose('stand'); g.bow.visible = false;
    { c.group.updateMatrixWorld(true); const s = c.seat('driver'); g.shot([s.x + 1.5, s.y + 1.5, s.z + 2.3], [s.x - 0.1, s.y + 0.75, s.z - 0.6], { fov: 34 }); } await g.ui.fade(0, 0.4); await g.say('D09.Open.Arjuna.03');
    g.shot([k.pos.x + 2.6, k.pos.y + 1.3, k.pos.z - 3.6], [k.pos.x, k.pos.y + 1.2, k.pos.z], { fov: 36 }); g.cine.track = () => V(k.pos.x, k.pos.y + 1.2, k.pos.z); await g.say('D09.Open.Arjuna.04'); g.endShot();
    g.control = true; g.objective('D09.Open.Obj.Run', 'D09.Open.Fallback.Run'); bh.setPose('glove'); g.say('D09.Open.Bhishma.01').catch(() => { }); g.marker.visible = true;
    try { for (;;) { await g.frame(); g.navTarget = V(k.pos.x, 0, k.pos.z + 1.0); g.marker.position.set(k.pos.x, k.pos.y, k.pos.z + 1.0); const p = g.player.pos, near = Math.hypot(k.pos.x - p.x, k.pos.z - p.z) < 2.7;   /* arm's reach of the marker a pace behind him, not only of his back */
      if (!k.walkTo && !near) { k.walkTo = { x: CAR[0] + 0.4, z: CAR[1] + 13, speed: 0.5 }; }
      if (near) { g.ui.setPrompt('interact', 'Take hold of him'); if (g.input.consume('interact')) break; } else g.ui.setPrompt(); } } finally { g.marker.visible = false; g.navTarget = null; g.ui.setPrompt(); }
    // ten steps
    g.control = false; g.sound.thud(); g.shake = 0.25; g.objective('D09.Open.Obj.Hold'); k.walkTo = { x: k.pos.x, z: k.pos.z - 9, speed: 0.6 };
    const behind = (gap = 0.47) => { const p = g.player; p.pos.set(k.pos.x + 0.12, k.pos.y, k.pos.z + gap); p.face(k.pos.x, k.pos.z - 4); p.group.position.copy(p.pos); };
    const grip = (sx, h) => () => k.at(sx * 0.13, h, 0.15, sx > 0 ? _h : _h2);
    g.player.setPose('restrain'); g.player.grip = { l: 0.7, r: 0.7 }; g.player.reach = { l: grip(1, 1.22), r: grip(-1, 1.10) }; g.player.lookYaw = 0.5;
    g.shot([k.pos.x - 3.2, k.pos.y + 1.2, k.pos.z - 4.4], [k.pos.x, k.pos.y + 1.4, k.pos.z], { fov: 36 }); g.cine.track = () => V(k.pos.x, k.pos.y + 1.4, k.pos.z + 0.3);
    const cry = g.say('D09.Open.Arjuna.Hold').catch(() => { }); for (let n = 1; n <= 10; n++) { g.ui.setObjective(`${t('D09.Open.Obj.Hold')} · ${n}`, ''); g.sound.tone(196 + n * 6, 0.12, { gain: 0.05 }); for (let tt = 0; tt < 0.62; tt += await g.frame()) behind(); }
    await cry; k.walkTo = null; k.speed = 0; behind(); g.sound.bell(0, 880); g.player.setPose('stand'); g.player.reach = null; g.player.grip = null; g.player.lookYaw = 0;
    { const p = g.player; p.pos.set(k.pos.x + 0.5, k.pos.y, k.pos.z + 1.5); p.group.position.copy(p.pos); } k.face(g.player.pos.x, g.player.pos.z); g.player.face(k.pos.x, k.pos.z); await g.wait(0.4);
    g.twoShot(g.player, k, { dist: 3.2 }); await g.sayAll(['D09.Open.Arjuna.05', 'D09.Open.Krishna.04', 'D09.Open.Arjuna.06', 'D09.Open.Krishna.05']); g.endShot();
    d.whip.visible = false; k.grip = null; { const p = bh.pos; g.shot([p.x + 2.4, p.y + 0.9, p.z + 5.2], [p.x, p.y + 1.3, p.z], { fov: 30 }); } await g.say('D09.Open.Bhishma.02'); g.endShot();
    await g.ui.fade(1, 1.6); g.control = true; core.complete('arrived');
  },
  async 'D09.Turn'(g) {
    const d = night(g), bh = d.bhishma; g.camDist = 5.2; await g.ui.fade(0, 2); g.control = false;
    g.shot([PATH_A[0] + 0.5, ground(...PATH_A) + 1.5, PATH_A[1] - 5.5], [PATH_A[0] + 0.6, ground(...PATH_A) + 1.25, PATH_A[1]], { fov: 44 }); await g.sayAll(['D09.Turn.Yudhishthira.01', 'D09.Turn.Bhima.01', 'D09.Turn.Krishna.01', 'D09.Turn.Bhima.02', 'D09.Turn.Yudhishthira.02']); g.endShot();
    g.control = true; g.objective('D09.Turn.Obj', 'D09.Turn.Fallback'); let said = 0; const mid = (async () => { await g.until(() => g.player.pos.z < PATH_A[1] - 12 || said < 0); if (said < 0) return; said = 1; await g.say('D09.Turn.Arjuna.01').catch(() => { }); await g.say('D09.Turn.Krishna.02').catch(() => { }); })();
    await abreast(g, d, LAMP[1] + 4.6, -1, () => g.say('D09.Turn.Bhima.03').catch(() => { })); if (!said) said = -1; await g.until(() => !g.speaker);
    g.control = false; for (const [h] of d.line) h.face(bh.pos.x, bh.pos.z); g.player.face(bh.pos.x, bh.pos.z);
    g.shot([LAMP[0] + 3.2, ground(...LAMP) + 1.1, LAMP[1] + 2.6], [LAMP[0], ground(...LAMP) + 0.95, LAMP[1] - 1], { fov: 34 }); await g.sayAll(['D09.Turn.Bhishma.01', 'D09.Turn.Bhishma.02']);
    g.shot([LAMP[0] - 0.6, ground(...LAMP) + 1.2, LAMP[1] - 0.2], [g.player.pos.x - 0.4, g.player.pos.y + 1.35, g.player.pos.z], { fov: 44 }); g.objective('D09.Turn.Obj.Ask');
    const pick = await g.choose('Nobody has walked in front', [{ id: 'asked_himself', text: t('D09.Turn.Choice.Self'), note: t('D09.Turn.Choice.Self.Sub') }, { id: 'let_yudhishthira_ask', text: t('D09.Turn.Choice.Yudhi'), note: t('D09.Turn.Choice.Yudhi.Sub') }]); g.control = false;
    const asker = pick === 'asked_himself' ? g.player : d.line[0][0], tz = LAMP[1] + 2.8;
    if (asker === g.player) { const p = g.player; p.setPose('walk'); while (p.pos.z > tz) { const dt = await g.frame(); p.pos.z -= 1.1 * dt; p.pos.y = ground(p.pos.x, p.pos.z); p.group.position.copy(p.pos); } p.setPose('stand'); }
    else { asker.walkTo = { x: asker.pos.x, z: tz, speed: 1.1 }; await g.until(() => !asker.walkTo); asker.face(bh.pos.x, bh.pos.z); }
    await g.say(pick === 'asked_himself' ? 'D09.Turn.Arjuna.Ask' : 'D09.Turn.Yudhishthira.Ask');
    g.shot([LAMP[0] + 2.4, ground(...LAMP) + 1.0, LAMP[1] + 1.8], [LAMP[0], ground(...LAMP) + 0.95, LAMP[1] - 1], { fov: 30 }); await g.say(pick === 'asked_himself' ? 'D09.Turn.Bhishma.Arjuna' : 'D09.Turn.Bhishma.Yudhi'); g.endShot(); g.control = true; core.complete(pick);
  },
  async 'D09.Close'(g) {
    const self = (core.state().values || {})['D09.Asked'] === 'asked_himself'; const d = night(g, true), bh = d.bhishma; g.camDist = 5.2; g.control = false;
    for (const [h] of d.line) h.face(bh.pos.x, bh.pos.z); g.player.face(bh.pos.x, bh.pos.z); g.player.yaw = g.player.group.rotation.y;
    g.shot([LAMP[0] + 2.4, ground(...LAMP) + 1.0, LAMP[1] + 1.8], [LAMP[0], ground(...LAMP) + 0.95, LAMP[1] - 1], { fov: 30 }); await g.ui.fade(0, 1.2); bh.setPose('sit'); await g.sayAll(['D09.Close.Bhishma.01', 'D09.Close.Bhishma.02']);
    g.shot([LAMP[0] - 0.6, ground(...LAMP) + 1.2, LAMP[1] - 0.2], [g.player.pos.x - 0.4, g.player.pos.y + 1.35, g.player.pos.z], { fov: 44 }); await g.say('D09.Close.Arjuna.01');
    g.shot([LAMP[0] + 2.4, ground(...LAMP) + 1.0, LAMP[1] + 1.8], [LAMP[0], ground(...LAMP) + 0.95, LAMP[1] - 1], { fov: 30 }); await g.say('D09.Close.Bhishma.03');
    g.shot([LAMP[0] + 3.4, ground(...LAMP) + 1.3, LAMP[1] + 0.6], [g.player.pos.x, g.player.pos.y + 1.3, g.player.pos.z], { fov: 40 }); await g.sayAll(self ? ['D09.Close.Arjuna.Asked', 'D09.Close.Bhishma.Asked'] : ['D09.Close.Arjuna.Silent', 'D09.Close.Bhishma.Silent']);
    await g.sayAll(['D09.Close.Yudhishthira.01', 'D09.Close.Bhima.01', 'D09.Close.Krishna.01']); g.endShot();
    g.camYaw = 0; g.snapCam = true; g.control = true; g.objective('D09.Close.Obj', 'D09.Close.Fallback'); await abreast(g, d, LAMP[1] + 26, 1, null);
    g.control = false; g.shot([LAMP[0] - 5, ground(...LAMP) + 2.2, LAMP[1] - 3], [LAMP[0], ground(...LAMP) + 1.0, LAMP[1] + 6], { fov: 40 }); await g.wait(2.6); g.endShot(); await g.ui.fade(1, 1.8); g.control = true; core.complete('ended');
  }
};

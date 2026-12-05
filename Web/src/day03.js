// Day 3 staging: "When the Driver Steps Down". Every result is written by the C++ campaign core; this file only stages and listens.
// The chapter's rule: the call to Krishna, answered every time for three days, goes unanswered, because he has left the driving seat.
import * as THREE from 'three';
import { V, P, ground, Intent, core, t } from './game.js';
const _h = new THREE.Vector3(), _h2 = new THREE.Vector3();
import { standard } from './actors.js';

const HINTS = { shaft: 'The palm dips before he looses', low: 'A low shaft: he drops his left shoulder', draw: 'Loose as the string comes to your ear' };
const LEFT = [-70, 44], STAND = [-5, -4], CAR = [0, -42], SILENT = 'Companion.Reason.NoOneAnswers';
function field(g, sky = 'battle') { g.world.setSky(sky, g.fresh ? 0 : 6); g.world.dustAmount = 0.9; g.sound.mood({ wind: 0.1, crowd: 0.16, drone: 0 }); g.krishnaPose = null; g.krishnaYawOff = 0; }
// Bhishma's car is brought forward of its line for the day, with its palm standard, an escort and two elephants; all of it is put back by resetStage
function stage(g) {
  if (g.d3) return g.d3; const K = g.world.kuruCars.bhishma, S = g.world.standards.bhishma, home = [K.pos.clone(), S.position.clone()], d = g.d3 = { K, S, men: [], extra: [] };
  K.pos.set(CAR[0], ground(...CAR), CAR[1]); S.position.set(CAR[0] + 1.6, ground(CAR[0] + 1.6, CAR[1] - 1), CAR[1] - 1); K.group.updateMatrixWorld(true);
  const p = K.seat('rider'), bh = d.bhishma = g.spawn('bhishma', p.x, p.z, { face: [p.x, 300], pose: 'spear' }); bh.ground = null; bh.pos.y = p.y;
  for (let i = 0; i < 8; i++) { const x = CAR[0] + (i < 4 ? -5 - i * 2.4 : 5 + (i - 4) * 2.4), z = CAR[1] + 4 + (i % 2) * 1.8, h = g.spawn('kuru' + i, x, z, { face: [x, 300], role: 'rival' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.setPose('spear'); d.men.push(h); }
  d.els = [[-10, -35], [11, -38]].map(([x, z], i) => g.elephant(x, z, { face: [x * 0.4, 60], scale: 1.05, rider: 'kalinga' + (7 + i) }));
  // the left company: Kanu under Hari's standard if it was left with him yesterday, under a waistcloth on a spear if it went home to Ila
  const stayed = core.state().values?.['D02.Banner'] === 'left_with_company', f = stayed ? standard('horse_mend', '#c9a23a', '#3a2412', 6.5, 2.4) : standard('plain', '#d8b23a', '#d8b23a', 3.4, 1.0);
  f.position.set(LEFT[0] + 0.35, ground(...LEFT), LEFT[1] + 0.2); f.rotation.y = 0.4; g.scene.add(f); g.world.flags.push(f); d.extra.push(f); d.stayed = stayed;
  d.kanu = g.spawn('kanu', LEFT[0], LEFT[1], { face: [LEFT[0] + 20, LEFT[1] - 40], role: 'boy1' }); d.kanu.setPose('spear'); d.kanu.grip = { r: 1 };
  d.left = []; for (let i = 0; i < 6; i++) { const x = LEFT[0] + (i - 2.5) * 1.7, z = LEFT[1] + 2.4 + (i % 2) * 1.5, h = g.spawn('lef' + i, x, z, { face: [x + 20, z - 40], role: 'guard' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.setPose('spear'); d.left.push(h); }
  // the discus: a bright ring of edges, in Krishna's right hand only while he is off the car
  { const ring = new THREE.Mesh(new THREE.TorusGeometry(0.2, 0.022, 8, 40), new THREE.MeshStandardMaterial({ color: 0xffd98a, emissive: 0xffb040, emissiveIntensity: 2.2, metalness: 1, roughness: 0.2 })), teeth = new THREE.Mesh(new THREE.RingGeometry(0.2, 0.26, 40, 1), new THREE.MeshStandardMaterial({ color: 0xfff0c0, emissive: 0xffc860, emissiveIntensity: 1.4, side: THREE.DoubleSide, transparent: true, opacity: 0.85 }));
    const tp = teeth.geometry.attributes.position; for (let i = 0; i < tp.count; i++) { const r = Math.hypot(tp.getX(i), tp.getY(i)); if (r > 0.23 && i % 2) { tp.setX(i, tp.getX(i) * 0.86); tp.setY(i, tp.getY(i) * 0.86); } }
    const hub = new THREE.Mesh(new THREE.TorusGeometry(0.07, 0.012, 6, 20), ring.material); ring.add(teeth, hub); const lamp = new THREE.PointLight(0xffc060, 6, 7, 2); ring.add(lamp);
    const hand = g.krishna.rig.byName.hand_r.o; hand.add(ring); ring.position.set(0, 0.2 / g.krishna.scale, 0); ring.scale.setScalar(1 / g.krishna.scale); ring.visible = false; d.discus = ring; d.spin = () => { ring.rotation.z += 0.5; }; }
  (g.dayProps ||= []).push(() => { K.pos.copy(home[0]); S.position.copy(home[1]); d.discus.removeFromParent(); for (const f of d.extra) { g.scene.remove(f); const i = g.world.flags.indexOf(f); if (i >= 0) g.world.flags.splice(i, 1); } g.krishnaDrives = true; g.krishna.ground = null; g.camDist = 4.4; core.askSilent(''); g.d3 = null; });
  return d;
}
// wait for the player to make the call themselves
async function call(g, text) { try { for (;;) { await g.frame(); g.ui.setPrompt('call', text); if (g.input.consume('call')) return; } } finally { g.ui.setPrompt(); } }
// a shaft in the air for a moment
function shaft(g, a, b) { const d = b.clone().sub(a), L = d.length(), m = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, Math.min(L, 9), 4), new THREE.MeshBasicMaterial({ color: 0xf4e6c0 })); m.position.copy(a).addScaledVector(d, 0.6); m.quaternion.setFromUnitVectors(V(0, 1, 0), d.normalize()); g.scene.add(m); setTimeout(() => g.scene.remove(m), 140); }
const chest = h => h.pos.clone().setY(h.pos.y + 1.4);
// Krishna on the ground, off the driving seat
function afoot(g, x, z, face) { const k = g.krishna; g.krishnaDrives = false; k.ground = ground; k.pos.set(x, ground(x, z), z); k.face(...face); k.grip = { r: 1 }; k.gripFwd = false; k.lookYaw = 0; k.walkTo = null; return k; }
const wheelSide = g => { const c = g.chariot; return [c.pos.x + Math.cos(c.yaw) * 1.7 - Math.sin(c.yaw) * 1.5, c.pos.z - Math.sin(c.yaw) * 1.7 - Math.cos(c.yaw) * 1.5]; };

export const beats = {
  async 'D03.Open'(g) {
    g.world.setSky('dawn', g.fresh ? 0 : 3); g.world.dustAmount = 0.4; g.sound.mood({ wind: 0.08, crowd: 0.035, drone: 0.08 }); g.populateCamp();
    const ila = g.spawn('ila', P.ila[0], P.ila[1], { face: [P.ila[0] + 0.3, P.ila[1] - 2], pose: 'work' });
    if (g.fresh) { g.placePlayer(...P.start); g.placeChariot(P.chariot[0], P.chariot[1], Math.PI); }
    g.objective('D03.Open.Obj', 'D03.Open.Fallback'); let done = null; g.marker.position.set(P.ila[0] - 0.4, ground(...P.ila), P.ila[1] + 1.3); g.marker.visible = true; g.navTarget = V(P.ila[0] - 0.4, 0, P.ila[1] + 1.3);
    try { while (!done) { await g.frame(); const p = g.player.pos, d = Math.hypot(p.x - P.ila[0] + 0.4, p.z - P.ila[1] - 1.3);
      if (d < 2.2) { g.ui.setPrompt('interact', 'Speak to Ila'); if (g.input.consume('interact')) done = 'heard_ila'; } else g.ui.setPrompt();
      if (Math.hypot(p.x - P.chariot[0], p.z - P.chariot[1]) < 5) done = 'walked_past'; } } finally { g.marker.visible = false; g.navTarget = null; g.ui.setPrompt(); }
    if (done === 'heard_ila') {
      ila.face(g.player.pos.x, g.player.pos.z); g.player.face(ila.pos.x, ila.pos.z); g.control = false; ila.setPose('stand'); await g.wait(0.5); g.twoShot(g.player, ila, { dist: 3.0, stand: [P.ila[0] - 0.4, P.ila[1] + 1.3], toward: V(0.75, 0, 0.45) });
      const v = core.state().values || {}; await g.say({ named: 'D03.Open.Ila.Named', cloth: 'D03.Open.Ila.Cloth' }[v['D02.RollAnswer']] || 'D03.Open.Ila.Silent'); await g.say(v['D02.Banner'] === 'left_with_company' ? 'D03.Open.Ila.Stayed' : 'D03.Open.Ila.Home');
      await g.sayAll(['D03.Open.Ila.01', 'D03.Open.Arjuna.01', 'D03.Open.Ila.02', 'D03.Open.Ila.03']);
      g.endShot(); g.control = true; ila.setPose('work'); ila.face(P.ila[0] + 0.3, P.ila[1] - 2);
      g.say('D03.Open.Krishna.01').catch(() => { }); await g.reach(...wheelSide(g), { radius: 1.8, prompt: 'Step up behind the wheel' }); await g.until(() => !g.speaker);
    }
    g.sound.step(0.12); g.mount(); core.complete(done);
  },
  async 'D03.Palm'(g) {
    field(g); const d = stage(g); if (g.fresh) { g.placeChariot(P.chariot[0], P.chariot[1], Math.PI); g.mount(); }
    g.camYaw = g.chariot.yaw; g.camPitch = 0.1;   // the ride begins from behind the riders: left where the walk to the wheel had it, the camera faced them from in front and cut them off at the frame's edge
    g.objective('D03.Palm.Obj'); g.say('D03.Palm.Krishna.01').catch(() => { });
    g.camFollow = true; await g.driveTo([[2, 182], P.gate, [-30, 140], [-58, 122]], { speed: 9 }); g.camFollow = false; await g.until(() => !g.speaker); await g.say('D03.Palm.Krishna.02');
    // the habit the day is going to break: you call, he answers
    g.camYaw = Math.atan2(LEFT[0] - g.chariot.pos.x, LEFT[1] - g.chariot.pos.z); await call(g, 'Ask Krishna to come alongside the left');
    { const label = 'Alongside the left', req = await g.request(Intent.ComeAlongside, 'kanu', label); g.say('D03.Palm.Krishna.Along').catch(() => { }); await g.driveTo([[LEFT[0] + 9, LEFT[1] + 30], [LEFT[0] + 7, LEFT[1] + 8]], { speed: 9, req, label }); }
    g.sound.conch(0, 392, 0.35); g.sound.conch(0.5, 392, 0.35); g.sound.conch(1.3, 330, 1.3); d.kanu.face(g.chariot.pos.x, g.chariot.pos.z); await g.until(() => !g.speaker); await g.say(d.stayed ? 'D03.Palm.Kanu.Stayed' : 'D03.Palm.Kanu.Home');
    g.camYaw = Math.atan2(CAR[0] - g.chariot.pos.x, CAR[1] - g.chariot.pos.z); g.camPitch = 0.04; await g.sayAll(['D03.Palm.Arjuna.01', 'D03.Palm.Krishna.03']);
    await call(g, 'Ask Krishna to hold before the palm');
    { const label = 'Hold before the palm', req = await g.request(Intent.HoldHere, 'bhishma', label); g.say('D03.Palm.Krishna.Hold').catch(() => { }); await g.driveTo([[-44, 34], [-14, 20], [STAND[0], 8], STAND], { speed: 9, req, label }); }
    g.objective('D03.Palm.Obj.Stand'); await g.until(() => !g.speaker); await g.say('D03.Palm.Krishna.04'); d.bhishma.setPose('bow'); for (let i = 0; i < 8; i++) g.sound.drum(i * 0.6);
    const beat = (b, k) => {
      if (k === 'cue') { g.sound.drum(0); d.bhishma.setPose('windup'); }
      else if (k === 'window') { d.bhishma.setPose('bow'); g.sound.twang(); shaft(g, chest(d.bhishma), g.chariot.pos.clone().setY(g.chariot.pos.y + 1.0)); g.chariot.jolt = 0.6; g.shake = 0.3; g.sound.thud(); }
      else { g.sound.twang(); shaft(g, chest(g.player), chest(d.bhishma).setY(d.bhishma.pos.y + 4.5)); const m = d.left[b]; if (m) { m.setPose('stand'); m.walkTo = { x: m.pos.x + 14, z: m.pos.z + 60, speed: 3.2 }; } } };
    const r = await g.exchange([{ cue: 'shaft', answer: 'brace', anticipationMs: 1400 }, { cue: 'low', answer: 'evade', anticipationMs: 1100 }, { cue: 'shaft', answer: 'brace', anticipationMs: 1000 }, { cue: 'low', answer: 'evade', partial: 'brace', anticipationMs: 900 }, { cue: 'shaft', answer: 'brace', partial: 'evade', anticipationMs: 800 }], { hints: HINTS, onBeat: beat, allowSkip: true });
    const clean = !r.skipped && r.staggers === 0; d.bhishma.setPose('bow'); await g.sayAll([clean ? 'D03.Palm.Krishna.Clean' : 'D03.Palm.Krishna.Rough', 'D03.Palm.Arjuna.02', 'D03.Palm.Krishna.05']); core.complete(clean ? 'held_clean' : 'held_struggling');
  },
  async 'D03.Down'(g) {
    field(g); const d = stage(g), c = g.chariot; if (g.fresh) { g.placeChariot(STAND[0], STAND[1], Math.PI); g.mount(); for (const m of d.left.slice(0, 4)) m.pos.z += 60; }
    d.bhishma.setPose('bow'); g.objective('D03.Down.Obj', 'D03.Down.Fallback'); core.askSilent(SILENT);
    // Arjuna is looking at his left when Krishna gets down; the player finds out by calling
    g.camYaw = Math.atan2(LEFT[0] - c.pos.x, LEFT[1] - c.pos.z); g.camPitch = 0.08; g.snapCam = true;
    const k = afoot(g, STAND[0] + 1.6, STAND[1] - 16, CAR); k.setPose('discus'); d.discus.visible = true; let spinning = true; (async () => { try { while (spinning) { await g.frame(); d.spin(); } } catch { } })();
    await g.say('D03.Down.Arjuna.01'); await call(g, 'Ask Krishna to take you around');
    g.sound.mood({ wind: 0.05, crowd: 0.03, drone: 0.1 }, 0.8); { const r = await g.request(Intent.TakeUsAround, 'left', 'Take us around'); g.showAsk('Take us around', r.state, t(r.reason || SILENT)); }
    await g.wait(1.6); await g.say('D03.Down.Arjuna.02'); await call(g, 'Call Krishna'); { const r = await g.request(Intent.TakeUsAround, 'left', 'Krishna'); g.showAsk('Krishna', r.state, t(r.reason || SILENT)); } await g.wait(1.2);
    // the driver's place, empty
    { c.group.updateMatrixWorld(true); const s = c.seat('driver'); g.shot([s.x + 1.5, s.y + 1.5, s.z + 2.3], [s.x - 0.1, s.y + 0.75, s.z - 0.6], { fov: 34 }); g.cine.drift = V(-0.04, 0, -0.03); } await g.say('D03.Down.Arjuna.03');
    // and where he has gone: small, on foot, under the palm and the elephants
    k.walkTo = { x: CAR[0] + 0.6, z: CAR[1] + 10, speed: 0.85 };
    { const y = ground(k.pos.x, k.pos.z); g.shot([k.pos.x + 1.6, y + 0.5, k.pos.z + 6.5], [k.pos.x - 0.6, y + 2.6, k.pos.z - 8], { fov: 40 }); g.cine.track = () => V(k.pos.x - 0.6, k.pos.y + 2.6, k.pos.z - 8); } g.sound.bell(0, 660); await g.say('D03.Down.Arjuna.04', { hold: 0.6 }); g.endShot();
    try { for (;;) { await g.frame(); g.ui.setPrompt('interact', 'Step down from the car'); if (g.input.consume('interact')) break; } } finally { g.ui.setPrompt(); }
    g.sound.step(0.14); g.dismount(1); g.player.setPose('stand'); g.bow.visible = false; g.control = true; g.camDist = 7.5; g.camYaw = Math.PI; g.camPitch = 0.16; g.objective('D03.Down.Obj.Run', 'D03.Down.Fallback.Run');
    // the ground between: the elephants cross it, and Bhishma has put his bow down
    d.els[0].walkTo = { x: 26, z: -30, speed: 2.4 }; d.els[1].walkTo = { x: -24, z: -38, speed: 2.2 }; g.sound.trumpet(0.14); d.bhishma.setPose('glove'); g.say('D03.Down.Bhishma.01').catch(() => { });
    g.marker.visible = true; try { for (;;) { await g.frame(); g.navTarget = V(k.pos.x, 0, k.pos.z + 1.2); g.marker.position.set(k.pos.x, k.pos.y, k.pos.z + 1.2); const p = g.player.pos;
      for (const e of d.els) if (Math.hypot(e.pos.x - p.x, e.pos.z - p.z) < 9) g.shake = Math.max(g.shake, 0.16);
      if (Math.hypot(k.pos.x - p.x, k.pos.z - p.z) < 2.4) break; } } finally { g.marker.visible = false; g.navTarget = null; }
    await g.until(() => !g.speaker); g.control = false; g.camDist = 4.4; k.walkTo = { x: k.pos.x, z: k.pos.z - 14, speed: 0.75 };
    const behind = (gap = 0.47) => { const p = g.player; p.pos.set(k.pos.x + 0.12, k.pos.y, k.pos.z + gap); p.face(k.pos.x, k.pos.z - 4); p.group.position.copy(p.pos); };
    { const y = k.pos.y; g.shot([k.pos.x - 3.4, y + 1.2, k.pos.z - 4.6], [k.pos.x, y + 1.5, k.pos.z], { fov: 36 }); g.cine.track = () => V(k.pos.x, k.pos.y + 1.5, k.pos.z + 0.3); }
    const pick = await g.choose('He does not turn round', [{ id: 'spoke_first', text: t('D03.Down.Choice.Spoke'), note: t('D03.Down.Choice.Spoke.Note') }, { id: 'held_him_first', text: t('D03.Down.Choice.Held'), note: t('D03.Down.Choice.Held.Note') }]); g.control = false;
    const grip = (sx, h) => () => k.at(sx * 0.13, h, 0.15, sx > 0 ? _h : _h2);
    const hold = async secs => { g.player.setPose('restrain'); g.player.grip = { l: 0.7, r: 0.7 }; g.player.reach = { l: grip(1, 1.22), r: grip(-1, 1.10) }; g.player.lookYaw = 0.5; for (let tt = 0; tt < secs; tt += await g.frame()) behind(); };
    if (pick === 'spoke_first') { let talking = true; const line = g.say('D03.Down.Arjuna.Spoke').finally(() => { talking = false; }); g.player.setPose('point'); while (talking) { await g.frame(); behind(1.5); g.player.speed = 0.75; } await line; g.player.speed = 0; await hold(1.8); k.walkTo = null; k.speed = 0; behind(); await g.say('D03.Down.Krishna.Spoke'); }
    else { g.sound.thud(); g.shake = 0.25; await hold(3.4); k.walkTo = null; k.speed = 0; behind(); await g.say('D03.Down.Arjuna.Held'); }
    // the tenth step: the wheel is gone from his hand
    spinning = false; d.discus.visible = false; k.setPose('stand'); k.grip = null; g.sound.bell(0, 880); g.player.setPose('stand'); g.player.reach = null; g.player.grip = null; g.player.lookYaw = 0; { const p = g.player; p.pos.set(k.pos.x + 0.5, k.pos.y, k.pos.z + 1.5); p.group.position.copy(p.pos); } k.face(g.player.pos.x, g.player.pos.z); g.player.face(k.pos.x, k.pos.z); await g.wait(0.5);
    g.twoShot(g.player, k, { dist: 3.2, toward: V(-1, 0, 0) }); await g.sayAll(['D03.Down.Krishna.Stop', 'D03.Down.Krishna.Promise', 'D03.Down.Arjuna.Promise', 'D03.Down.Krishna.Back']); g.endShot(); g.control = true; core.complete(pick);
  },
  async 'D03.Return'(g) {
    field(g); const d = stage(g), c = g.chariot; core.askSilent(SILENT); d.bhishma.setPose('glove');
    if (g.fresh) { g.placeChariot(STAND[0], STAND[1], Math.PI); g.placePlayer(1.1, -30, 0); g.player.setPose('stand'); g.bow.visible = false; afoot(g, 0.6, -31.5, [c.pos.x, c.pos.z]).setPose('stand'); for (const m of d.left.slice(0, 4)) m.pos.z += 60; }
    const k = g.krishna; k.grip = null; d.discus.visible = false; g.objective('D03.Return.Obj', 'D03.Return.Fallback'); g.sound.mood({ wind: 0.1, crowd: 0.06, drone: 0.08 }, 2);
    // he walks only while you are level with him
    const [wx, wz] = wheelSide(g), goal = [c.pos.x + 1.4, c.pos.z + 3.4]; g.marker.position.set(wx, ground(wx, wz), wz); g.marker.visible = true; g.navTarget = V(wx, 0, wz);
    try { for (;;) { await g.frame(); const p = g.player.pos, left = Math.hypot(goal[0] - k.pos.x, goal[1] - k.pos.z), near = Math.hypot(p.x - k.pos.x, p.z - k.pos.z) < 4.2 || Math.hypot(goal[0] - p.x, goal[1] - p.z) < left + 1;
      if (left < 0.6) { k.walkTo = null; k.speed = 0; } else k.walkTo = near ? { x: goal[0], z: goal[1], speed: 1.5 } : null; if (!near) k.speed = 0;
      if (left < 0.6 && Math.hypot(p.x - wx, p.z - wz) < 2.2) { g.ui.setPrompt('interact', 'Step up behind the wheel'); if (g.input.consume('interact')) break; } else g.ui.setPrompt(); } } finally { g.marker.visible = false; g.navTarget = null; g.ui.setPrompt(); }
    g.sound.step(0.12); k.ground = null; g.krishnaDrives = true; g.mount(); g.bow.visible = true; core.askSilent(''); await g.wait(0.8);
    g.objective('D03.Return.Obj.Call'); await g.say('D03.Return.Krishna.01'); await call(g, 'Ask Krishna to take you around');
    { const label = 'Take us around', req = await g.request(Intent.TakeUsAround, 'bhishma', label); g.say('D03.Return.Krishna.02').catch(() => { }); g.sound.mood({ wind: 0.1, crowd: 0.2, drone: 0 }, 1.5); await g.driveTo([[-16, -12], [-26, -20], [-25, -29]], { speed: 10, req, label }); }
    g.objective('D03.Return.Obj.Loose'); g.camYaw = Math.atan2(CAR[0] - c.pos.x, CAR[1] - c.pos.z); g.world.setSky('dusk', 14); for (let i = 0; i < 8; i++) g.sound.drum(i * 0.45);
    const beat = (b, kd) => { if (kd === 'cue') { g.player.setPose('bow'); g.sound.drum(0); } else if (kd === 'window') { } else { g.sound.twang(); const m = d.men[b * 2] || d.men[0], n = d.men[b * 2 + 1]; shaft(g, chest(g.player), chest(m)); if (kd !== 'missed') for (const h of [m, n]) if (h) { h.setPose('stand'); h.walkTo = { x: h.pos.x + (h.pos.x < 0 ? -10 : 10), z: h.pos.z - 60, speed: 4 }; } if (b === 2) for (const e of d.els) e.walkTo = { x: e.pos.x * 1.6, z: -130, speed: 3.6 }; } };
    await g.exchange([{ cue: 'draw', answer: 'act', anticipationMs: 1200 }, { cue: 'draw', answer: 'act', anticipationMs: 1000 }, { cue: 'draw', answer: 'act', anticipationMs: 900 }, { cue: 'draw', answer: 'act', anticipationMs: 800 }], { hints: HINTS, onBeat: beat, allowSkip: false });
    for (const h of d.men) if (!h.walkTo) { h.setPose('stand'); h.walkTo = { x: h.pos.x + (h.pos.x < 0 ? -10 : 10), z: h.pos.z - 60, speed: 3.4 }; } g.sound.conch(0, 262, 1.6); g.sound.mood({ wind: 0.12, crowd: 0.05, drone: 0.1 }, 3);
    await g.sayAll(['D03.Return.Krishna.03', 'D03.Return.Arjuna.01', 'D03.Return.Krishna.04']); await g.ui.fade(1, 1.2); core.complete('fought');
  },
  async 'D03.Close'(g) {
    g.resetStage(); g.world.setSky('dusk', 0); g.world.dustAmount = 0.3; g.sound.mood({ wind: 0.08, crowd: 0.03, drone: 0.14 }); g.populateCamp(); g.placeChariot(P.chariot[0], P.chariot[1], 0); g.placePlayer(P.chariot[0] - 3, P.chariot[1] + 6, 0); g.fresh = false;
    const ila = g.spawn('ila', P.ila[0], P.ila[1], { face: [P.ila[0] + 0.3, P.ila[1] - 2], pose: 'work' });
    await g.ui.fade(0, 1.6); g.objective('D03.Close.Obj'); await g.reach(P.ila[0] - 0.4, P.ila[1] + 1.3, { prompt: 'Speak to Ila' });
    g.control = false; ila.setPose('stand'); ila.face(g.player.pos.x, g.player.pos.z); g.player.face(ila.pos.x, ila.pos.z); await g.wait(0.5); g.twoShot(g.player, ila, { dist: 3.0, stand: [P.ila[0] - 0.4, P.ila[1] + 1.3], toward: V(0.75, 0, 0.45) });
    await g.sayAll(['D03.Close.Ila.01', 'D03.Close.Ila.02']);
    const pick = await g.choose('', [{ id: 'told_both', text: t('D03.Close.Choice.Both') }, { id: 'told_own', text: t('D03.Close.Choice.Own') }, { id: 'silent', text: t('D03.Close.Choice.Silent') }]);
    await g.say({ told_both: 'D03.Close.Ila.Both', told_own: 'D03.Close.Ila.Own' }[pick] || 'D03.Close.Ila.Silent'); g.sound.bell(0, 1560); await g.say('D03.Close.Ila.03'); g.endShot(); await g.ui.fade(1, 1.4); core.complete(pick);
  },
};

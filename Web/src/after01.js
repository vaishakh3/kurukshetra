// Aftermath 1 staging: "Who Is Left to Tell It". The night raid is not shown. Ila, who slept at the rope line with the
// roll, walks the burnt camp at dawn with the one man who got out and enters the dead by testimony and by objects.
// One line has no witness. At the water Kunti names Karna. Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';
import { press, prop, eye, to, face2, lake, SHORE, LEVEL } from './day18.js';

const ROPE = [9, 263.4], T1 = [13, 284], HELM = [3, 276], T2 = [-13, 266], LINES = [-19, 251];
const M = (c, r = 0.9, m = 0) => new THREE.MeshStandardMaterial({ color: c, roughness: r, metalness: m });
function setup(g, sky, dust = 0.2) { g.resetStage(); const d = g.a01 = { on: true }; g.world.setSky(sky, 0); g.world.noRanks = true; g.world.dustAmount = dust; g.krishnaDrives = false; g.placeChariot(160, 150, Math.PI);
  (g.dayProps ||= []).push(() => { d.on = false; g.a01 = null; g.krishnaDrives = true; g.world.noRanks = false; g.camDist = 4.4; }); return d; }
// what is left of a tent: a charred lean of poles, a black ring on the ground and a low fire
function burnt(g, x, z, s = 1, lit = true) {
  const y = ground(x, z), grp = prop(g, new THREE.Group()), char = M(0x14100c, 1); grp.position.set(x, y, z);
  const ring = new THREE.Mesh(new THREE.CircleGeometry(2.6 * s, 24).rotateX(-Math.PI / 2), M(0x0f0c0a, 1)); ring.position.y = 0.03; grp.add(ring);
  for (let i = 0; i < 5; i++) { const p = new THREE.Mesh(new THREE.CylinderGeometry(0.04, 0.06, (1.6 + (i % 3) * 0.6) * s, 6), char); p.position.set(Math.sin(i * 1.9) * 0.9 * s, 0.7 * s, Math.cos(i * 1.9) * 0.9 * s); p.rotation.set(0.5 + (i % 2) * 0.5, i * 1.3, 0.3); p.castShadow = true; grp.add(p); }
  const rag = new THREE.Mesh(new THREE.PlaneGeometry(1.8 * s, 1.1 * s, 4, 3), new THREE.MeshStandardMaterial({ color: 0x2a221a, roughness: 1, side: THREE.DoubleSide })); rag.position.set(0.3, 0.55 * s, -0.4); rag.rotation.set(-0.9, 0.6, 0.2); grp.add(rag);
  if (lit) { const f = g.world.fire(x + 0.8 * s, z + 0.5 * s, false); f.scale.setScalar(0.7); (g.dayProps ||= []).push(() => f.parent && f.parent.remove(f)); }
  return grp;
}
function helmet(g, x, z) { const y = ground(x, z), h = prop(g, new THREE.Mesh(new THREE.SphereGeometry(0.15, 20, 12, 0, 6.283, 0, 1.75), M(0xc9a23a, 0.32, 0.95))); h.position.set(x, y + 0.13, z); h.rotation.set(0.5, 0.4, 0.9); h.castShadow = true; const k = new THREE.Mesh(new THREE.ConeGeometry(0.03, 0.12, 8), h.material); k.position.y = 0.19; h.add(k); return h; }
function bows(g, x, z) { const y = ground(x, z), wood = M(0x6a4a2a, 0.7), str = M(0xd8c9a8, 0.9); for (let i = 0; i < 5; i++) { const b = prop(g, new THREE.Mesh(new THREE.TorusGeometry(0.42, 0.014, 6, 20, 2.3), wood)); b.position.set(x + (i - 2) * 0.36, y + 0.03, z + (i % 2) * 0.08); b.rotation.set(-Math.PI / 2, 0, -1.15 + 1.5708); b.castShadow = true; const s = new THREE.Mesh(new THREE.CylinderGeometry(0.003, 0.003, 0.76, 3), str); s.rotation.z = 1.15 + 1.5708 - 1.5708; s.position.set(Math.cos(1.15) * 0.17, Math.sin(1.15) * 0.38 - 0.2, 0); b.add(s); } }
function thread(g, x, z) { const y = ground(x, z), red = M(0xa01818, 0.8), brass = M(0xc9a040, 0.35, 0.9), grp = prop(g, new THREE.Group()); grp.position.set(x, y + 0.03, z); for (let i = 0; i < 9; i++) { const b = new THREE.Mesh(new THREE.ConeGeometry(0.035, 0.07, 8), brass); b.position.set(Math.sin(i * 0.8) * 0.14 + i * 0.07 - 0.3, 0.03, Math.cos(i * 1.7) * 0.1); b.rotation.z = 1.2 + i; grp.add(b); } const th = new THREE.Mesh(new THREE.CylinderGeometry(0.006, 0.006, 0.8, 3), red); th.rotation.z = Math.PI / 2; th.position.y = 0.01; grp.add(th);
  for (const dx of [-1.6, 1.6]) { const p = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.06, 1.3, 8), M(0x5a4530)); p.position.set(dx, 0.65, -0.9); p.castShadow = true; grp.add(p); } const rail = new THREE.Mesh(new THREE.CylinderGeometry(0.035, 0.035, 3.2, 6), M(0x5a4530)); rail.rotation.z = Math.PI / 2; rail.position.set(0, 1.1, -0.9); grp.add(rail); return grp; }
// the driver keeps a pace behind the keeper of the roll
function tail(g, d, h, back = 1.5) { (async () => { try { while (d.on && d.tail) { await g.frame(); const p = g.player.pos, dx = p.x - h.pos.x, dz = p.z - h.pos.z, L = Math.hypot(dx, dz); if (L > back + 0.5 && !h.walkTo) h.walkTo = { x: p.x - dx / L * back, z: p.z - dz / L * back, speed: Math.min(3.4, 1.4 + L * 0.4), done: () => { } }; else if (L <= back + 0.5 && !h.walkTo) h.face(p.x, p.z); } } catch (e) { } })(); }
const near = (g, h, x, z) => { h.walkTo = null; h.pos.set(x, ground(x, z), z); };

export const beats = {
  async 'A01.Open'(g) {
    const d = setup(g, 'dawn', 0.45); g.sound.mood({ wind: 0.22, crowd: 0, drone: 0.16 });
    for (const [x, z, s] of [[T1[0], T1[1], 1.2], [T2[0], T2[1], 1], [-11, 280, 1], [22, 276, 1.1], [-24, 280, 0.9], [-10, 250, 1], [18, 228, 0.9]]) burnt(g, x, z, s);
    helmet(g, ...HELM); bows(g, T2[0] + 2.6, T2[1] + 1.6); thread(g, ...LINES);
    const ila = g.playAs('ila', ROPE[0], ROPE[1]); ila.group.visible = true; ila.setPose('stand'); ila.face(ROPE[0], ROPE[1] + 20); const dr = g.spawn('driver', ROPE[0] - 1.2, ROPE[1] + 2.6, { face: ROPE });
    const sub = k => g.ui.setObjective(t('A01.Open.Obj'), k ? t(k) : ''), walk = async (x, z, key, k) => { g.endShot(); g.control = true; sub(k); await g.reach(x, z, { radius: 2.0, prompt: t(key) }); g.control = false; g.ui.setPrompt(); near(g, dr, x - 1.3, z + 0.9); };
    const entered = async (ok = true) => { g.sound.bell?.(0, ok ? 1760 : 1180); g.ui.toast?.(t(ok ? 'A01.Open.Entered' : 'A01.Open.NotEntered'), 2600); await g.wait(1.2); };
    g.control = false; g.shot([ROPE[0] + 3.2, ila.pos.y + 1.7, ROPE[1] - 2.4], [ROPE[0] - 0.6, ila.pos.y + 1.3, ROPE[1] + 1.6], { fov: 36 }); await g.ui.fade(0, 2); await g.say('A01.Open.Ila.01');
    face2(ila, dr); to(g, ila, dr); await g.say('A01.Open.Driver.01'); await g.say('A01.Open.Driver.02'); to(g, dr, ila); await g.say('A01.Open.Ila.02');
    g.hintKey = 'A01.Open.Fallback'; g.camYaw = 0; g.snapCam = true; d.tail = true; tail(g, d, dr);
    // the commander's tent: a name, on testimony
    await walk(T1[0] - 2.4, T1[1] - 2.6, 'A01.Open.Hear', 'A01.Open.Sub.1'); ila.face(...T1); dr.face(...T1); g.shot([T1[0] - 6, ila.pos.y + 1.7, T1[1] - 5.4], [T1[0], ila.pos.y + 0.8, T1[1]], { fov: 40 }); await g.say('A01.Open.Driver.03'); face2(ila, dr); to(g, dr, ila); await press(g, 'A01.Open.Enter'); await entered(); await g.say('A01.Open.Ila.03');
    // the helmet in the lane: an object, then testimony
    await walk(HELM[0] + 1.0, HELM[1] + 1.2, 'A01.Open.Look', 'A01.Open.Sub.2'); ila.face(...HELM); g.shot([HELM[0] + 1.3, ground(...HELM) + 0.7, HELM[1] - 1.5], [HELM[0], ground(...HELM) + 0.12, HELM[1]], { fov: 30 }); await g.say('A01.Open.Ila.04'); to(g, ila, dr); await g.say('A01.Open.Driver.04'); await press(g, 'A01.Open.Enter'); await entered();
    // the boys' tent: objects alone
    await walk(T2[0] + 3.4, T2[1] + 3.2, 'A01.Open.Look', 'A01.Open.Sub.3'); ila.face(T2[0] + 2.6, T2[1] + 1.6); const by = ground(T2[0] + 2.6, T2[1] + 1.6); g.shot([T2[0] + 4.4, by + 1.0, T2[1] + 3.0], [T2[0] + 2.6, by + 0.05, T2[1] + 1.6], { fov: 34 }); g.cine.drift = V(-0.03, 0, 0); await g.wait(1.6); await g.say('A01.Open.Ila.05'); to(g, ila, dr); await g.say('A01.Open.Driver.05');
    to(g, dr, ila); for (let i = 0; i < 5; i++) { await press(g, 'A01.Open.Enter', 0.3); g.sound.bell?.(0, 1760 - i * 60); await g.wait(0.5); } await g.say('A01.Open.Ila.06');
    // the horse lines: an object and no witness
    await walk(LINES[0] + 1.2, LINES[1] + 1.4, 'A01.Open.Look', 'A01.Open.Sub.4'); d.tail = false; ila.face(...LINES); const ly = ground(...LINES); g.shot([LINES[0] + 1.6, ly + 0.9, LINES[1] + 2.4], [LINES[0], ly + 0.1, LINES[1]], { fov: 32 }); await g.say('A01.Open.Ila.07'); face2(ila, dr); to(g, ila, dr); await g.say('A01.Open.Driver.06');
    to(g, dr, ila, 24); await entered(false); await g.say('A01.Open.Ila.08'); await g.ui.fade(1, 1.6); g.endShot(); g.control = true; core.complete('arrived');
  },
  async 'A01.Turn'(g) {
    setup(g, 'morning', 0.3); g.sound.mood({ wind: 0.18, crowd: 0.05, drone: 0.12 }); for (const [x, z, s] of [[T1[0], T1[1], 1.2], [T2[0], T2[1], 1], [-11, 280, 1], [22, 276, 1.1]]) burnt(g, x, z, s, false);
    const ila = g.playAs('ila', ROPE[0] - 0.4, ROPE[1] - 1.2); ila.group.visible = true; ila.setPose('stand'); ila.face(ROPE[0], 180); const iy = ila.pos.y;
    // the women, far out on the field, walking among the fallen
    const women = []; for (let i = 0; i < 9; i++) { const x = -34 + i * 8 + (i % 3) * 2, z = 196 - (i % 4) * 9, w = g.spawn('aw' + i, x, z, { face: [x + 3, z - 20], role: i % 3 ? 'kunti' : 'manika' }); women.push(w); }
    g.control = false; g.shot([ROPE[0] + 2.4, iy + 1.8, ROPE[1] + 1.4], [ROPE[0] - 6, iy + 1.2, ROPE[1] - 30], { fov: 40 }); g.cine.drift = V(0, 0, -0.05); await g.ui.fade(0, 1.8); g.objective('A01.Turn.Obj', 'A01.Turn.Fallback'); await g.say('A01.Turn.Ila.01');
    const ar = g.spawn('arjuna', ROPE[0] - 9, ROPE[1] - 12, { face: [ila.pos.x, ila.pos.z] }); ar.group.visible = true; ar.setPose('stand'); await g.npcWalk(ar, ila.pos.x - 1.2, ila.pos.z - 1.9, 1.5); face2(ila, ar);
    to(g, ila, ar); await g.say('A01.Turn.Arjuna.01'); to(g, ar, ila); await g.say('A01.Turn.Ila.02'); to(g, ila, ar); await g.say('A01.Turn.Arjuna.02'); await g.say('A01.Turn.Arjuna.03');
    const can = core.beat().available.includes('closed_on_testimony'); to(g, ar, ila, 24); await g.say(can ? 'A01.Turn.Ila.Kept' : 'A01.Turn.Ila.NotKept');
    const opts = [...(can ? [{ id: 'closed_on_testimony', text: t('A01.Turn.Choice.Close'), note: t('A01.Turn.Choice.Close.Sub') }] : []), { id: 'left_open', text: t('A01.Turn.Choice.Open'), note: t('A01.Turn.Choice.Open.Sub') }];
    const pick = can ? await g.choose(t('A01.Turn.Choice'), opts) : 'left_open';
    if (pick === 'closed_on_testimony') { g.sound.bell?.(0, 1760); await g.say('A01.Turn.Closed.Ila.01'); to(g, ila, ar); await g.wait(0.8); to(g, ar, ila, 24); await g.say('A01.Turn.Closed.Ila.02'); }
    else { if (can) await g.say('A01.Turn.Open.Ila.01'); g.shot([ROPE[0] - 3, iy + 1.5, ROPE[1] + 2.6], [ROPE[0] + 2, iy + 1.3, ROPE[1]], { fov: 34 }); g.cine.drift = V(0.05, 0, 0); await g.say('A01.Turn.Open.Ila.02'); }
    to(g, ila, ar); await g.say('A01.Turn.Arjuna.04'); await g.ui.fade(1, 1.4); g.endShot(); g.control = true; core.complete(pick);
  },
  async 'A01.Close'(g) {
    setup(g, 'battle', 0.08); g.sound.mood({ wind: 0.24, crowd: 0.03, drone: 0.14 }); lake(g, [2, 3]); const closed = (core.state().values || {})['A01.OpenEntry'] === 'closed_on_testimony';
    const EX = SHORE[0] + 0.4, EZ = SHORE[1], gy = ground(EX, EZ), W = [SHORE[0] - 30, SHORE[1]];
    const a = g.playAs('arjuna', SHORE[0] + 15, SHORE[1] + 3); a.group.visible = true; a.setPose('stand'); if (g.bow) g.bow.visible = false;
    const at = (id, dx, dz, o = {}) => g.spawn(id, EX + dx, EZ + dz, { face: W, ...o }), y = at('yudhishthira', 0.3, -2.2), b = at('bhima', 0.9, -4.4), n = at('nakula', 0.8, 2.4), s = at('sahadeva', 1.3, 4.4), kr = at('krishna', 3.2, 1.4), ku = at('kunti', 3.4, -1.4), ila = at('ila', 6.2, 3.6);
    for (let i = 0; i < 7; i++) at('aw' + i, 6 + (i % 3) * 1.4, -9 - i * 1.7, { role: i % 2 ? 'kunti' : 'manika' });
    g.objective('A01.Close.Obj', 'A01.Close.Fallback'); g.camYaw = Math.PI / 2; g.snapCam = true; g.ui.fade(0, 1.8); await g.reach(EX, EZ, { radius: 1.6, auto: true }); g.control = false; g.ui.setPrompt(); a.face(...W);
    const front = (h, fov = 28) => g.shot([h.pos.x - 2.3, LEVEL + 1.5, h.pos.z + 0.9], eye(h).toArray(), { fov }), row = () => g.shot([EX - 3.4, LEVEL + 1.25, EZ + 3.4], [EX + 0.9, gy + 1.15, EZ - 1.6], { fov: 40 });
    const stream = prop(g, new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.02, 1, 8), new THREE.MeshStandardMaterial({ color: 0xcfe4ee, transparent: true, opacity: 0.7, roughness: 0.1 }))); stream.visible = false;
    const pour = async key => { row(); await press(g, key, 0.3); a.setPose('work'); g.sound.tone(520, 0.9, { type: 'sine', gain: 0.04, slide: 0.7 }); const by = ground(a.pos.x - 0.45, a.pos.z), h = a.pos.y + 0.95 - by; stream.scale.y = h; stream.position.set(a.pos.x - 0.45, by + h / 2, a.pos.z); stream.visible = true; await g.wait(1.3); stream.visible = false; a.setPose('stand'); };
    row(); await g.wait(1.2); front(y); await g.say('A01.Close.Yudh.01'); front(a); g.say('A01.Close.Arjuna.01'); await g.wait(1.5); for (let i = 0; i < 4; i++) await pour('A01.Close.Pour');
    ku.face(a.pos.x, a.pos.z); front(ku, 26); await g.say('A01.Close.Kunti.01'); y.face(ku.pos.x, ku.pos.z); front(y); await g.say('A01.Close.Yudh.02'); a.face(ku.pos.x, ku.pos.z); front(ku, 22); await g.say('A01.Close.Kunti.02');
    g.sound.mood({ wind: 0.3, crowd: 0, drone: 0.2 }); row(); await g.wait(2.4); front(a, 24); await g.say('A01.Close.Arjuna.02'); front(y, 24); await g.say('A01.Close.Yudh.03'); front(ku, 24); await g.say('A01.Close.Kunti.03');
    kr.face(a.pos.x, a.pos.z); a.face(kr.pos.x, kr.pos.z); front(kr, 26); await g.say('A01.Close.Krishna.01'); a.face(...W); await pour('A01.Close.PourKarna'); front(a, 22); await g.say('A01.Close.Arjuna.03');
    a.face(ila.pos.x, ila.pos.z); ila.face(a.pos.x, a.pos.z); to(g, a, ila); await g.say(closed ? 'A01.Close.Ila.Closed' : 'A01.Close.Ila.Open'); to(g, ila, a); await g.say('A01.Close.Arjuna.04'); to(g, a, ila, 24); await g.say('A01.Close.Ila.Last');
    g.shot([EX + 9, gy + 3.2, EZ + 9], [EX - 6, LEVEL, EZ - 2], { fov: 44 }); g.cine.drift = V(0.03, 0.04, 0.03); await g.wait(3.2); await g.ui.fade(1, 2.2); g.endShot(); g.control = true; core.complete('ended');
  },
};

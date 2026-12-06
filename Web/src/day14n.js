// Night of Day 14 staging: "The Night That Continued". Vasu's count from Day 4 (three and one) comes back; Ghatotkacha answers
// it until Karna's dart, and after that the count goes on with the answer missing. Every result is written by the C++ core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';

const HOME = [6, 30], VASU = [9, 33], KARNA = [2, -46], FALL = [2, -30];
let _glow; const glowTex = () => { if (_glow) return _glow; const c = document.createElement('canvas'); c.width = c.height = 64; const x = c.getContext('2d'), gr = x.createRadialGradient(32, 32, 0, 32, 32, 32); gr.addColorStop(0, 'rgba(255,255,255,1)'); gr.addColorStop(0.3, 'rgba(255,255,255,0.35)'); gr.addColorStop(1, 'rgba(255,255,255,0)'); x.fillStyle = gr; x.fillRect(0, 0, 64, 64); return _glow = new THREE.CanvasTexture(c); };
const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; };
const spear = (g, h) => { if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; return h; };
function torch(g, x, z, lit = 0) { const y = ground(x, z), s = new THREE.Group(), pole = new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.04, 2.3, 6), new THREE.MeshStandardMaterial({ color: 0x3a2616, roughness: 0.9 })); pole.position.y = 1.15;
  const head = new THREE.Mesh(new THREE.CylinderGeometry(0.09, 0.05, 0.3, 8), new THREE.MeshStandardMaterial({ color: 0x1a120c, roughness: 1 })); head.position.y = 2.35; const fl = new THREE.Mesh(new THREE.SphereGeometry(0.075, 8, 8), new THREE.MeshBasicMaterial({ color: 0xffb050 })); fl.position.y = 2.6; fl.scale.y = 1.9;
  const glow = new THREE.Sprite(new THREE.SpriteMaterial({ map: glowTex(), color: 0xff8a30, transparent: true, opacity: 0.6, blending: THREE.AdditiveBlending, depthWrite: false })); glow.position.y = 2.6; glow.scale.setScalar(2.6); s.add(pole, head, fl, glow);
  if (lit) { const li = new THREE.PointLight(0xff9a48, lit, 34, 1.4); li.position.y = 2.7; s.add(li); s.userData.li = li; } s.userData.fl = fl; s.userData.glow = glow; s.position.set(x, y, z); s.rotation.z = (x * 7 % 5 - 2) * 0.02; prop(g, s); (g.d14n.torches ||= []).push(s); return s; }
function drum(g) { const y = ground(...VASU), dr = new THREE.Mesh(new THREE.CylinderGeometry(0.34, 0.26, 0.62, 18), new THREE.MeshStandardMaterial({ color: 0x6a3a1c, roughness: 0.7 })), skin = new THREE.Mesh(new THREE.CircleGeometry(0.33, 18), new THREE.MeshStandardMaterial({ color: 0xe0cfa8, roughness: 0.9 })); skin.rotation.x = -Math.PI / 2; skin.position.y = 0.315; dr.add(skin); dr.position.set(VASU[0], y + 0.31, VASU[1] - 0.7); prop(g, dr); g.d14n.drum = dr; const v = g.d14n.vasu = g.spawn('vasu', VASU[0], VASU[1], { face: [VASU[0], VASU[1] - 5] }); v.setPose('work'); return v; }
// one bar of the count: three and one. Resolves after the "one".
async function bar(g, gain = 0.3) { const d = g.d14n; for (const [w, f] of [[0, 104], [0.32, 104], [0.32, 104], [0.66, 78]]) { await g.wait(w); if (!d.on) return; g.sound.tone(f, 0.36, { gain, slide: 0.55 }); if (d.vasu) d.vasu.setPose(f === 78 ? 'stand' : 'work'); d.drum.scale.y = 0.9; setTimeout(() => { d.drum.scale.y = 1; }, 90); } }
function setup(g, sky = 'night') { g.resetStage(); const d = g.d14n = { on: true }; g.world.setSky(sky, 0); g.world.noRanks = true; g.world.dustAmount = 0.2; g.krishnaDrives = false; let T = 0; (async () => { try { while (d.on) { T += await g.frame(); (d.torches || []).forEach((s, i) => { const k = 1 + Math.sin(T * 11 + i * 2.1) * 0.12 + Math.sin(T * 23 + i) * 0.06; s.userData.fl.scale.y = 1.9 * k; if (s.userData.li) s.userData.li.intensity = s.userData.li.userData.base * k; }); if (d.lamp) d.lamp.intensity = d.lamp.userData.base * (1 + Math.sin(T * 9) * 0.07); } } catch { } })();
  (g.dayProps ||= []).push(() => { d.on = false; g.d14n = null; g.krishnaDrives = true; g.world.noRanks = false; g.fovWarp = 0; g.camDist = 4.4; g.moveScale = 1; }); return d; }
function torches(g, pts) { pts.forEach(([x, z, l]) => { const s = torch(g, x, z, l || 0); if (s.userData.li) s.userData.li.userData.base = l; }); }
// a hand lamp: a small flame and a real light, carried or set down
function lamp(g, base = 14) { const o = new THREE.Group(), bowl = new THREE.Mesh(new THREE.SphereGeometry(0.07, 12, 6, 0, 6.283, 1.6, 1.5), new THREE.MeshStandardMaterial({ color: 0xb08a48, metalness: 0.6, roughness: 0.45, emissive: 0x2a1806 })), fl = new THREE.Mesh(new THREE.SphereGeometry(0.028, 8, 8), new THREE.MeshBasicMaterial({ color: 0xffd890 })); fl.scale.y = 2.2; fl.position.y = 0.03; const li = new THREE.PointLight(0xffa850, base, 26, 1.4); li.userData.base = base; li.position.y = 0.25; o.add(bowl, fl, li); prop(g, o); g.d14n.lamp = li; return o; }
// the fallen: he made himself vast as he came down
function body(g) { const gy = ground(...FALL), h = g.spawn('ghatotkacha', FALL[0], FALL[1], { face: [FALL[0] - 1, FALL[1] - 30] }); h.scale0 ||= h.scale; h.model.scale.setScalar(h.scale0 * 3.4); h.walkTo = null; h.fallen = true; h.setPose('lie'); h.pitch = -Math.PI / 2; h.dy = 0.75; (g.dayProps ||= []).push(() => { h.model.scale.setScalar(h.scale0); }); return h; }

export const beats = {
  // the count, and the answer
  async 'D14N.Open'(g) {
    const d = setup(g); g.sound.mood({ wind: 0.12, crowd: 0.16, drone: 0.14 }); const gh = g.playAs('ghatotkacha', HOME[0] - 1.4, HOME[1]); gh.scale0 ||= gh.scale; gh.model.scale.setScalar(gh.scale0); (g.dayProps ||= []).push(() => gh.model.scale.setScalar(gh.scale0)); g.camDist = 5.6; const gy = ground(...HOME);
    const b = g.spawn('bhima', HOME[0] + 0.6, HOME[1] + 0.4, { face: [gh.pos.x, gh.pos.z] }), k = g.spawn('krishna', HOME[0] + 1.8, HOME[1] - 1.4, { face: [gh.pos.x, gh.pos.z] }); k.ground = ground; k.setPose('stand'); const v = drum(g); gh.face(b.pos.x, b.pos.z);
    torches(g, [[HOME[0] + 3, HOME[1] + 2.4, 26], [HOME[0] - 4, HOME[1] - 3, 0], [12, 20, 0], [-8, 16, 0], [4, 6, 22], [-6, -6, 0], [10, -10, 0], [0, -22, 22], [-10, -30, 0], [12, -34, 0], [KARNA[0] + 4, KARNA[1] + 2, 26], [KARNA[0] - 6, KARNA[1] - 2, 0], [-16, -44, 0], [18, -48, 0]]);
    const ka = g.spawn('karna', KARNA[0], KARNA[1], { face: HOME, pose: 'bow' }); g.giveBow(ka); const foes = []; for (let r = 0; r < 3; r++) for (let i = 0; i < 9; i++) foes.push(spear(g, g.spawn('nf' + r + '_' + i, KARNA[0] + (i - 4) * 2.2 + r * 0.6, KARNA[1] + 8 + r * 7 + (i % 2), { face: HOME, role: 'rival' }))); for (let i = 0; i < 8; i++) spear(g, g.spawn('np' + i, HOME[0] - 9 + i * 2.6, HOME[1] - 8 - (i % 2) * 1.5, { face: KARNA, role: 'guard' }));
    g.control = false; g.shot([HOME[0] - 3.4, gy + 1.9, HOME[1] + 3.2], [HOME[0] + 0.2, gy + 1.7, HOME[1]], { fov: 38 }); await g.ui.fade(0, 1.6);
    await g.say('D14N.Open.Ghat.01'); await g.say('D14N.Open.Bhima.01'); g.shot([HOME[0] - 0.4, gy + 1.7, HOME[1] - 3.6], [k.pos.x, gy + 1.5, k.pos.z], { fov: 30 }); await g.say('D14N.Open.Krishna.01'); g.shot([HOME[0] - 3.4, gy + 1.9, HOME[1] + 3.2], [HOME[0] + 0.2, gy + 1.7, HOME[1]], { fov: 38 }); await g.say('D14N.Open.Bhima.02'); await g.say('D14N.Open.Ghat.02');
    g.shot([VASU[0] - 2.2, gy + 1.5, VASU[1] - 2.6], [v.pos.x, gy + 1.2, v.pos.z], { fov: 34 }); await g.say('D14N.Open.Vasu.01'); await bar(g); g.shot([HOME[0] - 3.4, gy + 1.9, HOME[1] + 3.2], [HOME[0] + 0.2, gy + 1.7, HOME[1]], { fov: 38 }); await g.say('D14N.Open.Ghat.03'); await g.say('D14N.Open.Bhima.03'); await g.say('D14N.Open.Ghat.04');
    // out toward Karna: each answered count is heard at home, and the sky turns a little more his
    g.endShot(); g.control = true; g.camYaw = Math.PI; g.snapCam = true; g.objective('D14N.Open.Obj', 'D14N.Open.Fallback'); let n = 0; const still = g.s.reduceMotion;
    const marks = [[4, 8], [0, -10], [FALL[0], FALL[1] + 4]];
    for (const [mx, mz] of marks) { await g.reach(mx, mz, { radius: 3, auto: true });
      for (let got = false; !got;) { await bar(g, 0.22); g.ui.setObjective(t('D14N.Count'), ''); for (let w = 0; w < 1.5 && !got; w += await g.frame()) { g.ui.setPrompt('interact', t('D14N.Answer')); if (g.input.consume('interact')) got = true; } g.ui.setPrompt(); }
      n++; gh.setPose('point'); g.sound.tone(58, 1.1, { type: 'sawtooth', gain: 0.22, slide: 1.25 }); g.sound.tone(87, 0.9, { type: 'sine', gain: 0.16, slide: 1.2 }); g.shake = 0.35; gh.model.scale.setScalar(gh.scale0 * (1 + 0.28 * n)); g.camDist = 5.6 + n * 0.9; g.fovWarp = still ? 0 : 5 * n;
      if (n === 1) { g.world.setSky('maya', 6); g.say('D14N.Open.Bhima.04').catch(() => { }); } if (n === 2) g.say('D14N.Open.Bhima.05').catch(() => { });
      for (const f of foes.slice((n - 1) * 9, n * 9)) { if (f.spearProp) f.spearProp.visible = false; f.setPose('stand'); f.walkTo = { x: f.pos.x * 1.8 + (f.pos.x > KARNA[0] ? 9 : -9), z: KARNA[1] - 14, speed: 3.6 }; } g.sound.trumpet?.(0.12); await g.wait(1.2); gh.setPose('stand'); g.objective('D14N.Open.Obj', 'D14N.Open.Fallback'); await g.until(() => !g.speaker); }
    // Karna and the dart
    g.control = false; const ky = ground(...KARNA); gh.face(...KARNA); const cry = foes[20]; cry.walkTo = null; cry.pos.set(KARNA[0] + 1.8, ky, KARNA[1] + 1.6); cry.face(...KARNA); ka.face(cry.pos.x, cry.pos.z);
    const onK = () => g.shot([KARNA[0] - 1.0, ky + 1.7, KARNA[1] + 3.2], [KARNA[0], ky + 1.6, KARNA[1]], { fov: 28 }), onC = () => g.shot([KARNA[0] - 1.4, ky + 1.7, KARNA[1] - 1.2], [cry.pos.x, ky + 1.5, cry.pos.z], { fov: 30 });
    onC(); await g.say('D14N.Open.Kaurava.01'); onK(); await g.say('D14N.Open.Karna.01'); onC(); await g.say('D14N.Open.Kaurava.02'); onK(); ka.face(gh.pos.x, gh.pos.z); await g.say('D14N.Open.Karna.02');
    g.shot([gh.pos.x + 3.5, ky + 1.4, gh.pos.z + 7], [gh.pos.x, gh.pos.y + 2.6, gh.pos.z], { fov: 40 }); await g.say('D14N.Open.Ghat.05');
    // the dart: one line of light across the dark, and the false sky goes out
    g.shot([KARNA[0] + 17, ky + 1.6, (KARNA[1] + gh.pos.z) / 2], [KARNA[0], ky + 3.2, (KARNA[1] + gh.pos.z) / 2], { fov: 58 }); ka.setPose('windup'); await g.wait(0.7); ka.setPose('strike');
    const a = V(KARNA[0], ky + 1.8, KARNA[1]), c = V(gh.pos.x, gh.pos.y + 2.6, gh.pos.z), dart = new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.03, 1, 6), new THREE.MeshBasicMaterial({ color: 0xfff2c0 })), dl = new THREE.PointLight(0xffe2a0, 60, 40, 1.2); dart.add(dl); dart.quaternion.setFromUnitVectors(V(0, 1, 0), c.clone().sub(a).normalize()); dart.scale.y = 2.4; prop(g, dart); g.sound.tone(880, 0.7, { type: 'sine', gain: 0.14, slide: 2 });
    for (let u = 0; u < 1; u += (await g.frame()) / 0.55) dart.position.lerpVectors(a, c, Math.min(1, u)); dart.visible = false; g.sound.thud(); g.shake = 0.6; g.world.setSky('night', 1.2); g.fovWarp = 0; gh.setPose('slump'); await g.wait(1.0);
    g.shot([gh.pos.x - 4, ky + 1.2, gh.pos.z + 6], [gh.pos.x, gh.pos.y + 3, gh.pos.z], { fov: 44 }); await g.say('D14N.Open.Ghat.06');
    for (let u = 0; u < 1; u += (await g.frame()) / 2.2) gh.model.scale.setScalar(gh.scale0 * (1.84 + 1.56 * u)); g.sound.tone(40, 1.6, { type: 'sine', gain: 0.3, slide: 0.5 }); g.shake = 0.9; await g.ui.fade(1, 0.5);
    g.endShot(); g.control = true; core.complete('arrived');
  },
  // the count, and no answer
  async 'D14N.Turn'(g) {
    const d = setup(g); g.sound.mood({ wind: 0.2, crowd: 0.04, drone: 0.1 }); const m = g.playAs('mitra', VASU[0] - 2.2, VASU[1] - 0.6), v = drum(g), gy = ground(...VASU); g.camDist = 4.4; m.face(v.pos.x, v.pos.z);
    torches(g, [[HOME[0] + 3, HOME[1] + 2.4, 20], [4, 6, 0], [0, -22, 0], [KARNA[0] + 4, KARNA[1] + 2, 0]]); const lp = lamp(g, 12), gh = body(g); m.setPose('support'); let carry = true; (async () => { try { while (d.on && carry) { await g.frame(); const hd = m.rig.byName.hand_l.o; hd.getWorldPosition(lp.position); lp.position.y += 0.06; } } catch { } })();
    g.control = false; g.shot([VASU[0] - 3.6, gy + 1.6, VASU[1] - 3.4], [VASU[0] - 0.8, gy + 1.2, VASU[1]], { fov: 36 }); await g.ui.fade(0, 1.6);
    await bar(g); await g.say('D14N.Turn.Vasu.01'); await g.wait(1.6); await bar(g); await g.wait(1.8); v.face(m.pos.x, m.pos.z); await g.say('D14N.Turn.Vasu.02'); await g.say('D14N.Turn.Mitra.01');
    g.endShot(); g.control = true; g.camYaw = Math.PI; g.snapCam = true; g.objective('D14N.Turn.Obj', 'D14N.Turn.Fallback'); let going = true; (async () => { try { while (d.on && going) { const dist = Math.hypot(m.pos.x - VASU[0], m.pos.z - VASU[1]); await bar(g, Math.max(0.04, 0.3 * 14 / (dist + 14))); await g.wait(1.6); } } catch { } })();
    await g.reach(FALL[0] + 4, FALL[1] + 12, { radius: 3, auto: true }); await g.say('D14N.Turn.Mitra.02'); await g.reach(FALL[0] + 2.2, FALL[1] + 3.4, { radius: 2, auto: true }); g.control = false; const fy = ground(...FALL); m.face(FALL[0], FALL[1]);
    g.shot([FALL[0] + 6, fy + 2.4, FALL[1] + 8], [FALL[0], fy + 0.8, FALL[1]], { fov: 44 }); await g.say('D14N.Turn.Vasu.03');
    const pick = await g.choose('Before it is light', [{ id: 'carried_word_to_bhima', text: t('D14N.Turn.Choice.Carry'), note: t('D14N.Turn.Choice.Carry.Sub') }, { id: 'stayed_by_him', text: t('D14N.Turn.Choice.Stay'), note: t('D14N.Turn.Choice.Stay.Sub') }]);
    g.shot([FALL[0] + 4.6, fy + 1.5, FALL[1] + 6.4], [m.pos.x, fy + 1.2, m.pos.z], { fov: 34 });
    if (pick === 'carried_word_to_bhima') { await g.say('D14N.Turn.Mitra.Carry'); carry = false; m.setPose('work'); await g.wait(0.8); lp.position.set(FALL[0] + 1.6, fy + 0.08, FALL[1] + 2.6); m.setPose('stand'); m.walkTo = { x: HOME[0], z: HOME[1], speed: 1.6 }; g.shot([FALL[0] + 6, fy + 2.4, FALL[1] + 8], [FALL[0], fy + 0.8, FALL[1]], { fov: 44 }); await g.wait(4); }
    else { await g.say('D14N.Turn.Mitra.Stay'); carry = false; lp.position.set(FALL[0] + 1.6, fy + 0.08, FALL[1] + 2.6); m.setPose('slump'); m.dy = -0.62; g.shot([FALL[0] + 6, fy + 2.4, FALL[1] + 8], [FALL[0], fy + 0.8, FALL[1]], { fov: 44 }); await g.wait(4); }
    going = false; await g.ui.fade(1, 1.4); g.endShot(); g.control = true; core.complete(pick);
  },
  // dawn: Bhima at the place
  async 'D14N.Close'(g) {
    const d = setup(g, 'night'); g.world.setSky('dawn', 60); g.sound.mood({ wind: 0.18, crowd: 0.03, drone: 0.08 }); const stay = (core.state().values || {})['D14N.Dawn'] === 'stayed_by_him', fy = ground(...FALL);
    const b = g.playAs('bhima', FALL[0] + 5, FALL[1] + 22); g.camDist = 5.2; const gh = body(g), lp = lamp(g, stay ? 10 : 0); lp.position.set(FALL[0] + 1.6, fy + 0.08, FALL[1] + 2.6); if (!stay) lp.children[1].visible = false;
    const m = g.spawn('mitra', FALL[0] + 2.6, FALL[1] + 3.4, { face: [FALL[0], FALL[1]] }); if (stay) { m.setPose('slump'); m.dy = -0.62; } const v = drum(g); v.pos.set(FALL[0] + 7, ground(FALL[0] + 7, FALL[1] + 9), FALL[1] + 9); d.drum.position.set(FALL[0] + 7, v.pos.y + 0.31, FALL[1] + 8.3); v.face(FALL[0], FALL[1]);
    const k = g.spawn('krishna', FALL[0] + 9.5, FALL[1] + 20, { face: [FALL[0] + 11, FALL[1] + 20.6] }); k.ground = ground; k.setPose('stand'); const ar = g.spawn('arjuna', FALL[0] + 11, FALL[1] + 20.6, { face: [k.pos.x, k.pos.z] });
    torches(g, [[0, -22, 0], [FALL[0] - 9, FALL[1] + 6, 0]]); for (const s of d.torches) s.userData.fl.visible = s.userData.glow.visible = false;
    g.control = false; b.face(k.pos.x, k.pos.z); g.shot([k.pos.x - 2.2, fy + 1.7, k.pos.z + 2.6], [k.pos.x + 0.7, fy + 1.45, k.pos.z + 0.3], { fov: 34 }); await g.ui.fade(0, 1.8);
    await g.say('D14N.Close.Krishna.01'); await g.say('D14N.Close.Arjuna.01'); k.face(b.pos.x, b.pos.z); await g.say('D14N.Close.Krishna.02');
    g.endShot(); g.control = true; g.camYaw = Math.PI; g.snapCam = true; g.objective('D14N.Close.Obj', 'D14N.Close.Fallback'); g.say(stay ? 'D14N.Close.Bhima.Stay' : 'D14N.Close.Bhima.Carry').catch(() => { });
    await g.reach(FALL[0] + 3.2, FALL[1] + 2.2, { radius: 1.8, prompt: t('D14N.Close.Kneel') }); g.control = false; await g.until(() => !g.speaker); b.face(FALL[0], FALL[1]); b.setPose('slump'); b.dy = -0.62; if (b.maceProp) b.maceProp.visible = false;
    g.shot([FALL[0] + 7, fy + 1.3, FALL[1] + 5.5], [FALL[0] + 1.5, fy + 0.9, FALL[1] + 1], { fov: 40 }); if (stay) { m.dy = 0; m.setPose('stand'); } await g.say(stay ? 'D14N.Close.Mitra.Stay' : 'D14N.Close.Mitra.Carry'); await g.say('D14N.Close.Bhima.01');
    await g.say('D14N.Close.Bhima.02'); g.shot([FALL[0] + 5.2, fy + 1.5, FALL[1] + 6.6], [v.pos.x, fy + 1.2, v.pos.z], { fov: 34 }); await g.say('D14N.Close.Vasu.01'); await g.say('D14N.Close.Bhima.03');
    g.shot([FALL[0] + 9, fy + 2.6, FALL[1] + 11], [FALL[0] + 1, fy + 0.8, FALL[1]], { fov: 44 }); g.cine.drift = V(0, 0.05, 0.12); await bar(g, 0.34); await g.wait(2.6); await bar(g, 0.34); await g.wait(2.6);
    g.shot([FALL[0] + 4.6, fy + 0.9, FALL[1] + 4.6], [b.pos.x, fy + 0.95, b.pos.z], { fov: 30 }); await g.say('D14N.Close.Bhima.04'); await g.wait(1.2); await g.say('D14N.Close.Krishna.03'); await g.say('D14N.Close.Bhima.05');
    g.shot([FALL[0] + 9, fy + 2.6, FALL[1] + 11], [FALL[0] + 1, fy + 0.8, FALL[1]], { fov: 44 }); await bar(g, 0.34); await g.wait(1.8);
    await g.ui.fade(1, 2); if (b.maceProp) b.maceProp.visible = true; g.endShot(); g.control = true; core.complete('ended');
  },
};

// Day 12 staging: "The Distant Summons". Arjuna is called out by name to the south by men sworn not to come back; the
// king's horn, blown each quarter, thins with the distance and then cannot be heard. He returns to Bhagadatta's elephant.
// Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';

const HOME = [4, 60], SOUTH = [150, 34], MID = [22, 12];
const chest = (h, y = 1.3) => h.pos.clone().setY(h.pos.y + y);
const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; };
function shaft(g, a, b) { const d = b.clone().sub(a), L = d.length(), m = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, Math.min(L, 9), 4), new THREE.MeshBasicMaterial({ color: 0xf4e6c0 })); m.position.copy(a).addScaledVector(d, 0.6); m.quaternion.setFromUnitVectors(V(0, 1, 0), d.normalize()); g.scene.add(m); setTimeout(() => g.scene.remove(m), 140); }
const spear = (g, h) => { if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; return h; };
// the king's horn: two low reeds a fifth apart; vol is how much of it reaches the car
function horn(g, vol, key) { if (vol > 0) { g.sound.tone(147, 2.2, { type: 'sawtooth', gain: 0.16 * vol, attack: 0.3 }); g.sound.tone(220, 2.0, { type: 'triangle', gain: 0.12 * vol, attack: 0.4, when: 0.15 }); } g.ui.setObjective(t(g.d12obj || 'D12.Open.Obj'), t(key)); }
function down(g, h, from) { shaft(g, from, chest(h)); h.walkTo = null; h.fallen = true; h.setPose('slump'); setTimeout(() => { h.setPose('lie'); h.pitch = -Math.PI / 2; h.dy = 0.2; if (h.spearProp) h.spearProp.visible = false; }, 600); }
function riders(g) { const c = g.chariot, a = g.player; g.mount(false); c.group.updateMatrixWorld(true); return { c, a, k: g.krishna }; }

export const beats = {
  // morning: the call from the south, and the drive away from the horn
  async 'D12.Open'(g) {
    g.resetStage(); g.world.setSky('morning', 0); g.world.dustAmount = 0.3; g.sound.mood({ wind: 0.12, crowd: 0.08, drone: 0.04 }); g.d12obj = 'D12.Open.Obj'; (g.dayProps ||= []).push(() => { g.d12obj = null; g.camFollow = false; });
    g.placeChariot(HOME[0], HOME[1], Math.PI / 2); g.placePlayer(HOME[0] + 1.2, HOME[1] + 3.2, Math.PI); const p = g.player; p.setPose('stand');
    const y = g.spawn('yudhishthira', HOME[0] - 0.6, HOME[1] + 4.6, { face: [p.pos.x, p.pos.z] }); if (y.bowProp) y.bowProp.visible = false; p.face(y.pos.x, y.pos.z);
    const sj = spear(g, g.spawn('satyajit', HOME[0] - 2.2, HOME[1] + 4.0, { face: [p.pos.x, p.pos.z] }));
    for (let i = 0; i < 6; i++) { const a = i / 6 * 6.283; spear(g, g.spawn('own' + i, y.pos.x - 1 + Math.sin(a) * 6.5, y.pos.z + 1 + Math.cos(a) * 6.5, { face: [y.pos.x + Math.sin(a) * 40, y.pos.z + Math.cos(a) * 40], role: 'guard' })); }
    const gy = ground(...HOME), two = () => g.shot([p.pos.x + 2.6, gy + 1.6, p.pos.z + 0.2], [(y.pos.x + p.pos.x) / 2, gy + 1.4, (y.pos.z + p.pos.z) / 2], { fov: 34 }), onY = () => { const dx = p.pos.x - y.pos.x, dz = p.pos.z - y.pos.z, L = Math.hypot(dx, dz) || 1; g.shot([y.pos.x + dx / L * 2.3 - dz / L * 0.8, gy + 1.6, y.pos.z + dz / L * 2.3 + dx / L * 0.8], [y.pos.x, gy + 1.5, y.pos.z], { fov: 28 }); }   /* from beside Arjuna, not over his quiver */, onA = () => g.shot([y.pos.x + 0.9, gy + 1.6, y.pos.z + 0.5], [p.pos.x, gy + 1.5, p.pos.z], { fov: 28 });
    g.control = false; two(); await g.ui.fade(0, 1.2);
    // the summons: a hard high call, three times, from far to the right
    for (let i = 0; i < 3; i++) g.sound.tone(392, 0.7, { type: 'square', gain: 0.05, when: i * 0.9, attack: 0.05, slide: 0.94 }); await g.wait(2.6);
    g.shot([p.pos.x - 1.6, gy + 1.8, p.pos.z + 1.4], [HOME[0] + 60, gy + 3, HOME[1] - 10], { fov: 40 }); await g.say('D12.Open.Krishna.01');
    onY(); await g.say('D12.Open.Yudhishthira.01'); onA(); await g.say('D12.Open.Arjuna.01'); onY(); await g.say('D12.Open.Yudhishthira.02');
    two(); await g.say('D12.Open.Arjuna.02'); g.shot([sj.pos.x + 1.6, gy + 1.6, sj.pos.z - 1.7], [sj.pos.x, gy + 1.5, sj.pos.z], { fov: 30 }); await g.say('D12.Open.Satyajit.01');
    onY(); await g.say('D12.Open.Yudhishthira.03'); onA(); await g.say('D12.Open.Arjuna.03'); onY(); await g.say('D12.Open.Yudhishthira.04'); g.endShot();
    const { c } = riders(g); g.camYaw = c.yaw; g.snapCam = true; g.objective('D12.Open.Obj', 'D12.Open.Fallback');
    for (;;) { await g.frame(); g.ui.setPrompt('interact', t('D12.Open.Prompt')); if (g.input.consume('interact')) break; } g.ui.setPrompt();
    g.camFollow = true; const leg = (pts, sp = 10) => g.driveTo(pts, { speed: sp });
    const L = k => [HOME[0] + (SOUTH[0] - 14 - HOME[0]) * k, HOME[1] + (SOUTH[1] + 6 - HOME[1]) * k + Math.sin(k * 3.1) * 8];
    // the road south is not empty: the edge of the day's fighting falls behind on both sides of it
    { const W_ = g.world, put = o => { (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; }; let n = 0;
      for (let k = 0.08; k < 0.8; k += 0.06) for (const sd of [-1, 1]) { const [x, z] = L(k), ox = x + (n % 3) * 3, oz = z + sd * (8 + (n * 5) % 7), m = n % 6;
        if (m === 0 || m === 3) put(W_.tree(ox, oz + sd * 5, 0.9 + (n % 4) * 0.12)); if (m === 1) put(W_.cart(ox, oz + sd * 2, n * 1.3, true)); if (m === 4) g.elephant(ox, oz + sd * 12, { face: [HOME[0], HOME[1]], scale: 1 });
        if (m === 2 || m === 5) for (let j = 0; j < 6; j++) spear(g, g.spawn('rd' + n + '_' + j, ox + (j % 3) * 1.5, oz + sd * (1 + (j > 2) * 1.4), { face: [HOME[0], oz], role: m === 2 ? 'guard' : 'rival' }));
        n++; } }
    horn(g, 1, 'D12.Horn.Near'); g.say('D12.Open.Krishna.02').catch(() => { }); await leg([L(0.12), L(0.26)]);
    g.world.dustAmount = 0.45; horn(g, 0.45, 'D12.Horn.Thin'); await g.until(() => !g.speaker); g.say('D12.Open.Arjuna.04').catch(() => { }); await leg([L(0.4), L(0.52)]); await g.until(() => !g.speaker); g.say('D12.Open.Krishna.03').catch(() => { }); await leg([L(0.62), L(0.72)]);
    g.sound.mood({ wind: 0.2, crowd: 0.02, drone: 0.05 }, 3); horn(g, 0.14, 'D12.Horn.Faint'); await g.until(() => !g.speaker); g.say('D12.Open.Arjuna.05').catch(() => { });
    // the sworn men, waiting in grass cloth
    const su = spear(g, g.spawn('susharma', SOUTH[0] + 6, SOUTH[1] - 2, { face: L(0.9) }));
    for (let i = 0; i < 14; i++) { const a = (i / 13 - 0.5) * 2.2, r = 10 + (i % 3) * 2.4; spear(g, g.spawn('sw' + i, SOUTH[0] + 6 + Math.cos(a) * r * 0.6 + 3, SOUTH[1] - 2 + Math.sin(a) * r, { face: L(0.9), role: 'sworn' })); }
    await leg([L(0.86), L(1)], 8); g.camFollow = false; await g.until(() => !g.speaker);
    g.shot([c.pos.x + 2.5, ground(c.pos.x, c.pos.z) + 1.7, c.pos.z + 2.5], [su.pos.x, su.pos.y + 1.4, su.pos.z], { fov: 30 }); await g.say('D12.Open.Susharma.01');
    await g.ui.fade(1, 0.8); g.endShot(); g.control = true; core.complete('arrived');
  },
  // the south: men who come back, and a horn that does not come
  async 'D12.Turn'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 0.7; g.sound.mood({ wind: 0.22, crowd: 0.1, drone: 0.06 }); g.d12obj = 'D12.Turn.Obj'; (g.dayProps ||= []).push(() => { g.d12obj = null; g.camFollow = false; });
    const cx = SOUTH[0] - 14, cz = SOUTH[1] + 6, yaw = Math.PI / 2 + 0.25; g.placeChariot(cx, cz, yaw); const { c, a, k } = riders(g), gy = ground(cx, cz), fx = Math.sin(yaw) * -1, fz = Math.cos(yaw) * -1;
    const E = [cx + 11, cz - 3], su = spear(g, g.spawn('susharma', E[0] + 3, E[1], { face: [cx, cz] }));
    const men = []; for (let i = 0; i < 16; i++) { const an = (i / 15 - 0.5) * 2.4, r = 9 + (i % 4) * 2.2, h = spear(g, g.spawn('sw' + i, E[0] + 2 + Math.cos(an) * r * 0.5, E[1] + Math.sin(an) * r, { face: [cx, cz], role: 'sworn' })); h.home = [h.pos.x, h.pos.z]; men.push(h); }
    const over = () => g.shot([cx - 2.6, gy + 2.5, cz + 2.6], [E[0] - 5, gy + 1.0, E[1] + 0.5], { fov: 46 }), north = () => g.shot([cx - 5, gy + 2.6, cz + 1.2], [cx - 120, gy + 9, cz + 28], { fov: 30 });
    const standing = () => men.filter(h => !h.fallen), near = n => standing().sort((p, q) => Math.hypot(p.pos.x - cx, p.pos.z - cz) - Math.hypot(q.pos.x - cx, q.pos.z - cz)).slice(0, n);
    const come = n => { for (const h of near(n)) { const d = Math.hypot(h.pos.x - cx, h.pos.z - cz), u = (3.2 + (h.pos.z * 7 % 2)) / d; h.walkTo = { x: cx + (h.pos.x - cx) * u, z: cz + (h.pos.z - cz) * u, speed: 3.2 }; } };
    const loose = async n => { g.objective('D12.Turn.Obj', 'D12.Turn.Fallback'); for (;;) { await g.frame(); g.ui.setPrompt('interact', t('D12.Turn.Prompt')); if (g.input.consume('interact')) break; } g.ui.setPrompt(); a.setPose('windup'); await g.wait(0.3); a.setPose('bow'); g.sound.twang(); for (const h of near(n)) { down(g, h, chest(a)); await g.wait(0.09); } g.sound.thud(); g.shake = 0.12; await g.wait(0.5); };
    g.control = false; over(); await g.ui.fade(0, 1);
    g.shot([su.pos.x - 3.2, gy + 1.6, su.pos.z + 1.4], [su.pos.x, su.pos.y + 1.45, su.pos.z], { fov: 30 }); await g.say('D12.Turn.Susharma.01'); over(); await g.say('D12.Turn.Krishna.01');
    come(5); await g.wait(1.6); await loose(3); come(4); await g.wait(1.2); await loose(3);
    // the rest run, and turn round
    const rest = standing(); for (const h of rest) h.walkTo = { x: h.home[0] + 16, z: h.home[1] - 5, speed: 4.2 }; await g.wait(2.4); for (const h of rest) h.walkTo = { x: h.home[0] - 4, z: h.home[1] + 1, speed: 3.6 };
    await g.say('D12.Turn.Arjuna.01'); await g.say('D12.Turn.Krishna.02'); come(4); await g.wait(1.0); await loose(2);
    // the quarter passes and nothing comes
    g.sound.mood({ wind: 0.28, crowd: 0.04, drone: 0.03 }, 2); horn(g, 0, 'D12.Horn.None'); g.shot([cx + 2.2, gy + 2.0, cz - 2.2], [a.pos.x, a.pos.y + 1.5, a.pos.z], { fov: 28 }); await g.wait(1.6); await g.say('D12.Turn.Arjuna.02'); await g.say('D12.Turn.Krishna.03');
    await g.wait(0.8); g.sound.trumpet(0.035); await g.wait(1.4); await g.say('D12.Turn.Krishna.04'); over(); await g.say('D12.Turn.Susharma.02');
    const pick = await g.choose('The horn has stopped', [{ id: 'looked_back', text: t('D12.Turn.Choice.Back'), note: t('D12.Turn.Choice.Back.Sub') }, { id: 'kept_on', text: t('D12.Turn.Choice.On'), note: t('D12.Turn.Choice.On.Sub') }]); g.control = false;
    if (pick === 'looked_back') { north(); g.cine.drift = V(-0.05, 0, 0); await g.wait(1.2); await g.say('D12.Turn.Arjuna.Back'); g.shot([su.pos.x - 3.2, gy + 1.6, su.pos.z + 1.4], [su.pos.x, su.pos.y + 1.45, su.pos.z], { fov: 30 }); await g.say('D12.Turn.Susharma.Back'); over(); await g.say('D12.Turn.Arjuna.Back2'); }
    else { g.shot([cx + 2.2, gy + 2.0, cz - 2.2], [a.pos.x, a.pos.y + 1.5, a.pos.z], { fov: 28 }); await g.say('D12.Turn.Arjuna.On'); g.shot([cx + 2.4, gy + 1.9, cz + 1.4], [k.pos.x, k.pos.y + 1.2, k.pos.z], { fov: 28 }); await g.say('D12.Turn.Krishna.On'); over(); }
    come(5); await g.wait(1.0); await loose(3); come(3); await g.wait(0.8); await loose(3);
    await g.say('D12.Turn.Krishna.05'); g.endShot(); g.camYaw = c.yaw; g.snapCam = true; g.camFollow = true; g.say('D12.Turn.Arjuna.03').catch(() => { });
    await g.driveTo([[cx + 8, cz + 10], [cx - 4, cz + 18], [cx - 40, cz + 14]], { speed: 10 }); await g.until(() => !g.speaker); await g.say('D12.Turn.Krishna.06');
    await g.ui.fade(1, 0.9); g.camFollow = false; g.control = true; core.complete(pick);
  },
  // afternoon into dusk: Supratika, the thing Krishna takes on himself, and the horn again
  async 'D12.Close'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 0.75; g.sound.mood({ wind: 0.1, crowd: 0.26, drone: 0.1 }); g.d12obj = 'D12.Close.Obj'; (g.dayProps ||= []).push(() => { g.d12obj = null; });
    const back = (core.state().values || {})['D12.Return'] === 'looked_back', cx = MID[0], cz = MID[1]; g.placeChariot(cx, cz, Math.PI); const { c, a, k } = riders(g), gy = ground(cx, cz);
    const ex = cx - 3, ez = cz - 12, e = g.elephant(ex, ez, { face: [cx, cz], scale: 1.18, rider: 'bhagadatta' }), bd = e.rider;
    // what he has walked through
    for (let i = 0; i < 9; i++) { const x = ex + (i % 3 - 1) * 5 + (i * 1.7) % 3, z = ez - 4 - i * 3.4, h = g.spawn('dead' + i, x, z, { role: 'guard' }); h.yaw = i * 1.9; h.group.rotation.y = h.yaw; h.setPose('lie'); h.pitch = -Math.PI / 2; h.dy = 0.2; }
    for (let i = 0; i < 6; i++) { const h = spear(g, g.spawn('own' + i, ex + (i < 3 ? -7 - i * 1.8 : 7 + (i - 3) * 1.8), ez + 6 + (i % 2) * 2, { face: [ex, ez], role: 'guard' })); h.walkTo = { x: h.pos.x + (i < 3 ? -9 : 9), z: h.pos.z + 12, speed: 3.4 }; }
    const head = () => V(e.pos.x, e.pos.y + 3.9 * 1.18, e.pos.z), over = () => g.shot([cx + 1.9, gy + 2.6, cz + 3.2], [ex, gy + 3.0, ez], { fov: 40 }), low = () => g.shot([ex + 8, gy + 1.0, ez + 2.5], [ex, gy + 3.2, ez], { fov: 40 }), onK = () => g.shot([cx - 1.9, gy + 1.9, cz - 2.6], [k.pos.x, k.pos.y + 1.25, k.pos.z], { fov: 28 }), onA = () => g.shot([cx + 1.9, gy + 2.0, cz - 2.4], [a.pos.x, a.pos.y + 1.5, a.pos.z], { fov: 28 });
    const loose = async () => { g.objective('D12.Close.Obj', 'D12.Close.Fallback'); for (;;) { await g.frame(); g.ui.setPrompt('interact', t('D12.Turn.Prompt')); if (g.input.consume('interact')) break; } g.ui.setPrompt(); a.setPose('windup'); await g.wait(0.3); a.setPose('bow'); g.sound.twang(); };
    g.control = false; low(); await g.ui.fade(0, 1); g.sound.trumpet(0.2); e.rear = 1; await g.wait(1.2); e.rear = 0; await g.say('D12.Close.Krishna.01');
    g.shot([ex + 1.8, gy + 5.6, ez + 5.0], [ex, gy + 5.5, ez], { fov: 30 }); await g.say('D12.Close.Bhagadatta.01'); onA(); await g.say('D12.Close.Arjuna.01');
    over(); await loose(); for (let i = 0; i < 4; i++) { shaft(g, chest(a), head().add(V((i - 1.5) * 0.4, -1.2, 0.8))); await g.wait(0.08); } g.sound.thud(); e.rear = 1; g.sound.trumpet(0.16); await g.wait(0.9); e.rear = 0;
    // the weapon: thrown at Arjuna's chest; the driver stands into it
    g.shot([ex + 1.8, gy + 5.6, ez + 5.0], [ex, gy + 5.5, ez], { fov: 30 }); await g.say('D12.Close.Bhagadatta.02');
    const w = prop(g, new THREE.Mesh(new THREE.SphereGeometry(0.16, 12, 8), new THREE.MeshBasicMaterial({ color: 0xffe9a0 }))), wl = new THREE.PointLight(0xffd070, 30, 14); w.add(wl);
    g.shot([cx + 2.6, gy + 2.2, cz + 2.4], [cx - 0.6, gy + 2.0, cz - 5], { fov: 40 }); g.sound.whoosh(); g.sound.tone(880, 1.2, { type: 'sine', gain: 0.1, slide: 0.5 });
    const from = head(), kd = k.dy || 0, kp = k.pose; g.krishnaDrives = false; (g.dayProps ||= []).push(() => { g.krishnaDrives = true; });
    for (let u = 0; u < 1; u += (await g.frame()) / 1.1) { if (u > 0.35 && k.pose !== 'stand') { k.setPose('stand'); k.dy = kd + 0.12; k.grip = null; } const to = chest(k, 1.3 + (k.dy || 0)); w.position.lerpVectors(from, to, Math.min(1, u)); w.position.y += Math.sin(u * Math.PI) * 1.4; }
    w.visible = false; g.sound.bell?.(); g.shake = 0.25;
    // it lies on him as a garland
    const gar = new THREE.Group(), pet = new THREE.SphereGeometry(0.035, 6, 5), cols = [0xf0a020, 0xfff4dc, 0xd83a2a]; for (let i = 0; i < 44; i++) { const an = i / 44 * 6.283, m = new THREE.Mesh(pet, new THREE.MeshStandardMaterial({ color: cols[i % 3], roughness: 0.7, emissive: cols[i % 3], emissiveIntensity: 0.25 })); m.position.set(Math.sin(an) * 0.17, Math.cos(an) * 0.3 - 0.12, 0.1 + Math.abs(Math.sin(an)) * 0.03 - (Math.cos(an) > 0.6 ? 0.16 : 0)); gar.add(m); }
    const kc = chest(k, 1.36 + (k.dy || 0)); gar.position.copy(kc); gar.rotation.y = c.yaw; prop(g, gar);
    onK(); await g.wait(1.4); onA(); await g.say('D12.Close.Arjuna.02'); onK(); await g.say('D12.Close.Krishna.02'); onA(); await g.say('D12.Close.Arjuna.03'); onK(); await g.say('D12.Close.Krishna.03');
    over(); await g.say('D12.Close.Arjuna.04'); await loose(); for (let i = 0; i < 5; i++) { shaft(g, chest(a), head().add(V((i - 2) * 0.3, -0.9, 0.9))); await g.wait(0.07); } g.sound.thud(); g.shake = 0.3; g.sound.trumpet(0.22);
    low(); e.fall = 1; await g.wait(0.9); bd.thrown = true; bd.ground = ground; bd.pos.set(ex + 3.4, ground(ex + 3.4, ez + 1.5), ez + 1.5); bd.setPose('lie'); bd.pitch = -Math.PI / 2; bd.dy = 0.2; g.sound.thud(); await g.wait(2.2);
    // the horn comes back
    g.world.setSky('dusk', 6); g.sound.mood({ wind: 0.12, crowd: 0.03, drone: 0.08 }, 3); await g.wait(1.2); onK(); await g.say('D12.Close.Krishna.04'); horn(g, 0.8, 'D12.Horn.Near'); await g.wait(2.4);
    onA(); await g.say('D12.Close.Arjuna.05'); await g.say(back ? 'D12.Close.Arjuna.Back' : 'D12.Close.Arjuna.On'); onK(); await g.say('D12.Close.Krishna.05');
    g.shot([cx + 5, gy + 3.2, cz + 7], [ex + 1, gy + 1, ez], { fov: 46 }); await g.wait(1.6);
    await g.ui.fade(1, 1.8); g.endShot(); gar.visible = false; k.dy = kd; k.setPose(kp || 'sit'); g.control = true; core.complete('ended');
  },
};

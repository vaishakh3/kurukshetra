// Day 13 staging: "The Circle Closes". Abhimanyu opens Drona's wheel and the mouth shuts behind him. Inside, rings of men
// turn about him; the one thing left to do is keep a wounded spear-carrier within reach and put him out through them.
// The death is not shown. Every result is written by the C++ campaign core.
import * as THREE from 'three';
import { V, ground, core, t } from './game.js';

const HOME = [6, 58], W = [10, -72], TAU = Math.PI * 2;
const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; };
const spear = (g, h) => { if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; return h; };
function shaft(g, a, b) { const d = b.clone().sub(a), L = d.length(), m = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, Math.min(L, 9), 4), new THREE.MeshBasicMaterial({ color: 0xf4e6c0 })); m.position.copy(a).addScaledVector(d, 0.6); m.quaternion.setFromUnitVectors(V(0, 1, 0), d.normalize()); g.scene.add(m); setTimeout(() => g.scene.remove(m), 140); }
const wrap = a => ((a + Math.PI) % TAU + TAU) % TAU - Math.PI;

// The wheel: rings of spearmen turning about W, alternate ways. Each ring has one slow place (a gap) that comes round.
function wheel(g, defs) {
  const d = g.d13 = { rings: [], on: true }; g.world.noRanks = true; g.world.noLitter = true; (g.dayProps ||= []).push(() => { d.on = false; g.d13 = null; g.world.noRanks = false; g.bounds = null; g.camDist = 4.4; });
  defs.forEach(([r, n, w, gw, a0], k) => { const R = { r, n, w, gw, a: a0, men: [] }; for (let i = 0; i < n; i++) { const h = spear(g, g.spawn('wh' + k + '_' + i, W[0], W[1], { role: 'rival' })); R.men.push(h); } d.rings.push(R); });
  const slot = (R, i) => R.a + R.gw / 2 + (i + 0.5) / R.n * (TAU - R.gw);
  d.place = (snap) => { for (const R of d.rings) R.men.forEach((h, i) => { const a = slot(R, i), x = W[0] + Math.sin(a) * R.r, z = W[1] + Math.cos(a) * R.r; if (snap) { h.pos.set(x, ground(x, z), z); h.walkTo = null; h.face(W[0], W[1]); } else { h.walkTo = null; h.pos.set(x, ground(x, z), z); const v = Math.abs(R.w) * R.r; h.speed = v > 0.2 ? v : 0; if (v > 0.2) h.yaw = a + Math.sign(R.w) * Math.PI / 2; else h.face(W[0], W[1]); } }); };
  d.gap = (k, off = 0) => { const R = d.rings[k]; return [W[0] + Math.sin(R.a) * (R.r + off), W[1] + Math.cos(R.a) * (R.r + off)]; };
  d.place(true);
  (async () => { try { while (d.on) { const dt = await g.frame(); for (const R of d.rings) { R.a += R.w * dt; if (R.shut) R.gw = Math.max(0, R.gw - dt * 0.5); if (R.to != null) R.r += (R.to - R.r) * Math.min(1, dt * 0.35); } d.place(false); } } catch { } })();
  // a ring is a wall except at its slow place
  d.wall = () => { let last = null; g.bounds = (x, z) => { const p = g.player.pos, r0 = Math.hypot(p.x - W[0], p.z - W[1]), r1 = Math.hypot(x - W[0], z - W[1]), a = Math.atan2(x - W[0], z - W[1]); for (const R of d.rings) { const m = 0.9; if ((r0 < R.r - m) !== (r1 < R.r - m) || (r0 > R.r + m) !== (r1 > R.r + m)) { if (Math.abs(wrap(a - R.a)) * R.r > Math.max(0, R.gw * R.r / 2 - 0.3)) return [p.x, p.z]; } } return [x, z]; }; };
  return d;
}
function abhi(g, x, z, face) { const s = g.playAs('abhimanyu', x, z); s.pos.set(x, ground(x, z), z); if (face) s.face(...face); s.setPose('stand'); return s; }

export const beats = {
  // morning: the asking, and the mouth of the wheel
  async 'D13.Open'(g) {
    g.resetStage(); g.world.setSky('morning', 0); g.world.dustAmount = 0.3; g.sound.mood({ wind: 0.1, crowd: 0.12, drone: 0.05 });
    g.placeChariot(HOME[0] + 30, HOME[1] + 30, Math.PI); const s = abhi(g, HOME[0], HOME[1], [HOME[0] - 1.4, HOME[1] - 1.2]); g.giveBow(s); s.setPose('stand');
    const y = g.spawn('yudhishthira', HOME[0] - 1.5, HOME[1] - 1.3, { face: [s.pos.x, s.pos.z] }); if (y.bowProp) y.bowProp.visible = false; const bh = g.spawn('bhima', HOME[0] + 1.6, HOME[1] - 1.5, { face: [s.pos.x, s.pos.z] }); const su = g.spawn('sumitra', HOME[0] + 1.8, HOME[1] + 1.6, { face: [s.pos.x, s.pos.z] });
    const gy = ground(...HOME), at = (h, dx, dz, fov = 28) => g.shot([h.pos.x + dx, gy + 1.6, h.pos.z + dz], [h.pos.x, gy + 1.5 * h.scale, h.pos.z], { fov }), three = () => g.shot([HOME[0] + 0.6, gy + 1.7, HOME[1] + 4.2], [HOME[0], gy + 1.35, HOME[1] - 1], { fov: 36 });
    g.control = false; three(); await g.ui.fade(0, 1.2);
    at(y, 0.9, 1.3); await g.say('D13.Open.Yudhishthira.01'); at(bh, -1.0, 1.4); await g.say('D13.Open.Bhima.01'); at(y, 0.9, 1.3); await g.say('D13.Open.Yudhishthira.02');
    at(s, -0.5, -1.5, 26); await g.say('D13.Open.Abhimanyu.01'); at(bh, -1.0, 1.4); await g.say('D13.Open.Bhima.02'); at(s, -0.5, -1.5, 26); await g.say('D13.Open.Abhimanyu.02');
    at(su, -1.1, -1.0); await g.say('D13.Open.Sumitra.01'); three(); await g.say('D13.Open.Abhimanyu.03'); await g.ui.fade(1, 0.8); g.endShot();
    // the mouth: the car before the outer ring
    g.despawn('yudhishthira', 'bhima', 'sumitra'); g.world.setSky('battle', 0); g.world.dustAmount = 0.6; g.sound.mood({ wind: 0.08, crowd: 0.3, drone: 0.1 });
    const d = wheel(g, [[12, 30, 0.2, 0.3, -1.6], [8.2, 22, -0.2, 0.4, 4], [4.6, 13, 0.24, 0.5, 1]]), cz = W[1] + 23, cx = W[0];
    g.placeChariot(cx, cz, Math.PI); const c = g.chariot; c.group.updateMatrixWorld(true); g.mount(false);
    const dp = c.seat('driver'), sm = g.spawn('sumitra', dp.x, dp.z, { face: W, pose: 'sit' }); sm.ground = null; sm.pos.y = dp.y; g.krishna.group.visible = false; g.krishnaDrives = false; (g.dayProps ||= []).push(() => { g.krishna.group.visible = true; g.krishnaDrives = true; });
    const cy = ground(cx, cz), over = () => g.shot([cx + 3.2, cy + 7.5, cz + 7], [W[0], cy + 0.2, W[1] + 6], { fov: 50 });
    over(); await g.ui.fade(0, 1); await g.say('D13.Open.Abhimanyu.04'); g.objective('D13.Open.Obj', 'D13.Open.Fallback');
    for (;;) { await g.frame(); const ok = Math.abs(wrap(d.rings[0].a)) < 0.2; if (ok) g.ui.setPrompt('interact', t('D13.Open.Prompt')); else g.ui.setPrompt(); g.ui.setObjective(t('D13.Open.Obj'), ok ? '' : t('D13.Open.Wait')); if (ok && g.input.consume('interact')) break; if (!ok) g.input.consume('interact'); } g.ui.setPrompt();
    d.rings[0].w = 0; d.rings[0].a = 0; g.say('D13.Open.Abhimanyu.05').catch(() => { }); g.sound.conch?.(); const place = z => { g.placeChariot(cx, z, Math.PI); c.group.updateMatrixWorld(true); const b = c.seat('driver'); sm.pos.set(b.x, b.y, b.z); };
    for (let u = 0; u < 1; u += (await g.frame()) / 3.2) { const z = cz - 13.5 * u * u; place(z); g.shot([cx + 3.2, cy + 7.5 - u * 3.5, z + 7], [W[0], cy + 0.4, z - 10], { fov: 50 }); } g.sound.thud(); g.shake = 0.2;
    // behind him: the ring shuts and one car stands in the gap
    await g.until(() => !g.speaker); d.rings[0].shut = true; d.rings[0].w = 0.05; const jx = cx, jz = W[1] + 14.5, ja = g.spawn('jayadratha', jx, jz, { face: [jx, jz + 30] }); g.give(ja, 'mace'); ja.setPose('stand');
    const bh2 = g.spawn('bhima', jx - 1.5, jz + 9, { face: [jx, jz] }), y2 = g.spawn('yudhishthira', jx + 2.5, jz + 11, { face: [jx, jz] }); if (y2.bowProp) y2.bowProp.visible = false; for (let i = 0; i < 6; i++) spear(g, g.spawn('own' + i, jx - 6 + i * 2.4, jz + 12 + (i % 2) * 1.6, { face: [jx, jz], role: 'guard' }));
    g.shot([jx + 3.2, cy + 1.7, jz + 5.5], [bh2.pos.x, cy + 1.5, bh2.pos.z], { fov: 34 }); await g.say('D13.Open.Bhima.03'); g.shot([jx - 1.2, cy + 1.6, jz + 3.6], [jx, cy + 1.5, jz], { fov: 30 }); await g.say('D13.Open.Jayadratha.01');
    g.shot([cx - 2.2, cy + 2.0, cz - 16], [s.pos.x, s.pos.y + 1.4, s.pos.z], { fov: 30 }); await g.say('D13.Open.Sumitra.02');
    await g.ui.fade(1, 0.9); g.endShot(); g.control = true; core.complete('arrived');
  },
  // inside: the rings, and one man to put out through them
  async 'D13.Turn'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 0.8; g.sound.mood({ wind: 0.06, crowd: 0.34, drone: 0.14 });
    g.placeChariot(W[0] + 60, W[1] + 90, Math.PI); const d = wheel(g, [[12, 30, 0.1, 0, 2.2], [8.2, 22, -0.11, 0, 4], [4.6, 13, 0.13, 0, 1]]);
    const s = abhi(g, W[0] + 1, W[1] + 2, [W[0] + 2.2, W[1] + 2.6]); if (s.bowProp) s.bowProp.visible = false; const gy = ground(...W);
    const ro = g.spawn('roha', W[0] + 2.2, W[1] + 2.6, { face: [s.pos.x, s.pos.z] }); ro.setPose('stand');
    // what is left of the car
    { const wk = new THREE.Group(), wood = new THREE.MeshStandardMaterial({ color: 0x5a3a20, roughness: 0.8 }), rim = new THREE.Mesh(new THREE.TorusGeometry(0.62, 0.05, 8, 28), wood); for (let i = 0; i < 4; i++) { const sp = new THREE.Mesh(new THREE.CylinderGeometry(0.025, 0.025, 1.2, 6), wood); sp.rotation.z = i * Math.PI / 4; rim.add(sp); } rim.rotation.x = -1.35; rim.position.set(0, 0.12, 0); rim.castShadow = true; wk.add(rim); wk.position.set(W[0] - 1.6, gy, W[1] - 0.6); prop(g, wk); d.wheelProp = rim; }
    const two = () => g.shot([s.pos.x + 2.6, gy + 1.6, s.pos.z - 1.6], [(s.pos.x + ro.pos.x) / 2, gy + 1.35, (s.pos.z + ro.pos.z) / 2], { fov: 34 }), onS = () => g.shot([ro.pos.x - 0.3, gy + 1.6, ro.pos.z + 0.9], [s.pos.x, gy + 1.45, s.pos.z], { fov: 28 }), onR = () => g.shot([s.pos.x + 0.9, gy + 1.6, s.pos.z - 0.2], [ro.pos.x, gy + 1.45, ro.pos.z], { fov: 28 });
    g.control = false; g.shot([W[0] + 4, gy + 13, W[1] + 15], [W[0], gy + 0.3, W[1]], { fov: 50 }); await g.ui.fade(0, 1.2); await g.say('D13.Turn.Abhimanyu.01');
    onR(); await g.say('D13.Turn.Roha.01'); onS(); await g.say('D13.Turn.Abhimanyu.02'); onR(); await g.say('D13.Turn.Roha.02'); onS(); await g.say('D13.Turn.Abhimanyu.03'); two(); await g.say('D13.Turn.Roha.03'); await g.say('D13.Turn.Abhimanyu.04'); g.endShot();
    // walk: Roha keeps to him at a wounded man's pace; the player cannot leave him
    g.camDist = 7.5; g.camPitch = 0.55; g.control = true; g.objective('D13.Turn.Obj', 'D13.Turn.Fallback'); d.wall(); const wall = g.bounds; let warned = 0;
    g.bounds = (x, z) => { const b = wall(x, z), dr = Math.hypot(b[0] - ro.pos.x, b[1] - ro.pos.z); if (dr > 5.5) { const p = g.player.pos, d0 = Math.hypot(p.x - ro.pos.x, p.z - ro.pos.z); if (dr > d0) { if (g.time - warned > 9) { warned = g.time; g.ui.setObjective(t('D13.Turn.Obj'), t('D13.Turn.Behind')); g.say('D13.Turn.Roha.Behind').catch(() => { }); } return [p.x, p.z]; } } return b; };
    let follow = true; (async () => { try { while (d.on && follow) { await g.frame(); if (!follow) break; const dr = Math.hypot(s.pos.x - ro.pos.x, s.pos.z - ro.pos.z); ro.walkTo = dr > 2.2 ? { x: s.pos.x, z: s.pos.z, speed: 1.9 } : null; if (dr <= 2.2) ro.face(s.pos.x, s.pos.z); } } catch { } })();
    const pass = async (k, line) => { const R = d.rings[k]; R.gw = 3 / R.r; for (;;) { await g.frame(); const [x, z] = d.gap(k, -1.6); g.marker.position.set(x, ground(x, z), z); g.marker.visible = true; g.navTarget = V(x, 0, z); const near = Math.hypot(s.pos.x - x, s.pos.z - z) < 2.4, with_ = Math.hypot(s.pos.x - ro.pos.x, s.pos.z - ro.pos.z) < 4.5; if (near && with_) { g.ui.setPrompt('interact', t('D13.Turn.Gap')); if (g.input.consume('interact')) break; } else g.ui.setPrompt(); } g.ui.setPrompt(); g.marker.visible = false; g.navTarget = null; if (line) g.say(line).catch(() => { }); };
    await pass(2, 'D13.Turn.Abhimanyu.05');
    // through the inner ring together, then it shuts behind
    const thru = async (k) => { g.control = false; const [x, z] = d.gap(k, 2.0), [x2, z2] = d.gap(k, 1.5); const w0 = d.rings[k].w; d.rings[k].w = 0; s.walkTo = { x, z, speed: 2.2 }; ro.walkTo = { x: x2 - 0.8, z: z2 + 0.6, speed: 2.2 }; follow = false; await g.until(() => Math.hypot(s.pos.x - x, s.pos.z - z) < 0.6 || !s.walkTo); await g.wait(0.6); d.rings[k].w = w0; d.rings[k].shut = true; follow = true; (async () => { try { while (d.on && follow) { await g.frame(); if (!follow) break; const dr = Math.hypot(s.pos.x - ro.pos.x, s.pos.z - ro.pos.z); ro.walkTo = dr > 2.2 ? { x: s.pos.x, z: s.pos.z, speed: 1.9 } : null; } } catch { } })(); g.control = true; };
    await thru(2); await pass(1, null); await thru(1); await pass(0, null); follow = false; ro.walkTo = null; g.control = false; d.rings[0].w = 0; await g.until(() => !g.speaker);
    // the last ring: one thing to send out
    const [gx, gz] = d.gap(0, -1.8), [ox, oz] = d.gap(0, 5); s.walkTo = null; ro.walkTo = null; { const dd = Math.hypot(s.pos.x - ro.pos.x, s.pos.z - ro.pos.z); if (dd < 1.2 || dd > 1.8) { const l = Math.hypot(W[0] - s.pos.x, W[1] - s.pos.z) || 1; ro.pos.x = s.pos.x - (W[1] - s.pos.z) / l * 1.3; ro.pos.z = s.pos.z + (W[0] - s.pos.x) / l * 1.3; } } s.face(ro.pos.x, ro.pos.z); ro.face(s.pos.x, s.pos.z);
    const close2 = () => { const mx = (s.pos.x + ro.pos.x) / 2, mz = (s.pos.z + ro.pos.z) / 2, ax = ro.pos.x - s.pos.x, az = ro.pos.z - s.pos.z, L = Math.hypot(ax, az) || 1; const wl = Math.hypot(W[0] - mx, W[1] - mz) || 1, wx = (W[0] - mx) / wl, wz = (W[1] - mz) / wl, px = wx * 0.9 - wz * 0.43, pz = wz * 0.9 + wx * 0.43; const D = Math.max(2.9, 1.0 + L * 1.1), cx_ = mx + px * D, cz_ = mz + pz * D; for (const R of d.rings) for (const h of R.men) { const u = ((h.pos.x - cx_) * (mx - cx_) + (h.pos.z - cz_) * (mz - cz_)) / (D * D); if (u > -0.2 && u < 1.15 && Math.hypot(h.pos.x - cx_ - (mx - cx_) * u, h.pos.z - cz_ - (mz - cz_) * u) < 0.7 + Math.max(0, u) * L * 0.75) { if (h.group.visible) hid.push(h); h.group.visible = false; } } if (live && g.cine) { g.cine.pos.set(cx_, gy + 1.6, cz_); g.cine.look.set(mx, gy + 1.22, mz); } else g.shot([cx_, gy + 1.6, cz_], [mx, gy + 1.22, mz], { fov: 36 }); }, hid = []; let live = false;   /* square on to the two of them from the hub side, where no spearman stands */
    close2(); live = true; (async () => { while (live) { await g.frame(); if (live) close2(); } })(); await g.say('D13.Turn.Abhimanyu.06'); await g.say('D13.Turn.Roha.04'); await g.say('D13.Turn.Abhimanyu.07');
    const pick = await g.choose('One thing', [{ id: 'passed_a_name', text: t('D13.Turn.Choice.Name'), note: t('D13.Turn.Choice.Name.Sub') }, { id: 'passed_the_call', text: t('D13.Turn.Choice.Call'), note: t('D13.Turn.Choice.Call.Sub') }]); g.control = false;
    if (pick === 'passed_a_name') { await g.say('D13.Turn.Abhimanyu.Name'); await g.say('D13.Turn.Roha.Name'); } else { await g.say('D13.Turn.Abhimanyu.Call'); await g.say('D13.Turn.Roha.Call'); }
    await g.say('D13.Turn.Abhimanyu.08'); live = false; hid.forEach(h => { h.group.visible = true; }); g.shot([gx + (W[0] - gx) * 0.3, gy + 2.4, gz + (W[1] - gz) * 0.3], [ox, gy + 1, oz], { fov: 40 }); ro.walkTo = { x: ox, z: oz, speed: 2.1 }; await g.wait(3.4); d.rings[0].shut = true; d.rings[0].w = 0.07; await g.wait(2.2);
    if (pick === 'passed_the_call') { for (const [w, l] of [[0, 0.22], [0.4, 0.22], [0.8, 0.22], [1.25, 1.6]]) g.sound.tone(330, l, { type: 'triangle', gain: 0.07, when: w, attack: 0.04 }); await g.wait(3); }
    // he goes back for the wheel; the rings draw in. Nothing after this is shown.
    s.walkTo = { x: W[0] - 1.2, z: W[1] + 0.2, speed: 3.2 }; g.shot([W[0] + 4, gy + 9, W[1] + 11], [W[0], gy + 0.4, W[1]], { fov: 46 }); for (const R of d.rings) { R.gw = 0; R.shut = true; } d.rings[2].gw = 0; await g.until(() => !s.walkTo || Math.hypot(s.pos.x - W[0] + 1.2, s.pos.z - W[1] - 0.2) < 0.7);
    s.walkTo = null; const hand = s.rig.byName.hand_r.o, rim = d.wheelProp; hand.attach(rim); rim.position.set(0, 0.1, 0); rim.rotation.set(0, 0, 1.2); (g.dayProps ||= []).push(() => rim.removeFromParent()); s.face(W[0], W[1] + 30);
    g.shot([s.pos.x + 0.6, gy + 1.5, s.pos.z + 2.6], [s.pos.x, gy + 1.4, s.pos.z], { fov: 32 }); await g.say('D13.Turn.Abhimanyu.09');
    g.shot([W[0] + 2, gy + 13, W[1] + 8], [W[0], gy, W[1]], { fov: 44 }); d.rings[0].to = 5.4; d.rings[1].to = 3.9; d.rings[2].to = 2.4; g.sound.mood({ wind: 0.3, crowd: 0, drone: 0.02 }, 4); await g.ui.fade(1, 4.5, '#efe6d2').catch?.(() => { }); await g.wait(1.5);
    g.endShot(); g.control = true; core.complete(pick);
  },
  // dusk: the camp that does not blow him in
  async 'D13.Close'(g) {
    g.resetStage(); g.world.setSky('dusk', 0); g.world.dustAmount = 0.2; g.sound.mood({ wind: 0.2, crowd: 0, drone: 0.1 });
    const name = (core.state().values || {})['D13.Passed'] === 'passed_a_name', sx = HOME[0], sz = HOME[1] + 14, gy = ground(sx, sz);
    g.placeChariot(HOME[0] + 3, HOME[1] - 16, 0); g.mount(false); const c = g.chariot, a = g.player, k = g.krishna;
    const y = g.spawn('yudhishthira', sx - 0.9, sz + 0.4, { face: [sx, sz - 20] }); if (y.bowProp) y.bowProp.visible = false; y.setPose('sit'); y.dy = -0.4; const bh = g.spawn('bhima', sx + 1.3, sz + 0.8, { face: [sx, sz - 20] }); bh.setPose('sit'); bh.dy = -0.4; { const lg = new THREE.Mesh(new THREE.CylinderGeometry(0.2, 0.22, 3.6, 12), new THREE.MeshStandardMaterial({ color: 0x4a3524, roughness: 0.9 })); lg.rotation.z = Math.PI / 2; lg.position.set(sx + 0.2, gy + 0.2, sz + 0.75); lg.castShadow = true; prop(g, lg); } const ro = g.spawn('roha', sx + 3.4, sz - 0.6, { face: [sx, sz - 20] });
    for (let i = 0; i < 8; i++) { const an = i / 8 * TAU + 0.3, h = g.spawn('own' + i, sx + Math.sin(an) * (6 + i % 3), sz + 1 + Math.cos(an) * (5 + i % 2), { face: [sx + Math.sin(an) * 40, sz + Math.cos(an) * 40], role: 'guard' }); h.setPose('stand'); }
    g.control = false; g.shot([c.pos.x + 2.4, gy + 2.2, c.pos.z + 5.5], [a.pos.x, a.pos.y + 1.3, a.pos.z], { fov: 34 }); await g.ui.fade(0, 1.6); await g.wait(1.2); await g.say('D13.Close.Arjuna.01'); await g.say('D13.Close.Krishna.01'); g.endShot();
    g.dismount(); g.camYaw = 0; g.snapCam = true; g.control = true; g.objective('D13.Close.Obj', 'D13.Close.Fallback'); g.moveScale = 0.6; await g.reach(sx, sz - 2.4, { radius: 2.2, prompt: t('D13.Close.Prompt') }); g.moveScale = 1; g.control = false;
    a.face(y.pos.x, y.pos.z); const onA = () => g.shot([sx - 1.6, gy + 1.5, sz - 0.4], [a.pos.x, gy + 1.5, a.pos.z], { fov: 30 }), sat = (h, dx = 0.8) => g.shot([h.pos.x + dx, gy + 1.15, h.pos.z - 1.9], [h.pos.x, gy + 0.95, h.pos.z], { fov: 30 }), onR = () => g.shot([ro.pos.x - 1.0, gy + 1.6, ro.pos.z - 1.6], [ro.pos.x, gy + 1.45, ro.pos.z], { fov: 30 });
    onA(); await g.say('D13.Close.Arjuna.02'); sat(y); await g.say('D13.Close.Yudhishthira.01'); sat(bh, -0.8); await g.say('D13.Close.Bhima.01'); sat(y); await g.say('D13.Close.Yudhishthira.02'); onA(); await g.wait(2.2);
    ro.face(a.pos.x, a.pos.z);
    if (name) { onR(); await g.say('D13.Close.Roha.Name'); onA(); await g.say('D13.Close.Arjuna.Name'); }
    else { onR(); await g.say('D13.Close.Roha.Call'); sat(bh, -0.8); await g.say('D13.Close.Bhima.Call'); onA(); await g.say('D13.Close.Arjuna.Call'); }
    await g.say('D13.Close.Arjuna.03'); k.group.visible = true; g.shot([c.pos.x - 2.0, ground(c.pos.x, c.pos.z) + 1.9, c.pos.z + 2.6], [k.pos.x, k.pos.y + 1.25, k.pos.z], { fov: 28 }); await g.say('D13.Close.Krishna.02');
    g.shot([sx + 0.4, gy + 1.5, sz + 1.6], [a.pos.x, gy + 1.5, a.pos.z], { fov: 28 }); await g.wait(1); await g.say('D13.Close.Arjuna.04'); await g.wait(1.2);
    await g.ui.fade(1, 1.8); g.endShot(); g.control = true; core.complete('ended');
  },
};

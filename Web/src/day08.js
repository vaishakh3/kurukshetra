// Day 8 staging: "A Son of Two Worlds", played as Iravan, then as Manika. Every result is written by the C++ campaign core.
// The chapter's rule: Alambusha's false ground. Reeds stand where there were none, and the dry edge is never where it was last seen.
import * as THREE from 'three';
import { V, P, ground, core, t } from './game.js';

const MARGIN = [74, 44], OUT = [66, 36], FIELD = [30, -22], EDGES = [[44, -30], [22, -44], [36, -12]], FALL = [33, -24];
const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; };
const rnd = s => { let a = s >>> 0; return () => ((a = Math.imul(a ^ (a >>> 15), 2246822507) + 0x9e3779b9 | 0), ((a ^ (a >>> 13)) >>> 0) / 4294967296); };
let reedGeo = null, reedMat = null, headGeo = null, headMat = null;
// a stand of river reeds: tall tapering stems that bow at the top, some carrying a brown seed plume
export function reeds(g, cx, cz, R, n, seed = 1, fixedY = null) {
  if (!reedGeo) {
    reedGeo = new THREE.PlaneGeometry(0.026, 1, 1, 6).translate(0, 0.5, 0); const p = reedGeo.attributes.position;
    for (let i = 0; i < p.count; i++) { const y = p.getY(i); p.setX(i, p.getX(i) * (1 - y * 0.55)); p.setZ(i, y * y * 0.16); } reedGeo.computeVertexNormals();
    reedMat = new THREE.MeshStandardMaterial({ color: 0xffffff, roughness: 0.9, side: THREE.DoubleSide });
    const near = m => { m.onBeforeCompile = sh => { sh.fragmentShader = sh.fragmentShader.replace('#include <clipping_planes_fragment>', '#include <clipping_planes_fragment>\n  { float nd = vViewPosition.z; if (nd < 2.6 && fract(sin(dot(floor(gl_FragCoord.xy), vec2(12.9898, 78.233))) * 43758.5453) > (nd - 1.1) / 1.5) discard; }'); }; return m; }; near(reedMat);
    headGeo = new THREE.CylinderGeometry(0.004, 0.02, 0.3, 5).translate(0, 0.13, 0); headMat = near(new THREE.MeshStandardMaterial({ color: 0x6a4a2c, roughness: 1 }));
  }
  const r = rnd(seed), grp = new THREE.Group(), m = new THREE.InstancedMesh(reedGeo, reedMat, n), heads = [], M = new THREE.Matrix4(), q = new THREE.Quaternion(), e = new THREE.Euler(), c = new THREE.Color();
  for (let i = 0; i < n; i++) {
    const a = r() * 6.283, d = Math.sqrt(r()) * R, x = Math.cos(a) * d, z = Math.sin(a) * d, h = 1.5 + r() * 1.3, y = fixedY ?? ground(cx + x, cz + z) - cyOf(cx, cz);
    e.set((r() - 0.5) * 0.22, r() * 6.283, (r() - 0.5) * 0.22); q.setFromEuler(e); M.compose(new THREE.Vector3(x, y, z), q, new THREE.Vector3(1 + r() * 0.5, h, 1)); m.setMatrixAt(i, M);
    c.setHSL(0.17 + r() * 0.09, 0.32 + r() * 0.2, 0.26 + r() * 0.16); m.setColorAt(i, c); if (r() < 0.3) heads.push([x, y + h * 0.99, z, e.y, 0.8 + r() * 0.6]);
  }
  m.castShadow = true; m.frustumCulled = false; grp.add(m);
  const hm = new THREE.InstancedMesh(headGeo, headMat, heads.length); heads.forEach(([x, y, z, ry, s], i) => { e.set(0.3, ry, 0); q.setFromEuler(e); M.compose(new THREE.Vector3(x, y, z), q, new THREE.Vector3(s, s, s)); hm.setMatrixAt(i, M); }); hm.frustumCulled = false; grp.add(hm);
  grp.position.set(cx, cyOf(cx, cz), cz); return prop(g, grp);
}
const cyOf = (x, z) => ground(x, z);
function water(g, cx, cz, rx, rz) {
  const w = new THREE.Mesh(new THREE.CircleGeometry(1, 48).rotateX(-Math.PI / 2), new THREE.MeshStandardMaterial({ color: 0x2a3a34, roughness: 0.08, metalness: 0.6, transparent: true, opacity: 0.86, envMapIntensity: 1.6 }));
  w.scale.set(rx, 1, rz); w.position.set(cx, ground(cx, cz) + 0.05, cz); w.receiveShadow = true; return prop(g, w);
}
function cutReed(g, x, z) {   // one reed cut clean and set upright in dry ground
  const s = new THREE.Group(), st = new THREE.Mesh(new THREE.CylinderGeometry(0.008, 0.014, 1.5, 7), new THREE.MeshStandardMaterial({ color: 0x9a9a52, roughness: 0.85 })); st.position.y = 0.75; st.castShadow = true; s.add(st);
  const hd = new THREE.Mesh(new THREE.CylinderGeometry(0.005, 0.02, 0.28, 6), new THREE.MeshStandardMaterial({ color: 0x6a4a2c, roughness: 1 })); hd.position.y = 1.62; hd.rotation.z = 0.25; hd.castShadow = true; s.add(hd);
  s.position.set(x, ground(x, z), z); s.rotation.z = 0.04; return prop(g, s);
}
function iravan(g, x, z, face) { const s = g.playAs('iravan', x, z); s.pos.set(x, ground(x, z), z); if (face) s.face(...face); s.setPose('stand'); return s; }

export const beats = {
  async 'D08.Open'(g) {
    g.resetStage(); g.world.setSky('dawn', 0); g.world.dustAmount = 0.2; g.sound.mood({ wind: 0.2, crowd: 0.03, drone: 0.1 }); g.populateCamp();
    water(g, MARGIN[0] + 3, MARGIN[1] + 2, 9, 5.5); reeds(g, MARGIN[0] + 3, MARGIN[1] + 2, 12, 1500, 3); reeds(g, MARGIN[0] - 6, MARGIN[1] - 3, 5, 260, 9);
    const s = iravan(g, MARGIN[0] - 1, MARGIN[1] + 1, OUT); g.camYaw = Math.atan2(OUT[0] - s.pos.x, OUT[1] - s.pos.z); g.snapCam = true;
    const m = g.spawn('manika', OUT[0] + 1.5, OUT[1] + 1.2, { face: MARGIN, pose: 'stand' }), tu = g.spawn('tura', OUT[0] - 14, OUT[1] - 10, { face: OUT });
    await g.ui.fade(0, 1.6); g.objective('D08.Open.Obj', 'D08.Open.Fallback'); await g.reach(OUT[0] + 2.4, OUT[1] + 2.4, { radius: 2.2, prompt: 'Speak to Manika' });
    g.control = false; s.face(m.pos.x, m.pos.z); m.face(s.pos.x, s.pos.z); g.twoShot(s, m, { dist: 3.2 });
    await g.sayAll(['D08.Open.Manika.01', 'D08.Open.Iravan.01', 'D08.Open.Manika.02', 'D08.Open.Iravan.02', 'D08.Open.Manika.03', 'D08.Open.Iravan.03', 'D08.Open.Manika.04']);
    tu.walkTo = { x: OUT[0] - 1.6, z: OUT[1] - 0.6, speed: 3.2 }; g.endShot(); await g.until(() => !tu.walkTo); tu.face(s.pos.x, s.pos.z); s.face(tu.pos.x, tu.pos.z); g.twoShot(s, tu, { dist: 3.4 });
    await g.sayAll(['D08.Open.Tura.01', 'D08.Open.Iravan.04']); m.face(s.pos.x, s.pos.z); g.twoShot(m, s, { dist: 3.2 }); await g.say('D08.Open.Manika.05');
    g.endShot(); await g.ui.fade(1, 1.2); g.control = true; core.complete('arrived');
  },
  async 'D08.Turn'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 0.9; g.sound.mood({ wind: 0.14, crowd: 0.16, drone: 0.08 });
    const s = iravan(g, FIELD[0], FIELD[1], [FIELD[0], -200]), tu = g.spawn('tura', FIELD[0] + 2, FIELD[1] + 1.4, { face: [FIELD[0], FIELD[1]] }); g.camYaw = Math.PI; g.snapCam = true;
    for (let i = 0; i < 6; i++) { const a = i * 1.3 + 0.4, x = FIELD[0] + Math.cos(a) * (5 + i * 1.7), z = FIELD[1] - 4 + Math.sin(a) * (4 + i), h = g.spawn('sub' + i, x, z, { face: [x + Math.cos(a * 3), z + Math.sin(a * 3)], role: 'rival' }); h.setPose('lie'); h.pitch = -Math.PI / 2; h.dy = 0.25; }
    await g.ui.fade(0, 1.2); s.face(tu.pos.x, tu.pos.z); g.control = false; g.twoShot(s, tu, { dist: 3.4 }); await g.say('D08.Turn.Tura.01');
    // the false ground comes up: green light, reeds where the field was bare
    g.world.setSky('other', 4); g.sound.tone(98, 3, { gain: 0.08 }); const ring = []; for (let i = 0; i < 7; i++) { const a = i / 7 * 6.283, f = reeds(g, FIELD[0] + Math.cos(a) * 13, FIELD[1] + Math.sin(a) * 13, 9, 420, 20 + i); f.scale.y = 0.01; ring.push(f); }
    (async () => { for (let k = 0; k < 1; k += await g.frame() / 3) for (const f of ring) f.scale.y = Math.max(0.01, k); for (const f of ring) f.scale.y = 1; })().catch(() => { });
    await g.sayAll(['D08.Turn.Iravan.01', 'D08.Turn.Tura.02', 'D08.Turn.Iravan.02', 'D08.Turn.Tura.03']); g.endShot();
    const al = g.spawn('alambusha', FIELD[0] - 3, FIELD[1] - 11, { face: [s.pos.x, s.pos.z] }); if (!al.maceProp) al.maceProp = g.give(al, 'mace'); al.grip = { r: 1 }; al.setPose('stand');
    al.model.traverse(o => { if (o.isMesh && /eye/i.test(o.material.name) && !o.material.userData.lit) { o.material = o.material.clone(); o.material.userData.lit = 1; o.material.emissive = new THREE.Color(0xff5a1a); o.material.emissiveIntensity = 1.6; } });
    // two echoes of him that stand where he is not
    const echo = [0, 1].map(i => { const h = g.spawn('alam_echo' + i, FIELD[0], FIELD[1] - 30, { role: 'alambusha' }); if (!h.maceProp) h.maceProp = g.give(h, 'mace'); h.grip = { r: 1 }; h.setPose('stand');
      if (!h.ghosted) { h.ghosted = 1; h.model.traverse(o => { if (o.isMesh) { o.material = o.material.clone(); o.material.transparent = true; o.material.opacity = 0.3; o.material.depthWrite = false; o.castShadow = false; } }); } h.group.visible = false; return h; });
    s.face(al.pos.x, al.pos.z); g.twoShot(s, al, { dist: 5.5, fov: 36 }); await g.sayAll(['D08.Turn.Alambusha.01', 'D08.Turn.Iravan.03', 'D08.Turn.Alambusha.02']); g.endShot(); al.group.visible = false;
    await g.say('D08.Turn.Iravan.04');
    // Tura is on dry ground, but each time the edge is nearly reached it is somewhere else
    g.control = true; g.objective('D08.Turn.Obj', 'D08.Turn.Fallback');
    for (let i = 0; i < EDGES.length; i++) {
      const [ex, ez] = EDGES[i], last = i === EDGES.length - 1; tu.pos.set(ex, ground(ex, ez), ez); tu.face(s.pos.x, s.pos.z); tu.setPose(last ? 'stand' : 'point');
      if (!last) { await g.reach(ex, ez, { radius: 7, auto: true }); g.sound.tone(147 - i * 20, 1.2, { gain: 0.07 }); g.shake = 0.25; await g.ui.fade(0.6, 0.15); ring[i * 2].position.set(ex, ground(ex, ez), ez); await g.ui.fade(0, 0.5); }
      else await g.reach(ex + 1.2, ez + 1.2, { radius: 2.2, prompt: 'Speak to Tura' });
    }
    g.control = false; s.face(tu.pos.x, tu.pos.z); tu.face(s.pos.x, s.pos.z); g.twoShot(s, tu, { dist: 3.2 }); g.objective('D08.Turn.Obj.Word');
    const pick = await g.choose('One thing can cross the edge', [{ id: 'message_passed', text: t('D08.Turn.Choice.Pass'), note: t('D08.Turn.Choice.Pass.Sub') }, { id: 'sign_left', text: t('D08.Turn.Choice.Sign'), note: t('D08.Turn.Choice.Sign.Sub') }]); g.control = false;
    if (pick === 'message_passed') { await g.sayAll(['D08.Turn.Iravan.Pass', 'D08.Turn.Tura.Pass']); g.endShot(); tu.setPose('stand'); tu.walkTo = { x: tu.pos.x + 30, z: tu.pos.z + 50, speed: 4.6 }; }
    else { await g.say('D08.Turn.Iravan.Sign'); s.setPose('work'); await g.wait(0.9); const cr = cutReed(g, s.pos.x + 0.7, s.pos.z + 0.5); s.setPose('stand'); g.shot([cr.position.x + 1.6, cr.position.y + 1.1, cr.position.z + 1.9], [cr.position.x, cr.position.y + 0.9, cr.position.z], { fov: 34 }); await g.say('D08.Turn.Iravan.Sign2'); g.endShot(); }
    // Alambusha: the fight cannot be won; the source fixes how it ends
    al.group.visible = true; al.pos.set(s.pos.x - 2.5, ground(s.pos.x - 2.5, s.pos.z - 4.5), s.pos.z - 4.5); al.face(s.pos.x, s.pos.z); s.face(al.pos.x, al.pos.z); g.twoShot(s, al, { dist: 4.6, fov: 36 });
    await g.sayAll(['D08.Turn.Alambusha.03', 'D08.Turn.Iravan.05', 'D08.Turn.Alambusha.04']); g.endShot(); echo.forEach((h, i) => { h.group.visible = true; });
    let haunt = true; (async () => { let T = 0; try { while (haunt) { T += await g.frame(); echo.forEach((h, i) => { const a = T * 0.5 + i * 2.6 + Math.sin(T * 0.9 + i) * 0.6, r = 4.2 + Math.sin(T * 0.7 + i * 2) * 1.2, x = s.pos.x + Math.sin(a) * r, z = s.pos.z + Math.cos(a) * r; h.pos.set(x, ground(x, z), z); h.face(s.pos.x, s.pos.z); h.setPose(al.pose); }); } } catch { } echo.forEach(h => { h.group.visible = false; }); })();
    g.objective('D08.Turn.Obj.Fight'); g.camYaw = Math.atan2(al.pos.x - s.pos.x, al.pos.z - s.pos.z); g.snapCam = true;
    await g.exchange([{ cue: 'high', answer: 'brace', anticipationMs: 1000 }, { cue: 'low', answer: 'evade', anticipationMs: 800 }, { cue: 'high', answer: 'brace', anticipationMs: 650 }], { rival: al, hints: { high: 'He raises the mace', low: 'He sweeps low' }, allowSkip: false });
    // he is not where he is seen
    haunt = false; echo.forEach(h => { h.group.visible = false; }); g.control = false; al.pos.set(s.pos.x + 0.4, s.pos.y, s.pos.z + 1.5); al.face(s.pos.x, s.pos.z); al.group.rotation.y = al.yaw; al.setPose('windup'); g.say('D08.Turn.Tura.04').catch(() => { });
    g.shot([s.pos.x + 3.6, s.pos.y + 1.3, s.pos.z - 2.6], [s.pos.x, s.pos.y + 1.1, s.pos.z + 0.4], { fov: 38 }); await g.wait(0.8); al.setPose('strike'); await g.wait(0.22); g.sound.thud(); g.shake = 0.7; s.setPose('slump'); await g.wait(0.7);
    al.setPose('stand'); al.pos.set(s.pos.x + 1.3, s.pos.y, s.pos.z + 2.6); al.face(s.pos.x, s.pos.z); s.yaw = Math.PI * 0.6; s.setPose('lie'); s.pitch = -Math.PI / 2; s.dy = 0.25; g.sound.conch(0, 174, 1.8); g.shot([s.pos.x - 2.6, s.pos.y + 0.9, s.pos.z - 2.2], [s.pos.x + 0.2, s.pos.y + 0.5, s.pos.z + 0.4], { fov: 36 }); await g.until(() => !g.speaker); await g.wait(1.4); g.endShot(); await g.ui.fade(1, 1.8); g.world.setSky('battle', 0); g.control = true; core.complete(pick);
  },
  async 'D08.Close'(g) {
    const pass = (core.state().values || {})['D08.Message'] === 'message_passed';
    g.resetStage(); g.world.setSky('dusk', 0); g.world.dustAmount = 0.3; g.sound.mood({ wind: 0.2, crowd: 0.04, drone: 0.14 });
    // the field emptying at dusk: both hosts drawn back, and what the day left on the ground between them
    { const W = g.world, off = [W.dayRanks(W.hostBlock(-40, 110, 30, 5, Math.PI, (x, z) => Math.hypot(x - 43, z + 8) < 14), 0xb0623a, 0xb08a4a), W.dayRanks(W.hostBlock(-50, 120, -70, 6, 0), 0x5a6478, 0x8a8f98)]; (g.dayProps ||= []).push(() => off.forEach(f => f()));
      [[40, -14, 0.8, 1], [24, -20, 2.6, 1], [46, -30, 4.1, 0], [30, -6, 1.7, 1]].forEach(([x, z, yaw, tip]) => prop(g, W.cart(x, z, yaw, !!tip)));
      [[37, -17, 0.5, 'guard'], [29, -27, 2.2, 'rival'], [41, -25, 4.4, 'rival'], [26, -15, 1.0, 'guard'], [36, -33, 3.1, 'rival'], [45, -19, 5.3, 'guard']].forEach(([x, z, yaw, role], i) => { const h = g.spawn('f8d' + i, x, z, { role }); h.yaw = yaw; h.setPose('lie'); h.pitch = -Math.PI / 2; (g.dayProps ||= []).push(() => { h.pitch = 0; }); }); }
    const s = g.playAs('manika', FALL[0] + 10, FALL[1] + 16); s.pos.set(FALL[0] + 10, ground(FALL[0] + 10, FALL[1] + 16), FALL[1] + 16); s.face(...FALL); s.setPose('stand'); g.camYaw = Math.atan2(FALL[0] - s.pos.x, FALL[1] - s.pos.z); g.snapCam = true;
    const tu = g.spawn('tura', FALL[0] + 1.6, FALL[1] + 1.2, { face: FALL, pose: 'slump' }); const cr = pass ? null : cutReed(g, FALL[0] - 0.8, FALL[1] + 0.4);
    await g.ui.fade(0, 1.6); g.objective('D08.Close.Obj', 'D08.Close.Fallback'); g.say('D08.Close.Manika.01').catch(() => { }); await g.reach(FALL[0] + 2.6, FALL[1] + 2.6, { radius: 2.2, prompt: 'Speak to Tura' }); await g.until(() => !g.speaker);
    g.control = false; tu.setPose('stand'); tu.face(s.pos.x, s.pos.z); s.face(tu.pos.x, tu.pos.z); g.twoShot(s, tu, { dist: 3.2 }); await g.sayAll(['D08.Close.Tura.01', 'D08.Close.Manika.02', pass ? 'D08.Close.Tura.Pass' : 'D08.Close.Tura.Sign', pass ? 'D08.Close.Manika.Pass' : 'D08.Close.Manika.Sign']);
    if (cr) g.shot([cr.position.x + 1.4, cr.position.y + 1.0, cr.position.z + 2.2], [cr.position.x, cr.position.y + 0.9, cr.position.z], { fov: 32 }); await g.sayAll(['D08.Close.Manika.03', 'D08.Close.Manika.04']); await g.wait(1.0); g.endShot(); await g.ui.fade(1, 1.8); g.control = true; core.complete('ended');
  }
};

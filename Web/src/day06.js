// Day 6 staging: "Where Bhima Went", played as Dhrishtadyumna. Every result is written by the C++ campaign core.
// The chapter's rule: follow what Bhima broke into the Kaurava lines, and keep his driver Visoka beside you. If you outpace him he stops.
import * as THREE from 'three';
import { V, P, ground, core, t } from './game.js';
import { Chariot } from './actors.js';

const START = [34, 62], CAR = [30, 36], T1 = [20, -4], T2 = [42, -38], T3 = [26, -68], BHIMA = [34, -90];
function commander(g, x, z, face) { const s = g.playAs('dhrishtadyumna', x, z); s.pos.set(x, ground(x, z), z); if (face) s.face(...face); s.setPose('stand'); g.camDist = 4.8; (g.dayProps ||= []).push(() => { g.camDist = 4.4; }); return s; }
const prop = (g, o) => { g.scene.add(o); (g.dayProps ||= []).push(() => g.scene.remove(o)); return o; };
// a car thrown on its side, the pole struck through
// the field around the scene: standing companies, tipped carts and men lying where they fell, so the ground is not bare
function dress(g, tag, comps, carts, dead) { const keep = [];
  comps.forEach(([x, z, n, face, role], c) => { for (let j = 0; j < n; j++) { const h = g.spawn(tag + c + '_' + j, x + (j % 4) * 1.7, z + Math.floor(j / 4) * 1.6 + (j % 2) * 0.4, { face, role }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.spearProp.userData.upright = true; h.setPose('spear'); h.grip = { r: 1 }; } });
  carts.forEach(([x, z, yaw, tip]) => { const c = g.world.cart(x, z, yaw, !!tip); g.scene.add(c); keep.push(c); });
  dead.forEach(([x, z, yaw, role], i) => { const h = g.spawn(tag + 'd' + i, x, z, { role }); h.yaw = yaw; h.setPose('lie'); h.pitch = -Math.PI / 2; keep.push(h); });
  (g.dayProps ||= []).push(() => { for (const o of keep) { if (o.isObject3D) g.scene.remove(o); else { o.pitch = 0; } } }); }
const field6 = g => { dress(g, 'f6', [[14, 30, 8, [20, -60], 'guard'], [40, 26, 8, [40, -60], 'guard'], [2, -30, 8, [30, -20], 'rival'], [58, -14, 8, [30, -20], 'rival'], [4, -76, 8, BHIMA, 'rival'], [56, -70, 8, BHIMA, 'rival'], [28, -108, 12, BHIMA, 'rival']],
      [[12, 8, 1.1, 1], [36, -18, 2.6, 1], [50, -50, 0.4, 1], [18, -52, 4.2]], [[24, 10, 0.5, 'guard'], [30, -12, 2.2, 'rival'], [36, -24, 4.4, 'rival'], [44, -46, 1.0, 'rival'], [33, -56, 3.1, 'rival'], [22, -62, 5.3, 'guard'], [30, -80, 0.9, 'rival'], [38, -84, 2.8, 'rival']]);
  g.melee('m6', [[10, -2, 0.3], [30, -8, 1.2], [29, -20, 2.2], [45, -30, 0.8], [36, -46, 1.6], [42, -52, 2.7], [20, -62, 0.5], [34, -72, 1.9], [26, -84, 1.0], [42, -86, 2.4]]);
  const W = g.world, sk = (x, z) => Math.hypot(x - CAR[0], z - CAR[1]) < 9 || Math.hypot(x - START[0], z - START[1]) < 7;
  // the Kaurava host stands the whole depth of the trail, and Bhima's way through it is the gap he left
  const path = [CAR, T1, T2, T3, BHIMA, [34, -112]], seg = (x, z, a, b) => { const dx = b[0] - a[0], dz = b[1] - a[1], u = Math.max(0, Math.min(1, ((x - a[0]) * dx + (z - a[1]) * dz) / (dx * dx + dz * dz))); return Math.hypot(x - a[0] - u * dx, z - a[1] - u * dz); };
  const lane = (x, z) => path.some((p, i) => i && seg(x, z, path[i - 1], p) < 7.5 + Math.sin(x * 0.9 + z * 0.6) * 1.5) || Math.hypot(x - BHIMA[0], z - BHIMA[1]) < 13;
  const off = [W.dayRanks(W.hostBlock(-40, 110, 46, 7, Math.PI, sk), 0xb0623a, 0xb08a4a), W.dayRanks(W.hostBlock(-14, 84, -8, 38, 0, lane), 0x5a6478, 0x8a8f98)]; (g.dayProps ||= []).push(() => off.forEach(f => f())); };
function wreckedCar(g, [x, z]) {
  const c = new Chariot({ horses: 0, canopy: false }), y = ground(x, z); const w = new THREE.Group(); w.position.set(x, y + 0.7, z); w.rotation.y = 0.9; c.group.rotation.z = 1.45; if (c.banner) c.banner.visible = false; w.add(c.group); prop(g, w);
  const m = new THREE.MeshStandardMaterial({ color: 0x4a3220, roughness: 0.9 }), raw = new THREE.MeshStandardMaterial({ color: 0xc9a878, roughness: 0.95 });
  for (const [dx, dz, ry, len] of [[2.2, 1.4, 0.5, 1.9], [3.6, 2.6, -0.3, 1.5]]) { const p = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.055, len, 10).rotateZ(Math.PI / 2), m); p.position.set(x + dx, ground(x + dx, z + dz) + 0.06, z + dz); p.rotation.y = ry; p.castShadow = true; prop(g, p);
    const e = new THREE.Mesh(new THREE.ConeGeometry(0.055, 0.16, 7).rotateZ(-Math.PI / 2), raw); e.position.set(len / 2 + 0.05, 0, 0); p.add(e); }
}
// a broken spear standing in the ground with a strip of red sash knotted on it
function sashSpear(g, [x, z]) {
  const y = ground(x, z), s = new THREE.Group(), sh = new THREE.Mesh(new THREE.CylinderGeometry(0.016, 0.02, 1.25, 8), new THREE.MeshStandardMaterial({ color: 0x5a4028, roughness: 0.85 })); sh.position.y = 0.6; sh.castShadow = true; s.add(sh);
  const geo = new THREE.PlaneGeometry(0.11, 0.8, 2, 14), pa = geo.attributes.position; for (let i = 0; i < pa.count; i++) { const v = (0.4 - pa.getY(i)) / 0.8; pa.setXYZ(i, pa.getX(i) * (1 - 0.45 * v) * (0.35 + Math.min(1, v * 5) * 0.65) + Math.sin(v * 5 + 1) * 0.03, 0.4 - v * 0.5 - v * v * 0.14, 0.02 + Math.sin(v * 9) * 0.03 * v + v * v * 0.3); } geo.computeVertexNormals();
  const cl = new THREE.Mesh(geo, new THREE.MeshStandardMaterial({ color: 0x6e1410, roughness: 1, side: THREE.DoubleSide })); cl.position.set(0, 0.72, 0.02); cl.castShadow = true; s.add(cl);
  const kn = new THREE.Mesh(new THREE.TorusGeometry(0.03, 0.016, 6, 12), cl.material); kn.rotation.x = Math.PI / 2; kn.position.y = 1.1; s.add(kn);
  s.position.set(x, y, z); s.rotation.set(0.16, 0.6, -0.1); prop(g, s); g.spearSash = cl; return s;
}

export const beats = {
  async 'D06.Open'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 0.9; g.sound.mood({ wind: 0.12, crowd: 0.12, drone: 0.04 }); g.placeChariot(CAR[0], CAR[1], Math.PI); field6(g);
    const s = commander(g, START[0], START[1], CAR), v = g.spawn('visoka', CAR[0] + 2.4, CAR[1] + 1.2, { face: [CAR[0], -60] }); g.camYaw = Math.PI; g.snapCam = true;
    g.objective('D06.Open.Obj', 'D06.Open.Fallback'); g.say('D06.Open.Dhrishta.01').catch(() => { }); await g.reach(CAR[0] + 3.4, CAR[1] + 3.4, { radius: 2.4, prompt: 'Speak to the driver' }); await g.until(() => !g.speaker);
    g.control = false; v.face(s.pos.x, s.pos.z); s.face(v.pos.x, v.pos.z); g.twoShot(s, v, { dist: 3.4 }); await g.sayAll(['D06.Open.Visoka.01', 'D06.Open.Dhrishta.02', 'D06.Open.Visoka.02', 'D06.Open.Visoka.03']);
    g.endShot(); v.face(CAR[0], -60); g.shot([CAR[0] + 6, ground(...CAR) + 1.9, CAR[1] + 7], [T1[0], ground(...T1) + 1, T1[1]], { fov: 40 }); await g.sayAll(['D06.Open.Dhrishta.03', 'D06.Open.Visoka.04', 'D06.Open.Dhrishta.04']); g.endShot(); g.control = true; core.complete('arrived');
  },
  async 'D06.Turn'(g) {
    g.resetStage(); g.world.setSky('battle', 0); g.world.dustAmount = 1.0; g.sound.mood({ wind: 0.14, crowd: 0.2, drone: 0.06 }); g.placeChariot(CAR[0], CAR[1], Math.PI);
    const s = commander(g, CAR[0] + 3, CAR[1] - 3, T1), v = g.spawn('visoka', CAR[0] + 4.4, CAR[1] - 2.2, { face: T1 }); g.camYaw = Math.PI; g.snapCam = true;
    field6(g); wreckedCar(g, T1); const el = g.elephant(T2[0], T2[1], { face: [T2[0] - 20, T2[1] + 30] }); el.fall = 1; el.fallK = 1; sashSpear(g, T3);
    const bh = g.spawn('bhima', ...BHIMA, { face: T3 }); if (!bh.maceProp) bh.maceProp = g.give(bh, 'mace'); bh.grip = { r: 1 }; bh.setPose('stand');
    await g.ui.fade(0, 1.2);
    // Visoka keeps to the commander's left shoulder while he is near; left behind, he stops where he is and will not come on alone
    let on = true, stopped = false, strays = 0; (async () => { let T = 0; try { while (on) { const dt = await g.frame(); T += dt; if (!g.control) continue;
      const d = Math.hypot(s.pos.x - v.pos.x, s.pos.z - v.pos.z);
      if (!stopped && d > 12) { stopped = true; strays++; v.walkTo = null; v.speed = 0; v.setPose('slump'); g.sound.bell(0, 660); g.objective('D06.Turn.Obj.Back', 'D06.Turn.Fallback'); g.say('D06.Turn.Visoka.Wait').catch(() => { }); }
      else if (stopped && d < 3.5) { stopped = false; v.setPose('stand'); g.objective('D06.Turn.Obj', 'D06.Turn.Fallback'); g.say('D06.Turn.Dhrishta.Wait').catch(() => { }); }
      if (!stopped) { const y = s.yaw ?? 0, tx = s.pos.x - Math.cos(y) * 1.3 - Math.sin(y) * 0.5, tz = s.pos.z + Math.sin(y) * 1.3 - Math.cos(y) * 0.5, dd = Math.hypot(tx - v.pos.x, tz - v.pos.z); if (dd > 0.9) v.walkTo = { x: tx, z: tz, speed: dd > 5 ? 3.4 : dd > 2 ? 2.6 : 1.4 }; else if (!v.walkTo) v.face(s.pos.x - Math.sin(y) * 8, s.pos.z - Math.cos(y) * 8); }
    } } catch { } })();
    const go = async (p, off, prompt) => { for (;;) { g.objective('D06.Turn.Obj', 'D06.Turn.Fallback'); const tx = p[0] + off[0], tz = p[1] + off[1]; g.marker.position.set(tx, ground(tx, tz), tz);
      for (;;) { await g.frame(); g.marker.visible = !stopped; g.navTarget = stopped ? V(v.pos.x, 0, v.pos.z) : V(tx, 0, tz); const near = Math.hypot(s.pos.x - tx, s.pos.z - tz) < 2.4 && !stopped && Math.hypot(s.pos.x - v.pos.x, s.pos.z - v.pos.z) < 6;
        if (near) { g.ui.setPrompt('interact', prompt); if (g.input.consume('interact')) { g.marker.visible = false; g.navTarget = null; g.ui.setPrompt(); return; } } else g.ui.setPrompt(); } } };
    const read = async (p, off, keys, cam) => { await go(p, off, 'Ask Visoka to read it'); await g.until(() => !g.speaker); g.control = false; v.walkTo = null; s.face(...p); v.face(...p); g.shot(...cam); await g.sayAll(keys); g.endShot(); g.control = true; };
    try {
      await read(T1, [3.2, 3.6], ['D06.Turn.Trace1.Dhrishta', 'D06.Turn.Trace1.Visoka'], [[T1[0] + 6.5, ground(...T1) + 1.7, T1[1] + 7.5], [T1[0] + 1, ground(...T1) + 0.8, T1[1]], { fov: 40 }]);
      await read(T2, [-3.6, 5.4], ['D06.Turn.Trace2.Dhrishta', 'D06.Turn.Trace2.Visoka'], [[T2[0] - 8, ground(...T2) + 2.2, T2[1] + 10.5], [T2[0], ground(...T2) + 1.3, T2[1]], { fov: 42 }]);
      await read(T3, [1.4, 2.2], ['D06.Turn.Trace3.Dhrishta', 'D06.Turn.Trace3.Visoka', 'D06.Turn.Dhrishta.Near'], [[T3[0] + 2.6, ground(...T3) + 1.5, T3[1] + 4.6], [T3[0], ground(...T3) + 0.9, T3[1]], { fov: 36 }]);
      g.objective('D06.Turn.Obj.Bhima', 'D06.Turn.Fallback'); await go(BHIMA, [-1.2, 3.2], 'Speak to Bhima'); await g.until(() => !g.speaker); on = false; g.control = false; v.walkTo = null;
      v.pos.set(BHIMA[0] + 1.8, ground(BHIMA[0] + 1.8, BHIMA[1] + 3.6), BHIMA[1] + 3.6); bh.face(s.pos.x, s.pos.z); s.face(...BHIMA); v.face(...BHIMA); g.twoShot(s, bh, { dist: 3.8 }); await g.sayAll(['D06.Turn.Bhima.01', 'D06.Turn.Dhrishta.Found', 'D06.Turn.Bhima.02']);
      g.twoShot(bh, v, { dist: 3.6 }); await g.sayAll(['D06.Turn.Visoka.05', 'D06.Turn.Bhima.03']); g.endShot();
      const pick = await g.choose('Two men remember one order', [{ id: 'believed_driver', text: t('D06.Turn.Choice.Driver'), note: t('D06.Turn.Choice.Driver.Note') }, { id: 'believed_bhima', text: t('D06.Turn.Choice.Bhima'), note: t('D06.Turn.Choice.Bhima.Note') }]); g.control = false;
      const D = pick === 'believed_driver'; g.twoShot(s, D ? v : bh, { dist: 3.6 }); await g.sayAll(D ? ['D06.Turn.Dhrishta.Driver', 'D06.Turn.Bhima.Driver', 'D06.Turn.Visoka.Driver'] : ['D06.Turn.Dhrishta.Bhima', 'D06.Turn.Visoka.Bhima', 'D06.Turn.Bhima.Bhima']);
      g.endShot(); await g.ui.fade(1, 1.4); g.control = true; core.complete(pick);
    } finally { on = false; g.navTarget = null; g.marker.visible = false; }
  },
  async 'D06.Close'(g) {
    g.resetStage(); g.world.setSky('dusk', 0); g.world.dustAmount = 0.3; g.sound.mood({ wind: 0.08, crowd: 0.03, drone: 0.14 }); g.populateCamp(); g.placeChariot(P.chariot[0], P.chariot[1], 0);
    const s = commander(g, P.ila[0] + 3, P.ila[1] + 9, P.ila), ila = g.spawn('ila', P.ila[0], P.ila[1], { face: [P.ila[0] + 0.3, P.ila[1] - 2], pose: 'work' }); g.camYaw = Math.atan2(P.ila[0] - s.pos.x, P.ila[1] - s.pos.z); g.snapCam = true;
    await g.ui.fade(0, 1.6); g.objective('D06.Close.Obj'); await g.reach(P.ila[0] - 0.4, P.ila[1] + 1.5, { radius: 2, prompt: 'Speak to Ila' }); g.control = false; ila.setPose('stand'); ila.face(s.pos.x, s.pos.z); s.face(...P.ila); g.twoShot(s, ila, { dist: 3.2 });
    const D = (core.state().values || {})['D06.Account'] === 'believed_driver'; await g.sayAll(['D06.Close.Ila.01', D ? 'D06.Close.Ila.Driver' : 'D06.Close.Ila.Bhima', 'D06.Close.Dhrishta.01', 'D06.Close.Ila.02']); g.endShot(); await g.ui.fade(1, 1.6); g.control = true; core.complete('ended');
  },
};

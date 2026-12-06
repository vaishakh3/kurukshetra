// Day 4 staging: "Another Sky", played as Bhima and closed as Arjuna. Every result is written by the C++ campaign core.
// The chapter's rule: when Ghatotkacha comes, the look of the ground lies (scale, distance, shadow); Vasu's drum and Mitra's lamp do not.
import * as THREE from 'three';
import { V, P, ground, core, t } from './game.js';

const HINTS = { tusk: 'The ground shakes before the tusks come', trunk: 'The trunk swings wide: go under it', open: 'Strike when the head comes down' };
const COOK = [20, 240], RISE = [78, 52], VASU = [70, 66], MITRA = [92, 60], FOE = [80, 14];
const at = (h, p, d = 2.4) => Math.hypot(h.pos.x - p[0], h.pos.z - p[1]) < d;
function bhima(g, x, z, face) { const b = g.playAs('bhima', x, z); if (g.fresh || !b.maceProp) { b.pos.set(x, ground(x, z), z); if (face) b.face(...face); } if (!b.maceProp) b.maceProp = g.give(b, 'mace', true); b.grip = { r: 1 }; b.setPose('stand'); g.camDist = 5.2; return b; }
// the rise: the drummer, the lamp on its pole, a few of Bhima's men, and the elephants below
function stage(g) {
  if (g.d4) return g.d4; const d = g.d4 = { extra: [] };
  d.vasu = g.spawn('vasu', ...VASU, { face: FOE }); d.mitra = g.spawn('mitra', ...MITRA, { face: FOE }); d.mitra.setPose('spear'); d.mitra.grip = { r: 1 };
  { const y = ground(...VASU), dr = new THREE.Mesh(new THREE.CylinderGeometry(0.34, 0.26, 0.62, 18), new THREE.MeshStandardMaterial({ color: 0x6a3a1c, roughness: 0.7 })), skin = new THREE.Mesh(new THREE.CircleGeometry(0.33, 18), new THREE.MeshStandardMaterial({ color: 0xe0cfa8, roughness: 0.9 })); skin.rotation.x = -Math.PI / 2; skin.position.y = 0.315; dr.add(skin); dr.position.set(VASU[0], y + 0.31, VASU[1] - 0.55); dr.castShadow = true; g.scene.add(dr); d.extra.push(dr); d.drum = dr; }
  { const y = ground(...MITRA), pole = new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.04, 4.2, 8), new THREE.MeshStandardMaterial({ color: 0x4a3120, roughness: 0.8 })), lamp = new THREE.Mesh(new THREE.SphereGeometry(0.16, 12, 10), new THREE.MeshBasicMaterial({ color: 0xffd27a, fog: false })), li = new THREE.PointLight(0xffb050, 9, 16, 1.8), halo = new THREE.Mesh(new THREE.SphereGeometry(0.5, 12, 10), new THREE.MeshBasicMaterial({ color: 0xffb040, fog: false, transparent: true, opacity: 0.22, depthWrite: false }));
    lamp.position.set(0.42, 1.62, 0); lamp.scale.set(0.45, 0.8, 0.45); li.position.y = 0.1; halo.visible = false; lamp.add(li, halo);
    { const c = document.createElement('canvas'); c.width = c.height = 128; const x = c.getContext('2d'), gr = x.createRadialGradient(64, 64, 0, 64, 64, 64); gr.addColorStop(0, 'rgba(255,214,140,0.85)'); gr.addColorStop(0.18, 'rgba(255,170,70,0.38)'); gr.addColorStop(0.5, 'rgba(255,140,40,0.10)'); gr.addColorStop(1, 'rgba(255,120,30,0)'); x.fillStyle = gr; x.fillRect(0, 0, 128, 128);
      const sp = new THREE.Sprite(new THREE.SpriteMaterial({ map: new THREE.CanvasTexture(c), blending: THREE.AdditiveBlending, depthWrite: false, fog: false, transparent: true })); sp.scale.set(5.2, 2.9, 1); lamp.add(sp); } pole.add(lamp);
    {   // a signal lamp: an iron arm bracketed off the pole head, three chains, and a bronze oil bowl with the flame standing in it
      const iron = new THREE.MeshStandardMaterial({ color: 0x2a2624, roughness: 0.6, metalness: 0.8 }), bronze = new THREE.MeshStandardMaterial({ color: 0x9a6f30, roughness: 0.42, metalness: 1 });
      const arm = new THREE.Mesh(new THREE.CylinderGeometry(0.016, 0.02, 0.5, 8), iron); arm.rotation.z = Math.PI / 2; arm.position.set(0.22, 2.02, 0); pole.add(arm);
      const brace = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, 0.42, 6), iron); brace.rotation.z = Math.PI / 2 + 0.85; brace.position.set(0.15, 1.87, 0); pole.add(brace);
      const cap = new THREE.Mesh(new THREE.ConeGeometry(0.06, 0.12, 10), bronze); cap.position.y = 2.16; pole.add(cap);
      const bowl = new THREE.Mesh(new THREE.LatheGeometry([[0, 0], [0.05, 0.004], [0.11, 0.035], [0.14, 0.085], [0.132, 0.1], [0.1, 0.06], [0, 0.04]].map(v => new THREE.Vector2(v[0], v[1])), 20), bronze); bowl.position.set(0.42, 1.48, 0); bowl.castShadow = true; pole.add(bowl);
      for (let i = 0; i < 3; i++) { const a = i * 2.094, c = new THREE.Mesh(new THREE.CylinderGeometry(0.004, 0.004, 0.46, 4), iron); c.position.set(0.42 + Math.cos(a) * 0.066, 1.80, Math.sin(a) * 0.066); c.rotation.set(-Math.sin(a) * 0.28, 0, Math.cos(a) * 0.28); pole.add(c); }
    } pole.position.set(MITRA[0] + 0.3, y + 2.1, MITRA[1] - 0.1); g.scene.add(pole); d.extra.push(pole); d.lamp = lamp; }
  d.men = []; for (let i = 0; i < 7; i++) { const x = RISE[0] - 9 + i * 3, z = RISE[1] + 5 + (i % 2) * 1.7, h = g.spawn('own' + i, x, z, { face: FOE, role: 'guard' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.setPose('spear'); d.men.push(h); }
  // the rest of his division on both shoulders of the rise, so he does not hold it alone on bare ground
  for (const sd of [-1, 1]) { for (let j = 0; j < 9; j++) { const h = g.spawn('wing' + (sd > 0 ? 'r' : 'l') + j, RISE[0] + sd * (11 + (j % 3) * 1.8), RISE[1] - 6 + Math.floor(j / 3) * 1.7 + (j % 3) * 0.5, { face: FOE, role: 'guard' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.setPose('spear'); d.men.push(h); } const c = g.world.cart(RISE[0] + sd * 19, RISE[1] + 2 + sd * 3, sd * 0.9, sd > 0); g.scene.add(c); d.extra.push(c); }
  d.els = [[66, 10], [80, 4], [94, 12]].map(([x, z], i) => g.elephant(x, z, { face: [RISE[0], RISE[1] + 40], scale: i === 1 ? 1.1 : 1, rider: 'kalinga' + (7 + i) }));
  d.foes = []; for (let i = 0; i < 8; i++) { const x = FOE[0] - 14 + i * 4, z = FOE[1] - 8 - (i % 2) * 2, h = g.spawn('foe' + i, x, z, { face: RISE, role: 'rival' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.setPose('spear'); d.foes.push(h); }
  (g.dayProps ||= []).push(() => { for (const o of d.extra) g.scene.remove(o); g.moveScale = 1; g.camDist = 4.4; g.fovWarp = 0; const gh = g.cast.ghatotkacha; if (gh) { gh.model.scale.setScalar(gh.scale0 || gh.scale); } g.d4 = null; });
  return d;
}
function ghat(g, x, z, face, k = 1) { const h = g.spawn('ghatotkacha', x, z, { face }); h.scale0 ||= h.scale; h.model.scale.setScalar(h.scale0 * k); return h; }
// three and one: Vasu's count, louder as you face it and as you close
function count(g, d, on) { let tt = 0, n = 0; const pat = [0, 0.32, 0.64, 1.3]; (async () => { try { while (on()) { const dt = await g.frame(); tt += dt; if (tt >= pat[n % 4] + Math.floor(n / 4) * 2.6) { n++; const p = g.player.pos, dx = VASU[0] - p.x, dz = VASU[1] - p.z, dist = Math.hypot(dx, dz), facing = Math.max(0, -(Math.sin(g.camYaw) * dx + Math.cos(g.camYaw) * dz) / (dist || 1)), gain = Math.min(0.5, (0.08 + 0.3 * facing) * 30 / (dist + 12));
      g.sound.tone(n % 4 === 0 ? 78 : 104, 0.36, { gain, slide: 0.55 }); d.vasu.setPose(n % 2 ? 'work' : 'stand'); d.drum.scale.y = 0.9; setTimeout(() => { d.drum.scale.y = 1; }, 90); } } } catch { } })(); }

export const beats = {
  async 'D04.Open'(g) {
    g.world.setSky('dawn', g.fresh ? 0 : 3); g.world.dustAmount = 0.4; g.sound.mood({ wind: 0.08, crowd: 0.035, drone: 0.08 }); g.populateCamp(); g.placeChariot(P.chariot[0], P.chariot[1], Math.PI);
    const b = bhima(g, COOK[0] + 9, COOK[1] + 7, COOK); g.camYaw = Math.atan2(b.pos.x - COOK[0], b.pos.z - COOK[1]);
    const pot = new THREE.Mesh(new THREE.SphereGeometry(0.42, 16, 12, 0, Math.PI * 2, 0.5, 2.3), new THREE.MeshStandardMaterial({ color: 0x3a2a22, roughness: 0.6, metalness: 0.5, side: THREE.DoubleSide })); pot.position.set(COOK[0], ground(...COOK) + 0.62, COOK[1]); g.scene.add(pot); (g.dayProps ||= []).push(() => g.scene.remove(pot));
    g.objective('D04.Open.Obj', 'D04.Open.Fallback'); await g.reach(COOK[0] + 1.1, COOK[1] + 0.8, { radius: 1.8, prompt: 'Stir the pot' });
    b.face(...COOK); b.setPose('work'); g.control = false; const gh = ghat(g, COOK[0] - 9, COOK[1] - 6, COOK); await g.npcWalk(gh, COOK[0] - 1.5, COOK[1] - 0.6, 2.2); gh.face(b.pos.x, b.pos.z); b.setPose('stand'); b.face(gh.pos.x, gh.pos.z);
    g.twoShot(b, gh, { dist: 6.0, fov: 36, up: 0.25 }); await g.sayAll(['D04.Open.Ghat.01', 'D04.Open.Bhima.01', 'D04.Open.Ghat.02']);
    const pick = await g.choose('', [{ id: 'ate_with_him', text: 'Sit and eat with him.' }, { id: 'sent_him_on', text: 'There is no time. Send him to his men.' }]); g.control = false;
    if (pick === 'ate_with_him') { gh.setPose('sit'); b.setPose('sit'); await g.sayAll(['D04.Open.Bhima.02', 'D04.Open.Ghat.03', 'D04.Open.Bhima.03']); gh.setPose('stand'); b.setPose('stand'); }
    await g.sayAll(['D04.Open.Ghat.04', 'D04.Open.Bhima.04']); g.endShot(); g.control = true; gh.walkTo = { x: COOK[0] - 30, z: COOK[1] - 20, speed: 2.4 }; await g.ui.fade(1, 1.2); core.complete(pick);
  },
  async 'D04.Rise'(g) {
    g.world.setSky('battle', 0); g.world.dustAmount = 0.8; g.sound.mood({ wind: 0.1, crowd: 0.15, drone: 0 }); const d = stage(g), b = bhima(g, RISE[0], RISE[1] + 9, FOE); b.pos.set(RISE[0], ground(RISE[0], RISE[1] + 9), RISE[1] + 9); g.camYaw = Math.PI; g.snapCam = true; g.cast.ghatotkacha && (g.cast.ghatotkacha.group.visible = false);
    await g.ui.fade(0, 1.2); g.objective('D04.Rise.Obj'); let on = true; count(g, d, () => on);
    try { await g.sayAll(['D04.Rise.Vasu.01', 'D04.Rise.Mitra.01', 'D04.Rise.Bhima.01']); g.objective('D04.Rise.Obj.Go'); d.els.forEach((e, i) => { e.walkTo = { x: RISE[0] - 8 + i * 8, z: RISE[1] - 10, speed: 1.6 }; }); g.sound.trumpet(0.16);
      await g.reach(RISE[0], RISE[1] - 4, { radius: 3, auto: true }); g.objective('D04.Rise.Obj'); await g.say('D04.Rise.Bhima.02'); b.face(d.els[1].pos.x, d.els[1].pos.z);
      const beat = (i, k) => { const e = d.els[Math.min(2, i >> 1)]; if (k === 'cue') { g.sound.drum(0); if (i % 2 === 0) { e.rear = 0.6; g.sound.trumpet(0.12); } else { b.setPose('windup'); e.swing = 1; } } else if (k === 'window') { if (i % 2 === 0) { e.rear = 0; g.shake = 0.4; g.sound.thud(); } } else { if (i % 2) { b.setPose('strike'); g.sound.thud(); g.shake = 0.3; e.swing = 0; if (k !== 'missed') { if (i === 3) e.fall = 1; else e.walkTo = { x: e.pos.x + (i === 1 ? -30 : 30), z: e.pos.z - 50, speed: 3 }; } setTimeout(() => b.setPose('stand'), 500); } } };
      const r = await g.exchange([{ cue: 'tusk', answer: 'brace', anticipationMs: 1400 }, { cue: 'open', answer: 'act', anticipationMs: 1100 }, { cue: 'trunk', answer: 'evade', anticipationMs: 1100 }, { cue: 'open', answer: 'act', anticipationMs: 950 }, { cue: 'tusk', answer: 'brace', partial: 'evade', anticipationMs: 900 }, { cue: 'open', answer: 'act', anticipationMs: 850 }], { hints: HINTS, onBeat: beat, allowSkip: true });
      const clean = !r.skipped && r.staggers === 0; await g.say(clean ? 'D04.Rise.Bhima.Clean' : 'D04.Rise.Bhima.Rough'); g.world.setSky('dusk', 5); for (const f of d.foes) f.walkTo = { x: f.pos.x, z: f.pos.z + 22, speed: 2 }; await g.say('D04.Rise.Bhima.03', { hold: 0.6 }); core.complete(clean ? 'held_clean' : 'held_rough'); } finally { on = false; }
  },
  async 'D04.Sky'(g) {
    const d = stage(g), b = bhima(g, RISE[0], RISE[1] - 4, FOE); if (g.fresh) { g.world.setSky('dusk', 0); for (const f of d.foes) f.pos.z += 22; d.els[1].fall = 1; }
    g.world.dustAmount = 1; g.sound.mood({ wind: 0.16, crowd: 0.05, drone: 0.2 }, 2); g.control = false;
    // he comes when he is thought of: first a son at his father's shoulder, then the sky is his
    const gh = ghat(g, b.pos.x - 1.6, b.pos.z - 1.2, [b.pos.x, b.pos.z]); b.face(gh.pos.x, gh.pos.z); g.sound.bell(0, 220); g.twoShot(b, gh, { dist: 6.0, fov: 36, up: 0.3 }); await g.say('D04.Sky.Ghat.01'); g.endShot();
    g.world.setSky('other', 5); gh.walkTo = { x: FOE[0], z: FOE[1] + 26, speed: 3 }; let on = true, T = 0; const still = g.s.reduceMotion;
    (async () => { try { while (on) { const dt = await g.frame(); T += dt; const k = Math.min(1, T / 6); gh.model.scale.setScalar(gh.scale0 * (1 + 2.6 * k * k)); g.fovWarp = still ? 0 : Math.sin(T * 0.55) * 16 * k; g.camDist = 5.2 + (still ? 0 : Math.sin(T * 0.4 + 1) * 2.2 * k); g.moveScale = 0.72 + 0.2 * Math.sin(T * 0.55);
      if (T > 6 && !gh.walkTo) { gh.setPose(Math.sin(T * 1.3) > 0 ? 'strike' : 'windup'); } } } catch { } })(); count(g, d, () => on);
    try { g.shot([b.pos.x + 2.5, b.pos.y + 0.6, b.pos.z + 6], [FOE[0], b.pos.y + 4.5, FOE[1] + 26], { fov: 46 }); g.sound.trumpet(0.2); for (const e of d.els) if (!e.fall) e.walkTo = { x: e.pos.x * 1.2, z: -90, speed: 3.4 }; await g.sayAll(['D04.Sky.Bhima.01', 'D04.Sky.Ghat.02']); g.endShot(); g.control = true;
      // no marker on the ground: the drum, then the lamp
      g.objective('D04.Sky.Obj', 'D04.Sky.Fallback'); b.pos.set(RISE[0] + 14, 0, RISE[1] - 16); g.camYaw = 0.6; await g.say('D04.Sky.Bhima.02'); g.navTarget = V(VASU[0], 0, VASU[1] + 1.4); g.ui.setPrompt();
      await g.until(() => at(b, [VASU[0], VASU[1] + 1.4])); g.navTarget = null; g.control = false; d.vasu.face(b.pos.x, b.pos.z); b.face(d.vasu.pos.x, d.vasu.pos.z); g.twoShot(b, d.vasu, { dist: 3.4 }); await g.sayAll(['D04.Sky.Vasu.01', 'D04.Sky.Bhima.03']); g.endShot(); g.control = true;
      g.objective('D04.Sky.Obj.Lamp', 'D04.Sky.Fallback.Lamp'); g.navTarget = V(MITRA[0] - 1.2, 0, MITRA[1] + 0.8); await g.until(() => at(b, [MITRA[0] - 1.2, MITRA[1] + 0.8])); g.navTarget = null; g.control = false; d.mitra.face(b.pos.x, b.pos.z); b.face(d.mitra.pos.x, d.mitra.pos.z); g.twoShot(b, d.mitra, { dist: 3.4 }); await g.sayAll(['D04.Sky.Mitra.01', 'D04.Sky.Bhima.04']); g.endShot();
      for (const f of d.foes) f.walkTo = { x: f.pos.x + (f.pos.x - FOE[0]) * 0.6, z: -120, speed: 4.2 }; g.shot([RISE[0] + 3, ground(...RISE) + 1.2, RISE[1] + 10], [FOE[0], ground(...FOE) + 5, FOE[1] + 20], { fov: 44 }); g.sound.conch(0, 262, 1.6); await g.say('D04.Sky.Ghat.03', { hold: 0.8 }); g.endShot(); await g.ui.fade(1, 1.4); } finally { on = false; g.navTarget = null; g.fovWarp = 0; g.moveScale = 1; g.camDist = 5.2; }
    g.control = true; core.complete('found_both');
  },
  async 'D04.Farewell'(g) {
    g.world.setSky('dusk', 0); g.world.dustAmount = 0.4; g.sound.mood({ wind: 0.1, crowd: 0.03, drone: 0.1 }); const d = stage(g), b = bhima(g, MITRA[0] - 1.2, MITRA[1] + 0.8, RISE); b.pos.set(MITRA[0] - 1.2, ground(MITRA[0] - 1.2, MITRA[1] + 0.8), MITRA[1] + 0.8); g.fovWarp = 0; g.moveScale = 1;
    for (const f of d.foes) f.group.visible = false; for (const e of d.els) if (!e.fall) { e.group.visible = false; if (e.rider) e.rider.group.visible = false; } const gh = ghat(g, RISE[0], RISE[1] - 4, [b.pos.x, b.pos.z]); g.camYaw = Math.atan2(b.pos.x - gh.pos.x, b.pos.z - gh.pos.z); g.snapCam = true;
    await g.ui.fade(0, 1.4); g.objective('D04.Farewell.Obj'); g.say('D04.Farewell.Bhima.01').catch(() => { }); await g.reach(RISE[0] + 1.6, RISE[1] - 2.8, { radius: 2.2, prompt: 'Speak to your son' }); await g.until(() => !g.speaker);
    g.control = false; gh.face(b.pos.x, b.pos.z); b.face(gh.pos.x, gh.pos.z); g.twoShot(b, gh, { dist: 6.0, fov: 36, up: 0.25 }); await g.sayAll(['D04.Farewell.Ghat.01', 'D04.Farewell.Bhima.02', 'D04.Farewell.Ghat.02', 'D04.Farewell.Ghat.03']);
    gh.walkTo = { x: gh.pos.x - 3, z: gh.pos.z - 5, speed: 1.2 };
    const pick = await g.choose('He is already turning to go', [{ id: 'called_back', text: t('D04.Farewell.Choice.Called'), note: t('D04.Farewell.Choice.Called.Note') }, { id: 'let_him_go_laughing', text: t('D04.Farewell.Choice.Laugh'), note: t('D04.Farewell.Choice.Laugh.Note') }]); g.control = false;
    if (pick === 'called_back') { gh.walkTo = null; gh.speed = 0; gh.face(b.pos.x, b.pos.z); await g.say('D04.Farewell.Bhima.Called'); b.pos.set(gh.pos.x + 0.3, gh.pos.y, gh.pos.z + 0.3); b.face(gh.pos.x, gh.pos.z); gh.face(b.pos.x, b.pos.z); b.setPose('stand'); gh.setPose('stand'); b.lean = 8; gh.lean = 14; { const v = [0, 1, 2, 3].map(() => new THREE.Vector3()); if (b.maceProp) b.maceProp.visible = false; b.grip = null; b.reach = { l: () => gh.at(-0.21, 1.10, -0.06, v[0]), r: () => gh.at(0.21, 0.98, -0.06, v[1]) }; gh.reach = { l: () => b.at(-0.19, 1.36, -0.10, v[2]), r: () => b.at(0.19, 1.18, -0.10, v[3]) }; } b.lookYaw = 0.9; g.twoShot(b, gh, { dist: 5.8, fov: 34, up: -0.5, close: true }); await g.wait(2.2); await g.say('D04.Farewell.Ghat.Called'); b.reach = gh.reach = null; b.lookYaw = 0; b.lean = gh.lean = 0; if (b.maceProp) b.maceProp.visible = true; b.grip = { r: 1 }; b.pos.set(gh.pos.x + 0.9, gh.pos.y, gh.pos.z + 0.9); }
    else { await g.say('D04.Farewell.Bhima.Laugh'); gh.walkTo = null; gh.speed = 0; gh.face(b.pos.x, b.pos.z); await g.say('D04.Farewell.Ghat.Laugh'); }
    gh.walkTo = { x: gh.pos.x - 20, z: gh.pos.z - 50, speed: 2.2 }; b.face(gh.pos.x - 20, gh.pos.z - 50); g.shot([gh.pos.x - 7.5, gh.pos.y + 1.5, gh.pos.z - 5.5], [b.pos.x, b.pos.y + 1.45, b.pos.z], { fov: 24 }); await g.wait(3.2); g.endShot(); await g.ui.fade(1, 1.4); g.control = true; core.complete(pick);
  },
  async 'D04.Close'(g) {
    g.resetStage(); g.world.setSky('dusk', 0); g.world.dustAmount = 0.3; g.sound.mood({ wind: 0.08, crowd: 0.03, drone: 0.14 }); g.populateCamp(); g.placeChariot(P.chariot[0], P.chariot[1], 0); g.placePlayer(P.chariot[0] - 3, P.chariot[1] + 6, 0); g.player.setPose('stand'); g.bow.visible = false; g.fresh = false;
    const ila = g.spawn('ila', P.ila[0], P.ila[1], { face: [P.ila[0] + 0.3, P.ila[1] - 2], pose: 'work' });
    await g.ui.fade(0, 1.6); g.objective('D04.Close.Obj'); await g.reach(P.ila[0] - 0.4, P.ila[1] + 1.3, { prompt: 'Speak to Ila' });
    g.control = false; ila.setPose('stand'); ila.face(g.player.pos.x, g.player.pos.z); g.player.face(ila.pos.x, ila.pos.z); await g.wait(0.5); g.twoShot(g.player, ila, { dist: 3.0, stand: [P.ila[0] - 0.4, P.ila[1] + 1.3], toward: V(0.75, 0, 0.45) });
    await g.sayAll(['D04.Close.Ila.01', 'D04.Close.Arjuna.01', 'D04.Close.Ila.02', 'D04.Close.Ila.03']); g.sound.bell(0, 1560); g.endShot(); await g.ui.fade(1, 1.4); core.complete('heard_roll');
  },
};

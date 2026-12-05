// Day 1 staging. Every result is written by the C++ campaign core (core.complete); this file only stages and listens.
import * as THREE from 'three';
import { V, P, ground, Intent, core, t } from './game.js';
import { channelX } from './world.js';
import { Horse } from './actors.js';

const HINTS = { shoulder: 'His shoulder goes first', step: 'His front foot turns', feint: 'He looks one way — the weight goes the other', lurch: 'The wheels drop', archer: 'He leans before he looses' };
const dist = (a, x, z) => Math.hypot(a.pos.x - x, a.pos.z - z);
const top = (flag, h) => () => flag.position.clone().setY(flag.position.y + h);
function arrow(g, from, to, sec = 0.45) {
  const m = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, 1.1, 4), new THREE.MeshBasicMaterial({ color: 0x2a1a10 })); g.scene.add(m); let e = 0;
  (async () => { try { while (e < sec) { e += await g.frame(); m.position.lerpVectors(from, to, e / sec); m.position.y += Math.sin(e / sec * Math.PI) * 1.2; m.lookAt(to); m.rotateX(Math.PI / 2); } } catch { } g.scene.remove(m); })();
}
async function board(g, prompt = 'Step up behind the wheel') {
  const c = g.chariot, x = c.pos.x + Math.cos(c.yaw) * 1.7 - Math.sin(c.yaw) * 1.5, z = c.pos.z - Math.sin(c.yaw) * 1.7 - Math.cos(c.yaw) * 1.5;
  await g.reach(x, z, { radius: 1.8, prompt }); g.sound.step(0.12); g.mount();
}

export const beats = {
  async 'D01.Knot'(g) {
    g.world.setSky('dawn', g.fresh ? 0 : 3); g.sound.mood({ wind: 0.07, crowd: 0.035, drone: 0.10 }); g.populateCamp();
    const ila = g.spawn('ila', P.ila[0], P.ila[1], { face: [P.ila[0] + 0.3, P.ila[1] - 2], pose: 'work' });
    if (g.fresh) { g.placePlayer(...P.start); g.placeChariot(P.chariot[0], P.chariot[1], Math.PI); g.spawn('nakula', P.yard[0] + 4.5, P.yard[1] + 1.5, { face: P.yard }); }
    g.objective('D01.Knot.Obj', 'D01.Knot.Fallback'); let rang = 0;
    const ring = (async () => { try { while (true) { await g.wait(2.6); if (dist(g.player, ...P.ila) < 26 && rang >= 0) g.sound.bell(0, 1760 + (rang++ % 3) * 190); } } catch { } })();
    await g.reach(P.ila[0] - 0.4, P.ila[1] + 1.3, { prompt: 'Speak to the attendant' }); rang = -1;
    ila.face(g.player.pos.x, g.player.pos.z); g.player.face(ila.pos.x, ila.pos.z); g.control = false; ila.setPose('stand'); await g.wait(0.5); g.twoShot(g.player, ila, { dist: 3.0, stand: [P.ila[0] - 0.4, P.ila[1] + 1.3], toward: V(0.75, 0, 0.45) });
    await g.sayAll(['D01.Knot.Ila.01', 'D01.Knot.Arjuna.01', 'D01.Knot.Ila.02', 'D01.Knot.Ila.03', 'D01.Knot.Ila.04', 'D01.Knot.Arjuna.02', 'D01.Knot.Ila.05']);
    const ask = await g.choose('', [{ id: 'tune', text: t('D01.Knot.Choice.Tune') }, { id: 'face', text: t('D01.Knot.Choice.Face') }]);
    if (ask === 'tune') { await g.say('D01.Knot.Ila.Tune'); g.sound.tune(true); await g.wait(1.6); } else await g.say('D01.Knot.Ila.Face');
    const pr = await g.choose('', [{ id: 'yes', text: t('D01.Knot.Choice.Promise') }, { id: 'no', text: t('D01.Knot.Choice.NoPromise') }]);
    await g.say(pr === 'yes' ? 'D01.Knot.Ila.Promise' : 'D01.Knot.Ila.NoPromise'); if (pr === 'yes') g.sound.bell(0, 1760);
    g.endShot(); g.control = true; ila.setPose('work'); ila.face(P.ila[0] + 0.3, P.ila[1] - 2);
    core.complete(pr === 'no' ? 'no_promise' : ask === 'tune' ? 'promise_tune' : 'promise_face');
  },
  async 'D01.Yard'(g) {
    g.world.setSky('dawn', 0); g.populateCamp(); g.sound.mood({ wind: 0.07, crowd: 0.035, drone: 0.06 });
    if (g.fresh) { g.placePlayer(P.ila[0] - 2, P.ila[1] - 3); g.placeChariot(P.chariot[0], P.chariot[1], Math.PI); g.spawn('ila', P.ila[0], P.ila[1], { face: [P.ila[0] + 0.3, P.ila[1] - 2], pose: 'work' }); }
    const [yx, yz] = P.yard, nak = g.spawn('nakula', yx + 4.5, yz + 1.5, { face: P.yard }), b1 = g.spawn('boy1', yx - 1.2, yz, { face: [yx + 1, yz] }), b2 = g.spawn('boy2', yx + 1.2, yz, { face: [yx - 1, yz] });
    if (!b1.staff) { b1.staff = g.give(b1, 'staff'); b2.staff = g.give(b2, 'staff'); } b1.setPose('spear'); b2.setPose('spear');
    g.objective('D01.Yard.Obj', 'D01.Yard.Fallback'); let spar = true, heard = false, done = null;
    (async () => { try { while (spar) { b1.setPose('windup'); await g.wait(0.8); b1.setPose('strike'); b2.setPose('brace'); if (dist(g.player, yx, yz) < 20) g.sound.burst(0.08, { freq: 900, gain: 0.12 }); await g.wait(0.7); b1.setPose('spear'); b2.setPose('spear'); await g.wait(1.3); } } catch { } })();
    g.marker.position.set(yx, ground(yx, yz), yz + 2.4); g.marker.visible = true;
    while (!done) {
      await g.frame(); const d = dist(g.player, yx, yz + 2.4);
      if (!heard && d < 11) { heard = true; g.say('D01.Yard.Nakula.01').catch(() => { }); }
      if (d < 2.4) { g.ui.setPrompt('interact', 'Step into the ring'); if (g.input.consume('interact')) done = 'practised'; } else g.ui.setPrompt();
      if (dist(g.player, ...P.chariot) < 12) done = 'walked_on';
    }
    g.marker.visible = false; g.ui.setPrompt(); spar = false;
    if (done === 'practised') {
      await g.until(() => !g.speaker); g.control = false; g.player.pos.set(yx + 1.3, ground(yx, yz), yz); g.player.face(yx - 1, yz); b2.walkTo = { x: yx + 3.5, z: yz - 3, speed: 1.6 }; b1.setPose('spear'); b1.face(yx + 1.3, yz);
      g.camYaw = Math.PI / 2 + 2.2; g.camPitch = 0.16; await g.say('D01.Yard.Nakula.02');
      await g.exchange([{ cue: 'shoulder', answer: 'brace', anticipationMs: 1400 }, { cue: 'step', answer: 'evade', anticipationMs: 1300 }, { cue: 'shoulder', answer: 'brace', anticipationMs: 1100 }], { rival: b1, first: true, hints: HINTS, allowSkip: true });
      await g.say('D01.Yard.Nakula.03'); g.control = true;
    }
    core.complete(done);
  },
  async 'D01.Board'(g) {
    g.world.setSky('morning', 60); g.populateCamp();
    if (g.fresh) { g.placePlayer(P.yard[0] + 6, P.yard[1] - 9); g.placeChariot(P.chariot[0], P.chariot[1], Math.PI); }
    g.objective('D01.Board.Obj'); g.marker.visible = false; let said = false;
    const talk = (async () => { try { await g.until(() => dist(g.player, ...P.chariot) < 9); said = true; await g.sayAll(['D01.Board.Krishna.01', 'D01.Board.Arjuna.01', 'D01.Board.Krishna.02']); } catch { } })();
    await board(g); await talk; if (!said) await g.wait(0.1);
    core.complete('boarded');
  },
  async 'D01.Alongside'(g) {
    g.world.setSky('morning', g.fresh ? 0 : 30); g.sound.mood({ wind: 0.09, crowd: 0.07, drone: 0 });
    if (g.fresh) { g.placeChariot(P.chariot[0], P.chariot[1], Math.PI); g.mount(); }
    const bh = g.spawn('bhima', P.bhima[0], P.bhima[1] + 3, { face: [P.bhima[0], 300] }), yu = g.spawn('yudhishthira', P.king[0], P.king[1] + 3, { face: [P.king[0], 300] });
    g.objective('D01.Alongside.Obj', 'D01.Alongside.Fallback'); await g.driveTo([[2, 182], P.gate], { speed: 5 });
    const S = g.world.standards, targets = [{ id: 'bhima', at: top(S.bhima, 7) }, { id: 'yudhishthira', at: top(S.king, 7) }]; let chosen = null;
    await g.recognise(targets, { known: new Set(['bhima', 'yudhishthira']), done: () => chosen, prompt: ['call', () => { const s = g.look?.sel; if (s && g.input.consume('call')) chosen = s; return s ? `Ask Krishna to come alongside` : ''; }] });
    const label = 'Alongside ' + core.label(chosen); await g.say(chosen === 'bhima' ? 'D01.Alongside.Arjuna.Bhima' : 'D01.Alongside.Arjuna.Yudhishthira');
    let req = await g.request(Intent.ComeAlongside, chosen, label, { verdict: 1, reason: 'the grain carts are crossing' }); await g.say('D01.Alongside.Krishna.Defer');
    for (let i = 0; i < 8 && req.state !== 'Accepted'; i++) { await g.wait(0.5); const r = core.askTick(g.time, 0); if (r) req = r; }
    if (req.state !== 'Accepted') req = await g.request(Intent.ComeAlongside, chosen, label); g.showAsk(label, 'Accepted'); g.say('D01.Alongside.Krishna.Ack').catch(() => { });
    const tp = chosen === 'bhima' ? P.bhima : P.king, sx = chosen === 'bhima' ? 1 : -1;
    await g.driveTo([[tp[0] * 0.5, 150], [tp[0] + sx * 5, tp[1] + 12], [tp[0] + sx * 4.2, tp[1] + 3]], { speed: 8, req, label });
    await g.until(() => !g.speaker); (chosen === 'bhima' ? bh : yu).face(g.chariot.pos.x, g.chariot.pos.z); await g.say(chosen === 'bhima' ? 'D01.Alongside.Bhima.01' : 'D01.Alongside.Yudhishthira.01');
    core.complete('alongside_' + chosen);
  },
  async 'D01.Between'(g) {
    g.world.setSky('morning', g.fresh ? 0 : 20); g.sound.mood({ wind: 0.12, crowd: 0.06, drone: 0.05 });
    if (g.fresh) { g.placeChariot(P.bhima[0] + 5, P.bhima[1] + 3, Math.PI); g.mount(); }
    const K = g.world.kuruCars, people = {}; for (const id of ['bhishma', 'drona', 'kripa', 'shalya']) { const c = K[id]; c.group.updateMatrixWorld(true); const p = c.seat('rider'), h = g.spawn(id, p.x, p.z, { face: [p.x, 300], pose: id === 'bhishma' ? 'glove' : 'spear' }); h.ground = null; h.pos.y = p.y; people[id] = h; }
    g.objective('D01.Between.Obj', 'D01.Between.Fallback'); await g.say('D01.Between.Arjuna.01');
    const req = await g.request(Intent.HoldHere, 'between', 'Out between the armies'); await g.driveTo([[0, 96], [0, 30], P.between], { speed: 10, req, label: 'Out between the armies' });
    g.sound.mood({ wind: 0.14, crowd: 0.02, drone: 0.12 }); await g.say('D01.Between.Krishna.01');
    const S = g.world.standards, known = new Set(), targets = ['bhishma', 'drona', 'kripa', 'shalya'].map(id => ({ id, at: top(S[id], id === 'bhishma' ? 8 : 7) })); let leave = false;
    const lineOf = { bhishma: 'D01.Between.Arjuna.Bhishma', drona: 'D01.Between.Arjuna.Drona', kripa: 'D01.Between.Arjuna.Kripa', shalya: 'D01.Between.Arjuna.Shalya' };
    await g.recognise(targets, {
      known, done: () => leave || known.size === 4,
      onKnow: async id => { const h = people[id], p = h.pos; g.shot([p.x + 1.4, p.y + 1.75, p.z + 5.5], [p.x, p.y + 1.55, p.z], { fov: 24 }); g.cine.drift = V(-0.12, 0, -0.1); await g.wait(0.5); await g.say(lineOf[id], { hold: id === 'bhishma' ? 1.6 : 0 }); g.endShot(); },
      prompt: ['interact', () => { const ok = known.has('bhishma') && known.has('drona'); if (ok && g.input.consume('interact')) leave = true; return ok ? 'You have seen enough' : ''; }],
    });
    core.complete(known.size === 4 ? 'saw_many' : 'saw_elders');
  },
  async 'D01.Memory'(g) {
    await g.ui.fade(1, 1.2, '#fff2d0'); const [mx, mz] = [0, 470], arj = g.player; g.world.setSky('memory', 0); g.sound.mood({ wind: 0.03, crowd: 0, drone: 0.2 }); g.riding = false; g.krishnaDrives = true;
    const bh = g.spawn('bhishma', mx, mz - 9, { face: [mx, mz], pose: 'stand' }); bh.ground = ground; const ch = g.spawn('child', mx + 1, mz + 5); ch.setPose('stand'); arj.group.visible = false; g.player = ch; ch.onStep = () => g.sound.step(0.04);
    const tg = new THREE.Mesh(new THREE.CylinderGeometry(0.55, 0.55, 0.22, 16), new THREE.MeshStandardMaterial({ color: 0xc9a860, roughness: 1 })); tg.rotation.x = Math.PI / 2; tg.position.set(mx - 4, ground(mx - 4, mz - 14) + 1.0, mz - 14); g.scene.add(tg);
    try {
      g.camYaw = Math.PI; g.camPitch = 0.14; g.camDist = 3.2; g.snapCam = true; g.ui.setObjective('', 'A morning, years ago'); await g.ui.fade(0, 1.6, '#fff2d0');
      await g.reach(mx, mz - 7.2, { radius: 2.2, auto: true, marker: false }); g.control = false; ch.face(bh.pos.x, bh.pos.z); bh.face(ch.pos.x, ch.pos.z);
      await g.wait(0.5); g.twoShot(ch, bh, { dist: 3.6, fov: 34 });
      await g.say('D01.Memory.Child.01'); bh.setPose('glove'); await g.wait(1.2); await g.say('D01.Memory.Bhishma.01', { hold: 0.8 }); await g.say('D01.Memory.Child.02'); await g.say('D01.Memory.Bhishma.02', { hold: 1.2 });
      await g.ui.fade(1, 1.4, '#fff2d0');
    } finally { g.player = arj; arj.group.visible = true; g.camDist = 4.4; g.endShot(); g.control = true; g.scene.remove(tg); g.despawn('child'); g.ui.setObjective('', ''); }
    core.complete('remembered'); g.fresh = true;
  },
  async 'D01.Crisis'(g) {
    g.world.setSky('morning', 0); g.sound.mood({ wind: 0.14, crowd: 0.02, drone: 0.14 });
    if (g.fresh) { g.placeChariot(P.between[0], P.between[1], Math.PI); g.mount(); const K = g.world.kuruCars; for (const id of ['bhishma', 'drona']) { const p = K[id].seat('rider'), h = g.spawn(id, p.x, p.z, { face: [p.x, 300], pose: id === 'bhishma' ? 'glove' : 'spear' }); h.ground = null; h.pos.y = p.y; } }
    await g.ui.fade(0, 1.4, '#fff2d0'); g.ui.setObjective('', ''); await g.say('D01.Crisis.Arjuna.01', { hold: 0.6 });
    g.bow.visible = false; g.sound.thud(); g.player.setPose('slump'); g.player.dy = -0.42; g.shake = 0.3;
    const S = g.world.standards, kpos = () => g.krishna.pos.clone().setY(g.krishna.pos.y + 1.6), fpos = top(S.bhishma, 8); let acc = { k: 0, f: 0 }, pick = null; g.camYaw = g.chariot.yaw + 0.5;
    g.ui.setObjective('', 'Let your eyes rest — on Krishna, or on the field'); g.ui.setReticle(true, '', 0);
    while (!pick) {
      const dt = await g.frame(), c = g.candidates([{ id: 'k', at: kpos }, { id: 'f', at: fpos }]); const onK = c[0].angle < 16, onF = c[1].angle < 12 && !onK;
      acc.k = onK ? acc.k + dt : Math.max(0, acc.k - dt); acc.f = onF ? acc.f + dt : Math.max(0, acc.f - dt); g.ui.setReticle(true, onK ? 'Krishna' : onF ? core.label('bhishma') : '', Math.max(acc.k, acc.f) / 1.8, true);
      if (g.input.consume('cycle')) { g.camYaw = acc._t ? g.chariot.yaw + 0.5 : g.chariot.yaw - 0.02; g.camPitch = acc._t ? 0.5 : 0.05; acc._t = !acc._t; }
      if (acc.k > 1.8) pick = 'rested_on_krishna'; if (acc.f > 1.8) pick = 'turned_to_field';
    }
    g.ui.setReticle(false); g.ui.setObjective('', ''); g.krishnaPose = 'stand'; g.krishnaYawOff = 2.95; await g.wait(0.6); await g.say('D01.Crisis.Krishna.Seen', { hold: 0.8 });
    core.complete(pick);
  },
  async 'D01.Question'(g) {
    stageTalk(g); g.objective('D01.Question.Obj'); await g.wait(0.3); g.twoShot(g.player, g.krishna, { dist: 3.4, fov: 32, up: 0.25, toward: V(Math.cos(g.chariot.yaw), 0, -Math.sin(g.chariot.yaw)) });
    const q = await g.choose('', [{ id: 'grief', text: t('D01.Question.Grief') }, { id: 'ruin', text: t('D01.Question.Ruin') }, { id: 'guidance', text: t('D01.Question.Guidance') }]);
    core.complete('ask_' + q);
  },
  async 'D01.Teaching'(g) {
    stageTalk(g); g.ui.setObjective('', ''); const q = core.state().values['D01.Question'], c = g.chariot.pos, y = c.y;
    const left = V(Math.cos(g.chariot.yaw), 0, -Math.sin(g.chariot.yaw)), K = g.krishna, A = g.player;
    const two = () => g.twoShot(A, K, { dist: 3.6, toward: left, fov: 30 }), onK = () => { const h = g.head(K); g.shot(g.chariot.group.localToWorld(V(0.85, 0, -1.55)).setY(h.y + 0.12).toArray(), [h.x, h.y - 0.08, h.z], { fov: 30 }); g.cine.drift = left.clone().multiplyScalar(0.03); }, onA = () => g.overShot(K, A, { toward: left, back: 1.4, side: 0.8, up: 0.45, fov: 32 });
    const wide = () => { g.shot([c.x - 9, y + 3.2, c.z + 13], [c.x, y + 1.8, c.z - 4], { fov: 40 }); g.cine.drift = V(0.25, 0, 0); };
    await g.wait(0.6);
    two(); const open = { grief: ['D01.Teaching.Krishna.Grief', 'D01.Teaching.Krishna.Abides'], ruin: ['D01.Teaching.Krishna.Ruin'], guidance: ['D01.Teaching.Krishna.Guidance'] }[q] || ['D01.Teaching.Krishna.Grief'];
    onK(); await g.sayAll(open); wide(); await g.say('D01.Teaching.Krishna.Action', { hold: 0.8 }); onK(); await g.say('D01.Teaching.Krishna.Even');
    onA(); await g.say('D01.Teaching.Arjuna.Why'); two(); await g.say('D01.Teaching.Krishna.Work'); onK(); await g.say('D01.Teaching.Krishna.Devotion', { hold: 1 });
    g.player.setPose('bow'); g.player.dy = 0; g.bow.visible = true; g.sound.step(0.1); onA(); await g.wait(0.9); await g.say('D01.Teaching.Arjuna.Stands', { hold: 0.6 }); g.endShot();
    core.complete('heard_full');
  },
  async 'D01.Vastness'(g) {
    stageTalk(g, true); g.ui.setObjective('', ''); g.sound.mood({ wind: 0.02, crowd: 0, drone: 0.3 }, 3); g.world.setSky('vast', 5); g.sound.tone(98, 7, { gain: 0.12, attack: 3 }); g.sound.tone(147, 7, { gain: 0.08, attack: 3 });
    await g.wait(6.5); g.world.setSky('morning', 5); await g.wait(4); await g.say('D01.Vastness.Arjuna.01', { hold: 1 }); g.krishnaPose = null; g.krishnaYawOff = 0;
    core.complete('held');
  },
  async 'D01.Conches'(g) {
    stageTalk(g, true); g.krishnaPose = null; g.krishnaYawOff = 0; g.objective('D01.Conches.Obj'); g.world.noLitter = true; g.world.setSky('battle', 14);
    g.sound.conch(0, 233); g.sound.conch(1.3, 196, 3.6); g.sound.conch(2.4, 262, 3); g.sound.conch(3.6, 175, 4); for (let i = 0; i < 14; i++) g.sound.drum(2 + i * 0.45);
    await g.wait(4.5); g.sound.mood({ wind: 0.1, crowd: 0.2, drone: 0 }, 4); g.world.dustAmount = 1; await g.say('D01.Conches.Krishna.01');
    g.chariot.drive([[-12, 14], [-52, 30], [-100, 56]], { speed: 11 }); const jolt = (b, k) => { if (k === 'window') { g.chariot.jolt = 1; g.shake = 0.35; g.sound.thud(); } };
    await g.exchange([{ cue: 'lurch', answer: 'brace', anticipationMs: 1500 }], { first: true, hints: HINTS, onBeat: jolt, allowSkip: false });
    await g.say('D01.Conches.Krishna.02');
    const shoot = (b, k) => { if (k === 'window') { const c = g.chariot, p = c.pos; arrow(g, V(p.x - 20, p.y + 5, p.z - 46), V(p.x + 0.3, p.y + 2.3, p.z)); g.sound.twang(); } if (k === 'cue' && b === 1) g.chariot.jolt = 0.6; };
    await g.exchange([{ cue: 'archer', answer: 'evade', anticipationMs: 1200 }, { cue: 'lurch', answer: 'brace', anticipationMs: 1000 }, { cue: 'archer', answer: 'evade', partial: 'brace', anticipationMs: 900 }, { cue: 'archer', answer: 'evade', partial: 'brace', anticipationMs: 800 }], { hints: HINTS, onBeat: (b, k) => (b === 1 ? jolt : shoot)(b, k) });
    await g.until(() => !g.chariot.path);
    core.complete('joined');
  },
  async 'D01.BrokenLine'(g) {
    g.world.litter(true); battle(g); if (g.fresh) { g.placeChariot(-100, 56, -1.1); g.mount(); }
    g.objective('D01.BrokenLine.Obj', 'D01.BrokenLine.Fallback'); await g.say('D01.BrokenLine.Krishna.01');
    const low = V(P.left[0] - 14, ground(...P.left) + 1, P.left[1] + 20); let called = false; g.marker.position.set(low.x, low.y - 1, low.z); g.marker.visible = true;
    await g.recognise([{ id: 'low', at: low }], { known: new Set(), done: () => called, prompt: ['call', () => { const on = g.candidates([{ id: 'low', at: low }])[0].angle < 22; if ((on || g.s.assist === 0) && g.input.consume('call')) called = true; return on || g.s.assist === 0 ? 'Ask Krishna to take you around' : ''; }] });
    g.marker.visible = false; await g.say('D01.BrokenLine.Arjuna.Around'); const req = await g.request(Intent.TakeUsAround, 'low_ground', 'Around by the low ground'); g.say('D01.BrokenLine.Krishna.Around').catch(() => { });
    await g.driveTo([[-116, 70], [-128, 84], P.rejoin], { speed: 6.5, req, label: 'Around by the low ground' }); await g.until(() => !g.speaker);
    if (core.fact('D01.Know.VasuTune')) { g.sound.tune(true); await g.wait(1.7); await g.say('D01.BrokenLine.Arjuna.Tune'); } else if (core.fact('D01.Know.VasuFace')) await g.say('D01.BrokenLine.Arjuna.Face');
    const c = g.chariot.pos, dh = g.spawn('dhruva', c.x - 14, c.z + 10); dh.walkTo = { x: c.x - 2.6, z: c.z + 1, speed: 4 }; await g.until(() => !dh.walkTo); dh.face(c.x, c.z); dh.setPose('point');
    await g.say('D01.BrokenLine.Dhruva.01'); dh.setPose('stand'); g.krishnaPose = 'stand'; g.krishnaYawOff = 2.4; await g.say('D01.BrokenLine.Krishna.Choice'); g.krishnaPose = null; g.krishnaYawOff = 0;
    const av = core.beat().available, opts = [];
    if (av.includes('carry_entrust')) opts.push({ id: 'carry_entrust', text: 'Carry the water-carrier yourself. Give Dhruva the question for Vasu.', note: 'The promise passes to another pair of hands.' });
    if (av.includes('carry_only')) opts.push({ id: 'carry_only', text: 'Carry the water-carrier yourself.', note: 'The left stays unvisited today.' });
    if (av.includes('follow_channel')) opts.push({ id: 'follow_channel', text: 'Send Dhruva and two men to the cart. Follow the channel yourself.', note: 'The lifting is left to others.' });
    const pick = await g.choose('Two feet and one runner', opts);
    if (pick === 'carry_entrust') { await g.say('D01.BrokenLine.Arjuna.Entrust'); await g.say('D01.BrokenLine.Dhruva.Entrust'); dh.walkTo = { x: P.channelTop[0], z: P.channelTop[1] - 20, speed: 4.2, done: () => g.despawn('dhruva') }; }
    if (pick === 'follow_channel') { await g.say('D01.BrokenLine.Arjuna.SendDhruva'); dh.walkTo = { x: P.cart[0] + 2, z: P.cart[1], speed: 4.2 }; }
    await g.say('D01.BrokenLine.Arjuna.Down'); const r2 = await g.request(Intent.LetMeDown, 'here', 'Let me down'); core.askProgress(r2.id); await g.say('D01.BrokenLine.Krishna.Down'); g.dismount(1); core.askComplete(r2.id); g.showAsk('Let me down', 'Completed');
    core.complete(pick);
  },
  async 'D01.Grove'(g) {
    battle(g); if (g.fresh) { g.placeChariot(P.rejoin[0], P.rejoin[1], -0.9); g.placePlayer(P.rejoin[0] - 2, P.rejoin[1] + 1.5, -0.9); }
    const [cx, cz] = P.cart, mi = g.spawn('mitra', cx + 0.9, cz - 1.5, { pose: 'lie' }); mi.pitch = -Math.PI / 2; mi.dy = 0.22; mi.model.rotation.x = mi.pitch; mi.yaw = mi.group.rotation.y = 1.2;
    g.objective('D01.Grove.Obj', 'D01.Grove.Fallback'); await g.reach(cx + 1.6, cz - 2.8, { prompt: 'Lift the cart' }); g.control = false; g.player.face(cx, cz); g.player.setPose('brace'); g.sound.thud(); g.shake = 0.3; await g.wait(0.8);
    g.world.tipCart.rotation.z = 0.25; g.world.tipCart.position.y -= 0.45; g.sound.thud(); await g.say('D01.Grove.Mitra.01'); await g.say('D01.Grove.Arjuna.01');
    mi.pitch = 0; mi.dy = 0; g.carrying = mi; g.player.setPose('support'); g.bow.visible = false; g.control = true; g.say('D01.Grove.Mitra.02').catch(() => { });
    const [tx, tz] = P.trees; await g.until(() => dist(g.player, tx, tz) < 24); await g.until(() => !g.speaker); await g.sayAll(['D01.Grove.Mitra.03', 'D01.Grove.Arjuna.02', 'D01.Grove.Mitra.04']);
    await g.until(() => dist(g.player, tx, tz) < 15); g.control = false; const pp = g.player.pos, a = Math.atan2(tx - pp.x, tz - pp.z), rv = g.spawn('rival', pp.x + Math.sin(a) * 9, pp.z + Math.cos(a) * 9, { face: [pp.x, pp.z], pose: 'spear' }); if (!rv.mace) rv.mace = g.give(rv, 'mace');
    g.player.face(rv.pos.x, rv.pos.z); rv.walkTo = { x: pp.x + Math.sin(a) * 2.4, z: pp.z + Math.cos(a) * 2.4, speed: 1.5 }; g.camYaw = a + 0.5; await g.say('D01.Grove.Rival.01'); await g.say('D01.Grove.Arjuna.03');
    g.carrying = null; mi.setPose('sit'); mi.dy = -0.5; mi.speed = 0; mi.pos.set(pp.x - Math.sin(a) * 1.6, pp.y, pp.z - Math.cos(a) * 1.6); g.player.setPose('bow'); g.bow.visible = true; await g.until(() => !rv.walkTo); rv.face(pp.x, pp.z);
    const res = await g.exchange([{ cue: 'shoulder', answer: 'brace', anticipationMs: 1100 }, { cue: 'step', answer: 'evade', anticipationMs: 1000 }, { cue: 'shoulder', answer: 'brace', partial: 'evade', anticipationMs: 900 }, { cue: 'feint', answer: 'evade', partial: 'brace', anticipationMs: 1000 }, { cue: 'shoulder', answer: 'brace', anticipationMs: 800 }], { rival: rv, hints: HINTS });
    if (res.skipped) { core.skip(); g.ui.toast(t('D01.Encounter.Skip'), 5000); }
    rv.walkTo = { x: rv.pos.x + 9, z: rv.pos.z - 8, speed: 1.3, done: () => g.despawn('rival') }; mi.dy = 0; g.carrying = mi; g.player.setPose('support'); g.bow.visible = false; g.control = true;
    const m1 = g.spawn('camp1', tx + 1.5, tz + 1, { role: 'camp', face: [pp.x, pp.z] }), m2 = g.spawn('camp2', tx - 1, tz + 2, { role: 'guard', face: [pp.x, pp.z] });
    await g.reach(tx, tz - 1, { radius: 2.6, auto: true }); g.carrying = null; mi.setPose('sit'); mi.dy = -0.5; mi.speed = 0; g.player.setPose('bow'); g.bow.visible = true; m1.face(mi.pos.x, mi.pos.z); m1.setPose('work'); await g.wait(1.2);
    if (!res.skipped) core.complete(res.staggers === 0 ? 'through_clean' : 'through_struggling');
  },
  async 'D01.Channel'(g) {
    battle(g); if (g.fresh) { g.placeChariot(P.rejoin[0], P.rejoin[1], -0.9); g.placePlayer(P.rejoin[0] - 2, P.rejoin[1] + 1.5, -2.2); }
    g.objective('D01.Channel.Obj', 'D01.Channel.Fallback'); const vz = 16, vx = channelX(vz), va = g.spawn('vasu', vx + 0.6, vz, { pose: 'sit', face: [vx, 60] }); va.dy = -0.4;
    if (!g.vasuHorse) { const h = g.vasuHorse = new Horse(); g.scene.add(h.group); } g.vasuHorse.group.position.set(vx - 2.2, ground(vx - 2.2, vz - 3), vz - 3); g.vasuHorse.group.rotation.y = 0.8;
    g.bounds = (x, z) => { if (z < 99 && z > 12) { const cx = channelX(z); x = Math.max(cx - 2.4, Math.min(cx + 2.4, x)); } return [x, z]; };
    await g.reach(channelX(100), 101, { radius: 3.5, auto: true }); g.crouch = true; g.ui.toast('You keep below the rim.', 3000);
    await g.until(() => g.player.pos.z < 80); g.say('D01.Channel.Vasu.01', { who: 'vasu' }).catch(() => { }); if (core.fact('D01.Know.VasuTune')) g.sound.tune(true, 0.5);
    await g.until(() => g.player.pos.z < 56); await g.until(() => !g.speaker); g.control = false; const pp = g.player.pos, rz = pp.z - 8, rv = g.spawn('rival', channelX(rz) + 4.5, rz, { face: [pp.x, pp.z], pose: 'spear' }); if (!rv.mace) rv.mace = g.give(rv, 'mace');
    rv.walkTo = { x: channelX(pp.z - 2.4), z: pp.z - 2.4, speed: 2 }; g.player.face(channelX(pp.z - 2.4), pp.z - 2.4); g.camYaw = Math.PI + 0.4; await g.say('D01.Channel.Rival.01'); await g.until(() => !rv.walkTo); rv.face(pp.x, pp.z);
    const res = await g.exchange([{ cue: 'step', answer: 'evade', anticipationMs: 1100 }, { cue: 'shoulder', answer: 'brace', anticipationMs: 1000 }, { cue: 'feint', answer: 'evade', partial: 'brace', anticipationMs: 1000 }, { cue: 'shoulder', answer: 'brace', partial: 'evade', anticipationMs: 900 }, { cue: 'step', answer: 'evade', anticipationMs: 800 }], { rival: rv, hints: HINTS });
    if (res.skipped) { core.skip(); g.ui.toast(t('D01.Encounter.Skip'), 5000); }
    rv.walkTo = { x: rv.pos.x + 7, z: rv.pos.z + 3, speed: 1.4, done: () => g.despawn('rival') }; g.control = true;
    await g.reach(vx - 0.4, vz + 1.6, { prompt: 'Speak to the rider' }); g.control = false; g.crouch = false; g.player.face(va.pos.x, va.pos.z); await g.wait(0.5); g.twoShot(g.player, va, { dist: 3.2, fov: 36 });
    if (core.check({ promise: 'Promise.Bells', is: 'Accepted' })) { await g.sayAll(['D01.Channel.Arjuna.01', 'D01.Channel.Vasu.02']); g.sound.bell(0, 1760); await g.say('D01.Channel.Vasu.03', { hold: 0.8 }); } else await g.sayAll(['D01.Channel.Arjuna.NoPromise', 'D01.Channel.Vasu.NoPromise']);
    g.endShot(); g.control = true; g.bounds = null;
    if (!res.skipped) core.complete(res.staggers === 0 ? 'reached_clean' : 'reached_struggling');
  },
  async 'D01.Reconnect'(g) {
    battle(g); const channel = core.fact('D01.Vasu.Met'); g.bounds = null; g.crouch = false;
    if (g.fresh) { g.placeChariot(P.rejoin[0], P.rejoin[1], -0.9); if (channel) g.placePlayer(channelX(16) - 0.4, 17.6, 0); else g.placePlayer(P.trees[0], P.trees[1] - 3, 2); }
    g.objective('D01.Reconnect.Obj'); let called = false; while (!called) { await g.frame(); g.ui.setPrompt('call', 'Call Krishna'); if (g.input.consume('call')) called = true; } g.ui.setPrompt();
    await g.say('D01.Reconnect.Arjuna.Call'); const req = await g.request(Intent.BringMeBack, 'arjuna', 'Bring me back'); g.say('D01.Reconnect.Krishna.Back').catch(() => { });
    const pp = g.player.pos; await g.driveTo(channel ? [[-150, 50], [-176, 4], [pp.x + 5, pp.z - 6], [pp.x + 3.2, pp.z + 1]] : [[pp.x + 14, pp.z - 14], [pp.x + 4, pp.z - 4]], { speed: 8, req, label: 'Bring me back' });
    g.ui.setObjective('Board the chariot', ''); await board(g, 'Step up'); const av = core.beat().available;
    if (av.includes('dhruva_returns')) { const c = g.chariot.pos, dh = g.spawn('dhruva', c.x - 16, c.z - 12); dh.walkTo = { x: c.x - 2.6, z: c.z - 0.5, speed: 4.2 }; await g.until(() => !dh.walkTo); dh.face(c.x, c.z); g.sound.bell(0, 1380); await g.say('D01.Reconnect.Dhruva.Bell', { hold: 0.6 }); }
    g.chariot.drive([[-120, 110], [-60, 150], [0, 170]], { speed: 8 }); g.world.setSky('dusk', 16); g.sound.mood({ wind: 0.1, crowd: 0.08, drone: 0.1 }, 6); g.world.dustAmount = 0.5;
    await g.wait(2); await g.say('D01.Reconnect.Krishna.Day', { hold: 1 }); await g.say('D01.Reconnect.Arjuna.Day', { hold: 1 }); await g.ui.fade(1, 1.6);
    core.complete(av.includes('dhruva_returns') ? 'dhruva_returns' : 'rode_back'); g.fresh = true; g.despawn('dhruva', 'mitra', 'vasu', 'camp1', 'camp2', 'rival');
  },
  async 'D01.Roll'(g) {
    g.world.setSky('dusk', 0); g.world.dustAmount = 0.25; g.sound.mood({ wind: 0.06, crowd: 0.03, drone: 0.14 }); g.populateCamp(); g.bounds = null; g.crouch = false; g.carrying = null; g.bow.visible = true;
    g.placeChariot(P.chariot[0], P.chariot[1], 0); g.placePlayer(P.chariot[0] - 3, P.chariot[1] + 6, 0); g.fresh = false;
    const ila = g.spawn('ila', P.ila[0], P.ila[1], { face: [P.ila[0] + 0.3, P.ila[1] - 2], pose: 'work' }); await g.ui.fade(0, 1.6);
    g.objective('D01.Roll.Obj'); await g.reach(P.ila[0] - 0.4, P.ila[1] + 1.3, { prompt: 'Speak to Ila' }); g.control = false; ila.setPose('stand'); ila.face(g.player.pos.x, g.player.pos.z); g.player.face(ila.pos.x, ila.pos.z); await g.wait(0.5); g.twoShot(g.player, ila, { dist: 3.0, stand: [P.ila[0] - 0.4, P.ila[1] + 1.3], toward: V(0.75, 0, 0.45) });
    const promised = !core.check({ promise: 'Promise.Bells', is: 'None' }); await g.say(promised ? 'D01.Roll.Ila.01' : 'D01.Roll.Ila.NoPromise');
    const av = core.beat().available, text = { spoke_truth: t('D01.Roll.Arjuna.Spoken'), saw_him_unasked: t('D01.Roll.Arjuna.Unasked'), delegated: t('D01.Roll.Arjuna.Delegated'), uncertain: t('D01.Roll.Arjuna.Uncertain'), silent: '(Say nothing.)' };
    const pick = await g.choose('', av.filter(id => text[id]).map(id => ({ id, text: text[id] })));
    const seq = { spoke_truth: ['D01.Roll.Ila.Spoken', 'D01.Roll.Arjuna.Spoken2', 'D01.Roll.Ila.Spoken2'], saw_him_unasked: ['D01.Roll.Ila.Unasked'], delegated: ['D01.Roll.Ila.Delegated', 'D01.Roll.Arjuna.Delegated2', 'D01.Roll.Ila.Delegated2'],
      uncertain: [...(core.fact('D01.Know.VasuTune') ? ['D01.Roll.Arjuna.WrongTune', 'D01.Roll.Ila.WrongTune'] : []), 'D01.Roll.Ila.Uncertain'], silent: ['D01.Roll.Ila.Silent'] }[pick];
    if (pick === 'delegated') g.sound.bell(0, 1380); await g.sayAll(seq); if (pick === 'spoke_truth') g.sound.bell(0, 1760);
    if (core.fact('D01.Mitra.Carried') && core.fact('D01.Chose.Mitra')) await g.say('D01.Roll.Ila.Mitra');
    const gm = g.world.gapMark; g.shot([gm.x - 3, ground(gm.x, gm.z) + 1.6, gm.z + 6], [gm.x + 1, ground(gm.x, gm.z) + 0.6, gm.z - 3], { fov: 40 }); g.cine.drift = V(0.1, 0, 0); await g.say('D01.Roll.Ila.Gap', { hold: 1.4 });
    await g.ui.fade(1, 1.8); g.endShot(); g.control = true; core.complete(pick);
  },
};
function battle(g) { g.world.setSky('battle', g.fresh ? 0 : 6); g.world.dustAmount = 1; g.sound.mood({ wind: 0.1, crowd: 0.2, drone: 0 }); g.krishnaPose = null; g.krishnaYawOff = 0; }
function stageTalk(g, standing = false) {
  g.world.setSky('morning', g.fresh ? 0 : 4); if (!standing) g.sound.mood({ wind: 0.12, crowd: 0.02, drone: 0.16 });
  if (g.fresh) { g.placeChariot(P.between[0], P.between[1], Math.PI); g.mount(); g.ui.fade(0, 1.2); }
  if (!standing) { g.player.setPose('slump'); g.player.dy = -0.42; g.bow.visible = false; g.krishnaPose = 'stand'; g.krishnaYawOff = 2.95; } else { g.player.setPose('bow'); g.player.dy = 0; g.bow.visible = true; }
}

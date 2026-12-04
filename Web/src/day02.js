// Day 2 staging: "The Standard in the Dust". As on Day 1, every result is written by the C++ campaign core; this file only stages and listens.
import * as THREE from 'three';
import { V, P, ground, Intent, core, t } from './game.js';
import { standard } from './actors.js';

const HINTS = { lurch: 'The wheels drop', archer: 'He leans before he looses', tusk: 'The ground shakes before the tusks come' };
// three companies fly a horse on yellow; only the left's carries Ila's mend
const COMPANIES = [{ id: 'matsya', at: [-62, 74], label: 'Person.Matsya.Company' }, { id: 'hari', at: [-118, 62], label: 'Person.Hari.Name' }, { id: 'panchala', at: [-88, 96], label: 'Person.Panchala.Company' }];
const FALLEN = [-126, 58];
function wind(g, dusk = false) { g.world.setSky(dusk ? 'dusk' : 'battle', g.fresh ? 0 : 6); g.world.dustAmount = dusk ? 0.3 : 1.6; g.sound.mood({ wind: dusk ? 0.08 : 0.22, crowd: dusk ? 0.03 : 0.14, drone: dusk ? 0.14 : 0 }); g.krishnaPose = null; g.krishnaYawOff = 0; }
// props that belong to this day are kept on the game and cleared by resetStage through g.dayProps
function flags(g) {
  if (g.d2) return g.d2; const d = g.d2 = { flags: {}, extra: [] };
  for (const c of COMPANIES) { const f = standard(c.id === 'hari' ? 'horse_mend' : 'horse', '#c9a23a', '#3a2412', 6.5, 2.4); f.position.set(c.at[0], ground(...c.at), c.at[1]); f.rotation.y = 0.4; g.scene.add(f); g.world.flags.push(f); d.flags[c.id] = f; d.extra.push(f); }
  (g.dayProps ||= []).push(() => { for (const f of d.extra) { g.scene.remove(f); const i = g.world.flags.indexOf(f); if (i >= 0) g.world.flags.splice(i, 1); } g.d2 = null; });
  return d;
}
const horn = (g, late = 0.25) => { g.sound.conch(0, 392, 0.35); g.sound.conch(0.5, 392, 0.35); g.sound.conch(1.0 + late, 330, 1.3); };
const top = (f, h) => () => f.position.clone().setY(f.position.y + h);
function company(g, id, x, z, n = 5) { const out = []; for (let i = 0; i < n; i++) { const h = g.spawn(id + i, x + (i - n / 2) * 1.6, z + 2 + (i % 2) * 1.4, { face: [x, z - 30], role: 'guard' }); if (!h.spearProp) h.spearProp = g.give(h, 'spear'); h.setPose('spear'); out.push(h); } return out; }

export const beats = {
  async 'D02.Open'(g) {
    g.world.setSky('dawn', g.fresh ? 0 : 3); g.world.dustAmount = 0.7; g.sound.mood({ wind: 0.16, crowd: 0.035, drone: 0.08 }); g.populateCamp();
    const ila = g.spawn('ila', P.ila[0], P.ila[1], { face: [P.ila[0] + 0.3, P.ila[1] - 2], pose: 'work' });
    if (g.fresh) { g.placePlayer(...P.start); g.placeChariot(P.chariot[0], P.chariot[1], Math.PI); }
    g.objective('D02.Open.Obj', 'D02.Open.Fallback'); let done = null; g.marker.position.set(P.ila[0] - 0.4, ground(...P.ila), P.ila[1] + 1.3); g.marker.visible = true; g.navTarget = V(P.ila[0] - 0.4, 0, P.ila[1] + 1.3);
    try { while (!done) { await g.frame(); const p = g.player.pos, d = Math.hypot(p.x - P.ila[0] + 0.4, p.z - P.ila[1] - 1.3);
      if (d < 2.2) { g.ui.setPrompt('interact', 'Speak to Ila'); if (g.input.consume('interact')) done = 'heard_mend'; } else g.ui.setPrompt();
      if (Math.hypot(p.x - P.chariot[0], p.z - P.chariot[1]) < 5) done = 'walked_past'; } } finally { g.marker.visible = false; g.navTarget = null; g.ui.setPrompt(); }
    if (done === 'heard_mend') {
      ila.face(g.player.pos.x, g.player.pos.z); g.player.face(ila.pos.x, ila.pos.z); g.control = false; ila.setPose('stand'); await g.wait(0.5); g.twoShot(g.player, ila, { dist: 3.0 });
      const regard = core.state().values?.['Ila.Regard'] || 'guarded'; await g.say({ trusts: 'D02.Open.Ila.Trusts', waits: 'D02.Open.Ila.Waits', surprised: 'D02.Open.Ila.Surprised' }[regard] || 'D02.Open.Ila.Guarded');
      await g.sayAll(['D02.Open.Ila.00', 'D02.Open.Ila.01', 'D02.Open.Arjuna.01', 'D02.Open.Ila.02', 'D02.Open.Ila.03', 'D02.Open.Ila.04', 'D02.Open.Arjuna.02', 'D02.Open.Ila.05']); horn(g);
      g.endShot(); g.control = true; ila.setPose('work'); ila.face(P.ila[0] + 0.3, P.ila[1] - 2);
      const c = g.chariot, x = c.pos.x + Math.cos(c.yaw) * 1.7 - Math.sin(c.yaw) * 1.5, z = c.pos.z - Math.sin(c.yaw) * 1.7 - Math.cos(c.yaw) * 1.5; g.say('D02.Open.Krishna.01').catch(() => { });
      await g.reach(x, z, { radius: 1.8, prompt: 'Step up behind the wheel' }); await g.until(() => !g.speaker);
    }
    g.sound.step(0.12); g.mount(); core.complete(done);
  },
  async 'D02.Wind'(g) {
    wind(g); const d = flags(g); if (g.fresh) { g.placeChariot(P.chariot[0], P.chariot[1], Math.PI); g.mount(); }
    g.objective('D02.Wind.Obj', 'D02.Wind.Fallback'); g.say('D02.Wind.Krishna.01').catch(() => { });
    await g.driveTo([[2, 182], P.gate, [-30, 140], [-70, 128]], { speed: 9 }); await g.until(() => !g.speaker); await g.say('D02.Wind.Krishna.02');
    const men = { matsya: company(g, 'mat', ...COMPANIES[0].at), panchala: company(g, 'pan', ...COMPANIES[2].at), hari: company(g, 'lef', ...COMPANIES[1].at) };
    const knowsMend = core.fact('D02.Know.Mend'), targets = COMPANIES.map(c => ({ id: c.id, at: top(d.flags[c.id], 5.4) })); let misled = false, found = false;
    const hornLoop = (async () => { try { while (!found) { await g.wait(5.5); if (!found && !g.speaker) horn(g, 0.15 + Math.random() * 0.3); } } catch { } })();
    while (!found) {
      let chosen = null; const known = new Set();
      // holding the gaze on a cloth is what reads it: only a read standard can be called
      await g.recognise(targets, { known, done: () => chosen, onKnow: async id => { if (id === 'hari') await g.say(knowsMend ? 'D02.Wind.Arjuna.Mend' : 'D02.Wind.Arjuna.NoMend'); else await g.say('D02.Wind.Arjuna.Whole'); },
        prompt: ['call', () => { const s = g.look?.sel; if (s && (known.has(s) || g.s.assist === 0) && g.input.consume('call')) chosen = s; return s ? (known.has(s) ? 'Ask Krishna to come alongside' : 'Hold your gaze to read the cloth') : ''; }] });
      const c = COMPANIES.find(x => x.id === chosen), label = 'Alongside the horse standard';
      if (chosen === 'hari') { const req = await g.request(Intent.ComeAlongside, 'hari', label); g.say('D02.Wind.Krishna.Ack').catch(() => { }); await g.driveTo([[c.at[0] + 14, c.at[1] + 16], [c.at[0] + 5, c.at[1] + 6]], { speed: 8, req, label }); found = true; }
      else { misled = true; await g.say('D02.Wind.Arjuna.Wrong'); const req = await g.request(Intent.ComeAlongside, chosen, label); await g.driveTo([[c.at[0] + 12, c.at[1] + 14], [c.at[0] + 5, c.at[1] + 6]], { speed: 8, req, label });
        for (const m of men[chosen]) m.face(g.chariot.pos.x, g.chariot.pos.z); await g.sayAll(['D02.Wind.Krishna.Wrong', 'D02.Wind.Arjuna.Wrong2', 'D02.Wind.Krishna.Wrong2']); const i = targets.findIndex(x => x.id === chosen); targets.splice(i, 1); }
    }
    await hornLoop; await g.until(() => !g.speaker); core.complete(misled ? 'misled_once' : 'read_mend');
  },
  async 'D02.Kalinga'(g) {
    wind(g); const d = flags(g), c = COMPANIES[1]; if (g.fresh) { g.placeChariot(c.at[0] + 5, c.at[1] + 6, -2.2); g.mount(); company(g, 'lef', ...c.at); }
    g.objective('D02.Kalinga.Obj'); const bh = g.spawn('bhima', c.at[0] - 22, c.at[1] - 26, { face: [c.at[0] - 40, c.at[1] - 60] }); bh.setPose('windup');
    await g.sayAll(['D02.Kalinga.Krishna.01', 'D02.Kalinga.Arjuna.01', 'D02.Kalinga.Krishna.02']); for (let i = 0; i < 10; i++) g.sound.drum(i * 0.5);
    g.chariot.drive([[c.at[0] - 4, c.at[1] + 14], [c.at[0] + 10, c.at[1] + 22], [c.at[0] + 12, c.at[1] + 6], [c.at[0] + 5, c.at[1] + 6]], { speed: 7 });
    const beat = (b, k) => { if (k === 'window') { g.chariot.jolt = 1; g.shake = 0.4; g.sound.thud(); bh.setPose(b % 2 ? 'windup' : 'strike'); } if (k === 'cue') g.sound.drum(0); };
    const r = await g.exchange([{ cue: 'tusk', answer: 'brace', anticipationMs: 1400 }, { cue: 'archer', answer: 'evade', anticipationMs: 1100 }, { cue: 'lurch', answer: 'brace', anticipationMs: 1000 }, { cue: 'tusk', answer: 'brace', partial: 'evade', anticipationMs: 900 }, { cue: 'archer', answer: 'evade', partial: 'brace', anticipationMs: 800 }], { hints: HINTS, onBeat: beat, allowSkip: true });
    await g.until(() => !g.chariot.path); const clean = !r.skipped && r.staggers === 0; await g.say(clean ? 'D02.Kalinga.Krishna.Clean' : 'D02.Kalinga.Krishna.Rough');
    g.sound.mood({ wind: 0.22, crowd: 0.05, drone: 0.06 }, 3); await g.wait(1.2); bh.setPose('stand'); bh.walkTo = { x: c.at[0] - 6, z: c.at[1] + 30, speed: 1.5 };
    await g.sayAll(['D02.Kalinga.Arjuna.02', 'D02.Kalinga.Krishna.03']); core.complete(clean ? 'held_clean' : 'held_struggling');
  },
  async 'D02.Turn'(g) {
    wind(g); const d = flags(g), c = COMPANIES[1], f = d.flags.hari; if (g.fresh) { g.placeChariot(c.at[0] + 5, c.at[1] + 6, -2.2); g.mount(); }
    const men = company(g, 'lef', FALLEN[0] + 6, FALLEN[1] + 3, 4); for (const m of men) { m.setPose('stand'); m.face(...FALLEN); }
    // the standard lies where its bearer sat down
    f.position.set(FALLEN[0], ground(...FALLEN) + 0.25, FALLEN[1]); f.rotation.set(0, 0.9, 1.42);
    const hari = g.spawn('hari', FALLEN[0] - 0.9, FALLEN[1] + 0.5, { face: [FALLEN[0] + 4, FALLEN[1] + 6], pose: 'slump', role: 'guard' }); hari.dy = -0.5;
    const kanu = g.spawn('kanu', FALLEN[0] + 1.4, FALLEN[1] + 1.2, { face: FALLEN, role: 'boy1' });
    g.objective('D02.Turn.Obj', 'D02.Turn.Fallback'); await g.sayAll(['D02.Turn.Arjuna.01', 'D02.Turn.Krishna.01']);
    const r = await g.request(Intent.LetMeDown, 'here', 'Let me down'); core.askProgress(r.id); g.dismount(1); core.askComplete(r.id); g.showAsk('Let me down', 'Completed');
    await g.reach(FALLEN[0] + 1.2, FALLEN[1] + 2.4, { prompt: 'Kneel by the standard' }); g.control = false; kanu.face(g.player.pos.x, g.player.pos.z); g.player.face(kanu.pos.x, kanu.pos.z); g.twoShot(g.player, kanu, { dist: 3.2 });
    await g.sayAll(['D02.Turn.Kanu.01', 'D02.Turn.Kanu.02']); g.endShot(); await g.say('D02.Turn.Krishna.Choice');
    const pick = await g.choose('One standard', [{ id: 'carried_home', text: t('D02.Turn.Choice.Home'), note: t('D02.Turn.Choice.Home.Note') }, { id: 'left_with_company', text: t('D02.Turn.Choice.Stay'), note: t('D02.Turn.Choice.Stay.Note') }]);
    if (pick === 'carried_home') { await g.say('D02.Turn.Arjuna.Home'); f.visible = false; g.player.setPose('spear'); await g.say('D02.Turn.Kanu.Home'); for (const m of men) m.walkTo = { x: m.pos.x + 30, z: m.pos.z + 40, speed: 1.6 }; }
    else { await g.say('D02.Turn.Arjuna.Stay'); f.rotation.set(0, 0.4, 0); f.position.set(kanu.pos.x + 0.35, ground(kanu.pos.x, kanu.pos.z), kanu.pos.z + 0.2); kanu.setPose('spear'); await g.say('D02.Turn.Kanu.Stay'); horn(g, 0.45); for (const m of men) m.setPose('spear'); await g.wait(2.2); }
    g.control = true; g.say('D02.Turn.Krishna.After').catch(() => { });
    const ch = g.chariot, x = ch.pos.x + Math.cos(ch.yaw) * 1.7 - Math.sin(ch.yaw) * 1.5, z = ch.pos.z - Math.sin(ch.yaw) * 1.7 - Math.cos(ch.yaw) * 1.5; await g.reach(x, z, { radius: 1.8, prompt: 'Step up behind the wheel' }); g.mount(); await g.until(() => !g.speaker);
    g.player.setPose('bow'); await g.ui.fade(1, 1.2); core.complete(pick);
  },
  async 'D02.Close'(g) {
    g.resetStage(); wind(g, true); g.world.setSky('dusk', 0); g.populateCamp(); g.placeChariot(P.chariot[0], P.chariot[1], 0); g.placePlayer(P.chariot[0] - 3, P.chariot[1] + 6, 0); g.fresh = false;
    const home = core.state().values?.['D02.Banner'] === 'carried_home', ila = g.spawn('ila', P.ila[0], P.ila[1], { face: [P.ila[0] + 0.3, P.ila[1] - 2], pose: 'work' });
    let cloth = null; if (home) { cloth = standard('horse_mend', '#c9a23a', '#3a2412', 3.2, 2.0); cloth.position.set(P.ila[0] + 2.6, ground(...P.ila), P.ila[1] - 1.2); cloth.rotation.z = 0.12; g.scene.add(cloth); g.world.flags.push(cloth); (g.dayProps ||= []).push(() => { g.scene.remove(cloth); const i = g.world.flags.indexOf(cloth); if (i >= 0) g.world.flags.splice(i, 1); }); cloth.visible = false; }
    await g.ui.fade(0, 1.6); g.objective('D02.Close.Obj'); await g.reach(P.ila[0] - 0.4, P.ila[1] + 1.3, { prompt: 'Speak to Ila' });
    g.control = false; ila.setPose('stand'); ila.face(g.player.pos.x, g.player.pos.z); g.player.face(ila.pos.x, ila.pos.z); await g.wait(0.5); g.twoShot(g.player, ila, { dist: 3.0 });
    await g.say('D02.Close.Ila.01'); if (home) cloth.visible = true; await g.say(home ? 'D02.Close.Ila.Cloth' : 'D02.Close.Ila.NoCloth');
    const av = core.beat().available, opts = [{ id: 'named_him', text: t('D02.Close.Choice.Named') }]; if (av.includes('gave_the_cloth')) opts.push({ id: 'gave_the_cloth', text: t('D02.Close.Choice.Cloth') }); opts.push({ id: 'silent', text: t('D02.Close.Choice.Silent') });
    const pick = await g.choose('', opts);
    if (pick === 'named_him') await g.sayAll(['D02.Close.Arjuna.Named', 'D02.Close.Ila.Named']); else await g.say(pick === 'gave_the_cloth' ? 'D02.Close.Ila.GaveCloth' : 'D02.Close.Ila.Silent');
    g.sound.bell(0, 1560); await g.say('D02.Close.Ila.02'); g.endShot(); await g.ui.fade(1, 1.4); core.complete(pick);
  },
};

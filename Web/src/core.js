// Story authority: the same C++ core as the tests, compiled to WebAssembly. JS never decides story state.
import createModule from './wasm/kuru.js';
import en from '../../Content/Kurukshetra/Localization/en.json';
import hi from '../../Content/Kurukshetra/Localization/hi.json';
import hiUi from './hi_ui.json';
import d01 from '../../Content/Kurukshetra/Dialogue/D01.json';

const extra = {
  'UI.Interim': 'Interim browser build · not the Unreal build',
  'Speaker.arjuna': 'Arjuna', 'Speaker.krishna': 'Krishna', 'Speaker.ila': 'Ila', 'Speaker.nakula': 'Nakula', 'Speaker.bhima': 'Bhima',
  'Speaker.yudhishthira': 'Yudhishthira', 'Speaker.bhishma': 'Bhishma', 'Speaker.child': 'Arjuna, as a boy', 'Speaker.dhruva': 'Dhruva',
  'Speaker.mitra': 'Mitra', 'Speaker.rival': 'Kalinga captain', 'Speaker.vasu': 'Vasu', 'Speaker.kanu': 'Kanu', 'Speaker.hari': 'Hari',
  'Speaker.drona': 'Drona', 'Speaker.iravan': 'Iravan', 'Speaker.shikhandi': 'Shikhandi', 'Speaker.harita': 'Harita', 'Speaker.vetra': 'Vetra', 'Speaker.susharma': 'Susharma', 'Speaker.karna': 'Karna', 'Speaker.duryodhana': 'Duryodhana', 'Speaker.sahadeva': 'Sahadeva', 'Speaker.spearman': 'A spearman', 'Speaker.hunter': 'A hunter', 'Speaker.driver': 'The driver', 'Speaker.kunti': 'Kunti', 'Speaker.dhritarashtra': 'Dhritarashtra', 'Speaker.sanjaya': 'Sanjaya', 'Speaker.duhshasana': 'Duhshasana', 'Speaker.shalya': 'Shalya', 'Speaker.sahadeva': 'Sahadeva', 'Speaker.dhruva': 'Dhruva', 'Speaker.kdriver': "Karna's driver", 'Speaker.ksoldier': 'A Kaurava spearman', 'Speaker.ksoldier2': 'A Kaurava spearman', 'Speaker.conchman': 'A conch-blower', 'Speaker.mahout': 'A mahout', 'Speaker.indrasena': 'Indrasena', 'Speaker.soldier': 'A Kaurava soldier', 'Speaker.abhimanyu': 'Abhimanyu', 'Speaker.jayadratha': 'Jayadratha', 'Speaker.sumitra': 'Sumitra', 'Speaker.roha': 'Roha', 'Speaker.satyajit': 'Satyajit', 'Speaker.bhagadatta': 'Bhagadatta', 'Speaker.kuvala': 'Kuvala', 'Speaker.manika': 'Manika', 'Speaker.tura': 'Tura', 'Speaker.alambusha': 'Alambusha', 'Speaker.virata': 'Virata', 'Speaker.shankha': 'Shankha', 'Speaker.girika': 'Girika', 'Speaker.dhrishtadyumna': 'Dhrishtadyumna', 'Speaker.visoka': 'Visoka', 'Speaker.satyaki': 'Satyaki', 'Speaker.son1': 'Satyaki\'s son', 'Speaker.son2': 'Satyaki\'s eldest', 'Speaker.son3': 'Satyaki\'s son', 'Speaker.sudha': 'Sudha', 'Speaker.chitra': 'Chitra', 'Speaker.bhurishravas': 'Bhurishravas', 'Speaker.vcaptain': 'Vrishni captain', 'Speaker.runner': 'Runner', 'Speaker.ghatotkacha': 'Ghatotkacha',
};
// every authored day's lines: without the later days, nobody after Day 1 had a name on the subtitle or moved when speaking
const days = import.meta.glob('../../Content/Kurukshetra/Dialogue/*.json', { eager: true, import: 'default' });
export const lines = Object.fromEntries([d01, ...Object.values(days)].flatMap(d => d.lines.map(l => [l.key, l])));
// Hindi is a machine draft awaiting review by a Hindi writer; any key it lacks falls back to English
let lang = 'en';
export const getLang = () => lang;
export const setLang = l => { lang = l === 'hi' ? 'hi' : 'en'; document.documentElement.lang = lang; };
export const t = k => (lang === 'hi' ? hi[k] ?? hiUi[k] : undefined) ?? en[k] ?? extra[k] ?? k;

let M = null;
const J = s => JSON.parse(s);
export const core = {
  async boot() {
    M = await createModule();
    M.FS.mkdir('/saves'); M.FS.mount(M.IDBFS, {}, '/saves');
    await new Promise(r => M.FS.syncfs(true, r));
    const err = M.init(); if (err) throw new Error('content: ' + err);
  },
  persist: () => new Promise(r => M.FS.syncfs(false, r)),
  newGame(ch = 'D01') { const e = M.newGame(ch); if (e) throw new Error(e); },
  state: () => J(M.state()),
  beat: () => J(M.beat()),
  complete(id) { const r = M.complete(id); if (r !== 0) console.warn('complete', id, '->', r); return r === 0; },
  skip: () => M.skip() === 0,
  advance: () => M.advance(),
  check: expr => M.check(JSON.stringify(expr)),
  fact: f => M.check(JSON.stringify(f)),
  async autosave() { const s = M.autosave(); await core.persist(); return s; },
  async save(slot) { const e = M.saveSlot(slot); await core.persist(); return e; },
  load: slot => M.loadSlot(slot || ''),
  saves: () => J(M.listSaves()),
  label: p => t(J(M.labelFor(p)).key),
  look: (dt, c) => J(M.lookUpdate(dt, JSON.stringify(c))),
  lookCycle: (c, d) => M.lookCycle(JSON.stringify(c), d),
  lookRelease: () => M.lookRelease(),
  exStart: (pattern, assist, first) => M.exchangeStart(JSON.stringify(pattern), assist, !!first),
  exAssist: (assist, first) => M.exchangeAssist(assist, !!first),
  exPress: a => M.exchangePress(a),
  exStillness: () => M.exchangeStillness(),
  exTick: ms => J(M.exchangeTick(ms)),
  ask: (intent, target, now, verdict = 0, reason = '') => J(M.companionIssue(intent, target, now, verdict, reason)),
  askTick: (now, verdict = 0, reason = '') => J(M.companionTick(now, verdict, reason)),
  askProgress: id => M.companionProgress(id), askComplete: id => M.companionComplete(id), askFail: (id, r) => M.companionFail(id, r),
  askSilent: reason => M.companionSilent(reason || ''),
  askFind: id => J(M.companionFind(id)),
};
export const Intent = { ComeAlongside: 0, HoldHere: 1, TakeUsAround: 2, BringMeBack: 3, LetMeDown: 4 };

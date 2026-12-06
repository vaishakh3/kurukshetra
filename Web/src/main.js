import '@fontsource/eczar/400.css'; import '@fontsource/eczar/500.css'; import '@fontsource/eczar/600.css'; import '@fontsource/rozha-one/400.css'; import '@fontsource/tiro-devanagari-sanskrit/400.css'; import '@fontsource/yatra-one/400.css'; import '@fontsource/martel/400.css'; import '@fontsource/martel/600.css'; import '@fontsource/martel/700.css'; import '@fontsource/mukta/500.css'; import '@fontsource/mukta/600.css';
import * as THREE from 'three';
import { core, t } from './core.js';
import { Input, defaultBinds, keyName } from './input.js';
import { Sound } from './audio.js';
import { UI } from './ui.js';
import { loadAssets, POSES } from './actors.js';
import { Game, CANCEL } from './game.js';
import { beats as day01 } from './day01.js';
import { beats as day02 } from './day02.js';
import { beats as day03 } from './day03.js';
import { beats as day04 } from './day04.js';
import { beats as day05 } from './day05.js';
import { beats as day06 } from './day06.js';
import { beats as day07 } from './day07.js';
import { beats as day08 } from './day08.js';
import { beats as day09 } from './day09.js';
import { beats as day10 } from './day10.js';
import { beats as day11 } from './day11.js';
import { beats as day12 } from './day12.js';
import { beats as day13 } from './day13.js';
import { beats as day14 } from './day14.js';
import { beats as day14n } from './day14n.js';
import { beats as day15 } from './day15.js';
import { beats as day16 } from './day16.js';
import { beats as day17 } from './day17.js';
import { beats as day18 } from './day18.js';
import { beats as after01 } from './after01.js';
import { beats as after02 } from './after02.js';
const beats = { ...day01, ...day02, ...day03, ...day04, ...day05, ...day06, ...day07, ...day08, ...day09, ...day10, ...day11, ...day12, ...day13, ...day14, ...day14n, ...day15, ...day16, ...day17, ...day18, ...after01, ...after02 }, PLAYABLE = ['D01', 'D02', 'D03', 'D04', 'D05', 'D06', 'D07', 'D08', 'D09', 'D10', 'D11', 'D12', 'D13', 'D14', 'D14N', 'D15', 'D16', 'D17', 'D18', 'A01', 'A02'], KEEP_FRESH = ['D01.Memory', 'D01.Reconnect'];
import { P } from './world.js';
import { EffectComposer } from 'three/addons/postprocessing/EffectComposer.js';
import { RenderPass } from 'three/addons/postprocessing/RenderPass.js';
import { GTAOPass } from 'three/addons/postprocessing/GTAOPass.js';
import { UnrealBloomPass } from 'three/addons/postprocessing/UnrealBloomPass.js';
import { ShaderPass } from 'three/addons/postprocessing/ShaderPass.js';
import { OutputPass } from 'three/addons/postprocessing/OutputPass.js';

const DEFAULTS = { assist: 1, textScale: 1, textSpeed: 1, autoAdvance: true, subtitleBg: true, highContrast: false, reduceMotion: false, navAssist: false, sensitivity: 1, invertY: false, pointerLock: true, rumble: true,
  volMaster: 0.8, volSfx: 0.8, volAmb: 0.7, volMusic: 0.6, quality: 'medium', gameSpeed: 1, binds: {} };
const settings = Object.assign({}, DEFAULTS, JSON.parse(localStorage.getItem('kuru.settings') || '{}'));
const saveSettings = () => localStorage.setItem('kuru.settings', JSON.stringify(settings));

const canvas = document.getElementById('view'), uiRoot = document.getElementById('ui');
const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, powerPreference: 'high-performance' });
renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFSoftShadowMap; renderer.toneMapping = THREE.ACESFilmicToneMapping; renderer.outputColorSpace = THREE.SRGBColorSpace;
const scene = new THREE.Scene(), camera = new THREE.PerspectiveCamera(55, 1, 0.15, 3000);
const applyQuality = () => { renderer.setPixelRatio(Math.min(devicePixelRatio, { low: 1, medium: 1.5, high: 2 }[settings.quality])); renderer.shadowMap.enabled = settings.quality !== 'low'; resize(); };
let composer = null, gtao = null, gradePass = null;
const Grade = { uniforms: { tDiffuse: { value: null }, time: { value: 0 }, grain: { value: 0.035 }, vig: { value: 0.32 } },
  vertexShader: 'varying vec2 vUv; void main(){ vUv = uv; gl_Position = projectionMatrix * modelViewMatrix * vec4(position,1.0); }',
  fragmentShader: 'uniform sampler2D tDiffuse; uniform float time, grain, vig; varying vec2 vUv; float h(vec2 p){ return fract(sin(dot(p, vec2(12.9898,78.233)) + time) * 43758.5453); } void main(){ vec3 c = texture2D(tDiffuse, vUv).rgb; float l = dot(c, vec3(0.2126,0.7152,0.0722)); c = mix(vec3(l), c, 1.10 - 0.16 * smoothstep(0.05, 0.3, c.r - c.b)); c = clamp(c, 0.0, 1.0); c = mix(c, c * c * (3.0 - 2.0 * c), 0.45); c += vec3(-0.012, 0.0, 0.018) * (1.0 - smoothstep(0.0, 0.45, l)); c *= mix(vec3(1.0), vec3(1.04, 1.0, 0.95), smoothstep(0.35, 0.9, l)); vec2 d = vUv - 0.5; c *= 1.0 - vig * dot(d, d) * 1.6; c += (h(vUv * 800.0) - 0.5) * grain; gl_FragColor = vec4(c, 1.0); }' };
function buildComposer() {
  const pr = renderer.getPixelRatio(), w = innerWidth * pr, h = innerHeight * pr;
  composer = new EffectComposer(renderer, new THREE.WebGLRenderTarget(w, h, { type: THREE.HalfFloatType, samples: 4 })); composer.addPass(new RenderPass(scene, camera));
  gtao = new GTAOPass(scene, camera, w, h); gtao.updateGtaoMaterial({ radius: 0.5, distanceExponent: 1.3, thickness: 1.2, scale: 1.25, samples: settings.quality === 'high' ? 16 : 8 }); gtao.blendIntensity = 0.9; composer.addPass(gtao);
  const ov = gtao.overrideVisibility.bind(gtao); gtao.overrideVisibility = () => { ov(); scene.traverse(o => { if (o.isPoints || o.isSprite || o.isLine) o.visible = false; else if (o.isMesh && (o === game?.world.dome || o.material.transparent || o.material.alphaTest > 0 || o.material.visible === false || o.material.depthWrite === false || o.material.blending !== THREE.NormalBlending)) o.visible = false; }); };
  composer.addPass(new ShaderPass({ uniforms: { tDiffuse: { value: null } }, vertexShader: Grade.vertexShader, fragmentShader: 'uniform sampler2D tDiffuse; varying vec2 vUv; void main(){ vec4 c = texture2D(tDiffuse, vUv); bvec3 b = isnan(c.rgb); if (b.x || b.y || b.z) c.rgb = vec3(0.0); gl_FragColor = vec4(clamp(c.rgb, 0.0, 40.0), 1.0); }' }));
  composer.addPass(new UnrealBloomPass(new THREE.Vector2(w, h), 0.22, 0.7, 0.92)); composer.addPass(new OutputPass()); gradePass = new ShaderPass(Grade); composer.addPass(gradePass);
}
const resize = () => { renderer.setSize(innerWidth, innerHeight, false); camera.aspect = innerWidth / innerHeight; camera.updateProjectionMatrix(); if (settings.quality !== 'low') buildComposer(); else composer = null; };
addEventListener('resize', resize);
const input = new Input(canvas, settings), sound = new Sound(settings), ui = new UI(uiRoot, input, sound, settings);
let game = null, running = false, atTitle = true;

async function boot() {
  applyQuality(); ui.fade(1, 0); ui.card.style.display = 'flex'; ui.card.style.opacity = 1; ui.card.innerHTML = '<div class="a">Kurukshetra</div><div class="c" id="ld">Loading…</div>';
  try {
    await core.boot(); await loadAssets(['arjuna', 'krishna', 'gandiva', 'chariot', 'chariot_far', 'horse', 'elephant', 'man', 'fallen_a', 'fallen_b', 'fallen_c', 'fallen_d', 'soldier', 'elder', 'youth', 'boy', 'bhima', 'ghatotkacha', 'satyaki', 'dhrishtadyumna', 'visoka', 'shankha', 'girika', 'virata', 'iravan', 'shikhandi', 'vetra', 'abhimanyu', 'jayadratha', 'karna', 'harita', 'kuvala', 'manika', 'alambusha', 'yudhishthira', 'drona', 'nakula', 'kripa', 'shalya', 'rank', 'rank_near', 'rank_b', 'rank_near_b'], p => { document.getElementById('ld').textContent = `Loading… ${Math.round(p * 100)}%`; });
  } catch (e) { ui.card.innerHTML = `<div class="a">Could not start</div><div class="c">${e.message}</div>`; throw e; }
  game = new Game({ renderer, scene, camera, input, ui, sound, settings }); window.__kuru = { game, core, POSES, settings, start, title, jump, look, get composer() { return composer; } };
  renderer.compile(scene, camera); ui.card.style.opacity = 0; ui.card.style.display = 'none'; requestAnimationFrame(loop); title();
}
let last = performance.now(), lookCam = null;
// look-dev: freeze the camera on an actor (used by the screenshot comparisons, not by play)
function look(actor, dist = 1.1, h = 1.6, yaw = 0.5, fov = 28) { if (!actor) { lookCam = null; return; } const g = actor.group, a = g.rotation.y + yaw, t = new THREE.Vector3(g.position.x, g.position.y + h, g.position.z); lookCam = { t, fov, p: new THREE.Vector3(t.x + Math.sin(a) * dist, t.y + 0.04, t.z + Math.cos(a) * dist) }; uiRoot.style.display = 'none'; }
function loop(now) {
  requestAnimationFrame(loop); const dt = Math.min(0.05, (now - last) / 1000) * (settings.gameSpeed || 1); last = now; input.poll();
  if (running && !ui.menuEl && input.consume('pause')) pauseMenu();
  if (running && !ui.menuEl && game.skippable && input.consume('skip') && !game.inExchange) skipScene();
  if (lookCam) { game.update(dt); camera.position.copy(lookCam.p); camera.fov = lookCam.fov; camera.updateProjectionMatrix(); camera.lookAt(lookCam.t); } else
  if (!ui.menuEl || atTitle) game.update(dt);
  if (composer) { gradePass.uniforms.time.value = now * 0.001 % 10; gradePass.uniforms.grain.value = settings.reduceMotion ? 0 : 0.035; composer.render(); } else renderer.render(scene, camera); input.endFrame();
}

// ---------- the campaign runner: asks the core which beat is live, stages it, and repeats ----------
async function run() {
  const id = game.runId; running = true; atTitle = false;
  try {
    while (id === game.runId) {
      const b = core.beat();
      if (b.finished) { await chapterEnd(); continue; }
      if (!PLAYABLE.includes(b.chapter)) { await outline(); return; }
      if (b.chapter === 'D02' && b.beat === 'D02.Open' && game.titled !== 'D02') { game.titled = 'D02'; ui.fade(0, 2); ui.title('Day Two', t('D02.Title'), 'A morning wind over the camp'); }
      if (b.chapter === 'D06' && b.beat === 'D06.Open' && game.titled !== 'D06') { game.titled = 'D06'; ui.fade(0, 2); ui.title('Day Six', t('D06.Title'), 'Dhrishtadyumna at the empty car'); }
      if (b.chapter === 'A01' && b.beat === 'A01.Open' && game.titled !== 'A01') { game.titled = 'A01'; ui.fade(0, 2); ui.title('After', t('A01.Title'), 'The nineteenth dawn'); }
      if (b.chapter === 'A02' && b.beat === 'A02.Open' && game.titled !== 'A02') { game.titled = 'A02'; ui.fade(0, 2); ui.title('After', t('A02.Title'), 'The blind king\'s hall'); }
      if (b.chapter === 'D18' && b.beat === 'D18.Open' && game.titled !== 'D18') { game.titled = 'D18'; ui.fade(0, 2); ui.title('Day Eighteen', t('D18.Title'), 'A handful of voices'); }
      if (b.chapter === 'D17' && b.beat === 'D17.Open' && game.titled !== 'D17') { game.titled = 'D17'; ui.fade(0, 2); ui.title('Day Seventeen', t('D17.Title'), 'Three raised hands'); }
      if (b.chapter === 'D16' && b.beat === 'D16.Open' && game.titled !== 'D16') { game.titled = 'D16'; ui.fade(0, 2); ui.title('Day Sixteen', t('D16.Title'), 'Inside the other camp'); }
      if (b.chapter === 'D15' && b.beat === 'D15.Open' && game.titled !== 'D15') { game.titled = 'D15'; ui.fade(0, 2); ui.title('Day Fifteen', t('D15.Title'), 'Between two cars'); }
      if (b.chapter === 'D14N' && b.beat === 'D14N.Open' && game.titled !== 'D14N') { game.titled = 'D14N'; ui.fade(0, 2); ui.title('The Fourteenth Night', t('D14N.Title'), 'By torchlight'); }
      if (b.chapter === 'D14' && b.beat === 'D14.Open' && game.titled !== 'D14') { game.titled = 'D14'; ui.fade(0, 2); ui.title('Day Fourteen', t('D14.Title'), 'Before the sun sets'); }
      if (b.chapter === 'D13' && b.beat === 'D13.Open' && game.titled !== 'D13') { game.titled = 'D13'; ui.fade(0, 2); ui.title('Day Thirteen', t('D13.Title'), 'The way in'); }
      if (b.chapter === 'D12' && b.beat === 'D12.Open' && game.titled !== 'D12') { game.titled = 'D12'; ui.fade(0, 2); ui.title('Day Twelve', t('D12.Title'), 'Called by name'); }
      if (b.chapter === 'D11' && b.beat === 'D11.Open' && game.titled !== 'D11') { game.titled = 'D11'; ui.fade(0, 2); ui.title('Day Eleven', t('D11.Title'), 'Inside the ring'); }
      if (b.chapter === 'D10' && b.beat === 'D10.Open' && game.titled !== 'D10') { game.titled = 'D10'; ui.fade(0, 2); ui.title('Day Ten', t('D10.Title'), 'Shikhandi before the palm standard'); }
      if (b.chapter === 'D09' && b.beat === 'D09.Open' && game.titled !== 'D09') { game.titled = 'D09'; ui.fade(0, 2); ui.title('Day Nine', t('D09.Title'), 'The ninth afternoon'); }
      if (b.chapter === 'D08' && b.beat === 'D08.Open' && game.titled !== 'D08') { game.titled = 'D08'; ui.fade(0, 2); ui.title('Day Eight', t('D08.Title'), 'The reed margin at dawn'); }
      if (b.chapter === 'D07' && b.beat === 'D07.Open' && game.titled !== 'D07') { game.titled = 'D07'; ui.fade(0, 2); ui.title('Day Seven', t('D07.Title'), 'The practice ground at dawn'); }
      if (b.chapter === 'D05' && b.beat === 'D05.Open' && game.titled !== 'D05') { game.titled = 'D05'; ui.fade(0, 2); ui.title('Day Five', t('D05.Title'), 'Satyaki at the Vrishni fires'); }
      if (b.chapter === 'D04' && b.beat === 'D04.Open' && game.titled !== 'D04') { game.titled = 'D04'; ui.fade(0, 2); ui.title('Day Four', t('D04.Title'), 'Bhima at the cooking fire'); }
      if (b.chapter === 'D03' && b.beat === 'D03.Open' && game.titled !== 'D03') { game.titled = 'D03'; ui.fade(0, 2); ui.title('Day Three', t('D03.Title'), 'The palm standard comes forward'); }
      if (b.saveAnchor && game.lastAnchor !== b.saveAnchor) { game.lastAnchor = b.saveAnchor; const slot = await core.autosave(); if (!String(slot).startsWith('!')) ui.toast('Saved'); }
      game.skippable = !!b.skip && ['D01.Memory', 'D01.Teaching'].includes(b.beat); if (game.skippable) ui.toast(`${input.label('skip')} · skip this scene`, 5000);
      game.control = true; const wasFresh = game.fresh; await beats[b.beat](game, b); if (wasFresh && game.fresh && !['D01.Memory', 'D01.Reconnect'].includes(b.beat)) game.fresh = false; else if (!['D01.Memory', 'D01.Reconnect'].includes(b.beat)) game.fresh = false;
    }
  } catch (e) { if (e !== CANCEL) { console.error(e); ui.toast('Something went wrong: ' + e.message, 8000); } }
}
async function skipScene() {
  const b = core.beat(); game.cancelAll(); ui.hideHud(); await ui.fade(1, 0.5); core.skip(); game.resetStage();
  ui.fade(0, 0.8); ui.showSub('', t(b.skipSummary), 'Summary of the skipped scene'); await new Promise(r => setTimeout(r, 6500)); ui.hideSub(); run();
}
async function start(fresh) {
  game.cancelAll(); ui.closeMenu(); sound.start(); game.resetStage(); game.lastAnchor = null; await ui.fade(1, 0.6);
  if (fresh) { core.newGame('D01'); ui.fade(0, 2.5); run(); ui.title('Day One', t('D01.Title'), 'Kurukshetra, before the conches'); }
  else { const b = core.beat(); game.lastAnchor = b.saveAnchor; if (PLAYABLE.includes(b.chapter) && !['D01.Roll', 'D01.Crisis', 'D02.Close', 'D03.Close', 'D04.Close', 'D04.Rise', 'D04.Farewell', 'D05.Calls', 'D05.Bench', 'D06.Turn', 'D06.Close'].includes(b.beat)) { if (b.beat === 'D04.Open') game.titled = 'D04'; if (b.beat === 'D05.Open') game.titled = 'D05'; if (b.beat === 'D06.Open') game.titled = 'D06'; if (b.beat === 'D02.Open') game.titled = 'D02'; if (b.beat === 'D03.Open') game.titled = 'D03'; ui.fade(0, 1.5); } run(); }
}
function jump(ids) { game.cancelAll(); core.newGame('D01'); for (const i of ids) { if (i === '@next') core.advance(); else if (i[0] === '>') { for (let n = 0; n < 200 && core.beat().beat !== i.slice(1); n++) { const b = core.beat(); if (b.finished) core.advance(); else core.complete(b.available[0]); } } else core.complete(i); } game.resetStage(); ui.closeMenu(); ui.fade(0, 0.3); sound.start(); run(); }

async function chapterEnd() {
  const s = core.state(); await core.autosave(); game.ui.hideHud();
  if (s.chapterId === 'D14N') {
    const stay = (s.values || {})['D14N.Dawn'] === 'stayed_by_him';
    await new Promise(res => ui.menu('The roll, fifteenth dawn', [{ html: `<table><tr><td>Ghatotkacha, son of Bhima and Hidimbi</td><td>fallen</td><td>To Karna's dart, in the night</td></tr><tr><td>The dart kept for Arjuna</td><td>spent</td><td></td></tr></table><p style="font-size:.9em">${stay ? 'Mitra kept a lamp lit beside him until it was light.' : 'Mitra carried the word to Bhima and left the lamp.'} Vasu's count goes on: three and one.</p>` }, { text: 'Continue to the fifteenth morning', run: res }], { note: 'Nobody slept.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'A01') {
    const closed = (s.values || {})['A01.OpenEntry'] === 'closed_on_testimony';
    await new Promise(res => ui.menu('The roll, after', [{ html: `<table><tr><td>Dhrishtadyumna, commander</td><td>fallen</td><td>In the night, unarmed. Seen by his driver</td></tr><tr><td>Shikhandi</td><td>fallen</td><td>In the night, awake</td></tr><tr><td>The five sons of Draupadi</td><td>fallen</td><td>Five lines</td></tr><tr><td>Vasu, rider</td><td>${closed ? 'fallen' : 'open'}</td><td>${closed ? 'Going toward the horses. Seen by Arjuna' : 'Thread cut, bells found, no witness'}</td></tr><tr><td>Karna, son of Kunti</td><td>fallen</td><td>Entered a second time, on this side</td></tr></table><p style="font-size:.9em">${closed ? 'Ila closed her brother\'s line on Arjuna\'s word.' : 'Ila left her brother\'s line open.'} She has stopped counting the names.</p>` }, { text: 'Continue to what came after', run: res }]));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'A02') {
    const answered = (s.values || {})['A02.Answer'] === 'answered';
    await new Promise(res => ui.menu('Kurukshetra', [{ html: `<p>${answered ? 'Sanjaya answered the king.' : 'Sanjaya let the silence stand.'}</p><p style="font-size:.9em">Eighteen days and what came after. This is the end of the campaign in this interim browser build. Every day can be replayed from the chapter list, and the other choices are still there to be made.</p>` }, { text: 'Return to the title', run: res }], { note: 'An original retelling. Passages marked as paraphrase follow the Mahabharata; the rest is invention, listed in the source ledger.' }));
    ui.closeMenu(); location.reload(); await new Promise(() => { });
  }
  if (s.chapterId === 'D18') {
    const stayed = (s.values || {})['D18.ByTheWater'] === 'stayed';
    await new Promise(res => ui.menu('The roll, eighteenth evening', [{ html: `<table><tr><td>Shalya, king of Madra, commander</td><td>fallen</td><td>To Yudhishthira's dart</td></tr><tr><td>Shakuni of Gandhara</td><td>fallen</td><td>To Sahadeva, as sworn</td></tr><tr><td>Duryodhana, son of Dhritarashtra</td><td>struck down</td><td>Alive at dusk, beside the lake</td></tr><tr><td>Arjuna's car</td><td>burnt</td><td>After Krishna stepped down</td></tr></table><p style="font-size:.9em">${stayed ? 'Bhima sat beside him until the light went.' : 'Bhima walked away and heard him naming his brothers.'} There was nobody left across the field to keep a roll.</p>` }, { text: 'Continue to what came after', run: res }]));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D17') {
    const eyes = (s.values || {})['D17.RideBack'] === 'met_their_eyes';
    await new Promise(res => ui.menu('The roll, seventeenth evening', [{ html: `<table><tr><td>Duhshasana, son of Dhritarashtra</td><td>fallen</td><td>To Bhima, as sworn</td></tr><tr><td>Karna, commander of the Kauravas</td><td>fallen</td><td>To Arjuna, his wheel in the earth</td></tr></table><p style="font-size:.9em">${eyes ? 'Arjuna rode back between the armies and looked at the men on both sides.' : 'Arjuna rode back between the armies looking over the horses.'} Nobody cheered.</p>` }, { text: 'Continue to the eighteenth morning', run: res }]));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D16') {
    const open = (s.values || {})['D16.Gift'] === 'gave_it_openly';
    await new Promise(res => ui.menu('The roll, sixteenth evening', [{ html: `<table><tr><td>Nakula, son of Madri</td><td>living</td><td>Taken by Karna and let go</td></tr><tr><td>Nakula's driver</td><td>fallen</td><td>To Karna</td></tr></table><p style="font-size:.9em">The roll gives no reason. ${open ? 'Across the field, the fourth line of spears is still talking about a gold ring.' : 'Across the field, a spearman has found a gold ring in the binding of his spear and told no one.'}</p>` }, { text: 'Continue to the seventeenth morning', run: res }]));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D15') {
    const own = (s.values || {})['D15.Afterward'] === 'owned_it_aloud';
    await new Promise(res => ui.menu('The roll, fifteenth evening', [{ html: `<table><tr><td>Drona, son of Bharadvaja</td><td>fallen</td><td>Seated, bow laid down, to Dhrishtadyumna</td></tr><tr><td>Ashvatthama, an elephant of the Malavas</td><td>fallen</td><td>To Bhima</td></tr><tr><td>Ashvatthama, son of Drona</td><td>living</td><td></td></tr></table><p style="font-size:.9em">${own ? 'Read aloud by the king: "Drona asked me if his son was dead. I said he was."' : 'The roll says nothing of what Drona was told.'} The king's car now stands on the ground.</p>` }, { text: 'Continue to the sixteenth morning', run: res }], { note: 'Karna is to command.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D14') {
    const stay = (s.values || {})['D14.Water'] === 'stayed_with_horses';
    await new Promise(res => ui.menu('The roll, fourteenth sunset', [{ html: `<table><tr><td>Jayadratha, king of Sindhu</td><td>fallen</td><td>To Arjuna, inside the day</td></tr><tr><td>Bhurishravas</td><td>fallen</td><td>Seated, unarmed, to Satyaki</td></tr><tr><td>Satyaki</td><td>living</td><td></td></tr></table><p style="font-size:.9em">${stay ? 'At noon Arjuna held a horse while Krishna drew an arrow from it.' : 'At noon Arjuna stood watch while Krishna watered the horses.'}</p>` }, { text: 'Continue to the fourteenth night', run: res }], { note: 'Neither side has sounded the retreat.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D13') {
    const name = (s.values || {})['D13.Passed'] === 'passed_a_name';
    await new Promise(res => ui.menu('The roll, thirteenth evening', [{ html: `<table><tr><td>Abhimanyu, son of Arjuna and Subhadra</td><td>fallen</td><td>Inside the wheel, alone</td></tr><tr><td>Sumitra, his driver</td><td>fallen</td><td>On the car</td></tr><tr><td>Roha, spear-carrier</td><td>living</td><td>Put out through the last ring</td></tr></table><p style="font-size:.9em">${name ? 'He sent out a name: Karna, who cut the bow from behind.' : 'He sent out his conch. It was heard outside the wheel.'}</p>` }, { text: 'Continue to the fourteenth morning', run: res }], { note: 'Arjuna has sworn: Jayadratha, before tomorrow\'s sunset.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D12') {
    const back = (s.values || {})['D12.Return'] === 'looked_back';
    await new Promise(res => ui.menu('The roll, twelfth evening', [{ html: `<table><tr><td>Bhagadatta of Pragjyotisha</td><td>fallen</td><td>With his elephant Supratika, to Arjuna</td></tr><tr><td>Yudhishthira</td><td>not taken</td><td>Satyajit stood at his wheel</td></tr></table><p style="font-size:.9em">${back ? 'When the horn stopped, Arjuna looked back, and stayed.' : 'When the horn stopped, Arjuna did not look. Krishna did.'}</p>` }, { text: 'Continue to the thirteenth morning', run: res }], { note: 'The sworn men were not finished. They will call again.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D11') {
    const now = (s.values || {})['D11.Judgment'] === 'judged_now';
    await new Promise(res => ui.menu('The roll, eleventh evening', [{ html: `<table><tr><td>Four of the king's ring</td><td>fallen</td><td>In front of his car, to Drona's arrows</td></tr><tr><td>Yudhishthira</td><td>not taken</td><td>Arjuna was near</td></tr></table><p style="font-size:.9em">${now ? 'Vetra was judged during the attack, and stood in the gap.' : 'Vetra was heard at night.'}</p>` }, { text: 'Continue to the twelfth morning', run: res }], { note: 'Drona withdrew at sunset.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D10') {
    const sat = (s.values || {})['D10.Visit'] === 'sat_with_him';
    await new Promise(res => ui.menu('The roll, tenth evening', [{ html: `<table><tr><td>Bhishma, son of Shantanu and Ganga</td><td>fallen, living</td><td>On the arrows, head to the east, until the sun turns north</td></tr></table><p style="font-size:.9em">${sat ? 'Arjuna sat down beside him.' : 'Arjuna stood apart, behind his head.'}</p>` }, { text: 'Continue to the eleventh morning', run: res }], { note: 'The field was quiet for the rest of the day.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D09') {
    const self = (s.values || {})['D09.Asked'] === 'asked_himself';
    await new Promise(res => ui.menu('The ninth night', [{ html: `<p>Krishna left the car a second time, with the whip, and was held at the tenth step.</p><p>Bhishma has told the way: Shikhandi in front, and Arjuna behind.</p><p style="font-size:.9em">${self ? 'Arjuna asked him.' : 'Yudhishthira asked him. Arjuna stood behind.'}</p>` }, { text: 'Continue to the tenth morning', run: res }], { note: 'Nobody walked in front.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D08') {
    const pass = (s.values || {})['D08.Message'] === 'message_passed';
    await new Promise(res => ui.menu('The roll, eighth evening', [{ html: `<table><tr><td>Iravan, son of Arjuna and Ulupi</td><td>fallen</td><td>By Alambusha, on false ground</td></tr><tr><td>Six sons of Subala</td><td>fallen</td><td>By Iravan's horse</td></tr></table><p style="font-size:.9em">${pass ? "Ulupi's word reached Arjuna's wheel, by a rider." : 'A cut reed stands in the dry ground. No one has come to it.'}</p>` }, { text: 'Continue to the ninth morning', run: res }], { note: 'The reeds have gone back to where they grow.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D07') {
    const seen = (s.values || {})['D07.Rhythm'] === 'recognised_change';
    await new Promise(res => ui.menu('The roll, seventh evening', [{ html: `<table><tr><td>Shankha, son of Virata</td><td>fallen</td><td>By Drona's hand, on the count of three</td></tr><tr><td>Virata</td><td>living</td><td>Got down from his son's car</td></tr></table><p style="font-size:.9em">${seen ? 'Arjuna saw the count change, and answered it.' : 'Arjuna answered the count as it was taught.'}</p>` }, { text: 'Continue to the eighth morning', run: res }], { note: 'One arrow is left in the straw.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D06') {
    const acc = (s.values || {})['D06.Account'] === 'believed_driver' ? 'The roll says the order was to wait, and the driver waited.' : 'The roll says the car was called for and did not come.';
    await new Promise(res => ui.menu('The roll, sixth evening', [{ html: `<table><tr><td>Bhima</td><td>living</td><td>Found on foot inside their lines</td></tr><tr><td>Visoka</td><td>living</td><td>Walked in beside the commander</td></tr></table><p style="font-size:.9em">${acc}</p>` }, { text: 'Continue to the seventh morning', run: res }], { note: 'Both men heard the same morning. One hearing is on the roll.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D05') {
    const v = s.values || {}, ord = { sons_first: 'You went to your sons first.', line_first: 'You stood with the line first.', runner_first: 'You heard the runner first.' }[v['D05.CallOrder']] || '', news = v['D05.NewsFirst'] === 'mother_first' ? 'Sudha heard it from you. Chitra heard it from the bowls.' : 'Chitra heard it from you. Sudha heard it from him.';
    await new Promise(res => ui.menu('The fifth evening', [{ html: `<table><tr><td>The ten sons of Satyaki</td><td>fallen</td><td>Named by Bhurishravas, and answered</td></tr><tr><td>Satyaki</td><td>living</td><td>Taken up on Bhima's car</td></tr></table><p style="font-size:.9em">${ord} ${news} The order will be remembered on the fourteenth day.</p>` }, { text: 'Continue to the sixth morning', run: res }], { note: 'No one kept a roll at this fire tonight. The campaign carries the order forward into Day 6.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D04') {
    const v = s.values || {}, fare = v['D04.Farewell'] === 'called_back' ? 'Bhima called him back and held him.' : 'Bhima let him go, laughing.';
    await new Promise(res => ui.menu('The roll, fourth evening', [{ html: `<table><tr><td>Ghatotkacha</td><td>came when thought of</td><td>Drove their host back before sunset</td></tr><tr><td>Vasu</td><td>kept the count</td><td>Three and one</td></tr><tr><td>Mitra</td><td>kept the lamp</td><td>Did not move</td></tr></table><p style="font-size:.9em">${fare} It will be remembered on the fourteenth night.</p>` }, { text: 'Continue to the fifth morning', run: res }], { note: 'What Ila wrote is what the campaign carries forward into Day 5.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D03') {
    const v = s.values || {}, pledge = v['D03.Pledge'] === 'spoke_first' ? 'You called your promise out before you touched him.' : 'You took hold of him and spoke only when he stopped.';
    const said = { both: 'Ila wrote one line for each of you.', own: 'Ila wrote, small, that you did not fight until he made you.', silent: 'Ila wrote that the car held.' }[v['D03.RollAnswer']] || '';
    await new Promise(res => ui.menu('The roll, third evening', [{ html: `<table><tr><td>Krishna</td><td>stepped down</td><td>Held by Arjuna at the tenth step</td></tr><tr><td>Arjuna</td><td>promised</td><td>To fight Bhishma in earnest. Krishna and Bhishma heard it</td></tr></table><p style="font-size:.9em">${pledge} ${said}</p>` }, { text: 'Continue to the fourth morning', run: res }], { note: 'What Ila wrote is what the campaign carries forward into Day 4.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  if (s.chapterId === 'D02') {
    const rows = Object.entries(s.roll || {}).filter(([, r]) => r.day === 2).map(([id, r]) => `<tr><td>${id[0].toUpperCase() + id.slice(1)}</td><td>${r.status}</td><td>${t(r.testimony || '')}</td></tr>`).join('');
    const said = { named: 'You told Ila his name and how he fell.', cloth: 'You gave Ila the cloth and let it speak.', silent: 'You told Ila nothing.' }[s.values?.['D02.RollAnswer']] || '';
    await new Promise(res => ui.menu('The roll, second evening', [{ html: `<table>${rows}<tr><td>The Kalinga king</td><td>fallen</td><td>By Bhima, fighting on foot</td></tr></table><p style="font-size:.9em">${said} ${s.values?.['D02.Reading'] === 'misled' ? 'You read a cloth before you read the hands under it.' : 'You found the left by its mend.'}</p>` }, { text: 'Continue to the third morning', run: res }], { note: 'What Ila wrote is what the campaign carries forward into Day 3.' }));
    ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave(); return;
  }
  const rows = Object.entries(s.roll || {}).map(([id, r]) => `<tr><td>${id[0].toUpperCase() + id.slice(1)}</td><td>${r.status}</td><td>${t(r.testimony || '')}</td></tr>`).join('') || '<tr><td colspan="3">No names were added by your hand today.</td></tr>';
  const pr = s.promises?.['Promise.Bells'], prTxt = !pr || pr.state === 'None' ? 'No promise was made.' : `The question for Vasu: <b>${pr.state.toLowerCase()}</b>${pr.method ? ' (' + pr.method + ')' : ''}.`;
  await new Promise(res => ui.menu('The roll, first evening', [{ html: `<table>${rows}<tr><td>Uttara</td><td>fallen</td><td>Struck down by Shalya</td></tr><tr><td>Shveta</td><td>fallen</td><td>By Bhishma's hand</td></tr></table><p style="font-size:.9em">${prTxt}</p>` }, { text: 'Continue to the second morning', run: res }], { note: 'What Ila wrote is what the campaign carries forward into Day 2.' }));
  ui.closeMenu(); const e = core.advance(); if (e) console.warn(e); await core.autosave();
}
async function outline() {
  running = true; game.resetStage(); game.world.setSky('dawn', 0); game.populateCamp(); game.placeChariot(P.chariot[0], P.chariot[1], Math.PI); game.placePlayer(...P.start); game.spawn('ila', P.ila[0], P.ila[1], { face: [P.ila[0] + 0.3, P.ila[1] - 2], pose: 'work' });
  sound.mood({ wind: 0.12, crowd: 0.03, drone: 0.1 }); game.world.dustAmount = 0.5; await ui.fade(0, 2); await ui.title('Day Seventeen', t('D17.Title'), 'The seventeenth morning');
  ui.setObjective('The seventeenth morning', 'Day 16 ends here in this interim build. Pause for the campaign outline.'); ui.toast('Day 16 complete · saved', 5000);
}
function outlineMenu() {
  const ch = ['D17', 'D18', 'A01', 'A02'];
  ui.menu('The days still to be built', [{ html: '<table>' + ch.map(c => `<tr><td style="white-space:nowrap;color:var(--gold)">${c.startsWith('A') ? 'After' : 'Day ' + c.slice(1).replace(/^0/, '').replace('14N', '14, night')}</td><td>${t(c + '.Title')}</td></tr>`).join('') + '</table>' }, { text: 'Back', run: pauseMenu }],
    { note: 'These chapters exist as route-complete outlines in the campaign data (fixed events, choices, save anchors) and pass the story audit, but they are not staged or playable yet.', onClose: pauseMenu });
}

// ---------- menus ----------
function title() {
  game?.cancelAll(); running = false; atTitle = true; ui.hideHud(); game.resetStage(); game.world.setSky('dawn', 0); game.placeChariot(P.chariot[0], P.chariot[1], Math.PI); game.mount(); game.populateCamp(); game.krishnaDrives = true;
  const c = game.chariot.pos; game.shot([c.x + 3.2, c.y + 2.5, c.z - 7.5], [c.x - 0.6, c.y + 1.9, c.z + 1], { fov: 34 }); game.cine.drift = new THREE.Vector3(-0.02, 0, 0); ui.fade(0, 1.5);
  const saves = core.saves().filter(s => s.status === 'Ok' || s.status === 'RecoveredFromBackup'), has = saves.length > 0;
  ui.menu('Kurukshetra', [
    { text: 'Continue', note: has ? 'From the most recent save' : 'No save yet', disabled: !has, run: () => { const st = core.load(''); if (st === 'Ok' || st === 'RecoveredFromBackup') { if (st !== 'Ok') ui.toast('The newest save was damaged; the backup was used.', 5000); start(false); } } },
    { text: 'New game', note: 'Day 1 · Between Two Armies', run: () => start(true) },
    { text: 'Load', run: () => savesMenu('load', title) }, { text: 'Settings and accessibility', run: () => settingsMenu(title) }, { text: 'About this build', run: () => about(title) },
  ], { clear: true, heading: 'h1', tag: 'Eighteen days. One field. Days 1 to 5 are playable here.', note: 'Interim browser build. The shipping game targets Unreal Engine 5; this build runs the same story logic so Days 1 to 5 can be played now. Runs offline: no account, no network, no recorded or generated voices.' });
}
function pauseMenu() {
  const b = core.beat(), inD1 = PLAYABLE.includes(b.chapter) && !b.finished;
  ui.menu('Paused', [
    { text: 'Resume', run: () => ui.closeMenu() },
    { text: 'Save', disabled: !inD1 || game.inExchange, note: inD1 ? 'Resumes from the start of this scene' : '', run: () => savesMenu('save', pauseMenu) }, { text: 'Load', run: () => savesMenu('load', pauseMenu) },
    ...(game.skippable ? [{ text: 'Skip this scene', note: 'A short summary is shown instead', run: () => { ui.closeMenu(); skipScene(); } }] : []),
    { text: 'Settings and accessibility', run: () => settingsMenu(pauseMenu) }, { text: 'Controls', run: () => controls(pauseMenu) }, { text: 'The days still to be built', run: outlineMenu },
    { text: 'Quit to title', run: () => { ui.closeMenu(); title(); } },
  ], { onClose: () => ui.closeMenu() });
}
function savesMenu(mode, back) {
  const list = core.saves(), by = Object.fromEntries(list.map(s => [s.slot, s])), items = [];
  const desc = s => !s || s.status === 'Missing' ? 'Empty' : (s.status === 'Ok' || s.status === 'RecoveredFromBackup') ? `Day ${s.day} · ${(tt => tt && tt !== s.chapter + '.Title' ? tt : 'not yet built')(t(s.chapter + '.Title'))}${s.status !== 'Ok' ? ' · recovered from backup' : ''}` : s.status === 'NewerVersion' ? 'Made by a newer version' : 'Damaged';
  const slots = mode === 'save' ? ['manual1', 'manual2', 'manual3'] : [...new Set([...list.map(s => s.slot), 'manual1', 'manual2', 'manual3'])];
  for (const slot of slots) { const s = by[slot], ok = s && (s.status === 'Ok' || s.status === 'RecoveredFromBackup');
    items.push({ text: slot.replace('manual', 'Slot ').replace('auto', 'Autosave '), note: desc(s), disabled: mode === 'load' && !ok, run: async () => { if (mode === 'save') { const e = await core.save(slot); ui.toast(e ? 'Could not save: ' + e : 'Saved'); back(); } else { const st = core.load(slot); if (st === 'Ok' || st === 'RecoveredFromBackup') start(false); else ui.toast('That save cannot be used: ' + st); } } }); }
  items.push({ text: 'Back', run: back }); ui.menu(mode === 'save' ? 'Save' : 'Load', items, { onClose: back, note: 'Saves keep what happened and what was promised, not positions. Each save is written to a temporary file, checked, and the previous one kept as a backup.' });
}
function settingsMenu(back) {
  const row = (label, key, kind, opts) => {
    const v = settings[key]; let ctl;
    if (kind === 'bool') ctl = `<input type="checkbox" data-k="${key}" ${v ? 'checked' : ''}>`; else if (kind === 'sel') ctl = `<select data-k="${key}">${opts.map(([val, name]) => `<option value="${val}" ${String(v) === String(val) ? 'selected' : ''}>${name}</option>`).join('')}</select>`;
    else ctl = `<input type="range" data-k="${key}" min="${opts[0]}" max="${opts[1]}" step="${opts[2]}" value="${v}">`; return `<label class="row"><span>${label}</span>${ctl}</label>`;
  };
  const html = row('Encounter assist', 'assist', 'sel', [[0, 'Story — wide timing, recovers by itself'], [1, 'Heroic — as designed'], [2, 'Challenge — narrow timing, no key hints']]) + row('Game speed', 'gameSpeed', 'sel', [[1, '100%'], [0.8, '80%'], [0.6, '60%']])
    + row('Navigation help (stronger markers)', 'navAssist', 'bool') + row('Text size', 'textScale', 'sel', [[0.85, 'Small'], [1, 'Normal'], [1.25, 'Large'], [1.5, 'Largest']]) + row('Subtitle background', 'subtitleBg', 'bool') + row('High contrast interface', 'highContrast', 'bool')
    + row('Lines advance by themselves', 'autoAdvance', 'bool') + row('Reading time', 'textSpeed', 'sel', [[0.8, 'Shorter'], [1, 'Normal'], [1.5, 'Longer'], [2.2, 'Longest']]) + row('Reduce camera motion and shake', 'reduceMotion', 'bool')
    + row('Look sensitivity', 'sensitivity', 'range', [0.3, 2.5, 0.1]) + row('Invert vertical look', 'invertY', 'bool') + row('Capture the mouse for looking', 'pointerLock', 'bool') + row('Controller vibration', 'rumble', 'bool')
    + row('Master volume', 'volMaster', 'range', [0, 1, 0.05]) + row('Effects', 'volSfx', 'range', [0, 1, 0.05]) + row('Ambience', 'volAmb', 'range', [0, 1, 0.05]) + row('Music', 'volMusic', 'range', [0, 1, 0.05])
    + row('Graphics quality', 'quality', 'sel', [['low', 'Low (no shadows)'], ['medium', 'Medium'], ['high', 'High']]);
  ui.menu('Settings and accessibility', [{ html, bind: d => d.addEventListener('input', e => { const k = e.target.dataset.k; if (!k) return; const el = e.target; settings[k] = el.type === 'checkbox' ? el.checked : (isNaN(+el.value) ? el.value : +el.value); saveSettings(); ui.applySettings(); sound.applyVolumes(); if (k === 'quality') applyQuality(); }) }, { text: 'Controls', run: () => controls(() => settingsMenu(back)) }, { text: 'Back', run: back }], { onClose: back, note: 'Every prompt shows its key or button; nothing in Day 1 relies on colour or sound alone.' });
}
function controls(back) {
  const names = { forward: 'Move forward', back: 'Move back', left: 'Move left', right: 'Move right', interact: 'Speak / act / continue', call: 'Call Krishna', brace: 'Brace', evade: 'Step aside', stillness: 'Stillness', cycle: 'Next person in view', skip: 'Skip scene', hint: 'Show a hint', pause: 'Pause' };
  const items = Object.keys(defaultBinds).map(a => ({ text: `${names[a]} — <b>${keyName(input.binds[a][0])}</b>`, note: 'Select, then press a new key', run: () => { ui.toast('Press a key for: ' + names[a], 4000); const h = e => { e.preventDefault(); e.stopPropagation(); removeEventListener('keydown', h, true); if (e.code !== 'Escape') { input.binds[a] = [e.code]; settings.binds[a] = [e.code]; saveSettings(); } controls(back); }; setTimeout(() => addEventListener('keydown', h, true), 50); } }));
  items.push({ text: 'Restore defaults', run: () => { settings.binds = {}; input.binds = structuredClone(defaultBinds); saveSettings(); controls(back); } }, { text: 'Back', run: back });
  ui.menu('Controls', items, { onClose: back, note: 'Mouse or right stick: look. Controller: A act, X brace, B step aside, Y call Krishna, LB stillness, RB next person, Start pause.' });
}
function about(back) {
  ui.menu('About this build', [{ html: `<p style="font-size:.9em;line-height:1.55">This is an interim browser build of Days 1 to 5, made while the Unreal Engine 5 build is waiting on engine access. It is not the shipping game.</p><p style="font-size:.9em;line-height:1.55">Story state, saves, recognition, Krishna's request channel and encounter timing run in the same C++ campaign core that the Unreal build will use, compiled here to WebAssembly. Characters, chariot and horse are original Blender sources (human base: MakeHuman/MPFB CC0 assets). Motion is procedural; sound is synthesised at runtime; there are no voices.</p><p style="font-size:.9em;line-height:1.55">The conversation on the chariot paraphrases the Bhagavad Gita (chapters 1–3 and 18) and each such line names its source. Ila, Vasu, Mitra, Dhruva and the Kalinga captain are invented for this telling and are recorded as inventions in the source ledger. The vision is not depicted.</p>` }, { text: 'Back', run: back }], { onClose: back });
}
boot();

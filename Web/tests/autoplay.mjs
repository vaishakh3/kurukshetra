// Drives the running interim build through Day 1 with synthetic input, as a route smoke test.
// usage: node autoplay.mjs <outDir> <choices e.g. "0,0,0,0,0"> [speed] [startJump ids comma]
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
import fs from 'fs';
const [out, choiceStr = '', speed = '3', jump = ''] = process.argv.slice(2); fs.mkdirSync(out, { recursive: true });
const b = await chromium.connectOverCDP('http://localhost:29229'); const ctx = b.contexts()[0];
let page = ctx.pages().find(p => p.url().includes(':5173')) || await ctx.newPage(); const errs = [];
page.on('console', m => { if (m.type() === 'error' || m.type() === 'warning') { const s = m.text(); if (!s.includes('404')) { errs.push(s.slice(0, 300)); console.log(m.type(), s.slice(0, 300)); } } }); page.on('pageerror', e => { errs.push(e.message); console.log('PAGEERR', e.message); });
for (const p of ctx.pages()) if (p !== page && /:517\d\/poselab/.test(p.url())) await p.close();   // a leftover pose-viewer tab in front throttles the game's frames
await page.bringToFront(); await page.goto('http://localhost:5173/'); await page.waitForFunction('window.__kuru', null, { timeout: 60000 }); await page.waitForTimeout(1500);
if (process.env.SUBHOLD) await page.evaluate(`window.__subHold = ${+process.env.SUBHOLD}`); if (process.argv[6]) await page.evaluate('window.__miss = true'); if (process.env.SECOND) await page.evaluate('window.__second = true'); if (process.env.D5FIRST) await page.evaluate(`window.__d5first = '${process.env.D5FIRST}'`); if (process.env.D2FIRST) await page.evaluate(`window.__d2first = '${process.env.D2FIRST}'`); await page.evaluate(([choices, speed, jump]) => {
  const K = window.__kuru, g = K.game, core = K.core; K.settings.gameSpeed = +speed; K.settings.textSpeed = 0.5; K.log = []; let ci = 0; const ch = choices ? choices.split(',').map(Number) : [];
  if (jump) K.jump(jump.split(',')); else K.start(true);
  const press = c => g.input.pending.add(c); const keyFor = { E: 'KeyE', Q: 'KeyQ', Space: 'Space', Shift: 'ShiftLeft', F: 'KeyF', K: 'KeyK' };
  const aim = p => { const cam = g.camera.position, dx = p.x - cam.x, dz = p.z - cam.z, D = Math.hypot(dx, dz); g.camYaw = Math.atan2(dx, dz); if (g.riding) g.camPitch = Math.asin(Math.max(-0.5, Math.min(0.9, (1.5 - (p.y - cam.y) * 30 / D) / 30))); else g.camPitch = Math.max(-0.5, Math.min(0.9, -Math.atan2(p.y - cam.y, D) + 0.05)); };
  let lastBeat = '';
  K.auto = setInterval(() => {
    try {
      const beat = core.beat(); if (beat.beat !== lastBeat) { lastBeat = beat.beat; K.log.push(beat.chapter + ':' + beat.beat + (beat.finished ? ':finished' : '')); }
      const vis = e => e && e.style.display !== 'none'; const ui = g.ui;
      if (ui.menuEl) { const bs = [...ui.menuEl.querySelectorAll('button')]; const c = bs.find(x => /Continue to/.test(x.textContent)); if (c) { K.menuAt ??= performance.now(); if (performance.now() - K.menuAt > (window.__subHold || 0)) { K.menuAt = null; c.click(); } } return; }
      if (vis(ui.choices)) { if (K.choiceSeen !== ci) { K.choiceSeen = ci; K.choiceAt = performance.now(); K.log.push('menu ' + ci); } if (performance.now() - K.choiceAt < 3500) return; const bs = ui.choices.querySelectorAll('button'); const i = Math.min(bs.length - 1, ch[ci] ?? 0); K.log.push('choice ' + ci + ' -> ' + bs[i].textContent.slice(0, 50)); ci++; bs[i].click(); return; }
      if (vis(ui.ex)) { const a = ui.ex.querySelector('.act'); if (a.classList.contains('now')) { const ks = a.querySelectorAll('kbd'), k = (ks.length > 1 && window.__second ? ks[1] : ks[0])?.textContent; if (k && !window.__miss) press(keyFor[k] || 'Space'); } return; }
      if (vis(ui.sub)) { if (!window.__subHold) press('KeyE'); else { if (K.subTxt !== ui.sub.textContent) { K.subTxt = ui.sub.textContent; K.subAt = performance.now(); } if (performance.now() - K.subAt > window.__subHold) press('KeyE'); } }
      if (vis(ui.prompt)) { const k = ui.prompt.querySelector('kbd')?.textContent; press(keyFor[k] || 'KeyE'); }
      if (g.look) { const pref = window.__d2first && g.look.targets.find(x => x.id === window.__d2first); const tg = (beat.beat === 'D02.Wind' ? (pref && !g.look.known.has(pref.id) ? pref : pref || g.look.targets.find(x => x.id === 'hari')) : null) || g.look.targets.find(x => !g.look.known.has(x.id)) || g.look.targets[ch.alongside || 0]; aim(typeof tg.at === 'function' ? tg.at() : tg.at); }
      else if (beat.beat === 'D01.Crisis' && vis(ui.reticle)) { const p = g.krishna.pos.clone(); p.y += 1.6; aim(p); }
      if (g.navTarget && g.control && !g.riding) { const p = g.player.pos, n = g.navTarget, d = Math.hypot(n.x - p.x, n.z - p.z); if (d > 1.2) { const st = Math.min(d - 1.0, 6); p.x += (n.x - p.x) / d * st; p.z += (n.z - p.z) / d * st; } }
      else if (g.control && !g.riding && !g.speaker && !g.cine) {
        const p = g.player.pos, go = (x, z, st = 5) => { const d = Math.hypot(x - p.x, z - p.z); if (d > 1) { p.x += (x - p.x) / d * Math.min(st, d); p.z += (z - p.z) / d * Math.min(st, d); } };
        if (beat.beat === 'D01.Yard') go(-13, 234.4); if (beat.beat === 'D01.Grove' && g.carrying) go(-176, 131, 3); if (beat.beat === 'D01.Channel' && p.z > 20) { p.z -= 3; p.x = -176 - 22 * (t => t * t * (3 - 2 * t))(Math.min(1, Math.max(0, (p.z - 90) / (20 - 90)))) + 5 * Math.sin(p.z * 0.09); }
      }
    } catch (e) { K.log.push('AUTOERR ' + e.message); }
  }, 120);
}, [choiceStr, speed, jump]);
let seen = 0, idle = 0, lastLen = 0, t0 = Date.now(), n = 0;
while (Date.now() - t0 < +(process.env.CAP || 600000)) {
  await page.waitForTimeout(+(process.env.EVERY || 2500)); if (process.env.EVERY) await page.screenshot({ path: `${out}/t${String(n++).padStart(3, '0')}.jpg`, type: 'jpeg', quality: 72 }); const log = await page.evaluate('window.__kuru.log');
  for (; seen < log.length; seen++) { console.log(((Date.now() - t0) / 1000).toFixed(0) + 's', log[seen]); if (!log[seen].startsWith('choice')) await page.screenshot({ path: `${out}/${String(n++).padStart(2, '0')}_${log[seen].replace(/[^\w.]/g, '_')}.jpg`, type: 'jpeg', quality: 70 }); }
  if (log.some(l => l.startsWith(process.env.UNTIL || 'D12'))) break; if (log.length === lastLen) idle++; else { idle = 0; lastLen = log.length; } if (idle > 40) { console.log('STALLED', JSON.stringify(await page.evaluate(() => { const g = window.__kuru.game, l = g.look; return l && { sel: l.sel, dwell: l.dwell, known: [...l.known], c: g.candidates(l.targets), yaw: g.camYaw, pitch: g.camPitch, riding: g.riding, cine: !!g.cine, time: g.time, waiters: g.waiters.length, sub: g.ui.sub.style.display, paused: g.paused, speaker: g.speaker && g.speaker.name, tris: window.__kuru.renderer?.info?.render?.triangles }; }))); await page.screenshot({ path: `${out}/stalled.jpg`, type: 'jpeg' }); break; }
}
await page.waitForTimeout(3000); await page.screenshot({ path: `${out}/end.jpg`, type: 'jpeg' });
console.log('STATE', JSON.stringify(await page.evaluate('(() => { const s = __kuru.core.state(); return { chapter: s.chapterId, beat: s.beatId, facts: s.facts, values: s.values, promises: s.promises, roll: s.roll, saves: __kuru.core.saves() }; })()')));
await page.evaluate('clearInterval(__kuru.auto); __kuru.settings.gameSpeed = 1; __kuru.settings.textSpeed = 1'); console.log('errors', errs.length); await b.close();

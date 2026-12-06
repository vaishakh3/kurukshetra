// the team's gallop in slow motion from the side, horses galloping in place: node _gait.mjs <outPrefix> [speed]
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const [out, sp = '9'] = process.argv.slice(2);
const b = await chromium.connectOverCDP('http://localhost:29229'); const page = b.contexts()[0].pages().find(p => p.url().includes(':5173')) || await b.contexts()[0].newPage();
await page.bringToFront(); await page.goto('http://localhost:5173/'); await page.waitForFunction('window.__kuru'); await page.waitForTimeout(1500);
await page.evaluate(() => { const K = window.__kuru; K.jump(['>D01.Between']); for (const e of document.querySelectorAll('#ui > *, .hud')) e.style.opacity = 0; }); await page.waitForTimeout(5000);
await page.evaluate(sp => { const K = window.__kuru, g = K.game, c = g.chariot.group; c.updateMatrixWorld(true); const P = (x, y, z) => c.localToWorld(new (c.position.constructor)(x, y, z)).toArray();
  g.shot(P(8.5, 1.2, 3.2), P(1.3, 1.1, 3.2), { fov: 26 }); g.chariot.horses.forEach((h, i) => { h.group.visible = i === 3; }); for (const h of g.chariot.horses) { const u = h.update.bind(h); h.update = (dt, cam) => { h.speed = sp; u(dt, cam); }; } K.settings.gameSpeed = 0.12; }, +sp);
await page.waitForTimeout(800); for (let i = 0; i < 12; i++) { await page.screenshot({ path: `${out}_${String(i).padStart(2, '0')}.jpg`, type: 'jpeg', quality: 85 }); await page.waitForTimeout(260); }
await page.evaluate('__kuru.settings.gameSpeed = 1'); await b.close();

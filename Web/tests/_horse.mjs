// close-ups of the chariot team in the running game: node _horse.mjs <outPrefix>
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const [out] = process.argv.slice(2);
const b = await chromium.connectOverCDP('http://localhost:29229'); const page = b.contexts()[0].pages().find(p => p.url().includes(':5173'));
await page.bringToFront(); await page.goto('http://localhost:5173/'); await page.waitForFunction('window.__kuru'); await page.waitForTimeout(1500);
await page.evaluate(() => { const K = window.__kuru; K.jump(['>D01.Between']); for (const e of document.querySelectorAll('#ui > *, .hud')) e.style.opacity = 0; }); await page.waitForTimeout(5000);
const views = [[1.0, 1.8, 8.6, 0.6, 1.7, 5, 30], [4.2, 1.9, 8.4, 0.9, 1.6, 5, 30], [6, 1.7, 5, 0.9, 1.4, 4.6, 34], [3.4, 1.8, 6.6, 1.6, 1.75, 5.4, 30]];
let i = 0; for (const v of views) {
  await page.evaluate(v => { const g = window.__kuru.game, c = g.chariot.group; c.updateMatrixWorld(true); const P = (x, y, z) => c.localToWorld(new (c.position.constructor)(x, y, z)).toArray(); g.shot(P(v[0], v[1], v[2]), P(v[3], v[4], v[5]), { fov: v[6] }); }, v);
  await page.waitForTimeout(700); await page.screenshot({ path: `${out}_${i++}.jpg`, type: 'jpeg', quality: 88 }); }
await b.close();

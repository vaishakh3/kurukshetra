// frames every 1.5 s from a jump, pressing interact like a player, to review a beat shot by shot
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const [out, jump, n = '12', gap = '1500', skip = '0'] = process.argv.slice(2);
const b = await chromium.connectOverCDP('http://localhost:29229'); const page = b.contexts()[0].pages().find(p => p.url().includes(':5173')) || await b.contexts()[0].newPage(); page.on('pageerror', e => console.log('PAGEERR', e.message));
await page.bringToFront(); await page.goto('http://localhost:5173/'); await page.waitForFunction('window.__kuru'); await page.waitForTimeout(1500);
await page.evaluate(j => { const K = window.__kuru, g = K.game; K.settings.textSpeed = 0.6; K.jump(j.split(',')); setInterval(() => { const ui = g.ui, vis = e => e && e.style.display !== 'none'; if (vis(ui.sub) || vis(ui.prompt)) g.input.pending.add('KeyE'); }, 900); }, jump);
await page.waitForTimeout(+skip * 1000);
for (let i = 0; i < +n; i++) { await page.waitForTimeout(+gap); await page.screenshot({ path: `${out}_${String(i).padStart(2, '0')}.jpg`, type: 'jpeg', quality: 80 }); }
await b.close();

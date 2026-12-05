// usage: node _cast.mjs <outPrefix> <jump,ids> <seconds> <castId,...> [dist] [height]   close views of named cast members as they stand in play; lists who is on stage
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const [out, jump, secs, ids, dist = 1.9, ht = 1.35] = process.argv.slice(2);
const b = await chromium.connectOverCDP('http://localhost:29229'); const page = b.contexts()[0].pages()[0]; page.on('pageerror', e => console.log('PAGEERR', e.message));
await page.bringToFront(); await page.goto('http://localhost:5173/'); await page.waitForFunction('window.__kuru', null, { timeout: 60000 }); await page.waitForTimeout(1500);
await page.evaluate(j => window.__kuru.jump(j.split(',')), jump); await page.waitForTimeout(secs * 1000);
console.log(await page.evaluate(() => Object.entries(window.__kuru.game.cast).filter(([, h]) => h.group.visible).map(([k]) => k).join(' ')));
for (const id of ids.split(',')) { const ok = await page.evaluate(([id, d, h]) => { const K = window.__kuru, c = K.game.cast[id]; if (!c) return false; K.look(c, d, h, 0.5, 34); return true; }, [id, +dist, +ht]); if (!ok) { console.log('absent', id); continue; } await page.waitForTimeout(1200); await page.screenshot({ path: `${out}_${id}.jpg`, type: 'jpeg', quality: 88 }); }
process.exit(0);

// usage: node _beat.mjs <outPrefix> <jump,ids> <seconds,seconds,...>   frames of one beat played at normal speed, with nothing skipped
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const [out, jump, times] = process.argv.slice(2);
const b = await chromium.connectOverCDP('http://localhost:29229'); const page = b.contexts()[0].pages()[0]; page.on('pageerror', e => console.log('PAGEERR', e.message));
await page.bringToFront(); await page.goto('http://localhost:5173/'); await page.waitForFunction('window.__kuru', null, { timeout: 60000 }); await page.waitForTimeout(1500);
await page.evaluate(j => { const K = window.__kuru; K.settings.textSpeed = 1; K.jump(j.split(',')); }, jump);
let last = 0, i = 0; for (const s of times.split(',').map(Number)) { await page.waitForTimeout((s - last) * 1000); last = s; await page.screenshot({ path: `${out}_${i++}.jpg`, type: 'jpeg', quality: 86 }); }
process.exit(0);

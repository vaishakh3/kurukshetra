// usage: node _fallen.mjs <out.jpg>   close view of one knot of the fallen on the Day 2 field
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const b = await chromium.connectOverCDP('http://localhost:29229'); const page = b.contexts()[0].pages()[0]; page.on('pageerror', e => console.log('PAGEERR', e.message));
await page.bringToFront(); await page.goto('http://localhost:5173/'); await page.waitForFunction('window.__kuru', null, { timeout: 60000 }); await page.waitForTimeout(1500);
await page.evaluate(() => { const K = window.__kuru; K.jump(['@next', '>D02.Kalinga']); }); await page.waitForTimeout(9000);
console.log(JSON.stringify(await page.evaluate(([d, h]) => { const K = window.__kuru, w = K.game.world, f = w.fallen[0], e = f.instanceMatrix.array; const p = { x: e[12], y: e[13], z: e[14] }; K.look({ group: { rotation: { y: 0 }, position: p } }, d, h, 0.6, 40); return { p, vis: f.visible, n: f.count }; }, [+(process.argv[3] || 6), +(process.argv[4] || 0.2)])));
await page.waitForTimeout(1500); await page.screenshot({ path: process.argv[2], type: 'jpeg', quality: 88 }); process.exit(0);

// usage: node _look.mjs <outPrefix> <beat:seconds>...   screenshots the running build a few seconds after jumping to each beat
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const [out, ...specs] = process.argv.slice(2);
const b = await chromium.connectOverCDP('http://localhost:29229'); const ctx = b.contexts()[0]; const page = await ctx.newPage(); await page.setViewportSize({ width: 1600, height: 900 });
page.on('pageerror', e => console.log('PAGEERR', e.message));
await page.goto('http://localhost:' + (process.env.PORT || 5173) + '/'); await page.waitForFunction('window.__kuru', null, { timeout: 60000 }); await page.waitForTimeout(1500);
let i = 0; for (const s of specs) { const [beat, sec = '6'] = s.split(':'); await page.evaluate(b => window.__kuru.jump(['>' + b]), beat); await page.waitForTimeout(+sec * 1000); if (process.env.JS) await page.evaluate(process.env.JS); await page.waitForTimeout(300); await page.screenshot({ path: `${out}_${i++}.jpg`, quality: 88 }); }
await page.close(); process.exit(0);

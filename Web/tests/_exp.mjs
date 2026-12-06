// usage: node _exp.mjs <outPrefix> <beat> <seconds> <js>...   screenshots the build at a beat after evaluating each snippet (K = window.__kuru)
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const [out, jump, secs, ...js] = process.argv.slice(2);
const b = await chromium.connectOverCDP('http://localhost:29229'); const page = b.contexts()[0].pages()[0]; page.on('pageerror', e => console.log('PAGEERR', e.message));
await page.bringToFront(); await page.goto("http://localhost:5173/" + (process.env.Q || "")); await page.waitForFunction('window.__kuru', null, { timeout: 60000 }); await page.waitForTimeout(1500);
await page.evaluate(j => window.__kuru.jump(j.split(',')), jump); await page.waitForTimeout(secs * 1000);
let i = 0; for (const s of js) { console.log(await page.evaluate(s => { const K = window.__kuru; return String(eval(s)); }, s)); await page.waitForTimeout(900); await page.screenshot({ path: `${out}_${i++}.jpg`, type: 'jpeg', quality: 85 }); }
process.exit(0);

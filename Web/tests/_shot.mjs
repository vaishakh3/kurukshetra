// usage: node _shot.mjs <outPrefix> [--js "code run after load"] <url>...   (needs `npx vite --port 5174` for poselab.html)
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
let [out, ...urls] = process.argv.slice(2), js = ''; if (urls[0] === '--js') { js = urls[1]; urls = urls.slice(2); }
const b = await chromium.connectOverCDP('http://localhost:29229'); const ctx = b.contexts()[0]; const page = await ctx.newPage(); await page.setViewportSize({ width: 1800, height: 800 });
page.on('pageerror', e => console.log('PAGEERR', e.message));
let i = 0; for (const u of urls) { await page.goto('http://localhost:5174/' + u); await page.waitForFunction('window.ready', null, { timeout: 60000 }); if (js) console.log(JSON.stringify(await page.evaluate(js))); await page.waitForTimeout(500); await page.screenshot({ path: `${out}_${i++}.jpg`, quality: 90 }); }
await page.close(); process.exit(0);

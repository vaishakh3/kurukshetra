// usage: node probe.mjs <out.jpg> <jump ids> <waitMs> [js to eval and print]
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const [out, jump, wait = '6000', js = ''] = process.argv.slice(2);
const b = await chromium.connectOverCDP('http://localhost:29229'); const ctx = b.contexts()[0];
const page = ctx.pages().find(p => p.url().includes(':5173')) || await ctx.newPage();
page.on('pageerror', e => console.log('PAGEERR', e.message));
{ const cdp = await ctx.newCDPSession(page); await cdp.send('Network.setCacheDisabled', { cacheDisabled: true }); }
await page.goto('http://localhost:5173/'); await page.waitForFunction('window.__kuru', null, { timeout: 60000 }); await page.waitForTimeout(1200);
await page.evaluate(j => { const K = window.__kuru; K.settings.textSpeed = 0.5; if (j === 'start') K.start(true); else K.jump(j.split(',')); K.auto = setInterval(() => { const g = K.game; if (g.navTarget && g.control && !g.riding) { const p = g.player.pos, n = g.navTarget, d = Math.hypot(n.x - p.x, n.z - p.z); if (d > 1.2) { p.x += (n.x - p.x) / d * (d - 1); p.z += (n.z - p.z) / d * (d - 1); } } const pr = g.ui.prompt; if (pr && pr.style.display !== 'none') g.input.pending.add('KeyE'); }, 150); }, jump);
await page.waitForTimeout(+wait); if (js) { console.log(JSON.stringify(await page.evaluate(js))); await page.waitForTimeout(900); }
await page.screenshot({ path: out, type: 'jpeg', quality: 85 }); await page.evaluate('clearInterval(window.__kuru.auto)'); process.exit(0);

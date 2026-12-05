import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const b = await chromium.connectOverCDP('http://localhost:29229'); const page = await b.contexts()[0].newPage(); await page.setViewportSize({ width: 1600, height: 900 });
page.on('pageerror', e => console.log('PAGEERR', e.message));
await page.goto('http://localhost:5173/'); await page.waitForTimeout(9000); await page.screenshot({ path: '/home/ubuntu/work/menu_0.jpg', quality: 88 });
const btns = await page.$$eval('button', bs => bs.map(x => x.textContent.trim()).filter(Boolean)); console.log(JSON.stringify(btns));
for (const name of ['Settings', 'Accessibility', 'Controls', 'Chapters']) { const el = await page.$(`button:has-text("${name}")`); if (el) { await el.click(); await page.waitForTimeout(700); await page.screenshot({ path: `/home/ubuntu/work/menu_${name}.jpg`, quality: 88 }); console.log(name, JSON.stringify(await page.$$eval('button', bs => bs.map(x => x.textContent.trim()).filter(Boolean).slice(0, 30)))); await page.keyboard.press('Escape'); await page.waitForTimeout(400); } }
await page.close(); process.exit(0);

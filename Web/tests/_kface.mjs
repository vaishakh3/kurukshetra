// Krishna's head in the running game, from the front, three-quarter and side. usage: node _kface.mjs <outPrefix> [jump]
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const [out, jump = '>D01.Between', hide = ''] = process.argv.slice(2);
const b = await chromium.connectOverCDP('http://localhost:29229'); const ctx = b.contexts()[0];
const page = ctx.pages().find(p => p.url().includes(':5173')) || await ctx.newPage(); page.on('pageerror', e => console.log('PAGEERR', e.message));
await page.bringToFront(); await page.goto('http://localhost:5173/?hs=0.02'); await page.waitForFunction('window.__kuru', null, { timeout: 60000 }); await page.waitForTimeout(1500);
await page.evaluate(j => { const K = window.__kuru; K.settings.gameSpeed = 2; K.jump(j.split(',')); }, jump); await page.waitForTimeout(7000);
const info = await page.evaluate(() => { const K = window.__kuru, g = K.game; K.settings.gameSpeed = 0.001; for (const e of document.querySelectorAll('body *')) if (e.tagName !== 'CANVAS' && !e.querySelector('canvas')) e.style.visibility = 'hidden';
  const k = g.krishna; if (!k) return null; let head; k.group.traverse(o => { if (o.isBone && /^head$/i.test(o.name)) head = o; }); const p = head.getWorldPosition(new (head.position.constructor)()); const q = head.getWorldQuaternion(new (head.quaternion.constructor)()); const f = new (head.position.constructor)(0, 0, 1).applyQuaternion(q); window.__kh = { p, yaw: k.group.rotation.y }; return { p: [p.x, p.y, p.z], yaw: k.yaw ?? k.group.rotation.y, f: [f.x, f.y, f.z] }; });
console.log(JSON.stringify(info)); console.log(await page.evaluate(h => { const n = []; window.__kuru.game.krishna.group.traverse(o => { if (o.isMesh) { n.push(o.name + ':' + o.material.name); if (h && new RegExp(h).test(o.name)) o.visible = false; } }); return n.join(' '); }, hide)); if (info) {
  const shots = [[0, 0.8, 20], [0.45, 0.68, 20], [0.8, 0.1, 20], [0.5, -0.65, 20]];
  for (let i = 0; i < shots.length; i++) { await page.evaluate(([r, f, fov]) => { const g = window.__kuru.game, k = g.krishna; let head; k.group.traverse(o => { if (o.isBone && /^head$/i.test(o.name)) head = o; }); const V = head.position.constructor, p = head.getWorldPosition(new V()), q = head.getWorldQuaternion(new head.quaternion.constructor()), F = new V(0, 0, 1).applyQuaternion(q); F.y = 0; F.normalize(); const R = new V(F.z, 0, -F.x), y = p.y - 0.02;
      g.shot([p.x + R.x * r + F.x * f, y + 0.02, p.z + R.z * r + F.z * f], [p.x, y, p.z], { fov }); }, shots[i]); await page.waitForTimeout(900); await page.screenshot({ path: `${out}_${i}.png` }); } }
await b.close();

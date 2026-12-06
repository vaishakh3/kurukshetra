// Stills without the HUD: jump to a beat, wait for its first choice, then take the listed camera shots.
// usage: node _hero.mjs <outPrefix> <jump> '<json [[pos],[look],fov]...>' [waitFor: choice|<seconds>]
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
const [out, jump, shotsJ, waitFor = 'choice', pre = ''] = process.argv.slice(2), shots = JSON.parse(shotsJ);
const b = await chromium.connectOverCDP('http://localhost:29229'); const ctx = b.contexts()[0];
const page = ctx.pages().find(p => p.url().includes(':5173')) || await ctx.newPage(); page.on('pageerror', e => console.log('PAGEERR', e.message));
await page.bringToFront(); await page.goto("http://localhost:5173/?hs=" + (process.env.HS ?? 1)); await page.waitForFunction('window.__kuru', null, { timeout: 60000 }); await page.waitForTimeout(1500);
await page.evaluate(([jump]) => { window.__heroSpeed = +(new URLSearchParams(location.search).get("hs") ?? 1); const K = window.__kuru, g = K.game; K.settings.gameSpeed = 2; K.settings.textSpeed = 0.5; K.jump(jump.split(','));
  K.auto = setInterval(() => { const ui = g.ui, vis = e => e && e.style.display !== 'none'; if (vis(ui.choices)) { K.atChoice = true; return; } if (vis(ui.sub)) g.input.pending.add('KeyE'); if (vis(ui.prompt)) g.input.pending.add('KeyE');
    if (g.navTarget && g.control && !g.riding) { const p = g.player.pos, n = g.navTarget, d = Math.hypot(n.x - p.x, n.z - p.z); if (d > 1.2) { const st = Math.min(d - 1.0, 6); p.x += (n.x - p.x) / d * st; p.z += (n.z - p.z) / d * st; } } }, 120); }, [jump]);
if (waitFor === 'choice') await page.waitForFunction('window.__kuru.atChoice', null, { timeout: 240000 }); else await page.waitForTimeout(+waitFor * 1000);
const org = await page.evaluate(pre => { const K = window.__kuru, g = K.game; clearInterval(K.auto); K.settings.gameSpeed = window.__heroSpeed ?? 1; for (const e of document.querySelectorAll('body *')) if (e.tagName !== 'CANVAS' && !e.querySelector('canvas')) e.style.visibility = 'hidden'; return pre ? new Function('g', 'K', pre)(g, K) : null; }, pre);
if (org) { console.log(JSON.stringify(org)); const [ox, oy, oz, yaw] = org, c = Math.cos(yaw), sn = Math.sin(yaw), tr = ([r, u, f]) => [ox + r * c + f * sn, oy + u, oz - r * sn + f * c]; for (const s of shots) { s[0] = tr(s[0]); s[1] = tr(s[1]); } }   // pre may return [x,y,z,yaw]: shots are then right/up/forward of it
for (let i = 0; i < shots.length; i++) { const [pos, look, fov] = shots[i]; await page.evaluate(([pos, look, fov]) => { const g = window.__kuru.game; g.shot(pos, look, { fov }); }, [pos, look, fov]); await page.waitForTimeout(1200); await page.screenshot({ path: `${out}_${i}.png` }); }
await b.close();

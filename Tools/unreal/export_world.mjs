// Bakes a browser-build scene's scenery to Intermediate/KuruGlb/<name>.glb for the Unreal import.
//   node Tools/unreal/export_world.mjs world_d01 D01            (needs `npx vite` running in Web/ and Chrome on CDP 29229)
import { chromium } from '/home/ubuntu/tools/pw/node_modules/playwright-core/index.mjs';
import fs from 'node:fs';
const [name = 'world_d01', jump = 'D01', opt = '{}'] = process.argv.slice(2);
const b = await chromium.connectOverCDP('http://localhost:29229'); const page = b.contexts()[0].pages()[0]; page.on('pageerror', e => console.log('PAGEERR', e.message));
await page.bringToFront(); await page.goto('http://localhost:5173/'); await page.waitForFunction('window.__kuru', null, { timeout: 60000 }); await page.waitForTimeout(1500);
await page.evaluate(j => { const K = window.__kuru; K.settings.textSpeed = 1; K.jump(j.split(',')); }, jump);
await page.waitForTimeout(9000);
const r = await page.evaluate(async o => { const r = await window.__kuru.exportWorld(o); if (o.dry) return r; const u = new Uint8Array(r.glb); let s = ''; for (let i = 0; i < u.length; i += 0x8000) s += String.fromCharCode.apply(null, u.subarray(i, i + 0x8000)); return { b64: btoa(s), meshes: r.meshes, tris: r.tris, skipped: r.skipped }; }, JSON.parse(opt));
if (r.stats) { console.log(r.mats, 'materials'); for (const x of r.stats) console.log(Math.round(x[1]), x[0]); process.exit(0); }
fs.mkdirSync('Intermediate/KuruGlb', { recursive: true }); fs.writeFileSync(`Intermediate/KuruGlb/${name}.glb`, Buffer.from(r.b64, 'base64'));
console.log(name, r.meshes, 'meshes', Math.round(r.tris), 'tris', (r.b64.length * 0.75 / 1e6).toFixed(1), 'MB; skipped:', [...new Set(r.skipped)].join(', ').slice(0, 600));
process.exit(0);

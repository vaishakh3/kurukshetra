// Development tool: bakes the standing scenery of the current scene (ground, tents, props; no people, sky or particles)
// into one glTF so the Unreal build can import the same set the browser build stages. Used by Tools/unreal/export_world.mjs.
import * as THREE from 'three';
import { GLTFExporter } from 'three/examples/jsm/exporters/GLTFExporter.js';
import { mergeGeometries } from 'three/examples/jsm/utils/BufferGeometryUtils.js';

export async function exportWorld(scene, { maxInstances = 60000, centre = null, radius = 1e9, big = 400, dry = false } = {}) {
  scene.updateMatrixWorld(true);
  const by = new Map(), skipped = [], stats = [], sigs = new Map(); const C = centre ? new THREE.Vector3(centre[0], 0, centre[1]) : null, bb = new THREE.Box3(), bc = new THREE.Vector3(), bs = new THREE.Vector3();
  const key = m => { const k = [m.color?.getHexString(), m.map?.uuid, m.normalMap?.uuid, (m.roughness ?? 0.9).toFixed(1), (m.metalness ?? 0).toFixed(1), m.side, m.alphaTest || 0, m.vertexColors ? 1 : 0].join('|'); if (!sigs.has(k)) sigs.set(k, m); return sigs.get(k); };
  const visible = o => { for (let p = o; p; p = p.parent) if (!p.visible) return false; return true; };
  const skinnedUnder = o => { for (let p = o; p; p = p.parent) if (p.userData?.actor || p.isSkinnedMesh || p.isBone) return true; return false; };
  const VC = new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 0.75, side: THREE.DoubleSide }); VC.name = 'VC';
  scene.traverse(o => {
    if (!o.isMesh || o.isSkinnedMesh || !visible(o) || skinnedUnder(o) || /^(Chariot|Wheel)/.test(o.name)) return;
    const m = Array.isArray(o.material) ? o.material[0] : o.material;
    if (!m || m.isShaderMaterial || (m.isMeshBasicMaterial && m.transparent) || m.isPointsMaterial || m.isSpriteMaterial || (m.transparent && m.opacity < 0.5 && !m.alphaTest)) { skipped.push(o.name || o.type); return; }
    if (o.isInstancedMesh && o.count > maxInstances) { skipped.push(`${o.name || 'instanced'} x${o.count}`); return; }
    const mats = [];
    if (o.isInstancedMesh) { const im = new THREE.Matrix4(); for (let i = 0; i < o.count; i++) { o.getMatrixAt(i, im); mats.push(new THREE.Matrix4().multiplyMatrices(o.matrixWorld, im)); } } else mats.push(o.matrixWorld);
    const g0 = o.geometry; let ii = -1;
    for (const mw of mats) {
      ii++; let g = o.geometry.clone().applyMatrix4(mw); if (g.index) g = g.toNonIndexed();
      if (C) { g.computeBoundingBox(); bb.copy(g.boundingBox); bb.getCenter(bc); bb.getSize(bs); bc.y = 0; if (Math.max(bs.x, bs.z) < big && bc.distanceTo(C) > radius) continue; }
      g.computeBoundingBox(); stats.push([g.attributes.position.count / 3, o.name || o.parent?.name || (o.isInstancedMesh ? 'inst' + o.count : 'mesh') + '_' + g.boundingBox.getSize(new THREE.Vector3()).toArray().map(v => v > 50 ? Math.round(v) : '.').join('x') + '_' + (m.color?.getHexString() || ''), m.name || m.type]);
      for (const k of Object.keys(g.attributes)) if (!['position', 'normal', 'uv'].includes(k) && !(k === 'color' && m.vertexColors && (!o.isInstancedMesh || g0.attributes.tintMask))) g.deleteAttribute(k);
      if (!g.attributes.normal) g.computeVertexNormals();
      if (!g.attributes.uv) g.setAttribute('uv', new THREE.BufferAttribute(new Float32Array(g.attributes.position.count * 2), 2));
      g.morphAttributes = {};
      // companies of men: the shader mixes each man's cloth colour into his painted vertex colour by tintMask; bake that in
      let tint = null;
      if (o.isInstancedMesh && o.instanceColor && g0.attributes.color && g0.attributes.tintMask) { const c = new THREE.Color(); o.getColorAt(ii, c); const col = g.attributes.color, tm = g0.attributes.tintMask; for (let v = 0; v < col.count; v++) { const t = tm.getX(g0.index ? g0.index.getX(v) : v), k = t > 1.5 ? 0 : t; col.setXYZ(v, col.getX(v) * (1 - k + k * c.r), col.getY(v) * (1 - k + k * c.g), col.getZ(v) * (1 - k + k * c.b)); } tint = VC; }
      else if (o.isInstancedMesh && o.instanceColor) tint = (o.userData.kuruTint ||= (() => { const c = new THREE.Color(), a = new THREE.Color(0, 0, 0); for (let i = 0; i < o.count; i++) { o.getColorAt(i, c); a.add(c); } a.multiplyScalar(1 / Math.max(1, o.count)); const t = m.clone(); t.color.multiply(a); t.userData = {}; return t; })());
      const mk = tint === VC ? VC : tint ? key(tint) : Math.max(bs.x, bs.z) >= big && C ? (m.userData.kuruGround = true, m) : key(m); if (!by.has(mk)) by.set(mk, []); by.get(mk).push(g);
    }
  });
  if (dry) { const agg = new Map(); for (const [t, a, b] of stats) agg.set(a + '/' + b, (agg.get(a + '/' + b) || 0) + t); return { stats: [...agg].sort((a, b) => b[1] - a[1]).slice(0, 40), mats: by.size, skipped }; }
  // glTF has no separate coverage map: fold alphaMap into the colour map's alpha channel
  const withAlpha = m => { if (!m.alphaMap?.image) return m.map ?? null; const a = m.alphaMap.image, w = a.width, h = a.height, c = document.createElement('canvas'); c.width = w; c.height = h; const x = c.getContext('2d');
    if (m.map?.image) x.drawImage(m.map.image, 0, 0, w, h); else { x.fillStyle = '#fff'; x.fillRect(0, 0, w, h); } const d = x.getImageData(0, 0, w, h), t = document.createElement('canvas'); t.width = w; t.height = h; const y = t.getContext('2d'); y.drawImage(a, 0, 0); const ad = y.getImageData(0, 0, w, h);
    for (let i = 0; i < d.data.length; i += 4) d.data[i + 3] = ad.data[i + 1]; x.putImageData(d, 0, 0); const tx = new THREE.CanvasTexture(c); tx.colorSpace = THREE.SRGBColorSpace; tx.wrapS = (m.map || m.alphaMap).wrapS; tx.wrapT = (m.map || m.alphaMap).wrapT; tx.flipY = (m.map || m.alphaMap).flipY; return tx; };
  const out = new THREE.Scene(); let n = 0, tris = 0;
  for (const [m, gs] of by) {
    const mat = new THREE.MeshStandardMaterial({ color: m.color?.clone() ?? new THREE.Color(0.5, 0.5, 0.5), roughness: m.roughness ?? 0.9, metalness: m.metalness ?? 0, map: withAlpha(m), normalMap: m.normalMap ?? null, side: m.side, alphaTest: m.alphaTest || 0, vertexColors: !!m.vertexColors && gs.every(g => g.attributes.color) });
    for (const g of gs) if (!mat.vertexColors) g.deleteAttribute('color');
    mat.name = m.userData.kuruGround ? `World_Ground${n}` : `World_${String(n).padStart(3, '0')}_${(m.name || 'mat').replace(/[^A-Za-z0-9]/g, '')}`;
    const mesh = new THREE.Mesh(mergeGeometries(gs), mat); mesh.name = mat.name; out.add(mesh); n++; tris += mesh.geometry.attributes.position.count / 3;
  }
  const glb = await new GLTFExporter().parseAsync(out, { binary: true, maxTextureSize: 2048 });
  return { glb, meshes: n, tris, skipped };
}

// Pose lab: one figure, three views. poselab.html?kind=krishna&pose=reins&walk=1.4&talk=1&t=2.5
import * as THREE from 'three';
import { RoomEnvironment } from 'three/addons/environments/RoomEnvironment.js';
import { loadAssets, Human, POSES } from './actors.js';
const q = new URLSearchParams(location.search), kind = q.get('kind') || 'arjuna', canvas = document.getElementById('c');
const r = new THREE.WebGLRenderer({ canvas, antialias: true }); r.setSize(innerWidth, innerHeight); r.toneMapping = THREE.ACESFilmicToneMapping; r.shadowMap.enabled = true;
const scene = new THREE.Scene(); scene.background = new THREE.Color(0x5a5248); scene.environment = new THREE.PMREMGenerator(r).fromScene(new RoomEnvironment(), 0.04).texture; scene.environmentIntensity = 0.5;
const sun = new THREE.DirectionalLight(0xffe2c0, 3); sun.position.set(3, 6, 4); sun.castShadow = true; sun.shadow.mapSize.set(2048, 2048); sun.shadow.bias = -0.0004; sun.shadow.normalBias = 0.04; Object.assign(sun.shadow.camera, { left: -3, right: 3, top: 3, bottom: -3 }); scene.add(sun);
const floor = new THREE.Mesh(new THREE.PlaneGeometry(20, 20), new THREE.MeshStandardMaterial({ color: 0x6a5c4c })); floor.rotation.x = -Math.PI / 2; floor.receiveShadow = true; scene.add(floor);
// ?role=bhishma dresses the figure as the game does (its model, scale, tints and hidden parts), so the viewer shows what play shows
let h; if (q.get('role')) { const { TINT } = await import('./game.js'), [k, scale, tints, hid] = TINT[q.get('role')]; await loadAssets([k]); h = new Human(k, { tints, hide: hid || null }); } else if (kind === 'elephant') { const { Elephant } = await import('./actors.js'); await loadAssets([kind]); h = new Elephant(); h.setPose = () => {}; } else { await loadAssets([kind]); h = new Human(kind); } scene.add(h.group); window.h = h; window.POSES = POSES;
if (q.get('p')) Object.assign(POSES[q.get('pose')] ||= {}, JSON.parse(q.get('p'))); if (q.get('pose')) h.setPose(q.get('pose')); if (q.get('grip')) { h.grip = { l: 1, r: 1 }; h.gripFwd = true; }
const walk = +q.get('walk') || 0, zoom = +q.get('zoom') || 1, cy = +q.get('cy') || 0.95, tx = +q.get('tx') || 0, tz = +q.get('tz') || 0; h.talking = !!q.get('talk');
const cams = [[0, 0, 1], [1, 0, 0.001], [-0.7, 0.25, 0.75]].map(d => { const c = new THREE.PerspectiveCamera(30, innerWidth / 3 / innerHeight, 0.1, 50); c.position.set(tx + d[0] * 4.4 / zoom, cy + d[1] * 4 / zoom, tz + d[2] * 4.4 / zoom); c.lookAt(tx, cy, tz); return c; });
let t = 0; const step = dt => { t += dt; h.speed = walk; h.update(dt); };
const draw = () => { r.setScissorTest(true); cams.forEach((c, i) => { const w = innerWidth / 3; r.setViewport(i * w, 0, w, innerHeight); r.setScissor(i * w, 0, w, innerHeight); r.render(scene, c); }); };
// ?t= steps the figure a fixed time and holds, so a frame can be compared across edits
if (q.get('t')) { for (let i = 0; i < +q.get('t') * 60; i++) step(1 / 60); draw(); window.ready = true; }
else { let last = performance.now(); const loop = n => { step(Math.min(0.05, (n - last) / 1000)); last = n; draw(); window.ready = true; requestAnimationFrame(loop); }; requestAnimationFrame(loop); }

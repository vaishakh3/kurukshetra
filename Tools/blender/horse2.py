"""Horse v2. Run: blender -b --python Tools/blender/horse2.py -- <out_dir> [--norender] [--noexport]
Anatomical volumes (ellipsoids and tapered capsules) are unioned by a voxel remesh and smoothed into one hide;
the armature is the same generated rig as v1 (bones b_<joint>, horse faces -Y) so the runtime gaits are unchanged.
Coat markings are vertex colours; mane, forelock and tail are alpha hair cards; tack is wrapped onto the body by ray casts."""
import bpy, bmesh, sys, os, math
import numpy as np
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H

out = sys.argv[sys.argv.index("--") + 1]
tex = os.path.join(out, "textures2"); os.makedirs(tex, exist_ok=True)
web = os.path.join(out, "..", "..", "Web", "public", "assets")
bpy.ops.wm.read_factory_settings(use_empty=True)
col = bpy.context.scene.collection
rng = np.random.default_rng(11)

# ---- rig: identical joints to v1 so bone names and rest axes match the runtime ----
S = [("hip", None, (0, 0.62, 1.42), (0.27, 0.30)), ("belly", "hip", (0, 0.15, 1.36), (0.30, 0.34)), ("chest", "belly", (0, -0.40, 1.40), (0.28, 0.36)),
     ("withers", "chest", (0, -0.62, 1.55), (0.20, 0.26)), ("neck1", "withers", (0, -0.88, 1.78), (0.13, 0.20)), ("neck2", "neck1", (0, -1.04, 1.98), (0.10, 0.15)),
     ("head", "neck2", (0, -1.14, 2.10), (0.11, 0.13)), ("muzzle", "head", (0, -1.42, 1.86), (0.08, 0.09)), ("nose", "muzzle", (0, -1.56, 1.74), (0.065, 0.065)),
     ("tail1", "hip", (0, 0.86, 1.48), (0.06, 0.06)), ("tail2", "tail1", (0, 1.02, 1.25), (0.07, 0.07)), ("tail3", "tail2", (0, 1.08, 0.80), (0.06, 0.06)), ("tail4", "tail3", (0, 1.10, 0.45), (0.03, 0.03))]
for s, sx in (("L", 1), ("R", -1)):
    S += [("fthigh" + s, "chest", (sx * 0.19, -0.44, 1.10), (0.12, 0.15)), ("fknee" + s, "fthigh" + s, (sx * 0.19, -0.46, 0.66), (0.060, 0.065)),
          ("ffet" + s, "fknee" + s, (sx * 0.19, -0.45, 0.20), (0.042, 0.046)), ("fhoof" + s, "ffet" + s, (sx * 0.19, -0.50, 0.03), (0.065, 0.07)),
          ("hthigh" + s, "hip", (sx * 0.20, 0.62, 1.10), (0.15, 0.20)), ("hstifle" + s, "hthigh" + s, (sx * 0.20, 0.50, 0.78), (0.085, 0.11)),
          ("hhock" + s, "hstifle" + s, (sx * 0.20, 0.74, 0.56), (0.052, 0.06)), ("hfet" + s, "hhock" + s, (sx * 0.20, 0.70, 0.18), (0.042, 0.046)),
          ("hhoof" + s, "hfet" + s, (sx * 0.20, 0.64, 0.03), (0.065, 0.07))]
idx = {n: i for i, (n, *_) in enumerate(S)}
me = bpy.data.meshes.new("Tmp"); me.from_pydata([p for _, _, p, _ in S], [(idx[par], idx[n]) for n, par, _, _ in S if par], []); me.update()
tmp = bpy.data.objects.new("Tmp", me); col.objects.link(tmp); bpy.context.view_layer.objects.active = tmp; tmp.select_set(True)
tmp.modifiers.new("Skin", "SKIN"); me.skin_vertices[0].data[0].use_root = True
bpy.ops.object.skin_armature_create(modifier="Skin")
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE"); arm.name = "Horse_Rig"
for b in arm.data.bones:
    best = min(S, key=lambda s: (Vector(s[2]) - b.tail_local).length); b.name = "b_" + best[0]
bpy.data.objects.remove(tmp)

# ---- body volumes ----
bm = bmesh.new()
def ell(c, r, rx=0.0):
    q = bmesh.ops.create_uvsphere(bm, u_segments=24, v_segments=16, radius=1.0)
    bmesh.ops.transform(bm, matrix=Matrix.Translation(c) @ Matrix.Rotation(math.radians(rx), 4, "X") @ Matrix.Diagonal((*r, 1)), verts=q["verts"])
def cap(p0, p1, r0, r1, sx=1.0):
    p0, p1 = Vector(p0), Vector(p1); n = max(2, int((p1 - p0).length / 0.04))
    for i in range(n + 1):
        t = i / n; r = r0 + (r1 - r0) * t; ell(p0.lerp(p1, t), (r * sx, r, r))
# trunk
ell((0, 0.10, 1.225), (0.31, 0.54, 0.33)); ell((0, -0.34, 1.22), (0.295, 0.34, 0.40)); ell((0, -0.44, 1.47), (0.10, 0.26, 0.13), -12)
ell((0, 0.56, 1.31), (0.285, 0.33, 0.31), 10); ell((0, 0.20, 1.44), (0.14, 0.42, 0.09)); ell((0, -0.50, 1.04), (0.20, 0.16, 0.16))
# neck: crest and throat lines, flattened sideways
NK = 0.80
cap((0, -0.40, 1.55), (0, -0.66, 1.90), 0.19, 0.155, NK); cap((0, -0.66, 1.90), (0, -0.90, 2.09), 0.155, 0.12, NK); cap((0, -0.90, 2.09), (0, -1.07, 2.12), 0.12, 0.10, NK)   # crest
cap((0, -0.58, 1.20), (0, -0.84, 1.62), 0.24, 0.16, 0.76); cap((0, -0.84, 1.62), (0, -1.02, 1.92), 0.16, 0.105, 0.76)                                                          # throat line
cap((0, -0.50, 1.38), (0, -0.76, 1.76), 0.23, 0.17, NK); cap((0, -0.76, 1.76), (0, -1.00, 2.02), 0.17, 0.12, NK)                                                              # fill
# head: skull, cheek, face, muzzle, chin
ell((0, -1.15, 2.05), (0.110, 0.145, 0.128), 35); ell((0, -1.12, 1.91), (0.098, 0.135, 0.175), 20)
cap((0, -1.22, 2.02), (0, -1.50, 1.74), 0.098, 0.066, 0.86); cap((0, -1.18, 1.89), (0, -1.47, 1.68), 0.074, 0.054, 0.9)
ell((0, -1.535, 1.70), (0.070, 0.064, 0.068), 40)
for sx in (-1, 1):
    ell((sx * 0.070, -1.20, 2.085), (0.042, 0.052, 0.036), 35)                       # brow ridge
    ell((sx * 0.038, -1.565, 1.715), (0.026, 0.026, 0.030), 40)                      # nostril flare
    # forehand: shoulder blade, upper arm, forearm, knee, cannon, fetlock, pastern, hoof
    ell((sx * 0.185, -0.42, 1.22), (0.12, 0.19, 0.32), -18); ell((sx * 0.20, -0.47, 1.02), (0.098, 0.145, 0.16), 15)
    cap((sx * 0.19, -0.45, 0.98), (sx * 0.19, -0.46, 0.68), 0.102, 0.064, 0.9); ell((sx * 0.19, -0.468, 0.66), (0.064, 0.070, 0.080))
    cap((sx * 0.19, -0.455, 0.60), (sx * 0.19, -0.45, 0.24), 0.050, 0.044, 0.88); ell((sx * 0.19, -0.44, 0.20), (0.054, 0.064, 0.058))
    cap((sx * 0.19, -0.455, 0.17), (sx * 0.19, -0.49, 0.09), 0.048, 0.054)
    # hind: thigh mass, buttock, gaskin, hock, cannon, fetlock, pastern
    ell((sx * 0.165, 0.60, 1.10), (0.135, 0.25, 0.30), 12); ell((sx * 0.13, 0.80, 1.14), (0.12, 0.13, 0.24), 5)
    cap((sx * 0.20, 0.52, 0.90), (sx * 0.20, 0.72, 0.60), 0.118, 0.068, 0.85); ell((sx * 0.20, 0.76, 0.565), (0.060, 0.080, 0.086), -15)
    cap((sx * 0.20, 0.74, 0.52), (sx * 0.20, 0.70, 0.23), 0.054, 0.047, 0.88); ell((sx * 0.20, 0.70, 0.19), (0.055, 0.066, 0.058))
    cap((sx * 0.20, 0.685, 0.16), (sx * 0.20, 0.655, 0.09), 0.048, 0.055)
    # surface muscle: point of shoulder, triceps, pectoral, forearm, masseter, point of hip, stifle, quadriceps, hamstring, gaskin, rib spring
    ell((sx * 0.20, -0.575, 1.16), (0.075, 0.085, 0.10), -10); ell((sx * 0.235, -0.27, 1.19), (0.075, 0.13, 0.17), -30)
    ell((sx * 0.085, -0.585, 1.05), (0.09, 0.08, 0.11)); ell((sx * 0.215, -0.47, 0.86), (0.062, 0.078, 0.13))
    ell((sx * 0.088, -1.16, 1.89), (0.040, 0.10, 0.12), 20)
    ell((sx * 0.175, 0.36, 1.47), (0.07, 0.10, 0.06)); ell((sx * 0.205, 0.42, 1.02), (0.075, 0.10, 0.11))
    ell((sx * 0.235, 0.60, 1.22), (0.075, 0.19, 0.20), 14)
    ell((sx * 0.212, 0.60, 0.78), (0.058, 0.08, 0.13), -30); ell((sx * 0.265, 0.05, 1.26), (0.075, 0.30, 0.22))
    for y in (-0.505, 0.635):                                                          # hooves: sloped frusta
        q = bmesh.ops.create_cone(bm, cap_ends=True, segments=20, radius1=0.084, radius2=0.064, depth=0.11)
        bmesh.ops.transform(bm, matrix=Matrix.Translation((sx * (0.19 if y < 0 else 0.20), y, 0.055)) @ Matrix.Diagonal((0.9, 1.08, 1, 1)), verts=q["verts"])
cap((0, 0.84, 1.45), (0, 0.98, 1.30), 0.055, 0.035)                                    # dock
me = bpy.data.meshes.new("Horse"); bm.to_mesh(me); bm.free()
horse = bpy.data.objects.new("Horse", me); col.objects.link(horse)
bpy.ops.object.select_all(action="DESELECT"); bpy.context.view_layer.objects.active = horse; horse.select_set(True)
r = horse.modifiers.new("R", "REMESH"); r.mode = "VOXEL"; r.voxel_size = 0.011; bpy.ops.object.modifier_apply(modifier="R")
# smooth the unions into one hide, but keep the legs and head crisp
m = horse.data; co = np.zeros(len(m.vertices) * 3, np.float32); m.vertices.foreach_get("co", co); co = co.reshape(-1, 3)
vg = horse.vertex_groups.new(name="smooth"); wsm = np.clip((co[:, 2] - 0.55) / 0.5, 0.12, 1.0); wsm[(co[:, 1] < -1.08)] *= 0.45; wsm[co[:, 2] < 0.11] = 0.0
for i, v in enumerate(wsm): vg.add([i], float(v), "REPLACE")
s = horse.modifiers.new("S", "LAPLACIANSMOOTH"); s.iterations = 7; s.lambda_factor = 2.0; s.vertex_group = "smooth"; s.use_volume_preserve = True
bpy.ops.object.modifier_apply(modifier="S")
s = horse.modifiers.new("S2", "SMOOTH"); s.iterations = 5; s.factor = 0.5; bpy.ops.object.modifier_apply(modifier="S2")
d = horse.modifiers.new("D", "DECIMATE"); d.ratio = 26000 / max(1, len(m.polygons) * 2); bpy.ops.object.modifier_apply(modifier="D")
horse.vertex_groups.remove(horse.vertex_groups["smooth"])
for p in m.polygons: p.use_smooth = True
print("HORSE tris", sum(len(p.vertices) - 2 for p in m.polygons))
co = np.zeros(len(m.vertices) * 3, np.float32); m.vertices.foreach_get("co", co); co = co.reshape(-1, 3)

# ---- weights: smooth falloff from the bone segments, legs restricted to their own side ----
bones = [(b.name, np.array(b.head_local, np.float32), np.array(b.tail_local, np.float32)) for b in arm.data.bones]
def seg_d(p, a, b):
    ab = b - a; t = np.clip(((p - a) @ ab) / max(ab @ ab, 1e-9), 0, 1); return np.linalg.norm(p - (a + t[:, None] * ab), axis=1)
W = np.zeros((len(co), len(bones)), np.float32)
for j, (nm, a, b) in enumerate(bones):
    dd = seg_d(co, a, b); leg = nm[-1] in "LR" and nm[2] in "fh" and nm not in ("b_head",)
    sig = 0.07 if leg else (0.10 if "tail" in nm else 0.16); w = np.exp(-(dd / sig) ** 2)
    if leg:
        sx = 1 if nm.endswith("L") else -1; w *= (co[:, 0] * sx > -0.01)
        if "thigh" not in nm: w *= (co[:, 2] < max(a[2], b[2]) + 0.10)
    else: w *= np.clip((co[:, 2] - 0.80) / 0.25, 0, 1)
    if "tail" in nm: w *= (co[:, 1] > 0.80)
    W[:, j] = w
top = np.argsort(-W, axis=1)[:, :4]; W2 = np.zeros_like(W); np.put_along_axis(W2, top, np.take_along_axis(W, top, 1), 1); W2 /= np.maximum(W2.sum(1, keepdims=True), 1e-9)
for j, (nm, _, _) in enumerate(bones):
    g = horse.vertex_groups.new(name=nm)
    for i in np.nonzero(W2[:, j] > 0.01)[0]: g.add([int(i)], float(W2[i, j]), "REPLACE")
horse.parent = arm; horse.modifiers.new("Armature", "ARMATURE").object = arm

# ---- coat: vertex colours (white-grey coat, darker skin on muzzle, eyes, knees and lower legs, dark hooves) ----
def sm(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
x, y, z = co.T; nz = (np.sin(x * 37 + y * 23) * np.sin(y * 31 + z * 29) * np.sin(z * 41 + x * 17)) * 0.5 + 0.5
c = np.tile(np.array([0.69, 0.665, 0.62], np.float32), (len(co), 1)) * (0.93 + 0.07 * nz)[:, None]
_r = np.random.default_rng(11); dap = np.zeros(len(co))                                # grey dapples over quarters, flank and shoulder
for _ in range(240):
    q = co[_r.integers(len(co))]
    if q[2] < 0.95 or q[1] < -0.62: continue
    d2 = ((co - q) ** 2).sum(1); r0 = 0.030 + _r.random() * 0.022; dap = np.maximum(dap, np.exp(-d2 / (r0 * r0)) - 0.9 * np.exp(-d2 / (r0 * r0 * 0.30)))
dap = np.clip(dap, 0, 1) * (0.35 + 0.65 * sm(-0.1, 0.5, y)) * sm(0.95, 1.15, z); c *= (1 - 0.09 * dap)[:, None]
fb = (_r.random(len(co)) > 0.94) * sm(0.8, 1.2, z); c = c * (1 - fb[:, None] * 0.22)                 # flea-bitten flecks
grey = np.array([0.15, 0.13, 0.125], np.float32); pink = np.array([0.42, 0.27, 0.24], np.float32)
dm = sm(-1.30, -1.46, y) * (z < 1.95); c = c * (1 - dm[:, None] * 0.85) + grey * dm[:, None] * 0.85
pm = np.exp(-(((np.abs(x) - 0.03) / 0.03) ** 2 + ((y + 1.585) / 0.025) ** 2 + ((z - 1.70) / 0.03) ** 2)); c = c * (1 - pm[:, None] * 0.6) + pink * 0.4 * pm[:, None] * 0.6
em = np.exp(-(((np.abs(x) - 0.105) / 0.04) ** 2 + ((y + 1.245) / 0.05) ** 2 + ((z - 2.045) / 0.042) ** 2)); c = c * (1 - em[:, None] * 0.85) + grey * 0.4 * em[:, None] * 0.85
lm = (1 - sm(0.12, 0.80, z)) * 0.48; c = c * (1 - lm[:, None]) + grey * 1.5 * lm[:, None]
c *= (0.70 + 0.30 * sm(0.85, 1.5, z))[:, None]                                         # belly and inner legs a little dirtier
hoof = z < 0.112; c[hoof] = np.array([0.045, 0.038, 0.032]) * (0.7 + 0.6 * nz[hoof])[:, None]
m.calc_loop_triangles() if False else None
_n = np.zeros(len(m.vertices) * 3, np.float32); m.vertices.foreach_get("normal", _n); _n = _n.reshape(-1, 3)
_e = np.zeros(len(m.edges) * 2, np.int32); m.edges.foreach_get("vertices", _e); _e = _e.reshape(-1, 2)
_P = np.c_[x, y, z]; _acc = np.zeros_like(_P); _cnt = np.zeros(len(_P))
np.add.at(_acc, _e[:, 0], _P[_e[:, 1]]); np.add.at(_acc, _e[:, 1], _P[_e[:, 0]]); np.add.at(_cnt, _e[:, 0], 1); np.add.at(_cnt, _e[:, 1], 1)
_cv = ((_acc / np.maximum(_cnt, 1)[:, None] - _P) * _n).sum(1)
for _ in range(6):
    _a2 = np.zeros(len(_P)); np.add.at(_a2, _e[:, 0], _cv[_e[:, 1]]); np.add.at(_a2, _e[:, 1], _cv[_e[:, 0]]); _cv = 0.5 * _cv + 0.5 * _a2 / np.maximum(_cnt, 1)
_k = np.clip(1.0 - np.clip(_cv, 0, None) * 1500.0, 0.50, 1.0) * (1 + np.clip(-_cv, 0, None) * 150.0).clip(1, 1.04); c = c * _k[:, None]
ca = m.color_attributes.new("Col", "FLOAT_COLOR", "POINT"); ca.data.foreach_set("color", np.c_[c, np.ones(len(c))].astype(np.float32).ravel()); m.color_attributes.active_color = ca; m.color_attributes.render_color_index = 0
m_coat = bpy.data.materials.new("Horse_Coat"); m_coat.use_nodes = True; nt = m_coat.node_tree; pb = nt.nodes["Principled BSDF"]
a = nt.nodes.new("ShaderNodeVertexColor"); a.layer_name = "Col"; nt.links.new(a.outputs[0], pb.inputs["Base Color"]); pb.inputs["Roughness"].default_value = 0.42
if "Sheen Weight" in pb.inputs: pb.inputs["Sheen Weight"].default_value = 0.25
m.materials.append(m_coat)
bpy.ops.object.select_all(action="DESELECT"); bpy.context.view_layer.objects.active = horse; horse.select_set(True)
bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.uv.smart_project(island_margin=0.01); bpy.ops.object.mode_set(mode="OBJECT")

dg = bpy.context.evaluated_depsgraph_get(); bvh = BVHTree.FromPolygons([tuple(v) for v in co], [tuple(p.vertices) for p in m.polygons])
def nearest_bone(p):
    p = np.array(p, np.float32)[None]; return min(bones, key=lambda b: seg_d(p, b[1], b[2])[0])[0]
def skinned(name, vs, fs, mat, uvs=None, bone=None, wfn=None, smooth=True):
    mm = bpy.data.meshes.new(name); mm.from_pydata([tuple(map(float, v)) for v in vs], [], fs); mm.update()
    if uvs is not None:
        ul = mm.uv_layers.new(name="UVMap")
        for l in mm.loops: ul.data[l.index].uv = uvs[l.vertex_index]
    for p in mm.polygons: p.use_smooth = smooth
    mm.materials.append(mat); o = bpy.data.objects.new(name, mm); col.objects.link(o); o.parent = arm
    if wfn:
        for i, v in enumerate(vs):
            for bn, w in wfn(v): (o.vertex_groups.get(bn) or o.vertex_groups.new(name=bn)).add([i], w, "REPLACE")
    else: o.vertex_groups.new(name=bone).add(list(range(len(vs))), 1.0, "REPLACE")
    o.modifiers.new("Armature", "ARMATURE").object = arm; return o

# ---- eyes, ears ----
m_eye = K.principled("Horse_Eye", color=(0.035, 0.016, 0.008), rough=0.04)
bm = bmesh.new()
for sx in (-1, 1):
    hit, hn, _, _ = bvh.ray_cast(Vector((sx * 0.5, -1.245, 2.045)), Vector((-sx, 0, 0)), 0.6); ep = hit - hn * 0.013
    q = bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=12, radius=0.023); bmesh.ops.transform(bm, matrix=Matrix.Translation(ep), verts=q["verts"])
mm = bpy.data.meshes.new("Horse_Eyes"); bm.to_mesh(mm); bm.free()
skinned("Horse_Eyes", [v.co for v in mm.vertices], [tuple(p.vertices) for p in mm.polygons], m_eye, bone="b_head")
vs, fs, vc = [], [], []
for sx in (-1, 1):                                                                     # leaf-shaped cupped ears
    base = np.array([sx * 0.070, -1.085, 2.165]); up = np.array([sx * 0.22, -0.10, 1.0]); up /= np.linalg.norm(up); side = np.array([0.55, 0.55 * -sx, 0.0]) * sx; side /= np.linalg.norm(side); fw = np.cross(up, side)
    n0 = len(vs); R, Cn = 8, 7
    for i in range(R + 1):
        t = i / R; wdt = 0.044 * math.sin(math.pi * min(1, t * 0.9 + 0.12)) ** 0.8 * (1 - t ** 3)
        for j in range(Cn):
            u = j / (Cn - 1) * 2 - 1; vs.append(base + up * t * 0.15 + np.array([-sx * 0.05 * t * t, 0, 0]) + side * u * wdt + fw * (abs(u) ** 1.6) * wdt * 0.9 * -1 + fw * 0.012 * t)
    for i in range(R):
        for j in range(Cn - 1): a0 = n0 + i * Cn + j; fs.append((a0, a0 + 1, a0 + Cn + 1, a0 + Cn))
m_ear = K.principled("Horse_Ear", color=(0.50, 0.46, 0.43), rough=0.6)
skinned("Horse_Ears", vs, fs, m_ear, bone="b_head")

# ---- mane, forelock, tail: hair cards ----
hm = H.hair_material("Horse_ManeHair", H.hair_texture(os.path.join(tex, "Horse_Mane.png"), "Horse_Mane", strands=110, col=(0.50, 0.47, 0.41)), rough=0.55)
hv, hf, hu = [], [], []
def lock(pts, width, side):
    n0 = len(hv); u0 = float(rng.integers(0, 3)) * 0.25; n = len(pts)
    for i, p in enumerate(pts):
        t = i / (n - 1); w = width * (1 - 0.55 * t); hv.extend([p - side * w, p + side * w]); hu.extend([(u0, t), (u0 + 0.25, t)])
    for i in range(n - 1): a0 = n0 + i * 2; hf.append((a0, a0 + 1, a0 + 3, a0 + 2))
def hang(root, v0, length, side, width, wave=0.01, n=9, drag=0.80, collide=True):
    p = np.array(root, np.float32); v = np.array(v0, np.float32); pts = []; ph = rng.random() * 6.28; st = length / n
    for i in range(n + 1):
        pts.append(p.copy()); v = v * drag + np.array([0, 0, -1.0], np.float32) * (1 - drag); v /= np.linalg.norm(v)
        p = p + v * st + side * math.sin(i * 0.9 + ph) * wave
        if collide:
            loc, nn, _, dist = bvh.find_nearest(Vector(p))
            if loc is not None and (dist < 0.012 or (Vector(p) - loc).dot(nn) < 0): p = np.array(loc, np.float32) + np.array(nn, np.float32) * 0.012
    lock(pts, width, side)
crest = [np.array(q, np.float32) for q in ((0, -0.44, 1.74), (0, -0.62, 1.98), (0, -0.80, 2.14), (0, -0.96, 2.22), (0, -1.07, 2.22))]
def crest_at(t):
    f = t * (len(crest) - 1); i = min(int(f), len(crest) - 2); return crest[i] + (crest[i + 1] - crest[i]) * (f - i)
for k in range(360):
    t = rng.random(); p = crest_at(t); tan = crest_at(min(1, t + 0.02)) - crest_at(max(0, t - 0.02)); tan /= np.linalg.norm(tan)
    sd = 1 if rng.random() < 0.86 else -1; loc, nn, _, _ = bvh.find_nearest(Vector(p)); p = np.array(loc, np.float32) + np.array([0, 0, 0.004], np.float32)
    hang(p + np.array([sd * 0.012, 0, 0]), (sd * 0.9, 0.05, 0.35), 0.32 + rng.random() * 0.24, tan, 0.026 + rng.random() * 0.012)
for k in range(46):                                                                    # forelock between the ears
    p = np.array([(rng.random() - 0.5) * 0.07, -1.115 - rng.random() * 0.03, 2.21], np.float32)
    hang(p, ((rng.random() - 0.5) * 0.5, -1.0, 0.25), 0.15 + rng.random() * 0.08, np.array([1.0, 0, 0], np.float32), 0.013, n=7)
n_mane = len(hv)
for k in range(230):                                                                   # tail: from the dock, long, with a slight outward spray
    t = rng.random(); p = np.array([0, 0.86, 1.44]) * (1 - t) + np.array([0, 0.985, 1.29]) * t; a = rng.random() * 6.28
    p = p + np.array([math.cos(a) * 0.035, 0.01 + abs(math.sin(a)) * 0.02, math.sin(a) * 0.02]); sd = np.array([math.cos(a + 1.57), 0, math.sin(a + 1.57) * 0.3], np.float32); sd /= np.linalg.norm(sd)
    hang(p, (math.cos(a) * 0.35, 0.75, -0.1 - t * 0.5), 0.75 + rng.random() * 0.45 - t * 0.2, sd, 0.034 + rng.random() * 0.016, wave=0.012, n=12, drag=0.84, collide=False)
TB = [b for b in bones if "tail" in b[0]]
def hair_w(v):
    v = np.array(v, np.float32)
    if v[1] > 0.7:
        d = np.array([seg_d(v[None], b[1], b[2])[0] for b in TB]); w = np.exp(-(d / 0.14) ** 2) + 1e-6; w /= w.sum(); return [(b[0], float(x)) for b, x in zip(TB, w) if x > 0.02]
    NB = [b for b in bones if b[0] in ("b_withers", "b_neck1", "b_neck2", "b_head")]
    d = np.array([seg_d(v[None], b[1], b[2])[0] for b in NB]); w = np.exp(-(d / 0.13) ** 2) + 1e-6; w /= w.sum(); return [(b[0], float(x)) for b, x in zip(NB, w) if x > 0.02]
skinned("Horse_ManeCards", hv, hf, hm, uvs=hu, wfn=hair_w)

# ---- tack: straps wrapped on the hide by ray casts ----
m_leather = H.worn(tex, "Horse_Leather", (0.10, 0.045, 0.022), seed=4, rough=0.55, uv_scale=2.0)
m_cloth = H.worn(tex, "Horse_Cloth", (0.30, 0.035, 0.03), seed=6, rough=0.8, uv_scale=4.0, contrast=0.3)
m_gold = H.worn(tex, "Horse_Gold", (0.80, 0.56, 0.20), seed=8, rough=0.32, metal=1.0, uv_scale=2.0, contrast=0.35)
def wrap(pts_out, centre):
    """Project a ring of outside points toward a centre onto the hide."""
    res = []
    for p in pts_out:
        d = Vector(centre) - Vector(p); loc, nn, _, _ = bvh.ray_cast(Vector(p), d.normalized(), d.length)
        res.append(None if loc is None else (np.array(loc, np.float32), np.array(nn, np.float32)))
    return res
def strap(name, centre, u, v, axis, width, mat, bone, lift=0.007, seg=56, arc=(0, 6.2832), rad=0.9, thick=0.006, studs=0):
    """A band around `axis` through `centre`; u, v span the ring plane."""
    centre, u, v, axis = (np.array(q, np.float32) for q in (centre, u, v, axis)); vs, fs, uvs, hits = [], [], [], []
    for i in range(seg + 1):
        a = arc[0] + (arc[1] - arc[0]) * i / seg; row = []
        for k in (-0.5, 0.5):
            c0 = centre + axis * width * k; h = wrap([c0 + (u * math.cos(a) + v * math.sin(a)) * rad], c0)[0]
            row.append(h)
        hits.append(row)
    hits = [r for r in hits if r[0] is not None and r[1] is not None]
    for i, (h0, h1) in enumerate(hits):
        for (p, n), vv in ((h0, 0.0), (h1, 1.0)):
            vs += [p + n * lift, p + n * (lift + thick)]; uvs += [(i * 0.06, vv * 0.2), (i * 0.06, vv * 0.2)]
    for i in range(len(hits) - 1):
        a0 = i * 4; fs += [(a0 + 1, a0 + 3, a0 + 7, a0 + 5), (a0, a0 + 1, a0 + 5, a0 + 4), (a0 + 3, a0 + 2, a0 + 6, a0 + 7)]
    o = skinned(name, vs, fs, mat, uvs=uvs, bone=bone, smooth=False)
    if studs:
        bm = bmesh.new()
        for i in range(0, len(hits), max(1, len(hits) // studs)):
            (p0, n0), (p1, _) = hits[i]; c0 = (p0 + p1) / 2 + n0 * (lift + thick)
            q = bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=6, radius=width * 0.30)
            bmesh.ops.transform(bm, matrix=Matrix.Translation(c0) @ Vector(n0).to_track_quat("Z", "Y").to_matrix().to_4x4() @ Matrix.Diagonal((1, 1, 0.45, 1)), verts=q["verts"])
        mm = bpy.data.meshes.new(name + "_Studs"); bm.to_mesh(mm); bm.free()
        skinned(name + "_Studs", [v.co for v in mm.vertices], [tuple(p.vertices) for p in mm.polygons], m_gold, bone=bone)
    return o
X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)
strap("Tack_GirthCloth", (0, -0.12, 1.24), X, Z, Y, 0.16, m_cloth, "b_belly", lift=0.005, thick=0.004)
strap("Tack_Girth", (0, -0.12, 1.24), X, Z, Y, 0.075, m_leather, "b_belly", lift=0.011, studs=14)
# breast collar: a ring tilted from the withers down around the front of the chest
ax = np.array([0, -0.50, 0.87]); ax /= np.linalg.norm(ax); vv = np.cross(ax, X)
strap("Tack_CollarCloth", (0, -0.47, 1.28), X, vv, ax, 0.13, m_cloth, "b_chest", lift=0.005, thick=0.004)
strap("Tack_Collar", (0, -0.47, 1.28), X, vv, ax, 0.06, m_leather, "b_chest", lift=0.011, studs=16)
# bridle: noseband, cheek pieces, browband, throat lash
fa = np.array([0, -0.70, -0.71]); fv = np.cross(fa, X)
strap("Tack_Noseband", (0, -1.40, 1.82), X, fv, fa, 0.022, m_leather, "b_muzzle", lift=0.005, seg=36, rad=0.4, thick=0.004)
strap("Tack_Throat", (0, -1.10, 1.98), X, fv, fa, 0.020, m_leather, "b_head", lift=0.005, seg=36, rad=0.5, thick=0.004)
strap("Tack_Brow", (0, -1.20, 2.06), X, fv, fa, 0.020, m_gold, "b_head", lift=0.005, seg=24, rad=0.4, thick=0.004, arc=(0.35, 2.79))
vs, fs = [], []
for sx in (-1, 1):                                                                     # cheek pieces and bit rings
    pa, pb_ = np.array([sx * 0.4, -1.13, 2.02]), np.array([sx * 0.4, -1.40, 1.80]); n0 = len(vs); k = 0
    for i in range(9):
        p = pa + (pb_ - pa) * i / 8; h = wrap([p], (0, p[1], p[2]))[0]
        if h is None: continue
        q, n = h; t = (pb_ - pa) / np.linalg.norm(pb_ - pa); s2 = np.cross(n, t); vs += [q + n * 0.007 - s2 * 0.010, q + n * 0.007 + s2 * 0.010]; k += 1
    for i in range(k - 1): a0 = n0 + i * 2; fs.append((a0, a0 + 1, a0 + 3, a0 + 2))
skinned("Tack_Cheeks", vs, fs, m_leather, bone="b_head", smooth=False)
bm = bmesh.new()
for sx in (-1, 1):
    h = wrap([(sx * 0.4, -1.47, 1.755)], (0, -1.47, 1.755))[0]
    if h: q = bmesh.ops.create_cone(bm, cap_ends=False, segments=16, radius1=0.028, radius2=0.028, depth=0.006); bmesh.ops.transform(bm, matrix=Matrix.Translation(h[0] + h[1] * 0.008) @ Matrix.Rotation(1.5708, 4, "Y"), verts=q["verts"])
    h = wrap([(sx * 0.4, -1.185, 2.035)], (0, -1.185, 2.035))[0]
    if h: q = bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=6, radius=0.016); bmesh.ops.transform(bm, matrix=Matrix.Translation(h[0] + h[1] * 0.008) @ Matrix.Diagonal((0.4, 1, 1, 1)), verts=q["verts"])
mm = bpy.data.meshes.new("Tack_Rings"); bm.to_mesh(mm); bm.free()
skinned("Tack_Rings", [v.co for v in mm.vertices], [tuple(p.vertices) for p in mm.polygons], m_gold, bone="b_head")

# ---- war dress: saddle cloth over the back, a belled neck band, a face ornament ----
for i in range(6):
    yc = -0.02 + i * 0.085
    strap("Tack_Capar%d" % i, (0, yc, 1.24), X, Z, Y, 0.087, m_cloth, "b_belly", lift=0.010, thick=0.004, seg=40, arc=(0.30, 2.84), rad=0.9)
for yc in (-0.065, 0.45):
    strap("Tack_CaparEdge%d" % (yc > 0), (0, yc, 1.24), X, Z, Y, 0.028, m_gold, "b_belly", lift=0.013, thick=0.004, seg=40, arc=(0.30, 2.84), rad=0.9)
na = np.array([0, -0.60, 0.80]); na /= np.linalg.norm(na); nv = np.cross(na, X)
strap("Tack_NeckCloth", (0, -0.70, 1.74), X, nv, na, 0.075, m_cloth, "b_neck1", lift=0.005, thick=0.004, seg=44, rad=0.6)
strap("Tack_NeckBand", (0, -0.70, 1.74), X, nv, na, 0.034, m_gold, "b_neck1", lift=0.010, seg=44, rad=0.6, studs=18)
bm = bmesh.new()
h = wrap([(0, -1.80, 2.30)], (0, -1.22, 1.96))[0]
if h:
    for dd, r in ((0.0, 0.022), (0.036, 0.013), (0.060, 0.009)):
        hh = wrap([np.array([0, -1.80, 2.30]) + np.array([0, -0.70, -0.71]) * dd], np.array([0, -1.22, 1.96]) + np.array([0, -0.70, -0.71]) * dd)[0]
        if hh is None: continue
        q = bmesh.ops.create_uvsphere(bm, u_segments=14, v_segments=8, radius=r)
        bmesh.ops.transform(bm, matrix=Matrix.Translation(hh[0] + hh[1] * 0.006) @ Vector(hh[1]).to_track_quat("Z", "Y").to_matrix().to_4x4() @ Matrix.Diagonal((1, 1, 0.4, 1)), verts=q["verts"])
mm = bpy.data.meshes.new("Tack_Face"); bm.to_mesh(mm); bm.free()
if len(mm.vertices): skinned("Tack_Face", [v.co for v in mm.vertices], [tuple(p.vertices) for p in mm.polygons], m_gold, bone="b_head")

H.ensure_uvs()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Horse2.blend"))
if "--noexport" not in sys.argv:
    bpy.ops.object.select_all(action="DESELECT")
    for o in [arm, *arm.children_recursive]: o.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.gltf(filepath=os.path.join(web, "horse.glb"), export_format="GLB", use_selection=True, export_apply=True, export_image_format="WEBP", export_image_quality=85,
                              export_animations=False, export_skins=True, export_yup=True, export_tangents=False, export_materials="EXPORT", export_vertex_color="ACTIVE", export_all_vertex_colors=False)
    print("EXPORTED", round(os.path.getsize(os.path.join(web, "horse.glb")) / 1e6, 2), "MB")
if "--norender" not in sys.argv:
    cam = K.setup_render(res=(1400, 1000), samples=64)
    K.shoot(cam, os.path.join(out, "renders", "horse2_side.png"), (0, -0.2, 1.15), 8.5, 70, lens=70)
    K.shoot(cam, os.path.join(out, "renders", "horse2_head.png"), (0, -1.2, 1.85), 3.2, 40, lens=70)
    K.shoot(cam, os.path.join(out, "renders", "horse2_front.png"), (0, -0.6, 1.4), 7.0, 25, lens=70)

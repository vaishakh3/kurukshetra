"""War elephant. Run: blender -b --python Tools/blender/elephant.py -- <out_dir> [--norender] [--noexport]
Same method as horse2.py: anatomical volumes unioned by a voxel remesh into one hide, a generated rig (bones b_<joint>, faces -Y),
vertex-colour skin with wrinkle shading; ears, tusks, caparison, howdah and brow ornament are separate skinned parts."""
import bpy, bmesh, sys, os, math
import numpy as np
from mathutils import Vector, Matrix
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H

out = os.path.abspath(sys.argv[sys.argv.index("--") + 1])
web = os.path.join(out, "..", "..", "Web", "public", "assets")
bpy.ops.wm.read_factory_settings(use_empty=True)
col = bpy.context.scene.collection
rng = np.random.default_rng(5)

# ---- rig (shoulder about 2.9 m) ----
S = [("hip", None, (0, 1.25, 2.45), (0.6, 0.6)), ("belly", "hip", (0, 0.2, 2.55), (0.7, 0.7)), ("chest", "belly", (0, -0.75, 2.55), (0.6, 0.7)),
     ("neck", "chest", (0, -1.25, 2.75), (0.4, 0.5)), ("head", "neck", (0, -1.75, 2.95), (0.4, 0.45)),
     ("trunk1", "head", (0, -2.20, 2.35), (0.2, 0.22)), ("trunk2", "trunk1", (0, -2.38, 1.75), (0.16, 0.17)), ("trunk3", "trunk2", (0, -2.45, 1.20), (0.13, 0.13)),
     ("trunk4", "trunk3", (0, -2.42, 0.72), (0.10, 0.10)), ("trunk5", "trunk4", (0, -2.28, 0.38), (0.08, 0.08)),
     ("tail1", "hip", (0, 1.82, 2.20), (0.06, 0.06)), ("tail2", "tail1", (0, 1.95, 1.50), (0.04, 0.04)), ("tail3", "tail2", (0, 1.98, 0.95), (0.03, 0.03))]
for s, sx in (("L", 1), ("R", -1)):
    S += [("ear" + s, "head", (sx * 0.95, -1.35, 2.75), (0.05, 0.3)),
          ("fthigh" + s, "chest", (sx * 0.48, -0.85, 1.75), (0.27, 0.30)), ("fknee" + s, "fthigh" + s, (sx * 0.48, -0.88, 0.95), (0.20, 0.22)),
          ("ffoot" + s, "fknee" + s, (sx * 0.48, -0.86, 0.10), (0.22, 0.24)),
          ("hthigh" + s, "hip", (sx * 0.50, 1.20, 1.70), (0.30, 0.36)), ("hknee" + s, "hthigh" + s, (sx * 0.50, 1.08, 0.98), (0.21, 0.24)),
          ("hfoot" + s, "hknee" + s, (sx * 0.50, 1.20, 0.10), (0.22, 0.24))]
idx = {n: i for i, (n, *_) in enumerate(S)}
me = bpy.data.meshes.new("Tmp"); me.from_pydata([p for _, _, p, _ in S], [(idx[par], idx[n]) for n, par, _, _ in S if par], []); me.update()
tmp = bpy.data.objects.new("Tmp", me); col.objects.link(tmp); bpy.context.view_layer.objects.active = tmp; tmp.select_set(True)
tmp.modifiers.new("Skin", "SKIN"); me.skin_vertices[0].data[0].use_root = True
bpy.ops.object.skin_armature_create(modifier="Skin")
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE"); arm.name = "Elephant_Rig"
for b in arm.data.bones:
    best = min(S, key=lambda s: (Vector(s[2]) - b.tail_local).length); b.name = "b_" + best[0]
bpy.data.objects.remove(tmp)

# ---- body volumes ----
bm = bmesh.new()
def ell(c, r, rx=0.0):
    q = bmesh.ops.create_uvsphere(bm, u_segments=24, v_segments=16, radius=1.0)
    bmesh.ops.transform(bm, matrix=Matrix.Translation(c) @ Matrix.Rotation(math.radians(rx), 4, "X") @ Matrix.Diagonal((*r, 1)), verts=q["verts"])
def cap(p0, p1, r0, r1, sx=1.0, step=0.08):
    p0, p1 = Vector(p0), Vector(p1); n = max(2, int((p1 - p0).length / step))
    for i in range(n + 1):
        t = i / n; r = r0 + (r1 - r0) * t; ell(p0.lerp(p1, t), (r * sx, r, r))
# barrel: the Indian elephant's back is arched, highest behind the shoulder, belly sags mid-way
ell((0, 0.20, 2.02), (0.86, 1.30, 0.93)); ell((0, -0.60, 2.08), (0.78, 0.85, 0.92)); ell((0, 0.95, 2.05), (0.78, 0.80, 0.85), 8)
ell((0, 0.15, 2.72), (0.42, 1.25, 0.34)); ell((0, 0.25, 1.40), (0.62, 0.95, 0.40))
ell((0, 1.45, 2.05), (0.62, 0.50, 0.66), 10)
# neck and head: twin domes on the crown, deep cheeks, trunk root
cap((0, -1.00, 2.45), (0, -1.60, 2.70), 0.66, 0.52, 0.92)
ell((0, -1.80, 2.85), (0.50, 0.50, 0.56), 20); ell((0, -1.95, 2.50), (0.42, 0.40, 0.50), 10)
for sx in (-1, 1):
    ell((sx * 0.20, -1.78, 3.26), (0.24, 0.30, 0.22), 15)                     # crown domes
    ell((sx * 0.30, -2.10, 2.78), (0.14, 0.14, 0.12))                          # brow over the eye
    ell((sx * 0.34, -1.82, 2.32), (0.20, 0.26, 0.30))                          # cheek
    ell((sx * 0.20, -2.20, 2.20), (0.13, 0.16, 0.22), 20)                      # tusk socket
ell((0, -2.15, 2.86), (0.26, 0.20, 0.34), 25)                                  # forehead bump down to the trunk root
ell((0, -1.98, 2.02), (0.20, 0.22, 0.16))                                      # lower lip
# trunk, with a forward curl at the tip
tp = [((0, -2.16, 2.50), 0.27), ((0, -2.32, 2.05), 0.22), ((0, -2.42, 1.60), 0.185), ((0, -2.47, 1.20), 0.155), ((0, -2.46, 0.85), 0.13), ((0, -2.40, 0.58), 0.11), ((0, -2.28, 0.40), 0.095), ((0, -2.12, 0.36), 0.085), ((0, -2.02, 0.44), 0.075)]
for (a, ra), (b, rb) in zip(tp, tp[1:]): cap(a, b, ra, rb, step=0.04)
for sx in (-1, 1):
    # forelegs: columns, slightly thicker at the shoulder, wrinkled knee, broad round foot
    ell((sx * 0.50, -0.80, 2.05), (0.34, 0.48, 0.62), -8)
    cap((sx * 0.48, -0.85, 1.80), (sx * 0.48, -0.88, 1.00), 0.31, 0.225); ell((sx * 0.48, -0.90, 0.98), (0.235, 0.25, 0.20))
    cap((sx * 0.48, -0.87, 0.90), (sx * 0.48, -0.86, 0.26), 0.215, 0.215); ell((sx * 0.48, -0.88, 0.17), (0.25, 0.27, 0.17))
    # hind legs: heavy thigh running into the flank, knee low, column below
    ell((sx * 0.46, 1.15, 1.95), (0.40, 0.56, 0.70), 10)
    cap((sx * 0.50, 1.18, 1.65), (sx * 0.50, 1.08, 1.00), 0.34, 0.24); ell((sx * 0.50, 1.05, 0.98), (0.24, 0.27, 0.20))
    cap((sx * 0.50, 1.10, 0.90), (sx * 0.50, 1.18, 0.26), 0.22, 0.215); ell((sx * 0.50, 1.17, 0.17), (0.25, 0.27, 0.17))
    ell((sx * 0.62, 0.50, 2.35), (0.30, 0.60, 0.40))                           # rib spring
    ell((sx * 0.50, 1.35, 2.50), (0.26, 0.30, 0.22))                           # point of hip
cap((0, 1.80, 2.30), (0, 1.97, 1.50), 0.085, 0.05, step=0.04); cap((0, 1.97, 1.50), (0, 1.99, 0.95), 0.05, 0.03, step=0.03)
me = bpy.data.meshes.new("Elephant"); bm.to_mesh(me); bm.free()
ele = bpy.data.objects.new("Elephant", me); col.objects.link(ele)
bpy.ops.object.select_all(action="DESELECT"); bpy.context.view_layer.objects.active = ele; ele.select_set(True)
r = ele.modifiers.new("R", "REMESH"); r.mode = "VOXEL"; r.voxel_size = 0.022; bpy.ops.object.modifier_apply(modifier="R")
m = ele.data
s = ele.modifiers.new("S", "LAPLACIANSMOOTH"); s.iterations = 8; s.lambda_factor = 2.5; s.use_volume_preserve = True; bpy.ops.object.modifier_apply(modifier="S")
s = ele.modifiers.new("S2", "SMOOTH"); s.iterations = 6; s.factor = 0.5; bpy.ops.object.modifier_apply(modifier="S2")
# skin folds: displace along the normal by ridged noise, strongest on trunk (rings), knees and behind the shoulder
co = np.zeros(len(m.vertices) * 3, np.float32); m.vertices.foreach_get("co", co); co = co.reshape(-1, 3)
nr = np.zeros(len(m.vertices) * 3, np.float32); m.vertices.foreach_get("normal", nr); nr = nr.reshape(-1, 3)
x, y, z = co.T
def sm(a, b, v): t = np.clip((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
trunk = sm(-2.0, -2.15, y) * (z < 2.45)
rings = np.abs(np.sin(z * 34 + np.sin(x * 9) * 0.6)) ** 0.5
leg = (z < 1.25) * (1 - trunk); legr = np.abs(np.sin(z * 26 + np.sin(x * 14 + y * 11) * 1.3)) ** 0.6
body = np.abs(np.sin(y * 13 + np.sin(z * 7 + x * 5) * 1.8) * np.sin(z * 11 + np.sin(y * 6) * 1.5)) ** 0.5
fine = np.sin(x * 61 + y * 47) * np.sin(y * 53 + z * 59) * np.sin(z * 67 + x * 43)
disp = trunk * (rings - 0.6) * 0.016 + leg * (legr - 0.6) * 0.012 + (1 - trunk) * (1 - leg) * (body - 0.5) * 0.012 + fine * 0.003
disp[z < 0.10] = 0
co2 = co + nr * disp[:, None]; m.vertices.foreach_set("co", co2.astype(np.float32).ravel()); m.update()
d = ele.modifiers.new("D", "DECIMATE"); d.ratio = 30000 / max(1, len(m.polygons) * 2); bpy.ops.object.modifier_apply(modifier="D")
for p in m.polygons: p.use_smooth = True
print("ELEPHANT tris", sum(len(p.vertices) - 2 for p in m.polygons))
co = np.zeros(len(m.vertices) * 3, np.float32); m.vertices.foreach_get("co", co); co = co.reshape(-1, 3); x, y, z = co.T

# ---- weights ----
bones = [(b.name, np.array(b.head_local, np.float32), np.array(b.tail_local, np.float32)) for b in arm.data.bones]
def seg_d(p, a, b):
    ab = b - a; t = np.clip(((p - a) @ ab) / max(ab @ ab, 1e-9), 0, 1); return np.linalg.norm(p - (a + t[:, None] * ab), axis=1)
W = np.zeros((len(co), len(bones)), np.float32)
for j, (nm, a, b) in enumerate(bones):
    dd = seg_d(co, a, b); isleg = nm[-1] in "LR" and "ear" not in nm
    sig = 0.20 if isleg else 0.13 if ("trunk" in nm or "tail" in nm) else 0.42; w = np.exp(-(dd / sig) ** 2)
    if isleg:
        sx = 1 if nm.endswith("L") else -1; w *= (co[:, 0] * sx > -0.02)
        if "thigh" not in nm: w *= (z < max(a[2], b[2]) + 0.25)
        w *= (y > -1.6)
    elif "trunk" in nm: w *= (y < -1.95) * (z < 2.6)
    elif "tail" in nm: w *= (y > 1.72)
    elif "ear" in nm: w *= 0
    else: w *= np.clip((z - 1.3) / 0.5, 0, 1) + (y < -1.6)
    W[:, j] = w
top = np.argsort(-W, axis=1)[:, :4]; W2 = np.zeros_like(W); np.put_along_axis(W2, top, np.take_along_axis(W, top, 1), 1); W2 /= np.maximum(W2.sum(1, keepdims=True), 1e-9)
for j, (nm, _, _) in enumerate(bones):
    g = ele.vertex_groups.new(name=nm)
    for i in np.nonzero(W2[:, j] > 0.01)[0]: g.add([int(i)], float(W2[i, j]), "REPLACE")
ele.parent = arm; ele.modifiers.new("Armature", "ARMATURE").object = arm

# ---- hide colour: warm grey, pink freckling on trunk root and ear edge, dust on the legs, creases darkened by curvature ----
nz = (np.sin(x * 23 + y * 17) * np.sin(y * 19 + z * 29) * np.sin(z * 31 + x * 13)) * 0.5 + 0.5
c = np.tile(np.array([0.205, 0.185, 0.17], np.float32), (len(co), 1)) * (0.85 + 0.3 * nz)[:, None]
pink = np.array([0.42, 0.29, 0.25], np.float32); fr = (np.sin(x * 90 + z * 70) * np.sin(y * 80 + z * 95) > 0.25) * sm(2.1, 2.5, z) * sm(-2.0, -2.2, y) * 0.5
c = c * (1 - fr[:, None]) + pink * fr[:, None]
dust = np.array([0.42, 0.33, 0.24], np.float32); dk = (1 - sm(0.2, 1.5, z)) * 0.55 + sm(2.6, 3.0, z) * 0.18 * nz; c = c * (1 - dk[:, None]) + dust * dk[:, None]
nail = (z < 0.20) * (z > 0.03) * (np.abs(np.sin(np.arctan2(x - np.sign(x) * 0.49, y - np.where(y < 0, -0.87, 1.18)) * 2.5)) > 0.8) * (((y < -0.87) & (y < 0)) | ((y < 1.0) & (y > 0)))
c[nail] = np.array([0.50, 0.44, 0.36])
_n = np.zeros(len(m.vertices) * 3, np.float32); m.vertices.foreach_get("normal", _n); _n = _n.reshape(-1, 3)
_e = np.zeros(len(m.edges) * 2, np.int32); m.edges.foreach_get("vertices", _e); _e = _e.reshape(-1, 2)
_acc = np.zeros_like(co); _cnt = np.zeros(len(co)); np.add.at(_acc, _e[:, 0], co[_e[:, 1]]); np.add.at(_acc, _e[:, 1], co[_e[:, 0]]); np.add.at(_cnt, _e[:, 0], 1); np.add.at(_cnt, _e[:, 1], 1)
_cv = ((_acc / np.maximum(_cnt, 1)[:, None] - co) * _n).sum(1)
for _ in range(3):
    _a2 = np.zeros(len(co)); np.add.at(_a2, _e[:, 0], _cv[_e[:, 1]]); np.add.at(_a2, _e[:, 1], _cv[_e[:, 0]]); _cv = 0.5 * _cv + 0.5 * _a2 / np.maximum(_cnt, 1)
c *= np.clip(1.0 - np.clip(_cv, 0, None) * 260.0, 0.55, 1.0)[:, None] * (1 + np.clip(-_cv, 0, None) * 60.0).clip(1, 1.12)[:, None]
ca = m.color_attributes.new("Col", "FLOAT_COLOR", "POINT"); ca.data.foreach_set("color", np.c_[c, np.ones(len(c))].astype(np.float32).ravel()); m.color_attributes.active_color = ca; m.color_attributes.render_color_index = 0
m_hide = bpy.data.materials.new("Elephant_Hide"); m_hide.use_nodes = True; nt = m_hide.node_tree; pb = nt.nodes["Principled BSDF"]
a = nt.nodes.new("ShaderNodeVertexColor"); a.layer_name = "Col"; nt.links.new(a.outputs[0], pb.inputs["Base Color"]); pb.inputs["Roughness"].default_value = 0.82
m.materials.append(m_hide)
bpy.ops.object.select_all(action="DESELECT"); bpy.context.view_layer.objects.active = ele; ele.select_set(True)
bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.uv.smart_project(island_margin=0.01); bpy.ops.object.mode_set(mode="OBJECT")

def skinned(name, vs, fs, mat, bone=None, wfn=None, smooth=True, solid=0.0):
    mm = bpy.data.meshes.new(name); mm.from_pydata([tuple(map(float, v)) for v in vs], [], fs); mm.update()
    for p in mm.polygons: p.use_smooth = smooth
    mm.materials.append(mat); o = bpy.data.objects.new(name, mm); col.objects.link(o)
    if solid:
        md = o.modifiers.new("So", "SOLIDIFY"); md.thickness = solid; md.offset = 0
        bpy.ops.object.select_all(action="DESELECT"); bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.modifier_apply(modifier="So")
    o.parent = arm
    if wfn:
        for i, v in enumerate(o.data.vertices):
            for bn, w in wfn(np.array(v.co)): (o.vertex_groups.get(bn) or o.vertex_groups.new(name=bn)).add([i], w, "REPLACE")
    else: o.vertex_groups.new(name=bone).add(list(range(len(o.data.vertices))), 1.0, "REPLACE")
    o.modifiers.new("Armature", "ARMATURE").object = arm; return o
def bm_part(name, mat, bone, build, smooth=True):
    b = bmesh.new(); build(b); mm = bpy.data.meshes.new(name); b.to_mesh(mm); b.free()
    return skinned(name, [v.co for v in mm.vertices], [tuple(p.vertices) for p in mm.polygons], mat, bone=bone, smooth=smooth)

# ---- eyes ----
m_eye = K.principled("Elephant_Eye", color=(0.03, 0.015, 0.008), rough=0.08)
def eyes(b):
    for sx in (-1, 1):
        q = bmesh.ops.create_uvsphere(b, u_segments=14, v_segments=10, radius=0.045); bmesh.ops.transform(b, matrix=Matrix.Translation((sx * 0.375, -2.13, 2.66)), verts=q["verts"])
bm_part("Elephant_Eyes", m_eye, "b_head", eyes)

# ---- ears: Indian elephant ears, squarish top with a folded-over rim and a pointed lower lobe ----
vs, fs = [], []; R, Cn = 14, 12
for sx in (-1, 1):
    n0 = len(vs)
    for i in range(R + 1):
        v = i / R                                        # 0 top .. 1 lower lobe
        for j in range(Cn):
            u = j / (Cn - 1)                             # 0 at the head .. 1 at the free edge
            wdt = 0.78 * (math.sin(math.pi * min(1, 0.22 + v * 0.95)) ** 0.7) * (1 - 0.55 * v ** 2.2)
            px = sx * (0.42 + u * wdt * 0.80); py = -1.52 + u * wdt * 0.62 + 0.10 * math.sin(v * 3 + u * 4) * u
            pz = 3.05 - v * 1.15 - u * 0.10 - 0.12 * u * u * (1 - v) + 0.03 * math.sin(u * 9 + v * 5) * u
            if v < 0.12 and u > 0.25: py -= (0.12 - v) * 1.2 * u          # top rim folds forward
            vs.append((px, py, pz))
    for i in range(R):
        for j in range(Cn - 1): a0 = n0 + i * Cn + j; fs.append((a0, a0 + 1, a0 + Cn + 1, a0 + Cn) if sx > 0 else (a0 + Cn, a0 + Cn + 1, a0 + 1, a0))
m_ear = K.principled("Elephant_Ear", color=(0.21, 0.18, 0.165), rough=0.8)
def ear_w(p): return [("b_earL" if p[0] > 0 else "b_earR", float(np.clip((abs(p[0]) - 0.42) / 0.25, 0, 1))), ("b_head", float(1 - np.clip((abs(p[0]) - 0.42) / 0.25, 0, 1)))]
skinned("Elephant_Ears", vs, fs, m_ear, wfn=ear_w, solid=0.03)

# ---- tusks: curved ivory with gold bands and tip caps ----
m_ivory = K.principled("Elephant_Ivory", color=(0.86, 0.80, 0.66), rough=0.3)
m_gold = K.principled("Elephant_Gold", color=(0.83, 0.60, 0.22), rough=0.3, metal=1.0)
def tusk_pt(sx, t): return np.array([sx * (0.21 + 0.10 * t + 0.10 * t * t), -2.20 - 0.95 * t - 0.25 * math.sin(t * 2.2), 2.12 - 0.62 * t + 0.50 * t * t])
vs, fs, gv, gf = [], [], [], []; N, Sg = 18, 12
for sx in (-1, 1):
    n0 = len(vs)
    for i in range(N + 1):
        t = i / N; p = tusk_pt(sx, t); tg = tusk_pt(sx, min(1, t + 0.02)) - tusk_pt(sx, max(0, t - 0.02)); tg /= np.linalg.norm(tg)
        u = np.cross(tg, (1, 0, 0)); u /= np.linalg.norm(u); w = np.cross(tg, u); rad = 0.078 * (1 - t ** 1.6) + 0.004
        for k in range(Sg): a = k / Sg * 6.2832; vs.append(p + (u * math.cos(a) + w * math.sin(a)) * rad)
        if i in (3, 4, 9, 10, 15, 16):
            g0 = len(gv)
            for k in range(Sg): a = k / Sg * 6.2832; gv.append(p + (u * math.cos(a) + w * math.sin(a)) * (rad + 0.007))
            if i in (4, 10, 16):
                for k in range(Sg): gf.append((g0 - Sg + k, g0 - Sg + (k + 1) % Sg, g0 + (k + 1) % Sg, g0 + k))
    for i in range(N):
        for k in range(Sg): fs.append((n0 + i * Sg + k, n0 + i * Sg + (k + 1) % Sg, n0 + (i + 1) * Sg + (k + 1) % Sg, n0 + (i + 1) * Sg + k))
skinned("Elephant_Tusks", vs, fs, m_ivory, bone="b_head"); skinned("Elephant_TuskBands", gv, gf, m_gold, bone="b_head")

# ---- caparison: a heavy cloth over the back hanging to mid-leg, with a gold border; brow cloth on the forehead ----
from mathutils.bvhtree import BVHTree
bvh = BVHTree.FromPolygons([tuple(v) for v in co], [tuple(p.vertices) for p in m.polygons])
def drape(y0, y1, half, drop, ny=26, nx=40, lift=0.035):
    vs, fs, uv = [], [], []
    for i in range(ny + 1):
        yy = y0 + (y1 - y0) * i / ny
        for j in range(nx + 1):
            s = (j / nx * 2 - 1); ang = s * half; d = Vector((math.sin(ang), 0, math.cos(ang)))
            hit = bvh.ray_cast(Vector((0, yy, 2.0)) + d * 4, -d)
            p = np.array(hit[0]) + np.array(d) * lift if hit[0] else np.array((0, yy, 2.0)) + np.array(d)
            vs.append(p); uv.append((i / ny, j / nx))
        # below the widest point the cloth hangs straight down instead of following the belly in
        row = vs[-(nx + 1):]; mid = nx // 2
        for rng_ in (range(mid, nx + 1), range(mid, -1, -1)):
            wide = 0; zc = None
            for j in rng_:
                if abs(row[j][0]) >= wide: wide = abs(row[j][0]); zc = row[j][2]
                else: row[j] = np.array((math.copysign(wide + 0.01 * math.sin(yy * 9 + j), row[j][0]) , yy, row[j][2]))
        zmin = drop + 0.06 * math.sin(yy * 5)
        for j in range(nx + 1):
            if row[j][2] < zmin: row[j] = np.array((row[j][0], row[j][1], zmin + 0.0))
        vs[-(nx + 1):] = row
    for i in range(ny):
        for j in range(nx): a0 = i * (nx + 1) + j; fs.append((a0, a0 + 1, a0 + nx + 2, a0 + nx + 1))
    return vs, fs, uv
def tex_cloth(name, base, border, motif):
    S_ = 512; img = bpy.data.images.new(name, S_, S_); px = np.zeros((S_, S_, 4), np.float32); px[..., 3] = 1
    yy, xx = np.mgrid[0:S_, 0:S_] / S_
    px[..., :3] = np.array(base) * (0.9 + 0.1 * np.sin(yy * 400)[..., None] * np.sin(xx * 400)[..., None])
    edge = np.minimum(np.minimum(xx, 1 - xx), np.minimum(yy, 1 - yy))
    px[edge < 0.07, :3] = border; px[(edge > 0.055) & (edge < 0.07), :3] = np.array(border) * 0.5
    dots = ((np.sin(xx * 6.2832 * 14) > 0.6) & (np.sin(yy * 6.2832 * 14) > 0.6) & (edge < 0.05) & (edge > 0.015)); px[dots, :3] = base
    # field: rows of lozenges
    lz = (np.abs(((xx * 10) % 1) - 0.5) + np.abs(((yy * 10 + np.floor(xx * 10) * 0.5) % 1) - 0.5)) < 0.17; lz &= edge > 0.10; px[lz, :3] = motif
    lz2 = (np.abs(((xx * 10) % 1) - 0.5) + np.abs(((yy * 10 + np.floor(xx * 10) * 0.5) % 1) - 0.5)) < 0.08; lz2 &= edge > 0.10; px[lz2, :3] = border
    img.pixels.foreach_set(px.ravel()); img.filepath_raw = os.path.join(out, "textures2", name + ".png"); img.file_format = "PNG"; os.makedirs(os.path.dirname(img.filepath_raw), exist_ok=True); img.save(); return img
def cloth_mat(name, img):
    mt = bpy.data.materials.new(name); mt.use_nodes = True; nt = mt.node_tree; pb = nt.nodes["Principled BSDF"]; t = nt.nodes.new("ShaderNodeTexImage"); t.image = img
    nt.links.new(t.outputs[0], pb.inputs["Base Color"]); pb.inputs["Roughness"].default_value = 0.85; mt.use_backface_culling = False; return mt
def uv_mesh(o, uv, n):
    ul = o.data.uv_layers.new(name="UVMap")
    for l in o.data.loops: ul.data[l.index].uv = uv[l.vertex_index % n]
def body_w(p):
    ws = []
    for nm, a, b in bones:
        if any(k in nm for k in ("trunk", "tail", "ear", "knee", "foot", "head", "neck")): continue
        dd = seg_d(p[None].astype(np.float32), a, b)[0]; ws.append((nm, math.exp(-(dd / 0.5) ** 2)))
    ws.sort(key=lambda t: -t[1]); ws = ws[:3]; tot = sum(w for _, w in ws) or 1; return [(n_, w / tot) for n_, w in ws]
vs, fs, uv = drape(-0.55, 1.20, 1.75, 1.25)
o = skinned("Elephant_Caparison", vs, fs, cloth_mat("Elephant_Cloth", tex_cloth("Elephant_Cloth", (0.42, 0.06, 0.05), (0.80, 0.58, 0.20), (0.10, 0.16, 0.30))), wfn=body_w, solid=0.02); uv_mesh(o, uv, len(vs))
# brow cloth: a triangle hanging down the forehead onto the trunk root
vs, fs, uv = [], [], []; ny, nx = 14, 12
for i in range(ny + 1):
    v = i / ny; zz = 3.30 - v * 1.05; half = 0.44 * (1 - v ** 1.5) + 0.02
    for j in range(nx + 1):
        s = j / nx * 2 - 1; hit = bvh.ray_cast(Vector((s * half, -4.0, zz)), Vector((0, 1, 0)))
        p = np.array(hit[0]) + np.array((0, -0.03, 0)) if hit[0] else np.array((s * half, -2.2, zz)); vs.append(p); uv.append((0.5 + s * half, v))
for i in range(ny):
    for j in range(nx): a0 = i * (nx + 1) + j; fs.append((a0, a0 + nx + 1, a0 + nx + 2, a0 + 1))
o = skinned("Elephant_BrowCloth", vs, fs, cloth_mat("Elephant_Brow", tex_cloth("Elephant_Brow", (0.80, 0.58, 0.20), (0.42, 0.06, 0.05), (0.42, 0.06, 0.05))), bone="b_head", solid=0.015); uv_mesh(o, uv, len(vs))

# ---- howdah: a railed wooden platform on a pad, lashed by a girth rope; and a neck rope with bells ----
m_wood = K.principled("Elephant_Wood", color=(0.20, 0.11, 0.055), rough=0.6)
m_rope = K.principled("Elephant_Rope", color=(0.45, 0.36, 0.22), rough=0.9)
def howdah(b):
    def box(c, sz, rot=0):
        q = bmesh.ops.create_cube(b, size=1.0); bmesh.ops.transform(b, matrix=Matrix.Translation(c) @ Matrix.Rotation(rot, 4, "X") @ Matrix.Diagonal((*sz, 1)), verts=q["verts"])
    zb = 3.12
    box((0, 0.20, zb), (1.30, 1.70, 0.07)); box((0, 0.20, zb - 0.10), (1.05, 1.45, 0.14))
    for sx in (-1, 1):
        for yy in (-0.62, -0.2, 0.2, 0.6, 1.02):
            q = bmesh.ops.create_cone(b, cap_ends=True, segments=10, radius1=0.035, radius2=0.028, depth=0.48); bmesh.ops.transform(b, matrix=Matrix.Translation((sx * 0.62, yy, zb + 0.27)), verts=q["verts"])
        box((sx * 0.62, 0.20, zb + 0.52), (0.07, 1.74, 0.06)); box((sx * 0.62, 0.20, zb + 0.28), (0.035, 1.66, 0.14))
    for yy in (-0.63, 1.03):
        box((0, yy, zb + 0.52), (1.30, 0.07, 0.06)); box((0, yy, zb + 0.28), (1.22, 0.035, 0.14))
        for xx_ in (-0.3, 0, 0.3):
            q = bmesh.ops.create_cone(b, cap_ends=True, segments=10, radius1=0.03, radius2=0.03, depth=0.48); bmesh.ops.transform(b, matrix=Matrix.Translation((xx_, yy, zb + 0.27)), verts=q["verts"])
bm_part("Elephant_Howdah", m_wood, "b_belly", howdah, smooth=False)
def finials(b):
    for sx in (-1, 1):
        for yy in (-0.63, 1.03):
            q = bmesh.ops.create_uvsphere(b, u_segments=10, v_segments=8, radius=0.06); bmesh.ops.transform(b, matrix=Matrix.Translation((sx * 0.62, yy, 3.12 + 0.60)), verts=q["verts"])
    for i in range(9):                                  # bells on the neck rope
        a = (i / 8 - 0.5) * 2.4; hit = bvh.ray_cast(Vector((math.sin(a) * 3, -1.22, 2.3 - math.cos(a) * 3)), Vector((-math.sin(a), 0, math.cos(a))))
        if hit[0]: q = bmesh.ops.create_cone(b, cap_ends=True, segments=10, radius1=0.055, radius2=0.02, depth=0.10); bmesh.ops.transform(b, matrix=Matrix.Translation(Vector(hit[0]) + Vector((math.sin(a), 0, -math.cos(a))) * 0.07), verts=q["verts"])
bm_part("Elephant_Brass", m_gold, "b_belly", finials)
def ring(yc, name, bone, rad=0.035, zc=2.05, lift=0.03):
    vs, fs = [], []; N2, Sg2 = 72, 6
    # a rope drawn taut round the barrel: where a ray met a leg instead of the body the rope kinked down round it, so those hits are dropped,
    # the gap is bridged from the body either side, and the whole ring is smoothed
    rr = []
    for i in range(N2):
        a = i / N2 * 6.2832; d = Vector((math.sin(a), 0, math.cos(a))); hit = bvh.ray_cast(Vector((0, yc, zc)) + d * 4, -d)
        rr.append((Vector(hit[0]) - Vector((0, yc, zc))).dot(d) if hit[0] and hit[0].z > 1.25 and abs(hit[0].y - yc) < 0.02 else None)
    ok = [i for i in range(N2) if rr[i] is not None]
    for i in range(N2):
        if rr[i] is None:
            lo = max((j for j in ok), key=lambda j: -((i - j) % N2)); hi = max((j for j in ok), key=lambda j: -((j - i) % N2)); n = ((hi - lo) % N2) or 1
            rr[i] = rr[lo] + (rr[hi] - rr[lo]) * ((i - lo) % N2) / n
    for _ in range(3): rr = [(rr[i - 1] + 2 * rr[i] + rr[(i + 1) % N2]) / 4 for i in range(N2)]
    for i in range(N2):
        a = i / N2 * 6.2832; d = Vector((math.sin(a), 0, math.cos(a))); p = np.array((0, yc, zc)) + np.array(d) * (rr[i] + lift)
        u = np.array(d); w = np.array((0, 1, 0))
        for k in range(Sg2): b_ = k / Sg2 * 6.2832; vs.append(p + (u * math.cos(b_) + w * math.sin(b_)) * rad)
    for i in range(N2):
        for k in range(Sg2): fs.append((i * Sg2 + k, i * Sg2 + (k + 1) % Sg2, ((i + 1) % N2) * Sg2 + (k + 1) % Sg2, ((i + 1) % N2) * Sg2 + k))
    skinned(name, vs, fs, m_rope, bone=bone)
ring(-0.30, "Elephant_Girth1", "b_chest", lift=0.07); ring(0.85, "Elephant_Girth2", "b_belly", lift=0.07); ring(-1.22, "Elephant_NeckRope", "b_neck", rad=0.03, zc=2.5)

H.ensure_uvs()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Elephant.blend"))
if "--noexport" not in sys.argv:
    bpy.ops.object.select_all(action="DESELECT")
    for o in [arm, *arm.children_recursive]: o.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.gltf(filepath=os.path.join(web, "elephant.glb"), export_format="GLB", use_selection=True, export_apply=True, export_image_format="WEBP", export_image_quality=85,
                              export_animations=False, export_skins=True, export_yup=True, export_tangents=False, export_materials="EXPORT", export_vertex_color="ACTIVE", export_all_vertex_colors=False)
    print("EXPORTED", round(os.path.getsize(os.path.join(web, "elephant.glb")) / 1e6, 2), "MB")
if "--norender" not in sys.argv:
    cam = K.setup_render(res=(1400, 1000), samples=48)
    K.shoot(cam, os.path.join(out, "renders", "elephant_side.png"), (0, -0.3, 1.9), 15, 65, lens=70)
    K.shoot(cam, os.path.join(out, "renders", "elephant_front.png"), (0, -1.5, 2.2), 11, 25, lens=70)

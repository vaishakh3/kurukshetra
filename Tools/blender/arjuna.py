"""Arjuna: original character source. Run: blender -b --python Tools/blender/arjuna.py -- <out_dir>"""
import bpy, bmesh, sys, os, math
import numpy as np
from mathutils import Vector, Matrix
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K

out = sys.argv[sys.argv.index("--") + 1]
tex = os.path.join(out, "textures"); os.makedirs(tex, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)

base, rig, parts = K.build_human(
    "Arjuna",
    macro=dict(gender=1.0, age=0.52, muscle=0.78, weight=0.40, height=0.62, proportions=0.85, race={"asian": 0.34, "caucasian": 0.50, "african": 0.16}),
    targets={"nose-hump-incr": 0.35, "nose-scale-vert-incr": 0.25, "nose-width2-decr": 0.2, "chin-bones-incr": 0.5, "chin-prominent-incr": 0.3,
             "chin-width-incr": 0.2, "l-cheek-bones-incr": 0.45, "r-cheek-bones-incr": 0.45, "l-cheek-volume-decr": 0.4, "r-cheek-volume-decr": 0.4,
             "head-rectangular": 0.35, "head-fat-decr": 0.3, "eyebrows-trans-down": 0.3, "mouth-scale-horiz-decr": 0.15,
             "l-eye-scale-incr": 0.15, "r-eye-scale-incr": 0.15},
    skin="middleage_asian_male", tint=(0.30, 0.155, 0.085), tex_dir=tex, hair="ponytail01", hair_tint=(0.016, 0.012, 0.010))

c, h = K.scales_tex(metal=(0.17, 0.105, 0.05))
m_scale = K.principled("Arjuna_ScaleArmour", rough=0.42, metal=0.85, image=K.image_from_array("Arjuna_Scale_D", c, f"{tex}/Arjuna_Scale_D.png"),
                       normal=K.image_from_array("Arjuna_Scale_N", K.height_to_normal(h, 6.0), f"{tex}/Arjuna_Scale_N.png", "Non-Color"))
c, _ = K.cloth_tex(colour=(0.50, 0.41, 0.27), border=(0.30, 0.07, 0.04))
m_dhoti = K.principled("Arjuna_Dhoti", rough=0.9, image=K.image_from_array("Arjuna_Dhoti_D", c, f"{tex}/Arjuna_Dhoti_D.png"))
c, _ = K.cloth_tex(colour=(0.17, 0.028, 0.035))
m_sash = K.principled("Arjuna_Sash", rough=0.85, image=K.image_from_array("Arjuna_Sash_D", c, f"{tex}/Arjuna_Sash_D.png"))
m_quilt = K.principled("Arjuna_Quilt", color=(0.022, 0.026, 0.07), rough=0.9)
m_leather = K.principled("Arjuna_Leather", color=(0.16, 0.08, 0.04), rough=0.6)
m_bronze = K.principled("Arjuna_Bronze", color=(0.55, 0.36, 0.14), rough=0.38, metal=1.0)
m_wood = K.principled("Arjuna_BowWood", color=(0.20, 0.05, 0.03), rough=0.35)
m_fletch = K.principled("Arjuna_Fletch", color=(0.30, 0.27, 0.22), rough=0.95)

B = {b.name: b for b in rig.data.bones}
zp, zn = B["pelvis"].head_local.z, B["neck_01"].head_local.z
zs = B["upperarm_l"].head_local.z
sx = B["upperarm_l"].head_local.x
torso_w = lambda w: sum(w.get(k, 0) for k in ("pelvis", "spine_01", "spine_02", "spine_03", "clavicle_l", "clavicle_r", "neck_01"))
_unused = lambda w: "body" in w and "HelperGeometry" not in w and "JointCubes" not in w

# Scale cuirass over a quilted under-vest: sleeveless, V neck, clean hems.
torso = lambda co, w: K.is_skin(w) and zp - 0.22 < co.z < zn + 0.02 and abs(co.x) < sx + 0.07 and w.get("lowerarm_l", 0) + w.get("lowerarm_r", 0) + w.get("hand_l", 0) + w.get("hand_r", 0) < 0.01
def vest_field(hem, inset=0.0):
    def f(co):
        arm = (sx - 0.012 - inset) - abs(co.x) - max(0.0, zs - 0.10 - co.z) * 0.0
        vneck = max(abs(co.x) - 0.012 - (co.z - (zn - 0.17)) * 0.62, co.y * 4.0)
        collar = (zn - 0.050) - co.z
        hole = min(max((0.16 - t(co)) * 0.25, r(co) - 0.082) for t, r in (K.along(B["upperarm_l"]), K.along(B["upperarm_r"])))   # a clean cut round each arm
        return min(co.z - hem, arm + 0.03, hole, vneck, collar)
    return f
quilt = K.shell(base, rig, "Arjuna_Quilt", torso, vest_field(zp + 0.02), 0.009, m_quilt, thickness=0.004)
arm = K.shell(base, rig, "Arjuna_Cuirass", torso, vest_field(zp - 0.075, 0.012), 0.016, m_scale, thickness=0.006,
              uv=lambda c: ((math.atan2(c.x, -c.y) / (2 * math.pi) + 0.5) * 7.0, c.z * 7.0))

# Bracers
for side in "lr":
    t, r = K.along(B["lowerarm_" + side])
    K.shell(base, rig, "Arjuna_Bracer_" + side.upper(), lambda co, w, side=side, r=r: K.is_skin(w) and w.get("lowerarm_" + side, 0) > 0.15 and r(co) < 0.08,
            lambda co, t=t: min(t(co) - 0.45, 0.96 - t(co)), 0.007, m_bronze, thickness=0.004)

# Dhoti: two pleated legs from the waist, gathered below the knee.
def leg_w(side, n):
    def f(ri, a, co):
        t = ri / (n - 1)
        return {"pelvis": max(0, 1 - t * 3.5), "thigh_" + side: min(1, t * 3.5) * (1 - max(0, (t - 0.72) * 3.6)), "calf_" + side: max(0, (t - 0.72) * 3.6)}
    return f
# the cloth hangs closer to the thigh and is drawn in below the knee; a fuller profile read as a balloon from behind
prof = [0.098, 0.108, 0.116, 0.121, 0.123, 0.123, 0.121, 0.118, 0.114, 0.109, 0.103, 0.096, 0.088, 0.081, 0.078]
for side, sg in (("l", 1), ("r", -1)):
    th, cf = B["thigh_" + side], B["calf_" + side]
    n = len(prof); rings = []
    for i in range(n):
        t = i / (n - 1)
        z = zp + 0.05 - t * (zp + 0.05 - (cf.head_local.z - 0.17))
        cx = sg * (0.088 + 0.062 * t)
        cy = th.head_local.y + (cf.head_local.y - th.head_local.y) * t - 0.002 + 0.022 * max(0.0, t - 0.6) / 0.4   # the hem sits round the calf, whose belly lies behind the knee
        rx_, ry_ = prof[i], prof[i] * 0.98
        if t > 0.7:   # the lower rings are measured off the leg itself, so the hem always clears the calf
            lv = [v.co for v in base.data.vertices if v.index < 13380 and abs(v.co.z - z) < 0.025 and v.co.x * sg > 0.02]
            if lv:
                x0, x1 = min(v.x for v in lv), max(v.x for v in lv); y0, y1 = min(v.y for v in lv), max(v.y for v in lv); k_ = (t - 0.7) / 0.3
                cx += ((x0 + x1) / 2 - cx) * k_; cy += ((y0 + y1) / 2 - cy) * k_; rx_ = max(rx_ * (1 - k_), (x1 - x0) / 2 + 0.016); ry_ = max(ry_ * (1 - k_), (y1 - y0) / 2 + 0.024)
        rings.append((Vector((cx, cy, z)), rx_, ry_, 0.135 * min(1.0, i / 2) * (1.0 if i < n - 5 else 0.6 if i < n - 4 else 0.3 if i < n - 3 else 0.12 if i < n - 2 else 0.0), 9))   # the folds die out into a level hem
    K.loft(rig, "Arjuna_Dhoti_" + side.upper(), rings, m_dhoti, segments=54, weights=leg_w(side, n))

# Waist sash, wrapped twice, with a hanging tail on the left hip.
py = B["pelvis"].head_local.y + 0.012
rings = [(Vector((0, py, zp + 0.135 - i * 0.022)), 1.15 * [0.158, 0.176, 0.184, 0.180, 0.186, 0.184, 0.172, 0.156][i], 1.22 * [0.118, 0.134, 0.141, 0.137, 0.143, 0.141, 0.130, 0.116][i], 0.012, 23) for i in range(8)]
K.loft(rig, "Arjuna_Sash", rings, m_sash, segments=48, weights=lambda ri, a, co: {"pelvis": 0.6, "spine_01": 0.4})
tail = [(Vector((0.11 + 0.004 * i, -0.178 + 0.0035 * min(i, 4) * 0 - 0.004 * min(i, 3), zp + 0.07 - i * 0.06)), 0.044 + 0.003 * i, 0.012, 0.06, 3) for i in range(10)]
K.loft(rig, "Arjuna_SashTail", tail, m_sash, segments=20, weights=lambda ri, a, co: {"pelvis": max(0.15, 1 - ri / 5), "thigh_l": min(0.85, ri / 5)})

def cyl(bm, p0, p1, r0, r1, seg=14, cap=True):
    p0, p1 = Vector(p0), Vector(p1); d = (p1 - p0)
    res = bmesh.ops.create_cone(bm, cap_ends=cap, segments=seg, radius1=r0, radius2=r1, depth=d.length)
    M = Matrix.Translation((p0 + p1) / 2) @ d.to_track_quat("Z", "Y").to_matrix().to_4x4()
    bmesh.ops.transform(bm, matrix=M, verts=res["verts"])

# Baldric strap, quiver and arrows on the back (right shoulder to left hip).
def strap(bm):
    pts = []
    for i in range(25):
        a = 2 * math.pi * i / 24
        # ellipse around the torso tilted from right shoulder to left hip
        x = math.sin(a) * 0.19; y = -math.cos(a) * 0.150 + 0.005
        z = (zp + zs) / 2 + 0.07 - x * 1.25
        pts.append(Vector((x, y, z)))
    for i in range(24):
        a, b = pts[i], pts[i + 1]; up = Vector((0.6, 0, 0.8)).normalized() * 0.022
        vs = [bm.verts.new(p) for p in (a - up, b - up, b + up, a + up)]; bm.faces.new(vs)
K.prop(rig, "spine_03", "Arjuna_Baldric", strap, m_leather)
q0, q1 = Vector((0.10, 0.185, zs - 0.34)), Vector((-0.13, 0.20, zs + 0.10))
K.prop(rig, "spine_03", "Arjuna_Quiver", lambda bm: (cyl(bm, q0, q1, 0.033, 0.043, seg=20), cyl(bm, q0 - (q1 - q0) * 0.035, q0, 0.019, 0.033, seg=20)), m_leather)
# bronze mounts: a flared mouth, two binding bands and a foot cap, so the quiver reads as made and not as a bare tube
K.prop(rig, "spine_03", "Arjuna_QuiverMounts", lambda bm: [cyl(bm, q0 + (q1 - q0) * a_, q0 + (q1 - q0) * b_, r0_, r1_, seg=20, cap=False) for a_, b_, r0_, r1_ in
    ((0.93, 1.0, 0.0448, 0.049), (0.90, 0.93, 0.0466, 0.0448), (0.60, 0.635, 0.0416, 0.0419), (0.30, 0.335, 0.0386, 0.0389), (-0.04, 0.05, 0.022, 0.0364))], m_bronze)
def arrows(bm, shafts=False):
    d = (q1 - q0).normalized()
    for i in range(9):
        a = i * 2.4; off = Vector((math.cos(a), 0.3 * math.sin(a), math.sin(a))) * 0.021 * (0.4 + 0.07 * i)
        s = q1 + off; e = s + d * (0.13 + 0.01 * (i % 3))
        if shafts: cyl(bm, s - d * 0.1, e, 0.0035, 0.0035, seg=6); continue
        for k in range(3):
            n = d.cross(Vector((math.cos(k * 2.1), math.sin(k * 2.1), 0.3))).normalized() * 0.009
            vs = [bm.verts.new(p) for p in (e - d * 0.085, e - d * 0.01, e - d * 0.02 + n, e - d * 0.075 + n)]; bm.faces.new(vs)
K.prop(rig, "spine_03", "Arjuna_Arrows", arrows, m_fletch)
K.prop(rig, "spine_03", "Arjuna_ArrowShafts", lambda bm: arrows(bm, True), K.principled("Arjuna_Reed", color=(0.33, 0.21, 0.10), rough=0.7))   # reed shafts, darker than the fletching

# Brow band with a small centre plate; hair bun at the back of the head.
hb = B["head"]; hz = hb.head_local.z
def band(bm):
    for i in range(32):
        a0, a1 = 2 * math.pi * i / 32, 2 * math.pi * (i + 1) / 32
        def p(a, dz): return Vector((math.sin(a) * 0.089, -math.cos(a) * 0.118 - 0.012, hz + 0.112 + dz + 0.016 * math.cos(a)))
        bm.faces.new([bm.verts.new(q) for q in (p(a0, -0.005), p(a1, -0.005), p(a1, 0.005), p(a0, 0.005))])
    c = Vector((0, -0.133, hz + 0.132))
    bm.faces.new([bm.verts.new(c + Vector(o)) for o in ((-0.013, 0, 0), (0, 0, -0.016), (0.013, 0, 0), (0, -0.002, 0.020))])
K.prop(rig, "head", "Arjuna_Browband", band, m_bronze)
K.trim(parts["Hair"], lambda co: not (co.y > 0.06 and co.z < hz + 0.07) and not co.z < hz - 0.02 or co.y < 0.05 and co.z > hz + 0.02)
m_hair = parts["Hair"].material_slots[0].material
def bun(bm):
    res = bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=10, radius=0.052)
    bmesh.ops.transform(bm, matrix=Matrix.Translation((0, 0.118, hz + 0.105)) @ Matrix.Diagonal((1.0, 0.85, 0.95, 1)), verts=res["verts"])
bun_o = K.prop(rig, "head", "Arjuna_HairBun", bun, K.principled("Arjuna_HairBun", color=(0.02, 0.016, 0.014), rough=0.5))

# Sandals: sole and straps.
for side in "lr":
    S = side.upper(); foot = lambda co, w, side=side: K.is_skin(w) and w.get("foot_" + side, 0) + w.get("ball_" + side, 0) + w.get("calf_" + side, 0) > 0.5 and co.z < 0.2
    K.shell(base, rig, "Arjuna_Sole_" + S, foot, lambda co: 0.013 - co.z, 0.002, m_leather, thickness=0.012)
    t, _ = K.along(B["foot_" + side])
    K.shell(base, rig, "Arjuna_Straps_" + S, foot, lambda co, t=t: max(min(co.z - 0.016, min(t(co) - 0.50, 0.66 - t(co))), min(co.z - 0.016, min(t(co) - 0.86, 1.02 - t(co))), min(co.z - 0.100, 0.128 - co.z)),
            0.004, m_leather, thickness=0.003)

# Gandiva: recurve bow as a separate object with its own origin at the grip.
def bow(bm):
    n = 40; pts = []
    for i in range(n + 1):
        t = i / n * 2 - 1
        pts.append(Vector((-0.16 * (1 - t * t) + 0.10 * max(0, abs(t) - 0.72) ** 1.0 * 3.2 * (abs(t) - 0.72 > 0), 0, t * 0.80)))
    for i in range(n):
        t = abs((i + 0.5) / n * 2 - 1); r = 0.019 - 0.011 * t
        cyl(bm, pts[i], pts[i + 1], r, r, seg=8, cap=False)
    cyl(bm, pts[0], pts[-1], 0.0015, 0.0015, seg=4)
bm = bmesh.new(); bow(bm); me = bpy.data.meshes.new("Gandiva"); bm.to_mesh(me); bm.free(); me.materials.append(m_wood)
for p in me.polygons: p.use_smooth = True
bow_o = bpy.data.objects.new("Gandiva", me); bpy.context.scene.collection.objects.link(bow_o); bow_o.location = (0.75, 0, 0.95)

vf = vest_field(zp - 0.075, 0.012)
K.strip_helpers(base, hidden=lambda co: vf(co) > 0.035 and abs(co.x) < sx - 0.05)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Arjuna.blend"))
if "--norender" not in sys.argv:
    cam = K.setup_render()
    r = os.path.join(out, "renders"); os.makedirs(r, exist_ok=True)
    K.shoot(cam, f"{r}/arjuna_front.png", (0.1, 0, 0.95), 6.3, 0, lens=110)
    K.shoot(cam, f"{r}/arjuna_back.png", (0.1, 0, 0.95), 6.3, 180, lens=110)
    K.shoot(cam, f"{r}/arjuna_head.png", (0, 0, hz + 0.05), 1.7, 28, lens=100)
K.export_glb(os.path.join(out, "..", "..", "Web", "public", "assets", "arjuna.glb"), rig)
bpy.ops.object.select_all(action="DESELECT"); bow_o.select_set(True); bow_o.location = (0, 0, 0)
bpy.ops.export_scene.gltf(filepath=os.path.join(out, "..", "..", "Web", "public", "assets", "gandiva.glb"), export_format="GLB", use_selection=True, export_yup=True)

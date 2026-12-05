"""Krishna: original character source. Run: blender -b --python Tools/blender/krishna.py -- <out_dir>"""
import bpy, bmesh, sys, os, math
import numpy as np
from mathutils import Vector, Matrix
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K

out = sys.argv[sys.argv.index("--") + 1]
tex = os.path.join(out, "textures"); os.makedirs(tex, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)

base, rig, parts = K.build_human(
    "Krishna",
    macro=dict(gender=1.0, age=0.45, muscle=0.66, weight=0.42, height=0.58, proportions=0.9, race={"asian": 0.40, "caucasian": 0.45, "african": 0.15}),
    targets={"head-oval": 0.5, "l-cheek-volume-incr": 0.15, "r-cheek-volume-incr": 0.15, "chin-bones-decr": 0.25, "nose-scale-vert-incr": 0.15,
             "nose-width2-decr": 0.3, "l-eye-scale-incr": 0.35, "r-eye-scale-incr": 0.35, "mouth-angles-up": 0.4, "mouth-cupidsbow-incr": 0.3,
             "mouth-lowerlip-volume-incr": 0.2, "eyebrows-angle-up": 0.15, "l-eye-corner2-up": 0.2, "r-eye-corner2-up": 0.2},
    skin="young_asian_male", tint=(0.115, 0.135, 0.21), tex_dir=tex, hair="long01", hair_tint=(0.012, 0.010, 0.012))

c, _ = K.cloth_tex(colour=(0.62, 0.33, 0.035), border=(0.50, 0.20, 0.03), band=0.09, trim=(0.42, 0.07, 0.04), motif=True)
m_yellow = K.principled("Krishna_Pitambara", rough=0.8, image=K.image_from_array("Krishna_Pitambara_D", c, f"{tex}/Krishna_Pitambara_D.png"))
m_gold = K.principled("Krishna_Gold", color=(0.75, 0.50, 0.14), rough=0.3, metal=1.0)
m_leather = K.principled("Krishna_Leather", color=(0.16, 0.08, 0.04), rough=0.6)
m_gem = K.principled("Krishna_Gem", color=(0.02, 0.30, 0.12), rough=0.15)
m_tilak = K.principled("Krishna_Tilak", color=(0.85, 0.80, 0.70), rough=0.8)

B = {b.name: b for b in rig.data.bones}
zp, zn, zs, sx = B["pelvis"].head_local.z, B["neck_01"].head_local.z, B["upperarm_l"].head_local.z, B["upperarm_l"].head_local.x
hz = B["head"].head_local.z
K.trim(parts["Hair"], lambda co: co.z > zs + 0.035 + max(0.0, -co.y) * 0.4)

# Lower garment: long wrap to the ankle with a front pleat fall.
n = 16; cf = B["calf_l"]
def skirt_w(ri, a, co):
    t = ri / (n - 1); side = "l" if co.x > 0 else "r"; blend = min(1.0, abs(co.x) / 0.05)
    leg = {"thigh_" + side: (1 - max(0, (t - 0.5) * 2)), "calf_" + side: max(0, (t - 0.5) * 2)}
    w = {"pelvis": max(0.0, 1 - t * 4)}
    for k, v in leg.items(): w[k] = v * min(1, t * 4) * (0.5 + 0.5 * blend)
    other = "r" if side == "l" else "l"
    for k, v in leg.items(): w[k.replace("_" + side, "_" + other)] = v * min(1, t * 4) * (0.5 - 0.5 * blend)
    return w
rings = []
for i in range(n):
    t = i / (n - 1); z = zp + 0.10 - t * (zp + 0.10 - 0.14)
    rx = 0.178 + 0.045 * math.sin(min(1.0, t * 3) * math.pi / 2) + 0.012 * t
    ry = 0.135 + 0.030 * math.sin(min(1.0, t * 3) * math.pi / 2) + 0.012 * t + 0.016 * math.sin(min(1.0, t * 1.6) * math.pi)   # room for the knee as it comes forward
    rings.append((Vector((0, B["pelvis"].head_local.y + 0.012 - 0.01 * t, z)), rx + 0.004 * min(1, i / 2), ry + 0.004 * min(1, i / 2), 0.040 * min(1, i / 2) * (1.0 if i < n - 1 else 0.6), 11))   # deep hanging folds; a shallow ripple read as a plain tube from behind
K.loft(rig, "Krishna_Dhoti", rings, m_yellow, segments=64, weights=skirt_w)
import hero_lib as H_
H_.pleat_fall(rig, "Krishna_PleatFall", m_yellow, Vector((0.0, -0.150, zp + 0.075)), 0.075, 0.21, 0.80, folds=7, depth=0.020, weights=lambda t: {"pelvis": max(0.0, 1 - t * 4), **{b_ + sd_: 0.5 * min(1, t * 4) * v_ for sd_ in "lr" for b_, v_ in (("thigh_", 1 - max(0, (t - 0.5) * 2)), ("calf_", max(0, (t - 0.5) * 2)))}})   # the same bones as the wrap behind it, so the fan swings with the cloth and not through it
waist = [(Vector((0, B["pelvis"].head_local.y + 0.012, zp + 0.125 - i * 0.02)), [0.176, 0.184, 0.187, 0.186, 0.181][i], [0.136, 0.144, 0.147, 0.146, 0.141][i], 0.0, 19) for i in range(5)]   # a flat wound waistband; a fuller one read as an inflated tube
K.loft(rig, "Krishna_WaistWrap", waist, m_yellow, segments=48, weights=lambda ri, a, co: {"pelvis": 0.6, "spine_01": 0.4})

# Upper cloth: a band over the left shoulder crossing to the right hip, front and back.
torso = lambda co, w: K.is_skin(w) and zp + 0.02 < co.z < zn + 0.03 and abs(co.x) < sx + 0.02 and w.get("lowerarm_l", 0) + w.get("lowerarm_r", 0) < 0.01
def band(co):
    # centre line from the left shoulder top (x = +0.12) down to the right hip (x = -0.16)
    t = (zs + 0.06 - co.z) / (zs + 0.06 - (zp + 0.06))
    centre = 0.125 - 0.30 * t
    half = 0.062 + 0.035 * t
    return min(half - abs(co.x - centre), co.z - (zp + 0.07))
K.shell(base, rig, "Krishna_Uttariya", torso, band, 0.012, m_yellow, thickness=0.006,
        uv=lambda c: ((c.x * 0.8 + c.z) * 3.0, (c.x - 0.125 + 0.30 * (zs + 0.06 - c.z) / (zs - zp)) * 4.0 + 0.5))

def cyl(bm, p0, p1, r0, r1, seg=14, cap=True):
    p0, p1 = Vector(p0), Vector(p1); d = (p1 - p0)
    res = bmesh.ops.create_cone(bm, cap_ends=cap, segments=seg, radius1=r0, radius2=r1, depth=d.length)
    bmesh.ops.transform(bm, matrix=Matrix.Translation((p0 + p1) / 2) @ d.to_track_quat("Z", "Y").to_matrix().to_4x4(), verts=res["verts"])

# Bracelets and armlets
for side in "lr":
    t, r = K.along(B["lowerarm_" + side])
    K.shell(base, rig, "Krishna_Bracelet_" + side.upper(), lambda co, w, side=side, r=r: K.is_skin(w) and w.get("lowerarm_" + side, 0) > 0.15 and r(co) < 0.08,
            lambda co, t=t: min(t(co) - 0.84, 0.95 - t(co)), 0.006, m_gold, thickness=0.005)

# Crown band with rising centre crest, peacock feather, tilak, necklace.
def crown(bm):
    N = 48
    for i in range(N):
        a0, a1 = 2 * math.pi * i / N, 2 * math.pi * (i + 1) / N
        def p(a, top):
            front = max(0.0, math.cos(a)) ** 6
            scallop = 0.006 * abs(math.sin(a * 12)) * (1 if top else 0)
            return Vector((math.sin(a) * 0.092, -math.cos(a) * 0.122 - 0.012, hz + 0.108 + 0.016 * math.cos(a) + (0.014 + 0.030 * front + scallop if top else -0.008)))
        bm.faces.new([bm.verts.new(q) for q in (p(a0, False), p(a1, False), p(a1, True), p(a0, True))])
K.prop(rig, "head", "Krishna_Crown", crown, m_gold)
def gem(bm):
    res = bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=6, radius=0.009)
    bmesh.ops.transform(bm, matrix=Matrix.Translation((0, -0.137, hz + 0.137)), verts=res["verts"])
K.prop(rig, "head", "Krishna_CrownGem", gem, m_gem)

def feather_tex(n=1024):
    """A peacock train feather drawn barb by barb, after photographs of real ones: a pale tapering shaft, sparse bronze-green barbs low on the
    stem that lengthen, steepen and sweep up into a loose fringe past the tip, and the eye where the barbs lie locked together: an indigo
    kidney notched at the shaft, a turquoise field, a broad bronze oval, then thin gold-green and violet rims."""
    W = 0.48; rs = np.random.RandomState(7); col = np.zeros((n, n, 3)); alpha = np.zeros((n, n))
    EY, RX, RY = 0.655, 0.086, 0.116
    def paint(X, Y, s, q, j):
        """Colour of a barb at a point: by its place in the eye, or along the loose barb outside it."""
        Ye = (Y - EY) / RY; re = np.hypot(X / RX, Ye * np.where(Ye < 0, 1.15, 1.0))
        g = np.clip(0.25 + 0.9 * s + 0.4 * (j - 0.5) - 0.5 * q, 0, 1)[..., None]
        c = np.array([0.24, 0.13, 0.03]) * (1 - g) + np.array([0.05, 0.19, 0.04]) * g
        def band(c, k, lo, hi, soft):
            w = (np.clip((re - lo) / soft, 0, 1) * np.clip((hi - re) / soft, 0, 1))[..., None]; return c * (1 - w) + np.array(k) * w
        c = band(c, (0.17, 0.06, 0.19), 0.98, 1.20, 0.07); c = band(c, (0.40, 0.42, 0.05), 0.82, 1.04, 0.06); c = band(c, (0.38, 0.17, 0.025), -1, 0.87, 0.06)
        rt = np.hypot(X / 0.050, (Y - EY + 0.018) / 0.056); w = np.clip((1 - rt) / 0.14, 0, 1)[..., None]
        d = np.clip(1.25 - rt * 1.25, 0, 1)[..., None]; c = c * (1 - w) + (np.array([0.015, 0.50, 0.52]) * (1 - d) + np.array([0.02, 0.20, 0.75]) * d) * w
        rk = np.hypot(X / 0.032, (Y - EY + 0.006) / 0.034); nt = np.hypot(X / 0.014, (Y - EY + 0.040) / 0.020)
        w = (np.clip((1 - rk) / 0.16, 0, 1) * np.clip((nt - 1) / 0.3, 0, 1))[..., None]; c = c * (1 - w) + np.array([0.022, 0.018, 0.20]) * w
        return c, re
    y, x = np.mgrid[0:n, 0:n] / n; X0 = (x - 0.5) * W; c0, re0 = paint(X0, y, np.full_like(y, 0.8), np.zeros_like(y), np.full_like(y, 0.5))
    inside = re0 < 1.0; col[inside] = c0[inside] * 0.55; alpha[inside] = 1.0            # the locked vane of the eye, darker between the barbs
    def splat(X, Y, c, a):
        px = (X / W + 0.5) * n; py = Y * n
        for ox in (0, 1):
            for oy in (0, 1):
                ix = np.floor(px).astype(int) + ox; iy = np.floor(py).astype(int) + oy; ok = (ix >= 0) & (ix < n) & (iy >= 0) & (iy < n)
                wgt = (1 - np.abs(px - ix)) * (1 - np.abs(py - iy)) * a; wgt = wgt[ok]; ix = ix[ok]; iy = iy[ok]; hit = wgt > alpha[iy, ix] * 0.999
                col[iy[hit], ix[hit]] = c[ok][hit]; np.maximum.at(alpha, (iy, ix), wgt)
    q = np.linspace(0, 1, 700)
    for side in (-1, 1):
        for s in np.concatenate([np.linspace(0.03, 0.40, 62) ** 1.0, np.linspace(0.40, 0.632, 150)]):
            if s < 0.30 and rs.rand() < 0.35 * (1 - s / 0.30): continue              # low on the stem barbs are sparse and some are lost
            t = s / 0.632; s = s + rs.randn() * 0.002; j = rs.rand()
            th0 = math.radians(62 - 40 * t ** 1.8 + rs.randn() * (2.5 - 1.5 * t)); L = (0.045 + 0.30 * t ** 1.25) * (0.82 + 0.3 * rs.rand())
            if t > 0.93: th0 = math.radians(rs.uniform(0, 30)); L = rs.uniform(0.24, 0.34)
            th = th0 * (1 - 0.45 * q + 0.10 * np.sin(q * 5 + j * 6) * q); ds = L / len(q)        # each barb curls back up, with its own waver
            X = side * np.cumsum(np.sin(th)) * ds; Y = s + np.cumsum(np.cos(th)) * ds
            c, re = paint(X, Y, np.full_like(q, t), q, np.full_like(q, j)); c = c * (0.75 + 0.5 * j)
            a = np.clip((1 - q) / 0.10, 0, 1) * np.where(re < 1.05, 1.0, 0.92)
            splat(X, Y, c, a)
            fz = (re > 1.0) & (rs.rand(len(q)) < 0.55)                                   # barbules: a soft fuzz either side of each loose barb
            for k in (-1, 1): splat(X[fz] + k * np.cos(th[fz]) * side * 0.0011, Y[fz] - k * np.sin(th[fz]) * 0.0011, c[fz] * 0.8, a[fz] * 0.6)
    ys = np.linspace(0, 0.632, 1500); sw = 0.0042 * (1 - 0.8 * ys / 0.632) + 0.0006          # the shaft, ivory at the root, thinning into the eye
    for o in np.linspace(-1, 1, 9):
        splat(o * sw, ys, np.outer(1 - 0.45 * abs(o) - 0.35 * np.clip((ys - 0.5) / 0.13, 0, 1), np.array([0.62, 0.53, 0.34])), np.ones_like(ys))
    col[inside] *= (0.80 + 0.28 * np.sin(np.arctan2(X0, y - EY + 0.30) * 420))[inside][:, None]      # the barbs still show as fine ribs across the eye
    return np.dstack([np.clip(col * 1.25, 0, 1) ** (1 / 2.2), np.clip(alpha * 1.6, 0, 1).astype(np.float32)])
fimg = K.image_from_array("Krishna_Feather_D", feather_tex(), f"{tex}/Krishna_Feather_D.png")
m_feather = K.principled("Krishna_Feather", rough=0.5, image=fimg)
nt = m_feather.node_tree; nt.links.new(nt.nodes["Image Texture"].outputs["Alpha"], nt.nodes["Principled BSDF"].inputs["Alpha"])
m_feather.blend_method = "CLIP" if hasattr(m_feather, "blend_method") else m_feather.blend_method
def feather(bm):
    b0 = Vector((0.012, -0.128, hz + 0.150)); up = Vector((0.10, 0.05, 1)).normalized() * 0.20; rt = Vector((1, -0.25, -0.08)).normalized() * 0.052
    vs = [bm.verts.new(p) for p in (b0 - rt, b0 + rt, b0 + rt + up, b0 - rt + up)]
    f = bm.faces.new(vs); uv = bm.loops.layers.uv.new("UVMap")
    for l, c2 in zip(f.loops, ((0, 0), (1, 0), (1, 1), (0, 1))): l[uv].uv = c2
K.prop(rig, "head", "Krishna_PeacockFeather", feather, m_feather)

def tilak(bm):
    for dx in (-0.006, 0.006):
        cyl(bm, (dx * 0.6, -0.1335, hz + 0.062), (dx, -0.1300, hz + 0.100), 0.0016, 0.0016, seg=6)
K.prop(rig, "head", "Krishna_Tilak", tilak, m_tilak)

def necklace(bm):
    N = 40
    for i in range(N):
        a = 2 * math.pi * i / N
        fr = max(0.0, math.cos(a))
        p = Vector((math.sin(a) * 0.082, -0.030 - 0.085 * math.cos(a) - 0.022 * fr ** 2, zn - 0.005 - 0.07 * (1 + math.cos(a)) / 2 - 0.075 * fr ** 3 + 0.02 * max(0, -math.cos(a))))
        res = bmesh.ops.create_uvsphere(bm, u_segments=6, v_segments=4, radius=0.0055)
        bmesh.ops.transform(bm, matrix=Matrix.Translation(p), verts=res["verts"])
K.prop(rig, "spine_03", "Krishna_Necklace", necklace, m_gold)
def pendant(bm):
    res = bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=6, radius=0.012)
    bmesh.ops.transform(bm, matrix=Matrix.Translation((0, -0.142, zn - 0.165)) @ Matrix.Diagonal((1, 0.5, 1.3, 1)), verts=res["verts"])
K.prop(rig, "spine_03", "Krishna_Pendant", pendant, m_gem)

for side in "lr":
    S = side.upper(); foot = lambda co, w, side=side: K.is_skin(w) and w.get("foot_" + side, 0) + w.get("ball_" + side, 0) + w.get("calf_" + side, 0) > 0.5 and co.z < 0.2
    K.shell(base, rig, "Krishna_Sole_" + S, foot, lambda co: 0.013 - co.z, 0.002, m_leather, thickness=0.012)
    t, _ = K.along(B["foot_" + side])
    K.shell(base, rig, "Krishna_Straps_" + S, foot, lambda co, t=t: max(min(co.z - 0.016, min(t(co) - 0.50, 0.66 - t(co))), min(co.z - 0.016, min(t(co) - 0.86, 1.02 - t(co)))), 0.004, m_leather, thickness=0.003)

K.strip_helpers(base)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Krishna.blend"))
if "--norender" not in sys.argv:
    cam = K.setup_render()
    r = os.path.join(out, "renders"); os.makedirs(r, exist_ok=True)
    K.shoot(cam, f"{r}/krishna_front.png", (0, 0, 0.95), 6.3, 0, lens=110)
    K.shoot(cam, f"{r}/krishna_back.png", (0, 0, 0.95), 6.3, 180, lens=110)
    K.shoot(cam, f"{r}/krishna_head.png", (0, 0, hz + 0.07), 1.9, 28, lens=100)
K.export_glb(os.path.join(out, "..", "..", "Web", "public", "assets", "krishna.glb"), rig)

"""Chariot v2. Run: blender -b --python Tools/blender/chariot2.py -- <out_dir> [--norender]
Faces -Y (pole forward), origin on the ground under the axle. Same object names and footprint as v1 so the runtime is unchanged:
Chariot_Body/Frame/Posts/PostRings/Canopy/Banner, Wheel_L/Wheel_R (spun by the runtime).
A curved, plank-built car with a rising front, cast-bronze rail, bosses and bands, turned twelve-spoke wheels, and a yoke that sits on the horses' necks."""
import bpy, bmesh, sys, os, math
import numpy as np
from mathutils import Vector, Matrix
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H

out = sys.argv[sys.argv.index("--") + 1]
tex = os.path.join(out, "textures2"); os.makedirs(tex, exist_ok=True)
web = os.path.join(out, "..", "..", "Web", "public", "assets")
bpy.ops.wm.read_factory_settings(use_empty=True)
col = bpy.context.scene.collection
rng = np.random.default_rng(5)
R = 0.72

def wood_mat(name, colour, seed, planks=6, uv_scale=1.0):
    n = 512; g = np.random.default_rng(seed); y, x = np.mgrid[0:n, 0:n] / n
    f = H.fbm(n, 6, seed); streak = H.blur(g.random((n, n)).astype(np.float32), 1); streak = np.repeat(streak[:, ::16], 16, axis=1)[:, :n]   # long grain along u
    streak = H.blur(streak, 2); grain = 0.5 + 0.5 * np.sin((y * 46 + f * 5.0 + streak * 2.5) * 6.283)
    seam = np.abs(((y * planks) % 1) - 0.5) > 0.47; tone = 0.85 + 0.3 * g.random(planks)[(y * planks).astype(int) % planks]
    c = np.array(colour, np.float32)[None, None] * (0.72 + 0.28 * grain[..., None]) * tone[..., None] * (0.8 + 0.4 * f[..., None]); c[seam] *= 0.25
    h = grain * 0.35 + f * 0.4; h[seam] = -0.6; rr = np.clip(0.62 + (f - 0.5) * 0.3 - grain * 0.08, 0.2, 0.95)
    return H.pbr(name, H.save_img(name + "_D", H.l2s(c), os.path.join(tex, name + "_D.png")), H.save_img(name + "_N", K.height_to_normal(h, 2.5), os.path.join(tex, name + "_N.png"), "Non-Color"),
                 H.save_img(name + "_R", np.dstack([rr] * 3), os.path.join(tex, name + "_R.png"), "Non-Color"), uv_scale=uv_scale)
m_wood = wood_mat("Chariot_Wood", (0.17, 0.085, 0.040), 2)
m_dark = wood_mat("Chariot_DarkWood", (0.075, 0.038, 0.022), 3, planks=3)
m_bronze = H.worn(tex, "Chariot_Bronze", (0.46, 0.29, 0.11), seed=7, rough=0.36, metal=1.0, uv_scale=2.0, contrast=0.45)
m_lacquer = H.worn(tex, "Chariot_Lacquer", (0.23, 0.028, 0.022), seed=9, rough=0.42, uv_scale=2.0, contrast=0.35, bump=1.0)
m_leather = H.worn(tex, "Chariot_Leather", (0.10, 0.045, 0.022), seed=4, rough=0.55, uv_scale=2.0)
c, _ = K.cloth_tex(colour=(0.20, 0.03, 0.04), border=(0.55, 0.36, 0.10), band=0.10, trim=(0.20, 0.03, 0.04), motif=True)
m_canopy = K.principled("Chariot_Canopy", rough=0.85, image=K.image_from_array("Chariot_Canopy_D", c, f"{tex}/Chariot_Canopy_D.png"))

root = bpy.data.objects.new("Chariot", None); col.objects.link(root)
def uvbox(o, scale=1.0):
    uvl = o.data.uv_layers.get("UVMap") or o.data.uv_layers.new(name="UVMap"); bm = bmesh.new(); bm.from_mesh(o.data); uv = bm.loops.layers.uv.verify()
    for f in bm.faces:
        n = f.normal; ax = max(range(3), key=lambda i: abs(n[i])); u, v = [i for i in range(3) if i != ax]
        for l in f.loops: l[uv].uv = (l.vert.co[u] * scale, l.vert.co[v] * scale)
    bm.to_mesh(o.data); bm.free()
def obj(name, fn, mat, parent=root, smooth=False, uv=1.0, bevel=0.0):
    bm = bmesh.new(); fn(bm); me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for p in me.polygons: p.use_smooth = smooth
    me.materials.append(mat); o = bpy.data.objects.new(name, me); col.objects.link(o); o.parent = parent
    if bevel:
        b = o.modifiers.new("B", "BEVEL"); b.width = bevel; b.segments = 2; b.limit_method = "ANGLE"
        bpy.ops.object.select_all(action="DESELECT"); bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.modifier_apply(modifier="B")
    if uv: uvbox(o, uv)
    return o
def box(bm, c, s, rot=None):
    r = bmesh.ops.create_cube(bm, size=1.0); bmesh.ops.transform(bm, matrix=Matrix.Translation(c) @ (rot or Matrix.Identity(4)) @ Matrix.Diagonal((*s, 1)), verts=r["verts"])
def cyl(bm, p0, p1, r0, r1=None, seg=16, cap=True):
    p0, p1 = Vector(p0), Vector(p1); d = p1 - p0
    r = bmesh.ops.create_cone(bm, cap_ends=cap, segments=seg, radius1=r0, radius2=r0 if r1 is None else r1, depth=d.length)
    bmesh.ops.transform(bm, matrix=Matrix.Translation((p0 + p1) / 2) @ d.to_track_quat("Z", "Y").to_matrix().to_4x4(), verts=r["verts"])
def ball(bm, c, r, s=(1, 1, 1), rot=None):
    q = bmesh.ops.create_uvsphere(bm, u_segments=14, v_segments=8, radius=r); bmesh.ops.transform(bm, matrix=Matrix.Translation(c) @ (rot or Matrix.Identity(4)) @ Matrix.Diagonal((*s, 1)), verts=q["verts"])
def tube(bm, pts, rad, seg=10):
    """Sweep a circle along a polyline; rad is a number or a per-point list."""
    pts = [Vector(p) for p in pts]; rings = []
    for i, p in enumerate(pts):
        t = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized(); q = t.to_track_quat("Z", "Y"); r = rad[i] if hasattr(rad, "__len__") else rad
        rings.append([bm.verts.new(p + q @ Vector((math.cos(a) * r, math.sin(a) * r, 0))) for a in (2 * math.pi * k / seg for k in range(seg))])
    for i in range(len(rings) - 1):
        for k in range(seg): bm.faces.new((rings[i][k], rings[i][(k + 1) % seg], rings[i + 1][(k + 1) % seg], rings[i + 1][k]))
    bm.faces.new(rings[0][::-1]); bm.faces.new(rings[-1])
def lathe(bm, p0, axis, prof, seg=20):
    """Revolve a (distance along axis, radius) profile about `axis` from p0."""
    p0, axis = Vector(p0), Vector(axis).normalized(); q = axis.to_track_quat("Z", "Y"); rings = []
    for d, r in prof: rings.append([bm.verts.new(p0 + axis * d + q @ Vector((math.cos(a) * r, math.sin(a) * r, 0))) for a in (2 * math.pi * k / seg for k in range(seg))])
    for i in range(len(rings) - 1):
        for k in range(seg): bm.faces.new((rings[i][k], rings[i][(k + 1) % seg], rings[i + 1][(k + 1) % seg], rings[i + 1][k]))

# ---- car plan: straight sides, rounded front; wall height rises to the front ----
FZ = R + 0.15                                  # floor top
def plan(t):
    """t in [0, 1] from the rear of the left side, around the front, to the rear of the right side."""
    L, r, w = 1.02, 0.66, 0.66; total = 2 * L + math.pi * r; s = t * total
    if s < L: return Vector((w, 0.92 - s, 0)), Vector((1, 0, 0))
    if s < L + math.pi * r: a = (s - L) / r; return Vector((math.cos(a) * r, -0.10 - math.sin(a) * r * 0.95, 0)), Vector((math.cos(a), -math.sin(a), 0))
    return Vector((-w, -0.10 + (s - L - math.pi * r), 0)), Vector((-1, 0, 0))
def wall_h(t): return 0.50 + 0.26 * math.sin(math.pi * t) ** 2.0 - 0.10 * (abs(t - 0.5) * 2) ** 6
N = 72
def body(bm):
    th = 0.045
    for i in range(N):
        vs = []
        for tt in (i / N, (i + 1) / N):
            p, n = plan(tt); h = wall_h(tt); vs.append([p + Vector((0, 0, FZ - 0.10)), p + Vector((0, 0, FZ + h)), p - n * th + Vector((0, 0, FZ + h)), p - n * th + Vector((0, 0, FZ - 0.10))])
        a, b = vs
        for k in range(4): bm.faces.new([bm.verts.new(q) for q in (a[k], b[k], b[(k + 1) % 4], a[(k + 1) % 4])])
    for tt in (0.0, 1.0):
        p, n = plan(tt); h = wall_h(tt); bm.faces.new([bm.verts.new(q) for q in (p + Vector((0, 0, FZ - 0.10)), p + Vector((0, 0, FZ + h)), p - n * th + Vector((0, 0, FZ + h)), p - n * th + Vector((0, 0, FZ - 0.10)))])
obj("Chariot_Body", body, m_wood, uv=1.4)
def floor(bm):
    for i in range(9):                         # planks across, with small gaps and uneven ends
        x = -0.60 + i * 0.15; box(bm, (x, 0.12 + rng.random() * 0.01, FZ - 0.04), (0.142, 1.74, 0.07))
    box(bm, (0, -0.52, FZ - 0.045), (1.0, 0.50, 0.06))
    for y in (-0.55, 0.20, 0.90): box(bm, (0, y, FZ - 0.11), (1.38, 0.09, 0.08))          # cross bearers
    for sx in (-1, 1): box(bm, (sx * 0.52, 0.12, FZ - 0.17), (0.09, 1.9, 0.09))           # long bearers down to the axle
obj("Chariot_Floor", floor, m_dark, uv=1.6, bevel=0.006)
def lacquer(bm):                               # recessed painted panels between the ribs
    for i in range(N):
        t0, t1 = i / N, (i + 1) / N
        if int(t0 * 12) != int((t1 - 1e-6) * 12) or (t0 * 12) % 1 < 0.10 or (t1 * 12) % 1 > 0.92 or (t1 * 12) % 1 < 0.05: continue
        qs = []
        for tt in (t0, t1):
            p, n = plan(tt); h = wall_h(tt); qs.append((p + n * 0.004 + Vector((0, 0, FZ + 0.06)), p + n * 0.004 + Vector((0, 0, FZ + h - 0.10))))
        bm.faces.new([bm.verts.new(q) for q in (qs[0][0], qs[1][0], qs[1][1], qs[0][1])])
obj("Chariot_Panels", lacquer, m_lacquer, uv=2.0)
def trim(bm):
    tube(bm, [plan(i / N)[0] + plan(i / N)[1] * -0.022 + Vector((0, 0, FZ + wall_h(i / N) + 0.012)) for i in range(N + 1)], 0.034, seg=10)      # top rail
    tube(bm, [plan(i / N)[0] + plan(i / N)[1] * 0.006 + Vector((0, 0, FZ - 0.06)) for i in range(N + 1)], 0.022, seg=8)                         # sill band
    for k in range(13):                        # ribs with a boss at mid height
        t = k / 12; p, n = plan(t); h = wall_h(t)
        tube(bm, [p + n * 0.012 + Vector((0, 0, FZ - 0.07)), p + n * 0.012 + Vector((0, 0, FZ + h))], 0.016, seg=8)
    for k in range(12):                        # lotus medallions in relief, one per panel
        t = (k + 0.5) / 12; p, n = plan(t); h = wall_h(t); c = p + n * 0.008 + Vector((0, 0, FZ + h * 0.5 - 0.02)); q = n.to_track_quat("Z", "Y").to_matrix().to_4x4(); rr = min(0.105, h * 0.2)
        ball(bm, c, rr * 0.42, (1, 1, 0.5), q)
        for j in range(8):
            a = 2 * math.pi * j / 8; d = q @ Vector((math.cos(a) * rr * 0.72, math.sin(a) * rr * 0.72, 0)); ball(bm, c + d, rr * 0.36, (0.55, 1.0, 0.28), q @ Matrix.Rotation(a + math.pi / 2, 4, "Z"))
        lathe(bm, c - n * 0.004, n, [(0, rr * 1.22), (0.010, rr * 1.22), (0.012, rr * 1.10), (0.004, rr * 1.06)], seg=24)
    for tt in (0.0, 1.0):                      # rear finials: lotus buds on the rail ends
        p, n = plan(tt); h = wall_h(tt); lathe(bm, p - n * 0.022 + Vector((0, 0, FZ + h)), (0, 0, 1), [(0, 0.03), (0.03, 0.045), (0.07, 0.06), (0.12, 0.045), (0.16, 0.012), (0.17, 0.0)], seg=14)
obj("Chariot_Trim", trim, m_bronze, smooth=True, uv=3.0)

# ---- frame: axle, sprung pole, yoke on the horses' necks, standard pole ----
POLE = [Vector((0, 0.10, R + 0.00)), Vector((0, -0.70, R + 0.02)), Vector((0, -1.50, R + 0.06)), Vector((0, -2.30, 0.98)), Vector((0, -2.95, 1.30)), Vector((0, -3.38, 1.50)), Vector((0, -3.62, 1.60))]
def bez(pts, n=28):
    """Catmull-Rom through the points."""
    res = []
    for i in range(len(pts) - 1):
        p0, p1, p2, p3 = pts[max(i - 1, 0)], pts[i], pts[i + 1], pts[min(i + 2, len(pts) - 1)]
        for k in range(n // (len(pts) - 1) + 1):
            t = k / (n // (len(pts) - 1) + 1); res.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    return res + [pts[-1]]
pole = bez(POLE)
YZ, YY = 1.555, -3.50                          # yoke height and position: rests just in front of the withers (horses at x = +-0.44, +-1.32, scale 0.92)
def yoke_pts():
    res = []
    for i in range(61):
        x = -1.62 + 3.24 * i / 60; d = min(abs(x - hx) for hx in (-1.32, -0.44, 0.44, 1.32)); z = YZ + 0.035 * math.cos(min(d, 0.44) / 0.44 * math.pi) + (0.07 if abs(x) > 1.55 else 0)
        res.append(Vector((x, YY + 0.03 * (x / 1.6) ** 2, z + 0.03)))
    return res
def frame(bm):
    cyl(bm, (-1.02, 0, R), (1.02, 0, R), 0.050, seg=14)
    tube(bm, pole, [0.060 - 0.018 * i / len(pole) for i in range(len(pole))], seg=12)
    tube(bm, yoke_pts(), 0.042, seg=10)
    for sx in (-1, 1): tube(bm, [Vector((sx * 0.50, -0.55, FZ - 0.14)), Vector((sx * 0.30, -1.2, R + 0.03)), Vector((sx * 0.06, -1.9, 0.86))], 0.028, seg=8)   # pole braces
obj("Chariot_Frame", frame, m_dark, smooth=True, uv=2.0)
def frame_metal(bm):
    for i in (4, 9, 14, 19, 24): p = pole[i]; t = (pole[i + 1] - pole[i - 1]).normalized(); r = 0.066 - 0.018 * i / len(pole); lathe(bm, p - t * 0.03, t, [(0, r), (0.06, r)], seg=14)
    lathe(bm, pole[-1], (pole[-1] - pole[-3]).normalized(), [(0, 0.045), (0.03, 0.06), (0.07, 0.05), (0.10, 0.02), (0.11, 0)], seg=14)                # pole cap
    for hx in (-1.32, -0.44, 0.44, 1.32):      # neck forks hanging from the yoke, with a pad ring
        for sx in (-1, 1): tube(bm, [Vector((hx + sx * 0.10, YY, YZ + 0.03)), Vector((hx + sx * 0.155, YY + 0.01, YZ - 0.12)), Vector((hx + sx * 0.165, YY + 0.03, YZ - 0.30))], [0.018, 0.016, 0.012], seg=8)
        for sx in (-1, 1): lathe(bm, (hx + sx * 0.10 - 0.02, YY + 0.0, YZ + 0.04), (1, 0, 0), [(0, 0.05), (0.04, 0.05)], seg=12)
    for sx in (-1, 1): ball(bm, (sx * 1.62, YY + 0.03, YZ + 0.11), 0.05)
    ball(bm, (0, YY, YZ + 0.07), 0.07, (1, 1, 0.8))
    for sx in (-1, 1): lathe(bm, (sx * 0.72, 0, R), (sx, 0, 0), [(0, 0.075), (0.05, 0.075)], seg=14)
obj("Chariot_FrameMetal", frame_metal, m_bronze, smooth=True, uv=3.0)
# the standard is its own pair of objects so the runtime can thin it out when it stands between the camera and the riders
def staff(bm):
    cyl(bm, (-0.62, 0.92, FZ - 0.1), (-0.62, 0.92, R + 4.1), 0.032, seg=12)              # standard pole
obj("Chariot_Staff", staff, m_dark, smooth=True, uv=2.0)
def staff_metal(bm):
    for z in (R + 0.9, R + 1.7, R + 2.5, R + 3.2): lathe(bm, (-0.62, 0.92, z), (0, 0, 1), [(0, 0.038), (0.015, 0.046), (0.04, 0.046), (0.055, 0.038)], seg=12)
    lathe(bm, (-0.62, 0.92, R + 4.08), (0, 0, 1), [(0, 0.035), (0.03, 0.06), (0.08, 0.07), (0.14, 0.04), (0.22, 0.012), (0.24, 0)], seg=14)          # finial
obj("Chariot_StaffMetal", staff_metal, m_bronze, smooth=True, uv=3.0)
def lash(bm):                                  # leather lashings where the pole meets the yoke and the car
    for i in (1, 2, len(pole) - 3, len(pole) - 2):
        p = pole[i]; t = (pole[min(i + 1, len(pole) - 1)] - pole[i - 1]).normalized(); lathe(bm, p - t * 0.045, t, [(0, 0.064), (0.03, 0.068), (0.06, 0.068), (0.09, 0.064)], seg=12)
    for k in range(-3, 4): lathe(bm, (k * 0.025 - 0.012, YY, YZ + 0.035), (1, 0, 0), [(0, 0.048), (0.02, 0.048)], seg=10)
obj("Chariot_Lashing", lash, m_leather, smooth=True, uv=4.0)

# ---- canopy kit (hidden for the playable chariot, kept for others) ----
def posts(bm):
    for sx in (-1, 1):
        for sy in (-0.62, 0.92): cyl(bm, (sx * 0.62, sy, FZ), (sx * 0.62, sy, R + 2.45), 0.04); ball(bm, (sx * 0.62, sy, R + 2.50), 0.065)
obj("Chariot_Posts", posts, m_dark, smooth=True, uv=2.0)
def postrings(bm):
    for sx in (-1, 1):
        for sy in (-0.62, 0.92):
            for z in (0.80, 1.60, 2.40): cyl(bm, (sx * 0.62, sy, R + z - 0.03), (sx * 0.62, sy, R + z + 0.03), 0.056)
obj("Chariot_PostRings", postrings, m_bronze, smooth=True, uv=3.0)
def canopy(bm):
    n = 10; vs = []
    for i in range(n + 1):
        for j in range(n + 1):
            u, v = i / n * 2 - 1, j / n * 2 - 1; vs.append(bm.verts.new((u * 0.78, 0.15 + v * 0.92, R + 2.50 + 0.12 * (1 - u * u) * (1 - v * v))))
    for i in range(n):
        for j in range(n): a = i * (n + 1) + j; bm.faces.new((vs[a], vs[a + n + 1], vs[a + n + 2], vs[a + 1]))
    ring = [(-0.78 + 1.56 * t, -0.77) for t in np.linspace(0, 1, 9)] + [(0.78, -0.77 + 1.84 * t) for t in np.linspace(0, 1, 9)[1:]] + [(0.78 - 1.56 * t, 1.07) for t in np.linspace(0, 1, 9)[1:]] + [(-0.78, 1.07 - 1.84 * t) for t in np.linspace(0, 1, 9)[1:]]
    top = [bm.verts.new((x, y, R + 2.50)) for x, y in ring]; bot = [bm.verts.new((x * 1.02, 0.15 + (y - 0.15) * 1.02, R + 2.50 - 0.26 - 0.07 * (i % 2))) for i, (x, y) in enumerate(ring)]
    for i in range(len(ring) - 1): bm.faces.new((top[i], top[i + 1], bot[i + 1], bot[i]))
obj("Chariot_Canopy", canopy, m_canopy, smooth=True, uv=1.2)

# ---- banner (same emblem and placement as v1) ----
def banner_tex(n=256):
    y, x = np.mgrid[0:n, 0:n] / n; c = np.zeros((n, n, 3)) + np.array([0.55, 0.16, 0.03]) * (0.9 + 0.1 * np.sin(x * 60))[..., None]; gold = np.array([0.80, 0.60, 0.18])
    def disc(cx, cy, r): return (x - cx) ** 2 + (y - cy) ** 2 < r * r
    emblem = disc(0.50, 0.44, 0.15) | disc(0.50, 0.66, 0.10) | disc(0.40, 0.70, 0.035) | disc(0.60, 0.70, 0.035) | \
             (((x - 0.70) ** 2 + (y - 0.48) ** 2 < 0.17 ** 2) & ((x - 0.70) ** 2 + (y - 0.48) ** 2 > 0.13 ** 2) & (x > 0.66)) | \
             ((np.abs(x - 0.36) < 0.03) & (np.abs(y - 0.30) < 0.08)) | ((np.abs(x - 0.60) < 0.03) & (np.abs(y - 0.30) < 0.08))
    c = np.where(emblem[..., None], gold[None, None], c); border = (x < 0.04) | (x > 0.96) | (y < 0.05) | (y > 0.95); c = np.where(border[..., None], gold[None, None] * 0.8, c)
    return np.clip(c, 0, 1) ** (1 / 2.2)
m_banner = K.principled("Banner_Kapi", rough=0.8, image=K.image_from_array("Banner_Kapi_D", banner_tex(), f"{tex}/Banner_Kapi_D.png"))
def banner(bm):
    n = 12; uv = bm.loops.layers.uv.new("UVMap"); vs = [[bm.verts.new((-0.62, 0.92 + 1.15 * i / n, R + 3.25 + j * 0.80)) for j in range(2)] for i in range(n + 1)]
    for i in range(n):
        f = bm.faces.new((vs[i][0], vs[i + 1][0], vs[i + 1][1], vs[i][1]))
        for l, c2 in zip(f.loops, ((i / n, 0), ((i + 1) / n, 0), ((i + 1) / n, 1), (i / n, 1))): l[uv].uv = c2
obj("Chariot_Banner", banner, m_banner, uv=0)

# ---- wheels: twelve turned spokes, six-piece felloe, bronze tyre with nails, lotus hub ----
def wheel(bm):
    seg = 48; rin, rout, w = R - 0.125, R - 0.012, 0.10; P = lambda a, r, x: Vector((x, math.cos(a) * r, math.sin(a) * r))
    for i in range(seg):
        if i % 8 == 0: continue                # joints between the felloe pieces
        a0, a1 = 2 * math.pi * (i + 0.04) / seg, 2 * math.pi * (i + 0.96) / seg
        q = [P(a0, rin, -w / 2), P(a0, rout, -w / 2), P(a0, rout, w / 2), P(a0, rin, w / 2)]; q2 = [P(a1, rin, -w / 2), P(a1, rout, -w / 2), P(a1, rout, w / 2), P(a1, rin, w / 2)]
        for k in range(4): bm.faces.new([bm.verts.new(v) for v in (q[k], q2[k], q2[(k + 1) % 4], q[(k + 1) % 4])])
        bm.faces.new([bm.verts.new(v) for v in q[::-1]]); bm.faces.new([bm.verts.new(v) for v in q2])
    for i in range(6):                         # dark filler behind the joints
        a0, a1 = 2 * math.pi * (i * 8 - 0.1) / seg, 2 * math.pi * (i * 8 + 1.1) / seg
        for x in (-w / 2 + 0.008, w / 2 - 0.008): bm.faces.new([bm.verts.new(v) for v in (P(a0, rin + 0.006, x), P(a1, rin + 0.006, x), P(a1, rout, x), P(a0, rout, x))])
    for i in range(12):
        a = 2 * math.pi * (i + 0.5) / 12; d = Vector((0, math.cos(a), math.sin(a)))
        lathe(bm, d * 0.10, d, [(0, 0.040), (0.05, 0.044), (0.07, 0.030), (0.10, 0.036), (0.22, 0.031), (0.36, 0.027), (0.40, 0.034), (0.43, 0.026), (rin - 0.10 + 0.01, 0.030)], seg=10)
    lathe(bm, (-0.15, 0, 0), (1, 0, 0), [(0, 0.085), (0.03, 0.115), (0.10, 0.150), (0.20, 0.150), (0.27, 0.115), (0.30, 0.085)], seg=24)   # hub barrel
def wheel_metal(bm):
    seg = 48; w = 0.108; P = lambda a, r, x: Vector((x, math.cos(a) * r, math.sin(a) * r))
    for i in range(seg):
        a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
        bm.faces.new([bm.verts.new(v) for v in (P(a0, R, -w / 2), P(a1, R, -w / 2), P(a1, R, w / 2), P(a0, R, w / 2))])
        for x, s in ((-w / 2, 1), (w / 2, -1)): bm.faces.new([bm.verts.new(v) for v in ((P(a0, R - 0.022, x), P(a1, R - 0.022, x), P(a1, R, x), P(a0, R, x))[::s])])
    for i in range(24):                        # tyre nails and felloe clamps
        a = 2 * math.pi * i / 24
        for x in (-0.053, 0.053): ball(bm, P(a, R - 0.045, x), 0.012, (0.5, 1, 1))
    for i in range(6):
        a = 2 * math.pi * i * 8 / 48 + math.pi / 48
        for x in (-0.054, 0.054): box(bm, P(a, R - 0.07, x), (0.008, 0.07, 0.12), Matrix.Rotation(a - math.pi / 2, 4, "X"))
    for sx in (-1, 1):
        lathe(bm, (sx * 0.15, 0, 0), (sx, 0, 0), [(0, 0.088), (0.012, 0.094), (0.03, 0.080), (0.05, 0.055), (0.075, 0.050), (0.09, 0.028), (0.115, 0.022), (0.12, 0.0)], seg=20)
        for j in range(8): a = 2 * math.pi * j / 8; ball(bm, (sx * 0.172, math.cos(a) * 0.062, math.sin(a) * 0.062), 0.02, (0.4, 1, 1))
        lathe(bm, (sx * 0.02, 0, 0), (sx, 0, 0), [(0, 0.154), (0.035, 0.154)], seg=24); lathe(bm, (sx * 0.10, 0, 0), (sx, 0, 0), [(0, 0.153), (0.02, 0.153)], seg=24)
for side, sx in (("L", 1), ("R", -1)):
    wo = obj("Wheel_" + side, wheel, m_wood, uv=2.2); wo.location = (sx * 0.86, 0, R)
    o2 = obj("WheelTyre_" + side, wheel_metal, m_bronze, parent=wo, smooth=False, uv=3.0)
    for p in o2.data.polygons: p.use_smooth = len(p.vertices) == 4 and p.area < 0.002
for o in bpy.data.objects:
    if o.type == "MESH" and o.name.startswith("Wheel_"):
        for p in o.data.polygons: p.use_smooth = p.area < 0.004
    if o.type == "MESH" and o.name in ("Chariot_Trim", "Chariot_FrameMetal", "Chariot_Frame", "Chariot_Lashing"):
        m = o.modifiers.new("N", "WEIGHTED_NORMAL")
print("CHARIOT tris", sum(sum(len(p.vertices) - 2 for p in o.data.polygons) for o in bpy.data.objects if o.type == "MESH"))
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Chariot2.blend"))
bpy.ops.object.select_all(action="SELECT")
bpy.ops.export_scene.gltf(filepath=os.path.join(web, "chariot.glb"), export_format="GLB", use_selection=True, export_apply=True, export_image_format="WEBP", export_image_quality=85, export_yup=True)
# far copy for the parked cars of the other line: same objects and names, a fifth of the triangles
for o in [o for o in bpy.context.selected_objects if o.type == "MESH"]:
    d = o.modifiers.new("far", "DECIMATE"); d.ratio = 0.3 if "Wheel" in o.name else 0.18
bpy.ops.export_scene.gltf(filepath=os.path.join(web, "chariot_far.glb"), export_format="GLB", use_selection=True, export_apply=True, export_materials="PLACEHOLDER", export_yup=True)
print("EXPORTED", round(os.path.getsize(os.path.join(web, "chariot.glb")) / 1e6, 2), "MB")
if "--norender" not in sys.argv:
    for nm in ("Chariot_Canopy", "Chariot_Posts", "Chariot_PostRings"): bpy.data.objects[nm].hide_render = True
    cam = K.setup_render(res=(1400, 1000), samples=64)
    K.shoot(cam, os.path.join(out, "renders", "chariot2_side.png"), (0, -1.0, 1.5), 9.5, 62, lens=70)

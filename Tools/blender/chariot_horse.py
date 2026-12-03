"""Chariot and horse sources. Run: blender -b --python Tools/blender/chariot_horse.py -- <out_dir>
Chariot: faces -Y (pole forward), origin on the ground under the axle. Wheels are separate objects (Wheel_L/Wheel_R) so the runtime can spin them.
Horse: skin-modifier body from a hand-placed skeleton, with a generated armature for procedural gaits."""
import bpy, bmesh, sys, os, math
import numpy as np
from mathutils import Vector, Matrix
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K

out = sys.argv[sys.argv.index("--") + 1]
tex = os.path.join(out, "textures"); os.makedirs(tex, exist_ok=True)
web = os.path.join(out, "..", "..", "Web", "public", "assets")
bpy.ops.wm.read_factory_settings(use_empty=True)
col = bpy.context.scene.collection

def obj(name, fn, mat, parent=None, smooth=False):
    bm = bmesh.new(); fn(bm); me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for p in me.polygons: p.use_smooth = smooth
    me.materials.append(mat); o = bpy.data.objects.new(name, me); col.objects.link(o)
    if parent: o.parent = parent
    return o
def box(bm, c, s, rot=None):
    r = bmesh.ops.create_cube(bm, size=1.0)
    M = Matrix.Translation(c) @ (rot or Matrix.Identity(4)) @ Matrix.Diagonal((*s, 1))
    bmesh.ops.transform(bm, matrix=M, verts=r["verts"])
def cyl(bm, p0, p1, r0, r1=None, seg=16, cap=True):
    p0, p1 = Vector(p0), Vector(p1); d = p1 - p0
    r = bmesh.ops.create_cone(bm, cap_ends=cap, segments=seg, radius1=r0, radius2=r0 if r1 is None else r1, depth=d.length)
    bmesh.ops.transform(bm, matrix=Matrix.Translation((p0 + p1) / 2) @ d.to_track_quat("Z", "Y").to_matrix().to_4x4(), verts=r["verts"])
def ball(bm, c, r, s=(1, 1, 1)):
    q = bmesh.ops.create_uvsphere(bm, u_segments=12, v_segments=8, radius=r)
    bmesh.ops.transform(bm, matrix=Matrix.Translation(c) @ Matrix.Diagonal((*s, 1)), verts=q["verts"])

rng = np.random.default_rng(3)
def wood_tex(n=512, base=(0.20, 0.11, 0.055)):
    y, x = np.mgrid[0:n, 0:n] / n
    grain = 0.75 + 0.25 * np.sin((x * 40 + np.sin(y * 6) * 2 + rng.random((n, n)) * 0.6) * 2.0)
    carve_u, carve_v = (x * 6) % 1 - 0.5, (y * 6) % 1 - 0.5
    rr = np.sqrt(carve_u ** 2 + carve_v ** 2); ang = np.arctan2(carve_v, carve_u)
    lotus = (rr < 0.30 + 0.10 * np.cos(ang * 8)) & (rr > 0.07)
    c = np.array(base)[None, None] * grain[..., None]
    c = np.where(lotus[..., None], c * 1.9 + np.array([0.10, 0.06, 0.0]), c)
    h = np.where(lotus, 1.0, 0.3) * grain
    return np.clip(c, 0, 1) ** (1 / 2.2), h
c, h = wood_tex()
m_wood = K.principled("Chariot_CarvedWood", rough=0.55, image=K.image_from_array("Chariot_Wood_D", c, f"{tex}/Chariot_Wood_D.png"),
                      normal=K.image_from_array("Chariot_Wood_N", K.height_to_normal(h, 3.0), f"{tex}/Chariot_Wood_N.png", "Non-Color"))
m_plain = K.principled("Chariot_Wood", color=(0.13, 0.07, 0.035), rough=0.6)
m_bronze = K.principled("Chariot_Bronze", color=(0.50, 0.33, 0.13), rough=0.4, metal=1.0)
c, _ = K.cloth_tex(colour=(0.20, 0.03, 0.04), border=(0.55, 0.36, 0.10), band=0.10, trim=(0.20, 0.03, 0.04), motif=True)
m_canopy = K.principled("Chariot_Canopy", rough=0.85, image=K.image_from_array("Chariot_Canopy_D", c, f"{tex}/Chariot_Canopy_D.png"))
m_leather = K.principled("Tack_Leather", color=(0.12, 0.06, 0.03), rough=0.6)

# ---------------- Chariot ----------------
R = 0.72            # wheel radius
root = bpy.data.objects.new("Chariot", None); col.objects.link(root)
def uvbox(o, scale=1.0):
    o.data.uv_layers.new(name="UVMap"); bm = bmesh.new(); bm.from_mesh(o.data); uv = bm.loops.layers.uv.verify()
    for f in bm.faces:
        n = f.normal; ax = max(range(3), key=lambda i: abs(n[i])); u, v = [i for i in range(3) if i != ax]
        for l in f.loops: l[uv].uv = (l.vert.co[u] * scale, l.vert.co[v] * scale)
    bm.to_mesh(o.data); bm.free()
def body(bm):
    box(bm, (0, 0.05, R + 0.10), (1.30, 1.75, 0.10))                       # floor
    box(bm, (0, -0.95, R + 0.02), (1.05, 0.50, 0.08))                      # driver's step, lower and forward
    for sx in (-1, 1):
        box(bm, (sx * 0.66, 0.15, R + 0.42), (0.07, 1.50, 0.56))           # side panels
    box(bm, (0, -0.70, R + 0.40), (1.30, 0.07, 0.52))                      # front panel
    box(bm, (0, -0.70, R + 0.70), (1.36, 0.10, 0.07))                      # front rail
    for sx in (-1, 1): box(bm, (sx * 0.66, 0.15, R + 0.73), (0.10, 1.56, 0.07))
uvbox_o = obj("Chariot_Body", body, m_wood, root); uvbox(uvbox_o, 0.8)
def frame(bm):
    cyl(bm, (-0.98, 0, R), (0.98, 0, R), 0.055)                            # axle
    cyl(bm, (0, -0.6, R + 0.02), (0, -3.6, 1.18), 0.055, 0.045)            # pole
    cyl(bm, (-1.25, -3.55, 1.20), (1.25, -3.55, 1.20), 0.045)              # yoke
    cyl(bm, (-0.62, -0.62, R + 0.2), (-0.62, -0.62, R + 4.1), 0.035)           # standard pole
    for i in range(5): ball(bm, (0, -0.74, R + 0.76), 0.0)                 # (placeholder noop keeps indices stable)
obj("Chariot_Frame", frame, m_plain, root, smooth=True)
def posts(bm):
    for sx in (-1, 1):
        for sy in (-0.62, 0.92):
            cyl(bm, (sx * 0.66, sy, R + 0.15), (sx * 0.66, sy, R + 2.45), 0.045)      # canopy posts
            ball(bm, (sx * 0.66, sy, R + 2.50), 0.07)
obj("Chariot_Posts", posts, m_plain, root, smooth=True)
def fittings(bm):
    for sx in (-1, 1): ball(bm, (sx * 0.68, -0.72, R + 0.80), 0.06)
    ball(bm, (-0.62, -0.62, R + 4.14), 0.06)
def postrings(bm):
    for sx in (-1, 1):
        for sy in (-0.62, 0.92):
            for z in (0.80, 1.60, 2.40): cyl(bm, (sx * 0.66, sy, R + z - 0.03), (sx * 0.66, sy, R + z + 0.03), 0.062)
obj("Chariot_PostRings", postrings, m_bronze, root, smooth=True)
obj("Chariot_Fittings", fittings, m_bronze, root, smooth=True)
def canopy(bm):
    n = 10; vs = []
    for i in range(n + 1):
        for j in range(n + 1):
            u, v = i / n * 2 - 1, j / n * 2 - 1
            sag = 0.12 * (1 - u * u) * (1 - v * v)
            vs.append(bm.verts.new((u * 0.80, 0.15 + v * 0.92, R + 2.50 + sag)))
    for i in range(n):
        for j in range(n):
            a = i * (n + 1) + j; bm.faces.new((vs[a], vs[a + n + 1], vs[a + n + 2], vs[a + 1]))
    # hanging valance with scalloped edge
    ring = [(-0.80 + 1.60 * t, -0.77) for t in np.linspace(0, 1, 9)] + [(0.80, -0.77 + 1.84 * t) for t in np.linspace(0, 1, 9)[1:]] + \
           [(0.80 - 1.60 * t, 1.07) for t in np.linspace(0, 1, 9)[1:]] + [(-0.80, 1.07 - 1.84 * t) for t in np.linspace(0, 1, 9)[1:]]
    top = [bm.verts.new((x, y, R + 2.50)) for x, y in ring]; bot = [bm.verts.new((x * 1.02, 0.15 + (y - 0.15) * 1.02, R + 2.50 - 0.26 - 0.07 * (i % 2))) for i, (x, y) in enumerate(ring)]
    for i in range(len(ring) - 1): bm.faces.new((top[i], top[i + 1], bot[i + 1], bot[i]))
co = obj("Chariot_Canopy", canopy, m_canopy, root, smooth=True); uvbox(co, 1.2)

def banner_tex(n=256):
    y, x = np.mgrid[0:n, 0:n] / n
    c = np.zeros((n, n, 3)) + np.array([0.55, 0.16, 0.03]) * (0.9 + 0.1 * np.sin(x * 60))[..., None]
    gold = np.array([0.80, 0.60, 0.18])
    def disc(cx, cy, r): return (x - cx) ** 2 + (y - cy) ** 2 < r * r
    # Kapi-dhvaja: a seated monkey emblem, built from simple shapes
    emblem = disc(0.50, 0.44, 0.15) | disc(0.50, 0.66, 0.10) | disc(0.40, 0.70, 0.035) | disc(0.60, 0.70, 0.035) | \
             (((x - 0.70) ** 2 + (y - 0.48) ** 2 < 0.17 ** 2) & ((x - 0.70) ** 2 + (y - 0.48) ** 2 > 0.13 ** 2) & (x > 0.66)) | \
             ((np.abs(x - 0.36) < 0.03) & (np.abs(y - 0.30) < 0.08)) | ((np.abs(x - 0.60) < 0.03) & (np.abs(y - 0.30) < 0.08))
    c = np.where(emblem[..., None], gold[None, None], c)
    border = (x < 0.04) | (x > 0.96) | (y < 0.05) | (y > 0.95)
    c = np.where(border[..., None], gold[None, None] * 0.8, c)
    return np.clip(c, 0, 1) ** (1 / 2.2)
m_banner = K.principled("Banner_Kapi", rough=0.8, image=K.image_from_array("Banner_Kapi_D", banner_tex(), f"{tex}/Banner_Kapi_D.png"))
def banner(bm):
    n = 12; uv = bm.loops.layers.uv.new("UVMap"); vs = [[bm.verts.new((-0.62, -0.62 + 1.15 * i / n, R + 3.25 + j * 0.80)) for j in range(2)] for i in range(n + 1)]
    for i in range(n):
        f = bm.faces.new((vs[i][0], vs[i + 1][0], vs[i + 1][1], vs[i][1]))
        for l, c2 in zip(f.loops, ((i / n, 0), ((i + 1) / n, 0), ((i + 1) / n, 1), (i / n, 1))): l[uv].uv = c2
obj("Chariot_Banner", banner, m_banner, root)

def wheel(bm):
    # in local space: axle along X, centred on origin
    seg = 32
    for i in range(seg):
        a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
        for r_in, r_out, w in ((R - 0.13, R, 0.11),):
            pts = lambda a, r, x: Vector((x, math.cos(a) * r, math.sin(a) * r))
            for x0, x1, ra, rb in ((-w / 2, w / 2, r_out, r_out), (w / 2, -w / 2, r_in, r_in)):
                bm.faces.new([bm.verts.new(p) for p in (pts(a0, ra, x0), pts(a1, ra, x0), pts(a1, rb, x1), pts(a0, rb, x1))])
            for x in (-w / 2, w / 2):
                bm.faces.new([bm.verts.new(p) for p in (pts(a0, r_in, x), pts(a1, r_in, x), pts(a1, r_out, x), pts(a0, r_out, x))])
    for i in range(8):
        a = 2 * math.pi * i / 8
        cyl(bm, (0, math.cos(a) * 0.12, math.sin(a) * 0.12), (0, math.cos(a) * (R - 0.12), math.sin(a) * (R - 0.12)), 0.045, 0.032, seg=8)
    cyl(bm, (-0.12, 0, 0), (0.12, 0, 0), 0.15, 0.13, seg=16)
def hubcap(bm):
    cyl(bm, (0.12, 0, 0), (0.17, 0, 0), 0.11, 0.05, seg=16); cyl(bm, (-0.12, 0, 0), (-0.17, 0, 0), 0.11, 0.05, seg=16)
    seg = 32
    for i in range(seg):
        a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
        p = lambda a, r, x: Vector((x, math.cos(a) * r, math.sin(a) * r))
        bm.faces.new([bm.verts.new(q) for q in (p(a0, R + 0.012, -0.06), p(a1, R + 0.012, -0.06), p(a1, R + 0.012, 0.06), p(a0, R + 0.012, 0.06))])
for side, sx in (("L", 1), ("R", -1)):
    w = obj("Wheel_" + side, wheel, m_wood, root); uvbox(w, 1.5); w.location = (sx * 0.86, 0, R)
    obj("WheelTyre_" + side, hubcap, m_bronze, w, smooth=True)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Chariot.blend"))
bpy.ops.object.select_all(action="SELECT")
bpy.ops.export_scene.gltf(filepath=os.path.join(web, "chariot.glb"), export_format="GLB", use_selection=True, export_apply=True, export_image_format="WEBP", export_yup=True)
if "--norender" not in sys.argv:
    cam = K.setup_render(res=(1400, 1000))
    K.shoot(cam, os.path.join(out, "renders", "chariot_side.png"), (0, -0.8, 1.7), 11, 65, lens=70)

# ---------------- Horse ----------------
bpy.ops.wm.read_factory_settings(use_empty=True)
col = bpy.context.scene.collection
# skeleton: (name, parent, position (x, y, z), radius (x, y)) ; horse faces -Y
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
idx = {n: i for i, (n, *_ ) in enumerate(S)}
me = bpy.data.meshes.new("Horse"); me.from_pydata([p for _, _, p, _ in S], [(idx[par], idx[n]) for n, par, _, _ in S if par], []); me.update()
horse = bpy.data.objects.new("Horse", me); col.objects.link(horse)
bpy.context.view_layer.objects.active = horse; horse.select_set(True)
sk = horse.modifiers.new("Skin", "SKIN"); sub = horse.modifiers.new("Sub", "SUBSURF"); sub.levels = 2
TRUNK = {"hip": 1.55, "belly": 1.55, "chest": 1.55, "withers": 1.5, "neck1": 1.6, "neck2": 1.5, "head": 1.45, "muzzle": 1.4, "nose": 1.3}
for i, (nm, _, _, r) in enumerate(S):
    k = TRUNK.get(nm, 1.75 if "thigh" in nm or "stifle" in nm else 1.3)
    me.skin_vertices[0].data[i].radius = (r[0] * k, r[1] * k)
me.skin_vertices[0].data[0].use_root = True
bpy.ops.object.skin_armature_create(modifier="Skin")
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE"); arm.name = "Horse_Rig"
# name bones by the skeleton joint at their tail
for b in arm.data.bones:
    best = min(S, key=lambda s: (Vector(s[2]) - b.tail_local).length); b.name = "b_" + best[0]
bpy.context.view_layer.objects.active = horse
bpy.ops.object.modifier_apply(modifier="Skin"); bpy.ops.object.modifier_apply(modifier="Sub")
for p in horse.data.polygons: p.use_smooth = True
def coat_tex(n=256):
    y, x = np.mgrid[0:n, 0:n] / n
    c = np.zeros((n, n, 3)) + np.array([0.80, 0.78, 0.74]) * (0.92 + 0.08 * rng.random((n, n)))[..., None]
    return np.clip(c, 0, 1) ** (1 / 2.2)
m_coat = K.principled("Horse_Coat", rough=0.55, image=K.image_from_array("Horse_Coat_D", coat_tex(), f"{tex}/Horse_Coat_D.png"))
m_dark = K.principled("Horse_Hoof", color=(0.05, 0.045, 0.04), rough=0.5)
m_leather = K.principled("Tack_Leather", color=(0.12, 0.06, 0.03), rough=0.6)
m_mane = K.principled("Horse_Mane", color=(0.85, 0.83, 0.78), rough=0.7)
horse.data.materials.append(m_coat); horse.data.materials.append(m_dark)
for p in horse.data.polygons:
    c0 = p.center
    if c0.z < 0.12 or (c0.y < -1.56 and c0.z < 1.84): p.material_index = 1
def rigid(name, bone, fn, mat, smooth=True):
    bm = bmesh.new(); fn(bm); m = bpy.data.meshes.new(name); bm.to_mesh(m); bm.free(); m.materials.append(mat)
    for p in m.polygons: p.use_smooth = smooth
    o = bpy.data.objects.new(name, m); col.objects.link(o); o.parent = arm
    o.vertex_groups.new(name=bone).add(list(range(len(m.vertices))), 1.0, "REPLACE")
    o.modifiers.new("Armature", "ARMATURE").object = arm
    return o
def mane(bm):
    pts = [Vector((0, -0.52, 1.92)), Vector((0, -0.74, 2.08)), Vector((0, -0.92, 2.24)), Vector((0, -1.06, 2.34)), Vector((0, -1.20, 2.30))]
    for i in range(len(pts) - 1):
        for sx in (-1, 1):
            a, b = pts[i], pts[i + 1]; d = Vector((sx * 0.10, 0.03, -0.30))
            bm.faces.new([bm.verts.new(p) for p in (a, b, b + d, a + d)])
rigid("Horse_Mane", "b_neck1", mane, m_mane)
def ears(bm):
    for sx in (-1, 1): cyl(bm, (sx * 0.085, -1.10, 2.24), (sx * 0.10, -1.11, 2.37), 0.028, 0.004, seg=8)
rigid("Horse_Ears", "b_head", ears, m_coat)
def eyes(bm):
    for sx in (-1, 1): ball(bm, (sx * 0.150, -1.24, 2.08), 0.03)
rigid("Horse_Eyes", "b_head", eyes, m_dark)
def tack(bm):
    for y, z, rx, rz in ((-0.38, 1.40, 0.40, 0.50), (0.10, 1.36, 0.42, 0.47)):
        for i in range(24):
            a0, a1 = 2 * math.pi * i / 24, 2 * math.pi * (i + 1) / 24
            p = lambda a, dy: Vector((math.sin(a) * rx, y + dy, z + math.cos(a) * rz))
            bm.faces.new([bm.verts.new(q) for q in (p(a0, -0.035), p(a1, -0.035), p(a1, 0.035), p(a0, 0.035))])
    for sx in (-1, 1):
        cyl(bm, (sx * 0.115, -1.46, 1.86), (sx * 0.17, -1.16, 2.18), 0.012, seg=6)
rigid("Horse_Tack", "b_belly", tack, m_leather)
print("HORSE BONES", [b.name for b in arm.data.bones])
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Horse.blend"))
K.export_glb(os.path.join(web, "horse.glb"), arm, extra=(horse,))
if "--norender" not in sys.argv:
    cam = K.setup_render(res=(1400, 1000))
    K.shoot(cam, os.path.join(out, "renders", "horse_side.png"), (0, -0.2, 1.2), 9, 70, lens=70)

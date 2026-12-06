"""Horse v3. Run: blender -b --python Tools/blender/horse3.py -- <out_dir> [--norender] [--noexport]
The hide, eyes, mane and tail are a CC0 horse (Lyndon Daniels, ArtSource/Vehicles/horse_cc0), rescaled to a war horse's
height, bound to the same generated rig as v1/v2 (bones b_<joint>, horse faces -Y, so the runtime gaits are unchanged),
then re-posed at rest with a raised, arched neck. The chestnut coat texture is re-coloured to a white-grey coat.
Tack and war dress are wrapped onto the hide by ray casts, as in v2."""
import bpy, bmesh, sys, os, math
import numpy as np
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H

out = os.path.abspath(sys.argv[sys.argv.index("--") + 1])   # a relative path loses the textures on export
src = os.path.join(out, "horse_cc0"); tex = os.path.join(out, "textures3"); os.makedirs(tex, exist_ok=True)
web = os.path.join(out, "..", "..", "Web", "public", "assets")
bpy.ops.wm.read_factory_settings(use_empty=True)
col = bpy.context.scene.collection
SC, YO, ZO = 0.1915, -0.03, 5.008

# ---- rig: same joint names as v1/v2, placed on this horse's anatomy ----
S = [("hip", None, (0, 0.58, 1.36), 0), ("belly", "hip", (0, 0.06, 1.29), 0), ("chest", "belly", (0, -0.46, 1.29), 0),
     ("withers", "chest", (0, -0.66, 1.44), 0), ("neck1", "withers", (0, -0.94, 1.52), 0), ("neck2", "neck1", (0, -1.18, 1.60), 0),
     ("head", "neck2", (0, -1.375, 1.66), 0), ("muzzle", "head", (0, -1.518, 1.329), 0), ("nose", "muzzle", (0, -1.603, 1.136), 0),
     ("tail1", "hip", (0, 0.875, 1.37), 0), ("tail2", "tail1", (0, 0.94, 1.12), 0), ("tail3", "tail2", (0, 0.98, 0.72), 0), ("tail4", "tail3", (0, 0.99, 0.32), 0)]
for s, sx in (("L", 1), ("R", -1)):
    S += [("fthigh" + s, "chest", (sx * 0.245, -0.52, 0.96), 0), ("fknee" + s, "fthigh" + s, (sx * 0.250, -0.42, 0.47), 0),
          ("ffet" + s, "fknee" + s, (sx * 0.255, -0.37, 0.175), 0), ("fhoof" + s, "ffet" + s, (sx * 0.255, -0.40, 0.025), 0),
          ("hthigh" + s, "hip", (sx * 0.19, 0.54, 1.16), 0), ("hstifle" + s, "hthigh" + s, (sx * 0.19, 0.38, 0.86), 0),
          ("hhock" + s, "hstifle" + s, (sx * 0.19, 0.62, 0.53), 0), ("hfet" + s, "hhock" + s, (sx * 0.19, 0.51, 0.19), 0),
          ("hhoof" + s, "hfet" + s, (sx * 0.18, 0.40, 0.025), 0)]
idx = {n: i for i, (n, *_) in enumerate(S)}
me = bpy.data.meshes.new("Tmp"); me.from_pydata([p for _, _, p, _ in S], [(idx[par], idx[n]) for n, par, _, _ in S if par], []); me.update()
tmp = bpy.data.objects.new("Tmp", me); col.objects.link(tmp); bpy.context.view_layer.objects.active = tmp; tmp.select_set(True)
tmp.modifiers.new("Skin", "SKIN"); me.skin_vertices[0].data[0].use_root = True
bpy.ops.object.skin_armature_create(modifier="Skin")
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE"); arm.name = "Horse_Rig"
for b in arm.data.bones:
    best = min(S, key=lambda s: (Vector(s[2]) - b.tail_local).length); b.name = "b_" + best[0]
bpy.data.objects.remove(tmp)

# ---- the CC0 horse, brought to scale ----
bpy.ops.wm.obj_import(filepath=os.path.join(src, "LD_HorseRtime02.obj"))
parts = {"Plane": "Horse_Body", "Sphere": "Horse_EyeL", "Sphere.002_Sphere.004": "Horse_EyeR", "BezierCurve_Mesh": "Horse_Mane", "BezierCurve.005_Mesh.005": "Horse_Tail"}
M = Matrix.Translation((0, YO, ZO * SC)) @ Matrix.Scale(SC, 4)
for a, b in parts.items():
    o = bpy.data.objects[a]; o.name = b; o.data.transform(M @ o.matrix_world); o.matrix_world = Matrix.Identity(4); o.data.materials.clear()
    for p in o.data.polygons: p.use_smooth = True
horse = bpy.data.objects["Horse_Body"]
bpy.ops.object.select_all(action="DESELECT"); bpy.context.view_layer.objects.active = horse; horse.select_set(True)
ss = horse.modifiers.new("Sub", "SUBSURF"); ss.levels = 1; ss.boundary_smooth = "PRESERVE_CORNERS"; bpy.ops.object.modifier_apply(modifier="Sub")

def sm(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
# a longer face: the source head is short from eye to nostril and reads as a pony; draw everything below the poll out along the face line
for _n in ("Horse_Body", "Horse_EyeL", "Horse_EyeR", "Horse_Mane"):
    _o = bpy.data.objects[_n]; _c = np.zeros(len(_o.data.vertices) * 3, np.float32); _o.data.vertices.foreach_get("co", _c); _c = _c.reshape(-1, 3)
    _t = (_c[:, 1] + 1.375) * -0.399 + (_c[:, 2] - 1.66) * -0.917; _k = np.clip(_t, 0, None) * 0.14 * sm(0.0, 0.12, _t) * (_c[:, 1] < -1.2)
    _c[:, 1] += -0.399 * _k; _c[:, 2] += -0.917 * _k; _o.data.vertices.foreach_set("co", _c.ravel()); _o.data.update()
# the mane falls on both sides of the crest: a thinner mirrored fall on the near side, so the neck is not bare from the left
import bmesh as _bmh
_mo = bpy.data.objects["Horse_Mane"]; _b = _bmh.new(); _b.from_mesh(_mo.data); _d = _bmh.ops.duplicate(_b, geom=_b.verts[:] + _b.edges[:] + _b.faces[:])["geom"]
for _v in (g for g in _d if isinstance(g, _bmh.types.BMVert)): _v.co.x = -_v.co.x * 0.92; _v.co.y += 0.012; _v.co.z -= 0.006
_bmh.ops.reverse_faces(_b, faces=[g for g in _d if isinstance(g, _bmh.types.BMFace)]); _b.to_mesh(_mo.data); _b.free(); _mo.data.update()
def coords(o):
    c = np.zeros(len(o.data.vertices) * 3, np.float32); o.data.vertices.foreach_get("co", c); return c.reshape(-1, 3)
def bone_list(): return [(b.name, np.array(b.head_local, np.float32), np.array(b.tail_local, np.float32)) for b in arm.data.bones]
bones = bone_list()
def seg_d(p, a, b):
    ab = b - a; t = np.clip(((p - a) @ ab) / max(ab @ ab, 1e-9), 0, 1); return np.linalg.norm(p - (a + t[:, None] * ab), axis=1)
def bind(o, only=None):
    """Smooth falloff from the bone segments; legs keep to their own side, the trunk does not reach down the legs."""
    co = coords(o); W = np.zeros((len(co), len(bones)), np.float32)
    for j, (nm, a, b) in enumerate(bones):
        if only and not any(k in nm for k in only): continue
        dd = seg_d(co, a, b); leg = nm[-1] in "LR"
        sig = 0.085 if leg else (0.10 if "tail" in nm else 0.17); w = np.exp(-(dd / sig) ** 2)
        if leg:
            sx = 1 if nm.endswith("L") else -1; w *= (co[:, 0] * sx > -0.01)
            if "thigh" not in nm: w *= (co[:, 2] < max(a[2], b[2]) + 0.10)
        elif not only: w *= np.clip((co[:, 2] - 0.72) / 0.22, 0, 1)
        if "tail" in nm and not only: w *= (dd < 0.07) * (co[:, 2] > 1.2)
        if nm == "b_nose": w *= 0
        W[:, j] = w
    if not only or "muzzle" in only:                                                   # the skull is rigid: everything ahead of the throat follows the face bone
        hm = sm(-0.24, -0.12, (co[:, 1] + 1.375) * -0.956 + (co[:, 2] - 1.66) * 0.294) * (co[:, 2] > 1.0); jm = [n for n, _, _ in bones].index("b_muzzle"); W *= (1 - hm)[:, None]; W[:, jm] += hm
    top = np.argsort(-W, axis=1)[:, :4]; W2 = np.zeros_like(W); np.put_along_axis(W2, top, np.take_along_axis(W, top, 1), 1); W2 /= np.maximum(W2.sum(1, keepdims=True), 1e-9)
    for g in list(o.vertex_groups): o.vertex_groups.remove(g)
    for j, (nm, _, _) in enumerate(bones):
        ii = np.nonzero(W2[:, j] > 0.01)[0]
        if len(ii):
            g = o.vertex_groups.new(name=nm)
            for i in ii: g.add([int(i)], float(W2[i, j]), "REPLACE")
    o.parent = arm; o.modifiers.new("Armature", "ARMATURE").object = arm
bind(horse); bind(bpy.data.objects["Horse_Mane"], only=("withers", "neck", "head", "muzzle")); bind(bpy.data.objects["Horse_Tail"], only=("tail", "hip"))
for n in ("Horse_EyeL", "Horse_EyeR"):
    o = bpy.data.objects[n]; o.vertex_groups.new(name="b_muzzle").add(list(range(len(o.data.vertices))), 1.0, "REPLACE"); o.parent = arm; o.modifiers.new("Armature", "ARMATURE").object = arm
skins = [bpy.data.objects[n] for n in parts.values()]

def debug_view(path):
    sc = bpy.context.scene; w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[1].default_value = 1.5; extra = []
    mr = bpy.data.materials.new("dbg"); mr.use_nodes = True; e = mr.node_tree.nodes["Principled BSDF"]; e.inputs["Emission Color"].default_value = (1, 0, 0, 1); e.inputs["Emission Strength"].default_value = 8
    for b in arm.data.bones:
        for q in (b.head_local, b.tail_local):
            bpy.ops.mesh.primitive_uv_sphere_add(radius=0.014, location=(0.6, q.y, q.z)); bpy.context.object.data.materials.append(mr); extra.append(bpy.context.object)
    for k in range(-8, 6):
        bpy.ops.mesh.primitive_cube_add(size=1, location=(0.6, k * 0.25, 1.0)); bpy.context.object.scale = (0.002, 0.003 if k % 4 else 0.008, 2.0); bpy.context.object.data.materials.append(mr); extra.append(bpy.context.object)
    for k in range(0, 9):
        bpy.ops.mesh.primitive_cube_add(size=1, location=(0.6, -0.4, k * 0.25)); bpy.context.object.scale = (0.002, 3.2, 0.003 if k % 4 else 0.008); bpy.context.object.data.materials.append(mr); extra.append(bpy.context.object)
    cam = bpy.data.cameras.new("dc"); cam.type = "ORTHO"; cam.ortho_scale = 3.2; cob = bpy.data.objects.new("dc", cam); col.objects.link(cob); sc.camera = cob
    cob.location = (10, -0.35, 1.0); cob.rotation_euler = (math.pi / 2, 0, math.pi / 2); sc.render.engine = "BLENDER_EEVEE_NEXT"; sc.render.resolution_x = 1600; sc.render.resolution_y = 1100; sc.render.filepath = path; bpy.ops.render.render(write_still=True)
    for o in extra: bpy.data.objects.remove(o)
    bpy.data.objects.remove(cob)
if "--debug" in sys.argv: debug_view(os.path.join(out, "renders", "horse3_dbg_bind.png"))
# ---- rest pose: the neck lifted and arched, the face brought back toward the vertical, as a war horse carries itself ----
bpy.context.view_layer.objects.active = arm; bpy.ops.object.mode_set(mode="POSE")
def turn(name, deg):
    pb = arm.pose.bones[name]; h = pb.head.copy(); pb.matrix = Matrix.Translation(h) @ Matrix.Rotation(math.radians(deg), 4, "X") @ Matrix.Translation(-h) @ pb.matrix; bpy.context.view_layer.update()
for nm, deg in (("b_withers", -4), ("b_neck1", -12), ("b_neck2", -8), ("b_muzzle", 16)): turn(nm, deg)
bpy.ops.object.mode_set(mode="OBJECT")
for o in skins:
    bpy.ops.object.select_all(action="DESELECT"); bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.modifier_apply(modifier="Armature")
bpy.ops.object.select_all(action="DESELECT"); bpy.context.view_layer.objects.active = arm; arm.select_set(True)
bpy.ops.object.mode_set(mode="POSE"); bpy.ops.pose.armature_apply(selected=False); bpy.ops.object.mode_set(mode="OBJECT")
for o in skins: o.modifiers.new("Armature", "ARMATURE").object = arm
bones = bone_list(); B = {n: (a, b) for n, a, b in bones}
if "--debug" in sys.argv: debug_view(os.path.join(out, "renders", "horse3_dbg_posed.png")); sys.exit(0)

# ---- coat: the chestnut texture re-coloured to a white-grey coat with dark skin at muzzle, eyes and hooves ----
def recolour(name, fn, alpha=False):
    im = bpy.data.images.load(os.path.join(src, name)); w, h = im.size; px = np.array(im.pixels[:], np.float32).reshape(h, w, 4)
    if alpha:                                                                          # break the broad sheets into locks: the dark gaps between strands go clear
        L = (px[..., :3] ** (1 / 2.2)) @ np.array([0.30, 0.59, 0.11], np.float32); op = px[..., 3] > 0.5; 
        for _ in range(3):                                                             # blurred first, so gaps open between whole locks and not as pixel speckle
            for ax in (0, 1): L = sum(np.roll(L, d, ax) for d in range(-5, 6)) / 11
        lo, hi = np.percentile(L[op], [10, 20]); px[..., 3] *= sm(lo, hi, L)
    px[..., :3] = np.clip(fn(px[..., :3]), 0, 1); im.pixels = px.ravel(); im.filepath_raw = os.path.join(tex, name[:-4] + "_grey.png"); im.file_format = "PNG"; im.save(); return im
def coat(c):
    c = c ** (1 / 2.2); L = c @ np.array([0.30, 0.59, 0.11], np.float32); sat = (c.max(-1) - c.min(-1)) / np.maximum(c.max(-1), 1e-4)
    chest = sm(0.16, 0.36, sat)                                                        # chestnut hair, as against grey skin, hoof horn and white socks
    v = np.clip(0.70 + 0.80 * (L - 0.36), 0.40, 0.92) * chest + (1 - chest) * np.where(L > 0.62, np.clip(L * 1.02, 0, 0.92), L * 0.42)
    dark = ((1 - chest) * (L <= 0.62))[..., None]                                    # skin and horn: a warm brown-grey, so the lower legs do not go blue under the sky
    warm = np.stack([v, v * 0.975, v * 0.93], -1) * (1 - dark) + np.stack([v * 1.25 + 0.05, v * 1.08 + 0.035, v * 0.86 + 0.02], -1) * dark; return warm ** 2.2
def hair(c):
    c = c ** (1 / 2.2); L = c @ np.array([0.30, 0.59, 0.11], np.float32); mu, sd = float(L.mean()), float(L.std()) + 1e-4
    v = np.clip(0.79 + 0.12 * (L - mu) / sd, 0.38, 0.95); return np.stack([v, v * 0.98, v * 0.94], -1) ** 2.2   # strands kept as light and dark, not washed to one tone
def mat(name, img, normal=None, rough=0.5, clip=False, sheen=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; pb = nt.nodes["Principled BSDF"]; t = nt.nodes.new("ShaderNodeTexImage"); t.image = img
    nt.links.new(t.outputs[0], pb.inputs["Base Color"]); pb.inputs["Roughness"].default_value = rough
    if sheen and "Sheen Weight" in pb.inputs: pb.inputs["Sheen Weight"].default_value = sheen
    if normal:
        ni = bpy.data.images.load(os.path.join(src, normal)); ni.colorspace_settings.name = "Non-Color"; tn = nt.nodes.new("ShaderNodeTexImage"); tn.image = ni
        nm = nt.nodes.new("ShaderNodeNormalMap"); nm.inputs[0].default_value = 1.0; nt.links.new(tn.outputs[0], nm.inputs["Color"]); nt.links.new(nm.outputs[0], pb.inputs["Normal"])
    if clip:
        nt.links.new(t.outputs[1], pb.inputs["Alpha"]); m.blend_method = "CLIP" if hasattr(m, "blend_method") else m.blend_method; m.alpha_threshold = 0.4; m.use_backface_culling = False
    return m
m_coat = mat("Horse_Coat", recolour("HorseMain2k00.png", coat), "HorseMain2k00Norm00.png", rough=0.46, sheen=0.2); horse.data.materials.append(m_coat)
m_hair = mat("Horse_Hair", recolour("Hair12Main2k.png", hair, alpha=True), None, rough=0.6, clip=True)
for n in ("Horse_Mane", "Horse_Tail"): bpy.data.objects[n].data.materials.append(m_hair)
m_eye = bpy.data.materials.new("Horse_Eye"); m_eye.use_nodes = True; e = m_eye.node_tree.nodes["Principled BSDF"]; e.inputs["Base Color"].default_value = (0.012, 0.007, 0.004, 1); e.inputs["Roughness"].default_value = 0.06
for n in ("Horse_EyeL", "Horse_EyeR"): bpy.data.objects[n].data.materials.append(m_eye)


# ---- tack and war dress, wrapped on the hide by ray casts and placed from the posed joints ----
hm_ = horse.data; bvh = BVHTree.FromPolygons([tuple(v.co) for v in hm_.vertices], [tuple(q.vertices) for q in hm_.polygons])
def skinned(name, vs, fs, mat_, uvs=None, bone=None, smooth=True):
    mm = bpy.data.meshes.new(name); mm.from_pydata([tuple(map(float, v)) for v in vs], [], fs); mm.update()
    if uvs is not None:
        ul = mm.uv_layers.new(name="UVMap")
        for l in mm.loops: ul.data[l.index].uv = uvs[l.vertex_index]
    for q in mm.polygons: q.use_smooth = smooth
    mm.materials.append(mat_); o = bpy.data.objects.new(name, mm); col.objects.link(o); o.parent = arm
    o.vertex_groups.new(name=bone).add(list(range(len(vs))), 1.0, "REPLACE"); o.modifiers.new("Armature", "ARMATURE").object = arm; return o
m_leather = H.worn(tex, "Horse_Leather", (0.10, 0.045, 0.022), seed=4, rough=0.55, uv_scale=2.0)
m_cloth = H.worn(tex, "Horse_Cloth", (0.30, 0.035, 0.03), seed=6, rough=0.8, uv_scale=4.0, contrast=0.3)
m_gold = H.worn(tex, "Horse_Gold", (0.80, 0.56, 0.20), seed=8, rough=0.32, metal=1.0, uv_scale=2.0, contrast=0.35)
def wrap1(p, centre):
    d = Vector(centre) - Vector(p); loc, nn, _, _ = bvh.ray_cast(Vector(p), d.normalized(), d.length)
    return None if loc is None else (np.array(loc, np.float32), np.array(nn, np.float32))
def strap(name, centre, u, v, axis, width, mat_, bone, lift=0.007, seg=64, arc=(0, 6.2832), rad=0.9, thick=0.006, studs=0, rows=2):
    """A band around `axis` through `centre`; u, v span the ring plane; `rows` cross-sections follow the hide across the width."""
    centre, u, v, axis = (np.array(q, np.float32) for q in (centre, u, v, axis)); vs, fs, uvs, hits = [], [], [], []
    for i in range(seg + 1):
        a = arc[0] + (arc[1] - arc[0]) * i / seg; row = []
        for k in np.linspace(-0.5, 0.5, rows):
            c0 = centre + axis * width * k; row.append(wrap1(c0 + (u * math.cos(a) + v * math.sin(a)) * rad, c0))
        hits.append(row)
    hits = [r for r in hits if all(h is not None for h in r)]; R = rows
    for i, row in enumerate(hits):
        for k, (q, n) in enumerate(row): vs.append(q + n * (lift + thick)); uvs.append((i * 0.06, k / (R - 1) * width * 2.5))
        for k in (0, R - 1): q, n = row[k]; vs.append(q + n * (lift - 0.004)); uvs.append((i * 0.06, 0.0))
    W_ = R + 2
    for i in range(len(hits) - 1):
        a0, a1 = i * W_, (i + 1) * W_
        for k in range(R - 1): fs.append((a0 + k, a0 + k + 1, a1 + k + 1, a1 + k))
        fs += [(a0 + R, a0, a1, a1 + R), (a0 + R - 1, a0 + R + 1, a1 + R + 1, a1 + R - 1)]
    o = skinned(name, vs, fs, mat_, uvs=uvs, bone=bone, smooth=rows > 2)
    if studs:
        bm = bmesh.new()
        for i in range(0, len(hits), max(1, len(hits) // studs)):
            (p0, n0), (p1, _) = hits[i][0], hits[i][-1]; c0 = (p0 + p1) / 2 + n0 * (lift + thick)
            q = bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=6, radius=width * 0.30)
            bmesh.ops.transform(bm, matrix=Matrix.Translation(c0) @ Vector(n0).to_track_quat("Z", "Y").to_matrix().to_4x4() @ Matrix.Diagonal((1, 1, 0.45, 1)), verts=q["verts"])
        mm = bpy.data.meshes.new(name + "_Studs"); bm.to_mesh(mm); bm.free()
        skinned(name + "_Studs", [v.co for v in mm.vertices], [tuple(q.vertices) for q in mm.polygons], m_gold, bone=bone)
    return o
X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)
def unit(v): v = np.array(v, np.float32); return v / np.linalg.norm(v)
# saddle cloth with gold borders over the back, held by a studded girth
strap("Tack_Capar", (0, 0.10, 1.16), X, Z, Y, 0.50, m_cloth, "b_belly", lift=0.008, thick=0.005, seg=72, arc=(0.05, 3.09), rows=12)
for i, yc in enumerate((-0.165, 0.365)): strap("Tack_CaparEdge%d" % i, (0, yc, 1.16), X, Z, Y, 0.035, m_gold, "b_belly", lift=0.010, thick=0.006, seg=72, arc=(0.05, 3.09), rows=3)
strap("Tack_Girth", (0, -0.06, 1.16), X, Z, Y, 0.07, m_leather, "b_belly", lift=0.015, studs=16, rows=3)
# breast collar from the withers down round the front of the chest
ax = unit((0, -0.50, 0.87)); vv = np.cross(ax, X)
strap("Tack_CollarCloth", (0, -0.47, 1.22), X, vv, ax, 0.13, m_cloth, "b_chest", lift=0.005, thick=0.004, rows=4)
strap("Tack_Collar", (0, -0.47, 1.22), X, vv, ax, 0.06, m_leather, "b_chest", lift=0.011, studs=18, rows=3)
# belled neck band midway up the neck
n0, n1 = B["b_neck2"]; na = unit(n1 - n0); nv = np.cross(na, X); nc = n0 + (n1 - n0) * 0.2
strap("Tack_NeckCloth", nc, X, nv, na, 0.085, m_cloth, "b_neck2", lift=0.005, thick=0.004, seg=48, rad=0.7, rows=4, arc=(3.0, 7.37))   # open at the crest and down the side the mane falls on
strap("Tack_NeckBand", nc, X, nv, na, 0.036, m_gold, "b_neck2", lift=0.010, seg=48, rad=0.7, studs=18, rows=3, arc=(3.0, 7.37))   # open at the crest and down the side the mane falls on
# bridle: noseband, browband, cheek pieces, bit rings, and a gold boss on the forehead
f0, f1 = B["b_muzzle"][0], B["b_nose"][1]; fa = unit(f1 - f0); fv = np.cross(fa, X); fl = float(np.linalg.norm(f1 - f0))
def fp(t): return f0 + fa * fl * t
fa2 = unit(fa - 0.27 * fv); fv2 = np.cross(fa2, X)                                     # the nasal line is steeper than the poll-to-lip line
strap("Tack_Noseband", fp(0.74), X, fv2, fa2, 0.024, m_leather, "b_muzzle", lift=0.004, seg=40, rad=0.4, thick=0.004, rows=3)
strap("Tack_Brow", fp(0.17), X, fv2, fa2, 0.022, m_gold, "b_muzzle", lift=0.004, seg=40, rad=0.4, thick=0.004, rows=3, arc=(0.45, 2.69))
strap("Tack_Crown", fp(0.05), X, fv2, fa2, 0.022, m_leather, "b_muzzle", lift=0.004, seg=40, rad=0.4, thick=0.004, rows=3, arc=(3.25, 6.17))   # over the poll behind the ears, not down the face through the eyes
vs, fs = [], []
for sx in (-1, 1):
    n_0 = len(vs); k = 0
    for i in range(13):
        c = fp(0.06 + 0.68 * i / 12) - fv * (0.075 - 0.045 * i / 12);   # behind the eye and down the cheek to the bit: the strap must not cross the eye
        h = wrap1(c + np.array([sx * 0.4, 0, 0], np.float32), c)
        if h is None: continue
        q, n = h; s2 = np.cross(n, fa); vs += [q + n * 0.007 - s2 * 0.010, q + n * 0.007 + s2 * 0.010]; k += 1
    for i in range(k - 1): a0 = n_0 + i * 2; fs.append((a0, a0 + 1, a0 + 3, a0 + 2))
skinned("Tack_Cheeks", vs, fs, m_leather, bone="b_muzzle", smooth=False)
bm = bmesh.new()
for sx in (-1, 1):
    c = fp(0.80) - fv * 0.045; h = wrap1(c + np.array([sx * 0.4, 0, 0], np.float32), c)
    if h: q = bmesh.ops.create_cone(bm, cap_ends=False, segments=16, radius1=0.026, radius2=0.026, depth=0.006); bmesh.ops.transform(bm, matrix=Matrix.Translation(h[0] + h[1] * 0.008) @ Matrix.Rotation(1.5708, 4, "Y"), verts=q["verts"])
for t, r in ((0.24, 0.024), (0.31, 0.014), (0.36, 0.010)):
    c = fp(t); h = wrap1(c + fv * 0.5, c)
    if h: q = bmesh.ops.create_uvsphere(bm, u_segments=14, v_segments=8, radius=r); bmesh.ops.transform(bm, matrix=Matrix.Translation(h[0] + h[1] * 0.005) @ Vector(h[1]).to_track_quat("Z", "Y").to_matrix().to_4x4() @ Matrix.Diagonal((1, 1, 0.4, 1)), verts=q["verts"])
mm = bpy.data.meshes.new("Tack_Rings"); bm.to_mesh(mm); bm.free()
skinned("Tack_Rings", [v.co for v in mm.vertices], [tuple(q.vertices) for q in mm.polygons], m_gold, bone="b_muzzle")
H.ensure_uvs()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Horse3.blend"))
if "--noexport" not in sys.argv:
    bpy.ops.object.select_all(action="DESELECT")
    for o in [arm, *arm.children_recursive]: o.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.gltf(filepath=os.path.join(web, "horse.glb"), export_format="GLB", use_selection=True, export_apply=True, export_image_format="WEBP", export_image_quality=85,
                              export_animations=False, export_skins=True, export_yup=True, export_tangents=False, export_materials="EXPORT")
    print("EXPORTED", round(os.path.getsize(os.path.join(web, "horse.glb")) / 1e6, 2), "MB")
if "--norender" not in sys.argv:
    cam = K.setup_render(res=(1400, 1000), samples=64)
    K.shoot(cam, os.path.join(out, "renders", "horse3_side.png"), (0, -0.2, 1.05), 8.5, 70, lens=70)
    K.shoot(cam, os.path.join(out, "renders", "horse3_head.png"), (0, -1.2, 1.75), 3.2, 40, lens=70)
    K.shoot(cam, os.path.join(out, "renders", "horse3_front.png"), (0, -0.6, 1.3), 7.0, 25, lens=70)

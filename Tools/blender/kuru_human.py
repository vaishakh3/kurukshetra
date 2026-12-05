"""Shared character construction for the Kurukshetra cast (Blender 4.5 + MPFB 2.0.18, CC0 base assets).

Everything is generated from this script so the .blend sources are reproducible. Materials are plain
Principled BSDF with image textures so they export to glTF and FBX unchanged.
"""
import bpy, bmesh, glob, math, os
import numpy as np
from mathutils import Vector
from bl_ext.user_default.mpfb.services.humanservice import HumanService
from bl_ext.user_default.mpfb.services.targetservice import TargetService
from bl_ext.user_default.mpfb.services.locationservice import LocationService

USER = LocationService.get_user_data()
FACE_KEYS = ["eyeBlinkLeft", "eyeBlinkRight", "jawOpen", "mouthSmileLeft", "mouthSmileRight", "mouthFrownLeft", "mouthFrownRight",
             "browInnerUp", "browDownLeft", "browDownRight", "eyeWideLeft", "eyeWideRight", "eyeSquintLeft", "eyeSquintRight",
             "mouthPucker", "mouthFunnel", "mouthClose", "mouthPressLeft", "mouthPressRight", "mouthUpperUpLeft", "mouthUpperUpRight",
             "mouthLowerDownLeft", "mouthLowerDownRight", "noseSneerLeft", "noseSneerRight", "browOuterUpLeft", "browOuterUpRight"]

def asset(kind, name, ext):
    hits = glob.glob(os.path.join(USER, kind, name, "*" + ext))
    assert hits, (kind, name)
    return hits[0]

def image_from_array(name, arr, path, colorspace="sRGB"):
    h, w = arr.shape[:2]
    if arr.shape[2] == 3: arr = np.dstack([arr, np.ones((h, w), np.float32)])
    img = bpy.data.images.new(name, w, h, alpha=True)
    img.colorspace_settings.name = colorspace
    img.pixels.foreach_set(np.ascontiguousarray(arr, np.float32).ravel())
    img.filepath_raw = path; img.file_format = "PNG"; img.save()
    return img

def principled(name, color=(0.8, 0.8, 0.8), rough=0.6, metal=0.0, image=None, normal=None, uv_scale=1.0, two_sided=True):
    m = bpy.data.materials.new(name); m.use_nodes = True
    m.use_backface_culling = not two_sided
    nt = m.node_tree; bsdf = nt.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (*color, 1); bsdf.inputs["Roughness"].default_value = rough; bsdf.inputs["Metallic"].default_value = metal
    def tex(img):
        t = nt.nodes.new("ShaderNodeTexImage"); t.image = img
        if uv_scale != 1.0:
            uv = nt.nodes.new("ShaderNodeTexCoord"); mp = nt.nodes.new("ShaderNodeMapping")
            mp.inputs["Scale"].default_value = (uv_scale, uv_scale, 1)
            nt.links.new(uv.outputs["UV"], mp.inputs["Vector"]); nt.links.new(mp.outputs["Vector"], t.inputs["Vector"])
        return t
    if image: nt.links.new(tex(image).outputs["Color"], bsdf.inputs["Base Color"])
    if normal:
        n = nt.nodes.new("ShaderNodeNormalMap"); nt.links.new(tex(normal).outputs["Color"], n.inputs["Color"])
        nt.links.new(n.outputs["Normal"], bsdf.inputs["Normal"])
    return m

_rng = np.random.default_rng(7)
def scales_tex(n=512, rows=8, metal=(0.30, 0.19, 0.085)):
    """Overlapping scale armour: each scale is a rounded tongue pointing down, its lifted tip shading the row below."""
    y, x = np.mgrid[0:n, 0:n] / n
    best_h = np.zeros((n, n)); best_c = np.zeros((n, n, 3)) + np.array([0.02, 0.018, 0.02])
    for layer in (1, 0):            # the row above overlaps into this one
        r = y * rows + layer; row = np.floor(r); f = r - row          # f: 0 at the scale tip (low v) to 1 at its top
        fx = (x * rows + 0.5 * (row % 2)) % 1.0
        cell = np.floor(x * rows + 0.5 * (row % 2)).astype(int) % rows
        f2 = (f + layer) / 2.0                                        # a scale spans two rows
        rad = np.sqrt((fx - 0.5) ** 2 + np.maximum(0.0, 0.25 - f2) ** 2 * 4.0)
        inside = rad < 0.47
        hgt = (1.0 - f2) * 0.8 + 0.2 * (1 - (np.abs(fx - 0.5) * 2) ** 2)
        wear = _rng.random((rows * 2, rows))[row.astype(int) % (rows * 2), cell]
        ridge = np.exp(-((fx - 0.5) * 9) ** 2) * 0.25
        col = np.array(metal)[None, None] * (0.45 + 0.75 * hgt + ridge)[..., None] * (0.75 + 0.5 * wear[..., None])
        rim = np.clip((rad - 0.40) * 14, 0, 1)[..., None]
        col = col * (1 - 0.7 * rim)
        take = inside & (hgt > best_h)
        best_h = np.where(take, hgt, best_h); best_c = np.where(take[..., None], col, best_c)
    return np.clip(best_c, 0, 1) ** (1 / 2.2), best_h

def cloth_tex(n=512, colour=(0.62, 0.52, 0.36), border=None, band=0.07, trim=(0.55, 0.36, 0.10), motif=False):
    y, x = np.mgrid[0:n, 0:n] / n
    weave = 0.93 + 0.04 * np.sin(x * n * 1.6) * np.sin(y * n * 1.6) + 0.05 * _rng.random((n, n))
    fold = 0.96 + 0.04 * np.sin(x * 2 * math.pi * 2 + np.sin(y * 2 * math.pi) * 1.2) * np.sin(y * 2 * math.pi * 2 + 1.0)  # dye variation only; folds are geometry
    col = np.array(colour)[None, None] * (weave * fold)[..., None]
    if border is not None:
        m = (y < band)[..., None]; stripe = (((y > band * 0.30) & (y < band * 0.42)) | ((y > band * 0.80) & (y < band * 0.90)))[..., None]
        col = np.where(m, np.array(border)[None, None] * weave[..., None], col)
        col = np.where(stripe, np.array(trim)[None, None] * weave[..., None], col)
        if motif:
            d = np.abs(((x * 24) % 1.0) - 0.5) + np.abs((y - band * 0.61) / band * 2.6)
            col = np.where((d < 0.42)[..., None] & m, np.array(trim)[None, None] * weave[..., None], col)
    return np.clip(col, 0, 1) ** (1 / 2.2), weave

def height_to_normal(hmap, strength=2.0):
    dx = (np.roll(hmap, -1, 1) - np.roll(hmap, 1, 1)) * strength
    dy = (np.roll(hmap, -1, 0) - np.roll(hmap, 1, 0)) * strength
    n = np.dstack([-dx, -dy, np.ones_like(hmap)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
    return n * 0.5 + 0.5

def build_human(name, macro, targets, skin, tint, tex_dir, hair, hair_tint=(0.08, 0.06, 0.05), eyes="brown", face_keys=True, max_tex=None):
    """Returns (basemesh, rig). `tint` multiplies the CC0 skin diffuse in linear space."""
    os.makedirs(tex_dir, exist_ok=True)
    m = TargetService.get_default_macro_info_dict(); m.update({k: v for k, v in macro.items() if k != "race"}); m["race"] = macro["race"]
    base = HumanService.create_human(macro_detail_dict=m, scale=0.1)
    base.name = name
    for t, w in targets.items():
        # 'fu:<unit>' bakes a face unit into the resting face (a held half smile, lowered lids)
        TargetService.load_target(base, os.path.join(USER, "targets", "faceunits", t[3:] + ".target") if t.startswith("fu:") else TargetService.target_full_path(t), weight=w, name=t.replace(":", "_"))
    HumanService.set_character_skin(asset("skins", skin, ".mhmat"), base, skin_type="GAMEENGINE")
    parts = {}
    for kind, nm, typ in [("eyes", "high-poly", "Eyes"), ("eyebrows", "eyebrow001", "Eyebrows"), ("eyelashes", "eyelashes01", "Eyelashes"),
                          ("teeth", "teeth_base", "Teeth"), ("tongue", "tongue01", "Tongue"), ("hair", hair, "Hair")]:
        before = set(bpy.data.objects)
        HumanService.add_mhclo_asset(asset(kind, nm, ".mhclo"), base, asset_type=typ, subdiv_levels=0)
        parts[typ] = (set(bpy.data.objects) - before).pop()
    rig = HumanService.add_builtin_rig(base, "game_engine")
    rig.name = name + "_Rig"
    TargetService.bake_targets(base)
    # Expression shape keys (ARKit-style face units, CC0) for speech and performance.
    for key in (FACE_KEYS if face_keys else FACE_KEYS[:3]):
        p = os.path.join(USER, "targets", "faceunits", key + ".target")
        TargetService.load_target(base, p, weight=0.0, name=key)
    # Flatten every material to an exportable Principled setup with a tinted copy of the texture.
    for obj, tnt in [(base, tint), (parts["Hair"], hair_tint), (parts["Eyebrows"], hair_tint), (parts["Eyelashes"], (0.03, 0.03, 0.03))]:
        for slot in obj.material_slots:
            mat = slot.material
            texs = [n for n in mat.node_tree.nodes if n.type == "TEX_IMAGE" and n.image]
            if not texs: continue
            src = texs[0].image
            w, h = src.size
            px = np.empty(w * h * 4, np.float32); src.pixels.foreach_get(px); px = px.reshape(h, w, 4)
            lin = np.where(px[..., :3] <= 0.04045, px[..., :3] / 12.92, ((px[..., :3] + 0.055) / 1.055) ** 2.4)
            if obj is base:
                lum = lin.mean(axis=2, keepdims=True)
                ref = float(np.median(lum[lum > 0.02]))
                lin = (lin * 0.35 + lum * 0.65) / ref * np.array(tnt, np.float32)
            else:
                lum = lin.mean(axis=2, keepdims=True); vis = lum[px[..., 3:4] > 0.2]; ref = float(np.median(vis)) if vis.size else 0.18   # normalise so the tint is the hair's colour, whatever the source texture
                lin = lum / max(ref, 1e-3) * np.array(tnt, np.float32) * 0.7
            lin = np.clip(lin, 0, 1)
            px[..., :3] = np.where(lin <= 0.0031308, lin * 12.92, 1.055 * lin ** (1 / 2.4) - 0.055)
            key = (src.name, tuple(tnt))
            img = bpy.data.images.new(f"{name}_{obj.name.split('.')[-1]}_{slot.name.split('.')[-1]}", w, h, alpha=True)
            img.pixels.foreach_set(px.ravel())
            if max_tex and w > max_tex: img.scale(max_tex, max_tex)
            img.filepath_raw = os.path.join(tex_dir, img.name + ".png"); img.file_format = "PNG"; img.save()
            texs[0].image = img
    return base, rig, parts

def trim(obj, keep):
    """Deletes vertices of a fitted asset (hair cards etc.) where keep(co) is false."""
    bm = bmesh.new(); bm.from_mesh(obj.data)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not keep(v.co)], context="VERTS")
    bm.to_mesh(obj.data); bm.free()

def body_arrays(base):
    """Rest-pose positions, normals and per-bone weights of the body (shape keys at zero)."""
    me = base.data
    co = np.array([v.co[:] for v in me.vertices], np.float32)
    no = np.array([v.normal[:] for v in me.vertices], np.float32)
    return co, no

def weight_of(base, v, group):
    g = base.vertex_groups.get(group)
    if not g: return 0.0
    for e in base.data.vertices[v].groups:
        if e.group == g.index: return e.weight
    return 0.0

def shell(base, rig, name, pre, field, offset, material, uv=None, thickness=0.0, subdiv=0):
    """Garment cut from the body surface. pre(co, weights) is a generous vertex prefilter; field(co) is a
    signed scalar whose zero level is the garment edge (positive = keep), so hems are clean lines, not
    jagged face boundaries. The result is pushed out along normals and skinned from the nearest body vertex."""
    from mathutils.kdtree import KDTree
    me = base.data
    gnames = {g.index: g.name for g in base.vertex_groups}
    wts = [{gnames[e.group]: e.weight for e in v.groups} for v in me.vertices]
    ok = [bool(pre(v.co, wts[v.index])) for v in me.vertices]
    bm = bmesh.new(); remap = {}
    for p in me.polygons:
        if all(ok[i] for i in p.vertices):
            for i in p.vertices:
                if i not in remap: remap[i] = bm.verts.new(me.vertices[i].co)
            try: bm.faces.new([remap[i] for i in p.vertices])
            except ValueError: pass
    if subdiv:   # a narrow trim cut from body-sized faces comes out lumpy; cut it from a finer surface, near its own edge only
        near_e = [e for e in bm.edges if min(abs(field(e.verts[0].co)), abs(field(e.verts[1].co))) < 0.05 or (field(e.verts[0].co) > 0) != (field(e.verts[1].co) > 0)]
        bmesh.ops.subdivide_edges(bm, edges=near_e, cuts=subdiv, use_grid_fill=True, smooth=1.0)
    new_verts = []
    for e in list(bm.edges):
        fa, fb = field(e.verts[0].co), field(e.verts[1].co)
        if (fa > 0) != (fb > 0):
            _, nv = bmesh.utils.edge_split(e, e.verts[0], fa / (fa - fb)); new_verts.append(nv)
    if new_verts: bmesh.ops.connect_verts(bm, verts=new_verts)
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if field(f.calc_center_median()) < 0], context="FACES")
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
    bm.normal_update()
    kd = KDTree(len(me.vertices))
    for v in me.vertices:
        if ok[v.index]: kd.insert(v.co, v.index)
    kd.balance()
    near = []
    for v in bm.verts:
        near.append(kd.find(v.co)[1])
        v.co = v.co + v.normal * (offset(v.co) if callable(offset) else offset)
    new = bpy.data.meshes.new(name); bm.to_mesh(new); bm.free()
    ob = bpy.data.objects.new(name, new); bpy.context.scene.collection.objects.link(ob)
    for dst, src in enumerate(near):
        for g, w in wts[src].items():
            if g in rig.data.bones:
                (ob.vertex_groups.get(g) or ob.vertex_groups.new(name=g)).add([dst], w, "REPLACE")
    finish_garment(ob, rig, material, uv)
    if thickness:
        sm = ob.modifiers.new("Solid", "SOLIDIFY"); sm.thickness = thickness; sm.offset = 1
        ob.modifiers.move(len(ob.modifiers) - 1, 0)
    return ob

def is_skin(w): return "body" in w and "HelperGeometry" not in w and "JointCubes" not in w

def along(bone):
    """Returns t(co): 0 at the bone head, 1 at the tail; and r(co): distance from the bone axis."""
    h, d = bone.head_local.copy(), bone.tail_local - bone.head_local
    return (lambda co: (co - h).dot(d) / d.length_squared), (lambda co: ((co - h) - d * ((co - h).dot(d) / d.length_squared)).length)

def finish_garment(ob, rig, material, uv=None):
    me = ob.data
    layer = me.uv_layers.new(name="UVMap")
    fn = uv or (lambda c: ((math.atan2(c.x, -c.y) / (2 * math.pi) + 0.5) * 4.0, c.z * 4.0))
    for loop in me.loops:
        layer.data[loop.index].uv = fn(me.vertices[loop.vertex_index].co)
    me.materials.append(material)
    for p in me.polygons: p.use_smooth = True
    ob.parent = rig
    mod = ob.modifiers.new("Armature", "ARMATURE"); mod.object = rig

def loft(rig, name, rings, material, segments=40, weights=None, close_top=False):
    """Draped cloth as stacked rings. rings: list of (centre Vector, rx, ry, pleat_amp, pleat_freq).
    weights(ring_index, angle, co) -> {bone: w}."""
    # resample: cloth needs more spans than the control rings give, and folds that are irregular, sharp in the valleys and drifting down the drape
    import zlib; sd = (zlib.crc32(name.encode()) % 997) * 0.731; n0 = len(rings); UP = 3 if n0 > 2 else 1
    def ring_at(f):
        i = min(n0 - 2, int(f)); t = f - i; A, B = rings[i], rings[i + 1]
        return (A[0].lerp(B[0], t), A[1] + (B[1] - A[1]) * t, A[2] + (B[2] - A[2]) * t, A[3] + (B[3] - A[3]) * t, A[4])
    fr = [i / UP for i in range((n0 - 1) * UP + 1)]; rings = [ring_at(f) for f in fr]; segments *= 2
    w0 = weights; weights = lambda ri, a, co: w0(fr[ri], a, co)
    verts, faces = [], []
    for ri, (c, rx, ry, amp, freq) in enumerate(rings):
        t = fr[ri] / max(1, n0 - 1)
        for s in range(segments):
            a = 2 * math.pi * s / segments
            ph = a * freq * 0.5 + 0.55 * math.sin(a * 2 + sd) + 0.35 * math.sin(a * 5 + sd * 1.7) + 0.9 * t * math.sin(a * 1.0 + sd * 0.3)
            fold = 1.0 - 2.0 * abs(math.sin(ph)) ** 0.75
            fold *= 0.55 + 0.45 * math.sin(a * 3 + sd * 2.1 + t * 1.5)
            fine = 0.35 * math.sin(a * freq * 1.9 + 9.0 * t + sd) * math.sin(a * 2.0 + 14.0 * t)
            k = 1.0 + amp * 2.4 * (fold + 0.7 + 0.35 * fine)
            sag = amp * 0.25 * rx * math.sin(a * 4 + sd) * math.sin(t * 19.0 + a * 2.0)
            verts.append((c.x + math.sin(a) * rx * k, c.y - math.cos(a) * ry * k, c.z + sag))
    for ri in range(len(rings) - 1):
        for s in range(segments):
            a, b = ri * segments + s, ri * segments + (s + 1) % segments
            faces.append((a, b, b + segments, a + segments))
    if rings[0][0].z > rings[-1][0].z: faces = [f[::-1] for f in faces]   # rings run downward: wind the quads so the normals face out, or the cloth lights and shadows from the inside
    me = bpy.data.meshes.new(name); me.from_pydata(verts, [], faces); me.update()
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
    for i, v in enumerate(verts):
        ri, s = divmod(i, segments)
        ws = weights(ri, 2 * math.pi * s / segments, Vector(v))
        tot = sum(ws.values()) or 1.0
        for g, w in ws.items():
            if w > 0: (ob.vertex_groups.get(g) or ob.vertex_groups.new(name=g)).add([i], w / tot, "REPLACE")
    finish_garment(ob, rig, material, uv=None)
    # UVs by ring/segment so woven borders run along the hem.
    layer = me.uv_layers["UVMap"]
    for p in me.polygons:
        for li in p.loop_indices:
            vi = me.loops[li].vertex_index; ri, s = divmod(vi, segments)
            u = s / segments
            if s == 0 and any(me.loops[l].vertex_index % segments > segments // 2 for l in p.loop_indices): u = 1.0
            layer.data[li].uv = (u * 6.0, 1.0 - ri / (len(rings) - 1))
    return ob

def prop(rig, bone, name, mesh_fn, material):
    """Rigid prop parented to a bone. mesh_fn(bm) fills a bmesh in armature space."""
    bm = bmesh.new(); mesh_fn(bm)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for p in me.polygons: p.use_smooth = True
    me.materials.append(material)
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
    ob.parent = rig
    ob.vertex_groups.new(name=bone).add(list(range(len(me.vertices))), 1.0, "REPLACE")
    mod = ob.modifiers.new("Armature", "ARMATURE"); mod.object = rig
    return ob

def strip_helpers(base, hidden=None):
    """Removes MakeHuman helper geometry (and optionally skin hidden under armour) so exports are clean."""
    gi = {g.name: g.index for g in base.vertex_groups}
    bad = {gi[n] for n in ("HelperGeometry", "JointCubes") if n in gi}
    kill = {v.index for v in base.data.vertices if any(e.group in bad for e in v.groups) or (hidden and hidden(v.co))}
    for m in [m for m in base.modifiers if m.type == "MASK"]: base.modifiers.remove(m)
    bm = bmesh.new(); bm.from_mesh(base.data); bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.verts[i] for i in kill], context="VERTS")
    bm.to_mesh(base.data); bm.free()

def export_glb(path, rig, extra=()):
    bpy.ops.object.select_all(action="DESELECT")
    for o in [rig, *rig.children_recursive, *extra]: o.hide_set(False); o.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.export_scene.gltf(filepath=path, export_format="GLB", use_selection=True, export_apply=True, export_image_format="WEBP",
                              export_image_quality=85, export_animations=False, export_morph=True, export_skins=True, export_yup=True,
                              export_tangents=False, export_materials="EXPORT")
    print("EXPORTED", path, round(os.path.getsize(path) / 1e6, 2), "MB")

def setup_render(samples=128, res=(1000, 1250)):
    scn = bpy.context.scene
    scn.render.engine = "CYCLES"; scn.cycles.device = "GPU"; scn.cycles.samples = samples; scn.cycles.use_denoising = True
    prefs = bpy.context.preferences.addons["cycles"].preferences
    prefs.compute_device_type = "OPTIX"; prefs.get_devices()
    for d in prefs.devices: d.use = d.type == "OPTIX"
    scn.render.resolution_x, scn.render.resolution_y = res
    scn.view_settings.view_transform = "AgX"
    world = bpy.data.worlds.new("Studio"); scn.world = world; world.use_nodes = True
    bg = world.node_tree.nodes["Background"]; bg.inputs[0].default_value = (0.62, 0.52, 0.44, 1); bg.inputs[1].default_value = 0.55
    for nm, energy, rot, col in [("Key", 4.5, (58, 0, -38), (1.0, 0.93, 0.82)), ("Rim", 2.0, (65, 0, 150), (0.75, 0.85, 1.0))]:
        l = bpy.data.objects.new(nm, bpy.data.lights.new(nm, "SUN")); scn.collection.objects.link(l)
        l.data.energy = energy; l.data.angle = 0.15; l.data.color = col; l.rotation_euler = [math.radians(a) for a in rot]
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); scn.collection.objects.link(cam); scn.camera = cam
    return cam

def shoot(cam, path, target, dist, yaw_deg, lens=85):
    cam.data.lens = lens
    a = math.radians(yaw_deg)
    cam.location = (target[0] + math.sin(a) * dist, target[1] - math.cos(a) * dist, target[2])
    cam.rotation_euler = (math.radians(90), 0, a)
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)

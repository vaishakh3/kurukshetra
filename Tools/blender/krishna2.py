"""Krishna, second generation. Run: blender -b --python Tools/blender/krishna2.py -- <out_dir> [--norender]"""
import bpy, bmesh, sys, os, math, glob
import numpy as np
from mathutils import Vector, Matrix
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H, faces, krishna_adorn

out = os.path.abspath(sys.argv[sys.argv.index("--") + 1]); tex = os.path.join(out, "textures2"); os.makedirs(tex, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
F = faces.KRISHNA    # the face (proportions, complexion, brows, kohl, tilak) lives in faces.py
base, rig, parts = K.build_human("Krishna", macro=F["macro"], targets=F["targets"], skin=F["skin"], tint=F["tone"], tex_dir=tex, hair="long01", hair_tint=(0.013, 0.011, 0.012))
parts["Hair"].name = "Krishna_LongHair"; H.trim_lower_lashes(base, parts["Eyelashes"])
hd = H.Head(base, rig)
# the sculpt over the generated head: an oval face that tapers to a soft, defined chin; a slender straight nose with a fine tip; high cheekbones over lean lower cheeks; a full cupid's bow
nz, ny, cz = float(hd.nose_z), float(hd.nose_y), float(hd.chin_z); mz = nz - 0.030
H.sculpt([o for o in bpy.data.objects if o.type == "MESH"], base, F["sculpt"](nz, ny, cz, mz, (lambda ev: (float(np.abs(ev[:, 0]).mean()), float(ev[:, 1].min()), float(ev[:, 2].mean())))(np.array([(parts["Eyes"].matrix_world @ v.co)[:] for v in parts["Eyes"].data.vertices], np.float32))))
hd = H.Head(base, rig)
src = glob.glob(os.path.join(K.USER, "skins", F["skin"], "*.png"))[0]; UP = 2; H.eye_grade(parts["Eyes"], tex, "Krishna", **F["eyes"])
d, nm, r = H.grade_skin(base, hd, src, tex, "Krishna", target=F["tone"], stubble=F["stubble"], lip_tint=F["lip_tint"], up=UP, chroma=F["chroma"], micro=F.get("micro", 0.6), even=F.get("even", 0.0), life=F.get("life", 0.0), pores=F.get("pores", 0.0),
                        paint=H.face_marks(base, hd, parts, H.load_rgb(src).shape[0] * UP, **F["marks"]))
H.skin_material(base, d, nm, r)
# hair: parted and swept back over the crown, then falling in loose curls to the shoulders
hm = H.hair_material("Krishna_Hair", H.hair_texture(os.path.join(tex, "Krishna_Hair.png"), "Krishna_Hair", col=(0.012, 0.010, 0.012)))
hb = H.HairBuilder(base, hd); rr = H.rng.random
crown_pt = hd.c + np.array([0, hd.ry * 0.75, hd.rz * 0.85], np.float32)
hb.group(0.010, cols=(0, 1), taper=0.25)
for root, nrm in hb.roots(1500, lambda p: hd.scalp(p) > 0.12): hb.swept(root, nrm, crown_pt)
hb.group(0.0075, cols=(0, 1, 2), taper=0.4)   # broad cards: at the width of a strand the locks read as strings from the driver's seat
# slender locks down each side (five a side: gathered into one, the side hair hung as a single black blade over the cheek); strands in a lock share one wave so it reads as a single curl
locks = {}
for root, nrm in hb.roots(9000, lambda p: (hd.scalp(p) > 0.1) & (hd.polar(p)[0] > 1.2) & (hd.polar(p)[0] < 1.72) & (hd.polar(p)[1] < 0.55)):
    k = int(hd.polar(root)[0] * 17) + (40 if root[0] > hd.c[0] else 0); locks.setdefault(k, []).append(hb.falling(root, nrm, (0.130 + (k % 4) * 0.012 + rr() ** 2 * 0.012) * (0.52 + 0.48 * (lambda u: u * u * (3 - 2 * u))(min(1.0, max(0.0, (root[1] - (hd.c[1] - 0.015)) / 0.04)))), curl=0.0075, freq=34, out=0.007, back=0.006, ph=k * 2.4 + (rr() - 0.5) * 0.25))
# each lock gathers toward its own middle as it falls and ends in a point, as a damp curl does, instead of hanging as a flat curtain
for ss in locks.values():
    at = lambda st, t: st[min(len(st) - 1, int(t * (len(st) - 1) + 0.5))][0]
    mid = [np.mean([at(st, j / 15) for st in ss], axis=0) for j in range(16)]
    for st in ss:
        for i, (pt, _) in enumerate(st):
            t = i / max(1, len(st) - 1); pt += (mid[int(t * 15 + 0.5)] - pt) * (0.08 + 0.34 * t ** 1.6)
# then the gathered lock winds as it falls: a soft open curl that widens toward its end, each lock with its own hand and start
for k, ss in locks.items():
    at = lambda st, t: st[min(len(st) - 1, int(t * (len(st) - 1) + 0.5))][0]
    mid = [np.mean([at(st, j / 15) for st in ss], axis=0) for j in range(16)]; hand = 1 if k % 2 else -1
    for st in ss:
        for i, (pt, _) in enumerate(st):
            t = i / max(1, len(st) - 1); m = mid[int(t * 15 + 0.5)]; te = max(0.0, t - 0.22) / 0.78
            a = hand * te * 1.0 * 6.283 + k * 1.7; R = 0.0065 * te ** 0.8 * (1 - 0.6 * te ** 3)   # the strands keep their places in the lock: twisted on itself it read as a rope
            pt[0] += math.cos(a) * R; pt[1] += math.sin(a) * R
# the locks lie along the cheek and jaw: flaring away from the head they read as black shards beside the face
for ss in locks.values():
    for st in ss:
        for i, (pt, _) in enumerate(st):
            t = i / max(1, len(st) - 1); dx = pt[0] - hd.c[0]; lim = hd.rx * (1.0 - 0.10 * t) + 0.006
            if abs(dx) > lim: pt[0] = hd.c[0] + math.copysign(lim + (abs(dx) - lim) * 0.25, dx)
H.facial_hair(hb, base, hd, parts, moustache=0.0, brows=F["brow_hair"], brow_arch=F["marks"]["brow_arch"], brow_fine=True)
_g0 = hb.groups[-1][0]; hb.strands[_g0:] = hb.strands[_g0:][::5]   # the side locks are carried by the ringlets; a few loose strands stay beside them
hair = hb.cards("Krishna_HairCards", hm, width=0.010, rig=rig)

old = open(os.path.join(os.path.dirname(__file__), "krishna.py")).read(); code = old[old.index("c, _ = K.cloth_tex"):old.index("K.strip_helpers(base)")]
a, b = code.index("def crown(bm):"), code.index("def feather_tex")
code = code[:a] + code[b:]; code = code.replace("b0 = Vector((0.012, -0.128, hz + 0.150))", "b0 = Vector((0.012, -0.118, hz + 0.112))").replace("* 0.20; rt =", "* 0.135; rt =").replace("* 0.052", "* 0.036").replace("np.array([0.10, 0.30, 0.10])", "np.array([0.05, 0.14, 0.06])"); code = "\n".join(l for l in code.split("\n") if not l.startswith(('K.trim(parts["Hair"]', 'K.prop(rig, "head", "Krishna_PeacockFeather"', 'K.prop(rig, "head", "Krishna_Tilak"', 'K.prop(rig, "spine_03", "Krishna_Necklace"', 'K.prop(rig, "spine_03", "Krishna_Pendant"')))
exec(code)
m_ruby = H.pbr("Krishna_Stone", color=(0.45, 0.012, 0.03), rough=0.12); m_em = H.pbr("Krishna_Emerald", color=(0.012, 0.22, 0.07), rough=0.12)
krishna_adorn.adorn(base, rig, hb, hd, tex, m_gold, m_ruby, m_em, m_feather)
# the long hair belongs to the head down to the nape and to the back below it, so it lies on the shoulders when the head turns or bows
# ringlets: round coils of hair wound down each lock. The flat cards alone could only wave; a curl needs a strand with thickness that turns on itself
def _ringlets():
    vs, fs, uv = [], [], []
    for k, ss in locks.items():
        at = lambda st, t: st[min(len(st) - 1, int(t * (len(st) - 1) + 0.5))][0]
        mid = np.array([np.mean([at(st, j / 15) for st in ss], axis=0) for j in range(16)], np.float32); hand = 1 if k % 2 else -1; L = float(np.linalg.norm(mid[-1] - mid[0]))
        for s_ in range(2):                                                           # two thick strands in an open corkscrew: a finger-thick ringlet (thin tight ones read as black wire)
            N = 96; b0 = len(vs)
            for i in range(N):
                t = i / (N - 1); u = 0.12 + 0.88 * t; x = u * 15; j = min(14, int(x)); c = mid[j] * (1 - (x - j)) + mid[j + 1] * (x - j)
                turns = 1.4 + L * 6.5; a = hand * (t ** 1.1) * turns * 6.283 + k * 1.7 + s_ * 3.1416; r = 0.0068 * (1 - 0.75 * t ** 4) * min(1.0, 0.3 + t * 6); R = r * 1.2
                p = c + np.array([math.cos(a) * R, math.sin(a) * R, 0], np.float32)
                for q in range(7): b_ = q / 7 * 6.283; vs.append((float(p[0] + math.cos(a) * math.cos(b_) * r), float(p[1] + math.sin(a) * math.cos(b_) * r), float(p[2] + math.sin(b_) * r))); uv.append((0.3 + 0.4 * q / 7, t))
            fs += [(b0 + i * 7 + q, b0 + i * 7 + (q + 1) % 7, b0 + (i + 1) * 7 + (q + 1) % 7, b0 + (i + 1) * 7 + q) for i in range(N - 1) for q in range(7)]
    me = bpy.data.meshes.new("Krishna_Ringlets"); me.from_pydata(vs, [], fs); ul = me.uv_layers.new(name="UVMap")
    for l in me.loops: ul.data[l.index].uv = uv[l.vertex_index]
    for p in me.polygons: p.use_smooth = True
    me.materials.append(bpy.data.objects["Krishna_LongHair"].data.materials[0]); ob = bpy.data.objects.new("Krishna_Ringlets", me); bpy.context.scene.collection.objects.link(ob)
    ob.parent = rig; ob.vertex_groups.new(name="head").add(list(range(len(vs))), 1.0, "REPLACE"); ob.modifiers.new("Armature", "ARMATURE").object = rig; print("KRISHNA ringlets", len(locks), "locks", len(fs), "quads")
_ringlets()
lh = bpy.data.objects["Krishna_LongHair"]; zn_ = rig.data.bones["neck_01"].head_local.z; gh = lh.vertex_groups.new(name="head"); gs = lh.vertex_groups.new(name="spine_03")
# and it is drawn in below the nape to fall between the shoulder blades, not spread over both shoulders like a cape
iw_ = lh.matrix_world.inverted(); cx_ = float(hd.c[0]); zl_ = min((lh.matrix_world @ v.co).z for v in lh.data.vertices)
for v in lh.data.vertices:
    q = lh.matrix_world @ v.co; t = min(1.0, max(0.0, (zn_ + 0.02 - q.z) / 0.20)); t = t * t * (3 - 2 * t); u = min(1.0, max(0.0, (zl_ + 0.16 - q.z) / 0.16)); q.x = cx_ + (q.x - cx_) * (1 - 0.36 * t) * (1 - 0.55 * u * u); q.z += 0.05 * u * u * min(1.0, abs(q.x - cx_) / 0.05); v.co = iw_ @ q   # the ends gather to a soft point rather than a straight cut
# below the eye line the side hair is tucked behind the ear and lies close to the neck, so the face is framed by its curls and not by two flat black wings
ez_ = float(hd.nose_z) + 0.030; ey_ = float(hd.c[1]) + 0.022; rx_ = float(hd.rx)
# the side wings of the long hair, forward of the ear and below the eye, are cut away: pressed flat they ended in hard black shards over the cheek and hid the ear and its ring
import bmesh as _bm
_b = _bm.new(); _b.from_mesh(lh.data); _mw = lh.matrix_world
_cut = [f_ for f_ in _b.faces if any((lambda c: c.y < ey_ + 0.012 and c.z < ez_ + 0.012 + 0.03 * min(1.0, max(0.0, (ey_ - c.y) / 0.03)) and c.z > zn_ - 0.06)(_mw @ v_.co) for v_ in f_.verts)]
print("KRISHNA side-hair faces cut", len(_cut), "of", len(_b.faces)); _bm.ops.delete(_b, geom=_cut, context="FACES"); _b.to_mesh(lh.data); _b.free()
for v in lh.data.vertices:
    q = lh.matrix_world @ v.co; f_ = min(1.0, max(0.0, (ez_ - q.z) / 0.07)); f_ = f_ * f_ * (3 - 2 * f_)
    if q.y < ey_: q.y = ey_ - (ey_ - q.y) * (1 - 0.85 * f_)
    g_ = min(1.0, max(0.0, (ez_ + 0.05 - q.z) / 0.06)); g_ = g_ * g_ * (3 - 2 * g_)    # the width is drawn in from the temple down
    # below the ear the hair closes in to the neck and opens again onto the shoulders: held at the width of the head it stood off the neck as a flat panel behind the ear
    n_ = min(1.0, max(0.0, (ez_ - 0.025 - q.z) / 0.07)) * min(1.0, max(0.0, (q.z - (zn_ - 0.07)) / 0.06)); n_ = n_ * n_ * (3 - 2 * n_)
    dx_ = q.x - cx_; lim_ = rx_ + 0.004 - (rx_ - 0.060) * n_
    if abs(dx_) > lim_: q.x = cx_ + math.copysign(lim_ + (abs(dx_) - lim_) * (1 - max(0.75 * g_, 0.9 * n_)), dx_)
    v.co = iw_ @ q
# the long hair is modelled into locks: a finer surface, gathered into soft ridges that wave gently and more toward the ends (it lay as one flat faceted sheet)
_b = _bm.new(); _b.from_mesh(lh.data); _bm.ops.subdivide_edges(_b, edges=_b.edges[:], cuts=1, smooth=0.6, use_grid_fill=True); _b.normal_update()
# the cut edge of the side hair is eased into a clean line: it followed the faces it was cut along and showed as a saw-tooth behind the ear
for _ in range(10):
    _np = {}
    for v_ in _b.verts:
        if not v_.is_boundary: continue
        nb_ = [e_.other_vert(v_) for e_ in v_.link_edges if e_.is_boundary]
        if len(nb_) == 2: _np[v_] = v_.co * 0.5 + (nb_[0].co + nb_[1].co) * 0.25
    for v_, c_ in _np.items(): v_.co = c_
_b.normal_update()
for v_ in _b.verts:
    q = lh.matrix_world @ v_.co; d_ = min(1.0, max(0.0, (ez_ - q.z) / 0.30)); nrm_ = (lh.matrix_world.to_3x3() @ v_.normal).normalized()
    wv_ = math.sin(q.z * 21 + math.sin((q.x - cx_) * 37) * 1.3)                      # each lock sways on its own phase
    q.x += 0.007 * d_ * wv_
    rg_ = math.sin((q.x - cx_) * 150 + 1.1 * wv_ * d_)                              # ridges about four centimetres apart
    q += nrm_ * (0.0045 * (0.35 + 0.65 * d_) * rg_)
    v_.co = iw_ @ q
_b.to_mesh(lh.data); _b.free()
for p_ in lh.data.polygons: p_.use_smooth = True
for v in lh.data.vertices:
    w = min(1.0, max(0.0, ((lh.matrix_world @ v.co).z - (zn_ - 0.05)) / 0.11)); w = w * w * (3 - 2 * w); gh.add([v.index], w, "REPLACE"); gs.add([v.index], 1 - w, "REPLACE")
lh.parent = rig; lh.modifiers.new("Armature", "ARMATURE").object = rig
# the back fall as separate locks: rounded, gently waving ropes of hair laid over the sheet, which alone reads as one flat black panel
def _backlocks():
    W = np.array([tuple(lh.matrix_world @ v.co) for v in lh.data.vertices], np.float32); cy = float(hd.c[1]); B = W[W[:, 1] > cy]
    z1 = float(hd.c[2]) + 0.005; z0 = float(B[:, 2].min()) + 0.015; vs, fs, uv = [], [], []; NL, N, Q = 15, 40, 8
    for i in range(NL):
        f = (i - (NL - 1) / 2) / ((NL - 1) / 2); b0 = len(vs); yp = None; ph = i * 2.1; amp = 0.004 + 0.003 * ((i * 7) % 5) / 4
        for j in range(N):
            t = j / (N - 1); z = z1 + (z0 - z1) * t + 0.012 * (1 - abs(f)) * -t; sl = B[np.abs(B[:, 2] - z) < 0.02]
            if len(sl) == 0: sl = B[np.abs(B[:, 2] - z) < 0.05]
            hw = float(np.abs(sl[:, 0] - cx_).max()) if len(sl) else 0.05; x = cx_ + f * 0.9 * hw + amp * math.sin(z * 34 + ph) * min(1.0, t * 4)
            nb = sl[np.abs(sl[:, 0] - x) < 0.018] if len(sl) else sl; y = float(nb[:, 1].max()) if len(nb) else (yp if yp is not None else cy + 0.08); yp = y = y if yp is None else yp * 0.5 + y * 0.5
            r = (0.0125 - 0.003 * abs(f)) * (1 - 0.7 * t ** 3) * min(1.0, 0.35 + t * 5)
            for q in range(Q): b_ = q / Q * 6.283; vs.append((x + math.cos(b_) * r, y + 0.001 + math.sin(b_) * r * 0.55, z)); uv.append((0.3 + 0.4 * q / Q, t))
        fs += [(b0 + j * Q + q, b0 + j * Q + (q + 1) % Q, b0 + (j + 1) * Q + (q + 1) % Q, b0 + (j + 1) * Q + q) for j in range(N - 1) for q in range(Q)]
    me = bpy.data.meshes.new("Krishna_BackLocks"); me.from_pydata(vs, [], fs); ul = me.uv_layers.new(name="UVMap")
    for l in me.loops: ul.data[l.index].uv = uv[l.vertex_index]
    for p_ in me.polygons: p_.use_smooth = True
    me.materials.append(lh.data.materials[0]); ob = bpy.data.objects.new("Krishna_BackLocks", me); bpy.context.scene.collection.objects.link(ob); a_ = ob.vertex_groups.new(name="head"); b_g = ob.vertex_groups.new(name="spine_03")
    for k_, v in enumerate(vs): w = min(1.0, max(0.0, (v[2] - (zn_ - 0.05)) / 0.11)); w = w * w * (3 - 2 * w); a_.add([k_], w, "REPLACE"); b_g.add([k_], 1 - w, "REPLACE")
    ob.parent = rig; ob.modifiers.new("Armature", "ARMATURE").object = rig; print("KRISHNA back locks", NL, len(fs), "quads")
_backlocks()
# replace the flat first-pass materials with worn ones
swap = {"Krishna_Gold": H.worn(tex, "Krishna_Gold2", (0.62, 0.40, 0.12), rough=0.34, metal=1.0, seed=11, uv_scale=3, contrast=0.6),
        "Krishna_Leather": H.worn(tex, "Krishna_Leather2", (0.16, 0.08, 0.04), rough=0.6, seed=12, uv_scale=4)}
cc, ch = K.cloth_tex(colour=(0.52, 0.27, 0.03), border=(0.40, 0.15, 0.02), band=0.09, trim=(0.32, 0.05, 0.03), motif=True)
swap["Krishna_Pitambara"] = H.pbr("Krishna_Pitambara2", H.save_img("Krishna_Pit_D", cc, f"{tex}/Krishna_Pit_D.png"), H.save_img("Krishna_Pit_N", K.height_to_normal(ch, 2.5), f"{tex}/Krishna_Pit_N.png", "Non-Color"), rough=0.78)
for o in bpy.data.objects:
    if o.type == "MESH":
        for s in o.material_slots:
            if s.material and s.material.name in swap: s.material = swap[s.material.name]
H.ensure_uvs()
K.strip_helpers(base)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Krishna2.blend"))
if "--noexport" not in sys.argv: K.export_glb(os.path.join(out, "..", "..", "Web", "public", "assets", "krishna.glb"), rig)
if "--norender" not in sys.argv:
    cam = K.setup_render(samples=120, res=(1000, 1250)); z = hd.c[2] - 0.02
    bpy.context.scene.view_settings.look = 'AgX - Medium High Contrast'; bpy.context.scene.view_settings.exposure = -0.4
    K.shoot(cam, os.path.join(out, "renders", "krishna2_bust.png"), (0, 0, z - 0.2), 2.6, 24, lens=85)
    K.shoot(cam, os.path.join(out, "renders", "krishna2_front.png"), (0, 0, 0.95), 6.2, 12, lens=100)

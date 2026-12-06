"""Arjuna, second generation. Run: blender -b --python Tools/blender/arjuna2.py -- <out_dir> [--norender] [--bust]"""
import bpy, sys, os, math, glob
import numpy as np
from mathutils import Vector
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H, faces

out = os.path.abspath(sys.argv[sys.argv.index("--") + 1]); tex = os.path.join(out, "textures2"); os.makedirs(tex, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
F = faces.ARJUNA    # the face (proportions, complexion, brows, kohl, tilak) lives in faces.py
base, rig, parts = K.build_human("Arjuna", macro=F["macro"], targets=F["targets"], skin=F["skin"], tint=F["tone"], tex_dir=tex, hair="short01", hair_tint=(0.016, 0.012, 0.010))
parts["Hair"].hide_render = True; parts["Hair"].hide_viewport = True; bpy.data.objects.remove(parts["Hair"])
hd = H.Head(base, rig); print("HEAD", {k: round(float(v), 3) if np.isscalar(v) else np.round(v, 3).tolist() for k, v in hd.__dict__.items() if k in ("top", "neck", "nose_y", "nose_z", "chin_z", "c", "rx", "ry", "rz", "back_y")})
src = glob.glob(os.path.join(K.USER, "skins", F["skin"], "*.png"))[0]; UP = 2; H.eye_grade(parts["Eyes"], tex, "Arjuna")
d, nm, r = H.grade_skin(base, hd, src, tex, "Arjuna", target=F["tone"], stubble=F["stubble"], lip_tint=F["lip_tint"], up=UP, chroma=F["chroma"], life=F.get("life", 0.0),
                        paint=H.face_marks(base, hd, parts, H.load_rgb(src).shape[0] * UP, **F["marks"]))
H.skin_material(base, d, nm, r)
# hair: combed back to a knot high at the back; loose waves at the temples and the nape
hm = H.hair_material("Arjuna_Hair", H.hair_texture(os.path.join(tex, "Arjuna_Hair.png"), "Arjuna_Hair"))
hairb = H.HairBuilder(base, hd); hb = hairb; knot = hd.c + np.array([0, hd.ry * 0.96, hd.rz * 0.20], np.float32)   # the knot sits low and close at the back of the head: high and far out, it stuck out under the crown like a handle
# the hairline lifts in an arc over the ear: roots on the ear's own rim stood out as a ragged tuft
sc_ = lambda p: hd.scalp(p) - 0.21 * np.exp(-((hd.polar(p)[0] - 1.62) / 0.30) ** 2)
hb.group(0.011, cols=(0, 1), taper=0.25)
for root, nrm in hb.roots(1500, sc_): hb.swept(root, nrm, knot, wave=0.002)
hb.group(0.006, cols=(1, 2), taper=0.4)
for root, nrm in hb.roots(700, sc_): hb.swept(root, nrm, knot, lift=(0.004, 0.011))
# the hairline itself is fine hair: the broad cards alone began in square steps beside the brow
hb.group(0.0032, cols=(0, 1), taper=0.7)
_edge = lambda p: np.where((sc_(p) > -0.012) & (sc_(p) < 0.05) & (hd.polar(p)[0] < 1.45), 0.01, -1.0)
for root, nrm in hb.roots(1100, _edge): hb.swept(root, nrm, knot, wave=0.001, lift=(0.001, 0.004))
hb.group(0.009, cols=(0, 1, 2), taper=0.2)
hb.coil(knot + np.array([0, 0.014, 0.0], np.float32), 0.036, 420, squash=(1.25, 0.7, 1.0))
hb.group(0.0026, cols=(0, 1), taper=0.8)
nape = lambda p: (sc_(p) > 0) & (sc_(p) < 0.16) & (hd.polar(p)[0] > 2.1)
hb.group(0.0045, cols=(0, 1, 2), taper=0.75)
hb.fur(lambda p: np.where((sc_(p) > 0) & (sc_(p) < 0.2) & (hd.polar(p)[0] > 1.75), 0.01, -1.0), 900, lambda r: (r[0] * 1.5, 0.5, -1.0), length=(0.016, 0.028), lift=(0.001, 0.0035), steps=5)   # short hair at the nape and behind the ears lies down along the skull
temple = lambda p: (sc_(p) > 0) & (sc_(p) < 0.10) & (hd.polar(p)[0] > 0.95) & (hd.polar(p)[0] < 1.3)
for root, nrm in hb.roots(0, temple): hb.falling(root, nrm, 0.020 + H.rng.random() * 0.012, curl=0.002, out=0.001, back=0.014)   # short, combed back over the ear: longer loose strands stood out as a ragged tuft
H.facial_hair(hb, base, hd, parts, moustache=1.0, brows=1.0)
hair = hb.cards("Arjuna_HairCards", hm, rig=rig)
# ---- costume: materials, then the first-pass garment code (shells and lofts) with real scales on top
import bmesh
from mathutils import Matrix
sd, sn, sr = H.scale_texture(tex, "Arjuna_Scale")
m_scale = H.pbr("Arjuna_ScaleArmour", sd, sn, sr, metal=0.9, normal_strength=1.0)
def cloth(name, colour, border=None, rough=0.9, **kw):
    c, h = K.cloth_tex(colour=colour, border=border, **kw) if border else K.cloth_tex(colour=colour, **kw)
    return H.pbr(name, H.save_img(name + "_D", c, f"{tex}/{name}_D.png"), H.save_img(name + "_N", K.height_to_normal(h, 2.5), f"{tex}/{name}_N.png", "Non-Color"), rough=rough)
m_dhoti = cloth("Arjuna_Dhoti", (0.40, 0.32, 0.20), border=(0.36, 0.10, 0.05)); m_sash = cloth("Arjuna_Sash", (0.10, 0.012, 0.016))
m_quilt = H.worn(tex, "Arjuna_Quilt", (0.030, 0.042, 0.125), rough=0.85, seed=4, uv_scale=9, contrast=0.8, grain=0.7); m_leather = H.worn(tex, "Arjuna_Leather", (0.17, 0.085, 0.04), rough=0.55, seed=6, uv_scale=4)
m_bronze = H.worn(tex, "Arjuna_Bronze", (0.50, 0.33, 0.13), rough=0.40, metal=1.0, seed=8, uv_scale=3, contrast=0.7); m_wood = H.worn(tex, "Arjuna_BowWood", (0.22, 0.055, 0.03), rough=0.35, seed=9, uv_scale=2)
m_fletch = K.principled("Arjuna_Fletch", color=(0.10, 0.085, 0.07), rough=0.95)
old = open(os.path.join(os.path.dirname(__file__), "arjuna.py")).read(); code = old[old.index("B = {b.name"):old.index("vf = vest_field")]
drop = ('arm = K.shell(base, rig, "Arjuna_Cuirass"', "uv=lambda c: ((math.atan2", "K.trim(parts[", "m_hair = parts[", "def bun(bm):", 'K.prop(rig, "head", "Arjuna_Browband"', "    res = bmesh.ops.create_uvsphere", "    bmesh.ops.transform(bm, matrix=Matrix.Translation((0, 0.118", "bun_o = K.prop(")
code = "\n".join(l for l in code.split("\n") if not l.strip().startswith(tuple(d.strip() for d in drop)) and not l.startswith(drop))
exec(code)
# the gathered front pleats of the dhoti, falling from under the sash between the legs
K.loft(rig, "Arjuna_DhotiPleats", [(Vector((0, -0.150 - 0.003 * min(i, 3), zp + 0.005 - i * 0.055)), 0.050 + 0.007 * i, 0.014, 0.06, 3) for i in range(7)], m_dhoti, segments=24,
       weights=lambda ri, a, co: {"pelvis": 1.0})
# a gold-thread binding finishes the neck and armholes of the indigo vest
H.piping(bpy.data.objects["Arjuna_Quilt"], rig, "Arjuna_VestTrim", H.pbr("Arjuna_Trim", color=(0.60, 0.40, 0.11), rough=0.5, metal=0.4), keep=lambda co: co.z > zp + 0.14)
vf = vest_field(zp + 0.128, 0.012)   # the coat of scales ends under the sash, not in a ragged fringe below it
zt = B["upperarm_l"].head_local.z - 0.085   # a corselet: it stops level under the arms, where a band finishes it
H.scale_armour(base, rig, "Arjuna_Cuirass", vf, m_scale, zp + 0.118, zt, axis_y=B["spine_02"].head_local.y, shape="round", size=(0.043, 0.050), row=0.020, pitch=0.026, lift=0.011, band=m_bronze, hem=False)
import krishna_adorn
m_gold = H.pbr("Arjuna_Gold", color=(0.72, 0.47, 0.14), rough=0.3, metal=1.0)
# a warrior prince's mukut: lower than Krishna's, one jewelled wall under a petalled dome and a short finial
krishna_adorn.kirita(rig, hairb, hd, tex, "Arjuna", m_gold, H.pbr("Arjuna_Stone", color=(0.02, 0.10, 0.22), rough=0.12), H.pbr("Arjuna_Ruby", color=(0.42, 0.012, 0.03), rough=0.12), S=0.74, colour=(0.76, 0.49, 0.15),
    prof=[(1.00, -0.006), (1.05, 0.000), (1.07, 0.006), (1.07, 0.014), (1.03, 0.018), (1.03, 0.034), (1.08, 0.038), (1.08, 0.045), (0.98, 0.050), (0.86, 0.071), (0.70, 0.087), (0.74, 0.091), (0.74, 0.097), (0.60, 0.102),
          (0.40, 0.116), (0.20, 0.124), (0.12, 0.128), (0.16, 0.134), (0.16, 0.140), (0.08, 0.145), (0.05, 0.158), (0.0, 0.164)],
    walls=[(0.026, 1.03)], rims=[(0.010, 1.075), (0.0415, 1.085), (0.094, 0.745), (0.137, 0.165)])
H.ensure_uvs()
K.strip_helpers(base, hidden=lambda co: vf(co) > 0.035 and abs(co.x) < sx - 0.05)

bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Arjuna2.blend"))
web = os.path.join(out, "..", "..", "Web", "public", "assets")
bow_o.hide_render = "--bow" not in sys.argv
if "--noexport" not in sys.argv:
    K.export_glb(os.path.join(web, "arjuna.glb"), rig)
    bpy.ops.object.select_all(action="DESELECT"); bow_o.select_set(True); loc = bow_o.location.copy(); bow_o.location = (0, 0, 0)
    bpy.ops.export_scene.gltf(filepath=os.path.join(web, "gandiva.glb"), export_format="GLB", use_selection=True, export_yup=True, export_image_format="WEBP"); bow_o.location = loc
if "--norender" not in sys.argv:
    cam = K.setup_render(samples=160, res=(1000, 1250)); z = hd.c[2] - 0.02
    bpy.context.scene.view_settings.look = 'AgX - Medium High Contrast'; bpy.context.scene.view_settings.exposure = -0.55
    K.shoot(cam, os.path.join(out, "renders", "arjuna2_head.png"), (0, 0, z), 1.25, 28, lens=85)
    K.shoot(cam, os.path.join(out, "renders", "arjuna2_bust.png"), (0, 0, z - 0.22), 2.6, 24, lens=85)
    K.shoot(cam, os.path.join(out, "renders", "arjuna2_front.png"), (0, 0, 0.95), 6.2, 12, lens=100)

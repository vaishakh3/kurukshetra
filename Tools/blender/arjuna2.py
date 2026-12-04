"""Arjuna, second generation. Run: blender -b --python Tools/blender/arjuna2.py -- <out_dir> [--norender] [--bust]"""
import bpy, sys, os, math, glob
import numpy as np
from mathutils import Vector
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H, faces

out = sys.argv[sys.argv.index("--") + 1]; tex = os.path.join(out, "textures2"); os.makedirs(tex, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
F = faces.ARJUNA    # the face (proportions, complexion, brows, kohl, tilak) lives in faces.py
base, rig, parts = K.build_human("Arjuna", macro=F["macro"], targets=F["targets"], skin=F["skin"], tint=F["tone"], tex_dir=tex, hair="short01", hair_tint=(0.016, 0.012, 0.010))
parts["Hair"].hide_render = True; parts["Hair"].hide_viewport = True; bpy.data.objects.remove(parts["Hair"])
hd = H.Head(base, rig); print("HEAD", {k: round(float(v), 3) if np.isscalar(v) else np.round(v, 3).tolist() for k, v in hd.__dict__.items() if k in ("top", "neck", "nose_y", "nose_z", "chin_z", "c", "rx", "ry", "rz", "back_y")})
src = glob.glob(os.path.join(K.USER, "skins", F["skin"], "*.png"))[0]; UP = 2; H.eye_grade(parts["Eyes"], tex, "Arjuna")
d, nm, r = H.grade_skin(base, hd, src, tex, "Arjuna", target=F["tone"], stubble=F["stubble"], lip_tint=F["lip_tint"], up=UP, chroma=F["chroma"],
                        paint=H.face_marks(base, hd, parts, H.load_rgb(src).shape[0] * UP, **F["marks"]))
H.skin_material(base, d, nm, r)
# hair: combed back to a knot high at the back; loose waves at the temples and the nape
hm = H.hair_material("Arjuna_Hair", H.hair_texture(os.path.join(tex, "Arjuna_Hair.png"), "Arjuna_Hair"))
hairb = H.HairBuilder(base, hd); hb = hairb; knot = hd.c + np.array([0, hd.ry * 1.02, hd.rz * 0.42], np.float32)
hb.group(0.011, cols=(0, 1), taper=0.25)
for root, nrm in hb.roots(1500, hd.scalp): hb.swept(root, nrm, knot, wave=0.002)
hb.group(0.006, cols=(1, 2), taper=0.4)
for root, nrm in hb.roots(700, hd.scalp): hb.swept(root, nrm, knot, lift=(0.004, 0.011))
hb.group(0.009, cols=(0, 1, 2), taper=0.2)
hb.coil(knot + np.array([0, 0.024, 0.004], np.float32), 0.038, 420, squash=(1.1, 0.85, 0.95))
hb.group(0.0026, cols=(0, 1), taper=0.8)
nape = lambda p: (hd.scalp(p) > 0) & (hd.scalp(p) < 0.16) & (hd.polar(p)[0] > 2.1)
for root, nrm in hb.roots(260, nape): hb.falling(root, nrm, 0.03 + H.rng.random() * 0.03, curl=0.003, out=0.002, back=0.004)
temple = lambda p: (hd.scalp(p) > 0) & (hd.scalp(p) < 0.10) & (hd.polar(p)[0] > 0.95) & (hd.polar(p)[0] < 1.5)
for root, nrm in hb.roots(0, temple): hb.falling(root, nrm, 0.07 + H.rng.random() * 0.06, curl=0.007, out=0.007, back=0.004)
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
m_dhoti = cloth("Arjuna_Dhoti", (0.56, 0.47, 0.32), border=(0.36, 0.10, 0.05)); m_sash = cloth("Arjuna_Sash", (0.10, 0.012, 0.016))
m_quilt = H.worn(tex, "Arjuna_Quilt", (0.012, 0.015, 0.045), rough=0.9, seed=4, uv_scale=6); m_leather = H.worn(tex, "Arjuna_Leather", (0.17, 0.085, 0.04), rough=0.55, seed=6, uv_scale=4)
m_bronze = H.worn(tex, "Arjuna_Bronze", (0.50, 0.33, 0.13), rough=0.40, metal=1.0, seed=8, uv_scale=3, contrast=0.7); m_wood = H.worn(tex, "Arjuna_BowWood", (0.22, 0.055, 0.03), rough=0.35, seed=9, uv_scale=2)
m_fletch = K.principled("Arjuna_Fletch", color=(0.50, 0.40, 0.26), rough=0.9)
old = open(os.path.join(os.path.dirname(__file__), "arjuna.py")).read(); code = old[old.index("B = {b.name"):old.index("vf = vest_field")]
drop = ('arm = K.shell(base, rig, "Arjuna_Cuirass"', "uv=lambda c: ((math.atan2", "K.trim(parts[", "m_hair = parts[", "def bun(bm):", 'K.prop(rig, "head", "Arjuna_Browband"', "    res = bmesh.ops.create_uvsphere", "    bmesh.ops.transform(bm, matrix=Matrix.Translation((0, 0.118", "bun_o = K.prop(")
code = "\n".join(l for l in code.split("\n") if not l.strip().startswith(tuple(d.strip() for d in drop)) and not l.startswith(drop))
exec(code)
vf = vest_field(zp - 0.075, 0.012)
H.scale_armour(base, rig, "Arjuna_Cuirass", vf, m_scale, zp - 0.09, zn - 0.03, axis_y=B["spine_02"].head_local.y)
H.skull_band(hairb, rig, "Arjuna_Browband", H.engraved(tex, "Arjuna_BrowChased", [(0.0, 1.0, "vine", 1, 0.8)], colour=(0.62, 0.40, 0.14), n=256, depth=3.0, uv_scale=11), gem=H.pbr("Arjuna_Stone", color=(0.02, 0.10, 0.22), rough=0.15))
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

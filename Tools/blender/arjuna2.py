"""Arjuna, second generation. Run: blender -b --python Tools/blender/arjuna2.py -- <out_dir> [--norender] [--bust]"""
import bpy, sys, os, math, glob
import numpy as np
from mathutils import Vector
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H

out = sys.argv[sys.argv.index("--") + 1]; tex = os.path.join(out, "textures2"); os.makedirs(tex, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
base, rig, parts = K.build_human(
    "Arjuna",
    macro=dict(gender=1.0, age=0.50, muscle=0.86, weight=0.42, height=0.62, proportions=0.9, race={"asian": 0.30, "caucasian": 0.52, "african": 0.18}),
    targets={"nose-hump-incr": 0.45, "nose-scale-vert-incr": 0.3, "nose-width2-decr": 0.15, "nose-point-down": 0.3, "chin-bones-incr": 0.7, "chin-prominent-incr": 0.35,
             "chin-width-incr": 0.35, "chin-jaw-drop-incr": 0.3, "l-cheek-bones-incr": 0.6, "r-cheek-bones-incr": 0.6, "l-cheek-volume-decr": 0.55, "r-cheek-volume-decr": 0.55,
             "head-rectangular": 0.4, "head-fat-decr": 0.4, "eyebrows-trans-down": 0.45, "eyebrows-angle-down": 0.2, "mouth-scale-horiz-decr": 0.1,
             "l-eye-scale-incr": 0.1, "r-eye-scale-incr": 0.1, "neck-scale-horiz-incr": 0.4},
    skin="middleage_asian_male", tint=(0.30, 0.155, 0.085), tex_dir=tex, hair="short01", hair_tint=(0.016, 0.012, 0.010))
parts["Hair"].hide_render = True; parts["Hair"].hide_viewport = True; bpy.data.objects.remove(parts["Hair"])
hd = H.Head(base, rig); print("HEAD", {k: round(float(v), 3) if np.isscalar(v) else np.round(v, 3).tolist() for k, v in hd.__dict__.items() if k in ("top", "neck", "nose_y", "nose_z", "chin_z", "c", "rx", "ry", "rz", "back_y")})
src = glob.glob(os.path.join(K.USER, "skins", "middleage_asian_male", "*.png"))[0]
d, nm, r = H.grade_skin(base, hd, src, tex, "Arjuna", target=(0.34, 0.185, 0.115), stubble=0.8)
H.skin_material(base, d, nm, r)
# hair: combed back to a knot high at the back; loose waves at the temples and the nape
hm = H.hair_material("Arjuna_Hair", H.hair_texture(os.path.join(tex, "Arjuna_Hair.png"), "Arjuna_Hair"))
hairb = H.HairBuilder(base, hd); hb = hairb; knot = hd.c + np.array([0, hd.ry * 1.02, hd.rz * 0.42], np.float32)
for root, nrm in hb.roots(2600, hd.scalp): hb.swept(root, nrm, knot)
hb.coil(knot + np.array([0, 0.024, 0.004], np.float32), 0.038, 420, squash=(1.1, 0.85, 0.95))
nape = lambda p: (hd.scalp(p) > 0) & (hd.scalp(p) < 0.16) & (hd.polar(p)[0] > 2.1)
for root, nrm in hb.roots(260, nape): hb.falling(root, nrm, 0.05 + H.rng.random() * 0.06, curl=0.006 + H.rng.random() * 0.004, out=0.006, back=0.003)
temple = lambda p: (hd.scalp(p) > 0) & (hd.scalp(p) < 0.10) & (hd.polar(p)[0] > 0.95) & (hd.polar(p)[0] < 1.5)
for root, nrm in hb.roots(90, temple): hb.falling(root, nrm, 0.07 + H.rng.random() * 0.06, curl=0.007, out=0.007, back=0.004)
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
H.skull_band(hairb, rig, "Arjuna_Browband", m_bronze)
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

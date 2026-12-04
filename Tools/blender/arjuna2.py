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
hb = H.HairBuilder(base, hd); knot = hd.c + np.array([0, hd.ry * 1.02, hd.rz * 0.42], np.float32)
for root, nrm in hb.roots(2600, hd.scalp): hb.swept(root, nrm, knot)
hb.coil(knot + np.array([0, 0.024, 0.004], np.float32), 0.038, 420, squash=(1.1, 0.85, 0.95))
nape = lambda p: (hd.scalp(p) > 0) & (hd.scalp(p) < 0.16) & (hd.polar(p)[0] > 2.1)
for root, nrm in hb.roots(260, nape): hb.falling(root, nrm, 0.05 + H.rng.random() * 0.06, curl=0.006 + H.rng.random() * 0.004, out=0.006, back=0.003)
temple = lambda p: (hd.scalp(p) > 0) & (hd.scalp(p) < 0.10) & (hd.polar(p)[0] > 0.95) & (hd.polar(p)[0] < 1.5)
for root, nrm in hb.roots(90, temple): hb.falling(root, nrm, 0.07 + H.rng.random() * 0.06, curl=0.007, out=0.007, back=0.004)
hair = hb.cards("Arjuna_HairCards", hm, rig=rig)
K.strip_helpers(base)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Arjuna2.blend"))
if "--norender" not in sys.argv:
    cam = K.setup_render(samples=160, res=(1000, 1250)); z = hd.c[2] - 0.02
    K.shoot(cam, os.path.join(out, "renders", "arjuna2_head.png"), (0, 0, z), 1.25, 28, lens=85)
    K.shoot(cam, os.path.join(out, "renders", "arjuna2_side.png"), (0, 0, z), 1.25, 115, lens=85)

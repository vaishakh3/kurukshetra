import math
"""Krishna, second generation. Run: blender -b --python Tools/blender/krishna2.py -- <out_dir> [--norender]"""
import bpy, bmesh, sys, os, math, glob
import numpy as np
from mathutils import Vector, Matrix
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H

out = sys.argv[sys.argv.index("--") + 1]; tex = os.path.join(out, "textures2"); os.makedirs(tex, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
base, rig, parts = K.build_human(
    "Krishna",
    macro=dict(gender=1.0, age=0.44, muscle=0.66, weight=0.42, height=0.58, proportions=0.9, race={"asian": 0.36, "caucasian": 0.48, "african": 0.16}),
    targets={"head-oval": 0.5, "l-cheek-bones-incr": 0.3, "r-cheek-bones-incr": 0.3, "chin-bones-decr": 0.15, "nose-scale-vert-incr": 0.2, "nose-width2-decr": 0.3,
             "l-eye-scale-incr": 0.2, "r-eye-scale-incr": 0.2, "mouth-angles-up": 0.35, "mouth-cupidsbow-incr": 0.3, "mouth-lowerlip-volume-incr": 0.2,
             "eyebrows-angle-up": 0.1, "l-eye-corner2-up": 0.15, "r-eye-corner2-up": 0.15},
    skin="young_asian_male", tint=(0.115, 0.135, 0.21), tex_dir=tex, hair="short01", hair_tint=(0.012, 0.010, 0.012))
bpy.data.objects.remove(parts["Hair"])
hd = H.Head(base, rig)
src = glob.glob(os.path.join(K.USER, "skins", "young_asian_male", "*.png"))[0]
d, nm, r = H.grade_skin(base, hd, src, tex, "Krishna", target=(0.105, 0.135, 0.20), stubble=0.0)
H.skin_material(base, d, nm, r)
# hair: parted and swept back over the crown, then falling in loose curls to the shoulders
hm = H.hair_material("Krishna_Hair", H.hair_texture(os.path.join(tex, "Krishna_Hair.png"), "Krishna_Hair", col=(0.012, 0.010, 0.012)))
hb = H.HairBuilder(base, hd); rr = H.rng.random
crown_pt = hd.c + np.array([0, hd.ry * 0.75, hd.rz * 0.85], np.float32)
for root, nrm in hb.roots(1500, lambda p: hd.scalp(p) > 0.12): hb.swept(root, nrm, crown_pt)
# locks: strands in the same sector of the head share a wave phase and length, so they read as locks, not frizz
def lock(root): k = int((math.atan2(root[0] - hd.c[0], root[1] - hd.c[1]) + 3.2) * 3.4); return k * 2.399 + (rr() - 0.5) * 0.5, ((k * 7919) % 13) / 13.0
for root, nrm in hb.roots(1700, lambda p: (hd.scalp(p) > 0) & (hd.polar(p)[0] > 0.9)): ph, u = lock(root); hb.falling(root, nrm, 0.12 + u * 0.05 + rr() * 0.02, curl=0.0075, freq=30, out=0.0055, back=0.004, ph=ph)
for root, nrm in hb.roots(800, lambda p: (hd.scalp(p) > 0.05) & (hd.polar(p)[0] > 1.6)): ph, u = lock(root); hb.falling(root, nrm, 0.17 + u * 0.05 + rr() * 0.02, curl=0.009, freq=28, out=0.008, back=0.008, ph=ph)
hair = hb.cards("Krishna_HairCards", hm, width=0.010, rig=rig)

old = open(os.path.join(os.path.dirname(__file__), "krishna.py")).read(); code = old[old.index("c, _ = K.cloth_tex"):old.index("K.strip_helpers(base)")]
a, b = code.index("def crown(bm):"), code.index("def feather_tex")
code = code[:a] + code[b:]; code = code.replace("b0 = Vector((0.012, -0.128, hz + 0.150))", "b0 = Vector((0.012, -0.118, hz + 0.112))").replace("* 0.20; rt =", "* 0.135; rt =").replace("* 0.052", "* 0.036").replace("np.array([0.10, 0.30, 0.10])", "np.array([0.05, 0.14, 0.06])"); code = "\n".join(l for l in code.split("\n") if not l.startswith('K.trim(parts["Hair"]'))
exec(code)
H.skull_band(hb, rig, "Krishna_Crown", m_gold, elev=0.50, width=0.008, lift=0.012, dip=0.12)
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

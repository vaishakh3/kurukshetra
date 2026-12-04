"""Builds one head from faces.py and renders it three ways. Run: blender -b --python Tools/blender/face_lab.py -- <out.png> ARJUNA|KRISHNA"""
import bpy, sys, os, glob
import numpy as np
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H, faces
out, who = sys.argv[sys.argv.index("--") + 1:][:2]; F = getattr(faces, who); tex = os.path.expanduser("~/work/facelab_" + who); os.makedirs(tex, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
base, rig, parts = K.build_human(who, macro=F["macro"], targets=F["targets"], skin=F["skin"], tint=F["tone"], tex_dir=tex, hair="short01", hair_tint=(0.012, 0.010, 0.010))
bpy.data.objects.remove(parts["Hair"]); hd = H.Head(base, rig)
src = glob.glob(os.path.join(K.USER, "skins", F["skin"], "*.png"))[0]
UP = 2; n = H.load_rgb(src).shape[0] * UP; H.eye_grade(parts['Eyes'], tex, who)
d, nm, r = H.grade_skin(base, hd, src, tex, who, target=F["tone"], stubble=F["stubble"], lip_tint=F["lip_tint"], up=UP, chroma=F["chroma"], paint=H.face_marks(base, hd, parts, n, **F["marks"]))
H.skin_material(base, d, nm, r)
cam = K.setup_render(samples=72, res=(640, 760)); z = hd.c[2] - 0.035
bpy.context.scene.view_settings.look = "AgX - Medium High Contrast"; bpy.context.scene.view_settings.exposure = -0.3
for i, yaw in enumerate((0, 32, 80)): K.shoot(cam, f"{out}.{i}.png", (0, 0, z), 1.05, yaw, lens=85)

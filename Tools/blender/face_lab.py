"""Builds one head from faces.py and renders it three ways. Run: blender -b --python Tools/blender/face_lab.py -- <out.png> ARJUNA|KRISHNA"""
import bpy, sys, os, glob
import numpy as np
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H, faces
out, who = sys.argv[sys.argv.index("--") + 1:][:2]; F = getattr(faces, who); tex = os.path.expanduser("~/work/facelab_" + who); os.makedirs(tex, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
base, rig, parts = K.build_human(who, macro=F["macro"], targets=F["targets"], skin=F["skin"], tint=F["tone"], tex_dir=tex, hair="short01", hair_tint=(0.012, 0.010, 0.010))
bpy.data.objects.remove(parts["Hair"]); hd = H.Head(base, rig)
if "sculpt" in F:
    nz, ny, cz = float(hd.nose_z), float(hd.nose_y), float(hd.chin_z); H.sculpt([o for o in bpy.data.objects if o.type == "MESH"], base, F["sculpt"](nz, ny, cz, nz - 0.030, (lambda ev: (float(np.abs(ev[:, 0]).mean()), float(ev[:, 1].min()), float(ev[:, 2].mean())))(np.array([(parts["Eyes"].matrix_world @ v.co)[:] for v in parts["Eyes"].data.vertices], np.float32)))); hd = H.Head(base, rig)
if who == "KRISHNA": H.trim_lower_lashes(base, parts["Eyelashes"])
src = glob.glob(os.path.join(K.USER, "skins", F["skin"], "*.png"))[0]
UP = 2; n = H.load_rgb(src).shape[0] * UP; H.eye_grade(parts['Eyes'], tex, who, **F.get('eyes', {}))
d, nm, r = H.grade_skin(base, hd, src, tex, who, target=F["tone"], stubble=F["stubble"], lip_tint=F["lip_tint"], up=UP, chroma=F["chroma"], micro=F.get("micro", 0.6), even=F.get("even", 0.0), paint=H.face_marks(base, hd, parts, n, **F["marks"]))
H.skin_material(base, d, nm, r)
if "brow_hair" in F:
    hm = H.hair_material(who + "_Hair", H.hair_texture(os.path.join(tex, who + "_Hair.png"), who + "_Hair", col=(0.012, 0.010, 0.012))); hb = H.HairBuilder(base, hd)
    H.facial_hair(hb, base, hd, parts, moustache=0.0, brows=F["brow_hair"], brow_arch=F["marks"]["brow_arch"], brow_fine=True); hb.cards(who + "_HairCards", hm, width=0.010, rig=rig)
cam = K.setup_render(samples=72, res=(640, 760) if len(sys.argv[sys.argv.index('--') + 1:]) < 3 else (1100, 1100)); z = hd.c[2] - 0.035
bpy.context.scene.view_settings.look = "AgX - Medium High Contrast"; bpy.context.scene.view_settings.exposure = -0.3
if len(sys.argv[sys.argv.index('--') + 1:]) < 3:
    for i, yaw in enumerate((0, 32, 80)): K.shoot(cam, f"{out}.{i}.png", (0, 0, z), 1.05, yaw, lens=85)
else:   # close: the face alone, front and three-quarter, for work on single features
    for i, yaw in enumerate((0, 32)): K.shoot(cam, f"{out}.c{i}.png", (0, 0, z + 0.005), 0.86, yaw, lens=110)

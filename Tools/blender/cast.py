"""Supporting cast templates. Run: blender -b --python Tools/blender/cast.py -- <out_dir>
Three light templates (man, elder, youth) whose cloth/armour materials are tinted at runtime to make the named cast and the ranks.
Material names the runtime may tint: Cast_Lower, Cast_Upper, Cast_Wrap, Cast_Metal."""
import bpy, bmesh, sys, os, math
from mathutils import Vector, Matrix
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K

out = sys.argv[sys.argv.index("--") + 1]
tex = os.path.join(out, "textures"); os.makedirs(tex, exist_ok=True)
web = os.path.join(out, "..", "..", "Web", "public", "assets")

def make(name, macro, targets, skin, tint, hair, hair_tint, armour, long_lower, sheet_yaw=0):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    base, rig, parts = K.build_human(name, macro=macro, targets=targets, skin=skin, tint=tint, tex_dir=tex, hair=hair, hair_tint=hair_tint,
                                     face_keys=False, max_tex=512)
    c, _ = K.cloth_tex(n=256, colour=(0.8, 0.8, 0.8), border=(0.45, 0.45, 0.45), trim=(0.9, 0.9, 0.9))
    m_lower = K.principled("Cast_Lower", rough=0.9, image=K.image_from_array(name + "_Lower_D", c, f"{tex}/{name}_Lower_D.png"))
    m_upper = K.principled("Cast_Upper", color=(0.8, 0.8, 0.8), rough=0.85)
    m_wrap = K.principled("Cast_Wrap", color=(0.8, 0.8, 0.8), rough=0.85)
    m_metal = K.principled("Cast_Metal", color=(0.8, 0.8, 0.8), rough=0.45, metal=0.9)
    B = {b.name: b for b in rig.data.bones}
    zp, zn, zs, sx = B["pelvis"].head_local.z, B["neck_01"].head_local.z, B["upperarm_l"].head_local.z, B["upperarm_l"].head_local.x
    hz = B["head"].head_local.z; py = B["pelvis"].head_local.y + 0.012; k = zp / 1.03
    n = 12; bottom = 0.16 * k if long_lower else B["calf_l"].head_local.z - 0.10 * k
    def w(ri, a, co):
        t = ri / (n - 1); side = "l" if co.x > 0 else "r"
        return {"pelvis": max(0.0, 1 - t * 4), "thigh_" + side: min(1, t * 4) * (1 - max(0, (t - 0.55) * 2.2)), "calf_" + side: min(1, t * 4) * max(0, (t - 0.55) * 2.2)}
    rings = []
    for i in range(n):
        t = i / (n - 1); z = zp + 0.10 * k - t * (zp + 0.10 * k - bottom); e = math.sin(min(1.0, t * 3) * math.pi / 2)
        rings.append((Vector((0, py - 0.01 * t, z)), (0.176 + 0.085 * e + 0.01 * t) * k, (0.136 + 0.05 * e + 0.01 * t) * k, 0.022 * min(1, i / 2), 11))
    K.loft(rig, name + "_Lower", rings, m_lower, segments=40, weights=w)
    wrap = [(Vector((0, py, zp + (0.125 - i * 0.022) * k)), [0.168, 0.186, 0.190, 0.178][i] * k, [0.128, 0.146, 0.150, 0.138][i] * k, 0.012, 15) for i in range(4)]
    K.loft(rig, name + "_Wrap", wrap, m_wrap, segments=32, weights=lambda ri, a, co: {"pelvis": 0.6, "spine_01": 0.4})
    torso = lambda co, ww: K.is_skin(ww) and zp - 0.2 < co.z < zn + 0.03 and abs(co.x) < sx + 0.03 and ww.get("lowerarm_l", 0) + ww.get("lowerarm_r", 0) + ww.get("hand_l", 0) + ww.get("hand_r", 0) < 0.01
    if armour:
        f = lambda co: min(co.z - (zp + 0.02 * k), sx - 0.012 - abs(co.x), (zn - 0.05 * k) - co.z)
        K.shell(base, rig, name + "_Cuirass", torso, f, 0.014, m_metal if armour is True else m_upper, thickness=0.005)
    if armour is True:
        def helm(bm):
            r = bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=10, radius=0.118)
            bmesh.ops.transform(bm, matrix=Matrix.Translation((0, -0.012, hz + 0.105)) @ Matrix.Diagonal((0.86, 1.05, 0.92, 1)), verts=r["verts"])
            bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < hz + 0.085], context="VERTS")
            r = bmesh.ops.create_cone(bm, segments=8, radius1=0.02, radius2=0.004, depth=0.07, cap_ends=True)
            bmesh.ops.transform(bm, matrix=Matrix.Translation((0, -0.012, hz + 0.24)), verts=r["verts"])
        K.prop(rig, "head", name + "_Helm", helm, m_metal)
    if not armour:
        def band(co):
            t = (zs + 0.06 - co.z) / (zs - zp); centre = 0.125 - 0.30 * t
            return min(0.06 + 0.035 * t - abs(co.x - centre), co.z - (zp + 0.07))
        K.shell(base, rig, name + "_Upper", torso, band, 0.011, m_upper, thickness=0.005)
    K.strip_helpers(base)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, name + ".blend"))
    K.export_glb(os.path.join(web, name.lower() + ".glb"), rig)
    if "--norender" not in sys.argv:
        cam = K.setup_render(res=(700, 1000))
        K.shoot(cam, os.path.join(out, "renders", name.lower() + ".png"), (0, 0, 0.9 * k), 6.0, 20, lens=100)

race = {"asian": 0.36, "caucasian": 0.48, "african": 0.16}
make("Man", dict(gender=1.0, age=0.5, muscle=0.62, weight=0.45, height=0.5, proportions=0.7, race=race), {}, "middleage_asian_male", (0.27, 0.14, 0.08), "short04", (0.015, 0.012, 0.010), False, False)
make("Soldier", dict(gender=1.0, age=0.5, muscle=0.7, weight=0.45, height=0.52, proportions=0.7, race=race), {"head-square": 0.3}, "middleage_asian_male", (0.25, 0.13, 0.075), "short01", (0.015, 0.012, 0.010), True, False)
make("Elder", dict(gender=1.0, age=0.92, muscle=0.6, weight=0.4, height=0.62, proportions=0.8, race=race), {"head-rectangular": 0.4, "nose-hump-incr": 0.3}, "old_asian_male", (0.30, 0.17, 0.10), "long01", (0.55, 0.55, 0.52), True, True)
make("Youth", dict(gender=0.0, age=0.33, muscle=0.4, weight=0.4, height=0.4, proportions=0.6, race=race), {}, "young_asian_female", (0.28, 0.15, 0.085), "braid01", (0.015, 0.012, 0.010), "vest", True)

import bpy, sys, os, math
from bl_ext.user_default.mpfb.services.humanservice import HumanService
from bl_ext.user_default.mpfb.services.targetservice import TargetService
from bl_ext.user_default.mpfb.services.locationservice import LocationService
from bl_ext.user_default.mpfb.services.assetservice import AssetService

out = sys.argv[sys.argv.index("--") + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
macro = TargetService.get_default_macro_info_dict()
macro.update(gender=1.0, age=0.5, muscle=0.72, weight=0.42, height=0.62, proportions=0.8)
macro["race"] = {"asian": 0.3, "caucasian": 0.55, "african": 0.15}
base = HumanService.create_human(macro_detail_dict=macro, scale=0.1)
print("BASE", base.name, len(base.data.vertices), base.dimensions[:])
user = LocationService.get_user_data()
def asset(kind, name, ext):
    import glob
    hits = glob.glob(os.path.join(user, kind, name, "*" + ext))
    assert hits, (kind, name)
    return hits[0]
HumanService.set_character_skin(asset("skins", "young_caucasian_male", ".mhmat"), base, skin_type="ENHANCED_SSS")
for kind, name, typ in [("eyes", "high-poly", "Eyes"), ("eyebrows", "eyebrow001", "Eyebrows"), ("eyelashes", "eyelashes01", "Eyelashes"),
                        ("teeth", "teeth_base", "Teeth"), ("tongue", "tongue01", "Tongue"), ("hair", "long01", "Hair")]:
    HumanService.add_mhclo_asset(asset(kind, name, ".mhclo"), base, asset_type=typ, subdiv_levels=0)
rig = HumanService.add_builtin_rig(base, "game_engine")
print("OBJECTS", [(o.name, o.type) for o in bpy.data.objects])
print("BONES", len(rig.data.bones) if rig else None)
print("KEYS", [k.name for k in base.data.shape_keys.key_blocks][:8] if base.data.shape_keys else None)

# quick look
scn = bpy.context.scene
scn.render.engine = "CYCLES"; scn.cycles.device = "GPU"; scn.cycles.samples = 96
prefs = bpy.context.preferences.addons["cycles"].preferences
prefs.compute_device_type = "OPTIX"; prefs.get_devices()
for d in prefs.devices: d.use = d.type == "OPTIX"
world = bpy.data.worlds.new("w"); scn.world = world; world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.55, 0.45, 0.38, 1); world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN")); scn.collection.objects.link(sun)
sun.data.energy = 4; sun.data.angle = 0.2; sun.rotation_euler = (math.radians(60), 0, math.radians(-40))
h = base.dimensions[2]
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam")); scn.collection.objects.link(cam); scn.camera = cam
cam.data.lens = 85
scn.render.resolution_x, scn.render.resolution_y = 900, 1100
for name, loc, rz in [("front", (0.12, -1.25, h * 0.93), 5), ("profile", (1.25, -0.05, h * 0.93), 88)]:
    cam.location = loc; cam.rotation_euler = (math.radians(90), 0, math.radians(rz))
    scn.render.filepath = os.path.join(out, f"test_{name}.png"); bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "human_test.blend"))

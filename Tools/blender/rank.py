"""Distant rank figure: the cast Soldier posed at attention, baked and decimated to one static mesh with three flat materials
(Rank_Skin, Rank_Cloth, Rank_Metal) that the browser build tints per army and per man.
  blender -b ArtSource/Characters/Soldier.blend --python Tools/blender/rank.py"""
import bpy, os, math
from mathutils import Matrix, Vector
here = os.path.dirname(os.path.abspath(__file__)); web = os.path.join(here, "../../Web/public/assets")
rig = bpy.data.objects["Soldier_Rig"]

def rot(name, axis, deg):
    pb = rig.pose.bones[name]; bpy.context.view_layer.update()
    h = rig.matrix_world @ pb.head; R = Matrix.Translation(h) @ Matrix.Rotation(math.radians(deg), 4, axis) @ Matrix.Translation(-h)
    pb.matrix = rig.matrix_world.inverted() @ R @ rig.matrix_world @ pb.matrix; bpy.context.view_layer.update()

def flat(name):
    """Lay a limb bone into the plane of the body: a man on the ground has his arms on the ground, not held out in front of him."""
    pb = rig.pose.bones[name]; bpy.context.view_layer.update(); h = rig.matrix_world @ pb.head; v = (rig.matrix_world @ pb.tail) - h
    t = Vector((v.x, 0, v.z)); t = t.normalized() * v.length if t.length > 1e-4 else Vector((0, 0, -v.length))
    R = Matrix.Translation(h) @ v.rotation_difference(t).to_matrix().to_4x4() @ Matrix.Translation(-h)
    pb.matrix = rig.matrix_world.inverted() @ R @ rig.matrix_world @ pb.matrix; bpy.context.view_layer.update()

# Blender axes: X = figure's left is +X?  MPFB faces -Y; arms lowered by rotating about Y.
def attention():
    rot("upperarm_l", "Y", 38); rot("upperarm_r", "Y", -38); rot("lowerarm_l", "X", -40); rot("lowerarm_r", "X", -20)
    rot("thigh_l", "Y", 4); rot("thigh_r", "Y", -4)
def at_ease():  # the second man in every file: weight on one leg, a hip dropped, the head turned to his neighbour
    attention(); rot("thigh_l", "Y", 7); rot("thigh_r", "X", -9); rot("calf_r", "X", 14); rot("spine_01", "Y", -3); rot("spine_03", "Z", 6); rot("neck_01", "Z", 14); rot("head", "Z", 12); rot("head", "X", 5)
# The fallen are exported upright and laid down by the game, so every limb is thrown within the plane of the body
# (about Y), and only a knee or the head leaves it.
def fallen_a():  # on his back: one arm flung out above the head, the other across, a knee drawn up, head rolled aside
    rot("upperarm_l", "Y", -62); rot("lowerarm_l", "Y", -48); rot("upperarm_r", "Y", -52); rot("lowerarm_r", "Y", 70)
    rot("thigh_l", "Y", 16); rot("thigh_r", "X", -13); rot("calf_r", "X", 26); rot("thigh_r", "Y", -9)
    rot("spine_02", "Y", 9); rot("neck_01", "Z", 34); rot("neck_01", "Y", -12)
def fallen_b():  # face down: an arm under the head, the other trailing, legs scissored, the back twisted
    rot("upperarm_l", "Y", 30); rot("lowerarm_l", "Y", 22); rot("upperarm_r", "Y", 74); rot("lowerarm_r", "Y", -96)
    rot("thigh_l", "Y", 24); rot("calf_l", "Y", -42); rot("thigh_r", "Y", -6)
    rot("spine_01", "Y", -10); rot("spine_02", "Y", -8); rot("neck_01", "Z", -40)

mats = {n: bpy.data.materials.new(n) for n in ("Rank_Skin", "Rank_Cloth", "Rank_Coat", "Rank_Metal", "Rank_Hair", "Rank_Leather")}
TARGET = {"Soldier": 320, "Soldier_Cuirass": 160, "Soldier_Helm": 110, "Soldier_Lower": 150, "Soldier_Wrap": 60, "Soldier_Quilt": 110, "Soldier_Girdle": 50, "Soldier_Sole_L": 14, "Soldier_Sole_R": 14, "Soldier_Straps_L": 16, "Soldier_Straps_R": 16, "Soldier_Bracer_L": 14, "Soldier_Bracer_R": 14, "Soldier_Belt": 24}
parts = [(n, m, 0) for n, m in (("Soldier", "Rank_Skin"), ("Soldier_Cuirass", "Rank_Metal"), ("Soldier_Helm", "Rank_Metal"), ("Soldier_Lower", "Rank_Cloth"), ("Soldier_Wrap", "Rank_Cloth"), ("Soldier_Quilt", "Rank_Coat"), ("Soldier_Girdle", "Rank_Cloth"), ("Soldier_Sole_L", "Rank_Leather"), ("Soldier_Sole_R", "Rank_Leather"), ("Soldier_Straps_L", "Rank_Leather"), ("Soldier_Straps_R", "Rank_Leather"), ("Soldier_Bracer_L", "Rank_Leather"), ("Soldier_Bracer_R", "Rank_Leather")) if n in bpy.data.objects]  # the coat under the corselet too: without it the ranks stood bare-shouldered in a metal band
def fallen_c():  # on his back, spread: both arms thrown wide, legs apart, the head back
    rot("upperarm_l", "Y", -14); rot("lowerarm_l", "Y", 18); rot("upperarm_r", "Y", 22); rot("lowerarm_r", "Y", -30)
    rot("thigh_l", "Y", 19); rot("thigh_r", "Y", -15); rot("calf_r", "Y", 24); rot("neck_01", "Z", -22); rot("spine_02", "Y", -7)

def fallen_d():  # face down, drawn in: both arms up by the head, one leg bent out to the side
    rot("upperarm_l", "Y", -70); rot("lowerarm_l", "Y", -64); rot("upperarm_r", "Y", 66); rot("lowerarm_r", "Y", 80)
    rot("thigh_l", "Y", 34); rot("calf_l", "Y", -70); rot("thigh_r", "Y", -3); rot("spine_01", "Y", 9); rot("neck_01", "Z", 30)

for MUL, FILE, POSE in ((1, "rank.glb", attention), (6, "rank_near.glb", attention), (1, "rank_b.glb", at_ease), (6, "rank_near_b.glb", at_ease), (6, "fallen_a.glb", fallen_a), (6, "fallen_b.glb", fallen_b), (6, "fallen_c.glb", fallen_c), (6, "fallen_d.glb", fallen_d)):
    for pb in rig.pose.bones: pb.matrix_basis.identity()
    bpy.context.view_layer.update(); POSE()
    if POSE not in (attention, at_ease):
        for sd in "lr":
            for bn in ("upperarm_", "lowerarm_", "hand_"): flat(bn + sd)
    dg = bpy.context.evaluated_depsgraph_get(); made = []
    for name, mat, ratio in parts:
        src = bpy.data.objects[name]
        for m in src.modifiers:
            if m.type == "SOLIDIFY": m.show_viewport = False
        for k in (src.data.shape_keys.key_blocks if src.data.shape_keys else []): k.value = 0
        dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(src.evaluated_get(dg), depsgraph=dg)
        o = bpy.data.objects.new("R_" + name, me); o.matrix_world = src.matrix_world; bpy.context.scene.collection.objects.link(o)
        me.materials.clear(); me.materials.append(mats[mat])
        for p in me.polygons: p.material_index = 0; p.use_smooth = True
        ratio = min(1.0, TARGET[name] * MUL / max(1, sum(len(p.vertices) - 2 for p in me.polygons)))
        if ratio < 1:
            d = o.modifiers.new("d", "DECIMATE"); d.ratio = ratio; bpy.context.view_layer.objects.active = o; bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.ops.object.modifier_apply(modifier="d")
        made.append(o)
    bpy.ops.object.select_all(action="DESELECT")
    for o in made: o.select_set(True)
    bpy.context.view_layer.objects.active = made[0]; bpy.ops.object.join(); r = made[0]; r.name = "Rank"; r.select_set(True)
    print("RANK tris", sum(len(p.vertices) - 2 for p in r.data.polygons), "z", min(v.co.z for v in r.data.vertices), max(v.co.z for v in r.data.vertices))
    bpy.ops.export_scene.gltf(filepath=os.path.join(web, FILE), export_format="GLB", use_selection=True, export_yup=True, export_skins=False, export_animations=False, export_morph=False)
    print("EXPORTED", os.path.getsize(os.path.join(web, FILE)))

    bpy.data.objects.remove(r)

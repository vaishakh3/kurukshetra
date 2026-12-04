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

# Blender axes: X = figure's left is +X?  MPFB faces -Y; arms lowered by rotating about Y.
rot("upperarm_l", "Y", 38); rot("upperarm_r", "Y", -38); rot("lowerarm_l", "X", -40); rot("lowerarm_r", "X", -20)
rot("thigh_l", "Y", 4); rot("thigh_r", "Y", -4)

mats = {n: bpy.data.materials.new(n) for n in ("Rank_Skin", "Rank_Cloth", "Rank_Metal", "Rank_Hair")}
TARGET = {"Soldier": 320, "Soldier_Cuirass": 160, "Soldier_Helm": 110, "Soldier_Lower": 150, "Soldier_Wrap": 60}
parts = [(n, m, 0) for n, m in (("Soldier", "Rank_Skin"), ("Soldier_Cuirass", "Rank_Metal"), ("Soldier_Helm", "Rank_Metal"), ("Soldier_Lower", "Rank_Cloth"), ("Soldier_Wrap", "Rank_Cloth"))]
for MUL, FILE in ((1, "rank.glb"), (6, "rank_near.glb")):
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

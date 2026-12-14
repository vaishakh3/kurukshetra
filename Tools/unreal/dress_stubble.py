"""Run import.sh dress_stubble.py after importing Stubble.glb."""
import unreal as u

assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
folder = "/Game/Kuru/Stubble"
name = "M_Straw"
if assets.does_asset_exist(folder + "/" + name):
    mat = assets.load_asset(folder + "/" + name)
    mel.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
mat.set_editor_property("used_with_instanced_static_meshes", True)
mat.set_editor_property("two_sided", True)
mat.set_editor_property("tangent_space_normal", False)
up = mel.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -300, 300)
up.set_editor_property("constant", u.LinearColor(0, 0, 1, 1))
assert mel.connect_material_property(up, "", u.MaterialProperty.MP_NORMAL)
rough = mel.create_material_expression(mat, u.MaterialExpressionConstant, -300, 150)
rough.set_editor_property("r", .92)
assert mel.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
paint = mel.create_material_expression(mat, u.MaterialExpressionVertexColor, -760, -230)
patch = mel.create_material_expression(mat, u.MaterialExpressionPerInstanceRandom, -1000, 0)
value = mel.create_material_expression(mat, u.MaterialExpressionLinearInterpolate, -740, 0)
value.set_editor_property("const_a", .64)
value.set_editor_property("const_b", 1.2)
assert mel.connect_material_expressions(patch, "", value, "Alpha")
colour = mel.create_material_expression(mat, u.MaterialExpressionMultiply, -300, -100)
assert mel.connect_material_expressions(paint, "", colour, "A")
assert mel.connect_material_expressions(value, "", colour, "B")
assert mel.connect_material_property(colour, "", u.MaterialProperty.MP_BASE_COLOR)
mel.recompile_material(mat)
assert assets.save_loaded_asset(mat, False)
for plant in ["Stubble", "Sheaf"]:
    mesh = assets.load_asset(folder + "/" + plant)
    mesh.set_material(0, mat)
    assert assets.save_loaded_asset(mesh, False)
    u.log(f"KURU_STRAW {plant}: {mesh.get_bounds().box_extent}")

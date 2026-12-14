"""Run import.sh dress_reeds.py after importing Reeds.glb."""
import unreal as u

assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
folder = "/Game/Kuru/Reeds/"
name = "M_Reed"
if assets.does_asset_exist(folder + name):
    mat = assets.load_asset(folder + name)
    mel.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder.rstrip("/"), u.Material, u.MaterialFactoryNew())
mat.set_editor_property("used_with_instanced_static_meshes", True)
mat.set_editor_property("two_sided", True)
paint = mel.create_material_expression(mat, u.MaterialExpressionVertexColor, -750, 0)
assert mel.connect_material_property(paint, "", u.MaterialProperty.MP_BASE_COLOR)
rough = mel.create_material_expression(mat, u.MaterialExpressionConstant, -300, 0)
rough.set_editor_property("r", .78)
assert mel.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)

# Keep the lens clear as the player crosses dense stands.
mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
depth = mel.create_material_expression(mat, u.MaterialExpressionPixelDepth, -750, 270)
fade = mel.create_material_expression(mat, u.MaterialExpressionMultiply, -300, 270)
fade.set_editor_property("const_b", .01)
mat.set_editor_property("opacity_mask_clip_value", .95)
assert mel.connect_material_expressions(depth, "", fade, "A")
assert mel.connect_material_property(fade, "", u.MaterialProperty.MP_OPACITY_MASK)
mel.recompile_material(mat)
assert assets.save_loaded_asset(mat, False)
for plant in ["Rush", "Bulrush", "Crossing", "Shoal"]:
    mesh = assets.load_asset(folder + plant)
    mesh.set_material(0, mat)
    assert assets.save_loaded_asset(mesh, False)
    u.log(f"KURU_REEDS {plant}: {mesh.get_bounds().box_extent}")

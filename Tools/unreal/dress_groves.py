"""After import_assets.py Groves, reuse the field's leafy sprig for the canopy tips."""
import unreal as u

assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
folder = "/Game/Kuru/Groves"
if assets.does_asset_exist(folder + "/M_Canopy"):
    mat = assets.load_asset(folder + "/M_Canopy")
    mel.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_Canopy", folder, u.Material, u.MaterialFactoryNew())
mat.set_editor_property("two_sided", True)
mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
mat.set_editor_property("opacity_mask_clip_value", .23)
mat.set_editor_property("tangent_space_normal", False)
mel.set_material_usage(mat, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
vc = mel.create_material_expression(mat, u.MaterialExpressionVertexColor, -800, -170)
leaf = mel.create_material_expression(mat, u.MaterialExpressionTextureSample, -800, 110)
texture = assets.load_asset("/Game/Kuru/world_d01/world_d01_texture_3")
assert texture
leaf.set_editor_property("texture", texture)
mask = mel.create_material_expression(mat, u.MaterialExpressionMax, -400, 140)
assert mel.connect_material_expressions(vc, "A", mask, "A")
assert mel.connect_material_expressions(leaf, "A", mask, "B")
assert mel.connect_material_property(mask, "", u.MaterialProperty.MP_OPACITY_MASK)
assert mel.connect_material_property(vc, "", u.MaterialProperty.MP_BASE_COLOR)
normal = mel.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -400, 370)
normal.set_editor_property("constant", u.LinearColor(0, 0, 1, 1))
assert mel.connect_material_property(normal, "", u.MaterialProperty.MP_NORMAL)
rough = mel.create_material_expression(mat, u.MaterialExpressionConstant, -400, 540)
rough.set_editor_property("r", .93)
assert mel.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(mat)
assert assets.save_loaded_asset(mat, False)
for name in ("Banyan", "Neem"):
    mesh = assets.load_asset("/Game/Kuru/Groves/" + name)
    assert mesh and 300 < mesh.get_bounds().box_extent.z < 950
    mesh.set_material(0, mat)
    assert assets.save_loaded_asset(mesh, False)
    u.log(f"KURU_GROVE {name}: {mesh.get_bounds().box_extent}")

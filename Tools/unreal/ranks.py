"""After import_assets.py rank rank_b (the rank.py GLBs need no texture conversion)."""
import unreal as u

assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
folder = "/Game/Kuru/rank"


def surface(slot, rgb, rough, metal=0):
    name = "M_" + slot
    path = folder + "/" + name
    if assets.does_asset_exist(path):
        mat = assets.load_asset(path)
        mel.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    colour = mel.create_material_expression(mat, u.MaterialExpressionVectorParameter, -760, -100)
    colour.set_editor_property("parameter_name", "Dye")
    colour.set_editor_property("default_value", u.LinearColor(*rgb, 1))
    variation = mel.create_material_expression(mat, u.MaterialExpressionPerInstanceRandom, -960, 130)
    brightness = mel.create_material_expression(mat, u.MaterialExpressionLinearInterpolate, -640, 120)
    brightness.set_editor_property("const_a", .58)
    brightness.set_editor_property("const_b", 1.12)
    assert mel.connect_material_expressions(variation, "", brightness, "Alpha")
    base = mel.create_material_expression(mat, u.MaterialExpressionMultiply, -360, 0)
    assert mel.connect_material_expressions(colour, "", base, "A")
    assert mel.connect_material_expressions(brightness, "", base, "B")
    assert mel.connect_material_property(base, "", u.MaterialProperty.MP_BASE_COLOR)
    for i, (prop, value) in enumerate(((u.MaterialProperty.MP_ROUGHNESS, rough),
                                       (u.MaterialProperty.MP_METALLIC, metal))):
        node = mel.create_material_expression(mat, u.MaterialExpressionConstant, -360, 130+i*110)
        node.set_editor_property("r", float(value))
        assert mel.connect_material_property(node, "", prop)
    mel.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
    return mat


materials = {
    "Skin": surface("Skin", (.23,.101,.046), .59),
    "Metal": surface("Metal", (.35,.26,.16), .43, .74),
    "Cloth": surface("Cloth", (.63,.46,.26), .89),
    "Coat": surface("Coat", (.106,.042,.024), .72),
    "Leather": surface("Leather", (.073,.03,.015), .54),
}
for name in ("rank", "rank_b"):
    mesh = assets.load_asset("/Game/Kuru/" + name + "/" + name)
    for i, slot in enumerate(mesh.get_editor_property("static_materials")):
        key = slot.get_editor_property("material_interface").get_name().split("_")[-1]
        mesh.set_material(i, materials[key])
    assert assets.save_loaded_asset(mesh, False)

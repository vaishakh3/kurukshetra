# Eye materials: Unreal's glTF import gives the eyeball a translucent clear-coat parent that draws the transparent
# cornea shell as a solid surface over the iris. Re-parent them to a masked material that cuts that shell away.
#   Tools/unreal/import.sh fix_eyes.py
import unreal
tools = unreal.AssetToolsHelpers.get_asset_tools(); mel = unreal.MaterialEditingLibrary; eal = unreal.EditorAssetLibrary
if eal.does_asset_exist("/Game/Kuru/Core/M_Eye"): eal.delete_asset("/Game/Kuru/Core/M_Eye")
m = tools.create_asset("M_Eye", "/Game/Kuru/Core", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED); m.set_editor_property("two_sided", False)
t = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -500, 0); t.set_editor_property("parameter_name", "BaseColorTexture")
mel.connect_material_property(t, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(t, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -250, 300); r.set_editor_property("r", 0.3)
mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(m); eal.save_asset("/Game/Kuru/Core/M_Eye")
n = 0
for a in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path("/Game/Kuru", recursive=True):
    if "high-poly" not in str(a.asset_name) or str(a.asset_class_path.asset_name) != "MaterialInstanceConstant": continue
    mi = a.get_asset(); tex = mel.get_material_instance_texture_parameter_value(mi, "BaseColorTexture")
    mel.set_material_instance_parent(mi, m)
    if tex: mel.set_material_instance_texture_parameter_value(mi, "BaseColorTexture", tex)
    mel.update_material_instance(mi); eal.save_loaded_asset(mi); n += 1
unreal.log("KURU_EYE done, %d changed" % n)

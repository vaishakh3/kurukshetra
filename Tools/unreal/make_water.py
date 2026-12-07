# Still water for the lake of Day 18 and the aftermath: a dark, smooth surface that takes the sky (/Game/Kuru/Core/M_Water).
import unreal
tools = unreal.AssetToolsHelpers.get_asset_tools(); mel = unreal.MaterialEditingLibrary; eal = unreal.EditorAssetLibrary
if eal.does_asset_exist("/Game/Kuru/Core/M_Water"): eal.delete_asset("/Game/Kuru/Core/M_Water")
m = tools.create_asset("M_Water", "/Game/Kuru/Core", unreal.Material, unreal.MaterialFactoryNew())
c = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 0); c.set_editor_property("parameter_name", "Color"); c.set_editor_property("default_value", unreal.LinearColor(0.02, 0.035, 0.04, 1))
mel.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
for v, p in ((0.55, unreal.MaterialProperty.MP_METALLIC), (0.05, unreal.MaterialProperty.MP_ROUGHNESS), (1.0, unreal.MaterialProperty.MP_SPECULAR)):
    k = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -250, 200); k.set_editor_property("r", v); mel.connect_material_property(k, "", p)
mel.recompile_material(m); eal.save_asset("/Game/Kuru/Core/M_Water")
unreal.log("KURU_WATER done")

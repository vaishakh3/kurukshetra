# Creates the few engine-side materials the runtime needs (/Game/Kuru/Core).
#   UnrealEditor-Cmd Kurukshetra.uproject -run=pythonscript -script="Tools/unreal/make_materials.py"
import unreal
tools = unreal.AssetToolsHelpers.get_asset_tools(); mel = unreal.MaterialEditingLibrary
if unreal.EditorAssetLibrary.does_asset_exist("/Game/Kuru/Core/M_Flat"): unreal.EditorAssetLibrary.delete_asset("/Game/Kuru/Core/M_Flat")
m = tools.create_asset("M_Flat", "/Game/Kuru/Core", unreal.Material, unreal.MaterialFactoryNew())
c = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 0); c.set_editor_property("parameter_name", "Color"); c.set_editor_property("default_value", unreal.LinearColor(0.2, 0.15, 0.1, 1))
# break the flat colour up with large soft world-space noise so ground and cloth are not one tone
n = mel.create_material_expression(m, unreal.MaterialExpressionNoise, -700, 250); n.set_editor_property("scale", 0.004); n.set_editor_property("tiling", False); n.set_editor_property("levels", 4); n.set_editor_property("output_min", 0.72); n.set_editor_property("output_max", 1.12)
mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, 100)
mel.connect_material_expressions(c, "", mul, "A"); mel.connect_material_expressions(n, "", mul, "B")
mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -250, 300); r.set_editor_property("r", 0.92)
mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(m)
unreal.EditorAssetLibrary.save_asset("/Game/Kuru/Core/M_Flat")
unreal.log("KURU_MATERIALS done")

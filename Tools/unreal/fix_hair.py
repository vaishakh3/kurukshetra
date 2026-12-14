# Hair, long hair and lashes: Unreal's glTF import makes them translucent, which draws them unlit-looking and flat black
# with no depth sorting. Re-parent them to a masked, two-sided, lit material with dithered edges.
#   Tools/unreal/import.sh fix_hair.py
import unreal
tools = unreal.AssetToolsHelpers.get_asset_tools(); mel = unreal.MaterialEditingLibrary; eal = unreal.EditorAssetLibrary
if eal.does_asset_exist("/Game/Kuru/Core/M_Hair"): eal.delete_asset("/Game/Kuru/Core/M_Hair")
m = tools.create_asset("M_Hair", "/Game/Kuru/Core", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED); m.set_editor_property("two_sided", True)
t = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0); t.set_editor_property("parameter_name", "BaseColorTexture")
f = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -700, 250); f.set_editor_property("parameter_name", "BaseColorFactor"); f.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
dk = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -700, 450); dk.set_editor_property("r", 0.42)  # the field exposure lifts dark hair to grey-brown
mul0 = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -550, 300); mel.connect_material_expressions(f, "", mul0, "A"); mel.connect_material_expressions(dk, "", mul0, "B")
mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -450, 100)
pw = mel.create_material_expression(m, unreal.MaterialExpressionPower, -560, 60); ex = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -700, 150); ex.set_editor_property("r", 1.6)
mel.connect_material_expressions(t, "RGB", pw, "Base"); mel.connect_material_expressions(ex, "", pw, "Exp")
gn = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -500, 60); g = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -620, 200); g.set_editor_property("r", 2.4)
mel.connect_material_expressions(pw, "", gn, "A"); mel.connect_material_expressions(g, "", gn, "B")
mel.connect_material_expressions(gn, "", mul, "A"); mel.connect_material_expressions(mul0, "", mul, "B")
mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(t, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
m.set_editor_property("dither_opacity_mask", True); m.set_editor_property("opacity_mask_clip_value", 0.33)
r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -250, 500); r.set_editor_property("r", 0.48)
mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
sp = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -250, 600); sp.set_editor_property("r", 0.45)
mel.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)
mel.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)  # brows, moustaches and short hair are skinned with the body
mel.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_MORPH_TARGETS)
mel.recompile_material(m); eal.save_asset("/Game/Kuru/Core/M_Hair")
n = 0
opaque = unreal.load_object(None, "/Interchange/gltf/MaterialInstances/MI_Default_Opaque_DS.MI_Default_Opaque_DS"); assert opaque
for a in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path("/Game/Kuru", recursive=True):
    name = str(a.asset_name)
    if str(a.asset_class_path.asset_name) != "MaterialInstanceConstant" or "high-poly" in name: continue
    mi = a.get_asset(); p = mi.get_editor_property("parent")
    if not p or ("Blend" not in p.get_name() and p.get_name() != "M_Hair"): continue
    if not any(k in name.lower() for k in ("hair", "long", "lash", "brow", "beard", "mous", "short", "bob", "pony", "afro", "braid")):
        if "teeth" in name or "tongue" in name:  # opaque, not see-through
            mel.set_material_instance_parent(mi, opaque); mel.update_material_instance(mi); eal.save_loaded_asset(mi); n += 1
        else: unreal.log("KURU_HAIR skipped %s (%s)" % (name, p.get_name()))
        continue
    tex = mel.get_material_instance_texture_parameter_value(mi, "BaseColorTexture")
    col = mel.get_material_instance_vector_parameter_value(mi, "BaseColorFactor")
    mel.set_material_instance_parent(mi, m)
    if tex: mel.set_material_instance_texture_parameter_value(mi, "BaseColorTexture", tex)
    mel.set_material_instance_vector_parameter_value(mi, "BaseColorFactor", col)
    mel.update_material_instance(mi); eal.save_loaded_asset(mi); n += 1
unreal.log("KURU_HAIR done, %d changed" % n)

"""Run with import.sh dress_skin.py [verify] after glTF cast import."""
import sys
import unreal as u

assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
folder = "/Game/Kuru/Core"
path = folder + "/M_Skin"
verify = "verify" in sys.argv
slots = {
    "BaseColorTexture": ("D", u.MaterialSamplerType.SAMPLERTYPE_COLOR),
    "MetallicRoughnessTexture": ("R", u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
    "NormalTexture": ("N", u.MaterialSamplerType.SAMPLERTYPE_NORMAL),
}


def cast():
    registry = u.AssetRegistryHelpers.get_asset_registry()
    for item in registry.get_assets_by_path("/Game/Kuru", recursive=True):
        name = str(item.asset_name)
        if not name.endswith("_body") or str(item.asset_class_path.asset_name) != "MaterialInstanceConstant":
            continue
        instance = item.get_asset()
        maps = {}
        for key, (suffix, _) in slots.items():
            tex = mel.get_material_instance_texture_parameter_value(instance, key)
            assert tex and tex.get_name() == name[:-5] + "_Skin_" + suffix, (name, key, tex)
            assert tex.get_editor_property("srgb") == (suffix == "D"), tex
            maps[key] = tex
        yield instance, maps


def build(mat, defaults):
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_PREINTEGRATED_SKIN)
    mat.set_editor_property("two_sided", True)

    def node(cls, x, y, **values):
        result = mel.create_material_expression(mat, cls, x, y)
        for key, val in values.items():
            result.set_editor_property(key, val)
        return result

    samples = {}
    for index, (name, (_, sampler)) in enumerate(slots.items()):
        samples[name] = node(u.MaterialExpressionTextureSampleParameter2D, -950, index * 430,
                             parameter_name=name, texture=defaults[name], sampler_type=sampler)

    def output(src, prop):
        assert mel.connect_material_property(src, "", prop)

    def transform(key, channel, y, kind, code):
        arg = u.CustomInput()
        arg.set_editor_property("input_name", "Value")
        expression = node(u.MaterialExpressionCustom, -460, y, code=code, inputs=[arg], output_type=kind)
        assert mel.connect_material_expressions(samples[key], channel, expression, "Value")
        return expression

    rgb = u.CustomMaterialOutputType.CMOT_FLOAT3
    scalar = u.CustomMaterialOutputType.CMOT_FLOAT1
    mp = u.MaterialProperty
    # Divide the original colour between diffuse reflection and warm transmission.
    output(transform("BaseColorTexture", "RGB", -130, rgb,
                     "return Value * float3(.87,.92,.94);"), mp.MP_BASE_COLOR)
    output(transform("BaseColorTexture", "RGB", 90, rgb,
                     "return Value * float3(.24,.13,.095);"), mp.MP_SUBSURFACE_COLOR)
    output(node(u.MaterialExpressionConstant, -270, 285, r=.56), mp.MP_OPACITY)
    output(node(u.MaterialExpressionConstant, -270, 430, r=.35), mp.MP_SPECULAR)
    output(transform("MetallicRoughnessTexture", "G", 620, scalar,
                     "return clamp(.94 * Value, .38, .82);"), mp.MP_ROUGHNESS)
    output(transform("NormalTexture", "RGB", 880, rgb,
                     "return normalize(float3(Value.xy * .83, Value.z));"), mp.MP_NORMAL)
    mel.set_material_usage(mat, u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    mel.set_material_usage(mat, u.MaterialUsage.MATUSAGE_MORPH_TARGETS)
    mel.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)


bodies = sorted(cast(), key=lambda entry: entry[0].get_path_name())
assert bodies
parent = assets.load_asset(path) if assets.does_asset_exist(path) else None
if not verify:
    if not parent:
        parent = u.AssetToolsHelpers.get_asset_tools().create_asset(
            "M_Skin", folder, u.Material, u.MaterialFactoryNew())
    build(parent, bodies[0][1])
    for instance, maps in bodies:
        if instance.get_editor_property("parent") == parent:
            continue
        mel.set_material_instance_parent(instance, parent)
        for name, texture in maps.items():
            mel.set_material_instance_texture_parameter_value(instance, name, texture)
        mel.update_material_instance(instance)
        for name, texture in maps.items():
            assert mel.get_material_instance_texture_parameter_value(instance, name) == texture
        assert assets.save_loaded_asset(instance, False)
assert parent and all(instance.get_editor_property("parent") == parent for instance, _ in bodies)
u.log("KURU_SKIN checked %d cast members" % len(bodies))

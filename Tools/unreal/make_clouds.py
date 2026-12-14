"""After cloud_sheet.py, run Tools/unreal/import.sh make_clouds.py."""
from pathlib import Path
import unreal as u

assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
mel = u.MaterialEditingLibrary
folder = "/Game/Kuru/Core"
src = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Intermediate/KuruGlb/CloudSheet.png"
if src.exists():
    task = u.AssetImportTask()
    task.filename = str(src)
    task.destination_path = folder
    task.automated = task.replace_existing = True
    tools.import_asset_tasks([task])
    assert task.get_objects()
sheet = assets.load_asset(folder + "/CloudSheet")
assert sheet, "Run cloud_sheet.py first"
sheet.set_editor_property("srgb", False)
sheet.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS)
assert assets.save_loaded_asset(sheet, False)
path = folder + "/M_Clouds"
if assets.does_asset_exist(path):
    mat = assets.load_asset(path)
    mel.delete_all_material_expressions(mat)
else:
    mat = tools.create_asset("M_Clouds", folder, u.Material, u.MaterialFactoryNew())
mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("two_sided", True)
mat.set_editor_property("use_translucency_vertex_fog", False)


def expression(cls, x, y, **props):
    node = mel.create_material_expression(mat, cls, x, y)
    for key, value in props.items():
        node.set_editor_property(key, value)
    return node


def custom(x, y, kind, code, **inputs):
    args = []
    for name in inputs:
        arg = u.CustomInput()
        arg.set_editor_property("input_name", name)
        args.append(arg)
    node = expression(u.MaterialExpressionCustom, x, y, inputs=args, output_type=kind, code=code)
    for name, src in inputs.items():
        assert mel.connect_material_expressions(src, "", node, name)
    return node


kind = u.CustomMaterialOutputType
position = expression(u.MaterialExpressionWorldPosition, -1600, 0)
wind = expression(u.MaterialExpressionTime, -1600, 200)
eye = expression(u.MaterialExpressionCameraVectorWS, -850, 450)
sun = expression(u.MaterialExpressionVectorParameter, -850, -240, parameter_name="Sun",
                 default_value=u.LinearColor(1, .66, .4, 1))
uv = custom(-1260, 0, kind.CMOT_FLOAT2,
            "return (Pos.xy - Seconds*float2(480.,90.))/740000. + float2(.14,.23);",
            Pos=position, Seconds=wind)
sample = expression(u.MaterialExpressionTextureSample, -900, 0, texture=sheet,
                    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
assert mel.connect_material_expressions(uv, "", sample, "UVs")
color = custom(-430, -100, kind.CMOT_FLOAT3, """
float forwardLight = pow(saturate(dot(-Eye, normalize(float3(.75,.45,.24)))), 12);
float3 ambient = float3(.24,.30,.41) * Sun.r;
float3 rim = Sun * (.55 + .92 * forwardLight) * (.18 + 1.42 * Bank.g);
return ambient + rim;
""", Bank=sample, Eye=eye, Sun=sun)
opacity = custom(-430, 320, kind.CMOT_FLOAT1, """
float horizon = smoothstep(.036,.21,-Eye.z);
return horizon * (.65 * smoothstep(0,.78,Bank.r) + .27 * Bank.b);
""", Bank=sample, Eye=eye)
assert mel.connect_material_property(color, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
assert mel.connect_material_property(opacity, "", u.MaterialProperty.MP_OPACITY)
mel.recompile_material(mat)
assert assets.save_loaded_asset(mat, False)
u.log("KURU_CLOUDS done")

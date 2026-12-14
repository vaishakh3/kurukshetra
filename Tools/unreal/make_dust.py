"""Run import.sh make_dust.py. A soft airborne earth particle with no external textures."""
import unreal as u

assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
folder = "/Game/Kuru/Core"
path = folder + "/M_Dust"
if assets.does_asset_exist(path):
    mat = assets.load_asset(path)
    mel.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_Dust", folder, u.Material, u.MaterialFactoryNew())
mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("two_sided", True)


def expression(cls, x, y, **props):
    node = mel.create_material_expression(mat, cls, x, y)
    for key, value in props.items():
        node.set_editor_property(key, value)
    return node


tone = expression(u.MaterialExpressionVectorParameter, -320, -210, parameter_name="Loam",
                  default_value=u.LinearColor(.51, .32, .15, 1))
assert mel.connect_material_property(tone, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
uv = expression(u.MaterialExpressionTextureCoordinate, -1050, 0)
state = expression(u.MaterialExpressionVectorParameter, -1050, 220, parameter_name="Drift",
                   default_value=u.LinearColor(0, 0, 0, 0))
args = []
for name in ["Coord", "Drift"]:
    arg = u.CustomInput()
    arg.set_editor_property("input_name", name)
    args.append(arg)
cloud = expression(u.MaterialExpressionCustom, -760, 0, inputs=args,
                   output_type=u.CustomMaterialOutputType.CMOT_FLOAT1, code="""
float2 q = (Coord-.5)*2;
float2 p = q*2.1 + Drift.y + Drift.z*float2(.35,.85);
float sum = 0, weight = .55;
[unroll] for (int j=0; j<4; ++j) {
    float2 cell = floor(p), f = frac(p);
    f = f*f*(3-2*f);
    float4 h = dot(cell,float2(1,57)) + float4(0,1,57,58);
    h = frac(h * .1031);
    h *= h + 33.33;
    h = frac(h*(h+h));
    sum += weight * lerp(lerp(h.x,h.y,f.x), lerp(h.z,h.w,f.x), f.y);
    p = float2(1.73*p.x - 1.17*p.y, 1.17*p.x + 1.73*p.y);
    weight *= .51;
}
return saturate(sum*1.42-.16) * pow(saturate(1-dot(q,q)),2) * Drift.x;
""")
assert mel.connect_material_expressions(uv, "", cloud, "Coord")
assert mel.connect_material_expressions(state, "", cloud, "Drift")
fade = expression(u.MaterialExpressionDepthFade, -320, 0, fade_distance_default=22.)
assert mel.connect_material_expressions(cloud, "", fade, "Opacity")
assert mel.connect_material_property(fade, "", u.MaterialProperty.MP_OPACITY)
mel.recompile_material(mat)
assert assets.save_loaded_asset(mat, False)
u.log("KURU_DUST done")

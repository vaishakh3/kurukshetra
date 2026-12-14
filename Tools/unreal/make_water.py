"""Day 18: still lake, shallow silt at the margin and a grazing sky reflection."""
import unreal as u

assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
folder = "/Game/Kuru/Core"
path = folder + "/M_Water"
if assets.does_asset_exist(path):
    mat = assets.load_asset(path)
    mel.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_Water", folder, u.Material, u.MaterialFactoryNew())
mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
mat.set_editor_property("tangent_space_normal", False)
world = mel.create_material_expression(mat, u.MaterialExpressionWorldPosition, -900, 0)
eye = mel.create_material_expression(mat, u.MaterialExpressionCameraVectorWS, -900, 240)
wake = mel.create_material_expression(mat, u.MaterialExpressionVectorParameter, -900, 480)
wake.set_editor_property("parameter_name", "Wake")
wake.set_editor_property("default_value", u.LinearColor(0, 0, 0, 0))


def channel(prop, y, kind, code, view=False):
    node = mel.create_material_expression(mat, u.MaterialExpressionCustom, -460, y)
    inputs = {"WP": world}
    if view:
        inputs["ViewDir"] = eye
    if "Wake" in code:
        inputs["Wake"] = wake
    args = []
    for name in inputs:
        arg = u.CustomInput()
        arg.set_editor_property("input_name", name)
        args.append(arg)
    node.set_editor_property("inputs", args)
    node.set_editor_property("output_type", kind)
    node.set_editor_property("code", "float2 p = WP.xy * .01;\n" + code)
    for name, src in inputs.items():
        assert mel.connect_material_expressions(src, "", node, name)
    assert mel.connect_material_property(node, "", prop)


scalar = u.CustomMaterialOutputType.CMOT_FLOAT1
rgb = u.CustomMaterialOutputType.CMOT_FLOAT3
prop = u.MaterialProperty
# The sheet is centred 118 m west and 20 m south of D18Shore.
margin = """
float bank = 117.9 - length(p - float2(-244,70))
    + 1.35*sin(.41*p.y + .23*p.x) + .45*sin(1.6*p.y - .32*p.x)
    + .12*cos(5.3*p.y + 2.2*p.x);
"""
wave = """
float swell = sin(2.1*p.y + .73*p.x) + .4*cos(4.7*p.x - .4*p.y);
float ripple = sin(p.x*16 + p.y*4 + 2*swell) * cos(8*p.y - 3*p.x + swell);
float fine = sin(41*p.x + 17*p.y + 3*swell) * cos(23*p.y - 8*p.x);
float nearK = saturate(1 - length(fwidth(p))*7);
float slope = .007*swell + .026*ripple*nearK + .012*fine*nearK*nearK;
float2 delta = p - Wake.xy;
float radius = max(.01, length(delta));
float crest = Wake.z - radius + .022*swell;
float ring = sin(crest*13)*smoothstep(0,.38,crest)*(1-smoothstep(.4,2.2,crest));
ring *= .16*(1-smoothstep(2,5,Wake.z))*smoothstep(0,.3,Wake.z);
"""
channel(prop.MP_OPACITY_MASK, 0, scalar, margin + "return step(0, bank);")
channel(prop.MP_BASE_COLOR, 180, rgb, margin + """
return lerp(float3(.126,.082,.042), float3(.021,.052,.047), smoothstep(0,3,bank));
""")
channel(prop.MP_NORMAL, 360, rgb, wave + """
return normalize(float3(float2(slope, .005*swell - .45*slope) + ring*delta/radius, 1));
""")
channel(prop.MP_EMISSIVE_COLOR, 540, rgb, wave + """
float graze = pow(1-saturate(ViewDir.z + slope + ring*dot(ViewDir.xy,delta/radius)), 3);
return lerp(float3(.14,.19,.20), float3(.62,.48,.32), graze) * graze * .54;
""", view=True)
channel(prop.MP_ROUGHNESS, 720, scalar, margin + "return lerp(.33,.108,smoothstep(0,2,bank));")
mel.recompile_material(mat)
assert assets.save_loaded_asset(mat, False)
u.log("KURU_WATER done")

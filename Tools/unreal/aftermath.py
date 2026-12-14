"""Run import.sh aftermath.py after importing Hall.glb."""
import unreal as u

mel = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary
folder = "/Game/Kuru/Hall"


def material(name):
    if assets.does_asset_exist(folder + "/" + name):
        mat = assets.load_asset(folder + "/" + name)
        mel.delete_all_material_expressions(mat)
        return mat
    return u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())


def color(mat, rgb, prop):
    node = mel.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -400, 0)
    node.set_editor_property("constant", u.LinearColor(*rgb, 1))
    mel.connect_material_property(node, "", prop)


def instanced(mat):
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    mel.recompile_material(mat)
    assets.save_loaded_asset(mat, False)


# Imported glTF parents do not ship the instanced vertex factory permutations.
surfaces = {}
for name, metallic, rough in [
    ("Teak", 0, .48), ("Lac", 0, .34), ("BellMetal", .82, .37),
    ("Madder", 0, .87), ("Basalt", 0, .62), ("Kohl", 0, .8),
]:
    mat = material("M_" + name)
    if name == "Kohl":
        color(mat, (.019, .014, .012), u.MaterialProperty.MP_BASE_COLOR)
    else:
        grain = mel.create_material_expression(mat, u.MaterialExpressionTextureSample, -490, -100)
        grain.set_editor_property("texture", assets.load_asset(folder + "/" + name + "_Grain"))
        assert mel.connect_material_property(grain, "RGB", u.MaterialProperty.MP_BASE_COLOR)
    for row, (prop, value) in enumerate(((u.MaterialProperty.MP_METALLIC, metallic),
                                         (u.MaterialProperty.MP_ROUGHNESS, rough))):
        node = mel.create_material_expression(mat, u.MaterialExpressionConstant, -300, 180+row*130)
        node.set_editor_property("r", float(value))
        mel.connect_material_property(node, "", prop)
    instanced(mat)
    surfaces[name] = mat

for path in assets.list_assets(folder):
    mesh = assets.load_asset(path.split(".")[0])
    if not isinstance(mesh, u.StaticMesh) or mesh.get_name() == "Wick":
        continue
    for i, slot in enumerate(mesh.get_editor_property("static_materials")):
        name = slot.get_editor_property("material_interface").get_name().split("_")[-1]
        mesh.set_material(i, surfaces[name])
    assets.save_loaded_asset(mesh, False)

wick = material("M_Wick")
wick.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
color(wick, (55, 18, 2.2), u.MaterialProperty.MP_EMISSIVE_COLOR)
instanced(wick)
mesh = assets.load_asset(folder + "/Wick")
mesh.set_material(0, wick)
assets.save_loaded_asset(mesh, False)

ash = material("M_Ash")
ash.set_editor_property("material_domain", u.MaterialDomain.MD_DEFERRED_DECAL)
ash.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
color(ash, (.016, .013, .012), u.MaterialProperty.MP_BASE_COLOR)
uv = mel.create_material_expression(ash, u.MaterialExpressionTextureCoordinate, -850, 300)
fade = mel.create_material_expression(ash, u.MaterialExpressionCustom, -420, 300)
arg = u.CustomInput()
arg.set_editor_property("input_name", "UV")
fade.set_editor_property("inputs", [arg])
fade.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT1)
fade.set_editor_property("code", """
float2 q = 2*UV.xy - 1;
float2 p = q * 4;
float f = 0;
for (int j = 0; j < 5; ++j) {
    float2 cell = floor(p);
    float2 w = smoothstep(0, 1, frac(p));
    float4 v = frac(sin(dot(cell,float2(19.4,73.7)) + float4(0,19.4,73.7,93.1))*437.5);
    f += (lerp(lerp(v.x,v.y,w.x),lerp(v.z,v.w,w.x),w.y)-.5)/(1+j);
    p = float2(1.6*p.x+1.3*p.y,1.6*p.y-1.3*p.x);
}
return saturate(.76+f*.45)*(1-smoothstep(.38,.95,length(q)+.41*f))*(1-smoothstep(.83,1,length(q)));
""")
mel.connect_material_expressions(uv, "", fade, "UV")
mel.connect_material_property(fade, "", u.MaterialProperty.MP_OPACITY)
mel.recompile_material(ash)
assets.save_loaded_asset(ash, False)

# Gives the imported scenery its engine-side ground material: the browser build's earth, with its painted vertex colour
# and the same three-scale sampling that hides the tiling.   Tools/unreal/import.sh dress_world.py world_d01
import sys, unreal
name = ([a for a in sys.argv[1:] if not a.startswith("-")] or ["world_d01"])[0]
eal = unreal.EditorAssetLibrary; mel = unreal.MaterialEditingLibrary; tools = unreal.AssetToolsHelpers.get_asset_tools()
folder = "/Game/Kuru/" + name
vcm = None
for path in eal.list_assets(folder, recursive=True):
    mesh = eal.load_asset(path)
    # companies of men carry their colours per vertex
    if isinstance(mesh, unreal.StaticMesh) and "_VC" in mesh.get_name():
        if not vcm:
            if eal.does_asset_exist(folder + "/M_VertexColour"): eal.delete_asset(folder + "/M_VertexColour")
            vcm = tools.create_asset("M_VertexColour", folder, unreal.Material, unreal.MaterialFactoryNew()); vcm.set_editor_property("two_sided", True)
            v = mel.create_material_expression(vcm, unreal.MaterialExpressionVertexColor, -400, 0); mel.connect_material_property(v, "", unreal.MaterialProperty.MP_BASE_COLOR)
            r = mel.create_material_expression(vcm, unreal.MaterialExpressionConstant, -400, 300); r.set_editor_property("r", 0.75); mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
            mel.recompile_material(vcm); eal.save_asset(folder + "/M_VertexColour")
        mesh.set_material(0, vcm); eal.save_asset(path); unreal.log("KURU_DRESS %s -> M_VertexColour" % mesh.get_name()); continue
    if not isinstance(mesh, unreal.StaticMesh) or "Ground" not in mesh.get_name(): continue
    src = mesh.get_material(0); tex = {}
    if isinstance(src, unreal.MaterialInstanceConstant):
        for p in mel.get_texture_parameter_names(src.get_base_material()):
            t = mel.get_material_instance_texture_parameter_value(src, p)
            if t: tex[str(p)] = t
    unreal.log("KURU_DRESS %s textures %s" % (mesh.get_name(), {k: v.get_name() for k, v in tex.items()}))
    base = next((v for k, v in tex.items() if "base" in k.lower() or "diffuse" in k.lower()), None); norm = next((v for k, v in tex.items() if "normal" in k.lower()), None)
    if not base: continue
    mname = "M_" + mesh.get_name()
    if eal.does_asset_exist(folder + "/" + mname): eal.delete_asset(folder + "/" + mname)
    m = tools.create_asset(mname, folder, unreal.Material, unreal.MaterialFactoryNew())
    wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1400, 0)
    to = mel.create_material_expression(m, unreal.MaterialExpressionTextureObject, -1400, 200); to.set_editor_property("texture", base)
    vc = mel.create_material_expression(m, unreal.MaterialExpressionVertexColor, -1400, 400)
    pd = mel.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -1400, 600)
    cu = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -900, 100)
    ins = []
    for n in ("WP", "Tex", "VC", "Depth"):
        i = unreal.CustomInput(); i.set_editor_property("input_name", n); ins.append(i)
    cu.set_editor_property("inputs", ins); cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    cu.set_editor_property("code", """float2 a = WP.xy / 320.0;
float2 b = float2(0.80 * a.x - 0.60 * a.y, 0.60 * a.x + 0.80 * a.y) * 0.173 + 0.37;
float2 c = float2(0.28 * a.x + 0.96 * a.y, -0.96 * a.x + 0.28 * a.y) * 0.031 + 0.11;
float gd = saturate(Depth / 6000.0);
float3 ta = Texture2DSample(Tex, TexSampler, a).rgb, tb = Texture2DSample(Tex, TexSampler, b).rgb, tc = Texture2DSample(Tex, TexSampler, c).rgb;
float3 nearC = ta * (0.55 + 0.9 * tb.g); float3 farC = lerp(tb, dot(tb, 0.333).xxx, 0.3) * 1.05;
return VC.rgb * lerp(nearC, farC, gd) * (0.62 + 0.62 * tc.g) * 1.25;""")
    mel.connect_material_expressions(wp, "", cu, "WP"); mel.connect_material_expressions(to, "", cu, "Tex"); mel.connect_material_expressions(vc, "", cu, "VC"); mel.connect_material_expressions(pd, "", cu, "Depth")
    mel.connect_material_property(cu, "", unreal.MaterialProperty.MP_BASE_COLOR)
    r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 400); r.set_editor_property("r", 0.96); mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if norm:
        uv = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -900, 600); i = unreal.CustomInput(); i.set_editor_property("input_name", "WP"); uv.set_editor_property("inputs", [i]); uv.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2); uv.set_editor_property("code", "return WP.xy / 320.0;")
        mel.connect_material_expressions(wp, "", uv, "WP")
        ns = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -600, 600); ns.set_editor_property("texture", norm); ns.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_expressions(uv, "", ns, "UVs"); mel.connect_material_property(ns, "RGB", unreal.MaterialProperty.MP_NORMAL)
    mel.recompile_material(m); eal.save_asset(folder + "/" + mname)
    mesh.set_material(0, m); eal.save_asset(path)
    unreal.log("KURU_DRESS %s -> %s" % (mesh.get_name(), mname))
unreal.log("KURU_DRESS done")

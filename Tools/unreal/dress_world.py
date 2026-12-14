# Gives the imported scenery its engine-side ground material: the browser build's earth, with its painted vertex colour
# and the same three-scale sampling that hides the tiling.   Tools/unreal/import.sh dress_world.py world_d01
from pathlib import Path
import sys, unreal
name = ([a for a in sys.argv[1:] if not a.startswith("-")] or ["world_d01"])[0]
eal = unreal.EditorAssetLibrary; mel = unreal.MaterialEditingLibrary; tools = unreal.AssetToolsHelpers.get_asset_tools()
folder = "/Game/Kuru/" + name


def earth_detail():
    src = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())) / "Intermediate/KuruGlb/EarthDetail.png"
    if src.exists():
        task = unreal.AssetImportTask()
        task.filename = str(src)
        task.destination_path = folder
        task.automated = task.replace_existing = True
        tools.import_asset_tasks([task])
        assert task.get_objects()
    tile = eal.load_asset(folder + "/EarthDetail")
    assert tile, "Run python3 Tools/unreal/earth_detail.py first"
    tile.set_editor_property("srgb", False)
    tile.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    assert eal.save_loaded_asset(tile, False)
    return tile


def foliage(mesh, index):
    grass = index == 2
    key = "M_Stubble" if grass else "M_Scrub"
    if eal.does_asset_exist(folder + "/" + key):
        mat = eal.load_asset(folder + "/" + key)
        mel.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset(key, folder, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("opacity_mask_clip_value", .36 if grass else .4)
    # Crossed cards have up-facing normals on both sides; tangent space flips backs down.
    mat.set_editor_property("tangent_space_normal", False)
    normal = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -380, 380)
    normal.set_editor_property("constant", unreal.LinearColor(0, 0, 1, 1))
    assert mel.connect_material_property(normal, "", unreal.MaterialProperty.MP_NORMAL)
    rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -380, 260)
    rough.set_editor_property("r", .91)
    assert mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    leaf = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -900, 0)
    leaf.set_editor_property("texture", eal.load_asset(folder + "/world_d01_texture_" + str(index)))
    assert mel.connect_material_property(leaf, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    tint = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -900, -210)
    colour = (.52, .41, .29) if grass else (.67, .64, .28)
    tint.set_editor_property("constant", unreal.LinearColor(*colour, 1))
    base = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -420, -100)
    assert mel.connect_material_expressions(leaf, "RGB", base, "A")
    assert mel.connect_material_expressions(tint, "", base, "B")
    assert mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.recompile_material(mat)
    assert eal.save_loaded_asset(mat, False)
    mesh.set_material(0, mat)
    assert eal.save_loaded_asset(mesh, False)
    unreal.log("KURU_DRESS %s -> %s" % (mesh.get_name(), key))


detail = earth_detail() if name == "world_d01" else None
vcm = None
for path in eal.list_assets(folder, recursive=True):
    path = path.split(".")[0]
    mesh = eal.load_asset(path)
    if detail and isinstance(mesh, unreal.StaticMesh) and mesh.get_name().startswith(("World_002_", "World_003_")):
        foliage(mesh, int(mesh.get_name().split("_")[1]))
        continue
    # companies of men carry their colours per vertex
    if isinstance(mesh, unreal.StaticMesh) and "_VC" in mesh.get_name():
        if mesh.get_material(0).get_name() == "M_VertexColour": continue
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
    elif name == "world_d01" and mesh.get_name() == "World_Ground01":
        tex = {"BaseColorTexture": eal.load_asset(folder + "/world_d01_texture_0"),
               "NormalTexture": eal.load_asset(folder + "/world_d01_texture_1")}
        assert all(tex.values())
    unreal.log("KURU_DRESS %s textures %s" % (mesh.get_name(), {k: v.get_name() for k, v in tex.items()}))
    base = next((v for k, v in tex.items() if "base" in k.lower() or "diffuse" in k.lower()), None); norm = next((v for k, v in tex.items() if "normal" in k.lower()), None)
    if not base: continue
    mname = "M_" + mesh.get_name()
    if eal.does_asset_exist(folder + "/" + mname):
        m = eal.load_asset(folder + "/" + mname)
        mel.delete_all_material_expressions(m)
    else:
        m = tools.create_asset(mname, folder, unreal.Material, unreal.MaterialFactoryNew())
    wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1400, 0)
    to = mel.create_material_expression(m, unreal.MaterialExpressionTextureObject, -1400, 200); to.set_editor_property("texture", base)
    vc = mel.create_material_expression(m, unreal.MaterialExpressionVertexColor, -1400, 400)
    pd = mel.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -1400, 600)
    cu = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -900, 100)
    ins = []
    for n in (["WP", "Tex", "VC", "Depth"] + (["Grain"] if detail else [])):
        i = unreal.CustomInput(); i.set_editor_property("input_name", n); ins.append(i)
    cu.set_editor_property("inputs", ins); cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    code = """float2 a = WP.xy / 320.0;
float2 b = float2(0.80 * a.x - 0.60 * a.y, 0.60 * a.x + 0.80 * a.y) * 0.173 + 0.37;
float2 c = float2(0.28 * a.x + 0.96 * a.y, -0.96 * a.x + 0.28 * a.y) * 0.031 + 0.11;
float gd = saturate(Depth / 6000.0);
float3 ta = Texture2DSample(Tex, TexSampler, a).rgb, tb = Texture2DSample(Tex, TexSampler, b).rgb, tc = Texture2DSample(Tex, TexSampler, c).rgb;
float3 nearC = lerp(ta, tb, 0.24) * (0.70 + 0.60 * tb.g); float3 farC = lerp(tb, dot(tb, 0.333).xxx, 0.3) * 1.05;
float3 earth = VC.rgb * lerp(nearC, farC, gd) * (0.62 + 0.62 * tc.g) * 1.25;
"""
    if detail:
        grain = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -1400, 890)
        grain.set_editor_property("texture", detail)
        grain.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        assert mel.connect_material_expressions(grain, "RGB", cu, "Grain")
        code += """
float2 p = WP.xy * .01;
float wheel = p.x + .23*p.y + 1.9*sin(.081*p.y + .043*p.x) + .025*(ta.g-.5);
float edge = abs(abs(frac(wheel/13.7 + .5) - .5)*13.7 - .83);
float wear = smoothstep(.30,.62,tb.g) * (1-smoothstep(1800,4900,Depth));
float rut = 1-smoothstep(.014,.072,edge);
float lip = 1-smoothstep(.0,.038,abs(edge-.079));
earth *= 1 + wear*(.12*lip - .39*rut);
earth *= .92 + 1.65*(Grain.b-.5)*(1-smoothstep(600,2600,Depth));
"""
    cu.set_editor_property("code", code + "return earth;")
    mel.connect_material_expressions(wp, "", cu, "WP"); mel.connect_material_expressions(to, "", cu, "Tex"); mel.connect_material_expressions(vc, "", cu, "VC"); mel.connect_material_expressions(pd, "", cu, "Depth")
    mel.connect_material_property(cu, "", unreal.MaterialProperty.MP_BASE_COLOR)
    r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 400); r.set_editor_property("r", 0.96); mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if norm:
        uv = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -900, 600); i = unreal.CustomInput(); i.set_editor_property("input_name", "WP"); uv.set_editor_property("inputs", [i]); uv.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2); uv.set_editor_property("code", "return WP.xy / 320.0;")
        mel.connect_material_expressions(wp, "", uv, "WP")
        ns = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -600, 600); ns.set_editor_property("texture", norm); ns.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_expressions(uv, "", ns, "UVs")
        if detail:
            assert mel.connect_material_expressions(uv, "", grain, "UVs")
        fade = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -400, 700)
        inputs = []
        for name_in in (["N", "Depth"] + (["Grain"] if detail else [])):
            arg = unreal.CustomInput(); arg.set_editor_property("input_name", name_in); inputs.append(arg)
        fade.set_editor_property("inputs", inputs)
        fade.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        relief = "N.xy += (Grain.rg*2-1)*1.35;\n" if detail else ""
        fade.set_editor_property("code", relief + "return normalize(lerp(float3(0,0,1), N, .66*(1-smoothstep(350,2400,Depth))));")
        if detail:
            assert mel.connect_material_expressions(grain, "RGB", fade, "Grain")
        mel.connect_material_expressions(ns, "RGB", fade, "N")
        mel.connect_material_expressions(pd, "", fade, "Depth")
        mel.connect_material_property(fade, "", unreal.MaterialProperty.MP_NORMAL)
    mel.recompile_material(m); eal.save_asset(folder + "/" + mname)
    mesh.set_material(0, m); eal.save_asset(path)
    unreal.log("KURU_DRESS %s -> %s" % (mesh.get_name(), mname))
unreal.log("KURU_DRESS done")

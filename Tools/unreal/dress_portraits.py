"""Import Youth skin and hair variants without replacing any shared textures."""
from pathlib import Path
import sys

import unreal as u

assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
folder = "/Game/Kuru/Portraits"
source = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Intermediate/KuruGlb/Portraits"
verify = "verify" in sys.argv


def ready_for_cut(tex):
    # A cut from the wide bench to Sudha otherwise opens on the smallest mip.
    if not verify and not tex.get_editor_property("never_stream"):
        tex.set_editor_property("never_stream", True)
        assert assets.save_loaded_asset(tex, False)
    assert tex.get_editor_property("never_stream"), tex


ready_for_cut(assets.load_asset("/Game/Kuru/youth/Youth_Skin_D"))
for variant, original, size in [
    ("Sudha", "Youth_body", 2048),
    ("Roha", "Youth_body", 2048),
    ("SudhaStrands", "Youth_Hair1", 256),
]:
    base = assets.load_asset("/Game/Kuru/youth/" + original)
    assert isinstance(base, u.MaterialInstanceConstant), original
    path = folder + "/" + variant
    if not verify:
        task = u.AssetImportTask()
        task.filename = str(source / (variant+"_D.png"))
        task.destination_path = folder
        task.automated = task.replace_existing = True
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        assert task.get_objects(), variant
        if not assets.does_asset_exist(path):
            assert assets.duplicate_loaded_asset(base, path)
    tex = assets.load_asset(path + "_D")
    assert tex.blueprint_get_size_x() == tex.blueprint_get_size_y() == size
    assert tex.get_editor_property("srgb")
    ready_for_cut(tex)
    instance = assets.load_asset(path)
    assert instance and instance != base
    if not verify:
        mel.set_material_instance_texture_parameter_value(instance, "BaseColorTexture", tex)
        mel.update_material_instance(instance)
        assert assets.save_loaded_asset(tex, False)
        assert assets.save_loaded_asset(instance, False)
    assert instance.get_editor_property("parent") == base.get_editor_property("parent")
    assert mel.get_material_instance_texture_parameter_value(instance, "BaseColorTexture") == tex
    if original == "Youth_body":
        for key in ("NormalTexture", "MetallicRoughnessTexture"):
            shared = mel.get_material_instance_texture_parameter_value(base, key)
            assert shared and mel.get_material_instance_texture_parameter_value(instance, key) == shared
    u.log(f"KURU_PORTRAIT {variant} {original} {size}")


dyed = assets.load_asset("/Game/Kuru/world_d01/M_VertexColour")
assert dyed
for name, min_height, max_height in [("SudhaCoil", 130, 135), ("RohaFold", 126, 130)]:
    mesh = assets.load_asset("/Game/Kuru/Headwear/" + name)
    assert isinstance(mesh, u.StaticMesh) and mesh.get_num_triangles(0) > 5000
    bounds = mesh.get_bounds()
    assert min_height < bounds.origin.z < max_height and 4 < bounds.box_extent.x < 10, bounds
    if not verify:
        mesh.set_material(0, dyed)
        assert assets.save_loaded_asset(mesh, False)
    assert mesh.get_material(0) == dyed
    u.log(f"KURU_PORTRAIT {name}: {mesh.get_num_triangles(0)} triangles")

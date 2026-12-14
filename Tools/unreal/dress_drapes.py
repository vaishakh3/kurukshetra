"""Assign role-specific cloth without modifying the shared rig or its source materials."""
from pathlib import Path
import sys

import unreal as u

src = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Intermediate/KuruGlb/Drapes"
folder = "/Game/Kuru/Drapes"
assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
verify = "verify" in sys.argv


def texture(name, normal=False):
    if not verify:
        task = u.AssetImportTask()
        task.filename = str(src / (name + ".png"))
        task.destination_path = folder
        task.automated = task.replace_existing = True
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        assert task.get_objects(), name
    tex = assets.load_asset(folder + "/" + name)
    if not verify:
        tex.set_editor_property("srgb", not normal)
        tex.set_editor_property("never_stream", True)
        if normal:
            tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("flip_green_channel", False)
        assert assets.save_loaded_asset(tex, False)
    assert tex.blueprint_get_size_x() == tex.blueprint_get_size_y() == 1024
    assert tex.get_editor_property("never_stream")
    assert tex.get_editor_property("srgb") == (not normal)
    if normal:
        assert tex.get_editor_property("compression_settings") == u.TextureCompressionSettings.TC_NORMALMAP
        assert not tex.get_editor_property("flip_green_channel")
    return tex


base = assets.load_asset("/Game/Kuru/youth/Youth_Wrap")
rig = assets.load_asset("/Game/Kuru/youth/base_Root")
assert base and any(slot.material_interface == base for slot in rig.materials)
relief = texture("Drape_N", True)
for role in ("Ila", "Sudha", "Roha"):
    colour = texture(role + "_D")
    path = folder + "/" + role
    if not verify and not assets.does_asset_exist(path):
        assert assets.duplicate_loaded_asset(base, path)
    mat = assets.load_asset(path)
    assert mat and mat != base
    if not verify:
        mel.set_material_instance_texture_parameter_value(mat, "BaseColorTexture", colour)
        mel.set_material_instance_texture_parameter_value(mat, "NormalTexture", relief)
        mel.update_material_instance(mat)
        assert assets.save_loaded_asset(mat, False)
    assert mel.get_material_instance_texture_parameter_value(mat, "BaseColorTexture") == colour
    assert mel.get_material_instance_texture_parameter_value(mat, "NormalTexture") == relief
    u.log(f"KURU_DRAPE {role} {colour.get_name()} {relief.get_name()}")

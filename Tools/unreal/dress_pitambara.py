"""Run after pitambara.py and after importing Krishna. Pass verify to check in a fresh editor."""
from pathlib import Path
import sys

import unreal as u

folder = "/Game/Kuru/krishna"
src = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Intermediate/KuruGlb/Pitambara"
assets = u.EditorAssetLibrary
mat = assets.load_asset(folder + "/Krishna_Pitambara2")
verify = "verify" in sys.argv
for suffix, key in (("D", "BaseColorTexture"), ("N", "NormalTexture")):
    name = "Krishna_Pit_" + suffix
    normal = suffix == "N"
    if not verify:
        task = u.AssetImportTask()
        task.filename = str(src / (name + ".png"))
        task.destination_path = folder
        task.automated = task.replace_existing = True
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        assert task.get_objects(), name
    tex = assets.load_asset(folder + "/" + name)
    assert tex == u.MaterialEditingLibrary.get_material_instance_texture_parameter_value(mat, key), name
    if not verify:
        tex.set_editor_property("srgb", not normal)
        if normal:
            tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("flip_green_channel", False)
        assert assets.save_loaded_asset(tex, False)
    assert tex.blueprint_get_size_x() == tex.blueprint_get_size_y() == 1024
    assert tex.get_editor_property("srgb") == (not normal)
    if normal:
        assert tex.get_editor_property("compression_settings") == u.TextureCompressionSettings.TC_NORMALMAP
        assert not tex.get_editor_property("flip_green_channel")
    u.log(f"KURU_CLOTH {name} 1024 x 1024, {key}")

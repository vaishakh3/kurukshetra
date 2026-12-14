"""Retain the standard fittings when replacing the baked camp bells. Run after importing world_d01."""
import sys

import unreal as u

assets = u.EditorAssetLibrary
folder = "/Game/Kuru/world_d01/"
source = assets.load_asset(folder + "World_072_mat1")
assert isinstance(source, u.StaticMesh)
path = folder + "StandardBrass"
verify = "verify" in sys.argv
if not verify and not assets.does_asset_exist(path):
    assert assets.duplicate_loaded_asset(source, path)
fittings = assets.load_asset(path)
assert fittings and fittings != source
if not verify:
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    u.SystemLibrary.execute_console_command(world, "Kuru.SeparateBells")
count = fittings.get_num_triangles(0)
assert count > 0 and source.get_num_triangles(0) - count == 22*16, count
assert fittings.get_material(0) == source.get_material(0)
if not verify:
    assert assets.save_loaded_asset(fittings, False)
u.log(f"KURU_BELLS retained {count} triangles, removed 22 cones")

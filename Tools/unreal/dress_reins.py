"""Fit the saved Day 3 reins to the chariot's leather material."""
import sys
import unreal as u

assets = u.EditorAssetLibrary
mesh = assets.load_asset("/Game/Kuru/tied_reins/tied_reins")
material = assets.load_asset("/Game/Kuru/chariot/Chariot_Leather")
assert mesh and material
if "verify" not in sys.argv:
    mesh.set_material(0, material)
    assert assets.save_loaded_asset(mesh, False)
assert mesh.get_material(0) == material
bounds = mesh.get_bounds()
assert 135 < bounds.origin.z < 155 and 130 < bounds.box_extent.y < 150, bounds
u.log(f"KURU_REINS {mesh.get_num_triangles(0)} triangles, {material.get_name()}")

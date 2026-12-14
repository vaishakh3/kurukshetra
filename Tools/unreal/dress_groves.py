"""After import_assets.py Groves, apply the vertex-painted world material."""
import unreal as u

assets = u.EditorAssetLibrary
mat = assets.load_asset("/Game/Kuru/world_d01/M_VertexColour")
assert mat
if not mat.get_editor_property("used_with_instanced_static_meshes"):
    u.MaterialEditingLibrary.set_material_usage(mat, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    u.MaterialEditingLibrary.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
for name in ("Banyan", "Neem"):
    mesh = assets.load_asset("/Game/Kuru/Groves/" + name)
    assert mesh and 300 < mesh.get_bounds().box_extent.z < 950
    mesh.set_material(0, mat)
    assert assets.save_loaded_asset(mesh, False)
    u.log(f"KURU_GROVE {name}: {mesh.get_bounds().box_extent}")

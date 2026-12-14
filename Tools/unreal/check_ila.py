"""Check the real-world dimensions and suspension point of the Day 1 hand props."""
import unreal as u

assets = u.EditorAssetLibrary
for name, material, span, depth in [
    ("ila_bell", "Hall/M_BellMetal", 6.2, 8.24),
    ("double_turn", "chariot/Chariot_Leather", 14.7, 5.2),
    ("thread_turn", "Core/M_Flat", 14.7, 4.4),
]:
    mesh = assets.load_asset(f"/Game/Kuru/{name}/{name}")
    assert isinstance(mesh, u.StaticMesh) and mesh.get_num_triangles(0) > 1000, name
    assert assets.load_asset("/Game/Kuru/" + material), material
    bounds = mesh.get_bounds()
    assert abs(bounds.box_extent.x * 2 - span) < .1, bounds
    assert abs(bounds.box_extent.z * 2 - depth) < .1, bounds
    if name == "ila_bell":
        assert abs(bounds.origin.z + bounds.box_extent.z - 1.14) < .1, bounds
    else:
        assert abs(bounds.origin.x + 2.95) < .1 and abs(bounds.origin.y) < .1, bounds
    u.log(f"KURU_ILA {name}: {mesh.get_num_triangles(0)} triangles, {material}")

"""After import_assets.py krishna/Adornment, match the court gold and petal colours."""
import sys
import unreal as u

assets = u.EditorAssetLibrary
for name, material in (("KrishnaChain", "krishna/Krishna_Gold2"),
                       ("KrishnaMala", "world_d01/M_VertexColour")):
    mesh = assets.load_asset("/Game/Kuru/krishna/Adornment/" + name)
    mat = assets.load_asset("/Game/Kuru/" + material)
    assert mesh and mat
    bounds = mesh.get_bounds()
    assert 7 < bounds.box_extent.x < 15 and 120 < bounds.origin.z < 145, bounds
    if "verify" not in sys.argv:
        mesh.set_material(0, mat)
        assert assets.save_loaded_asset(mesh, False)
    assert mesh.get_material(0) == mat
    u.log(f"KURU_MALA {name} {mesh.get_num_triangles(0)} triangles, {mat.get_name()}")

"""Run after import_assets.py Carts."""
import unreal as u

assets = u.EditorAssetLibrary
wood = assets.load_asset("/Game/Kuru/world_d01/M_VertexColour")
assert wood
for name in ("Baggage", "Handcart"):
    cart = assets.load_asset("/Game/Kuru/Carts/" + name)
    bounds = cart.get_bounds()
    u.log(f"KURU_CART {name}: {bounds.origin}, {bounds.box_extent}")
    assert 100 < bounds.box_extent.x < 120 and 220 < bounds.box_extent.y < 250
    assert 65 < bounds.box_extent.z < 95 and bounds.origin.y > 90
    cart.set_material(0, wood)
    assert assets.save_loaded_asset(cart, False)

"""Run with import.sh share_textures.py [rebind|prune|verify] after cast import and material fixes.
Use separate editor processes so pruning sees only persisted references."""
import collections
import hashlib
from pathlib import Path
import sys

import unreal

assets = unreal.EditorAssetLibrary
materials = unreal.MaterialEditingLibrary
content = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
groups = collections.defaultdict(list)
settings = ("srgb", "compression_settings", "compression_no_alpha", "address_x", "address_y",
            "filter", "lod_group", "lod_bias", "max_texture_size", "mip_gen_settings",
            "never_stream", "virtual_texture_streaming", "flip_green_channel",
            "adjust_brightness", "adjust_saturation", "adjust_hue", "adjust_rgb_curve")


def verify():
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    checked = 0
    missing = []
    for asset in registry.get_assets_by_path("/Game/Kuru", recursive=True):
        if str(asset.asset_class_path.asset_name) != "MaterialInstanceConstant":
            continue
        if not str(asset.asset_name).endswith(("_high-poly", "_eyelashes01", "_teeth_base", "_tongue01")):
            continue
        texture = materials.get_material_instance_texture_parameter_value(asset.get_asset(), "BaseColorTexture")
        if not isinstance(texture, unreal.Texture2D):
            missing.append(str(asset.package_name))
        checked += 1
    assert checked and not missing, (checked, missing)
    unreal.log("KURU_CHECKED %d facial materials" % checked)


if "verify" in sys.argv or "prune" in sys.argv:
    verify()


def payload(file):
    data = file.read_bytes()
    start = data.find(bytes.fromhex("b7756362"))
    if start < 0:
        return None
    size = int.from_bytes(data[start+24:start+32], "big")
    if size < 4096 or start + size > len(data):
        return None
    return hashlib.sha256(data[start:start+size]).digest()


for path in sorted((content / "Kuru").glob("*/*.uasset")):
    if path.stem not in ("teeth", "tongue01_diffuse") and not path.stem.endswith(("_Eye", "_eyelashes01_eyelashes01")):
        continue
    digest = payload(path)
    if not digest:
        continue
    texture = assets.load_asset("/Game/" + path.relative_to(content).with_suffix("").as_posix())
    if isinstance(texture, unreal.Texture2D):
        groups[digest, tuple(str(texture.get_editor_property(k)) for k in settings)].append(texture)

for textures in groups.values():
    if len(textures) < 2:
        continue
    shared = textures[0]
    unreal.log("KURU_SHARE %s x %d" % (shared.get_path_name(), len(textures)))
    for texture in textures[1:]:
        name = texture.get_path_name().split(".")[0]
        refs = assets.find_package_referencers_for_asset(name, False)
        if "prune" in sys.argv:
            if not refs:
                assert assets.delete_loaded_asset(texture), name
            else:
                unreal.log_warning("KURU_SHARE kept %s: %s" % (name, refs))
        elif "rebind" in sys.argv:
            for ref in refs:
                mi = assets.load_asset(ref)
                if not isinstance(mi, unreal.MaterialInstanceConstant):
                    continue
                changed = False
                for key in materials.get_texture_parameter_names(mi.get_base_material()):
                    if materials.get_material_instance_texture_parameter_value(mi, key) == texture:
                        materials.set_material_instance_texture_parameter_value(mi, key, shared)
                        assert materials.get_material_instance_texture_parameter_value(mi, key) == shared, (ref, key)
                        changed = True
                if changed:
                    materials.update_material_instance(mi)
                    assert assets.save_loaded_asset(mi, False)

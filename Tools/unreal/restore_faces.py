"""After Interchange import, restore the skinned cast's sparse Blender facial shapes.

Tools/unreal/import.sh restore_faces.py [verify] [krishna arjuna ...]
"""
import json
from pathlib import Path
import struct
import sys

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder = root / "Intermediate/KuruGlb"
folder.mkdir(parents=True, exist_ok=True)
required = {"eyeBlinkLeft", "eyeBlinkRight", "jawOpen"}
used = required | {"browInnerUp", "mouthFunnel", "mouthPucker", "mouthLowerDownLeft",
                   "mouthLowerDownRight", "mouthPressLeft", "mouthPressRight",
                   "mouthSmileLeft", "mouthSmileRight"}


def extract(actor):
    data = (root / "Web/public/assets" / (actor+".glb")).read_bytes()
    end = 20 + struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20:end])
    base = next(m for m in doc["meshes"] if m["name"] == "base")
    prim, = base["primitives"]

    def read(access, index, fmt):
        view = doc["bufferViews"][access["bufferView"]]
        offset = end + 8 + view.get("byteOffset", 0) + access.get("byteOffset", 0)
        return struct.unpack_from(fmt, data, offset+index*view.get("byteStride", struct.calcsize(fmt)))

    def vector(access, index):
        x, y, z = read(access, index, "<fff")
        return 100*x, 100*z, 100*y

    positions = doc["accessors"][prim["attributes"]["POSITION"]]
    assert positions["componentType"] == 5126 and positions["type"] == "VEC3"
    result = []
    for key, target in zip(base["extras"]["targetNames"], prim["targets"], strict=True):
        if key not in used:
            continue
        delta = doc["accessors"][target["POSITION"]]
        assert delta["componentType"] == 5126 and delta["type"] == "VEC3"
        sparse = delta.get("sparse")
        if sparse:
            indices = sparse["indices"]
            fmt = {5121: "<B", 5123: "<H", 5125: "<I"}[indices["componentType"]]
        for i in range((sparse or delta)["count"]):
            vertex = read(indices, i, fmt)[0] if sparse else i
            value = vector(sparse["values"] if sparse else delta, i)
            if any(value):
                result.append(key+" "+" ".join(f"{v:.8f}" for v in (*vector(positions, vertex), *value)))
    (folder / (actor+".face")).write_text("\n".join(result))
    return used.intersection(base["extras"]["targetNames"])


verify = "verify" in sys.argv
actors = [s for s in sys.argv[1:] if s != "verify"] or sorted(
    f.parent.name for f in (root / "Content/Kuru").glob("*/base_Root.uasset"))
assets = u.EditorAssetLibrary
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
# Python property access bypasses USkeletalMesh's asynchronous compilation barrier.
u.SystemLibrary.execute_console_command(world, "Editor.AsyncSkinnedAssetCompilation 0")
skin = assets.load_asset("/Game/Kuru/Core/M_Skin")
assert skin
if not verify and not skin.get_editor_property("used_with_morph_targets"):
    u.MaterialEditingLibrary.set_material_usage(skin, u.MaterialUsage.MATUSAGE_MORPH_TARGETS)
    u.MaterialEditingLibrary.recompile_material(skin)
    assert assets.save_loaded_asset(skin, False)
assert skin.get_editor_property("used_with_morph_targets")
for name in actors:
    mesh = assets.load_asset(f"/Game/Kuru/{name}/base_Root")
    assert mesh
    expected = used if name in ("arjuna", "krishna") else required
    if not verify:
        available = extract(name)
        assert expected <= available, (name, expected - available)
        expected = available
        u.SystemLibrary.execute_console_command(world, "Kuru.ImportFace "+name)
    actual = {v.get_name() for v in mesh.get_editor_property("morph_targets")}
    assert required <= expected <= actual, (name, expected, actual)
    if not verify:
        assert assets.save_loaded_asset(mesh, False)
    u.log(f"KURU_FACE {name} checked {len(actual)} morphs")
u.log(f"KURU_FACE verified {len(actors)} meshes")

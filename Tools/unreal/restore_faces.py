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
                   "mouthSmileLeft", "mouthSmileRight", "mouthFrownLeft", "mouthFrownRight",
                   "browDownLeft", "browDownRight", "eyeWideLeft", "eyeWideRight",
                   "eyeSquintLeft", "eyeSquintRight"}

# Mirrored sculpt strokes on Youth's bind pose: centre, radius and displacement
# in cm (out, forward, up). Keep the lash line and the inside of the mouth fixed.
portraits = {
    "PortraitIla": [
        ((4.7, 9.0, 122.9), (3.5, 5.4, 3.3), (.42, .29, .17)),
        ((4.3, 7.9, 119.4), (3.5, 5.9, 4.8), (-.31, -.18, .08)),
        ((0, 10.3, 116.5), (3.6, 4.2, 2.4), (0, .26, -.44)),
        ((.95, 12.2, 121.8), (1.6, 2.0, 1.7), (-.14, .08, -.06)),
        ((0, 12.6, 123.6), (1.6, 2.2, 3.6), (0, .29, 0)),
        ((3.6, 10.7, 126.9), (2.9, 2.6, 1.6), (.02, .14, .19)),
    ],
    "PortraitSudha": [
        ((4.5, 7.3, 119.5), (4.3, 6.6, 5.8), (.81, .03, -.34)),
        ((1.7, 10.5, 116.9), (3.8, 4.2, 2.8), (.38, .16, -.28)),
        ((4.9, 9.7, 122.5), (3.2, 4.4, 3.6), (.27, -.14, -.18)),
        ((1.2, 12.3, 121.9), (1.65, 2.3, 1.7), (.24, .08, -.12)),
        ((0, 13.4, 122.4), (1.7, 2.4, 2.1), (0, .13, -.22)),
        ((2.5, 11.2, 126.6), (3.7, 3.8, 1.7), (0, .32, -.15)),
    ],
    "PortraitRoha": [
        ((4.2, 9.5, 121.6), (3.8, 5.6, 4.4), (.57, .64, -.08)),
        ((4.6, 6.7, 119.4), (3.6, 5.5, 3.4), (.24, .03, .42)),
        ((0, 10.4, 116.4), (4.5, 5.2, 2.6), (0, -.14, .58)),
        ((0, 13.3, 122.3), (2.5, 2.9, 2.2), (0, -.46, .24)),
        ((0, 12.3, 124.6), (1.6, 2.4, 2.6), (0, -.26, 0)),
        ((3.1, 11.1, 126.9), (3.2, 3.2, 1.8), (0, -.12, .17)),
    ],
}


def portrait_delta(point, strokes):
    x, y, z = point
    if not (115 < z < 129 and y > 1 and abs(x) < 8):
        return (0, 0, 0)
    if 123.5 < z < 126.3 and 1.25 < abs(x) < 4.8:
        # Fade out before reaching the separate eyeballs.
        mask = 1 - min(1, (z-123.5)*2, (126.3-z)*2, (abs(x)-1.25)*3, (4.8-abs(x))*3)
    else:
        mask = 1
    dx = dy = dz = 0
    for (cx, cy, cz), (rx, ry, rz), (sx, sy, sz) in strokes:
        d2 = ((abs(x)-cx)/rx)**2 + ((y-cy)/ry)**2 + ((z-cz)/rz)**2
        if d2 < 1:
            w = (1-d2)**2 * mask
            dx += w*sx*max(-1, min(1, x))
            dy += w*sy
            dz += w*sz
    return dx, dy, dz


def check_contours(key, points, offsets, triangles):
    def normal(a, b, c):
        x, y, z = (v-u for u, v in zip(a, b))
        i, j, k = (v-u for u, v in zip(a, c))
        return y*k-z*j, z*i-x*k, x*j-y*i

    shaped = points.copy()
    for i, delta in offsets.items():
        shaped[i] = tuple(v+d for v, d in zip(points[i], delta))
    for a, b, c in triangles:
        if a in offsets or b in offsets or c in offsets:
            before = normal(points[a], points[b], points[c])
            after = normal(shaped[a], shaped[b], shaped[c])
            assert sum(x*y for x, y in zip(before, after)) >= 0, (key, "inverted face", a, b, c)


def lower_arch(teeth, triangles):
    # Weld UV seams, then separate the 32 rigid teeth from the continuous gums.
    neighbours = {}
    for a, b, c in triangles:
        p, q, r = teeth[a], teeth[b], teeth[c]
        neighbours.setdefault(p, set()).update((q, r))
        neighbours.setdefault(q, set()).update((p, r))
        neighbours.setdefault(r, set()).update((p, q))
    islands = []
    while neighbours:
        pending = {next(iter(neighbours))}
        island = set()
        while pending:
            point = pending.pop()
            island.add(point)
            pending.update(neighbours.pop(point) - island)
        islands.append(island)
    assert len(islands) == 33, "Unexpected dental topology"
    gums = max(islands, key=len)
    islands.remove(gums)

    def centre(island):
        return tuple(sum(coord) / len(island) for coord in zip(*island))

    # Pair upper and lower teeth from incisors to molars on each side.
    lower = set()
    bite = []
    for side in (-1, 1):
        row = sorted((s for s in islands if centre(s)[0] * side > 0),
                     key=lambda s: side * centre(s)[0] - centre(s)[1])
        assert len(row) == 16
        for a, b in zip(row[::2], row[1::2]):
            low, high = sorted((a, b), key=lambda s: centre(s)[2])
            assert centre(high)[2] - centre(low)[2] > .3, "Check dental arch pairing"
            lower.update(low)
            bite.append(centre([centre(low), centre(high)]))

    for point in gums:
        if point[2] < min(bite, key=lambda p: abs(point[1] - p[1]))[2]:
            lower.add(point)
    return sorted(lower)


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
    available = used.intersection(base["extras"]["targetNames"])
    if actor == "youth":
        points = [vector(positions, i) for i in range(positions["count"])]

        def faces(part):
            indices = doc["accessors"][part["indices"]]
            fmt = {5121: "<B", 5123: "<H", 5125: "<I"}[indices["componentType"]]
            return [tuple(read(indices, i+j, fmt)[0] for j in range(3))
                    for i in range(0, indices["count"], 3)]

        triangles = faces(prim)
        for key, strokes in portraits.items():
            offsets = {}
            for i, point in enumerate(points):
                delta = portrait_delta(point, strokes)
                if max(map(abs, delta)) < .005:
                    continue
                result.append(key+" "+" ".join(f"{v:.8f}" for v in (*point, *delta)))
                offsets[i] = delta
            assert 300 < len(offsets) < 5000, (key, len(offsets))
            check_contours(key, points, offsets, triangles)
            available.add(key)

        # Gather only the long cards into the base of Sudha's coil. Follow each
        # connected strip to its roots rather than cutting it at the neckline.
        hair, = next(m for m in doc["meshes"] if m["name"] == "Youth_HairCards")["primitives"]
        pos = doc["accessors"][hair["attributes"]["POSITION"]]
        cards = [vector(pos, i) for i in range(pos["count"])]
        triangles = faces(hair)
        edges = [[] for _ in cards]
        for a, b, c in triangles:
            edges[a].append(b)
            edges[b].append(c)
            edges[c].append(a)
        todo = [i for i, p in enumerate(cards) if p[2] < 100]
        offsets = {}
        while todo:
            i = todo.pop()
            if i in offsets:
                continue
            x, y, z = cards[i]
            target = (.62*x, -7.15+.7*(y+5), 125+.23*(z-100))
            delta = tuple(q-p for p, q in zip(cards[i], target))
            offsets[i] = delta
            result.append("PortraitSudha "+" ".join(f"{v:.8f}" for v in (*cards[i], *delta)))
            todo.extend(edges[i])
        assert 12000 < len(offsets) < 15000, len(offsets)
        check_contours("Sudha nape", cards, offsets, triangles)
    if actor in ("arjuna", "krishna"):
        dental, = next(m for m in doc["meshes"] if m["name"] == "teeth_base")["primitives"]
        pos = doc["accessors"][dental["attributes"]["POSITION"]]
        teeth = [vector(pos, i) for i in range(pos["count"])]
        indices = doc["accessors"][dental["indices"]]
        fmt = {5121: "<B", 5123: "<H", 5125: "<I"}[indices["componentType"]]
        assert indices["count"] % 3 == 0
        triangles = (tuple(read(indices, i+j, fmt)[0] for j in range(3))
                     for i in range(0, indices["count"], 3))
        (folder / (actor+".jaw")).write_text("\n".join(
            f"X={x:.8f} Y={y:.8f} Z={z:.8f}" for x, y, z in lower_arch(teeth, triangles)))
    (folder / (actor+".face")).write_text("\n".join(result))
    return available


def dental_meshes(actor):
    path = f"/Game/Kuru/{actor}/"
    source = assets.load_asset(path + actor.capitalize() + "_teeth_base1")
    assert isinstance(source, u.StaticMesh)
    parts = []
    for key in ("KuruLower", "KuruUpper"):
        if not verify and not assets.does_asset_exist(path + key):
            assert assets.duplicate_loaded_asset(source, path + key)
        parts.append(assets.load_asset(path + key))
    if not verify:
        u.SystemLibrary.execute_console_command(world, f"Kuru.SplitTeeth {actor} {source.get_path_name()}")
    counts = [part.get_num_triangles(0) for part in parts]
    total = source.get_num_triangles(0)
    assert min(counts) > total / 3 and sum(counts) == total, (actor, total, counts)
    for part in parts:
        assert part.get_material(0) == source.get_material(0)
        if not verify:
            assert assets.save_loaded_asset(part, False)
    # The field skylight reaches inside the mouth. Bake in the occlusion of the lips.
    mel = u.MaterialEditingLibrary
    for suffix, tint in (("teeth_base", (.43, .39, .35)), ("tongue01", (.17, .095, .085))):
        mat = assets.load_asset(path + actor.capitalize() + "_" + suffix)
        assert mat and mel.get_material_instance_texture_parameter_value(mat, "BaseColorTexture")
        if not verify:
            mel.set_material_instance_vector_parameter_value(mat, "BaseColorFactor", u.LinearColor(*tint, 1))
            mel.update_material_instance(mat)
            assert assets.save_loaded_asset(mat, False)
        actual = mel.get_material_instance_vector_parameter_value(mat, "BaseColorFactor")
        assert all(abs(a-b) < .001 for a, b in zip((actual.r, actual.g, actual.b), tint)), mat
    u.log(f"KURU_FACE {actor} dental triangles: {counts} of {total}")


verify = "verify" in sys.argv
actors = [s for s in sys.argv[1:] if s != "verify"] or sorted(
    f.parent.name for f in (root / "Content/Kuru").glob("*/base_Root.uasset"))
assets = u.EditorAssetLibrary
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
# Python property access bypasses USkeletalMesh's asynchronous compilation barrier.
u.SystemLibrary.execute_console_command(world, "Editor.AsyncSkinnedAssetCompilation 0")
u.SystemLibrary.execute_console_command(world, "Editor.AsyncStaticMeshCompilation 0")
for parent in (["M_Skin", "M_Hair"] if "youth" in actors else ["M_Skin"]):
    material = assets.load_asset("/Game/Kuru/Core/" + parent)
    assert material
    if not verify and not material.get_editor_property("used_with_morph_targets"):
        u.MaterialEditingLibrary.set_material_usage(material, u.MaterialUsage.MATUSAGE_MORPH_TARGETS)
        u.MaterialEditingLibrary.recompile_material(material)
        assert assets.save_loaded_asset(material, False)
    assert material.get_editor_property("used_with_morph_targets")
for name in actors:
    mesh = assets.load_asset(f"/Game/Kuru/{name}/base_Root")
    assert mesh
    expected = used if name in ("arjuna", "krishna") else required
    if name == "youth":
        expected = expected.union(portraits)
    if not verify:
        available = extract(name)
        assert expected <= available, (name, expected - available)
        expected = available
        u.SystemLibrary.execute_console_command(world, "Kuru.ImportFace "+name)
    actual = {v.get_name() for v in mesh.get_editor_property("morph_targets")}
    assert required <= expected <= actual, (name, expected, actual)
    if not verify:
        assert assets.save_loaded_asset(mesh, False)
    if name in ("arjuna", "krishna"):
        dental_meshes(name)
    u.log(f"KURU_FACE {name} checked {len(actual)} morphs")
u.log(f"KURU_FACE verified {len(actors)} meshes")

#!/usr/bin/env python3
# Makes Unreal-readable copies of the web build's glTF exports in Intermediate/KuruGlb:
# WebP textures become PNG (Unreal's importer has no WebP), and morph targets are dropped
# (UE 5.4 Interchange rejects their payload and then loses the whole body mesh).
#   python3 Tools/unreal/prepare_glb.py [names...]
import json, os, struct, subprocess, sys
root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
src, dst = os.path.join(root, "Web/public/assets"), os.path.join(root, "Intermediate/KuruGlb")
os.makedirs(dst, exist_ok=True)
names = sys.argv[1:] or sorted(f[:-4] for f in os.listdir(src) if f.endswith(".glb"))
for n in names:
    out = os.path.join(dst, n + ".glb")
    subprocess.run(["npx", "--yes", "@gltf-transform/cli", "png", os.path.join(src, n + ".glb"), out, "--formats", "*"], cwd=os.path.join(root, "Web"), check=True, stdout=subprocess.DEVNULL)
    data = open(out, "rb").read()
    jlen = struct.unpack_from("<I", data, 12)[0]
    j = json.loads(data[20:20 + jlen]); rest = data[20 + jlen:]
    for m in j.get("meshes", []):
        m.pop("weights", None); m.get("extras", {}).pop("targetNames", None)
        for p in m["primitives"]: p.pop("targets", None)
    # the eye mesh has a clear cornea shell over the eyeball (alpha 0 in its texture). As a blended material Unreal draws the
    # whole eye unlit-looking and blank; cut out instead, the cornea is dropped and the eyeball is lit like the face.
    for m in j.get("materials", []):
        if m.get("name", "").endswith(".high-poly"): m["alphaMode"] = "MASK"; m["alphaCutoff"] = 0.5; m.get("extensions", {}).pop("KHR_materials_clearcoat", None)
    body = json.dumps(j, separators=(",", ":")).encode(); body += b" " * (-len(body) % 4)
    with open(out, "wb") as f:
        f.write(b"glTF" + struct.pack("<II", 2, 20 + len(body) + len(rest)) + struct.pack("<I4s", len(body), b"JSON") + body + rest)
    print(n, os.path.getsize(out) // 1024, "KB")

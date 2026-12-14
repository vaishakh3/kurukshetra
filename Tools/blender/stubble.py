"""Dry field grasses in metres. Run Blender -b -P Tools/blender/stubble.py."""
from math import cos, sin, tau
from pathlib import Path
from random import Random

import bpy

root = Path(__file__).resolve().parents[2]
bpy.ops.wm.read_factory_settings(use_empty=True)


def tussock(name, seed, count, standing):
    rng = Random(seed)
    verts, colours, faces = [], [], []
    for blade in range(count):
        a = rng.random() * tau
        r = .16 * rng.random() ** .6
        x, y = r*cos(a), r*sin(a)
        h = rng.uniform(.19, .45) * (1.1 - 2*r)
        curl = rng.uniform(.06, .44) + .95*r
        if not standing:
            h *= .52
            curl += .24
        grain = standing and blade % 6 == 0
        if grain:
            h *= 1.45
            curl *= .43
        width = rng.uniform(.004, .011)
        shade = rng.choice([(.51, .32, .091), (.35, .19, .061), (.49, .38, .17),
                            (.33, .26, .077), (.27, .21, .079)])
        a += rng.uniform(-.85, .85)
        for j, t in enumerate((0., .51, .84, .94, 1.) if grain else (0., .55, 1.)):
            reach = (r+.21)*curl*t*t
            z = t*h - .66*curl*h*t**3 - .035*(1.-t)
            angle = a + .39*t
            w = width * ((.54, .39, 1.25, 1.15, 0.)[j] if grain else (1., .74, 0.)[j])
            k = .16 + .98*t
            for side in ((0,) if t == 1 else (-1, 1)):
                verts.append((x + reach*cos(a) - side*w*sin(angle) + .035*t*t,
                              y + reach*sin(a) + side*w*cos(angle), z))
                colours.append(tuple(channel*k for channel in shade) + (1.,))
            n = len(verts)
            if j:
                faces.append((n-3, n-2, n-1) if t == 1 else (n-4, n-3, n-1, n-2))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    paint = mesh.color_attributes.new(name="Straw", type="BYTE_COLOR", domain="POINT")
    for datum, colour in zip(paint.data, colours):
        datum.color = colour
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return obj


tussock("Sheaf", 100, 68, True)
fallen = tussock("Stubble", 338, 36, False)
fallen.location.x = .75
out = root / "Intermediate/KuruGlb"
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(root / "ArtSource/Stubble.blend"), compress=True)
fallen.location.x = 0
bpy.ops.export_scene.gltf(filepath=str(out/"Stubble.glb"), export_vertex_color="ACTIVE",
                          export_materials="NONE")

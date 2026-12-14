"""Distant dry-season tree lines, in metres. Blender -b -P Tools/blender/groves.py."""
from math import cos, sin, tau, sqrt
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[2]
bpy.ops.wm.read_factory_settings(use_empty=True)


def tree(name, seed, spreading):
    rng = Random(seed)
    uniform = rng.uniform
    vertices, faces, colours, uv = [], [], [], []

    def point(position, colour, shade, tex=None):
        vertices.append(position)
        colours.append(tuple(v*shade for v in colour) + (float(tex is None),))
        uv.append(tex or (.5, .5))

    def stem(start, end, radius, tip):
        axis = (end-start).normalized()
        right = axis.orthogonal().normalized()
        up = axis.cross(right)
        n = len(vertices)
        for origin, width in ((start, radius), (end, tip)):
            for j in range(6):
                a = j*tau/6
                point(origin + width*(right*cos(a) + up*sin(a)), (.063, .041, .024), uniform(.36, .95))
        for j in range(6):
            k = (j+1) % 6
            faces.append((n+j, n+k, n+k+6, n+j+6))

    def sprays(centre, radius):
        tint = rng.choice([(.095, .114, .037), (.142, .127, .039), (.072, .098, .034)])
        # Opaque heart below the tier of branch tips, so the tree survives distant mips.
        core = len(vertices)
        for z in (-.55, -.12, .42):
            for j in range(9):
                a = j*tau/9 + .5*z
                r = radius * uniform(.51, 1.02) * (1 - z*z*1.7)
                point(centre + Vector((r*cos(a), r*sin(a), radius*z)), tint, uniform(.28, .54) + z*.35)
        for j in range(9):
            k = (j+1) % 9
            for base in (core, core+9):
                faces.append((base+j, base+k, base+k+9, base+j+9))
        faces.append(tuple(range(core+18, core+27)))
        faces.append(tuple(range(core+8, core-1, -1)))
        for i in range(26):
            a = i*2.4
            h = uniform(-.75, .91)
            d = sqrt(1-h*h)
            axis = Vector((cos(a)*d, sin(a)*d, h))
            side = Vector((-sin(a), cos(a), 0))
            roll = uniform(-1.3, 1.3)
            cross = side*cos(roll) + axis.cross(side)*sin(roll)
            origin = centre + axis*radius*uniform(.19, .46)
            length = radius*uniform(.85, 1.52)
            start = len(vertices)
            for u, v in ((0,0), (1,0), (1,1), (0,1)):
                p = origin + (axis*(v-.16) + cross*(u-.5))*length
                point(p, tint, (.68 + h*.42 + v*.27)*uniform(.72,1.16), (u,v))
            faces.append(tuple(range(start, start+4)))

    foot, fork = Vector((0, 0, -.55)), Vector((.18, -.2, 2.6 if spreading else 3.8))
    stem(foot, fork, .7 if spreading else .43, .32)
    for i in range(9):
        a = i*2.4
        length = uniform(3.7, 6.6) if spreading else uniform(1.9, 3.9)
        height = uniform(1.7, 3.2) if spreading else uniform(2.4, 5.)
        if i >= 7:
            length *= .34
            height += 2.3
        direction = Vector((cos(a), sin(a), 0))
        elbow = fork + direction*length*.58 + Vector((0, 0, height*.36))
        stem(fork, elbow, .24, .16)
        if spreading and i%3 == 1:
            stem(elbow, Vector((elbow.x+.11, elbow.y, -.5)), .1, .15)
        for sign in (-1, 1):
            lateral = Vector((-sin(a), cos(a), 0))*uniform(.55, 1.45)*sign
            tip = fork + direction*length + lateral + Vector((0, 0, height + uniform(-.5, .5)))
            stem(elbow, tip, .16, .055)
            sprays(tip, uniform(1.46, 2.38))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.shade_smooth()
    leaves = mesh.uv_layers.new(name="Leaves")
    for loop in mesh.loops:
        leaves.data[loop.index].uv = uv[loop.vertex_index]
    paint = mesh.color_attributes.new(name="Canopy", type="BYTE_COLOR", domain="POINT")
    for datum, colour in zip(paint.data, colours):
        datum.color = colour
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return obj


tree("Banyan", 61, True)
neem = tree("Neem", 28, False)
neem.location.x = 18
out = root / "Intermediate/KuruGlb"
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(root / "ArtSource/Groves.blend"), compress=True)
neem.location.x = 0
bpy.ops.export_scene.gltf(filepath=str(out / "Groves.glb"), export_vertex_color="ACTIVE",
                          export_materials="NONE")

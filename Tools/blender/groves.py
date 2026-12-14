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
    vertices, faces, colours = [], [], []

    def point(position, colour, shade):
        vertices.append(position)
        colours.append(tuple(v*shade for v in colour) + (1.,))

    def stem(start, end, radius, tip):
        axis = (end-start).normalized()
        right = axis.orthogonal().normalized()
        up = axis.cross(right)
        n = len(vertices)
        for origin, width in ((start, radius), (end, tip)):
            for j in range(6):
                a = j*tau/6
                point(origin + width*(right*cos(a) + up*sin(a)), (.106, .068, .038), uniform(.53, 1.12))
        for j in range(6):
            k = (j+1) % 6
            faces.append((n+j, n+k, n+k+6, n+j+6))

    def sprays(centre, radius):
        # Uneven, overlapping leaf masses with gaps between the sunlit tips.
        tint = rng.choice([(.119, .132, .044), (.18, .159, .051), (.09, .113, .045)])
        for i in range(8):
            a = i*2.4
            h = uniform(-.5, .4)
            origin = centre + Vector((cos(a), sin(a), h))*radius*uniform(.15, .92)
            size = radius*uniform(.42, .84)
            first = len(vertices)
            for z in (-.82, -.23, .39, .88):
                for j in range(8):
                    theta = a + j*tau/8 + z*.74
                    r = sqrt(1-z*z)*uniform(.68, 1.34)
                    p = Vector((r*cos(theta), r*sin(theta), z*uniform(.48, .92)))
                    point(origin + size*p, tint, (.69 + .47*z + .26*h)*uniform(.58, 1.25))
            for j in range(8):
                k = (j+1) % 8
                for row in range(3):
                    base = first + row*8
                    faces.append((base+j, base+k, base+k+8, base+j+8))
            faces.append(tuple(range(first+7, first-1, -1)))
            faces.append(tuple(range(first+24, first+32)))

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

"""Krishna's flower string and collar thread. blender -b -P Tools/blender/mala.py"""
from math import ceil, cos, sin, tau
from pathlib import Path
from random import Random

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.geometry import interpolate_bezier

root = Path(__file__).resolve().parents[2]
bpy.ops.wm.read_factory_settings(use_empty=True)
rng = Random(108)


def point(x, forward, height):
    # Fitting measurements in centimetres in the exported character's bind pose.
    return Vector((x, -forward, height)) / 100


def finish(bm, name):
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for poly in mesh.polygons:
        poly.use_smooth = True
    bpy.context.collection.objects.link(bpy.data.objects.new(name, mesh))


def thread(bm, a, b, radius):
    tangent = b - a
    transform = Matrix.Translation((a+b)/2) @ tangent.to_track_quat('Z', 'Y').to_matrix().to_4x4()
    return bmesh.ops.create_cone(bm, segments=8, radius1=radius, radius2=radius,
                                 depth=tangent.length + .001, matrix=transform)["verts"]


def collar():
    bm = bmesh.new()
    # Follow the beads up over the thicker fold on the wearer's left.
    path = [(-7.6, 2.8, 140), (-7, 5.9, 138.4), (-7.3, 8.2, 138.3),
            (-5.5, 9.7, 136.8), (-3, 12, 134.8), (-1, 12.9, 134),
            (0, 13, 133.86), (2, 12.56, 134.27), (5.19, 12.65, 134.66),
            (6.06, 11.49, 137.52), (7.95, 10.37, 137.65), (8.68, 9.63, 138.45),
            (8, 7.13, 139.02), (9.06, 5.35, 140.43), (8.71, 3.92, 141.24)]
    for start, end in zip(path, path[1:]):
        a, b = point(*start), point(*end)
        thread(bm, a, b, .0018)
        count = ceil((b-a).length/.006)
        for i in range(1, count):
            bmesh.ops.create_uvsphere(bm, u_segments=7, v_segments=4, radius=.0028,
                                      matrix=Matrix.Translation(a.lerp(b, i/count)))
    thread(bm, point(0, 13, 134), point(0, 13.4, 132.5), .0028)
    finish(bm, "KrishnaChain")


def mala():
    bm = bmesh.new()
    color = bm.verts.layers.float_color.new("Petals")
    jasmine, saffron, leaf = (.81, .69, .45), (.9, .22, .009), (.053, .105, .019)

    def tint(verts, rgb):
        shade = rng.uniform(.74, 1.1)
        for v in verts:
            v[color] = (*(c*shade for c in rgb), 1)

    def bud(p, axis, size, rgb):
        rot = axis.to_track_quat('Z', 'Y').to_matrix().to_4x4()
        xf = Matrix.Translation(p) @ rot @ Matrix.Diagonal((*size, 1))
        tint(bmesh.ops.create_icosphere(bm, subdivisions=1, radius=1, matrix=xf)["verts"], rgb)

    def shoulder(side):
        cloth = side > 0
        return [point(side*x, f, z) for x, f, z in [
            (2, 14.7 if cloth else 16, 105), (6.6, 16.4 if cloth else 17.4, 111),
            (9.3, 16.6 if cloth else 17.8, 117), (10.4, 17.4 if cloth else 16.1, 123),
            (10.8, 14.6 if cloth else 13.8, 129), (10.7, 14 if cloth else 13, 132),
            (10.3, 11 if cloth else 9.8, 136), (9.7, 7.5 if cloth else 6.3, 140),
            (9.2, 2, 142.5 if cloth else 141), (8.7, -4, 141.7 if cloth else 140.6),
            (6, -6, 140.2)]]

    path = [point(0, 15.5, 104), *shoulder(1), point(0, -7, 139.5), *reversed(shoulder(-1))]
    samples = []
    for i, a in enumerate(path):
        b = path[(i+1) % len(path)]
        before, after = path[i-1], path[(i+2) % len(path)]
        n = ceil((b-a).length/.009)
        samples.extend(interpolate_bezier(a, a+(b-before)/6, b-(after-a)/6, b, n+1)[:-1])

    for i, p in enumerate(samples):
        prev = samples[i-1]
        tint(thread(bm, prev, p, .004), leaf)
        tangent = (p-prev).normalized()
        normal = tangent.orthogonal().normalized()
        across = tangent.cross(normal)
        orange = i % 12 < 4
        rgb = saffron if orange else jasmine
        bud(p, tangent, (.013, .013, .01) if orange else (.01, .01, .009), rgb)
        for k in range(6):
            angle = tau*k/6 + i*2.4 + rng.uniform(-.24, .24)
            axis = normal*cos(angle) + across*sin(angle)
            if i % 6 == 4 and k in (1, 4):
                bud(p + axis*.012, axis + tangent*.8, (.004, .002, .012), leaf)
            bud(p + axis*(.011 if orange else .008), axis + tangent*.35, (.005, .004, .006), rgb)
    finish(bm, "KrishnaMala")


collar()
mala()
out = root / "Intermediate/KuruGlb/krishna"
out.mkdir(parents=True, exist_ok=True)
bpy.ops.export_scene.gltf(filepath=str(out / "Adornment.glb"), export_vertex_color="ACTIVE",
                          export_materials="NONE")

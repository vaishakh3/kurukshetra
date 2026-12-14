"""Two camp carts, in metres: blender -b -P Tools/blender/carts.py."""
from math import cos, sin, tau
from pathlib import Path
from random import Random

import bmesh
import bpy
from mathutils import Matrix, Vector

root = Path(__file__).resolve().parents[2]
bpy.ops.wm.read_factory_settings(use_empty=True)
rng = Random(285)
teak = (.15, .066, .023)
sapwood = (.27, .143, .057)
fibre = (.41, .255, .12)
iron = (.048, .035, .026)


def cart(name, loaded):
    bm = bmesh.new()
    paint = bm.verts.layers.float_color.new("Wood")

    def colour(verts, tint):
        stain = rng.uniform(.75, 1.16)
        for v in verts:
            light = stain * rng.uniform(.71, 1.18)
            v[paint] = (*[c*light for c in tint], 1)

    def board(at, size, tint=teak, rotation=0):
        xf = Matrix.Translation(at) @ Matrix.Rotation(rotation, 4, 'X') @ Matrix.Diagonal((*size, 1.))
        colour(bmesh.ops.create_cube(bm, size=1, matrix=xf)["verts"], tint)

    def rod(a, b, r, tint, tip=None, n=10):
        a, b = Vector(a), Vector(b)
        axis = b-a
        xf = Matrix.Translation((a+b)/2) @ axis.to_track_quat('Z', 'Y').to_matrix().to_4x4()
        vs = bmesh.ops.create_cone(bm, segments=n, radius1=r, radius2=tip or r,
                                   depth=axis.length, cap_ends=True, matrix=xf)["verts"]
        colour(vs, tint)

    def rim(x, outer, inner, width, tint):
        rings = []
        for dx, r in ((-width, inner), (-width, outer), (width, outer), (width, inner)):
            vs = [bm.verts.new((x+dx/2, r*cos(i*tau/48), .625+r*sin(i*tau/48))) for i in range(48)]
            colour(vs, tint)
            rings.append(vs)
        for a, b in zip(rings, rings[1:] + rings[:1]):
            for i in range(48):
                bm.faces.new((a[i-1], a[i], b[i], b[i-1]))

    rod((-1.09, 0, .625), (1.09, 0, .625), .084, teak)
    for i in range(9):
        board(((i-4)*.16, .03, .79), (.154, 2.58+rng.uniform(-.04, .04), .072), sapwood)
    for y in (-1.04, 0, 1.04):
        board((0, y, .722), (1.56, .135, .078))
    for s in (-1, 1):
        x = .902*s
        rim(x, .612, .536, .096, teak)
        rim(x, .625, .61, .101, iron)
        rim(x, .56, .548, .102, sapwood)
        rod((x-.16, 0, .625), (x+.16, 0, .625), .14, teak, n=20)
        rod((x+s*.124, 0, .625), (x+s*.15, 0, .625), .145, iron, n=20)
        for k in range(12):
            a = k*tau/12
            rod((x, .12*cos(a), .625+.12*sin(a)), (x, .55*cos(a), .625+.55*sin(a)),
                .039, sapwood, .026, 8)
        for y in (-1.14, -.4, .41, 1.18):
            board((s*.75, y, 1.065), (.065, .069, .78))
            for z in (1.29, 1.31, 1.33):
                rod((s*.73, y, z), (s*.73, y, z+.018), .074, fibre)
        for k in range(4):
            board((s*.689, 0, .897+.14*k), (.052, 2.61, .11), sapwood if k == 3 else teak)
        rod((s*.48, .84, .7), (s*.26, -3.42, .073), .073, teak, .051)
        for j in range(4):
            y = -3.22+j*.026
            rod((s*.27, y, .105), (s*.27, y+.024, .109), .066, fibre)
    rod((-.85, -3.29, .164), (.85, -3.29, .164), .061, sapwood)
    if loaded:
        for y, z, r, tint in ((.65, 1.12, .3, fibre), (.06, 1.1, .27, (.23, .051, .024)),
                              (-.54, 1.14, .31, sapwood), (.36, 1.54, .22, (.08, .1, .075))):
            rod((-.62, y, z), (.62, y, z), r, tint, n=18)
            for x in (-.42, .42):
                rod((x-.024, y, z), (x+.024, y, z), r+.012, fibre, n=18)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return obj


cart("Handcart", False)
bundles = cart("Baggage", True)
bundles.location.x = 3
out = root / "Intermediate/KuruGlb"
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(root / "ArtSource/Carts.blend"), compress=True)
bundles.location.x = 0
bpy.ops.export_scene.gltf(filepath=str(out / "Carts.glb"), export_vertex_color="ACTIVE", export_materials="NONE")

"""Head-bound pieces in Youth's bind pose. blender -b -P Tools/blender/headwear.py"""
from math import cos, pi, sin, tau
from pathlib import Path
from random import Random

import bmesh
import bpy
from mathutils import Vector

bpy.ops.wm.read_factory_settings(use_empty=True)
rng = Random(253)


class Piece:
    def __init__(self):
        self.bm = bmesh.new()
        self.color = self.bm.verts.layers.float_color.new("Dye")

    def vertex(self, p, rgb, light=1):
        x, front, height = p
        v = self.bm.verts.new((x/100, -front/100, height/100))
        v[self.color] = (*(light*c for c in rgb), 1)
        return v

    def join(self, a, b):
        for k in range(len(a)):
            self.bm.faces.new((a[k-1], a[k], b[k], b[k-1]))

    def strand(self, path, radius, rgb, sides=6):
        last = None
        for i, p in enumerate(path):
            axis = (path[min(i+1, len(path)-1)] - path[max(i-1, 0)]).normalized()
            if last is None:
                normal = axis.orthogonal().normalized()
            across = axis.cross(normal).normalized()
            normal = across.cross(axis)
            r = radius * min(1, (i+.2)/3, (len(path)-i-.8)/3)
            ring = [self.vertex(p + r*(cos(a)*normal + sin(a)*across), rgb, .85+.15*cos(a))
                    for a in (tau*j/sides for j in range(sides))]
            if last is not None:
                self.join(last, ring)
            else:
                self.bm.faces.new(tuple(reversed(ring)))
            last = ring
        self.bm.faces.new(last)

    def finish(self, name):
        bmesh.ops.recalc_face_normals(self.bm, faces=list(self.bm.faces))
        mesh = bpy.data.meshes.new(name)
        self.bm.to_mesh(mesh)
        self.bm.free()
        for poly in mesh.polygons:
            poly.use_smooth = True
        bpy.context.collection.objects.link(bpy.data.objects.new(name, mesh))


def coil():
    piece = Piece()
    dark = (.012, .008, .006)
    # Wind two hanks against the gathered nape. Short silver wisps follow the twist.
    for k in range(2):
        def track(t, offset, phase):
            a = tau*1.32*t + pi*k
            radius = 3.55 + .36*sin(3*a+.6) - 1.8*t**5 + offset*cos(phase + 5*t)
            return Vector((radius*sin(a) - .65,
                           -6.1 - 5.5*t - offset*sin(phase + 5*t),
                           132.1 + radius*cos(a) + .7*t))

        piece.strand([track(i/88, 0, 0) for i in range(89)], 2.08, dark, 14)
        for j in range(38):
            a = j*tau/38
            offset = rng.uniform(1.92, 2.13)
            silver = j % 7 == 3
            shade = rng.uniform(.07, .15) if silver else rng.uniform(.009, .026)
            rgb = (shade, shade*.84, shade*.7)
            piece.strand([track(i/64, offset, a) for i in range(65)], .055 if silver else .18, rgb, 4)
    piece.finish("SudhaCoil")


def wrap():
    piece = Piece()
    blue = (.024, .052, .082)
    madder = (.28, .048, .022)
    flax = (.57, .34, .13)
    # Cross section from the lower selvedge, across three uneven folds, back inside.
    section = [
        (-1.73, -.36, blue), (-1.78, .08, blue), (-1.70, .19, flax),
        (-1.61, .22, flax), (-1.54, .23, madder), (-1.32, .25, madder),
        (-1.24, .23, flax), (-1.19, .23, flax), (-1.10, .23, blue),
        (-.76, .20, blue), (-.55, .06, blue), (-.48, .36, blue),
        (-.32, .46, blue), (.24, .36, blue), (.48, .18, blue),
        (.62, .14, blue), (.60, .42, blue), (.78, .51, blue),
        (.96, .47, blue), (1.20, .30, blue), (1.35, .27, flax),
        (1.40, .25, flax), (1.55, .20, blue), (1.70, .04, blue),
        (1.64, -.54, blue), (1.35, -1.42, blue), (-1.4, -1.42, blue),
    ]
    radii = [10.63, 10.46, 10.12, 9.71, 9.27, 8.61, 8.13, 7.92,
             8.05, 8.22, 9.95, 10.97, 11.16]
    rows = []
    for i in range(144):
        a = tau*i/144
        u = min(i, 144-i)/6
        j = min(int(u), 11)
        radius = radii[j] + (radii[j+1]-radii[j])*(u-j)
        row = []
        for z, depth, rgb in section:
            t = z + .23*cos(2*a + z*1.4) + .08*sin(5*a-z)
            r = radius + depth - .12*t*cos(a) + .055*sin(11*a+z)
            p = (r*sin(a), 1.5+r*cos(a), 127.65+3.1*cos(a)+.5*sin(a)+t)
            row.append(piece.vertex(p, rgb, (.82+.34*depth)*rng.uniform(.93, 1.06)))
        rows.append(row)
    for i, row in enumerate(rows):
        piece.join(rows[i-1], row)
    piece.finish("RohaFold")


coil()
wrap()
out = Path(__file__).resolve().parents[2] / "Intermediate/KuruGlb"
out.mkdir(parents=True, exist_ok=True)
bpy.ops.export_scene.gltf(filepath=str(out / "Headwear.glb"), export_vertex_color="ACTIVE",
                          export_materials="NONE")

"""River-margin plants. Run Blender -b -P Tools/blender/reeds.py."""
from math import cos, sin, tau
from pathlib import Path
from random import Random

import bpy


root = Path(__file__).resolve().parents[2]
bpy.ops.wm.read_factory_settings(use_empty=True)


def plant(name, seed, flowering, cut=False):
    rng = Random(seed)
    verts, colours, faces = [], [], []

    def point(x, y, z, rgb):
        verts.append((x, y, z))
        colours.append((*rgb, min(1., max(z / 1.95, 0.))))

    def tint(c, k):
        return tuple(x*k for x in c)

    def stem(z):
        return (.024*z*z, -.018*z*z + .015*sin(z*3))

    def whorl(rings, sides):
        for i, (z, radius, colour) in enumerate(rings):
            x, y = stem(z)
            for j in range(sides):
                angle = tau * j / sides
                point(x + radius*cos(angle), y + radius*sin(angle), z,
                      tint(colour, rng.uniform(.8, 1.18)))
            if i:
                for j in range(sides):
                    a = len(verts) - sides + j
                    b = len(verts) - sides + (j+1) % sides
                    faces.append((a-sides, b-sides, b, a))

    straw = (.41, .24, .069)
    green = (.117, .153, .037)
    whorl([(-.09, .014, (.042, .038, .009)), (.4, .012, green),
           (.92, .011, green), (1.38, .009, straw), (1.91, .006, straw),
           (2., .001, straw)], 6)
    if flowering:
        brown = (.135, .044, .015)
        whorl([(1.52, .009, straw), (1.54, .021, brown), (1.58, .024, brown),
               (1.76, .022, tint(brown, 1.4)), (1.81, .017, brown),
               (1.82, .005, straw)], 8)

    for i in range(2 if cut else 7):
        angle = i*2.4 + rng.random()*.7
        z0 = .34*i if cut else .02 + i*.072
        x0, y0 = stem(z0)
        length = rng.uniform(.36,.6) if cut else rng.uniform(.86,1.55)
        width = rng.uniform(.012,.023)
        bend = rng.uniform(.32,1.05) if i > 2 else rng.uniform(1.05,1.38)
        dry = cut or i < 2
        for j in range(8):
            t = j/7
            a = angle + .33*t*t
            reach = length * (.09*t + .38*bend*t*t)
            z = z0 + length * (t - .58*bend*t**3)
            w = width * (.31+.69*sin(t*2.95)) * (1-t**5)
            col = tint(straw if dry else green, .43+1.1*t)
            if j == 7:
                col = straw
            for side in (-1,0,1):
                r = reach - (.006 if side == 0 else 0.)
                point(x0+r*cos(a)-side*w*sin(a), y0+r*sin(a)+side*w*cos(a), z,
                      tint(col, 1.15 if side == 0 else .95))
            if j:
                n = len(verts) - 3
                faces.extend([(n-3,n-2,n+1,n), (n-2,n-1,n+2,n+1)])

    coloured_mesh(name, verts, faces, colours, seed * 1.6)


def coloured_mesh(name, verts, faces, colours, offset):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    paint = mesh.color_attributes.new(name="Reed", type="BYTE_COLOR", domain="POINT")
    for datum, colour in zip(paint.data, colours):
        datum.color = colour
    for face in mesh.polygons:
        face.use_smooth = True
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.location.x = offset


def shoal():
    """Silt shelf for the existing grove. Local zero is the water line."""
    rng = Random(182)
    verts = [(0., 0., .57)]
    colours = [(.11, .085, .026, 1.)]
    faces = []
    sides = 144
    for i in range(1, 56):
        for j in range(sides):
            a = tau * j / sides
            r = (i + rng.uniform(-.25, .25)) / 55
            reach = 31 + 2.2*sin(3*a) + 1.4*cos(7*a) + .65*sin(15*a)
            x, y = r*reach*cos(a), r*reach*sin(a)
            z = (.57 + .14*sin(x*.35 + y*.29) + .08*cos(.7*y-.3*x)
                 + .04*cos(1.4*x)*sin(y) + rng.uniform(-.046,.046) - .91*r**7)
            verts.append((x, y, z))
            dry = min(1., max(0., (z-.04)*2.7))
            k = rng.uniform(.61, 1.12) * (.69 + .31*dry)
            colours.append(((.19-.086*dry)*k, (.093-.004*dry)*k, .032*k, 1.))
            b = 1 + (i-1)*sides
            v, w = b+j, b+(j+1)%sides
            faces.append((0,v,w) if i == 1 else (v-sides,v,w,w-sides))
    coloured_mesh("Shoal", verts, faces, colours, 42.)


plant("Rush", 0, False)
plant("Bulrush", 1, True)
plant("Crossing", 2, True, True)
shoal()
out = root / "Intermediate/KuruGlb"
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(root / "ArtSource/Reeds.blend"), compress=True)
for obj in bpy.context.scene.objects:
    obj.location.x = 0
bpy.ops.export_scene.gltf(filepath=str(out/"Reeds.glb"), export_vertex_color="ACTIVE",
                          export_materials="NONE")

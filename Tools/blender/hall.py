"""The hall of a hundred seats. Run with Blender 4.5 -b -t 4 -P Tools/blender/hall.py."""
from math import cos, sin, tau
from pathlib import Path
import random

import bpy
import bmesh
import numpy as np
from mathutils import Matrix, Vector

root = Path(__file__).resolve().parents[2]
bpy.ops.wm.read_factory_settings(use_empty=True)
rng = random.Random(97)
materials = {}
noise = np.random.default_rng(38)
y, x = np.indices((512, 512)) * (tau / 512)


def grain(name, bsdf, color):
    def field(horizontal, vertical):
        return sum(np.cos(x*noise.integers(1, horizontal)+y*noise.integers(-vertical, vertical)
                          + noise.random()*tau) for _ in range(24)) / 5
    grain = field(8, 8)
    tooth = noise.normal(size=x.shape)
    if name in ("Teak", "Lac"):
        grain = field(62, 3) + .6*np.sin(114*x + 4*field(6, 2))
    elif name == "Madder":
        grain += np.cos(162*y) + np.cos(154*x) * np.sin(162*y)
    elif name == "Basalt":
        grain += .54*field(40, 40) + .33*field(140, 140)
    elif name == "BellMetal":
        grain = .6*grain + .75*field(56, 56) + .28*np.cos(197*y)
    a = np.ones((512, 512, 4), np.float32)
    a[:, :, :3] = np.array(color) * np.clip(1 + grain*.18 + tooth*.085, .38, 1.55)[:, :, None]
    image = bpy.data.images.new(name + "_Grain", 512, 512, alpha=False)
    image.pixels.foreach_set(a.ravel())
    image.pack()
    node = mat.node_tree.nodes.new("ShaderNodeTexImage")
    node.image = image
    mat.node_tree.links.new(node.outputs["Color"], bsdf.inputs["Base Color"])


for name, color, metal, rough in [
    ("Teak", (.16, .064, .028), 0, .48),
    ("Lac", (.064, .021, .012), 0, .34),
    ("BellMetal", (.55, .31, .105), .82, .37),
    ("Madder", (.21, .024, .016), 0, .87),
    ("Basalt", (.115, .092, .083), 0, .67),
    ("Kohl", (.019, .014, .012), 0, .8),
]:
    mat = bpy.data.materials.new("Hall_" + name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*color, 1)
    bsdf.inputs["Metallic"].default_value = metal
    bsdf.inputs["Roughness"].default_value = rough
    if name != "Kohl":
        grain(name, bsdf, color)
    materials[name] = mat


class Carving:
    def __init__(self):
        self.bm = bmesh.new()
        self.slots = []

    def finish(self, vertices, material):
        if material not in self.slots:
            self.slots.append(material)
        for face in {f for v in vertices for f in v.link_faces}:
            face.material_index = self.slots.index(material)

    def block(self, mat, at, dims, rotation=0, bevel=.005):
        transform = Matrix.Translation(at) @ Matrix.Rotation(rotation, 4, 'Y')
        verts = bmesh.ops.create_cube(self.bm, size=1, matrix=transform @ Matrix.Diagonal((*dims, 1)))['verts']
        if bevel:
            edges = list({e for v in verts for e in v.link_edges})
            verts = bmesh.ops.bevel(self.bm, geom=edges, offset=min(min(dims)*.26, bevel),
                                    segments=2 if bevel > .01 else 1, affect='EDGES')['verts']
        self.finish(verts, mat)

    def turned(self, mat, at, profile, n=24, axis='Z', flute=0):
        rings = []
        for z, r in profile:
            ring = []
            for i in range(n):
                a = i*tau/n
                radius = r * (1 + flute * cos(12*a))
                p = Vector((radius*cos(a), radius*sin(a), z))
                if axis == 'Y':
                    p.y, p.z = -p.z, p.y
                ring.append(self.bm.verts.new(Vector(at) + p))
            if rings:
                last = rings[-1]
                for i in range(n):
                    self.bm.faces.new((last[i-1], last[i], ring[i], ring[i-1]))
            rings.append(ring)
        self.bm.faces.new(rings[0][::-1])
        self.bm.faces.new(rings[-1])
        self.finish([v for ring in rings for v in ring], mat)

    def flower(self, x, y, z, r):
        for i in range(12):
            a = tau*i/12
            self.block("BellMetal", (x+r*.59*sin(a), y, z+r*.59*cos(a)),
                       (r*.19, .014, r*.66), a, .005)
        self.turned("BellMetal", (x, y, z), [(-.01, .28*r), (.012, .27*r), (.021, .16*r)], axis='Y')

    def save(self, name, offset):
        mesh = bpy.data.meshes.new(name)
        for slot in self.slots:
            mesh.materials.append(materials[slot])
        self.bm.to_mesh(mesh)
        self.bm.free()
        mesh.update()
        uv = mesh.uv_layers.new()
        for poly in mesh.polygons:
            axis = max(range(3), key=lambda i: abs(poly.normal[i]))
            u, v = [(1, 2), (0, 2), (0, 1)][axis]
            for i in poly.loop_indices:
                p = mesh.vertices[mesh.loops[i].vertex_index].co
                uv.data[i].uv = (p[u]*1.32, p[v]*1.32)
        obj = bpy.data.objects.new(name, mesh)
        bpy.context.collection.objects.link(obj)
        obj.location = offset
        obj.modifiers.new("Carved edges", "WEIGHTED_NORMAL").keep_sharp = True
        obj.modifiers.new("Tangent basis", "TRIANGULATE").keep_custom_normals = True


def throne():
    c = Carving()
    c.block("Teak", (0, -.42, .455), (1.36, 1.08, .17), bevel=.024)
    c.block("Madder", (0, -.42, .56), (1.14, .92, .093), bevel=.035)
    for z in (.39, .51):
        c.block("BellMetal", (0, -.42, z), (1.37, 1.09, .012))
    for s in (-1, 1):
        x = .652*s
        for y, h in ((-.897, 2.06), (.02, .845)):
            c.turned("Lac", (x, y, 0), [(0,.111),(.06,.111),(.097,.074),(.19,.058),(.31,.087),
                     (.37,.082),(.54,.078),(h-.14,.058),(h-.09,.09),(h,.068)], 48, flute=.038)
            for z in (.058, .32, .56, h-.1, h):
                c.turned("BellMetal", (x,y,z), [(-.012,.091),(.0,.096),(.022,.087)])
            c.turned("BellMetal", (x,y,h), [(.02,.052),(.045,.081),(.097,.071),(.17,.015)], 48, flute=.09)
        c.block("Teak", (x,-.445,.81), (.148,1.02,.104), bevel=.026)
        for i in range(6):
            c.turned("Teak", (x, -.13-i*.124, .525), [(0,.033),(.09,.022),(.14,.032),(.24,.018)], 12)
    c.block("Lac", (0,-.965,1.23), (1.243,.11,1.39), bevel=.02)
    for i in range(-5,6):
        c.block("Teak", (i*.106,-.9,1.22), (.102,.048,1.32), bevel=.008)
    c.block("Madder", (0,-.836,1.19), (.91,.132,1.13), bevel=.055)
    for s in (-1,1):
        for dx in (.456,.55):
            c.block("BellMetal", (s*dx,-.817,1.225), (.014,.026,1.15))
        for k in range(9):
            c.block("BellMetal", (s*.507,-.85,.72+k*.126), (.05,.056,.05), tau/8)
    for z,w,d,h in ((1.79,1.28,.18,.085),(1.91,1.45,.17,.17),(2.027,1.51,.208,.065)):
        c.block("Teak",(0,-.89,z),(w,d,h),bevel=.016)
        c.block("BellMetal",(0,-.884,z+h*.33),(w+.007,d+.016,.013))
    for i in range(-4,5):
        c.flower(.147*i,-.795,1.903,.065)
    c.save("RoyalSeat", (0,0,0))


def bay():
    c = Carving()
    c.turned("Basalt", (0,0,0), [(0,.62),(.19,.62),(.22,.55),(.28,.55),(.43,.416),(.57,.44),
             (.68,.32),(4.87,.27),(5.02,.37),(5.12,.45),(5.23,.4),(5.34,.57)], 48, flute=.037)
    for h, r in ((.57,.445),(.68,.346),(1.05,.345),(4.79,.298),(5.11,.46)):
        c.turned("BellMetal", (0,0,h), [(-.022,r),(.012,r+.008),(.038,r)])
    for h,w in ((5.38,1.2),(5.55,1.59),(5.72,1.95)):
        c.block("Teak",(0,0,h),(w,w,.18),bevel=.018)
    c.block("Lac",(0,0,6.03),(1.08,6,.49),bevel=.026)
    for s in (-1,1):
        c.block("Teak",(s*.93,0,5.14),(.29,.47,2.36),s*.98,.02)
    c.save("LotusColumn", (3,0,0))


def seat():
    c = Carving()
    c.block("Teak",(0,0,0),(.62,.62,.095),bevel=.014)
    for x in (-.25,.25):
        for y in (-.25,.25):
            c.turned("Lac",(x,y,-.398),[(0,.053),(.05,.049),(.12,.034),(.32,.055),(.38,.049)], 8)
    for x in (-.25,0,.25):
        c.block("Teak",(x,-.26,.189),(.075,.07,.46))
    c.block("Lac",(0,-.26,.416),(.61,.088,.102),bevel=.014)
    c.save("EmptySeat", (1.7,0,.4))


def lamp():
    c = Carving()
    c.turned("BellMetal", (0,0,0), [(0,.22),(.028,.22),(.047,.17),(.098,.15),(.155,.072),
             (.28,.042),(.335,.073),(.38,.039),(1.09,.029),(1.14,.069),(1.23,.048),
             (1.285,.125),(1.341,.18),(1.35,.193),(1.366,.19),(1.37,.174),(1.34,.155)], 48)
    c.turned("Kohl", (0,0,1.34), [(0,.167),(.008,.167)])
    c.save("LampStand", (-1.7,0,0))


def paving():
    c = Carving()
    for i in range(10):
        for j in range(5):
            h = rng.uniform(-.003,0)
            c.block("Basalt", ((i-4.5)*1.30,(j-2)*1.2,h-.08), (1.295,1.195,.16), bevel=.009)
    for x in (-1.56,-1.48,1.48,1.56):
        c.block("BellMetal", (x,0,.001), (.018,6,.003), bevel=0)
    c.save("Paving", (0,6,0))


def bells():
    c = Carving()
    for i in range(9):
        x = (i-4)*.086
        y = .045*sin(i*.8)+.012*cos(i*2.8)
        rot = rng.uniform(-.47,.47)
        first = len(c.bm.verts)
        c.turned("BellMetal", (0,0,0), [(-.022,.022),(-.019,.025),(-.014,.025),(-.011,.022),
                     (.005,.019),(.016,.015),(.021,.008)], 24, axis='Y')
        c.block("Kohl",(0,-.017,.023),(.003,.015,.005),bevel=0)
        c.turned("Kohl",(0,-.022,0),[(-.003,.017),(0,.017)],axis='Y')
        for k in range(12):
            a = k*tau/12
            c.block("BellMetal",(.008*sin(a),.027+.008*cos(a),0),(.005,.005,.005),bevel=.001)
        c.bm.verts.ensure_lookup_table()
        bmesh.ops.transform(c.bm, verts=list(c.bm.verts)[first:],
                            matrix=Matrix.Translation((x,y,.025)) @ Matrix.Rotation(rot,4,'Z'))
        loop = Vector((x-.027*sin(rot),y+.027*cos(rot),.026))
        if i and i != 6:
            d = loop - last
            start = len(c.bm.verts)
            c.turned("Madder",(0,0,0),[(0,.003),(d.length,.003)],8)
            bmesh.ops.transform(c.bm, verts=list(c.bm.verts)[start:],
                                matrix=Matrix.Translation(last) @ d.to_track_quat('Z','Y').to_matrix().to_4x4())
        last = loop
    c.save("BrokenBells", (-2.8,0,0))


def remnants():
    c = Carving()
    rows = []
    for i in range(35):
        row = []
        for j in range(24):
            x, y = (i-17)*.055, (j-12)*.06
            h = .042*sin(28*y+4*x) + .036*cos(17*y-9*x) + .34*max(0,1-abs(y+.2*x)*2)*max(0,1-abs(x+.36))
            row.append(c.bm.verts.new((x+.055*sin(6*y),y+.028*cos(i),.061+h+rng.uniform(-.018,.018))))
            if i and j and (j>rng.randrange(3) and i>rng.randrange(3)):
                c.bm.faces.new((rows[-1][j-1],row[j-1],row[j],rows[-1][j]))
        rows.append(row)
    c.finish(list(c.bm.verts),"Kohl")
    for i in range(24):
        c.block("Kohl",(rng.uniform(-1.46,1.46),rng.uniform(-1,1),.04),
                (rng.uniform(.04,.31),rng.uniform(.03,.09),rng.uniform(.04,.09)),rng.uniform(-.18,.18))
    c.save("BurntFold", (-4,0,0))
    c = Carving()
    c.turned("BellMetal",(0,0,0),[(0,.044),(.012,.05),(.048,.105),(.053,.099),(.045,.09)])
    c.save("OilCup",(-2,1,0))
    c = Carving()
    c.turned("Kohl",(0,0,0),[(0,.007),(.014,.018),(.031,.017),(.062,.009),(.094,.001)],16)
    c.save("Wick",(-2,1,.05))


def courtyard():
    """A six-metre bay. The pierced screen casts the early sun onto the paving."""
    c = Carving()
    for z, h, d in [(.12,.24,.61),(.42,.4,.41),(.66,.10,.54), (2.83,.12,.5), (3.3,.48,.43)]:
        c.block("Basalt", (0,0,z), (6,d,h), bevel=.018)
    for z in (.76,2.72,3.03,3.59):
        c.block("Teak", (0,0,z), (6,.38,.15), bevel=.014)
    for x in range(-3,4):
        c.block("Lac", (x,0,1.74), (.11,.32,1.88), bevel=.01)
        for z in (.9,2.58):
            c.block("BellMetal", (x,0,z), (.15,.36,.045))
    for i in range(6):
        cx = i - 2.5
        c.block("Teak", (cx,0,1.74), (.92,.23,.08))
        for side in (-1,1):
            c.flower(cx,side*.226,3.31,.17)
        for j in range(2):
            cz = 1.28 + j*.92
            for s in (-1,1):
                for t in (-1,1):
                    c.block("Teak",(cx+.224*s,0,cz+.224*t),(.05,.12,.645),-s*t*tau/8)
                    c.block("Lac",(cx+.11*s,0,cz+.11*t),(.035,.10,.32),-s*t*tau/8)
                c.block("Teak",(cx,0,cz),(.034,.075,1.26),s*tau/8)
            c.turned("BellMetal", (cx,0,cz), [(-.08,.059),(.08,.059)], axis='Y', n=12)
    c.save("SunScreen", (0,10,0))

    c = Carving()
    for band, mat in enumerate(["BellMetal","Madder","BellMetal","Madder"]):
        levels = [0,.028,.12,.154,.84]
        rows = []
        for h in levels[band:band+2]:
            row = []
            for i in range(97):
                t = i/96
                drop = (.46*sin(t*tau/2)**.76+.04*cos(t*8*tau))*(1-h/.84)
                row.append(c.bm.verts.new((6*t-3, .052*sin(19*t*tau)+.16*drop, h-drop)))
            rows.append(row)
        for i in range(96):
            c.bm.faces.new((rows[0][i],rows[0][i+1],rows[1][i+1],rows[1][i]))
        c.finish(rows[0]+rows[1],mat)
    bmesh.ops.solidify(c.bm,geom=list(c.bm.faces),thickness=.006)
    c.save("Valance", (0,10,3.8))


throne()
bay()
seat()
lamp()
paving()
bells()
remnants()
courtyard()
out = root/'Intermediate/KuruGlb'
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(root/'ArtSource/Hall.blend'), compress=True)
for obj in bpy.context.scene.objects:
    obj.location = (0,0,0)
bpy.ops.export_scene.gltf(filepath=str(out/'Hall.glb'), export_apply=True, export_tangents=True)

"""Day 1. Bell origin is the thread hole. The two turns run along the palm."""
from math import cos, sin, tau
from pathlib import Path

import bpy
from mathutils import Vector

bpy.ops.wm.read_factory_settings(use_empty=True)
out = Path(__file__).resolve().parents[2] / "Intermediate/KuruGlb"
out.mkdir(parents=True, exist_ok=True)
verts, faces = [], []


def loft(rings):
    prev = None
    for ring in rings:
        row = list(range(len(verts), len(verts) + len(ring)))
        verts.extend(ring)
        if prev:
            for i in range(len(row)):
                faces.append((prev[i-1], prev[i], row[i], row[i-1]))
        prev = row


def turn(profile):
    loft([[(r*cos(i*tau/48), r*sin(i*tau/48), z) for i in range(48)] for z, r in profile])


def export(name):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.uv.smart_project(island_margin=.003)
    bpy.ops.object.mode_set(mode="OBJECT")
    bpy.ops.object.shade_smooth_by_angle(angle=.7)
    bpy.ops.export_scene.gltf(filepath=str(out / (name + ".glb")), use_selection=True, export_materials="NONE")
    obj.select_set(False)
    verts.clear()
    faces.clear()


# Rolled lip, chased ribs, hollow return and the suspended clapper.
turn([(-.065,.029), (-.064,.031), (-.061,.031), (-.059,.028), (-.057,.028),
      (-.056,.029), (-.054,.029), (-.053,.027), (-.036,.023), (-.032,.022),
      (-.030,.023), (-.028,.023), (-.027,.022), (-.020,.020), (-.014,.015),
      (-.011,.010), (-.010,.011), (-.007,.011), (-.006,.001),
      (-.014,.001), (-.016,.012), (-.022,.017), (-.031,.019), (-.055,.024),
      (-.065,.026), (-.065,.029)])
turn([(-.071,.001), (-.069,.006), (-.064,.008), (-.059,.006), (-.057,.002),
      (-.012,.002), (-.012,.001)])
loft([[((.009+.0024*cos(b))*cos(a), .0024*sin(b), (.009+.0024*cos(b))*sin(a))
       for b in (i*tau/10 for i in range(10))] for a in (j*tau/32 for j in range(33))])
for k in range(16):
    a = k*tau/16
    loft([[(r*cos(a)-w*sin(a)*cos(b), r*sin(a)+w*cos(a)*cos(b), z+w*.53*sin(b))
           for b in (i*tau/8 for i in range(8))]
          for z,r,w in [(-.053,.026,.0004), (-.048,.026,.0038), (-.036,.022,.0004)]])
export("ila_bell")

# The same double turn is worn in leather by Vasu and demonstrated in thread by Ila.
def wrap(t):
    a = (t-.5)*tau
    return Vector((.042*cos(a), .027*sin(a), .018*(t-1)))


def coil(section, twist=None):
    rows = []
    def row(offset, radial, t):
        angle = t*tau*17 + (twist or 0)
        r = .0009 if twist is not None else 0
        rows.append([offset + radial*(d+r*cos(angle)) + Vector((0, 0, h+r*sin(angle)))
                     for h,d in section])

    for i in range(193):
        t = i/96
        a = (t-.5)*tau
        radial = Vector((.027*cos(a), .042*sin(a), 0)).normalized()
        offset = wrap(t)
        # The free end drops away under the little finger, not across the thumb.
        if t > 1.95:
            offset.x -= .006*((t-1.95)/.05)**2
            radial = radial.lerp(Vector((0, 1, 0)), (t-1.95)/.05).normalized()
        row(offset, radial, t)
    for x, y, z in [(-.053,-.003,.018), (-.060,-.006,.018), (-.074,-.007,.020),
                    (-.089,-.005,.022), (-.103,.002,.020)]:
        row(Vector((x,y,z)), Vector((0,1,0)), 2)
    first = len(verts)
    loft(rows)
    faces.append(tuple(reversed(range(first, first+len(section)))))
    faces.append(tuple(range(len(verts)-len(section), len(verts))))


coil([(-.0045,-.002), (.0045,-.002), (.006,-.001), (.006,.001),
      (.005,.002), (.004,.002), (.0035,.0015), (.003,.002),
      (-.003,.002), (-.0035,.0015), (-.004,.002), (-.005,.002), (-.006,.001), (-.006,-.001)])
export("double_turn")
for k in range(3):
    coil([(.0012*cos(j*tau/8), .0012*sin(j*tau/8)) for j in range(8)], (k+.5)*tau/3)
export("thread_turn")

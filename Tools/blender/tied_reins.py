"""Day 3: leather reins looped on the bronze rail of chariot2.py."""
from math import cos, sin, tau
from pathlib import Path

import bpy

bpy.ops.wm.read_factory_settings(use_empty=True)
cord = bpy.data.curves.new("TiedReins", "CURVE")
cord.dimensions = "3D"
cord.resolution_u = 5
cord.bevel_depth = .012
cord.bevel_resolution = 2
cord.use_fill_caps = True


def strap(points):
    spline = cord.splines.new("BEZIER")
    spline.bezier_points.add(len(points)-1)
    for p, (x, forward, z) in zip(spline.bezier_points, points):
        p.co = (x, -forward, z)
        p.handle_left_type = p.handle_right_type = "AUTO"


for side in (-1, 1):
    x = side*.065
    turns = [(x + side*.032*i/8, .70 + .046*sin(i*tau/8), 1.64 + .046*cos(i*tau/8))
             for i in range(17)]
    strap([(side*.38, 3.36, 1.43), (side*.31, 2.5, 1.34), (side*.19, 1.4, 1.47),
           (x, .79, 1.68), *turns, (2*x, .62, 1.67), (2*x, .565, 1.45),
           (3*x, .535, 1.20 + .08*side), (4*x, .56, 1.46), (2*x, .645, 1.62),
           (1.4*x, .61, 1.69), (1.2*x, .585, 1.52)])

obj = bpy.data.objects.new("TiedReins", cord)
bpy.context.collection.objects.link(obj)
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.convert(target="MESH")
out = Path(__file__).resolve().parents[2] / "Intermediate/KuruGlb"
out.mkdir(parents=True, exist_ok=True)
bpy.ops.export_scene.gltf(filepath=str(out / "tied_reins.glb"), export_materials="NONE")

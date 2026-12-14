"""Processional and company standards. Blender -b -P Tools/blender/standards.py."""
from math import sin, cos
from pathlib import Path

import bpy
import numpy as np

root = Path(__file__).resolve().parents[2]
bpy.ops.wm.read_factory_settings(use_empty=True)
v, u = np.indices((512, 768))
x, y = u/512-.75, v/512-.5


def stroke(a, b, width):
    ab, bc = b[0]-a[0], b[1]-a[1]
    t = np.clip(((x-a[0])*ab + (y-a[1])*bc)/(ab*ab + bc*bc), 0, 1)
    return (x-a[0]-ab*t)**2 + (y-a[1]-bc*t)**2 < width**2


def icon(name):
    if name in ('Horse','MendedHorse'):
        # A running horse in profile, with a punched-out eye and saddle border.
        outline = [(-.34,.025),(-.46,.128),(-.54,.11),(-.62,.03),(-.53,.17),
                   (-.43,.19),(-.31,.128),(-.22,.16),(.04,.116),(.17,.255),
                   (.3,.29),(.35,.35),(.36,.27),(.49,.16),(.45,.103),
                   (.33,.15),(.277,.058),(.24,-.05),(.43,-.02),(.54,-.14),
                   (.50,-.15),(.407,-.079),(.195,-.13),(.061,-.292),
                   (-.035,-.31),(.11,-.10),(-.09,-.105),(-.182,-.08),
                   (-.23,-.202),(-.137,-.29),(-.205,-.302),(-.315,-.214),
                   (-.29,-.124),(-.51,-.169),(-.61,-.269),(-.648,-.247),
                   (-.535,-.097),(-.377,-.06)]
        mark = np.zeros(x.shape, dtype=bool)
        for (a,b),(c,d) in zip(outline,outline[1:]+outline[:1]):
            if b != d:
                mark ^= ((y > b) != (y > d)) & (x < a + (c-a)*(y-b)/(d-b))
        mark &= (x-.358)**2 + (y-.227)**2 > .014**2
        mark &= ~(stroke((-.195,.147),(-.15,.014),.012) |
                  stroke((-.15,.014),(.011,.014),.012) |
                  stroke((.011,.014),(.05,.128),.012))
        return mark
    if name == 'Palm':
        mark = stroke((-.025,-.32), (0,.12), .027)
        for angle in (.09,.72,1.36,2.0):
            for side in (-1,1):
                mid = (.18*side*sin(angle),.12+.17*cos(angle))
                mark |= stroke((0,.12),mid,.022)
                mark |= stroke(mid,(mid[0]*1.83,mid[1]-.09),.014)
        return mark
    if name == 'Altar':
        mark = (abs(x)<.245) & (y>-.235) & (y<-.09)
        for z in [-.27,-.065]:
            mark |= stroke((-.31,z),(.31,z),.024)
        for k in [-1,0,1]:
            mark |= (abs(x-.133*k-.032*np.sin(21*y))<.052-.126*y) & (y>-.02) & (y<.32-abs(k)*.10)
        return mark
    if name == 'Bull':
        mark = (abs(x)<.136+.17*y) & (y>-.27) & (y<.157)
        for k in [-1,1]:
            mark |= stroke((0,.092),(.26*k,.18),.042) | stroke((.26*k,.18),(.304*k,.319),.02)
            mark |= stroke((.14*k,.05),(.27*k,.014),.026)
            mark &= (x-.066*k)**2 + (y-.029)**2 > .023**2
        return mark | stroke((-.081,-.25),(.081,-.25),.048)
    mark = abs(y-.24)<.012
    for k in range(-2,3):
        mark |= stroke((k*.043,.21),(k*.186,-.308),.016)
    return mark


def pennant(name, dye, thread, index):
    border = np.minimum(.75-abs(x),.5-abs(y))
    motif = icon(name) | (border<.024) | (abs(border-.055)<.006)
    motif |= (np.abs((x*18)%1-.5)+abs(abs(y)-.398)*18 < .33)
    fabric = np.random.default_rng(index).normal(1,.034,x.shape)+.036*np.sin(v*2.1)+.05*np.sin(u*1.7)
    pixels = np.ones((*x.shape,4),np.float32)
    pixels[:,:,:3] = fabric[:,:,None]*np.where(motif[:,:,None],thread,dye)
    if name == 'MendedHorse':
        # An angled patch at the lower fly. Two short stitches, then a long one.
        patch = (abs(x-.485+.14*(y+.26))<.167) & (abs(y+.266-.1*(x-.48))<.115)
        pixels[patch,:3] *= (.88,.81,.65)
        stitch = stroke((.36,-.336),(.59,-.195),.009)
        for a,b,c in ((.407,-.307,.037),(.452,-.28,.044),(.51,-.246,.067)):
            stitch |= stroke((a,b),(a-.009,b+c),.009) | stroke((a,b),(a+c,b-.026),.009)
        pixels[stitch,:3] = (.37,.006,.003)
    image = bpy.data.images.new(name+"_Weave",768,512,alpha=False)
    image.pixels.foreach_set(pixels.ravel())
    image.pack()
    mat = bpy.data.materials.new(name+"_Silk")
    mat.use_nodes = True
    tree = mat.node_tree
    tex = tree.nodes.new('ShaderNodeTexImage')
    tex.image = image
    bsdf = tree.nodes.get('Principled BSDF')
    bsdf.inputs['Roughness'].default_value = .72
    tree.links.new(tex.outputs['Color'],bsdf.inputs['Base Color'])
    points, faces, uv = [], [], []
    for i in range(49):
        for j in range(33):
            h, k = i/48, j/32
            fold = sin(10*h+1.3*k+index)
            points.append((.035+3.65*h, h*(.32*fold+.11*sin(17*h-3*k)),
                           5.34+2.44*k-.24*h+.14*fold*h+.045*h*sin(27*h+k)))
            uv.append((h,k))
            if i and j:
                n = len(points)-1
                faces.append((n-34,n-33,n,n-1))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(points,[],faces)
    mesh.materials.append(mat)
    layer = mesh.uv_layers.new()
    for loop in mesh.loops:
        layer.data[loop.index].uv = uv[loop.vertex_index]
    for poly in mesh.polygons:
        poly.use_smooth = True
    obj = bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    obj.location.x = index*5
    obj.modifiers.new('Bound edge','SOLIDIFY').thickness = .012


ink, gold = (.076,.017,.009), (.92,.57,.18)
for i, (name, dye, thread) in enumerate([
        ('Palm',(.93,.87,.72),ink), ('Altar',(.92,.46,.037),ink),
        ('Bull',(.35,.011,.009),gold), ('Furrow',(.018,.18,.086),gold),
        ('Horse',(.89,.55,.07),ink), ('MendedHorse',(.89,.55,.07),ink)]):
    pennant(name,dye,thread,i)
out = root/'Intermediate/KuruGlb'
out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(root/'ArtSource/Standards.blend'),compress=True)
for obj in bpy.context.scene.objects:
    obj.location.x = 0
bpy.ops.export_scene.gltf(filepath=str(out/'Standards.glb'),export_apply=True)

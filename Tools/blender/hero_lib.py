"""Second-generation hero construction: photographic skin kept and graded, masks rasterised into UV space,
generated strand hair as cards, real scale geometry. Builds on kuru_human (MPFB CC0 base)."""
import bpy, bmesh, math, os, glob
import numpy as np
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
import kuru_human as K

rng = np.random.default_rng(11)
s2l = lambda c: np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
l2s = lambda c: np.where(c <= 0.0031308, c * 12.92, 1.055 * np.clip(c, 0, None) ** (1 / 2.4) - 0.055)

def blur(a, r):
    """Separable box blur x3 (close to gaussian), wraps at edges."""
    if r < 1: return a
    out = a.astype(np.float32)
    for _ in range(3):
        for ax in (0, 1):
            c = np.cumsum(np.concatenate([out.take(range(-r, 0), axis=ax), out, out.take(range(0, r + 1), axis=ax)], axis=ax), axis=ax)
            hi = c.take(range(2 * r + 1, 2 * r + 1 + out.shape[ax]), axis=ax); lo = c.take(range(0, out.shape[ax]), axis=ax)
            out = (hi - lo) / (2 * r + 1)
    return out

def load_rgb(path):
    img = bpy.data.images.load(path); w, h = img.size
    px = np.empty(w * h * 4, np.float32); img.pixels.foreach_get(px); bpy.data.images.remove(img)
    return px.reshape(h, w, 4)[..., :3].copy()

def save_img(name, arr, path, colorspace="sRGB"):
    return K.image_from_array(name, np.clip(arr, 0, 1).astype(np.float32), path, colorspace)

def raster_vertex_mask(me, values, size, uv_name=None):
    """Rasterises a per-vertex scalar into the mesh's UV layout (barycentric), returns size x size float image."""
    uvl = (me.uv_layers[uv_name] if uv_name else me.uv_layers.active).data
    out = np.zeros((size, size), np.float32)
    me.calc_loop_triangles()
    for t in me.loop_triangles:
        uv = np.array([uvl[l].uv[:] for l in t.loops], np.float32) * size; val = [values[v] for v in t.vertices]
        if max(val) <= 0: continue
        x0, y0 = np.floor(uv.min(0)).astype(int); x1, y1 = np.ceil(uv.max(0)).astype(int)
        x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, size - 1), min(y1, size - 1)
        if x1 < x0 or y1 < y0: continue
        xs, ys = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        (ax, ay), (bx, by), (cx, cy) = uv; den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
        if abs(den) < 1e-9: continue
        w0 = ((by - cy) * (xs - cx) + (cx - bx) * (ys - cy)) / den; w1 = ((cy - ay) * (xs - cx) + (ax - cx) * (ys - cy)) / den; w2 = 1 - w0 - w1
        inside = (w0 >= -0.02) & (w1 >= -0.02) & (w2 >= -0.02)
        v = w0 * val[0] + w1 * val[1] + w2 * val[2]
        sub = out[y0:y1 + 1, x0:x1 + 1]; sub[inside] = np.maximum(sub[inside], v[inside])
    return out

class Head:
    """Landmarks of the head measured from the rest mesh (Blender axes: face toward -Y, +X is the figure's left, Z up)."""
    def __init__(self, base, rig):
        me = base.data; self.co = np.array([v.co[:] for v in me.vertices], np.float32)
        gi = base.vertex_groups["head"].index; w = np.zeros(len(me.vertices), np.float32)
        for v in me.vertices:
            for g in v.groups:
                if g.group == gi: w[v.index] = g.weight
        body = np.array([K.is_skin({base.vertex_groups[g.group].name: g.weight for g in v.groups}) for v in me.vertices])
        self.w = w * body; hv = self.co[self.w > 0.6]
        self.top = hv[:, 2].max(); self.neck = rig.data.bones["head"].head_local.z
        front = hv[np.abs(hv[:, 0]) < 0.012]; self.nose_y = front[:, 1].min(); self.nose_z = front[np.argmin(front[:, 1]), 2]
        low = front[(front[:, 2] < self.nose_z - 0.035) & (front[:, 1] < front[:, 1].min() + 0.045)]; self.chin_z = low[:, 2].min()
        skull = hv[hv[:, 2] > self.nose_z + 0.02]; self.c = np.array([0, (skull[:, 1].max() + skull[:, 1].min()) / 2, self.nose_z + 0.035], np.float32)
        self.rx = np.abs(skull[:, 0]).max(); self.ry = (skull[:, 1].max() - skull[:, 1].min()) / 2; self.rz = self.top - self.c[2]
        self.back_y = skull[:, 1].max(); self.h = self.top - self.chin_z
    def polar(self, p):
        """(azimuth from the face direction in radians, elevation above the head centre) of points."""
        d = (p - self.c) / np.array([self.rx, self.ry, self.rz]); az = np.arctan2(np.abs(d[..., 0]), -d[..., 1]); el = np.arctan2(d[..., 2], np.hypot(d[..., 0], d[..., 1]))
        return az, el
    def scalp(self, p, front=0.62, side=0.20, back=-0.55):
        """Signed scalp field (>0 inside the hair region). Hairline elevation varies from forehead to temple to nape."""
        az, el = self.polar(p); t = az / math.pi
        line = np.where(t < 0.42, front + (side - front) * (t / 0.42) ** 1.6, side + (back - side) * ((t - 0.42) / 0.58) ** 0.8)
        return el - line

def grade_skin(base, hd, src_path, tex_dir, name, target=(0.36, 0.20, 0.125), stubble=0.6, hair_col=(0.012, 0.010, 0.009), brow=0.0, size=2048, scalp_args={}):
    """Photographic diffuse kept (only its mean is moved to `target`, linear), with stubble, scalp under-paint and lips;
    returns (diffuse, normal, roughness) images."""
    src = s2l(load_rgb(src_path)); me = base.data; n = src.shape[0]
    lum = src.mean(2); skin_px = lum > 0.03; mean = np.array([np.median(src[..., i][skin_px]) for i in range(3)])
    lin = src / mean * np.array(target, np.float32)
    lin = np.clip(lin + (lin - blur(lin, 6)) * 0.6, 0, 1)                       # micro-contrast
    red = src[..., 0] / np.maximum(src[..., 1], 1e-3) / (mean[0] / mean[1]); lips = np.clip((blur(red, 2) - 1.22) * 4, 0, 1)
    co = hd.co; z = co[:, 2]; x = np.abs(co[:, 0]); y = co[:, 1]
    # beard zone: below the nose, forward of the ear, excluding the neck far below the jaw
    jaw = np.clip((hd.nose_z - 0.012 - z) / 0.02, 0, 1) * np.clip((z - (hd.chin_z - 0.035)) / 0.03, 0, 1) * np.clip((hd.c[1] + hd.ry * 0.25 - y) / 0.03, 0, 1) * (hd.w > 0.3)
    side = np.clip((hd.nose_z + 0.03 - z) / 0.03, 0, 1) * np.clip((x - hd.rx * 0.72) / 0.012, 0, 1) * np.clip((hd.c[1] + hd.ry * 0.2 - y) / 0.03, 0, 1) * np.clip((z - hd.chin_z) / 0.02, 0, 1) * (hd.w > 0.3)
    mb = blur(raster_vertex_mask(me, np.maximum(jaw, side * 0.8), n), 5)
    sc = np.clip(hd.scalp(co, **scalp_args) / 0.10, 0, 1) * (hd.w > 0.5); ms = blur(raster_vertex_mask(me, sc, n), 4)
    noise = rng.random((n, n)).astype(np.float32); dots = np.clip((blur(noise, 1) - 0.5) * 9 + 0.55, 0, 1)
    st = mb * (1 - lips) * stubble * (0.45 + 0.55 * dots)
    hc = np.array(hair_col, np.float32)
    lin = lin * (1 - st[..., None]) + (hc * 2.2 + lin * 0.10) * st[..., None]
    lin = lin * (1 - ms[..., None]) + hc * 1.3 * ms[..., None]
    lipc = lin.mean(2, keepdims=True) * np.array([1.25, 0.80, 0.72], np.float32) * 0.8; lin = lin * (1 - lips[..., None] * 0.75) + lipc * lips[..., None] * 0.75
    d = save_img(name + "_Skin_D", l2s(lin), os.path.join(tex_dir, name + "_Skin_D.png"))
    hp = lum - blur(lum, 3); height = hp * 1.3 + (blur(noise, 1) - 0.5) * 0.025 + st * (dots - 0.5) * 0.25
    nm = save_img(name + "_Skin_N", K.height_to_normal(height, 2.2), os.path.join(tex_dir, name + "_Skin_N.png"), "Non-Color")
    rough = np.clip(0.56 - (lum / np.median(lum[skin_px]) - 1) * 0.12 + st * 0.2 + ms * 0.3 - lips * 0.06, 0.3, 0.95)
    r = save_img(name + "_Skin_R", np.dstack([rough] * 3), os.path.join(tex_dir, name + "_Skin_R.png"), "Non-Color")
    return d, nm, r

def skin_material(base, d, nm, r, sss=0.012):
    mat = base.material_slots[0].material; nt = mat.node_tree; nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial"); p = nt.nodes.new("ShaderNodeBsdfPrincipled"); nt.links.new(p.outputs[0], out.inputs[0])
    td = nt.nodes.new("ShaderNodeTexImage"); td.image = d; tn = nt.nodes.new("ShaderNodeTexImage"); tn.image = nm; tr = nt.nodes.new("ShaderNodeTexImage"); tr.image = r
    nmap = nt.nodes.new("ShaderNodeNormalMap"); nmap.inputs["Strength"].default_value = 0.5
    nt.links.new(td.outputs[0], p.inputs["Base Color"]); nt.links.new(tn.outputs[0], nmap.inputs["Color"]); nt.links.new(nmap.outputs[0], p.inputs["Normal"]); nt.links.new(tr.outputs[0], p.inputs["Roughness"])
    p.inputs["Subsurface Weight"].default_value = 1.0; p.inputs["Subsurface Radius"].default_value = (1.0, 0.36, 0.2); p.inputs["Subsurface Scale"].default_value = sss
    p.inputs["Specular IOR Level"].default_value = 0.45; mat.blend_method = "OPAQUE" if hasattr(mat, "blend_method") else None
    return mat

# ---------------------------------------------------------------- hair
def hair_texture(path, name, n=512, strands=46, col=(0.016, 0.011, 0.008)):
    """A sheet of fine vertical strands with alpha; the left quarter is denser (under layer), the right is wispy."""
    a = np.zeros((n, n), np.float32); shade = np.zeros((n, n), np.float32); ys = np.arange(n)
    for i in range(strands):
        x0 = rng.random() * n; amp = rng.random() * 5; ph = rng.random() * 6; wdt = 1.2 + rng.random() * 2.2; b = 0.5 + rng.random() * 0.9
        xs = x0 + np.sin(ys / n * 6.283 * (0.5 + rng.random()) + ph) * amp; dens = 1.0 if x0 < n * 0.55 else 0.6
        for dx in range(-3, 4):
            xi = (np.round(xs).astype(int) + dx) % n; wgt = np.clip(1 - np.abs(dx + (np.round(xs) - xs)) / wdt, 0, 1) * dens
            a[ys, xi] = np.maximum(a[ys, xi], wgt); shade[ys, xi] = np.maximum(shade[ys, xi], wgt * b)
    v = ys / n; taper = np.clip(v / 0.04, 0, 1) * np.clip((1 - v) / 0.35, 0, 1) ** 0.7; a *= taper[:, None]
    rgb = np.array(col, np.float32)[None, None] * (0.55 + shade[..., None] * 1.3)
    img = np.dstack([l2s(rgb), np.clip(a * 1.6, 0, 1)])
    return K.image_from_array(name, img.astype(np.float32), path)

def hair_material(name, img, rough=0.5):
    mat = bpy.data.materials.new(name); mat.use_nodes = True; nt = mat.node_tree; p = nt.nodes["Principled BSDF"]
    t = nt.nodes.new("ShaderNodeTexImage"); t.image = img; nt.links.new(t.outputs[0], p.inputs["Base Color"]); nt.links.new(t.outputs[1], p.inputs["Alpha"])
    p.inputs["Roughness"].default_value = rough; p.inputs["Specular IOR Level"].default_value = 0.25; p.inputs["Anisotropic"].default_value = 0.7
    mat.blend_method = "HASHED" if hasattr(mat, "blend_method") else None; mat.use_backface_culling = False
    return mat

class HairBuilder:
    """Collects strand polylines (with a surface normal per point) and turns them into ribbon cards."""
    def __init__(self, base, hd):
        self.base = base; self.hd = hd; self.strands = []
        bm = bmesh.new(); bm.from_mesh(base.data); bmesh.ops.triangulate(bm, faces=bm.faces)
        keep = [f for f in bm.faces if all(hd.w[v.index] > 0.3 for v in f.verts)]
        self.tris = [(np.array([v.co[:] for v in f.verts], np.float32), np.array(f.normal[:], np.float32)) for f in keep]
        self.bvh = BVHTree.FromPolygons([v.co[:] for v in bm.verts], [[v.index for v in f.verts] for f in keep]); bm.free()
        self.area = np.array([np.linalg.norm(np.cross(t[1] - t[0], t[2] - t[0])) / 2 for t, _ in self.tris])
    def roots(self, count, field):
        """Area-weighted random points on head triangles where field(p) > 0."""
        cen = np.array([t.mean(0) for t, _ in self.tris]); ok = field(cen) > 0; p = self.area * ok; p /= p.sum(); idx = rng.choice(len(self.tris), count, p=p); out = []
        for i in idx:
            t, nrm = self.tris[i]; a, b = rng.random(2)
            if a + b > 1: a, b = 1 - a, 1 - b
            out.append((t[0] + (t[1] - t[0]) * a + (t[2] - t[0]) * b, nrm))
        return out
    def on_skull(self, p, lift):
        loc, nrm, _, _ = self.bvh.find_nearest(Vector(p)); nrm = np.array(nrm[:], np.float32); return np.array(loc[:], np.float32) + nrm * lift, nrm
    def swept(self, root, nrm, goal, step=0.012, lift=(0.003, 0.009), wave=0.004, maxn=40, stop=0.03):
        """Follows the skull from the root toward `goal` (hair combed to a knot)."""
        pts = [(root + nrm * lift[0], nrm)]; p = root.copy(); ph = rng.random() * 6.283; fr = 2 + rng.random() * 3; l1 = lift[0] + rng.random() * (lift[1] - lift[0])
        for i in range(maxn):
            d = goal - p; dist = np.linalg.norm(d)
            if dist < stop: break
            d = d - nrm * np.dot(d, nrm); d /= max(np.linalg.norm(d), 1e-6); sidev = np.cross(nrm, d)
            p = p + d * step + sidev * math.sin(i * 0.5 * fr + ph) * wave; q, nrm = self.on_skull(p, 0); p = q
            pts.append((q + nrm * (lift[0] + (l1 - lift[0]) * min(1, (i + 1) / 4)), nrm))
        if len(pts) > 2: self.strands.append(pts)
        return pts
    def falling(self, root, nrm, length, curl=0.008, freq=38, out=0.012, back=0.0, gravity=1.0):
        """A loose lock: leaves the scalp along the normal, then hangs with a wave."""
        pts = []; ph = rng.random() * 6.283; n = max(4, int(length / 0.011)); p = root + nrm * 0.003; side = np.cross(nrm, [0, 0, 1.0]); side /= max(np.linalg.norm(side), 1e-6)
        v = nrm * out + np.array([0, back, 0.004], np.float32)
        for i in range(n):
            t = i / n; pts.append((p.copy(), nrm)); v = v * 0.80 + np.array([0, 0, -0.0105 * gravity], np.float32) * 0.36
            p = p + v + side * math.cos(t * length * freq + ph) * curl * min(1, t * 3) + nrm * math.sin(t * length * freq + ph) * curl * 0.7 * min(1, t * 3)
            loc, nn, _, dist = self.bvh.find_nearest(Vector(p))
            if dist < 0.006: p = np.array(loc[:], np.float32) + np.array(nn[:], np.float32) * 0.006
        self.strands.append(pts); return pts
    def coil(self, centre, radius, count, squash=(1, 1, 0.9), turns=1.3):
        """A knot of hair: strands wound round a small ellipsoid."""
        c = np.array(centre, np.float32)
        for k in range(count):
            ax = rng.normal(size=3); ax /= np.linalg.norm(ax); u = np.cross(ax, [0, 0, 1.0]); u /= max(np.linalg.norm(u), 1e-6); w = np.cross(ax, u); ph = rng.random() * 6.283; tilt = (rng.random() - 0.5) * 1.2; pts = []
            for i in range(16):
                a = ph + i / 15 * 6.283 * turns * (0.5 + rng.random() * 0.1); el = tilt * (1 - i / 15)
                d = (u * math.cos(a) + w * math.sin(a)) * math.cos(el) + ax * math.sin(el); pts.append((c + d * radius * np.array(squash) * (1 + 0.04 * rng.random()), d.astype(np.float32)))
            self.strands.append(pts)
    def cards(self, name, material, width=0.007, rig=None, bone="head"):
        vs, fs, uvs = [], [], []
        for pts in self.strands:
            n = len(pts); col = int(rng.random() * 4) / 4.0; w0 = width * (0.7 + rng.random() * 0.6); base_i = len(vs)
            for i, (p, nrm) in enumerate(pts):
                a = pts[min(i + 1, n - 1)][0] - pts[max(i - 1, 0)][0]; a /= max(np.linalg.norm(a), 1e-6); s = np.cross(a, nrm); ln = np.linalg.norm(s)
                s = s / ln if ln > 1e-4 else np.array([1, 0, 0], np.float32); t = i / (n - 1); w = w0 * (1 - 0.5 * t)
                vs += [tuple(p - s * w), tuple(p + s * w)]; uvs += [(col, t), (col + 0.25, t)]
            fs += [(base_i + 2 * i, base_i + 2 * i + 1, base_i + 2 * i + 3, base_i + 2 * i + 2) for i in range(n - 1)]
        me = bpy.data.meshes.new(name); me.from_pydata(vs, [], fs); uvl = me.uv_layers.new(name="UVMap")
        for l in me.loops: uvl.data[l.index].uv = uvs[l.vertex_index]
        me.materials.append(material); ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
        for p in me.polygons: p.use_smooth = True
        if rig:
            ob.parent = rig; ob.vertex_groups.new(name=bone).add(list(range(len(vs))), 1.0, "REPLACE"); ob.modifiers.new("Armature", "ARMATURE").object = rig
        print("HAIR", name, len(self.strands), "strands", len(fs), "quads"); return ob

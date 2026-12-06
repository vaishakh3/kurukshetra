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

def sculpt(objs, base, strokes):
    """Sculpt strokes as one space warp applied to every mesh (skin, eyes, lashes, brows, teeth, hair), so fitted parts stay fitted.
    Each stroke is (centre, radius, move) in the base mesh's axes, mirrored across X; move is a vector, or ("pinch", k) to draw points toward the stroke's centre line in X,
    ("scale", (kx, ky, kz)) to grow a feature about the centre,
    or ("inflate", d) to push along the direction from the head axis. Falloff is a smooth bump."""
    def warp(p):
        d = np.zeros_like(p)
        for c, r, mv in strokes:
            for sgn in ((1, -1) if abs(c[0]) > 1e-4 else (1,)):
                cc = np.array([c[0] * sgn, c[1], c[2]], np.float32); t = np.clip(1 - np.linalg.norm(p - cc, axis=1) / r, 0, 1); f = (t * t * (3 - 2 * t))[:, None]
                if isinstance(mv[0], str):
                    if mv[0] == "pinch": d[:, 0:1] += f * (cc[0] - p[:, 0:1]) * mv[1]
                    elif mv[0] == "scale": d += f * (p - cc) * np.array(mv[1], np.float32)    # grow or shrink a feature about its own centre
                    else: v = p - cc; v[:, 2] = 0; v[:, 0] = 0; d += f * np.array([sgn * mv[1] * 0.0, 0, 0], np.float32)
                else: d += f * np.array([mv[0] * sgn, mv[1], mv[2]], np.float32)
        return p + d
    bi = base.matrix_world.inverted()
    for o in objs:
        if o.type != "MESH": continue
        M = np.array(bi @ o.matrix_world, np.float32); Mi = np.linalg.inv(M)
        for blk in ([k.data for k in o.data.shape_keys.key_blocks] if o.data.shape_keys else [o.data.vertices]):
            n = len(blk); co = np.empty(n * 3, np.float32); blk.foreach_get("co", co); co = co.reshape(n, 3)
            w = warp(co @ M[:3, :3].T + M[:3, 3]); co = (w - M[:3, 3]) @ Mi[:3, :3].T; blk.foreach_set("co", co.ravel())
        o.data.update()

def trim_lower_lashes(base, lashes, keep=0.35):
    """The lower lash strip is as long as the upper one and reads as a row of black stitches under the eye: draw it back toward the lid it grows from."""
    bm = bmesh.new(); bm.from_mesh(lashes.data); bm.verts.ensure_lookup_table()
    to_b = base.matrix_world.inverted() @ lashes.matrix_world; back = to_b.inverted(); seen = set(); isles = []
    for v in bm.verts:
        if v.index in seen: continue
        st = [v]; isl = []
        while st:
            a = st.pop()
            if a.index in seen: continue
            seen.add(a.index); isl.append(a); st += [e.other_vert(a) for e in a.link_edges]
        isles.append(isl)
    mz = lambda isl: sum(a.co.z for a in isl) / len(isl)
    for sgn in (1, -1):
        side = [i for i in isles if sum(a.co.x for a in i) * sgn > 0]
        if len(side) < 2: continue
        for a in min(side, key=mz):
            ok, hit, _, _ = base.closest_point_on_mesh(to_b @ a.co)
            if ok: a.co = a.co.lerp(back @ hit, 1 - keep)
    bm.to_mesh(lashes.data); bm.free()

def grade_skin(base, hd, src_path, tex_dir, name, target=(0.36, 0.20, 0.125), stubble=0.6, hair_col=(0.012, 0.010, 0.009), brow=0.0, size=2048, scalp_args={}, paint=None, lip_tint=(1.25, 0.80, 0.72), lip_mix=0.75, up=1, chroma=1.0, micro=0.6, even=0.0, life=0.0, pores=0.0):
    """Photographic diffuse kept (only its mean is moved to `target`, linear), with stubble, scalp under-paint and lips;
    returns (diffuse, normal, roughness) images."""
    src = s2l(load_rgb(src_path)); me = base.data
    if up > 1: src = blur(np.repeat(np.repeat(src, up, 0), up, 1), 1)          # room for hair-fine marks
    n = src.shape[0]
    lum = src.mean(2); skin_px = lum > 0.03; mean = np.array([np.median(src[..., i][skin_px]) for i in range(3)])
    lin = src / mean * np.array(target, np.float32)
    if even > 0:                                                               # moles and dark flecks of the photograph eased out (they read as a rash on a tinted skin); lips and lids keep theirs
        sm = blur(lin, 5); dark = np.clip((sm.mean(2) - lin.mean(2)) / np.maximum(sm.mean(2), 1e-3) * 6, 0, 1)[..., None] * even; lin = lin * (1 - dark) + sm * dark
    lin = np.clip(lin + (lin - blur(lin, 6)) * micro, 0, 1)                     # micro-contrast
    red = src[..., 0] / np.maximum(src[..., 1], 1e-3) / (mean[0] / mean[1]); lips = np.clip((blur(red, 2) - 1.22) * 4, 0, 1)
    try:
        mc = (hd.co[load_target_verts("mouthSmileLeft", 6)].mean(0) + hd.co[load_target_verts("mouthSmileRight", 6)].mean(0)) / 2
        lips = lips * np.clip(blur(raster_vertex_mask(me, np.clip(1.6 - np.linalg.norm(hd.co - mc, axis=1) / 0.03, 0, 1) * (hd.w > 0.3), n), 3), 0, 1)
    except OSError: pass
    # off the face, the photograph's flushed nails, knuckles and palms are pulled back to the skin's own hue (they graded to painted red)
    body = 1 - np.clip(blur(raster_vertex_mask(me, (hd.w > 0.3).astype(np.float32), n), 4), 0, 1)
    fl = np.clip((blur(red, 1) - 1.06) * 6, 0, 1) * body * 0.85
    lin = lin * (1 - fl[..., None]) + lin.mean(2, keepdims=True) * np.array(target, np.float32) / np.mean(target) * fl[..., None]
    if chroma < 1: lin = lin.mean(2, keepdims=True) * np.array(target, np.float32) / np.mean(target) * (1 - chroma) + lin * chroma   # keep the pores, drop the photograph's flush
    co = hd.co; z = co[:, 2]; x = np.abs(co[:, 0]); y = co[:, 1]
    if life > 0:   # living skin is not one colour: broad drifts of lighter and darker, redder and sallower, and blood nearer the surface on cheeks, nose and ears
        def drift(cells):
            a_ = rng.random((cells + 1, cells + 1)).astype(np.float32); u_ = np.linspace(0, cells, n, endpoint=False, dtype=np.float32); k_ = u_.astype(int); f_ = u_ - k_; f_ = f_ * f_ * (3 - 2 * f_)
            r_ = a_[k_] * (1 - f_)[:, None] + a_[k_ + 1] * f_[:, None]; b_ = r_[:, k_] * (1 - f_)[None] + r_[:, k_ + 1] * f_[None] - 0.5; return b_ / max(1e-3, float(b_.std())) * 0.5
        lin = lin * (1 + life * (0.07 * drift(14) + 0.05 * drift(48) + 0.035 * drift(160)))[..., None]; h_ = drift(20) * 0.6 + drift(70) * 0.4
        lin = lin * (1 + life * h_[..., None] * np.array([0.05, -0.01, -0.07], np.float32))
        front = np.clip((hd.c[1] - y) / 0.03, 0, 1) * (hd.w > 0.5)
        cheek = np.exp(-((x - hd.rx * 0.55) / (hd.rx * 0.30)) ** 2) * np.exp(-((z - (hd.nose_z + 0.010)) / 0.022) ** 2) * front
        tip = np.exp(-(x / 0.013) ** 2) * np.exp(-((z - hd.nose_z) / 0.012) ** 2) * front; ear = np.clip((x - hd.rx * 0.93) / 0.008, 0, 1) * np.exp(-((z - (hd.nose_z + 0.02)) / 0.035) ** 2) * (hd.w > 0.5)
        fl_ = blur(raster_vertex_mask(me, np.clip(cheek * 0.9 + tip * 0.7 + ear, 0, 1), n), max(4, n // 120))[..., None]
        lin = lin * (1 + life * fl_ * np.array([0.14, -0.05, -0.09], np.float32))
    # beard zone: below the nose, forward of the ear, excluding the neck far below the jaw
    jaw = np.clip((hd.nose_z - 0.012 - z) / 0.02, 0, 1) * np.clip((z - (hd.chin_z - 0.035)) / 0.03, 0, 1) * np.clip((hd.c[1] + hd.ry * 0.25 - y) / 0.03, 0, 1) * (hd.w > 0.3)
    side = np.clip((hd.nose_z + 0.03 - z) / 0.03, 0, 1) * np.clip((x - hd.rx * 0.72) / 0.012, 0, 1) * np.clip((hd.c[1] + hd.ry * 0.2 - y) / 0.03, 0, 1) * np.clip((z - hd.chin_z) / 0.02, 0, 1) * (hd.w > 0.3)
    mb = blur(raster_vertex_mask(me, np.maximum(jaw, side * 0.8), n), 5)
    sc = np.clip(hd.scalp(co, **scalp_args) / 0.13, 0, 1) * (hd.w > 0.5); ms = blur(raster_vertex_mask(me, sc, n), max(4, n // 110))    # a wide soft ramp: a narrow one steps from vertex to vertex along the hairline
    noise = rng.random((n, n)).astype(np.float32); dots = np.clip((blur(noise, 1) - 0.5) * 9 + 0.55, 0, 1)
    st = mb * (1 - lips) * stubble * (0.78 + 0.22 * dots)
    hc = np.array(hair_col, np.float32)
    lin = lin * (1 - st[..., None]) + (hc * 2.2 + lin * 0.10) * st[..., None]
    lin = lin * (1 - ms[..., None]) + hc * 1.3 * ms[..., None]
    lipc = lin.mean(2, keepdims=True) * np.array(lip_tint, np.float32) * 0.8; lin = lin * (1 - lips[..., None] * lip_mix) + lipc * lips[..., None] * lip_mix
    if paint: lin = paint(lin, lips)
    d = save_img(name + "_Skin_D", l2s(lin), os.path.join(tex_dir, name + "_Skin_D.png"))
    hp = lum - blur(lum, 3); height = hp * 1.3 + (blur(noise, 1) - 0.5) * 0.025 + st * (dots - 0.5) * 0.25
    if pores > 0:   # pore-scale grain and fine cross-hatched skin lines: without them a close-up cheek is a smooth moulded shell
        n2 = rng.random((n, n)).astype(np.float32); cell = blur(n2, 1) - blur(n2, 3); yy, xx = np.mgrid[0:n, 0:n].astype(np.float32) / n; wob = blur(rng.random((n, n)).astype(np.float32), 12) * 40
        lines = np.sin((xx + yy) * 900 + wob) * np.sin((xx - yy) * 760 - wob) * 0.012
        height = height + pores * (cell * 0.55 + lines) * (1 - lips * 0.7)
    nm = save_img(name + "_Skin_N", K.height_to_normal(height, 2.2), os.path.join(tex_dir, name + "_Skin_N.png"), "Non-Color")
    rough = np.clip(0.56 - (lum / np.median(lum[skin_px]) - 1) * 0.12 + st * 0.2 + ms * 0.3 - lips * 0.06, 0.3, 0.95)
    r = save_img(name + "_Skin_R", np.dstack([rough] * 3), os.path.join(tex_dir, name + "_Skin_R.png"), "Non-Color")
    return d, nm, r

# ---------------------------------------------------------------- face painting
def load_target_verts(name, top=12):
    """Indices of the vertices a face-unit target moves most (used as facial landmarks)."""
    rows = [l.split() for l in open(os.path.join(K.USER, "targets", "faceunits", name + ".target")) if l.strip() and not l.startswith("#")]
    rows.sort(key=lambda r: -(float(r[1]) ** 2 + float(r[2]) ** 2 + float(r[3]) ** 2)); return [int(r[0]) for r in rows[:top]]

class Patch:
    """A locally flat piece of the face: maps (x, z) offsets in metres about `centre` to pixels of the skin texture, so marks can be drawn at true size."""
    def __init__(self, base, hd, centre, radius, n):
        me = base.data; uvl = me.uv_layers.active.data; vu = np.zeros((len(me.vertices), 2), np.float32)
        for l in me.loops: vu[l.vertex_index] = uvl[l.index].uv[:]
        c = np.array(centre, np.float32); d = hd.co - c; near = (np.linalg.norm(d, axis=1) < radius) & (hd.w > 0.3)
        nrm = np.array([v.normal[:] for v in me.vertices], np.float32); near &= (nrm[:, 1] < -0.25) & (np.abs(d[:, 1]) < radius * 0.6)
        A = np.c_[d[near][:, 0], d[near][:, 2], np.ones(near.sum())]; B = vu[near] * n; keep = np.ones(len(A), bool)
        for _ in range(6):      # drop vertices whose UVs lie on another island (inner lids, mouth interior)
            sol, *_ = np.linalg.lstsq(A[keep], B[keep], rcond=None); res = np.linalg.norm(A @ sol - B, axis=1); keep = res < max(6.0, 2.5 * np.median(res[keep]))
        self.M = sol[:2].T; self.t = sol[2]; self.Mi = np.linalg.inv(self.M); self.n = n; self.r = radius
    def paint(self, lin, fn, colour, keep=None):
        """fn(x, z) -> coverage 0..1 over the patch; blends `colour` (linear rgb, or a function of the pixels beneath) into lin."""
        ext = int(np.abs(self.M).sum(1).max() * self.r) + 2; n = self.n
        x0, y0 = np.clip((self.t - ext).astype(int), 0, n - 1); x1, y1 = np.clip((self.t + ext).astype(int), 0, n - 1)
        px, py = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5); q = np.stack([px - self.t[0], py - self.t[1]], -1) @ self.Mi.T
        a = np.clip(fn(q[..., 0], q[..., 1]), 0, 1) * (np.hypot(q[..., 0], q[..., 1]) < self.r)
        if keep is not None: a = a * keep[n - 1 - y1:n - y0][::-1][:, x0:x1 + 1] if False else a * keep[y0:y1 + 1, x0:x1 + 1]
        sub = lin[y0:y1 + 1, x0:x1 + 1]; col = colour(sub) if callable(colour) else np.array(colour, np.float32)
        lin[y0:y1 + 1, x0:x1 + 1] = sub * (1 - a[..., None]) + col * a[..., None]
        return a

def hairs(x, z, slope, freq=2600.0, seed=0.0):
    """Fine combed strokes for painted brows and moustache."""
    u = x * slope + z; return 0.95 + 0.05 * np.sin(u * freq + seed)    # faint: stronger strokes ring like moire where the comb direction turns along an arched brow

def face_marks(base, hd, parts, n, brow=1.0, kohl=0.6, moustache=0.0, tilak=None, hair_col=(0.012, 0.010, 0.009), brow_arch=0.0035, brow_thick=0.0052, tilak_size=1.0, kohl_width=0.0042, kohl_wing=0.0):
    """Returns paint(lin, lips) for grade_skin: brows drawn hair by hair, kohl along the lash line, a moustache and a tilak."""
    co = hd.co; hc = np.array(hair_col, np.float32)
    bro = np.array([base.matrix_world.inverted() @ parts["Eyebrows"].matrix_world @ v.co for v in parts["Eyebrows"].data.vertices], np.float32)
    lash = np.array([base.matrix_world.inverted() @ parts["Eyelashes"].matrix_world @ v.co for v in parts["Eyelashes"].data.vertices], np.float32)
    cl, cr = co[load_target_verts("mouthSmileLeft", 6)].mean(0), co[load_target_verts("mouthSmileRight", 6)].mean(0); mouth = (cl + cr) / 2; mw = abs(cl[0] - cr[0]) / 2
    def paint(lin, lips):
        ink = lambda sub: hc * 1.6 + sub * 0.06
        if brow > 0:
            for sgn in (1, -1):
                b = bro[bro[:, 0] * sgn > 0]; xi, xo = np.abs(b[:, 0]).min(), np.abs(b[:, 0]).max(); L = xo - xi + 0.006; zc = np.median(b[:, 2]); c = (sgn * (xi + xo) / 2, b[:, 1].mean(), zc)
                def f(x, z, sgn=sgn, xi=xi, L=L, cx=(xi + xo) / 2):
                    s = np.clip((np.abs(x + sgn * cx) - xi + 0.004) / L, 0, 1); zz = z - (brow_arch * np.sin(np.pi * s ** 0.85) - 0.0022 * s ** 3 - 0.001)
                    th = brow_thick * (0.55 + 0.45 * np.clip(s / 0.12, 0, 1)) * (1 - 0.72 * s ** 1.7)
                    body = np.clip((th - np.abs(zz)) / 0.0016, 0, 1) * np.clip(s / 0.04, 0, 1) * np.clip((1 - s) / 0.05, 0, 1)
                    return body * hairs(x * sgn, z, 0.9 - 1.9 * s, seed=sgn) * brow
                Patch(base, hd, c, 0.034, n).paint(lin, f, ink)
        if kohl > 0:
            from mathutils import kdtree
            kd = kdtree.KDTree(len(lash)); [kd.insert(p, i) for i, p in enumerate(lash)]; kd.balance()
            near = np.array([max(0.0, 1 - kd.find(p)[2] / kohl_width) if hd.w[i] > 0.3 else 0.0 for i, p in enumerate(co)], np.float32)
            if kohl_wing > 0:     # the line is drawn out past the outer corner and lifted, the long lotus-petal eye of the paintings
                for sgn in (1, -1):
                    e = lash[lash[:, 0] * sgn > 0]; oc = e[np.argmax(np.abs(e[:, 0]))]; a0 = oc + np.array([sgn * 0.001, 0, 0], np.float32); a1 = oc + np.array([sgn * kohl_wing, kohl_wing * 0.75, kohl_wing * 0.42], np.float32)
                    ab = a1 - a0; t = np.clip(((co - a0) @ ab) / (ab @ ab), 0, 1); dd = co - (a0 + t[:, None] * ab); dd[:, 1] *= 0.25; dist = np.linalg.norm(dd, axis=1)
                    near = np.maximum(near, np.clip(1 - dist / (kohl_width * (0.85 - 0.55 * t)), 0, 1) * (hd.w > 0.3))
            k = blur(raster_vertex_mask(base.data, near, n), 2) * kohl; lin[:] = lin * (1 - k[..., None]) + np.array([0.006, 0.005, 0.006], np.float32) * k[..., None]
        if moustache > 0:
            lo, hi = mouth[2] + 0.0068, hd.nose_z - 0.0075; c0 = (0.0, mouth[1], (lo + hi) / 2)
            def f(x, z):
                s = np.abs(x) / (mw * 1.3); droop = 0.014 * s ** 2.2; mid = (lo + hi) / 2 - droop - c0[2]; th = (hi - lo) / 2 * (1.5 - 0.7 * s ** 1.5) * max(1.0, moustache) ** 0.5
                return np.clip((th - np.abs(z - mid)) / 0.0018, 0, 1) * np.clip((1 - s) / 0.10, 0, 1) * np.clip(np.abs(x) / 0.0015, 0.3, 1) * min(1.0, 0.93 * moustache)
            Patch(base, hd, c0, 0.05, n).paint(lin, f, ink)
        if tilak:
            bz = np.median(bro[:, 2]); by = co[(np.abs(co[:, 0]) < 0.006) & (np.abs(co[:, 2] - bz - 0.02) < 0.006) & (hd.w > 0.3)][:, 1].min(); c = (0.0, by, bz + 0.016 * tilak_size + 0.002); P = Patch(base, hd, c, 0.036, n); _p = P.paint; P.paint = lambda lin, fn, col: _p(lin, lambda x, z: fn(x / tilak_size, z / tilak_size), col)
            sind = np.array([0.42, 0.012, 0.008], np.float32); chandan = np.array([0.62, 0.50, 0.30], np.float32); e = lambda v, w=0.0009: np.clip(v / w, 0, 1)
            if tilak == "flame":      # a single upward stroke of sindoor, broad at the root and drawn to a point
                P.paint(lin, lambda x, z: e(0.0034 * (1 - np.clip((z + 0.008) / 0.027, 0, 1) ** 1.5) * e(z + 0.0085, 0.002) - np.abs(x)) * (z < 0.019) * 0.92, sind)
            elif tilak == "urdhva":   # two sandal-paste lines rising from the bridge with a red flame between them
                P.paint(lin, lambda x, z: e(0.0012 - np.abs(np.abs(x) - (0.0022 + 0.0042 * np.clip((z + 0.012) / 0.03, 0, 1) ** 0.7))) * (z > -0.0125) * (z < 0.020) * 0.9
                        + e(0.0034 - np.hypot(x, (z + 0.0125) * 1.3)) * 0.9, chandan)
                P.paint(lin, lambda x, z: e(0.0016 * (1 - np.clip((z + 0.006) / 0.022, 0, 1) ** 2) - np.abs(x)) * (z > -0.006) * (z < 0.016) * 0.9, sind)
            elif tilak == "bindi":    # a round sindoor dot between the brows
                P.paint(lin, lambda x, z: e(0.0036 - np.hypot(x, z + 0.006)) * 0.95, sind)
            elif tilak == "tripundra":  # three bands of ash across the brow
                P.paint(lin, lambda x, z: e(0.0011 - np.abs((z - 0.004) % 0.0052 - 0.0026)) * (z > -0.0036) * (z < 0.0118) * e(0.021 - np.abs(x), 0.004) * 0.7, np.array([0.60, 0.58, 0.54], np.float32))
                P.paint(lin, lambda x, z: e(0.0022 - np.hypot(x, z - 0.004)) * 0.9, sind)
        return lin
    return paint

def eye_grade(eyes, tex_dir, name, iris=(0.13, 0.05, 0.018), sclera=(0.70, 0.62, 0.55)):
    """Near-black brown irises with a dark limbal ring, and whites that are not paper white."""
    for slot in eyes.material_slots:
        for nd in slot.material.node_tree.nodes:
            if nd.type != "TEX_IMAGE" or not nd.image: continue
            w, h = nd.image.size; px = np.empty(w * h * 4, np.float32); nd.image.pixels.foreach_get(px); px = px.reshape(h, w, 4); lin = s2l(px[..., :3])
            mx, mn = lin.max(2), lin.min(2); sat = (mx - mn) / np.maximum(mx, 1e-3); lum = lin.mean(2)
            k = np.clip((sat - 0.25) / 0.2, 0, 1)[..., None] * np.clip(lum / 0.02, 0, 1)[..., None] * (lin[..., 0] > lin[..., 2])[..., None]; keepc = (lin[..., 2] >= lin[..., 0])[..., None] * (sat > 0.1)[..., None]; orig = lin.copy()
            ir = np.clip(lum / max(1e-3, np.percentile(lum[sat > 0.4], 85)), 0, 1.4)[..., None] ** 1.4 * np.array(iris, np.float32)
            lin = (lin * np.array(sclera, np.float32)) * (1 - k) + ir * k
            lin = np.where(keepc, orig, lin)      # the cornea swatch stays as authored
            img = bpy.data.images.new(name + "_Eye", w, h, alpha=True); px[..., :3] = l2s(np.clip(lin, 0, 1)); img.pixels.foreach_set(px.ravel())
            img.filepath_raw = os.path.join(tex_dir, name + "_Eye.png"); img.file_format = "PNG"; img.save(); nd.image = img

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
    """Four lock columns side by side: each is nearly solid along its core, breaks into single hairs at both edges and frays to a tip.
    Column 3 is the thinnest (flyaways and facial hair). `strands` is kept for callers and scales the density."""
    a = np.zeros((n, n), np.float32); shade = np.zeros((n, n), np.float32); ys = np.arange(n); v = ys / n; cw = n // 4; k = strands / 46.0
    for c in range(4):
        for i in range(int((150, 130, 110, 60)[c] * k)):
            u = np.clip(rng.normal(0.5, (0.20, 0.22, 0.24, 0.26)[c]), 0.03, 0.97); ph = rng.random() * 6.283; amp = rng.random() * 0.035; wdt = 0.9 + rng.random() * 1.3; b = 0.35 + rng.random() * 1.0
            length = 1.0 - rng.random() ** 2 * (0.5 if abs(u - 0.5) > 0.3 else 0.22); pinch = 1 - 0.55 * np.clip((v - 0.55) / 0.45, 0, 1) ** 1.5
            xs = (c + 0.5 + ((u - 0.5) * pinch + np.sin(v * 6.283 * (0.4 + rng.random()) + ph) * amp)) * cw; live = (v < length) * np.clip((length - v) / 0.06, 0, 1)
            for dx in range(-2, 3):
                xi = np.clip(np.round(xs).astype(int) + dx, c * cw + 1, (c + 1) * cw - 2); wgt = np.clip(1 - np.abs(dx + (np.round(xs) - xs)) / wdt, 0, 1) * live
                a[ys, xi] = np.maximum(a[ys, xi], wgt); shade[ys, xi] = np.maximum(shade[ys, xi], wgt * b)
    a *= np.clip(v / 0.05, 0, 1)[:, None]
    rgb = np.array(col, np.float32)[None, None] * (0.45 + shade[..., None] * 1.5)
    rgb = np.where(a[..., None] > 0.02, rgb, np.array(col, np.float32)[None, None] * 1.1)      # colour bleeds under the cut-out edge
    img = np.dstack([l2s(rgb), np.clip(a * 1.8, 0, 1)])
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
        self.base = base; self.hd = hd; self.strands = []; self.groups = []
        bm = bmesh.new(); bm.from_mesh(base.data); bmesh.ops.triangulate(bm, faces=bm.faces)
        keep = [f for f in bm.faces if all(hd.w[v.index] > 0.3 for v in f.verts)]
        self.tris = [(np.array([v.co[:] for v in f.verts], np.float32), np.array(f.normal[:], np.float32)) for f in keep]
        self.bvh = BVHTree.FromPolygons([v.co[:] for v in bm.verts], [[v.index for v in f.verts] for f in keep]); bm.free()
        self.area = np.array([np.linalg.norm(np.cross(t[1] - t[0], t[2] - t[0])) / 2 for t, _ in self.tris])
    def group(self, width=None, cols=(0, 1, 2), taper=0.5, root=0.0):
        """Strands added after this call are built as cards of this half-width, from these texture columns."""
        self.groups.append((len(self.strands), width, cols, taper, root))   # root: the card starts from a point over this fraction of its length
    def fur(self, field, count, direction, length=(0.008, 0.014), lift=(0.0006, 0.003), steps=4):
        """Short hairs that lie along the skin (moustache, brows, beard): field(points) > 0 marks the patch, direction(root) gives the comb."""
        for root, nrm in self.roots(count, field):
            L = length[0] + rng.random() * (length[1] - length[0]); d = np.array(direction(root), np.float32); p = root.copy(); pts = [(root + nrm * lift[0], nrm)]
            for i in range(steps):
                t = d - nrm * np.dot(d, nrm); t /= max(np.linalg.norm(t), 1e-6); p = p + t * L / steps; q, nrm = self.on_skull(p, 0); p = q
                pts.append((q + nrm * (lift[0] + (lift[1] - lift[0]) * ((i + 1) / steps) ** 1.4), nrm))
            self.strands.append(pts)
    def roots(self, count, field):
        """Area-weighted random points on head triangles where field(p) > 0."""
        cen = np.array([t.mean(0) for t, _ in self.tris]); ok = np.asarray(field(cen) > 0)
        for k_ in range(3): ok = ok | np.asarray(field(np.array([t[k_] for t, _ in self.tris], np.float32)) > 0)
        p = self.area * ok; p /= p.sum(); idx = rng.choice(len(self.tris), count, p=p); out = []
        for i in idx:
            t, nrm = self.tris[i]; a, b = rng.random(2)
            if a + b > 1: a, b = 1 - a, 1 - b
            out.append((t[0] + (t[1] - t[0]) * a + (t[2] - t[0]) * b, nrm))
        if out:   # the field is tested at each root, not per triangle, so the hairline is a smooth line and not a stair of faces
            keep = np.asarray(field(np.array([o[0] for o in out], np.float32)) > 0)
            out = [o for o, k_ in zip(out, keep) if k_]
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
    def falling(self, root, nrm, length, curl=0.008, freq=38, out=0.012, back=0.0, gravity=1.0, ph=None):
        """A loose lock: leaves the scalp along the normal, then hangs with a wave."""
        pts = []; ph = rng.random() * 6.283 if ph is None else ph; n = max(4, int(length / 0.011)); p = root + nrm * 0.003; side = np.cross(nrm, [0, 0, 1.0]); side /= max(np.linalg.norm(side), 1e-6)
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
        for si, pts in enumerate(self.strands):
            gw, cols, tp, rt = width, (0, 1, 2, 3), 0.5, 0.0
            for g0, w_, c_, t_, r_ in self.groups:
                if si >= g0: gw, cols, tp, rt = (w_ or width), c_, t_, r_
            n = len(pts); col = cols[int(rng.random() * len(cols))] / 4.0; w0 = gw * (0.7 + rng.random() * 0.6); base_i = len(vs); flip = rng.random() < 0.5
            for i, (p, nrm) in enumerate(pts):
                a = pts[min(i + 1, n - 1)][0] - pts[max(i - 1, 0)][0]; a /= max(np.linalg.norm(a), 1e-6); s = np.cross(a, nrm); ln = np.linalg.norm(s)
                s = s / ln if ln > 1e-4 else np.array([1, 0, 0], np.float32); t = i / (n - 1); w = w0 * (1 - tp * t) * (min(1.0, 0.08 + t / rt) if rt else 1.0)
                vs += [tuple(p - s * w), tuple(p + s * w)]; uvs += [(col + 0.25, t), (col, t)] if flip else [(col, t), (col + 0.25, t)]
            fs += [(base_i + 2 * i, base_i + 2 * i + 1, base_i + 2 * i + 3, base_i + 2 * i + 2) for i in range(n - 1)]
        me = bpy.data.meshes.new(name); me.from_pydata(vs, [], fs); uvl = me.uv_layers.new(name="UVMap")
        for l in me.loops: uvl.data[l.index].uv = uvs[l.vertex_index]
        me.materials.append(material); ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
        for p in me.polygons: p.use_smooth = True
        if rig:
            ob.parent = rig; ob.vertex_groups.new(name=bone).add(list(range(len(vs))), 1.0, "REPLACE"); ob.modifiers.new("Armature", "ARMATURE").object = rig
        print("HAIR", name, len(self.strands), "strands", len(fs), "quads"); return ob

def facial_hair(hb, base, hd, parts, moustache=0.0, brows=1.0, beard=0.0, brow_arch=0.0035, brow_fine=False):   # brow_fine: a drawn, groomed brow whose hairs lie along the arch
    """Real hairs over the painted marks: a moustache combed out and down from the philtrum, brows combed outward, an optional beard."""
    co = hd.co; cl, cr = co[load_target_verts("mouthSmileLeft", 6)].mean(0), co[load_target_verts("mouthSmileRight", 6)].mean(0); mouth = (cl + cr) / 2; mw = abs(cl[0] - cr[0]) / 2
    if moustache > 0:
        lo, hi = mouth[2] + 0.0055, hd.nose_z - 0.0065
        def f(p):
            sx = np.abs(p[:, 0]) / (mw * 1.28); mid = (lo + hi) / 2 - 0.014 * sx ** 2.2; th = (hi - lo) / 2 * (1.45 - 0.7 * sx ** 1.5)
            return np.where((sx < 1) & (p[:, 1] < mouth[1] + 0.022), th - np.abs(p[:, 2] - mid), -1)
        hb.group(0.00042, cols=(0,), taper=0.9)
        hb.fur(f, int(2600 * moustache), lambda r: (math.copysign(1.0, r[0]) * (0.45 + 2.4 * abs(r[0]) / mw), -0.2, -0.75 - 0.5 * abs(r[0]) / mw), length=(0.004, 0.0078), lift=(0.0005, 0.0019))
    if brows > 0 and "Eyebrows" in parts:
        bro = np.array([base.matrix_world.inverted() @ parts["Eyebrows"].matrix_world @ v.co for v in parts["Eyebrows"].data.vertices], np.float32)
        for sgn in (1, -1):
            b = bro[bro[:, 0] * sgn > 0]; xi, xo = np.abs(b[:, 0]).min(), np.abs(b[:, 0]).max(); zc = np.median(b[:, 2]); ymax = b[:, 1].max() + 0.012
            def f(p, sgn=sgn, xi=xi, xo=xo, zc=zc, ymax=ymax):
                sx = (np.abs(p[:, 0]) - xi + 0.004) / (xo - xi + 0.006); zz = p[:, 2] - zc - (brow_arch * np.sin(np.pi * np.clip(sx, 0, 1) ** 0.85) - 0.0022 * np.clip(sx, 0, 1) ** 3 - 0.001)
                return np.where((sx > 0) & (sx < 1) & (p[:, 0] * sgn > 0) & (p[:, 1] < ymax), (0.0027 if brow_fine else 0.0040) * min(1.0, 0.55 + 0.45 * brows) * (1 - 0.7 * np.clip(sx, 0, 1) ** 1.7) - np.abs(zz), -1)
            hb.group(0.0003, cols=(0,), taper=0.9)
            hb.fur(f, int(1100 * brows), lambda r, sgn=sgn, xi=xi, xo=xo: (sgn * 1.0, -0.1, (0.3 - 0.75 * min(1.0, (abs(r[0]) - xi) / (xo - xi + 1e-4))) if brow_fine else (0.9 - 1.5 * min(1.0, (abs(r[0]) - xi) / (xo - xi + 1e-4)))), length=(0.0024, 0.0042) if brow_fine else (0.0032, 0.0058), lift=(0.0003, 0.0008) if brow_fine else (0.0004, 0.0013), steps=3)
    if (brows > 0 or brow_fine) and "Eyebrows" in parts: bpy.data.objects.remove(parts.pop("Eyebrows"))   # the flat brow card is replaced by the hairs
    if beard > 0:
        def f(p):
            az, el = hd.polar(p); jaw = (p[:, 2] < mouth[2] - 0.004) & (p[:, 2] > hd.chin_z - 0.028) & (p[:, 1] < hd.c[1] + 0.02)
            return np.where(jaw | ((p[:, 2] < hd.nose_z + 0.002) & (p[:, 2] > hd.chin_z - 0.02) & (az > 0.75) & (az < 1.35)), 0.01, -1)
        hb.group(0.0022, cols=(2, 3), taper=0.7)
        hb.fur(f, int(2600 * beard), lambda r: (r[0] * 2.0, -0.35, -1.0), length=(0.012, 0.03 * beard + 0.01), lift=(0.001, 0.007))

# ---------------------------------------------------------------- armour and worn materials
def fbm(n, octaves=5, seed=0):
    r = np.random.default_rng(seed); out = np.zeros((n, n), np.float32); amp = 1.0
    for o in range(octaves):
        k = 4 * 2 ** o; g = r.random((k, k)).astype(np.float32); g = np.kron(g, np.ones((n // k, n // k), np.float32)); out += blur(g, max(1, n // k // 2)) * amp; amp *= 0.5
    out -= out.min(); return out / out.max()

def scale_texture(tex_dir, name, n=256, metal=(0.10, 0.062, 0.032)):
    """One leaf scale in 0..1 UV: dark tarnished field, bright worn rim and ridge, pitted. Returns (diffuse, normal, roughness)."""
    y, x = np.mgrid[0:n, 0:n] / (n - 1); u = (x - 0.5) * 2; v = y                         # v=0 top (attached), v=1 tip
    half = np.where(v < 0.55, 1.0 - 0.25 * (v / 0.55) ** 2, 0.75 * np.clip(1 - ((v - 0.55) / 0.45) ** 1.6, 0, 1)); edge = np.clip((half - np.abs(u)) / 0.16, 0, 1)
    ridge = np.clip(1 - np.abs(u) / 0.10, 0, 1) * np.clip(v / 0.2, 0, 1); f = fbm(n, 5, 3); pit = np.clip((fbm(n, 6, 5) - 0.62) * 6, 0, 1)
    wear = np.clip((1 - edge) * 1.2 + ridge * 0.7 + (f - 0.5) * 0.6, 0, 1) * (np.abs(u) < half + 0.05)
    base = np.array(metal, np.float32)[None, None] * (0.55 + 0.5 * f[..., None]); bright = np.array([0.36, 0.235, 0.10], np.float32)[None, None]; green = np.array([0.10, 0.13, 0.09], np.float32)[None, None]
    col = base * (1 - wear[..., None] * 0.6) + bright * wear[..., None] * 0.6; col = col * (1 - pit[..., None] * 0.5) + green * pit[..., None] * 0.5
    col *= (0.35 + 0.65 * np.clip(v / 0.25, 0, 1))[..., None]                              # shadow under the row above
    height = edge * 0.6 + ridge * 0.5 - pit * 0.25 + f * 0.1; rough = np.clip(0.66 - wear * 0.28 + pit * 0.25, 0.25, 0.9)
    return (save_img(name + "_D", l2s(col), os.path.join(tex_dir, name + "_D.png")), save_img(name + "_N", K.height_to_normal(height, 3.0), os.path.join(tex_dir, name + "_N.png"), "Non-Color"),
            save_img(name + "_R", np.dstack([rough] * 3), os.path.join(tex_dir, name + "_R.png"), "Non-Color"))

def pbr(name, d=None, n=None, r=None, color=(0.8, 0.8, 0.8), rough=0.6, metal=0.0, uv_scale=1.0, normal_strength=1.0):
    mat = bpy.data.materials.new(name); mat.use_nodes = True; nt = mat.node_tree; p = nt.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*color, 1); p.inputs["Roughness"].default_value = rough; p.inputs["Metallic"].default_value = metal
    mp = None
    if uv_scale != 1.0:
        tc = nt.nodes.new("ShaderNodeTexCoord"); mp = nt.nodes.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value = (uv_scale, uv_scale, 1); nt.links.new(tc.outputs["UV"], mp.inputs[0])
    def tex(img):
        t = nt.nodes.new("ShaderNodeTexImage"); t.image = img
        if mp: nt.links.new(mp.outputs[0], t.inputs[0])
        return t
    if d: nt.links.new(tex(d).outputs[0], p.inputs["Base Color"])
    if r: nt.links.new(tex(r).outputs[0], p.inputs["Roughness"])
    if n:
        nm = nt.nodes.new("ShaderNodeNormalMap"); nm.inputs["Strength"].default_value = normal_strength; nt.links.new(tex(n).outputs[0], nm.inputs["Color"]); nt.links.new(nm.outputs[0], p.inputs["Normal"])
    mat.use_backface_culling = False; return mat

def worn(tex_dir, name, colour, n=512, contrast=0.5, grain=0.4, seed=1, rough=0.6, metal=0.0, uv_scale=3.0, bump=2.0):
    """Tileable worn surface (leather, wood, cast bronze): mottled colour, grain bump, roughness variation."""
    f = fbm(n, 6, seed); g = np.random.default_rng(seed).random((n, n)).astype(np.float32); fine = blur(g, 1)
    col = np.array(colour, np.float32)[None, None] * (1 - contrast / 2 + contrast * f[..., None]) * (0.9 + 0.2 * fine[..., None]); h = f * 0.5 + fine * grain
    rr = np.clip(rough + (f - 0.5) * 0.35, 0.15, 0.95)
    return pbr(name, save_img(name + "_D", l2s(col), os.path.join(tex_dir, name + "_D.png")), save_img(name + "_N", K.height_to_normal(h, bump), os.path.join(tex_dir, name + "_N.png"), "Non-Color"),
               save_img(name + "_R", np.dstack([rr] * 3), os.path.join(tex_dir, name + "_R.png"), "Non-Color"), metal=metal, uv_scale=uv_scale)

def scale_armour(base, rig, name, field, material, z0, z1, axis_y, row=0.024, pitch=0.030, size=(0.037, 0.052), lift=0.013, tilt=0.20, margin=0.006, shape="leaf", band=None, hem=True):
    """Real leaf scales laid in overlapping rows on the torso where field(co) > margin. Each scale follows its nearest body vertex rigidly."""
    me = base.data; bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm, faces=bm.faces); bm.verts.ensure_lookup_table()
    names = [g.name for g in base.vertex_groups]; vw = [{names[g.group]: g.weight for g in v.groups} for v in me.vertices]
    faces = [f for f in bm.faces if all(K.is_skin(vw[v.index]) for v in f.verts)]; bvh = BVHTree.FromPolygons([v.co[:] for v in bm.verts], [[v.index for v in f.verts] for f in faces])
    # rays are cast at the trunk only: a hanging arm in the way left bare patches at the sides of the chest
    # the trunk is what the spine, pelvis, neck and collar bones carry (fingers are not trunk: a scale once landed on a hand). The fold of the armpit is
    # shared with the upper arm, so the limit is generous: at one half the coat stopped short of the armpit and left bare cloth down the flank
    core = lambda i: sum(wt for g, wt in vw[i].items() if g.startswith(("spine", "pelvis", "neck", "clavicle", "breast", "root", "thigh")))
    trunk = [f for f in faces if all(core(v.index) > 0.3 for v in f.verts)]; cast = BVHTree.FromPolygons([v.co[:] for v in bm.verts], [[v.index for v in f.verts] for f in trunk])
    w, h = size; outline = [(-0.5, 0.0), (-0.5, 0.62), (-0.36, 0.90), (0, 1.0), (0.36, 0.90), (0.5, 0.62), (0.5, 0.0)]; vs, fs, uvs, grp = [], [], [], {}
    if shape == "round": outline = [(-0.5, 0.0), (-0.5, 0.52), (-0.43, 0.78), (-0.24, 0.95), (0, 1.0), (0.24, 0.95), (0.43, 0.78), (0.5, 0.52), (0.5, 0.0)]
    no = len(outline); bandf = []
    nrows = int((z1 - z0) / row); count = 0
    for ri in range(nrows + 1):
        z = z1 - ri * row; ring = []
        for k in range(72):                                                   # measure the torso outline at this height
            a = k / 72 * 2 * math.pi; d = Vector((math.sin(a), -math.cos(a), 0)); hit = cast.ray_cast(Vector((d.x * 0.6, axis_y + d.y * 0.6, z)), -d, 0.62)
            if hit[0] is not None: ring.append((a, hit[0], hit[1], hit[2]))
        if len(ring) < 8: continue
        per = sum((ring[i][1] - ring[i - 1][1]).length for i in range(len(ring))); n = max(8, int(per / pitch)); off = 0.5 if ri % 2 else 0.0
        for k in range(n):
            a = (k + off) / n * 2 * math.pi; d = Vector((math.sin(a), -math.cos(a), 0)); loc, nrm, fi, _ = cast.ray_cast(Vector((d.x * 0.6, axis_y + d.y * 0.6, z)), -d, 0.62)
            if loc is None or field(loc) < margin or nrm.z > 0.8: continue
            # the scale's frame comes from the surface itself, measured a little to each side and above and below: every scale then lies flat on the body
            # and turns with its neighbours, where the raw facet normal sent each its own way
            def at(da, dz):
                dd = Vector((math.sin(a + da), -math.cos(a + da), 0)); return cast.ray_cast(Vector((dd.x * 0.6, axis_y + dd.y * 0.6, z + dz)), -dd, 0.62)[0]
            pl, pr, pu, pd = at(-0.10, 0), at(0.10, 0), at(0, 0.022), at(0, -0.022); raw = nrm.copy()
            # no lone scales out on the cloth: one stays only if the coat carries on to at least one side of it, and not up on the slope of the shoulder
            if sum(1 for q in (pl, pr) if q is not None and field(q) >= margin * 2.5) < 2 and (nrm.z > 0.35 or sum(1 for q in (pl, pr) if q is not None and field(q) >= margin) < 1): continue
            if None in (pl, pr, pu, pd) or max((q - loc).length for q in (pl, pr, pu, pd)) > 0.09:
                nrm = (nrm + d * 0.9).normalized(); down = Vector((0, 0, -1)) - nrm * nrm.dot(Vector((0, 0, -1))); down.normalize(); across = nrm.cross(down)
            else:
                across = (pr - pl).normalized(); down = (pd - pu); down -= across * down.dot(across); down.normalize(); nrm = down.cross(across).normalized()
                if nrm.dot(d) < 0: nrm = -nrm; across = -across
            top = loc + nrm * lift; dn = (down * h + nrm * 0.006).normalized()
            nn = across.cross(dn); b0 = len(vs); jit = 1 + (rng.random() - 0.5) * 0.08
            for (ox, oz) in outline: vs.append(tuple(top + across * ox * w * jit + dn * oz * h * jit)); uvs.append((ox + 0.5, 1 - oz))
            sg = 1 if nn.dot(nrm) > 0 else -1
            if shape == "round":                                              # a shallow dome: one raised middle, shaded smooth
                vs.append(tuple(top + dn * 0.50 * h + nn * sg * 0.0030)); uvs.append((0.5, 0.5)); fs += [(b0 + i, b0 + (i + 1) % no, b0 + no) for i in range(no)]
            else:
                vs.append(tuple(top + dn * 0.12 * h + nn * sg * 0.0015)); uvs.append((0.5, 0.88)); vs.append(tuple(top + dn * 0.70 * h + nn * sg * 0.0028)); uvs.append((0.5, 0.30))   # ridge
                fs += [(b0, b0 + 1, b0 + 7), (b0 + 1, b0 + 2, b0 + 8), (b0 + 1, b0 + 8, b0 + 7), (b0 + 2, b0 + 3, b0 + 8), (b0 + 3, b0 + 4, b0 + 8), (b0 + 4, b0 + 5, b0 + 8), (b0 + 5, b0 + 7, b0 + 8), (b0 + 5, b0 + 6, b0 + 7), (b0 + 6, b0, b0 + 7)]
            near = min(faces[0].verts if fi is None else [v for f in [bm.faces[0]] for v in f.verts], key=lambda v: 0) if False else None
            fv = bvh.find_nearest(loc); face = faces[fv[2]]; nv = min(face.verts, key=lambda v: (v.co - loc).length)
            # a corselet is carried by the trunk: a scale that took a share of the upper arm from the fold of the armpit was drawn in under the cloth
            # when the arm came down, and left the flank bare
            ws = {g: wt for g, wt in vw[nv.index].items() if g in rig.data.bones and not g.startswith(("upperarm", "lowerarm", "hand"))}
            tot = sum(ws.values()); ws = {g: wt / tot for g, wt in ws.items()} if tot > 0.05 else {"spine_03": 1.0}
            for g, wt in ws.items(): grp.setdefault(g, []).append((range(b0, len(vs)), wt))
            count += 1
    if band is not None:
        # the top row is finished under a rolled band that runs level round the chest, so the coat ends in an edge and not in a stair of loose scales
        # and the tips of the bottom row are bound the same way, so the hem is one level edge with no plate missing from it
        prof = [(-0.010, 0.002), (-0.008, 0.0075), (-0.003, 0.0095), (0.003, 0.0095), (0.008, 0.0075), (0.010, 0.002)]
        for zb in (z1 + row * 0.25, z1 - nrows * row - h * 0.82)[:2 if hem else 1]:   # hem=False where a sash covers the bottom row: the hem band poked through it in flecks
            rings = []; hits = []
            for k in range(96):
                a = k / 96 * 2 * math.pi; d = Vector((math.sin(a), -math.cos(a), 0)); o_ = Vector((d.x * 0.6, axis_y + d.y * 0.6, zb)); loc, nrm, fi, _ = cast.ray_cast(o_, -d, 0.62)
                if loc is None and abs(d.x) < 0.4: loc = bvh.ray_cast(o_, -d, 0.62)[0]   # where the coat's own surface has a seam (down the spine) the band still runs on over the body
                hits.append(None if loc is None else (o_ - loc).length)
            # the band keeps to the outermost surface near it: where one ray met the coat and the next the body beneath, it stepped in and showed as a break
            near_ = [None if hits[k] is None else min(hits[j % 96] for j in range(k - 2, k + 3) if hits[j % 96] is not None) for k in range(96)]
            for k in range(96):
                a = k / 96 * 2 * math.pi; d = Vector((math.sin(a), -math.cos(a), 0)); o_ = Vector((d.x * 0.6, axis_y + d.y * 0.6, zb))
                if near_[k] is None: rings.append(None); continue
                loc = o_ - d * (0.25 * near_[(k - 1) % 96] + 0.5 * near_[k] + 0.25 * near_[(k + 1) % 96] if near_[(k - 1) % 96] is not None and near_[(k + 1) % 96] is not None else near_[k])
                b0 = len(vs); nv = min(faces[bvh.find_nearest(loc)[2]].verts, key=lambda v: (v.co - loc).length)
                for dz, out in prof: vs.append(tuple(loc + d * (lift + out) + Vector((0, 0, dz)))); uvs.append((k / 96 * 6, 0.5 + dz * 20))
                ws = {g: wt for g, wt in vw[nv.index].items() if g in rig.data.bones and not g.startswith(("upperarm", "lowerarm", "hand"))}
                tot = sum(ws.values()); ws = {g: wt / tot for g, wt in ws.items()} if tot > 0.05 else {"spine_03": 1.0}
                for g, wt in ws.items(): grp.setdefault(g, []).append((range(b0, b0 + len(prof)), wt))
                rings.append(b0)
            for k in range(96):
                r0, r1 = rings[k], rings[(k + 1) % 96]
                if r0 is None or r1 is None: continue
                for i in range(len(prof) - 1): bandf.append(len(fs)); fs.append((r0 + i, r1 + i, r1 + i + 1, r0 + i + 1))
    bm.free(); m2 = bpy.data.meshes.new(name); m2.from_pydata(vs, [], fs); uvl = m2.uv_layers.new(name="UVMap")
    for l in m2.loops: uvl.data[l.index].uv = uvs[l.vertex_index]
    m2.materials.append(material); ob = bpy.data.objects.new(name, m2); bpy.context.scene.collection.objects.link(ob); ob.parent = rig
    for g, items in grp.items():
        vg = ob.vertex_groups.new(name=g)
        for rg, wt in items: vg.add(list(rg), wt, "REPLACE")
    ob.modifiers.new("Armature", "ARMATURE").object = rig
    for p in m2.polygons: p.use_smooth = shape == "round"
    if band is not None:
        m2.materials.append(band)
        for i in bandf: m2.polygons[i].material_index = 1; m2.polygons[i].use_smooth = True
    print("SCALES", name, count); return ob

def skull_band(hb, rig, name, material, elev=0.52, width=0.0055, lift=0.011, dip=0.10, plate=True, crest="leaf", gem=None):
    """A worked circlet that follows the skull (lower at the forehead, rising toward the back): a band with rolled rims and a beaded centre line,
    and at the brow a raised leaf (`crest="leaf"`) or a three-leaf mukut crest (`crest="mukut"`) set with a stone."""
    hd = hb.hd; vs, fs, gf = [], [], []; n = 128; t = 0.0028
    def frame(a, extra=0.0):
        e = elev + dip * (1 - math.cos(a)) / 2 - dip / 2; d = np.array([math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)], np.float32)
        p, nrm = hb.on_skull(hd.c + d * np.array([hd.rx, hd.ry, hd.rz]) * 1.3, lift + extra); up = np.array([0, 0, 1.0], np.float32) - nrm * nrm[2]; up /= max(np.linalg.norm(up), 1e-6)
        return np.array(p, np.float32), np.array(nrm, np.float32), up
    prof = [(-1, -0.3), (-1, 1), (-0.74, 1), (-0.62, 0.42), (-0.3, 0.7), (0, 0.8), (0.3, 0.7), (0.62, 0.42), (0.74, 1), (1, 1), (1, -0.3)]; m = len(prof)
    for i in range(n + 1):
        p, nrm, up = frame(i / n * 2 * math.pi)
        for (v, o) in prof: vs.append(tuple(p + up * width * v + nrm * t * o))
        if i:
            for k in range(m): a, b = (i - 1) * m + k, (i - 1) * m + (k + 1) % m; fs.append((a, b, b + m, a + m))
    def ball(c, r, sq=(1, 1, 1), ax=None, into=None, lat=5, lon=8):
        b = len(vs); X, Y, Z = ax if ax else (np.array([1, 0, 0.]), np.array([0, 1, 0.]), np.array([0, 0, 1.])); into = fs if into is None else into
        for la in range(lat + 1):
            th = math.pi * la / lat
            for lo in range(lon): ph = 2 * math.pi * lo / lon; vs.append(tuple(c + r * (X * math.sin(th) * math.cos(ph) * sq[0] + Y * math.sin(th) * math.sin(ph) * sq[1] + Z * math.cos(th) * sq[2])))
        for la in range(lat):
            for lo in range(lon): a0 = b + la * lon + lo; a1 = b + la * lon + (lo + 1) % lon; into.append((a0, a1, a1 + lon, a0 + lon))
    for i in range(0, n, 3):
        a = i / n * 2 * math.pi
        if plate and min(a, 2 * math.pi - a) < 0.12: continue
        p, nrm, up = frame(a); ball(p + nrm * t * 0.95, width * 0.36)
    def leaf(a, H, W, lean=0.0, splay=0.0, stone=0.0):
        p, nrm, up = frame(a, 0.0015); right = np.cross(up, nrm); right /= np.linalg.norm(right); upv = up + nrm * lean + right * splay; upv /= np.linalg.norm(upv); p = p - up * width * 1.25
        S, U = 14, 8; b = len(vs)
        for side in (1, -1):
            for si in range(S + 1):
                sv = si / S; hw = W * (math.sin(math.pi * min(1, sv * 1.25) ** 0.8) * 0.55 + 0.45 * 4 * sv * (1 - sv)) * (1 - sv ** 3) ** 0.5 if sv < 1 else 0.0
                for ui in range(U + 1):
                    u = ui / U * 2 - 1; rib = 0.0016 * math.exp(-(u * 3.2) ** 2) + 0.0009 * math.exp(-((abs(u) - 0.86) * 9) ** 2)
                    dome = 0.004 * (1 - u * u) * math.sin(math.pi * sv) ** 0.6 + rib
                    vs.append(tuple(p + right * u * hw + upv * sv * H + nrm * (dome if side > 0 else -0.0012)))
            o = b if side > 0 else b + (S + 1) * (U + 1)
            for si in range(S):
                for ui in range(U):
                    q = (o + si * (U + 1) + ui, o + si * (U + 1) + ui + 1, o + (si + 1) * (U + 1) + ui + 1, o + (si + 1) * (U + 1) + ui); fs.append(q if side > 0 else q[::-1])
        if stone: ball(p + upv * H * 0.36 + nrm * 0.005, stone, sq=(0.8, 0.55, 1.25), ax=(right, nrm, upv), into=gf if gem else fs, lat=6, lon=10); ball(p + upv * H * 0.36 + nrm * 0.0042, stone * 1.28, sq=(0.86, 0.3, 1.26), ax=(right, nrm, upv), lat=5, lon=10)
        return p, nrm, upv, right
    if plate:
        if crest == "mukut":
            leaf(0.0, 0.074, 0.021, lean=-0.10, stone=0.0062); leaf(0.30, 0.046, 0.014, lean=-0.06, splay=0.22, stone=0.0034); leaf(-0.30, 0.046, 0.014, lean=-0.06, splay=-0.22, stone=0.0034)
            leaf(0.56, 0.030, 0.010, lean=-0.04, splay=0.3); leaf(-0.56, 0.030, 0.010, lean=-0.04, splay=-0.3)
        else:
            leaf(0.0, 0.040, 0.0135, lean=-0.06, stone=0.0042); leaf(0.26, 0.022, 0.008, lean=-0.03, splay=0.25); leaf(-0.26, 0.022, 0.008, lean=-0.03, splay=-0.25)
    me = bpy.data.meshes.new(name); me.from_pydata(vs, [], fs + gf); me.materials.append(material)
    if gem and gf:
        me.materials.append(gem)
        for pl in me.polygons[len(fs):]: pl.material_index = 1
    for pl in me.polygons: pl.use_smooth = True
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob); ob.parent = rig
    ob.vertex_groups.new(name="head").add(list(range(len(vs))), 1.0, "REPLACE"); ob.modifiers.new("Armature", "ARMATURE").object = rig; return ob

def ensure_uvs(scale=6.0):
    """Garment shells have no UVs; give every such mesh a cylindrical layout so tiling textures and normal maps work."""
    for ob in bpy.data.objects:
        if ob.type != "MESH" or ob.data.uv_layers: continue
        me = ob.data; uvl = me.uv_layers.new(name="UVMap")
        for l in me.loops:
            c = me.vertices[l.vertex_index].co; uvl.data[l.index].uv = (math.atan2(c.x, -c.y) / (2 * math.pi) * scale * 0.9, c.z * scale)

def engraved(tex_dir, name, bands, colour=(0.80, 0.53, 0.15), n=1024, depth=5.0, seed=3, uv_scale=1.0, metal=1.0, rough=0.30):
    """Chased metal: a height field of bands laid along V and repeated around U, baked to colour (dark in the cuts), normal and roughness.
    bands: (v0, v1, kind, repeats, aspect) with kind in petal | medallion | flute | scale | vine | plate; aspect = cell width / cell height."""
    V, U = np.mgrid[0:n, 0:n].astype(np.float32) / n; h = np.full((n, n), 0.35, np.float32)
    def groove(d, w): return np.clip(1 - np.abs(d) / w, 0, 1)
    for v0, v1, kind, rep, asp in bands:
        m = (V >= v0) & (V < v1); y = (V - v0) / max(1e-6, v1 - v0); x = (U * rep) % 1.0 - 0.5; b = np.full((n, n), 0.35, np.float32)
        if kind == "petal":        # upright lotus petals, a second row behind
            for off, top, lvl in ((0.5, 1.0, 0.55), (0.0, 0.88, 1.0)):
                xx = ((U * rep + off) % 1.0) - 0.5; w = 0.47 * np.clip(1 - (y / top) ** 2.2, 0, 1) ** 0.55; ins = np.abs(xx) < w; t = np.abs(xx) / np.maximum(w, 1e-4)
                p = lvl * (0.45 + 0.55 * np.sqrt(np.clip(1 - t * t, 0, 1))) - 0.30 * groove(t - 0.72, 0.10) - 0.35 * groove(xx, 0.03) * (y < top * 0.8)
                b = np.where(ins, np.maximum(b, p), b)
        elif kind == "medallion":  # a ringed seat for each stone, with paired leaves between
            r = np.hypot(x * asp, y - 0.5); b = 0.35 + 0.5 * groove(r - 0.40, 0.07) + 0.3 * groove(r - 0.54, 0.035)
            xl = (np.abs(x) - 0.5) * asp
            for s in (1, -1):
                d = np.hypot(xl * 1.9, (y - 0.5 - s * 0.2) * 1.0); b = np.maximum(b, np.where(np.abs(x) * asp > 0.62, 0.95 * np.clip(1 - d / 0.2, 0, 1) ** 0.5 - 0.3 * groove(xl, 0.03), 0))
            b += 0.25 * (np.sin(r * 60) > 0.2) * (r > 0.6) * (r < 0.75) * 0
        elif kind == "flute":
            b = 0.25 + 0.75 * np.abs(np.sin(np.pi * U * rep)) ** 0.5
        elif kind == "scale":      # overlapping feather scallops
            rows = max(2, int(round(1.0 / max(asp, 1e-3)))) if asp < 1 else 2
            for k in range(rows + 1):
                yy = y * rows - k; xx = ((U * rep + 0.5 * (k % 2)) % 1.0) - 0.5; r = np.hypot(xx * 1.05, (yy + 0.15) * 0.62)
                ins = (r < 0.5) & (yy > -0.9); b = np.where(ins, np.maximum(b * 0 + 0.3, 0.45 + 0.55 * (1 - r / 0.5) ** 0.35 - 0.4 * groove(xx, 0.035) * (yy < 0.3) - 0.3 * groove(r - 0.36, 0.05)), b)
        elif kind == "vine":
            c = 0.5 + 0.26 * np.sin(2 * np.pi * U * rep); b = 0.35 + 0.6 * groove(y - c, 0.10)
            for s in (0.25, 0.75):
                xx = ((U * rep - s) % 1.0) - 0.5; yc = 0.5 + (0.26 if s == 0.25 else -0.26) * 0.2; r = np.hypot(xx * asp, (y - yc)); b = np.maximum(b, 0.35 + 0.6 * groove(r - 0.2, 0.06) + 0.55 * (r < 0.07))
        elif kind == "plate":      # a leaf-shaped plaque: nested outlines, midrib and veins
            xx = U - 0.5; w = 0.5 * (np.clip(np.sin(np.pi * np.minimum(1, V * 1.3)), 0, 1) ** 0.7 * 0.6 + 0.4) * np.clip(1 - V ** 2.2, 0, 1) ** 0.6; t = np.abs(xx) / np.maximum(w, 1e-4)
            b = 0.45 + 0.35 * np.sqrt(np.clip(1 - t * t, 0, 1)) + 0.45 * groove(t - 0.86, 0.08) - 0.35 * groove(t - 0.66, 0.05) + 0.4 * groove(xx, 0.035)
            b += 0.3 * groove(((V * 9 - np.abs(xx) * 9) % 1.0) - 0.5, 0.16) * (t < 0.6) * (np.abs(xx) > 0.03)
        b = np.maximum(b, 0.95 * groove(y - 0.045, 0.045)); b = np.maximum(b, 0.95 * groove(y - 0.955, 0.045)); h = np.where(m, b, h)
    h = blur(np.clip(h, 0, 1.2), 1); g = np.random.default_rng(seed).random((n, n)).astype(np.float32); h2 = h + (blur(g, 1) - 0.5) * 0.05
    cav = np.clip((h - blur(h, max(2, n // 90))) * 2.2, -1, 1); col = np.array(colour, np.float32)[None, None] * np.clip(0.80 + 0.55 * cav + 0.12 * (fbm(n, 4, seed)[..., None] - 0.5), 0.22, 1.25)[..., None] if False else \
        np.array(colour, np.float32)[None, None] * np.clip(0.80 + 0.55 * cav[..., None] + 0.12 * (fbm(n, 4, seed)[..., None] - 0.5), 0.22, 1.25)
    rr = np.clip(rough - 0.35 * cav, 0.16, 0.8)
    return pbr(name, save_img(name + "_D", l2s(col), os.path.join(tex_dir, name + "_D.png")), save_img(name + "_N", K.height_to_normal(h2, depth), os.path.join(tex_dir, name + "_N.png"), "Non-Color"),
               save_img(name + "_R", np.dstack([rr] * 3), os.path.join(tex_dir, name + "_R.png"), "Non-Color"), metal=metal, uv_scale=uv_scale)


def piping(ob, rig, name, material, keep=lambda co: True, r=0.0045):
    """A rolled binding along the open edges of a garment (those whose two ends pass keep), so a neck or armhole ends in a finished hem and not a raw cut."""
    bm = bmesh.new(); bm.from_mesh(ob.data); bm.normal_update(); bm.verts.ensure_lookup_table(); tb = bmesh.new(); rings = {}; src = []
    edge = [e for e in bm.edges if e.is_boundary and all(keep(v.co) for v in e.verts)]
    # the cut line zigzags from face to face: ease each edge vertex toward its neighbours first so the roll runs in a smooth line
    pos = {v.index: v.co.copy() for e in edge for v in e.verts}
    for _ in range(3):
        acc = {i: [Vector(), 0] for i in pos}
        for e in edge:
            a, b = e.verts[0].index, e.verts[1].index; acc[a][0] += pos[b]; acc[a][1] += 1; acc[b][0] += pos[a]; acc[b][1] += 1
        pos = {i: (pos[i] * 0.5 + acc[i][0] / acc[i][1] * 0.5 if acc[i][1] == 2 else pos[i]) for i in pos}
    for e in edge:
        for v in e.verts:
            if v.index in rings: continue
            be = [e2 for e2 in v.link_edges if e2 in edge] or [e]; tg = sum(((pos[e2.other_vert(v).index] - pos[v.index]).normalized() * (1 if n_ == 0 else -1) for n_, e2 in enumerate(be[:2])), Vector())
            if tg.length < 0.5: tg = pos[be[0].other_vert(v).index] - pos[v.index]
            tg.normalize(); nv = v.normal - tg * v.normal.dot(tg); nv.normalize(); bn = tg.cross(nv); c = pos[v.index] + nv * 0.002
            rings[v.index] = (tg, [tb.verts.new(c + (nv * math.cos(a_) * r * 0.9 + bn * math.sin(a_) * r * 1.2)) for a_ in (q * math.pi / 3 for q in range(6))]); src += [v.index] * 6
    for e in edge:
        (ta, ra), (tb_, rb) = rings[e.verts[0].index], rings[e.verts[1].index]; d = pos[e.verts[1].index] - pos[e.verts[0].index]
        if ta.dot(d) < 0: ra = [ra[0]] + ra[:0:-1]
        if tb_.dot(d) < 0: rb = [rb[0]] + rb[:0:-1]
        for q in range(6):
            try: tb.faces.new((ra[q], ra[(q + 1) % 6], rb[(q + 1) % 6], rb[q]))
            except ValueError: pass
    bmesh.ops.recalc_face_normals(tb, faces=tb.faces); tm = bpy.data.meshes.new(name); tb.to_mesh(tm); tb.free(); bm.free()
    tr = bpy.data.objects.new(name, tm); bpy.context.scene.collection.objects.link(tr)
    for dst, sv in enumerate(src):
        for g in ob.data.vertices[sv].groups: nm_ = ob.vertex_groups[g.group].name; (tr.vertex_groups.get(nm_) or tr.vertex_groups.new(name=nm_)).add([dst], g.weight, "REPLACE")
    import kuru_human as K_; K_.finish_garment(tr, rig, material); return tr


def pleat_fall(rig, name, material, top, w0, w1, length, folds=7, depth=0.016, rows=18, weights=lambda t: {"pelvis": 1.0}, sway=0.012):
    """The gathered front pleats of a dhoti: an accordion of cloth, tight where it is tucked at the waist, opening into a fan toward the hem."""
    import kuru_human as K_
    cols = folds * 4; vs = []; fs = []; uv = []
    for j in range(rows + 1):
        t = j / rows; w = w0 + (w1 - w0) * t ** 0.8; dp = depth * (0.35 + 0.65 * min(1.0, t * 2.5))
        for i in range(cols + 1):
            u = i / cols; ph = u * folds * 2 * math.pi
            # knife pleats: each fold rises slowly and drops back sharply, and the fan bellies forward a little in the middle
            saw = (ph / (2 * math.pi)) % 1.0; zig = (saw / 0.8 if saw < 0.8 else (1 - saw) / 0.2)
            x = (u - 0.5) * w + sway * t * t * math.sin(u * 3.1 + t * 2.0)
            y = -dp * zig - 0.030 * min(1.0, t * 4) - 0.040 * t - 0.004 * math.sin(t * 7 + u * 5) * t   # it leaves the waist and then hangs plumb, just clear of the cloth behind
            z = -t * length + 0.006 * t * math.cos(u * 2 * math.pi * folds)   # the hem steps with the folds
            vs.append((top.x + x, top.y + y, top.z + z)); uv.append((u * 3.0, 1 - t))
    for j in range(rows):
        for i in range(cols):
            a = j * (cols + 1) + i; fs.append((a, a + 1, a + cols + 2, a + cols + 1))
    me = bpy.data.meshes.new(name); me.from_pydata(vs, [], fs); me.update(); ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
    for i in range(len(vs)):
        ws = weights((i // (cols + 1)) / rows); tot = sum(ws.values()) or 1.0
        for g, wt in ws.items():
            if wt > 0: (ob.vertex_groups.get(g) or ob.vertex_groups.new(name=g)).add([i], wt / tot, "REPLACE")
    K_.finish_garment(ob, rig, material, uv=None); layer = me.uv_layers["UVMap"]
    for l in me.loops: layer.data[l.index].uv = uv[l.vertex_index]
    return ob

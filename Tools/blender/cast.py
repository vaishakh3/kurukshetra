"""Supporting cast templates. Run: blender -b --python Tools/blender/cast.py -- <out_dir>
Three light templates (man, elder, youth) whose cloth/armour materials are tinted at runtime to make the named cast and the ranks.
Material names the runtime may tint: Cast_Lower, Cast_Upper, Cast_Wrap, Cast_Metal."""
import bpy, bmesh, sys, os, math
from mathutils import Vector, Matrix
sys.path.insert(0, os.path.dirname(__file__))
import kuru_human as K, hero_lib as H, faces
import glob
import numpy as np
import numpy as np

out = os.path.abspath(sys.argv[sys.argv.index("--") + 1])
tex = os.path.join(out, "textures2"); os.makedirs(tex, exist_ok=True)
web = os.path.join(out, "..", "..", "Web", "public", "assets")

def seat_key(base, B, ob):
    """A 'Seated' shape key: the cloth drawn in onto the thighs, mostly over the front, which the browser turns on in the sit pose.
    Lofted as a ring round both legs, it otherwise stands a hand's breadth off the thighs and, seated, balloons up into a cushion."""
    me = base.data; gn = {g.index: g.name for g in base.vertex_groups}; axes, prof = {}, {}
    for sd in "lr":
        t, _ = K.along(B["thigh_" + sd]); h = B["thigh_" + sd].head_local.copy(); d = (B["thigh_" + sd].tail_local - h); axes[sd] = (t, h, d)
    def radial(sd, co):
        t, h, d = axes[sd]; tt = t(co); v = (co - h) - d * tt; return tt, v
    for v in me.vertices:
        ws = {gn[e.group]: e.weight for e in v.groups}
        if not K.is_skin(ws): continue
        for sd in "lr":
            if ws.get("thigh_" + sd, 0) + ws.get("calf_" + sd, 0) < 0.4: continue
            tt, r = radial(sd, v.co); key = (sd, int(tt * 20), int((math.atan2(r.x, -r.y) + math.pi) / (2 * math.pi) * 16) % 16)
            prof[key] = max(prof.get(key, 0.0), r.length)
    def body(sd, tt, ang):
        a = int((ang + math.pi) / (2 * math.pi) * 16) % 16
        for dt in (0, -1, 1, -2, 2):
            b = int(tt * 20) + dt
            if (sd, b, a) in prof: return prof[(sd, b, a)]
        return 0.07
    gn2 = {g.index: g.name for g in ob.vertex_groups}
    ob.shape_key_add(name="Basis", from_mix=False); sk = ob.shape_key_add(name="Seated", from_mix=False)
    # The key is worked out where the cloth ends up, not where it starts: each vertex is carried through the sit pose (thighs 84 degrees forward,
    # shins hanging), laid onto the lap there, and brought back through the inverse of its own skinning, so the browser's pose lands it in place.
    I3 = Matrix.Identity(3); knee = {sd: B["calf_" + sd].head_local.copy() for sd in "lr"}; hip = {sd: axes[sd][1] for sd in "lr"}
    hy, hz = hip["l"].y, hip["l"].z; hx = abs(hip["l"].x); SQ = 0.15; MG = 0.018
    for v in ob.data.vertices:
        p = v.co.copy(); ws = {gn2[e.group]: e.weight for e in v.groups}
        M = I3 * 0.0; tr = Vector(); tot = 0.0
        for g, w_ in ws.items():
            if g.startswith("thigh_"): h_ = hip[g[-1]]; M = M + _RS * w_; tr += (h_ - _RS @ h_) * w_
            elif g.startswith(("calf_", "foot_", "ball_")): h_ = hip[g[-1]]; k_ = knee[g[-1]]; M = M + I3 * w_; tr += (h_ + _RS @ (k_ - h_) - k_) * w_
            else: M = M + I3 * w_
            tot += w_
        if tot < 1e-4: sk.data[v.index].co = p; continue
        M = M * (1 / tot); tr = tr / tot; q = M @ p + tr
        tw = (ws.get("thigh_l", 0) + ws.get("thigh_r", 0)) / tot
        if tw > 0.02:
            # on the lap: in the thigh's own frame the cloth is drawn in to the leg, and between the legs it spans flat from thigh to thigh
            sd = "l" if (p.x > 0) == (hip["l"].x > 0) else "r"; h_ = hip[sd]; pl = _RS.inverted() @ (q - h_) + h_
            tt, r = radial(sd, pl); L = r.length
            if 0 <= tt and L > 1e-6:
                if abs(pl.x) < hx:
                    yf = axes[sd][1].y + axes[sd][2].y * tt; lo = yf - body(sd, tt, 0.0) - MG; hi = yf + body(sd, tt, math.pi) + MG
                    if pl.y < lo: pl.y = lo + (pl.y - lo) * SQ
                    if pl.y > hi: pl.y = hi + (pl.y - hi) * SQ
                else:
                    tgt = body(sd, tt, math.atan2(r.x, -r.y)) + MG
                    if L > tgt: pl = pl + r * ((tgt + (L - tgt) * SQ) / L - 1)
                ql = h_ + _RS @ (pl - h_); q = q.lerp(ql, min(1.0, tw * 2.5) * max(0.0, min(1.0, (1.05 - tt) / 0.15)))
        # behind, from the waist down over the seat, the cloth stays where it hung: carried by the thighs it slid down as they folded and bared the body under the waistband
        s = (lambda u: u * u * (3 - 2 * u))(max(0.0, min(1.0, (p.y - hy + 0.04) / 0.10))) * max(0.0, min(1.0, (p.z - (hz - 0.10)) / 0.06))
        q = q.lerp(p + Vector((0, 0.010, 0)), s)
        # what would hang behind below the seat is sat upon: folded forward under the hips, not left as a curtain through the bench
        seat = hz - 0.085; bk = (lambda u: u * u * (3 - 2 * u))(max(0.0, min(1.0, (q.y - hy + 0.03) / 0.07)))
        if q.z < seat:
            # and under the thighs it lies flat on the seat; only past the knee does it hang
            ky = hy + (_RS @ (knee["l"] - hip["l"])).y; un = (lambda u: u * u * (3 - 2 * u))(max(0.0, min(1.0, (q.y - ky - 0.03) / 0.08)))
            d_ = seat - q.z; q = q.lerp(Vector((q.x, q.y - d_ * 0.55 * bk, seat + 0.003 + d_ * 0.03)), max(bk, un))
        sk.data[v.index].co = M.inverted() @ (q - tr) if abs(M.determinant()) > 0.05 else p
_RS = Matrix.Rotation(math.radians(-84), 3, "X")

def make(name, macro, targets, skin, tint, hair, hair_tint, armour, long_lower, sheet_yaw=0):
    if "--only" in sys.argv and name not in sys.argv[sys.argv.index("--only") + 1].split(","): return
    bpy.ops.wm.read_factory_settings(use_empty=True)
    F = faces.CAST[name]; targets = {**targets, **F["targets"]}
    base, rig, parts = K.build_human(name, macro=macro, targets=targets, skin=skin, tint=tint, tex_dir=tex, hair=hair, hair_tint=hair_tint,
                                     face_keys=False, max_tex=512)
    # second-generation skin and hair (same pipeline as the heroes, at 1024)
    hd = H.Head(base, rig); src = glob.glob(os.path.join(K.USER, "skins", skin, "*.png"))[0]; bright = hair_tint[0] > 0.3
    H.eye_grade(parts["Eyes"], tex, name)
    d_, n_, r_ = H.grade_skin(base, hd, src, tex, name, target=tuple(v * 1.12 for v in tint), scalp_args=F.get("scalp", dict(front=0.86, side=0.34) if armour is True else {}), stubble=F.get("stubble", 0.0 if macro["gender"] < 0.5 else (0.45 if bright else 0.55)), hair_col=hair_tint, size=1024, lip_tint=F.get("lip_tint", (1.25, 0.80, 0.72)),
                               paint=H.face_marks(base, hd, parts, H.load_rgb(src).shape[0], **{"hair_col": hair_tint, **F["marks"]}))
    H.skin_material(base, d_, n_, r_)
    if hair.startswith("braid"):   # centre-parted, combed down over the ears to a low knot at the nape, with a long tail down the back
        bpy.data.objects.remove(parts["Hair"]); rr = H.rng.random
        hm = H.hair_material(name + "_Hair", H.hair_texture(os.path.join(tex, name + "_Hair.png"), name + "_Hair", n=256, col=hair_tint))
        hbd = H.HairBuilder(base, hd); nape = hd.c + np.array([0, hd.ry * 1.0, hd.rz * 0.12], np.float32)
        sc_ = lambda p: hd.scalp(p, **F.get("scalp", {}))
        hbd.group(0.008, cols=(0, 1), taper=0.25, root=0.12)
        for root, nrm in hbd.roots(3000, sc_): hbd.swept(root, nrm, nape, wave=0.002)
        hbd.group(0.0035, cols=(0, 1, 2), taper=0.5, root=0.1)                         # fine hairs along the hairline, so the edge is hair and not the stepped ends of broad cards
        for root, nrm in hbd.roots(1800, lambda p: (sc_(p) > 0) & (sc_(p) < 0.03)): hbd.swept(root, nrm, nape, wave=0.0015)
        hbd.coil(nape + np.array([0, 0.02, -0.005], np.float32), 0.034, 320, squash=(1.15, 0.8, 1.0))
        hbd.group(0.005, cols=(0, 1, 2), taper=0.7)
        for root, nrm in hbd.roots(420, lambda p: (hd.scalp(p) > 0) * (p[:, 1] > hd.c[1] + hd.ry * 0.55) * (p[:, 2] < hd.c[2] - hd.rz * 0.1)): hbd.falling(root, nrm, 0.30 * (0.8 + rr() * 0.3), curl=0.004, out=0.002, back=0.006)
        H.facial_hair(hbd, base, hd, parts, moustache=F["marks"].get("moustache", 0.0), brows={"Boy": 0.4, "Youth": 0.5}.get(name, 1.0))
        hbd.cards(name + "_HairCards", hm, rig=rig)
    else:
        sleek = hair.startswith("long"); rr = H.rng.random
        if sleek: parts["Hair"].name = name + "_LongHair"
        if sleek and armour is True:   # under a helm only the fall behind the neck shows, below the neck guard
            hz_ = rig.data.bones["head"].head_local.z; mw_ = parts["Hair"].matrix_world; bm_ = bmesh.new(); bm_.from_mesh(parts["Hair"].data)
            bmesh.ops.delete(bm_, geom=[v for v in bm_.verts if (mw_ @ v.co).z > hz_ + 0.04 or (mw_ @ v.co).y < 0.0], context="VERTS")
            for v in bm_.verts: v.co.x *= 0.76        # drawn in behind the neck guard, not spread wider than the helm
            bm_.to_mesh(parts["Hair"].data); bm_.free()
        elif not sleek: bpy.data.objects.remove(parts["Hair"])
        hm = H.hair_material(name + "_Hair", H.hair_texture(os.path.join(tex, name + "_Hair.png"), name + "_Hair", n=256, col=hair_tint))
        hbd = H.HairBuilder(base, hd); goal = hd.c + np.array([0, hd.ry * 1.0, hd.rz * 0.25], np.float32)
        hbd.group(0.0045 if sleek else 0.010, cols=(0, 1, 2) if sleek else (0, 1), taper=0.8 if sleek else 0.25)
        for root, nrm in hbd.roots(0 if name == "Ghatotkacha" or (sleek and armour is True) else (3000 if sleek else 1300), (lambda p: (hd.scalp(p) > 0) & (hd.polar(p)[0] > 1.45)) if armour is True else hd.scalp): hbd.swept(root, nrm, goal)
        hbd.group(0.0035, cols=(0, 1, 2), taper=0.8)
        ln = 0.16 if hair.startswith("long") else 0.035
        if sleek and armour is True:   # loose locks over the fall behind the neck, so it ends in hair and not in a cut sheet
            hbd.group(0.0065, cols=(0, 1, 2), taper=0.7)
            for root, nrm in hbd.roots(700, lambda p: (hd.scalp(p) > 0) * (p[:, 1] > hd.c[1] + hd.ry * 0.5) * (p[:, 2] < hd.c[2] - hd.rz * 0.05)): hbd.falling(root, nrm, 0.36 * (0.75 + rr() * 0.4), curl=0.004, out=0.004, back=0.010)
        elif (sleek and armour is not True) or name == "Ghatotkacha": pass
        elif ln > 0.1 and not sleek:
            hbd.group(0.0075, cols=(0, 1, 2), taper=0.6)
            for root, nrm in hbd.roots(1100, lambda p: (hd.scalp(p) > 0) & (hd.polar(p)[0] > 1.2)): hbd.falling(root, nrm, ln * (0.7 + rr() * 0.6), curl=0.006, out=0.008, back=0.004)
        else:   # cropped hair lies along the skull, combed back and down to the nape
            hbd.group(0.0045, cols=(0, 1, 2), taper=0.75)
            hbd.fur(lambda p: np.where((hd.scalp(p) > 0) & ((armour is not True) | (hd.polar(p)[0] > 1.45)), 0.01, -1.0), 1500, lambda r: (r[0] * 1.5, 0.5, -1.0), length=(0.022, 0.04), lift=(0.0015, 0.006), steps=5)
        if name == "Drona":   # a brahmin's topknot, wound high on the crown
            hbd.coil(hd.c + np.array([0, hd.ry * 0.18, hd.rz * 1.02], np.float32), 0.036, 300, squash=(1.0, 1.0, 1.15))
        H.facial_hair(hbd, base, hd, parts, moustache=F["marks"].get("moustache", 0.0), brows={"Boy": 0.4, "Youth": 0.5}.get(name, 1.0))
        hbd.cards(name + "_HairCards", hm, rig=rig)
    c, ch = K.cloth_tex(n=256, colour=(0.8, 0.8, 0.8), border=(0.45, 0.45, 0.45), trim=(0.9, 0.9, 0.9))
    m_lower = H.pbr("Cast_Lower", H.save_img(name + "_Lower_D", c, f"{tex}/{name}_Lower_D.png"), H.save_img(name + "_Lower_N", K.height_to_normal(ch, 2.5), f"{tex}/{name}_Lower_N.png", "Non-Color"), rough=0.9)
    m_upper = H.worn(tex, "Cast_Upper", (0.8, 0.8, 0.8), n=256, rough=0.88, seed=3, uv_scale=5, contrast=0.3)
    m_wrap = H.worn(tex, "Cast_Wrap", (0.8, 0.8, 0.8), n=256, rough=0.88, seed=4, uv_scale=5, contrast=0.3)
    m_metal = H.worn(tex, "Cast_Metal", (0.8, 0.8, 0.8), n=256, rough=0.45, metal=0.9, seed=5, uv_scale=3, contrast=0.5)
    m_chased = H.engraved(tex, "Cast_Metal_Chased", [(0.0, 0.34, "vine", 2, 0.9), (0.34, 1.0, "petal", 3, 0.6)], colour=(0.8, 0.8, 0.8), n=512, depth=3.5, uv_scale=3, metal=0.9, rough=0.4)
    m_leather = H.worn(tex, "Cast_Leather", (0.16, 0.085, 0.045), n=256, rough=0.7, seed=6, uv_scale=4, contrast=0.5)
    B = {b.name: b for b in rig.data.bones}
    zp, zn, zs, sx = B["pelvis"].head_local.z, B["neck_01"].head_local.z, B["upperarm_l"].head_local.z, B["upperarm_l"].head_local.x
    hz = B["head"].head_local.z; py = B["pelvis"].head_local.y + 0.012; k = zp / 1.03
    n = 12; bottom = 0.16 * k if long_lower else B["calf_l"].head_local.z - 0.10 * k
    def w(ri, a, co):
        t = ri / (n - 1); u = max(0.0, min(1.0, co.x / (0.16 * k) + 0.5)); u = u * u * (3 - 2 * u)   # blend across the middle so the cloth hangs as one sheet between the legs
        th, ca = min(1, t * 4) * (1 - max(0, (t - 0.55) * 2.2)), min(1, t * 4) * max(0, (t - 0.55) * 2.2)
        bk = 0.75 * max(0.0, min(1.0, (co.y - py) / (0.09 * k)))   # the back of the cloth stays with the hips: seated, it hangs behind the seat and does not swing up under the thighs like a bell
        return {"pelvis": max(0.0, 1 - t * 4) * (1 - bk) + bk, "thigh_l": th * u * (1 - bk), "thigh_r": th * (1 - u) * (1 - bk), "calf_l": ca * u * (1 - bk), "calf_r": ca * (1 - u) * (1 - bk)}
    rings = []
    for i in range(n):
        t = i / (n - 1); z = zp + 0.10 * k - t * (zp + 0.10 * k - bottom); e = math.sin(min(1.0, t * 3) * math.pi / 2)
        rings.append((Vector((0, py - 0.01 * t, z)), (0.176 + 0.085 * e + 0.01 * t) * k, (0.136 + 0.05 * e + 0.01 * t + 0.026 * math.sin(math.pi * min(1.0, t * 3.2))) * k, 0.020 * min(1, i / 2), 26))   # many narrow hanging pleats: a few broad lobes read as trouser legs under a low sun
    K.loft(rig, name + "_Lower", rings, m_lower, segments=78, weights=w)
    seat_key(base, B, bpy.data.objects[name + "_Lower"])
    wrap = [(Vector((0, py, zp + (0.125 - i * 0.022) * k)), [0.168, 0.186, 0.190, 0.178][i] * k, [0.128, 0.146, 0.150, 0.138][i] * k, 0.012, 15) for i in range(4)]
    K.loft(rig, name + "_Wrap", wrap, m_wrap, segments=32, weights=lambda ri, a, co: {"pelvis": 0.6, "spine_01": 0.4})
    torso = lambda co, ww: K.is_skin(ww) and zp - 0.2 < co.z < zn + 0.03 and abs(co.x) < sx + 0.07 and ww.get("lowerarm_l", 0) + ww.get("lowerarm_r", 0) + ww.get("hand_l", 0) + ww.get("hand_r", 0) < 0.01
    if name == "Youth":
        # a woman's dress: a short-sleeved bodice with a round neck that hangs as cloth across the chest (not a skin-tight shell), and an upper cloth crossing from the left shoulder to the right hip
        _arm = [K.along(B["upperarm_" + sd]) for sd in "lr"]; ay = B["spine_02"].head_local.y
        sleeve = lambda co: min(max(0.42 - t(co), r(co) - 0.060 * k) for t, r in _arm)
        neck = lambda co: math.hypot(co.x, (co.z - (zn + 0.012 * k)) * 1.15) - 0.080 * k
        # Exclude the fingers too: their weights belong to individual digits, not hand_l/r.
        def pre(co, ww):
            return abs(co.x) < sx + .13*k and K.is_skin(ww) and zp - .2 < co.z < zn + .03 and not any(
                weight >= .01 and bone.startswith(("lowerarm_", "hand_", "thumb_", "index_", "middle_", "ring_", "pinky_"))
                for bone, weight in ww.items())
        def hang(ob, iters, push=0.0):
            bm = bmesh.new(); bm.from_mesh(ob.data); vs = [v for v in bm.verts if zp + 0.06 * k < v.co.z < zn - 0.05 * k and v.co.y < ay + 0.02 and abs(v.co.x) < sx - 0.015]
            if not vs: bm.free(); return
            # cloth spans the chest as one surface: at each height it sits at the most forward point of the body, hangs down from there and rises more steeply to the collar
            zb = lambda z: int((z - zp) / 0.008); row = {}
            for v in vs:
                if abs(v.co.x) < sx * 0.85: row[zb(v.co.z)] = min(row.get(zb(v.co.z), 9.0), v.co.y)
            hung = {b: min(y2 + (0.22 if b2 > b else 0.7) * abs(b2 - b) * 0.008 for b2, y2 in row.items()) for b in row}
            for v in vs:
                b = zb(v.co.z)
                if b in hung:   # only cloth already near the front is drawn onto that surface; the flanks stay on the body
                    tg = hung[b] + 0.5 * max(0.0, abs(v.co.x) - sx * 0.66); gap = v.co.y - tg
                    if gap > 0: v.co.y -= gap * max(0.0, min(1.0, (0.045 - gap) / 0.02))
                    v.co.y -= push * max(0.0, min(1.0, (0.06 - max(gap, 0.0)) / 0.03))
            for _ in range(iters):
                ny = [sum(e.other_vert(v).co.y for e in v.link_edges) / len(v.link_edges) * 0.5 + v.co.y * 0.5 for v in vs]
                for v, y in zip(vs, ny): v.co.y = min(v.co.y, y)
            bm.to_mesh(ob.data); bm.free()
        # a woven gold band finishes the neck and the sleeve hems, so the bodice does not end in a raw cut
        m_trim = H.pbr("Youth_Trim", color=(0.62, 0.42, 0.12), rough=0.55, metal=0.35)
        bod = K.shell(base, rig, name + "_Cuirass", pre, lambda co: min(co.z - (zp + 0.02 * k), neck(co), sleeve(co)), 0.009, m_upper, thickness=0.004); hang(bod, 14, push=0.002)
        bm = bmesh.new(); bm.from_mesh(bod.data); bm.normal_update(); tb = bmesh.new(); rings = {}; src = []
        edge = [e for e in bm.edges if e.is_boundary and all(v.co.z > zp + 0.05 * k for v in e.verts)]
        for e in edge:
            for v in e.verts:
                if v.index in rings: continue
                be = [e2 for e2 in v.link_edges if e2.is_boundary]; tg = sum(((e2.other_vert(v).co - v.co).normalized() * (1 if n_ == 0 else -1) for n_, e2 in enumerate(be[:2])), Vector()).normalized()
                if tg.length < 0.5: tg = (be[0].other_vert(v).co - v.co).normalized()
                nv = v.normal - tg * v.normal.dot(tg); nv.normalize(); bn = tg.cross(nv); c = v.co + nv * 0.002
                rings[v.index] = (tg, [tb.verts.new(c + (nv * math.cos(a_) * 0.0042 + bn * math.sin(a_) * 0.0055)) for a_ in (q * math.pi / 3 for q in range(6))]); src += [v.index] * 6
        for e in edge:
            (ta, ra), (tb_, rb) = rings[e.verts[0].index], rings[e.verts[1].index]; d = (e.verts[1].co - e.verts[0].co)
            if ta.dot(d) < 0: ra = [ra[0]] + ra[:0:-1]
            if tb_.dot(d) < 0: rb = [rb[0]] + rb[:0:-1]
            for q in range(6):
                try: tb.faces.new((ra[q], ra[(q + 1) % 6], rb[(q + 1) % 6], rb[q]))
                except ValueError: pass
        bmesh.ops.recalc_face_normals(tb, faces=tb.faces); tm = bpy.data.meshes.new(name + "_Trim"); tb.to_mesh(tm); tb.free(); bm.free()
        tr = bpy.data.objects.new(name + "_Trim", tm); bpy.context.scene.collection.objects.link(tr)
        for dst, sv in enumerate(src):
            for g in bod.data.vertices[sv].groups: nm_ = bod.vertex_groups[g.group].name; (tr.vertex_groups.get(nm_) or tr.vertex_groups.new(name=nm_)).add([dst], g.weight, "REPLACE")
        K.finish_garment(tr, rig, m_trim)
        x0, z0, x1, z1 = 0.105 * k, zn - 0.02 * k, -0.150 * k, zp + 0.07 * k; L = math.hypot(x1 - x0, z1 - z0); lx, lz = (x1 - x0) / L, (z1 - z0) / L
        perp = lambda co: (co.x - x0) * lz - (co.z - z0) * lx
        # her upper cloth is woven, not flat colour: madder red with a small diamond buti, and a gold border down each edge
        n_ = 512; yy, xx = np.mgrid[0:n_, 0:n_] / n_; wv = 0.90 + 0.06 * np.sin(xx * n_ * 1.57) * np.sin(yy * n_ * 1.57) + 0.05 * np.random.default_rng(7).random((n_, n_))
        cl = np.array((0.30, 0.028, 0.026))[None, None] * wv[..., None] * np.ones((n_, n_, 1)); eu = np.abs(xx - 0.5)          # the cloth's two edges meet at u = 0.5
        buti = (np.abs(((xx * 8) % 1.0) - 0.5) + np.abs(((yy * 8 + np.floor(xx * 8) * 0.5) % 1.0) - 0.5)) < 0.10
        gold = np.array((0.62, 0.40, 0.10))[None, None] * wv[..., None]; cl = np.where((buti & (eu > 0.15))[..., None], gold, cl)
        cl = np.where((((eu > 0.045) & (eu < 0.095)) | ((eu > 0.115) & (eu < 0.125)))[..., None], gold, cl)
        m_drape = H.pbr("Youth_Wrap", H.save_img("Youth_Wrap_D", np.clip(cl, 0, 1) ** (1 / 2.2), f"{tex}/Youth_Wrap_D.png"), H.save_img("Youth_Wrap_N", K.height_to_normal(wv, 2.5), f"{tex}/Youth_Wrap_N.png", "Non-Color"), rough=0.85)
        hang(K.shell(base, rig, name + "_Drape", pre, lambda co: min(0.085 * k - abs(perp(co) - 0.01), co.z - (zp + 0.03 * k), sleeve(co) + 0.02), 0.017, m_drape, thickness=0.004,
                     uv=lambda c: ((perp(c) - 0.01) / (0.085 * k) * 0.46, ((c.x - x0) * lx + (c.z - z0) * lz) * 2.0 + (0.5 if c.y > ay else 0.0))), 14, push=0.011)
    elif armour:
        f = lambda co: min(co.z - (zp + 0.02 * k), sx - 0.012 - abs(co.x), (zn - 0.05 * k) - co.z)
        # the corselet ends below the armpit, so it needs no limit at the sides: the shoulder-width limit left bare cloth down each flank
        fsc = lambda co: min(co.z - (zp + 0.02 * k), (zn - 0.05 * k) - co.z)
        # the armhole is a clean cut round each upper arm, not the ragged boundary of whichever arm faces fell inside the torso's width
        _arm = [K.along(B["upperarm_" + sd]) for sd in "lr"]
        armhole = lambda co: min(max((0.16 - t(co)) * 0.25, r(co) - 0.078 * k) for t, r in _arm)
        # a round bound neck: the coat was cut straight across at the collarbone and left raw
        _thr = lambda co: (lambda u: u * u * (3 - 2 * u))(min(1.0, max(0.0, (B["neck_01"].head_local.y + 0.03 * k - co.y) / (0.075 * k))))  # 1 on the throat, easing to 0 over the shoulder, so the neckline dips in front without a step
        _bk = lambda co: (lambda u: u * u * (3 - 2 * u))(min(1.0, max(0.0, (co.y - B["neck_01"].head_local.y - 0.005 * k) / (0.04 * k))))   # 1 behind the neck: there the coat climbs to a round neckline instead of stopping level, which left a square of bare nape
        _rn = K.along(B["neck_01"])[1]; neck = lambda co: min(max(_rn(co) - 0.096 * k, (zn - 0.07 * k + 0.07 * k * _bk(co)) - co.z), (zn + 0.012 * k + 0.06 * k * _bk(co)) - co.z - 0.05 * k * _thr(co))
        # the coat and its binding take body faces a little higher than the other garments, so the raised back neckline has faces to stand on
        torso_n = lambda co, ww: K.is_skin(ww) and zp - 0.2 < co.z < zn + 0.10 * k and abs(co.x) < sx + 0.07 and ww.get("lowerarm_l", 0) + ww.get("lowerarm_r", 0) + ww.get("hand_l", 0) + ww.get("hand_r", 0) < 0.01
        def bound(part, off):
            rad = lambda co: _rn(co) - 0.096 * k
            K.shell(base, rig, name + "_NeckBind", torso_n, lambda co: min(neck(co) + 0.004, 0.011 - neck(co), co.z - (zn - 0.09 * k),   # nothing of it on the throat under the chin
                     armhole(co), sx + 0.022 - abs(co.x)), off + 0.004, m_wrap, thickness=0.005, subdiv=3)
        # the waist cloth is wound on the body itself: the round sash sat inside the belly at the front, and bare skin showed under the hem of the coat
        # and it sits lower over the seat at the back, where the hips pressed through the valleys of the pleats below a level band
        K.shell(base, rig, name + "_Girdle", torso, lambda co: min(co.z - (zp + 0.015 * k - 0.075 * k * (lambda u: u * u * (3 - 2 * u))(max(0.0, min(1.0, (co.y - py + 0.02 * k) / (0.08 * k))))), (zp + 0.135 * k) - co.z), 0.019, m_wrap, thickness=0.006)
        if armour is True:
            # a quilted coat under real overlapping scales, a leather belt and bracers
            K.shell(base, rig, name + "_Quilt", torso_n, lambda co: min(co.z - (zp + 0.095 * k), sx + 0.022 - abs(co.x), neck(co), armhole(co)), 0.009, m_upper, thickness=0.004); bound(name, 0.009)
            sd, sn, sr = H.scale_texture(tex, "Cast_Steel", metal=(0.30, 0.31, 0.33)); m_sc = H.pbr("Cast_Steel_Scale", sd, sn, sr, metal=0.9)
            # a corselet of rounded scales: it starts level under the arms beneath a leather binding and ends at the belt
            H.scale_armour(base, rig, name + "_Cuirass", fsc, m_sc, zp + 0.155 * k, B["upperarm_l"].head_local.z - 0.085 * k, axis_y=B["spine_02"].head_local.y, row=0.022, pitch=0.028, size=(0.046, 0.054), shape="round", band=m_leather)
            for side in "lr":
                t, r = K.along(B["lowerarm_" + side])
                K.shell(base, rig, name + "_Bracer_" + side.upper(), lambda co, ww, side=side, r=r: K.is_skin(ww) and ww.get("lowerarm_" + side, 0) > 0.15 and r(co) < 0.08,
                        lambda co, t=t: min(t(co) - 0.45, 0.96 - t(co)), 0.007, m_leather, thickness=0.004)
        else:
            K.shell(base, rig, name + "_Vest" if name == "Drona" else name + "_Cuirass", torso_n, (lambda co: min(co.z - (zp + 0.095 * k), sx + 0.022 - abs(co.x), neck(co), armhole(co))), 0.014 if name != "Drona" else 0.009, m_upper, thickness=0.005); bound(name, 0.014 if name != "Drona" else 0.009)
            if name == "Drona":   # the teacher's coat of broad bronze plates over his cloth, and leather bracers: not Bhishma's fine steel scales
                sd, sn, sr = H.scale_texture(tex, "Cast_Scale", metal=(0.62, 0.62, 0.62)); m_sc = H.pbr("Cast_Metal_Scale", sd, sn, sr, metal=0.9)
                H.scale_armour(base, rig, name + "_Cuirass", fsc, m_sc, zp + 0.16 * k, B["upperarm_l"].head_local.z - 0.085 * k, axis_y=B["spine_02"].head_local.y, row=0.031, pitch=0.040, size=(0.064, 0.074), shape="round", band=m_leather)
                for side in "lr":
                    t, r = K.along(B["lowerarm_" + side])
                    K.shell(base, rig, name + "_Bracer_" + side.upper(), lambda co, ww, side=side, r=r: K.is_skin(ww) and ww.get("lowerarm_" + side, 0) > 0.15 and r(co) < 0.08,
                            lambda co, t=t: min(t(co) - 0.45, 0.96 - t(co)), 0.007, m_leather, thickness=0.004)
    if armour is True:
        def helm(bm):
            r = bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=10, radius=0.118)
            bmesh.ops.transform(bm, matrix=Matrix.Translation((0, -0.012, hz + 0.105)) @ Matrix.Diagonal((0.86, 1.05, 0.92, 1)), verts=r["verts"])
            bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < hz + 0.085], context="VERTS")
            zl = min(v.co.z for v in bm.verts)      # the bowl's open edge comes down inside the brow band, so no skin shows between them
            for v in bm.verts:
                if v.co.z < zl + 1e-4: v.co.z = hz + 0.083
            r = bmesh.ops.create_cone(bm, segments=8, radius1=0.02, radius2=0.004, depth=0.07, cap_ends=True)
            bmesh.ops.transform(bm, matrix=Matrix.Translation((0, -0.012, hz + 0.24)), verts=r["verts"])
            # brow band, crest ridge and riveted neck guard so the helm reads as made, not turned
            for zz, rr_, th in ((hz + 0.088, 0.121, 0.009), (hz + 0.20, 0.045, 0.006)):
                r = bmesh.ops.create_cone(bm, segments=28, radius1=rr_, radius2=rr_ * 0.985, depth=th * 2, cap_ends=False)
                bmesh.ops.transform(bm, matrix=Matrix.Translation((0, -0.012, zz)) @ Matrix.Diagonal((0.86, 1.05, 1, 1)), verts=r["verts"])
            for i in range(11):
                a_ = math.radians(-75 + i * 15); 
                for j in range(3):
                    r = bmesh.ops.create_cube(bm, size=1.0)
                    bmesh.ops.transform(bm, matrix=Matrix.Translation((math.sin(a_) * 0.108, -0.012 + math.cos(a_) * 0.130, hz + 0.066 - j * 0.026)) @ Matrix.Rotation(-a_, 4, "Z") @ Matrix.Rotation(math.radians(8 + j * 5), 4, "X") @ Matrix.Diagonal((0.027, 0.004, 0.031, 1)), verts=r["verts"])
            for i in range(14):
                a_ = i / 14 * 6.2832; r = bmesh.ops.create_uvsphere(bm, u_segments=6, v_segments=4, radius=0.0045)
                bmesh.ops.transform(bm, matrix=Matrix.Translation((math.sin(a_) * 0.105, -0.012 - math.cos(a_) * 0.128, hz + 0.088)), verts=r["verts"])
            # fitted to this skull: the rim just above the brows, the bowl a finger clear of the bone all round
            zr = float(hd.c[2]) + 0.046; sx = (hd.rx + 0.010) / 0.1015; sy = (hd.ry + 0.012) / 0.124; sz = (hd.top + 0.030 - zr) / 0.1286
            for v in bm.verts:
                dz = v.co.z - (hz + 0.085); v.co = Vector((v.co.x * sx, (v.co.y + 0.012) * sy + float(hd.c[1]), zr + dz * (sz if dz > 0 else 1.0)))
        K.prop(rig, "head", name + "_Helm", helm, m_chased)
    if name == "Ghatotkacha":   # bare-chested: a rakshasa prince's heavy gold, tiger-claw necklace, ear discs and arm rings
        g_gold = H.engraved(tex, "Ghat_Gold", [(0.0, 1.0, "scale", 2, 0.8)], colour=(0.74, 0.47, 0.13), n=256, depth=3.0, uv_scale=4)
        g_bone = H.pbr("Ghat_Bone", color=(0.78, 0.70, 0.55), rough=0.55); hb_ = B["head"]; nk = B["neck_01"].head_local
        def torus(bm, c, R, r, mat, seg=36, sq=(1, 1, 1)):
            rr_ = bmesh.ops.create_cone(bm, segments=seg, radius1=R, radius2=R, depth=r * 2, cap_ends=False); vs = rr_["verts"]
            bmesh.ops.transform(bm, matrix=Matrix.Translation(c) @ mat @ Matrix.Diagonal((*sq, 1)), verts=vs)
        def ring_tube(bm, c, R, r, mat=Matrix.Identity(4), seg=40, tube=10, sq=(1.0, 1.0)):
            vs = [[bm.verts.new(Vector(c) + mat.to_3x3() @ Vector(((R + r * math.cos(b_)) * math.cos(a_) * sq[0], (R + r * math.cos(b_)) * math.sin(a_) * sq[1], r * math.sin(b_)))) for b_ in [j / tube * 6.2832 for j in range(tube)]] for a_ in [i / seg * 6.2832 for i in range(seg)]]
            for i in range(seg):
                for j in range(tube): bm.faces.new((vs[i][j], vs[(i + 1) % seg][j], vs[(i + 1) % seg][(j + 1) % tube], vs[i][(j + 1) % tube]))
        zc = zn + 0.012 * k; nr = 0.085 * k
        K.prop(rig, "neck_01", name + "_Torque", lambda bm: (ring_tube(bm, (0, nk.y + 0.004, zc), nr, 0.011 * k, sq=(1.0, 0.92)), ring_tube(bm, (0, nk.y + 0.002, zc - 0.02 * k), nr * 1.16, 0.006 * k, sq=(1.0, 0.92))), g_gold)
        def claws(bm):
            for i in range(11):
                a_ = math.radians(-62 + i * 12.4); x_ = math.sin(a_) * nr * 1.5; y_ = nk.y - math.cos(a_) * nr * 1.25 - 0.012 * k; z_ = zc - 0.045 * k - math.cos(a_) * 0.06 * k
                r_ = bmesh.ops.create_cone(bm, segments=8, radius1=0.0085 * k, radius2=0.0006, depth=0.05 * k, cap_ends=True)
                bmesh.ops.transform(bm, matrix=Matrix.Translation((x_, y_, z_ - 0.02 * k)) @ Matrix.Rotation(math.pi + a_ * 0.5, 4, "Y") @ Matrix.Rotation(0.35, 4, "X"), verts=r_["verts"])
        def cord(bm):   # dark beads strung between the claws
            for i in range(101):
                a_ = math.radians(-62 + i * 1.24); r_ = bmesh.ops.create_uvsphere(bm, u_segments=6, v_segments=4, radius=0.0042 * k)
                bmesh.ops.transform(bm, matrix=Matrix.Translation((math.sin(a_) * nr * 1.5, nk.y - math.cos(a_) * nr * 1.25 - 0.012 * k, zc - 0.045 * k - math.cos(a_) * 0.06 * k + 0.004 * k)), verts=r_["verts"])
        K.prop(rig, "spine_03", name + "_Claws", claws, g_bone); K.prop(rig, "spine_03", name + "_Cord", cord, H.pbr("Ghat_Bead", color=(0.10, 0.02, 0.015), rough=0.4))
        def ears(bm):
            for sgn in (-1, 1):
                c_ = (sgn * (hd.rx * 1.06 - 0.013), hd.c[1] + hd.ry * 0.12, hd.c[2] - hd.rz * 0.62 + 0.056)
                ring_tube(bm, c_, 0.022, 0.0045, Matrix.Rotation(math.pi / 2, 4, "Y"), seg=28, tube=8)
                r_ = bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=6, radius=0.007); bmesh.ops.transform(bm, matrix=Matrix.Translation((c_[0], c_[1], c_[2] - 0.022)), verts=r_["verts"])
        K.prop(rig, "head", name + "_Earrings", ears, g_gold)
        for side in "lr":
            t, r = K.along(B["upperarm_" + side])
            K.shell(base, rig, name + "_Armlet_" + side.upper(), lambda co, ww, side=side, r=r: K.is_skin(ww) and ww.get("upperarm_" + side, 0) > 0.15 and r(co) < 0.12, lambda co, t=t: min(t(co) - 0.52, 0.70 - t(co)), 0.006, g_gold, thickness=0.006)
            t, r = K.along(B["lowerarm_" + side])
            K.shell(base, rig, name + "_Bracer_" + side.upper(), lambda co, ww, side=side, r=r: K.is_skin(ww) and ww.get("lowerarm_" + side, 0) > 0.15 and r(co) < 0.09, lambda co, t=t: min(t(co) - 0.55, 0.95 - t(co)), 0.006, g_gold, thickness=0.005)
        def tusks(bm):   # short lower tusks at the corners of the mouth
            for sgn in (-1, 1):
                r_ = bmesh.ops.create_cone(bm, segments=8, radius1=0.0058, radius2=0.0006, depth=0.030, cap_ends=True)
                bmesh.ops.transform(bm, matrix=Matrix.Translation((sgn * 0.021, hd.c[1] - hd.ry * 0.86, hd.chin_z + 0.060)) @ Matrix.Rotation(sgn * -0.2, 4, "Y") @ Matrix.Rotation(-0.25, 4, "X"), verts=r_["verts"])
        K.prop(rig, "head", name + "_Tusks", tusks, g_bone)
    elif not armour:
        def band(co):
            t = (zs + 0.06 - co.z) / (zs - zp); centre = 0.125 - 0.30 * t
            return min(0.06 + 0.035 * t - abs(co.x - centre), co.z - (zp + 0.07))
        K.shell(base, rig, name + "_Upper", torso, band, 0.011, m_upper, thickness=0.005)
    # belt with a buckle, and sandals
    belt = [(Vector((0, py, zp + (0.062 - i * 0.017) * k)), [0.186, 0.190, 0.190, 0.186][i] * k * 1.035, [0.146, 0.150, 0.150, 0.146][i] * k * 1.05, 0.0, 1) for i in range(4)]
    K.loft(rig, name + "_Belt", belt, m_leather, segments=24, weights=lambda ri, a, co: {"pelvis": 0.6, "spine_01": 0.4})
    for side in "lr":
        S = side.upper(); foot = lambda co, ww, side=side: K.is_skin(ww) and ww.get("foot_" + side, 0) + ww.get("ball_" + side, 0) + ww.get("calf_" + side, 0) > 0.5 and co.z < 0.2
        K.shell(base, rig, name + "_Sole_" + S, foot, lambda co: 0.013 - co.z, 0.002, m_leather, thickness=0.012)
        t, _ = K.along(B["foot_" + side])
        K.shell(base, rig, name + "_Straps_" + S, foot, lambda co, t=t: max(min(co.z - 0.016, min(t(co) - 0.50, 0.66 - t(co))), min(co.z - 0.016, min(t(co) - 0.86, 1.02 - t(co))), min(co.z - 0.100, 0.128 - co.z)), 0.004, m_leather, thickness=0.003)
    H.ensure_uvs()
    K.strip_helpers(base)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, name + ".blend"))
    K.export_glb(os.path.join(web, name.lower() + ".glb"), rig)
    if "--norender" not in sys.argv:
        cam = K.setup_render(res=(700, 1000))
        K.shoot(cam, os.path.join(out, "renders", name.lower() + ".png"), (0, 0, 0.9 * k), 6.0, 20, lens=100)

race = {"asian": 0.2, "caucasian": 0.8, "african": 0.0}
make("Man", dict(gender=1.0, age=0.5, muscle=0.62, weight=0.45, height=0.5, proportions=0.7, race=race), {}, "middleage_asian_male", (0.27, 0.14, 0.08), "short04", (0.015, 0.012, 0.010), False, False)
make("Soldier", dict(gender=1.0, age=0.5, muscle=0.7, weight=0.45, height=0.52, proportions=0.7, race=race), {"head-square": 0.3}, "middleage_asian_male", (0.25, 0.13, 0.075), "short01", (0.015, 0.012, 0.010), True, False)
make("Elder", dict(gender=1.0, age=0.92, muscle=0.6, weight=0.4, height=0.62, proportions=0.8, race=race), {"head-rectangular": 0.4, "nose-hump-incr": 0.3}, "old_asian_male", (0.30, 0.17, 0.10), "long01", (0.25, 0.25, 0.24), True, True)
make("Youth", dict(gender=0.0, age=0.33, muscle=0.4, weight=0.4, height=0.4, proportions=0.6, race=race), {}, "young_asian_female", (0.28, 0.15, 0.085), "braid01", (0.015, 0.012, 0.010), "vest", True)
make("Bhima", dict(gender=1.0, age=0.5, muscle=1.0, weight=0.7, height=0.72, proportions=0.8, race=race), {}, "middleage_asian_male", (0.26, 0.135, 0.078), "short04", (0.015, 0.012, 0.010), False, False)
make("Yudhishthira", dict(gender=1.0, age=0.62, muscle=0.5, weight=0.4, height=0.56, proportions=0.8, race=race), {}, "middleage_asian_male", (0.31, 0.17, 0.10), "long01", (0.018, 0.014, 0.012), False, True)
make("Drona", dict(gender=1.0, age=0.86, muscle=0.5, weight=0.3, height=0.5, proportions=0.8, race=race), {}, "old_asian_male", (0.24, 0.13, 0.075), "long01", (0.17, 0.165, 0.155), "vest", True)
make("Nakula", dict(gender=1.0, age=0.38, muscle=0.6, weight=0.38, height=0.55, proportions=0.9, race=race), {}, "young_asian_male", (0.33, 0.185, 0.11), "long01", (0.014, 0.011, 0.010), False, False)
make("Kripa", dict(gender=1.0, age=0.78, muscle=0.5, weight=0.34, height=0.52, proportions=0.8, race=race), {}, "old_asian_male", (0.29, 0.16, 0.095), "short01", (0.20, 0.20, 0.19), True, True)
make("Shalya", dict(gender=1.0, age=0.66, muscle=0.7, weight=0.62, height=0.6, proportions=0.8, race=race), {}, "middleage_asian_male", (0.27, 0.145, 0.085), "short04", (0.06, 0.055, 0.05), True, False)
make("Boy", dict(gender=1.0, age=0.19, muscle=0.35, weight=0.4, height=0.5, proportions=0.6, race=race), {}, "young_asian_male", (0.29, 0.155, 0.09), "short04", (0.015, 0.012, 0.010), False, False)
make("Ghatotkacha", dict(gender=1.0, age=0.42, muscle=1.0, weight=0.82, height=0.95, proportions=0.75, race=race), {}, "middleage_asian_male", (0.075, 0.060, 0.072), "short04", (0.012, 0.010, 0.010), False, False)
make("Satyaki", dict(gender=1.0, age=0.6, muscle=0.74, weight=0.48, height=0.6, proportions=0.85, race=race), {}, "middleage_asian_male", (0.29, 0.155, 0.09), "short04", (0.03, 0.027, 0.025), True, False)
make("Dhrishtadyumna", dict(gender=1.0, age=0.4, muscle=0.8, weight=0.42, height=0.66, proportions=0.9, race=race), {}, "young_asian_male", (0.33, 0.175, 0.10), "short04", (0.014, 0.011, 0.010), True, False)
make("Visoka", dict(gender=1.0, age=0.68, muscle=0.5, weight=0.3, height=0.46, proportions=0.7, race=race), {}, "middleage_asian_male", (0.22, 0.115, 0.066), "short01", (0.07, 0.065, 0.06), False, False)
make("Shankha", dict(gender=1.0, age=0.3, muscle=0.6, weight=0.42, height=0.5, proportions=0.85, race=race), {}, "young_asian_male", (0.34, 0.185, 0.11), "short04", (0.014, 0.011, 0.010), True, False)
make("Girika", dict(gender=1.0, age=0.9, muscle=0.35, weight=0.28, height=0.42, proportions=0.6, race=race), {}, "old_asian_male", (0.24, 0.125, 0.072), "short01", (0.42, 0.41, 0.39), False, False)
make("Virata", dict(gender=1.0, age=0.82, muscle=0.5, weight=0.72, height=0.55, proportions=0.7, race=race), {}, "old_asian_male", (0.28, 0.15, 0.088), "long01", (0.55, 0.54, 0.52), True, False)
make("Abhimanyu", dict(gender=1.0, age=0.34, muscle=0.55, weight=0.34, height=0.52, proportions=0.9, race=race), {}, "young_asian_male", (0.36, 0.20, 0.12), "short04", (0.014, 0.011, 0.010), True, False)
make("Karna", dict(gender=1.0, age=0.4, muscle=0.82, weight=0.42, height=0.72, proportions=0.92, race=race), {}, "young_asian_male", (0.40, 0.235, 0.135), "long01", (0.014, 0.011, 0.010), True, False)
make("Jayadratha", dict(gender=1.0, age=0.48, muscle=0.68, weight=0.6, height=0.58, proportions=0.7, race=race), {}, "middleage_asian_male", (0.27, 0.145, 0.085), "short01", (0.014, 0.011, 0.010), True, False)
make("Iravan", dict(gender=1.0, age=0.28, muscle=0.62, weight=0.36, height=0.58, proportions=0.9, race=race), {}, "young_asian_male", (0.30, 0.165, 0.10), "long01", (0.014, 0.011, 0.010), "vest", False)
make("Shikhandi", dict(gender=0.78, age=0.42, muscle=0.55, weight=0.34, height=0.5, proportions=0.9, race=race), {}, "young_asian_male", (0.31, 0.17, 0.10), "short04", (0.014, 0.011, 0.010), True, False)
make("Manika", dict(gender=0.0, age=0.88, muscle=0.3, weight=0.34, height=0.3, proportions=0.5, race=race), {}, "old_asian_female", (0.25, 0.135, 0.078), "braid01", (0.50, 0.49, 0.47), "vest", True)
make("Alambusha", dict(gender=1.0, age=0.5, muscle=0.9, weight=0.4, height=0.95, proportions=0.8, race=race), {}, "middleage_asian_male", (0.10, 0.065, 0.055), "long01", (0.02, 0.012, 0.010), False, False)
make("Vetra", dict(gender=1.0, age=0.3, muscle=0.72, weight=0.46, height=0.56, proportions=0.75, race=race), {}, "young_asian_male", (0.25, 0.13, 0.075), "short04", (0.014, 0.011, 0.010), True, False)
make("Harita", dict(gender=1.0, age=0.44, muscle=0.5, weight=0.26, height=0.5, proportions=0.8, race=race), {}, "middleage_asian_male", (0.21, 0.11, 0.063), "short01", (0.014, 0.011, 0.010), "vest", False)
make("Kuvala", dict(gender=1.0, age=0.74, muscle=0.4, weight=0.8, height=0.44, proportions=0.6, race=race), {}, "middleage_asian_male", (0.27, 0.145, 0.085), "short01", (0.30, 0.29, 0.27), False, False)

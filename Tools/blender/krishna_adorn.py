"""Krishna's ornaments, after the painted and screen tradition: a tiered kirita-mukuta with a peacock eye, makara earrings,
a jewelled collar with the kaustubha, and the vanamala, a garland of jasmine and marigold."""
import bpy, bmesh, math
import numpy as np
from mathutils import Vector, Matrix
import kuru_human as K, hero_lib as H

def _ball(bm, c, r, sq=(1, 1, 1), u=8, v=5, rot=None):
    res = bmesh.ops.create_uvsphere(bm, u_segments=u, v_segments=v, radius=r)
    m = Matrix.Translation(Vector([float(x) for x in c])) @ (rot or Matrix.Identity(4)) @ Matrix.Diagonal((sq[0], sq[1], sq[2], 1)); bmesh.ops.transform(bm, matrix=m, verts=res["verts"])
def _torus(bm, c, R, r, X, Y, seg=20, tube=8, squash=1.0):
    c, X, Y = (np.array(q, np.float64) for q in (c, X, Y)); Z = np.cross(X, Y); vs = []
    for i in range(seg):
        a = 2 * math.pi * i / seg; d = X * math.cos(a) + Y * math.sin(a) * squash
        for j in range(tube): b = 2 * math.pi * j / tube; vs.append(bm.verts.new(tuple(c + d * (R + r * math.cos(b)) + Z * r * math.sin(b))))
    for i in range(seg):
        for j in range(tube): bm.faces.new((vs[i * tube + j], vs[((i + 1) % seg) * tube + j], vs[((i + 1) % seg) * tube + (j + 1) % tube], vs[i * tube + (j + 1) % tube]))

def kirita(rig, hb, hd, tex, name, gold, ruby, emerald, prof=None, S=0.82, walls=None, rims=None, colour=(0.80, 0.53, 0.15), bead=1.0):
    """A tiered crown fitted to the skull: chased shell, beaded rims, set stones, brow and temple plaques. Returns its frame for whatever is fixed to it."""
    # ---- kirita-mukuta: a base ring fitted to the skull, then stepped tiers rising to a finial
    N = 72; ring = []
    for i in range(N):
        a = i / N * 2 * math.pi; e = 0.44 - 0.08 * (1 - math.cos(a)) / 2
        d = np.array([math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)], np.float32); p, _ = hb.on_skull(hd.c + d * np.array([hd.rx, hd.ry, hd.rz]) * 1.3, 0.010); ring.append(p.astype(np.float64))
    ring = np.array(ring); C = ring.mean(0); fwd = ring[0] - ring[N // 2]; right = ring[N // 4] - ring[3 * N // 4]; A = np.cross(right, fwd); A /= np.linalg.norm(A); A = A if A[2] > 0 else -A
    if prof is None:
        S = 0.82; prof = [(0.985, -0.006), (1.015, 0.000), (1.03, 0.006), (1.03, 0.014), (1.00, 0.018), (1.00, 0.032), (1.04, 0.036), (1.04, 0.043), (0.97, 0.048), (0.92, 0.064), (0.96, 0.068), (0.96, 0.074), (0.86, 0.079),
                          (0.76, 0.095), (0.80, 0.099), (0.80, 0.105), (0.69, 0.110), (0.57, 0.124), (0.61, 0.128), (0.61, 0.133), (0.49, 0.138), (0.36, 0.150), (0.25, 0.156), (0.17, 0.160), (0.22, 0.167), (0.22, 0.174), (0.11, 0.180), (0.07, 0.196), (0.0, 0.204)]
    def at(i, r, h): v = ring[i % N] - C; v = v - A * np.dot(v, A); return C + v * r + A * h * S + A * np.dot(ring[i % N] - C, A) * max(0.0, 1 - h * 25)
    if walls is None: walls = [(0.025, 1.00), (0.071, 0.96), (0.102, 0.80), (0.1305, 0.61)]
    if rims is None: rims = [(0.010, 1.035), (0.0395, 1.045), (0.071, 0.965), (0.102, 0.805), (0.1305, 0.615), (0.1705, 0.225)]
    # the shell carries UVs (U around, V up the profile) for the chased relief: stone seats on the walls, lotus petals and feather scales on the roofs
    Rm = float(np.mean([np.linalg.norm((ring[i] - C) - A * np.dot(ring[i] - C, A)) for i in range(N)])); seg = [math.hypot((prof[j + 1][0] - prof[j][0]) * Rm, (prof[j + 1][1] - prof[j][1]) * S) for j in range(len(prof) - 1)]
    vs = np.concatenate([[0], np.cumsum(seg)]); vs /= vs[-1]; bands = []; roof = 0; wall = 0
    for j, L in enumerate(seg):
        r0, r1 = prof[j][0], prof[j + 1][0]; circ = 2 * math.pi * Rm * (r0 + r1) / 2
        if L < 0.0085: continue
        if abs(r1 - r0) < 0.011: n = (12, 10, 8, 6)[min(wall, 3)]; wall += 1; bands.append((vs[j], vs[j + 1], "medallion", n, circ / n / L))
        elif j >= len(seg) - 2: bands.append((vs[j], vs[j + 1], "flute", 12, 1))
        else: n = max(8, int(round(circ / (L * (0.62 if roof % 2 == 0 else 0.5))))); bands.append((vs[j], vs[j + 1], "petal" if roof % 2 == 0 else "scale", n, circ / n / L)); roof += 1
    chased = H.engraved(tex, name + "_CrownChased", bands, colour=colour); plaque = H.engraved(tex, name + "_CrownPlaque", [(0.0, 1.0, "plate", 1, 1)], n=512, depth=4.0, colour=colour)
    def shell(bm):
        uv = bm.loops.layers.uv.new("UVMap")
        g = [[bm.verts.new(tuple(at(i, r, h))) for i in range(N)] for r, h in prof[:-1]]; tip = bm.verts.new(tuple(at(0, 0, prof[-1][1])))
        for j in range(len(g) - 1):
            for i in range(N):
                f = bm.faces.new((g[j][i], g[j][(i + 1) % N], g[j + 1][(i + 1) % N], g[j + 1][i]))
                for l, (du, dj) in zip(f.loops, ((0, 0), (1, 0), (1, 1), (0, 1))): l[uv].uv = ((i + du) / N, vs[j + dj])
        for i in range(N):
            f = bm.faces.new((g[-1][i], g[-1][(i + 1) % N], tip))
            for l, q in zip(f.loops, (((i) / N, vs[-2]), ((i + 1) / N, vs[-2]), ((i + 0.5) / N, 1.0))): l[uv].uv = q
    # hair under the crown is drawn inside the shell so none of it stands through the gold
    for ob in [o for o in bpy.data.objects if o.type == "MESH" and "Hair" in o.name]:
        M = np.array(ob.matrix_world); Mi = np.linalg.inv(M); hs = np.array([q[1] * S for q in prof]); rs = np.array([q[0] for q in prof])
        for v in ob.data.vertices:
            w = M[:3, :3] @ np.array(v.co) + M[:3, 3]; d = w - C; hgt = float(np.dot(d, A)); rad = d - A * hgt; rl = float(np.linalg.norm(rad))
            if hgt < -0.004 or rl < 1e-5: continue
            lim = float(np.interp(hgt, hs, rs)) * Rm * 0.86
            if rl > lim: w = C + rad * (lim / rl) + A * min(hgt, 0.02 + 0.0 * rl); v.co = Mi[:3, :3] @ w + Mi[:3, 3]
    K.prop(rig, "head", name + "_CrownShell", shell, chased)
    def crown(bm):
        for k, (h, r) in enumerate(rims):                       # beaded rims
            n = max(10, int(46 * r * bead));
            for q in range(n): f = q / n * N; i = int(f); t = f - i; _ball(bm, at(i, r, h) * (1 - t) + at(i + 1, r, h) * t, 0.0030 if r > 0.4 else 0.0022, u=6, v=4)
        for k, (h, r) in enumerate(walls):                      # bezels for the stones
            n = (12, 10, 8, 6)[k]
            for q in range(n): i = int(round(q / n * N)); p = at(i, r, h); out = p - C; out -= A * np.dot(out, A); out /= np.linalg.norm(out); _ball(bm, p + out * 0.0005, 0.0062 - k * 0.0007, sq=(1, 1, 1), u=10, v=5, rot=Vector(out).to_track_quat("Y", "Z").to_matrix().to_4x4() @ Matrix.Diagonal((1, 0.32, 1.25, 1)))
        for s, r in ((0.12, 0.0026), (0.62, 0.0022), (0.82, 0.0018)): _ball(bm, at(0, 1.09, 0.004) + A * (s * 0.070 - 0.004) + (lambda o: o / np.linalg.norm(o))((ring[0] - C) - A * np.dot(ring[0] - C, A)) * 0.012, r, u=6, v=4)
    K.prop(rig, "head", name + "_Crown", crown, gold)
    def plates(bm):
        uv = bm.loops.layers.uv.new("UVMap")
        # the brow medallion: a pointed plate rising from the front rim
        p0 = at(0, 1.09, 0.004); out = ring[0] - C; out -= A * np.dot(out, A); out /= np.linalg.norm(out); rt = np.cross(A, out); gv = []
        for si in range(11):
            s = si / 10; hw = 0.026 * (math.sin(math.pi * min(1, s * 1.3)) ** 0.7 * 0.6 + 0.4) * (1 - s ** 2.2) ** 0.6 if s < 1 else 0
            gv.append([bm.verts.new(tuple(p0 + rt * u * hw + A * (s * 0.070 - 0.004) + out * (0.006 * (1 - u * u) + 0.004 - 0.012 * s * s))) for u in (-1, -0.5, 0, 0.5, 1)])
        for si in range(10):
            for ui in range(4):
                f = bm.faces.new((gv[si][ui], gv[si][ui + 1], gv[si + 1][ui + 1], gv[si + 1][ui]))
                for l, (du, ds) in zip(f.loops, ((0, 0), (1, 0), (1, 1), (0, 1))): l[uv].uv = ((ui + du) / 4, (si + ds) / 10)
        # side wings over the temples
        for sg in (1, -1):
            i = int(N * (0.19 if sg > 0 else 0.81)); p = at(i, 1.09, 0.004); o2 = ring[i] - C; o2 -= A * np.dot(o2, A); o2 /= np.linalg.norm(o2); r2 = np.cross(A, o2); gv = []
            for si in range(9):
                s = si / 8; hw = 0.016 * math.sin(math.pi * min(1, s * 1.2)) ** 0.7 * (1 - s ** 2.5) ** 0.6 if s < 1 else 0
                gv.append([bm.verts.new(tuple(p + r2 * u * (hw + 0.004 * (1 - s)) + A * (s * 0.046 - 0.003) + o2 * (0.004 * (1 - u * u) + 0.003))) for u in (-1, 0, 1)])
            for si in range(8):
                for ui in range(2):
                    f = bm.faces.new((gv[si][ui], gv[si][ui + 1], gv[si + 1][ui + 1], gv[si + 1][ui]))
                    for l, (du, ds) in zip(f.loops, ((0, 0), (1, 0), (1, 1), (0, 1))): l[uv].uv = ((ui + du) / 2, (si + ds) / 8)
    K.prop(rig, "head", name + "_CrownPlates", plates, plaque)
    def stones(which):
        def f(bm):
            for k, (h, r) in enumerate(walls):
                n = (12, 10, 8, 6)[k]
                for q in range(n):
                    if (q + k) % 2 != which: continue
                    i = int(round(q / n * N)); p = at(i, r, h); out = p - C; out -= A * np.dot(out, A); out /= np.linalg.norm(out)
                    _ball(bm, p + out * 0.0018, 0.0047 - k * 0.0006, u=10, v=6, rot=Vector(out).to_track_quat("Y", "Z").to_matrix().to_4x4() @ Matrix.Diagonal((1, 0.5, 1.25, 1)))
            if which == 0:
                p0 = at(0, 1.09, 0.004); out = ring[0] - C; out -= A * np.dot(out, A); out /= np.linalg.norm(out)
                _ball(bm, p0 + A * 0.022 + out * 0.010, 0.0085, u=12, v=7, rot=Vector(out).to_track_quat("Y", "Z").to_matrix().to_4x4() @ Matrix.Diagonal((0.85, 0.5, 1.3, 1)))
        return f
    K.prop(rig, "head", name + "_CrownRubies", stones(0), ruby); K.prop(rig, "head", name + "_CrownEmeralds", stones(1), emerald)
    return N, ring, C, A, at

def adorn(base, rig, hb, hd, tex, gold, ruby, emerald, feather):
    B = {b.name: b for b in rig.data.bones}; zn = B["neck_01"].head_local.z; zp = B["pelvis"].head_local.z; zs = B["upperarm_l"].head_local.z
    N, ring, C, A, at = kirita(rig, hb, hd, tex, "Krishna", gold, ruby, emerald)
    # the crown presses the long hair flat: under and above its rim the hair lies on the skull, and swells out again only below the band
    R = np.array(ring); Cn = np.array(C, np.float64); An = np.array(A, np.float64); rd = R - Cn; rh = rd @ An; rp = rd - np.outer(rh, An); rp /= np.linalg.norm(rp, axis=1)[:, None]
    for ob in [o for o in bpy.data.objects if o.type == "MESH" and "LongHair" in o.name]:
        iw = np.array(ob.matrix_world.inverted()); mw = np.array(ob.matrix_world)
        for v in ob.data.vertices:
            w3 = mw[:3, :3] @ np.array(v.co) + mw[:3, 3]; d = w3 - Cn; h = d @ An; pp = d - h * An; n = np.linalg.norm(pp)
            if n < 1e-6: continue
            k = int(np.argmax(rp @ (pp / n))); wgt = min(1.0, max(0.0, (h - rh[k] + 0.045) / 0.040)); wgt = wgt * wgt * (3 - 2 * wgt)
            if wgt <= 0: continue
            tgt, _ = hb.on_skull(w3, 0.0035); w3 = w3 + (np.array(tgt, np.float64) - w3) * wgt; v.co = Vector(iw[:3, :3] @ w3 + iw[:3, 3])
    # the peacock eye, set in the crown above the left temple
    def plume(bm):
        # three eyes fanned from one socket, each turned a different way, so the plume reads from the front, the side and behind
        i = int(N * 0.10); b0 = Vector(at(i, 1.0, 0.060)); o2 = ring[i] - C; o2 /= np.linalg.norm(o2); o2v = Vector(o2); Av = Vector(A); t0 = Vector(np.cross(A, o2)).normalized()
        uv = bm.loops.layers.uv.new("UVMap")
        for yaw, lean, ln in ((0.0, 0.0, 0.27), (0.60, 0.40, 0.215), (-0.60, -0.38, 0.21)):
            rt = (t0 * math.cos(yaw) + o2v * math.sin(yaw)) * 0.070; fw = (o2v * math.cos(yaw) - t0 * math.sin(yaw))
            up = (Av + o2v * 0.26 + Vector((0.06, 0, 0)) + t0 * lean).normalized() * ln
            NS, NU = 12, 6; gv = []
            for si in range(NS + 1):   # the shaft bows forward and the tip nods; the vane is cupped either side of the shaft, never a flat board
                q = si / NS; bend = fw * (0.020 * q * q + 0.030 * max(0.0, q - 0.55) ** 2 / 0.2); wd = 0.55 + 0.45 * math.sin(min(1.0, q * 1.25) * math.pi / 2)
                gv.append([bm.verts.new(b0 + rt * ((ui / NU * 2 - 1) * wd) + up * q + bend - fw * (0.011 * (ui / NU * 2 - 1) ** 2 * (0.3 + 0.7 * q))) for ui in range(NU + 1)])
            for si in range(NS):
                for ui in range(NU):
                    f = bm.faces.new((gv[si][ui], gv[si][ui + 1], gv[si + 1][ui + 1], gv[si + 1][ui]))
                    for l, c2 in zip(f.loops, ((ui / NU, si / NS), ((ui + 1) / NU, si / NS), ((ui + 1) / NU, (si + 1) / NS), (ui / NU, (si + 1) / NS))): l[uv].uv = (0.5 + (c2[0] - 0.5) * (0.55 + 0.45 * math.sin(min(1.0, c2[1] * 1.25) * math.pi / 2)), c2[1])
            # the shaft itself as a thin round quill, so it holds from edge-on
            rn = rt.normalized(); pr = None
            for si in range(NS * 5 // 8 + 1):
                q = si / NS; c0 = b0 + up * q + fw * (0.020 * q * q + 0.030 * max(0.0, q - 0.55) ** 2 / 0.2); r = 0.0016 * (1 - 0.7 * q / 0.63)
                cr = [bm.verts.new(c0 + (rn * math.cos(k * math.pi / 2) + fw * math.sin(k * math.pi / 2)) * r) for k in range(4)]
                if pr:
                    for k in range(4):
                        f = bm.faces.new((pr[k], pr[(k + 1) % 4], cr[(k + 1) % 4], cr[k]))
                        for l, vq in zip(f.loops, (q - 1 / NS, q - 1 / NS, q, q)): l[uv].uv = (0.5, vq)
                pr = cr
    K.prop(rig, "head", "Krishna_PeacockFeather", plume, feather)
    # ---- makara kundala: a ring through each lobe carrying a curled drop with a stone and a pearl
    co = hd.co; hv = co[hd.w > 0.5]; pearl = H.pbr("Krishna_Pearl", color=(0.86, 0.80, 0.70), rough=0.22)
    lobes = []
    for sg in (1, -1):
        s = hv[hv[:, 0] * sg > 0]; ear = s[np.abs(s[:, 0]) > np.abs(s[:, 0]).max() * 0.86]; ear = ear[ear[:, 2] < np.percentile(ear[:, 2], 12)]; lobes.append((sg, ear.mean(0).astype(np.float64)))
    def kundala(bm):
        for sg, p in lobes:
            X, Y, Zv = np.array([0, 1.0, 0]), np.array([0, 0, 1.0]), np.array([sg * 1.0, 0, 0]); c = p + np.array([sg * 0.004, 0, -0.012])
            _torus(bm, c, 0.010, 0.0022, X, Y, seg=18, tube=6)
            d = c + np.array([sg * 0.002, 0, -0.026]); _ball(bm, d, 0.013, sq=(0.45, 1.0, 1.15), u=12, v=7)                      # the makara body
            _torus(bm, d + np.array([0, -0.010, 0.006]), 0.0075, 0.0026, X, Y, seg=14, tube=6); _ball(bm, d + np.array([0, 0.011, 0.010]), 0.005, sq=(0.5, 1, 1.4), u=8, v=5)   # curled snout and crest
            for k in range(5): a = k / 4 * math.pi; _ball(bm, d + np.array([sg * 0.001, math.cos(a) * 0.013, -0.006 - math.sin(a) * 0.012]), 0.0024, u=6, v=4)
    K.prop(rig, "head", "Krishna_Kundala", kundala, gold)
    def kstone(bm):
        for sg, p in lobes: _ball(bm, p + np.array([sg * 0.0095, 0, -0.038]), 0.0058, sq=(0.5, 1, 1.15), u=10, v=6)
    K.prop(rig, "head", "Krishna_KundalaStones", kstone, emerald)
    def kpearl(bm):
        for sg, p in lobes: _ball(bm, p + np.array([sg * 0.006, 0, -0.060]), 0.0052, u=10, v=6)
    K.prop(rig, "head", "Krishna_KundalaPearls", kpearl, pearl)
    # ---- collar and garland: loops laid on the body, pushed out of the skin wherever they would sink into it
    from mathutils.bvhtree import BVHTree
    bm0 = bmesh.new(); bm0.from_mesh(base.data); body = BVHTree.FromBMesh(bm0); bm0.free()
    def lay(p, off):
        loc, nrm, _, dist = body.find_nearest(Vector(tuple(float(x) for x in p))); loc = np.array(loc[:]); nrm = np.array(nrm[:]); inside = np.dot(np.array(p) - loc, nrm) < 0
        t = (zs + 0.06 - loc[2]) / (zs + 0.06 - (zp + 0.06)); off = off + (0.020 if abs(loc[0] - (0.125 - 0.30 * t)) < 0.075 + 0.035 * t else 0.0)   # ride over the shoulder cloth
        return loc + nrm * off if (inside or dist < off) else np.array(p, np.float64)
    def loop(n, rx, back, front, drop, deep, off):
        out = []
        for i in range(n):
            a = 2 * math.pi * i / n; fr = max(0.0, math.cos(a))
            out.append(lay((math.sin(a) * rx, -0.030 - front * math.cos(a) * (1 if math.cos(a) > 0 else back / front) - 0.02 * fr ** 2, zn + 0.012 - drop * (1 + math.cos(a)) / 2 - deep * fr ** 3 + 0.015 * max(0, -math.cos(a))), off))
        return out
    col = loop(46, 0.074, 0.060, 0.080, 0.050, 0.030, 0.006)
    def collar(bm):
        for i, p in enumerate(col):
            _ball(bm, p, 0.0058, sq=(1, 0.6, 1), u=8, v=5)
            if math.cos(2 * math.pi * i / len(col)) > 0.25 and i % 2 == 0: _ball(bm, p + np.array([0, -0.003, -0.011]), 0.0036, sq=(1, 0.7, 1.5), u=6, v=4)
        k = col[0]; _torus(bm, k + np.array([0, -0.004, -0.027]), 0.014, 0.0035, (1, 0, 0), (0, 0, 1), seg=18, tube=6, squash=1.25)
    K.prop(rig, "spine_03", "Krishna_Necklace", collar, gold)
    K.prop(rig, "spine_03", "Krishna_Pendant", lambda bm: _ball(bm, col[0] + np.array([0, -0.006, -0.027]), 0.0125, sq=(1, 0.5, 1.28), u=12, v=7), ruby)
    gar = []          # the garland hangs in a long U from the shoulders to the waist, laid on whatever it meets from the front or the back
    for i in range(110):
        a = 2 * math.pi * i / 110; ca = math.cos(a); front = ca > -0.25; x = 0.108 * math.sin(a) * (1 - 0.25 * max(0, ca) ** 3); z = zn + 0.035 - 0.40 * ((1 + ca) / 2) ** 1.25 if front else zn + 0.035 - 0.05 * (-ca - 0.25)
        hit = body.ray_cast(Vector((x, -0.6 if front else 0.6, z)), Vector((0, 1 if front else -1, 0)))
        if hit[0] is None: continue
        t = (zs + 0.06 - z) / (zs + 0.06 - (zp + 0.06)); cl = 0.020 if abs(x - (0.125 - 0.30 * t)) < 0.075 + 0.035 * t else 0.0
        if front: gar.append(np.array(hit[0][:]) + np.array([0, -1.0 if front else 1.0, 0]) * (0.011 + cl * 0.7))
    rnd = np.random.default_rng(7)
    def flowers(which):
        def f(bm):
            for i, p in enumerate(gar):
                marigold = i % 7 in (3, 4)
                if marigold != which: continue
                for k in range(2 if marigold else 3):
                    q = p + rnd.normal(size=3) * (0.005 if marigold else 0.008); ax = Vector(rnd.normal(size=3) + np.array([0, -1.5, 0])).normalized(); R = ax.to_track_quat("Z", "Y").to_matrix().to_4x4()
                    if marigold:            # a ruffled pompom: rings of small petals round a domed heart
                        _ball(bm, q, 0.0085, sq=(1, 1, 0.7), u=8, v=5, rot=R)
                        for ring_r, n, h in ((0.0115, 11, -0.001), (0.0085, 9, 0.004), (0.0048, 6, 0.007)):
                            for j in range(n): a2 = j / n * 6.283 + ring_r * 400; _ball(bm, q + np.array((R @ Vector((math.cos(a2) * ring_r, math.sin(a2) * ring_r, h)))[:]), 0.0036, sq=(1, 1, 0.6), u=5, v=3, rot=R)
                    else:                   # jasmine: five pointed petals round a bud
                        _ball(bm, q, 0.0028, u=5, v=3)
                        for j in range(5): a2 = j / 5 * 6.283; _ball(bm, q + np.array((R @ Vector((math.cos(a2) * 0.0058, math.sin(a2) * 0.0058, 0.0012)))[:]), 0.0046, sq=(1.0, 0.45, 0.28), u=6, v=3, rot=R @ Matrix.Rotation(a2, 4, "Z"))
        return f
    jas = H.pbr("Krishna_Jasmine", color=(0.80, 0.76, 0.62), rough=0.7); mar = H.pbr("Krishna_Marigold", color=(0.78, 0.26, 0.02), rough=0.75)
    K.prop(rig, "spine_03", "Krishna_GarlandJasmine", flowers(False), jas); K.prop(rig, "spine_03", "Krishna_GarlandMarigold", flowers(True), mar)

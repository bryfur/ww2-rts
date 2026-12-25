"""Horses for a look from near by: one skin over the whole animal, with its muscles, instead of a barrel with legs put on.

    tools/assets/blender tools/assets/men/stud.py -- [horse] [heavy]     # moulds them again out of the rows of horse.py, into sewn/horse.npz and sewn/heavy.npz
The parts of horse.py are drawn finely, muscles and joints laid on, all of it melted into one skin (a voxel remesh), smoothed, and thinned to what one sees; how the fine
skin leans against that is kept as pictures. Both sides are alike and share their place on the page. Armies' herds: Herd, for men.py --near Horses."""
import functools, math, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
from kit import Mesh, V, unit, smooth, ring, loft, srgb, TAU
import kit
import horse as h
from horse import X, Y, Z, BODY, NECK_L, HEAD_R, HEAD_AT, HEAD_DIR, LEG_F, LEG_H, BARREL, CHEST, NECK, CREST, HEAD, TAIL, TIP, FRONT, HIND, FORE_J, HIND_J, JOINT
SEWN = os.path.join(here, 'sewn')
PIECES = ('body', 'head', 'fore', 'fore_in', 'hind', 'hind_in')


def through(table, at, column=0):
    """A table read between its rows along a smooth line (Catmull and Rom's)."""
    t = np.asarray(table, float)
    if t[0, column] > t[-1, column]:
        t = t[::-1]
    x, out = t[:, column], []
    for v in np.atleast_1d(at):
        i = int(np.clip(np.searchsorted(x, v) - 1, 0, len(x) - 2))
        k = (v - x[i]) / (x[i + 1] - x[i])
        a, b = t[i], t[i + 1]
        ma = (t[i + 1] - t[i - 1]) / (x[i + 1] - x[i - 1]) * (x[i + 1] - x[i]) if i > 0 else b - a
        mb = (t[i + 2] - t[i]) / (x[i + 2] - x[i]) * (x[i + 1] - x[i]) if i + 2 < len(x) else b - a
        out.append((2 * k**3 - 3 * k**2 + 1) * a + (k**3 - 2 * k**2 + k) * ma + (3 * k**2 - 2 * k**3) * b + (k**3 - k**2) * mb)
    return np.array(out)


def parts(heavy):
    """Closed shapes that overlap: (places, faces, weights per place as rows of (bone, bone, share))."""
    out = []
    wide, deep, thick = 1 + 0.20 * heavy, 1 + 0.06 * heavy, 1 + 0.30 * heavy

    def skin(rings, weight):
        n, k = len(rings[0]), len(rings)
        P = np.concatenate([np.concatenate(rings), [rings[0].mean(0), rings[-1].mean(0)]])
        F = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(k - 1) for j in range(n)]
        F += [(n * k, (j + 1) % n, j) for j in range(n)] + [(n * k + 1, (k - 1) * n + j, (k - 1) * n + (j + 1) % n) for j in range(n)]
        t = [(f[0], f[i], f[i + 1]) for f in F for i in range(1, len(f) - 1)]
        t = np.array(t)
        vol = np.einsum('ij,ij->', P[t[:, 0]] - P.mean(0), np.cross(P[t[:, 1]] - P.mean(0), P[t[:, 2]] - P.mean(0)))
        out.append((P, t if vol > 0 else t[:, ::-1], [weight(p) for p in P]))

    def egg(c, a, b_, d, weight, turn=0.0):
        """An ellipsoid: half axes along, across, up; turned about y by so many degrees."""
        t, r = math.radians(turn), []
        for u in np.linspace(-0.97, 0.97, 11):
            k = math.sqrt(1 - u * u)
            q = np.stack([np.full(16, u * a), np.cos(np.arange(16) * TAU / 16) * b_ * k, np.sin(np.arange(16) * TAU / 16) * d * k], 1)
            r.append(np.stack([q[:, 0] * math.cos(t) + q[:, 2] * math.sin(t), q[:, 1], -q[:, 0] * math.sin(t) + q[:, 2] * math.cos(t)], 1) + c)
        skin(r, weight)

    xs = np.linspace(BODY[0, 0], BODY[-1, 0], 44)
    rows = through(BODY, xs)
    skin([ring(V(x, 0, (a + b) / 2), Z, Y, max(0.02, (a - b) / 2 * deep), max(0.02, w * wide * 0.96), 40, power=2.15) for x, a, b, w in rows], h.body_w)
    ks = np.linspace(0, len(NECK_L) - 1, 22)
    t = np.array([[k, *a, *b, w] for k, (a, b, w) in enumerate(NECK_L)])
    names = [(CHEST, NECK, 0.65), (NECK, CREST, 0.8), (NECK, CREST, 0.35), (CREST, HEAD, 0.7), (CREST, HEAD, 0.4)]
    where = [through(t, k)[0] for k in ks]
    R = []
    for q in where:
        a, b, w = q[1:4], q[4:7], q[7]
        up, half = unit(a - b), np.linalg.norm(a - b) / 2 * (1 + 0.10 * heavy)
        r = ring((a + b) / 2, up, Y, half, w * (1 + 0.28 * heavy), 32, power=2.0)
        r[:, 1] *= 1 - 0.22 * np.clip(((r - (a + b) / 2) @ up) / half, 0, 1) ** 2         # narrower at the crest
        R.append(r)
    mids = np.array([(q[1:4] + q[4:7]) / 2 for q in where])

    def neck_w(p):
        k = ks[np.argmin(np.linalg.norm(mids - p * V(1, 0, 1), axis=1))]
        if k < 1.0:
            return (CHEST, NECK, float(0.65 * (1 - k) + 0.05)) if k < 0.75 else (NECK, CREST, 0.9)
        return (NECK, CREST, float(np.interp(k, [1, 2, 2.6], [0.8, 0.35, 0.0]))) if k < 2.6 else (CREST, HEAD, float(np.interp(k, [2.6, 3, 4], [1.0, 0.7, 0.3])))
    skin(R, neck_w)
    hu = np.cross(HEAD_DIR, Y) * -1
    hu = -hu if hu[2] < 0 else hu
    size = 0.92 + 0.08 * heavy
    on = (HEAD, HEAD, 1)
    R = []
    for x, a, b, off in through(np.array(HEAD_R), np.linspace(HEAD_R[0][0], HEAD_R[-1][0], 26)) * size:
        r = ring(HEAD_AT + HEAD_DIR * x + hu * off, hu, Y, a * (1 + 0.08 * heavy), b * 0.94 * (1 + 0.12 * heavy), 28, power=2.2)
        up = np.clip((r - HEAD_AT - HEAD_DIR * x - hu * off) @ hu / a, -1, 1)
        r[:, 1] *= 1 - 0.16 * np.clip(up, 0, 1) ** 2 - 0.10 * np.clip(-up, 0, 1) ** 2
        R.append(r)
    skin(R, lambda p: on)
    for s in (1, -1):
        m = V(1, s, 1)
        d, u = HEAD_DIR * size, hu * size
        egg((HEAD_AT + d * 0.165 - u * 0.055 + V(0, 0.050, 0)) * m, 0.088, 0.036, 0.072, lambda p: on, 53)         # the cheek
        egg((HEAD_AT + d * 0.130 + u * 0.062 + V(0, 0.062, 0)) * m, 0.034, 0.019, 0.017, lambda p: on, 53)         # the bone over the eye
        egg((HEAD_AT + d * 0.535 + u * 0.020 + V(0, 0.034, 0)) * m, 0.036, 0.020, 0.030, lambda p: on, 53)         # the nostril
        egg((HEAD_AT + d * 0.555 - u * 0.050) * m, 0.034, 0.030, 0.020, lambda p: on, 53)                           # the lower lip
        for front, rows, J in ((True, LEG_F, FORE_J), (False, LEG_H, HIND_J)):
            zs = np.concatenate([np.linspace(rows[0][0], 0.62, 18), np.linspace(0.60, 0.0, 40)])
            R = []
            for z, x, a, b_ in through(np.array(rows), zs):
                y = float(np.interp(z, [0.5, 0.95], [0.155, 0.155 + (0.030 if front else 0.045)])) * (1 + 0.12 * heavy)
                fur = 1 + 0.40 * heavy * float(smooth(0.05, 0.10, z) * smooth(0.30, 0.16, z))
                t_ = 1 + (thick - 1) * float(smooth(1.0, 0.80, z) * 0.6 + 0.4)
                R.append(ring(V(x, s * y, max(z, 0.0)), X, Y * s, max(0.012, a) * t_ * fur, max(0.012, b_) * t_ * fur, 20))
            k = int(s < 0)
            wt = lambda p, front=front, k=k: h.leg_w(p[2], front, k)
            skin(R, wt)
            y = 0.155 * (1 + 0.12 * heavy)
            if front:
                egg(V(0.50, s * (0.150 + 0.03 * heavy), 1.15), 0.135, 0.085 * wide, 0.20, wt, -28)       # shoulder
                egg(V(0.40, s * (y + 0.028), 0.95), 0.075, 0.055 * thick, 0.120, wt, 20)                  # the muscle behind it
                egg(V(0.435, s * (y + 0.010), 0.76), 0.052 * thick, 0.044 * thick, 0.130, wt)             # forearm
                egg(V(0.455, s * y, 0.478), 0.036 * thick, 0.041 * thick, 0.045, wt)                       # knee
                egg(V(0.392, s * y, 0.30), 0.011, 0.016, 0.130, wt)                                        # sinew
            else:
                egg(V(-0.50, s * (0.140 + 0.035 * heavy), 1.22), 0.235, 0.115 * wide, 0.200, wt, 14)     # croup
                egg(V(-0.42, s * (y + 0.040), 0.97), 0.130, 0.072 * wide, 0.170, wt, 24)                  # thigh
                egg(V(-0.52, s * (y + 0.018), 0.79), 0.066 * thick, 0.046 * thick, 0.130, wt, 34)         # gaskin
                egg(V(-0.682, s * y, 0.610), 0.026 * thick, 0.026, 0.050, wt, 16)                          # the point of the hock
                egg(V(-0.672, s * y, 0.33), 0.010, 0.015, 0.140, wt)
            fet = J[3]
            egg(V(fet[0] - 0.006, s * y, 0.168), 0.034 * thick, 0.031 * thick, 0.034, wt)                   # fetlock
        egg(V(0.30, s * 0.050, 1.478), 0.230, 0.050, 0.055, h.body_w, -7)                                   # beside the withers
    egg(HEAD_AT + V(-0.060, 0, -0.020), 0.085, 0.055 * (1 + 0.15 * heavy), 0.080, lambda p: (CREST, HEAD, 0.35), 40)     # the poll
    egg(V(-0.790, 0, 1.22), 0.075, 0.150 * wide, 0.190, h.body_w)                                              # the buttocks, round
    egg(V(0.70, 0, 1.13), 0.080, 0.105 * wide, 0.120, h.body_w)                                              # breast
    return out


def mould(name, heavy):
    import bpy
    from mathutils.kdtree import KDTree
    from mathutils import Vector
    import tailor
    from page import raster
    bpy.ops.wm.read_factory_settings(use_empty=True)
    ps = parts(heavy)
    P, F, W, n = [], [], [], 0
    for p, f, w in ps:
        P.append(p), F.append(f + n), W.extend(w)
        n += len(p)
    P, F = np.concatenate(P), np.concatenate(F)
    me = bpy.data.meshes.new('horse')
    me.from_pydata(P.tolist(), [], F.tolist())
    o = bpy.data.objects.new('horse', me)
    bpy.context.scene.collection.objects.link(o)
    r = o.modifiers.new('melt', 'REMESH')
    r.mode, r.voxel_size, r.adaptivity = 'VOXEL', 0.0105, 0.0
    s = o.modifiers.new('soft', 'SMOOTH')
    s.factor, s.iterations = 0.5, 9
    bpy.context.view_layer.update()
    take = lambda ob: bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))

    def read(m):
        m.calc_loop_triangles()
        p, nn = np.zeros(len(m.vertices) * 3, np.float32), np.zeros(len(m.vertices) * 3, np.float32)
        m.vertices.foreach_get('co', p), m.vertex_normals.foreach_get('vector', nn)
        return p.reshape(-1, 3).astype(float), np.array([t.vertices[:] for t in m.loop_triangles]), nn.reshape(-1, 3).astype(float)
    fine = take(o)
    fp, ff, fn = read(fine)
    print(name, 'fine:', len(fp), 'places')
    # Hollows and lines too small for the voxels: ribs, the shoulder blade, veins of the head
    q = bpy.data.objects.new('fine', fine)
    bpy.context.scene.collection.objects.link(q)
    d = q.modifiers.new('thin', 'DECIMATE')
    d.ratio, d.use_symmetry, d.symmetry_axis = 5600 / len(ff), True, 'Y'
    bpy.context.view_layer.update()
    lp, lf, ln = read(take(q))
    # The left half alone, its mirror image for the right
    c = lp[lf].mean(1)
    left = c[:, 1] > 0
    lf = lf[left]
    u, inv = np.unique(lf, return_inverse=True)
    lp, lf = lp[u], inv.reshape(-1, 3)
    lp[np.abs(lp[:, 1]) < 0.004, 1] = 0
    # Weights: those of the parts nearby, evened out
    tree = KDTree(len(P))
    for i, p in enumerate(P):
        tree.insert(Vector(p), i)
    tree.balance()
    w = np.zeros((len(lp), 23))
    for i, p in enumerate(lp):
        for _, j, dist in tree.find_n(Vector(p), 5):
            a, b, k = W[j]
            g = 1 / (dist + 0.004) ** 2
            w[i, a] += k * g
            w[i, b] += (1 - k) * g
    w /= w.sum(1, keepdims=True)
    cage = tailor.Cage(lp, np.c_[lf, lf[:, 2]], w)
    w = cage.smooth(w, 3, much=0.5)
    # Pieces of the pattern
    c, nn = lp[lf].mean(1), np.cross(lp[lf[:, 1]] - lp[lf[:, 0]], lp[lf[:, 2]] - lp[lf[:, 0]])
    x, y, z = c.T
    along = (c - HEAD_AT) @ HEAD_DIR
    kind = np.zeros(len(lf), int)
    kind[(along > 0.02) & (c[:, 0] > 1.02) & (z > 1.25)] = 1
    front = z < 0.93 + 0.35 * np.clip(x - 0.45, -0.2, 0.2)
    kind[(x > 0.1) & front & (x < 0.62)] = np.where(nn[:, 1] > 0, 2, 3)[(x > 0.1) & front & (x < 0.62)]
    back = z < 0.93 - 0.30 * np.clip(x + 0.45, -0.3, 0.3)
    kind[(x < -0.2) & back] = np.where(nn[:, 1] > 0, 4, 5)[(x < -0.2) & back]
    kind = tailor.whole(tailor.Cage(lp, np.c_[lf, lf[:, 2]], None), kind)
    side = (Z, X * -1, V(0, 0, 0))
    inner = (Z, X, V(0, 0, 0))
    quad = tailor.Cage(lp, np.c_[lf, lf[:, 2]], w)
    uv = tailor.flat(quad, kind, [side, side, side, inner, side, inner])[:, :3]
    # How the fine skin leans, seen from the coarse one: pictures in the coarse one's own pattern
    bt = bvh(fp, ff)
    out = dict(p=lp, f=lf, w=w, uv=uv, kind=kind)
    ln = corners3(lp, lf)
    for k in range(len(PIECES)):
        on = kind == k
        lo, hi = uv[on].reshape(-1, 2).min(0) - 0.006, uv[on].reshape(-1, 2).max(0) + 0.006
        W_, H_ = [int(v * 620) // 4 * 4 for v in hi - lo]
        (pp, n0), have = raster((uv[on] - lo) / (hi - lo), W_, H_, lp[lf[on]], ln[lf[on]])
        nf, dep = np.zeros((H_, W_, 3), np.float32), np.zeros((H_, W_), np.float32)
        for i, j in zip(*np.nonzero(have)):
            loc, no, face, dist = bt.find_nearest(Vector(pp[i, j]))
            t = ff[face]
            b_ = bary(np.array(loc), fp[t])
            nf[i, j] = b_ @ fn[t]
        out[f'lo{k}'], out[f'hi{k}'], out[f'n{k}'] = lo, hi, np.round(np.clip(nf, -1, 1) * 127).astype(np.int8)
    print(name, len(lf) * 2, 'triangles', [int((kind == k).sum()) for k in range(6)])
    np.savez_compressed(os.path.join(SEWN, name + '.npz'), **{k: v.astype(np.float32) if v.dtype == float else v for k, v in out.items()})


def bvh(p, f):
    from mathutils.bvhtree import BVHTree
    return BVHTree.FromPolygons(p.tolist(), f.tolist())


def bary(q, t):
    a, b, c = t
    v0, v1, v2 = b - a, c - a, q - a
    d00, d01, d11, d20, d21 = v0 @ v0, v0 @ v1, v1 @ v1, v2 @ v0, v2 @ v1
    d = d00 * d11 - d01 * d01 + 1e-18
    v, w = (d11 * d20 - d01 * d21) / d, (d00 * d21 - d01 * d20) / d
    return np.array([1 - v - w, v, w])


def corners3(p, f):
    """Smooth normals; along the middle they have no part to the side, since the other half follows there."""
    n = np.zeros_like(p)
    fn = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])
    for k in range(3):
        np.add.at(n, f[:, k], fn)
    n[np.abs(p[:, 1]) < 1e-6, 1] = 0
    return unit(n)


# ---- The herd on its page ----
import contextlib, zlib                         # noqa: E402
import mule, paint                              # noqa: E402
import wardrobe                                 # noqa: E402
from page import *                              # noqa: E402
from near import Skin                           # noqa: E402

COAT = 0.70                                     # how rough a horse's hair is: like leather
LIMIT_H = (9900, 2950, 880)


class Herd(wardrobe.Wardrobe):
    """Horses and mules of all armies, with saddle and harness."""
    def __init__(self, some):
        t = lambda c: srgb(c) / 0.8
        self.looks_ = some
        self.main = dict(coat=t('#6b6e63'), collar=(t('#5f656b'), ''), legs=t('#6b6e63'), boots=('low', t('#5a4331'), None), belt=None, leather=t('#5d4331'), canvas=t('#7a7560'), tin=t('#565b52'), felt=t('#5f656b'), hat=('', t('#565b52')))
        self.now, self.thinned, self.garments, self.colour, self.skins = None, {}, {}, {}, ()
        self.breed = {n: dict(np.load(os.path.join(SEWN, n + '.npz'))) for n in ('horse', 'heavy')}
        for px in range(1300, 500, -50):
            page = self.page = Page()
            for n, d in self.breed.items():
                for k, name in enumerate(PIECES):
                    w = (d[f'hi{k}'] - d[f'lo{k}']) * px * (1.9 if name == 'head' else 1.0)
                    page.want(f'{n}.{name}', *w)
            for n, wh in dict(mane=(512, 256), tail=(384, 512), ear=(96, 96), hoof=(192, 96), leather=(320, 320), strap=(128, 512), canvas=(384, 384), cloth=(384, 384), pouch=(320, 224), steel=(192, 192), wood=(512, 192), straw=(256, 256), plain=(32, 32)).items():
                page.want(n, *wh)
            if page.layout():
                break
        self.C, self.px = page.charts, px
        self.round_ = {n: self.barrel(d) for n, d in self.breed.items()}

    @staticmethod
    def barrel(d):
        """How far the skin stands from a line through the trunk, by place along it and angle from the top."""
        p = np.concatenate([d['p'], d['p'] * V(1, -1, 1)])
        w = np.concatenate([d['w'], d['w']])
        p = p[(w[:, [BARREL, CHEST]].sum(1) > 0.3) & (np.abs(p[:, 0]) < 0.75)]
        xs, an = np.linspace(-0.70, 0.62, 45), np.linspace(-math.pi, math.pi, 49)
        r, a, g = np.hypot(p[:, 1], p[:, 2] - 1.17), np.arctan2(p[:, 1], p[:, 2] - 1.17), np.zeros((45, 49))
        for i, x in enumerate(xs):
            for j, b in enumerate(an):
                e = np.abs((a - b + math.pi) % TAU - math.pi)
                k = np.exp(-((p[:, 0] - x) / 0.035) ** 2 - (e / 0.12) ** 2) + 1e-12
                g[i, j] = (k * r).sum() / k.sum()

        def at(x, t):
            u, v = np.clip((x + 0.70) / 1.32 * 44, 0, 43.999), ((t + math.pi) % TAU) / TAU * 47.999
            i, j = int(u), int(v)
            return (g[i, j] * (1 - v + j) + g[i, j + 1] * (v - j)) * (1 - u + i) + (g[i + 1, j] * (1 - v + j) + g[i + 1, j + 1] * (v - j)) * (u - i)
        return at

    # ---- painting
    PAINT = 'horses 1'

    def paint(self):
        P = self.page
        P.nominal['plain'] = V(0.8, 0.8, 0.8)
        for m, (n, d) in enumerate(self.breed.items()):
            normal = corners3(d['p'], d['f'])
            for k, name in enumerate(PIECES):
                c, lo, hi, on = P.charts[f'{n}.{name}'], d[f'lo{k}'], d[f'hi{k}'], d['kind'] == k
                s = P.sheet(f'{n}.{name}', hi[0] - lo[0], hi[1] - lo[1], rgb=V(0.30, 0.30, 0.30), rough=COAT, seed=600 + 10 * m + k, x0=lo[0], z0=lo[1])
                pic = d[f'n{k}'].astype(np.float32) / 127
                i, j = (np.arange(c.h) + 0.5) / c.h * pic.shape[0] - 0.5, (np.arange(c.w) + 0.5) / c.w * pic.shape[1] - 0.5
                i0, j0 = np.clip(i.astype(int), 0, pic.shape[0] - 2), np.clip(j.astype(int), 0, pic.shape[1] - 2)
                fi, fj = np.clip(i - i0, 0, 1)[:, None, None], np.clip(j - j0, 0, 1)[None, :, None]
                pic = (pic[i0][:, j0] * (1 - fj) + pic[i0][:, j0 + 1] * fj) * (1 - fi) + (pic[i0 + 1][:, j0] * (1 - fj) + pic[i0 + 1][:, j0 + 1] * fj) * fi
                q = (d['uv'][on] - lo) / (hi - lo)
                (at,), have = raster(q, c.w, c.h, d['p'][d['f'][on]])
                have &= np.linalg.norm(pic, axis=-1) > 0.3
                s.turn = leaning(d['p'], normal, q, d['f'][on], c.w, c.h, np.where(have[..., None], pic, [0, 1, 0])) * have[..., None]
                self.hair(s, at, name, n == 'heavy')
        for n, wide, high in (('mane', 0.8, 0.30), ('tail', 0.30, 0.85)):
            s = P.sheet(n, wide, high, rgb=V(0.25, 0.25, 0.25), rough=COAT, seed=640)
            g = s.noise(0.010, 3, 4, (1.6, 0.10)) if n == 'mane' else s.noise(0.008, 3, 4, (1.4, 0.06))
            s.rgb *= (0.85 + 0.75 * g)[..., None]
            s.height += 2.0 * g
        s = P.sheet('ear', 0.1, 0.1, rgb=V(0.30, 0.30, 0.30), rough=COAT, seed=641)
        s.rgb *= (1 - 0.6 * np.exp(-(s.x / 0.022) ** 2))[..., None]
        s = P.sheet('hoof', 0.3, 0.10, rgb=V(0.10, 0.085, 0.070), rough=0.72, seed=642)
        s.height += 0.5 * np.sin(s.z * TAU / 0.012) + 0.3 * s.noise(0.01, 3)
        s.lay(np.clip(0.5 + 0.5 * s.noise(0.02, 4), 0, 0.8), V(0.15, 0.118, 0.078), 0.9)
        self.tack(old(self.main['leather']), old(self.main['canvas']))

    def tack(self, leather, canvas):
        P = self.page
        s = P.sheet('leather', 0.30, 0.30, rgb=leather, rough=LEATHER, seed=650)
        self.hide(s)
        s = P.sheet('strap', 0.040, 0.42, rgb=leather, rough=LEATHER, seed=651)
        self.hide(s)
        s.height -= 0.5 * np.exp(-(np.abs(np.abs(s.x) - 0.016) / 0.0012) ** 2)
        s = P.sheet('canvas', 0.40, 0.40, rgb=canvas, rough=CANVAS, seed=652)
        s.wear(0.12), s.weave(0.09, False)
        s.height += 2.0 * s.noise(0.06, 7, 3)
        s = P.sheet('cloth', 0.60, 0.60, rgb=old(self.main['coat']), rough=WOOL, seed=653)
        s.wear(), s.weave()
        s.height += 2.0 * s.noise(0.09, 7, 3)
        d = np.abs(s.box(0, s.z0 + 0.02, s.z0 + s.high - 0.02, s.wide - 0.04, 0.03))
        s.stitch(-0.27, s.z0 + 0.03, 0.27, s.z0 + 0.03)
        s = P.sheet('pouch', 0.30, 0.20, rgb=leather, rough=LEATHER, seed=654, z0=-0.20)
        self.hide(s, 1.2)
        s.height += 1.6 * smooth(-0.001, 0.001, s.z + 0.075)
        s.rgb *= (1 - 0.5 * np.exp(-((s.z + 0.0765) / 0.002) ** 2))[..., None]
        for x in (-0.06, 0.06):
            s.shape(np.maximum(np.abs(s.x - x) - 0.009, np.abs(s.z + 0.10) - 0.075), 1.6, 0.0012, 0.4)
        s = P.sheet('steel', 0.20, 0.20, rgb=srgb('#5a5c5e'), rough=STEEL, seed=655)
        self.scratched(s, V(0.12, 0.07, 0.04))
        s = P.sheet('wood', 0.75, 0.16, rgb=srgb('#5b4732'), rough=0.72, seed=656)
        n = s.noise(0.010, 3, 4, (0.05, 2.2))
        s.rgb *= (1 + 0.35 * n)[..., None]
        s.height += 0.3 * n
        s = P.sheet('straw', 0.30, 0.30, rgb=srgb('#8f7d4c'), rough=CANVAS, seed=657)
        n = s.noise(0.006, 3, 4, (0.3, 2.5)) + s.noise(0.006, 4, 4, (2.5, 0.3))
        s.rgb *= (1 + 0.5 * n)[..., None]
        s.height += 2.0 * n
        P.sheet('plain', 0.02, 0.02, rgb=V(0.8, 0.8, 0.8), rough=WOOL, seed=658)

    def hair(self, s, at, name, heavy):
        """Short hair, lines of muscle, ribs and veins; dust below and along the back."""
        x, y, z = at[..., 0], np.abs(at[..., 1]), at[..., 2]
        g = lambda d, w: np.exp(-(d / w) ** 2)
        s.rgb *= (1 + 0.10 * s.noise(0.16, 3) + 0.07 * s.noise(0.02, 4) + 0.05 * s.noise(0.004, 5, 2, (0.5, 2.0)))[..., None]
        s.height += 0.10 * s.noise(0.004, 6, 2, (0.5, 2.0)) + 1.0 * s.noise(0.05, 7, 2)
        if name == 'body':
            rib = np.cos((x + 0.12 * (1.4 - z)) * TAU / 0.058) * g(x + 0.05, 0.22) * g(z - 1.13, 0.17)
            s.height += 0.9 * rib
            s.rgb *= (1 + 0.035 * rib)[..., None]
            blade = np.abs((x - 0.40) - 0.55 * (z - 1.20))
            s.height -= 1.8 * g(blade - 0.0, 0.014) * smooth(0.98, 1.08, z) * smooth(1.48, 1.38, z)
            flank = np.abs((x + 0.27) - 0.45 * (z - 1.05))
            s.rgb *= (1 - 0.12 * g(flank, 0.05) * g(z - 1.12, 0.16))[..., None]
            s.rgb *= (0.80 + 0.20 * smooth(0.84, 1.02, z))[..., None]
            s.lay(np.clip(smooth(1.42, 1.52, z) * (x < 0.4) * 0.20 + smooth(1.0, 0.84, z) * 0.22, 0, 1) * (0.6 + 0.6 * s.noise(0.07, 8)), V(0.24, 0.20, 0.145), 0.85)
        if name == 'head':
            a, u = (at - HEAD_AT) @ HEAD_DIR, (at - HEAD_AT) @ (V(0.80, 0, 0.60))
            eye = np.hypot((a - 0.150) / 0.021, (u - 0.045) / 0.0145)
            s.rgb *= (1 - 0.55 * g(eye - 1.15, 0.35))[..., None]
            s.height += 1.8 * g(eye - 1.35, 0.25) - 1.0 * (eye < 1)
            k = smooth(1.05, 0.95, eye)
            s.rgb = s.rgb * (1 - k[..., None]) + V(0.018, 0.012, 0.009) * k[..., None]
            s.rough = s.rough * (1 - k) + 0.50 * k
            s.rgb += 0.55 * smooth(1.0, 0.4, np.hypot((a - 0.146) / 0.0035, (u - 0.050) / 0.0030))[..., None]
            nos = np.hypot((a - 0.555) / 0.017, (u - 0.022) / 0.026)
            s.rgb *= (1 - 0.88 * smooth(1.15, 0.75, nos))[..., None]
            s.height -= 3.0 * smooth(1.2, 0.7, nos)
            s.rgb *= (1 - 0.6 * g(u + 0.034, 0.0032) * smooth(0.44, 0.48, a))[..., None]            # the mouth
            s.rgb *= (1 - 0.42 * smooth(0.44, 0.54, a))[..., None]                                     # the dark muzzle
            s.rgb *= (1 - 0.18 * g(u + 0.03 + 0.25 * (a - 0.2), 0.012) * g(a - 0.30, 0.12))[..., None]
            for w in (0.0, 0.018):                                                                     # veins
                s.height += 0.8 * g(u - 0.020 + 0.30 * (a - 0.32) - w, 0.0035) * g(a - 0.34, 0.07)
        if name.startswith(('fore', 'hind')):
            k = smooth(0.076, 0.066, z)
            s.rgb = s.rgb * (1 - k[..., None]) + V(0.115, 0.095, 0.078) * (1 + 0.15 * np.sin(z * TAU / 0.012))[..., None] * k[..., None]
            s.height += 0.4 * np.sin(z * TAU / 0.011) * k
            s.height -= 0.9 * g(z - 0.30, 0.13) * g((x - (0.405 if name[0] == 'f' else -0.655)), 0.006)
            s.rgb *= (1 - 0.16 * g(z - (0.475 if name[0] == 'f' else 0.60), 0.03))[..., None]
            s.lay(np.clip(smooth(0.42, 0.05, z + 0.12 * s.noise(0.05, 8)) * 0.42 * (0.6 + 0.8 * s.noise(0.02, 9)), 0, 1), V(0.15, 0.118, 0.078), 0.9)

    # ---- the animal
    def coat(self, m, q, body, points, mane, heavy=0.0, mule=False):
        self.now.breed = name = 'heavy' if heavy > 0.5 else 'horse'
        d = self.breed[name]
        if ('whole', name) not in self.thinned:
            uv = np.zeros_like(d['uv'])
            for k, piece in enumerate(PIECES):
                on = d['kind'] == k
                t = (d['uv'][on] - d[f'lo{k}']) / (d[f'hi{k}'] - d[f'lo{k}'])
                uv[on] = self.C[f'{name}.{piece}'].at(t[..., 0], t[..., 1])
            n, mid = len(d['p']), np.abs(d['p'][:, 1]) < 1e-6
            other = np.where(mid, np.arange(n), n + np.cumsum(~mid) - 1)
            swap = np.arange(23)
            swap[7:11], swap[11:15], swap[15:19], swap[19:23] = np.arange(11, 15), np.arange(7, 11), np.arange(19, 23), np.arange(15, 19)
            p = np.concatenate([d['p'], (d['p'] * V(1, -1, 1))[~mid]]).astype(float)
            w = np.concatenate([d['w'], d['w'][~mid][:, swap]]).astype(float)
            w[:n][mid] = (w[:n][mid] + w[:n][mid][:, swap]) / 2
            self.thinned['whole', name] = Skin(p, np.concatenate([d['f'], other[d['f']][:, ::-1]]), np.concatenate([uv, uv[:, ::-1]]), w)
        room = {0: 5600, 1: 1700, 2: 560}[q]
        if (q, name) not in self.thinned:
            self.thinned[q, name] = self.thinned['whole', name].thin(room)
        t = self.thinned[q, name]
        c = t.p[t.f].reshape(-1, 3)[:, 2]
        k = smooth(0.66, 0.42, c)[:, None]
        corner = (np.asarray(body) * (1 - k) + np.asarray(points) * k).reshape(-1, 3, 3).mean(1)
        s = Skin(t.p, t.f, t.uv, (t.b0, t.b1, t.s), 'horse')
        s.into(m, tint=corner)
        self.hairy(m, q, mane, body, heavy, mule)

    def hairy(self, m, q, mane, body, heavy, mule):
        """Ears, mane, forelock and tail."""
        C, on = self.C, (HEAD, HEAD, 1)
        m.kind = 'horse'
        if q < 2:
            high, wide = (0.235, 0.034) if mule else (0.135, 0.030)
            for s in (1, -1):
                e, up = HEAD_AT + V(-0.015, s * 0.046, 0.040), unit(V(0.10, s * 0.22, 1))
                f = unit(V(0.75, s * 0.65, 0))
                R = []
                for t, w, deep in ((0, 0.8, 0.8), (0.35, 1.0, 0.7), (0.7, 0.72, 0.5), (1.0, 0.10, 0.1)) if q == 0 else ((0, 0.9, 0.8), (0.4, 1.0, 0.7), (1.0, 0.1, 0.1)):
                    r = ring(e + up * high * t + f * 0.012 * t * t, f, unit(np.cross(up, f)), wide * w * 0.55, wide * w, 8 if q == 0 else 4)
                    a = (r - r.mean(0)) @ f
                    R.append(r - np.outer(np.clip(a, 0, 1) * 1.25 * (t < 0.95), f))        # open before
                loft(m, R, C['ear'], body, on, (False, True), us=np.linspace(0, 1, len(R[0]) + 1), crease=60)
        if q < 2:
            n, k = (15, 5) if q == 0 else (6, 3)
            t = np.array([[i, *a] for i, (a, _, _) in enumerate(NECK_L)])
            rnd = np.random.default_rng(zlib.crc32(repr(np.round(mane, 3)).encode()))
            P, U, W = [], [], []
            for i in range(n):
                u = i / (n - 1) * 4
                c = through(t, u)[0][1:]
                half = float(np.interp(u, range(5), [b[2] for b in NECK_L])) * (1 + 0.28 * heavy)
                w = (CHEST, NECK, float(np.interp(u, [0, 1], [0.6, 0.0]))) if u < 1 else (NECK, CREST, float(np.interp(u, [1, 2, 2.6], [0.85, 0.35, 0.0]))) if u < 2.6 else (CREST, HEAD, float(np.interp(u, [2.6, 4], [1.0, 0.35])))
                long_ = (0.0 if mule else (0.17 + 0.07 * heavy) * (0.80 + 0.35 * rnd.random()) * (0.75 + 0.25 * math.sin(math.pi * (i + 1) / (n + 1))))
                for j in range(k):
                    v = j / (k - 1)
                    if mule:
                        q_ = c + V(-0.02 * v, 0.014 * (1 - 2 * v) * (1 - abs(1 - 2 * v)), -0.012 + 0.060 * math.sin(math.pi * v))
                    else:                       # over the crest and down the right side
                        side = half * 0.80 * min(1.0, v * 2.4) + 0.018 * math.sin(math.pi * v)
                        q_ = c + V(0.02 * v, 0.022 * (1 - v * 4) if v < 0.25 else -side, 0.012 * (1 - v * 4) + 0.012 if v < 0.25 else 0.012 - long_ * 1.25 * (v - 0.12))
                    P.append(q_), U.append((u / 4, 1 - v)), W.append(w)
            U = np.array(U)
            F = [(i * k + j, i * k + j + 1, (i + 1) * k + j + 1, (i + 1) * k + j) for i in range(n - 1) for j in range(k - 1)]
            p = np.array(P)
            f = F[len(F) // 2]
            if np.cross(p[f[1]] - p[f[0]], p[f[2]] - p[f[0]]) @ V(0, -1, 0.4) < 0:
                F = [f[::-1] for f in F]
            m.add(P, C['mane'].at(U[:, 0], U[:, 1]), F, mane, W, 80, close=False)
            if not mule and q == 0:
                path_ = [HEAD_AT + V(-0.03, 0, 0.078), HEAD_AT + V(0.050, 0, 0.066), HEAD_AT + V(0.110, -0.006, 0.000), HEAD_AT + V(0.165, -0.012, -0.095)]
                kit.path(m, path_, [(0.040, 0.016), (0.044, 0.018), (0.034, 0.014), (0.010, 0.005)], 6, C['mane'].part(0, 0.4, 0, 1), mane, on)
        n, k = {0: (12, 9), 1: (5, 5), 2: (3, 3)}[q]
        line = np.array([(0, -0.785, 1.435, 0.030, 0.030), (0.08, -0.840, 1.415, 0.036, 0.036), (0.25, -0.905, 1.27, 0.052, 0.044), (0.5, -0.915, 1.02, 0.070, 0.052), (0.8, -0.895, 0.72, 0.056, 0.040), (1.0, -0.880, 0.54, 0.014, 0.010)])
        if mule:
            line[:, 3:] *= np.array([0.8, 0.6, 0.45, 0.45, 0.9, 1.0])[:, None]
        rows_ = through(line, np.linspace(0, 1, n))
        w = lambda t: (BARREL, TAIL, 0.3) if t < 0.05 else (TAIL, TIP, float(np.interp(t, [0.05, 0.35, 0.7], [1.0, 0.8, 0.0])))
        kit.path(m, [V(x, 0, z) for _, x, z, _, _ in rows_], [(a, b_) for *_, a, b_ in rows_], k, C['tail'], mane, [w(r[0]) for r in rows_], (False, True), up=X)

    def over(self, x, angle, off=0.0, heavy=0.0):
        """horse.over() on this skin."""
        a, f = math.radians(angle), self.round_[self.now.breed]
        at = lambda x_, t: V(x_, math.sin(t) * f(x_, t), 1.17 + math.cos(t) * f(x_, t))
        n = unit(np.cross(at(x + 0.03, a) - at(x - 0.03, a), at(x, a + 0.12) - at(x, a - 0.12)))
        if n @ (at(x, a) - V(x, 0, 1.17)) < 0:
            n = -n
        return at(x, a) + n * (off + 0.006), n

    def saddle(self, m, q, *a, seat=h.saddle, **k):
        since = len(m.p)
        seat(m, q, *a, **k)
        if q < 2:                               # the back of this one is higher where the seat lies
            m.p[since + 1] = m.p[since + 1] + V(0, 0, self.round_[self.now.breed](-0.05, 0.0) + 1.17 - 1.478 + 0.012)

    def dress_(self, f, name, i, q):
        self.now = type('Now', (), dict(breed='horse'))()
        charts = dict(paint.C)
        swap = [(h, 'coat', self.coat), (h, 'over', self.over), (h, 'saddle', self.saddle), (mule, 'coat', self.coat), (mule, 'over', self.over)]
        kept = [(o, k, getattr(o, k)) for o, k, _ in swap]
        paint.C.update(self.C)
        for o, k, g in swap:
            setattr(o, k, g)
        try:
            m = f(q)
        finally:
            for o, k, g in kept:
                setattr(o, k, g)
            paint.C.clear(), paint.C.update(charts)
        return self.reckon(m)


NAMES = [n for n in h.LOOKS if n.startswith(('Horse', 'Mule'))]
old = wardrobe.old


if __name__ == '__main__':
    args = [a for a in (sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []) if a[0] != '-']
    for n, heavy in (('horse', 0.0), ('heavy', 1.0)):
        if not args or n in args:
            mould(n, heavy)

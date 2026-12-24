"""The men as one sees them from near by: a body under clothes that were let fall (anatomy.py, tailor.py), a face of his own, his things on the belt.

LEVELS 0 to 2 of a man are built here, 3 and 4 (from half a kilometre on) by dress.py as before. A Wardrobe is what an army has: one page of 2048 x 2048
(page.py) with its cloth, skins, leather and steel already in their colours, and the shapes cut to it."""
import functools, math, os
import numpy as np
import kit
from kit import Mesh, V, unit, smooth, ring, loft, path, tube, box, ribbon, srgb, TAU, Chart
import body as b
import faces, tailor
from page import *
from skel import *

X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)
WHITE = V(1, 1, 1)
PX = 1450                                       # texels of cloth a metre, at 4096


# ---- Meshes ----
def corners(p, f):
    """Smooth normals of the places of a mesh of faces of four (or three)."""
    n = np.zeros_like(p)
    fn = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]]) if f.shape[1] == 3 else np.cross(p[f[:, 2]] - p[f[:, 0]], p[f[:, 3]] - p[f[:, 1]])
    for k in range(f.shape[1]):
        np.add.at(n, f[:, k], fn)
    return unit(n)


def halves(f):
    """Faces of four as two triangles each; and which corners they take."""
    pick = np.array([[0, 1, 2], [0, 2, 3]])
    t = f[:, pick].reshape(-1, 3)
    good = (t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])
    return t, good, lambda a: a[:, pick].reshape(-1, 3, a.shape[-1])


class Skin:
    """A part of a man: triangles with places on the page for their corners, what holds them, and thinner copies for the coarser levels."""
    def __init__(self, p, f, uv, w, kind='cloth', tint=WHITE):
        self.p, self.f, self.uv, self.kind, self.tint = p, f, uv, kind, tint
        self.b0, self.b1, self.s = w if isinstance(w, tuple) else tailor.two(w)

    def thin(self, count):
        """As many triangles as are asked for, by Blender's collapsing of edges; the outline of the pieces of the pattern stays."""
        if len(self.f) <= count:
            return self
        import bpy
        me = bpy.data.meshes.new('thin')
        me.from_pydata(self.p.tolist(), [], self.f.tolist())
        me.uv_layers.new(name='uv').data.foreach_set('uv', self.uv.astype(np.float32).ravel())
        o = bpy.data.objects.new('thin', me)
        bpy.context.scene.collection.objects.link(o)
        m = o.modifiers.new('d', 'DECIMATE')
        m.ratio = count / len(self.f)
        bpy.context.view_layer.update()
        e = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        e.calc_loop_triangles()
        p = np.zeros(len(e.vertices) * 3, np.float32)
        e.vertices.foreach_get('co', p)
        p = p.reshape(-1, 3).astype(float)
        uv = np.zeros(len(e.loops) * 2, np.float32)
        e.uv_layers['uv'].data.foreach_get('uv', uv)
        f = np.array([t.vertices[:] for t in e.loop_triangles])
        l = np.array([t.loops[:] for t in e.loop_triangles])
        near = np.array([np.argmin(((self.p - q) ** 2).sum(1)) for q in p])
        uv = uv.reshape(-1, 2)[l].astype(float)
        bpy.data.objects.remove(o), bpy.data.meshes.remove(me), bpy.data.meshes.remove(e)
        return Skin(p, f, uv, (self.b0[near], self.b1[near], self.s[near]), self.kind, self.tint)

    def into(self, m, crease=180.0, tint=None):
        key = np.concatenate([np.repeat(self.f.ravel()[:, None], 1, 1).astype(float), np.round(self.uv.reshape(-1, 2) * 1e5)], 1)
        _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True)
        v = self.f.ravel()[first]
        m.kind = self.kind
        m.add(self.p[v], self.uv.reshape(-1, 2)[first], inv.reshape(-1, 3), self.tint if tint is None else tint, list(zip(self.b0[v], self.b1[v], self.s[v])), crease, close=False)


# ---- Clothes ----
def box_of(uv):
    q = uv.reshape(-1, 2)
    return q.min(0) - 0.004, q.max(0) + 0.004


class Garment:
    SOFT = {('jacket', 0): 0.55, ('jacket', 1): 0.6}         # heavy wool lies in fewer and softer folds on breast and back than what the falling gives
    """What tailor.py let fall, its pieces on the page, and how its folds lean against the coarser shape one sees."""
    def __init__(self, name, page):
        self.name, self.page, self.d = name, page, tailor.sewn(name)
        self.n = int(self.d['piece'].max()) + 1
        self.box = {}
        for k in range(self.n):
            lo, hi = box_of(self.d['uv'][self.d['piece'] == k])
            self.box[k] = lo, hi
            page.want(f'{name}{k}', (hi[0] - lo[0]) * PX, (hi[1] - lo[1]) * PX)
        c = tailor.Cage(self.d['cage_p'], self.d['cage_f'], self.d['cage_w'])
        self.fine_p = self.d['p']
        fine = tailor.Cage(self.fine_p, self.d['f'], self.d['w'])
        self.fine_n = fine.normals()
        self.p = fine.smooth(self.fine_p, 3, much=0.4)[:len(c.p)]
        self.f, self.w = c.f, c.w
        self.normal, self.keep = corners(self.p, self.f), np.ones(len(self.f), bool)
        soft = fine.smooth(self.fine_p, 10, much=0.5)
        self.hollow = np.clip(((self.fine_p - soft) * self.fine_n).sum(1) * 1000, -6, 6)
        z, y = self.fine_p[:, 2], np.abs(self.fine_p[:, 1])
        self.dark = 1 - 0.7 * np.exp(-(y / 0.040) ** 2) * smooth(0.62, 0.78, z) if name.startswith('trousers') else np.ones(len(z))        # no light comes between the legs

    def on_page(self, uv, piece):
        out = np.zeros_like(uv)
        for k in range(self.n):
            c, (lo, hi) = self.page.charts[f'{self.name}{k}'], self.box[k]
            q = (uv[piece == k] - lo) / (hi - lo)
            out[piece == k] = c.at(q[..., 0], q[..., 1])
        return out

    def sheets(self, rgb, seed):
        """Bare cloth for each piece, with the folds in it."""
        out = []
        uv, piece = self.d['uv'], self.d['piece']
        fu, fp = uv, piece
        for _ in range(tailor.FINE):            # as tailor.subdivide() parts the faces
            mid = (fu + np.roll(fu, -1, 1)) / 2
            cen = fu.mean(1)
            fu = np.concatenate([np.stack([fu[:, k], mid[:, k], cen, mid[:, k - 1]], 1) for k in range(4)])
            fp = np.tile(fp, 4)
        T, good, pick = halves(self.d['f'])
        U = pick(fu)
        t, g2, p2 = halves(self.f)
        u2 = p2(uv)
        for k in range(self.n):
            (lo, hi), c = self.box[k], self.page.charts[f'{self.name}{k}']
            on = good & np.repeat(fp == k, 2)
            s = self.page.sheet(f'{self.name}{k}', hi[0] - lo[0], hi[1] - lo[1], rgb=rgb, seed=seed + k, x0=lo[0], z0=lo[1])
            q = (U[on] - lo) / (hi - lo)
            (n, h, dark), _ = raster(q, c.w, c.h, self.fine_n[T[on]], self.hollow[T[on]][..., None], self.dark[T[on]][..., None])
            a = g2 & np.repeat((piece == k) & self.keep, 2)
            s.turn = leaning(self.p, self.normal, (u2[a] - lo) / (hi - lo), t[a], c.w, c.h, n) * self.SOFT.get((self.name, k), 0.9)
            s.wear(), s.weave()
            s.rgb *= np.clip(1 + 0.10 * np.clip(h, -5, 2.0), 0.5, 1.2) * dark
            s.fold = h[..., 0]
            out.append(s)
        return out

    def skin(self, stout=0.0, keep=None, sleeve=None):
        p = self.p + self.normal * stout
        t, good, pick = halves(self.f)
        uv = self.on_page(self.d['uv'], self.d['piece'])
        good = good & (np.repeat(keep(self.p[self.f].mean(1)), 2) if keep else True) & np.repeat(self.keep, 2)
        return Skin(p, t[good], pick(uv)[good], self.w)


def girdle(p, w):
    """How far a jacket stands from the upright through the hips, by angle and height."""
    arm = w[:, [UPPER, FORE, HAND, UPPER + 4, FORE + 4, HAND + 4]].sum(1)
    q = p[arm < 0.35]
    phi, r = np.arctan2(q[:, 1], q[:, 0]), np.hypot(q[:, 0], q[:, 1])
    zs, ph = np.linspace(0.74, 1.49, 51), np.linspace(-math.pi, math.pi, 73)
    grid = np.zeros((51, 73))
    for i, z in enumerate(zs):
        for j, a in enumerate(ph):
            d = np.abs((phi - a + math.pi) % TAU - math.pi)
            k = np.exp(-(d / 0.07) ** 2 - ((q[:, 2] - z) / 0.010) ** 2)
            grid[i, j] = (k * r).sum() / max(k.sum(), 1e-9) if k.sum() > 1e-4 else np.nan
    for i in range(51):
        bad = np.isnan(grid[i])
        if bad.all():
            grid[i] = grid[i - 1]
        elif bad.any():
            grid[i, bad] = np.interp(ph[bad], ph[~bad], grid[i, ~bad])

    def at(phis, z):
        y = np.clip((z - zs[0]) / (zs[-1] - zs[0]) * 50, 0, 49.999)
        x = ((np.asarray(phis) + math.pi) % TAU) / TAU * 72
        i, j = int(y), np.minimum(x.astype(int), 71)
        g = grid[i] * (1 - (y - i)) + grid[i + 1] * (y - i)
        return g[j] * (1 - (x - j)) + g[j + 1] * (x - j)
    return at


# ---- Boots ----
def rows(table, zs):
    t = np.array(table)
    return [[float(np.interp(z, t[:, 0], t[:, k])) for k in range(1, t.shape[1])] for z in zs]


# height: middle ahead of the ankle, half along, half across. A marching boot of 1939: 35 cm of shaft, wide enough to pull on
SHAFT = [(0.070, 0.004, 0.056, 0.036), (0.105, -0.006, 0.050, 0.038), (0.135, -0.014, 0.047, 0.040), (0.170, -0.020, 0.049, 0.043), (0.22, -0.026, 0.055, 0.049), (0.27, -0.028, 0.060, 0.054), (0.33, -0.026, 0.063, 0.057), (0.395, -0.020, 0.064, 0.058), (0.405, -0.020, 0.0635, 0.0575)]
# along the foot from the ankle: height of the upper, half its width, how far the foot's middle lies outwards
FOOT_ = [(-0.076, 0.050, 0.020, 0.0), (-0.066, 0.085, 0.031, 0.0), (-0.045, 0.110, 0.0365, 0.0), (0.0, 0.118, 0.0375, 0.001), (0.040, 0.100, 0.0385, 0.003), (0.080, 0.082, 0.0435, 0.006), (0.120, 0.066, 0.0480, 0.008), (0.155, 0.058, 0.0455, 0.007), (0.182, 0.050, 0.036, 0.004), (0.200, 0.036, 0.020, 0.001)]


def boots(m, q, C, shaft=0.405):
    for s in (0, 1):
        g = 1 - 2 * s
        sh, fo = SHIN + LEG[s], FOOT + LEG[s]
        o = V(ANKLE[0], ANKLE[1] * g, 0)
        m.kind = 'leather'
        zs = [0.070, 0.105, 0.135, 0.170, 0.22, 0.28, 0.34, 0.395, 0.405] if q == 0 else [0.075, 0.135, 0.22, 0.32, 0.405] if q == 1 else [0.08, 0.20, 0.405]
        zs = [z for z in zs if z <= shaft]
        n = (10, 7, 5)[q]
        R = [ring(o + V(x, 0, z), -X, Y * g, a, w, n, power=2.15) for z, (x, a, w) in zip(zs, rows(SHAFT, zs))]
        if q == 0 and shaft > 0.4:              # one sees into it where the trousers go in
            R.append(ring(o + V(-0.020, 0, 0.380), -X, Y * g, 0.058, 0.052, n, power=2.15)), zs.append(0.404)
        loft(m, R, C['shaft'], WHITE, [(sh, fo, float(smooth(0.075, 0.155, z))) for z in zs], vs=[z / 0.42 for z in zs], crease=70)
        xs = [f[0] for f in FOOT_] if q == 0 else [-0.074, -0.04, 0.03, 0.12, 0.175, 0.200] if q == 1 else [-0.07, 0.04, 0.195]
        R = []
        for x, (h, w, out) in zip(xs, rows(FOOT_, xs)):
            lo = 0.016 + 0.010 * float(smooth(0.150, 0.200, x))
            t = h - lo
            R.append(ring(o + V(x, g * out, lo + t * 0.30), Z, -Y * g, t * 0.70, w, n, back=t * 0.30 + 0.003, power=2.2, start=math.pi))
        tw = [(fo, TOES + s, float(1 - smooth(BALL - 0.022, BALL + 0.018, x))) for x in xs]
        loft(m, R, C['foot'], WHITE, tw, (True, True), vs=[(x + 0.08) / 0.29 for x in xs], crease=70)
        # The sole: a slab a little wider than the upper, with a heel
        if q < 2:
            line = [(-0.078, 0.017), (-0.068, 0.031), (-0.030, 0.0365), (0.030, 0.032), (0.080, 0.043), (0.125, 0.0490), (0.170, 0.042), (0.194, 0.026), (0.204, 0.010)]
            line = line if q == 0 else [line[k] for k in (0, 1, 3, 5, 7, 8)]
            mid = lambda x: float(np.interp(x, [f[0] for f in FOOT_], [f[3] for f in FOOT_])) * g
            rise = lambda x: 0.012 * float(smooth(0.140, 0.207, x))
            low = lambda x: rise(x) if x > 0.005 or x < -0.2 else 0.0
            hol = lambda x: 0.010 if 0.004 < x < 0.075 else low(x)
            for zt in (0.019,):
                ring_ = [(x, 1) for x, _ in line] + [(x, -1) for x, _ in line[::-1]]
                w = dict(line)
                top = [V(x, mid(x) + k * w[x], zt + rise(x)) + o for x, k in ring_]
                bot = [V(x, mid(x) + k * w[x] * 0.97, hol(x)) + o for x, k in ring_]
                j = len(ring_)
                P = np.array(top + bot)
                F = [(i, (i + 1) % j, j + (i + 1) % j, j + i) for i in range(j)] + [(j + i, j + i + 1, j + j - 2 - i, j + j - 1 - i) for i in range(j // 2 - 1)] + [(i + 1, i, j - 1 - i, j - 2 - i) for i in range(j // 2 - 1)]
                if g < 0:
                    F = [f[::-1] for f in F]
                f = F[0]
                if np.cross(P[f[1]] - P[f[0]], P[f[2]] - P[f[0]]) @ (P[f[0]] - P.mean(0)) < 0:
                    F = [f[::-1] for f in F]
                uv = C['sole'].at(np.tile(np.linspace(0, 1, j), 2), [0.80] * j + [0.20] * j)
                m.add(P, uv, F, WHITE, [(fo, TOES + s, float(1 - smooth(BALL - 0.022, BALL + 0.018, x))) for x, _ in ring_ * 2], 35, close=False)


# ---- Things ----
def pillow(m, C, chart, size, bulge=0.5, n=12, rings_=5, power=5.0, tint=WHITE, w=(0, 0, 1), taper=1.0, crease=60, at=V(0, 0, 0)):
    """A stuffed or stiff box standing out from the body: x from 0 to size[0], y across, z from -size[2] to 0. u runs round about from the inside, v up."""
    d, wide, high = size
    R, vs = [], []
    for i in range(rings_):
        t = i / (rings_ - 1)
        z = -high * (1 - t)
        e = 1 - bulge * 0.30 * abs(2 * t - 1) ** 3
        k = 1 + (taper - 1) * t
        R.append(ring(V(d * e * k / 2, 0, z) + at, -X, -Y, d * e * k / 2, wide / 2 * (1 - 0.10 * bulge * abs(2 * t - 1) ** 3), n, power=power, start=0)), vs.append(t)
    lid = [r.mean(0) + (r - r.mean(0)) * 0.80 for r in (R[0], R[-1])]
    lid[0][:, 2] -= 0.004 * bulge + 0.001
    lid[1][:, 2] += 0.004 * bulge + 0.001
    loft(m, [lid[0]] + R + [lid[1]], C[chart], tint, w, (True, True), vs=[0.0] + [0.02 + 0.96 * v for v in vs] + [1.0], crease=crease)


def turnover(m, q, C, rim, open_=0.05, chart='collar'):
    """A collar that stands and falls over: rim: (angle, distance from the neck's axis, height along it) of the neck's opening."""
    a0, d = V(-0.018, 0, 1.46), unit(V(0.034, 0, 0.17))
    e1 = unit(X - d * d[0])
    n = (27, 13, 7)[q]
    ph = np.linspace(open_, TAU - open_, n)
    ph[0], ph[-1] = open_ * 0.6, TAU - open_ * 0.6
    front = np.exp(-(np.minimum(ph, TAU - ph) / 0.42) ** 2)     # the points of the collar
    r0, h0 = rim(ph)
    side = (1 - np.cos(ph)) / 2
    top = np.maximum(h0 + 0.030, 0.030 + 0.044 * side ** 0.8)       # how high it stands along the neck: low before, high behind
    top = 0.25 * (np.roll(top, 1) + np.roll(top, -1)) + 0.5 * top if q == 0 else top
    top[0], top[-1] = 0.030, 0.030
    low = np.minimum(h0 - 0.004, top - 0.034) - 0.016 * front
    r1 = r0 + 0.011 + 0.004 * front
    neck_ = np.interp(side, [0, 0.5, 1], [0.066, 0.063, 0.058])
    rows_ = [(r0 - 0.010, h0 - 0.006, 0.0), (neck_ + 0.002, top - 0.018, 0.20), (neck_, top, 0.44), (neck_ + 0.0045, top + 0.002, 0.50),
             ((neck_ + 0.0045) * 0.42 + r1 * 0.58, top * 0.55 + low * 0.45, 0.72), (r1, low, 1.0)]
    if q:
        rows_ = [rows_[k] for k in ((0, 2, 3, 5) if q == 1 else (0, 3, 5))]
    P, U = [], []
    for r, h, v in rows_:
        P += list(a0 + np.outer(h, d) + np.outer(np.cos(ph) * r, e1) + np.outer(np.sin(ph) * r, Y))
        U += list(C[chart].at(1 - np.arange(n) / (n - 1), v))
    F = [(i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1) for i in range(len(rows_) - 1) for j in range(n - 1)]
    m.kind = 'cloth'
    f = F[-n // 2]
    P = np.array(P)
    if np.cross(P[f[1]] - P[f[0]], P[f[2]] - P[f[0]]) @ (P[f[0]] - a0) * V(1, 1, 0).sum() < 0:
        F = [f[::-1] for f in F]
    m.add(P, U, F, WHITE, (CHEST, HEAD, 0.88), 75, close=False)


def neckline(g):
    """The opening of a garment at the neck: distance from the axis and height along it for an angle, smoothed."""
    c = tailor.Cage(g.p, g.f, g.w)
    e, k = c.edges()
    i = np.unique(e[k == 1])
    i = i[(g.p[i, 2] > 1.40) & (np.abs(g.p[i, 1]) < 0.15)]
    a0, d = V(-0.018, 0, 1.46), unit(V(0.034, 0, 0.17))
    e1 = unit(X - d * d[0])
    q = g.p[i] - a0
    h, x, y = q @ d, q @ e1, q @ Y
    a, r = np.arctan2(y, x), np.hypot(x, y)
    M = lambda t: np.stack([np.ones_like(t), np.cos(t), np.cos(2 * t), np.cos(3 * t)], 1)
    kr, kh = np.linalg.lstsq(M(a), r, rcond=None)[0], np.linalg.lstsq(M(a), h, rcond=None)[0]
    return lambda t: (M(np.asarray(t)) @ kr, M(np.asarray(t)) @ kh)


class Bodies:
    """Heads, eyes and hands on the page."""
    def __init__(self, page, skins):
        self.page = page
        for k in range(len(skins)):
            page.want(f'face{k}', 1344, 704), page.want(f'neck{k}', 520, 236), page.want(f'ear{k}', 150, 140)
        page.want('hand', 560, 540), page.want('eye', 128, 128)
        self.skins = skins
        self.f, self.uv, self.head, self.neck, self.ear, self.hand = faces.quads()
        self.kept = {}

    def place(self, uv, kind, skin, side=0):
        C = self.page.charts
        if kind == 'face':
            u0, u1, v0, v1 = faces.HEAD_AT
            return C[f'face{skin}'].at((uv[..., 1] - v0) / (v1 - v0), 1 - (uv[..., 0] - u0) / (u1 - u0))
        if kind == 'neck':
            lo, hi = self.span('neck')
        elif kind == 'ear':
            on = self.ear & ((self.uv[:, :, 0].mean(1) < 0.08) == (side == 0))
            q = self.uv[on].reshape(-1, 2)
            lo, hi = q.min(0), q.max(0)
            t = (uv - lo) / (hi - lo)
            return C[f'ear{skin}'].at(t[..., 0] if side == 0 else 1 - t[..., 0], t[..., 1])
        else:
            q = self.uv[self.hand[side]].reshape(-1, 2)
            q = q[q[:, 1] < 0.25]
            lo, hi = q.min(0), q.max(0)
            t = (uv - lo) / (hi - lo)
            return C['hand'].at(t[..., 0] if side == 0 else 1 - t[..., 0], t[..., 1])
        t = (uv - lo) / (hi - lo)
        return C[f'{kind}{skin}'].at(t[..., 0], t[..., 1])

    def span(self, kind):
        q = self.uv[getattr(self, kind)].reshape(-1, 2)
        return q.min(0), q.max(0)

    def fine(self, man, on):
        """These faces parted in four and rounded, with normals: what the skin is painted from."""
        f = self.f[on]
        u, inv = np.unique(f, return_inverse=True)
        c = tailor.Cage(man.p[u], inv.reshape(f.shape), man.w[u])
        p, g, _, _ = tailor.subdivide(c.p, c.f)
        fine = tailor.Cage(p, g, None)
        p = fine.smooth(p, 1, much=0.5)
        n = tailor.Cage(p, g, None).normals()
        return p, g, n

    def paint(self):
        man = faces.man(0)
        import anatomy
        usual = anatomy.Man(age=0.3)
        for k, skin in enumerate(self.skins):
            for kind, on, wide, high in (('face', self.head, 0.60, 0.315), ('neck', self.neck, 0.36, 0.16), ('ear', self.ear & (self.uv[:, :, 0].mean(1) < 0.08), 0.07, 0.07)):
                p, g, n = self.fine(usual, on)
                uv = self.uv[on]
                mid, cen = (uv + np.roll(uv, -1, 1)) / 2, uv.mean(1)
                uv = np.concatenate([np.stack([uv[:, i], mid[:, i], cen, mid[:, i - 1]], 1) for i in range(4)])
                T, good, pick = halves(g)
                c = self.page.charts[f'{kind}{k}']
                q = self.place(pick(uv)[good], kind, k)
                q = np.stack([(q[..., 0] * kit.ATLAS - c.x) / c.w, 1 - ((1 - q[..., 1]) * kit.ATLAS - c.y) / c.h], -1)
                s = self.page.sheet(f'{kind}{k}', wide, high, seed=300 + 10 * k + len(kind))
                (P, N), _ = raster(q, c.w, c.h, p[T[good]], n[T[good]])
                faces.paint(s, P, N, skin)
                # The shape between the corners one sees
                pp, t0 = usual.p, self.f[on]
                tt, g0, p0 = halves(t0)
                q0 = self.place(p0(self.uv[on])[g0], kind, k)
                q0 = np.stack([(q0[..., 0] * kit.ATLAS - c.x) / c.w, 1 - ((1 - q0[..., 1]) * kit.ATLAS - c.y) / c.h], -1)
                nn = corners(pp, self.f[self.head | self.neck | self.ear])
                s.turn = leaning(pp, nn, q0, tt[g0], c.w, c.h, N) * 0.8
                # What lies deep is darker: beside the nose, the ears, the lids
                h = P + 0
                if kind == 'ear':
                    dark = np.clip((N * V(0, 1, 0)).sum(-1), 0, 1)
                    s.rgb *= (0.55 + 0.45 * dark)[..., None]
        on = self.hand[0]
        p, g, n = self.fine(usual, on)
        uv = self.uv[on]
        mid, cen = (uv + np.roll(uv, -1, 1)) / 2, uv.mean(1)
        uv = np.concatenate([np.stack([uv[:, i], mid[:, i], cen, mid[:, i - 1]], 1) for i in range(4)])
        T, good, pick = halves(g)
        good = good & (pick(uv)[:, :, 1].max(1) < 0.25)
        c = self.page.charts['hand']
        loc = lambda q: np.stack([(q[..., 0] * kit.ATLAS - c.x) / c.w, 1 - ((1 - q[..., 1]) * kit.ATLAS - c.y) / c.h], -1)
        s = self.page.sheet('hand', 0.24, 0.24, seed=380)
        (P, N), _ = raster(loc(self.place(pick(uv)[good], 'hand', 0)), c.w, c.h, p[T[good]], n[T[good]])
        along = (P - WRIST) @ ARM_DIR
        faces.paint_hand(s, P, N, along, V(0.370, 0.225, 0.155))
        tt, g0, p0 = halves(self.f[on])
        g0 = g0 & (p0(self.uv[on])[:, :, 1].max(1) < 0.25)
        s.turn = leaning(usual.p, corners(usual.p, self.f[on]), loc(self.place(p0(self.uv[on])[g0], 'hand', 0)), tt[g0], c.w, c.h, N) * 0.8
        # The eye: seen from in front, 26 mm of ball
        s = self.page.sheet('eye', 0.026, 0.026, rgb=V(0.42, 0.37, 0.33), rough=SKIN, seed=390, z0=-0.013)
        r = np.hypot(s.x, s.z)
        s.rgb *= (1 - 0.55 * smooth(0.005, 0.012, r))[..., None]
        s.rgb += (V(0.10, 0.14, 0.16) * (0.8 + 0.5 * np.sin(np.arctan2(s.z, s.x) * 23))[..., None] - s.rgb) * smooth(0.0062, 0.0056, r)[..., None]
        s.rgb *= (1 - 0.75 * np.exp(-((r - 0.0060) / 0.0006) ** 2))[..., None]
        s.rgb *= (1 - 0.96 * smooth(0.0026, 0.0021, r))[..., None]
        s.rgb += 0.75 * smooth(0.0012, 0.0006, np.hypot(s.x - 0.0022, s.z - 0.0024))[..., None]

    def skin_of(self, face, count, covered=9.0):
        """Head and neck of this face, in so many triangles; what a helmet hides is left out."""
        import anatomy
        k = len(self.skins)
        skin = faces.FACES[face % len(faces.FACES)]['skin'] % k
        m = faces.man(face)
        key = count, covered
        parts_ = []
        for kind, on in (('face', self.head), ('neck', self.neck), ('ear', self.ear)):
            f = self.f[on]
            t, good, pick = halves(f)
            uv = pick(self.uv[on])
            c = m.p[t].mean(1)
            n = np.cross(m.p[t[:, 1]] - m.p[t[:, 0]], m.p[t[:, 2]] - m.p[t[:, 0]])
            inner = (c[:, 0] < 0.098) & (np.abs(c[:, 1]) < 0.030) & (np.abs(c[:, 2] - 1.603) < 0.018) & (c[:, 0] > 0.02)       # the hollow of the mouth
            socket = (np.hypot(np.abs(c[:, 1]) - 0.0295, c[:, 2] - 1.668) < 0.020) & (c[:, 0] < 0.092) & (c[:, 0] > 0.05)
            good = good & ~inner & ~socket & (c[:, 2] < covered + 0.012)
            if kind == 'ear':
                pl = np.stack([self.place(uv, kind, skin, 0), self.place(uv, kind, skin, 1)])[(uv[:, :, 0].mean(1) > 0.08).astype(int), np.arange(len(uv))]
            else:
                pl = self.place(uv, kind, skin)
            parts_.append((t[good], pl[good]))
        f, uv = np.concatenate([a for a, _ in parts_]), np.concatenate([a for _, a in parts_])
        u, inv = np.unique(f, return_inverse=True)
        w = m.w[u].copy()
        z = m.p[u, 2]                           # the neck under the collar stays with the chest
        return Skin(m.p[u], inv.reshape(-1, 3), uv, w, 'skin').thin(count)

    def eyes(self, m, face):
        a = faces.man(face)
        for e in ('l', 'r'):
            f = a.faces(f'helper-{e}-eye')
            import anatomy
            p = a.p[np.unique(anatomy.FACES[f])]
            c, r = p.mean(0), np.ptp(p, 0).max() / 2
            for_ = V(1, 0.10 if e == 'l' else -0.10, -0.06)
            t = unit(for_)
            s, up = unit(np.cross(Z, t)), None
            up = np.cross(t, s)
            P, U = [c + t * r], [(0.5, 0.5)]
            for ang in (0.40, 0.95):
                for i in range(8):
                    x, y = math.cos(i * TAU / 8), math.sin(i * TAU / 8)
                    P.append(c + t * r * math.cos(ang) + (s * x + up * y) * r * math.sin(ang))
                    U.append((0.5 + x * math.sin(ang) * r / 0.026, 0.5 + y * math.sin(ang) * r / 0.026))
            F = [(0, 1 + i, 1 + (i + 1) % 8) for i in range(8)] + [(1 + i, 9 + i, 9 + (i + 1) % 8, 1 + (i + 1) % 8) for i in range(8)]
            m.kind = 'skin'
            U = np.clip(np.array(U), 0, 1)
            m.add(np.array(P), self.page.charts['eye'].at(U[:, 0], U[:, 1]), F, WHITE * 0.9, (HEAD, HEAD, 1), 180, close=False)

    def hands(self, face, count):
        a = faces.man(face)
        out = []
        for s in (0, 1):
            on = self.hand[s]
            t, good, pick = halves(self.f[on])
            uv = pick(self.uv[on])
            good = good & (uv[:, :, 1].max(1) < 0.25)
            u, inv = np.unique(t[good], return_inverse=True)
            out.append(Skin(a.p[u], inv.reshape(-1, 3), self.place(uv[good], 'hand', 0, s), a.w[u], 'skin').thin(count))
        return out


# ---- What serves every army ----
class Wardrobe:
    """The page of an army and the shapes that go with it. A child says what is painted (`charts`, `paint`) and what a man wears (`dress`)."""
    COAT, TROUSERS = 'jacket', 'trousers'
    STUFFS = dict(leather=(256, 256), canvas=(384, 384), wood=(768, 256), steel=(320, 320), strap=(96, 640), belt=(1152, 72), shaft=(640, 560), foot=(448, 448), sole=(640, 48), helmet=(1024, 420), collar=(720, 256), cloth=(256, 256), plain=(32, 32))
    MORE = {}
    SKINS = (0, 1, 2)

    def __init__(self):
        self.page = Page()
        self.coat, self.legs = Garment(self.COAT, self.page), Garment(self.TROUSERS, self.page)
        self.bodies = Bodies(self.page, self.SKINS)
        for n, (w, h) in {**self.STUFFS, **self.MORE}.items():
            self.page.want(n, w, h)
        self.page.layout()
        self.C = self.page.charts
        self.worn = girdle(self.coat.fine_p, self.coat.d['w'])
        self.neck = neckline(self.coat)
        self.tuck()

    def tuck(self):
        """The trousers' ends go into the boots: cut off below the knee, and their edge laid round the leg inside the shaft."""
        g = self.legs
        keep = g.p[g.f][:, :, 2].mean(1) > 0.435
        c = tailor.Cage(g.p, g.f[keep], g.w)
        e, k = c.edges()
        i = np.unique(e[k == 1])
        i = i[g.p[i, 2] < 0.60]
        for s in (0, 1):
            j = i[g.p[i, 1] * (1 - 2 * s) > 0]
            o = V(-0.020, ANKLE[1] * (1 - 2 * s), 0)
            q = g.p[j] - o
            a = np.arctan2(q[:, 1], q[:, 0])
            g.p[j] = o + np.stack([np.cos(a) * 0.060, np.sin(a) * 0.054, np.full(len(j), 0.392)], 1)
        for s in (0, 1):                        # above it they hang over the edge a little, no wider than wool falls
            o = V(-0.020, ANKLE[1] * (1 - 2 * s), 0)
            j = np.nonzero((g.p[:, 1] * (1 - 2 * s) > 0) & (g.p[:, 2] < 0.58))[0]
            j = j[~np.isin(j, i)]
            q = g.p[j] - o
            r = np.hypot(q[:, 0], q[:, 1])
            most = np.interp(q[:, 2], [0.40, 0.43, 0.46, 0.50, 0.58], [0.068, 0.076, 0.080, 0.087, 0.115])
            g.p[j, :2] = o[:2] + q[:, :2] * np.minimum(1, most / r)[:, None]
            g.p[j, 2] = np.maximum(g.p[j, 2], 0.410)
        g.keep = keep
        g.normal = corners(g.p, g.f[keep])

    # ---- painting
    def stuffs(self, leather, canvas, wood, steel, paint, dirt=V(0.150, 0.118, 0.078)):
        P = self.page
        s = P.sheet('leather', 0.18, 0.18, rgb=leather, rough=LEATHER, seed=401)
        self.hide(s)
        s = P.sheet('strap', 0.030, 0.42, rgb=leather * 1.05, rough=LEATHER, seed=402)
        self.hide(s)
        d = np.abs(np.abs(s.x) - 0.0125)
        s.height -= 0.5 * np.exp(-(d / 0.0010) ** 2)
        s.rgb *= (1 - 0.35 * smooth(0.0125, 0.015, np.abs(s.x)))[..., None]
        s = P.sheet('belt', 0.95, 0.048, rgb=leather, rough=LEATHER, seed=403)
        self.hide(s)
        for z in (0.005, 0.043):
            s.stitch(-0.5, z, 0.5, z)
        s = P.sheet('canvas', 0.30, 0.30, rgb=canvas, rough=CANVAS, seed=404)
        s.wear(0.12), s.weave(0.09, False)
        s.height += 0.9 * s.noise(0.05, 7, 3)
        s = P.sheet('cloth', 0.20, 0.20, rgb=self.WOOL, rough=WOOL, seed=405)
        s.wear(), s.weave()
        s = P.sheet('plain', 0.02, 0.02, rgb=WHITE * 0.8, rough=WOOL, seed=406)
        s = P.sheet('wood', 0.75, 0.16, rgb=wood, rough=0.62, seed=407, z0=0.0)
        g = s.noise(0.010, 3, 4, (0.05, 2.2)) + 0.5 * s.noise(0.05, 4, 3, (0.12, 1.5))
        s.rgb *= (1 + 0.30 * g)[..., None]
        s.lay(np.clip(0.35 * s.noise(0.06, 5) + 0.05, 0, 0.35), V(0.035, 0.022, 0.014))
        s.height += 0.12 * g
        r = np.random.default_rng(9)
        for _ in range(26):                     # knocks
            x, z = r.uniform(-0.37, 0.37), r.uniform(0.01, 0.15)
            s.shape(s.line(x, z, x + r.normal(0, 0.012), z + r.normal(0, 0.004))[0] - 0.0006, -0.4, 0.0006, 0.2, wood * r.uniform(0.6, 1.7), 0.7)
        s = P.sheet('steel', 0.20, 0.20, rgb=steel, rough=STEEL, seed=408)
        s.rgb *= (1 + 0.22 * s.noise(0.02, 3) + 0.12 * s.noise(0.004, 4))[..., None]
        s.lay(np.clip(s.noise(0.015, 5) * 1.6 - 0.75, 0, 0.6), V(0.115, 0.060, 0.032), 0.70)
        s.rough += 0.05 * np.clip(s.noise(0.01, 6), -1, 1)
        # Boots: dull black gone brown at the toes, creased at the ankle and across the toes, mud to the ankle
        s = P.sheet('shaft', 0.36, 0.42, rgb=leather, rough=LEATHER, seed=409)
        self.hide(s, 1.3)
        r = np.random.default_rng(409)
        for z, high, n in ((0.055, 1.6, 9), (0.095, 2.6, 13), (0.135, 2.8, 13), (0.18, 1.8, 9), (0.24, 1.0, 6)):
            for _ in range(n):
                x, zz, l = r.uniform(-0.18, 0.18), z + r.normal(0, 0.010), r.uniform(0.018, 0.045)
                lean = r.normal(0, 0.25)
                for o in (-0.36, 0, 0.36):
                    d, t = s.line(x - l + o, zz - l * lean, x + l + o, zz + l * lean)
                    s.height += high * r.uniform(0.5, 1) * np.exp(-(d / 0.0055) ** 2) * np.sin(np.clip(t, 0.02, 0.98) * math.pi) ** 0.7
        for x in (-0.09, 0.09):
            s.seam(x, 0.0, x, 0.42, 0.9, 0.0025, 0.6), s.stitch(x + 0.004, 0, x + 0.004, 0.42)
        s.seam(-0.2, 0.392, 0.2, 0.392, 0.5)
        mud = np.clip(smooth(0.20, 0.02, s.z + 0.10 * s.noise(0.05, 7)) * (0.55 + 0.7 * s.noise(0.016, 8)), 0, 1)
        s.lay(mud * 0.75, dirt, 0.9)
        s.lay(np.clip(0.06 + 0.25 * s.noise(0.10, 9), 0, 0.25), dirt, 0.75)
        s = P.sheet('foot', 0.30, 0.29, rgb=leather, rough=LEATHER, seed=410)      # u round about from under the sole, v from heel to toe
        self.hide(s, 1.2)
        top = np.abs(s.x) / 0.15                # 0 along the instep, 1 under the sole
        for z, k in ((0.168, 2.4), (0.180, 2.8), (0.193, 2.2), (0.205, 1.2)):
            s.height -= k * np.exp(-((s.z - z - 0.012 * top ** 2 - 0.0025 * np.sin(s.x * 60 + z * 90)) / 0.0024) ** 2) * smooth(0.85, 0.5, top)
        s.height += 1.4 * smooth(0.075, 0.068, s.z) * smooth(0.8, 0.6, top)       # the counter at the heel
        s.height += 1.0 * smooth(0.225, 0.229, s.z)                                   # the toe cap's edge, worn round
        mud = np.clip(smooth(0.25, 0.80, top + 0.35 * s.noise(0.03, 5)) * (0.75 + 0.5 * s.noise(0.012, 6)), 0, 1)
        s.lay(mud * 0.8, dirt * 0.75, 0.92), s.lay(np.clip(0.06 + 0.3 * s.noise(0.05, 7), 0, 0.3), dirt * 0.8, 0.75)
        s = P.sheet('sole', 0.62, 0.026, rgb=V(0.050, 0.036, 0.026), rough=0.8, seed=411)
        s.lay(np.clip(0.30 + 0.5 * s.noise(0.02, 3), 0, 0.7) * smooth(0.017, 0.012, s.z), dirt * 0.7, 0.92)
        s.rgb *= (1 - 0.6 * smooth(0.012, 0.017, s.z))[..., None]

    def hide(self, s, much=1.0):
        """Leather: pores, scuffs, and grease where it is handled."""
        s.rgb *= (1 + 0.18 * much * s.noise(0.05, 21) + 0.10 * s.noise(0.006, 22))[..., None]
        s.height += 0.16 * s.noise(0.0035, 23, 2) + 0.35 * much * s.noise(0.03, 24, 3)
        worn = np.clip(s.noise(0.02, 25) * 1.5 - 0.55, 0, 0.7) * much
        s.lay(worn * 0.6, s.rgb.mean((0, 1)) * 2.2 + V(0.030, 0.018, 0.010), 0.74)

    def steel_helmet(self, s, paint, chips, rim=0.13):
        """Paint gone dull, scratched to the primer along the rim (v up from the rim)."""
        s.rgb = np.ones_like(s.rgb) * paint
        s.rough[:] = PAINT
        s.rgb *= (1 + 0.10 * s.noise(0.09, 3) + 0.05 * s.noise(0.006, 4))[..., None]
        s.height += 0.05 * s.noise(0.003, 5, 2) + 0.7 * s.noise(0.10, 6, 2)
        v = s.z / s.high
        k = np.clip(s.noise(0.012, 7) * 2.2 - 0.9, 0, 1) * np.exp(-((v - rim) / 0.05) ** 2)
        s.lay(k, chips, 0.62)
        r = np.random.default_rng(s.seed)
        for _ in range(40):
            x, z, l = r.uniform(-0.5, 0.5) * s.wide, r.uniform(0.15, 0.95) * s.high, r.uniform(0.003, 0.02)
            a = r.uniform(0, math.pi)
            s.shape(s.line(x, z, x + l * math.cos(a), z + l * math.sin(a))[0] - 0.0004, -0.15, 0.0006, 0.1, paint * r.uniform(1.25, 1.7))
        s.lay(np.clip(0.10 + 0.35 * s.noise(0.05, 8), 0, 0.35), V(0.190, 0.155, 0.110), 0.86)       # dust
        s.lay(0.25 * smooth(0.25, 0.10, v), V(0.10, 0.08, 0.055), 0.86)

    def tail(self, s, x, z0, z1):
        """The dirt of the field at a hem."""

    # ---- building
    def body(self, m, q, face, stout=0.0, covered=9.0):
        budget = {0: (1350, 340, 2300, 800), 1: (420, 110, 830, 330), 2: (110, 26, 230, 90)}[q]
        self.bodies.skin_of(face, budget[0], covered).into(m)
        if q < 2:
            self.bodies.eyes(m, face)
        for h in self.bodies.hands(face, budget[1]):
            h.into(m)
        coat = self.coat.skin(stout)
        legs = self.legs.skin(stout * 0.6, keep=lambda c: (c[:, 2] < (0.90 if q == 0 else 0.86)) | (c[:, 0] > 0) & (np.abs(c[:, 1]) < 0.13) & (c[:, 2] < 0.99))         # before he is seen up to the belt when he strides out
        for g, n in ((coat, budget[2]), (legs, budget[3])):
            (g if n is None else g.thin(n)).into(m)
        boots(m, q, self.C)
        turnover(m, q, self.C, self.neck)

    def gun(self, m, name, q, bend=None):
        """A small arm of arms.py in this page's wood and steel."""
        import arms, paint
        sub, kept = Mesh(), dict(paint.C)
        paint.C.update({k: self.C[k] for k in ('wood', 'steel', 'strap', 'plain', 'leather') if k in self.C})
        arms.NEAR = True
        try:
            arms.GUNS[name](sub, q)
        finally:
            arms.NEAR = False
            paint.C.clear(), paint.C.update(kept)
        usual = {'wood': arms.WOOD, 'steel': arms.BLUED, 'leather': arms.LEATHER}
        at = 0
        for i, t in enumerate(sub.tint):
            k = sub.kinds[at] if at < len(sub.kinds) else 'steel'
            at += len(sub.f[i])
            sub.tint[i] = np.clip(t / usual.get(k, t), 0, 1)
        m.join(sub)

    def five(self, near, far):
        """A man at all five levels; the far ones with this page's plain corner."""
        def build(q):
            if q < 3:
                return near(q)
            import paint
            kept = paint.C['plain']
            paint.C['plain'] = self.C['plain']
            try:
                return far(q - 1)
            finally:
                paint.C['plain'] = kept
        return build

    def hang(self, m, piece, angle, z, off=0.0, lean=0.0, weight=None):
        b.hang(m, piece, angle, z, off, lean, weight)

    def model(self, q, build):
        """One man at one level; build does the dressing."""
        m = Mesh()
        b.WORN, b.THICK, b.SHAPE = self.worn, 0.0, None
        try:
            build(m, q)
        finally:
            b.WORN = None
        import dress
        return dress.settle(m, 0.024)


STOUT = (0.0, 0.006, -0.005, 0.003, 0.009, -0.003)


def tone(h):
    return srgb(h)


class German(Wardrobe):
    """The rifleman of September 1939: field blouse of 1936 with dark green collar, stone grey trousers in marching boots, helmet of 1935."""
    WOOL, GREY, GREEN = tone('#6b6e60'), tone('#6f716d'), tone('#38473c')
    BLACK, FIELD, TIN, HELMET = tone('#34302c'), tone('#77755c'), tone('#565c4b'), tone('#4c5147')
    MORE = dict(pouch=(384, 256), bag=(448, 384), felt=(384, 256), cup=(256, 96), tin=(640, 448), messtin=(512, 256), roll=(768, 448), spadecase=(320, 320), straps=(128, 320), bayonet=(96, 384), hide=(448, 384))

    def paint(self):
        P, dust = self.page, V(0.185, 0.150, 0.105)
        self.stuffs(self.BLACK, self.FIELD, tone('#5c4433'), tone('#4a4c4f'), self.HELMET)
        self.bodies.paint()
        coat = self.coat.sheets(self.WOOL, 420)
        front, back, sleeves, low, tail = coat[0], coat[1], coat[2:6], coat[6], coat[7]
        # The breast: closed left over right, five buttons, two pleated pockets
        s = front
        s.seam(-0.014, 1.02, -0.014, 1.47, 0.6, 0.0025, 1.1), s.stitch(-0.009, 1.02, -0.009, 1.47)
        for g in (-1, 1):
            x = g * 0.105
            d = s.box(x, 1.165, 1.315, 0.128)
            s.shape(d, 1.5, 0.0018, 0.40)
            s.stitch(x - 0.060, 1.17, x - 0.060, 1.30), s.stitch(x + 0.060, 1.17, x + 0.060, 1.30), s.stitch(x - 0.060, 1.169, x + 0.060, 1.169)
            pleat = np.abs(s.x - x) - 0.016
            s.shape(np.maximum(pleat, d), 1.0, 0.0018, 0.28)
            s.shape(s.box(x, 1.262, 1.325, 0.136, 0.006, 0.016), 2.3, 0.0018, 0.50)
        for z in (1.090, 1.176, 1.262, 1.348, 1.434):
            s.button(0.0, z)
        for g in (-1, 1):
            s.button(g * 0.105, 1.273)
        s.lay(np.clip(0.05 + 0.18 * s.noise(0.12, 31), 0, 0.2), dust)
        back.seam(0, 0.98, 0, 1.52, 0.5, 0.0022, 0.4)
        back.lay(np.clip(0.05 + 0.18 * back.noise(0.12, 31), 0, 0.2), dust)
        # Sweat between the shoulder blades and dust on the shoulders
        back.rgb *= (1 - 0.20 * np.exp(-(back.x / 0.08) ** 2 - ((back.z - 1.28) / 0.12) ** 2))[..., None]
        for i, t in enumerate(sleeves):         # z runs from -0.55 at the wrist to 0 at the shoulder
            t.seam(-0.3, -0.435, 0.3, -0.435, 0.6, 0.0022, 0.0)
            t.height += 1.1 * smooth(-0.433, -0.436, t.z)
            t.lay(np.exp(-((t.z + 0.30) / 0.06) ** 2) * np.clip(0.30 + 0.5 * t.noise(0.03, 32), 0, 0.6) * (i in (0, 2)), dust * 0.9)       # elbows that have lain on the ground
            t.rgb *= (1 - 0.28 * smooth(-0.50, -0.56, t.z))[..., None]
        # The skirt: two large pockets, a slit behind
        s = low
        s.seam(-0.014, 0.70, -0.014, 1.03, 0.6, 0.0025, 1.1), s.stitch(-0.009, 0.70, -0.009, 1.03)
        s.button(0.0, 0.985)
        for g in (-1, 1):
            x = g * 0.172
            d = s.box(x, 0.775, 0.950, 0.180, 0.012)
            s.shape(d, 2.0, 0.002, 0.42, bulge=2.0)
            s.stitch(x - 0.085, 0.785, x - 0.085, 0.93), s.stitch(x + 0.085, 0.785, x + 0.085, 0.93)
            s.shape(s.box(x, 0.885, 0.962, 0.190, 0.007, 0.018), 2.6, 0.0018, 0.50)
            s.button(x, 0.897)
        for t in (low, tail):
            t.seam(-0.5, 0.752, 0.5, 0.752, 0.5, 0.0022), t.stitch(-0.5, 0.753, 0.5, 0.753)
            t.lay(smooth(0.86, 0.72, t.z + 0.05 * t.noise(0.05, 33)) * 0.34, dust)
        tail.seam(0, 0.70, 0, 1.03, 1.2, 0.003, 1.2)
        # Trousers: seams at the sides, knees and shins grey with earth
        for i, t in enumerate(self.legs.sheets(self.GREY, 440)):
            k = np.exp(-((t.z - 0.50) / 0.075) ** 2) * np.clip(0.45 + 0.6 * t.noise(0.04, 34), 0, 0.85) if i in (0, 2) else 0 * t.z
            t.lay(k * 0.75, dust * 0.85)
            t.lay(smooth(0.62, 0.40, t.z + 0.08 * t.noise(0.06, 35)) * 0.32, dust * 0.9)
        s = P.sheet('collar', 0.44, 0.10, rgb=self.GREEN, rough=WOOL, seed=460, z0=0.0)
        s.wear(0.07), s.weave(0.04)
        s.rgb[s.z < 0.020] *= 0.6
        for g in (-1, 1):                       # the bars of the collar, dull grey, without any badge
            for zz in (0.074, 0.089):
                d = np.maximum(np.abs(s.x - g * 0.178) - 0.022, np.abs(s.z - zz) - 0.0042)
                s.shape(d, 0.7, 0.0010, 0.25, tone('#8a8c80'), 0.9)
        s.stitch(-0.22, 0.0965, 0.22, 0.0965)
        s = P.sheet('straps', 0.045, 0.125, rgb=self.GREEN, rough=WOOL, seed=461)
        s.weave(0.04)
        d = s.box(0, 0.004, 0.121, 0.041, 0.016)
        s.shape(np.abs(d + 0.0016) - 0.0014, 0.9, 0.0006, 0.2, tone('#a5a596'), 0.85)
        s.button(0, 0.108, 0.0075)
        # Leather boxes: a flap, a strap and a stud each; u from the inside over the right and the front to the left
        s = P.sheet('pouch', 0.170, 0.092, rgb=self.BLACK, rough=LEATHER, seed=462, z0=-0.092)
        self.hide(s, 1.2)
        s.shape(np.abs(s.z + 0.030 + 0.010 * np.cos(np.clip(s.x / 0.026, -1, 1) * math.pi)) - 0.0004, -0.8, 0.0009, 0.5)
        s.height += 1.4 * smooth(-0.031, -0.029, s.z + 0.010 * np.cos(np.clip(s.x / 0.026, -1, 1) * math.pi))
        s.shape(np.maximum(np.abs(s.x) - 0.0065, np.abs(s.z + 0.045) - 0.030), 1.3, 0.0009, 0.4)
        s.shape(s.disc(0, -0.060, 0.0036), 2.0, 0.0007, 0.4, V(0.30, 0.29, 0.26), 0.9, 0.42)
        # Bread bag of field-grey canvas: a flap, two straps with buttons, loops
        s = P.sheet('bag', 0.56, 0.24, rgb=self.FIELD, rough=CANVAS, seed=463, z0=-0.24)
        s.wear(0.12), s.weave(0.08, False)
        s.height += 1.6 * s.noise(0.07, 7, 2)
        flap = -0.095 - 0.012 * np.cos(np.clip(s.x / 0.11, -1.2, 1.2) * math.pi)
        s.height += 1.6 * smooth(-0.0015, 0.0015, s.z - flap)
        s.rgb *= (1 - 0.45 * np.exp(-((s.z - flap + 0.002) / 0.0028) ** 2))[..., None]
        for x in (-0.062, 0.062):
            s.shape(np.maximum(np.abs(s.x - x) - 0.009, np.abs(s.z + 0.075) - 0.062), 1.5, 0.0010, 0.4, self.FIELD * 0.72, 0.9)
            s.shape(s.disc(x, -0.128, 0.0065), 1.6, 0.0009, 0.4, tone('#5e5f57'), 1.0, PAINT)
        s.lay(smooth(-0.14, -0.24, s.z + 0.05 * s.noise(0.04, 8)) * 0.35, dust)
        s = P.sheet('felt', 0.36, 0.18, rgb=tone('#5d4a3a'), rough=0.95, seed=464, z0=-0.18)
        s.wear(0.12), s.weave(0.07, False)
        for x in (-0.09, 0.09):
            s.seam(x, -0.18, x, 0, 0.9, 0.002)
        s.shape(np.abs(s.x) - 0.008, 1.8, 0.0009, 0.4, self.BLACK, 1.0, LEATHER)
        s.shape(s.box(0.0, -0.110, -0.095, 0.022, 0.002), 2.6, 0.0008, 0.4, V(0.24, 0.24, 0.23), 1.0, 0.42)
        s = P.sheet('cup', 0.34, 0.06, rgb=tone('#2c2d2b'), rough=PAINT, seed=465)
        self.scratched(s, V(0.28, 0.28, 0.27))
        # The gas mask's tin: 29 flutes, a lid with a catch
        s = P.sheet('tin', 0.39, 0.275, rgb=self.TIN, rough=PAINT, seed=466, z0=0.0)
        f = np.cos((s.x / 0.39) * TAU * 24)
        on = smooth(0.012, 0.018, s.z) * smooth(0.206, 0.200, s.z)
        s.height += 1.5 * f * on
        s.rgb *= (1 + 0.10 * f * on)[..., None]
        for z in (0.010, 0.210, 0.268):
            s.height += 1.4 * np.exp(-((s.z - z) / 0.0022) ** 2)
        s.rgb *= (1 - 0.5 * np.exp(-((s.z - 0.2125) / 0.0018) ** 2))[..., None]
        self.scratched(s, V(0.17, 0.17, 0.16))
        s = P.sheet('messtin', 0.38, 0.155, rgb=self.TIN * 0.95, rough=PAINT, seed=467, z0=0.0)
        s.rgb *= (1 - 0.5 * np.exp(-((s.z - 0.100) / 0.0016) ** 2))[..., None]
        s.height += 1.2 * smooth(0.099, 0.1015, s.z)
        s.shape(np.abs(np.abs(s.x) - 0.095) - 0.005, 1.2, 0.0009, 0.35)
        s.shape(np.abs(s.x) - 0.0075, 1.7, 0.0009, 0.4, self.BLACK, 1.0, LEATHER)
        self.scratched(s, V(0.17, 0.17, 0.16))
        # A shelter quarter rolled up: the folds of its layers, buttons, blotches of its printed colours
        s = P.sheet('roll', 0.36, 0.42, rgb=self.FIELD * 0.92, rough=CANVAS, seed=468)
        self.blotches(s)
        s.wear(0.08), s.weave(0.07, False)
        s.height += 3.2 * s.noise(0.05, 7, 3, (0.8, 0.35))
        s.rgb *= (1 - 0.45 * smooth(0.192, 0.206, np.abs(s.z - s.z0 - 0.21)))[..., None]
        for k in range(9):
            x = -0.17 + 0.042 * k
            s.height -= 1.6 * np.exp(-((s.x - x - 0.010 * np.sin(s.z * 18 + k * 2)) / 0.0035) ** 2)
        s = P.sheet('spadecase', 0.22, 0.22, rgb=self.BLACK, rough=LEATHER, seed=469, z0=-0.22)
        self.hide(s, 1.3)
        s.shape(np.abs(np.maximum(np.abs(s.x) - 0.072, np.abs(s.z + 0.11) - 0.098)) - 0.0012, 1.0, 0.0008, 0.3)
        s.shape(np.maximum(np.abs(s.x) - 0.010, np.abs(s.z + 0.11) - 0.11), 1.8, 0.0009, 0.4)
        s = P.sheet('bayonet', 0.07, 0.40, rgb=tone('#33353a'), rough=0.62, seed=470, z0=0.0)
        s.lay(smooth(0.285, 0.292, s.z), tone('#5b3b28'), 0.62)
        s.lay(np.exp(-((s.z - 0.288) / 0.006) ** 2), V(0.16, 0.16, 0.17), 0.45)
        s.lay(np.clip(s.noise(0.02, 3) - 0.35, 0, 0.5), V(0.16, 0.14, 0.12), 0.55)
        s = P.sheet('hide', 0.36, 0.34, rgb=V(0.115, 0.062, 0.035), rough=CANVAS, seed=471)
        h = s.noise(0.006, 3, 4, (2.5, 0.35))
        s.rgb *= (1 + 0.45 * h + 0.25 * s.noise(0.07, 4))[..., None]
        s.lay(smooth(0.12, 0.26, s.noise(0.13, 5, 3)) * 0.85, V(0.42, 0.36, 0.29) * (1 + 0.0))
        s.height += 0.9 * h
        self.steel_helmet(P.sheet('helmet', 0.86, 0.34, seed=472, z0=0.0), self.HELMET, V(0.075, 0.060, 0.050))

    def blotches(self, s):
        """The army's shelter cloth of 1931: hard-edged splinters of brown and green on tan, with streaks of rain."""
        r = np.random.default_rng(77)
        base, brown, green = tone('#8c8464'), tone('#5b4634'), tone('#4c5a43')
        s.rgb[:] = base
        for k in range(26):
            c, n = r.uniform([s.x0, s.z0], [s.x0 + s.wide, s.z0 + s.high]), r.integers(4, 6)
            a = np.sort(r.uniform(0, TAU, n))
            q = c + np.stack([np.cos(a), np.sin(a)], 1) * r.uniform(0.02, 0.055, (n, 1))
            d = np.full(s.x.shape, -1e9)
            for i in range(n):
                e = q[(i + 1) % n] - q[i]
                nx, nz = e[1], -e[0]
                l = math.hypot(nx, nz) + 1e-9
                d = np.maximum(d, ((s.x - q[i, 0]) * nx + (s.z - q[i, 1]) * nz) / l)
            s.lay(d < 0, brown if k % 2 else green)
        for _ in range(160):
            x, z = r.uniform(s.x0, s.x0 + s.wide), r.uniform(s.z0, s.z0 + s.high)
            s.lay(s.line(x, z, x + 0.004, z - 0.02)[0] < 0.0006, green * 0.8)

    def scratched(self, s, metal):
        s.rgb *= (1 + 0.12 * s.noise(0.06, 13) + 0.05 * s.noise(0.008, 14))[..., None]
        s.lay(np.clip(s.noise(0.010, 15) * 2.4 - 1.15, 0, 0.8), metal, 0.60)
        s.lay(np.clip(0.12 + 0.35 * s.noise(0.05, 16), 0, 0.35), V(0.185, 0.150, 0.105), 0.86)

    # ---- what he carries
    def helmet(self, m, q):
        """M35: 285 by 235 by 155 mm. The rim turned under, a skirt over ears and neck, two rivets with air holes."""
        C = self.C
        n = (26, 12, 7)[q]
        ph = np.arange(n) * TAU / n + math.pi
        f = np.maximum(0, np.cos(ph)); bk = np.maximum(0, -np.cos(ph)); sd = np.abs(np.sin(ph))
        c = np.outer(np.ones(n), V(0.012, 0, 0))
        at = lambda a, w, z: c + np.stack([np.cos(ph) * a, np.sin(ph) * w, z], 1)
        rimz = 1.650 + 0.050 * f ** 1.5 - 0.005 * sd + 0.003 * bk
        rim = at(np.where(np.cos(ph) > 0, 0.148, 0.146), 0.1185, rimz)
        lip = at(np.where(np.cos(ph) > 0, 0.1465, 0.1445), 0.1170, rimz + 0.004)
        inside = at(np.where(np.cos(ph) > 0, 0.118, 0.120), 0.099, rimz + 0.030)
        flare = at(np.where(np.cos(ph) > 0, 0.134, 0.134), 0.1095, rimz + 0.022)
        step = at(np.where(np.cos(ph) > 0, 0.1235, 0.1250), 0.1025, 1.697 + 0.020 * f ** 1.5)
        rows_, vs = [], []
        if q == 0:
            rows_ += [at(np.where(np.cos(ph) > 0, 0.100, 0.102), 0.085, rimz + 0.055), inside, lip]
            vs += [0.0, 0.05, 0.10]
        rows_ += [rim] + ([flare] if q == 0 else []) + ([step] if q < 2 else [])
        vs += [0.13] + ([0.22] if q == 0 else []) + ([0.33] if q < 2 else [])
        top = 1.8095
        base = step if q < 2 else flare
        for t in ((0.22, 0.44, 0.64, 0.80, 0.92, 0.98) if q == 0 else (0.40, 0.75, 0.94) if q == 1 else (0.6,)):
            k = math.sqrt(max(0.0, 1 - t ** 2.25))
            r = V(0.008, 0, 0) + (base - V(0.012, 0, 0)) * V(k, k, 0) + V(0.004, 0, 0) * (1 - t)
            r[:, 2] = base[:, 2] + (top - base[:, 2]) * t
            rows_.append(r), vs.append(0.33 + 0.65 * t)
        m.kind = 'helmet'
        loft(m, rows_, C['helmet'], WHITE, (HEAD, HEAD, 1), (False, True), vs=vs, crease=62, close=False, tips=(None, V(0.008, 0, top)))
        p, t = np.concatenate(m.p), m.f[-1]
        if np.cross(p[t[-1, 1]] - p[t[-1, 0]], p[t[-1, 2]] - p[t[-1, 0]])[2] < 0:
            m.f[-1] = t[:, ::-1]
        if q == 0:
            m.kind = 'steel'
            for s in (1, -1):                   # the lug with its hole
                tube(m, V(0.040, s * 0.1000, 1.722), V(0.041, s * 0.1055, 1.723), 0.0062, 0.0050, 7, C['helmet'].part(0.4, 0.5, 0.5, 0.6), WHITE * 0.8, (HEAD, HEAD, 1), (False, True))
            m.kind = 'leather'
            pts = [V(0.014, 0.094, 1.690), V(0.026, 0.0795, 1.630), V(0.044, 0.066, 1.585), V(0.066, 0.040, 1.548), V(0.078, 0.0, 1.538)]
            pts += [p_ * V(1, -1, 1) for p_ in pts[-2::-1]]
            nrm = [V(0.1, 1, 0), V(0.2, 1, -0.1), V(0.4, 0.8, -0.5), V(0.4, 0.4, -0.8), V(0.5, 0, -0.85)]
            nrm += [n_ * V(1, -1, 1) for n_ in nrm[-2::-1]]
            ribbon(m, pts, nrm, 0.014, C['strap'], WHITE, (HEAD, HEAD, 1), 0.002, sides=False)

    def belt(self, m, q, z=1.045):
        if q == 2:
            return
        n = 36 if q == 0 else 16
        ph = math.pi + np.arange(n) * TAU / n
        lo, hi = b.torso_ring(z - 0.023, ph, 0.004), b.torso_ring(z + 0.023, ph, 0.004)
        r = np.maximum(np.hypot(lo[:, 0], lo[:, 1]), np.hypot(hi[:, 0], hi[:, 1]))
        r = np.maximum(r, 0.5 * (np.roll(r, 1) + np.roll(r, -1)))           # leather does not follow every fold
        ring_ = lambda zz, g: np.stack([np.cos(ph) * (r + g), np.sin(ph) * (r + g), np.full(n, zz)], 1)
        m.kind = 'leather'
        R = [ring_(z - 0.023, -0.004), ring_(z - 0.023, 0.002), ring_(z + 0.023, 0.002), ring_(z + 0.023, -0.004)]
        loft(m, R if q == 0 else R[1:3], self.C['belt'], WHITE, b.torso_w, vs=[0, 0.02, 0.98, 1] if q == 0 else [0, 1], crease=30)
        if q == 0:
            m.kind = 'steel'
            p, _ = b.surf(0, z, 0.010)
            pillow(m, self.C, 'cup', (0.006, 0.062, 0.046), 0.4, 12, 3, 7, WHITE, b.torso_w(p), at=p + V(0, 0, 0.023) - V(0.002, 0, 0))

    def pouches(self, m, q):
        for g in (1, -1):
            for k in (-1, 0, 1):
                if q == 1 and k:
                    continue
                piece = Mesh()
                piece.kind = 'leather'
                if q == 0:
                    pillow(piece, self.C, 'pouch', (0.036, 0.052, 0.090), 0.55, 8, 3, 5, WHITE, (HIPS, HIPS, 1), taper=1.0, at=V(0, 0, 0.034))
                else:
                    pillow(piece, self.C, 'pouch', (0.036, 0.160, 0.090), 0.3, 6, 2, 6, WHITE, (HIPS, HIPS, 1), at=V(0, 0, 0.034))
                self.hang(m, piece, g * 37 + k * 18.5, 1.040, 0.004)

    def braces(self, m, q):
        """Belt suspenders of 1939: over the shoulders to a ring between the shoulder blades."""
        if q:
            return
        m.kind = 'leather'
        def lay(pts, wide=0.026):
            k = len(pts) * 2
            ribbon(m, [p for p, _ in pts], [n for _, n in pts], wide, self.C['strap'], WHITE, (0, 0, 1), 0.0035, sides=False)
            for i in range(k):
                w = b.torso_w(m.p[-1][i])
                m.b0[-k + i], m.b1[-k + i], m.w[-k + i] = w
        for g in (1, -1):
            pts = [self.on(g * a, z) for a, z in ((33, 1.075), (34, 1.13), (35, 1.19), (36, 1.25), (37, 1.31), (39, 1.36), (43, 1.41), (50, 1.445))]
            pts += [self.over(g * y, t) for y, t in ((0.098, 0.35), (0.100, 0.5), (0.098, 0.65), (0.092, 0.8))]
            pts += [self.on(g * a, z) for a, z in ((150, 1.43), (156, 1.39), (163, 1.345), (171, 1.30), (177, 1.27))]
            lay(pts)
        lay([self.on(180, z) for z in (1.275, 1.23, 1.18, 1.13, 1.08)])
        p, n = b.surf(180, 1.272, 0.006)
        piece = Mesh()
        piece.kind = 'steel'
        loft(piece, [ring(V(0.003 * x, 0, 0), Y, Z, r, r, 10) for x, r in ((0, 0.018), (1, 0.017), (1, 0.013), (0, 0.012))], self.C['steel'], WHITE, (CHEST, SPINE, 0.6))
        b.hang(m, piece, 180, 1.272, 0.006, weight=(CHEST, SPINE, 0.6))

    def on(self, angle, z, off=0.010):
        return b.surf(angle, z, off)

    def over(self, y, t, off=0.008):
        """On top of the shoulder: t from 0 before to 1 behind."""
        if not hasattr(self, 'roof'):
            c = self.coat
            arm = c.d['w'][:, [UPPER, FORE, HAND, UPPER + 4, FORE + 4, HAND + 4]].sum(1)
            self.roof = c.fine_p[(arm < 0.8) & (c.fine_p[:, 2] > 1.36)]
        x = 0.075 - 0.17 * t
        d = np.hypot(self.roof[:, 0] - x, self.roof[:, 1] - y)
        k = np.exp(-(d / 0.012) ** 2)
        z = (self.roof[:, 2] * k).sum() / k.sum()
        dz = lambda dx, dy: (lambda e: (self.roof[:, 2] * e).sum() / e.sum())(np.exp(-((self.roof[:, 0] - x - dx) ** 2 + (self.roof[:, 1] - y - dy) ** 2) / 0.015 ** 2))
        n = unit(V(-(dz(0.015, 0) - dz(-0.015, 0)) / 0.03, -(dz(0, 0.015) - dz(0, -0.015)) / 0.03, 1))
        return V(x, y, z) + n * (off + 0.002), n

    def shoulder_straps(self, m, q):
        if q:
            return
        m.kind = 'cloth'
        for g in (1, -1):
            pts = [self.over(g * y, 0.52 + 0.02 * i, 0.004) for i, y in enumerate((0.088, 0.112, 0.138, 0.164, 0.190))]
            ribbon(m, [p for p, _ in pts][::-1], [n for _, n in pts][::-1], 0.044, self.C['straps'], WHITE, (CLAV + ARM[g < 0], CHEST, 0.7), 0.003, sides=False)

    def breadbag(self, q):
        p = Mesh()
        p.kind = 'gear'
        B = (HIPS, THIGH + 3, 0.62)
        n = 14 if q == 0 else 6
        rows_ = [(0.0, 0.004, 0.100), (-0.030, 0.018, 0.108), (-0.10, 0.030, 0.116), (-0.18, 0.033, 0.116), (-0.225, 0.024, 0.106), (-0.240, 0.008, 0.090)]
        rows_ = rows_ if q == 0 else [rows_[k] for k in (0, 2, 4)]
        loft(p, [ring(V(x, 0, z), -X, -Y, x + 0.002, w, n, power=3.6, start=0) for z, x, w in rows_[::-1]], self.C['bag'], WHITE, B, (True, True), vs=[(z + 0.24) / 0.24 for z, _, _ in rows_[::-1]], crease=70)
        return p

    def bottle(self, q):
        p = Mesh()
        B = (HIPS, THIGH + 3, 0.62)
        n = 14 if q == 0 else 6
        p.kind = 'gear'
        rows_ = [(-0.182, 0.014, 0.034), (-0.175, 0.026, 0.056), (-0.150, 0.035, 0.068), (-0.10, 0.037, 0.070), (-0.055, 0.034, 0.063), (-0.030, 0.022, 0.040), (-0.018, 0.013, 0.018)]
        rows_ = rows_ if q == 0 else rows_[1::2]
        loft(p, [ring(V(0.040, 0, z), -X, -Y, a, w, n, start=0) for z, a, w in rows_], self.C['felt'], WHITE, B, (True, True), vs=[(z + 0.182) / 0.165 for z, _, _ in rows_], crease=80)
        if q == 0:
            p.kind = 'steel'
            loft(p, [ring(V(0.040, 0, z), -X, -Y, a, w, n, start=0) for z, a, w in ((-0.052, 0.036, 0.062), (-0.050, 0.038, 0.065), (-0.004, 0.034, 0.055), (0.004, 0.028, 0.046))], self.C['cup'], WHITE, B, (False, True), crease=45)
        return p

    def gastin(self, q):
        p = Mesh()
        p.kind = 'helmet'
        n = 16 if q == 0 else 7
        rows_ = [(-0.1375, 0.054), (-0.1355, 0.0595), (0.072, 0.0600), (0.073, 0.0630), (0.131, 0.0630), (0.1375, 0.058)] if q == 0 else [(-0.1375, 0.060), (0.1375, 0.062)]
        loft(p, [ring(V(0, y, 0), Z, X, r, r, n) for y, r in rows_], self.C['tin'], WHITE, (HIPS, SPINE, 0.6), (True, True), vs=[(y + 0.1375) / 0.275 for y, _ in rows_], crease=48)
        return p

    def messtin(self, q):
        p = Mesh()
        p.kind = 'helmet'
        n = 16 if q == 0 else 7
        rows_ = [(-0.085, 0.030, 0.062), (-0.080, 0.0365, 0.069), (0.012, 0.0395, 0.0735), (0.013, 0.0425, 0.077), (0.060, 0.0405, 0.073), (0.068, 0.034, 0.066)] if q == 0 else [(-0.085, 0.038, 0.071), (0.068, 0.041, 0.075)]
        def bean(r):                            # hollow on the side of the back
            r = r.copy()
            k = (r[:, 0] < 0.040)
            r[k, 0] += 0.016 * np.exp(-(r[k, 1] / 0.040) ** 2)
            return r
        loft(p, [bean(ring(V(0.040, 0, z), -X, -Y, a, w, n, power=2.4, start=0)) for z, a, w in rows_], self.C['messtin'], WHITE, (CHEST, SPINE, 0.5), (True, True), vs=[(z + 0.085) / 0.153 for z, _, _ in rows_], crease=48)
        return p

    def shelter(self, q, long=0.36, r=0.052):
        p = Mesh()
        p.kind = 'gear'
        n, k = (14, 11) if q == 0 else (6, 3)
        ys = np.linspace(-1, 1, k)
        g = np.random.default_rng(5)
        W = (CHEST, CHEST, 1)
        R = []
        for i, y in enumerate(ys):
            a = r * (1 - 0.10 * math.exp(-((abs(y) - 0.55) / 0.09) ** 2)) * (0.86 if abs(y) == 1 else 1)
            c = ring(V(r * 0.95 + 0.012 * y * y * -1, y * long / 2, -0.016 * y * y), Z, X, a * 0.94, a, n)
            R.append(c + (c - c.mean(0)) * g.uniform(-0.05, 0.05, (n, 1)) * (q == 0))
        loft(p, R, self.C['roll'], WHITE, W, (True, True), crease=80)
        if q == 0:
            p.kind = 'leather'
            for y in (-0.55, 0.55):
                loft(p, [ring(V(r * 0.95 - 0.004, y * long / 2 + d, -0.005), Z, X, r * 0.90 + t, r * 0.95 + t, 12) for d, t in ((-0.009, 0.0), (-0.0085, 0.003), (0.0085, 0.003), (0.009, 0.0))], self.C['strap'].part(0, 1, 0, 0.6), WHITE, W, crease=40)
        return p

    def spade(self, q):
        """The short spade in its case on the left hip, the bayonet strapped to it."""
        p = Mesh()
        B = (HIPS, THIGH, 0.60)
        p.kind = 'leather'
        pillow(p, self.C, 'spadecase', (0.018, 0.150, 0.200), 0.8, 12 if q == 0 else 6, 4 if q == 0 else 2, 5, WHITE, B)
        if q == 0:
            p.kind = 'wood'
            path(p, [V(0.010, 0, -0.195), V(0.012, 0, -0.33), V(0.012, 0, -0.445), V(0.012, 0, -0.462)], [0.0145, 0.0150, 0.0185, 0.013], 8, self.C['wood'].part(0, 0.7, 0.1, 0.9), WHITE, B)
            p.kind = 'steel'
            path(p, [V(0.026, -0.030, -0.245), V(0.027, -0.030, -0.230), V(0.029, -0.030, 0.035)], [(0.004, 0.003), (0.0095, 0.0065), (0.0125, 0.0085)], 8, self.C['bayonet'].part(0, 1, 0, 0.70), WHITE, B, up=Y)
            p.kind = 'wood'
            path(p, [V(0.029, -0.030, 0.036), V(0.029, -0.030, 0.085), V(0.030, -0.030, 0.140), V(0.030, -0.030, 0.150)], [(0.0125, 0.0085), (0.0105, 0.0080), (0.0135, 0.0085), (0.010, 0.006)], 8, self.C['bayonet'].part(0, 1, 0.73, 1), WHITE, B, up=Y)
        return p

    def rifleman(self, face=0, fight=True):
        """In the field: belt with pouches, bread bag, bottle, spade, gas mask, shelter cloth and mess tin on the braces, the rifle."""
        def build(m, q):
            self.body(m, q, face, STOUT[face % len(STOUT)], 1.700)
            self.helmet(m, q)
            self.belt(m, q)
            if q < 2:
                self.pouches(m, q)
            self.braces(m, q)
            self.shoulder_straps(m, q)
            if q < 2:
                self.hang(m, self.breadbag(q), -112, 1.022, 0.004)
                self.hang(m, self.bottle(q), -146, 1.026, 0.030)
                self.hang(m, self.spade(q), 100, 1.025, 0.008)
            self.hang(m, self.gastin(max(q, 0) if q < 2 else 1), 172, 1.105, 0.064, lean=10)
            if fight:
                self.hang(m, self.shelter(q if q < 2 else 1), 180, 1.345, 0.0)
                if q < 2:
                    self.hang(m, self.messtin(q), 180, 1.215, 0.004)
            self.gun(m, 'Kar98k', q)
        return lambda q: self.model(q, build)

    def looks(self, far):
        """name -> variants of five levels: three from here, two of dress.py, which begins to count at its own third."""
        return {'GermanRifle': [self.five(self.rifleman(k, k % 3 != 1), far['GermanRifle'][k % len(far['GermanRifle'])]) for k in range(6)]}


ARMIES = {'German': German}

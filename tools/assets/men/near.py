"""The men as one sees them from near by: a body under clothes that were let fall (anatomy.py, tailor.py), a face of his own, his things on the belt.

LEVELS 0 to 2 of a man are built here, 3 and 4 (from half a kilometre on) by dress.py as before. A Wardrobe is what an army has: one page of 2048 x 2048
(page.py) with its cloth, skins, leather and steel already in their colours, and the shapes cut to it."""
import functools, math, os
import numpy as np
import kit
from kit import Mesh, V, unit, smooth, ring, loft, path, tube, box, ribbon, srgb, TAU, Chart
import body as b
import anatomy, faces, tailor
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
        fork = (np.abs(self.p[:, 1]) < 0.075) & (self.p[:, 2] > 0.66) & (self.p[:, 2] < 0.90) & (self.kind == 'cloth')
        if count > 200 and fork.any() and self.p[:, 2].min() < 0.45:           # where the legs of trousers part, every face is needed: they open there at each step
            g = o.vertex_groups.new(name='fork')
            g.add(np.nonzero(fork)[0].tolist(), 1.0, 'REPLACE')
            m.vertex_group, m.invert_vertex_group, m.vertex_group_factor = 'fork', True, 1.0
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
        m.kind, tint = self.kind, self.tint if tint is None else tint
        if np.ndim(tint) == 2:                  # one for each triangle
            tint = np.repeat(tint, 3, 0)[first]
        m.add(self.p[v], self.uv.reshape(-1, 2)[first], inv.reshape(-1, 3), tint, list(zip(self.b0[v], self.b1[v], self.s[v])), crease, close=False)


# ---- Clothes ----
def box_of(uv):
    q = uv.reshape(-1, 2)
    return q.min(0) - 0.004, q.max(0) + 0.004


class Garment:
    SOFT = {('jacket', 0): 0.40, ('jacket', 1): 0.5, ('coat', 0): 0.40, ('coat', 1): 0.5, **{(s, k): 0.7 for s in ('jacket', 'coat', 'sack', 'sackcoat') for k in (2, 3, 4, 5)}, ('jacket_w', 0): 0.45, ('jacket_w', 1): 0.45, ('coat_w', 0): 0.45, ('coat_w', 1): 0.45, ('sack', 0): 0.6, ('sack', 1): 0.6}         # heavy wool lies in fewer and softer folds on breast and back than what the falling gives
    """What tailor.py let fall, its pieces on the page, and how its folds lean against the coarser shape one sees."""
    def __init__(self, name, page, cut='', px=PX):
        self.name, self.page, self.d = f'{name}.{cut}.' if cut else name, page, tailor.sewn(name)
        self.shape, self.cut = name, cut
        self.n = int(self.d['piece'].max()) + 1
        self.box = self.wants(name, page, cut, px)
        c = tailor.Cage(self.d['cage_p'], self.d['cage_f'], self.d['cage_w'])
        self.fine_p = self.d['p']
        fine = tailor.Cage(self.fine_p, self.d['f'], self.d['w'])
        self.fine_n = fine.normals()
        self.p = fine.smooth(self.fine_p, 3, much=0.4)[:len(c.p)].copy()
        self.f, self.w = c.f, np.array(c.w)
        self.set_in = np.ones(len(self.fine_p))  # how far the folds lean, less where the sleeve is set in
        if name[:4] in ('jack', 'coat', 'sack'):        # where the sleeve is set in, cloth carried back from a raised arm lies in too sharp a fold
            for g in (1, -1):
                near_ = np.linalg.norm(self.p - (SHOULDER * V(1, g, 1) + V(0, 0, 0.03)), axis=1)
                even_ = tailor.Cage(self.p, self.f, None).smooth(self.p, 8, much=0.5)
                k = smooth(0.13, 0.05, near_)[:, None]
                self.p = self.p * (1 - k) + even_ * k
                self.set_in *= smooth(0.06, 0.17, np.linalg.norm(self.fine_p - (SHOULDER * V(1, g, 1) + V(0, 0, 0.03)), axis=1))
        self.normal, self.keep = corners(self.p, self.f), np.ones(len(self.f), bool)
        soft = fine.smooth(self.fine_p, 10, much=0.5)
        self.hollow = np.clip(((self.fine_p - soft) * self.fine_n).sum(1) * 1000, -6, 6)
        z, y = self.fine_p[:, 2], np.abs(self.fine_p[:, 1])
        self.dark = 1 - 0.7 * np.exp(-(y / 0.040) ** 2) * smooth(0.62, 0.78, z) if name in ('trousers', 'long') else np.ones(len(z))        # no light comes between the legs

    @staticmethod
    def wants(name, page, cut, px):
        """The room its pieces need."""
        d, box = tailor.sewn(name), {}
        for k in range(int(d['piece'].max()) + 1):
            lo, hi = box[k] = box_of(d['uv'][d['piece'] == k])
            if not (cut.endswith('/') and k > 5):            # what ends at the waist has no skirt
                page.want(f'{name}.{cut}.{k}' if cut else f'{name}{k}', (hi[0] - lo[0]) * px, (hi[1] - lo[1]) * px)
        return box

    def on_page(self, uv, piece):
        out = np.zeros_like(uv)
        for k in range(self.n):
            if f'{self.name}{k}' not in self.page.charts:
                continue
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
            if f'{self.name}{k}' not in self.page.charts:
                break
            (lo, hi), c = self.box[k], self.page.charts[f'{self.name}{k}']
            on = good & np.repeat(fp == k, 2)
            s = self.page.sheet(f'{self.name}{k}', hi[0] - lo[0], hi[1] - lo[1], rgb=rgb, seed=seed + k, x0=lo[0], z0=lo[1])
            q = (U[on] - lo) / (hi - lo)
            (n, h, dark, set_in), _ = raster(q, c.w, c.h, self.fine_n[T[on]], self.hollow[T[on]][..., None], self.dark[T[on]][..., None], self.set_in[T[on]][..., None])
            a = g2 & np.repeat((piece == k) & self.keep, 2)
            s.turn = leaning(self.p, self.normal, (u2[a] - lo) / (hi - lo), t[a], c.w, c.h, n) * self.SOFT.get((self.shape, k), 0.9) * set_in
            s.turn = s.turn / np.sqrt(1 + (s.turn ** 2).sum(-1, keepdims=True) / 0.55 ** 2)        # no fold steeper than wool lies
            s.wear(), s.weave()
            s.rgb *= np.clip(1 + 0.10 * np.clip(h, -5, 2.0), 0.5, 1.2) * dark
            s.fold = h[..., 0]
            out.append(s)
        return out

    def skin(self, stout=0.0, keep=None, pieces=None, flare=0.0, hem=None, turned=False):
        """The shape one sees; pieces: only these of the pattern; flare: how far the thighs of breeches stand out; hem: where the skirt ends; turned: the front corners of a coat's skirts buttoned back to the hips, as the French marched."""
        p = self.p + self.normal_all() * stout
        F, W = self.f, self.w
        if hem is not None:
            base = {'coat': 0.37, 'coat_w': 0.37, 'sackcoat': 0.37, 'skirt_w': 0.36}.get(self.shape, 0.735)
            low = p[:, 2] < 1.0
            p[low, 2] = 1.0 - (1.0 - p[low, 2]) * (1.0 - hem) / (1.0 - base)
        if turned:
            low = np.isin(np.arange(len(p)), np.unique(self.f[self.d['piece'] > 5]))
            a, k = np.arctan2(p[:, 1], p[:, 0]), smooth(0.96, 0.44, p[:, 2]) * low
            gap, r = np.radians(56) * k, np.hypot(p[:, 0], p[:, 1])
            b_ = np.sign(a) * (gap + np.abs(a) * (math.pi - gap) / math.pi)
            r = r * (1 + 0.10 * k * np.exp(-((np.abs(b_) - gap) / 0.35) ** 2))
            p[:, 0], p[:, 1] = np.where(low, np.cos(b_) * r, p[:, 0]), np.where(low, np.sin(b_) * r, p[:, 1])
            # The middle of the front parts: its places are there twice, one for each corner of the coat
            mid = np.nonzero(low & (np.abs(self.d['cage_p'][:, 1]) < 0.002) & (self.d['cage_p'][:, 0] > 0) & (self.p[:, 2] < 0.97))[0]
            new = np.arange(len(p))
            new[mid] = len(p) + np.arange(len(mid))
            right = self.d['cage_p'][self.f][:, :, 1].mean(1) < 0
            F = np.where(right[:, None], new[self.f], self.f)
            at = lambda e: np.stack([np.cos(gap[mid]) * r[mid], e * np.sin(gap[mid]) * r[mid], p[mid, 2]], 1)
            p[mid] = at(1)
            p, W = np.concatenate([p, at(-1)]), np.concatenate([W, W[mid]])
            for j, e in ((mid, 0), (len(self.p) + np.arange(len(mid)), 1)):        # each goes with the thigh of its side
                W[j] = 0
                k_ = 0.75 * smooth(0.97, 0.75, p[j, 2])
                W[j, THIGH + 3 * e], W[j, HIPS] = k_, 1 - k_
        if flare:
            p[:, 1] += np.sign(p[:, 1]) * flare * 1.5 * np.exp(-((p[:, 2] - 0.76) / 0.12) ** 2) * smooth(0.05, 0.16, np.abs(p[:, 1]))
        t, good, pick = halves(F)
        uv = self.on_page(self.d['uv'], self.d['piece'])
        good = good & (np.repeat(keep(self.p[self.f].mean(1)), 2) if keep else True) & np.repeat(self.keep, 2)
        if pieces is not None:
            good &= np.repeat(np.isin(self.d['piece'], pieces), 2)
        return Skin(p, t[good], pick(uv)[good], W)

    def normal_all(self):
        n = self.normal
        return n if len(n) == len(self.p) else np.concatenate([n, np.zeros((len(self.p) - len(n), 3))])

    def tuck(self):
        """The trousers' ends go into the boots: cut off below the knee, and their edge laid round the leg inside the shaft."""
        g = self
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
            # The rows above come down with the edge, evenly, so that no long faces hang between them and the boot
            l = np.nonzero((g.p[:, 1] * (1 - 2 * s) > 0) & (g.p[:, 2] < 0.60) & np.isin(np.arange(len(g.p)), np.unique(g.f[keep])))[0]
            by = np.argsort(a)
            edge = np.interp(np.arctan2(g.p[l, 1] - o[1], g.p[l, 0] - o[0]), a[by], g.p[j[by], 2], period=2 * math.pi)
            g.p[l, 2] = 0.392 + 0.208 * np.clip((g.p[l, 2] - edge) / (0.60 - edge), 0, 1)
            z, k = g.p[l, 2], smooth(0.60, 0.545, g.p[l, 2])[:, None]           # and are held by the shin as far down as they are now
            hold = np.zeros((len(l), g.w.shape[1]))
            hold[:, SHIN + LEG[s]] = smooth(JOINT[SHIN][2] + 0.075, JOINT[SHIN][2] - 0.055, z)
            hold[:, THIGH + LEG[s]] = 1 - hold[:, SHIN + LEG[s]]
            g.w[l] = g.w[l] * (1 - k) + hold * k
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
        return g


def girdle(p, w, lo=0.74, hi=1.49):
    """How far a jacket stands from the upright through the hips, by angle and height."""
    arm = w[:, [UPPER, FORE, HAND, UPPER + 4, FORE + 4, HAND + 4]].sum(1)
    q = p[arm < 0.35]
    phi, r = np.arctan2(q[:, 1], q[:, 0]), np.hypot(q[:, 0], q[:, 1])
    zs, ph = np.linspace(lo, hi, 51), np.linspace(-math.pi, math.pi, 73)
    grid = np.zeros((51, 73))
    for i, z in enumerate(zs):
        for j, a in enumerate(ph):
            d = np.abs((phi - a + math.pi) % TAU - math.pi)
            k = np.exp(-(d / 0.07) ** 2 - ((q[:, 2] - z) / (0.010 + 0.007 * (lo < 0.6))) ** 2)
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


def boots(m, q, C, leather=WHITE, shaft=0.405, wrap=None):
    """wrap: the tint of puttees or gaiters over ankle boots, which then lie closer to the leg than a shaft."""
    for s in (0, 1):
        g = 1 - 2 * s
        sh, fo = SHIN + LEG[s], FOOT + LEG[s]
        o = V(ANKLE[0], ANKLE[1] * g, 0)
        m.kind = 'leather'
        zs = [0.070, 0.105, 0.135, 0.170, 0.22, 0.28, 0.34, 0.395, 0.405] if q == 0 else [0.075, 0.135, 0.22, 0.32, 0.405] if q == 1 else [0.08, 0.20, 0.405]
        zs = [z for z in zs if z <= shaft]
        n = (10, 7, 5)[q]
        slim = 1 if wrap is None else 0.90
        R = [ring(o + V(x, 0, z), -X, Y * g, a * slim, w * slim, n, power=2.15) for z, (x, a, w) in zip(zs, rows(SHAFT, zs))]
        if q == 0 and shaft > 0.4 and wrap is None:              # one sees into it where the trousers go in
            R.append(ring(o + V(-0.020, 0, 0.380), -X, Y * g, 0.058, 0.052, n, power=2.15)), zs.append(0.404)
        m.kind = 'leather' if wrap is None else 'cloth'
        loft(m, R, C['shaft' if wrap is None else 'puttee'], leather if wrap is None else wrap, [(sh, fo, float(smooth(0.075, 0.155, z))) for z in zs], vs=[z / 0.42 for z in zs], crease=70)
        m.kind = 'leather'
        xs = [f[0] for f in FOOT_] if q == 0 else [-0.074, -0.04, 0.03, 0.12, 0.175, 0.200] if q == 1 else [-0.07, 0.04, 0.195]
        R = []
        for x, (h, w, out) in zip(xs, rows(FOOT_, xs)):
            lo = 0.016 + 0.010 * float(smooth(0.150, 0.200, x))
            t = h - lo
            R.append(ring(o + V(x, g * out, lo + t * 0.30), Z, -Y * g, t * 0.70, w, n, back=t * 0.30 + 0.003, power=2.2, start=math.pi))
        tw = [(fo, TOES + s, float(1 - smooth(BALL - 0.022, BALL + 0.018, x))) for x in xs]
        loft(m, R, C['foot'], leather, tw, (True, True), vs=[(x + 0.08) / 0.29 for x in xs], crease=70)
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


def turnover(m, q, C, rim, open_=0.05, chart='collar', tint=WHITE, stand=1.0):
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
    top = h0 + (top - h0) * stand if stand != 1 else top
    top[0], top[-1] = (0.030, 0.030) if open_ < 0.2 else (top[1], top[-2])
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
    m.add(P, U, F, tint, (CHEST, HEAD, 0.88), 75, close=False)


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


@functools.lru_cache(None)
def empty_handed(face):
    k = faces.FACES[face % len(faces.FACES)]
    return anatomy.Man(k.get('sex', 'male'), k.get('people'), age=k['age'], weight=k['weight'], free=True)


class Bodies:
    """Heads, eyes and hands on the page."""
    def __init__(self, page, skins, big=True):
        self.page = page
        for k in range(len(skins)):
            page.want(f'face{k}', *((1344, 704) if big else (1120, 588))), page.want(f'neck{k}', 440, 200), page.want(f'ear{k}', 150, 140)
        page.want('hand', 512, 496), page.want('eye', 128, 128)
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
        for n in self.page.sheets:                      # these have colours of their own: a tint of 1 leaves them as they are
            if n[:4] in ('face', 'neck'):
                self.page.nominal[n] = V(0.8, 0.8, 0.8)
            elif n[:3] == 'ear':
                self.page.nominal[n] = V(0.8, 0.8, 0.8)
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

    def skin_of(self, face, count, covered=9.0, skin=None):
        """Head and neck of this face, in so many triangles; what a helmet hides is left out."""
        import anatomy
        k = len(self.skins)
        skin = (faces.FACES[face % len(faces.FACES)]['skin'] if skin is None else skin) % k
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

    def hands(self, face, count, free=False):
        a = empty_handed(face) if free else faces.man(face)
        out = []
        for s in (0, 1):
            on = self.hand[s]
            t, good, pick = halves(self.f[on])
            uv = pick(self.uv[on])
            good = good & (uv[:, :, 1].max(1) < 0.25)
            u, inv = np.unique(t[good], return_inverse=True)
            out.append(Skin(a.p[u], inv.reshape(-1, 3), self.place(uv[good], 'hand', 0, s), a.w[u], 'skin').thin(count))
        return out



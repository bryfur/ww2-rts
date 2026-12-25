"""Meshes for men and horses, worked out with numpy and only then handed to Blender.

A vertex has a place, a place on the painted picture (paint.py), a tint, two bones and the weight of the first. The picture's
alpha says how much of the tint applies, so one picture serves every army:
    colour = picture.rgb * mix(1, tint, picture.a)
x forward, y left, z up; metres."""
import math
import numpy as np

TAU = 2 * math.pi


def V(*a):
    return np.array(a, float)


def unit(v):
    v = np.asarray(v, float)
    return v / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-12)


def smooth(a, b, x):
    t = np.clip((np.asarray(x, float) - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def srgb(h):
    """A colour written as we see it, '#5a5b4b', as light."""
    c = np.array([int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)])
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


class Mesh:
    LISTS = ('p', 'uv', 'tint', 'b0', 'b1', 'w', 'f', 'group', 'crease', 'kinds')

    def __init__(self):
        for k in self.LISTS:
            setattr(self, k, [])
        self.n, self.groups, self.kind = 0, 0, 'cloth'          # kind: the material of what is added from now on

    def add(self, p, uv, faces, tint, weight, crease=50.0, close=True):
        """weight: (bone, bone, share of the first), one of these per vertex, or a function of the place."""
        p, uv = np.asarray(p, float).reshape(-1, 3), np.asarray(uv, float).reshape(-1, 2)
        t = []
        for f in faces:
            for k in range(1, len(f) - 1):
                a, b, c = f[0], f[k], f[k + 1]
                if np.linalg.norm(np.cross(p[b] - p[a], p[c] - p[a])) > 2e-8:
                    t.append((a, b, c))
        t = np.array(t, int).reshape(-1, 3)
        if close and len(t):                    # a solid turned inside out: turn it back
            m = p.mean(0)
            if np.einsum('ij,ij->', p[t[:, 0]] - m, np.cross(p[t[:, 1]] - m, p[t[:, 2]] - m)) < 0:
                t = t[:, ::-1]
        if callable(weight):
            weight = [weight(q) for q in p]
        elif np.ndim(weight) == 1:
            weight = [weight] * len(p)
        self.p.append(p), self.uv.append(uv), self.tint.append(np.broadcast_to(np.asarray(tint, float), (len(p), 3)))
        self.b0 += [int(q[0]) for q in weight]
        self.b1 += [int(q[1]) for q in weight]
        self.w += [float(q[2]) for q in weight]
        self.f.append(t + self.n)
        self.group += [self.groups] * len(t)
        self.crease += [crease] * len(t)
        self.kinds += [self.kind] * len(t)
        self.n += len(p)
        self.groups += 1

    def join(self, other, r=None, t=(0, 0, 0), weight=None):
        """Adds a copy of the other, turned by the matrix r and moved by t; all of it on one weight if asked."""
        turn = r is not None and np.linalg.det(np.asarray(r, float)) < 0
        self.p += [(q if r is None else q @ np.asarray(r, float).T) + np.asarray(t, float) for q in other.p]
        self.uv += other.uv
        self.tint += other.tint
        self.b0 += other.b0 if weight is None else [weight[0]] * other.n
        self.b1 += other.b1 if weight is None else [weight[1]] * other.n
        self.w += other.w if weight is None else [weight[2]] * other.n
        self.f += [(f[:, ::-1] if turn else f) + self.n for f in other.f]
        self.group += [g + self.groups for g in other.group]
        self.crease += other.crease
        self.kinds += other.kinds
        self.n += other.n
        self.groups += other.groups
        return self

    def triangles(self):
        return sum(len(f) for f in self.f)

    def arrays(self):
        return dict(p=np.concatenate(self.p), uv=np.concatenate(self.uv), tint=np.concatenate(self.tint), b0=np.array(self.b0), b1=np.array(self.b1),
                    w=np.array(self.w), f=np.concatenate(self.f), group=np.array(self.group), crease=np.array(self.crease), kinds=self.kinds)


def corner_normals(a):
    """One normal per corner: faces of the same part that share the place are smoothed together, unless the edge is sharper than the crease."""
    p, f = a['p'], a['f']
    fn = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])
    area, un = np.linalg.norm(fn, axis=1), unit(fn)
    q = np.round(p * 2e4).astype(np.int64)[f.ravel()]
    where = np.c_[np.repeat(a['group'], 3), q]
    _, at = np.unique(where, axis=0, return_inverse=True)       # corners that share a place in the same part
    at = at.ravel()
    order = np.argsort(at, kind='stable')
    first = np.searchsorted(at[order], np.arange(at.max() + 1))
    many = np.diff(np.append(first, len(at)))
    n = many[at]                                # with how many each corner is averaged: all pairs of them
    me = np.repeat(np.arange(len(at)), n)
    start = np.repeat(np.append(0, np.cumsum(n)[:-1]), n)
    other = order[first[at[me]] + np.arange(len(me)) - start] // 3
    mine = me // 3
    lim = np.cos(np.radians(np.asarray(a['crease'], float)))
    good = np.einsum('ij,ij->i', un[mine], un[other]) >= lim[mine] - 1e-6
    out = np.zeros((len(at), 3))
    np.add.at(out, me[good], un[other[good]] * area[other[good], None])
    return unit(out + 1e-9 * np.repeat(un, 3, 0)).reshape(-1, 3, 3)


# ---- Charts: rectangles of the picture, in texels ----
ATLAS = 4096


class Chart:
    def __init__(self, x, y, w, h):
        self.x, self.y, self.w, self.h = x, y, w, h

    def at(self, u, v):                         # a texel and a half in, so that neighbours do not bleed; v runs up the picture
        e = 1.5
        return np.stack(np.broadcast_arrays((self.x + e + np.asarray(u, float) * (self.w - 2 * e)) / ATLAS, 1 - (self.y + e + (1 - np.asarray(v, float)) * (self.h - 2 * e)) / ATLAS), -1)

    def part(self, u0, u1, v0, v1):             # a piece of it as a chart of its own
        return Chart(self.x + u0 * self.w, self.y + (1 - v1) * self.h, (u1 - u0) * self.w, (v1 - v0) * self.h)


# ---- Shapes ----
def ring(c, e1, e2, a, b, n=0, back=None, right=None, power=2.0, start=0.0, phis=None):
    """A closed curve about c: a along e1, b along e2; `back` and `right` are the radii the other way. power above 2 is squarer."""
    phi = np.asarray(phis, float) if phis is not None else start + np.arange(n) * TAU / n
    cs, sn = np.cos(phi), np.sin(phi)
    k = 2 / power
    x, y = np.sign(cs) * np.abs(cs) ** k, np.sign(sn) * np.abs(sn) ** k
    back, right = a if back is None else back, b if right is None else right
    return np.asarray(c, float) + np.outer(np.where(x > 0, x * a, x * back), e1) + np.outer(np.where(y > 0, y * b, y * right), e2)


def loft(m, rings, chart, tint, weights, caps=(False, False), us=None, vs=None, crease=50.0, close=True, tips=(None, None)):
    """A skin over closed curves of equally many points. The seam is at the first point; caps close the ends, to a tip if one is given. weights: one per ring, one for all, or a function."""
    rings = [np.asarray(r, float) for r in rings]
    n, k = len(rings[0]), len(rings)
    us = np.arange(n + 1) / n if us is None else us
    if vs is None:
        d = [0.0]
        for i in range(1, k):
            d.append(d[-1] + max(1e-5, float(np.linalg.norm(rings[i] - rings[i - 1], axis=1).mean())))
        vs = np.array(d) / max(d[-1], 1e-9)
    p, uv, w, per = [], [], [], not callable(weights) and np.ndim(weights) == 2
    for i, r in enumerate(rings):
        p.append(np.vstack([r, r[:1]]))
        uv.append(chart.at(us, np.full(n + 1, vs[i])))
        w += [weights[i]] * (n + 1) if per else []
    faces = [(i * (n + 1) + j, i * (n + 1) + j + 1, (i + 1) * (n + 1) + j + 1, (i + 1) * (n + 1) + j) for i in range(k - 1) for j in range(n)]
    count = k * (n + 1)
    for end, row in ((0, 0), (1, k - 1)):
        if caps[end]:
            p.append(rings[row].mean(0, keepdims=True) if tips[end] is None else np.asarray(tips[end], float)[None])
            uv.append(chart.at([0.5], [vs[row]]))
            w += [weights[row]] if per else []
            for j in range(n):
                a, b = row * (n + 1) + j, row * (n + 1) + j + 1
                faces.append((count, b, a) if end == 0 else (count, a, b))
            count += 1
    m.add(np.vstack(p), np.vstack(uv), faces, tint, w if per else weights, crease, close)


def across(d, up=None):
    """Two directions square to d; the first as near to `up` as it goes."""
    d = unit(d)
    up = V(0, 0, 1) if up is None else unit(up)
    if abs(d @ up) > 0.95:
        up = V(1, 0, 0) if abs(d[0]) < 0.9 else V(0, 0, 1)
    e2 = unit(np.cross(d, up))
    return np.cross(e2, d), e2


def path(m, pts, radii, n, chart, tint, weight, caps=(True, True), up=None, power=2.0, crease=60.0, start=0.0):
    """A round thing along a line of points; radii: one per point, or (across `up`, along `up`)."""
    pts = [np.asarray(q, float) for q in pts]
    rings = []
    for i, c in enumerate(pts):
        e1, e2 = across(pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)], up)
        r = radii[i]
        rings.append(ring(c, e1, e2, r[1] if np.ndim(r) else r, r[0] if np.ndim(r) else r, n, power=power, start=start))
    loft(m, rings, chart, tint, weight, caps, crease=crease)


def tube(m, a, b, ra, rb, n, chart, tint, weight, caps=(True, True), **more):
    path(m, [a, b], [ra, rb], n, chart, tint, weight, caps, **more)


def box(m, lo, hi, chart, tint, weight, r=None, t=(0, 0, 0), taper=(1, 1), skip='', faces6=None):
    """A box from lo to hi; `taper` narrows the top in x and y. Every side shows the whole chart unless faces6 gives six. skip: sides never seen, of 'fblrud'."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    c, (x, y, z) = (lo + hi) / 2, (hi - lo) / 2
    r = np.eye(3) if r is None else np.asarray(r, float)
    ch = faces6 or [chart] * 6
    P, U, F = [], [], []
    tx, ty = x * taper[0], y * taper[1]
    for name, q, k in (('f', [(x, -y, -z), (x, y, -z), (tx, ty, z), (tx, -ty, z)], ch[0]), ('b', [(-x, y, -z), (-x, -y, -z), (-tx, -ty, z), (-tx, ty, z)], ch[1]),
                       ('l', [(x, y, -z), (-x, y, -z), (-tx, ty, z), (tx, ty, z)], ch[2]), ('r', [(-x, -y, -z), (x, -y, -z), (tx, -ty, z), (-tx, -ty, z)], ch[3]),
                       ('u', [(tx, -ty, z), (tx, ty, z), (-tx, ty, z), (-tx, -ty, z)], ch[4]), ('d', [(-x, -y, -z), (-x, y, -z), (x, y, -z), (x, -y, -z)], ch[5])):
        if name not in skip:
            i = len(P)
            P += q
            U += list(k.at([0, 1, 1, 0], [0, 0, 1, 1]))
            F.append((i, i + 1, i + 2, i + 3))
    m.add((np.array(P) + c) @ r.T + np.asarray(t, float), U, F, tint, weight, 40.0)


def ribbon(m, pts, normals, width, chart, tint, weight, thick=0.004, sides=True):
    """A strap: a flat band along points, lying on whatever the normals stand on."""
    pts, normals = np.asarray(pts, float), unit(normals)
    k, P, U, F, d = len(pts), [], [], [], [0.0]
    for i in range(1, k):
        d.append(d[-1] + np.linalg.norm(pts[i] - pts[i - 1]))
    for i in range(k):
        t = unit(pts[min(i + 1, k - 1)] - pts[max(i - 1, 0)])
        s, o = unit(np.cross(normals[i], t)) * width / 2, normals[i] * thick
        P += [pts[i] + s, pts[i] + s + o, pts[i] - s + o, pts[i] - s] if sides else [pts[i] + s + o, pts[i] - s + o]
        U += list(chart.at([0, 0.06, 0.94, 1] if sides else [0, 1], [d[i] / d[-1]] * (4 if sides else 2)))
    w = 4 if sides else 2
    F = [(i * w + j, i * w + j + 1, (i + 1) * w + j + 1, (i + 1) * w + j) for i in range(k - 1) for j in range(w - 1)]
    a, b, c = (np.array(P[F[1 if sides else 0][q]]) for q in (0, 1, 2))
    if np.cross(b - a, c - a) @ normals[0] < 0:
        F = [f[::-1] for f in F]
    m.add(P, U, F, tint, weight, 35.0, close=False)


# ---- Towards Blender ----
def occlusion(a, normals, rays=24, reach=0.45, bias=0.45):
    """How open every corner lies to its surroundings, in the pose the mesh is built in; more light comes from above."""
    import hashlib, os, tempfile
    from mathutils.bvhtree import BVHTree
    from mathutils import Vector
    key = hashlib.md5(np.round(a['p'], 5).tobytes() + a['f'].tobytes() + np.round(normals, 3).tobytes() + repr((rays, reach, bias)).encode()).hexdigest()
    kept = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'out', 'men-shadows', key + '.npy')      # worked out once for every shape
    if os.path.exists(kept):
        return np.load(kept).astype(float)
    tree = BVHTree.FromPolygons(a['p'].tolist(), a['f'].tolist())
    i = np.arange(rays) + 0.5
    r, th = np.sqrt(i / rays), i * math.pi * (3 - math.sqrt(5))
    local = np.stack([r * np.cos(th), r * np.sin(th), np.sqrt(1 - r * r)], 1)       # weighted by the cosine
    seen, out = {}, np.ones((len(a['f']), 3))
    for fi, t in enumerate(a['f']):
        for k, c in enumerate(t):
            n, p = normals[fi, k], a['p'][c]
            at = (*np.round(p * 1e3).astype(int), *np.round(n * 5).astype(int))
            if at not in seen:
                s = unit(np.cross(n, V(1, 0, 0) if abs(n[0]) < 0.7 else V(0, 1, 0)))
                d = local @ np.stack([s, np.cross(n, s), n])
                wt, o = 1 + bias * d[:, 2], Vector(p + n * 0.006)
                hit = [tree.ray_cast(o, Vector(q), reach)[3] for q in d]
                free = np.array([1.0 if h is None else min(1.0, h / reach) ** 0.7 for h in hit])
                seen[at] = float((free * wt).sum() / wt.sum())
            out[fi, k] = seen[at]
    os.makedirs(os.path.dirname(kept), exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=os.path.dirname(kept), suffix='.part', delete=False) as t:
        np.save(t, out.astype(np.float16))
    os.replace(t.name, kept)
    return out


def to_blender(mesh, name, materials, bones=None, collection=None, game=False):
    """materials: kind -> bpy material. game: as the exporter wants it, one material, UV map `uv`, and in `col` the tint with its shadow, sRGB-encoded."""
    import bpy
    a = mesh.arrays()
    n = corner_normals(a)
    q = np.round(a['p'] * 2e4).astype(int)
    vg = np.zeros(len(q), int)
    vg[a['f'].ravel()] = np.repeat(a['group'], 3)
    seen, where, keep = {}, np.zeros(len(q), int), []
    used = np.zeros(len(q), bool)
    used[a['f'].ravel()] = True
    for i in np.nonzero(used)[0]:                               # one vertex per place and part; corners keep their own places on the picture
        key = (vg[i], *q[i])
        if key not in seen:
            seen[key] = len(keep)
            keep.append(i)
        where[i] = seen[key]
    f = where[a['f']]
    good = (f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])        # whose corners fell together
    if not good.all():
        a.update({k: a[k][good] for k in ('f', 'group', 'crease')}, kinds=[k for k, g in zip(a['kinds'], good) if g])
        f, n = f[good], n[good]
    me = bpy.data.meshes.new(name)
    me.from_pydata(a['p'][keep].tolist(), [], f.tolist())
    me.uv_layers.new(name='uv' if game else 'paint').data.foreach_set('uv', a['uv'][a['f']].astype(np.float32).ravel())
    col, c = me.color_attributes.new('col' if game else 'tint', 'FLOAT_COLOR', 'CORNER'), a['tint'][a['f']]
    c = np.clip(c * np.clip(0.30 + 0.78 * occlusion(a, n), 0, 1)[..., None], 0, 1)
    if game:
        c = np.where(c <= 0.0031308, c * 12.92, 1.055 * np.maximum(c, 1e-9) ** (1 / 2.4) - 0.055)
        a['kinds'] = ['men'] * len(f)
    col.data.foreach_set('color', np.concatenate([c, np.ones((len(f), 3, 1))], -1).astype(np.float32).ravel())
    names = sorted(set(a['kinds']))
    for k in names:
        me.materials.append(materials[k])
    me.polygons.foreach_set('material_index', [names.index(k) for k in a['kinds']])
    me.polygons.foreach_set('use_smooth', np.ones(len(f), bool))
    me.normals_split_custom_set(n.reshape(-1, 3).tolist())
    ob = bpy.data.objects.new(name, me)
    (collection or bpy.context.scene.collection).objects.link(ob)
    if bones:
        groups = [ob.vertex_groups.new(name=b) for b in bones]
        for i, k in enumerate(keep):
            w = a['w'][k]
            groups[a['b0'][k]].add([i], w, 'ADD')
            if w < 0.999:
                groups[a['b1'][k]].add([i], 1 - w, 'ADD')
    return ob

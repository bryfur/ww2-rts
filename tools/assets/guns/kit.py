"""Shapes that guns, carts and aircraft are made of, on top of Blender. Metres; x forward, y left, z up.
A Part is one object: it gathers shells (closed little bodies), each with a material, in the coordinates of the whole model;
its origin is the hinge, axle or trunnion about which it moves.
The coarser levels come out of the same calls: every shell knows how to draw itself with fewer faces, and the ones that do most for
the outline are kept until the triangles are used up. Where that is not good enough, `with p.levels(2, 3):` gives those levels a shape of their own."""
import bpy, math
import contextlib
import numpy as np
from math import sin, cos, pi, radians, hypot, tau
from mathutils import Matrix, Vector as V


def look(a, b, up=(0, 0, 1)):
    """A frame at a with x towards b and z as near to up as can be."""
    a, b = V(a), V(b)
    x = (b - a).normalized()
    y = V(up).cross(x)
    if y.length < 1e-4: y = V((0, 1, 0)).cross(x) if abs(x.y) < .9 else V((1, 0, 0)).cross(x)
    y.normalize()
    z = x.cross(y)
    m = Matrix((x, y, z)).transposed().to_4x4()
    m.translation = a
    return m


def at(x=0, y=0, z=0, rx=0, ry=0, rz=0):
    """Moved, and turned in degrees: about x first, then y (nose down is positive), then z."""
    return Matrix.Translation((x, y, z)) @ Matrix.Rotation(radians(rz), 4, 'Z') @ Matrix.Rotation(radians(ry), 4, 'Y') @ Matrix.Rotation(radians(rx), 4, 'X')


def mix(a, b, t): return V(a).lerp(V(b), t)


LIMITS = {'gun': (5000, 1500, 350, 90), 'vehicle': (9000, 2500, 600, 140), 'aircraft': (9000, 2500, 600, 140), 'small': (1500, 400, 100, 24), 'big': (12000, 4000, 900, 200)}


def simple(p, tol, closed=False):
    """A line with the points left out that are nearer than tol to the straight way between their neighbours."""
    if tol <= 0 or len(p) < 3: return p
    q = [V((*a, 0)) if len(a) == 2 else V(a) for a in p]
    def cut(i, j):
        a, b = q[i], q[j]
        far, at_ = 0, None
        for k in range(i + 1, j):
            d = b - a
            t = max(0, min(1, (q[k] - a).dot(d) / d.length_squared)) if d.length > 1e-9 else 0
            e = (q[k] - a - d * t).length
            if e > far: far, at_ = e, k
        return cut(i, at_)[:-1] + cut(at_, j) if far > tol else [i, j]
    if not closed: return [p[i] for i in cut(0, len(p) - 1)]
    k = max(range(len(p)), key=lambda i: (q[i] - q[0]).length)
    r = cut(0, k)[:-1]
    q2, q = q, q[k:] + q[:1]
    r += [i + k for i in cut(0, len(q) - 1)[:-1]]
    return [p[i] for i in r] if len(r) > 2 else p


def covers(tri, lo, size):
    """The cells that triangles cover: from the front, the side and above on the grid of the check in common/finish.py, then from two corners."""
    n = 96
    out = np.zeros((5, n, n), bool)
    p = tri.reshape(-1, 3)
    flat = [(p[:, q] - lo[q]) / size * (n - 4) + 2 for q in ([1, 2], [0, 2], [0, 1])]
    for s in (1, -1):
        c = (p - lo) / size - .5
        flat.append(np.stack([(c[:, 0] + s * c[:, 1]) * .5 + .5, (-c[:, 0] * s * .3 + c[:, 1] * .3 + c[:, 2] * .8) * .5 + .7], 1) * n)
    for g, q in zip(out, flat):
        for t in q.reshape(-1, 3, 2):
            a, b = np.clip(np.floor(t.min(0)), 0, n).astype(int), np.clip(np.ceil(t.max(0)) + 1, 0, n).astype(int)
            if (b <= a).any(): continue
            ys, xs = np.mgrid[a[1]:b[1], a[0]:b[0]]
            x, y = xs + .5, ys + .5
            d = lambda i, j: (t[j, 0] - t[i, 0]) * (y - t[i, 1]) - (t[j, 1] - t[i, 1]) * (x - t[i, 0])
            e = np.stack([d(0, 1), d(1, 2), d(2, 0)])
            g[a[1]:b[1], a[0]:b[0]] |= (e >= -.6).all(0) | (e <= .6).all(0)
    return out


def wider(g):
    o = g.copy()
    o[:, 1:] |= g[:, :-1]; o[:, :-1] |= g[:, 1:]                # a cross, no corners: as in common/finish.py
    o[:, :, 1:] |= g[:, :, :-1]; o[:, :, :-1] |= g[:, :, 1:]
    return o


def fit(got, want):
    """How alike two outlines are, from the front, the side and above, with one cell of play."""
    a, b = wider(got), wider(want)
    return [min((want[i] & a[i]).sum() / max(1, want[i].sum()), (got[i] & b[i]).sum() / max(1, got[i].sum())) for i in range(3)]


def paired(pool):
    """Left and right of the same thing go together: half a shield looks worse than none."""
    out = []
    def key(q, side):
        a = q[2].reshape(-1, 3)
        lo, hi = a.min(0), a.max(0)
        if side < 0: lo, hi = np.array([lo[0], -hi[1], lo[2]]), np.array([hi[0], -lo[1], hi[2]])
        return (q[3], *np.round((*lo, *hi), 2))
    wait = {}
    for q in pool:
        k = key(q, -1)
        if wait.get(k):
            o = wait[k].pop()
            o[0] = o[0] + q[0]; o[2] = np.concatenate([o[2], q[2]]); o[3] += q[3]; o[4] += q[4]
        else: out.append(q); wait.setdefault(key(q, 1), []).append(q)
    return out


class Part:
    def __init__(s, model, name, origin=(0, 0, 0), parent=None, turn=0, **props):
        s.model, s.name, s.origin, s.parent, s.turn, s.props = model, name, V(origin), parent, turn, props
        s.items, s.frame, s.same, s.shown = [], Matrix.Identity(4), None, (0, 1, 2, 3)

    @contextlib.contextmanager
    def levels(s, *which):
        """What is made inside belongs to these levels of detail only."""
        was, s.shown = s.shown, which
        yield s
        s.shown = was

    @contextlib.contextmanager
    def at(s, M):
        """What is made inside is placed by a frame."""
        was, s.frame = s.frame, s.frame @ M
        yield s
        s.frame = was

    def item(s, draw, mat, M, smooth):
        """draw(level) gives points and faces, or nothing."""
        s.items.append((draw, mat, s.frame @ M if M is not None else s.frame.copy(), smooth, s.shown))
        return s

    def shell(s, v, f, mat, M=None, smooth=True):
        """Faces counter-clockwise seen from outside; a frame that mirrors turns them round."""
        return s.item(lambda level: (v, f), mat, M, smooth)

    # ---- flat things
    def box(s, x0, x1, y0, y1, z0, z1, mat, ch=0, M=None, top=None):
        """top: (dx0, dx1, dy0, dy1) by which the upper face is drawn in on each side."""
        x0, x1, y0, y1, z0, z1 = min(x0, x1), max(x0, x1), min(y0, y1), max(y0, y1), min(z0, z1), max(z0, z1)
        a, b, c, d = top or (0, 0, 0, 0)
        lo = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)]
        hi = [(x0 + a, y0 + c, z1), (x1 - b, y0 + c, z1), (x1 - b, y1 - d, z1), (x0 + a, y1 - d, z1)]
        return s.hexa(lo, hi, mat, ch, M)

    def hexa(s, lo, hi, mat, ch=0, M=None):
        """Eight corners: the lower four counter-clockwise from above, then the upper four."""
        p = [V(q) for q in list(lo) + list(hi)]
        f = [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
        fine = s.chamfered(p, f, ch) if ch else (p, f)
        return s.item(lambda level: (p, f[1:] if level > 2 else f) if level else fine, mat, M, False)         # nobody sees the underside from two kilometres

    @staticmethod
    def chamfered(p, f, ch):
        """Each face drawn in by ch, joined by the bevels along edges and corners."""
        v, at_ = [], {}
        for i, q in enumerate(f):
            for k in range(4):
                o, a, b = p[q[k]], p[q[k - 1]], p[q[(k + 1) % 4]]
                da, db = a - o, b - o
                c = min(ch, da.length * .45, db.length * .45)
                at_[i, q[k]] = len(v); v.append(o + da.normalized() * c + db.normalized() * c)
        g = [[at_[i, c] for c in q] for i, q in enumerate(f)]
        edge = {}
        for i, q in enumerate(f):
            for k in range(4): edge[q[k], q[(k + 1) % 4]] = i
        for (a, b), i in edge.items():
            if a < b:
                j = edge[b, a]
                g.append([at_[i, b], at_[i, a], at_[j, a], at_[j, b]])
        for c in range(8):
            near = [(i, q) for i, q in enumerate(f) if c in q]
            i, q = near[0]                                      # round the corner, face after face
            ring, prev = [i], None
            for _ in range(2):
                q = f[ring[-1]]; k = q.index(c)
                ring.append(edge[c, q[k - 1]])
            g.append([at_[j, c] for j in ring][::-1])
            n = (V(v[g[-1][1]]) - V(v[g[-1][0]])).cross(V(v[g[-1][2]]) - V(v[g[-1][0]]))
            if n.dot(sum((V(v[t]) for t in g[-1]), V((0, 0, 0))) / 3 - sum(p, V((0, 0, 0))) / 8) < 0: g[-1].reverse()
        return v, g

    def beam(s, a, b, w, h, mat, w1=None, h1=None, up=(0, 0, 1), ch=0):
        """A bar from a to b, w wide and h high about its middle line, w1 by h1 at the far end."""
        w1, h1 = w if w1 is None else w1, h if h1 is None else h1
        l = (V(b) - V(a)).length
        lo = [(0, -w / 2, -h / 2), (l, -w1 / 2, -h1 / 2), (l, w1 / 2, -h1 / 2), (0, w / 2, -h / 2)]
        hi = [(0, -w / 2, h / 2), (l, -w1 / 2, h1 / 2), (l, w1 / 2, h1 / 2), (0, w / 2, h / 2)]
        return s.hexa(lo, hi, mat, ch, look(a, b, up))

    def prism(s, outline, a, b, mat, axis='y', M=None, holes=False):
        """An outline pushed from a to b along an axis: (x, z) for y, (y, z) for x, (x, y) for z."""
        a, b = min(a, b), max(a, b)
        put = {'y': lambda p, t: (p[0], t, p[1]), 'x': lambda p, t: (t, p[0], p[1]), 'z': lambda p, t: (p[0], p[1], t)}[axis]
        def draw(level):
            o = simple(list(outline), (0, .004, .045, .11)[level], True)
            if sum(o[i - 1][0] * o[i][1] - o[i][0] * o[i - 1][1] for i in range(len(o))) < 0: o.reverse()
            n = len(o)
            f = [list(range(n))[::-1], list(range(n, 2 * n))] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
            if axis == 'y': f = [list(q)[::-1] for q in f]
            return [put(p, a) for p in o] + [put(p, b) for p in o], f
        return s.item(draw, mat, M, False)

    def sheet(s, v, faces, t, mat, M=None):
        """Bent plate: the faces (counter-clockwise seen from the front) are its front; t thick behind."""
        v = [V(p) for p in v]
        whole, faces = faces, []
        for q in whole:                                         # a twisted face is cut here, front and back along the same line; else each side is cut its own way and one looks out through the other
            n = (v[q[1]] - v[q[0]]).cross(v[q[2]] - v[q[0]]); n = n.normalized() if n.length else n
            flat = len(q) < 4 or max(abs(n.dot(v[i] - v[q[0]])) for i in q[3:]) < t * .2
            faces += [tuple(q)] if flat else [(q[0], q[k], q[k + 1]) for k in range(1, len(q) - 1)]
        nor, own = [V((0, 0, 0)) for _ in v], [[] for _ in v]
        for q in faces:
            n = V((0, 0, 0))
            for i in range(len(q)): n += v[q[i - 1]].cross(v[q[i]])
            n.normalize()
            for i in q: nor[i] += n; own[i].append(n)
        n = len(v)
        back = []
        for i, p in enumerate(v):                               # at a bend further, so that the plate is t thick on both sides of it
            u = nor[i].normalized() if nor[i].length else V((0, 0, 0)); back.append(p - u * (t / max(.45, min((u.dot(n) for n in own[i]), default=1))))
        edge = {(q[i - 1], q[i]) for q in faces for i in range(len(q))}
        f = [list(q) for q in faces] + [[n + i for i in q][::-1] for q in faces]
        rim = [(b, a, n + a, n + b) for a, b in edge if (b, a) not in edge]
        return s.item(lambda level: (v + back, f if level > 1 else f + rim), mat, M, False)

    # ---- round things
    def lathe(s, profile, n, mat, M=None, closed=False, caps=(1, 1), smooth=True):
        """(x, radius) points turned about x, going forward along x on the outside. closed: a ring like a tyre."""
        big = max(r for _, r in profile)
        def draw(level):
            m = n if not level else max(3 if closed or level > 2 else 4, min(n, (0, round(n * .62), 6 if big > .1 else 5, 4 if big > .06 else 3)[level]))
            if closed and level: m = max(6, m)
            pr = profile if not level or closed else simple(list(profile), (0, .005, .03, .08)[level])
            cut = False
            if level > 1 and not closed:                        # no hollow muzzles from afar
                for i in range(1, len(pr)):
                    if pr[i][0] <= pr[i - 1][0] and i > len(pr) // 2: pr, cut = pr[:i + (pr[i][1] < 1e-5)], True; break
            v, f, ring = [], [], []
            for x, r in pr:
                if r < 1e-5: ring.append([len(v)]); v.append((x, 0, 0))
                else: ring.append(list(range(len(v), len(v) + m))); v += [(x, r * cos(tau * k / m), r * sin(tau * k / m)) for k in range(m)]
            for a, b in list(zip(ring, ring[1:])) + ([(ring[-1], ring[0])] if closed else []):
                for k in range(m):
                    j = (k + 1) % m
                    if len(a) == 1 and len(b) == 1: break
                    if len(a) == 1: f.append((a[0], b[k], b[j])[::-1])
                    elif len(b) == 1: f.append((a[k], b[0], a[j])[::-1])
                    else: f.append((a[k], b[k], b[j], a[j])[::-1])
            if not closed:
                if len(ring[0]) > 1 and caps[0]: f.append(ring[0][::-1])
                if len(ring[-1]) > 1 and (caps[1] or cut): f.append(ring[-1])
            return v, f
        return s.item(draw, mat, M, smooth)

    def tube(s, a, b, r, mat, r1=None, n=8, up=(0, 0, 1)):
        l = (V(b) - V(a)).length
        return s.lathe([(0, r), (l, r if r1 is None else r1)], n, mat, look(a, b, up))

    def turned(s, a, b, profile, mat, n=10):
        """Along a to b: profile (part of the way 0..1, radius)."""
        l = (V(b) - V(a)).length
        return s.lathe([(t * l, r) for t, r in profile], n, mat, look(a, b))

    def sweep(s, pts, r, mat, n=5, closed=False):
        """A bent rod or hose through points."""
        def draw(level):
            m = (n, max(3, n - 2), 3, 3)[level]
            p = [V(q) for q in pts]
            if level: p = simple(p, (0, .01, .05, .1)[level], closed)
            v, f, k, up = [], [], len(p), None
            for i, q in enumerate(p):
                a = p[i - 1] if i or closed else q
                b = p[(i + 1) % k] if i < k - 1 or closed else q
                d = (b - a).normalized()
                if up is None: up = V((0, 0, 1)) if abs(d.z) < .9 else V((1, 0, 0))
                y = up.cross(d).normalized(); up = d.cross(y)
                rr = r[i] if isinstance(r, (list, tuple)) and not level else max(r) if isinstance(r, (list, tuple)) else r
                v += [q + (y * cos(tau * j / m) + up * sin(tau * j / m)) * rr for j in range(m)]
            for i in range(k if closed else k - 1):
                a, b = i * m, (i + 1) % k * m
                f += [(a + j, a + (j + 1) % m, b + (j + 1) % m, b + j) for j in range(m)]
            if not closed: f += [list(range(m))[::-1], list(range((k - 1) * m, k * m))]
            return v, f
        return s.item(draw, mat, None, True)

    def ring(s, c, axis, r, thick, mat, n=16, m=4, wide=None):
        """A hoop: round if wide is not given, else a flat band `wide` along the axis and `thick` deep."""
        M = look(c, V(c) + V(axis))
        if wide is None: pr = [(-cos(tau * k / m) * thick, r + sin(tau * k / m) * thick) for k in range(m)]
        else: pr = [(-wide / 2, r), (wide / 2, r), (wide / 2, r - thick), (-wide / 2, r - thick)]
        return s.lathe(pr, n, mat, M, closed=True)

    def handwheel(s, c, axis, r, mat, spokes=4, n=12, handle=True, rod=.012):
        if handle: s.model.hubs.append(s.frame @ V(c))           # what a man's hands look for
        s.ring(c, axis, r, rod, mat, n, 4)
        M = look(c, V(c) + V(axis))
        s.lathe([(-.03, .025), (.03, .025)], 6, mat, M)
        for k in range(spokes):
            a = tau * k / spokes + .4
            s.beam(M @ V((0, cos(a) * .015, sin(a) * .015)), M @ V((0, cos(a) * r, sin(a) * r)), .016, .01, mat, up=axis)
        if handle: s.lathe([(0, .012), (.09, .014)], 5, mat, M @ Matrix.Translation((0, r, 0)))
        return s

    def rivets(s, pts, axis, r, mat, h=None):
        """Low four-sided studs; only where they are big enough to be seen."""
        for p in pts: s.lathe([(0, r), (h or r * .6, r * .6)], 4, mat, look(p, V(p) + V(axis)), caps=(0, 1), smooth=False)
        return s

    # ---- made into an object
    def mesh(s, level=0, keep=None):
        """keep: the numbers of the shells that this level can afford."""
        import bmesh
        v, f, mi, sm, mats = [], [], [], [], []
        inv = Matrix.Translation(-s.origin)
        for i, (draw, mat, T, smooth, shown) in enumerate(s.items):
            if level not in shown or keep is not None and i not in keep: continue
            p, q = draw(level)
            if mat not in mats: mats.append(mat)
            n, flip = len(v), T.determinant() < 0
            v += [inv @ (T @ V(x)) for x in p]
            for g in q: g = [n + j for j in g]; f.append(g[::-1] if flip else g); mi.append(mats.index(mat)); sm.append(smooth)
        me = bpy.data.meshes.new(f'{s.model.name}.{s.name}.{level}')
        me.from_pydata(v, [], f)
        for m in mats: me.materials.append(s.model.material(m))
        me.polygons.foreach_set('material_index', mi)
        me.polygons.foreach_set('use_smooth', sm)
        me.validate(clean_customdata=False)
        bm = bmesh.new(); bm.from_mesh(me)
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
        for e in bm.edges:                                      # corners stay sharp, round things round
            e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(0) < radians(42)
        bm.to_mesh(me); bm.free()
        return me


SUFFIX = ['']
class Model:
    """One Blender collection; parts and places in it. materials: name -> function that makes it."""
    def __init__(s, name, materials, **props):
        s.hubs = []; name += SUFFIX[0]; s.name, s.parts, s.places, s.clips, s.made, s.materials, s.props = name, [], [], {}, {}, materials, props

    def material(s, name):
        if name not in s.made: s.made[name] = s.materials[name]()
        return s.made[name]

    def part(s, name, origin=(0, 0, 0), parent=None, turn=0, **props):
        p = Part(s, name, origin, parent, turn, **props); s.parts.append(p); return p

    def copy(s, part, name, origin, turn=0, **props):
        """The same mesh again somewhere else (the other wheel)."""
        p = Part(s, name, origin, part.parent, turn, **props); p.same = part; s.parts.append(p); return p

    def place(s, name, p, d=(1, 0, 0), parent=None, clip=''):
        """clip: the movement of the man who stands or sits there."""
        s.places.append((name, V(p), V(d), parent)); s.clips[name] = clip; return s

    def build(s, kind='gun', levels=(1, 2, 3)):
        for n, *_ in s.places:                                  # who sits on a cart and names no movement: the driver with the reins, others with their hands on their knees
            if n.startswith('seat_') and not s.clips.get(n): s.clips[n] = 'Drive' if n == 'seat_1' and any(q[0].startswith('horse_') for q in s.places) and not s.name.startswith('Limber') else 'SitSeat'
        top = bpy.data.collections.new(s.name)
        bpy.context.scene.collection.children.link(top)
        top['kind'] = kind
        col = bpy.data.collections.new(s.name + '_0'); top.children.link(col)
        for k, v in s.props.items(): top[k] = v
        obj, mesh = {}, {}
        for p in s.parts:
            me = mesh[p.name] = mesh[p.same.name] if p.same else p.mesh(0)
            o = obj[p.name] = bpy.data.objects.new(p.name, me); o['part'] = p.name
            col.objects.link(o)
            o.matrix_world = Matrix.Translation(p.origin) @ Matrix.Rotation(radians(p.turn), 4, 'Z')
            for k, v in p.props.items(): o[k] = v
        bpy.context.view_layer.update()
        for p in s.parts:
            if p.parent: s.under(obj[p.name], obj[p.parent])
        for name, at_, d, parent in s.places:
            o = bpy.data.objects.new(name, None)
            col.objects.link(o)
            o.empty_display_size = .2
            if s.clips.get(name): o['clip'] = s.clips[name]
            o.matrix_world = look(at_, at_ + d)
            if parent: s.under(o, obj[parent])
        bpy.context.view_layer.update()
        s.collection, s.objects, s.near = top, obj, col
        for i in levels: s.coarse(i, LIMITS[kind][i])
        return s

    def choose(s, level, limit):
        """For a level: of all shells, in their simple form, those that fill most of the outline for their triangles. {part: numbers of shells}"""
        def shells(level):
            pool = []
            for p in s.parts:
                if p.same: continue
                twins = [q for q in s.parts if q.same is p]
                for i, (draw, mat, T, smooth, shown) in enumerate(p.items):
                    if level not in shown or mat == 'wire': continue            # wires are drawn close by and never count in the outline
                    v, f = draw(level)
                    if not f: continue
                    w = np.array([T @ V(x) for x in v], 'f4')
                    t = np.array([(q[0], q[k], q[k + 1]) for q in f for k in range(1, len(q) - 1)])
                    tri = w[t]
                    area = float(np.linalg.norm(np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]), axis=1).sum()) / 2
                    put = [tri] + [(tri - np.array(p.origin)) @ np.array(Matrix.Rotation(radians(q.turn - p.turn), 3, 'Z').transposed(), 'f4') + np.array(q.origin) for q in twins]
                    pool.append([[(p, i)], 0, np.concatenate(put), len(t) * len(put), area * len(put), len(shown) < 4 and level > 1])
            return pool
        near = shells(0)
        allp = np.concatenate([q[2] for q in near])
        lo = allp.reshape(-1, 3).min(0); size = float((allp.reshape(-1, 3).max(0) - lo).max())
        if not hasattr(s, 'outline'): s.outline = covers(allp, lo, size)
        want, room = s.outline, wider(s.outline)
        pool = paired(shells(level))
        for q in pool: q.append(covers(q[2], lo, size))
        limit = int(limit * .985)
        cell = (size / 92) ** 2
        def fill(chosen, ban=(), area=.01):
            chosen = list(chosen)
            have, left = np.zeros_like(want), limit - sum(q[3] for q in chosen)
            for q in chosen: have |= q[-1]
            rest = [q for q in pool if not any(q is c for c in chosen) and not any(q is c for c in ban)]
            while True:
                seen = wider(have)                              # what is next to something shown counts half
                best, most = None, 0
                for q in rest:
                    if q[3] > left: continue
                    new = q[-1] & ~have
                    g = ((new & want & ~seen).sum() + .5 * (new & want & seen).sum() - .7 * (new & ~room).sum() + q[4] / cell * area + (1e6 if q[5] else 0)) / q[3]
                    if g > most: best, most = q, g
                if best is None: return chosen, have
                chosen.append(best); have |= best[-1]; left -= best[3]
                rest = [q for q in rest if q is not best]
        def worth(have): f = fit(have, want); return min(f) + .15 * sum(f)
        chosen, have = max((fill([], area=a) for a in ((.01,) if level < 2 else (.0, .01, .04))), key=lambda c: worth(c[1]))
        good, tries = worth(have), 0
        while level > 1 and tries < 3:                          # would it be better without one of them?
            tries += 1; better = False
            for q in sorted(chosen, key=lambda q: -q[3]):
                if q[5] or not any(c is q for c in chosen): continue           # a shape made for this level stays
                c2, h2 = fill([c for c in chosen if c is not q], [q])
                if worth(h2) > good + .002: chosen, have, good, better = c2, h2, worth(h2), True
            if not better: break
        if level > 1 and min(fit(have, want)) < (.92, .82)[level - 2]:  # luck helps where greed gets stuck
            import random
            r = random.Random(level)
            for _ in range(24):
                some = [q for q in chosen if q[5] or r.random() < .7]
                gone = [q for q in chosen if not any(q is c for c in some)]
                c2, h2 = fill(some, gone, r.choice((0, .01, .05)))
                if worth(h2) > good + .002: chosen, have, good = c2, h2, worth(h2)
        s.fits = getattr(s, 'fits', {}); s.fits[level] = [round(float(v), 2) for v in fit(have, want)]
        keep = {}
        for q in chosen:
            for part, i in q[0]: keep.setdefault(part.name, set()).add(i)
        return keep

    def coarse(s, level, limit):
        keep = s.choose(level, limit)
        if any(q[1] == 'wire' for p in s.parts for q in p.items): s.collection['thin'] = True
        col = bpy.data.collections.new(f'{s.name}_{level}'); s.collection.children.link(col)
        col.hide_render = True
        mesh = {}
        for p in s.parts:
            k = p.same.name if p.same else p.name
            if k not in keep: continue
            if k not in mesh: mesh[k] = (p.same or p).mesh(level, keep[k])
            o = bpy.data.objects.new(p.name, mesh[k]); o['part'] = p.name; col.objects.link(o)
            o.matrix_world = Matrix.Translation(p.origin) @ Matrix.Rotation(radians(p.turn), 4, 'Z')
            for a, b in p.props.items(): o[a] = b
        return col

    @staticmethod
    def under(o, parent):
        w = o.matrix_world.copy()
        o.parent = parent
        o.matrix_parent_inverse = Matrix.Identity(4)
        o.matrix_basis = parent.matrix_world.inverted() @ w

    @staticmethod
    def tri(o): return sum(len(p.vertices) - 2 for p in o.data.polygons)
    def triangles(s): return {n: sum(len(p.vertices) - 2 for p in o.data.polygons) for n, o in s.objects.items()}

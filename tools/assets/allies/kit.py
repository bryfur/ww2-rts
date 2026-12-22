"""Parts vehicles are built from: plates, lathed and lofted bodies, wheels, belts, small fittings.

A Mesh collects faces in plain Python and becomes one Blender object; a Model collects the moving parts of a vehicle.
Metres, x forward, y left, z up. Faces are given anticlockwise as seen from outside. Every quad knows the distance to
its own edges ("plate" and "size" attributes), so that the paint can put rivets and worn edges there without any mesh.
"""
import bpy, math
from contextlib import contextmanager
from mathutils import Matrix, Vector

V = Vector
TAU = math.tau


def circle(r, n, cx=0.0, cy=0.0, a0=0.0, a1=TAU):
    """n points on a circle (or n + 1 on an arc) in a plane"""
    full = abs(a1 - a0 - TAU) < 1e-6
    k = n if full else n + 1
    return [(cx + r * math.cos(a0 + (a1 - a0) * i / n), cy + r * math.sin(a0 + (a1 - a0) * i / n)) for i in range(k)]


def rounded(points, radii, n=3):
    """a closed 2D outline with its corners rounded; radii is one number or one for each corner"""
    out = []
    m = len(points)
    for i, p in enumerate(points):
        r = radii if isinstance(radii, (int, float)) else radii[i]
        p, a, b = V(p), V(points[i - 1]), V(points[(i + 1) % m])
        if r <= 0:
            out.append(tuple(p)); continue
        u, w = (a - p), (b - p)
        half = u.angle(w) / 2
        d = min(r / math.tan(half), u.length * .499, w.length * .499)
        s, e = p + u.normalized() * d, p + w.normalized() * d
        for k in range(n + 1):                      # a parabola through the two tangent points is close enough
            t = k / n
            out.append(tuple(s * (1 - t) ** 2 + p * 2 * t * (1 - t) * .72 + (s + e) * t * (1 - t) * .28 + e * t ** 2))
    return out


class Mesh:
    def __init__(self, name, origin=(0, 0, 0)):
        self.name, self.origin = name, V(origin)
        self.v, self.f, self.mat, self.smooth, self.plate, self.size = [], [], [], [], [], []
        self.m = Matrix.Identity(4)
        self.material, self.rivet = 'paint', 0.0

    # Placing: everything inside is moved, turned or mirrored
    @contextmanager
    def at(self, pos=(0, 0, 0), rx=0, ry=0, rz=0, scale=(1, 1, 1)):
        old = self.m
        self.m = old @ Matrix.Translation(V(pos)) @ Matrix.Rotation(math.radians(rz), 4, 'Z') @ Matrix.Rotation(math.radians(ry), 4, 'Y') \
            @ Matrix.Rotation(math.radians(rx), 4, 'X') @ Matrix.Diagonal((*scale, 1))
        yield self
        self.m = old

    @contextmanager
    def frame(self, origin, along, normal):
        """x along, z out of the surface: for things that sit on a sloped plate"""
        old = self.m
        z = V(normal).normalized(); x = V(along); x = (x - z * x.dot(z)).normalized(); y = z.cross(x)
        f = Matrix((x, y, z)).transposed().to_4x4(); f.translation = V(origin)
        self.m = old @ f
        yield self
        self.m = old

    @contextmanager
    def of(self, material=None, rivet=None):
        old = self.material, self.rivet
        if material is not None: self.material = material
        if rivet is not None: self.rivet = rivet
        yield self
        self.material, self.rivet = old

    @contextmanager
    def both(self):
        """whatever is made inside stands on the left; make it on the right as well"""
        nv, nf = len(self.v), len(self.f)
        yield self
        self.mirror(nv, nf)

    def mirror(self, nv, nf):
        k = len(self.v) - nv
        self.v += [V((p.x, -p.y, p.z)) for p in self.v[nv:]]
        for i in range(nf, len(self.f)):
            self.f.append([j + k if j >= nv else j for j in reversed(self.f[i])])
            self.plate.append(list(reversed(self.plate[i])))
            for a in (self.mat, self.smooth, self.size): a.append(a[i])

    # Faces
    def add(self, pts):
        b = len(self.v)
        self.v += [self.m @ V(p) for p in pts]
        return list(range(b, b + len(pts)))

    def face(self, idx, smooth=False):
        if self.m.determinant() < 0: idx = list(reversed(idx))
        n = len(idx)
        self.f.append(idx); self.mat.append(self.material); self.smooth.append(smooth)
        if n == 4 and not smooth:
            p = [self.v[i] for i in idx]
            w = ((p[1] - p[0]).length + (p[2] - p[3]).length) / 2
            h = ((p[2] - p[1]).length + (p[3] - p[0]).length) / 2
            self.plate.append([(0, 0), (w, 0), (w, h), (0, h)]); self.size.append((w, h, self.rivet))
        else:
            self.plate.append([(9, 9)] * n); self.size.append((99, 99, 0))

    def poly(self, pts, flip=False):
        i = self.add(pts); self.face(i[::-1] if flip else i)

    quad = lambda self, a, b, c, d: self.poly((a, b, c, d))

    def hexa(self, lo, hi, bottom=True, top=True):
        """a body between two rings of as many points, each anticlockwise from above"""
        n = len(lo); a, b = self.add(lo), self.add(hi)
        for i in range(n):
            j = (i + 1) % n; self.face([a[i], a[j], b[j], b[i]])
        if top: self.face(b)
        if bottom: self.face(a[::-1])

    def box(self, x0, x1, y0, y1, z0, z1, bottom=True, inset=0):
        i = inset
        self.hexa([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)],
                  [(x0 + i, y0 + i, z1), (x1 - i, y0 + i, z1), (x1 - i, y1 - i, z1), (x0 + i, y1 - i, z1)], bottom)

    def prism(self, outline, y0, y1, caps=(True, True), smooth=False):
        """an outline in x, z (anticlockwise as seen from the right, with x to the right) stretched from y0 to y1"""
        area = sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(outline, outline[1:] + outline[:1]))
        if area < 0: outline = outline[::-1]
        a = self.add([(x, y0, z) for x, z in outline]); b = self.add([(x, y1, z) for x, z in outline]); n = len(a)
        for i in range(n):
            j = (i + 1) % n; self.face([a[j], a[i], b[i], b[j]], smooth)
        if caps[0]: self.face(a)
        if caps[1]: self.face(b[::-1])

    def loft(self, rings, caps=(False, True), smooth=True, closed=True):
        """rings of equally many 3D points, anticlockwise from above, from the bottom up"""
        r = [self.add(k) for k in rings]; n = len(r[0])
        for a, b in zip(r, r[1:]):
            for i in range(n if closed else n - 1):
                j = (i + 1) % n; self.face([a[i], a[j], b[j], b[i]], smooth)
        if caps[0]: self.face(r[0][::-1])
        if caps[1]: self.face(r[-1])

    def lathe(self, profile, n=16, axis='z', a0=0.0, a1=TAU, smooth=True, caps=True):
        """a profile of (radius, height) from the bottom up, turned about an axis; radius 0 closes it"""
        put = {'z': lambda r, a, h: (r * math.cos(a), r * math.sin(a), h), 'y': lambda r, a, h: (r * math.sin(a), h, r * math.cos(a)),
               'x': lambda r, a, h: (h, r * math.cos(a), r * math.sin(a))}[axis]
        full = abs(a1 - a0 - TAU) < 1e-6; k = n if full else n + 1
        rings = [self.add([put(r, a0 + (a1 - a0) * i / n, h) for i in range(k)] if r > 0 else [put(0, 0, h)]) for r, h in profile]
        for a, b in zip(rings, rings[1:]):
            for i in range(n):
                j = (i + 1) % k
                if len(a) == 1 and len(b) == 1: continue
                if len(a) == 1: self.face([a[0], b[j], b[i]], smooth)
                elif len(b) == 1: self.face([a[i], a[j], b[0]], smooth)
                else: self.face([a[i], a[j], b[j], b[i]], smooth)
        if caps and full:
            if len(rings[0]) > 1: self.face(rings[0][::-1])
            if len(rings[-1]) > 1: self.face(rings[-1])

    def cyl(self, r, h0, h1, n=12, axis='z', bevel=0.0, caps=True):
        p = [(r, h0), (r, h1)] if not bevel else [(r - bevel, h0), (r, h0 + bevel), (r, h1 - bevel), (r - bevel, h1)]
        self.lathe(p, n, axis, caps=caps)

    def tube(self, path, r, n=6, caps=True):
        """a rod or pipe along points; r is one radius or one for each point"""
        path = [V(p) for p in path]; rings = []; up = None
        for i, p in enumerate(path):
            d = ((path[i + 1] - p).normalized() if i + 1 < len(path) else V()) + ((p - path[i - 1]).normalized() if i else V())
            d.normalize()
            if up is None: up = d.cross(V((0, 0, 1)) if abs(d.z) < .9 else V((1, 0, 0))).normalized()
            up = (up - d * up.dot(d)).normalized(); w = d.cross(up)
            q = r[i] if isinstance(r, (list, tuple)) else r
            rings.append(self.add([p + (up * math.cos(TAU * k / n) + w * math.sin(TAU * k / n)) * q for k in range(n)]))
        for a, b in zip(rings, rings[1:]):
            for i in range(n):
                j = (i + 1) % n; self.face([a[i], a[j], b[j], b[i]], True)
        if caps: self.face(rings[0][::-1]); self.face(rings[-1])

    # Fittings, in the frame of the plate they sit on (z = 0)
    def panel(self, x0, x1, y0, y1, t=.012, chamfer=.006):
        """a plate laid on another: hatch, cover, patch"""
        self.box(x0, x1, y0, y1, -.002, t, False, chamfer)

    def disc(self, r, t=.015, n=12, chamfer=.008, z=0):
        self.lathe([(r, z - .002), (r, z + t - chamfer * .6), (r - chamfer, z + t)], n)

    def dome(self, r, h, n=12, k=3, z=0):
        self.lathe([(r * math.cos(math.pi / 2 * i / k), z + h * math.sin(math.pi / 2 * i / k)) for i in range(k)] + [(0, z + h)], n)

    def rivets(self, p, q, normal, pitch=.06, w=.03):
        """a row of rivets from p to q on any plate: a strip of two triangles that carries them"""
        p, q, n = V(p), V(q), V(normal).normalized(); s = n.cross(q - p).normalized() * w / 2; o = n * .004
        with self.of(rivet=-pitch): self.poly((p - s + o, q - s + o, q + s + o, p + s + o))

    def grille(self, x0, x1, y0, y1, n, z=0, h=.02, across=True, tilt=.6):
        """slats over a dark opening; across: they lie along y"""
        with self.of('dark'): self.poly([(x0, y0, z + .003), (x1, y0, z + .003), (x1, y1, z + .003), (x0, y1, z + .003)])
        for i in range(n):
            if across:
                d = (x1 - x0) / n; a = x0 + d * i
                self.poly([(a, y0, z + .004), (a + d * tilt, y0, z + h), (a + d * tilt, y1, z + h), (a, y1, z + .004)])
            else:
                d = (y1 - y0) / n; a = y0 + d * i
                self.poly([(x0, a + d * tilt, z + h), (x0, a, z + .004), (x1, a, z + .004), (x1, a + d * tilt, z + h)])

    def handle(self, x, y, length=.12, h=.035, rz=0, r=.007):
        with self.at((x, y, 0), rz=rz): self.tube([(-length / 2, 0, 0), (-length / 2 + .01, 0, h), (length / 2 - .01, 0, h), (length / 2, 0, 0)], r, 3, False)

    def hinge(self, x, y, length=.10, r=.013, rz=0):
        with self.at((x, y, r * .6), rz=rz): self.cyl(r, -length / 2, length / 2, 6, 'x')

    def bolt(self, x, y, r=.014, h=.012):
        with self.at((x, y, 0)): self.lathe([(r, -.001), (r * .9, h)], 5, smooth=False)

    def lamp(self, r=.09, depth=.10, n=12):
        """a head lamp looking along x, its middle at the origin"""
        self.lathe([(.25 * r, -depth), (.8 * r, -depth * .7), (r, 0), (r * .9, .006)], n, 'x')
        with self.of('glass'): self.lathe([(r * .9, .006), (0, .022)], n, 'x')

    def shovel(self, x, y, length=1.0, rz=0):
        with self.at((x, y, .03), rz=rz):
            with self.of('wood'): self.tube([(-length / 2, 0, 0), (length * .28, 0, 0)], .016, 5)
            with self.of('steel'): self.box(length * .26, length * .5, -.10, .10, -.012, .012)

    def crowbar(self, x, y, length=1.2, rz=0):
        with self.at((x, y, .02), rz=rz), self.of('steel'): self.tube([(-length / 2, 0, 0), (length * .45, 0, 0), (length * .5, 0, .03)], .012, 5)

    def axe(self, x, y, length=.75, rz=0):
        with self.at((x, y, .025), rz=rz):
            with self.of('wood'): self.tube([(-length / 2, 0, 0), (length / 2, 0, 0)], .016, 5)
            with self.of('steel'): self.hexa([(length * .36, -.02, -.02), (length * .5, -.02, -.02), (length * .53, .14, -.004), (length * .33, .14, -.004)],
                                             [(length * .36, -.02, .02), (length * .5, -.02, .02), (length * .53, .14, .004), (length * .33, .14, .004)])

    def cable(self, points, r=.013, ends=True):
        with self.of('steel'): self.tube(points, r, 5)

    def star(self, r, mat, z=.006):
        with self.of(mat):
            q = [(r * (1 if i % 2 == 0 else .382) * math.sin(-i * TAU / 10), r * (1 if i % 2 == 0 else .382) * math.cos(-i * TAU / 10), z) for i in range(10)]
            c = self.add(q + [(0, 0, z)])
            for i in range(10): self.face([c[i], c[(i + 1) % 10], c[10]])

    def ring_mark(self, r0, r1, mat, n=20, z=.006):
        with self.of(mat): self.lathe([(r1, z), (r0, z + .0002)] if r0 else [(r1, z), (0, z + .0002)], n, caps=False)

    # Into Blender
    def build(self, materials, collection, data=None):
        me = data or bpy.data.meshes.new(self.name)
        if not data:
            o = self.origin
            me.from_pydata([p - o for p in self.v], [], self.f)
            names = sorted(set(self.mat))
            for n in names: me.materials.append(materials[n])
            slot = {n: i for i, n in enumerate(names)}
            me.polygons.foreach_set('material_index', [slot[m] for m in self.mat])
            me.polygons.foreach_set('use_smooth', [True] * len(self.f))
            pl = me.attributes.new('plate', 'FLOAT2', 'CORNER'); sz = me.attributes.new('size', 'FLOAT_VECTOR', 'FACE')
            pl.data.foreach_set('vector', [c for f in self.plate for p in f for c in p])
            sz.data.foreach_set('vector', [c for s in self.size for c in s])
            me.set_sharp_from_angle(angle=math.radians(35))
            me.validate(); me.update()
        ob = bpy.data.objects.new(self.name, me); ob.location = self.origin
        collection.objects.link(ob)
        return ob

    def mark(self, what):
        """triangles since the last mark, to see where they go"""
        t = Mesh.triangles(self); print(f'   {self.name} {what}: {t - getattr(self, "_m", 0)}'); self._m = t

    def triangles(self): return sum(len(f) - 2 for f in self.f)


class Model:
    """a vehicle: its moving parts, its places (muzzles, seats) and the materials they are made of"""
    def __init__(self, name, materials):
        self.name, self.materials = name, materials
        self.parts, self.parent, self.copies, self.places, self.props = {}, {}, [], [], {}

    def part(self, name, origin=(0, 0, 0), parent=None, **props):
        self.parts[name] = m = Mesh(name, origin); self.parent[name] = parent; self.props[name] = props
        return m

    def same(self, name, of, origin, turn=0, parent='hull', mirror=False):
        """the same mesh once more: the other wheels"""
        self.copies.append((name, of, V(origin), turn, parent))

    def place(self, name, pos, parent='hull', turn=0): self.places.append((name, V(pos), parent, turn))

    def triangles(self):
        n = {k: m.triangles() for k, m in self.parts.items()}
        return sum(n.values()) + sum(n[of] for _, of, *_ in self.copies)

    def build(self):
        root = bpy.data.collections.new(self.name); bpy.context.scene.collection.children.link(root)
        c = bpy.data.collections.new(self.name + '_0'); root.children.link(c)
        obs = {n: m.build(self.materials, c) for n, m in self.parts.items()}
        origin = {n: m.origin for n, m in self.parts.items()}
        for n, of, o, turn, parent in self.copies:
            ob = self.parts[of].build(self.materials, c, obs[of].data); ob.name = n; ob.location = o; ob.rotation_euler = (0, 0, turn)
            obs[n] = ob; origin[n] = o; self.parent[n] = parent
        for n, p in self.parent.items():
            if p: obs[n].parent = obs[p]; obs[n].location = origin[n] - origin[p]
            for k, x in self.props.get(n, {}).items(): obs[n][k] = x
        for n, o, p, turn in self.places:
            e = bpy.data.objects.new(n, None); c.objects.link(e); e.empty_display_size = .2
            e.parent = obs[p]; e.location = o - origin[p]; e.rotation_euler = (0, 0, turn)
        self.objects = obs
        return root


# Running gear
def belt(pulleys, turn=None, step=.09, sag=0.0):
    """the way of a track round pulleys (x, z, r) given clockwise as seen from the right side with x to the right
    (over the top from the back to the front, then down and back along the ground): points, closed. r negative: it runs outside round it."""
    n = len(pulleys); tang = []
    for i in range(n):
        (x0, z0, r0), (x1, z1, r1) = pulleys[i], pulleys[(i + 1) % n]
        d = math.hypot(x1 - x0, z1 - z0); a = math.atan2(z1 - z0, x1 - x0)
        b = math.asin(max(-1, min(1, (r1 - r0) / d)))       # the outer tangent, on the left of the way round
        na = a + math.pi / 2 + b
        tang.append(((x0 + r0 * math.cos(na), z0 + r0 * math.sin(na)), (x1 + r1 * math.cos(na), z1 + r1 * math.sin(na)), na))
    out = []
    for i in range(n):
        x, z, r = pulleys[i]; a0, a1 = tang[i - 1][2], tang[i][2]
        while a1 > a0 + 1e-6: a1 -= TAU
        if a0 - a1 > math.pi * 1.6: a1 += TAU               # barely touching: no arc
        k = max(1, round(r * abs(a0 - a1) / step)) if abs(a0 - a1) > .02 else 0
        for j in range(k + 1): out.append((x + r * math.cos(a0 + (a1 - a0) * j / max(k, 1)), z + r * math.sin(a0 + (a1 - a0) * j / max(k, 1))))
        p, q = tang[i][0], tang[i][1]; L = math.hypot(q[0] - p[0], q[1] - p[1])
        if sag and p[1] > .5 and L > .4:                    # a slack upper run hangs a little
            m = max(2, int(L / .2))
            for j in range(1, m): t = j / m; out.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t - sag * 4 * t * (1 - t) * L))
    clean = [out[0]]
    for p in out[1:]:
        if math.dist(p, clean[-1]) > 1e-3: clean.append(p)
    if math.dist(clean[0], clean[-1]) < 1e-3: clean.pop()
    return clean

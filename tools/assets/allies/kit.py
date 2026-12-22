"""Parts vehicles are built from: plates, lathed and lofted bodies, wheels, belts, small fittings.

A Mesh collects faces in plain Python and becomes one Blender object; a Model collects the moving parts of a vehicle.
Metres, x forward, y left, z up. Faces are given anticlockwise as seen from outside. Every quad knows the distance to
its own edges ("plate" and "size" attributes), so that the paint can put rivets and worn edges there without any mesh.
"""
import bpy, bmesh, math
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


def baked(f):
    """painted into the plate below when the texture is made; costs no triangles"""
    def g(self, *a, **k):
        with self.core(-1): return f(self, *a, **k)
    return g


def fitting(f):
    def g(self, *a, **k):
        with self.fine(): return f(self, *a, **k)
    return g


class Mesh:
    def __init__(self, name, origin=(0, 0, 0)):
        self.name, self.origin, self.turn = name, V(origin), 0.0        # turn: where a part looks at rest, radians from ahead: the after turret of a ship
        self.v, self.f, self.mat, self.smooth, self.plate, self.size = [], [], [], [], [], []
        self.m = Matrix.Identity(4)
        self.material, self.rivet, self.next = 'paint', 0.0, None
        self.deep, self.depth = [], 1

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
    def core(self, level=3):
        """what is made inside is the main shape: it stays down to this level of detail (2 or 3), the rest is only seen near"""
        old = self.depth; self.depth = level; yield self; self.depth = old

    def fine(self): return self.core(0)         # small fittings, gone beyond 150 m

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
            if i in getattr(self, 'far', ()): self.far.add(len(self.f))
            if i in getattr(self, 'mid', ()): self.mid.add(len(self.f))
            if i in getattr(self, 'only_far', ()): self.only_far.add(len(self.f))
            self.f.append([j + k if j >= nv else j for j in reversed(self.f[i])])
            self.plate.append(list(reversed(self.plate[i])))
            for a in (self.mat, self.smooth, self.size, self.deep): a.append(a[i])

    # Faces
    def add(self, pts):
        b = len(self.v)
        self.v += [self.m @ V(p) for p in pts]
        return list(range(b, b + len(pts)))

    def face(self, idx, smooth=False):
        if self.m.determinant() < 0: idx = list(reversed(idx))
        n = len(idx)
        self.f.append(idx); self.mat.append(self.material); self.smooth.append(smooth); self.deep.append(self.depth)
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

    def shell(self, outline, w, rivet={}, skip=(), sides=True):
        """a hull from its side view (x, z): the two sides at +-w and a plate between them for each edge, all facing out.
        rivet: {number of the edge: distance between rivets}; skip: edges left open"""
        n = len(outline); a = sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(outline, outline[1:] + outline[:1]))
        if sides:
            for y in (w, -w): self.poly([(x, y, z) for x, z in outline], flip=(y > 0) == (a > 0))
        for i in range(n):
            if i in skip: continue
            (x0, z0), (x1, z1) = outline[i], outline[(i + 1) % n]
            if a > 0: x0, z0, x1, z1 = x1, z1, x0, z0
            with self.of(rivet=rivet.get(i, 0)): self.quad((x0, -w, z0), (x1, -w, z1), (x1, w, z1), (x0, w, z0))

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

    def far_tube(self, a, b, r0, r1):
        """a gun barrel as it is seen from far: made only for the far levels"""
        a, b = V(a), V(b); i = len(self.f)
        old = self.depth; self.depth = 9; self.tube([a, b], [r0 * 1.15, r1 * 1.15], 3, False); self.depth = old
        self.only_far = getattr(self, 'only_far', set()) | set(range(i, len(self.f)))

    @contextmanager
    def last(self, level=3):
        """four-cornered plates made only for one far level, 3 or 2; if a part has any for a level, it consists of nothing else there"""
        i, old = len(self.f), self.depth; self.depth = 9; yield self; self.depth = old
        n = set(range(i, len(self.f))); a = 'far' if level == 3 else 'mid'; setattr(self, a, getattr(self, a, set()) | n); self.only_far = getattr(self, 'only_far', set()) | n

    def drawn(self): return self.core(-1)      # what is made inside is only baked into the plate below, at most 2.5 cm high

    def prism_flat(self, outline, t, taper=.04):
        """a flat plate of any outline (anticlockwise) lying on the surface"""
        c = V((sum(p[0] for p in outline) / len(outline), sum(p[1] for p in outline) / len(outline)))
        a = self.add([(x, y, 0) for x, y in outline]); b = self.add([(x + (c.x - x) * taper, y + (c.y - y) * taper, t) for x, y in outline]); n = len(a)
        for i in range(n): self.face([a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]])
        self.face(b)

    # Fittings, in the frame of the plate they sit on (z = 0)
    def panel(self, x0, x1, y0, y1, t=.012, chamfer=.006):
        """a plate laid on another: hatch, cover, patch"""
        self.box(x0, x1, y0, y1, -.002, t, False, chamfer)

    def disc(self, r, t=.015, n=10, chamfer=.008, z=0):
        self.lathe([(r, z - .002), (r, z + t - chamfer * .6), (r - chamfer, z + t)], n)

    def dome(self, r, h, n=10, k=2, z=0):
        self.lathe([(r * math.cos(math.pi / 2 * i / k), z + h * math.sin(math.pi / 2 * i / k)) for i in range(k)] + [(0, z + h)], n)

    @baked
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
                self.poly([(a + d * tilt, y0, z + h), (a + d * (tilt + .1), y0, z), (a + d * (tilt + .1), y1, z), (a + d * tilt, y1, z + h)])
            else:
                d = (y1 - y0) / n; a = y0 + d * i
                self.poly([(x0, a + d * tilt, z + h), (x0, a, z + .004), (x1, a, z + .004), (x1, a + d * tilt, z + h)])
                self.poly([(x0, a + d * (tilt + .1), z), (x0, a + d * tilt, z + h), (x1, a + d * tilt, z + h), (x1, a + d * (tilt + .1), z)])

    @fitting
    def handle(self, x, y, length=.12, h=.035, rz=0, r=.007):
        with self.at((x, y, 0), rz=rz): self.tube([(-length / 2, 0, 0), (-length / 2 + .01, 0, h), (length / 2 - .01, 0, h), (length / 2, 0, 0)], r, 3, False)

    @baked
    def hinge(self, x, y, length=.10, r=.013, rz=0):
        with self.at((x, y, r * .6), rz=rz): self.cyl(r, -length / 2, length / 2, 6, 'x')

    @baked
    def bolt(self, x, y, r=.014, h=.012):
        with self.at((x, y, 0)): self.lathe([(r, -.001), (r * .9, h)], 5, smooth=False)

    @fitting
    def lamp(self, r=.09, depth=.10, n=10):
        """a head lamp looking along x, its middle at the origin"""
        self.lathe([(.25 * r, -depth), (.8 * r, -depth * .7), (r, 0), (r * .9, .006)], n, 'x')
        with self.of('glass'): self.lathe([(r * .9, .006), (0, .022)], n, 'x')

    @fitting
    def shovel(self, x, y, length=1.0, rz=0):
        with self.at((x, y, .03), rz=rz):
            with self.of('wood'): self.tube([(-length / 2, 0, 0), (length * .28, 0, 0)], .016, 5)
            with self.of('steel'): self.box(length * .26, length * .5, -.10, .10, -.012, .012)

    @fitting
    def crowbar(self, x, y, length=1.2, rz=0):
        with self.at((x, y, .02), rz=rz), self.of('steel'): self.tube([(-length / 2, 0, 0), (length * .45, 0, 0), (length * .5, 0, .03)], .012, 5)

    @fitting
    def axe(self, x, y, length=.75, rz=0):
        with self.at((x, y, .025), rz=rz):
            with self.of('wood'): self.tube([(-length / 2, 0, 0), (length / 2, 0, 0)], .016, 5)
            with self.of('steel'): self.hexa([(length * .36, -.02, -.02), (length * .5, -.02, -.02), (length * .53, .14, -.004), (length * .33, .14, -.004)],
                                             [(length * .36, -.02, .02), (length * .5, -.02, .02), (length * .53, .14, .004), (length * .33, .14, .004)])

    @fitting
    def cable(self, points, r=.013, ends=True):
        with self.of('steel'): self.tube(points, r, 5)

    @baked
    def star(self, r, mat, z=.006):
        with self.of(mat):
            q = [(r * (1 if i % 2 == 0 else .382) * math.sin(-i * TAU / 10), r * (1 if i % 2 == 0 else .382) * math.cos(-i * TAU / 10), z) for i in range(10)]
            c = self.add(q + [(0, 0, z)])
            for i in range(10): self.face([c[i], c[(i + 1) % 10], c[10]])

    @baked
    def ring_mark(self, r0, r1, mat, n=20, z=.006):
        with self.of(mat): self.lathe([(r1, z), (r0, z + .0002)] if r0 else [(r1, z), (0, z + .0002)], n, caps=False)

    # Into Blender
    def data(self, materials, level=0, most=None):
        """the mesh; at a far level only its core, reduced to at most so many triangles"""
        o = self.origin; pick = [i for i in range(len(self.f)) if (self.deep[i] >= level if level >= 0 else self.deep[i] == -1) and (level > 1 or i not in getattr(self, 'only_far', ())) and (level == 3 or i not in getattr(self, 'far', ())) and (level == 2 or i not in getattr(self, 'mid', ()))]
        if level == 3 and getattr(self, 'far', None): pick, most = sorted(self.far), None
        if level == 2 and getattr(self, 'mid', None): pick, most = sorted(self.mid), None
        used = sorted({j for i in pick for j in self.f[i]}); at = {j: k for k, j in enumerate(used)}
        me = bpy.data.meshes.new(self.name)
        back = Matrix.Rotation(-self.turn, 3, 'Z'); me.from_pydata([back @ (self.v[j] - o) if self.turn else self.v[j] - o for j in used], [], [[at[j] for j in self.f[i]] for i in pick])
        names = sorted({self.mat[i] for i in pick})
        for n in names: me.materials.append(materials[n])
        slot = {n: i for i, n in enumerate(names)}
        me.polygons.foreach_set('material_index', [slot[self.mat[i]] for i in pick])
        me.polygons.foreach_set('use_smooth', [True] * len(pick))
        if level > 0:
            bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.002); bmesh.ops.triangulate(bm, faces=bm.faces); bm.to_mesh(me); n = len(bm.faces); bm.free()
            if most and n > most:
                ob = bpy.data.objects.new('tmp', me); bpy.context.scene.collection.objects.link(ob); d = ob.modifiers.new('d', 'DECIMATE'); d.ratio = most / n; d.use_collapse_triangulate = True
                bpy.context.view_layer.update(); me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(ob)
            bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=.001); bmesh.ops.triangulate(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
        else:
            pl = me.attributes.new('plate', 'FLOAT2', 'CORNER'); sz = me.attributes.new('size', 'FLOAT_VECTOR', 'FACE')
            pl.data.foreach_set('vector', [c for i in pick for p in self.plate[i] for c in p])
            sz.data.foreach_set('vector', [c for i in pick for c in self.size[i]])
            if self.next and level == 0:
                a = me.attributes.new('to_next', 'FLOAT_VECTOR', 'POINT'); a.data.foreach_set('vector', [c for j in used for c in self.next[j]]); me['link'] = self.link
        me.set_sharp_from_angle(angle=math.radians(35)); me.validate(); me.update(); me.calc_loop_triangles()
        return me

    def moved(self, origin): self.origin = V(origin); return self

    def mark(self, what):
        """triangles since the last mark, to see where they go"""
        t = Mesh.triangles(self); print(f'   {self.name} {what}: {t - getattr(self, "_m", 0)}'); self._m = t

    def triangles(self): return sum(len(f) - 2 for f, d in zip(self.f, self.deep) if d >= 0) - 2 * len(getattr(self, 'only_far', ()))


class Model:
    """a vehicle: its moving parts, its places (muzzles, seats) and the materials they are made of"""
    def __init__(self, name, materials):
        self.name, self.materials = name, materials
        self.parts, self.parent, self.copies, self.places, self.props = {}, {}, [], [], {}

    def part(self, name, origin=(0, 0, 0), parent=None, **props):
        self.parts[name] = m = Mesh(name, origin); m.model = self; self.parent[name] = parent; m.turn = props.pop('turn', 0.0); self.props[name] = props
        return m

    def same(self, name, of, origin, turn=0, parent='hull', mirror=False):
        """the same mesh once more: the other wheels"""
        self.copies.append((name, of, V(origin), turn, parent))

    def place(self, name, pos, parent='hull', turn=0): self.places.append((name, V(pos), parent, turn))

    def triangles(self):
        n = {k: m.triangles() for k, m in self.parts.items()}
        return sum(n.values()) + sum(n[of] for _, of, *_ in self.copies)

    FAR = {1: {'hull': 900, 'turret': 400, 'gun': 80, 'barrel': 40, 'track': 26, 'wheel': 8}, 2: {'hull': 270, 'turret': 130, 'track': 14, 'wheel': 9}, 3: {'hull': 58, 'turret': 26, 'track': 8, 'wheel': 5}}

    def build(self):
        root = bpy.data.collections.new(self.name); root['kind'] = self.kind; [root.__setitem__(k, v) for k, v in self.flags.items()]; bpy.context.scene.collection.children.link(root)
        c = bpy.data.collections.new(self.name + '_0'); root.children.link(c)
        parent, origin, obs = dict(self.parent), {n: m.origin for n, m in self.parts.items()}, {}
        rests = lambda n: self.parts[n].turn if n in self.parts else 0.0; stands = lambda n: Matrix.Translation(origin[n]) @ Matrix.Rotation(rests(n), 4, 'Z')
        def put(n, data, coll, suffix=''):
            ob = bpy.data.objects.new(n + suffix, data); ob['part'] = n; coll.objects.link(ob); return ob
        for n, m in self.parts.items(): obs[n] = put(n, m.data(self.materials), c)
        for n, of, o, turn, p in self.copies:
            obs[n] = put(n, obs[of].data, c); obs[n].rotation_euler = (0, 0, turn); origin[n], parent[n] = o, p
        for n, p in parent.items():
            if n in self.parts and (rests(n) or p and rests(p)):        # it looks another way than what carries it
                obs[n].matrix_basis = (stands(p).inverted() if p else Matrix()) @ stands(n)
            else: obs[n].location = origin[n] - (origin[p] if p else V((0, 0, 0)))
            if p: obs[n].parent = obs[p]
            for k, x in self.props.get(n, {}).items(): obs[n][k] = x
            if n in self.parts and -1 in self.parts[n].deep:
                ob = put(n, self.parts[n].data(self.materials, -1), c, '_baked'); ob['bake_only'] = 1; ob.parent = obs[n]; ob['part'] = n
            if n.startswith(('wheel_', 'spare_')): obs[n]['radius'] = max(math.hypot(v.co.x, v.co.z) for v in obs[n].data.vertices)
        for n, o, p, turn in self.places:
            e = bpy.data.objects.new(n, None); c.objects.link(e); e.empty_display_size = .2
            e.parent = obs[p]
            if rests(p): e.matrix_basis = stands(p).inverted() @ Matrix.Translation(o) @ Matrix.Rotation(turn, 4, 'Z')
            else: e.location = o - origin[p]; e.rotation_euler = (0, 0, turn)
        self.objects, self.levels = obs, {0: c}
        for level, most in self.FAR.items():
            f = bpy.data.collections.new(f'{self.name}_{level}'); root.children.link(f); self.levels[level] = f; count = {}
            for n, m in self.parts.items():
                if n.startswith('spare_') and level == 3: continue
                if self.kind == 'ship' and n != 'hull' and level > 1: continue        # from there the hull carries its turrets
                if n == self.thrown and level == 1: me = m.data(self.materials, 1, 60)
                elif n.startswith('track_') and self.slab and level == 1:
                    me = self.far_band(n, most['track'], 1 if n == 'track_l' else -1).data(self.materials)
                elif n.startswith(('wheel_', 'spare_')) and (level == 1 or not self.slab or n in self.free): me = self.far_wheel(m, self.most.get(('wheel', level), most['wheel']), level).data(self.materials)
                elif n.startswith('track_') and self.slab:
                    s = self.far_track(n, most['track'], 1 if n == 'track_l' else -1); me = s.data(self.materials)
                elif n.startswith(('wheel_', 'spare_')) and level > 1 and n not in self.free: continue
                elif any(d >= level for d in m.deep):
                    q = most.get(n) if not n.startswith('hatch_') else {1: 16, 2: 4}.get(level)
                    if n == 'hull' and level == 3 and not self.slab:    # wheels take their share
                        q = min(q, 130 - 15 * (len([1 for c in self.copies if c[0].startswith('wheel_')]) + len([1 for k in self.parts if k.startswith('wheel_')])) - (32 if 'turret' in self.parts else 0))
                    me = m.data(self.materials, level, self.most.get((n, level), q))
                else: continue
                ob = put(n, me, f, f'_lod{level}'); ob.location = origin[n]; ob.rotation_euler = (0, 0, rests(n)); count[n] = sum(len(p.vertices) - 2 for p in me.polygons)
                for n2, of, o, turn, p in self.copies:
                    if of == n and (level == 1 or n.startswith(('wheel_', 'spare_')) and (not self.slab or n in self.free)): ob = put(n2, me, f, f'_lod{level}'); ob.location = o; ob.rotation_euler = (0, 0, turn); count[n] += len(me.loop_triangles)
            print(f'   level {level}: {sum(count.values())}', count)
        self.root = root
        return root

    kind, flags, size, thrown = 'vehicle', {}, None, None        # flags: properties of the collection; size of the texture, if not the usual; thrown: a track that lies on the ground
    slab, most, free = None, {}, ()        # free: wheels on tyres beside a track

    def far_wheel(self, m, n, level=1):
        """a disc as large as the wheel; the picture of the wheel is baked on it"""
        q = [p - m.origin for p in m.v]; r = max(math.hypot(p.x, p.z) for p in q); y0, y1 = min(p.y for p in q), max(p.y for p in q)
        big = r > .24 and level == 1; w = Mesh(m.name)
        with w.at(m.origin): w.lathe([(r, y0), (r, y1 - .02), (r * .74, y1 - .05), (0, y1 - .01)] if big and len(self.copies) < 16 else [(r, y0), (r, y1 - .02), (0, y1)], n + (3 if big else 0), 'y', caps=False)
        return Mesh.moved(w, m.origin)

    def far_band(self, name, n, side):
        way, y0, y1, thick = self.slab; m = Mesh(name); way = simplified(way, n); k = len(way); out = []
        for i in range(k):
            (x0, z0), (x1, z1) = way[i - 1], way[(i + 1) % k]; d = math.hypot(x1 - x0, z1 - z0); out.append((way[i][0] - (z1 - z0) / d * thick, way[i][1] + (x1 - x0) / d * thick))
        a, b = side * y0, side * y1
        with m.of('track'):
            for i in range(k):
                p, q, r, s = out[i - 1], out[i], way[i], way[i - 1]; lo, hi = min(a, b), max(a, b)
                m.poly([(p[0], lo, p[1]), (q[0], lo, q[1]), (q[0], hi, q[1]), (p[0], hi, p[1])])
                if max(r[1], s[1]) < .6: m.poly([(s[0], hi, s[1]), (r[0], hi, r[1]), (r[0], lo, r[1]), (s[0], lo, s[1])])
                m.poly([(p[0], b, p[1]), (q[0], b, q[1]), (r[0], b, r[1]), (s[0], b, s[1])], flip=side < 0)
                m.poly([(p[0], a, p[1]), (q[0], a, q[1]), (r[0], a, r[1]), (s[0], a, s[1])], flip=side > 0)
        return m

    def far_track(self, name, n, side):
        """from far a track and its wheels are one flat body; the picture of the wheels is baked on it"""
        way, y0, y1, thick = self.slab; m = Mesh(name)
        c = [sum(p[i] for p in way) / len(way) for i in (0, 1)]
        k = len(way); out = []
        for i in range(k):
            (x0, z0), (x1, z1) = way[i - 1], way[(i + 1) % k]; d = math.hypot(x1 - x0, z1 - z0); out.append((way[i][0] - (z1 - z0) / d * thick, way[i][1] + (x1 - x0) / d * thick))
        out = simplified(out, n)
        with m.of('track'): m.prism(out, *sorted((side * y0, side * y1)), caps=(side < 0, side > 0))
        return m


def simplified(points, n):
    """a closed outline with only its n weightiest points"""
    p = [tuple(q) for q in points]
    while len(p) > n:
        a = [abs((p[i][0] - p[i - 1][0]) * (p[(i + 1) % len(p)][1] - p[i - 1][1]) - (p[(i + 1) % len(p)][0] - p[i - 1][0]) * (p[i][1] - p[i - 1][1])) for i in range(len(p))]
        p.pop(a.index(min(a)))
    return p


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

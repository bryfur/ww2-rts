"""The workshop: geometry from numbers, one build function for every level of detail.

A vehicle is a function build(v) that adds shapes to v's parts. It is called once per level (v.level 0 to 3). Every shape says up to which
level it lives (lod=); round things ask v.seg(n) how many sides they may have. Shapes with lod=-1 (rivets, gaps between plates, markings)
exist only as `bake_only` companions of level 0: they are baked into its texture and cost no triangle.
Metres; x forward, y left, z up; origin on the ground under the middle of the vehicle.
Unwrapping, baking and export are common/ (the lead's); see make() at the end.
"""
import bpy, bmesh, math, os, random, sys
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from contextlib import contextmanager
import paint

BUDGET = (9000, 2500, 600, 140)         # triangles, from ASSETS.md
Z = Vector((0, 0, 1))


def T(x=0, y=0, z=0): return Matrix.Translation((x, y, z))
def R(axis, deg): return Matrix.Rotation(math.radians(deg), 4, axis)
def frame(o, normal, up=(0, 0, 1)):
    """Local axes on a plate: x to the right as seen from outside, y up the plate, z out of it."""
    z = Vector(normal).normalized(); x = Vector(up).cross(z).normalized(); y = z.cross(x)
    m = Matrix((x, y, z)).transposed().to_4x4(); m.translation = Vector(o)
    return m
def plate(a, b, c, at=(.5, .5)):
    """The frame on a plate through a (lower left), b (lower right), c (upper left), seen from outside; at: where in it."""
    a, b, c = Vector(a), Vector(b), Vector(c); z = (b - a).cross(c - a)
    return frame(a + (b - a) * at[0] + (c - a) * at[1], z, z.cross(b - a))
AXIS = {'z': Matrix(), 'y': R('X', -90), 'x': R('Y', 90), '-y': R('X', 90), '-x': R('Y', -90)}


class Part:
    """One moving part: a heap of polygons in vehicle coordinates, and the place it turns about."""
    def __init__(s, v, name, pivot=(0, 0, 0), parent=None, **props):
        s.v, s.name, s.pivot, s.parent, s.props = v, name, Vector(pivot), parent, props
        s.heap = {k: dict(verts=[], faces=[], mat=[], smooth=[]) for k in ('main', 'fine')}; s.m = Matrix()

    @contextmanager
    def at(s, *ms):
        old = s.m
        for m in ms: s.m = s.m @ m
        try: yield s
        finally: s.m = old

    def mirror(s):
        """for side in part.mirror(): the same shapes on the left (side 1) and the right (-1)."""
        for k in (1, -1):
            with s.at(Matrix.Diagonal((1, k, 1, 1))): yield k

    def add(s, pts, faces, mat='paint', smooth=False, lod=0, skip=None):
        if s.v.level > max(lod, 0): return
        h = s.heap['fine' if lod < 0 else 'main']
        flip = s.m.determinant() < 0; base = len(h['verts'])
        h['verts'] += [s.m @ Vector(p) for p in pts]
        for i, f in enumerate(faces):
            if skip and skip(f, i): continue
            h['faces'].append([base + k for k in (reversed(f) if flip else f)]); h['mat'].append(mat[i] if isinstance(mat, (list, tuple)) else mat); h['smooth'].append(smooth)

    # ---- shapes ----
    def poly(s, pts, mat='paint', lod=0): s.add(pts, [list(range(len(pts)))], mat, lod=lod)

    def box(s, x0, x1, y0, y1, z0, z1, mat='paint', lod=0, skip='', top=None):
        """skip: faces left out, from 'x+ x- y+ y- z+ z-'; top: (x0, x1, y0, y1) of the upper face if it differs."""
        a = top or (x0, x1, y0, y1)
        p = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (a[0], a[2], z1), (a[1], a[2], z1), (a[1], a[3], z1), (a[0], a[3], z1)]
        f = {'z-': (3, 2, 1, 0), 'z+': (4, 5, 6, 7), 'y-': (0, 1, 5, 4), 'x+': (1, 2, 6, 5), 'y+': (2, 3, 7, 6), 'x-': (3, 0, 4, 7)}
        s.add(p, [f[k] for k in f if k not in skip.split()], mat, lod=lod)

    def prism(s, pts, lo, hi, axis='y', mat='paint', lod=0, skip='', smooth=False):
        """A polygon drawn out along an axis. For y the polygon is (x, z), for z (x, y), for x (y, z). skip: 'lo', 'hi', or numbers of sides."""
        pts = list(pts); drop = {int(k) for k in skip.split() if k.isdigit()}; n = len(pts); idx = list(range(n))
        if sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(pts, pts[1:] + pts[:1])) < 0: pts.reverse(); idx = [(n - 2 - i) % n for i in range(n)]
        to = {'y': lambda p, h: (p[0], h, p[1]), 'z': lambda p, h: (p[0], p[1], h), 'x': lambda p, h: (h, p[0], p[1])}[axis]
        v = [to(p, lo) for p in pts] + [to(p, hi) for p in pts]
        f = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n) if idx[i] not in drop]
        ms = [mat[idx[i]] for i in range(n) if idx[i] not in drop] if isinstance(mat, (list, tuple)) else mat
        for k, c in (('lo', tuple(range(n - 1, -1, -1))), ('hi', tuple(range(n, 2 * n)))):
            if k not in skip:
                f.append(c)
                if isinstance(ms, list): ms.append(mat[-1])
        if axis == 'y': f = [q[::-1] for q in f]
        s.add(v, f, ms, smooth, lod)

    def convex(s, pts, mat='paint', lod=0, skip=None):
        """The convex hull of points; faces in one plane joined. skip(normal, centre) leaves faces out."""
        if s.v.level > max(lod, 0): return
        b = bmesh.new()
        for p in pts: b.verts.new(p)
        r = bmesh.ops.convex_hull(b, input=b.verts[:])
        bmesh.ops.delete(b, geom=list({x for x in r['geom_interior'] + r['geom_unused'] if isinstance(x, bmesh.types.BMVert)}), context='VERTS')
        bmesh.ops.dissolve_limit(b, angle_limit=math.radians(1.2), verts=b.verts[:], edges=b.edges[:])
        c = sum((v.co for v in b.verts), Vector()) / max(1, len(b.verts))
        b.verts.index_update(); b.normal_update(); out = []
        for f in b.faces:
            q = [v.index for v in f.verts]; n = f.normal.copy(); m = f.calc_center_median()
            if n.dot(m - c) < 0: q.reverse(); n.negate()
            if not (skip and skip(n, m)): out.append(q)
        b.verts.ensure_lookup_table(); s.add([v.co.copy() for v in b.verts], out, mat, lod=lod); b.free()

    def loft(s, rings, mat='paint', lod=0, caps='both', smooth=False, closed=True):
        """Rings of the same number of points, joined in turn; points go round against the clock as seen from the last ring."""
        n = len(rings[0]); v = [p for r in rings for p in r]; f = []; m = n if closed else n - 1; ms = []
        for k in range(len(rings) - 1):
            for i in range(m): f.append((k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i)); ms.append(mat[k] if isinstance(mat, (list, tuple)) else mat)
        last = mat[-1] if isinstance(mat, (list, tuple)) else mat
        if caps in ('both', 'lo'): f.append(tuple(range(n - 1, -1, -1))); ms.append(last)
        if caps in ('both', 'hi'): f.append(tuple(range((len(rings) - 1) * n, len(rings) * n))); ms.append(last)
        s.add(v, f, ms, smooth, lod)

    def lathe(s, profile, n=12, o=(0, 0, 0), axis='z', mat='paint', lod=0, smooth=True, turn=0.0):
        """profile: (height along the axis, radius) from the bottom up. mat may be a list, one per step."""
        v, rings, f, ms = [], [], [], []
        for h, r in profile:
            if r <= 1e-6: rings.append([len(v)] * n); v.append((0, 0, h))
            else: rings.append(list(range(len(v), len(v) + n))); v += [(math.cos(2 * math.pi * (i + turn) / n) * r, math.sin(2 * math.pi * (i + turn) / n) * r, h) for i in range(n)]
        for j in range(len(profile) - 1):
            a, b = rings[j], rings[j + 1]; m = mat[j] if isinstance(mat, (list, tuple)) else mat; level = abs(profile[j][0] - profile[j + 1][0]) < 1e-6
            if level and profile[j + 1][1] <= 1e-6: f.append(list(a)); ms.append(m); continue        # a flat end is one polygon, not a fan
            if level and profile[j][1] <= 1e-6: f.append(list(reversed(b))); ms.append(m); continue
            for i in range(n):
                q = [a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]]; q = [x for t, x in enumerate(q) if x not in q[:t]]
                if len(q) > 2: f.append(q); ms.append(m)
        with s.at(T(*o), AXIS[axis]): s.add(v, f, ms, smooth, lod)

    def disc_y(s, y, r, n, mat, lod=3):
        """A flat face looking out along y, for the wheels of the far levels."""
        s.poly([(math.cos(2 * math.pi * (i + .5) / n) * r, y, -math.sin(2 * math.pi * (i + .5) / n) * r) for i in range(n)], mat, lod)
    def cyl(s, a, b, r, n=8, mat='paint', lod=0, r2=None, caps=True, smooth=True): s.tube([a, b], r, n, mat, lod, caps, smooth=smooth, r2=r2)

    def tube(s, path, r, n=6, mat='steel', lod=0, caps=True, closed=False, smooth=True, r2=None):
        p = [Vector(q) for q in path]; k = len(p); rings = []; u = None
        for i in range(k):
            a = p[(i - 1) % k] if closed or i else p[i]; b = p[(i + 1) % k] if closed or i < k - 1 else p[i]
            t = (b - a).normalized()
            if u is None: u = (Vector((0, 0, 1)) if abs(t.z) < .9 else Vector((1, 0, 0)))
            u = (u - t * u.dot(t)).normalized(); w = t.cross(u)
            rr = r if r2 is None else r + (r2 - r) * i / (k - 1)
            rings.append([p[i] + (u * math.cos(2 * math.pi * (j + .5) / n) + w * math.sin(2 * math.pi * (j + .5) / n)) * rr for j in range(n)])
        if closed: rings.append(rings[0])
        s.loft(rings, mat, lod, 'both' if caps and not closed else '', smooth)

    def slab(s, w, h, t, r=0.0, mat='paint', lod=0, z=0.0, n=3, edge=0.0, back=False):
        """In a plate's frame: a w by h slab with rounded corners standing t off the plate. edge: a chamfer round its face."""
        def ring(d, zz):
            c = max(1e-4, min(r, w / 2, h / 2)); out = []; k = n if r > 0 and s.v.level < 1 else 0
            for cx, cy, a0 in ((w / 2 - c, h / 2 - c, 0), (-w / 2 + c, h / 2 - c, 90), (-w / 2 + c, -h / 2 + c, 180), (w / 2 - c, -h / 2 + c, 270)):
                if not k: a = math.radians(a0 + 45); out.append((cx + math.copysign(c - d, math.cos(a)), cy + math.copysign(c - d, math.sin(a)), zz)); continue
                for i in range(k): a = math.radians(a0 + 90 * i / (k - 1)); out.append((cx + math.cos(a) * (c - d), cy + math.sin(a) * (c - d), zz))
            return out
        s.loft([ring(0, z), ring(0, z + t - edge)] + ([ring(edge, z + t)] if edge and s.v.level < 1 else []), mat, lod, 'both' if back else 'hi')

    # ---- fine things, baked only ----
    def bolts(s, pts, r=.012, h=.008, mat='paint', n=8):
        for p in pts: s.lathe([(0, r), (h * .7, r * .8), (h, r * .4), (h, 0)], n, p, 'z', mat, -1)
    def row(s, a, b, n, **k):
        """Bolts from a to b in the frame in force, both ends counted; points (x, y) or (x, y, z)."""
        a, b = Vector((*a, 0)[:3]), Vector((*b, 0)[:3]); s.bolts([a.lerp(b, i / max(1, n - 1)) for i in range(n)], **k)
    def line(s, pts, w=.008, mat='gap', closed=True, z=.002):
        """A dark gap or a weld drawn on a plate, in its frame (x, y)."""
        q = [Vector((*p, 0)) for p in pts]
        for a, b in zip(q, q[1:] + q[:1] if closed else q[1:]):
            d = (b - a).normalized() * (w / 2); e = Vector((-d.y, d.x, 0)); u = Vector((0, 0, z)); s.poly([a - d - e + u, b + d - e + u, b + d + e + u, a - d + e + u], mat, -1)
    def rect(s, a, b, x=0, y=0, **k): s.line([(x - a / 2, y - b / 2), (x + a / 2, y - b / 2), (x + a / 2, y + b / 2), (x - a / 2, y + b / 2)], **k)
    def cross(s, size, style='white', z=.004):
        """The German cross, in a plate's frame."""
        if style == 'white' and s.v.year >= 1940: style = 'black'
        def bars(w, mat, zz, l=size / 2):
            for a, b in ((l, w), (w, l)): s.poly([(-a, -b, zz), (a, -b, zz), (a, b, zz), (-a, b, zz)], mat, -1); zz += .0004
        if style == 'white': bars(size * .16, 'white', z)                              # Poland 1939: plain, all white
        else: bars(size * .17, 'white', z), bars(size * .095, 'black', z + .001, size / 2 + .001)     # 1940: black, edged white
    def digits(s, text, h, mat='white', z=.004, w=.6):
        """Stencilled numbers drawn as strokes (no font)."""
        seg = {'0': 'abcdef', '1': 'bc', '2': 'abged', '3': 'abgcd', '4': 'fgbc', '5': 'afgcd', '6': 'afgedc', '7': 'abc', '8': 'abcdefg', '9': 'abcdfg'}
        t = h * .13; a = h * w; step = a * 1.35; x0 = -step * (len(text) - 1) / 2
        box = {'a': (-a / 2, a / 2, h / 2 - t, h / 2), 'g': (-a / 2, a / 2, -t / 2, t / 2), 'd': (-a / 2, a / 2, -h / 2, -h / 2 + t),
               'b': (a / 2 - t, a / 2, 0, h / 2), 'c': (a / 2 - t, a / 2, -h / 2, 0), 'f': (-a / 2, -a / 2 + t, 0, h / 2), 'e': (-a / 2, -a / 2 + t, -h / 2, 0)}
        for i, ch in enumerate(text):
            for j, k in enumerate(seg.get(ch, '')): p = box[k]; x = x0 + i * step; zz = z + j * .0002; s.poly([(x + p[0], p[2], zz), (x + p[1], p[2], zz), (x + p[1], p[3], zz), (x + p[0], p[3], zz)], mat, -1)


class Vehicle:
    def __init__(s, name, level):
        s.name, s.level, s.parts, s.places, s.copies, s.tracks, s.stretch, s.props = name, level, {}, [], [], [], None, {}; s.mark, s.year = '', 1939

    def of(s, mark, year=1940):
        """Which mark of the vehicle, and of what year its markings are."""
        s.mark, s.year = mark, year; return s
    def seg(s, n):
        """Sides of a round thing that has n at level 0."""
        return max((5, 4, 4, 3)[s.level], int(round(n * (1, .75, .6, .4)[s.level])))
    def part(s, name, pivot=(0, 0, 0), parent=None, **k):
        if name not in s.parts: s.parts[name] = Part(s, name, pivot, parent, **k)
        return s.parts[name]
    def place(s, name, at, forward=(1, 0, 0), parent='hull'): s.places.append((name, Vector(at), Vector(forward), parent))
    def copy(s, name, of, pivot, turned=False, **props):
        """The same mesh in another place (road wheels). On the right they are turned half round, so that their outer face looks out."""
        s.copies.append((name, of, Vector(pivot), turned, props))


# ---- From numbers to Blender objects -------------------------------------------------------------------------------------------
def mesh_of(p, which):
    h = p.heap[which]; me = bpy.data.meshes.new(p.name); b = bmesh.new(); names = sorted(set(h['mat'])); vs = [b.verts.new(v - p.pivot) for v in h['verts']]
    for f, m, sm in zip(h['faces'], h['mat'], h['smooth']):
        q = []
        for k in f:
            if vs[k] not in q: q.append(vs[k])
        if len(q) < 3: continue
        try: g = b.faces.new(q)
        except ValueError: continue
        g.material_index = names.index(m); g.smooth = sm
    bmesh.ops.remove_doubles(b, verts=b.verts[:], dist=1e-5)
    b.normal_update(); bmesh.ops.triangulate(b, faces=[f for f in b.faces if len(f.verts) > 3 and not flat(f)])        # twisted plates first, or they would seem buried
    if which == 'main': cull(b)
    bmesh.ops.triangulate(b, faces=[f for f in b.faces if len(f.verts) > 4 or not flat(f)])
    bmesh.ops.delete(b, geom=[f for f in b.faces if f.calc_area() < 1e-9], context='FACES')
    bmesh.ops.delete(b, geom=[v for v in b.verts if not v.link_faces], context='VERTS')
    b.to_mesh(me); b.free()
    for m in names: me.materials.append(paint.material(m))
    me.set_sharp_from_angle(angle=math.radians(40))
    return me


def flat(f):
    n = f.normal; c = f.verts[0].co
    return n.length > .5 and all(abs((v.co - c).dot(n)) < 1e-3 for v in f.verts)


def cull(b):
    """Take out faces that nobody can ever see, buried in others of the same part."""
    b.normal_update(); b.faces.ensure_lookup_table()
    if len(b.faces) < 12: return
    t = BVHTree.FromBMesh(b)
    dirs = [Vector((math.sqrt(1 - z * z) * math.cos(a), math.sqrt(1 - z * z) * math.sin(a), z)) for i in range(48) for z in [1 - (2 * i + 1) / 48] for a in [i * 2.39996]]
    dead = []
    for f in b.faces:
        n = f.normal
        if n.length < .5: dead.append(f); continue
        vs = [v.co for v in f.verts]; c = f.calc_center_median()
        pts = [c] + [c.lerp(v, .88) for v in vs] + [c.lerp((vs[i] + vs[i - 1]) / 2, .85) for i in range(len(vs))] + [c.lerp(v, .45) for v in vs]
        if f.calc_area() > .04:                                  # a large one may show only at an edge
            for i in range(len(vs)):
                a, b_ = vs[i - 1], vs[i]; k = max(1, min(24, int((b_ - a).length / .07)))
                pts += [c.lerp(a.lerp(b_, (j + .5) / k), q) for j in range(k) for q in (.985, .93, .7)]
        if not any(d.dot(n) > .03 and t.ray_cast(p + n * .0008, d)[0] is None for p in pts for d in dirs): dead.append(f)
    bmesh.ops.delete(b, geom=dead, context='FACES')


def settle(p):
    """Takes out fine pieces that lie in the air or deep inside: each must be within 2.5 cm of the part's surface, or the bake would miss it anyhow."""
    m, h = p.heap['main'], p.heap['fine']
    if not m['faces']: return
    t = BVHTree.FromPolygons([tuple(v) for v in m['verts']], [tuple(f) for f in m['faces']]); up = list(range(len(h['verts'])))
    def root(i):
        while up[i] != i: up[i] = up[up[i]]; i = up[i]
        return i
    for f in h['faces']:
        for k in f[1:]: up[root(k)] = root(f[0])
    ok = {}
    for i, v in enumerate(h['verts']):
        r = root(i); near = t.find_nearest(v, .025)[0] is not None; ok[r] = ok.get(r, False) or near
    keep = [ok[root(f[0])] for f in h['faces']]
    if not all(keep): print(f'  {p.name}: {keep.count(False)} fine faces lie off the surface, left out')
    for k in ('faces', 'mat', 'smooth'): h[k] = [x for x, y in zip(h[k], keep) if y]


def new_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True); paint.reset(); bpy.context.scene.world = bpy.data.worlds.new('sky')
    return bpy.context.scene


def collection(name, parent=None):
    c = bpy.data.collections.new(name); (parent or bpy.context.scene.collection).children.link(c); return c


def raise_level(build, name, level, parent):
    """Runs the build function for one level; gives the collection, its objects by name, and the triangles."""
    v = Vehicle(name, level); build(v)
    for i, (n, at, d, q) in enumerate(v.places if level == 0 else ()):     # numbers lie on their plate exactly
        if not n.startswith('number_') or q not in v.parts: continue
        h = v.parts[q].heap['main']; hit = BVHTree.FromPolygons([tuple(x) for x in h['verts']], [tuple(f) for f in h['faces']]).ray_cast(at + d.normalized() * .25, -d.normalized(), .5)
        if hit[0]: v.places[i] = (n, hit[0] + hit[1] * .002, hit[1] if hit[1].dot(d) > 0 else -hit[1], q)
        else: print(f'  {name}: no plate under {n}')
    if v.stretch:
        k = v.stretch; f = lambda q: Vector((q[0] * k[0], q[1] * k[1], q[2] * k[2]))
        for p in v.parts.values():
            p.pivot = f(p.pivot)
            if 'radius' in p.props: p.props['radius'] *= k[2]
            for h in p.heap.values(): h['verts'] = [f(q) for q in h['verts']]
        v.places = [(n, f(at), d, q) for n, at, d, q in v.places]; v.copies = [(n, of, f(at), t, q) for n, of, at, t, q in v.copies]
    col = collection(f'{name}_{level}', parent); obs = {}; fine = {}
    def put(ob, n, at, props):
        col.objects.link(ob); ob.location = at; ob['part'] = n
        for k, x in props.items(): ob[k] = x
        obs[n] = ob; return ob
    for p in v.parts.values():
        if p.heap['main']['faces']: put(bpy.data.objects.new(p.name, mesh_of(p, 'main')), p.name, p.pivot, p.props)
        if p.heap['fine']['faces'] and level == 0:
            settle(p); fine[p.name] = f = bpy.data.objects.new(p.name + '_fine', mesh_of(p, 'fine')); col.objects.link(f); f['bake_only'] = 1; f['bake_for'] = p.name
            if p.name in obs: f.parent = obs[p.name]
            else: f.location = p.pivot
    for n, of, at, turned, props in v.copies:
        if of not in obs: continue
        o = put(bpy.data.objects.new(n, obs[of].data), n, at, {**{k: obs[of][k] for k in ('radius',) if k in obs[of]}, **props})
        if turned: o.rotation_euler = (0, 0, math.pi)
    if 'link' in obs:
        link = obs.pop('link'); lf = fine.pop('link', None)
        for tr in v.tracks: put(lay_track(link, tr), tr['name'], (0, 0, 0), {'pitch': tr['pitch']})
        for o in (lf, link):
            if o: bpy.data.objects.remove(o)
    for p in v.parts.values():
        if p.parent and p.name in obs and p.parent in obs: o = obs[p.name]; o.parent = obs[p.parent]; o.location = p.pivot - v.parts[p.parent].pivot
    n = 0
    for o in obs.values(): o.data.calc_loop_triangles(); n += len(o.data.loop_triangles)
    return v, col, obs, n


def lay_track(link, tr):
    """Copies one link along the way round the wheels into one mesh; every vertex knows how far it is to
    the place its fellow takes next when the tank drives forward (to_next): on the ground that is towards the rear."""
    me = link.data; nv = len(me.vertices); co = np.zeros(nv * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3); P = tr['points']; n = len(P); allv = []
    for i in range(n):
        a, b = np.array(P[i]), np.array(P[(i + 1) % n]); d = (b - a) / math.hypot(*(b - a)); mid = (a + b) / 2; out = np.array((d[1], -d[0]))       # the way runs forward below: outside is on its right
        allv.append(np.stack([mid[0] + co[:, 0] * d[0] + co[:, 2] * out[0], tr['y'] + co[:, 1] * tr.get('side', 1), mid[1] + co[:, 0] * d[1] + co[:, 2] * out[1]], 1))
    V = np.concatenate(allv); nxt = np.concatenate(allv[-1:] + allv[:-1]) - V; m2 = bpy.data.meshes.new(tr['name'])
    flip = tr.get('side', 1) > 0         # local x forward, z outward: a mirror image, so the faces turn round
    m2.from_pydata(V.tolist(), [], [[k + i * nv for k in (reversed(p.vertices) if flip else p.vertices)] for i in range(n) for p in me.polygons])
    mi = np.zeros(len(me.polygons), int); me.polygons.foreach_get('material_index', mi); m2.polygons.foreach_set('material_index', np.tile(mi, n))
    m2['link'] = [nv, len(me.polygons)]
    m2.attributes.new('to_next', 'FLOAT_VECTOR', 'POINT').data.foreach_set('vector', nxt.ravel())
    for m in me.materials: m2.materials.append(m)
    m2.update(); ob = bpy.data.objects.new(tr['name'], m2)
    return ob


def way(wheels):
    """The way of a belt round wheels (x, z, r): along the ground from the back forward, over the front, back along the top."""
    pts = []; k = len(wheels)
    def right(a, b):
        dx, dz = b[0] - a[0], b[1] - a[1]
        return math.atan2(dz, dx) - math.pi / 2 - math.asin(max(-1, min(1, (b[2] - a[2]) / math.hypot(dx, dz))))
    for i in range(k):
        a, b, c = wheels[i - 1], wheels[i], wheels[(i + 1) % k]; n0, n1 = right(a, b), right(b, c)
        while n1 < n0 - math.pi: n1 += 2 * math.pi
        while n1 > n0 + math.pi: n1 -= 2 * math.pi
        if n1 < n0: n0 = n1 = (n0 + n1) / 2
        m = max(1, int((n1 - n0) / .10)) if n1 > n0 + .02 else 0
        for j in range(m + 1): t = n0 + (n1 - n0) * j / max(1, m); pts.append((b[0] + math.cos(t) * b[2], b[1] + math.sin(t) * b[2]))
    return pts
def belt(pts, n):
    """n points at equal distances along a closed way, and that distance."""
    p = np.array(pts + pts[:1]); s = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(p, axis=0).T))]); t = np.arange(n) * s[-1] / n
    return [(float(a), float(b)) for a, b in zip(np.interp(t, s, p[:, 0]), np.interp(t, s, p[:, 1]))], float(s[-1] / n)


def check(name, levels, kind):
    """The checks of common/ on the bare geometry: seconds instead of the minutes of a bake."""
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    from common import finish; import importlib; F = importlib.import_module('common.finish'); raws = []
    for v, col, obs, n in levels:
        p = []
        for o in obs.values():
            o.data.calc_loop_triangles(); co = np.empty(len(o.data.vertices) * 3, np.float32); o.data.vertices.foreach_get('co', co); t = np.empty(len(o.data.loop_triangles) * 3, np.int32); o.data.loop_triangles.foreach_get('vertices', t)
            m = np.array(o.matrix_world); p.append((co.reshape(-1, 3) @ m[:3, :3].T + m[:3, 3])[t])
        p = np.concatenate(p).astype(np.float32); g = np.cross(p[1::3] - p[::3], p[2::3] - p[::3]); raws.append({'p': p, 'n': np.repeat(g / np.maximum(np.linalg.norm(g, axis=1, keepdims=True), 1e-9), 3, 0)})
    lo, hi = np.min([r['p'].min(0) for r in raws], 0), np.max([r['p'].max(0) for r in raws], 0)
    m = {'name': name, 'kind': kind, 'lo': lo, 'hi': hi, 'levels': [{} for _ in raws]}; F.check(m, raws); print('  outline kept:', [l.get('fit') for l in m['levels'][1:]])


def make(name, build, scheme, seed=(0, 0, 0), kind='vehicle', out='out/assets/axis', size=1024):
    """Everything for one vehicle: four levels, places, the counts, then maps, export and sheet by common/."""
    args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    os.makedirs(out, exist_ok=True); new_scene(); paint.scheme(scheme, seed); top = collection(name); levels = [raise_level(build, name, L, top) for L in range(4)]
    for k, x in levels[0][0].props.items(): top[k] = x
    for n, at, fwd, parent in levels[0][0].places:
        e = bpy.data.objects.new(n, None); top.objects.link(e); e['part'] = n; e.empty_display_size = .2; e.rotation_euler = fwd.to_track_quat('X', 'Z').to_euler()
        ps = levels[0][0].parts; e.location = at - (ps[parent].pivot if parent in ps else Vector())
        if parent in levels[0][2]: e.parent = levels[0][2][parent]
    bpy.context.view_layer.update()
    lo, hi = [Vector((1e9,) * 3), Vector((-1e9,) * 3)]
    for o in levels[0][2].values():
        if o['part'].startswith('antenna'): continue
        for v in o.data.vertices:
            p = o.matrix_world @ v.co; lo = Vector(map(min, lo, p)); hi = Vector(map(max, hi, p))
    print(f'MADE {name}: triangles {[l[3] for l in levels]} of {BUDGET}; {hi.x - lo.x:.2f} by {hi.y - lo.y:.2f} by {hi.z:.2f} m; x {lo.x:.2f}..{hi.x:.2f} y {lo.y:.2f}..{hi.y:.2f} z {lo.z:.2f}..')
    for L in range(4):
        by = {}
        for o in levels[L][2].values(): k = o['part'].rstrip('0123456789'); by[k] = by.get(k, 0) + len(o.data.loop_triangles)
        print(f'  level {L}:', by, 'OVER BUDGET' if levels[L][3] > BUDGET[L] else '')
    if 'check' in args: return check(name, levels, kind)
    if 'look' in args:                                          # quick pictures of the shape with the materials as they are; without: maps, export and sheet
        import looks; looks.sheet(name, levels, os.path.join(out, 'look'), args); return
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    from common import finish
    finish(top, family='axis', kind=kind, size=size)

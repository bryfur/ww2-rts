# Building with flat faces that wear the pages of tex.py: every face says what it is made of, and the texture runs over it in metres.
# x runs along the street, the front looks towards -y, z is up; metres. A Mesh becomes one Blender object with UV map `uv` and colour
# attribute `col`: RGB multiplies the texture (baked shadow, dirt), A says how far the instance's own colour goes on (1 wall, 0.5 roof, 0 not).
import math, random, sys, os
sys.path.insert(0, os.path.dirname(__file__))
import numpy as np, tex

PAGES = [tex.layout(0), tex.layout(1)]
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def add(a, b, k=1.0): return (a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def unit(a): l = math.sqrt(dot(a, a)) or 1.0; return (a[0] / l, a[1] / l, a[2] / l)
def normal(p):                                                          # Newell: right for any flat polygon
    n = [0.0, 0.0, 0.0]
    for i in range(len(p)):
        a, b = p[i], p[(i + 1) % len(p)]
        n[0] += (a[1] - b[1]) * (a[2] + b[2]); n[1] += (a[2] - b[2]) * (a[0] + b[0]); n[2] += (a[0] - b[0]) * (a[1] + b[1])
    return unit(n)
def clip(poly, key, lo):                                                # keep the part of a polygon where key(p) >= lo
    out = []
    for i in range(len(poly)):
        a, b = poly[i], poly[(i + 1) % len(poly)]; ka, kb = key(a) - lo, key(b) - lo
        if ka >= -1e-7: out.append(a)
        if (ka > 1e-7 and kb < -1e-7) or (ka < -1e-7 and kb > 1e-7): t = ka / (ka - kb); out.append(tuple(x + (y - x) * t for x, y in zip(a, b)))
    return out
def linear(c): return tuple((x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4) for x in c)

class Mesh:
    def __init__(self, page=0): self.tri, self.page, self.coarse = [], page, False    # tri: three corners (position, normal, uv, rgba); coarse: from afar a face wears one stretched repeat, uncut
    def white(self): x, y, w, h = PAGES[self.page][1]['white']; return ((x + w / 2) / tex.W, self.v(y + h / 2))
    def v(self, row): return (self.page * tex.H + row) / (2 * tex.H)
    # ---- faces
    def fan(self, c):
        for i in range(1, len(c) - 1):
            a, b, d = c[0], c[i], c[i + 1]; n = cross(sub(b[0], a[0]), sub(d[0], a[0]))
            if dot(n, n) > 1e-10: self.tri.append((a, b, d))
    def poly(self, p, mat, tint=1.0, a=0.0, along=None, base=None, shift=0.0, n=None, smooth=None, plain=False):
        """A flat polygon, counter-clockwise from outside. `along`: the way U runs; `base`: a point where V is 0; smooth(p) gives other normals;
        plain: no texture, only the material's average colour. tint may also be a function of the point."""
        if callable(tint): m = Mesh(self.page); m.coarse = self.coarse; m.poly(p, mat, 1.0, a, along, base, shift, n, smooth, plain); self.tri += [tuple((q, w, uv, (*(x * y for x, y in zip(c, tint(q))), c[3])) for q, w, uv, c in t) for t in m.tri]; return
        n = n or normal(p); c = (tint,) * 3 if isinstance(tint, (int, float)) else tuple(tint)
        if plain and mat != 'flat': c = tuple(x * y for x, y in zip(c, linear(tex.mean(mat, self.page)))); mat = 'flat'
        if mat == 'flat': w = self.white(); return self.fan([(q, smooth(q) if smooth else n, w, (*c, a)) for q in p])
        if along is None: along = unit(cross((0, 0, 1), n)) if abs(n[2]) < .999 else (1, 0, 0)
        up = cross(n, along); base = base or (0, 0, 0)
        y0, k = PAGES[self.page][0][mat]; tall = k / tex.PPM; f = lambda q: dot(sub(q, base), up)
        lo, hi = min(map(f, p)), max(map(f, p)); i = math.floor(lo / tall + 1e-4)
        if self.coarse: g = min(1, tall / max(hi - lo, 1e-6)); return self.fan([(r, smooth(r) if smooth else n, ((dot(r, along) + shift) * tex.PPM / tex.W, self.v(y0 + (f(r) - lo) * g * tex.PPM)), (*c, a)) for r in p])
        while i * tall < hi - 1e-4:
            q = clip(p, f, i * tall)
            if len(q) > 2: q = clip(q, lambda r: -f(r), -(i + 1) * tall)
            if len(q) > 2: self.fan([(r, smooth(r) if smooth else n, ((dot(r, along) + shift + (i * 5.37 if mat == 'felt' else 0)) * tex.PPM / tex.W, self.v(y0 + (f(r) - i * tall) * tex.PPM)), (*c, a)) for r in q])
            i += 1
    def cell(self, o, along, up, w, h, name, tint=1.0, a=0.0, flip=False):
        """One window, door ... with its lower left corner at o."""
        x, y, tw, th = PAGES[self.page][1][name]; n = unit(cross(along, up)); q = [(0, 0), (1, 0), (1, 1), (0, 1)]
        self.fan([(add(add(o, along, w * u), up, h * v), n, ((x + (1 - u if flip else u) * tw) / tex.W, self.v(y + v * th)), (tint, tint, tint, a)) for u, v in q])
    # ---- bodies
    def box(self, x0, y0, z0, x1, y1, z1, mat, tint=1.0, a=0.0, top=None, bottom=False, sides='fbrl', turn=0.0, at=(0, 0, 0), grain=False, **k):
        """An upright box; `turn` radians about z around `at`. grain: the texture runs upright (posts)."""
        c, s = math.cos(turn), math.sin(turn); g = lambda x, y, z: (at[0] + x * c - y * s, at[1] + x * s + y * c, at[2] + z)
        F = {'f': [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], 'r': [(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)],
             'b': [(x1, y1, z0), (x0, y1, z0), (x0, y1, z1), (x1, y1, z1)], 'l': [(x0, y1, z0), (x0, y0, z0), (x0, y0, z1), (x0, y1, z1)]}
        for q in sides: self.poly([g(*r) for r in F[q]], mat, tint, a, (0, 0, 1) if grain else None, g(x0, y0, z0), **k)
        if top is not False: self.poly([g(x0, y0, z1), g(x1, y0, z1), g(x1, y1, z1), g(x0, y1, z1)], top or mat, tint, a, (c, s, 0), g(x0, y0, z1), **k)
        if bottom: self.poly([g(x0, y1, z0), g(x1, y1, z0), g(x1, y0, z0), g(x0, y0, z0)], mat, tint, a, (c, s, 0), g(x0, y0, z0), **k)
    def beam(self, p, q, w, h, mat, tint=1.0, a=0.0, ends=True, up=(0, 0, 1)):
        """A squared timber from p to q, the grain along it."""
        d = unit(sub(q, p)); s = cross(d, up); s = unit(s) if dot(s, s) > 1e-6 else (1, 0, 0); u = cross(s, d); c = [(-1, -1), (1, -1), (1, 1), (-1, 1)]
        P = [[add(add(e, s, i * w / 2), u, j * h / 2) for i, j in c] for e in (p, q)]
        for k in range(4):
            m = (k + 1) % 4; self.poly([P[0][k], P[1][k], P[1][m], P[0][m]], mat, tint, a, d, P[0][k])
        if ends: self.poly(P[0], mat, tint, a); self.poly(P[1][::-1], mat, tint, a)
    def pole(self, p, q, r0, r1, n, mat, tint=1.0, a=0.0, cap=True, both=False, **k):
        """A round post, stack or log."""
        d = unit(sub(q, p)); s = unit(cross(d, (0, 0, 1) if abs(d[2]) < .9 else (0, 1, 0))); u = cross(d, s); e = sub(q, p)
        ring = lambda o, r: [add(add(o, s, r * math.cos(6.283185 * i / n)), u, r * math.sin(6.283185 * i / n)) for i in range(n)]
        out = lambda r: unit(sub(sub(r, p), tuple(x * dot(sub(r, p), d) for x in d))); A, B = ring(p, r0), ring(q, r1)
        for i in range(n):
            j = (i + 1) % n; f = [A[i], A[j], B[j], B[i]] if r1 > 1e-4 else [A[i], A[j], B[i]]
            self.poly(f, mat, tint, a, None, p, smooth=out if r1 > 1e-4 and n > 4 else None, n=normal(f), **k)
        if cap and r1 > 1e-4: self.poly(B, mat, tint, a, **k)
        if both: self.poly(A[::-1], mat, tint, a, **k)
    # ---- moving and joining
    def put(self, o, turn=0.0, at=(0, 0, 0), size=1.0, mirror=False):
        c, s = math.cos(turn), math.sin(turn); m = -1 if mirror else 1
        g = lambda p: (at[0] + size * (m * p[0] * c - p[1] * s), at[1] + size * (m * p[0] * s + p[1] * c), at[2] + p[2] * size); h = lambda n: (m * n[0] * c - n[1] * s, m * n[0] * s + n[1] * c, n[2])
        for t in o.tri: t = tuple((g(p), h(n), uv, c_) for p, n, uv, c_ in t); self.tri.append(t[::-1] if mirror else t)
        return self
    def count(self): return len(self.tri)
    # ---- shadow in the corners, dust from the ground up
    def shadow(self, strength=.62, reach=3.5, rays=40, dirt=.22, ground=True):
        """Darkens each corner by how much of the sky it does not see; the ground hides less than a wall."""
        from mathutils.bvhtree import BVHTree
        from mathutils import Vector
        v = [p for t in self.tri for p, *_ in t]; bvh = BVHTree.FromPolygons(v, [(i, i + 1, i + 2) for i in range(0, len(v), 3)], epsilon=0.0)
        g = (math.sqrt(5) - 1) / 2; D = []
        for i in range(rays * 2): z = 1 - (2 * i + 1) / (rays * 2); r = math.sqrt(1 - z * z); D.append((r * math.cos(6.283185 * g * i), r * math.sin(6.283185 * g * i), z))
        memo, out = {}, []
        def seen(p, n):
            k = (*(round(x, 2) for x in p), *(round(x, 1) for x in n))
            if k in memo: return memo[k]
            o = Vector((p[0], p[1], max(p[2], .03) if ground else p[2])) + Vector(n) * .03; s = w = 0.0
            for d in D:
                c = dot(d, n)
                if c < .08: continue
                w += c; hit = bvh.ray_cast(o, Vector(d), reach)
                if hit[0] is not None: s += c * min(1, hit[3] / reach) ** 1.2 * .8
                elif ground and d[2] < -.05: s += c * .72
                else: s += c
            memo[k] = s / w if w else 1.0; return memo[k]
        for t in self.tri:
            r = []
            for p, n, uv, c in t:
                k = 1 - strength * (1 - min(1.0, seen(p, n) * 1.12)); e = dirt * max(0.0, 1 - max(p[2], 0) / .5) if abs(n[2]) < .5 and ground else 0.0
                r.append((p, n, uv, (min(1, c[0] * k * (1 - .75 * e)), min(1, c[1] * k * (1 - e)), min(1, c[2] * k * (1 - 1.35 * e)), c[3])))
            out.append(tuple(r))
        self.tri = out; return self
    # ---- into Blender
    def object(self, name, collection, mat=None):
        import bpy
        key, V, F, keep = {}, [], [], []
        for i, t in enumerate(self.tri):
            f = [key.setdefault(tuple(round(x, 4) for x in p), len(key)) for p, *_ in t]
            if len(set(f)) == 3: F.append(f); keep.append(i)
        V = list(key); me = bpy.data.meshes.new(name); me.from_pydata(V, [], F)
        uv = me.uv_layers.new(name='uv'); col = me.color_attributes.new('col', 'FLOAT_COLOR', 'CORNER'); C = [c for i in keep for c in self.tri[i]]
        uv.data.foreach_set('uv', [x for c in C for x in c[2]]); col.data.foreach_set('color', [x for c in C for x in c[3]])
        me.polygons.foreach_set('use_smooth', [True] * len(me.polygons)); me.normals_split_custom_set([c[1] for c in C]); me.materials.append(material(mat or 'build'))
        if mat == 'trees': me.materials.append(material('bark')); solid = self.solid; me.polygons.foreach_set('material_index', [int(i in solid) for i in keep])      # limbs have no holes
        o = bpy.data.objects.new(name, me); o['page'] = self.page; collection.objects.link(o); return o

FOLDER = os.getcwd() + '/out/assets/build'
def material(name):
    """A page as Blender shows it: texture times vertex colour."""
    import bpy
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m['cut'] = int(name == 'trees'); N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']
    t = N.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(f"{FOLDER}/{'trees' if name == 'bark' else name}_base.png", check_existing=True); u = N.new('ShaderNodeUVMap'); u.uv_map = 'uv'
    a = N.new('ShaderNodeVertexColor'); a.layer_name = 'col'; x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1
    L.new(u.outputs[0], t.inputs[0]); L.new(t.outputs[0], x.inputs[6]); L.new(a.outputs[0], x.inputs[7]); L.new(x.outputs[2], b.inputs['Base Color'])
    b.inputs['Roughness'].default_value = .9; b.inputs['Specular IOR Level'].default_value = .25
    if name == 'trees': leaf(m, t, b)
    return m
def leaf(m, t, b):
    """Leaves in Blender as the game lights them: cut out by alpha, normals as given on both sides, some light coming through."""
    N, L = m.node_tree.nodes, m.node_tree.links; t.image.alpha_mode = 'CHANNEL_PACKED'; g = N.new('ShaderNodeMath'); g.operation = 'GREATER_THAN'; g.inputs[1].default_value = .4; L.new(t.outputs[1], g.inputs[0]); L.new(g.outputs[0], b.inputs['Alpha'])
    q = N.new('ShaderNodeNewGeometry'); s = N.new('ShaderNodeMath'); s.operation = 'MULTIPLY_ADD'; s.inputs[1].default_value = -2; s.inputs[2].default_value = 1; v = N.new('ShaderNodeVectorMath'); v.operation = 'SCALE'
    L.new(q.outputs['Backfacing'], s.inputs[0]); L.new(q.outputs['Normal'], v.inputs[0]); L.new(s.outputs[0], v.inputs['Scale']); L.new(v.outputs[0], b.inputs['Normal'])
WEIGHT = {'Manor_Prussian_1': 3, 'Cottage_Prussian_5': 5, 'Cottage_Prussian_6': 4, 'Cottage_Polish_4': 2, 'Barn_Polish_3': 2, 'Cottage_Log_3': 4, 'Shed_Polish_2': 5}            # how often a model comes up among its like; 10 where nothing is said
def model(name, levels, atlas='build', mat=None, **props):
    """A collection with one object for each level of detail."""
    import bpy
    c = bpy.data.collections.new(name); bpy.context.scene.collection.children.link(c); c['atlas'] = atlas; c['weight'] = WEIGHT.get(name, 10)
    for k, v in props.items(): c[k] = v
    for i, m in enumerate(levels): d = bpy.data.collections.new(f'{name}_{i}'); c.children.link(d); m.object(f'{name}_{i}', d, mat)
    print(f'{name:28s} triangles ' + ' '.join(f'{m.count():6d}' for m in levels), flush=True); return c
def export(name, models, kind, atlas='build'):
    """Writes out/assets/build/NAME.wm for the packer."""
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); import importlib; f = importlib.import_module('common.finish')
    f.finish(list(models), family='build', name=name, kind=kind, atlas=atlas, sheet=False)
    if f.problems: raise SystemExit(1)
def export_atlas(name, cut=False):
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); import importlib; f = importlib.import_module('common.finish')
    f.finish_sheet(name, 'build', f'{FOLDER}/{name}_base.png', f'{FOLDER}/{name}_surface.png', cut)
def start():
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); from common import scene; scene.clean()
def cycles(samples, bounces=2):
    """Pictures on the processor, few samples, cleaned afterwards."""
    import bpy
    s = bpy.context.scene; s.render.engine = 'CYCLES'; c = s.cycles; c.device = 'CPU'; c.samples = samples; c.use_adaptive_sampling = False; c.use_denoising = bounces > 0; c.max_bounces = bounces; c.diffuse_bounces = bounces; c.glossy_bounces = 0; c.transmission_bounces = 0; c.transparent_max_bounces = 24
    if bounces: c.denoiser = 'OPENIMAGEDENOISE'
    s.render.use_persistent_data = True

# Materials by script. Colours are given as they look on the screen (sRGB, 0..1), as in src/units/models.cpp.
# Everything is worked out from the place in the model (Geometry > Position), so nothing needs UVs before baking.
# What gets baked: base colour, roughness, metallic, alpha of the Principled BSDF, and a value named "mask": how much of the
# surface is paint, cloth or coat that the game may recolour (custom property `mask`, or a reroute node with that label).
import bpy, math

def linear(c): return tuple(v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in c[:3]) + (1.0,)

class Nodes:
    """A short way to write node trees: values are sockets, numbers or colours."""
    def __init__(self, name):
        self.m = bpy.data.materials.new(name)
        self.m.use_nodes = True
        self.t = self.m.node_tree
        self.t.nodes.clear()
        self.out = self.t.nodes.new('ShaderNodeOutputMaterial')
        self.bsdf = self.t.nodes.new('ShaderNodeBsdfPrincipled')
        self.t.links.new(self.bsdf.outputs[0], self.out.inputs['Surface'])
        self.geo = self.t.nodes.new('ShaderNodeNewGeometry')
        self.pos = self.geo.outputs['Position']
        xyz = self.t.nodes.new('ShaderNodeSeparateXYZ'); self.t.links.new(self.pos, xyz.inputs[0])
        self.x, self.y, self.z = xyz.outputs
        up = self.t.nodes.new('ShaderNodeSeparateXYZ'); self.t.links.new(self.geo.outputs['Normal'], up.inputs[0])
        self.nx, self.ny, self.nz = up.outputs
    def put(self, socket, v):
        if isinstance(v, bpy.types.NodeSocket): self.t.links.new(v, socket)
        elif isinstance(v, (tuple, list)) and len(v) == 3 and socket.type == 'RGBA': socket.default_value = linear(v)
        else: socket.default_value = v
    def math(self, op, a, b=0.0, c=None, clamp=False):
        n = self.t.nodes.new('ShaderNodeMath'); n.operation, n.use_clamp = op, clamp
        self.put(n.inputs[0], a), self.put(n.inputs[1], b)
        if c is not None: self.put(n.inputs[2], c)
        return n.outputs[0]
    def add(self, a, b): return self.math('ADD', a, b)
    def sub(self, a, b): return self.math('SUBTRACT', a, b)
    def mul(self, a, b): return self.math('MULTIPLY', a, b)
    def least(self, a, b): return self.math('MINIMUM', a, b)
    def most(self, a, b): return self.math('MAXIMUM', a, b)
    def step(self, v, a, b):
        """0 at a, 1 at b, smooth between; b may be below a."""
        n = self.t.nodes.new('ShaderNodeMapRange'); n.interpolation_type = 'SMOOTHSTEP'
        flip = b < a
        for i, q in enumerate((v, b if flip else a, a if flip else b, 1.0 if flip else 0.0, 0.0 if flip else 1.0)): self.put(n.inputs[i], q)
        return n.outputs[0]
    def mix(self, a, b, f):
        n = self.t.nodes.new('ShaderNodeMix'); n.data_type = 'RGBA'
        self.put(n.inputs[0], f), self.put(n.inputs[6], a), self.put(n.inputs[7], b)
        return n.outputs[2]
    def tone(self, colour, k):
        """The colour made lighter or darker: k is a factor."""
        n = self.t.nodes.new('ShaderNodeMix'); n.data_type, n.blend_type = 'RGBA', 'MULTIPLY'
        n.inputs[0].default_value = 1
        g = self.t.nodes.new('ShaderNodeCombineColor')
        for i in range(3): self.put(g.inputs[i], k)
        self.put(n.inputs[6], colour), self.t.links.new(g.outputs[0], n.inputs[7])
        return n.outputs[2]
    def at(self, scale=(1, 1, 1), move=(0, 0, 0)):
        """The place, stretched: scale (1, 1, 0.1) makes streaks running down."""
        n = self.t.nodes.new('ShaderNodeMapping')
        self.put(n.inputs['Vector'], self.pos)
        n.inputs['Scale'].default_value, n.inputs['Location'].default_value = scale, move
        return n.outputs[0]
    def noise(self, scale, detail=3.0, rough=0.55, vector=None):
        """0..1 around 0.5; scale: lumps in a metre."""
        n = self.t.nodes.new('ShaderNodeTexNoise')
        self.put(n.inputs['Vector'], vector or self.pos)
        n.inputs['Scale'].default_value, n.inputs['Detail'].default_value, n.inputs['Roughness'].default_value = scale, detail, rough
        return n.outputs[0]
    def cells(self, scale, vector=None, feature='F1', out='Distance'):
        n = self.t.nodes.new('ShaderNodeTexVoronoi'); n.feature = feature
        self.put(n.inputs['Vector'], vector or self.pos)
        n.inputs['Scale'].default_value = scale
        if out == 'Color':
            g = self.t.nodes.new('ShaderNodeSeparateColor'); self.t.links.new(n.outputs['Color'], g.inputs[0])
            return g.outputs[0]
        return n.outputs[out]
    def chance(self, a, b=0.0):
        """A random number for a pair of whole numbers."""
        v = self.t.nodes.new('ShaderNodeCombineXYZ'); self.put(v.inputs[0], a), self.put(v.inputs[1], b)
        w = self.t.nodes.new('ShaderNodeTexWhiteNoise'); self.t.links.new(v.outputs[0], w.inputs['Vector'])
        return w.outputs['Value']
    def edge(self, width):
        """1 on sharp outer edges, 0 on flats: where paint wears off. Width in metres. Cycles only."""
        b = self.t.nodes.new('ShaderNodeBevel'); b.samples = 8
        b.inputs['Radius'].default_value = width
        d = self.t.nodes.new('ShaderNodeVectorMath'); d.operation = 'DOT_PRODUCT'
        self.t.links.new(b.outputs[0], d.inputs[0]), self.t.links.new(self.geo.outputs['Normal'], d.inputs[1])
        return self.step(d.outputs['Value'], 0.985, 0.80)
    def rows(self, along, step, gap=0.1):
        """1 in the joints between rows of `step` metres along a value (self.z for courses of brick)."""
        return self.math('LESS_THAN', self.math('FRACT', self.math('DIVIDE', along, step)), gap)
    def finish(self, colour, rough=0.8, metal=0.0, mask=None, alpha=None):
        self.put(self.bsdf.inputs['Base Color'], colour), self.put(self.bsdf.inputs['Roughness'], rough), self.put(self.bsdf.inputs['Metallic'], metal)
        if alpha is not None: self.put(self.bsdf.inputs['Alpha'], alpha); self.m['cut'] = 1
        if isinstance(mask, bpy.types.NodeSocket):
            r = self.t.nodes.new('NodeReroute'); r.label = 'mask'; self.t.links.new(mask, r.inputs[0])
        elif mask: self.m['mask'] = float(mask)
        return self.m

DUST = (0.56, 0.50, 0.40)                                       # dry Polish roads in September; ours
MUD = (0.33, 0.27, 0.20)

def _dusty(n, colour, dust, mud):
    """Dust from the ground up to `mud` metres and thinly on what faces up."""
    low = n.mul(n.step(n.add(n.z, n.mul(n.sub(n.noise(2.2, 4), 0.5), mud * 0.9)), mud, mud * 0.1), 0.85)
    top = n.mul(n.step(n.nz, 0.5, 1.0), n.mul(n.step(n.noise(1.4, 4), 0.40, 0.75), 0.45))
    f = n.math('MULTIPLY', n.most(low, top), dust, clamp=True)
    return n.mix(colour, n.mix(DUST, MUD, n.step(n.noise(5, 2), 0.35, 0.7)), f), f

def paint(rgb, name='paint', wear=0.5, dust=0.5, rough=0.62, mud=0.9, patches=None, seed=0, bright=(0.45, 0.45, 0.44), mask=1.0):
    """Painted steel: faded unevenly, streaked by rain, worn to bright metal on edges, dusty below.
    patches: [(rgb, share, size in metres)...] lays camouflage over it, in soft sprayed outlines."""
    n = Nodes(name)
    c = n.tone(rgb, n.add(0.86, n.mul(n.noise(1.1, 5), 0.30)))
    for i, (p, share, size) in enumerate(patches or []):
        f = n.noise(1 / size, 1.5, 0.4, n.at((1, 1, 1), (seed * 7.1 + i * 31.7, seed * 3.3, i * 11.3)))
        c = n.mix(c, n.tone(p, n.add(0.88, n.mul(n.noise(1.7, 4), 0.26))), n.step(f, 0.5 + (0.5 - share) * 0.42, 0.53 + (0.5 - share) * 0.42))
    c = n.tone(c, n.add(0.90, n.mul(n.noise(9, 3, 0.6, n.at((1, 1, 0.08))), 0.20)))
    worn = n.mul(n.edge(0.02), n.step(n.noise(14, 4), 0.62 - 0.25 * wear, 0.72 - 0.15 * wear))
    worn = n.math('MULTIPLY', worn, min(1.0, wear * 1.6), clamp=True)
    c, d = _dusty(n, n.mix(c, bright, worn), dust, mud)
    r = n.add(rough, n.mul(n.sub(n.noise(3, 3), 0.5), 0.18))
    return n.finish(c, n.add(r, n.mul(d, 0.25)), n.mul(worn, n.sub(1.0, d)), n.mul(n.mul(n.sub(1.0, d), n.sub(1.0, worn)), mask))

def camo(rgb, patches, name='camo', **k): return paint(rgb, name, patches=patches, **k)

def steel(rgb=(0.32, 0.32, 0.33), name='steel', rough=0.45, rust=0.15, dust=0.3, mud=0.6):
    n = Nodes(name)
    c = n.tone(rgb, n.add(0.8, n.mul(n.noise(6, 4), 0.4)))
    r = n.mul(n.step(n.noise(4, 5), 0.75 - rust * 0.6, 0.95 - rust * 0.6), 0.9)
    c, d = _dusty(n, n.mix(c, (0.36, 0.22, 0.14), r), dust, mud)
    k = n.sub(1.0, n.most(r, d))
    return n.finish(c, n.add(rough, n.mul(n.sub(1.0, k), 0.4)), n.mul(k, 0.85))

def cloth(rgb, name='cloth', worn=0.4, mud=0.35, dirt=0.5, mask=0.0, folds=1.0):
    """Wool and cotton: no shine, folds as soft light and dark, dirt at the hem."""
    n = Nodes(name)
    f = n.noise(9, 3, 0.55, n.at((1, 1, 0.45)))
    c = n.tone(rgb, n.add(1 - 0.17 * folds, n.mul(f, 0.34 * folds)))
    c = n.mix(c, n.tone(rgb, 1.22), n.mul(n.edge(0.02), worn * 0.7))
    c, d = _dusty(n, c, dirt, mud)
    return n.finish(c, 0.93, 0.0, n.mul(n.sub(1.0, d), mask) if mask else None)

def canvas(rgb=(0.52, 0.50, 0.40), name='canvas', **k): return cloth(rgb, name, folds=0.8, **k)
def rope(rgb=(0.50, 0.42, 0.29), name='rope', **k): return cloth(rgb, name, folds=1.5, **k)

def leather(rgb=(0.17, 0.13, 0.10), name='leather', rough=0.55, dirt=0.4, mud=0.25):
    n = Nodes(name)
    c = n.tone(rgb, n.add(0.8, n.mul(n.noise(18, 4), 0.4)))
    c = n.mix(c, n.tone(rgb, 1.7), n.mul(n.edge(0.012), 0.5))
    c, d = _dusty(n, c, dirt, mud)
    return n.finish(c, n.add(rough, n.mul(d, 0.4)))

def skin(rgb=(0.80, 0.60, 0.47), name='skin'):
    n = Nodes(name)
    return n.finish(n.mix(n.tone(rgb, n.add(0.88, n.mul(n.noise(12, 3), 0.24))), (0.62, 0.38, 0.30), n.mul(n.step(n.noise(20, 2), 0.55, 0.8), 0.3)), 0.62)

def wood(rgb=(0.42, 0.29, 0.18), name='wood', grain='x', rough=0.75, dust=0.35, mud=0.4, varnish=False):
    """Grain runs along x, y or z."""
    n = Nodes(name)
    g = n.noise(1.6, 5, 0.6, n.at(tuple(1.0 if 'xyz'[i] == grain else 22.0 for i in range(3))))
    c = n.mix(n.tone(rgb, 0.68), n.tone(rgb, 1.25), n.step(g, 0.3, 0.7))
    c, d = _dusty(n, c, dust, mud)
    return n.finish(c, n.add(0.45 if varnish else rough, n.mul(d, 0.2)))

def rubber(rgb=(0.15, 0.15, 0.15), name='rubber', dust=0.8, mud=0.7):
    n = Nodes(name)
    c, d = _dusty(n, n.tone(rgb, n.add(0.85, n.mul(n.noise(10, 3), 0.3))), dust, mud)
    return n.finish(c, 0.88)

def tracks(name='tracks', dust=0.75):
    """Bare cast steel, bright where it touches the road, earth in the hollows."""
    n = Nodes(name)
    c = n.mix((0.27, 0.25, 0.24), (0.50, 0.49, 0.47), n.edge(0.015))
    f = n.math('MULTIPLY', n.step(n.noise(5, 4), 0.35, 0.65), dust, clamp=True)
    return n.finish(n.mix(c, MUD, f), n.add(0.5, n.mul(f, 0.4)), n.mul(n.sub(1.0, f), 0.7))

def glass(rgb=(0.10, 0.12, 0.13), name='glass'):
    n = Nodes(name)
    return n.finish(n.tone(rgb, n.add(0.9, n.mul(n.noise(3, 2), 0.2))), 0.12)

def marking(rgb=(0.90, 0.90, 0.87), name='marking', worn=0.4):
    """White crosses, numbers, badges: thin flat pieces a few millimetres above the plate."""
    n = Nodes(name)
    c, d = _dusty(n, n.tone(rgb, n.add(0.88, n.mul(n.noise(12, 4), 0.2))), worn, 0.9)
    return n.finish(c, 0.75)

# ---- Buildings and nature ----

def plaster(rgb=(0.80, 0.77, 0.70), name='plaster', dirt=0.6, mask=1.0):
    n = Nodes(name)
    c = n.tone(rgb, n.add(0.88, n.mul(n.noise(0.7, 6, 0.6), 0.24)))
    c = n.tone(c, n.add(0.92, n.mul(n.noise(3, 4, 0.6, n.at((1, 1, 0.06))), 0.16)))
    low = n.mul(n.step(n.add(n.z, n.mul(n.sub(n.noise(1.5, 5), 0.5), 0.9)), 0.9, 0.05), dirt)
    gone = n.step(n.noise(0.9, 5, 0.65, n.at((1, 1, 1), (9, 4, 2))), 0.70, 0.72)
    return n.finish(n.mix(n.mix(c, (0.45, 0.40, 0.33), low), (0.52, 0.34, 0.27), n.mul(gone, 0.8)), 0.93, 0.0, n.mul(n.sub(1.0, n.most(low, gone)), mask))

def brick(rgb=(0.50, 0.25, 0.19), name='brick', course=0.077, length=0.25, mask=0.0, joint=(0.62, 0.58, 0.51)):
    n = Nodes(name)
    row = n.math('FLOOR', n.math('DIVIDE', n.z, course))
    u = n.math('DIVIDE', n.add(n.add(n.x, n.y), n.mul(n.math('MODULO', row, 2.0), length / 2)), length)      # good on walls along x or y
    c = n.tone(rgb, n.add(0.72, n.mul(n.chance(n.math('FLOOR', u), row), 0.5)))
    j = n.most(n.math('LESS_THAN', n.math('FRACT', u), 0.05), n.rows(n.z, course, 0.16))
    return n.finish(n.tone(n.mix(c, joint, n.mul(j, 0.7)), n.add(0.85, n.mul(n.noise(0.8, 5), 0.3))), 0.92, 0.0, mask)

def stone(rgb=(0.52, 0.49, 0.43), name='stone', size=0.35, mask=0.0):
    n = Nodes(name)
    v = n.at((1, 1, 1.7))
    col = n.tone(n.tone(rgb, n.add(0.75, n.mul(n.cells(1 / size, v, out='Color'), 0.5))), n.add(0.85, n.mul(n.noise(6, 5), 0.3)))
    return n.finish(n.mix((0.40, 0.37, 0.32), col, n.step(n.cells(1 / size, v, 'DISTANCE_TO_EDGE'), 0.02, 0.09)), 0.94, 0.0, mask)

def boards(rgb=(0.44, 0.36, 0.27), name='boards', width=0.2, upright=True, mask=0.0, rough=0.88):
    """Weathered planks, upright or lying, on walls along x or y."""
    n = Nodes(name)
    a = n.add(n.x, n.y) if upright else n.z
    g = n.noise(2, 5, 0.6, n.at((14, 14, 0.8) if upright else (0.8, 0.8, 18)))
    c = n.tone(rgb, n.add(0.55, n.add(n.mul(n.chance(n.math('FLOOR', n.math('DIVIDE', a, width))), 0.4), n.mul(g, 0.5))))
    return n.finish(n.mix(c, (0.12, 0.10, 0.08), n.mul(n.rows(a, width, 0.07), 0.85)), rough, 0.0, mask)

def tiles(rgb=(0.53, 0.27, 0.20), name='tiles', row=0.3, width=0.22, mask=1.0, moss=0.3):
    """Roof tiles: rows by height, so it wants a sloping roof whose eaves run along x or y."""
    n = Nodes(name)
    q = n.math('DIVIDE', n.z, row * 0.7)
    r = n.math('FLOOR', q)
    u = n.math('DIVIDE', n.add(n.add(n.x, n.y), n.mul(n.math('MODULO', r, 2.0), width / 2)), width)
    c = n.tone(rgb, n.add(0.70, n.mul(n.chance(n.math('FLOOR', u), r), 0.45)))
    c = n.tone(c, n.add(0.55, n.mul(n.step(n.math('FRACT', q), 0.0, 0.35), 0.45)))
    c = n.tone(c, n.add(0.85, n.mul(n.noise(0.5, 5), 0.3)))
    g = n.mul(n.step(n.noise(0.9, 6, 0.65), 0.72 - 0.25 * moss, 0.85 - 0.2 * moss), 0.7)
    return n.finish(n.mix(c, (0.30, 0.32, 0.18), g), 0.88, 0.0, n.mul(n.sub(1.0, g), mask))

def thatch(rgb=(0.52, 0.46, 0.34), name='thatch', mask=1.0):
    n = Nodes(name)
    c = n.tone(rgb, n.add(0.55, n.mul(n.noise(3, 5, 0.65, n.at((9, 9, 1.2))), 0.8)))
    c = n.tone(c, n.sub(1.0, n.mul(n.rows(n.z, 0.55, 0.18), 0.25)))
    m = n.mul(n.step(n.noise(0.6, 5), 0.58, 0.75), 0.6)
    return n.finish(n.mix(c, (0.31, 0.33, 0.20), m), 0.97, 0.0, n.mul(n.sub(1.0, m), mask))

def earth(rgb=(0.40, 0.33, 0.24), name='earth'):
    n = Nodes(name)
    return n.finish(n.tone(rgb, n.add(0.65, n.mul(n.noise(4, 7, 0.65), 0.7))), 0.97)

def grass(rgb=(0.36, 0.39, 0.22), name='grass'):
    n = Nodes(name)
    return n.finish(n.mix(n.tone(rgb, n.add(0.6, n.mul(n.noise(14, 6, 0.7), 0.8))), MUD, n.step(n.noise(2.2, 4), 0.6, 0.75)), 0.97)

def bark(rgb=(0.34, 0.28, 0.22), name='bark'):
    n = Nodes(name)
    return n.finish(n.tone(rgb, n.add(0.5, n.noise(5, 6, 0.65, n.at((3, 3, 0.7))))), 0.96)

def leaves(rgb=(0.28, 0.36, 0.16), name='leaves', size=0.12, cover=0.62, mask=1.0):
    """For cards and lumpy hulls: leaves of about `size` metres with holes between them (alpha 0 or 1)."""
    n = Nodes(name)
    v = n.at((1, 1, 1.25))
    c = n.tone(rgb, n.add(0.60, n.add(n.mul(n.cells(1 / size, v, out='Color'), 0.5), n.mul(n.noise(1.2, 3), 0.35))))
    a = n.math('LESS_THAN', n.add(n.cells(1 / size, v), n.mul(n.sub(n.noise(2.3, 3), 0.5), 0.8)), cover)
    return n.finish(c, 0.8, 0.0, mask, a)

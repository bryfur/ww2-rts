"""Surfaces, all by formula from the place on the vehicle (metres), ending in a Principled BSDF so that they can be baked.
Colours are what the eye sees (sRGB 0..1); the sources are with the vehicles that use them."""
import bpy, math


class X:
    """a value in a node tree, with arithmetic"""
    def __init__(s, t, out): s.t, s.o = t, out
    def op(s, kind, *a, clamp=False):
        n = s.t.nodes.new('ShaderNodeMath'); n.operation = kind; n.use_clamp = clamp
        for i, q in enumerate((s,) + a):
            if isinstance(q, X): s.t.links.new(q.o, n.inputs[i])
            else: n.inputs[i].default_value = q
        return X(s.t, n.outputs[0])
    __add__ = __radd__ = lambda s, b: s.op('ADD', b)
    __mul__ = __rmul__ = lambda s, b: s.op('MULTIPLY', b)
    __sub__ = lambda s, b: s.op('SUBTRACT', b)
    __truediv__ = lambda s, b: s.op('DIVIDE', b)
    def __rsub__(s, b): return (s * -1) + b
    def abs(s): return s.op('ABSOLUTE')
    def min(s, b): return s.op('MINIMUM', b)
    def max(s, b): return s.op('MAXIMUM', b)
    def round(s): return s.op('ROUND')
    def clamp(s): return s.op('ADD', 0.0, clamp=True)
    def lt(s, b): return s.op('LESS_THAN', b)
    def gt(s, b): return s.op('GREATER_THAN', b)
    def step(s, a, b):
        """0 at a, 1 at b, smooth between; a may be the greater"""
        n = s.t.nodes.new('ShaderNodeMapRange'); n.interpolation_type = 'SMOOTHSTEP'; flip = a > b
        if flip: a, b = b, a
        s.t.links.new(s.o, n.inputs['Value']); n.inputs['From Min'].default_value = a; n.inputs['From Max'].default_value = b
        r = X(s.t, n.outputs[0]); return 1.0 - r if flip else r


def lin(c): return tuple((x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4) for x in c)


class Surface:
    def __init__(s, name):
        m = bpy.data.materials.new(name); m.use_nodes = True; s.m, s.t = m, m.node_tree
        s.t.nodes.clear(); s.bsdf = s.t.nodes.new('ShaderNodeBsdfPrincipled'); o = s.t.nodes.new('ShaderNodeOutputMaterial')
        s.t.links.new(s.bsdf.outputs[0], o.inputs[0])
        g = s.t.nodes.new('ShaderNodeNewGeometry'); s.pos = g.outputs['Position']; s.normal = g.outputs['Normal']; s.flat = g.outputs['True Normal']
        s.x, s.y, s.z = s.split(s.pos); s.up = s.split(s.flat)[2]

    def split(s, vec):
        n = s.t.nodes.new('ShaderNodeSeparateXYZ'); s.t.links.new(vec, n.inputs[0]); return [X(s.t, o) for o in n.outputs]

    def noise(s, scale, detail=3, seed=0.0, stretch=(1, 1, 1), rough=.55):
        m = s.t.nodes.new('ShaderNodeMapping'); s.t.links.new(s.pos, m.inputs[0]); m.inputs['Scale'].default_value = stretch
        m.inputs['Location'].default_value = (seed, seed * 1.7, -seed * .6)
        n = s.t.nodes.new('ShaderNodeTexNoise'); s.t.links.new(m.outputs[0], n.inputs['Vector'])
        n.inputs['Scale'].default_value = scale; n.inputs['Detail'].default_value = detail; n.inputs['Roughness'].default_value = rough
        return X(s.t, n.outputs[0])

    def attr(s, name):
        n = s.t.nodes.new('ShaderNodeAttribute'); n.attribute_name = name; return s.split(n.outputs['Vector'])

    def rgb(s, c):
        if not isinstance(c, tuple): return c
        n = s.t.nodes.new('ShaderNodeRGB'); n.outputs[0].default_value = (*lin(c), 1); return n.outputs[0]

    def mix(s, f, a, b, kind='MIX'):
        n = s.t.nodes.new('ShaderNodeMix'); n.data_type = 'RGBA'; n.blend_type = kind
        if isinstance(f, X): s.t.links.new(f.o, n.inputs[0])
        else: n.inputs[0].default_value = f
        s.t.links.new(s.rgb(a), n.inputs[6]); s.t.links.new(s.rgb(b), n.inputs[7]); return n.outputs[2]

    def shade(s, c, k):
        """multiply a colour by a value"""
        n = s.t.nodes.new('ShaderNodeVectorMath'); n.operation = 'SCALE'; s.t.links.new(s.rgb(c), n.inputs[0])
        s.t.links.new(k.o, n.inputs['Scale']); return n.outputs[0]

    def edge(s, radius=.02):
        """1 where the surface bends sharply outwards or inwards within the radius"""
        b = s.t.nodes.new('ShaderNodeBevel'); b.samples = 6; b.inputs['Radius'].default_value = radius
        d = s.t.nodes.new('ShaderNodeVectorMath'); d.operation = 'DOT_PRODUCT'; s.t.links.new(b.outputs[0], d.inputs[0]); s.t.links.new(s.normal, d.inputs[1])
        return (1.0 - X(s.t, d.outputs['Value'])).step(.004, .10)

    def ao(s, distance=.25, inside=False):
        a = s.t.nodes.new('ShaderNodeAmbientOcclusion'); a.samples = 8; a.inside = inside; a.inputs['Distance'].default_value = distance
        return X(s.t, a.outputs['AO'])

    def done(s, colour, rough, metal=0.0, mask=None):
        s.t.links.new(s.rgb(colour), s.bsdf.inputs['Base Color'])
        for k, v in (('Roughness', rough), ('Metallic', metal)):
            if isinstance(v, X): s.t.links.new(v.o, s.bsdf.inputs[k])
            else: s.bsdf.inputs[k].default_value = v
        if mask is not None:                                        # how much is paint the game may change; the baker looks for this label
            r = s.t.nodes.new('NodeReroute'); r.label = 'mask'; s.t.links.new(mask.o, r.inputs[0])
        s.bsdf.inputs['Specular IOR Level'].default_value = .35
        return s.m


DUST = (.50, .44, .34)
MUD = (.29, .235, .17)


def weathered(s, c, dust, wear, metal=(.36, .35, .33), mud_top=.75):
    """paint as it is after some weeks in the field: uneven tone, streaks, worn edges, rivets, grime in corners, dust and mud from below"""
    c = s.shade(c, .80 + .40 * s.noise(1.6, 3, 3.1) * 1.0)
    c = s.shade(c, .90 + .20 * s.noise(9, 4, 7.7))
    side = 1.0 - s.up.abs().step(.4, .8)
    c = s.shade(c, 1.0 - side * .22 * s.noise(7, 3, 1.3, (1, 1, .10)).step(.50, .72))       # rain streaks
    c = s.mix((s.up.step(.75, 1.0) * .10 * s.noise(3, 2, 4.0)).clamp(), c, (.80, .80, .74))          # sun-bleached tops
    # rivets and plate edges from the plate's own measure
    u, v, _ = s.attr('plate'); w, h, p = s.attr('size'); inset = .022
    row = p.lt(-.001); some = p.abs().gt(.001); q = p.abs().max(.02)
    def along(a, length):
        run = (length - 2 * inset).max(.02); k = (run / q).round().max(1.0); d = run / k; f = (a - inset) / d
        return (f - f.round()).abs() * d
    au, av = along(u, w), along(v, h)
    ev, eu = (v - inset).abs().min((h - v - inset).abs()), (u - inset).abs().min((w - u - inset).abs())
    mid = (v - h * .5).abs()
    hyp = lambda a, b: (a * a + b * b).op('SQRT')
    d = row * hyp(au, mid) + (1.0 - row) * hyp(au, ev).min(hyp(av, eu))
    head = d.step(.014, .008) * some; ring = d.step(.028, .010) * some
    c = s.shade(c, 1.0 - .50 * ring + .85 * head)
    rim = u.min(w - u).min(v.min(h - v))
    n = s.noise(38, 4, 9.2, rough=.7)
    worn = (rim.step(.012, .002) * .55 + s.edge(.014)).clamp() * (1.0 - row)
    c = s.mix((worn * .42).clamp(), c, s.shade(c, 1.0 * s.noise(2, 1) * 0.0 + 1.9))          # light catches a worn edge
    chips = (worn + wear * .5 - 1.0 + n * 1.0).step(.52, .60) * wear + (n * 1.0 * s.noise(3, 2, 5.5)).step(.44, .47) * wear * .6
    c = s.mix(chips.clamp(), c, metal)
    corner = 1.0 - s.ao(.16).step(.25, .95)
    c = s.mix((corner * .55).clamp(), c, (.13, .115, .09))
    lie = s.up.step(.6, .98) * s.noise(4, 4, 2.2).step(.35, .75) * .40
    low = s.z + (s.noise(6, 4, 8.8) - .5) * .5
    veil = low.step(mud_top + .75, .1) * .55
    c = s.mix(((lie + veil) * dust).clamp(), c, DUST)
    mud = low.step(mud_top, mud_top * .25) * s.noise(11, 5, 6.1).step(.36, .56) * dust
    c = s.mix((mud * .85).clamp(), c, MUD)
    return c, mud, chips


def paint(rgb, wear=.5, dust=.6, name='paint', rough=.66, mud_top=.75):
    s = Surface(name); c, mud, chips = weathered(s, rgb, dust, wear, mud_top=mud_top)
    return s.done(c, (rough + .25 * mud - .18 * chips).clamp(), (chips * .5).clamp(), ((1.0 - mud * .85) * (1.0 - chips.clamp())).clamp())


def field(rgb, wear=.5, dust=.95, name='paint', rough=.70, mud_top=.8, fade=(.47, .47, .33), seed=0.0):
    """one colour after a summer in the open: bleached in large patches, dark where hands and oil have been, streaked with dust that has run down the plates"""
    s = Surface(name); c = s.mix((s.noise(1.1, 3, 21.0 + seed).step(.44, .66) * .42).clamp(), s.rgb(rgb), fade)
    c = s.mix((s.noise(1.9, 3, 33.0 + seed).step(.55, .72) * .45).clamp(), c, tuple(v * .58 for v in rgb))
    side = 1.0 - s.up.abs().step(.4, .8)
    c = s.mix((side * s.noise(6, 3, 41.0, (1, 1, .08)).step(.52, .70) * .38).clamp(), c, DUST)
    c, mud, chips = weathered(s, c, dust, wear, mud_top=mud_top)
    return s.done(c, (rough + .2 * mud - .18 * chips).clamp(), (chips * .5).clamp(), ((1.0 - mud * .85) * (1.0 - chips.clamp())).clamp())


def camo(colours, wear=.5, dust=.6, name='paint', size=1.0, seed=0.0, outline=None, outline_w=.009, rough=.66, stretch=(1, 1, 1), share=None, mud_top=.75, wobble=.35):
    """large patches with hard edges, by turns; outline: the dark line French works painted between them"""
    s = Surface(name); c = s.rgb(colours[0]); lines = None
    for i, k in enumerate(colours[1:]):
        f = s.noise(1.15 / size, 1.0, seed + 13.7 * (i + 1), stretch, wobble); at = 1 - (share[i] if share else .42 - .04 * i)
        at = .5 + (at - .5) * .62                                                            # noise crowds about the middle
        c = s.mix(f.step(at - .003, at + .003), c, k)
        if outline:
            e = (f - at).abs().step(outline_w, outline_w * .75)
            c = s.mix(e.clamp(), c, outline)
    c, mud, chips = weathered(s, c, dust, wear, mud_top=mud_top)
    return s.done(c, (rough + .25 * mud - .18 * chips).clamp(), (chips * .5).clamp(), ((1.0 - mud * .85) * (1.0 - chips.clamp())).clamp())


def plain(name, rgb, rough=.8, metal=0.0, vary=.35, dust=.4, low=.8):
    """rubber, cloth, wood, bare steel: one colour, uneven, dusty near the ground and on top"""
    s = Surface(name); c = s.shade(rgb, (1 - vary / 2) + vary * s.noise(14, 4, 2.0))
    corner = 1.0 - s.ao(.10).step(.2, .95)
    c = s.mix((corner * .5).clamp(), c, (.08, .07, .06))
    d = (s.z + (s.noise(8, 4, 3.3) - .5) * .4).step(low, .05) * dust + s.up.step(.7, 1.0) * dust * .3
    c = s.mix(d.clamp(), c, MUD)
    return s.done(c, rough, metal)


def wooden(name='wood', rgb=(.40, .33, .23)):
    s = Surface(name); c = s.shade(rgb, .55 + .9 * s.noise(9, 4, 1.0, (.15, 1, 1)))
    return s.done(s.mix(((1.0 - s.ao(.1).step(.2, .95)) * .5).clamp(), c, (.1, .08, .06)), .85)


def rust(name='rust'):
    s = Surface(name); c = s.mix(s.noise(16, 5, 1).step(.3, .7), (.33, .20, .12), (.17, .12, .09))
    return s.done(c, .9, .1)


def track_steel(name='track', rgb=(.29, .265, .235)):
    """links: each stretch of the band is one link and knows the distance to its ends (u) and edges (v)"""
    s = Surface(name); c = s.shade(rgb, .75 + .5 * s.noise(20, 4, 2.0)); u, v, _ = s.attr('plate'); w, h, _ = s.attr('size')
    on = w.lt(50)
    a = u / w; b = v / h
    gap = (a.min(1.0 - a)).step(.10, .04); bar = (a - .5).abs().step(.20, .13); holes = (b - .5).abs().op('PINGPONG', .25).step(.10, .15) * (1.0 - bar)
    c = s.shade(c, 1.0 - on * (gap * .72 + holes * .38 * (1.0 - gap)))
    c = s.mix((on * bar * (1.0 - gap) * .5).clamp(), c, (.44, .42, .39))
    d = ((s.noise(9, 4, 3.3)).step(.35, .7) * .6 + on * gap * .3).clamp()
    c = s.mix(d, c, MUD)
    return s.done(c, (d * .4 + .5).clamp(), (1.0 - d) * .6)


def common(set_=None):
    """what every vehicle has beside its paint"""
    m = {
        'dark': plain('dark', (.055, .052, .048), .95, dust=.15),
        'rubber': plain('rubber', (.12, .115, .11), .92, dust=.55, low=.7),
        'track': track_steel(),
        'steel': plain('steel', (.30, .29, .28), .5, .6, dust=.2),
        'canvas': plain('canvas', (.44, .40, .29), .97, vary=.5, dust=.3),
        'leather': plain('leather', (.26, .17, .11), .7, dust=.2),
        'glass': plain('glass', (.42, .46, .46), .12, 0, .1, dust=.1),
        'red': plain('red', (.56, .10, .08), .7, dust=.2),
        'white': plain('white', (.80, .79, .74), .8, dust=.2),
        'yellow': plain('yellow', (.80, .66, .16), .75, dust=.2),
        'blue': plain('blue', (.12, .20, .46), .75, dust=.2),
        'black': plain('black', (.07, .07, .07), .8, dust=.2),
        'wood': wooden(), 'rust': rust(),
    }
    m.update(set_ or {}); return m

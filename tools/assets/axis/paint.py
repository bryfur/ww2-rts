"""What the vehicles are made of. Procedural, in vehicle coordinates (Geometry > Position), all ending in a Principled BSDF; a node named
`mask` says how much of the surface is paint that another scheme may recolour (dust and wear take it away)."""
import bpy, math

_mats, _scheme = {}, {}

# First, second and third colour, sRGB as seen from some way off: weathered, so lighter than the paint in the tin; shares of the second and third; size of the patches (m)
SCHEMES = {
    # Germany: dark grey no. 46 with dark brown no. 45 on about a third, blended edges, ordered in 1937, dropped in June 1940 (known from the books of Jentz and Doyle, from memory). Shades: ours.
    'german1939': dict(c=((.375, .392, .400), (.375, .325, .285), (0, 0, 0)), share=(.34, 0), size=2.3, soft=.10),
    'german1940': dict(c=((.355, .372, .382), (0, 0, 0), (0, 0, 0)), share=(0, 0), size=2, soft=.1),
    # Lorries taken from firms and farms: often still in their own colours, or in one coat of grey over them (photographs of 1939). Shades: guesses.
    'field': dict(c=((.385, .400, .400), (0, 0, 0), (0, 0, 0)), share=(0, 0), size=2, soft=.1),
    'civil_green': dict(c=((.265, .325, .270), (0, 0, 0), (0, 0, 0)), share=(0, 0), size=2, soft=.1),
    'civil_brown': dict(c=((.400, .300, .240), (0, 0, 0), (0, 0, 0)), share=(0, 0), size=2, soft=.1),
    'civil_blue': dict(c=((.285, .330, .390), (0, 0, 0), (0, 0, 0)), share=(0, 0), size=2, soft=.1),
    'polish_green': dict(c=((.380, .390, .270), (0, 0, 0), (0, 0, 0)), share=(0, 0), size=2, soft=.1),        # lorries and cars of the Polish army: one coat of khaki green
    # Poland from 1936/37: grey sand, olive green and dark brown, sprayed, soft edges, patches longer than high. Shades: ours.
    'polish1939': dict(c=((.625, .575, .440), (.375, .400, .265), (.345, .270, .210)), share=(.40, .30), size=1.9, soft=.05),
}

LOOK = {        # colour (sRGB), roughness, metal, how much dust it takes
    'steel': ((.250, .255, .260), .50, .7, .5), 'dark': ((.175, .172, .168), .8, 0, .3), 'track': ((.330, .300, .270), .65, .5, 1.2), 'rubber': ((.150, .148, .145), .92, 0, .75), 'wood': ((.520, .400, .265), .85, 0, .5),
    'canvas': ((.480, .465, .370), .95, 0, .6), 'leather': ((.225, .185, .148), .75, 0, .4), 'glass': ((.150, .190, .200), .10, 0, .2), 'tilt': ((.395, .405, .340), .97, 0, .7), 'boards': ((.430, .370, .290), .90, 0, .8), 'chrome': ((.560, .570, .570), .30, .6, .4), 'sack': ((.560, .490, .360), .97, 0, .4), 'crate': ((.410, .400, .300), .88, 0, .5), 'leaves': ((.300, .370, .190), .90, 0, .2), 'rust': ((.330, .270, .235), .92, .2, .5), 'gap': ((.110, .110, .108), .95, 0, 0),
    'white': ((.830, .825, .790), .80, 0, .7), 'black': ((.090, .090, .092), .80, 0, .5), 'red': ((.520, .140, .110), .75, 0, .5), 'rope': ((.270, .265, .255), .60, .5, .5), 'cloth': ((.420, .420, .340), .97, 0, .5),
    'lamp': ((.740, .750, .720), .12, .3, .1), 'yellow': ((.780, .640, .200), .80, 0, .5), 'primer': ((.420, .210, .150), .85, 0, .5), 'ash': ((.430, .410, .385), 1.0, 0, 0), 'burnt': ((.230, .170, .140), .95, .2, .3)}


def reset(): _mats.clear()
def scheme(name, seed=(0, 0, 0)): _scheme.clear(); _scheme.update(SCHEMES[name], seed=seed)
def lin(c): return tuple(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c)


class Nodes:
    """A thin way to write node trees as sums."""
    def __init__(s, tree): s.t = tree
    def put(s, sock, x):
        if isinstance(x, bpy.types.NodeSocket): s.t.links.new(x, sock)
        elif isinstance(x, (tuple, list)): sock.default_value = (*x, 1)[:4] if len(sock.default_value) == 4 else x
        else: sock.default_value = x
    def node(s, kind, out=0, props=None, ins=None):
        n = s.t.nodes.new(kind)
        for a, x in (props or {}).items(): setattr(n, a, x)
        for a, x in (ins or {}).items(): s.put(n.inputs[a], x)
        return n.outputs[out]
    def math(s, op, a, b=0.0, c=0.0): return s.node('ShaderNodeMath', 0, {'operation': op}, {0: a, 1: b, 2: c})
    def add(s, a, b): return s.math('ADD', a, b)
    def mul(s, a, b): return s.math('MULTIPLY', a, b)
    def less(s, a): return s.math('SUBTRACT', 1.0, a)
    def step(s, x, lo, hi): return s.node('ShaderNodeMapRange', 0, {'interpolation_type': 'SMOOTHSTEP'}, {'Value': x, 'From Min': lo, 'From Max': hi, 'To Min': 0.0, 'To Max': 1.0})
    def mix(s, a, b, k): return s.node('ShaderNodeMix', 2, {'data_type': 'RGBA'}, {0: k, 6: a, 7: b})
    def noise(s, p, scale, detail=2.0, rough=.5, distort=0.0): return s.node('ShaderNodeTexNoise', 0, None, {'Vector': p, 'Scale': scale, 'Detail': detail, 'Roughness': rough, 'Distortion': distort})
    def vec(s, op, a, b=(0, 0, 0)): return s.node('ShaderNodeVectorMath', 0, {'operation': op}, {0: a, 1: b})
    def scale(s, a, k): return s.node('ShaderNodeVectorMath', 0, {'operation': 'SCALE'}, {0: a, 'Scale': k})


def share(n, x, k, soft):
    """1 where noise is among its highest `k` part (noise of Blender lies about .5 with a spread of about .11)."""
    from statistics import NormalDist
    at = NormalDist(.5, .105).inv_cdf(1 - k); return n.step(x, at - soft * .2, at + soft * .2)


def material(name):
    if name in _mats: return _mats[name]
    m = _mats[name] = bpy.data.materials.new(name); m.use_nodes = True; t = m.node_tree; n = Nodes(t); b = t.nodes['Principled BSDF']
    geo = t.nodes.new('ShaderNodeNewGeometry'); pos, nor = geo.outputs['Position'], geo.outputs['Normal']
    z = n.node('ShaderNodeSeparateXYZ', 2, None, {0: pos}); up = n.node('ShaderNodeSeparateXYZ', 2, None, {0: nor})
    fine, mid, big = n.noise(pos, 38, 4), n.noise(pos, 6, 4), n.noise(pos, 1.6, 3)
    mask = 0.0; own = name == 'paint' or name == 'plain'
    if own:
        k = _scheme; c = [lin(x) for x in k['c']]; col = c[0]; rough, metal, dusty, mask = .62, 0.0, 1.0, 1.0
        q = n.vec('ADD', n.vec('MULTIPLY', pos, (1 / k['size'], 1 / k['size'], 1.6 / k['size'])), k['seed'])
        if name == 'paint':
            if k['share'][0]: col = n.mix(col, c[1], share(n, n.noise(q, 1.7, 1.2, .4, .5), k['share'][0], k['soft']))
            if k['share'][1]: col = n.mix(col, c[2], share(n, n.noise(n.vec('ADD', q, (17.3, 5.1, 9.7)), 1.9, 1.2, .4, .5), k['share'][1], k['soft']))
    else: c, rough, metal, dusty = LOOK[name]; col = lin(c)
    if name not in ('gap', 'glass', 'lamp', 'dark'):
        streak = n.noise(n.vec('MULTIPLY', pos, (9, 9, .9)), 1.0, 3)             # uneven fading, and streaks down the sides
        col = n.scale(col, n.add(.76, n.add(n.mul(big, .18), n.add(n.mul(mid, .14), n.mul(streak, .16)))))
        if name in ('tilt', 'canvas'):                                          # folds, stains where the water runs
            f = n.noise(n.vec('MULTIPLY', pos, (3.0, 1.2, .8)), 1.6, 4, .55, 1.2); col = n.scale(col, n.add(.62, n.mul(f, .74)))
        if name in ('wood', 'boards', 'crate'):                                  # grain along the boards
            col = n.scale(col, n.add(.82, n.mul(n.noise(n.vec('MULTIPLY', pos, (2.5, 34, 34)), 1.0, 4), .36)))
        near = n.node('ShaderNodeAmbientOcclusion', 1, {'samples': 12}, {'Distance': .10})
        if own or name in ('white', 'primer', 'yellow'):                       # edges lose paint, and so does what boots tread on
            edge = n.less(n.node('ShaderNodeVectorMath', 1, {'operation': 'DOT_PRODUCT'}, {0: n.node('ShaderNodeBevel', 0, {'samples': 8}, {'Radius': .010}), 1: nor}))
            wear = n.mul(n.mul(n.step(edge, .02, .14), n.step(fine, .40, .60)), n.mul(n.step(near, .75, .95), .62))
            wear = n.math('MAXIMUM', wear, n.mul(n.mul(n.step(n.noise(pos, 22, 5, .7), .66, .71), n.step(up, .3, .9)), .30))
            col = n.mix(col, lin((.50, .505, .50)), wear); metal = n.mul(wear, .4); mask = n.mul(mask, n.less(wear))
        col = n.mix(col, lin((.12, .11, .10)), n.mul(n.less(near), .60))           # corners gather dirt
        if dusty:                                                              # dust on what faces up, mud round the running gear
            low = n.less(n.step(z, .20, 1.15)); lie = n.mul(n.step(up, .35, .95), n.step(n.add(n.mul(mid, .6), n.mul(big, .6)), .38, .92))
            d = n.add(n.mul(lie, .16), n.mul(low, n.add(.05, n.mul(n.step(mid, .38, .66), .26))))
            if name in ('rubber', 'track'): d = n.add(d, n.mul(n.step(fine, .40, .65), .16))
            d = n.math('MINIMUM', n.mul(d, dusty), .70)
            col = n.mix(col, lin((.520, .465, .375)), d); rough = n.add(n.mul(rough, n.less(d)), n.mul(.96, d)); mask = n.mul(mask, n.less(d))
    for k, x in (('Base Color', col), ('Roughness', rough), ('Metallic', metal)): n.put(b.inputs[k], x)
    b.inputs['Specular IOR Level'].default_value = .5 if name in ('glass', 'lamp') else .25
    v = t.nodes.new('ShaderNodeMath'); v.name = v.label = 'mask'; v.operation = 'ADD'; n.put(v.inputs[0], mask); v.inputs[1].default_value = 0
    m['mask'] = 1.0 if own else 0.0
    return m

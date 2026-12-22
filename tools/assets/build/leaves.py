# Paints the trees' page: tools/assets/blender tools/assets/build/leaves.py [KIND,KIND...]
# Every twig is modelled leaf by leaf and photographed from straight above; boughs are photographed from cards of those twigs, and the picture of
# the whole tree from its nearest level. Writes out/assets/build/trees_base.png (summer colour, alpha = opacity in summer) and
# trees_surface.png (red roughness, green the order in which leaves fall with 0 for wood, blue shadow, alpha = opacity in winter).
import sys, os, math; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, numpy as np, random
from kit import *
import tex, tree
from tree import TW, TH, KINDS, PARTS, INSET, cellof
OUT = FOLDER

# ---- what each kind's leaves are like. size: length of a leaf, metres (a third larger than life, so that it survives the distance)
def oval(p=1.0, wide=.32, tip=.6): return [(t, wide * math.sin(math.pi * t ** tip) ** p) for t in np.linspace(0, 1, 6)]
OAK = [(0, .02), (.14, .07), (.24, .17), (.32, .11), (.46, .25), (.55, .15), (.70, .28), (.79, .19), (.90, .17), (1, .03)]
LEAF = {   # outline, length, how many on a card, twig length share, colours dark/light (sRGB), bark painter
    'oak': dict(shape=OAK, size=.125, n=360, col=((.21, .262, .095), (.395, .445, .175)), twig=(.33, .29, .235)),
    'beech': dict(shape=oval(1, .33, .8), size=.09, n=560, col=((.195, .265, .085), (.385, .46, .16)), twig=(.40, .37, .33)),
    'lime': dict(gold=0.07, shape=oval(.6, .46, .5), size=.095, n=480, col=((.245, .312, .105), (.455, .51, .21)), twig=(.32, .28, .23)),
    'birch': dict(gold=0.09, shape=oval(1.2, .40, .55), size=.062, n=620, col=((.262, .322, .11), (.5, .545, .22)), twig=(.30, .22, .19), hang=1),
    'poplar': dict(gold=0.06, shape=oval(1.1, .46, .5), size=.085, n=520, col=((.235, .305, .1), (.445, .505, .19)), twig=(.40, .37, .31), up=1),
    'willow': dict(shape=oval(1, .10, .9), size=.13, n=620, col=((.25, .305, .16), (.45, .495, .29)), twig=(.42, .37, .24), up=1),
    'apple': dict(shape=oval(.8, .30, .8), size=.085, n=460, col=((.232, .278, .118), (.42, .46, .215)), twig=(.31, .275, .24)),
    'alder': dict(shape=oval(.7, .42, .9), size=.09, n=500, col=((.17, .232, .09), (.335, .4, .155)), twig=(.27, .24, .215)),
    'thorn': dict(shape=OAK, size=.07, n=560, col=((.205, .258, .098), (.4, .445, .185)), twig=(.32, .28, .235)),
    'olive': dict(shape=oval(1, .11, .9), size=.09, n=620, col=((.225, .255, .165), (.44, .465, .34)), twig=(.42, .39, .34))}

def scene():
    s = bpy.context.scene
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    cycles(12, 0); s.view_settings.view_transform = 'Raw'; s.render.film_transparent = True; s.render.image_settings.file_format = 'PNG'; s.render.image_settings.color_mode = 'RGBA'; s.render.resolution_percentage = 100
    s.cycles.filter_width = .9; c = bpy.data.cameras.new('cam'); c.type = 'ORTHO'; c.clip_end = 200; o = bpy.data.objects.new('cam', c); s.collection.objects.link(o); s.camera = o
def glow(name, build):
    """A material that shines in exactly the numbers it is given; build(nodes, links) returns (colour socket, opacity socket)."""
    m = bpy.data.materials.new(name); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; N.clear(); c, a = build(N, L)
    e, t, x, o = N.new('ShaderNodeEmission'), N.new('ShaderNodeBsdfTransparent'), N.new('ShaderNodeMixShader'), N.new('ShaderNodeOutputMaterial'); g = N.new('ShaderNodeMath'); g.operation = 'GREATER_THAN'; g.inputs[1].default_value = .5
    L.new(c, e.inputs[0]); L.new(a, g.inputs[0]); L.new(g.outputs[0], x.inputs[0]); L.new(t.outputs[0], x.inputs[1]); L.new(e.outputs[0], x.inputs[2]); L.new(x.outputs[0], o.inputs[0]); return m
def attr(N, name): a = N.new('ShaderNodeAttribute'); a.attribute_name = name; return a
def mul(N, L, a, b): x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; L.new(a, x.inputs[6]); L.new(b, x.inputs[7]); return x.outputs[2]
def photo(objs, passes, w, h, cx, cy, wide, up=(0, 0)):
    """Straight down on (cx, cy), `wide` metres across; one picture for each pass (a material). Returns arrays (h, w, 4), row 0 at the bottom, not premultiplied."""
    s = bpy.context.scene; cam = s.camera; out = []
    if up == 'side': cam.location = (cx, -80, cy); cam.rotation_euler = (math.pi / 2, 0, 0)
    else: cam.location = (cx, cy, 90); cam.rotation_euler = (0, 0, 0)
    cam.data.sensor_fit = 'HORIZONTAL'; cam.data.ortho_scale = wide; s.render.resolution_x, s.render.resolution_y = w, h
    for m in passes:
        for o in objs: o.data.materials.clear(); o.data.materials.append(m)
        s.render.filepath = '/dev/shm/ww2-leaf.png'; bpy.ops.render.render(write_still=True); i = bpy.data.images.load(s.render.filepath); i.colorspace_settings.name = 'Non-Color'; i.alpha_mode = 'CHANNEL_PACKED'; a = np.array(i.pixels[:], np.float32).reshape(h, w, 4); bpy.data.images.remove(i); out.append(a)
    return out
def bleed(rgb, a):                                                      # spreads colour under what is clear, so that no dark rims appear in the distance
    c, k = rgb * a[..., None], a.copy(); lv = []
    while min(k.shape) > 1:
        lv.append((c, k)); h, w = k.shape; h2, w2 = h // 2 * 2, w // 2 * 2; f = lambda q: (q[:h2:2, :w2:2] + q[1:h2:2, :w2:2] + q[:h2:2, 1:w2:2] + q[1:h2:2, 1:w2:2]) / 4; c, k = f(c), f(k)
    fill = c / np.maximum(k, 1e-5)[..., None]
    for c, k in reversed(lv):
        h, w = k.shape; y = np.minimum(np.arange(h) // 2, fill.shape[0] - 1); x = np.minimum(np.arange(w) // 2, fill.shape[1] - 1); up = fill[y][:, x]; q = np.clip(k * 1.0, 0, 1)[..., None]; fill = np.where(k[..., None] > .02, (c / np.maximum(k, 1e-5)[..., None]) * q + up * (1 - q), up)
    return fill
def page(kind, part, base, surf, B, S):
    """Puts one picture (base RGBA, surface RGBA) into its place, with a clear border."""
    x, y, w, h = cellof(kind, part); a = base[..., 3].copy(); wa = surf[..., 3].copy()
    if part not in ('bark', 'split'):
        for q in (a, wa): q[:3] = q[-3:] = 0; q[:, :3] = q[:, -3:] = 0
    B[y:y + h, x:x + w, :3] = base[..., :3] if part in ('bark', 'split') else bleed(base[..., :3], a); B[y:y + h, x:x + w, 3] = a; f = surf if part in ('bark', 'split') else np.concatenate([bleed(surf[..., :3], a), surf[..., 3:]], -1); S[y:y + h, x:x + w, :3] = f[..., :3]; S[y:y + h, x:x + w, 3] = wa

# ---- a twig, leaf by leaf; it lies in the plane z = 0 of a square 1 x 1, stem at the bottom middle, size `card` metres
class Twig:
    def __init__(s): s.V, s.F, s.C, s.O = [], [], [], []              # corners, faces, colour, (0, order, shadow)
    def poly(s, P, col, order, shade): n = len(s.V); s.V += [tuple(p) for p in P]; s.F.append(tuple(range(n, n + len(P)))); s.C += [(*col, 1)] * len(P); s.O += [(0, order, shade, 1)] * len(P)
    def stick(s, a, b, r0, r1, col, z=0):
        d = np.array(b, float)[:2] - np.array(a, float)[:2]; n = np.array([-d[1], d[0]]) / (np.linalg.norm(d) + 1e-9)
        for k, t in ((-1, .72), (0, 1.12)): s.poly([(a[0] + n[0] * r0 * k, a[1] + n[1] * r0 * k, a[2] + z), (b[0] + n[0] * r1 * k, b[1] + n[1] * r1 * k, b[2] + z), (b[0] + n[0] * r1 * (k + 1), b[1] + n[1] * r1 * (k + 1), b[2] + z), (a[0] + n[0] * r0 * (k + 1), a[1] + n[1] * r0 * (k + 1), a[2] + z)][::-1], [c * t for c in col], 0, .9)
    def object(s):
        me = bpy.data.meshes.new('twig'); me.from_pydata(s.V, [], s.F)
        for n, q in (('c', s.C), ('o', s.O)): a = me.color_attributes.new(n, 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', [x for v in q for x in v])
        o = bpy.data.objects.new('twig', me); bpy.context.scene.collection.objects.link(o); return o
def twigs(rng, up=0, hang=0, n=9, spread=1.0):
    """Main stem and side stems: list of polylines (points) with thickness."""
    main = [np.array([.5, .02, 0.0])]; a = math.pi / 2; k = 9
    for i in range(k): a += rng.gauss(0, .11) - (a - math.pi / 2) * .25; main.append(main[-1] + np.array([math.cos(a), math.sin(a), 0]) * .092)
    out = [(main, .011, .003)]
    for i in range(n):
        j = (i * (k - 1)) // n; sd = 1 if i % 2 else -1; b = math.pi / 2 - sd * rng.uniform(.55, .95) * (.55 if up or hang else 1) * spread; L = (.56 - .040 * j) * rng.uniform(.85, 1.12); p = [main[j]]
        for _ in range(5): b += rng.gauss(0, .12) + sd * .05 * (1 if up else -.4); p.append(p[-1] + np.array([math.cos(b), math.sin(b), 0]) * L / 5)
        out.append((p, .0065, .002))
        for q in (2, 3, 4):
            c = b + rng.choice((-1, 1)) * rng.uniform(.5, .9); m = rng.uniform(.10, .20); out.append(([p[q], p[q] + np.array([math.cos(c), math.sin(c), 0]) * m], .004, .0015))
    return out
def leafy(kind, seed, card):
    q = LEAF[kind]; rng = random.Random(seed); t = Twig(); S = twigs(rng, q.get('up', 0), q.get('hang', 0)); pts = []
    for p, r0, r1 in S:
        for i in range(len(p) - 1): t.stick(p[i], p[i + 1], r0 + (r1 - r0) * i / (len(p) - 1), r0 + (r1 - r0) * (i + 1) / (len(p) - 1), q['twig'], .001 * i)
        for i in range(1, len(p)):
            for _ in range(3): f = rng.random(); pts.append((p[i - 1] * (1 - f) + p[i] * f, p[i] - p[i - 1]))
    size = q['size'] / card; lo, hi = np.array(q['col'][0]), np.array(q['col'][1])
    for i in range(q['n']):
        at, d = pts[rng.randrange(len(pts))]; g = math.atan2(d[1], d[0]); a = g + rng.choice((-1, 1)) * rng.uniform(.3, 1.15) * (.6 if q.get('hang') or q.get('up') else 1); z = .02 + .5 * i / q['n']; L = size * rng.uniform(.75, 1.2); tilt = rng.uniform(.45, 1.0); roll = rng.uniform(-.7, .7)
        dx = np.array([math.cos(a), math.sin(a)]); nx = np.array([-dx[1], dx[0]]); at = at[:2] + dx * size * .12; at = np.clip(at, .04, .93)
        k = .42 + .58 * (i / q['n']) ** .8; deep = .76 + .24 * (i / q['n']) ** .7; col = lo + (hi - lo) * min(1, max(0, k * rng.uniform(.45, 1.15))); col = col * np.array([1 + rng.uniform(-.06, .10), 1, 1 + rng.uniform(-.10, .05)]); order = .12 + .86 * rng.random()
        if rng.random() < q.get('gold', .035): col = np.array((.60, .52, .17)) * rng.uniform(.75, 1.1); order = .97       # the first yellow leaves of September; they fall first
        for sd in (-1, 1):                                              # two halves folded at the rib, one catching more light
            P = [(at[0] + dx[0] * u * L * tilt, at[1] + dx[1] * u * L * tilt, z) for u, _ in q['shape']] + [(at[0] + dx[0] * u * L * tilt + nx[0] * sd * v * L * (1 - sd * roll * .35), at[1] + dx[1] * u * L * tilt + nx[1] * sd * v * L * (1 - sd * roll * .35), z) for u, v in reversed(q['shape'])]
            t.poly(P if sd < 0 else P[::-1], np.clip(col * (1.10 if sd * (nx[1] - .3 * nx[0]) > 0 else .90), 0, 1), order, deep)
        r = size * .012; e = at + dx * L * tilt * .9; t.poly([(*(at - nx * r), z + .001), (*(e - nx * r * .4), z + .001), (*(e + nx * r * .4), z + .001), (*(at + nx * r), z + .001)], np.clip(col * 1.25, 0, 1), order, deep)
    return t
# ---- bark: (512, 128) texels, repeats sideways
def bark(kind):
    h, w = 512, 128; N = tex.noise; big = N(h, w, 3, 90, (.5, 1), 2)
    def rough(a, b, size, long, seed=1): n = N(h, w, seed, size, (1 / long, 1), .9); m = N(h, w, seed + 1, 5, (.4, 1), 1.2); return tex.lerp(a, b, np.clip((n - .5) * 1.5 + .5 + (m - .5) * .4, 0, 1)) * (.85 + .3 * big)[..., None]
    if kind == 'birch':
        c = tex.lerp((.66, .64, .59), (.86, .845, .80), N(h, w, 4, 40, (1, 1))); d = tex.step(.60, .70, N(h, w, 5, 14, (1, .16), 1.3)); d = np.maximum(d, tex.step(.66, .74, N(h, w, 6, 60, (.8, .7), 1.2))); return tex.lerp(c, tex.full(h, w, (.17, .155, .14)), d * .85)
    if kind == 'pine':                                                  # grey plates below, orange above: the foot of the picture is the foot of the tree
        e, who = tex.scatter(h, w, 5, 17, 2.1); t = tex.rnd(who.max() + 1, 9)[who]; lo = rough((.33, .27, .22), (.52, .435, .365), 9, 1.6) * (.86 + .24 * t)[..., None] * (.52 + .48 * tex.step(.2, 4.5, e))[..., None]      # plates as long as a hand, dark cracks between them
        e, who = tex.scatter(h, w, 6, 11, .8); t = tex.rnd(who.max() + 1, 10)[who]; hi = rough((.47, .325, .225), (.64, .465, .335), 16, .8, 7) * (.86 + .22 * t)[..., None] * (.80 + .20 * tex.step(.1, 1.6, e))[..., None]                       # thin scales that peel
        y = np.linspace(0, 1, h)[:, None] + (big - .5) * .10 + (tex.noise(h, w, 8, 20, (.3, 1), 1) - .5) * .06; return lo + (hi - lo) * tex.step(.40, .60, y)[..., None]
    if kind == 'beech': return rough((.42, .41, .375), (.56, .55, .505), 70, .6)
    if kind in ('spruce', 'fir'): return rough((.27, .225, .19), (.44, .385, .335), 14, 1.2)
    if kind == 'larch': return rough((.27, .21, .175), (.47, .375, .31), 20, 2.2)
    if kind in ('poplar', 'willow', 'olive'): return rough((.25, .235, .205), (.51, .485, .425), 20, 3.5)
    return rough((.215, .195, .165), (.45, .415, .355), 17, 4.0)        # oak and the like: long furrows
# ---- needles
def needles(kind, seed, card):
    rng = random.Random(seed); t = Twig(); m = 1 / card
    def needle(a, g, L, w, z, col, order, shade): d = np.array([math.cos(g), math.sin(g)]); n = np.array([-d[1], d[0]]) * w / 2; e = a + d * L; t.poly([(*(a - n), z), (*(e - n * .3), z), (*(e + n * .3), z), (*(a + n), z)], np.clip(col, 0, 1), order, shade)
    if kind == 'pine':                                                  # tufts of long needles at the ends of rising shoots
        S = twigs(rng, up=1, n=10, spread=1.25); lo, hi = np.array((.195, .235, .12)), np.array((.42, .455, .235))
        for p, a, b in S:
            for i in range(len(p) - 1): t.stick(p[i], p[i + 1], a, a * .8, (.40, .285, .19), 0)
        tips = [(p[-1][:2], p[-1] - p[-2]) for p, *_ in S] + [(p[i][:2], p[i] - p[i - 1]) for p, *_ in S for i in range(3, len(p) - 1, 1)]; rng.shuffle(tips)
        for q, (at, d) in enumerate(tips):
            g = math.atan2(d[1], d[0]); k = q / len(tips); at = np.clip(at, .10, .90)
            for i in range(46): f = rng.random(); needle(at - np.array([math.cos(g), math.sin(g)]) * .10 * m * f, g + rng.gauss(0, .72), .105 * m * rng.uniform(.7, 1.1), .0085 * m, .02 + .4 * k + .001 * i, (lo + (hi - lo) * rng.random() ** .8) * (.74 + .36 * k), 0, .75 + .25 * k)
    elif kind in ('spruce', 'fir', 'larch'):                            # a flat bough: side shoots in pairs, each a brush of short needles
        lo, hi = {'spruce': ((.165, .215, .115), (.38, .435, .215)), 'fir': ((.13, .19, .125), (.325, .39, .23)), 'larch': ((.235, .30, .125), (.47, .52, .235))}[kind]; lo, hi = np.array(lo), np.array(hi); S = []
        main = [np.array([.5 + .012 * math.sin(i), .02 + i * .094]) for i in range(11)]; S.append((main, .013, .004)); n = 15
        for i in range(n):
            for sd in (-1, 1):
                y = .06 + .84 * i / n; L = (.47 * min(1, 1.25 * (1 - i / n) + .10)) * rng.uniform(.78, 1.08); g = math.pi / 2 - sd * rng.uniform(.85, 1.10); p = [np.array([.5, y])]
                for _ in range(4): g += sd * .06 * rng.uniform(.3, 1.6); p.append(p[-1] + np.array([math.cos(g), math.sin(g)]) * L / 4)
                S.append((p, .006, .002))
                for q in (1, 2, 3): e = g + rng.choice((-1, 1)) * .75; S.append(([p[q], p[q] + np.array([math.cos(e), math.sin(e)]) * L * .30], .004, .002))
        for j, (p, a, b) in enumerate(S):
            for i in range(len(p) - 1):
                A, B = p[i], p[i + 1]; t.stick((*A, 0), (*B, 0), a, a * .85, (.33, .255, .18)); d = B - A; g = math.atan2(d[1], d[0]); l = np.linalg.norm(d); c = max(2, round(l * card / (.0062 if kind != 'larch' else .011))); k = j / len(S)
                for s in range(c):
                    f = (s + rng.random()) / c
                    for sd in (-1, 1): order = 0 if kind != 'larch' else .15 + .8 * rng.random(); bright = rng.random() ** 1.2 * (.65 + .35 * i / len(p)); needle(A + d * f, g + sd * rng.uniform(.35, 1.0), (.027 if kind != 'larch' else .036) * m * rng.uniform(.8, 1.2), .0062 * m, .03 + .3 * k + .0002 * s, (lo + (hi - lo) * bright) * (.88 + .2 * k), order, .78 + .22 * k)
    elif kind == 'cypress':
        lo, hi = np.array((.13, .185, .11)), np.array((.29, .35, .19)); S = twigs(rng, up=1, n=9)
        for p, a, b in S:
            for i in range(len(p) - 1): t.stick(p[i], p[i + 1], a, a, (.32, .26, .20))
            for i in range(1, len(p)):
                for k in range(26): f = rng.random(); at = (p[i - 1] * (1 - f) + p[i] * f)[:2]; d = p[i] - p[i - 1]; needle(at, math.atan2(d[1], d[0]) + rng.gauss(0, .5), .07 * m * rng.uniform(.6, 1.2), .014 * m, .02 + rng.random() * .3, lo + (hi - lo) * rng.random(), 0, .6 + .4 * rng.random())
    else:                                                               # reeds: stalks, long leaves, brown plumes
        for i in range(70):
            x = rng.uniform(.06, .94); g = math.pi / 2 + rng.gauss(0, .10); L = rng.uniform(.55, .92); z = i * .004; a = np.array([x, .01]); d = np.array([math.cos(g), math.sin(g)]); c = np.array((.47, .49, .25)) * rng.uniform(.75, 1.2); needle(a, g, L, .008, z, c, .1 + .5 * rng.random(), .8 + .2 * i / 70)
            for q in range(5): needle(a + d * L * rng.uniform(.25, .8), g + rng.choice((-1, 1)) * rng.uniform(.25, .7), rng.uniform(.16, .30), .014, z + .001, c * rng.uniform(.8, 1.2), .1 + .5 * rng.random(), .8 + .2 * i / 70)
            if rng.random() < .55: [needle(a + d * L * rng.uniform(.9, 1), g + rng.gauss(0, .25), .085, .012, z + .002, np.array((.50, .40, .31)) * rng.uniform(.8, 1.2), 0, 1) for _ in range(6)]
    return t
def floor(what, seed):
    """Fern, bramble and long grass, as seen from the side, rooted at the bottom of the picture (a unit square; grass: 144 x 224 texels)."""
    rng = random.Random(seed); t = Twig(); P2 = lambda a, L: a + np.array([math.cos(L[0]), math.sin(L[0])]) * L[1]
    if what == 'fern':
        for i in range(9):                                              # fronds arching out from one root
            g = math.pi / 2 + (i - 4) * .27 + rng.gauss(0, .06); p = np.array([.5 + (i - 4) * .012, .02]); bend = -(i - 4) * .035 + rng.gauss(0, .01); L = rng.uniform(.80, .95) * (1 - .035 * abs(i - 4)); n = 22; z = .02 + .05 * ((i * 5) % 9); c0 = np.array((.30, .37, .12)) * rng.uniform(.75, 1.2); c0 = c0 if rng.random() > .2 else np.array((.46, .40, .16))
            for k in range(n):
                q = p + np.array([math.cos(g), math.sin(g)]) * L / n; g -= bend; w = .16 * math.sin(math.pi * min(1, (k + 2) / n) ** .8) * (1 - k / n * .3); t.stick((*p, z), (*q, z), .004, .004, c0 * .7)
                for sd in (-1, 1): a = g + sd * 1.15; e = p + np.array([math.cos(a), math.sin(a)]) * w; d = np.array([math.cos(g), math.sin(g)]) * .017; t.poly([(*(p - d), z), (*(e), z), (*(p + d), z)][::sd], np.clip(c0 * rng.uniform(.8, 1.2) * (1.08 if sd > 0 else .92), 0, 1), .3 + .5 * rng.random(), .8)
                p = q
    elif what == 'bramble':
        for i in range(11):
            g = math.pi / 2 + rng.uniform(-1.0, 1.0); p = np.array([rng.uniform(.3, .7), .02]); bend = (g - math.pi / 2) * -.12; z = .02 + .03 * i
            for k in range(9):
                q = p + np.array([math.cos(g), math.sin(g)]) * .085; g -= bend; q = np.clip(q, .05, .92); t.stick((*p, z), (*q, z), .006, .005, (.36, .22, .18))
                for _ in range(11 - k // 2): a = rng.uniform(0, 6.28); L = rng.uniform(.055, .09); d = np.array([math.cos(a), math.sin(a)]); m = np.array([-d[1], d[0]]) * L * .42; o = p + (q - p) * rng.random(); o = np.clip(o, .08, .90); c = np.array((.13, .195, .085)) + (np.array((.32, .375, .15)) - np.array((.13, .195, .085))) * rng.random() ** 1.3; t.poly([(*o, z + .01), (*(o + d * L * .5 - m), z + .01), (*(o + d * L), z + .01), (*(o + d * L * .5 + m), z + .01)], c, .2 + .7 * rng.random(), .8)
                p = q
    else:
        for i in range(150):
            g = math.pi / 2 + rng.gauss(0, .16); p = np.array([rng.uniform(.10, .90), .0]); L = rng.uniform(.55, 1.42); n = 5; bend = rng.gauss(0, .10); z = .002 * i; c = np.array((.46, .43, .20)) * rng.uniform(.7, 1.25) if rng.random() < .55 else np.array((.36, .40, .15)) * rng.uniform(.7, 1.2); w = .007
            for k in range(n): q = p + np.array([math.cos(g), math.sin(g)]) * L / n; q[0] = min(.97, max(.03, q[0])); g += bend; t.poly([(p[0] - w, p[1], z), (p[0] + w, p[1], z), (q[0] + w * .75, q[1], z), (q[0] - w * .75, q[1], z)], np.clip(c * (.7 + .4 * k / n), 0, 1), .15, .7 + .3 * k / n); p, w = q, w * .78
            if rng.random() < .35: [t.poly([(p[0] - .006, p[1], z + .001), (p[0] + rng.uniform(-.01, .02), p[1] + .05, z + .001), (p[0] + .006, p[1], z + .001)], np.array((.55, .47, .30)) * rng.uniform(.8, 1.1), 0, 1) for _ in range(3)]
    return t
def bough(kind, seed, card, mats):
    """A branch 1.75 times as large, made of cards that wear the twigs already painted. In the plane z = 0 of a unit square."""
    rng = random.Random(seed); m = tree.Card(); conif = kind in ('spruce', 'fir', 'larch'); z = 1 / 1.75
    A = [np.array([.5, .03]) + np.array([.02 * math.sin(i * 1.3 + seed), .09 * i]) for i in range(9)]
    m.tube([(*q, -.05) for q in A], [.016 - .0015 * i for i in range(9)], 4, kind, (.8,) * 3)
    spots = [(.5, .47, 0, .88)] + [(.5 + sd * .05, .02 + .115 * i, -sd * (1.12 - .13 * i), .86 - .02 * i) for i in range(5) for sd in (-1, 1)] + [(.5 + rng.uniform(-.14, .14), rng.uniform(.05, .40), rng.uniform(-.5, .5), .78) for _ in range(6)]
    if not conif and kind not in ('reed', 'cypress'):                   # a clump as seen from outside the crown: twigs pointing every way, lighter in the middle, ragged at the rim
        spots = [(.5 + .10 * math.cos(b), .5 + .10 * math.sin(b), b - math.pi / 2, rng.uniform(.62, .80)) for b in (6.283 * (i + rng.uniform(-.3, .3)) / 11 for i in range(11))] + [(.5 + .27 * math.cos(b), .5 + .27 * math.sin(b), b - math.pi / 2 + rng.uniform(-.9, .9) + math.pi * (i % 2), rng.uniform(.42, .56)) for i, b in enumerate(rng.uniform(0, 6.283) for _ in range(12))]; m.tri.clear()
    if kind == 'reed': spots = [(.27, .02, .03, .9), (.73, .02, -.03, .9), (.5, .02, 0, 1.1), (.4, .02, 0, 1.3), (.6, .02, 0, 1.2)]
    order = list(range(len(spots)))
    if conif or kind in ('reed', 'cypress'): rng.shuffle(order)
    for q, i in enumerate(order):
        x, y, a, k = spots[i]; k *= z * rng.uniform(.92, 1.08); d = np.array([-math.sin(a), math.cos(a)]); w = np.array([d[1], -d[0]]); o = np.array([x, y]); h = .02 + .02 * q; t = .90 + .10 * q / len(order)
        P = [o - w * k / 2, o + w * k / 2, o + w * k / 2 + d * k, o - w * k / 2 + d * k]; m.quad([(*map(float, p), h + .001 * j) for j, p in enumerate(P)], [(0, 0, 1)] * 4, kind, 'spray%d' % (rng.random() < .5), [(t,) * 3] * 4, [0] * 4)
    return m

def main(only=None):
    import trees
    scene(); os.makedirs(OUT, exist_ok=True); fb, fs = OUT + '/trees_base.png', OUT + '/trees_surface.png'
    def load(p):
        i = bpy.data.images.load(p); i.colorspace_settings.name = 'Non-Color'; i.alpha_mode = 'CHANNEL_PACKED'; a = np.array(i.pixels[:], np.float32).reshape(TH, TW, 4); bpy.data.images.remove(i); return a
    B, S = np.zeros((TH, TW, 4), np.float32), np.zeros((TH, TW, 4), np.float32); S[..., 0], S[..., 2] = .85, 1
    if only and os.path.exists(fb): B, S = load(fb), load(fs)
    def save(): tex.png(fb, (np.clip(B, 0, 1) * 255 + .5).astype(np.uint8)); tex.png(fs, (np.clip(S, 0, 1) * 255 + .5).astype(np.uint8))
    def solid(N, L): v = N.new('ShaderNodeValue'); v.outputs[0].default_value = 1; return attr(N, 'c').outputs[0], v.outputs[0]
    def solido(N, L): v = N.new('ShaderNodeValue'); v.outputs[0].default_value = 1; return attr(N, 'o').outputs[0], v.outputs[0]
    def bare(N, L): a = attr(N, 'o'); q = N.new('ShaderNodeSeparateColor'); L.new(a.outputs[0], q.inputs[0]); g = N.new('ShaderNodeMath'); g.operation = 'LESS_THAN'; g.inputs[1].default_value = .05; L.new(q.outputs[1], g.inputs[0]); return attr(N, 'c').outputs[0], g.outputs[0]
    twigm = [glow('twig base', solid), glow('twig order', solido), glow('twig bare', bare)]
    def image(N, L, path): t = N.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(path, check_existing=True); t.image.colorspace_settings.name = 'Non-Color'; t.image.alpha_mode = 'CHANNEL_PACKED'; u = N.new('ShaderNodeUVMap'); u.uv_map = 'uv'; L.new(u.outputs[0], t.inputs[0]); return t
    def cb(N, L): t = image(N, L, fb); return mul(N, L, t.outputs[0], attr(N, 'col').outputs[0]), t.outputs[1]
    def co(N, L): t = image(N, L, fs); return mul(N, L, t.outputs[0], attr(N, 'col').outputs[0]), image(N, L, fb).outputs[1]
    def cw(N, L): t = image(N, L, fs); return t.outputs[0], t.outputs[1]
    kinds = [k for k in KINDS if (not only or k in only) and trees.of(k)]
    if not kinds: raise SystemExit(f'no kind of tree is called {only}')          # rather than an empty page
    def shot(kind, part, objs, mats, cx, cy, wide):
        _, _, w, h = cellof(kind, part); wide = wide * w / (w - 2 * INSET); b, o, n = photo(objs, mats, w * 2, h * 2, cx, cy, wide); half = lambda a: (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2]) / 4
        def flat(a): a = a.copy(); a[..., :3] *= a[..., 3:]; a = half(a); a[..., :3] /= np.maximum(a[..., 3:], 1e-4); return a
        b, o, n = flat(b), flat(o), half(n); srf = np.stack([np.full(b.shape[:2], .85, np.float32), o[..., 1], o[..., 2], n[..., 3]], -1); page(kind, part, b, srf, B, S)
    for k in kinds:
        q = LEAF.get(k); names = trees.of(k); c0 = trees.TREES[names[0]]() if names else None; card = getattr(c0, 'card', 1.6)
        for i in (0, 1):
            t = leafy(k, 50 + i, card) if q else needles(k, 60 + i, card); o = t.object(); shot(k, f'spray{i}', [o], twigm, .5, .5, 1.0); bpy.data.objects.remove(o)
        t = Twig(); r = random.Random(80); tw = q['twig'] if q else (.36, .28, .21)                           # a bare, broken bough
        for p, a, b in twigs(r, 0, 0, 7, 1.1):
            for i in range(len(p) - 1): t.stick(p[i], p[i + 1], a * 1.3, a * 1.1, tw, .001 * i)
        o = t.object(); shot(k, 'dead', [o], twigm, .5, .55, .86); bpy.data.objects.remove(o)
        c = bark(k); x, y, w, h = cellof(k, 'bark'); x, y, w2, h2 = cellof(k, 'split'); q = tex.lerp((.60, .47, .33), (.80, .68, .50), tex.noise(h2, w2, 8, 6, (.06, 1), 1.0))
        page(k, 'split', np.concatenate([q, np.ones((h2, w2, 1))], -1), np.stack([np.full((h2, w2), .9), np.zeros((h2, w2)), np.ones((h2, w2)), np.ones((h2, w2))], -1), B, S)
        page(k, 'bark', np.concatenate([np.clip(c, 0, 1), np.ones((h, w, 1))], -1), np.stack([np.full((h, w), .92), np.zeros((h, w)), np.ones((h, w)), np.ones((h, w))], -1), B, S); print(k, 'twigs', flush=True)
    save(); cards = [glow('card base', cb), glow('card order', co), glow('card bare', cw)]; col = bpy.context.scene.collection
    for k in kinds:
        for i in (0, 1): o = bough(k, 70 + i, 1, None).object('bough', col, 'trees'); shot(k, f'bough{i}', [o], cards, .5, .5, 1.0); bpy.data.objects.remove(o)
        for part, what in (('top', 'fern'), ('top1', 'bramble'), ('dead', 'grass')) if k == 'reed' else (): o = floor(what, 90).object(); shot(k, part, [o], twigm, .5, .5 if part != 'dead' else .5 * 224 / 144, 1.0); bpy.data.objects.remove(o)
        for i, n in enumerate(trees.of(k)[:2]):
            c = trees.TREES[n]()
            if not isinstance(c, tree.Crown): continue
            m = tree.Card(); c.wood(m, c.limb, 6, .1); c.cards(m, c.count[0], c.card, ('spray0', 'spray1')); o = m.object('top', col, 'trees'); shot(k, c.top, [o], cards, 0, 0, 2 * c.reach()); bpy.data.objects.remove(o); print(n, 'from above', flush=True)
    save(); print('page of trees painted')
if __name__ == '__main__': a = [q for q in sys.argv[sys.argv.index("--") + 1:] if q and q[0] != '-']; main(a[0].split(',') if a else None); start(); export_atlas('trees', True)

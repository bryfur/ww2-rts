# The trees of the south of Asia: palms, bamboo, banana, the tall trees of the rain forest, teak, the mango by the village. Made as trees.py makes Europe's,
# on a page of their own:  tools/assets/blender tools/assets/build/tropics.py page     then without a word, for the models.
# They are green all the year: the pictures know no autumn. Heights and habits after what is generally known of these plants; every shape is grown by us.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit; HOME = kit.FOLDER; kit.FOLDER = HOME + '/tropics'          # tree.py and leaves.py paint "the trees' page": here it is this one
import tree
tree.KINDS = ['palm', 'bamboo', 'jungle', 'mango', 'teak', 'banana']; tree.TH = 2048
from tree import *

# ---- palms and bananas: a stem and a head of long leaves, each a strip that hangs
def head(m, kind, part, top, n, k, long, wide, first, last, arc, seed, fan=False, turn=0.0):
    """n leaves from the point `top`: the youngest stands at `first` degrees, the oldest hangs at `last`; each bends down by `arc` degrees over its length."""
    rng = random.Random(seed)
    for i in range(n):
        t = i / max(1, n - 1); a = turn + i * 2.39996 + rng.gauss(0, .15); el = math.radians(first + (last - first) * t ** .8 + rng.gauss(0, 5)); L = long * rng.uniform(.84, 1.08) * (.72 + .28 * min(1, 3 * t + .3)); w = wide * (1 if fan else rng.uniform(.9, 1.1))
        c, s = math.cos(a), math.sin(a); side = (-s, c, 0.0); p = tuple(top); row = []; tone = .98 - .30 * t + rng.uniform(-.05, .05); warm = 1 + .16 * max(0, t - .75) / .25
        for j in range(k + 1):
            f = j / k; N = unit((-c * math.sin(el) + c * .25, -s * math.sin(el) + s * .25, math.cos(el) + .35)); q = tone * (.74 + .26 * min(1, 2.2 * f)); col = (min(1, q * warm), min(1, q), min(1, q * .96), .12 + .75 * f)
            row.append([(add(p, side, sg * w / 2), unit(add(N, side, sg * .35)), tuv(kind, part, .5 + sg * .5, f), col) for sg in (-1, 1)])
            p = add(p, (c * math.cos(el), s * math.cos(el), math.sin(el)), L / k); el -= math.radians(arc) / k
        for b, d in zip(row, row[1:]): m.fan([b[0], b[1], d[1], d[0]])
def palm(seed, h, r0, lean=0.0, n=24, long=5.2, wide=2.1, part='spray0', first=78, last=-38, arc=62, kind='palm', fan=False, turn=0.0):
    out = []; c, s = math.cos(turn), math.sin(turn); at = lambda t: (c * lean * t ** 1.8, s * lean * t ** 1.8, h * t - (.3 if t == 0 else 0))
    for l, (rings, sides, q, k, more) in enumerate(((6, 7, n, 5, 1), (4, 4, round(n * .7), 3, 1.15), (2, 3, round(n * .45), 2, 1.45), (1, 3, max(5, n // 3), 1, 1.8))):
        m = Card(); T = [i / rings for i in range(rings + 1)]; m.tube([at(t) for t in T], [r0 * (1.35 if t == 0 else 1.0 - .28 * t) for t in T], sides, kind, (.9,) * 3, [.10 * t * t for t in T], 2.4)
        head(m, kind, part, at(1), q, 1 if fan else k, long, wide * more, first, last - (8 if l > 1 else 0), 0 if fan else arc, seed, fan, turn); out.append(m)
    return out
def banana(seed, h): return palm(seed, h * .55, .13, .1, 9, h * .60, h * .165, 'spray0' if seed % 2 else 'spray1', 82, 12, 78, 'banana', turn=seed * 1.3)

class Clump(Crown):
    """Bamboo: many stems from one foot, bending outwards under their leaves."""
    def __init__(s, seed, h, wide, stems, **k):
        s.stems = stems; super().__init__(seed, 'bamboo', h, h * .25, wide, .05, 0, **{**dict(card=1.35, limb=.012, droop=.55, sway=1.5, skirt=.10, dark=.50), **k})
        s.ends = [i for i in range(1, len(s.P)) if s.P[i][2] > h * .30]; s.leafy = s.P[s.ends]
    def skeleton(s, lum, trunk, lean, N, up, step, r0, shape):
        rng, P, par, r = s.rng, [np.array([0, 0, -.4])], [-1], [r0]
        for i in range(s.stems):
            a = i * 2.39996 + rng.gauss(0, .3); foot = rng.uniform(.1, .10 * s.wide); far = s.wide * .5 * rng.uniform(.25, 1.0); H = s.h * rng.uniform(.78, 1.0) * (1.06 - .22 * far / s.wide); j = 0; n = round(H / .9)
            for t in range(1, n + 1):
                f = t / n; d = foot + far * f ** 2.3; P.append(np.array([math.cos(a) * d, math.sin(a) * d, H * (f - .10 * f ** 5) / .9])); par.append(j); r.append(max(.012, r0 * rng.uniform(.8, 1.1) * (1 - .78 * f))); j = len(P) - 1
        s.P, s.par, s.r, s.kids = np.array(P), np.array(par), np.array(r), None; s.L = [(0, 0, s.h * .62, s.wide * .42, s.h * .40)] + [(math.cos(a) * s.wide * .26, math.sin(a) * s.wide * .26, s.h * .74, s.wide * .24, s.h * .22) for a in (0.4, 2.5, 4.6)]

    def wood(s, m, least, n, tol):                                      # fewer stems from afar, thicker each
        runs = limbs(s.P, s.par, s.r, .012); share = {6: 1, 4: 2, 3: 4}[n]
        for run in runs[::share]:
            q = thin(run, s.P, {6: .10, 4: .30, 3: 1.2}[n]); R = [max(.02, float(s.r[i])) * share ** .5 for i in q]
            m.tube([tuple(map(float, s.P[i])) for i in q], R, 3, s.kind, (.92,) * 3, [max(0, .30 * s.sway * (s.P[i][2] / s.h - .25)) for i in q])

J = dict(limb=.07, up=.2, face=.3)
TREES = {
 'Coconut_1': lambda: palm(401, 13.0, .17, 2.6), 'Coconut_2': lambda: palm(402, 10.0, .16, -1.4, 21, 4.8), 'Coconut_3': lambda: palm(403, 15.0, .17, 1.2, 25, 5.4, turn=1.0),
 'Palmyra_1': lambda: palm(411, 13.0, .25, .3, 26, 2.5, 2.2, 'spray1', 82, -48, fan=True), 'Palmyra_2': lambda: palm(412, 9.5, .24, .2, 24, 2.4, 2.1, 'spray1', 82, -44, fan=True),
 'Areca_1': lambda: join((palm(421, 12.0, .075, .5, 9, 2.4, 1.0, first=74, last=-10, arc=70), 0, 0, 0, 1), (palm(422, 9.6, .07, -.4, 9, 2.3, 1.0, first=74, last=-10, arc=70), 1.5, .8, 2, 1), (palm(423, 10.8, .07, .3, 8, 2.3, 1.0, first=74, last=-10, arc=70), -.8, 1.7, 4, 1)),
 'Banana_1': lambda: join((banana(431, 4.6), 0, 0, 0, 1), (banana(432, 3.4), 1.1, .5, 2, 1), (banana(433, 2.6), -.4, 1.0, 4, 1)),
 'Banana_2': lambda: join((banana(434, 4.0), 0, 0, 1, 1), (banana(435, 3.8), -1.2, .3, 3, 1), (banana(436, 2.4), .5, -1.0, 5, 1), (banana(437, 3.0), 1.3, .7, 2, 1)),
 'Bamboo_1': lambda: Clump(441, 12.0, 8.0, 24, count=(540, 160, 34)), 'Bamboo_2': lambda: Clump(442, 9.5, 6.4, 18, count=(420, 130, 30), top='top1'), 'Bamboo_3': lambda: Clump(443, 13.0, 6.6, 20, count=(500, 150, 32)),
 'Jungle_wood_1': lambda: Crown(451, 'jungle', 27.0, 17.0, 14.5, .46, 18.0, lum=umbrella(27.0, 18.5, 14.5, 10, .34), N=640, card=2.4, count=(600, 180, 46), **{**J, 'limb': .11}),        # the giant that stands out of the roof
 'Jungle_wood_2': lambda: Crown(452, 'jungle', 21.0, 9.0, 9.6, .27, 10.5, n=8, egg=.5, N=640, card=2.0, count=(560, 170, 42), top='top1', wild=.9, **J),
 'Jungle_wood_3': lambda: Crown(453, 'jungle', 23.0, 11.0, 11.0, .33, 11.0, lum=forked(23.0, 12.0, 11.5), N=700, card=2.1, count=(600, 180, 44), **J),
 'Jungle_wood_4': lambda: Crown(454, 'jungle', 17.0, 5.0, 8.4, .20, 6.5, n=9, flat=1.2, egg=.46, N=600, card=1.9, count=(520, 160, 40), wild=1.1, **J),
 'Teak_wood_1': lambda: Crown(461, 'teak', 18.0, 8.0, 8.4, .25, 9.5, n=7, flat=1.1, egg=.48, N=560, card=1.9, count=(480, 150, 40), wild=.8, limb=.06, up=.35), 'Teak_wood_2': lambda: Crown(462, 'teak', 15.0, 6.0, 7.2, .20, 7.4, n=6, flat=1.2, egg=.48, N=480, card=1.8, count=(420, 130, 36), wild=1.0, limb=.06, up=.35, top='top1'),
 'Mango_1': lambda: Crown(471, 'mango', 12.5, 2.2, 13.0, .38, 2.2, n=11, flat=1.0, egg=.46, N=900, card=1.6, count=(820, 230, 48), wild=.3, limb=.09), 'Mango_2': lambda: Crown(472, 'mango', 10.5, 1.9, 10.4, .32, 2.0, n=9, flat=1.05, egg=.44, N=760, card=1.5, count=(740, 210, 46), wild=.6, limb=.065, top='top1'),
}
def kind(name): return {'Coconut': 'palm', 'Palmyra': 'palm', 'Areca': 'palm'}.get(name.split('_')[0], name.split('_')[0].lower())
def of(k): return [n for n in TREES if kind(n) == k]
def make(f): c = f(); return c.levels() if isinstance(c, Crown) else c

def paint():
    sys.modules['trees'] = sys.modules[__name__]; import leaves, tex
    leaves.LEAF = {
        'bamboo': dict(gold=.05, shape=leaves.oval(1, .085, .7), size=.17, n=430, col=((.262, .328, .115), (.50, .555, .235)), twig=(.50, .50, .26), hang=1),
        'jungle': dict(gold=.008, shape=leaves.oval(.9, .30, .7), size=.19, n=330, col=((.135, .205, .07), (.315, .395, .135)), twig=(.33, .29, .24)),
        'mango': dict(gold=.012, shape=leaves.oval(1, .16, .7), size=.18, n=430, col=((.145, .205, .075), (.325, .395, .145)), twig=(.31, .27, .22)),
        'teak': dict(gold=.05, shape=leaves.oval(.7, .40, .6), size=.30, n=170, col=((.245, .305, .115), (.45, .505, .205)), twig=(.42, .37, .29))}
    def frond(what, seed, card):
        rng = random.Random(seed); t = leaves.Twig(); lo, hi = np.array((.20, .265, .085)), np.array((.45, .505, .19))
        def blade(a, b, w, z, col, shade): d = np.array(b) - np.array(a); n = np.array([-d[1], d[0]]); n = n / (np.linalg.norm(n) + 1e-9) * w / 2; mid = np.array(a) + d * .45; t.poly([(*a, z), (*(mid - n), z), (*b, z), (*(mid + n), z)], np.clip(col, 0, 1), 0, shade)
        if what == 'banana':                                            # a paddle torn by the wind into strips
            for i in range(46):
                y = .06 + .90 * i / 46; w = .47 * math.sin(math.pi * min(1, (y - .02) / .98) ** .75) ** .6
                for sg in (-1, 1):
                    if rng.random() < .06: continue
                    dy = .035 + rng.uniform(-.006, .012); c = (lo + (hi - lo) * rng.uniform(.45, .85)) * (1.06 if sg > 0 else .94); e = w * rng.uniform(.86, 1.0)
                    t.poly([(.5, y, .02), (.5 + sg * e, y + dy, .02), (.5 + sg * e * .99, y + dy + .021, .02), (.5, y + .0215, .02)][::sg], np.clip(c, 0, 1), 0, .9)
            t.stick((.5, 0, .03), (.5, .97, .03), .022, .006, (.56, .58, .30)); return t
        if seed % 2 == 0:                                               # a feather: leaflets on both sides of a rib, shorter to both ends
            for i in range(86):
                y = .10 + .87 * i / 86; w = .48 * min(1, .35 + 2.4 * (y - .08)) * (1 - max(0, y - .55) / .45 * .62)
                for sg in (-1, 1): e = w * rng.uniform(.88, 1.03); b = (.5 + sg * e, min(.985, y + e * rng.uniform(.10, .24) - .03)); blade((.5, y), b, .0165, .02 + .0004 * i, (lo + (hi - lo) * rng.uniform(.25, .95)) * (1.07 if sg > 0 else .93), .82 + .18 * rng.random())
            t.stick((.5, .0, .06), (.5, .98, .06), .016, .004, (.50, .46, .24)); return t
        for i in range(44):                                             # a fan
            g = math.pi / 2 + (i - 21.5) / 21.5 * 2.35; L = .47 * rng.uniform(.93, 1.02); a = np.array([.5, .47]); b = np.clip(a + np.array([math.cos(g), math.sin(g)]) * L, .02, .98); blade(a, b, .062, .02 + .001 * (i % 2), (lo + (hi - lo) * rng.uniform(.3, .8)) * (1.06 if i % 2 else .9), .92)
        t.stick((.5, 0, .01), (.5, .47, .01), .012, .010, (.52, .48, .26)); return t
    was, bark = leaves.page, leaves.bark; leaves.needles = frond
    def page(k, part, base, surf, B, S):                                 # evergreen: nothing falls, and winter's picture is summer's
        was(k, part, base, surf, B, S); x, y, w, h = cellof(k, part); S[y:y + h, x:x + w, 1] = 0; S[y:y + h, x:x + w, 3] = B[y:y + h, x:x + w, 3]
    def skin(k):
        h, w = 512, 128; N = tex.noise; y = np.linspace(0, 1, h)[:, None] * np.ones((1, w)); big = N(h, w, 3, 90, (.5, 1), 2); fine = N(h, w, 4, 7, (.5, 1), 1.0)
        ring = lambda n, sharp: np.abs(((y * n + (N(h, w, 8, 40, (1, .3), 1) - .5) * .35) % 1) - .5) * 2 > sharp
        if k == 'palm': c = tex.lerp((.36, .33, .29), (.58, .545, .48), np.clip(fine * .7 + big * .3, 0, 1)); return c * np.where(ring(30, .82), .62, 1.0)[..., None]
        if k == 'bamboo': c = tex.lerp((.42, .47, .20), (.62, .63, .32), np.clip(fine * .4 + big * .6, 0, 1)); return c * np.where(ring(9, .94), .66, 1.0)[..., None]
        if k == 'banana': return tex.lerp((.33, .34, .16), (.55, .53, .27), np.clip(fine * .6 + big * .4, 0, 1))
        if k == 'jungle': return tex.lerp((.40, .375, .33), (.60, .575, .52), np.clip(fine * .45 + big * .55, 0, 1))
        return bark(k)
    leaves.page, leaves.bark = page, skin; leaves.TH, leaves.KINDS, leaves.OUT = tree.TH, tree.KINDS, kit.FOLDER; leaves.main()

if __name__ == '__main__':
    if 'page' in sys.argv:
        paint(); start(); sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); import importlib
        importlib.import_module('common.finish').finish_sheet('tropics', 'build', kit.FOLDER + '/trees_base.png', kit.FOLDER + '/trees_surface.png', True)
    else: start(); export('tropics', [model(n, make(f), 'tropics', 'trees') for n, f in TREES.items()], 'tree', 'tropics')

# Sheaves set up to dry on the stubble, haycocks and hay on racks. map places them (ThingKind Stook) in rows of 9 x 13 m, some 2,000 on a square kilometre, so the far levels are very cheap.
# x runs along the drill rows. Names: Stook_Rye_1 to 3, Stook_Wheat_1 and 2, Haycock_1 and 2, Hayrack_1; Stook_Down_1 (knocked over) and Stook_Crushed_1 (driven through) are for the physics agent, never planted.
# Sources: general knowledge of harvests in central Europe: rye stands as high as a man, 1.4 to 1.8 m, bound in sheaves with a band of straw at two fifths of its height; eight to twelve lean together in two rows
#   or in a ring, some with a sheaf spread over them as a cap; wheat is shorter, 1.1 to 1.3 m; hay on racks and stakes in the Carpathians. Guessed: all measures.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from yard import *
from sacred import lathe
def sheaf(m, l, foot, top, r, r_, tint=1.0):
    """From its cut end on the ground to the ears: narrow at the band, spreading above it into a broad head that nods outwards.
    Coarser levels are thinner: the sun draws the next coarser one, and what lies outside the finer would put it in its own shadow."""
    n = (6, 4, 4, 3)[l]; r *= .80 if l else 1; d = sub(top, foot); at = lambda t: add(foot, d, t); c = r_.uniform(.90, 1.08) * tint; q, ears = ('paint', (1.0 * c, .73 * c, .30 * c)), ('paint', (.95 * c, .66 * c, .23 * c))
    n -= l == 1 and r > .2 and tint < .99
    m.pole(foot, at(.36), r * 1.10, r * .74, n, *q, cap=False, both=abs(d[2]) < 1)
    if l: m.pole(at(.36), top, r * .74, r * 1.15, n, *ears, cap=True); return
    m.pole(at(.33), at(.38), r * .80, r * .80, n, 'thatch', (.86, .72, .50), cap=False); m.pole(at(.37), at(.76), r * .74, r * 1.22, n, *q, cap=False); m.pole(at(.76), at(.94), r * 1.22, r * 1.42, n, *ears, cap=False); m.pole(at(.94), at(1.03), r * 1.42, r * .5, n, *ears, cap=True)
def tent(m, L, W, H, tint=(.95, .67, .25), flat=.12):                     # the farthest levels: a ridge with four slopes, six triangles
    a, b = L / 2, W / 2; t = a * flat
    for q in ([(-a, -b, 0), (a, -b, 0), (t, 0, H), (-t, 0, H)], [(a, b, 0), (-a, b, 0), (-t, 0, H), (t, 0, H)], [(a, -b, 0), (a, b, 0), (t, 0, H)], [(-a, b, 0), (-a, -b, 0), (-t, 0, H)]): m.poly(q, 'paint', tint, plain=True)
    return m
def rye(l, v=0):                                                        # two rows leaning together; v 1 under a cap of two sheaves, v 2 a longer one
    m = Mesh(0); r = random.Random(50 + v); n = (4, 4, 5)[v]; H = (1.50, 1.42, 1.62)[v]; L = .38 * n + .35
    if l >= 2: return tent(m, L * .92, .86, H * .86, flat=.72)
    for i in range(n):
        for s in (-1, 1): x = (i - (n - 1) / 2) * .38 + r.uniform(-.05, .05); sheaf(m, l, (x * 1.06, s * (.44 + r.uniform(-.05, .05)), 0), (x + r.uniform(-.06, .06), s * .13, H * r.uniform(.94, 1.04)), .205, r, (1, 1, .985)[v])
    if v == 2: [sheaf(m, l, (s * (L / 2 + .12), 0, 0), (s * (L / 2 - .32), 0, H * .96), .20, r) for s in (-1, 1)]
    if v == 1: [sheaf(m, l, (s * .02, -.10 * s, H * 1.06), (s * .95, .06 * s, H * .74), .20, r, .96) for s in (-1, 1)]
    m.shadow(rays=16, strength=.28, reach=1.6); return m
def wheat(l, v=0):                                                      # round: a ring of sheaves; v 1 with a spread one for a hat
    m = Mesh(0); r = random.Random(60 + v); n = (8, 9)[v]; H = (1.18, 1.24)[v]
    if l >= 2: m.pole((0, 0, 0), (0, 0, H * .86), .60, .30, (5, 4)[l - 2], 'paint', (.95, .67, .25), plain=True); return m
    for i in range(n): a = 6.283 * i / n + r.uniform(-.1, .1); sheaf(m, l, (.52 * math.cos(a), .52 * math.sin(a), 0), (.20 * math.cos(a), .20 * math.sin(a), H * r.uniform(.93, 1.03)), .185, r)
    if v == 1: lathe(m, l, 0, 0, [(.52, H * .72), (.40, H * .92), (.12, H * 1.12), (0, H * 1.14)], 7, 'paint', (.95, .67, .25))
    m.shadow(rays=16, strength=.28, reach=1.6); return m
def cock(l, v=0):                                                       # hay, grey-green, rounded, a little askew
    m = Mesh(0); H, R = ((1.35, .95), (1.75, 1.15))[v]; c = ((.55, .54, .26), (.72, .62, .29))[v]
    if l >= 2: m.pole((0, 0, 0), (.05, 0, H * .9), R * .92, R * .28, (6, 4)[l - 2], 'thatch', c, plain=True); return m
    mound(m, l, [(R * .92, -.05), (R, H * .22), (R * .86, H * .52), (R * .52, H * .82), (R * .16, H), (.07, H * 1.07)], 12, 'paint', dim(c, .92), 5 + v, .04); m.shadow(rays=14, strength=.28, reach=1.6); return m
def rack(l):                                                            # hay hung over three rails between two trestles, 4 m long
    m = Mesh(0); c = (.56, .54, .26); H = 1.9; W = ('paint', (.36, .34, .30))
    if l >= 2: return tent(m, 3.4, 1.05, H * .9, (.50, .46, .20), .9)
    for x in (-1.9, 1.9): [m.beam((x, s * .75, -.1), (x, -s * .10, H + .15), .08, .08, *W, ends=False) for s in (-1, 1)]
    [m.beam((-2.15, s * y, z), (2.15, s * y, z), .07, .07, *W, ends=l == 0) for z, y in ((.55, .52), (1.2, .28)) for s in (-1, 1)]
    r = random.Random(8); n = (9, 5)[l]; X = [-1.75 + 3.5 * i / n for i in range(n + 1)]; w = [(r.uniform(-.07, .07), r.uniform(-.06, .08)) for _ in X]
    P = lambda i, s, t: (X[i], s * ((.18, .50, .78)[t] + w[i][0]), (H + w[i][1], 1.25 + w[i][0], .42 + 1.5 * abs(w[i][1]))[t])
    for i in range(n):
        for s in (-1, 1):
            for t in (0, 1): q = [P(i, s, t + 1), P(i + 1, s, t + 1), P(i + 1, s, t), P(i, s, t)]; m.poly(q if s < 0 else q[::-1], 'paint', dim(c, r.uniform(.88, 1.08)))
        m.poly([P(i, -1, 0), P(i + 1, -1, 0), P(i + 1, 1, 0), P(i, 1, 0)], 'paint', dim(c, 1.08))
    for i, g in ((0, -1), (n, 1)): q = [P(i, -1, 2), P(i, 1, 2), P(i, 1, 1), P(i, 1, 0), P(i, -1, 0), P(i, -1, 1)]; m.poly(q if g > 0 else q[::-1], 'paint', dim(c, .8))
    m.shadow(rays=14, strength=.28, reach=1.6); return m
def down(l):                                                            # knocked over: sheaves lying across one another
    m = Mesh(0); r = random.Random(70)
    if l >= 2: m.pole((0, 0, 0), (0, 0, .36), .95, .35, (5, 4)[l - 2], 'thatch', (.86, .77, .54), plain=True); return m
    for i in range(8): a = r.uniform(0, 6.28); x, y, z = r.uniform(-.75, .75), r.uniform(-.5, .5), .16 + .13 * (i % 3); q = .66; sheaf(m, l, (x - q * math.cos(a), y - q * math.sin(a), z), (x + q * math.cos(a), y + q * math.sin(a), z + r.uniform(-.04, .16)), .19, r)
    m.shadow(rays=14, strength=.28, reach=1.6); return m
def crushed(l):                                                         # driven through: straw pressed flat along x, with two tracks in it
    m = Mesh(0); r = random.Random(71); n = (13, 9, 6, 5)[l]; P = [(1.9 * math.cos(6.283 * i / n) * r.uniform(.75, 1.1), 1.1 * math.sin(6.283 * i / n) * r.uniform(.75, 1.1), .02) for i in range(n)]
    for i in range(n): m.poly([P[i], P[(i + 1) % n], (0, 0, .09)], 'thatch', dim((.80, .71, .49), r.uniform(.8, 1.1)), plain=l > 2)
    if l < 2:
        for i in range((9, 4)[l]): a = r.gauss(0, .5); x, y = r.uniform(-1.2, 1.2), r.uniform(-.8, .8); m.beam((x - .55 * math.cos(a), y - .55 * math.sin(a), .08), (x + .55 * math.cos(a), y + .55 * math.sin(a), .12), .26, .07, 'thatch', dim((.95, .84, .60), r.uniform(.8, 1.1)))
        for y in (-.62, .62): m.poly([(-1.7, y - .15, .13), (1.7, y - .15, .13), (1.7, y + .15, .13), (-1.7, y + .15, .13)], 'dirt', .62)
    return m
MODELS = {'Stook_Rye_1': rye, 'Stook_Rye_2': lambda l: rye(l, 1), 'Stook_Rye_3': lambda l: rye(l, 2), 'Stook_Wheat_1': wheat, 'Stook_Wheat_2': lambda l: wheat(l, 1), 'Haycock_1': cock, 'Haycock_2': lambda l: cock(l, 1), 'Hayrack_1': rack, 'Stook_Down_1': down, 'Stook_Crushed_1': crushed}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=1, kind='house') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('stooks', build().values(), 'house')

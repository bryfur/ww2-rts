# Whole bridges of great cities, each as it is: x along it, z = 0 its deck, the water some 8 m lower. src/render/bridges.cpp shows one of these in place of the bridge it builds itself, as long as the bridge is whole
# (rows `bridge` of data/map/landmarks.tsv whose model begins with Landmark_). Lengths are those of the crossing on the map, so that both ends meet the quays.
# Sources: number, kind and width of arches, year: English and French Wikipedia (articles of the bridges). Guessed: heights, piers, all details.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arch import *
GOLD, GREEN, GREYIRON = (.55, .40, .14), (.16, .21, .17), (.20, .22, .22)
def spans_(L, n, pier, mid=0.0):
    """Openings [(x0, x1) ...] between piers; mid: how much wider the middle one is than the outer ones (0: all alike)."""
    k = [1 + mid * (1 - abs(2 * i / (n - 1) - 1)) if n > 1 else 1 for i in range(n)]; w = (L - pier * (n - 1)) / sum(k); out = []; x = -L / 2
    for q in k: out.append((x, x + w * q)); x += w * q + pier
    return out
def bridge(l, L, W, n, kind='stone', spring=-6.4, crown=-1.5, pier=3.4, mid=0.0, spans=None, nose=2.6, tint=1.0, iron=GREYIRON, rail=None, lamps=8, cap='baluster', road='setts', base=-13.0, ends=9.0, niches=False):
    """kind: stone (vaults) or iron (ribs under a deck, stone piers); a list gives each opening its own."""
    m = Stone(l); S = spans or spans_(L, n, pier, mid); K = [kind] * len(S) if isinstance(kind, str) else kind; b = W / 2; N = (12, 8, 5, 3)[l]
    F = lambda s, x, z, d=0.0: (s * x, -s * (b + d), z)
    for i, ((x0, x1), k) in enumerate(zip(S, K)):
        c, r = (x0 + x1) / 2, (x1 - x0) / 2; h = crown - spring; e = 1.0 if h > r * .85 else 2.0; A = [(c - r * math.cos(math.pi * j / N), spring + h * math.sin(math.pi * j / N) ** (1 if e == 1.0 else .78)) for j in range(N + 1)]
        if k == 'stone':
            for s in (-1, 1):
                for (xa, za), (xb, zb) in zip(A, A[1:]): p, q = ((xa, za), (xb, zb)) if s > 0 else ((-xb, zb), (-xa, za)); m.poly([F(s, p[0], p[1]), F(s, q[0], q[1]), F(s, q[0], 0), F(s, p[0], 0)], 'lime', dim_(tint, .96)); l == 0 and m.poly([F(s, p[0], p[1], .12), F(s, q[0], q[1], .12), F(s, q[0], q[1] + .8, .12), F(s, p[0], p[1] + .8, .12)], 'smooth', dim_(tint, 1.04))
            for (xa, za), (xb, zb) in zip(A, A[1:]): m.poly([(xa, b, za), (xb, b, zb), (xb, -b, zb), (xa, -b, za)], 'smooth', dim_(tint, .5))
        else:                                                           # ribs of iron with uprights that carry the deck
            Y = [-b + .3 + (W - .6) * j / 5 for j in range(6)] if l < 2 else [-b + .3, b - .3]
            for y in Y:
                for (xa, za), (xb, zb) in zip(A, A[1:]): m.beam((xa, y, za - .5), (xb, y, zb - .5), .4, 1.1 if l < 3 else 1.6, 'plate', iron, ends=False)
                if l < 2 and y in (Y[0], Y[-1]): [m.beam((c + r * t, y, spring + h * max(0, 1 - t * t) ** .5 - .5), (c + r * t, y, -.7), .18, .18, 'plate', iron, ends=False) for t in [j / 9 - 1 for j in range(1, 18)]]
            m.box(x0, -b, -1.1, x1, b, -.02, 'plate', iron, top=False, bottom=True)
            if l < 2: [m.band(F(s, x0 if s > 0 else -x1, -1.2, .05), F(s, x1 if s > 0 else -x0, -1.2, .05), 1.1, 'frieze', tuple(3 * v for v in iron)) for s in (-1, 1)]
    X = [(p[1], q[0]) for p, q in zip(S, S[1:])] + [(S[0][0] - ends, S[0][0]), (S[-1][1], S[-1][1] + ends)]
    for i, (x0, x1) in enumerate(X):
        land = i >= len(S) - 1; t = (x1 - x0) / 2; c = (x0 + x1) / 2; m.box(x0, -b, base, x1, b, 0, 'lime', tint, top=False)
        if not land and l < 3:
            for s in (-1, 1):                                           # the pier's nose, round or pointed, with a cap of stone; a half-round bay over it on the oldest
                a = [(c + t * 1.12 * math.cos(math.pi * j / 4), b - .3 + nose * math.sin(math.pi * j / 4)) for j in range(5)]; top = spring + 1.4 if not niches else 0
                for (xa, ya), (xb, yb) in zip(a, a[1:]): q = [(xa, s * ya, base), (xb, s * yb, base), (xb, s * yb, top), (xa, s * ya, top)]; m.poly(q[::-1] if s < 0 else q, 'lime', dim_(tint, .9), n=unit(((xa + xb) / 2 - c, s * ((ya + yb) / 2 - b), 0))); q = [(xa, s * ya, top), (xb, s * yb, top), (c, s * b, top + (1.5 if not niches else .02))]; m.poly(q[::-1] if normal(q)[2] < 0 else q, 'smooth', tint)
                if niches and l < 2: [m.band((xa, s * ya, 0), (xb, s * yb, 0), 1.1, 'baluster', tint) for (xa, ya), (xb, yb) in zip(a, a[1:])]
    x0, x1 = S[0][0] - ends, S[-1][1] + ends; m.poly([(x0, -b, .03), (x1, -b, .03), (x1, b, .03), (x0, b, .03)], road, .9); g = min(3.2, W * .2)
    if l < 2: [m.box(x0, s * (b - g / 2) - g / 2, 0, x1, s * (b - g / 2) + g / 2, .2, 'smooth', .85) for s in (-1, 1)]
    for s in (-1, 1):
        P, Q = ((x0, -b), (x1, -b)) if s < 0 else ((x1, b), (x0, b))
        if l < 3 and all(k == 'stone' for k in K): course(m, [P, Q], -.6, .5, .4, tint, closed=False)
        if l < 3: m.band((*P, .15), (*Q, .15), 1.1, cap, tint if cap == 'baluster' else 1.0)
        if l == 0 and lamps:
            for i in range(lamps): x = x0 + ends + L * (i + .5) / lamps; m.pole((x, s * (b - .4), .2), (x, s * (b - .4), 4.4), .10, .06, 5, 'flat', (.03, .04, .035), cap=False); m.box(x - .22, s * (b - .4) - .22, 4.4, x + .22, s * (b - .4) + .22, 5.0, 'flat', (.6, .58, .5))
    return m
def fin(m): return m.finish(6)
def alexandre(l):                                                       # one flat arch of steel, 107.5 m wide; at its heads four pylons with gilded groups
    m = bridge(l, 150, 38, 1, spans=[(-53.7, 53.7)], kind='iron', spring=-6.8, crown=-1.1, iron=(.30, .33, .32), lamps=12, ends=21.3); 
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = sx * 59, sy * 17.4; Q = rect(x - 2.6, y - 2.6, x + 2.6, y + 2.6); m.box(x - 3.2, y - 3.2, -.5, x + 3.2, y + 3.2, 2.6, 'smooth', 1.0); walls(m, Q, 2.6, 13.4, 'lime', 1.0); cornice(m, Q, 12.2, 1.5, .9, top='smooth'); lid(m, Q, 13.7, 'smooth'); l < 3 and [m.pole((x + a * 2.7, y + b * 2.7, 2.6), (x + a * 2.7, y + b * 2.7, 12.2), .42, .36, 8 if l == 0 else 5, 'smooth', 1.05, cap=False) for a in (-1, 1) for b in (-1, 1)]
            if l < 2: figure(m, x, y, 13.7, 3.4, GOLD, 'flat', 8); m.cell((x - 2.0, y, 13.7), (1, 0, 0), (0, 0, 1), 4.0, 3.6, 'group', (1, .76, .28)); figure(m, x - sx * 0, y - 0 - 3.4, 2.6, 4.2)
            else: m.box(x - 1, y - 1, 13.7, x + 1, y + 1, 16.8, 'flat', GOLD)
    if l < 2: [m.band((-53.7, -s * 19.3, -1.5), (53.7, -s * 19.3, -1.5), 1.6, 'frieze', (.95, .85, .6)) for s in (-1, 1)]; [m.cell((-2.6, -s * 19.5, -2.6), (s, 0, 0), (0, 0, 1), 5.2 * s, 3.6, 'carved', (1, .8, .4)) for s in (1,)]
    return fin(m)
def passy(l):                                                           # below the road, above on iron columns the metro
    m = bridge(l, 128, 24, 3, 'iron', crown=-1.6, spring=-7.0, mid=.25, lamps=0); x0, x1 = -73, 73; z = 6.6; I = GREYIRON; m.box(x0, -3.7, z, x1, 3.7, z + 1.0, 'plate', I, top='gravel', bottom=True)
    if l < 3: [m.pole((x0 + 3 + 7.0 * i, y, 0), (x0 + 3 + 7.0 * i, y, z), .28, .22, 8 if l == 0 else 4, 'plate', I, cap=False) for i in range(21) for y in (-3.1, 3.1)]; [m.band((x0 if s > 0 else x1, -s * 3.8, z + 1.0), (x1 if s > 0 else x0, -s * 3.8, z + 1.0), 1.0, 'railing') for s in (-1, 1)]
    return fin(m)
def bercy(l):                                                           # stone, the metro on an arcade beside the road
    m = bridge(l, 168, 22, 5, crown=-1.6, lamps=8); w = 5.2
    for i in range(36 if l < 2 else 0): x = -84 + 4.67 * i; [m.box(x - .55, y - .5, 0, x + .55, y + .5, 6.4, 'smooth', .95, top=False) for y in (3.2, 8.4)]
    m.box(-93, 2.6, 6.2 if l < 2 else 0, 93, 9.0, 8.2, 'lime', .95, top='gravel', bottom=True); return fin(m)
def arts(l):                                                            # the footbridge of iron; z = 0 is the water here, for it stands on the map as a building
    m = bridge(l, 150, 10, 8, 'iron', spring=-5.8, crown=-1.2, pier=1.8, nose=1.2, iron=(.11, .13, .12), cap='railing', road='gravel', lamps=8); t = Stone(l); t.put(m, 0, (0, 0, 9.0)); return fin(t)
STONE = lambda *a, **k: (lambda l: fin(bridge(l, *a, **k)))
MODELS = {'PontNeufNorth': STONE(133, 22, 7, pier=4.4, spring=-6.6, crown=-1.7, mid=.25, niches=True), 'PontNeufSouth': STONE(70, 22, 5, pier=3.6, spring=-6.6, crown=-1.9, niches=True), 'PontAlexandre': alexandre, 'PontConcorde': STONE(152, 34, 5, pier=3.0, crown=-1.6, mid=.25), 'PontRoyal': STONE(112, 17, 5, pier=4.0, mid=.3, cap='baluster'),
          'PontInvalides': STONE(147, 18, 4, pier=4.0), 'PontAlma': STONE(142, 20, 3, pier=5.0, mid=.15), 'PontIena': STONE(140, 30, 5, pier=3.2), 'PontPassy': passy, 'PontMirabeau': STONE(158, 20, 3, 'iron', mid=1.6, pier=5, iron=(.17, .24, .20), cap='railing'), 'PontChange': STONE(104, 30, 3, pier=4.0), 'PontNotreDame': STONE(108, 20, 3, ['stone', 'iron', 'stone'], spans=[(-54, -34), (-30, 30), (34, 54)], cap='railing'),
          'PontArcole': STONE(98, 20, 1, 'iron', spans=[(-42, 42)], ends=16, cap='railing'), 'PontSaintMichel': STONE(56, 30, 3, pier=3.0), 'PetitPont': STONE(40, 20, 1), 'PontAuDouble': STONE(40, 20, 1, 'iron', iron=(.24, .15, .08), cap='railing'), 'PontArcheveche': STONE(68, 17, 3, pier=2.6), 'PontLouisPhilippe': STONE(98, 15, 3, pier=4.0), 'PontMarie': STONE(92, 22, 5, pier=4.2, niches=True),
          'PontTournelle': STONE(120, 23, 3, spans=[(-60, -41), (-37, 37), (41, 60)], crown=-1.6), 'PontSully': STONE(158, 20, 3, 'iron', pier=4.0, cap='railing'), 'PontSullySouth': STONE(88, 20, 1, 'iron', cap='railing', crown=-1.2), 'PontAusterlitz': STONE(206, 30, 5, pier=4.0), 'PontBercy': bercy, 'PontArts': arts}
def build(only=None): return {n: model_('Landmark_' + n + '_1', f) for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('great_bridges', build().values(), 'landmark', 'stone')

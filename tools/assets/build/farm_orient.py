# Villages and small towns of Egypt, Libya and Iraq (Nile), of Palestine, Syria and Transjordan (Levant), and of the Maghreb (Maghreb), about 1939. Which land has which: data/map/regions.tsv.
# Sources: general knowledge of these house landscapes, no survey read yet. Nile: one storey of mud brick under a flat roof of palm trunks and mud, straw and fuel stacked on it, a walled yard,
#   towers for pigeons; Levant: a cube of rubble or dressed limestone with one door, a flat rolled roof or a low dome; Maghreb: limewashed cubes round a yard, blank to the road, a row of
#   barrel vaults over the store. Mosques: a limed hall, a dome over its niche, one minaret, of the shape of its land. Guessed: all measures.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from folk import *
from kit import Mesh
MUD, CLAY, SAND, LIME, STONE = (.70, .57, .42), (.80, .66, .48), (.98, .86, .66), (1.06, 1.05, 1.0), (1.0, .90, .72)
dim = lambda t, k: tuple(v * k for v in t) if isinstance(t, tuple) else t * k
def bowl(m, x, y, r, z, rise, n, mat, tint, rows=4, a0=0.0, k=1.0):     # a dome
    P = [[(x + r * math.cos(t) ** k * math.cos(a0 + math.tau * i / n), y + r * math.cos(t) ** k * math.sin(a0 + math.tau * i / n), z + rise * math.sin(t)) for i in range(n)] for t in (math.pi / 2 * j / rows for j in range(rows))]
    c = lambda q: tuple(v / max(1e-6, math.hypot(q[0] - x, q[1] - y, (q[2] - z) * r / rise)) for v in (q[0] - x, q[1] - y, (q[2] - z) * r / rise))
    for A, B in zip(P, P[1:]): [m.poly([A[i], A[(i + 1) % n], B[(i + 1) % n], B[i]], mat, tint, .2, smooth=c) for i in range(n)]
    [m.poly([P[-1][i], P[-1][(i + 1) % n], (x, y, z + rise)], mat, tint, .2, smooth=c) for i in range(n)]
def parapet(h, R, l, r, up=.55, thick=.28, tint=None):
    if l > 1: return
    a, b, z = h.L / 2 + .02, h.D / 2 + .02, h.plate; t = tint or h.tint; [h.m.box(x0, y0, z - .25, x1, y1, z + up, h.wall, t, h.a) for x0, y0, x1, y1 in ((-a, -b, a, -b + thick), (-a, b - thick, a, b), (-a, -b + thick, -a + thick, b - thick), (a - thick, -b + thick, a, b - thick))]
def upper(h, R, l, r, x=2.0, y=.5, w=3.6, d=3.0, high=2.4, mat=None, tint=None):   # the room on the roof
    if l > 2: return
    X, Y = x, y; h.m.box(X - w / 2, Y - d / 2, h.plate - .1, X + w / 2, Y + d / 2, h.plate + high, mat or h.wall, tint or h.tint, h.a, top='plaster'); l < 2 and h.m.cell((X - .45, Y - d / 2 - .03, h.plate + .15), (1, 0, 0), (0, 0, 1), .9, 1.9, 'doorp')
def stacks(h, R, l, r, n=3):                                            # maize straw, reeds and dung cakes on the roof
    if l > 1: return
    for i in range(n): x, y = r.uniform(-.36, .36) * h.L, r.uniform(-.3, .3) * h.D; w, d = r.uniform(.7, 1.6), r.uniform(.5, 1.0); h.m.box(-w, -d, 0, w, d, r.uniform(.4, .95), 'boards' if h.m.page else 'thatch', r.uniform(.75, 1.05), .3, turn=r.uniform(-.4, .4), at=(x, y, h.plate + .05))
def court(h, R, l, r, deep=6.5, side=1, high=2.1, wide=None, gate=True):    # a walled yard
    if l > 2: return
    a = (wide or h.L) / 2; y0, y1 = side * h.D / 2, side * (h.D / 2 + deep); t = .32; Y = sorted((y1, y1 - side * t)); S = sorted((y0, y1)); [h.m.box(*q, h.wall, h.tint, h.a) for q in ((-a, Y[0], -.8, a, Y[1], high), (-a, S[0], -.8, -a + t, S[1], high * .97), (a - t, S[0], -.8, a, S[1], high * 1.03))]
    if gate and l < 2: s = side; h.m.cell((a * .3 * -s - s * .6, y1 + s * .03, 0), (-s, 0, 0) if s > 0 else (1, 0, 0), (0, 0, 1), 1.2, 1.9, 'doorp')
    if l < 2 and high > 1.8: h.m.box(a - 3.4, S[0] + .35 if side > 0 else S[0] + .33, -.5, a - .33, S[1] - .33, high * .86, h.wall, dim(h.tint, .95), h.a, top='plaster')
def domes(h, R, l, r, at=((0, 0, 2.2),), tint=None):
    if l > 2: return
    for x, y, q in at: bowl(h.m, x, y, q, h.plate + .1, q * .62, (14, 10, 7)[l], h.wall, tint or h.tint, (4, 3, 2)[l])
def vaults(h, R, l, r, n=3, rise=1.0, tint=None):                       # barrel vaults side by side across the house
    if l > 2: return
    w = h.L / n; k = (6, 4, 2)[l]; t = tint or h.tint
    for i in range(n):
        x = -h.L / 2 + w * (i + .5); A = [(x + w * .48 * math.cos(math.pi * j / k), h.plate - .05 + rise * math.sin(math.pi * j / k)) for j in range(k + 1)]; y0, y1 = -h.D / 2, h.D / 2; [h.m.poly([(p[0], y0, p[1]), (p[0], y1, p[1]), (q[0], y1, q[1]), (q[0], y0, q[1])], h.wall, t, h.a) for p, q in zip(A, A[1:])]; h.m.poly([(p[0], y0, p[1]) for p in A], h.wall, t, h.a, n=(0, -1, 0)); h.m.poly([(p[0], y1, p[1]) for p in A[::-1]], h.wall, t, h.a, n=(0, 1, 0))
EXTRA.update(parapet=parapet, upper=upper, stacks=stacks, court=court, domes=domes, vaults=vaults)
FLAT = lambda t=(.80, .68, .50), mat='plaster': dict(pitch=2, over=(.02, .02), roof=(mat, t), chimneys=(), plinth=None)
def TH(**k): return dict(page=1, **{**dict(back='w d w w', sill=.95), **k})
T = {
 'Cottage_Nile_1': dict(size=(11.0, 6.0, 3.1), wall=('plaster', MUD, .8), front='v D v v', back='d', extra=('parapet', ('stacks', 4), ('court', 6.0)), seed=1101, **FLAT((.72, .60, .44))),
 'Cottage_Nile_2': dict(size=(9.4, 6.6, 3.3), wall=('plaster', CLAY, .7), front='v D v', back='d', extra=('parapet', ('upper', 2.4, 1.2, 3.8, 3.2, 2.5), ('stacks', 2), ('court', 5.0, 1, 1.9)), seed=1102, **FLAT((.78, .66, .49))),
 'Cottage_Nile_3': dict(size=(12.4, 5.6, 3.0), wall=('plaster', (.98, .90, .74), .8), front='v D . v', back='. d', extra=('parapet', ('stacks', 5)), seed=1103, **FLAT((.80, .69, .52))),
 'TownHouse_Nile_1': TH(size=(12.2, 9.6, 7.0), wall=('plaster', SAND, .8), front='P D P/S S S S', storey=3.4, extra=('parapet', ('upper', 2.6, 1.4, 4.0, 3.4, 2.5), ('stacks', 2), ('balcony', 0.0, 3.4, 5.0)), seed=1105, **FLAT()),
 'TownHouse_Nile_2': TH(size=(12.2, 9.2, 6.6), wall=('plaster', (.92, .76, .54), .8), front='P P D P/w w w w', storey=3.2, extra=('parapet', ('stacks', 3)), seed=1106, **FLAT()),
 'Cottage_Levant_1': dict(size=(8.6, 7.6, 3.8), wall=('fieldstone', STONE, .3), front='v D v', back='v', extra=('parapet', ('court', 5.0, -1, 1.3, 12.0, False)), seed=1111, **FLAT((.86, .79, .66))),
 'Cottage_Levant_2': dict(size=(7.8, 7.4, 3.6), wall=('plaster', (1.0, .93, .78), .8), front='D v', back='.', extra=(('domes', ((0, 0, 3.4),)),), seed=1112, **FLAT((.86, .79, .66))),
 'Cottage_Levant_3': dict(page=1, size=(11.4, 7.2, 6.2), wall=('plaster', (1.0, .92, .76), .5), front='v D v/w w w', back='w w', storey=3.1, extra=('parapet', ('upper', -2.6, 1.2, 3.6, 3.2, 2.4)), seed=1113, **FLAT((.86, .79, .66))),
 'TownHouse_Levant_1': TH(size=(12.2, 9.6, 7.0), wall=('plaster', (1.0, .92, .76), .5), front='P D P/w w w w', storey=3.4, extra=('parapet', ('balcony', 0.0, 3.4, 4.0)), seed=1115, **FLAT((.86, .79, .66))),
 'TownHouse_Levant_2': TH(size=(12.2, 9.8, 7.0), wall=('plaster', (1.02, .96, .84), .5), front='P P D/w w w w', storey=3.4, extra=('parapet', ('domes', ((-3, .5, 2.4), (3, .5, 2.4)))), seed=1116, **FLAT((.86, .79, .66))),
 'Cottage_Maghreb_1': dict(size=(10.4, 5.2, 3.2), wall=('plaster', LIME, .5), front='. D .', back='d v', extra=('parapet', ('court', 7.0, 1, 2.9)), seed=1121, **FLAT(LIME, 'plaster')),
 'Cottage_Maghreb_2': dict(size=(8.4, 6.2, 3.3), wall=('plaster', LIME, .6), front='D v', back='.', extra=('parapet', ('domes', ((1.6, 0, 2.0),)), ('court', 5.0, 1, 2.2)), seed=1122, **FLAT(LIME, 'plaster')),
 'Cottage_Maghreb_3': dict(size=(11.2, 5.6, 2.8), wall=('plaster', (.98, .80, .58), .8), front='D . v', back='d', extra=('parapet', ('court', 7.0, 1, 2.5)), seed=1123, **FLAT((.86, .72, .52))),
 'Barn_Maghreb_1': dict(size=(12.6, 6.4, 2.6), wall=('plaster', LIME, .7), front='o . D . o', back='.', extra=(('vaults', 4, 1.3),), seed=1124, **FLAT(LIME, 'plaster')),
 'Barn_Levant_1': dict(size=(11.0, 6.6, 3.2), wall=('fieldstone', STONE, .3), front='. h .', back='.', extra=('parapet',), seed=1117, **FLAT((.86, .79, .66))),
 'TownHouse_Maghreb_1': TH(size=(12.2, 9.8, 7.0), wall=('plaster', LIME, .5), front='P D P/w . w w', storey=3.4, extra=('parapet', ('upper', 3.0, 1.8, 3.4, 3.0, 2.3)), seed=1125, **FLAT(LIME, 'plaster')),
 'TownHouse_Maghreb_2': TH(size=(12.2, 9.4, 6.8), wall=('plaster', (1.04, .98, .84), .6), front='P P D P/w w w w', storey=3.3, extra=('parapet', ('balcony', 0.0, 3.3, 6.0)), seed=1126, **FLAT(LIME, 'plaster')),
}
def pigeons(l):
    """A yard wall with two towers for pigeons, cones of mud and pots set with twigs."""
    k = T['Cottage_Nile_1'] | dict(size=(12.0, 5.0, 2.9), front='. h o', extra=('parapet', ('stacks', 3)), seed=1104); m = dwelling(l, **k); n = (12, 9, 6, 4)[l]
    for x, y, r0, z1 in ((-4.4, 6.0, 1.9, 8.6), (.4, 6.6, 1.7, 7.4)) if l < 3 else ((-2, 6.3, 2.4, 8.0),):
        P = [(r0, -.5), (r0 * .92, z1 * .34), (r0 * .74, z1 * .68), (r0 * .44, z1 * .93), (.05, z1)]; P = P if l < 2 else P[::2]; q = lambda r, z, i: (x + r * math.cos(math.tau * i / n), y + r * math.sin(math.tau * i / n), z)
        for (a, za), (b, zb) in zip(P, P[1:]): [m.poly([q(a, za, i), q(a, za, i + 1), q(b, zb, i + 1), q(b, zb, i)], 'plaster', CLAY, .7, smooth=lambda p: (lambda v: tuple(c / math.hypot(*v) for c in v))((p[0] - x, p[1] - y, .35))) for i in range(n)]
        if l == 0: [m.beam(q(P[1][0] * .7, z, i + s), q(P[1][0] * .95 + .55, z, i + s), .05, .05, 'boards', .7) for z, s in ((z1 * .45, 0), (z1 * .6, .5), (z1 * .75, .2)) for i in range(0, n, 2)]
    m.shadow(rays=36 if l < 2 else 18); return m
def mosque(l, land, wall=LIME, trim=SAND):
    """A hall of prayer in its yard; Nile: a minaret of three storeys, square, eight-sided, round; Levant: a low round or square one with a gallery under a hood; Maghreb: a square tower with a lantern."""
    m = Mesh(1); W = 'ashlar' if land == 'Levant' else 'plaster'; H = 5.6; F = dict(plain=l > 2); L, D = 15.0, 8.0; m.box(-L / 2, -D / 2, -1, L / 2, D / 2, H, W, wall, .4, top=W, **F)
    if l < 2:
        for x0, y0, x1, y1 in ((-L / 2, -D / 2, L / 2, -D / 2 + .3), (-L / 2, D / 2 - .3, L / 2, D / 2), (-L / 2, -D / 2, -L / 2 + .3, D / 2), (L / 2 - .3, -D / 2, L / 2, D / 2)): m.box(x0, y0, H, x1, y1, H + .7, W, wall, .4)
        n = 14 if l == 0 else 0; [m.box(-L / 2 + (i + .25) * L / n, y, H + .7, -L / 2 + (i + .75) * L / n, y + .3, H + 1.2, W, wall, .4) for i in range(n) for y in (-D / 2, D / 2 - .3)]
        [m.cell((-L / 2 + 1.0 + i * 2.75, -D / 2 - .03, 1.0), (1, 0, 0), (0, 0, 1), 1.3, 2.6, 'window6') for i in range(5) if i != 2]; m.cell((-.8, -D / 2 - .03, 0), (1, 0, 0), (0, 0, 1), 1.7, 3.0, 'doorp')
    n = (18, 12, 8, 6)[l]; m.pole((2.4, 0, H - .1), (2.4, 0, H + 1.6), 2.9, 2.9, n, W, wall, .3, cap=False); bowl(m, 2.4, 0, 2.95, H + 1.6, 2.9 if land != 'Maghreb' else 2.2, n, W, wall if land != 'Levant' else (.86, .84, .78), (6, 4, 3, 2)[l])
    x, y = -L / 2 + 1.7, D / 2 + .2
    if land == 'Maghreb':
        m.box(x - 1.7, y - 1.7, -1, x + 1.7, y + 1.7, 15.5, W, wall, .4, **F); l < 2 and [m.box(x - 1.7 + i * .85, s, 15.5, x - 1.25 + i * .85, s + .3, 16.2, W, wall, .4) for i in range(4) for s in (y - 1.7, y + 1.4)]; l < 2 and [m.box(x - 1.76, y - 1.76, z, x + 1.76, y + 1.76, z + .5, W, (.52, .72, .62), 0, bottom=True) for z in (11.0, 14.2)]; m.box(x - .8, y - .8, 15.5, x + .8, y + .8, 18.6, W, wall, .4, **F); bowl(m, x, y, .85, 18.6, 1.1, (10, 8, 5, 4)[l], W, wall, 3 if l < 2 else 2)
    else:
        k = (12, 8, 6, 5)[l]; z = H + 2.6; m.box(x - 1.6, y - 1.6, -1, x + 1.6, y + 1.6, z, W, wall, .4, **F); up = [(1.3, z, 1.2, z + 5.6), (1.95, z + 5.6, 1.95, z + 6.5), (.95, z + 6.5, .85, z + 10.2)] if land == 'Nile' else [(1.35, z, 1.3, z + 5.0), (1.9, z + 5.0, 1.9, z + 5.9), (.9, z + 5.9, .9, z + 8.0)]
        for r0, z0, r1, z1 in up if l < 3 else [(1.2, z, .9, up[-1][3])]: m.pole((x, y, z0), (x, y, z1), r0, r1, k, W, wall if r0 < 1.9 else trim, .3, both=r0 > 1.5)
        z = up[-1][3]; bowl(m, x, y, 1.0 if land == 'Nile' else 1.4, z, 1.9 if land == 'Nile' else 1.3, k, W, wall if land == 'Nile' else (.5, .54, .52), 4 if l < 2 else 2)
    if l < 3: s = 9.0; [m.box(*b, 2.6, W, wall, .5) for b in ((-L / 2, D / 2 + s, -1, L / 2, D / 2 + s + .3), (-L / 2 - .001, D / 2, -1, -L / 2 + .3, D / 2 + s), (L / 2 - .3, D / 2, -1, L / 2 + .001, D / 2 + s))]
    m.shadow(rays=36 if l < 2 else 18); return m
PAGE_NAME = 'build'; MODELS = {n: (lambda l, k=k: dwelling(l, **k)) for n, k in T.items()} | {'Barn_Nile_1': pigeons} | {f'Mosque_{c}_1': (lambda l, c=c, w=w: mosque(l, c, w)) for c, w in (('Nile', (1.0, .92, .76)), ('Levant', STONE), ('Maghreb', LIME))}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], **(dict(kind='big') if n[0] == 'M' else {})) for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('farm_orient', build().values(), 'house')

# Barracks, drill squares, ranges and camps, for 1936 and the war. x along the front, the front looks towards -y; NAME_Ruin_1 is burnt out.
# Sources
#  de.wikipedia Kaserne: over 500 German army barracks from 1934 to 1939/40, many as "100-day barracks". Journal of the monuments office of Baden-Wuerttemberg on the barracks of 1936 in Heidelberg, as quoted by a
#    search engine: domestic buildings of two storeys, 15 by 4 windows, a stairwell of three parts, often with a small clock turret. Rathenow and Fuerstenwalde (lists of monuments): a set is staff building,
#    domestic building, three to five men's houses and a gate. Schweinfurt, Bad Kissingen, Bad Kreuznach 1935-38 (thirdreichruins.com): dormers on the roofs.
#  Guessed: lengths, widths and heights (a company's house 58 x 14 m, three storeys under a steep hipped roof), garages, stables, riding hall; older brick barracks after the common type of 1880 to 1910.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from works import *
from sacred import around
HIP = lambda a: (('hip', a),) * 2
WHITE, SAND, REDB, YELB = (.97, .95, .89), (.95, .87, .72), .96, (1.15, 1.12, .80)
def row(n, c='w', door=()): return ' '.join(('D' if i in door else c) for i in range(n))
def house_(L, D, H, st, n, floors, **k):
    front = '/'.join([row(n, k.get('c', 'w'), k.get('doors', (n // 4, n - 1 - n // 4)))] + [row(n, k.get('c', 'w'))] * (floors - 1)); back = '/'.join([row(n, k.get('c', 'w'))] * floors); side = '/'.join([row(3)] * floors)
    q = dict(page=1, size=(L, D, H), pitch=k.get('pitch', 46), ends=k.get('ends', HIP(52)), over=(.5, .4), wall=k.get('wall', ('plaster', WHITE, 1)), roof=k.get('roof', ('plain', .92)), plinth=('ashlar', .7), front=front, back=back, left=side, right=side, storey=st, sill=1.0, chimneys=[(x, .06, .8) for x in np.linspace(-L * .32, L * .32, 3)],
             extra=(('cornice', (), 'plaster', 1.02, .12, .25), *k.get('extra', ()), *(('dormer', x, 1.4, 1.2) for x in np.linspace(-L * .34, L * .34, k.get('dormers', 5)))), seed=int(L + D))
    def f(l, ruin=False):
        if ruin: m = Mesh(1); m.coarse = l > 1; shell(m, l, L, D, H, q['wall'][0], .66, int(L)); h = House(m, l, L, D, H, 'plaster', .7); [h.cell(s, -L * .48 + L * .96 * (i + .5) / n, .9 + st * j, 1.0, 1.2, 'dark', 1, .035) for s in 'fb' for i in range(n) for j in range(max(1, floors - 2))]; m.shadow(rays=14 if l < 2 else 6); return m
        return dwelling(l, **q)
    return f
def turret(m, l, x, z):                                                 # the clock over the domestic building
    if l == 3: return m
    m.box(x - 1.1, -1.1, z - 2.2, x + 1.1, 1.1, z + 2.0, 'plaster', (1.0, 1.0, .96)); P = around(x, 0, 1.75, 4, math.pi / 4); [m.poly([(*P[i], z + 2.0), (*P[(i + 1) % 4], z + 2.0), (x, 0, z + 5.0)], 'sheet', (.55, .78, .68)) for i in range(4)]
    if l < 2: m.beam((x, 0, z + 4.8), (x, 0, z + 6.4), .07, .07, 'flat', STEEL, ends=False); m.pole((x, -1.12, z + 1.0), (x, -1.18, z + 1.0), .62, .62, 14, 'flat', (.75, .74, .68)); m.beam((x, -1.2, z + 1.0), (x, -1.2, z + 1.5), .06, .04, 'flat', (.02, .02, .02)); m.beam((x, -1.2, z + 1.0), (x + .3, -1.2, z + .9), .06, .04, 'flat', (.02, .02, .02))
    return m
from sacred import around
def economy(l, ruin=False): m = ECO(l, ruin); return m if ruin else turret(m, l, 0, 16.2)
ECO = house_(44, 14.5, 7.6, 3.6, 15, 2, doors=(7,), dormers=4)
MEN, STAFF = house_(58, 14, 10.4, 3.3, 20, 3), house_(38, 13, 10.4, 3.3, 13, 3, doors=(6,), dormers=3, wall=('plaster', SAND, 1), extra=(('balcony', 0, 3.6, 3.2),))
def old(L, D, H, st, n, floors, wall, seed):
    """Brick of 1880 to 1910: flat roof, wings standing out at the middle and both ends."""
    q = house_(L, D, H, st, n, floors, pitch=20, ends=('gable', 'gable'), wall=wall, roof=('felt', .95), dormers=0, extra=(('bands', tuple(st * i - .1 for i in range(1, floors)), wall[0], dim(wall[1], .84), .22),))
    def f(l, ruin=False):
        m = q(l, ruin)
        if ruin: return m
        for x, w in ((-L / 2 + 4, 8), (0, 9), (L / 2 - 4, 8)):
            m.box(x - w / 2, -D / 2 - 1.6, -1.5, x + w / 2, -D / 2 + .2, H + 1.1, *wall, sides='flr', top='felt', plain=l > 2); h = House(m, l, w, 0, H, *wall, x, -D / 2 - 1.6)
            if l < 3: [h.cell('f', u, .1 if (i == 0 and u == 0) else 1.0 + st * i, 1.1 if i or u else 1.8, 1.7 if i or u else 2.7, 'tall' if i or u else 'doorp', 2) for i in range(floors) for u in ((-2.2, 0, 2.2) if l < 2 or i == 0 else (0,))]
        return m
    return f
def garage(l, ruin=False):                                              # for lorries and tanks: 60 x 16, fourteen doors, flat roof
    m = Mesh(1); m.coarse = l > 1; L, D, H = 60, 16, 5.0
    if ruin: shell(m, l, L, D, H, 'brick', .66, 61); r = random.Random(3); [m.beam((r.uniform(-28, 28), -7, r.uniform(2, 4.6)), (r.uniform(-28, 28), r.uniform(-2, 7), .4), .25, .3, 'flat', (.04, .03, .028), ends=False) for _ in range((14, 8, 4, 0)[l])]; m.shadow(rays=14 if l < 2 else 6); return m
    R = Roof(L, D, H, 9, ('gable', 'gable'), .7, .3, .14); h = House(m, l, L, D, H, 'plaster', SAND, 1); h.walls(roof=R); R.crisp(m, 'felt', 1.0, l, 0); n = 14
    if l < 3:
        [h.cell('f', -L / 2 + L * (i + .5) / n, .05, 3.5, 3.9, 'gated', 2) for i in range(n)] if l < 2 else [h.cell('f', -L / 2 + L * (i + .5) / 7, .05, 7.6, 3.9, 'gated', 2) for i in range(7)]; [h.cell('b', u, 2.7, 2.2, 1.2, 'shop', 1) for u in np.linspace(-26, 26, 9)]; m.box(-L / 2, -D / 2 - 7, -.4, L / 2, -D / 2, .05, 'plaster', (.62, .61, .58))
    m.shadow(rays=16 if l < 2 else 6); return m
def riding(l, ruin=False):                                              # riding hall or gymnasium, 44 x 20: high windows, one great roof
    m = Mesh(1); m.coarse = l > 1; L, D, H = 44, 20, 6.6
    if ruin: shell(m, l, L, D, H, 'plaster', .66, 62); m.shadow(rays=14 if l < 2 else 6); return m
    R = Roof(L, D, H, 36, ('gable', 'gable'), .5, .4, .12); h = House(m, l, L, D, H, 'plaster', WHITE, 1); h.walls(roof=R); R.crisp(m, 'plain', .92, l)
    [h.cell(k, u, 3.4, 2.4, 2.4, 'shop', 2) for k in 'fb' for u in np.linspace(-18, 18, 9)]; [h.cell(k, 0, .1, 3.4, 3.6, 'gated', 2) for k in 'lr']; [h.cell(k, u, 7.6, 1.2, 1.7, 'tall', 1) for k in 'lr' for u in (-3, 0, 3)]; m.shadow(rays=16 if l < 2 else 6); return m
def stables(l, ruin=False):                                             # for a squadron: 62 x 13, small windows high up, doors at the ends and in the middle, hay under the roof
    q = dict(page=1, size=(62, 13, 4.2), pitch=42, over=(.5, .4), wall=('brick', .95, 0), roof=('plain', .90), front=' '.join('A' if i == 9 else 'i' for i in range(19)), back=' '.join(['i'] * 19), left='. A .', right='. A .', chimneys=(), extra=(('cross', 0, 4.4, 2.4, -1, None, 'gated'), *(('dormer', x, 1.6, 1.2) for x in (-22, -11, 11, 22))), seed=9)
    if ruin: m = Mesh(1); m.coarse = l > 1; shell(m, l, 62, 13, 4.2, 'brick', .66, 63); m.shadow(rays=14 if l < 2 else 6); return m
    return dwelling(l, **q)
def gate(l, ruin=False):                                                # guard house beside a gate of two piers and iron wings: 22 x 7
    m = Mesh(1); m.coarse = l > 1; h = House(m, l, 11, 7, 3.6, 'plaster', WHITE, 1, -5.5, 0); R = Roof(11, 7, 3.6, 46, HIP(50), .5, .4, .08, -5.5, 0); h.walls(roof=R); R.crisp(m, 'plain', .92, l); [h.cell('f', u, 1.0, .95, 1.15, 'window6', 2) for u in (-3.6, -1.6, 3.6)]; h.cell('f', 1.2, .1, 1.05, 2.2, 'doorp', 2); [h.cell('b', u, 1.0, .95, 1.15, 'window6', 1) for u in (-3, 0, 3)]; [h.cell('r', u, 1.0, .95, 1.15, 'window6', 1) for u in (-1.6, 1.6)]
    for x in (1.0, 8.0, 10.4):
        m.box(x - .45, -3.4, -1, x + .45, -2.5, 3.1, 'ashlar', .95)
        if l < 2: m.box(x - .55, -3.5, 3.1, x + .55, -2.4, 3.3, 'ashlar', 1.05, bottom=True)
    if l < 3:
        for a, b, y0, y1 in ((1.45, 4.4, -2.95, .2), (7.55, 4.7, -2.95, .2)): [m.beam((a, y0, z), (b, y1, z), .06, .08, 'flat', STEEL, ends=False) for z in (.3, 1.2, 2.3)]; [m.beam((a + (b - a) * t, y0 + (y1 - y0) * t, .2), (a + (b - a) * t, y0 + (y1 - y0) * t, 2.5), .04, .04, 'flat', STEEL, ends=False) for t in np.linspace(0, 1, 13 if l == 0 else 5)] if l < 2 else None
        m.box(8.45, -3.05, .2, 9.95, -2.9, 2.2, 'boards', .8); w = House(m, l, 1.3, 1.2, 2.4, 'boards', (1.3, 1.3, 1.25), 0, 2.4, -4.6); w.walls(); m.poly([(*p, 2.4) for p in around(2.4, -4.6, .95, 4, math.pi / 4)], 'felt', .9); w.cell('f', 0, .1, .8, 2.0, 'dark', 1)     # sentry box
    m.shadow(rays=18 if l < 2 else 8); return m
def square(l):                                                          # 10 x 10 of rolled cinders, for drill; many side by side, each lying on the ground as it finds it, with a skirt for where the next lies lower
    m = Mesh(1); q = [(-5.1, -5.1, .12), (5.1, -5.1, .12), (5.1, 5.1, .12), (-5.1, 5.1, .12)]; m.poly(q, 'flat' if l else 'dirt', (.155, .145, .135) if l else (.80, .84, .92))
    if l < 2: [m.poly([(a[0] * 1.03, a[1] * 1.03, -.5), (b[0] * 1.03, b[1] * 1.03, -.5), b, a], 'flat', (.14, .13, .115)) for a, b in zip(q, q[1:] + q[:1])]
    return m
def butt(l):                                                            # end of a rifle range: 30 m of earth wall 5.5 m high, sleepers in front, the pit with targets on poles
    m = Mesh(0); m.coarse = l > 1; n = (12, 7, 4, 2)[l]; r = random.Random(8); X = [-15 + 30 * i / n for i in range(n + 1)]; P = [(-3.2, 0), (-1.6, 5.5), (1.2, 5.6), (7.5, 0)]; Z = [r.uniform(.94, 1.04) for _ in X]
    for i in range(n):
        for (y0, z0), (y1, z1) in zip(P, P[1:]): m.poly([(X[i], y0, z0 * Z[i] - .1), (X[i + 1], y0, z0 * Z[i + 1] - .1), (X[i + 1], y1, z1 * Z[i + 1] - .1), (X[i], y1, z1 * Z[i] - .1)], 'dirt', (.62, .74, .38) if z0 else (.95, .88, .70), plain=l > 2)
    for s in (-1, 1): q = [(s * 15, y, z - .1) for y, z in P]; m.poly(q if s > 0 else q[::-1], 'dirt', (.6, .7, .38), plain=l > 2)
    if l < 3:
        m.box(-14, -6.2, -.5, 14, -5.9, 1.9, 'boards', .55); m.box(-14, -5.9, 1.7, 14, -4.6, 1.9, 'boards', .6, bottom=True)
        for i in range(7): x = -12 + 4 * i; m.box(x - .6, -4.4, 2.0, x + .6, -4.34, 3.4, 'plaster', 1.0); m.pole((x, -4.37, 2.75), (x, -4.46, 2.75), .22, .22, 8 if l < 2 else 4, 'flat', (.02, .02, .02)); m.beam((x, -4.3, 0), (x, -4.3, 2.1), .08, .08, 'boards', .7, ends=False) if l < 2 else None
    m.shadow(rays=14 if l < 2 else 6); return m
def obstacle(l):                                                        # training: wall, climbing frame, balance beam, ditch: 24 x 6
    m = Mesh(0); m.coarse = l > 1; m.box(-11, -2, -.3, -10.7, 2, 2.0, 'boards', .8)
    for y in (-2, 2): m.pole((-3, y, -.5), (-3, y, 5.0), .14, .12, 6 if l < 2 else 4, 'boards', .8); m.pole((3, y, -.5), (3, y, 5.0), .14, .12, 6 if l < 2 else 4, 'boards', .8); m.beam((-3, y, 4.9), (3, y, 4.9), .16, .2, 'boards', .8)
    if l < 3: m.beam((6, 0, .95), (11, 0, .95), .22, .22, 'boards', .85); [m.pole((x, 0, -.4), (x, 0, .85), .12, .12, 5, 'boards', .8) for x in (6.4, 10.6)]; [m.beam((-3 + 1.2 * i, -2, .0), (-3 + 1.2 * i, -.4, 4.9), .05, .05, 'boards', 1.0, ends=False) for i in range(1, 5)] if l < 2 else None; m.poly([(-8, -2.2, .03), (-5.4, -2.2, .03), (-5.4, 2.2, .03), (-8, 2.2, .03)], 'dirt', .45)
    m.shadow(rays=12 if l < 2 else 6); return m
def pole_(l):
    m = Mesh(0); m.pole((0, 0, -.8), (0, 0, 11), .11, .06, (8, 6, 4, 3)[l], 'paint', 1.0); m.pole((0, 0, 11), (0, 0, 11.2), .12, .03, 6 if l < 2 else 4, 'flat', (.35, .28, .08))
    if l < 2: m.box(-.35, -.35, -.3, .35, .35, .35, 'fieldstone', 1.0)
    return m.shadow(rays=8)
def watch(l):                                                           # watch tower of round timber, 3 x 3 x 9, for ranges, depots, frontiers
    m = Mesh(0); m.coarse = l > 1; n = 6 if l < 2 else 4
    for sx in (-1, 1):
        for sy in (-1, 1): m.pole((sx * 1.7, sy * 1.7, -.6), (sx * 1.1, sy * 1.1, 6.2), .13, .11, n, 'boards', .75)
    if l < 3: K = lambda i, z: ((-1, 1, 1, -1)[i % 4] * (1.7 - .097 * z), (-1, -1, 1, 1)[i % 4] * (1.7 - .097 * z), z); [m.beam(K(i, a), K(i + 1, b), .10, .10, 'boards', .7, ends=False) for i in range(4) for a, b in ((.2, 3), (3, 6))]
    m.box(-1.5, -1.5, 6.1, 1.5, 1.5, 6.3, 'boards', .8, bottom=True); [m.box(x0, y0, 6.3, x1, y1, 7.3, 'boards', .85) for x0, y0, x1, y1 in ((-1.5, -1.5, 1.5, -1.42), (-1.5, 1.42, 1.5, 1.5), (-1.5, -1.42, -1.42, 1.42), (1.42, -1.42, 1.5, 1.42))] if l < 3 else m.box(-1.5, -1.5, 6.3, 1.5, 1.5, 7.3, 'boards', .85)
    if l < 3: [m.beam((sx * 1.4, sy * 1.4, 7.3), (sx * 1.4, sy * 1.4, 8.4), .1, .1, 'boards', .75, ends=False) for sx in (-1, 1) for sy in (-1, 1)]
    P = around(0, 0, 2.6, 4, math.pi / 4); [m.poly([(*P[i], 8.35), (*P[(i + 1) % 4], 8.35), (0, 0, 9.3)], 'shingle', .9) for i in range(4)]; m.poly([(*p, 8.33) for p in P][::-1], 'boards', .5)
    if l < 2: [m.beam((s * .22, -2.3, .1), (s * .22, -1.55, 6.3), .07, .07, 'boards', .85, ends=False) for s in (-1, 1)]; [m.beam((-.22, -2.3 + .75 * t, .1 + 6.2 * t), (.22, -2.3 + .75 * t, .1 + 6.2 * t), .05, .05, 'boards', .85, ends=False) for t in np.linspace(.05, .95, 16)] if l == 0 else None
    m.shadow(rays=14 if l < 2 else 6); return m
def camphut(l, ruin=False):                                             # hut of the labour service and of camps: 26 x 8, boards under felt
    if ruin: m = Mesh(0); shell(m, l, 26, 8, 2.4, 'boards', .28, 64, thick=.15, low=.1); m.shadow(rays=12); return m
    return dwelling(l, 0, (26, 8.1, 2.7), 24, ('gable', 'gable'), (.4, .3), ('boards', (.92, .84, .66), 0), None, ('felt', 1.0), None, 'w w d w w w w d w w', 'w w w w w w w w w w', '. d .', 'w w', 2.7, .95, ((-8, .02, .8), (0, .02, .8), (8, .02, .8)), (), 508)
B = {'Barracks_German': [MEN, STAFF, economy], 'Barracks_Prussian': [old(66, 15, 12.6, 3.9, 21, 3, ('brick', REDB, 0), 1), old(48, 14, 9.0, 3.9, 15, 2, ('brick', .88, 0), 2)], 'Barracks_Polish': [old(70, 16, 8.6, 4.0, 21, 2, ('brick', YELB, 0), 3), old(54, 14.5, 12.0, 3.8, 17, 3, ('plaster', SAND, 1), 4)], 'BarracksGarage': [garage], 'BarracksHall': [riding], 'BarracksStable': [stables], 'CampHut': [camphut]}
MODELS = {f'{k}_{i + 1}': f for k, v in B.items() for i, f in enumerate(v)} | {f'{k}_Ruin_{i + 1}': (lambda l, f=f: f(l, True)) for k, v in B.items() for i, f in enumerate(v)} | {'BarracksGate_1': gate, 'DrillSquare_1': square, 'RangeButt_1': butt, 'Obstacles_1': obstacle, 'Flagpole_1': pole_, 'WatchTower_1': watch}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int(n in ('Flagpole_1', 'Obstacles_1', 'WatchTower_1')), kind='big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('barracks', build().values(), 'big')

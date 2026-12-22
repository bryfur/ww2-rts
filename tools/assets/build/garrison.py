# What belongs to barracks beside the houses of barracks.py: rifle range, kitchen, ammunition sheds, tank wash, rail ramp, walls and fences, rail and dung heap of the stables, coal, bicycles; and the houses of France, Russia
# and Czechoslovakia. x along the front, the front looks towards -y. Layouts of whole barracks: barracks_table.py. Guessed: all measures but those named here.
# Sources
#  France: the common type of 1874 to 1875 of General Sere de Rivieres' time: long houses of three storeys and an attic round a great square, ends standing out, an iron fence to the street; general knowledge, lengths ours.
#  Russia: brick barracks of the last tsars, two and three storeys, segment arches, sheet roofs. Czechoslovakia: Austrian barracks and those of 1924 to 1937, plain plaster and flat hipped roofs. General knowledge.
#  Range: 300 m, the usual distance of European armies for fire at school targets.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from barracks import *
GRASS, EARTH = (.62, .74, .38), (.95, .88, .70)
def bank(m, l, L, prof, seed=1, ends=True):
    """An earth bank along x: prof = [(y, z) ...] from the front foot to the back foot, front bare, top and back grown over."""
    n = max(2, round(L / (3.0, 5, 9, 25)[l])); r = random.Random(seed); X = [-L / 2 + L * i / n for i in range(n + 1)]; Z = [r.uniform(.93, 1.05) for _ in X]
    for i in range(n):
        for k, ((y0, z0), (y1, z1)) in enumerate(zip(prof, prof[1:])): m.poly([(X[i], y0, z0 * Z[i] - .1), (X[i + 1], y0, z0 * Z[i + 1] - .1), (X[i + 1], y1, z1 * Z[i + 1] - .1), (X[i], y1, z1 * Z[i] - .1)], 'dirt', GRASS, plain=l > 2)
    if ends:
        for s in (-1, 1): q = [(s * L / 2, y, z - .1) for y, z in prof]; m.poly(q if s < 0 else q[::-1], 'dirt', dim(GRASS, .92), plain=l > 2)
def sidebank(l): m = Mesh(0); m.coarse = l > 1; bank(m, l, 25.4, [(-4.2, 0), (-1.0, 2.6), (1.0, 2.6), (4.2, 0)], 11); return m.shadow(rays=8)
def stand(l):                                                           # firing point: a low bank to lie behind, an open shelter with benches, posts with the numbers of the lanes
    m = Mesh(0); m.coarse = l > 1; bank(m, l, 26, [(-5.6, 0), (-4.6, .45), (-3.4, .45), (-2.6, 0)], 12)
    m.poly([(-13, -2.6, .02), (13, -2.6, .02), (13, 4.2, .02), (-13, 4.2, .02)], 'dirt', (.9, .84, .7))
    for x in np.linspace(-12.5, 12.5, 6 if l < 2 else 3): m.box(x - .09, .1, -.4, x + .09, .28, 2.5, 'boards', .75, top=False); m.box(x - .09, 3.7, -.4, x + .09, 3.88, 2.1, 'boards', .75, top=False)
    m.poly([(-13.2, -.5, 2.62), (13.2, -.5, 2.62), (13.2, 4.4, 2.15), (-13.2, 4.4, 2.15)], 'felt', .95, plain=l > 2); m.poly([(-13.2, 3.9, 0), (13.2, 3.9, 0), (13.2, 3.9, 2.15), (-13.2, 3.9, 2.15)], 'boards', .8, plain=l > 2)
    if l < 2: m.box(-12, 2.9, .42, 12, 3.3, .48, 'boards', .9, bottom=True); [(m.beam((x, -6.4, 0), (x, -6.4, 1.1), .07, .07, 'boards', .9, ends=False), m.box(x - .2, -6.46, .75, x + .2, -6.42, 1.15, 'paint', 1.0)) for x in np.linspace(-12, 12, 7)]
    return m.shadow(rays=12 if l < 2 else 6)
def kitchen(l, ruin=False):                                             # 26 x 12, its chimney behind, a shed for coal
    if ruin: m = Mesh(1); m.coarse = l > 1; shell(m, l, 26, 12, 5.0, 'brick', .66, 65); m.shadow(rays=12 if l < 2 else 6); return m
    m = dwelling(l, page=1, size=(26, 12, 5.0), pitch=30, over=(.4, .3), wall=('brick', .94, 0), roof=('felt', .95), plinth=('ashlar', .4), front='T D T T T T D T', back='T T . T T . T', left='T T', right='T T', storey=5, sill=1.1, chimneys=(), extra=(('cornice', (), 'brick', .85, .12, .3), ('leanto', 8, 3.4, -.25)), seed=14)
    m.box(7.2, 6.0, -.5, 9.0, 7.8, 3.0, 'brick', .85, plain=l > 2); m.pole((8.1, 6.9, 3.0), (8.1, 6.9, 15.5), .75, .5, (10, 7, 5, 4)[l], 'brick', (.84, .76, .72), cap=False)
    if l < 2: m.box(-8, -.9, 9.0, 8, .9, 9.9, 'flat', (.16, .19, .2), top='felt')
    return m
def ammo(l, ruin=False):                                                # a brick shed 14 x 8 inside a horseshoe of earth, open in front
    m = Mesh(1); m.coarse = l > 1
    if ruin: shell(m, l, 14, 8, 2.8, 'brick', .5, 66)
    else: m.put(dwelling(l, page=1, size=(14, 8, 2.9), pitch=12, over=(.5, .5), wall=('brick', .9, 0), roof=('felt', .9), plinth=('ashlar', .3), front='. A .', back='. . .', left='v', right='v', storey=2.9, chimneys=(), extra=(), seed=15))
    n = (10, 6, 4, 3)[l]; P = [(-11.5, -7.5), (-11.5, 9.5), (11.5, 9.5), (11.5, -7.5)]                      # the crest; the foot lies 4.5 m to either side
    O, I = [(-16, -7.5), (-16, 14), (16, 14), (16, -7.5)], [(-8.2, -7.5), (-8.2, 6.2), (8.2, 6.2), (8.2, -7.5)]; h = 3.4
    for a in range(3):
        for t0, t1 in ((i / 3, (i + 1) / 3) for i in range(3)) if l == 0 else ((0, 1),):
            q = lambda W, t, z: (W[a][0] + (W[a + 1][0] - W[a][0]) * t, W[a][1] + (W[a + 1][1] - W[a][1]) * t, z)
            for A, B, za, zb in ((O, P, -.1, h), (P, I, h, -.1)): f = [q(A, t0, za), q(A, t1, za), q(B, t1, zb), q(B, t0, zb)]; m.poly(f[::-1], 'dirt', (.56, .68, .33), plain=l > 2)
    for s in (0, 3): f = [(*O[s], -.1), (*P[s], h), (*I[s], -.1)]; m.poly(f if s else f[::-1], 'dirt', (.5, .6, .3), plain=l > 2)
    if l < 2: [m.beam((x, -5.6, 0), (x, -5.6, 7.5), .10, .10, 'flat', STEEL, ends=False) for x in (-7, 7)]        # lightning rods
    return m.shadow(rays=14 if l < 2 else 6)
def wash(l):                                                            # tank wash: a basin of concrete one drives through, 28 x 7
    m = Mesh(1); m.coarse = l > 1; C = ('plaster', (.60, .59, .56)); k = dict(plain=l > 2)
    for s in (-1, 1): m.box(-14, min(s * 3.0, s * 3.5), -1.4, 14, max(s * 3.0, s * 3.5), .35, *C, **k)
    m.poly([(-9, -3, .07), (9, -3, .07), (9, 3, .07), (-9, 3, .07)], 'flat', (.045, .055, .05), **k)        # the land is level here, so the water stands as high as it
    for s in (-1, 1): q = [(s * 14, -3, .10), (s * 14, 3, .10), (s * 8.6, 3, .05), (s * 8.6, -3, .05)]; m.poly(q if s > 0 else q[::-1], *C, **k)
    if l < 2: [m.beam((x, 3.25, .3), (x, 3.25, 1.5), .06, .06, 'flat', STEEL, ends=False) for x in np.linspace(-12, 12, 7)]; m.beam((-12, 3.25, 1.45), (12, 3.25, 1.45), .05, .05, 'flat', STEEL, ends=False); m.box(-10, 4.4, -.3, -7.4, 6.8, 2.6, 'brick', .9, top='felt')
    return m.shadow(rays=10)
def ramp_(l):                                                           # loading ramp beside a siding: 40 x 6 x 1.1, a slope at each end; the track runs along its -y side
    m = Mesh(1); m.coarse = l > 1; k = dict(plain=l > 2); C = ('ashlar', .92)
    m.box(-20, -3, -1, 20, 3, 1.1, *C, top='dirt', **k)
    for s in (-1, 1):
        q = [(s * 20, -3, 1.1), (s * 32, -3, .02), (s * 32, 3, .02), (s * 20, 3, 1.1)]; m.poly(q if s > 0 else q[::-1], 'dirt', 1.0, **k)
        for y in (-3, 3): q = [(s * 20, y, -.5), (s * 32, y, -.5), (s * 32, y, .02), (s * 20, y, 1.1)]; m.poly(q if (s > 0) == (y < 0) else q[::-1], *C, **k)
    if l < 2: m.box(-20, -3.05, .95, 20, -2.7, 1.12, 'boards', .7); [m.box(x - .15, 2.6, 1.1, x + .15, 2.9, 1.6, 'boards', .6) for x in np.linspace(-18, 18, 7)]
    return m.shadow(rays=10)
def wall(L):                                                            # brick between piers, 2.4 m
    def f(l):
        m = Mesh(1); m.coarse = l > 1; k = dict(plain=l > 2); m.box(-L / 2, -.14, -.6, L / 2, .14, 2.2, 'brick', .92, **k)
        if l < 3: n = round(L / 5) if l < 2 else 1; [m.box(x - .27, -.27, -.6, x + .27, .27, 2.5, 'brick', .88, top='ashlar') for x in np.linspace(-L / 2, L / 2, n + 1)]
        if l < 2: m.box(-L / 2, -.22, 2.2, L / 2, .22, 2.32, 'ashlar', .95, bottom=True)
        return m.shadow(rays=8)
    return f
def wallcorner(l):                                                      # two pieces of 4 m that meet in a pier at the origin: one along +x, one along +y
    m = Mesh(1); m.coarse = l > 1; k = dict(plain=l > 2); m.box(0, -.14, -.6, 4, .14, 2.2, 'brick', .92, **k); m.box(-.14, 0, -.6, .14, 4, 2.2, 'brick', .92, **k); m.box(-.32, -.32, -.6, .32, .32, 2.7, 'brick', .88, top='ashlar', **k)
    if l < 2: m.box(0, -.22, 2.2, 4, .22, 2.32, 'ashlar', .95, bottom=True); m.box(-.22, 0, 2.2, .22, 4, 2.32, 'ashlar', .95, bottom=True)
    return m.shadow(rays=8)
def railing(l):                                                         # iron fence on a low wall, 25 m: French barracks, and fronts to a street
    m = Mesh(1); m.coarse = l > 1; m.box(-12.5, -.2, -.5, 12.5, .2, .55, 'ashlar', .95, plain=l > 2)
    if l == 3: return m
    [m.box(x - .3, -.3, -.5, x + .3, .3, 2.7, 'ashlar', .95) for x in ((-12.5, -4.2, 4.2, 12.5) if l < 2 else (-12.5, 12.5))]; [m.beam((-12.5, 0, z), (12.5, 0, z), .05, .06, 'flat', (.03, .035, .03), ends=False) for z in ((.8, 2.1) if l < 2 else (1.4,))]
    if l < 2: n = 76 if l == 0 else 25; [m.beam((x, 0, .55), (x, 0, 2.4), (.03, .06)[l], (.03, .06)[l], 'flat', (.03, .035, .03), ends=False) for x in np.linspace(-12.3, 12.3, n)]
    return m.shadow(rays=6)
def horserail(l):                                                       # where the horses are groomed: 20 m
    m = Mesh(0); m.coarse = l > 1; [m.pole((x, 0, -.5), (x, 0, 1.25), .10, .09, 6 if l < 2 else 4, 'boards', .8) for x in np.linspace(-10, 10, 8 if l < 2 else 3)]; m.beam((-10.2, 0, 1.15), (10.2, 0, 1.15), .10, .12, 'boards', .75)
    if l < 3: m.poly([(-10.5, -2.2, .02), (10.5, -2.2, .02), (10.5, 2.2, .02), (-10.5, 2.2, .02)], 'dirt', .7)
    return m.shadow(rays=8)
def heap_(mat, tint, R, H, seed, pen=None):
    def f(l):
        m = Mesh(0); m.coarse = l > 1; mound(m, l, [(R, -.1), (R * .86, H * .45), (R * .5, H * .85), (R * .12, H), (.02, H * 1.04)], 12, mat, tint, seed, .09, 1.35)
        if pen and l < 3: w, d = R * 1.5, R * 1.15; m.box(-w, d - .3, -.4, w, d, pen, 'boards', .55); [m.box(min(s * w, s * (w - .25)), -d * .5, -.4, max(s * w, s * (w - .25)), d, pen, 'boards', .5) for s in (-1, 1)]
        return m.shadow(rays=8)
    return f
def bikes(l):                                                           # a roof on posts over a rack, 12 x 2.6, some bicycles in it
    m = Mesh(0); m.coarse = l > 1; m.poly([(-6.2, -1.4, 2.3), (6.2, -1.4, 2.3), (6.2, 1.4, 2.0), (-6.2, 1.4, 2.0)], 'felt', 1.0, plain=l > 2); m.poly([(6.2, -1.4, 2.24), (-6.2, -1.4, 2.24), (-6.2, 1.4, 1.94), (6.2, 1.4, 1.94)], 'boards', .5, plain=l > 2)
    [m.box(x - .06, .95, -.4, x + .06, 1.07, 2.05, 'boards', .7, top=False) for x in ((-6, -2, 2, 6) if l < 2 else (-6, 6))]
    if l < 2:
        m.beam((-6, .3, .5), (6, .3, .5), .05, .05, 'flat', STEEL, ends=False); r = random.Random(5); K = ('flat', (.03, .03, .032))
        for x in np.arange(-5.6, 5.8, .55 if l == 0 else 1.1):
            if r.random() < .3: continue
            for y in (-.85, .25):                                       # two wheels, a frame, handlebars
                n = 9 if l == 0 else 5; c = [(x, y + .34 * math.cos(6.2832 * i / n), .34 + .34 * math.sin(6.2832 * i / n)) for i in range(n)]; [m.beam(c[i], c[(i + 1) % n], .035, .035, *K, ends=False) for i in range(n)]
            [m.beam(a, b, .035, .035, *K, ends=False) for a, b in (((x, .25, .34), (x, .1, .95)), ((x, .1, .85), (x, -.5, .8)), ((x, -.5, .85), (x, -.3, .3)), ((x, -.3, .3), (x, .15, .75)), ((x, -.85, .34), (x, -.5, .8)), ((x - .25, .08, .98), (x + .25, .08, .98)))]
    return m.shadow(rays=8)
LIME, YEL, PINK, OCHR = (.95, .92, .84), (1.02, .88, .60), .92, (.98, .86, .66)
def longhouse(L, D, H, st, n, floors, wall, roof, pitch, wings, seed, cell='T', ends=HIP(52), mans=None):
    """A long barracks house whose middle and ends stand out a little."""
    q = house_(L, D, H, st, n, floors, c=cell, pitch=pitch, ends=ends, wall=wall, roof=roof, dormers=0, extra=(('bands', tuple(st * i - .1 for i in range(1, floors)), 'plaster' if wall[0] != 'brick' else 'brick', dim(wall[1], .92), .20),))
    def f(l, ruin=False):
        m = q(l, ruin)
        if ruin: return m
        for x, w in wings:
            m.box(x - w / 2, -D / 2 - 1.2, -1.5, x + w / 2, -D / 2 + .2, H + .5, *wall, sides='flr', top=roof[0], plain=l > 2); h = House(m, l, w, 0, H, *wall, x, -D / 2 - 1.2)
            if l < 3: [h.cell('f', u, .1 if i == 0 and u == 0 else 1.0 + st * i, 1.1 if i or u else 1.7, 1.75 if i or u else 2.6, 'tall' if i or u else 'doorp', 2) for i in range(floors) for u in ((-w * .3, 0, w * .3) if l < 2 or i == 0 else (0,))]
        return m
    return f
P1 = ('plaster', LIME, 1)
HOUSES = {
 'Barracks_French': [longhouse(72, 15, 11.4, 3.7, 23, 3, P1, ('slate', .98), 42, ((-32, 8), (0, 9), (32, 8)), 71, ends=HIP(50)), longhouse(36, 13, 10.6, 3.5, 11, 3, P1, ('slate', .98), 44, ((0, 8),), 72, ends=HIP(50)), longhouse(46, 14, 7.4, 3.6, 15, 2, ('plaster', YEL, 1), ('plain', .92), 34, ((0, 9),), 73)],
 'Barracks_Russian': [longhouse(74, 17, 12.2, 3.9, 21, 3, ('brick', PINK, 0), ('sheet', (.72, .84, .76)), 24, ((-32, 9), (0, 10), (32, 9)), 74, ends=HIP(28)), longhouse(48, 15, 8.4, 4.0, 13, 2, ('plaster', OCHR, 1), ('sheet', (.88, .60, .54)), 24, ((0, 12),), 75, ends=HIP(28))],
 'Barracks_Czech': [longhouse(64, 15, 11.0, 3.5, 21, 3, ('plaster', (1.0, .93, .78), 1), ('plain', .95), 30, ((0, 10),), 76, cell='w', ends=HIP(32)), longhouse(42, 14, 10.6, 3.4, 14, 3, ('plaster', (.98, .97, .92), 1), ('plain', .92), 28, ((-14, 7), (14, 7)), 77, cell='w', ends=HIP(32))]}
R_ = {'BarracksKitchen': kitchen, 'AmmoShed': ammo}
from yard import mound
MODELS = {f'{k}_{i + 1}': f for k, v in HOUSES.items() for i, f in enumerate(v)} | {f'{k}_Ruin_{i + 1}': (lambda l, f=f: f(l, True)) for k, v in HOUSES.items() for i, f in enumerate(v)} | {f'{k}_1': f for k, f in R_.items()} | {f'{k}_Ruin_1': (lambda l, f=f: f(l, True)) for k, f in R_.items()} | {
 'RangeBank_1': sidebank, 'RangeStand_1': stand, 'TankWash_1': wash, 'RailRamp_1': ramp_, 'BarracksWall_1': wall(25), 'BarracksWall_2': wall(10), 'BarracksCorner_1': wallcorner, 'BarracksFence_1': railing, 'HorseRail_1': horserail,
 'DungHeap_1': heap_('thatch', (.42, .36, .24), 2.6, 1.5, 21, .9), 'CoalHeap_1': heap_('dirt', (.10, .095, .09), 3.0, 1.9, 22, 1.5), 'BicycleStand_1': bikes}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int(n in ('BarracksFence_1', 'HorseRail_1', 'BicycleStand_1', 'RangeStand_1')), kind='big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('garrison', build().values(), 'big')

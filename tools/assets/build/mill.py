# Works of towns and suburbs, 50 x 28 m, the street towards -y: mills of several storeys, halls under saw-tooth roofs, gabled workshops, a plant of the thirties. Lodz, Wola and Praga, the Ruhr, Berlin's Wedding.
# They take the map's kind Factory, everywhere: Factory_Works_1 to 5 (data/map/plants.tsv).
# Sources: general knowledge of such works of 1870 to 1939: red brick, windows with flat arches in bays of 3 to 4 m, storeys of 4 to 5 m, a tower for stairs and the water tank, boiler house with a chimney of 30 to 45 m, saw-tooth halls in bays of 7 to 8 m
#   with glass towards the north. Guessed: all measures.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from city import *
def saw(m, l, x0, x1, y0, y1, H, bays, wall=('brick', .92)):            # each tooth runs along x, its glass towards +y
    k = dict(plain=l > 2); bays = 2 if l == 3 else bays; w = (y1 - y0) / bays; rise = w * (.33 if l == 3 else .48); mat, tint = wall
    for q in ([(x0, y0, -1), (x1, y0, -1), (x1, y0, H), (x0, y0, H)], [(x1, y1, -1), (x0, y1, -1), (x0, y1, H), (x1, y1, H)]): m.poly(q, mat, tint, 0, **k)
    for i in range(bays):
        a, b = y0 + i * w, y0 + (i + 1) * w
        m.poly([(x0, a, H), (x1, a, H), (x1, b - .5, H + rise), (x0, b - .5, H + rise)], 'felt', .95, 0, **k)
        m.poly([(x1, b, H), (x0, b, H), (x0, b - .5, H + rise), (x1, b - .5, H + rise)], 'flat', (.16, .20, .23), 0, **k)
        m.poly([(x1, a, -1), (x1, b, -1), (x1, b, H), (x1, b - .5, H + rise), (x1, a, H)], mat, tint, 0, **k); m.poly([(x0, b, -1), (x0, a, -1), (x0, a, H), (x0, b - .5, H + rise), (x0, b, H)], mat, tint, 0, **k)
        if l == 0: n = round((x1 - x0) / 2.4); [m.beam((x0 + (x1 - x0) * j / n, b + .03, H + .05), (x0 + (x1 - x0) * j / n, b - .47, H + rise), .07, .07, 'flat', (.30, .31, .30), ends=False) for j in range(1, n)]
        if l < 3:
            for x, al in ((x1 + .05, (0, 1, 0)), (x0 - .05, (0, -1, 0))): m.cell((x, (a + b) / 2 - al[1] * 1.0, 1.3), al, (0, 0, 1), 2.0, 2.4, 'shop')
def stackpole(m, l, x, y, h, r=1.5):
    m.box(x - r * 1.5, y - r * 1.5, -1, x + r * 1.5, y + r * 1.5, 4.0, 'brick', .8, plain=l > 2); m.pole((x, y, 4), (x, y, h), r, r * .62, (14, 9, 6, 4)[l], 'brick', (.82, .74, .70), cap=False)
    if l < 2: m.pole((x, y, h - 1.4), (x, y, h), r * .74, r * .74, (14, 9)[l], 'brick', .6, cap=False); m.pole((x, y, h - .3), (x, y, h - .25), r * .7, r * .7, (14, 9)[l], 'flat', .02)
def block(m, l, x0, x1, y0, y1, st, n, bays, wall=.95, roof=(FE, .95), pitch=14, first=None, cell='T', back=None, ends_='T T T'):
    """A building of n storeys with rows of like windows."""
    L, Dp = x1 - x0, y1 - y0; row = ' '.join([cell] * bays); f = first or row
    with Bare(): o = dwelling(l, page=1, size=(L, Dp, st * n + .6), pitch=pitch, over=(.25, .15), wall=pl(wall), roof=roof, plinth=('ashlar', .4), front=rows(f, row, n), back=rows(back or row, row, n), left=rows(ends_, ends_, n), right=rows(ends_, ends_, n), storey=st, sill=1.1, chimneys=(), extra=(('cornice', tuple(st * i for i in range(1, n)), 'brick' if isinstance(wall, float) else 'plaster', .85, .10, .22),), seed=int(L + n))
    m.put(o, 0, ((x0 + x1) / 2, (y0 + y1) / 2, 0))
def tower(m, l, x0, x1, y0, y1, H, wall=.92):
    k = dict(plain=l > 2); mat, t, a = pl(wall); m.box(x0, y0, -1, x1, y1, H, mat, t, a, top='felt', **k)
    if l < 2: m.box(x0 - .25, y0 - .25, H - .9, x1 + .25, y1 + .25, H - .4, mat, dim(t, .9), a, bottom=True)
    if l < 3: [m.cell(((x0 + x1) / 2 - .55, y0 - .05, z), (1, 0, 0), (0, 0, 1), 1.1, 1.9, 'tall') for z in np.arange(2.0, H - 3, 4.2)]
def yard_(m, l, x0, x1, y0, y1, seed):                                  # setts and crates
    if l > 2: return
    m.poly([(x0, y0, .04), (x1, y0, .04), (x1, y1, .04), (x0, y1, .04)], 'rubble', (.55, .52, .49))
    if l: return
    r = random.Random(seed)
    for i in range(7): s = r.uniform(.5, 1.0); m.box(-s, -s * .8, 0, s, s * .8, s * 1.4, 'boards', r.uniform(.6, 1.0), turn=r.uniform(0, 3), at=(r.uniform(x0 + 2, x1 - 2), r.uniform(y0 + 2, y1 - 2), 0))
def wrap(f, bodies):
    def g(l): m = Mesh(1); m.coarse = l > 1; f(m, l); m.shadow(rays=(22, 14, 8, 6)[l], reach=5.0, strength=.55); return m
    g.bodies = bodies; return g
def w1(m, l):                                                           # office to the street, saw-tooth hall behind it, chimney at its side
    block(m, l, -25, 11, -14, -5, 4.0, 2, 11, .95, first='P T T T A T T T T T T'); saw(m, l, -25, 17, -5, 14, 5.6, 3); stackpole(m, l, 21.6, 9.5, 38); m.box(17, 2, -1, 25, 6, 6.0, 'brick', .85, top='felt', plain=l > 2); yard_(m, l, 11, 25, -14, 2, 1)
def w2(m, l):                                                           # a spinning mill
    block(m, l, -25, 19, -14, 2, 4.4, 4, 13, .98, first='T T T T T T A T T T T T T'); tower(m, l, 19, 25, -13, -5, 25.5); block(m, l, -16, 6, 4.5, 14, 5.2, 1, 5, .88, first='T T A T T'); stackpole(m, l, 12.5, 9.5, 44, 1.7); yard_(m, l, 6, 25, 2, 14, 2)
def w3(m, l):                                                           # three workshops side by side, gables to the street
    for i in range(3):
        x = -17.5 + 15 * i
        with Bare(): o = dwelling(l, page=1, size=(27.4, 14.6, 6.2), pitch=30, over=(.1, .1), wall=pl(.94 - .03 * i), roof=(FE, 1.0 - .06 * i), left='T A T', right='T T T', front='T T T T T T' if i == 2 else '', back='T T T T T T' if i == 0 else '', storey=6, sill=1.4, chimneys=(), extra=(('firewall', .5),))
        m.put(o, math.pi / 2, (x, 0, 0))
        if l < 3: m.box(x - 1.6, -9, 9.0, x + 1.6, 9, 11.2, 'flat', (.18, .22, .25), top='felt')     # lanterns along the ridge
def w4(m, l):                                                           # workshops round a yard, a water tank on legs
    block(m, l, -25, -14, -14, 14, 3.8, 2, 3, .90, roof=(SH, .85), first='T A T'); block(m, l, -14, 14, 5, 14, 3.8, 3, 9, .95); saw(m, l, 14, 25, -14, 14, 5.0, 4, ('brick', .86)); yard_(m, l, -14, 14, -14, 5, 4)
    if l < 3: m.box(-14, -14, -1, -3, -13.7, 2.6, 'brick', .82); m.box(3, -14, -1, 14, -13.7, 2.6, 'brick', .82); [m.beam((8 + a, -4 + b, 0), (8 + a * .7, -4 + b * .7, 12), .3, .3, 'flat', (.12, .11, .10), ends=False) for a in (-2, 2) for b in (-2, 2)]
    m.pole((8, -4, 12), (8, -4, 16), 2.7, 2.7, (14, 9, 6, 4)[l], 'flat', (.20, .15, .12)); stackpole(m, l, -9.5, 1.0, 30, 1.2)
def w5(m, l):                                                           # of the thirties: plaster, bands of windows, a hall under a low vault
    block(m, l, -25, 25, -14, -3, 4.2, 3, 17, (1.0, .98, .92), roof=(FE, .9), pitch=3, first='T T T T T T A T T A T T T T T T T'); tower(m, l, -4, 2, -14.6, -8, 18.5, (.92, .90, .84))
    n = (8, 6, 4, 2)[l]; H, R = 6.0, 3.4; q = [(-3 + 17 * i / n, H + R * math.sin(math.pi * i / n)) for i in range(n + 1)]; k = dict(plain=l > 2)
    m.box(-22, -3, -1, 22, 14, H, 'plaster', (.86, .84, .78), .5, top=False, **k)
    for (a, za), (b, zb) in zip(q, q[1:]): m.poly([(-22, a, za), (22, a, za), (22, b, zb), (-22, b, zb)], 'felt', .92, 0, **k)
    for x, s in ((22, 1), (-22, -1)): p = [(x, a, z) for a, z in q]; m.poly(p if s < 0 else p[::-1], 'plaster', (.86, .84, .78), .5, **k)
    if l < 3: [m.cell((x, 14.05, 1.6), (-1, 0, 0), (0, 0, 1), 3.0, 3.2, 'shop') for x in np.arange(-16, 21, 5.0)]
MODELS = {'Factory_Works_1': wrap(w1, [(-25, 11, -14, -5, 8.6, 2), (-25, 17, -5, 14, 6.5, 1)]), 'Factory_Works_2': wrap(w2, [(-25, 19, -14, 2, 18.2, 4), (-16, 6, 4.5, 14, 5.8, 1)]), 'Factory_Works_3': wrap(w3, [(-24.8, 19.8, -13.7, 13.7, 6.4, 1)]),
          'Factory_Works_4': wrap(w4, [(-14, 14, 5, 14, 12, 3), (-25, -14, -14, 14, 8.2, 2), (14, 25, -14, 14, 5.4, 1)]), 'Factory_Works_5': wrap(w5, [(-25, 25, -14, -3, 13.2, 3), (-22, 22, -3, 14, 6.4, 1)])}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=1, kind='big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('mill', build().values(), 'big')

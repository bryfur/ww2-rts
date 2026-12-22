"""Horse-drawn wagons of 1939, in the armies' colours. A marching infantry division is mostly these.
Germany: Hf. 1, the light field wagon with a wooden box (about 610 kg, 750 kg of load, two horses), and Hf. 7, the heavy steel one on tyres (1080 kg, two horses, then four).
Poland: the army's wagon for a pair, the two-wheeled biedka for one horse, the peasants' ladder wagon, and the taczanka.
Weights: from the literature on German field wagons as I remember it, not looked up. Measures below are read off photographs beside men and horses
(Bundesarchiv 101I-127-0353-06, 101I-318-0071-16A; the wagon park at Skibotn), so all are guesses within some 5 cm.
Harness (agreed with a-men): a pair stands with the middle of its backs 3.0 m before the middle of the wagon, 0.42 m to each side; the traces of a horse end
1.15 m behind that and 0.33 m to each side, 0.88 m high. swing_1, swing_2 are the middles of the swingletrees, pole is its tip."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
import mats, check

SIDE, TRACE, HIGH = .42, 1.15, .88                              # of a draught horse


def swingletrees(g, h, x, z, wood='woodpaint', iron='steel', bar=-.17):
    """The bar across the pole and two swingletrees at x, where the traces end."""
    h.beam((x + bar, -SIDE - .20, z - .02), (x + bar, SIDE + .20, z - .02), .05, .075, wood)
    for s in (-1, 1):
        h.tube((x, s * SIDE - .36, z), (x, s * SIDE + .36, z), .024, wood, n=5)
        h.beam((x + bar, s * SIDE, z), (x, s * SIDE, z), .02, .02, iron)
        for q in (-1, 1): h.box(x - .028, x + .028, s * SIDE + q * .33 - .015, s * SIDE + q * .33 + .015, z - .03, z + .03, iron)
        g.place(f'swing_{1 if s > 0 else 2}', (x, s * SIDE, z))


def running_gear(g, h, xf, xr, rf, rr, track, wheel, iron='steel', wood='woodpaint', bed=.80, half=.42, horses=3.0, zp=.95, brake=True):
    """Axles, bolsters, the turntable, the pole with its swingletrees, four wheels. bed: height on which the body lies."""
    for x, r in ((xf, rf), (xr, rr)):
        h.box(x - .055, x + .055, -track + .12, track - .12, r - .06, r + .055, wood)                           # axle bed
        for s in (-1, 1): h.tube((x, s * (track - .14), r), (x, s * (track + .16), r), .026, iron, n=6)
        h.box(x - .06, x + .06, -half - .04, half + .04, bed - .09, bed, wood)                                  # bolster
        for s in (-1, 1): h.box(x - .035, x + .035, s * half * .62 - .04, s * half * .62 + .04, r + .05, bed - .08, wood)
    h.ring((xf, 0, rf + (bed - .09 - rf) * .62), (0, 0, 1), .27, .035, iron, 12, wide=.03)                      # turntable
    h.beam((xr, 0, rr + .02), (xf - .02, 0, rf + .10), .08, .09, wood)                                          # reach
    zs, xs = rf + .06, horses - TRACE - .01
    for s in (-1, 1): h.beam((xf - .32, s * .22, zs), (xf + .48, s * .07, zs + .05), .05, .07, wood)            # hounds that hold the pole
    a, tip = V((xf + .10, 0, zs)), V((horses + .92, 0, zp))
    h.beam(a, tip, .085, .085, wood, .055, .055)
    h.ring(tip - V((.02, 0, 0)), (1, 0, 0), .035, .012, iron, 8, 4)
    h.sweep([tip + V(q) for q in ((-.04, .04, -.02), (-.10, .07, -.22), (-.16, .02, -.28))], .010, iron, 4)
    swingletrees(g, h, xs, HIGH - .03, wood, iron)
    zb = a.z + (tip.z - a.z) * (xs - .17 - a.x) / (tip.x - a.x)
    if HIGH - .08 - zb > .05: h.box(xs - .20, xs - .14, -.05, .05, zb, HIGH - .06, wood)
    for s in (-1, 1): g.place(f'horse_{1 if s > 0 else 2}', (horses, s * SIDE, 0))
    g.place('pole', tip)
    for n, x, r in ((1, xf, rf), (2, xr, rr)):
        w = g.part(f'wheel_l{n}', (x, track, r), 'hull')
        wheel(w, r)
        g.copy(w, f'wheel_r{n}', (x, -track, r), 180)
    if brake:
        for s in (-1, 1): h.box(xr + rr + .015, xr + rr + .075, s * track - .05, s * track + .05, rr - .10, rr + .12, 'oldwood')
        h.beam((xr + rr + .045, -track, rr - .02), (xr + rr + .045, track, rr - .02), .05, .06, wood)


def tub(h, x0, x1, z0, z1, y0, y1, mat, t=.022, lean=.05, boards=2, posts=4, floor=True, tail=0, inner='oldwood'):
    """An open box with sides that lean out: y0 half width below, y1 above; boards with gaps between, posts outside."""
    if floor: h.box(x0, x1, -y0, y0, z0, z0 + t, inner)
    with h.levels(3): h.hexa([(x0, -y0, z0), (x1, -y0, z0), (x1, y0, z0), (x0, y0, z0)], [(x0 - lean, -y1, z1), (x1 + lean, -y1, z1), (x1 + lean, y1, z1), (x0 - lean, y1, z1)], mat)
    for s in (-1, 1):
        def plank(a, c):
            ya, yc, za, zc = y0 + (y1 - y0) * a, y0 + (y1 - y0) * c, z0 + (z1 - z0) * a, z0 + (z1 - z0) * c
            lo = [(x0 - lean * a, s * ya, za), (x1 + lean * a, s * ya, za), (x1 + lean * a, s * (ya + t), za), (x0 - lean * a, s * (ya + t), za)]
            hi = [(x0 - lean * c, s * yc, zc), (x1 + lean * c, s * yc, zc), (x1 + lean * c, s * (yc + t), zc), (x0 - lean * c, s * (yc + t), zc)]
            if s < 0: lo, hi = [lo[i] for i in (3, 2, 1, 0)], [hi[i] for i in (3, 2, 1, 0)]
            h.hexa(lo, hi, mat)
        with h.levels(0, 1):
            for b in range(boards): plank(b / boards, (b + .94) / boards)
        with h.levels(2): plank(0, 1)
        for k in range(posts):
            x = x0 + .10 + (x1 - x0 - .20) * k / max(1, posts - 1)
            h.beam((x, s * (y0 + t + .018), z0 - .06), (x, s * (y1 + t + .018), z1 + .01), .045, .03, mat, up=(1, 0, 0))
    for x, q, e in ((x0, -1, tail), (x1, 1, 0)):
        zt = z1 + e
        lo = [(x, -y0, z0), (x + t * q, -y0, z0), (x + t * q, y0, z0), (x, y0, z0)]
        hi = [(x + lean * q, -y1, zt), (x + (lean + t) * q, -y1, zt), (x + (lean + t) * q, y1, zt), (x + lean * q, y1, zt)]
        if q < 0: lo, hi = [lo[i] for i in (3, 2, 1, 0)], [hi[i] for i in (3, 2, 1, 0)]
        h.hexa(lo, hi, mat)


def cloth(h, across, along, mat='canvas', closed=True, far=((2, 5), (2, 4))):
    """A canvas hung over something. across(u, w, level): the point at w (0..1, left to right) of the section at u (0..1, back to front)."""
    def draw(level):
        nx, ny = ((along * 2 - 1, 12), (along, 8), *far)[level]
        v = [across(i / (nx - 1), j / ny, level) for i in range(nx) for j in range(ny + 1)]
        n = ny + 1
        f = [(i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j, i * n + j) for i in range(nx - 1) for j in range(ny)]
        if closed: f += [list(range(n))[::-1], list(range((nx - 1) * n, nx * n))]
        return v, f
    return h.item(draw, mat, None, True)


def tilt(h, x0, x1, y, z0, z1, mat='canvas', bows=4, sag=.03, skirt=.16, square=2.6, purse=True):
    """A canvas roof on bows. y: half width where it meets the box, z0 the top of the box, z1 the ridge. square: 2 is a round arch, more is boxier."""
    def across(u, w, level):
        dip = sag if level == 0 and abs(u * (bows - 1) - round(u * (bows - 1))) > .3 else 0
        if w in (0, 1): return (x0 + (x1 - x0) * u, (1 - 2 * w) * (y + .035), z0 - skirt)
        t = (w * 1.16 - .08) * pi if level < 2 else w * pi
        t = min(pi, max(0, t))
        cy, cz = cos(t), sin(t)
        m = (abs(cy) ** square + abs(cz) ** square) ** (-1 / square)
        return (x0 + (x1 - x0) * u, cy * m * (y + .03 - dip), z0 + (z1 - z0 - dip) * cz * m)
    cloth(h, across, bows, mat)
    h_ = z1 - z0
    if purse:                                                   # drawn together before and behind, dark where it stays open
        for x, q in ((x0, -1), (x1, 1)):
            o = [(-y * .20, z0 + .02), (y * .20, z0 + .02), (y * .27, z0 + h_ * .22), (y * .20, z0 + h_ * .48), (y * .03, z0 + h_ * .66), (-y * .03, z0 + h_ * .66), (-y * .20, z0 + h_ * .48), (-y * .27, z0 + h_ * .22)]
            h.prism(o, x - .01, x + .006 * q, 'shade', 'x')
            with h.levels(0):                                   # folds that run to the drawstring
                for k in range(9):
                    a = pi * (k + .5) / 9
                    h.beam((x + .012 * q, cos(a) * y * .28, z0 + h_ * (.20 + .46 * sin(a))), (x + .004 * q, cos(a) * y * .86, z0 + h_ * (.12 + .80 * sin(a))), .035, .014, mat, .07, .010, up=(1, 0, 0))


def load(h, x0, x1, y, z, seed=1, mats_=('wood', 'canvas', 'oldwood'), layers=1):
    """Boxes and sacks in the body, not quite in line."""
    import random
    r = random.Random(seed)
    with h.levels(2, 3): h.box(x0 + .05, x1, -y * .95, y * .95, z, z + .27 * layers, mats_[0])
    was, h.shown = h.shown, (0, 1)
    for k in range(layers):
        x = x0 + .1 * k
        while x < x1 - .25 - .2 * k:
            l = r.uniform(.38, .6)
            for s in (-1, 1):
                m = r.choice(mats_)
                hh = r.uniform(.22, .34)
                if m == 'canvas': h.lathe([(0, .10), (.05, .17), (l * .8, .18), (l * .95, .09)], 8, m, at(x, s * y * .5, z + .17 + .27 * k, rz=r.uniform(-9, 9)))
                else: h.box(0, min(l, x1 - x) - .03, -y * .46, y * .46, 0, hh, m, .008, at(x, s * y * .5, z + .27 * k, rz=r.uniform(-4, 4)))
            x += l
    h.shown = was


def bench(h, x, z, y, iron='steel', back=True, mat='oldwoody', deep=.32):
    h.box(x - deep / 2, x + deep / 2, -y, y, z, z + .035, mat)
    for s in (-1, 1): h.beam((x - .02, s * y * .85, z - .22), (x, s * y * .85, z), .03, .03, iron)
    if back:
        h.beam((x - deep / 2 - .06, -y, z + .27), (x - deep / 2 - .06, y, z + .27), .025, .10, mat)
        for s in (-1, 1): h.beam((x - deep / 2 + .02, s * y * .9, z), (x - deep / 2 - .06, s * y * .9, z + .30), .025, .025, iron)


def heap(h, x0, x1, y, z, high, mat, seed=5, rough=.05, ropes=0):
    """A tarpaulin over a load, or loose hay."""
    import random
    r = random.Random(seed)
    rnd = [[(r.uniform(-1, 1), r.uniform(-1, 1)) for _ in range(20)] for _ in range(20)]
    def across(u, w, level):
        a = 1 - 2 * w
        i, j = round(u * 9), round(w * 12)
        n = rnd[i][j] if level < 2 and 0 < w < 1 else (0, 0)
        return (x0 + (x1 - x0) * u + (n[0] * rough * .5 if 0 < u < 1 else 0), a * y * (1 + .05 * n[1]), z + high * (1 - abs(a) ** 2.6) * (.55 + .45 * min(1, 5 * u, 5 * (1 - u))) + n[1] * rough)
    cloth(h, across, 5, mat, far=((4, 6), (4, 3)))
    for k in range(ropes):
        x = x0 + (x1 - x0) * (k + .7) / (ropes + .4)
        h.sweep([(x, y * a, z + high * (1 - abs(a) ** 2.6) + .02 + (.02 if abs(a) < 1 else -.12)) for a in (-1.06, -.85, -.4, 0, .4, .85, 1.06)], .010, 'rope', 4)


def stuffs(rgb, spots=None, **k):
    c = mats.coats(rgb, spots, **k)
    from common import mat
    c['woodpaint'] = lambda: mat.paint(tuple(v * .93 + .02 for v in rgb), 'woodpaint', .55, .5, .8, mud=.6, bright=(.44, .37, .28))            # worn paint on wood shows wood, not metal
    return c


def hf1(name='Wagon', cargo='tilt'):
    """Light field wagon Hf. 1: wooden box, bows and canvas; or open, with ammunition boxes; or with fodder."""
    g = Model(name, stuffs(mats.GREY))
    h = g.part('hull')
    running_gear(g, h, 1.02, -1.00, .50, .58, .76, lambda w, r: wood_wheel(w, r, .065, 'woodpaint', 12, .08, .30, four=True))
    tub(h, -1.66, 1.38, .82, 1.28, .52, .62, 'woodpaint', boards=3, posts=5)
    if cargo == 'tilt': tilt(h, -1.72, 1.02, .64, 1.30, 2.02)
    else:
        for x in (-1.5, -.55, .4): h.sweep([(x, .66 * cos(pi * k / 8), 1.28 + .60 * sin(pi * k / 8)) for k in range(9)], .013, 'wood', 4) if cargo == 'boxes' else None
        if cargo == 'boxes': load(h, -1.60, .95, .54, .86, 7, ('wood', 'wood', 'oldwood', 'canvas'), 2)
        else: heap(h, -1.72, 1.02, .70, 1.24, .62, 'straw', 8, .07, 2)
    bench(h, 1.24, 1.30, .56)
    h.box(1.40, 1.62, -.46, .46, .84, .865, 'oldwoody')                                                          # footboard
    h.hexa([(1.60, -.46, .865), (1.625, -.46, .865), (1.625, .46, .865), (1.60, .46, .865)], [(1.70, -.46, 1.08), (1.725, -.46, 1.08), (1.725, .46, 1.08), (1.70, .46, 1.08)], 'oldwoody')
    h.box(-1.98, -1.72, -.42, .42, .84, 1.06, 'canvas', .04)                                                    # fodder rack behind, with a sack
    for s in (-1, 1): h.beam((-1.68, s * .38, .82), (-2.00, s * .38, .82), .03, .04, 'steel')
    h.lathe([(0, .11), (.26, .14)], 9, 'steel', at(-.18, -.66, .52, ry=-90))                                     # bucket under the box
    h.tube((-1.2, .70, 1.10), (.5, .70, 1.10), .017, 'wood', n=5); h.box(.44, .74, .69, .71, 1.02, 1.20, 'steel') # spade
    h.lathe([(0, .05), (.03, .075), (.16, .075), (.20, .04), (.24, .03)], 8, 'steel', at(1.34, -.72, 1.12, ry=-90)); h.beam((1.34, -.62, 1.25), (1.34, -.72, 1.36), .015, .015, 'steel')       # lantern
    g.place('seat_1', (1.24, .28, 1.335)); g.place('seat_2', (1.24, -.28, 1.335))
    return g.build('vehicle')


def hf7():
    """Steel field wagon Hf. 7: a trough of pressed plate on tyres; heavy, and hated by those who had to feed its horses."""
    g = Model('WagonHf7', stuffs(mats.GREY, mats.BROWN))
    h = g.part('hull')
    running_gear(g, h, 1.10, -1.18, .42, .42, .74, lambda w, r: tyre_wheel(w, r, .16, rim=.60, holes=0, bolts=5, cap=.09, four=True), wood='paint', bed=.72, half=.40)
    x0, x1 = -1.95, 1.55                                        # side plates bend outwards over the wheels
    for s in (-1, 1):
        v = [(x, s * y, z) for x in (x0, x1) for y, z in ((.50, .74), (.52, 1.00), (.80, 1.08), (.83, 1.42))]
        f = [(i, 4 + i, 5 + i, i + 1) for i in range(3)]
        h.sheet(v, [q[::-1] for q in f] if s > 0 else f, .015, 'paint')
        for k in range(6):
            x = x0 + .12 + (x1 - x0 - .24) * k / 5
            h.beam((x, s * .815, 1.08), (x, s * .845, 1.42), .05, .02, 'paint', up=(1, 0, 0)); h.beam((x, s * .54, .76), (x, s * .56, 1.02), .045, .02, 'paint', up=(1, 0, 0))
        h.tube((x0, s * .835, 1.42), (x1, s * .835, 1.42), .017, 'paint', n=5)
        h.box(-.55, .55, s * .56, s * .76, .60, .98, 'paint2', .015)                                            # lockers between the wheels
    h.box(x0, x1, -.50, .50, .72, .75, 'paint2')
    for x, q in ((x0, -1), (x1, 1)):
        h.prism([(-.50, .74), (.50, .74), (.52, 1.0), (.80, 1.08), (.83, 1.42), (-.83, 1.42), (-.80, 1.08), (-.52, 1.0)], x, x + .018 * q, 'paint', 'x')
        for y in (-.4, 0, .4): h.box(x + .018 * q, x + .035 * q, y - .025, y + .025, .78, 1.40, 'paint')
    with h.levels(3): h.hexa([(x0, -.55, .72), (x1, -.55, .72), (x1, .55, .72), (x0, .55, .72)], [(x0, -.83, 1.42), (x1, -.83, 1.42), (x1, .83, 1.42), (x0, .83, 1.42)], 'paint')
    tilt(h, x0 + .02, .98, .82, 1.42, 1.92, bows=5, skirt=.08, square=3.4)
    bench(h, 1.32, 1.30, .60)
    h.box(1.57, 1.78, -.50, .50, .90, .915, 'paint2'); h.box(1.70, 1.715, -.50, .50, .90, 1.10, 'paint2')
    h.beam((x0, 0, .66), (x0 - .18, 0, .66), .07, .07, 'steel')
    g.place('seat_1', (1.32, .28, 1.335)); g.place('seat_2', (1.32, -.28, 1.335))
    return g.build('vehicle')


def polish(name='WagonPolish', cargo='tarp'):
    """The Polish army's wagon for two horses, boards painted olive; its load under a tarpaulin, or open."""
    g = Model(name, stuffs(mats.POLISH))
    h = g.part('hull')
    running_gear(g, h, .98, -.98, .48, .55, .74, lambda w, r: wood_wheel(w, r, .055, 'woodpaint', 12, .075, .28, four=True))
    tub(h, -1.60, 1.34, .78, 1.22, .48, .60, 'woodpaint', boards=2, posts=4)
    if cargo == 'tarp': heap(h, -1.62, .98, .62, 1.18, .36, 'canvas', 5, .045, 4)
    elif cargo == 'boxes': load(h, -1.56, .95, .52, .82, 11, ('wood', 'canvas', 'canvas', 'oldwood'), 2)
    else: heap(h, -1.70, .98, .74, 1.16, .70, 'straw', 9, .08, 2)
    bench(h, 1.18, 1.25, .54, back=False)
    h.box(1.36, 1.62, -.44, .44, .82, .845, 'oldwoody')
    for s in (-1, 1): h.beam((-1.62, s * .40, .80), (-1.92, s * .40, .84), .03, .04, 'steel')
    h.box(-1.94, -1.66, -.44, .44, .84, 1.02, 'straw', .05)
    g.place('seat_1', (1.18, .26, 1.285)); g.place('seat_2', (1.18, -.26, 1.285))
    return g.build('vehicle')


def peasant(name='PeasantCart', cargo='straw'):
    """Ladder wagon of a Polish farm: two ladders leaning out over the wheels, bare grey wood. Also what refugees drove, with all they had."""
    g = Model(name, stuffs((.52, .46, .38)))
    g.materials['woodpaint'] = g.materials['oldwood']
    h = g.part('hull')
    running_gear(g, h, 1.00, -1.00, .42, .50, .70, lambda w, r: wood_wheel(w, r, .055, 'oldwood', 10, .08, .30, felloe=.07, four=True), bed=.70, half=.34, wood='oldwood', brake=False)
    h.box(-1.75, 1.55, -.30, .30, .70, .725, 'oldwood')
    for s in (-1, 1):
        lo, hi = lambda x: V((x, s * .32, .74)), lambda x: V((x, s * .72, 1.38))
        h.tube(lo(-1.80), lo(1.62), .032, 'oldwood', n=5); h.tube(hi(-1.95), hi(1.72), .032, 'oldwood', .026, n=5)
        for k in range(12):
            x = -1.70 + 3.2 * k / 11
            h.beam(lo(x), hi(x + x * .04), .03, .022, 'oldwood', up=(1, 0, 0))
        for x in (-1.0, 1.0): h.beam((x, s * .72, .50 if x < 0 else .44), (x, s * .70, 1.34), .035, .035, 'oldwood')   # stays from the axle ends
        h.sheet([(-1.72, s * .35, .75), (1.50, s * .35, .75), (1.50, s * .52, 1.02), (-1.72, s * .52, 1.02)], [(0, 1, 2, 3) if s < 0 else (3, 2, 1, 0)], .015, 'oldwood')
    if cargo == 'straw':
        heap(h, -1.72, 1.45, .50, .96, .22, 'straw', 3, .05)
        h.lathe([(0, .10), (.05, .17), (.62, .18), (.72, .08)], 8, 'canvas', at(-1.3, .10, 1.28, rz=12)); h.box(-.60, -.05, -.42, .02, 1.12, 1.44, 'wood', .01)
    elif cargo == 'hay': heap(h, -1.95, 1.05, .95, 1.10, 1.20, 'straw', 4, .10, 2)
    else:                                                       # a household on the run
        heap(h, -1.72, 1.45, .50, .90, .18, 'straw', 3, .04)
        h.box(-1.55, -.75, -.36, .30, 1.05, 1.50, 'wood', .02); h.box(-1.60, -.70, -.40, .34, 1.50, 1.70, 'linen', .07)
        h.box(-.62, -.05, -.45, .45, 1.05, 1.42, 'chest', .02); h.lathe([(0, .10), (.05, .20), (.55, .22), (.68, .10)], 8, 'blanket', at(-.40, -.35, 1.60, rz=88))
        h.lathe([(0, .13), (.04, .20), (.34, .20), (.40, .12)], 9, 'steel', at(.30, .24, 1.05, ry=-90))
        for s in (0, 1): h.box(.10, .14, -.42 + .32 * s, -.38 + .32 * s, 1.05, 1.95, 'wood'); h.box(.10, .50, -.42, -.06, 1.45, 1.49, 'wood') if s else None        # a chair
    h.box(1.00, 1.30, -.50, .50, 1.14, 1.18, 'oldwoody')
    g.materials.update(linen=lambda: mats.mat.cloth((.74, .71, .64), 'linen'), blanket=lambda: mats.mat.cloth((.46, .22, .19), 'blanket'), chest=lambda: mats.mat.wood((.33, .36, .30), 'chest'))
    g.place('seat_1', (1.15, .15, 1.18)); g.place('seat_2', (.75, .25, 1.15))
    return g.build('vehicle')


def biedka():
    """Two-wheeled cart for one horse between shafts: ammunition and machine guns of the Polish infantry."""
    g = Model('Biedka', stuffs(mats.POLISH))
    h = g.part('hull')
    R, X = .58, 2.35                                            # X: the middle of the horse
    h.box(-.055, .055, -.52, .52, R - .06, R + .06, 'woodpaint')
    for s in (-1, 1):
        h.tube((0, s * .50, R), (0, s * .86, R), .026, 'steel', n=6)
        h.box(-.45, .45, s * .44 - .03, s * .44 + .03, R + .04, R + .10, 'steel', .01)                           # spring
        h.sweep([(-.85, s * .46, R + .13), (.80, s * .46, R + .13), (1.30, s * .42, R + .20), (2.1, s * .40, 1.00), (X + .85, s * .37, 1.08)], [.038, .038, .036, .032, .026], 'woodpaint', 6)
        g.place(f'shaft_{1 if s > 0 else 2}', (X + .85, s * .37, 1.08))
    h.tube((X - TRACE - .01, -.36, HIGH - .03), (X - TRACE - .01, .36, HIGH - .03), .024, 'woodpaint', n=5); g.place('swing_1', (X - TRACE - .01, 0, HIGH - .03))
    tub(h, -.82, .82, R + .17, 1.16, .52, .55, 'woodpaint', boards=2, posts=3, lean=.02)
    load(h, -.78, .80, .50, R + .19, 4, ('wood', 'wood', 'canvas'), 2)
    h.beam((-.60, 0, R + .05), (-.72, 0, .10), .04, .04, 'woodpaint')
    w = g.part('wheel_l1', (0, .70, R), 'hull'); wood_wheel(w, R, .055, 'woodpaint', 12, .08, .28); g.copy(w, 'wheel_r1', (0, -.70, R), 180)
    g.place('horse_1', (X, 0, 0)); g.place('seat_1', (.6, .25, 1.16))
    return g.build()


def taczanka():
    """Taczanka wz. 36: a light sprung cart with a Browning wz. 30 on its rear, firing backwards. Measures guessed from photographs."""
    g = Model('PolishCart', stuffs(mats.POLISH_SAND, [(mats.POLISH, .40, 1.9), (mats.POLISH_BROWN, .30, 1.9)]))
    h = g.part('hull')
    running_gear(g, h, .95, -.90, .44, .50, .72, lambda w, r: tyre_wheel(w, r, .115, rim=.74, holes=8, cap=.08, four=True), wood='paint', bed=.66, half=.36, brake=False)
    h.box(-1.55, 1.35, -.46, .46, .66, .69, 'paint2')           # low body: open in the middle, seat in front, platform behind
    for s in (-1, 1):
        h.prism([(-1.55, .68), (1.38, .68), (1.50, 1.02), (.62, 1.02), (.50, .88), (-.75, .88), (-.88, .98), (-1.55, .98)], s * .46, s * .48, 'paint')
        h.sheet([(-1.42, s * .50, .90), (-1.12, s * .50, 1.10), (-.60, s * .50, 1.10), (-.30, s * .50, .90), (-1.42, s * .84, .88), (-1.12, s * .84, 1.08), (-.60, s * .84, 1.08), (-.30, s * .84, .88)],
                [q if s > 0 else q[::-1] for q in [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6)]], .012, 'paint')     # mudguards
        h.box(-.70, .42, s * .30, s * .45, .70, 1.0, 'wood', .008)                                                # belts in boxes
    h.hexa([(1.38, -.46, .68), (1.40, -.46, .68), (1.40, .46, .68), (1.38, .46, .68)], [(1.52, -.46, 1.08), (1.54, -.46, 1.08), (1.54, .46, 1.08), (1.52, .46, 1.08)], 'paint')
    bench(h, .98, 1.04, .44, mat='leather')
    h.box(-.62, -.28, -.42, .42, .96, 1.00, 'leather', .015)
    for a in (60, 180, 300): h.beam((-1.10, 0, 1.12), (-1.10 + .28 * cos(radians(a)), .28 * sin(radians(a)), .70), .03, .03, 'steel')
    t = g.part('turret', (-1.10, 0, .98), 'hull', turn=180, arc=[-75, 75])                                        # the gun turns a half circle over the tail
    t.lathe([(0, .10), (.05, .09), (.05, .035), (.34, .035)], 8, 'steel', at(-1.10, 0, .98, ry=-90))
    e = g.part('gun', (-1.10, 0, 1.36), 'turret', turn=180, arc=[-10, 30])
    with e.at(at(-1.10, 0, 1.36, rz=180)): browning(e)
    g.place('muzzle', (-1.93, 0, 1.40), (-1, 0, 0), 'gun'); g.place('seat_1', (.98, .22, 1.075)); g.place('seat_2', (.98, -.22, 1.075)); g.place('crew_1', (-.45, 0, .70), (-1, 0, 0)); g.place('crew_2', (-.3, .3, .70), (-1, 0, 0))
    return g.build('vehicle')


def browning(e):
    """The wz. 30 machine gun: receiver, water jacket, muzzle cone, pistol grip; pinned at the origin, firing along x."""
    e.box(-.30, .06, -.045, .045, -.03, .12, 'steel', .008)
    e.box(-.26, -.06, -.05, .05, .12, .14, 'steel'); e.box(-.20, -.04, -.10, -.04, .02, .08, 'steel')
    e.lathe([(.06, .035), (.07, .046), (.66, .046), (.68, .036), (.72, .020), (.76, .020), (.83, .030)], 10, 'steel', at(0, 0, .045))
    e.beam((-.31, 0, .06), (-.42, 0, -.04), .03, .035, 'wood'); e.box(-.10, .02, .045, .16, -.05, .08, 'paint2', .01)
    e.beam((.60, 0, .09), (.60, 0, .14), .008, .02, 'steel'); e.beam((-.18, 0, .14), (-.18, 0, .20), .03, .01, 'steel')


ALL = dict(hf1=(hf1, lambda: hf1('Wagon.1', 'boxes'), lambda: hf1('Wagon.2', 'hay')), hf7=(hf7,), polish=(polish, lambda: polish('WagonPolish.1', 'boxes'), lambda: polish('WagonPolish.2', 'hay')),
           peasant=(peasant, lambda: peasant('PeasantCart.1', 'hay'), lambda: peasant('PeasantCart.2', 'goods')), biedka=(biedka,), taczanka=(taczanka,))
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(*ALL[f])

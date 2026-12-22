"""Railway: the Polish armoured train of the "Smialy" and "Pilsudczyk" kind, a German one, the Tatra draisine, an ordinary goods engine and goods wagons.
The game's train is guns, assault wagon, engine, assault wagon, guns between two flat wagons with rails and sleepers (src/units/cast.cpp): the lengths over buffers here are the ones it reckons with
(8.8, 10.8, 9.6, 10.4 m). Gauge 1.435 m; the ground lies at z = 0 and the top of the rails at 0.15. Everything else is read off well-known photographs from memory: guesses within some 20 cm.
Polish artillery wagon: 75 mm wz. 02/26 in the forward turret, 100 mm howitzer wz. 14/19P in the after one, machine guns in the sides. Loaded profile of Europe: 3.15 m wide, 4.28 m high at most."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
import mats, check

RAIL = .15
BUFFER, FLOOR = RAIL + 1.05, RAIL + 1.22             # by the agreements of Europe's railways: buffers 0.94 to 1.065 m above the rail, a goods wagon's floor 1.2 to 1.25, its wheels 1.0 m across (remembered)
CAMO = (mats.POLISH_SAND, [(mats.POLISH, .40, 2.6), (mats.POLISH_BROWN, .30, 2.6)])


def coat(rgb, spots=None):
    c = mats.coats(rgb, spots, wear=.4, dust=.35, mud=1.1)
    c.update(coal=lambda: mats.mat.steel((.115, .115, .12), 'coal', .45, 0, .1), black=lambda: mats.mat.paint((.215, .215, .22), 'black', .6, .35, mud=1.2), smokebox=lambda: mats.mat.paint((.155, .150, .148), 'smokebox', .3, .25, .85, mud=.2),
             tyre=lambda: mats.mat.steel((.60, .60, .59), 'tyre', .35, .05, .10, .2), band=lambda: mats.mat.paint((.34, .345, .35), 'band', .5, .15, .45, mud=.2), edge=lambda: mats.mat.paint((.44, .435, .42), 'edge', .8, .2, mud=.2), redgear=lambda: mats.mat.paint((.42, .155, .125), 'redgear', .3, .55, mud=1.6),
             boards=lambda: mats.mat.boards((.40, .28, .20), 'boards', .16), oxide=lambda: mats.mat.paint((.42, .26, .20), 'oxide', .3, .4, .8, mud=1.0), grime=lambda: mats.mat.steel((.23, .21, .20), 'grime', .7, .3, .5, 1.0))
    return c


def axle_pair(g, n, x, r, parent='hull', spoked=True, mat='grime', spokes=6):
    """A pair of rail wheels: one part, turning together. The tyres are bright where they run."""
    p = g.part(f'wheel_{n}', (x, 0, RAIL + r), parent)
    p.tube((x, -.72, RAIL + r), (x, .72, RAIL + r), .07, 'steel', n=6)
    for s in (-1, 1):
        M = look((x, s * .75, RAIL + r), (x, s * 1.75, RAIL + r))
        with p.levels(0, 1): p.lathe([(-.10, 0), (-.10, r + .028), (-.07, r + .028), (-.065, r), (.065, r), (.065, r * .84), (.02, r * .80), (.02, r * .32), (.08, r * .26), (.08, 0)], 16, mat, M); p.lathe([(.067, r * .995), (.069, r * .90)], 16, 'tyre', M, caps=(0, 0))
        with p.levels(2): p.item(lambda l: plate(.06, r, 8, 0), mat, M, False)
        if spoked:
            with p.levels(0):
                for k in range(spokes): a = tau * k / spokes; p.beam(M @ V((.03, cos(a) * r * .3, sin(a) * r * .3)), M @ V((.03, cos(a) * r * .82, sin(a) * r * .82)), .05, .03, mat, up=(0, 1, 0))
    return p


def frame(h, half, z=BUFFER - .10, w=1.30, mat='paint2', two=0):
    """Sole bars, buffer beams, buffers, hooks. two: where the wheels of a two-axled wagon are, for the farthest level."""
    if two:
        with h.levels(3):
            for q in (-1, 1): h.box(q * two - .48, q * two + .48, -.9, .9, RAIL, z, 'grime')
    for s in (-1, 1):
        h.box(-half + .30, half - .30, s * .92 - .06, s * .92 + .06, z - .22, z, mat)
        for q in (-1, 1):
            h.lathe([(0, .10), (.30, .085), (.31, .055), (.50, .055), (.51, .19), (.55, .18)], 10, 'grime', look((q * (half - .55), s * .88, BUFFER), (q * half, s * .88, BUFFER)))
    for q in (-1, 1):
        h.box(q * (half - .62), q * (half - .50), -w, w, z - .22, z + .22, mat); h.beam((q * (half - .5), 0, z + .08), (q * (half - .18), 0, z + .03), .06, .07, 'steel'); h.sweep([(q * (half - .24), .02, z + .03), (q * (half - .16), .02, z - .15), (q * (half - .30), .02, z - .29)], .022, 'steel', 4)


def bogie_(h, x, r, base):
    with h.levels(3): h.box(x - base / 2 - r, x + base / 2 + r, -.95, .95, RAIL, RAIL + 2 * r, 'grime')
    for s in (-1, 1):
        h.prism([(x - base / 2 - .35, RAIL + r + .16), (x - base / 2 - .28, RAIL + r - .10), (x + base / 2 + .28, RAIL + r - .10), (x + base / 2 + .35, RAIL + r + .16), (x + .45, RAIL + r + .34), (x - .45, RAIL + r + .34)], s * .98, s * 1.06, 'grime')
        for q in (-1, 1): h.box(x + q * base / 2 - .12, x + q * base / 2 + .12, s * 1.04, s * 1.16, RAIL + r - .12, RAIL + r + .12, 'grime', .02)
        for q in (-1, 1): h.lathe([(0, .09), (.24, .09)], 7, 'steel', at(x + q * .22, s * 1.02, RAIL + r - .12, ry=-90))


def rows_of_bolts(h, x0, x1, y, zs, n, s, r=.022): h.rivets([(x0 + (x1 - x0) * k / (n - 1), y, z) for z in zs for k in range(n)], (0, s, 0), r, 'paint')


def mg_port(h, x, y, z, s):
    """A machine gun in its ball or cylinder on the side."""
    h.lathe([(0, .24), (.10, .22), (.14, .10)], 10, 'paint', look((x, y, z), (x, y + s, z))); h.tube((x, y + s * .12, z), (x, y + s * .58, z), .045, 'steel', n=7)


def gun_turret(g, name, x, z, r, h_, muzzle, cal, gunz, back=False, num='', jacket=.9):
    """An upright drum with a domed roof and one gun; back: it looks to the rear."""
    t = g.part(name, (x, 0, z), 'hull', turn=0, arc=[-135, 135]) if not back else g.part(name, (x, 0, z), 'hull', turn=180, arc=[-135, 135])
    d = -1 if back else 1
    U = at(x, 0, z, ry=-90)
    t.lathe([(0, r), (h_ - .16, r * .985), (h_ - .02, r * .93), (h_ + .06, r * .60), (h_ + .08, 0)], 20, 'paint', U)
    for q in range(16): a = tau * q / 16; t.rivets([(x + cos(a) * r, sin(a) * r, z + e) for e in (.12, h_ - .24)], (cos(a), sin(a), 0), .022, 'paint')
    t.lathe([(0, .30), (.24, .28), (.30, .16), (.31, 0)], 12, 'paint', at(x - d * r * .35, r * .30, z + h_ + .03, ry=-90)); t.box(x - d * .2 - .25, x - d * .2 + .25, -r * .62, -r * .18, z + h_ + .02, z + h_ + .09, 'paint2', .01)
    with t.at(at(x, 0, 0, rz=0 if d > 0 else 180)): t.box(r * .80, r * 1.10, -.34, .34, z + gunz - .30, z + gunz + .32, 'paint', .05); t.box(-r - .02, -r + .04, -.30, .30, z + .1, z + h_ - .25, 'paint2', .01)
    e = g.part('gun' + num, (x + d * r * .7, 0, z + gunz), name, turn=180 if back else 0, arc=[-5, 37])
    with e.at(at(x, 0, z + gunz, rz=0 if d > 0 else 180)):
        e.lathe([(r * .95, cal * 2.6), (r * 1.18, cal * 2.5), (r * 1.20, cal * 1.9), (jacket + r, cal * 1.8), (jacket + r + .03, cal * 1.55), (muzzle - .14, cal * 1.35), (muzzle - .12, cal * 1.7), (muzzle, cal * 1.6), (muzzle, cal), (muzzle - .3, cal)], 12, 'paint2', caps=(1, 0)); e.lathe([(muzzle - .28, cal * .97), (muzzle - .279, 0)], 10, 'bore', caps=(0, 0))
        e.lathe([(r * .95, cal * 1.5), (r + .75, cal * 1.5), (r + .80, cal)], 8, 'steel', at(0, 0, -cal * 3.2))
    g.place('muzzle' + num, (x + d * muzzle, 0, z + gunz), (d, 0, 0), 'gun' + num)
    return t


def guns():
    g = Model('TrainGuns', coat(*CAMO)); h = g.part('hull'); half = 5.4
    frame(h, half); r = .42
    for i, x in enumerate((-4.0, -2.6, 2.6, 4.0)): axle_pair(g, i + 1, x, r)
    for x in (-3.3, 3.3): bogie_(h, x, r, 1.4)
    # low ends under the turrets, a raised middle for the crew; plates bolted on, skirts over the wheels
    h.hexa([(-4.85, -1.46, .78), (4.85, -1.46, .78), (4.85, 1.46, .78), (-4.85, 1.46, .78)], [(-4.80, -1.42, 2.05), (4.80, -1.42, 2.05), (4.80, 1.42, 2.05), (-4.80, 1.42, 2.05)], 'paint', .03)
    h.hexa([(-1.75, -1.42, 2.03), (1.75, -1.42, 2.03), (1.75, 1.42, 2.03), (-1.75, 1.42, 2.03)], [(-1.65, -1.12, 3.02), (1.65, -1.12, 3.02), (1.65, 1.12, 3.02), (-1.65, 1.12, 3.02)], 'paint', .03)
    for s in (-1, 1):
        for x in (-4.0, -2.6, 2.6, 4.0): h.box(x - .55, x + .55, s * 1.44, s * 1.475, .48, .82, 'paint', .01)
        rows_of_bolts(h, -4.6, 4.6, s * 1.45, (.90, 1.92), 17, s); mg_port(h, -.95, s * 1.38, 2.35, s); mg_port(h, .95, s * 1.38, 2.35, s)
        h.box(-.42, .42, s * 1.44, s * 1.47, .92, 1.88, 'paint2', .012); h.box(-.06, .06, s * 1.47, s * 1.50, 1.36, 1.40, 'steel'); h.sweep([(.55, s * 1.46, 1.0), (.56, s * 1.54, 1.02), (.56, s * 1.54, 1.75), (.55, s * 1.46, 1.77)], .014, 'steel', 4)
        for x in (-3.4, 3.4): h.box(x - .30, x + .30, s * 1.445, s * 1.46, 1.50, 1.62, 'bore')
    h.lathe([(0, .56), (.40, .52), (.52, .30), (.53, 0)], 14, 'paint', at(0, 0, 3.0, ry=-90)); h.box(.46, .56, -.16, .16, 3.18, 3.28, 'bore')
    for x in (-1.1, 1.1): h.box(x - .28, x + .28, -.32, .32, 3.02, 3.07, 'paint2', .01)
    gun_turret(g, 'turret', 3.35, 2.05, 1.18, 1.02, 2.95, .0375, .55); gun_turret(g, 'turret_2', -3.35, 2.05, 1.18, 1.02, 2.45, .05, .55, True, '_2', .5)
    return g.build('big')


def assault():
    g = Model('TrainAssault', coat(*CAMO)); h = g.part('hull'); half = 4.8
    frame(h, half)
    for i, x in enumerate((-3.4, -2.2, 2.2, 3.4)): axle_pair(g, i + 1, x, .42)
    for x in (-2.8, 2.8): bogie_(h, x, .42, 1.2)
    h.hexa([(-4.25, -1.46, .80), (4.25, -1.46, .80), (4.25, 1.46, .80), (-4.25, 1.46, .80)], [(-4.22, -1.46, 2.52), (4.22, -1.46, 2.52), (4.22, 1.46, 2.52), (-4.22, 1.46, 2.52)], 'paint', .03)
    h.hexa([(-4.22, -1.46, 2.50), (4.22, -1.46, 2.50), (4.22, 1.46, 2.50), (-4.22, 1.46, 2.50)], [(-4.05, -.85, 3.00), (4.05, -.85, 3.00), (4.05, .85, 3.00), (-4.05, .85, 3.00)], 'paint', .03)
    for s in (-1, 1):
        rows_of_bolts(h, -4.0, 4.0, s * 1.462, (.92, 2.40), 15, s); h.box(-.55, .55, s * 1.46, s * 1.495, .90, 2.36, 'paint2', .015); h.beam((0, s * 1.50, .92), (0, s * 1.50, 2.34), .02, .02, 'bore', up=(1, 0, 0))
        for x in (-3.2, -1.5, 1.5, 3.2): h.box(x - .16, x + .16, s * 1.462, s * 1.48, 1.86, 1.98, 'bore'); h.box(x - .20, x + .20, s * 1.475, s * 1.50, 1.99, 2.10, 'paint2', .01)
        mg_port(h, -2.35, s * 1.42, 1.85, s); mg_port(h, 2.35, s * 1.42, 1.85, s); h.box(-.8, .8, s * 1.20, s * 1.50, .52, .55, 'steel')
    t = g.part('turret', (2.6, 0, 3.0), 'hull', arc=[-180, 180]); t.lathe([(0, .52), (.40, .48), (.50, .30), (.51, 0)], 14, 'paint', at(2.6, 0, 2.98, ry=-90)); e = g.part('gun', (3.0, 0, 3.24), 'turret', arc=[-10, 60]); e.lathe([(0, .14), (.12, .12), (.14, .045), (.55, .045)], 8, 'steel', at(3.02, 0, 3.24)); g.place('muzzle_mg', (3.6, 0, 3.24), parent='gun')
    for x in (-3.0, -.6): h.box(x - .30, x + .30, -.34, .34, 2.99, 3.05, 'paint2', .012)
    for a in (-1, 1): h.sweep([(-3.9, a * .7, 3.0), (-3.9, a * .7, 3.45), (3.9, a * .7, 3.45), (3.9, a * .7, 3.0)], .022, 'steel', 4)                                                       # rail aerial
    return g.build('big')


def engine():
    """The armoured engine, a Prussian G8.1 (Ti4) or Ti3 under plates, with its short tender in one."""
    g = Model('TrainEngine', coat(*CAMO)); h = g.part('hull'); half = 5.2
    frame(h, half)
    for i, (x, r) in enumerate(((-4.2, .45), (-2.9, .45), (-1.0, .62), (.45, .62), (1.9, .62), (3.5, .45))): axle_pair(g, i + 1, x, r)
    h.hexa([(-4.7, -1.42, .72), (4.65, -1.42, .72), (4.65, 1.42, .72), (-4.7, 1.42, .72)], [(-4.65, -1.38, 2.25), (4.5, -1.38, 2.25), (4.5, 1.38, 2.25), (-4.65, 1.38, 2.25)], 'paint', .03)
    h.hexa([(-1.0, -1.38, 2.23), (4.5, -1.38, 2.23), (4.5, 1.38, 2.23), (-1.0, 1.38, 2.23)], [(-1.0, -.62, 3.25), (4.35, -.62, 3.25), (4.35, .62, 3.25), (-1.0, .62, 3.25)], 'paint', .03)
    h.hexa([(-2.75, -1.38, 2.23), (-1.0, -1.38, 2.23), (-1.0, 1.38, 2.23), (-2.75, 1.38, 2.23)], [(-2.72, -1.12, 3.55), (-1.02, -1.12, 3.55), (-1.02, 1.12, 3.55), (-2.72, 1.12, 3.55)], 'paint', .03)
    h.hexa([(-4.65, -1.38, 2.23), (-2.75, -1.38, 2.23), (-2.75, 1.38, 2.23), (-4.65, 1.38, 2.23)], [(-4.6, -1.3, 2.75), (-2.75, -1.3, 2.75), (-2.75, 1.3, 2.75), (-4.6, 1.3, 2.75)], 'paint', .03); h.box(-4.45, -2.95, -1.1, 1.1, 2.70, 2.86, 'coal', .06)
    for s in (-1, 1):
        rows_of_bolts(h, -4.4, 4.3, s * 1.41, (.86, 2.12), 17, s)
        for x in (-1.0, .45, 1.9): h.box(x - .45, x + .45, s * 1.40, s * 1.43, .95, 1.75, 'paint2', .015)
        h.box(-2.25, -1.5, s * 1.36, s * 1.40, 1.1, 2.2, 'paint2', .012); h.box(-2.05, -1.7, s * 1.26, s * 1.30, 2.75, 2.90, 'bore'); h.box(3.4, 4.4, s * 1.28, s * 1.42, .55, 1.0, 'paint', .03)
    h.lathe([(0, .30), (.42, .27), (.44, .33), (.52, .33), (.52, .24), (.30, .24)], 12, 'grime', at(3.7, 0, 3.22, ry=-90), caps=(1, 0)); h.lathe([(0, .34), (.20, .32), (.30, .14), (.31, 0)], 12, 'paint', at(1.7, 0, 3.22, ry=-90)); h.lathe([(0, .26), (.18, .24), (.26, .10), (.27, 0)], 10, 'paint', at(.1, 0, 3.22, ry=-90))
    h.lathe([(0, .45), (.30, .42), (.40, .25), (.41, 0)], 12, 'paint', at(-1.85, 0, 3.53, ry=-90)); h.lathe([(0, .13), (.10, .12)], 10, 'glass', at(4.56, 0, 2.05)); g.place('smoke', (3.7, 0, 3.8), (0, 0, 1))
    return g.build('big')


def running_gear(g, h, base):
    """Two axles in guards, with their leaf springs."""
    for i, x in enumerate((-base, base)): axle_pair(g, i + 1, x, .50)
    for x in (-base, base):
        for s in (-1, 1):
            h.box(x - .14, x + .14, s * .98, s * 1.12, RAIL + .36, RAIL + .64, 'grime', .02); h.prism([(x - .62, .94), (x, .86), (x + .62, .94), (x + .62, .88), (x, .78), (x - .62, .88)], s * .99, s * 1.08, 'grime')
            for q in (-1, 1): h.beam((x + q * .30, s * 1.0, BUFFER - .2), (x + q * .13, s * 1.0, RAIL + .34), .10, .02, 'grime')


def flat(name='TrainFlat', load='rails', half=4.4, base=2.7, deck=3.95, stakes=5):
    """A flat wagon. Without a load it is the German R Stuttgart: 12.20 m over buffers, axles 6.50 m apart, a deck 10.12 m long (German Wikipedia, Verbandsbauart). The one of the armoured train keeps the game's 8.8 m."""
    g = Model(name, coat((.42, .38, .30) if load == 'rails' else (.42, .26, .20))); h = g.part('hull'); F = FLOOR
    frame(h, half, mat='oxide', two=base); running_gear(g, h, base)
    h.box(-deck, deck, -1.38, 1.38, F - .10, F, 'oldwoody'); h.box(-deck, deck, -.80, .80, BUFFER - .12, F - .09, 'oxide')
    if deck > 5:
        for s in (-1, 1): h.sweep([(-base + .9, s * .92, BUFFER - .3), (-1.3, s * .92, .62), (1.3, s * .92, .62), (base - .9, s * .92, BUFFER - .3)], .03, 'grime', 4)               # truss rods
    for s in (-1, 1):
        h.box(-deck, deck, s * 1.38, s * 1.41, F - .13, F + .02, 'oxide')
        for k in range(stakes):                                 # stakes; with vehicles on it they are out, and only their sockets stand
            x = (deck - .35) * (2 * k / (stakes - 1) - 1); h.beam((x, s * 1.42, F - .11), (x, s * 1.42, F + .59), .08, .05, 'oxide', up=(1, 0, 0)) if load else h.box(x - .06, x + .06, s * 1.40, s * 1.46, F - .17, F - .03, 'oxide')
    if load == 'rails':
        for k in range(6): h.box(-3.4, 2.6, -1.0 + .13 * k - .03, -1.0 + .13 * k + .03, F, F + .13, 'grime')
        for q in range(3):
            for k in range(5 - q): h.box(-1.9 + (q % 2) * .1, .6, .05 + .24 * k + .12 * q, .27 + .24 * k + .12 * q, F + .16 * q, F + .15 + .16 * q, 'oldwood', .01)
        for k in range(4): h.box(1.1, 3.4, .10 + .26 * k, .33 + .26 * k, F, F + .15, 'oldwood', .01)
        h.box(-3.6, -2.6, .3, 1.1, F, F + .42, 'wood', .01)
    return g.build('big')


def boxcar():
    """The covered goods wagon of all Europe, here the German G Kassel: 9.60 m over buffers, axles 4.50 m apart (German Wikipedia, Verbandsbauart); boards, a round roof 3.8 m above the rail."""
    g = Model('Boxcar', coat((.42, .26, .20))); h = g.part('hull'); half = 4.80; Z = FLOOR - .95
    frame(h, half, mat='oxide', two=2.25); running_gear(g, h, 2.25)
    h.box(-3.98, 3.98, -1.36, 1.36, FLOOR - .08, Z + 3.10, 'boards')
    def roof(level):
        m = (8, 6, 4, 2)[level]; v = [(x, 1.46 * cos(pi * k / m) if 0 < k < m else (1.46 if k == 0 else -1.46), Z + 3.06 + .46 * sin(pi * k / m)) for x in (-4.1, 4.1) for k in range(m + 1)]
        return v, [(k + 1, m + 2 + k, m + 1 + k, k) for k in range(m)] + [list(range(m + 1))[::-1], list(range(m + 1, 2 * m + 2)), (m + 1, 2 * m + 1, m, 0)]
    h.item(roof, 'grime', None, True)
    for s in (-1, 1):
        for x in (-3.9, -2.4, -.95, .95, 2.4, 3.9): h.beam((x, s * 1.38, FLOOR - .08), (x, s * 1.38, Z + 3.08), .08, .05, 'oxide', up=(1, 0, 0))
        h.box(-.85, .75, s * 1.37, s * 1.43, Z + 1.0, Z + 2.95, 'boards'); h.box(-1.0, 2.5, s * 1.40, s * 1.44, Z + 3.0, Z + 3.06, 'steel'); h.box(-1.0, 2.5, s * 1.40, s * 1.43, Z + .93, Z + .97, 'steel'); h.beam((-.85, s * 1.44, Z + 1.05), (.75, s * 1.44, Z + 2.9), .07, .02, 'oxide')
        for x in (-3.2, 3.2): h.box(x - .28, x + .28, s * 1.37, s * 1.39, Z + 2.55, Z + 2.85, 'grime')
        h.box(-.8, .7, s * 1.36, s * 1.60, .72, .75, 'oxide')
        for x in (-.7, .6): h.beam((x, s * 1.40, FLOOR - .05), (x, s * 1.48, .74), .05, .02, 'oxide')
    h.box(-4.66, -4.0, -1.0, 1.0, FLOOR - .05, FLOOR, 'oldwoody')
    for y in (-.95, .95): h.tube((-4.62, y, FLOOR), (-4.62, y, FLOOR + 1.0), .02, 'steel', n=5)
    h.tube((-4.62, -.95, FLOOR + 1.0), (-4.62, .95, FLOOR + 1.0), .02, 'steel', n=5)                                              # the brakeman's stand
    return g.build('big')


def locomotive():
    """A heavy goods engine of the Ty23 or German 44 to 57 sort: ten coupled wheels, tall boiler, four-axled tender. 21 m over buffers with it."""
    g = Model('Locomotive', coat((.17, .17, .17))); h = g.part('hull'); half = 10.4
    for i, x in enumerate((1.0, 2.5, 4.0, 5.5, 7.0)): axle_pair(g, i + 1, x, .72, mat='redgear', spokes=10)
    axle_pair(g, 6, 8.9, .45, mat='redgear', spokes=8)
    for i, x in enumerate((-8.9, -7.4, -4.9, -3.4)): axle_pair(g, i + 7, x, .48)
    with h.levels(3): h.box(.3, 7.7, -.85, .85, .15, 1.55, 'grime')
    h.box(-.9, 9.7, -.62, .62, .95, 1.25, 'black'); h.box(9.75, 9.87, -1.35, 1.35, .96, 1.44, 'red'); h.box(-9.87, -9.75, -1.35, 1.35, .96, 1.44, 'black')
    for q, x in ((1, 9.86), (-1, -9.86)):
        for s in (-1, 1): h.lathe([(0, .10), (.30, .085), (.31, .055), (.50, .055), (.51, .20), (.55, .19)], 10, 'grime', look((x, s * .88, BUFFER), (x + q, s * .88, BUFFER)))
    B = at(0, 0, 2.95); h.lathe([(.3, .92), (3.2, .92), (3.3, .86), (7.6, .84)], 20, 'black', B, caps=(1, 0)); h.lathe([(7.55, .84), (7.6, .90), (9.25, .90), (9.32, .82), (9.40, .40), (9.41, 0)], 20, 'smokebox', B, caps=(0, 0))
    for x, q in ((.42, .93), (1.35, .93), (2.3, .93), (3.12, .93), (4.1, .862), (5.0, .858), (5.9, .854), (6.8, .850), (7.52, .846), (9.22, .905)): h.lathe([(x - .035, q + .008), (x + .035, q + .008)], 20, 'band', B, caps=(0, 0))      # bands that hold the lagging
    h.lathe([(9.405, .30), (9.46, .28), (9.47, 0)], 12, 'band', B, caps=(0, 0)); h.beam((9.47, -.24, 2.95), (9.47, .24, 2.95), .03, .05, 'tyre'); h.beam((9.38, .74, 2.70), (9.38, .74, 3.20), .05, .07, 'band')      # the door's middle, its handle and hinge
    h.box(.2, 3.1, -.85, .85, 1.45, 2.6, 'black', .05); h.box(7.9, 9.0, -.55, .55, 1.25, 2.2, 'black')
    for s in (-1, 1):
        h.box(-.2, 9.5, s * .95, s * 1.45, 1.98, 2.03, 'black'); h.box(-.2, 9.5, s * 1.45, s * 1.465, 1.955, 2.045, 'edge'); h.box(8.0, 9.35, s * .80, s * 1.38, .72, 1.42, 'black', .08)                                        # running board, cylinder
        h.beam((1.0, s * .88, .87 - .2), (7.0, s * .88, .87 - .2), .05, .10, 'bright', up=(0, 0, 1)); h.beam((4.0, s * .97, .67), (8.2, s * 1.05, 1.07), .05, .09, 'bright'); h.beam((5.5, s * 1.0, 1.55), (8.2, s * 1.05, 1.42), .04, .06, 'bright')
        for x in (1.0, 2.5, 4.0, 5.5, 7.0): h.box(x - .10, x + .10, s * .82, s * .87, .62, .82, 'steel')
        h.box(5.0, 6.4, s * .98, s * 1.36, 2.03, 2.55, 'black', .06); h.lathe([(0, .20), (1.1, .20)], 9, 'black', at(3.2, s * 1.2, 2.25)); h.box(-1.55, .25, s * 1.42, s * 1.46, 1.55, 2.62, 'black'); h.box(-1.0, -.4, s * 1.425, s * 1.45, 2.75, 3.35, 'glass'); h.beam((-1.52, s * 1.44, 2.6), (-1.52, s * 1.44, 3.55), .07, .04, 'black', up=(1, 0, 0)); h.beam((.22, s * 1.44, 2.6), (.22, s * 1.44, 3.55), .07, .04, 'black', up=(1, 0, 0)); h.box(-.36, .22, s * 1.42, s * 1.46, 2.62, 3.55, 'black')
        h.lathe([(0, .13), (.14, .12), (.15, 0)], 9, 'glass', at(9.9, s * .85, 1.62)); h.tube((.4, s * 1.0, 3.12), (9.0, s * .98, 3.12), .020, 'edge', n=5)
        for x in (.9, 2.6, 4.3, 6.0, 7.7, 8.9): h.tube((x, s * .86, 3.12), (x, s * 1.0, 3.12), .022, 'edge', n=4)
        # pipes: to the injector, along the boiler, sand to the wheels, steam from the smoke box to the cylinder
        h.sweep([(.3, s * .97, 2.60), (3.0, s * .97, 2.60), (3.3, s * .92, 2.55), (6.4, s * .90, 2.52), (6.6, s * .90, 2.2)], .030, 'band', 5); h.sweep([(.3, s * 1.0, 2.40), (4.6, s * .98, 2.40), (4.7, s * .98, 2.05)], .022, 'edge', 4)
        for x in (3.9, 5.4): h.sweep([(4.7, s * .50, 3.72), (4.7 + (x - 4.7) * .5, s * .84, 3.20), (x, s * .92, 2.40), (x, s * .92, 2.05)], .018, 'band', 4)
        h.tube((8.6, s * .74, 2.55), (8.7, s * 1.05, 1.42), .13, 'smokebox', n=8)
    h.box(-.1, .25, -1.44, 1.44, 1.55, 3.55, 'black')
    def cab(level): m = (6, 4, 2, 2)[level]; v = [(x, 1.52 * cos(pi * k / m), 3.50 + .48 * sin(pi * k / m)) for x in (-1.95, .45) for k in range(m + 1)]; return v, [(k + 1, m + 2 + k, m + 1 + k, k) for k in range(m)] + [list(range(m + 1))[::-1], list(range(m + 1, 2 * m + 2)), (m + 1, 2 * m + 1, m, 0)]
    h.item(cab, 'black', None, True)
    h.lathe([(0, .34), (.50, .28), (.52, .34), (.62, .34), (.62, .25), (.35, .25)], 12, 'black', at(8.6, 0, 3.72, ry=-90), caps=(1, 0)); h.lathe([(0, .40), (.35, .38), (.50, .18), (.51, 0)], 12, 'black', at(6.2, 0, 3.68, ry=-90)); h.box(4.2, 5.2, -.36, .36, 3.7, 4.12, 'black', .10); h.lathe([(0, .18), (.22, .16)], 9, 'brass', at(1.6, 0, 3.82, ry=-90))
    # tender
    h.box(-9.6, -2.1, -.7, .7, .92, 1.25, 'black'); h.box(-9.5, -2.3, -1.45, 1.45, 1.25, 2.65, 'black', .05); h.box(-7.4, -2.4, -1.35, 1.35, 2.65, 3.15, 'black', .04)
    for s in (-1, 1): h.box(-9.5, -2.3, s * 1.42, s * 1.465, 2.62, 2.68, 'edge'); h.beam((-9.52, s * 1.0, 1.0), (-9.54, s * 1.0, 2.75), .03, .04, 'edge')
    for k in range(3): h.beam((-9.55, .62, 1.35 + .42 * k), (-9.55, 1.02, 1.35 + .42 * k), .03, .03, 'edge')
    def heap_(level):
        import random; r = random.Random(2); nx, ny = ((22, 10), (8, 6), (3, 3), (2, 3))[level]
        v = [(-7.2 + 4.6 * i / (nx - 1), 1.2 * (1 - 2 * j / (ny - 1)), 3.05 + .45 * (1 - (2 * j / (ny - 1) - 1) ** 2) * (.5 + .5 * min(1, 4 * i / (nx - 1), 4 - 4 * i / (nx - 1))) + (r.uniform(-.085, .085) if level < 2 else 0)) for i in range(nx) for j in range(ny)]
        return v, [((i + 1) * ny + j, (i + 1) * ny + j + 1, i * ny + j + 1, i * ny + j)[::-1] for i in range(nx - 1) for j in range(ny - 1)]
    h.item(heap_, 'coal', None, False); h.lathe([(0, .35), (.12, .35)], 12, 'black', at(-8.5, 0, 2.63, ry=-90))
    for x in (-8.15, -4.15): bogie_(h, x, .48, 1.5)
    g.place('smoke', (8.6, 0, 4.4), (0, 0, 1)); g.place('seat_1', (-.9, .8, 2.0)); g.place('tow', (-10.4, 0, BUFFER), (-1, 0, 0))
    return g.build('big')


def german():
    """Gun wagon of the German armoured trains of 1939 (nos. 3, 4 and 7): a plated goods wagon with an open-backed 75 mm gun on a raised end."""
    g = Model('TrainGunsGerman', coat(mats.GREY, [(mats.BROWN, .33, 2.6)])); h = g.part('hull'); half = 5.4
    frame(h, half)
    for i, x in enumerate((-3.2, 3.2)): axle_pair(g, i + 1, x, .48)
    for x in (-3.2, 3.2):
        for s in (-1, 1): h.box(x - .14, x + .14, s * .98, s * 1.12, RAIL + .34, RAIL + .62, 'grime', .02)
    h.box(-4.85, 1.2, -1.45, 1.45, .85, 2.75, 'paint', .03); h.hexa([(-4.85, -1.45, 2.73), (1.2, -1.45, 2.73), (1.2, 1.45, 2.73), (-4.85, 1.45, 2.73)], [(-4.75, -.95, 3.15), (1.1, -.95, 3.15), (1.1, .95, 3.15), (-4.75, .95, 3.15)], 'paint', .03); h.box(1.2, 4.85, -1.45, 1.45, .85, 2.05, 'paint', .03)
    for s in (-1, 1):
        rows_of_bolts(h, -4.6, 4.6, s * 1.452, (.98,), 15, s); rows_of_bolts(h, -4.6, 1.0, s * 1.452, (2.62,), 9, s); h.box(-1.9, -1.0, s * 1.45, s * 1.48, .95, 2.5, 'paint2', .012)
        for x in (-4.0, -2.8, .2): h.box(x - .18, x + .18, s * 1.452, s * 1.47, 1.95, 2.06, 'bore')
        mg_port(h, -3.4, s * 1.42, 1.6, s)
        for u, w_ in ((.07, .30), (.30, .07)): h.box(-.42 - u, -.42 + u, s * 1.455, s * 1.462, 1.9 - w_, 1.9 + w_, 'white')          # plain white cross of the Polish campaign
    gun_turret(g, 'turret', 3.0, 2.05, 1.28, 1.0, 3.1, .0375, .55); h.lathe([(0, .55), (.42, .50), (.52, .3), (.53, 0)], 12, 'paint', at(-3.6, 0, 3.12, ry=-90))
    for a in (-1, 1): h.sweep([(-4.4, a * .8, 3.15), (-4.4, a * .8, 3.6), (.8, a * .8, 3.6), (.8, a * .8, 3.15)], .022, 'steel', 4)
    return g.build('big')


def tatra():
    """Tatra T18 draisine, 1926: 3.7 t, 3.68 m long, 1.75 wide, 2.14 high, two machine guns in a round turret (wikipedia, as remembered)."""
    g = Model('Draisine', coat(*CAMO)); h = g.part('hull')
    for i, x in enumerate((-.95, .95)): axle_pair(g, i + 1, x, .36)
    h.hexa([(-1.78, -.86, .50), (1.78, -.86, .50), (1.78, .86, .50), (-1.78, .86, .50)], [(-1.78, -.86, 1.05), (1.78, -.86, 1.05), (1.78, .86, 1.05), (-1.78, .86, 1.05)], 'paint', .02)
    h.hexa([(-1.40, -.86, 1.04), (1.40, -.86, 1.04), (1.40, .86, 1.04), (-1.40, .86, 1.04)], [(-1.05, -.70, 1.62), (1.05, -.70, 1.62), (1.05, .70, 1.62), (-1.05, .70, 1.62)], 'paint', .02)
    for s in (-1, 1): h.box(-.32, .32, s * .80, s * .88, .62, 1.20, 'paint2', .012); h.rivets([(-1.6 + .4 * k, s * .862, z) for k in range(9) for z in (.60, .96)], (0, s, 0), .014, 'paint'); h.box(.88 * 1.0, 1.0, s * .30 - .10, s * .30 + .10, 1.40, 1.46, 'bore', M=at(.10, 0, 0))
    for q in (-1, 1): h.lathe([(0, .10), (.12, .10), (.13, 0)], 9, 'glass', look((q * 1.78, .5, .92), (q * 2.78, .5, .92))); h.beam((q * 1.78, -.6, .62), (q * 1.86, .6, .62), .10, .12, 'paint2')
    t = g.part('turret', (0, 0, 1.60), 'hull', arc=[-180, 180]); t.lathe([(0, .60), (.42, .57), (.50, .40), (.51, 0)], 16, 'paint', at(0, 0, 1.60, ry=-90)); e = g.part('gun', (.55, 0, 1.84), 'turret', arc=[-10, 40]); e.lathe([(0, .13), (.10, .11), (.12, .045), (.52, .045)], 8, 'steel', at(.55, 0, 1.84)); t.lathe([(0, .13), (.10, .11), (.12, .045), (.52, .045)], 8, 'steel', at(-.55, 0, 1.84, rz=180)); g.place('muzzle_mg', (1.1, 0, 1.84), parent='gun')
    return g.build('big')


ALL = dict(flatcar=lambda: flat('Flatcar', None, 6.10, 3.25, 5.06, 8), guns=guns, assault=assault, engine=engine, flat=flat, boxcar=boxcar, locomotive=locomotive, german=german, tatra=tatra)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='big')

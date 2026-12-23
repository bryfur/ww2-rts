"""The rest of what flew in numbers at the beginning of 1936 in Britain, France and the Soviet Union, by the names in data/oob/air_units_1936-01-01.tsv. Built with the shapes of tools/assets/guns/air.py and planes2.py.
Run: tools/assets/blender tools/assets/allies/planes36b.py bulldog|i5|tb1|r6|heyford|virginia|overstrand|leo20|leo206 [--look]

Length and span are those of the English Wikipedia's tables (read December 2026) and are forced on the shape at the end (air.exact); outlines by eye after photographs on Commons (BP Overstrand, Handley Page Heyford, Handley Page Heyford ExCC,
Bristol Bulldog.1, Bristol Bulldog REJS, ANT-4 in Ulyanovsk, ANT-7, LeO 208, Liore et Olivier LeO 20, Vickers Virginia in flight); heights along the body and the chords of the wings are guesses within some 15 cm.
British night bombers wore one dark green (NIVO), day bombers and fighters aluminium; the shades are ours."""
import sys, os; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', 'guns')); sys.path.append(HERE)
from air import *
from planes import bomb
from planes2 import stripes, red_stars, nacelle, exhausts, exhausts_at, tailwheel, headrest, FR, RWB, RB, SOVGREEN, SOVBLUE
import check
from horse_fr import run
from planes36 import rounds, coat, silver, tailskid, body_bar, FRNIGHT

NIVO = (.225, .255, .205)
nivo = lambda: coat(NIVO, tuple(v * .92 for v in NIVO), wear=.15)


def bays(h, up, lo, ys, x=(.6, -.9), wide=.13, wires=True):
    """Pairs of upright struts between two wings at the distances ys, and the wires crossed between them."""
    def ends(s, y, q): dx = up.section(y)[1] - lo.section(y)[1]; return (q, s * y, lo.top(q, y)), (q + dx, s * y, up.top(q + dx, y, -1))
    for s in (-1, 1):
        for i, y in enumerate(ys):
            m = (x[0] + x[1]) / 2; a, b = ends(s, y, m)
            if i == len(ys) - 1:
                with h.levels(3): h.beam(a, b, abs(x[0] - x[1]) * .7, .20, 'paint2')
            with h.levels(2): h.beam(a, b, wide * 3, wide * .6, 'paint2')                                      # one for the pair: the body and the tail need the triangles more
            with h.levels(0, 1):
                for q in x: h.beam(*ends(s, y, q), wide, wide * .36, 'paint2')
        if wires:
            for y0, y1 in zip(ys, ys[1:]):
              with h.levels(0, 1):
                for q in x: a, b = ends(s, y0, q); c, d = ends(s, y1, q); h.tube(a, d, .010, 'wire', n=3); h.tube(c, b, .010, 'wire', n=3)


def open_radial(h, x, y, z, r, l, n=9, nose=.30, cyl=.17, mat='metal', far=(2, 3)):
    """An engine without a cowling: a round crankcase that ends in a point, cylinders like the rays of a star. x: the plane of the cylinders."""
    M = Matrix.Translation((x, y, z))
    with h.levels(0, 1, 2, *(3 for f in far if f == 3)): h.lathe([(-l, r * .80), (-l * .35, r * .74), (-.12, r * .52), (.14, r * .42), (nose, r * .16), (nose + .02, 0)], 14, mat, M, caps=(1, 0))
    with h.levels(0, 1):
        for k in range(n):
            a = tau * k / n + pi / 2; d = V((0, cos(a), sin(a))); c = V((x, y, z)); h.beam(c + d * r * .42, c + d * r * .97, cyl, cyl, 'engine'); h.beam(c + d * r * .97, c + d * r * 1.03, cyl * 1.15, cyl * .7, 'soot')
    with h.levels(*far): h.lathe([(-.10, 0), (-.10, r * .80), (.08, r * .80), (.08, 0)], 9, 'engine', M, caps=(0, 0))


def ring_cockpit(h, x, z, r, back=True, gun=True, y=0.):
    """An open place of a gunner: the ring, its dark hole, a machine gun."""
    d = -1 if back else 1
    with h.levels(0, 1):                                                                                        # from farther away the body needs the triangles more
        h.lathe([(0, r), (.10, r), (.101, r * .82)], 12, 'steel', at(x, y, z, ry=-90)); h.lathe([(.06, r * .82), (.061, 0)], 12, 'soot', at(x, y, z, ry=-90))
        if gun: h.tube((x + d * .1, y, z + .22), (x + d * (r + .75), y, z + .42), .024, 'steel', n=5)


def bulldog():
    """Bristol Bulldog IIA, in January 1936 still with half the fighter squadrons of Britain: length 7.67, span 10.31, lower wing about 8.1; height 2.67. An engine without a cowling, a large round tail."""
    g = Model('Bulldog', silver()); h = g.part('hull'); Z = 1.52
    secs = [(-4.55, Z + .26, .05, .12, .14), (-3.4, Z + .20, .19, .30, .30), (-1.8, Z + .10, .36, .48, .46), (-.4, Z, .46, .56, .54), (.85, Z, .49, .50, .50), (1.45, Z, .46, .46, .46)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    open_radial(h, 1.86, 0, Z, .66, .52); windscreen(h, -.35, Z + .52, .19, .27); headrest(h, -1.0, Z + .46, .17, .16, 1.9)
    up = Wing([(.0, 1.05, 1.60, Z + .92, .12), (.7, 1.20, 1.85, Z + .92, .12), (4.3, 1.10, 1.80, Z + 1.14, .11), (4.95, .75, 1.20, Z + 1.18, .10), (5.15, .35, .50, Z + 1.19, .08)]); lo = Wing([(.12, .45, 1.25, Z - .50, .12), (3.4, .35, 1.22, Z - .32, .11), (3.9, .10, .80, Z - .29, .10), (4.05, -.15, .35, Z - .28, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 3.05, (.15, -.45), (.75, .55, Z + .42), cross=False); rounds(h, up, hw, .25, 4.05, RWB(.70)); rounds(h, lo, hw, -.25, 3.25, None, RWB(.44), -2.2, Z + .14, RWB(.29))
    for i in range(4):                                                                                           # the red and white squares of No. 56 Squadron
        for j in (0, 1): body_bar(h, hw, -1.85 + .17 * i, -1.68 + .17 * i, Z + .02 + .13 * j, Z + .15 + .13 * j, 'star' if (i + j) % 2 else 'white')
    for s in (-1, 1): leg(h, .95, s * .84, .36, .13, (1.10, .32, Z - .44), (.10, .32, Z - .48))
    h.tube((.95, -.80, .36), (.95, .80, .36), .035, 'paint2', n=6)
    fin(h, [(-3.75, Z + .44), (-4.0, Z + .92), (-4.35, Z + 1.24), (-4.8, Z + 1.30), (-5.15, Z + 1.02), (-5.25, Z + .5), (-5.15, Z - .05), (-4.85, Z - .22), (-4.5, Z + .02)], .10, 'paint'); tailplane(h, 1.75, -3.65, 1.25, .95, Z + .32, struts=-.36); tailskid(h, -4.6, Z, Z - .46)
    propeller(g, (2.16, 0, Z), 1.45, blades=2, spin=(.16, .09), chord=.25, mat='wood', hub='metal'); stands(h, .95, 13); g.place('muzzle_mg', (1.2, .42, Z)); g.place('seat_1', (-.75, 0, Z))
    return exact(g, 7.67, 10.31).build('aircraft')


def i5():
    """Polikarpov I-5: length 6.78, span 10.24 above and 7.40 below; the fighter of the Red Army before the I-15, short and round, its cylinders under little helmets."""
    g = Model('I5', dict(coat(SOVGREEN, SOVBLUE, line=1.20))); h = g.part('hull'); Z = 1.48
    secs = [(-3.75, Z + .24, .05, .12, .14), (-2.8, Z + .18, .20, .30, .32), (-1.4, Z + .08, .40, .48, .48), (-.1, Z, .49, .54, .54), (.95, Z, .53, .52, .53), (1.35, Z, .50, .48, .50)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    open_radial(h, 1.70, 0, Z, .62, .42, cyl=.19, mat='paint2'); windscreen(h, -.15, Z + .50, .18, .24); headrest(h, -.75, Z + .46, .20, .26, 1.8)
    with h.levels(0, 1):
        for k in range(9): a = tau * k / 9 + pi / 2; loft(h, [(1.10, 0, .05, .04, .05), (1.55, 0, .13, .09, .10), (1.84, 0, .12, .09, .10), (1.92, 0, .04, .03, .04)], 'paint', 8, Matrix.Translation((0, cos(a) * .60, Z + sin(a) * .60)) @ Matrix.Rotation(a - pi / 2, 4, 'X'))      # helmets
    up = Wing([(.0, 1.00, 1.60, Z + .84, .11), (4.2, .95, 1.58, Z + .92, .11), (4.85, .72, 1.12, Z + .94, .10), (5.12, .30, .42, Z + .95, .08)]); lo = Wing([(.12, .35, 1.15, Z - .50, .11), (3.0, .28, 1.12, Z - .38, .11), (3.5, .08, .78, Z - .36, .10), (3.70, -.18, .32, Z - .35, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 2.65, (.10, -.45), (.80, .55, Z + .42)); red_stars(h, lo, hw, -.15, 2.75, .42, -2.1, Z + .12, .24, -4.02, Z + .66, .20, both=True, other=up)
    for s in (-1, 1): leg(h, .85, s * .82, .35, .14, (1.05, .32, Z - .44), (.05, .32, Z - .48))
    h.tube((.85, -.78, .35), (.85, .78, .35), .04, 'paint2', n=6)
    fin(h, [(-2.95, Z + .40), (-3.35, Z + .88), (-3.75, Z + 1.02), (-4.15, Z + .92), (-4.40, Z + .55), (-4.40, Z + .02), (-4.15, Z - .12), (-3.6, Z + .1)], .09, 'paint'); tailplane(h, 1.55, -2.95, 1.15, .82, Z + .30, struts=-.32); tailskid(h, -3.7, Z + .05, Z - .44)
    propeller(g, (2.00, 0, Z), 1.42, blades=2, spin=(.26, .14), chord=.25, mat='wood', hub='paint'); stands(h, .85, 13); g.place('muzzle_mg', (1.1, .25, Z + .42)); g.place('seat_1', (-.55, 0, Z))
    return exact(g, 6.78, 10.24).build('aircraft')


def tupolev(name, L, S, k):
    """TB-1 (ANT-4): length 18.00, span 28.70, the first monoplane bomber of metal with two engines before the wing; R-6 (ANT-7), its smaller brother for long scouting: 15.06 by 23.20. All of corrugated sheet; an open nose, open cockpits."""
    g = Model(name, coat(SOVGREEN, SOVBLUE, line=2.35 * k, size=4.5 * k)); h = g.part('hull'); Z = 2.55 * k; e = 5; q = lambda *v: tuple(x * k for x in v)
    secs = [(-10.9 * k, Z + .42 * k, *q(.08, .20, .24), e), (-7.6 * k, Z + .32 * k, *q(.34, .42, .56), e), (-3.4 * k, Z + .12 * k, *q(.58, .72, .86), e), (.4 * k, Z, *q(.68, .84, .92), e), (3.6 * k, Z, *q(.68, .84, .90), e), (5.4 * k, Z + .02 * k, *q(.62, .70, .74), 4.4), (6.1 * k, Z + .04 * k, *q(.44, .50, .50), 3.6)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    ring_cockpit(h, 5.05 * k, Z + .70 * k, .46 * k, back=False); ring_cockpit(h, -2.2 * k, Z + .78 * k, .46 * k); ring_cockpit(h, -3.5 * k, Z + .72 * k, .44 * k)
    for s in (-1, 1): windscreen(h, 3.55 * k, Z + .80 * k, .42 * k, .34)
    for s in (-1, 1):                                                                                           # windows of the bomb aimer
        h.box(5.0 * k, 5.6 * k, s * .60 * k, s * .655 * k, Z - .30 * k, Z + .05 * k, 'canopy')
    w = Wing([(.60 * k, 2.95 * k, 5.90 * k, Z - .30 * k, .19), (3.4 * k, 2.75 * k, 5.30 * k, Z - .18 * k, .19), (9.0 * k, 1.75 * k, 3.70 * k, Z + .18 * k, .16), (13.2 * k, .85 * k, 2.25 * k, Z + .46 * k, .12), (14.35 * k, .15 * k, 1.0 * k, Z + .52 * k, .09)]); w.draw(h, 'paint')
    red_stars(h, w, hw, -.45 * k, 11.2 * k, .95 * k, -6.4 * k, Z + .28 * k, .42 * k, both=True)
    for s in (-1, 1):
        y = s * 3.15 * k; le = 2.78 * k
        with h.at(Matrix.Translation((0, y, 0))): loft(h, [(le - 1.6 * k, Z + .10 * k, *q(.14, .16, .20), 3), (le - .1, Z, *q(.42, .52, .52), 3.6), (le + 1.0 * k, Z - .02 * k, *q(.42, .52, .56), 3.6), (le + 1.65 * k, Z - .04 * k, *q(.28, .32, .38), 3)], 'paint', 12)
        with h.at(Matrix.Translation((0, y, 0))): h.box(le + .30 * k, le + .75 * k, -.34 * k, .34 * k, Z - 1.05 * k, Z - .45 * k, 'paint2', .06); h.box(le + .751 * k, le + .756 * k, -.30 * k, .30 * k, Z - 1.0 * k, Z - .5 * k, 'soot')
        pod(h, le + 1.65 * k, y, Z - .02 * k, .46 * k, 1.5 * k, 2.4 * k, 4); exhausts_at(h, y, [le - .05 + .24 * k * j for j in range(6)], .42 * k, Z + .26 * k); propeller(g, (le + 1.72 * k, y, Z - .02 * k), 1.55 * max(k, .92), blades=2, spin=(.34, .20), name=f'screw_{1 if s > 0 else 2}', chord=.28, mat='wood', hub='paint', phase=80 if s > 0 else 25)
        wy = s * 2.75 * k; wheel_of(h, (1.75 * k, wy, .60 * k), .60 * k, .28); hub = (1.75 * k, wy - s * .20, .60 * k)
        with h.levels(3): h.box(1.2 * k, 2.3 * k, wy - .16, wy + .16, .05, 1.15 * k, 'rubber')
        h.beam(hub, (1.95 * k, s * 3.0 * k, Z - .55 * k), .14, .09, 'paint2'); h.beam(hub, (.35 * k, s * 2.7 * k, Z - .70 * k), .11, .07, 'paint2'); h.beam(hub, (1.75 * k, s * .55 * k, Z - .85 * k), .11, .07, 'paint2')
    fin(h, [(-8.2 * k, Z + .70 * k), (-8.9 * k, Z + 1.75 * k), (-9.4 * k, Z + 2.15 * k), (-10.5 * k, Z + 2.15 * k), (-11.1 * k, Z + 1.70 * k), (-11.15 * k, Z + .10 * k), (-10.7 * k, Z - .05 * k), (-8.8 * k, Z + .5 * k)], .18 * k, 'paint')
    tailplane(h, 3.8 * k, -8.0 * k, 2.6 * k, 1.8 * k, Z + .62 * k, struts=-.55 * k); h.beam((-9.7 * k, 0, Z + .1), (-10.1 * k, 0, Z - .72 * k), .12, .13, 'steel'); stands(h, 1.75 * k, 9)
    if name == 'TB1':
        for s in (-1, 1): bomb(h, (.3, s * .95, Z - 1.02), .17, 1.6)
    g.place('bomb', (0, 0, Z - 1.1 * k)); g.place('muzzle_mg', (6.3 * k, 0, Z + 1.1 * k)); g.place('seat_1', (3.0 * k, .3 * k, Z + .3 * k))
    return exact(g, L, S).build('aircraft')


def heyford():
    """Handley Page Heyford, the last biplane bomber of the RAF: length 17.68, span 22.86, height 5.33. The body hangs under the upper wing, the bombs lie in the thick middle of the lower one, far below, above two huge wheel covers; twin fins."""
    g = Model('Heyford', nivo()); h = g.part('hull'); Z = 3.72; e = 3.2
    secs = [(-10.3, Z + .02, .10, .22, .26, e), (-7.4, Z - .02, .32, .42, .46, e), (-3.4, Z - .05, .52, .64, .70, e), (1.0, Z - .02, .60, .74, .78, e), (4.6, Z, .60, .74, .80, e), (6.2, Z - .02, .54, .62, .76, e), (6.65, Z - .06, .42, .46, .62, e)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    loft(h, [(5.9, Z - .72, .22, .10, .10), (6.3, Z - .62, .36, .12, .26, 3), (6.62, Z - .40, .34, .14, .24, 3), (6.72, Z - .30, .18, .08, .12)], 'canopy', 10, smooth=False)      # the bomb aimer's window below the nose
    ring_cockpit(h, 5.75, Z + .62, .44, back=False); windscreen(h, 4.35, Z + .72, .30, .32); ring_cockpit(h, -2.6, Z + .60, .44)
    h.lathe([(0, .42), (.75, .40), (.84, .22), (.85, 0)], 10, 'paint2', at(-1.4, 0, Z - .70, ry=90)); h.tube((-1.7, 0, Z - 1.35), (-2.6, 0, Z - 1.45), .024, 'steel', n=5)                   # the dustbin
    up = Wing([(.0, 3.30, 3.55, Z + .66, .13), (2.6, 3.30, 3.55, Z + .66, .13), (9.8, 2.35, 3.40, Z + .92, .12), (11.0, 2.00, 2.85, Z + .96, .10), (11.43, 1.55, 1.9, Z + .97, .08)]); LZ = 1.55
    lo = Wing([(.0, 2.95, 3.55, LZ, .17), (2.6, 2.95, 3.55, LZ, .17), (9.8, 1.95, 3.35, LZ + .34, .12), (11.0, 1.60, 2.80, LZ + .39, .10), (11.38, 1.15, 1.85, LZ + .40, .08)]); up.both(h, 'paint'); lo.both(h, 'paint')
    bays(h, up, lo, (2.75, 8.4), (1.95, .15), .17); rounds(h, up, hw, .35, 9.7, RWB(.80)); rounds(h, lo, hw, .0, 9.7, None, RWB(.75))
    for s in (-1, 1):
        y = s * 2.75; T = Matrix.Translation((0, y, 0))
        loft(h, [(-.6, Z + .42, .08, .14, .14), (1.2, Z + .30, .36, .44, .44, 3), (3.4, Z + .22, .42, .46, .58, 3), (4.4, Z + .22, .36, .36, .46), (4.95, Z + .22, .22, .22, .26)], 'paint', 12, T); h.box(3.0, 3.5, y - .28, y + .28, Z - .62, Z - .28, 'paint2', .06); h.box(3.501, 3.506, y - .24, y + .24, Z - .58, Z - .32, 'soot')
        pod(h, 4.95, y, Z + .22, .42, 2.2, 5.2); exhausts_at(h, y, [2.9 + .22 * j for j in range(6)], .40, Z + .36); propeller(g, (5.0, y, Z + .22), 1.72, blades=4, spin=(.32, .20), name=f'screw_{1 if s > 0 else 2}', chord=.24, mat='wood', hub='paint', phase=20 if s > 0 else 65)
        loft(h, [(-.35, .92, .06, .10, .12), (.45, .92, .28, .56, .52), (1.45, .92, .36, .74, .62), (2.10, .92, .30, .56, .52), (2.55, .92, .08, .16, .18)], 'paint', 14, T); wheel_of(h, (1.50, y, .72), .72, .34)      # the covers over the wheels
        with h.levels(3): h.box(.2, 2.3, y - .32, y + .32, .10, 1.5, 'paint')
    for s in (-1, 1): h.beam((2.4, s * .48, Z - .70), (1.9, s * .95, LZ + .30), .13, .06, 'paint2'); h.beam((.2, s * .48, Z - .72), (.4, s * .95, LZ + .28), .13, .06, 'paint2')
    tailplane(h, 3.3, -8.0, 2.5, 2.1, Z + .22, struts=-.42); tailwheel(h, -9.2, Z, Z - 1.05, .24)
    for s in (-1, 1):
        with h.at(Matrix.Translation((0, s * 1.75, 0))): fin(h, [(-8.2, Z + .10), (-8.7, Z + 1.55), (-9.1, Z + 1.80), (-10.2, Z + 1.80), (-10.75, Z + 1.55), (-10.85, Z - .10), (-10.5, Z - .32), (-9.6, Z - .30)], .13, 'paint')
    stands(h, 1.5, 9); g.place('seat_1', (3.9, .25, Z)); g.place('muzzle_mg', (6.95, 0, Z + 1.0)); g.place('muzzle_mg_2', (-3.8, 0, Z + 1.0), (-1, 0, .2)); g.place('bomb', (.8, 0, LZ - .4))
    return exact(g, 17.68, 22.86).build('aircraft')


def virginia():
    """Vickers Virginia X, the old lady of the night bombers since 1924: length 15.93, span 26.72, height 5.54. Three bays of struts, wings slightly swept back, two engines between them, a biplane tail with two fins and a gunner behind it."""
    g = Model('Virginia', nivo()); h = g.part('hull'); Z = 2.65; e = 3.6
    secs = [(-9.6, Z + .30, .36, .36, .36, e), (-8.8, Z + .28, .42, .44, .44, e), (-5.0, Z + .16, .52, .62, .62, e), (.0, Z, .62, .78, .80, e), (3.8, Z, .62, .76, .80, e), (5.2, Z - .02, .56, .66, .74, e), (5.9, Z - .06, .38, .44, .54, e)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    ring_cockpit(h, 5.0, Z + .66, .44, back=False); windscreen(h, 3.7, Z + .74, .34, .32); ring_cockpit(h, -9.15, Z + .70, .36)
    h.box(5.35, 5.90, -.22, .22, Z - .62, Z - .30, 'canopy', .05)
    up = Wing([(.0, 2.40, 3.05, Z + 2.05, .10), (2.9, 2.40, 3.05, Z + 2.05, .10), (11.6, 1.30, 3.00, Z + 2.42, .10), (12.9, .85, 2.45, Z + 2.47, .09), (13.36, .35, 1.4, Z + 2.48, .08)]); lo = Wing([(.20, 2.10, 3.05, Z - .68, .10), (2.9, 2.10, 3.05, Z - .68, .10), (11.6, 1.00, 3.00, Z - .18, .10), (12.9, .55, 2.45, Z - .11, .09), (13.30, .05, 1.4, Z - .10, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); bays(h, up, lo, (2.75, 6.6, 10.6), (1.25, -.55), .15); rounds(h, up, hw, .0, 11.4, RWB(.85)); rounds(h, lo, hw, -.3, 11.4, None, RWB(.80), -6.0, Z + .20, RWB(.36))
    for s in (-1, 1):
        y = s * 2.75; N = Z + .42; T = Matrix.Translation((0, y, 0))
        loft(h, [(-1.9, N, .06, .10, .10), (-.4, N, .36, .42, .46, 3), (1.6, N, .42, .50, .56, 3), (2.5, N, .34, .38, .44), (3.0, N, .20, .20, .24)], 'paint', 12, T); h.box(2.40, 2.62, y - .34, y + .34, N - .62, N - .28, 'soot')
        pod(h, 3.0, y, N, .44, 2.0, 4.4); exhausts_at(h, y, [1.0 + .26 * j for j in range(5)], .42, N + .16); propeller(g, (3.06, y, N), 1.62, blades=2, spin=(.28, .18), name=f'screw_{1 if s > 0 else 2}', chord=.28, mat='wood', hub='paint', phase=80 if s > 0 else 25)
        for q in (1.0, -.5): h.beam((q, s * .60, Z + .60), (q + .15, s * 1.0, up.top(q, 1.0, -1)), .11, .045, 'paint2')
        wheel_of(h, (1.35, y, .66), .66, .30); wheel_of(h, (1.35, y + s * .42, .66), .66, .30); hub = (1.35, y + s * .21, .66)
        with h.levels(3): h.box(.75, 1.95, y - .1, y + .1 + s * .4, .05, 1.25, 'rubber')
        for x1, y1 in ((1.75, 2.75), (.10, 2.75), (1.2, 1.1)): h.beam(hub, (x1, s * y1, lo.top(x1, y1, -1)), .13, .08, 'paint2')
    for z in (Z + .38, Z + 1.72): tailplane(h, 3.0, -7.2, 1.9, 1.7, z)
    for s in (-1, 1):
        with h.at(Matrix.Translation((0, s * 1.9, 0))): fin(h, [(-7.4, Z + .30), (-7.6, Z + 1.75), (-7.9, Z + 1.95), (-9.3, Z + 1.95), (-9.55, Z + 1.7), (-9.6, Z + .25), (-9.3, Z + .05), (-7.8, Z + .05)], .10, 'paint')
        for x in (-7.6, -8.6): h.beam((x, s * 2.6, Z + .42), (x, s * 2.6, Z + 1.70), .08, .035, 'paint2')
    h.beam((-7.6, 0, Z), (-8.0, 0, Z - .95), .10, .10, 'steel'); stands(h, 1.35, 8); g.place('seat_1', (3.2, .3, Z)); g.place('muzzle_mg', (6.2, 0, Z + 1.05)); g.place('muzzle_mg_2', (-10.2, 0, Z + 1.05), (-1, 0, .2)); g.place('bomb', (.6, 0, Z - 1.0))
    return exact(g, 15.93, 26.72).build('aircraft')


def overstrand():
    """Boulton Paul Overstrand, the first bomber of the RAF with a gun turret moved by an engine; its older sister the Sidestrand had an open nose. Length 14.02, span 21.95, height 4.72. Aluminium, as a day bomber."""
    g = Model('Overstrand', silver()); h = g.part('hull'); Z = 2.50; e = 2.8
    secs = [(-8.0, Z + .52, .08, .16, .18), (-6.2, Z + .42, .26, .34, .36), (-3.0, Z + .16, .48, .66, .66, e), (.4, Z, .58, .84, .82, e), (3.4, Z, .58, .84, .82, e), (4.6, Z, .56, .70, .80, e), (5.05, Z, .52, .58, .76, e)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    N = 5.10; h.lathe([(0, .30), (.12, .50), (.45, .53), (1.25, .53), (1.50, .40), (1.62, .15), (1.63, 0)], 14, 'canopy', at(N, 0, Z - .78, ry=-90)); h.lathe([(0, .30), (.12, .505), (.40, .54), (.62, .54)], 14, 'paint', at(N, 0, Z - .785, ry=-90), caps=(1, 0))      # the turret in the nose: glass above, sheet below
    with h.levels(0):
        for k in range(8): a = tau * (k + .5) / 8; h.sweep([(N + q * cos(a), q * sin(a), Z - .78 + z) for q, z in ((.54, .6), (.54, 1.25), (.41, 1.50), (.16, 1.62))], .018, 'paint', 4)
        for z in (.90, 1.25): h.ring((N, 0, Z - .78 + z), (0, 0, 1), .54, .018, 'paint', 14, 4)
    h.tube((N + .45, 0, Z + .10), (N + 1.35, 0, Z + .12), .024, 'steel', n=5)
    can = [(2.0, Z + .80, .28, .05, .1), (2.5, Z + .80, .46, .40, .1), (3.6, Z + .78, .46, .40, .1), (4.2, Z + .68, .32, .06, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (2.5, 3.05, 3.6), .018); ring_cockpit(h, -2.7, Z + .74, .42)
    up = Wing([(.0, 2.20, 2.85, Z + 1.75, .11), (2.4, 2.20, 2.85, Z + 1.75, .11), (9.6, 1.75, 2.75, Z + 1.92, .11), (10.6, 1.35, 2.0, Z + 1.95, .10), (10.97, .85, 1.0, Z + 1.96, .08)]); lo = Wing([(.20, 1.35, 2.70, Z - .62, .11), (2.4, 1.35, 2.70, Z - .62, .11), (8.9, .90, 2.55, Z - .32, .11), (9.9, .45, 1.8, Z - .28, .10), (10.2, .0, .9, Z - .27, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); bays(h, up, lo, (2.35, 5.4, 8.6), (.75, -.75), .14); rounds(h, up, hw, .55, 9.2, RWB(.80)); rounds(h, lo, hw, -.3, 8.7, None, RWB(.72), -4.4, Z + .26, RWB(.40))
    for s in (-1, 1):
        y = s * 2.35; nacelle(g, h, s, y, 2.75, Z - .30, .66, .62, 4.2, 1.62, blades=2, spin=(.20, .12), depth=1.1)
        for q in (.9, -.5): h.beam((q, s * .55, Z + .66), (q + .3, s * .95, up.top(q + .3, .95, -1)), .10, .04, 'paint2')
        wheel_of(h, (1.15, y, .64), .64, .28); hub = (1.15, y - s * .20, .64)
        with h.levels(3): h.box(.55, 1.75, y - .16, y + .16, .05, 1.2, 'rubber')
        h.beam(hub, (1.30, y - s * .1, Z - .85), .13, .09, 'paint2'); h.beam(hub, (-.40, s * 2.2, lo.top(-.4, 2.2, -1)), .10, .06, 'paint2'); h.beam(hub, (.9, s * .55, Z - .78), .10, .06, 'paint2')
    fin(h, [(-6.6, Z + .74), (-7.1, Z + 2.05), (-7.5, Z + 2.40), (-8.4, Z + 2.45), (-9.0, Z + 2.15), (-9.1, Z + .75), (-8.8, Z + .35), (-8.1, Z + .35)], .15, 'paint'); tailplane(h, 3.0, -6.4, 2.1, 1.6, Z + .66, struts=-.45); tailwheel(h, -7.7, Z + .3, Z - .45, .22); stands(h, 1.15, 9)
    g.place('seat_1', (3.0, 0, Z + .2)); g.place('muzzle_mg', (N + 1.35, 0, Z + .12)); g.place('muzzle_mg_2', (-3.9, 0, Z + 1.15), (-1, 0, .2)); g.place('bomb', (.4, 0, Z - 1.0))
    return exact(g, 14.02, 21.95).build('aircraft')


def leo(four=False):
    """Lioré et Olivier LeO 20 BN3, France's night bomber of 1927: length 13.77, span 22.20, height 4.26. A narrow deep crate with a gunner's balcony in its nose, two engines on the lower wing, pairs of wheels under them.
    LeO 206: four engines, one behind the other in each pod, and a belly below; the table gives it the same measures."""
    g = Model('LeO206' if four else 'LeO20', coat(FRNIGHT, tuple(v * .92 for v in FRNIGHT))); h = g.part('hull'); Z = 2.35; e = 5.5
    secs = [(-7.9, Z + .62, .07, .20, .24, e), (-5.8, Z + .48, .28, .42, .52, e), (-2.4, Z + .16, .52, .80, .86, e), (.6, Z, .60, .98, .98, e), (3.6, Z, .60, .98, .96, e), (4.4, Z - .04, .59, .86, .92, e), (5.5, Z - .08, .55, .74, .82, e), (5.8, Z - .10, .46, .62, .68, 4)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    ring_cockpit(h, 5.05, Z + .70, .46, back=False); windscreen(h, 3.75, Z + .92, .46, .34); ring_cockpit(h, -2.2, Z + .92, .44)
    for s in (-1, 1):
        for x in (4.95, 2.6, .9): h.box(x - .18, x + .18, s * (hw(x, Z) - .02), s * (hw(x, Z) + .014), Z - .12, Z + .22, 'canopy')
    h.box(5.70, 5.83, -.30, .30, Z - .42, Z - .10, 'canopy')
    if four: h.prism([(-2.6, Z - .70), (2.9, Z - .92), (2.5, Z - 1.42), (-1.7, Z - 1.42)], -.42, .42, 'paint'); [h.box(-1.2, 1.9, s * .415, s * .432, Z - 1.28, Z - 1.02, 'canopy') for s in (-1, 1)]
    else: h.lathe([(0, .42), (.62, .40), (.70, .22), (.71, 0)], 10, 'paint2', at(-1.4, 0, Z - .84, ry=90))
    up = Wing([(.0, 1.95, 2.55, Z + 1.32, .11), (9.4, 1.95, 2.55, Z + 1.60, .11), (10.6, 1.70, 2.20, Z + 1.63, .10), (11.1, 1.20, 1.60, Z + 1.64, .08)]); lo = Wing([(.20, 1.85, 2.55, Z - .72, .12), (9.2, 1.85, 2.55, Z - .36, .11), (10.3, 1.60, 2.20, Z - .32, .10), (10.8, 1.10, 1.60, Z - .31, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); bays(h, up, lo, (2.35, 5.4, 8.7), (1.30, -.10), .14); rounds(h, up, hw, .65, 9.5, FR(.80)); rounds(h, lo, hw, .55, 9.3, None, FR(.80))
    for s in (-1, 1):
        y = s * 2.35; N = Z - .42; T = Matrix.Translation((0, y, 0)); x0 = -1.5 if four else -.9
        loft(h, [(x0, N, *((.44, .44, .46) if four else (.08, .10, .12))), (x0 + 1.0, N, .46, .46, .50), (1.8, N, .50, .50, .54), (2.4, N, .48, .48, .50)], 'paint', 14, T); open_radial(h, 2.72, y, N, .66, .42, 7 if four else 9, far=(2,))
        pod(h, 2.9, y, N, .50, 2.2, 4.2 if not four else 5.6); propeller(g, (3.02, y, N), 1.62, blades=2, spin=(.12, .09), name=f'screw_{1 if s > 0 else 2}', chord=.28, mat='wood', hub='metal', phase=80 if s > 0 else 25)
        if four: h.lathe([(0, .44), (.30, .60), (.36, .60), (.40, .30), (.50, .10), (.51, 0)], 12, 'engine', at(x0, y, N, rz=180)); propeller(g, (x0 - .52, y, N), 1.62, blades=2, spin=(.10, .09), name=f'screw_{3 if s > 0 else 4}', chord=.28, mat='wood', hub='metal', phase=20 if s > 0 else 130)
        for q in (1.2, -.2): h.beam((q, s * .55, Z + .84), (q + .1, s * .95, up.top(q, .95, -1)), .10, .04, 'paint2')
        for o in (-.24, .24): wheel_of(h, (1.25, y + o, .60), .60, .24)
        with h.levels(3): h.box(.65, 1.85, y - .38, y + .38, .05, 1.2, 'rubber')
        for x1 in (1.75, .45): h.beam((1.25, y, .60), (x1, y, N - .42), .15, .09, 'paint2')
        h.beam((1.25, y, .62), (1.1, s * .55, Z - .92), .10, .06, 'paint2')
    fin(h, [(-5.6, Z + .90), (-6.7, Z + 2.25), (-7.15, Z + 2.50), (-7.9, Z + 2.50), (-8.45, Z + 2.2), (-8.55, Z + .55), (-8.2, Z + .32), (-6.4, Z + .7)], .15, 'paint'); stripes(h, (-8.50, -8.24, -7.98, -7.72), Z + .60, Z + 2.32, t=.08); tailplane(h, 2.9, -5.9, 1.95, 1.5, Z + .86, struts=-.50); tailskid(h, -7.4, Z + .3, Z - .42); stands(h, 1.25, 9)
    g.place('seat_1', (3.2, .25, Z + .3)); g.place('muzzle_mg', (6.2, 0, Z + 1.1)); g.place('muzzle_mg_2', (-3.4, 0, Z + 1.35), (-1, 0, .2)); g.place('bomb', (.4, 0, Z - 1.1))
    return exact(g, 13.77, 22.20).build('aircraft')


ALL = dict(bulldog=bulldog, i5=i5, tb1=lambda: tupolev('TB1', 18.00, 28.70, 1.0), r6=lambda: tupolev('R6', 15.06, 23.20, .82), heyford=heyford, virginia=virginia, overstrand=overstrand, leo20=leo, leo206=lambda: leo(True))
if __name__ == '__main__':
    for n in [a for a in sys.argv if a in ALL] or ALL: run(ALL[n], kind='aircraft')

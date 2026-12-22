"""The types flown most in September 1939 that planes.py and planes2.py have not: length and span from the tables of the English Wikipedia (read December 2026), forced on the shape at the end (air.exact);
outlines by eye after photographs and small drawings on Commons, heights and chords within some 15 cm."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
from planes import spat, bomb, parasol, pzl11, KHAKI, POLISHBLUE
from planes2 import (french, british, rounds, stripes, nacelle, glazed, red_stars, exhausts, tailwheel, headrest, FR, RB, RWB, SOVGREEN, SOVBLUE, NIGHT, SKY, FRKHAKI, FRBLUE)
import check


def bloch210():
    """Bloch MB.210 Bn.5: length 18.83, span 22.82. A body like a crate, a glazed tower for a nose, a very thick low wing, a tall three-cornered fin."""
    g = Model('Bloch210', french(2.1, 4.6)); h = g.part('hull'); Z = 2.85; e = 5
    secs = [(-10.6, Z + .55, .10, .22, .30, e), (-8.0, Z + .42, .38, .50, .62, e), (-4.0, Z + .16, .66, .84, .92, e), (.0, Z, .74, .98, 1.02, e), (4.0, Z, .74, .98, 1.02, e), (6.2, Z - .02, .70, .86, .96, e)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    h.box(6.15, 7.05, -.66, .66, Z - .95, Z - .55, 'paint', .10); h.lathe([(-.55, .60), (.60, .62), (.95, .50), (1.12, .20), (1.13, 0)], 12, 'canopy', at(6.62, 0, Z + .0, ry=-90))
    for k in range(8): a = tau * (k + .5) / 8; h.beam((6.62 + .625 * cos(a), .625 * sin(a), Z - .55), (6.62 + .625 * cos(a), .625 * sin(a), Z + .60), .05, .03, 'paint')
    for z in (Z - .02, Z + .60): h.ring((6.62, 0, z), (0, 0, 1), .625, .025, 'paint', 12, 4)
    h.tube((7.1, .1, Z + .3), (7.95, .1, Z + .35), .024, 'steel', n=5)
    for s in (-1, 1):
        for x in (3.0, 3.7, 4.4, 5.1): h.box(x - .22, x + .22, s * .735, s * .755, Z + .18, Z + .58, 'canopy')
    can = [(3.4, Z + .92, .34, .05, .1), (3.8, Z + .94, .56, .38, .1, 4), (4.9, Z + .92, .56, .40, .1, 4), (5.4, Z + .86, .42, .08, .1, 4)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (3.8, 4.35, 4.9), .022)
    turret(h, -2.2, Z + .94, .46, .42); h.lathe([(0, .44), (.75, .42), (.85, .25), (.86, 0)], 10, 'paint2', at(-1.6, 0, Z - .95, ry=90)); h.tube((-1.9, 0, Z - 1.55), (-2.8, 0, Z - 1.70), .024, 'steel', n=5)
    w = Wing([(.72, 2.95, 4.55, Z - .55, .20), (3.6, 2.60, 4.05, Z - .38, .19), (8.4, 1.55, 2.80, Z + .16, .16), (10.7, .90, 1.95, Z + .42, .13), (11.41, .15, .75, Z + .50, .09)]); w.draw(h, 'paint'); rounds(h, w, hw, .05, 9.3, FR(.72), FR(.72))
    for s in (-1, 1): nacelle(g, h, s, s * 3.15, 4.55, Z - .42, .76, 1.25, 5.6, 1.70, spin=(.24, .15), gear_=(((2.1, Z - 1.05), (.12, -1.18), .58, .30), dict(back=98, fork=.27)), depth=1.25)
    fin(h, [(-8.0, Z + .95), (-10.3, Z + 3.30), (-10.75, Z + 3.35), (-11.15, Z + 3.0), (-11.25, Z + .4), (-10.7, Z + .25), (-8.6, Z + .7)], .18, 'paint'); stripes(h, (-11.22, -10.98, -10.74, -10.50), Z + .75, Z + 2.95, t=.09); tailplane(h, 3.6, -8.6, 2.2, 1.6, Z + .92, struts=-.55); tailwheel(h, -9.9, Z + .1, Z - .55, .24); stands(h, 2.2, 8)
    g.place('seat_1', (4.6, .3, Z + .4)); g.place('muzzle_mg', (7.95, .1, Z + .35)); g.place('muzzle_mg_2', (-3.4, 0, Z + 1.2), (-1, 0, .2)); g.place('bomb', (.5, 0, Z - 1.1))
    return exact(g, 18.83, 22.82).build('aircraft')


def anson():
    """Avro Anson I, coastal scout: length 12.88, span 17.22; a cabin with a long row of windows, two small engines with bumps on their cowlings, a turret."""
    g = Model('Anson', british(1.75, 3.4)); h = g.part('hull'); Z = 2.05; e = 3
    secs = [(-7.0, Z + .30, .05, .14, .16, e), (-5.2, Z + .24, .28, .40, .44, e), (-2.6, Z + .10, .52, .74, .72, e), (-.2, Z, .60, .84, .80, e), (2.2, Z, .58, .78, .78, e), (3.6, Z - .08, .46, .56, .62, e), (4.5, Z - .16, .24, .26, .32), (4.75, Z - .18, .08, .08, .10)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for s in (-1, 1):
        for k in range(8): x = -1.75 + k * .55; h.sheet([(x - .24, s * (hw(x, Z + .22) + .012), Z + .22), (x + .24, s * (hw(x, Z + .22) + .012), Z + .22), (x + .24, s * (hw(x, Z + .60) + .012), Z + .60), (x - .24, s * (hw(x, Z + .60) + .012), Z + .60)], [(0, 1, 2, 3) if s < 0 else (3, 2, 1, 0)], .008, 'canopy')
    can = [(1.9, Z + .66, .30, .10, .1), (2.3, Z + .62, .50, .40, .1, 3), (2.9, Z + .46, .50, .42, .1, 3), (3.5, Z + .34, .36, .10, .1, 3)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (2.3, 2.6, 2.9), .02); turret(h, -2.7, Z + .74, .44, .58)
    w = Wing([(.55, 1.70, 3.35, Z - .55, .17), (2.4, 1.62, 3.10, Z - .50, .16), (6.6, .85, 1.85, Z - .06, .13), (8.1, .40, 1.05, Z + .10, .11), (8.61, -.05, .42, Z + .15, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.05, 6.6, RB(.75), RWB(.6), -4.3, Z + .18, RB(.34))
    for s in (-1, 1):
        nacelle(g, h, s, s * 2.35, 2.95, Z - .42, .52, .85, 3.9, 1.12, blades=2, spin=(.20, .12), gear_=(((1.25, Z - .72), (.10, -.93), .42, .22), dict(back=70, fork=.18)))
        for k in range(7): a = tau * k / 7 + .2; h.lathe([(0, .02), (.08, .07), (.34, .07), (.46, .02)], 5, 'paint', at(2.30, s * 2.35 + cos(a) * .50, Z - .42 + sin(a) * .50))
    fin(h, [(-5.4, Z + .60), (-6.0, Z + 1.45), (-6.5, Z + 1.80), (-7.1, Z + 1.72), (-7.45, Z + 1.25), (-7.45, Z + .2), (-7.1, Z + .05), (-6.0, Z + .35)], .13, 'paint'); tailplane(h, 2.75, -5.3, 1.85, 1.25, Z + .42); tailwheel(h, -6.3, Z + .05, Z - .55, .17); stands(h, 1.35, 9)
    g.place('seat_1', (2.4, .25, Z + .2)); g.place('muzzle_mg', (3.6, .3, Z)); g.place('muzzle_mg_2', (-3.9, 0, Z + 1.1), (-1, 0, .2)); g.place('bomb', (.3, 0, Z - .85))
    return exact(g, 12.88, 17.22).build('aircraft')


def mureaux():
    """ANF Les Mureaux 115 R2, the scouts of the French corps: length 9.98, span 15.40 (those of the 113); the wing on struts above a slim metal body, a water-cooled engine with its radiator for a chin."""
    Z = 1.95
    def marks(h, w, hw): rounds(h, w, hw, .35, 6.0, FR(.62), FR(.62)); stripes(h, (-6.20, -6.00, -5.80, -5.60), Z + .20, Z + 1.35)
    def more(h):
        exhausts(h, [2.3 + .22 * k for k in range(6)], .38, Z + .16); loft(h, [(1.7, Z - .50, .16, .1, .05), (2.3, Z - .52, .32, .1, .28, 3), (3.35, Z - .38, .30, .1, .34, 3)], 'paint', 10); h.box(3.355, 3.36, -.26, .26, Z - .66, Z - .40, 'soot')
        windscreen(h, .55, Z + .50, .20, .28); windscreen(h, -.95, Z + .52, .20, .22); h.lathe([(0, .42), (.07, .42)], 12, 'steel', at(-1.4, 0, Z + .50, ry=-90))
    return parasol('Mureaux115', french(1.55, 2.8), Z, 15.4, (1.65, 2.35, 2.35, 2.05), 9.98, Z + 1.10, [(-5.9, Z + .36, .05, .12, .14), (-4.2, Z + .28, .20, .28, .32), (-2.0, Z + .12, .38, .44, .52), (.4, Z, .46, .52, .60), (2.2, Z - .02, .42, .44, .56), (3.4, Z - .04, .28, .26, .32)],
                   None, None, marks, ((3.45, 0, Z - .04), 1.55, 3, (.44, .26)), (1.1, -.10, 3.3), (1.25, 1.20, .42), (-5.35, Z + .42, 0, 1.40, 2.1, 1.50), more=more)


def db3():
    """Ilyushin DB-3B, the long-range bomber: length 14.22, span 21.44; a blunt glazed nose, a broad wing with round tips, engines set close to the body."""
    g = Model('DB3', paints(SOVGREEN, SOVBLUE, line=1.95, size=4)); h = g.part('hull'); Z = 2.35
    secs = [(-8.0, Z + .46, .06, .12, .14), (-6.2, Z + .36, .28, .36, .40), (-3.6, Z + .18, .50, .62, .64), (-.8, Z + .04, .60, .78, .78), (2.0, Z, .62, .80, .82), (4.0, Z, .60, .72, .78)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    glazed(h, [(3.98, Z, .595, .71, .77), (4.6, Z + .02, .58, .68, .66), (5.1, Z + .04, .46, .52, .50), (5.4, Z + .05, .16, .18, .18)], (4.05, 4.55, 5.0), 14); h.tube((5.2, 0, Z + .15), (6.0, 0, Z + .18), .024, 'steel', n=5)
    can = [(1.3, Z + .70, .28, .05, .1), (1.8, Z + .72, .42, .36, .1), (2.8, Z + .68, .42, .38, .1), (3.5, Z + .60, .30, .06, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (1.8, 2.3, 2.8), .018); turret(h, -1.9, Z + .72, .42, .40)
    w = Wing([(.55, 2.15, 4.55, Z - .30, .16), (3.0, 2.0, 4.00, Z - .22, .15), (7.6, 1.15, 2.90, Z + .22, .12), (9.9, .60, 1.90, Z + .46, .10), (10.72, -.10, .70, Z + .54, .08)]); w.draw(h, 'paint'); red_stars(h, w, hw, -.35, 8.3, .80, -4.9, Z + .26, .34, -8.1, Z + 1.25, .36)
    for s in (-1, 1): nacelle(g, h, s, s * 2.55, 3.85, Z - .20, .70, 1.20, 5.4, 1.62, spin=(.24, .15), gear_=(((1.6, Z - .70), (.10, -1.13), .52, .28), dict(back=98, fork=.24)), depth=1.15)
    fin(h, [(-6.0, Z + .70), (-6.9, Z + 1.70), (-7.5, Z + 2.10), (-8.1, Z + 2.05), (-8.5, Z + 1.55), (-8.55, Z + .5), (-8.0, Z + .3), (-6.8, Z + .5)], .16, 'paint'); tailplane(h, 3.2, -6.1, 2.05, 1.35, Z + .52); tailwheel(h, -7.2, Z + .1, Z - .50, .20); stands(h, 1.75, 9)
    g.place('seat_1', (2.3, 0, Z + .2)); g.place('muzzle_mg', (6.0, 0, Z + .18)); g.place('muzzle_mg_2', (-3.0, 0, Z + 1.0), (-1, 0, .2)); g.place('bomb', (.3, 0, Z - .9))
    return exact(g, 14.22, 21.44).build('aircraft')


def lublin():
    """Lublin R.XIII, the eyes of Poland's armies beside the Czapla: length 8.20, span 13.25; bare cylinders round the nose, two open cockpits."""
    Z = 1.80
    def marks(h, w, hw):
        for s in (-1, 1): poland(h, w, .15, s * 5.0, .50)
        for s in (-1, 1):
            with h.levels(0, 1): chequer(lambda o, m, k, s=s: h.shell([(x, s * (.055 + .003 * k), z) for x, z in o], [list(range(4)) if s < 0 else list(range(4))[::-1]], m, None, False), (-4.80, Z + .85), .18, s)
    def more(h):
        for k in range(9): a = tau * k / 9 + .2; h.beam((2.05, cos(a) * .26, Z + sin(a) * .26), (2.05, cos(a) * .58, Z + sin(a) * .58), .16, .13, 'engine'); h.beam((2.12, cos(a) * .50, Z + sin(a) * .50), (1.70, cos(a) * .44, Z + sin(a) * .44), .03, .03, 'steel')
        h.lathe([(1.75, .40), (2.10, .26), (2.18, .10), (2.2, 0)], 10, 'steel', at(0, 0, Z), caps=(0, 0)); windscreen(h, .20, Z + .46, .19, .26); windscreen(h, -1.05, Z + .46, .19, .20); h.lathe([(0, .38), (.06, .38)], 12, 'steel', at(-1.5, 0, Z + .45, ry=-90))
    return parasol('LublinR13', paints(KHAKI, POLISHBLUE, line=1.35), Z, 13.25, (1.10, 2.05, 2.05, 1.70), 8.20, Z + 1.02, [(-5.2, Z + .28, .05, .10, .12), (-3.8, Z + .22, .19, .26, .30), (-1.8, Z + .10, .36, .42, .46), (.4, Z, .42, .46, .50), (1.8, Z, .38, .38, .40)],
                   None, None, marks, ((2.25, 0, Z), 1.35, 2, None, 'wood'), (.7, -.10, 3.1), (.90, 1.05, .38), (-4.45, Z + .36, 0, 1.25, 1.85, 1.25), more=more)


def breguet27():
    """Breguet 270: length 9.76, span 17.01, lower wing 7.58. A large upper wing carried by one slanting strut on each side, a short body and behind it only a thin beam with the tail."""
    g = Model('Breguet27', french(1.65, 2.8)); h = g.part('hull'); Z = 2.0
    loft(h, [(-6.0, Z + .16, .07, .10, .10), (-2.6, Z + .10, .13, .20, .22), (-1.8, Z + .04, .16, .24, .30)], 'paint', 10)
    secs = [(-2.05, Z + .06, .20, .34, .40, 3), (-1.6, Z + .02, .38, .56, .62, 3), (.2, Z, .46, .58, .68, 3), (1.8, Z, .42, .46, .60, 3), (2.9, Z - .02, .30, .30, .40, 3), (3.2, Z - .02, .22, .22, .28)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    exhausts(h, [1.7 + .22 * k for k in range(6)], .40, Z + .18); h.box(.8, 1.35, -.32, .32, Z - .95, Z - .55, 'paint2', .06); h.box(1.351, 1.355, -.28, .28, Z - .92, Z - .60, 'soot'); windscreen(h, .55, Z + .52, .21, .27); windscreen(h, -.75, Z + .55, .21, .20); h.lathe([(0, .42), (.07, .42)], 12, 'steel', at(-1.25, 0, Z + .55, ry=-90)); h.tube((-1.35, 0, Z + .72), (-2.15, 0, Z + .95), .022, 'steel', n=5)
    up = Wing([(.0, 1.70, 2.60, Z + 1.25, .11), (5.6, 1.62, 2.55, Z + 1.32, .11), (7.6, 1.40, 2.05, Z + 1.36, .10), (8.5, .85, .85, Z + 1.38, .08)]); lo = Wing([(.12, .75, 1.55, Z - .52, .13), (3.0, .65, 1.35, Z - .46, .13), (3.79, .35, .65, Z - .44, .10)]); up.both(h, 'paint'); lo.both(h, 'paint'); rounds(h, up, hw, .45, 6.6, FR(.62), FR(.62))
    for s in (-1, 1):
        with h.levels(3): h.beam((.10, s * 2.9, Z - .40), (.55, s * 4.6, Z + 1.28), .50, .16, 'paint2')
        h.beam((.25, s * 2.9, Z - .40), (.70, s * 4.6, Z + 1.28), .26, .07, 'paint2'); h.beam((.0, s * 2.9, Z - .40), (-.20, s * 4.5, Z + 1.28), .14, .05, 'paint2')
        for x in (.9, -.3): h.beam((x, s * .30, Z + .45), (x + .05, s * .55, Z + 1.22), .08, .035, 'paint2')
        spat(h, .75, s * 1.55, (Z - .50, 1.0), .44, .20); h.tube((.2, s * 1.0, Z - .5), (.55, s * 1.4, .55), .03, 'paint2', n=5)
        for y in (2.2, 2.8): bomb(h, (.05, s * y, Z - .74), .10, 1.0)
    fin(h, [(-4.9, Z + .24), (-5.4, Z + 1.05), (-5.8, Z + 1.35), (-6.3, Z + 1.32), (-6.6, Z + .95), (-6.6, Z - .30), (-6.2, Z - .35), (-5.4, Z + .0)], .10, 'paint'); stripes(h, (-6.58, -6.38, -6.18, -5.98), Z - .15, Z + 1.18); tailplane(h, 2.2, -4.9, 1.55, 1.15, Z + .30); h.beam((-5.6, 0, Z), (-5.95, 0, Z - .75), .06, .07, 'steel')
    propeller(g, (3.25, 0, Z - .02), 1.55, blades=2, spin=(.36, .22), chord=.26, mat='bare', hub='paint'); stands(h, .75, 11); g.place('seat_1', (.1, 0, Z + .1)); g.place('seat_2', (-1.2, 0, Z + .1), (-1, 0, 0)); g.place('muzzle_mg', (-2.15, 0, Z + .95), (-1, 0, .3)); g.place('bomb', (0, 2.2, Z - .7))
    return exact(g, 9.76, 17.01).build('aircraft')


def hampden():
    """Handley Page Hampden I: length 16.33, span 21.08; a deep narrow body, a thin boom behind it, two fins, sharply tapered wings."""
    g = Model('Hampden', british(2.3, 4.2, NIGHT)); h = g.part('hull'); Z = 2.55
    loft(h, [(-9.0, Z + .62, .10, .14, .16), (-6.0, Z + .56, .20, .26, .30), (-3.2, Z + .46, .32, .38, .46)], 'paint', 12)
    secs = [(-4.0, Z + .40, .26, .38, .40, 2.6), (-2.6, Z + .16, .42, .66, .84, 2.8), (.0, Z, .46, .90, .98, 3), (3.0, Z, .46, .92, .96, 3), (4.4, Z - .04, .44, .70, .88, 2.8)]; loft(h, secs, 'paint', 16); hw = half_width(secs + [(-9.0, Z + .62, .10, .14, .16)])
    glazed(h, [(4.38, Z - .04, .435, .69, .87), (5.2, Z - .10, .41, .56, .72), (5.8, Z - .16, .30, .36, .46), (6.1, Z - .18, .10, .12, .16)], (4.45, 5.0, 5.6), 14)
    can = [(1.5, Z + .84, .24, .05, .1), (2.0, Z + .86, .38, .40, .1), (3.3, Z + .78, .38, .42, .1), (4.1, Z + .62, .26, .06, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (2.0, 2.6, 3.3), .018)
    back = [(-3.6, Z + .68, .20, .05, .1), (-3.0, Z + .74, .34, .34, .1), (-2.2, Z + .80, .34, .34, .1), (-1.6, Z + .82, .22, .05, .1)]; loft(h, back, 'canopy', 10, smooth=False); hoops(h, back, (-3.0, -2.2), .018); h.lathe([(-.9, .30), (.0, .36), (.45, .24), (.6, 0)], 10, 'canopy', at(-3.2, 0, Z - .42, rz=180))
    for y in (-.08, .08): h.tube((-3.2, y, Z + 1.0), (-4.3, y, Z + 1.2), .02, 'steel', n=4); h.tube((-3.6, y, Z - .5), (-4.5, y, Z - .65), .02, 'steel', n=4)
    w = Wing([(.42, 2.35, 4.60, Z + .10, .17), (3.0, 1.95, 3.75, Z + .20, .16), (6.6, 1.10, 2.35, Z + .52, .12), (9.6, .40, 1.15, Z + .80, .10), (10.54, .0, .45, Z + .88, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.18, 7.7, RB(.74), None, -5.2, Z + .55, RB(.21))
    for s in (-1, 1): nacelle(g, h, s, s * 2.75, 3.95, Z - .02, .72, 1.25, 5.8, 1.75, spin=(.24, .15), gear_=(((1.55, Z - .62), (.12, -1.41), .55, .28), dict(back=98, fork=.25)), depth=1.15)
    tailplane(h, 3.0, -8.1, 1.65, 1.15, Z + .70)
    for s in (-1, 1):
        with h.at(Matrix.Translation((0, s * 2.35, 0))): fin(h, [(-8.2, Z + .75), (-8.6, Z + 1.55), (-9.0, Z + 1.80), (-9.4, Z + 1.70), (-9.65, Z + 1.2), (-9.6, Z + .3), (-9.2, Z + .05), (-8.6, Z + .3)], .11, 'paint')
    tailwheel(h, -7.8, Z + .4, Z - .35, .19); stands(h, 1.7, 9); g.place('seat_1', (2.8, 0, Z + .4)); g.place('muzzle_mg', (4.4, .2, Z + .6)); g.place('muzzle_mg_2', (-4.3, 0, Z + 1.2), (-1, 0, .2)); g.place('bomb', (.5, 0, Z - 1.0))
    return exact(g, 16.33, 21.08).build('aircraft')


def amiot143():
    """Amiot 143 M: length 18.24, span 24.53. The wing so thick that a man could crawl to the engines, under the body a second storey with windows, wheels in huge trousers."""
    g = Model('Amiot143', french(2.6, 4.8)); h = g.part('hull'); Z = 3.15; e = 3.5
    secs = [(-9.6, Z + .30, .12, .22, .26, e), (-6.0, Z + .20, .42, .54, .56, e), (-2.0, Z + .06, .62, .80, .74, e), (2.0, Z, .64, .84, .76, e), (5.4, Z, .62, .78, .74, e), (6.4, Z, .52, .60, .62, e)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    lower = [(-3.6, Z - 1.10, .24, .40, .20, 4), (-2.6, Z - 1.25, .46, .60, .58, 4), (3.4, Z - 1.25, .50, .60, .62, 4), (4.6, Z - 1.10, .42, .50, .46, 4), (5.2, Z - .95, .20, .30, .24, 4)]; loft(h, lower, 'paint', 14)
    for s in (-1, 1):
        for k in range(8): x = -2.2 + k * .72; h.box(x - .26, x + .26, s * .485, s * .515, Z - 1.42, Z - 1.02, 'canopy')
    glazed(h, [(6.38, Z, .515, .595, .615), (7.0, Z + .02, .50, .56, .54), (7.4, Z + .03, .34, .38, .36), (7.6, Z + .04, .12, .12, .12)], (6.45, 7.0, 7.35), 12); h.tube((7.4, 0, Z + .1), (8.2, 0, Z + .15), .024, 'steel', n=5)
    can = [(3.7, Z + .74, .30, .05, .1), (4.1, Z + .76, .46, .36, .1, 3), (5.0, Z + .74, .46, .38, .1, 3), (5.5, Z + .68, .32, .06, .1, 3)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (4.1, 4.55, 5.0), .02); turret(h, -2.6, Z + .76, .46, .44)
    w = Wing([(.20, 3.05, 5.35, Z + .08, .20), (3.4, 2.85, 4.95, Z + .16, .19), (8.6, 1.75, 3.65, Z + .36, .15), (11.6, 1.05, 2.60, Z + .48, .12), (12.26, .45, 1.25, Z + .52, .09)]); w.draw(h, 'paint'); rounds(h, w, hw, .0, 10.0, FR(.85), FR(.85))
    for s in (-1, 1):
        nacelle(g, h, s, s * 2.95, 4.75, Z + .05, .74, 1.30, 5.0, 1.70, spin=(.24, .15), depth=1.15)
        T = Matrix.Translation((1.5, s * 2.35, 0)); loft(h, [(-1.75, .75, .06, .10, .10), (-.90, .72, .24, .42, .44), (.10, .72, .32, .72, .56), (.80, .70, .26, .46, .40), (1.10, .68, .06, .10, .10)], 'paint', 12, T); wheel_of(h, (1.5, s * 2.35, .62), .62, .36)
        h.beam((1.5, s * 2.35, 1.3), (1.7, s * 2.65, Z - .30), .55, .16, 'paint', .70, .20); h.beam((1.2, s * 2.25, 1.1), (.6, s * .55, Z - 1.2), .16, .08, 'paint2')
        with h.levels(3): h.box(.1, 2.5, s * 2.08, s * 2.62, .15, 1.45, 'paint')
    fin(h, [(-7.6, Z + .62), (-9.2, Z + 2.35), (-9.7, Z + 2.75), (-10.4, Z + 2.70), (-10.8, Z + 2.1), (-10.8, Z + .2), (-10.2, Z + .05), (-8.4, Z + .4)], .18, 'paint'); stripes(h, (-10.78, -10.50, -10.22, -9.94), Z + .5, Z + 2.45, t=.09); tailplane(h, 4.0, -7.9, 2.5, 1.8, Z + .55, struts=-.45); tailwheel(h, -9.2, Z, Z - .95, .26); stands(h, 1.7, 8)
    g.place('seat_1', (4.6, 0, Z + .3)); g.place('muzzle_mg', (8.2, 0, Z + .15)); g.place('muzzle_mg_2', (-3.8, 0, Z + 1.1), (-1, 0, .2)); g.place('bomb', (0, 0, Z - 1.9))
    return exact(g, 18.24, 24.53).build('aircraft')


def bloch131():
    """Bloch MB.131: length 17.85, span 20.27; the modern-looking scout that was shot down whenever it flew by day."""
    g = Model('Bloch131', french(2.1, 4.0)); h = g.part('hull'); Z = 2.45
    secs = [(-9.6, Z + .34, .08, .14, .16), (-7.4, Z + .30, .30, .40, .44), (-4.4, Z + .16, .50, .66, .68), (-1.0, Z + .02, .58, .80, .82), (2.4, Z, .58, .78, .82), (4.6, Z - .02, .54, .66, .74)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    glazed(h, [(4.58, Z - .02, .535, .65, .73), (5.4, Z - .08, .50, .56, .64), (6.1, Z - .14, .34, .36, .42), (6.45, Z - .16, .12, .12, .14)], (4.65, 5.3, 5.9), 14); h.tube((6.2, 0, Z - .1), (7.0, 0, Z - .08), .024, 'steel', n=5)
    can = [(1.8, Z + .70, .26, .05, .1), (2.3, Z + .72, .42, .36, .1), (3.5, Z + .68, .42, .38, .1), (4.2, Z + .56, .28, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (2.3, 2.9, 3.5), .018); turret(h, -2.6, Z + .74, .44, .42); h.box(-3.2, -2.0, -.36, .36, Z - 1.15, Z - .70, 'paint2', .10)
    w = Wing([(.52, 2.05, 3.95, Z - .38, .17), (3.0, 1.90, 3.45, Z - .26, .16), (7.4, 1.10, 2.35, Z + .16, .13), (9.4, .60, 1.45, Z + .36, .10), (10.13, .10, .55, Z + .42, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, .0, 8.1, FR(.68), FR(.68))
    for s in (-1, 1): nacelle(g, h, s, s * 2.70, 3.75, Z - .22, .68, 1.25, 5.8, 1.60, spin=(.38, .22), gear_=(((1.55, Z - .72), (.10, -1.21), .52, .27), dict(back=98, fork=.24)), depth=1.2)
    fin(h, [(-7.3, Z + .62), (-8.2, Z + 1.95), (-8.8, Z + 2.35), (-9.5, Z + 2.30), (-10.0, Z + 1.7), (-10.05, Z + .3), (-9.5, Z + .1), (-8.0, Z + .4)], .16, 'paint'); stripes(h, (-10.02, -9.76, -9.50, -9.24), Z + .5, Z + 2.05, t=.085); tailplane(h, 3.3, -7.3, 2.05, 1.40, Z + .46); tailwheel(h, -8.6, Z + .1, Z - .65, .21); stands(h, 1.7, 9)
    g.place('seat_1', (3.0, 0, Z + .2)); g.place('muzzle_mg', (7.0, 0, Z)); g.place('muzzle_mg_2', (-3.7, 0, Z + 1.0), (-1, 0, .2)); g.place('bomb', (0, 0, Z - .9))
    return exact(g, 17.85, 20.27).build('aircraft')


ALL = dict(bloch210=bloch210, anson=anson, mureaux=mureaux, db3=db3, lublin=lublin, breguet27=breguet27, hampden=hampden, amiot143=amiot143, bloch131=bloch131, p7=lambda: pzl11('P7', 7.16, 10.30))
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')

"""Scouts, flying boats and old fighters of September 1939, the rest of data/oob/air_units.tsv: length and span from the tables of the English Wikipedia (read December 2026), forced on the shape at the end (air.exact);
outlines by eye after photographs and small drawings on Commons. No insignia of the regime on tails. The boats rest on their keels, the seaplanes on their floats."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
from planes import spat, bomb, parasol, german_marks, BLACKGREEN, DARKGREEN, LIGHTBLUE
from planes2 import (french, british, rounds, stripes, nacelle, glazed, red_stars, exhausts, tailwheel, headrest, FR, RB, RWB, SOVGREEN, SOVBLUE, SKY, FRKHAKI, FRBLUE)
import check

seagreen = lambda line, size: paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=line, size=size)
RLM63 = (.585, .610, .555)


def pontoon(h, y, x0, x1, top, w):
    """A float from its stern to its bow; the keel at the ground."""
    l = x1 - x0; loft(h, [(x0, top - .14, .05, .08, .06, 2.6), (x0 + l * .22, top - .20, w * .6, .16, (top - .20) * .45, 2.4), (x0 + l * .46, top - .22, w * .95, .22, (top - .22) * .80, 2.4), (x0 + l * .50, top - .22, w, .22, top - .22, 2.4), (x0 + l * .76, top - .20, w * .9, .22, (top - .20) * .92, 2.4), (x0 + l * .93, top - .10, w * .55, .15, (top - .1) * .52), (x1, top - .02, .06, .06, .08)], 'paint', 12, Matrix.Translation((0, y, 0)))


def do18():
    """Dornier Do 18, the far-reaching eyes of the German navy: length 19.23, span 23.70. A slim boat with fins of its own to float on, over it on a tower the wing with one engine in front and one behind."""
    g = Model('Do18', seagreen(2.05, 4.0)); h = g.part('hull'); Z = 1.55
    secs = [(-10.4, Z + .80, .12, .24, .30, 2.6), (-7.6, Z + .52, .40, .46, .60, 2.8), (-4.0, Z + .22, .70, .66, 1.02, 3), (-1.6, Z + .12, .84, .78, 1.40, 3), (-1.5, Z + .12, .85, .78, 1.62, 3), (2.4, Z + .08, .86, .80, 1.62, 3), (5.2, Z + .18, .76, .70, 1.45, 2.8), (7.2, Z + .30, .50, .46, 1.00, 2.6), (8.3, Z + .42, .14, .16, .30)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    can = [(3.9, Z + .84, .30, .05, .1), (4.3, Z + .84, .50, .36, .1, 3), (4.9, Z + .82, .50, .32, .1, 3), (5.5, Z + .74, .36, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (4.3, 4.6, 4.9), .02)
    for x in (7.0, -3.4): h.lathe([(0, .44), (.14, .44)], 12, 'steel', at(x, 0, Z + (.72 if x > 0 else .92), ry=-90)); h.tube((x, .0, Z + 1.0), (x + (.9 if x > 0 else -.9), 0, Z + 1.15), .024, 'steel', n=5)
    for s in (-1, 1): T = Matrix.Translation((0, s * 1.75, 0)); loft(h, [(-2.8, Z - .45, .10, .06, .06), (-1.8, Z - .55, 1.00, .22, .26), (1.6, Z - .55, 1.10, .24, .30), (2.8, Z - .45, .50, .12, .12)], 'paint', 12, T)
    loft(h, [(-2.1, Z + 1.35, .10, .80, .70), (-1.2, Z + 1.35, .36, .80, .70), (1.0, Z + 1.35, .40, .80, .70), (2.2, Z + 1.35, .12, .80, .70)], 'paint', 10)
    W = Z + 2.05; w = Wing([(.0, 1.85, 3.60, W, .15), (3.6, 1.80, 3.55, W + .06, .14), (8.6, .95, 2.75, W + .22, .12), (11.0, .25, 1.70, W + .32, .10), (11.85, -.45, .55, W + .36, .08)]); w.draw(h, 'paint')
    N = W + .30; loft(h, [(-3.0, N, .28, .28, .30), (-2.2, N, .40, .42, .48), (.0, N + .02, .42, .46, .50), (2.2, N, .42, .42, .52), (3.05, N, .28, .28, .34)], 'paint', 12); h.box(3.0, 3.05, -.20, .20, N - .30, N - .02, 'soot'); exhausts(h, [1.0 + .24 * k for k in range(6)], .42, N + .10); exhausts(h, [-1.8 + .24 * k for k in range(5)], .42, N + .10)
    propeller(g, (3.12, 0, N), 1.65, blades=3, spin=(.36, .24), name='screw_1', chord=.24, hub='paint')
    T = (-3.08, 0, N); propeller(g, T, 1.65, blades=3, spin=(.10, .20), name='screw_2', chord=.24, hub='paint', phase=40)
    for s in (-1, 1):
        for x0, x1 in ((.9, .9), (-1.1, -1.0)): h.beam((x0, s * 2.45, Z - .40), (x1, s * 3.9, W - .10), .16, .06, 'paint2')
        h.beam((.8, s * 2.4, Z - .40), (-.9, s * 3.9, W - .10), .08, .04, 'paint2')
    german_marks(-.55, 8.9, .74, -5.6, Z + .22, .36)(h, w, hw)
    fin(h, [(-7.9, Z + 1.0), (-9.0, Z + 2.55), (-9.6, Z + 3.0), (-10.3, Z + 2.95), (-10.85, Z + 2.3), (-10.9, Z + .7), (-10.4, Z + .45), (-8.6, Z + .8)], .16, 'paint'); tailplane(h, 3.1, -8.5, 2.0, 1.4, Z + 1.55, struts=-.60)
    h.beam((-9.4, .1, Z + 1.30), (-9.4, -.1, Z + 1.30), .2, .1, 'paint')
    g.place('seat_1', (4.6, .3, Z + .3)); g.place('muzzle_mg', (7.9, 0, Z + 1.15)); g.place('muzzle_mg_2', (-4.3, 0, Z + 1.15), (-1, 0, .2)); g.place('bomb', (.6, 3.4, W - .4))
    return exact(g, 19.23, 23.70).build('aircraft')


def he59():
    """Heinkel He 59 B-2, the big seaplane for mines, torpedoes and sea rescue: length 17.40, span 23.70; two wings, two engines between them, two floats."""
    g = Model('He59', paints(RLM63, RLM63, size=4)); h = g.part('hull'); Z = 3.05
    secs = [(-10.2, Z + .30, .06, .22, .30, 3), (-7.0, Z + .22, .34, .46, .54, 3), (-3.0, Z + .10, .58, .66, .74, 3), (1.0, Z, .66, .70, .82, 3), (4.6, Z - .02, .62, .62, .78, 3), (6.0, Z - .04, .44, .42, .60, 2.8), (6.5, Z - .06, .18, .20, .28)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for x in (5.4, -3.2): h.lathe([(0, .46), (.12, .46)], 12, 'steel', at(x, 0, Z + (.55 if x > 0 else .72), ry=-90)); h.tube((x, 0, Z + .8), (x + (.9 if x > 0 else -.9), 0, Z + 1.0), .024, 'steel', n=5)
    windscreen(h, 3.6, Z + .62, .28, .30); loft(h, [(4.9, Z - .72, .20, .1, .05), (5.4, Z - .74, .40, .1, .34, 3), (6.0, Z - .62, .32, .1, .30, 3), (6.35, Z - .50, .12, .1, .12)], 'canopy', 10, smooth=False)
    up = Wing([(.0, 1.75, 3.40, Z + 1.95, .11), (8.6, 1.70, 3.40, Z + 2.12, .11), (11.1, 1.30, 2.60, Z + 2.17, .10), (11.85, .50, 1.00, Z + 2.18, .08)]); lo = Wing([(.20, 1.55, 3.30, Z - .55, .11), (8.2, 1.50, 3.25, Z - .28, .11), (10.6, 1.15, 2.50, Z - .20, .10), (11.35, .40, .95, Z - .18, .08)]); up.both(h, 'paint'); lo.both(h, 'paint')
    biplane(h, up, lo, 7.6, (.95, -1.0), (1.2, .9, Z + .62), wide=.16)
    for s in (-1, 1):
        balken(h, up, .0, s * 9.2, .90); balken(h, lo, -.2, s * 8.9, .90, -1); cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-5.4, Z + .16), .46, wide=.70, rim=.10)
        with h.at(Matrix.Translation((0, s * 2.35, 0))): loft(h, [(-1.4, Z + .48, .12, .14, .16), (-.4, Z + .45, .38, .40, .46), (1.6, Z + .42, .42, .44, .54), (2.9, Z + .40, .30, .30, .38)], 'paint', 12); h.box(2.88, 2.92, -.22, .22, Z + .05, Z + .30, 'soot')
        exhausts_side(h, s * 2.35, Z + .60); propeller(g, (2.98, s * 2.35, Z + .42), 1.75, blades=4, spin=(.30, .20), name=f'screw_{1 if s > 0 else 2}', chord=.24, mat='wood', hub='paint', phase=20 if s > 0 else 65)
        for x in (1.1, -.7):
            h.beam((x, s * 2.35, lo.top(x, 2.35)), (x, s * 2.35, Z + .1), .12, .05, 'paint2'); h.beam((x, s * 2.35, Z + .8), (x + .1, s * 2.7, up.top(x, 2.7, -1)), .10, .045, 'paint2')
        pontoon(h, s * 2.55, -4.3, 6.1, 1.25, .60)
        for x0, x1 in ((2.6, 1.2), (.9, 1.0), (-.6, -.9)): h.beam((x0, s * 2.55, 1.10), (x1, s * 2.45, Z - .45), .14, .06, 'paint2'); h.beam((x0, s * 2.45, 1.12), (x1, s * .60, Z - .55), .11, .05, 'paint2')
    h.tube((2.2, -2.4, 1.1), (2.2, 2.4, 1.1), .05, 'paint2', n=6)
    fin(h, [(-7.6, Z + .55), (-8.6, Z + 1.9), (-9.3, Z + 2.3), (-10.2, Z + 2.2), (-10.8, Z + 1.5), (-10.9, Z + .1), (-10.4, Z - .1), (-8.4, Z + .3)], .15, 'paint'); tailplane(h, 3.4, -7.7, 2.4, 1.8, Z + .50, struts=-.55)
    g.place('seat_1', (3.2, 0, Z + .1)); g.place('muzzle_mg', (6.3, 0, Z + 1.0)); g.place('muzzle_mg_2', (-4.1, 0, Z + 1.0), (-1, 0, .2)); g.place('bomb', (0, 0, Z - 1.0))
    return exact(g, 17.40, 23.70).build('aircraft')


def exhausts_side(h, y, z):
    for s in (-1, 1):
        for k in range(6): x = .9 + .26 * k; h.beam((x, y + s * .38, z), (x - .10, y + s * .47, z - .02), .07, .06, 'soot')


def he60():
    """Heinkel He 60, the catapult plane of the cruisers, in 1939 with the coastal squadrons: length 11.50, span 13.50."""
    g = Model('He60', paints(RLM63, RLM63, size=3)); h = g.part('hull'); Z = 2.55
    secs = [(-6.6, Z + .22, .05, .12, .16, 3), (-4.8, Z + .18, .24, .32, .38, 3), (-2.2, Z + .08, .44, .50, .58, 3), (.2, Z, .50, .56, .66, 3), (2.0, Z - .02, .46, .48, .62, 3), (3.4, Z - .06, .32, .32, .44)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for x in (-.45, -1.75): windscreen(h, x, Z + .52, .21, .26)
    h.lathe([(0, .42), (.07, .42)], 12, 'steel', at(-2.25, 0, Z + .52, ry=-90)); h.tube((-2.35, 0, Z + .70), (-3.15, 0, Z + .95), .022, 'steel', n=5); exhausts(h, [1.4 + .26 * k for k in range(6)], .42, Z + .16); loft(h, [(1.0, Z - .60, .18, .1, .05), (1.6, Z - .60, .34, .1, .34, 3), (2.6, Z - .52, .32, .1, .34, 3)], 'paint', 10); h.box(2.605, 2.61, -.27, .27, Z - .82, Z - .58, 'soot')
    up = Wing([(.0, 1.45, 2.10, Z + 1.32, .11), (4.8, 1.35, 2.10, Z + 1.40, .11), (6.3, 1.05, 1.60, Z + 1.43, .10), (6.75, .55, .65, Z + 1.44, .08)]); lo = Wing([(.15, .65, 2.05, Z - .56, .11), (4.6, .60, 2.05, Z - .38, .11), (6.0, .30, 1.55, Z - .32, .10), (6.45, -.15, .62, Z - .30, .08)]); up.both(h, 'paint'); lo.both(h, 'paint')
    biplane(h, up, lo, 4.3, (.15, -.95), (.95, .70, Z + .44))
    for s in (-1, 1):
        balken(h, up, .30, s * 5.2, .56); balken(h, lo, -.45, s * 5.0, .56, -1); cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-3.3, Z + .14), .30, wide=.70, rim=.10); pontoon(h, s * 1.35, -3.6, 4.4, .92, .42)
        for x0, x1 in ((2.0, 1.5), (-.6, -.5)): h.beam((x0, s * 1.35, .85), (x1, s * .42, Z - .50), .11, .05, 'paint2')
        h.beam((1.9, s * 1.35, .85), (-.4, s * .42, Z - .52), .08, .04, 'paint2'); h.beam((.4, s * 1.35, .85), (.2, s * 2.2, lo.top(.2, 2.2, -1)), .08, .04, 'paint2')
    for x in (1.9, -.6): h.tube((x, -1.3, .84), (x, 1.3, .84), .04, 'paint2', n=6)
    fin(h, [(-5.0, Z + .40), (-5.6, Z + 1.30), (-6.0, Z + 1.55), (-6.6, Z + 1.48), (-7.0, Z + 1.0), (-7.0, Z - .05), (-6.7, Z - .15), (-5.6, Z + .15)], .11, 'paint'); tailplane(h, 2.2, -5.0, 1.6, 1.15, Z + .34, struts=-.40)
    propeller(g, (3.45, 0, Z - .06), 1.65, blades=2, spin=(.40, .26), chord=.26, mat='wood', hub='paint'); g.place('seat_1', (-.9, 0, Z)); g.place('seat_2', (-2.2, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-3.1, 0, Z + .95), (-1, 0, .3))
    return exact(g, 11.50, 13.50).build('aircraft')


def ar68():
    """Arado Ar 68 E or F, in September 1939 the night fighters: length 9.50, span 11.00 above, 8.00 below; the narrow tall fin of all Arados, legs with a small spat."""
    g = Model('Ar68', paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=1.35, size=2.6)); h = g.part('hull'); Z = 1.80
    secs = [(-5.4, Z + .22, .05, .12, .14), (-3.9, Z + .18, .20, .32, .34), (-2.0, Z + .08, .38, .52, .54), (-.4, Z, .45, .56, .62), (1.2, Z - .02, .44, .50, .62), (2.4, Z - .04, .38, .38, .52), (3.0, Z - .05, .28, .28, .34)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    headrest(h, -1.35, Z + .46, .20, .26, 2.0); windscreen(h, -.50, Z + .54, .20, .28); exhausts(h, [1.2 + .24 * k for k in range(6)], .42, Z - .02); loft(h, [(1.0, Z - .56, .16, .1, .04), (1.5, Z - .56, .32, .1, .28, 3), (2.45, Z - .46, .30, .1, .28, 3)], 'paint', 10); h.box(2.455, 2.46, -.25, .25, Z - .70, Z - .50, 'soot')
    up = Wing([(.0, 1.10, 1.75, Z + .98, .11), (3.9, .95, 1.65, Z + 1.12, .11), (5.0, .62, 1.15, Z + 1.16, .10), (5.5, .18, .45, Z + 1.17, .08)]); lo = Wing([(.12, .55, 1.45, Z - .52, .11), (2.8, .45, 1.40, Z - .40, .11), (3.6, .18, .95, Z - .36, .10), (4.0, -.15, .36, Z - .35, .08)]); up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 2.95, (.20, -.35), (.70, .60, Z + .46), cross=False)
    for s in (-1, 1):
        balken(h, up, .10, s * 4.2, .46); balken(h, lo, -.25, s * 3.0, .40, -1); cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-2.9, Z + .14), .28, wide=.70, rim=.10); h.beam((.98, s * .98, .60), (.95, s * .34, Z - .50), .15, .10, 'paint'); T = Matrix.Translation((1.0, s * 1.05, 0))
        loft(h, [(-.55, .46, .03, .05, .05), (-.25, .42, .13, .17, .16), (.12, .42, .16, .24, .20), (.38, .42, .11, .16, .15), (.48, .42, .03, .05, .05)], 'paint', 10, T); wheel_of(h, (1.0, s * 1.05, .33), .33, .15)
        with h.levels(3): h.box(.55, 1.4, s * 1.05 - .15, s * 1.05 + .15, .05, .66, 'paint')
    fin(h, [(-4.7, Z + .30), (-4.95, Z + 1.05), (-5.25, Z + 1.55), (-5.6, Z + 1.60), (-5.95, Z + 1.15), (-5.95, Z + .10), (-5.7, Z - .08), (-5.0, Z + .1)], .10, 'paint'); tailplane(h, 1.75, -4.15, 1.20, .85, Z + .30, struts=-.36); tailwheel(h, -4.9, Z, Z - .50, .13)
    propeller(g, (3.05, 0, Z - .05), 1.55, blades=2, spin=(.38, .27), chord=.25, mat='wood', hub='paint'); stands(h, 1.0, 12); g.place('muzzle_mg', (1.8, .2, Z + .45)); g.place('seat_1', (-1.0, 0, Z))
    return exact(g, 9.50, 11.00).build('aircraft')


def he46():
    """Heinkel He 46 C, the old army scout: length 9.50, span 14.00; the wing swept a little back on slanting struts, bare cylinders."""
    Z = 1.95
    def more(h):
        for k in range(9): a = tau * k / 9 + .2; h.beam((2.30, cos(a) * .28, Z + sin(a) * .28), (2.30, cos(a) * .64, Z + sin(a) * .64), .17, .14, 'engine'); h.beam((2.38, cos(a) * .56, Z + sin(a) * .56), (1.90, cos(a) * .48, Z + sin(a) * .48), .03, .03, 'steel')
        h.lathe([(1.95, .44), (2.34, .28), (2.44, .10), (2.46, 0)], 10, 'steel', at(0, 0, Z), caps=(0, 0)); windscreen(h, .15, Z + .52, .20, .27); windscreen(h, -1.10, Z + .52, .20, .22); h.lathe([(0, .40), (.07, .40)], 12, 'steel', at(-1.6, 0, Z + .52, ry=-90))
    return parasol('He46', seagreen(1.5, 2.6), Z, 14.0, (1.30, 2.35, 2.35, 2.0), 9.50, Z + 1.12, [(-6.8, Z + .32, .05, .12, .16), (-4.9, Z + .25, .22, .30, .36), (-2.2, Z + .10, .42, .48, .54), (.3, Z, .48, .54, .60), (2.0, Z, .42, .44, .46)],
                   None, None, german_marks(-.55, 5.3, .52, -3.2, Z + .16, .30), ((2.5, 0, Z), 1.55, 2, None, 'wood'), (.8, -.10, 3.4), (1.05, 1.15, .42), (-6.0, Z + .42, 0, 1.35, 2.1, 1.45), sweep=.55, more=more)


def d510():
    """Dewoitine D.510: length 7.94, span 12.09; an open cockpit, a sharp inline nose, wheels on splayed legs."""
    g = Model('D510', french(1.25, 2.4)); h = g.part('hull'); Z = 1.72
    secs = [(-4.9, Z + .18, .05, .10, .14), (-3.6, Z + .14, .18, .28, .34), (-1.8, Z + .06, .36, .46, .52), (-.2, Z, .43, .52, .60), (1.2, Z, .42, .46, .60), (2.2, Z - .02, .34, .36, .50), (2.75, Z - .02, .24, .24, .32)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    headrest(h, -1.20, Z + .42, .19, .24, 1.9); windscreen(h, -.45, Z + .50, .19, .27); exhausts(h, [1.1 + .24 * k for k in range(6)], .38, Z + .18); loft(h, [(-.1, Z - .56, .16, .1, .04), (.5, Z - .58, .30, .1, .38, 3), (1.3, Z - .50, .30, .1, .40, 3), (2.3, Z - .42, .22, .1, .14, 3)], 'paint', 10); h.box(1.6, 1.62, -.24, .24, Z - .86, Z - .60, 'soot')
    w = Wing([(.30, 1.05, 2.05, Z - .42, .16), (2.6, .92, 1.80, Z - .28, .15), (4.9, .48, 1.15, Z - .12, .12), (5.75, .20, .62, Z - .06, .10), (6.05, -.05, .25, Z - .04, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.05, 4.7, FR(.42), FR(.42))
    for s in (-1, 1): h.tube((1.5, s * 1.9, w.top(.8, 1.9) - .1), (.6, s * 1.9, w.top(.6, 1.9) - .1), .025, 'steel', n=5); leg(h, .95, s * 1.15, .36, .14, (1.35, .34, Z - .50), (.35, .55, Z - .45)); h.beam((.95, s * 1.05, .38), (1.0, s * 1.35, w.top(.6, 1.35, -1)), .09, .05, 'paint2'); h.lathe([(0, .30), (.02, .29)], 12, 'paint', at(.95, s * 1.235, .36, rx=-90 * s))
    fin(h, [(-3.5, Z + .36), (-4.2, Z + 1.05), (-4.45, Z + 1.16), (-4.85, Z + 1.0), (-5.15, Z + .65), (-5.15, Z + .15), (-4.95, Z - .06), (-4.0, Z + .1)], .09, 'paint'); stripes(h, (-5.12, -4.92, -4.72, -4.52), Z + .20, Z + .98); tailplane(h, 1.75, -3.65, 1.15, .80, Z + .30, struts=-.34); h.beam((-4.3, 0, Z - .1), (-4.55, 0, Z - .55), .05, .06, 'steel')
    propeller(g, (2.80, 0, Z - .02), 1.52, blades=2, spin=(.36, .22), chord=.24, hub='paint'); stands(h, .95, 14); g.place('muzzle_mg', (1.6, 1.9, Z - .3)); g.place('seat_1', (-.9, 0, Z))
    return exact(g, 7.94, 12.09).build('aircraft')


def potez39():
    """Potez 39 (and its forebear the 25): length 10.00, span 16.00; corrugated body, a wing with round tips on two broad struts at each side."""
    Z = 1.95
    def marks(h, w, hw): rounds(h, w, hw, .20, 5.9, FR(.62), FR(.62)); stripes(h, (-6.20, -5.98, -5.76, -5.54), Z + .15, Z + 1.35)
    def more(h):
        exhausts(h, [1.9 + .24 * k for k in range(6)], .42, Z + .22); h.lathe([(-.26, .20), (0, .26), (.24, .22), (.26, 0)], 10, 'paint', at(1.75, 0, Z - .78)); windscreen(h, -.15, Z + .52, .20, .27); windscreen(h, -1.35, Z + .52, .20, .20); h.lathe([(0, .42), (.07, .42)], 12, 'steel', at(-1.85, 0, Z + .52, ry=-90)); h.tube((-1.9, 0, Z + .75), (-2.7, 0, Z + .95), .022, 'steel', n=5)
    return parasol('Potez39', french(1.55, 2.8), Z, 16.0, (1.35, 2.40, 2.40, 2.15), 10.0, Z + 1.05, [(-5.9, Z + .28, .05, .12, .16, 3), (-4.2, Z + .20, .24, .32, .38, 3), (-1.8, Z + .08, .42, .48, .56, 3), (.6, Z, .48, .54, .64, 3), (2.4, Z, .40, .42, .54, 2.8), (3.4, Z, .26, .26, .32)],
                   None, None, marks, ((3.45, 0, Z), 1.60, 2, (.40, .26)), (1.0, -.05, 3.3), (1.35, 1.10, .40), (-5.4, Z + .30, 0, 1.45, 2.0, 1.45), mast=False, more=more)


def hind():
    """Hawker Hind (its sister the Hector looked much the same but for the engine): length 8.92, span 11.35, lower wing about 9.5; the upper wing slightly swept, a long pointed nose."""
    g = Model('Hind', british(1.35, 2.6)); h = g.part('hull'); Z = 1.78
    secs = [(-5.2, Z + .24, .05, .12, .14), (-3.8, Z + .18, .22, .30, .34), (-1.8, Z + .08, .40, .46, .50), (.0, Z, .46, .50, .56), (1.5, Z, .42, .44, .54), (2.6, Z, .30, .32, .42), (3.2, Z, .20, .20, .26)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for x in (-.35, -1.55): windscreen(h, x, Z + .50, .20, .25)
    h.lathe([(0, .40), (.07, .40)], 12, 'steel', at(-2.05, 0, Z + .48, ry=-90)); h.tube((-2.1, 0, Z + .66), (-2.9, 0, Z + .90), .022, 'steel', n=5); exhausts(h, [1.4 + .20 * k for k in range(6)], .36, Z + .22); h.box(.55, 1.15, -.28, .28, Z - .88, Z - .45, 'paint2', .06); h.box(1.151, 1.155, -.24, .24, Z - .85, Z - .52, 'soot')
    up = Wing([(.0, 1.35, 1.85, Z + 1.20, .10), (1.2, 1.35, 1.85, Z + 1.20, .10), (4.4, .95, 1.80, Z + 1.32, .10), (5.35, .62, 1.30, Z + 1.36, .10), (5.68, .25, .55, Z + 1.37, .08)]); lo = Wing([(.12, .55, 1.50, Z - .52, .10), (3.6, .42, 1.45, Z - .38, .10), (4.5, .15, 1.00, Z - .34, .10), (4.78, -.15, .42, Z - .33, .08)]); up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 3.7, (.15, -.50), (.95, .65, Z + .42)); rounds(h, up, hw, .02, 4.55, RB(.46)); rounds(h, lo, hw, -.25, 3.9, None, RWB(.40), -2.9, Z + .14, RB(.28))
    for s in (-1, 1): leg(h, 1.10, s * .95, .38, .15, (1.30, .36, Z - .48), (.10, .36, Z - .50)); bomb(h, (.05, s * 2.2, Z - .72), .11, 1.1)
    h.tube((1.10, -.9, .38), (1.10, .9, .38), .04, 'paint2', n=6)
    fin(h, [(-4.0, Z + .40), (-4.5, Z + 1.10), (-4.85, Z + 1.28), (-5.35, Z + 1.20), (-5.65, Z + .80), (-5.65, Z + .1), (-5.4, Z - .08), (-4.5, Z + .2)], .10, 'paint'); tailplane(h, 1.85, -4.0, 1.35, 1.00, Z + .32, struts=-.36); tailwheel(h, -4.75, Z, Z - .50, .13)
    propeller(g, (3.25, 0, Z), 1.55, blades=2, spin=(.46, .20), chord=.25, mat='wood', hub='paint'); stands(h, 1.1, 12); g.place('seat_1', (-.8, 0, Z)); g.place('seat_2', (-2.0, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-2.8, 0, Z + .90), (-1, 0, .3)); g.place('bomb', (.05, 2.2, Z - .6))
    return exact(g, 8.92, 11.35).build('aircraft')


def potez540():
    """Potez 540: length 16.20, span 22.10. A narrow box of a body, the wing above it on V struts, the engines low down on stumps with the wheels beneath them."""
    g = Model('Potez540', french(2.1, 4.2)); h = g.part('hull'); Z = 2.45; e = 4
    secs = [(-9.0, Z + .52, .08, .22, .26, e), (-6.0, Z + .36, .34, .44, .56, e), (-2.4, Z + .12, .54, .72, .84, e), (1.0, Z, .60, .82, .92, e), (4.6, Z + .02, .58, .72, .84, e), (6.7, Z + .10, .50, .48, .62, e)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    h.lathe([(0, .56), (.22, .56), (.46, .42), (.58, .16), (.59, 0)], 12, 'canopy', at(6.2, 0, Z + .52, ry=-90)); h.ring((6.2, 0, Z + .66), (0, 0, 1), .56, .022, 'paint', 12, 4); h.tube((6.6, .1, Z + .80), (7.5, .1, Z + .84), .024, 'steel', n=5)
    for k in range(6): a = tau * k / 6; h.beam((6.2 + .57 * cos(a), .57 * sin(a), Z + .54), (6.2 + .43 * cos(a), .43 * sin(a), Z + .98), .04, .025, 'paint')
    for s in (-1, 1):
        for x in (6.1, 4.4, 3.6, -.6, -1.4): h.box(x - .30, x + .30, s * (hw(x, Z + .1) - .02), s * (hw(x, Z + .1) + .012), Z + .06, Z + .42, 'canopy')
    can = [(2.6, Z + .76, .30, .05, .1), (3.0, Z + .78, .48, .42, .1, 3), (3.8, Z + .76, .48, .42, .1, 3), (4.4, Z + .66, .34, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (3.0, 3.4, 3.8), .02); turret(h, -2.8, Z + .80, .42, .34); h.lathe([(0, .42), (.34, .40), (.42, .22), (.43, 0)], 10, 'paint2', at(-1.2, 0, Z - .88, ry=90)); h.tube((-1.4, 0, Z - 1.18), (-2.2, 0, Z - 1.26), .022, 'steel', n=5)
    W = Z + 1.12; w = Wing([(.0, 2.35, 3.90, W, .14), (4.6, 2.30, 3.85, W + .14, .13), (8.9, 1.55, 3.05, W + .28, .12), (10.4, .75, 1.90, W + .33, .10), (11.05, -.05, .65, W + .35, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, .20, 8.4, FR(.80), FR(.80))
    for s in (-1, 1):
        y = s * 2.05; T = Matrix.Translation((0, y, 0)); loft(h, [(-2.1, Z - .46, .06, .08, .10), (-.6, Z - .46, .40, .40, .42), (1.6, Z - .42, .48, .54, .56, 3), (3.4, Z - .38, .44, .48, .60, 3), (4.15, Z - .34, .30, .32, .42)], 'paint', 12, T); h.box(3.95, 4.18, y - .24, y + .24, Z - .90, Z - .66, 'soot')
        for q in (-1, 1):
            for k in range(6): x = 1.9 + .28 * k; h.beam((x, y + q * .44, Z - .10), (x - .10, y + q * .55, Z - .12), .07, .06, 'soot')
        h.beam((1.0, s * .5, Z - .45), (1.0, y, Z - .45), 2.6, .22, 'paint'); propeller(g, (4.2, y, Z - .34), 1.62, blades=3, spin=(.36, .22), name=f'screw_{1 if s > 0 else 2}', chord=.24, hub='paint', phase=90 if s > 0 else 35)
        for x0, x1 in ((1.9, 1.5), (-.2, -.5)): h.beam((x0, s * 2.45, Z - .25), (x1, s * 4.7, W + .02), .20, .07, 'paint2')
        for x in (1.9, .0): h.beam((x, y, Z + .05), (x, s * 1.7, W - .10), .12, .05, 'paint2')
        gear(g, y, (1.6, Z - .72), (.10, -1.15), .56, .30, back=95, fork=.27)
    fin(h, [(-6.9, Z + .74), (-8.4, Z + 2.35), (-8.8, Z + 2.55), (-9.3, Z + 2.45), (-9.7, Z + 1.9), (-9.7, Z + .45), (-9.3, Z + .25), (-7.6, Z + .6)], .15, 'paint'); stripes(h, (-9.67, -9.45, -9.23, -9.01), Z + .65, Z + 2.25, t=.08); tailplane(h, 3.3, -7.2, 2.1, 1.5, Z + .66, struts=-.50); tailwheel(h, -8.4, Z + .2, Z - .55, .20); stands(h, 1.7, 9)
    g.place('seat_1', (3.4, 0, Z + .2)); g.place('muzzle_mg', (7.5, .1, Z + .84)); g.place('muzzle_mg_2', (-3.8, 0, Z + 1.0), (-1, 0, .2)); g.place('bomb', (0, 1.2, Z - .9))
    return exact(g, 16.20, 22.10).build('aircraft')


def london():
    """Saro London II, Coastal Command's old flying boat: length 17.22, span 24.38 (56 ft 6 in, 80 ft); a short lower wing with floats, both engines on the front of the upper one, two fins."""
    g = Model('London', british(1.9, 4.4, SKY)); h = g.part('hull'); Z = 1.75
    secs = [(-9.2, Z + 1.35, .10, .18, .22, 2.6), (-6.4, Z + .82, .34, .40, .62, 2.8), (-3.0, Z + .30, .72, .72, 1.15, 3), (-.6, Z + .12, .98, .90, 1.60, 3), (-.5, Z + .12, 1.0, .90, 1.85, 3), (3.6, Z + .12, 1.0, .88, 1.85, 3), (5.8, Z + .20, .82, .72, 1.60, 2.8), (7.3, Z + .30, .42, .52, 1.00, 2.6), (7.9, Z + .42, .10, .30, .40)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    can = [(3.0, Z + .92, .40, .05, .1), (3.4, Z + .94, .66, .48, .1, 3), (4.6, Z + .90, .64, .46, .1, 3), (5.3, Z + .78, .46, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (3.4, 4.0, 4.6), .022)
    for x in (6.8, -2.3, -7.6): z = Z + (.68 if x > 0 else .98 if x > -5 else 1.35); h.lathe([(0, .40), (.10, .40)], 12, 'steel', at(x, 0, z, ry=-90)); h.tube((x, 0, z + .25), (x + (.8 if x > 0 else -.8), 0, z + .4), .022, 'steel', n=5)
    for s in (-1, 1):
        for x in (2.2, 1.0): h.box(x - .22, x + .22, s * (hw(x, Z + .4) - .02), s * (hw(x, Z + .4) + .012), Z + .22, Z + .58, 'canopy')
    U = Z + 3.35; up = Wing([(.0, 2.15, 3.40, U, .13), (4.4, 2.10, 3.40, U + .04, .13), (9.8, 1.20, 2.85, U + .22, .12), (11.6, .35, 1.60, U + .28, .10), (12.19, -.30, .55, U + .30, .08)]); lo = Wing([(.70, 1.20, 2.00, Z + .86, .11), (5.0, 1.05, 1.90, Z + 1.02, .11), (6.7, .70, 1.30, Z + 1.08, .10), (7.2, .20, .50, Z + 1.10, .08)]); up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 5.7, (.55, -.45), (1.6, 1.5, Z + .85), cross=False, wide=.20); rounds(h, up, hw, .10, 9.4, RB(.95), RWB(.8), -4.2, Z + .35, RB(.32))
    for s in (-1, 1):
        for x0, x1 in ((.75, 1.55), (-.30, -.70)): h.beam((x0, s * 1.9, lo.top(x0, 1.9)), (x1, s * 2.35, up.top(x1, 2.35, -1)), .18, .06, 'paint2')
        nacelle(g, h, s, s * 2.35, 3.35, U + .02, .66, 1.15, 3.6, 1.70, blades=4, spin=(.22, .14))
        T = Matrix.Translation((0, s * 5.2, 0)); loft(h, [(-1.7, Z - .02, .05, .06, .06), (-.6, Z - .10, .34, .22, .34), (.8, Z - .10, .40, .24, .42), (1.9, Z - .02, .10, .10, .12)], 'paint', 10, T)
        for x in (.55, -.35): h.beam((x, s * 5.2, Z + .05), (x, s * 5.2, lo.top(x, 5.2, -1) + .03), .12, .05, 'paint2'); h.beam((x, s * 5.15, Z + .05), (x, s * 4.2, lo.top(x, 4.2, -1) + .03), .08, .04, 'paint2')
    tailplane(h, 3.9, -7.5, 1.9, 1.5, Z + 1.75, struts=-.65)
    for s in (-1, 1):
        with h.at(Matrix.Translation((0, s * 2.15, 0))): fin(h, [(-7.7, Z + 1.9), (-8.1, Z + 2.9), (-8.6, Z + 3.25), (-9.2, Z + 3.1), (-9.55, Z + 2.4), (-9.5, Z + 1.2), (-9.1, Z + .8), (-8.2, Z + 1.2)], .12, 'paint')
    h.beam((-8.3, 0, Z + 1.30), (-8.3, 0, Z + 1.76), .9, .18, 'paint'); g.place('seat_1', (4.0, .3, Z + .4)); g.place('muzzle_mg', (7.6, 0, Z + 1.1)); g.place('muzzle_mg_2', (-3.1, 0, Z + 1.4), (-1, 0, .2)); g.place('bomb', (.2, 3.4, Z + .7))
    return exact(g, 17.22, 24.38).build('aircraft')


ALL = dict(do18=do18, he59=he59, he60=he60, ar68=ar68, he46=he46, d510=d510, potez39=potez39, hind=hind, potez540=potez540, london=london)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')

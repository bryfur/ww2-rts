"""Italy again, by a-axis: CR.30, the fighter before the CR.32; Ca.111, the Ca.133 with one engine; Z.1007, the wooden bomber of 1939. Coat and marks as in planes7.py. Length and span: tables of the English Wikipedia (read December 2026).
Shapes after pictures on Commons, only looked at: "Fiat CR 30 L'Aerophile November 1933.jpg" (from in front), "Caproni Ca.111bis.jpg", "Caproni Ca.111Idro.jpg" (from the side), "CANT Z.1007.jpg", "CANT Z.1007 bis, Sicily, 1941.jpg" (from in
front), "CANT Z.1007 ICBAF.jpg" (from above: chords and places of the wing). The Z.1007 has the single fin of the first series; its first engines were water-cooled behind round coolers, here they are round engines, which look alike from afar.
FROM MEMORY: the side of the CR.30 and the span of its lower wing (about 8 m); the plan of the Ca.111."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
from planes import spat
from planes2 import nacelle, exhausts, tailwheel, headrest
import planes7
from planes7 import coat, war, peace
import check


def cr30():
    """Fiat CR.30: wings on a W of struts like all of Rosatelli's, a great round-bellied cooler under the nose, spats, a small round fin."""
    g = Model('CR30', coat(1.35, 1.6, .28, .20)); h = g.part('hull'); Z = 1.68
    secs = [(-4.75, Z + .20, .05, .10, .12), (-3.6, Z + .15, .20, .29, .32), (-1.9, Z + .08, .38, .48, .52), (-.3, Z, .46, .55, .60), (1.0, Z - .02, .45, .48, .60), (2.0, Z - .05, .37, .36, .50), (2.55, Z - .06, .26, .26, .34), (2.7, Z - .06, .15, .15, .20)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    headrest(h, -1.22, Z + .46, .20, .27, 1.7); windscreen(h, -.40, Z + .54, .20, .28); exhausts(h, [.9 + .24 * k for k in range(6)], .39, Z + .14); loft(h, [(.75, Z - .54, .16, .1, .06), (1.35, Z - .54, .34, .1, .42, 2.6), (2.2, Z - .46, .36, .1, .50, 2.3), (2.4, Z - .44, .32, .1, .44, 2.2)], 'paint', 12); h.lathe([(0, .29), (.005, 0)], 12, 'soot', at(2.402, 0, Z - .66))
    up = Wing([(.0, 1.15, 1.75, Z + 1.05, .11), (4.0, 1.08, 1.70, Z + 1.07, .11), (4.85, .80, 1.20, Z + 1.07, .10), (5.25, .36, .48, Z + 1.07, .08)]); lo = Wing([(.12, .38, 1.28, Z - .50, .11), (3.0, .33, 1.24, Z - .46, .11), (3.7, .12, .90, Z - .45, .10), (4.02, -.18, .36, Z - .45, .08)]); up.both(h, 'paint'); lo.both(h, 'paint')
    for s in (-1, 1):
        for x in (.18, -.42):
            a, b, c = (x + .55, s * 3.7, up.top(x + .55, 3.7, -1)), (x, s * 2.65, lo.top(x, 2.65)), (x + .55, s * 1.45, up.top(x + .55, 1.45, -1)); h.beam(a, b, .09, .032, 'paint2'); h.beam(b, c, .09, .032, 'paint2'); h.beam(c, (x + .3, s * .46, Z - .36), .08, .03, 'paint2')
        with h.levels(3): h.beam((-.1, s * 2.65, Z - .46), (.4, s * 3.7, Z + 1.05), .55, .16, 'paint2')
        [h.beam((x, s * .30, Z + .44), (x + .08, s * .58, up.top(x, .58, -1)), .07, .03, 'paint2') for x in (.70, .10)]; spat(h, .85, s * .95, (Z - .48, .48), .35, .16)
    fin(h, [(-3.75, Z + .36), (-4.25, Z + .98), (-4.60, Z + 1.14), (-5.0, Z + 1.03), (-5.22, Z + .70), (-5.22, Z + .02), (-4.95, Z - .10), (-4.2, Z + .12)], .10, 'paint'); tailplane(h, 1.6, -3.75, 1.15, .82, Z + .30, struts=-.34); h.beam((-4.2, 0, Z - .02), (-4.5, 0, Z - .52), .05, .06, 'steel')
    planes7.italy(h, None, hw, [(up, 1, .28, 4.0, .44), (lo, -1, -.20, 3.2, .42)], [(-4.66, Z + .0), (-4.66, Z + 1.08), (-4.98, Z + .98), (-5.17, Z + .68), (-5.17, Z + .05), (-4.94, Z - .04)], (-4.66, Z + .60, .38, .44, .10), (-2.9, -2.4, secs))
    propeller(g, (2.76, 0, Z - .06), 1.42, blades=2, spin=(.24, .17), chord=.24, hub='paint'); stands(h, .85, 13); g.place('muzzle_mg', (1.5, .2, Z + .46)); g.place('seat_1', (-.88, 0, Z))
    return exact(g, 7.88, 10.50).build('aircraft')


def ca111():
    """Caproni Ca.111, scout and light bomber of the colonies: the square body and the high wing of the Ca.133, one long water-cooled engine, legs in round spats braced to the wing's struts."""
    g = Model('Ca111', coat(2.0, 2.4)); h = g.part('hull'); Z = 2.15
    secs = [(-9.3, Z + .34, .10, .24, .30, 3), (-6.5, Z + .20, .46, .56, .70, 4), (-2.6, Z + .06, .80, .90, 1.02, 5), (1.6, Z + .02, .84, .94, 1.04, 5), (3.1, Z - .02, .72, .70, .92, 3.4), (4.5, Z - .02, .50, .50, .72, 2.8), (5.2, Z + .02, .34, .34, .46, 2.4)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    can = [(1.0, Z + .86, .56, .10, .1, 3), (1.5, Z + .86, .72, .38, .1, 4), (2.3, Z + .74, .70, .40, .1, 4), (2.95, Z + .54, .54, .08, .1, 3)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (1.5, 1.9, 2.3), .024); [exhausts(h, [3.2 + .24 * k for k in range(6)], .52 - .02 * q, Z + .18 + .22 * q) for q in (0, 1)]
    loft(h, [(2.7, Z - .84, .24, .1, .05), (3.3, Z - .82, .44, .1, .34, 3), (4.4, Z - .66, .40, .1, .36, 3)], 'paint', 10); h.box(4.405, 4.41, -.33, .33, Z - .94, Z - .68, 'soot')
    W = Z + 1.10; w = Wing([(.0, 1.75, 3.65, W, .15), (3.0, 1.70, 3.60, W + .06, .15), (7.2, 1.35, 3.00, W + .20, .13), (9.0, .90, 2.15, W + .27, .11), (9.85, .30, .95, W + .30, .08)]); w.draw(h, 'paint'); h.lathe([(0, .46), (.12, .46)], 12, 'steel', at(-2.7, 0, Z + .94, ry=-90)); h.tube((-2.8, 0, Z + 1.12), (-3.7, 0, Z + 1.28), .022, 'steel', n=5)
    for s in (-1, 1):
        for k in range(5): x = .8 - .95 * k; h.box(x - .22, x + .22, s * hw(x, Z + .3) * .995, s * (hw(x, Z + .3) + .012), Z + .18, Z + .56, 'canopy')
        for x in (.75, -.85): h.beam((x, s * .82, Z - .80), (x + .1, s * 4.9, w.top(x, 4.9, -1)), .17, .07, 'paint2')
        h.beam((1.25, s * 1.75, .85), (.95, s * 1.75, Z - .42), .13, .22, 'paint', .13, .28); h.beam((1.1, s * 1.7, .80), (.1, s * .80, Z - .92), .12, .06, 'paint2'); h.beam((1.25, s * 1.65, .72), (1.25, s * .70, Z - .95), .12, .06, 'paint2')
        with h.at(Matrix.Translation((1.2, s * 1.75, 0))): loft(h, [(-1.10, .62, .04, .06, .08), (-.55, .58, .18, .36, .32), (.10, .56, .26, .50, .36), (.62, .54, .20, .38, .32), (.86, .50, .05, .10, .12)], 'paint', 12)
        with h.levels(3): h.box(.5, 1.9, s * 1.75 - .24, s * 1.75 + .24, .1, 1.0, 'paint')
        wheel_of(h, (1.26, s * 1.75, .50), .50, .24)
    fin(h, [(-7.7, Z + .64), (-8.3, Z + 1.55), (-8.85, Z + 1.98), (-9.5, Z + 1.98), (-10.0, Z + 1.5), (-10.05, Z + .32), (-9.6, Z + .0), (-8.3, Z + .3)], .14, 'paint'); tailplane(h, 3.0, -7.8, 1.9, 1.4, Z + .58, struts=-.50); tailwheel(h, -8.8, Z, Z - .52, .20)
    planes7.italy(h, w, hw, [(w, 1, .0, 7.4, .76), (w, -1, .0, 7.4, .76)], [(-9.05, Z + .12), (-9.05, Z + 1.93), (-9.48, Z + 1.93), (-9.94, Z + 1.47), (-10.0, Z + .34), (-9.6, Z + .08)], (-9.1, Z + 1.08, .65, .75, .14), (-5.7, -4.9, secs), 0, .07)
    propeller(g, (5.28, 0, Z + .02), 1.70, blades=4, spin=(.36, .22), chord=.25, hub='paint', phase=40); stands(h, 1.25, 9); g.place('seat_1', (1.9, .3, Z + .3)); g.place('muzzle_mg', (-3.7, 0, Z + 1.28), (-1, 0, .3)); g.place('exit', (-3.2, .8, Z - .4), (0, 1, 0)); g.place('bomb', (0, 0, Z - 1.1))
    return exact(g, 15.30, 19.70).build('aircraft')


def z1007():
    """CANT Z.1007, the Alcione: three engines on a body as slim as a fish, a long glass roof, one gunner on the back and one in the step below, wings of wood that taper evenly."""
    g = Model('Z1007', coat(2.35, 2.4)); h = g.part('hull'); Z = 2.55
    secs = [(-11.3, Z + .34, .08, .20, .24), (-9.0, Z + .28, .28, .42, .46, 2.6), (-5.6, Z + .16, .46, .66, .70, 2.8), (-1.8, Z + .06, .60, .86, .92, 3), (2.0, Z + .02, .66, .92, .96, 3), (3.9, Z, .64, .78, .84, 2.6), (4.9, Z, .62, .66, .68)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 5.95, 0, Z, .70, 1.10, 'paint'); propeller(g, (6.02, 0, Z), 1.60, spin=(.42, .19), name='screw_3', chord=.26, hub='paint2')
    can = [(-1.2, Z + .84, .30, .06, .1), (-.5, Z + .86, .48, .38, .1, 2.8), (2.3, Z + .86, .52, .50, .1, 2.8), (3.6, Z + .68, .44, .08, .1, 2.8)]; loft(h, can, 'canopy', 12, smooth=False); hoops(h, can, (-.45, .1, .65, 1.2, 1.75, 2.3, 2.8), .02)
    h.lathe([(0, .42), (.18, .42), (.38, .30), (.47, .10), (.48, 0)], 12, 'canopy', at(-2.4, 0, Z + .80, ry=-90)); h.tube((-2.6, 0, Z + 1.06), (-3.6, 0, Z + 1.18), .022, 'steel', n=5); h.beam((-1.6, 0, Z + .9), (-1.75, 0, Z + 1.6), .05, .03, 'wood')
    loft(h, [(-5.0, Z - .52, .10, .2, .06), (-4.3, Z - .66, .32, .2, .34, 2.6), (-1.0, Z - .82, .42, .2, .40, 2.8), (1.6, Z - .86, .34, .2, .26), (2.4, Z - .84, .10, .1, .08)], 'paint', 12); h.box(-4.6, -4.25, -.24, .24, Z - .96, Z - .74, 'canopy', .03); h.tube((-4.5, 0, Z - .86), (-5.4, 0, Z - .96), .022, 'steel', n=5)
    w = Wing([(.60, 1.55, 4.20, Z - .22, .16), (3.0, 1.42, 3.85, Z - .10, .155), (7.4, .90, 2.85, Z + .26, .14), (10.6, .40, 2.00, Z + .52, .12), (11.8, .05, 1.35, Z + .62, .10), (12.4, -.40, .50, Z + .66, .08)]); w.draw(h, 'paint')
    fn = [(-9.0, Z + .66), (-9.6, Z + 1.75), (-10.2, Z + 2.35), (-10.8, Z + 2.50), (-11.5, Z + 2.25), (-11.85, Z + 1.65), (-11.9, Z + .55), (-11.4, Z + .12), (-9.8, Z + .4)]; fin(h, fn, .15, 'paint'); tailplane(h, 3.7, -9.2, 2.0, 1.45, Z + .62)
    planes7.italy(h, w, hw, [(w, 1, -.30, 8.9, .78), (w, -1, -.30, 8.9, .78)], [(-10.75, Z + .22), (-10.75, Z + 2.43), (-11.46, Z + 2.20), (-11.80, Z + 1.63), (-11.85, Z + .57), (-11.4, Z + .19)], (-10.65, Z + 1.45, .78, .82, .15), (-7.4, -6.6, secs), 0, .075)
    for s in (-1, 1): nacelle(g, h, s, s * 3.55, 3.45, Z - .12, .68, 1.10, 4.7, 1.60, spin=(.42, .19)); gear(g, s * 3.55, (1.35, Z - .40), (.12, -1.48), .56, .32, back=92, fork=.26)
    tailwheel(h, -9.9, Z + .05, Z - .38, .22); stands(h, 1.45, 10); g.place('seat_1', (2.0, 0, Z + .4)); g.place('muzzle_mg', (-3.6, 0, Z + 1.18), (-1, 0, .3)); g.place('muzzle_mg_2', (-5.4, 0, Z - .96), (-1, 0, -.2)); g.place('bomb', (0, 0, Z - 1.2))
    return exact(g, 18.35, 24.80).build('aircraft')


ALL = dict(cr30=peace(cr30), ca111=peace(ca111), z1007=peace(z1007), z1007_1940=war(z1007))
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')

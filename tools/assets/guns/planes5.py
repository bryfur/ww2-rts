"""Slovakia's aircraft of September 1939: length and span from the tables of the English Wikipedia, outlines by eye after public photographs on Commons.
Marks of the summer and autumn of 1939 after the photograph of a crashed B-534 (Commons, public domain): a blue disc with a broad white ring and the red double cross edged in white near the wing tips,
inboard of it the narrow German cross, the disc again on the fin; that the body bore the German cross is said by the Flags of the World page."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
from planes import bomb, balken
from planes2 import exhausts, tailwheel, headrest
import check

CZGREEN, CZUNDER = (.215, .245, .165), (.560, .585, .590)


def slovak_disc(lay, x, y, r):
    """lay(outline, mat, k): the cross stands with its foot towards the tail."""
    ring = lambda q: [(x + q * cos(tau * (i + .5) / 12), y + q * sin(tau * (i + .5) / 12)) for i in range(12)]
    lay(ring(r), 'white', 1); lay(ring(r * .84), 'blue', 2)
    for grow, mat, k in ((.055, 'white', 3), (0, 'red', 4)):
        for a, b, c, d in ((-.66, .66, -.085, .085), (.22, .39, -.36, .36), (-.14, .03, -.50, .50)): g = grow; lay([(x + (a - g) * r, y + (c - g) * r), (x + (b + g) * r, y + (c - g) * r), (x + (b + g) * r, y + (d + g) * r), (x + (a - g) * r, y + (d + g) * r)], mat, k)


def slovak(h, up, lo, hw, x, y, r, bx, bz, fx, fz, fr, ft=.055, xl=0.):
    def on(w, side, mid):
        def lay(o, mat, k):
            if len(o) > 4: patch(h, o, on_wing(w, side)[0](k), mat, side > 0, 2, (0,))
            else: w.mark(h, o, mat, side, .012 + .014 * k, None, (0,))
            w.afar(h, o, mat, side, k, mid)
        return lay
    for s in (-1, 1):
        slovak_disc(on(up, 1, (x, s * y)), x, s * y, r); slovak_disc(on(lo, -1, (xl, s * (y - .75))), xl, s * (y - .75), r * .9); balken(h, up, x, s * (y - r * 1.9), r * .72); cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (bx, bz), r * .50, **NARROW)
        with h.levels(0, 1): slovak_disc(lambda o, mat, k, s=s: h.shell([(fx + (a - fx) * 0 + (b - fz), s * (ft + .003 * k), fz + (a - fx)) for a, b in o], [tuple(range(len(o))) if s > 0 else tuple(range(len(o)))[::-1]], mat, None, False), fx, fz, fr)


def b534():
    """Avia B-534 IV: length 8.10, span 9.40; a sharp in-line nose, a hood under the upper wing, bare wheels on splayed legs."""
    g = Model('B534', paints(CZGREEN, CZUNDER, line=1.25, size=3)); h = g.part('hull'); Z = 1.65
    secs = [(-4.7, Z + .22, .05, .12, .14), (-3.4, Z + .18, .20, .32, .34), (-1.7, Z + .08, .37, .50, .50), (-.2, Z, .43, .54, .58), (1.2, Z, .40, .46, .56), (2.3, Z, .31, .34, .44), (2.9, Z, .21, .22, .27)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    can = [(-1.5, Z + .46, .16, .05, .1), (-1.0, Z + .48, .26, .34, .1), (-.4, Z + .50, .28, .36, .1), (.0, Z + .50, .20, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (-1.0, -.7, -.4), .016); rails(h, can, r=.012); g.materials['canopy'] = lambda: cabin([(-.60, Z + .68)], Z + .48); headrest(h, -1.35, Z + .42, .19, .26, 1.9)
    exhausts(h, [1.2 + .24 * k for k in range(6)], .37, Z + .14); loft(h, [(.1, Z - .56, .16, .1, .04), (.6, Z - .58, .29, .1, .34, 3), (1.35, Z - .54, .29, .1, .34, 3)], 'paint', 10); h.box(1.355, 1.36, -.24, .24, Z - .84, Z - .58, 'soot')
    up = Wing([(.0, 1.20, 1.65, Z + .98, .11), (3.5, 1.05, 1.60, Z + 1.04, .11), (4.3, .78, 1.15, Z + 1.06, .10), (4.7, .30, .42, Z + 1.07, .08)]); lo = Wing([(.12, .60, 1.55, Z - .50, .11), (2.9, .48, 1.45, Z - .40, .11), (3.7, .20, .98, Z - .36, .10), (4.06, -.12, .36, Z - .35, .08)]); up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 2.75, (.18, -.42), (.72, .62, Z + .44))
    slovak(h, up, lo, hw, .22, 3.70, .56, -2.7, Z + .06, -4.78, Z + .72, .26, xl=-.22)
    for s in (-1, 1): leg(h, 1.05, s * 1.0, .36, .15, (1.25, .34, Z - .50), (.25, .34, Z - .50))
    fin(h, [(-3.7, Z + .40), (-4.2, Z + 1.05), (-4.55, Z + 1.22), (-5.0, Z + 1.10), (-5.25, Z + .72), (-5.25, Z + .10), (-5.0, Z - .08), (-4.0, Z + .15)], .10, 'paint'); tailplane(h, 1.70, -3.75, 1.20, .85, Z + .30, struts=-.36); tailwheel(h, -4.35, Z, Z - .50, .11)
    propeller(g, (2.95, 0, Z), 1.55, blades=2, spin=(.42, .21), chord=.25, hub='paint'); stands(h, 1.05, 13); g.place('muzzle_mg', (1.7, .4, Z)); g.place('seat_1', (-.7, 0, Z))
    return exact(g, 8.10, 9.40).build('aircraft')


def s328():
    """Letov S-328, scout and light bomber: length 10.36, span 13.71; two broad wings, an uncowled-looking round engine in a ring, two open cockpits, a round rudder."""
    g = Model('S328', paints(CZGREEN, CZUNDER, line=1.50, size=3)); h = g.part('hull'); Z = 1.95
    secs = [(-6.0, Z + .26, .06, .14, .16, 3), (-4.4, Z + .20, .24, .34, .38, 3), (-2.2, Z + .10, .42, .50, .56, 3), (-.2, Z, .48, .54, .62, 3), (1.4, Z, .48, .50, .56, 2.6), (2.0, Z, .50, .50, .52)]; loft(h, secs, 'paint', 16); hw = half_width(secs); radial(h, 2.85, 0, Z, .64, .75, 'paint')
    windscreen(h, -.15, Z + .52, .21, .28); windscreen(h, -1.65, Z + .54, .21, .22); h.lathe([(0, .42), (.07, .42)], 12, 'steel', at(-2.2, 0, Z + .54, ry=-90)); h.tube((-2.3, 0, Z + .72), (-3.1, 0, Z + .96), .022, 'steel', n=5)
    up = Wing([(.0, 1.65, 1.95, Z + 1.28, .11), (5.0, 1.55, 1.90, Z + 1.36, .11), (6.3, 1.22, 1.35, Z + 1.39, .10), (6.85, .72, .55, Z + 1.40, .08)]); lo = Wing([(.12, .85, 1.90, Z - .56, .11), (4.7, .75, 1.80, Z - .38, .11), (6.0, .45, 1.30, Z - .33, .10), (6.5, .05, .52, Z - .31, .08)]); up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 4.4, (.35, -.55), (1.0, .72, Z + .46))
    slovak(h, up, lo, hw, .60, 5.35, .66, -3.5, Z + .06, -5.95, Z + .85, .32, xl=-.10)
    for s in (-1, 1): leg(h, 1.35, s * 1.15, .42, .17, (1.55, .40, Z - .52), (.40, .40, Z - .56)); bomb(h, (.05, s * 2.3, Z - .72), .11, 1.1)
    fin(h, [(-4.7, Z + .45), (-5.25, Z + 1.15), (-5.7, Z + 1.42), (-6.3, Z + 1.35), (-6.65, Z + .95), (-6.65, Z + .1), (-6.3, Z - .1), (-5.1, Z + .2)], .11, 'paint'); tailplane(h, 2.2, -4.7, 1.55, 1.15, Z + .38, struts=-.42); tailwheel(h, -5.4, Z, Z - .56, .14)
    propeller(g, (2.95, 0, Z), 1.60, blades=2, spin=(.20, .13), chord=.26, mat='wood'); stands(h, 1.35, 12); g.place('seat_1', (-.6, 0, Z)); g.place('seat_2', (-2.1, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-3.1, 0, Z + .96), (-1, 0, .3)); g.place('bomb', (.05, 2.3, Z - .6))
    return exact(g, 10.36, 13.71).build('aircraft')


ALL = dict(b534=b534, s328=s328)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')

"""French aircraft of 1940 that had no model: the ground attack bomber Bréguet 693, the American Martin 167 and Vought 156, and the seaplanes of the navy: Latécoère 298, LeO H-257 bis, Bréguet 521.
Built with the shapes of tools/assets/guns/air.py and planes2.py.
Run: tools/assets/blender tools/assets/allies/planes40.py breguet693|martin167|vought156|late298|leo257|breguet521 [--look]

Length and span are those of the English Wikipedia's tables (read December 2026) and are forced on the shape at the end (air.exact). Outlines by eye after pictures on Commons: the three-view drawing of the Latécoère 298 in L'Aérophile, December 1943
(places measured on it, +-5 cm); photographs of the Martin XA-22, the SB2U-3, the LeO H-256 and H-258, the Bréguet 521 of 1936; the Bréguet 693 from what I remember. The navy's grey-blue is ours."""
import sys, os; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', 'guns')); sys.path.append(HERE)
from air import *
from planes import bomb
from planes2 import french, stripes, nacelle, glazed, exhausts, tailwheel, FR
from planes4 import pontoon
import check
from horse_fr import run
from planes36 import always, coat, rounds
from planes36b import bays, ring_cockpit

NAVY, NAVY2 = (.300, .345, .380), (.500, .570, .610)


def frames(h, can, xs, r):
    """The bars of a canopy close by only: farther off their triangles are needed for the marks."""
    with h.levels(0): hoops(h, can, xs, r)


def breguet693():
    """Bréguet 693 AB2: length 9.67, span 15.37, height 3.19. Two engines that reach farther forward than the short nose, a slim body, twin fins; the wheels show half when they are folded."""
    g = Model('Breguet693', french(1.55, 3.2)); h = g.part('hull'); Z = 1.95
    secs = [(-5.6, Z + .24, .05, .10, .12), (-4.2, Z + .20, .18, .24, .28), (-2.0, Z + .10, .34, .44, .50), (.2, Z, .43, .54, .62), (1.7, Z - .04, .40, .46, .56), (2.5, Z - .08, .28, .30, .38), (2.95, Z - .10, .12, .13, .16)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    can = [(-2.0, Z + .46, .18, .05, .1), (-1.5, Z + .48, .32, .34, .1), (.1, Z + .52, .34, .42, .1), (1.0, Z + .46, .32, .38, .1), (1.65, Z + .38, .22, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); frames(h, can, (-1.5, -.95, -.4, .1, .55, 1.0), .016); h.tube((-1.8, 0, Z + .70), (-2.6, 0, Z + .86), .022, 'steel', n=5)
    for y in (-.12, .10): h.tube((2.5, y, Z - .20), (3.2, y, Z - .20), .02, 'steel', n=5)
    w = Wing([(.35, 1.35, 2.75, Z - .16, .15), (2.3, 1.25, 2.55, Z - .08, .14), (5.6, .75, 1.65, Z + .16, .12), (7.1, .35, 1.0, Z + .27, .10), (7.68, -.10, .40, Z + .31, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.10, 6.1, FR(.50), FR(.50), -3.1, Z + .14, FR(.30))
    for s in (-1, 1):
        nacelle(g, h, s, s * 2.15, 3.35, Z - .06, .52, 1.05, 4.4, 1.40, spin=(.28, .16), gear_=(((1.15, Z - .42), (.12, -1.12), .42, .21), dict(back=95, fork=.17)))
        with h.at(Matrix.Translation((0, s * 1.75, 0))): fin(h, [(-4.75, Z + .30), (-5.0, Z + 1.05), (-5.35, Z + 1.28), (-5.85, Z + 1.15), (-6.05, Z + .65), (-5.95, Z - .10), (-5.6, Z - .28), (-5.0, Z - .05)], .08, 'paint')
    stripes(h, (-6.02, -5.84, -5.66, -5.48), Z - .02, Z + 1.05, fy=(-1.75, 1.75), t=.045); always(h, lambda: tailplane(h, 1.85, -4.5, 1.35, 1.10, Z + .36)); tailwheel(h, -4.9, Z, Z - .42, .16); stands(h, 1.25, 11)
    g.place('seat_1', (.7, 0, Z + .1)); g.place('muzzle_mg', (3.25, 0, Z - .2)); g.place('muzzle_mg_2', (-2.6, 0, Z + .86), (-1, 0, .2)); g.place('bomb', (0, 0, Z - .7))
    return exact(g, 9.67, 15.37).build('aircraft')


def martin167():
    """Martin 167 F, bought in America: length 14.20, span 18.70, height 5.0. A deep narrow body with a glass nose, long straight wings, two round engines."""
    g = Model('Martin167', french(2.0, 4.0)); h = g.part('hull'); Z = 2.30
    secs = [(-8.0, Z + .46, .06, .14, .16), (-6.0, Z + .36, .24, .36, .40), (-3.4, Z + .16, .40, .64, .68), (-.4, Z, .46, .78, .86), (2.6, Z - .02, .46, .74, .84), (4.0, Z - .02, .44, .66, .74)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    glazed(h, [(3.98, Z - .02, .435, .65, .73), (4.8, Z - .02, .40, .58, .60), (5.35, Z - .04, .27, .38, .40), (5.62, Z - .06, .10, .12, .14)], (4.0, 4.5, 4.95, 5.35), 14)
    can = [(1.0, Z + .74, .20, .05, .1), (1.5, Z + .74, .36, .38, .1), (2.5, Z + .70, .36, .36, .1), (3.2, Z + .62, .24, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); frames(h, can, (1.5, 2.0, 2.5), .018); turret(h, -2.0, Z + .66, .38, .36)
    w = Wing([(.38, 2.05, 3.10, Z - .22, .16), (2.6, 1.95, 2.90, Z - .10, .15), (6.6, 1.35, 1.95, Z + .22, .12), (8.7, .95, 1.25, Z + .38, .10), (9.35, .45, .50, Z + .43, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, .35, 7.4, FR(.62), FR(.62), -4.4, Z + .24, FR(.36))
    for s in (-1, 1): nacelle(g, h, s, s * 2.45, 3.70, Z - .10, .62, 1.10, 5.2, 1.62, spin=(.24, .14), gear_=(((1.6, Z - .50), (.14, -1.33), .50, .24), dict(back=100, fork=.20)), depth=1.1)
    fin(h, [(-6.1, Z + .68), (-6.9, Z + 1.95), (-7.3, Z + 2.25), (-8.0, Z + 2.25), (-8.5, Z + 1.8), (-8.55, Z + .55), (-8.2, Z + .30), (-6.8, Z + .5)], .13, 'paint'); stripes(h, (-8.52, -8.28, -8.04, -7.80), Z + .55, Z + 2.05, t=.07); tailplane(h, 3.1, -6.3, 1.85, 1.25, Z + .52); tailwheel(h, -7.1, Z + .2, Z - .55, .19); stands(h, 1.75, 9)
    g.place('seat_1', (2.0, 0, Z + .2)); g.place('muzzle_mg', (3.0, 4.0, Z + .1)); g.place('muzzle_mg_2', (-2.9, 0, Z + .9), (-1, 0, .2)); g.place('bomb', (0, 0, Z - 1.0))
    return exact(g, 14.20, 18.70).build('aircraft')


def vought156():
    """Vought 156 F, the dive bomber of the French navy: length 10.36, span 12.78, height 4.34. A low wing, a round engine, a long greenhouse. The Loire-Nieuport 401 did the same work."""
    g = Model('Vought156', coat(NAVY, NAVY2, line=1.35)); h = g.part('hull'); Z = 1.85
    secs = [(-6.0, Z + .26, .05, .14, .16), (-4.4, Z + .20, .22, .36, .38), (-2.0, Z + .08, .42, .56, .58), (.4, Z, .52, .62, .64), (2.0, Z, .56, .60, .60), (2.6, Z, .56, .57, .57)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 3.55, 0, Z, .60, 1.0, 'paint'); can = [(-2.9, Z + .50, .16, .05, .1), (-2.3, Z + .54, .32, .34, .1), (-.4, Z + .58, .36, .44, .1), (.8, Z + .58, .34, .42, .1), (1.5, Z + .54, .24, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); frames(h, can, (-2.3, -1.7, -1.1, -.5, .1, .8), .018); h.tube((-2.6, 0, Z + .80), (-3.4, 0, Z + .95), .022, 'steel', n=5)
    w = Wing([(.35, 1.55, 2.75, Z - .42, .15), (1.9, 1.50, 2.65, Z - .42, .15), (4.6, .95, 1.90, Z - .14, .13), (5.9, .55, 1.25, Z + .0, .10), (6.39, .10, .50, Z + .05, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, .0, 5.0, FR(.55), FR(.55), -3.2, Z + .16, FR(.34))
    for s in (-1, 1): gear(g, s * 1.70, (.95, Z - .52), (.15, -1.02), .38, .18, back=92, fork=0)
    bomb(h, (.6, 0, Z - .92), .20, 1.7)
    fin(h, [(-4.6, Z + .50), (-5.1, Z + 1.45), (-5.5, Z + 1.85), (-6.1, Z + 1.85), (-6.5, Z + 1.45), (-6.55, Z + .4), (-6.3, Z + .12), (-5.2, Z + .3)], .11, 'paint'); stripes(h, (-6.52, -6.30, -6.08, -5.86), Z + .40, Z + 1.68, t=.06); tailplane(h, 2.3, -4.7, 1.65, 1.15, Z + .36); tailwheel(h, -5.4, Z, Z - .42, .15); stands(h, 1.1, 13)
    propeller(g, (3.65, 0, Z), 1.62, blades=2, spin=(.20, .12), chord=.27, hub='metal'); g.place('seat_1', (.6, 0, Z + .1)); g.place('seat_2', (-1.9, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (1.4, 2.2, Z - .3)); g.place('muzzle_mg_2', (-3.4, 0, Z + .95), (-1, 0, .2)); g.place('bomb', (.6, 0, Z - 1.0))
    return exact(g, 10.36, 12.78).build('aircraft')


def late298():
    """Latécoère 298, the torpedo seaplane that bombed the bridges of the Oise in May 1940: length 12.56, span 15.50, height 5.25. Wings drawn like a leaf, two floats almost as long as the body."""
    g = Model('Late298', coat(NAVY, NAVY2, line=2.75, size=3.4)); h = g.part('hull'); Z = 2.95
    secs = [(-7.9, Z + .30, .05, .12, .14), (-6.0, Z + .26, .16, .26, .34), (-3.4, Z + .18, .30, .44, .62), (-1.2, Z + .10, .40, .54, .78), (1.2, Z + .04, .42, .56, .84), (2.4, Z, .42, .50, .72), (3.2, Z - .02, .36, .42, .56), (3.55, Z - .02, .27, .30, .36)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    can = [(-2.6, Z + .52, .12, .05, .1), (-1.6, Z + .60, .30, .30, .1), (-.6, Z + .62, .34, .40, .1), (.7, Z + .60, .34, .40, .1), (1.3, Z + .56, .22, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); frames(h, can, (-1.6, -1.1, -.6, .05, .7), .018); h.tube((-2.0, 0, Z + .85), (-2.8, 0, Z + 1.0), .022, 'steel', n=5)
    exhausts(h, [1.7 + .24 * k for k in range(6)], .38, Z + .22)
    w = Wing([(.38, 1.50, 3.40, Z - .30, .15), (1.9, 1.42, 2.95, Z - .22, .15), (4.6, 1.22, 2.05, Z + .02, .13), (6.8, 1.0, 1.15, Z + .22, .10), (7.75, .60, .30, Z + .31, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, .30, 5.7, FR(.52), FR(.52), -4.6, Z + .22, FR(.30))
    for s in (-1, 1):
        h.box(.1, 1.0, s * .70 - .28, s * .70 + .28, Z - .80, Z - .46, 'paint2', .06); h.box(1.0, 1.005, s * .70 - .24, s * .70 + .24, Z - .76, Z - .50, 'soot'); pontoon(h, s * 1.76, -3.7, 4.7, 1.30, .56)
        for x0, x1 in ((1.9, 1.25), (-.35, -.05)): h.beam((x0, s * 1.76, 1.18), (x1, s * 1.45, w.top(x1, 1.45, -1)), .22, .09, 'paint2')
        h.beam((1.2, s * 1.55, 1.18), (1.1, s * .35, Z - .70), .14, .06, 'paint2'); h.beam((.0, s * 1.76, 1.18), (1.1, s * 1.45, w.top(1.1, 1.45, -1)), .10, .05, 'paint2')
    h.tube((1.9, -1.7, 1.15), (1.9, 1.7, 1.15), .05, 'paint2', n=6)
    h.lathe([(-3.0, .05), (-2.6, .16), (-2.2, .20), (1.7, .20), (2.2, .16), (2.35, 0)], 12, 'steel', at(.3, 0, Z - .96))
    fin(h, [(-5.9, Z + .48), (-6.55, Z + 1.55), (-7.0, Z + 1.98), (-7.6, Z + 1.95), (-8.0, Z + 1.4), (-8.05, Z + .30), (-7.7, Z + .20), (-6.4, Z + .4)], .11, 'paint'); stripes(h, (-8.00, -7.78, -7.56, -7.34), Z + .38, Z + 1.75, t=.06); tailplane(h, 2.55, -6.1, 1.75, 1.35, Z + .30)
    propeller(g, (3.60, 0, Z - .02), 1.62, blades=3, spin=(.46, .26), chord=.24, hub='paint'); g.place('seat_1', (.4, 0, Z + .1)); g.place('muzzle_mg', (2.0, 3.0, Z)); g.place('muzzle_mg_2', (-2.8, 0, Z + 1.0), (-1, 0, .2)); g.place('bomb', (.3, 0, Z - 1.0))
    return exact(g, 12.56, 15.50).build('aircraft')


def leo257():
    """Lioré et Olivier LeO H-257 bis, the big biplane of the navy's patrol squadrons, seaplane and landplane by turns: length 17.54, span 25.50, height 6.80. The crate of the LeO 20 grown longer, two covered engines on the lower wing, two long floats."""
    g = Model('LeO257', coat(NAVY, NAVY2, line=3.0, size=4.5)); h = g.part('hull'); Z = 3.45; e = 5
    secs = [(-9.9, Z + .62, .08, .22, .26, e), (-7.4, Z + .46, .32, .44, .56, e), (-3.4, Z + .16, .56, .76, .86, e), (.4, Z, .64, .94, .96, e), (3.8, Z, .64, .94, .96, e), (4.8, Z - .02, .60, .74, .88, e), (6.4, Z - .04, .54, .60, .76, e), (6.8, Z - .06, .40, .46, .56, 4)]; always(h, lambda: loft(h, secs, 'paint', 16)); hw = half_width(secs)
    h.box(6.60, 6.84, -.34, .34, Z - .46, Z - .06, 'canopy', .04); ring_cockpit(h, 5.95, Z + .52, .46, back=False); turret(h, -3.0, Z + .88, .44, .40)
    can = [(2.7, Z + .90, .34, .05, .1, 4), (3.1, Z + .92, .54, .42, .1, 4), (4.1, Z + .88, .54, .42, .1, 4), (4.7, Z + .74, .38, .05, .1, 4)]; loft(h, can, 'canopy', 10, smooth=False); frames(h, can, (3.1, 3.6, 4.1), .02)
    for s in (-1, 1):
        for x in (5.2, 2.2, 1.2, -.8):
            with h.levels(0): h.box(x - .20, x + .20, s * (hw(x, Z) - .02), s * (hw(x, Z) + .014), Z - .10, Z + .24, 'canopy')
    up = Wing([(.0, 2.30, 2.95, Z + 1.65, .11), (10.6, 2.30, 2.95, Z + 1.92, .11), (12.0, 2.0, 2.50, Z + 1.95, .10), (12.75, 1.3, 1.6, Z + 1.96, .08)]); lo = Wing([(.20, 2.10, 2.95, Z - .72, .12), (10.4, 2.10, 2.95, Z - .30, .11), (11.7, 1.8, 2.50, Z - .25, .10), (12.4, 1.1, 1.6, Z - .24, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); n = len(h.items); bays(h, up, lo, (2.75, 6.2, 9.8), (1.40, -.20), .15); h.items[n:] = [q for q in h.items[n:] if tuple(q[4]) != (3,)]; rounds(h, up, hw, .85, 11.0, FR(.85)); rounds(h, lo, hw, .65, 10.7, None, FR(.85), -5.2, Z + .28, FR(.40))
    for s in (-1, 1):
        y = s * 2.75
        with h.levels(0, 1, 2): nacelle(g, h, s, y, 3.75, Z - .30, .72, 1.0, 5.4, 1.75, blades=3, spin=(.22, .14), depth=1.1)
        for q in (1.3, -.2): h.beam((q, s * .58, Z + .84), (q + .1, s * 1.0, up.top(q, 1.0, -1)), .11, .045, 'paint2')
        with h.levels(0, 1): pontoon(h, s * 2.45, -4.8, 6.2, 1.55, .66)
        with h.levels(2): h.beam((-4.8, s * 2.45, 1.3), (1.0, s * 2.45, .85), .2, .25, 'paint2', 1.2, 1.4); h.beam((6.2, s * 2.45, 1.4), (1.0, s * 2.45, .85), .25, .25, 'paint2', 1.2, 1.4)
        with h.levels(3): h.beam((-4.2, s * 2.45, 1.25), (5.4, s * 2.45, .95), .5, .4, 'paint2', 1.1, 1.2)
        for x0, x1 in ((2.6, 1.6), (.7, 1.0), (-1.2, -.5)): h.beam((x0, s * 2.45, 1.42), (x1, s * 2.65, lo.top(x1, 2.65, -1)), .15, .07, 'paint2')
        with h.levels(0):
            for x0, x1 in ((2.6, 1.6), (.7, 1.0), (-1.2, -.5)): h.beam((x0, s * 2.35, 1.42), (x1, s * .62, Z - .80), .11, .05, 'paint2')
    for x in (2.6, -1.2): h.tube((x, -2.3, 1.38), (x, 2.3, 1.38), .05, 'paint2', n=6)
    fin(h, [(-7.2, Z + .90), (-8.5, Z + 2.45), (-9.0, Z + 2.75), (-9.9, Z + 2.75), (-10.5, Z + 2.4), (-10.6, Z + .55), (-10.2, Z + .32), (-8.2, Z + .7)], .16, 'paint'); stripes(h, (-10.56, -10.27, -9.98, -9.69), Z + .62, Z + 2.52, t=.085); tailplane(h, 3.6, -7.6, 2.3, 1.75, Z + .86, struts=-.55)
    g.place('seat_1', (3.5, .28, Z + .3)); g.place('muzzle_mg', (7.3, 0, Z + .95)); g.place('muzzle_mg_2', (-4.2, 0, Z + 1.2), (-1, 0, .2)); g.place('bomb', (.4, 0, Z - 1.1))
    return exact(g, 17.54, 25.50).build('aircraft')


def breguet521():
    """Bréguet 521 Bizerte, the long-range flying boat of the French navy: length 20.48, span 35.18, height 7.50. A tall boat, one great wing over it with three engines beneath, a short lower wing that carries the floats, a single high fin."""
    g = Model('Breguet521', coat((.440, .470, .480), (.560, .600, .610), line=1.7, size=5.5)); h = g.part('hull'); Z = 1.85
    secs = [(-11.6, Z + 1.75, .12, .22, .30, 2.6), (-8.4, Z + 1.25, .36, .44, .74, 2.8), (-4.0, Z + .52, .84, .84, 1.30, 3), (-.6, Z + .20, 1.12, 1.12, 1.72, 3), (-.5, Z + .20, 1.14, 1.12, 1.95, 3), (4.4, Z + .20, 1.14, 1.12, 1.95, 3), (6.8, Z + .34, .92, .90, 1.60, 2.8), (8.4, Z + .60, .50, .54, .96, 2.6), (9.0, Z + .78, .14, .24, .36)]; loft(h, secs, 'paint', 18); hw = half_width(secs)
    can = [(2.6, Z + 1.24, .60, .05, .1, 3), (3.1, Z + 1.26, .88, .52, .1, 3), (5.4, Z + 1.18, .84, .50, .1, 3), (6.5, Z + .96, .56, .10, .1, 3)]; loft(h, can, 'canopy', 12, smooth=False); frames(h, can, (3.1, 3.7, 4.3, 4.9, 5.4), .024); ring_cockpit(h, 7.6, Z + 1.02, .42, back=False); ring_cockpit(h, -11.0, Z + 1.96, .30); turret(h, -4.4, Z + 1.28, .48, .40)
    for s in (-1, 1):
        for x in (6.0, 3.4, 2.0, .6, -2.6):
            with h.levels(0): h.lathe([(0, .19), (.02, .19)], 10, 'canopy', at(x, s * (hw(x, Z + .35) - .006), Z + .35, rz=90 * s))
    U = Z + 3.55; up = Wing([(.0, 2.65, 5.10, U, .13), (5.6, 2.65, 5.10, U + .10, .13), (13.4, 1.95, 4.20, U + .30, .12), (16.4, 1.35, 3.00, U + .38, .10), (17.59, .40, 1.2, U + .41, .08)]); lo = Wing([(.90, 1.25, 2.65, Z + 1.00, .12), (4.6, 1.15, 2.60, Z + 1.14, .12), (6.4, .80, 1.90, Z + 1.20, .10), (7.0, .20, .8, Z + 1.22, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); rounds(h, up, hw, .0, 14.4, FR(1.15), FR(1.15), -6.2, Z + .95, FR(.42))
    for s in (-1, 1):
        with h.levels(3): h.beam((.0, s * 5.4, Z + 1.2), (.4, s * 9.6, U + .16), .9, .20, 'paint2')
        for x0, x1 in ((.75, 1.6), (-.75, -1.2)): h.beam((x0, s * 5.4, lo.top(x0, 5.4)), (x1, s * 9.8, up.top(x1, 9.8, -1)), .22, .08, 'paint2'); h.beam((x0, s * 2.3, lo.top(x0, 2.3)), (x1, s * 3.6, up.top(x1, 3.6, -1)), .16, .07, 'paint2'); h.beam((x0, s * .85, Z + 1.20), (x1, s * .9, up.top(x1, .9, -1)), .16, .07, 'paint2')
        T = Matrix.Translation((.2, s * 5.6, 0)); loft(h, [(-2.3, Z + .05, .06, .10, .10), (-.9, Z - .05, .42, .30, .42, 2.4), (1.1, Z - .05, .48, .32, .50, 2.4), (2.4, Z + .08, .14, .16, .20)], 'paint', 10, T)
        for x in (.8, -.6): h.beam((x, s * 5.6, Z + .15), (x, s * 5.5, lo.top(x, 5.5, -1) + .03), .14, .06, 'paint2')
        h.beam((-9.3, s * .30, Z + 1.75), (-9.6, s * 2.2, Z + 3.10), .12, .05, 'paint2')
    for y in (3.7, -3.7): nacelle(g, h, 1 if y > 0 else -1, y, 4.35, U - .42, .72, 1.10, 5.2, 1.75, blades=3, spin=(.24, .15), depth=1.0)
    loft(h, [(-1.2, U - .40, .06, .08, .10), (.8, U - .42, .46, .42, .56), (2.9, U - .42, .66, .62, .68), (3.4, U - .42, .67, .67, .67)], 'paint', 14)
    radial(h, 4.35, 0, U - .42, .72, 1.10, 'paint'); pod(h, 4.35, 0, U - .42, .72, 1.3, 3.5); propeller(g, (4.45, 0, U - .42), 1.75, blades=3, spin=(.24, .15), name='screw_3', chord=.24, phase=60)
    fin(h, [(-8.6, Z + 1.75), (-9.4, Z + 3.9), (-9.9, Z + 4.75), (-10.6, Z + 5.05), (-11.6, Z + 4.95), (-12.2, Z + 4.4), (-12.35, Z + 2.2), (-11.9, Z + 1.75)], .22, 'paint'); stripes(h, (-12.28, -11.86, -11.44, -11.02), Z + 2.3, Z + 4.55, t=.115); tailplane(h, 4.5, -8.9, 2.9, 2.2, Z + 3.15)
    g.place('seat_1', (4.9, .4, Z + .7)); g.place('muzzle_mg', (8.7, 0, Z + 1.45)); g.place('muzzle_mg_2', (-5.7, 0, Z + 1.7), (-1, 0, .2)); g.place('bomb', (.2, 3.4, Z + .8))
    return exact(g, 20.48, 35.18).build('aircraft')


ALL = dict(breguet693=breguet693, martin167=martin167, vought156=vought156, late298=late298, leo257=leo257, breguet521=breguet521)
if __name__ == '__main__':
    for n in [a for a in sys.argv if a in ALL] or ALL: run(ALL[n], kind='aircraft')

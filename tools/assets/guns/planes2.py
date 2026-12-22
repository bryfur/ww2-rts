"""Aircraft of the other air forces, 1936 to 1940. Length and span are those of the English Wikipedia's tables (read December 2026) unless `remembered` is said; every shape is stretched to them at the end (air.exact).
Outlines are drawn by eye after photographs on Commons; heights along the body and chords of the wings are guesses within some 10 cm. The Finnish, German and Italian emblems of the time are left out."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
from planes import spat, bomb, spotted, BLACKGREEN, DARKGREEN, LIGHTBLUE
import check

SOVGREEN, SOVBLUE, SOVBLACK = (.300, .345, .220), (.530, .640, .690), (.150, .160, .150)
FRGREY, FRKHAKI, FRBROWN, FRBLUE = (.345, .380, .405), (.360, .375, .250), (.330, .255, .195), (.520, .610, .660)
DKGREEN, DKEARTH, SKY, NIGHT = (.250, .285, .215), (.400, .320, .225), (.600, .640, .590), (.105, .105, .110)


def red_stars(h, wing, hw, x, y, r, bx=None, bz=0, br=0, fx=None, fz=0, fr=0, both=False, fy=(0,), other=None):
    """Under the wing tips, on the sides of the body, on the rudder; above the wings only where asked."""
    for s in (-1, 1):
        star(h, on_wing(wing, -1), (x, s * y), r)
        if both: star(h, on_wing(other or wing, 1), (x, s * y), r)
        if bx is not None: star(h, on_body(hw, s), (bx, bz), br, turn=90)
        if fx is not None:
            for q in fy: star(h, on_fin(q, s), (fx, fz), fr, turn=90)


def headrest(h, x, z, w=.20, up=.26, l=1.5): loft(h, [(x - l, z - .02, .04, .03, .1), (x - .35, z, w * .85, up, .1), (x, z, w * .9, up * 1.05, .1)], 'paint', 8)
def exhausts(h, xs, y, z, d=.10):
    for s in (-1, 1):
        with h.levels(0, 1):
            for x in xs: h.beam((x, s * y, z), (x - .10, s * (y + d), z - .02), .06, .06, 'soot')
def tailwheel(h, x, z0, z, r=.13): h.beam((x + .18, 0, z0), (x, 0, z), .05, .05, 'paint2'); wheel_of(h, (x - .02, 0, z - .03), r, r * .6)


def i16():
    """Polikarpov I-16 type 10 or 24: length 6.13, span 9.00."""
    g = Model('I16', paints(SOVGREEN, SOVBLUE, line=1.12)); h = g.part('hull'); Z = 1.35
    secs = [(-4.1, Z + .30, .05, .10, .12), (-3.1, Z + .22, .22, .28, .32), (-1.8, Z + .08, .41, .46, .50), (-.5, Z, .51, .53, .55), (.9, Z - .02, .53, .53, .53)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 1.82, 0, Z - .02, .55, .95, 'paint'); headrest(h, -.85, Z + .46, .24, .30, 1.9); windscreen(h, -.05, Z + .50, .22, .28)
    w = Wing([(.30, .85, 2.10, Z - .34, .15), (1.4, .80, 1.95, Z - .26, .14), (3.4, .35, 1.30, Z - .04, .11), (4.2, .02, .80, Z + .05, .10), (4.5, -.30, .32, Z + .07, .08)]); w.draw(h, 'paint')
    red_stars(h, w, hw, -.35, 3.3, .42, -2.5, Z + .13, .25, -4.02, Z + .75, .22, both=True)
    fin(h, [(-2.95, Z + .38), (-3.35, Z + 1.0), (-3.7, Z + 1.2), (-4.1, Z + 1.1), (-4.35, Z + .7), (-4.36, Z + .1), (-4.1, Z - .02), (-3.4, Z + .2)], .10, 'paint'); tailplane(h, 1.62, -2.95, 1.15, .80, Z + .30)
    for s in (-1, 1): gear(g, s * 1.02, (.45, Z - .36), (.18, -.66), .35, .15, out=-84)
    h.beam((-3.6, 0, Z), (-3.85, 0, Z - .42), .05, .06, 'steel'); propeller(g, (1.92, 0, Z - .02), 1.38, blades=2, spin=(.34, .16), chord=.24, hub='paint'); stands(h, .75, 14)
    g.place('muzzle_mg', (1.2, .3, Z + .45)); g.place('seat_1', (-.6, 0, Z))
    return exact(g, 6.13, 9.00).build('aircraft')


def chaika(name, L, S, gull, spats, coat, marks, low):
    g = Model(name, coat); h = g.part('hull'); Z = 1.62
    secs = [(-4.0, Z + .24, .05, .10, .12), (-3.1, Z + .18, .20, .26, .32), (-1.7, Z + .08, .40, .48, .56), (-.4, Z, .50, .56, .62), (.8, Z - .02, .54, .56, .58)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 1.72, 0, Z - .02, .58, .95, 'paint' if not gull else 'paint2'); headrest(h, -1.02, Z + .44, .24, .36, 1.9); windscreen(h, -.20, Z + .52, .22, .28)
    y = S / 2
    if gull: up = Wing([(.10, 1.05, 1.15, Z + .50, .12), (.75, 1.08, 1.45, Z + .98, .12), (1.2, 1.06, 1.60, Z + 1.10, .12), (y * .72, .98, 1.55, Z + 1.16, .11), (y * .92, .75, 1.10, Z + 1.18, .10), (y, .42, .42, Z + 1.18, .08)])
    else: up = Wing([(.0, 1.05, 1.60, Z + 1.22, .11), (y * .72, 1.02, 1.60, Z + 1.24, .11), (y * .92, .80, 1.15, Z + 1.26, .10), (y, .45, .45, Z + 1.26, .08)])
    lo = Wing([(.12, .42, 1.30, Z - .46, .11), (low * .72, .38, 1.25, Z - .38, .11), (low * .92, .20, .90, Z - .35, .10), (low, -.08, .34, Z - .34, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, low * .72, (.05, -.35), (.55, .5 if gull else .55, Z + .48), single=True)
    marks(h, up, lo, hw, Z)
    fin(h, [(-2.95, Z + .32), (-3.4, Z + .95), (-3.75, Z + 1.12), (-4.15, Z + 1.02), (-4.4, Z + .62), (-4.38, Z + .0), (-4.1, Z - .10), (-3.4, Z + .15)], .10, 'paint'); tailplane(h, 1.55, -2.95, 1.15, .80, Z + .28, struts=-.35)
    for s in (-1, 1):
        if spats: spat(h, .85, s * .88, (Z - .50, .45), .34, .15, 'paint2')
        else: leg(h, .85, s * .92, .36, .15, (.55, .34, Z - .45), (-.05, .32, Z - .45))
    h.beam((-3.5, 0, Z - .05), (-3.85, 0, Z - .50), .05, .06, 'steel'); propeller(g, (1.80, 0, Z - .02), 1.40, blades=2, spin=(.30, .15) if not gull else (.2, .1), chord=.24, hub='star' if gull else 'paint'); stands(h, .85, 14)
    g.place('muzzle_mg', (1.2, .25, Z + .5)); g.place('seat_1', (-.75, 0, Z))
    return exact(g, L, S).build('aircraft')


def i15bis():
    """Polikarpov I-15bis: straight upper wing. Length 6.27, span 10.20 (remembered: the page has only the I-15)."""
    return chaika('I15bis', 6.27, 10.20, False, True, paints(SOVGREEN, SOVBLUE, line=1.30), lambda h, up, lo, hw, Z: (red_stars(h, lo, hw, -.2, 2.9, .38, -2.4, Z + .12, .28, -4.0, Z + .55, .22), [star(h, on_wing(up, 1), (.25, s * 3.9), .45) for s in (-1, 1)]), 3.7)


def i15():
    """Polikarpov I-15, the "Chato" of the Spanish Republic, 1936: gull upper wing. Length 6.10, span 9.75, lower wing 7.50. Red bands round body and wings and the rudder in red, yellow and violet."""
    def marks(h, up, lo, hw, Z):
        for s in (-1, 1):
            for a, b in ((3.55, 4.05), (4.05, 4.55)):
                for wing, side in ((up, 1), (up, -1)): wing.mark(h, [(-.45, s * b), (1.0, s * b), (1.0, s * a), (-.45, s * a)], 'star', side, .006)
        for k in range(4):                                      # the band behind the cockpit
            for s in (-1, 1): z0, z1 = Z - .36 + .2 * k, Z - .16 + .2 * k; body_mark(h, hw, [(-2.75, z0), (-2.2, z0), (-2.2, z1), (-2.75, z1)], 'star', 1, s)
        for s in (-1, 1):
            put, up_ = on_fin(0, s)
            for k, m in enumerate(('star', 'yellow', 'violet')): patch(h, [(-4.37, Z + .10 + .30 * k), (-3.95, Z + .10 + .30 * k), (-3.95, Z + .40 + .30 * k), (-4.37 + .06 * k, Z + .40 + .30 * k)][::1], put(1), ('violet', 'yellow', 'star')[k], up_, 1)
    c = paints((.330, .375, .250), (.560, .610, .620), line=1.25); c['violet'] = lambda: mats.mat.marking((.33, .22, .42), 'violet', .15)
    return chaika('I15', 6.10, 9.75, True, False, c, marks, 3.75)


def sb():
    """Tupolev SB 2M-100A of 1939, the fast bomber: length 12.57, span 20.33. Round radiators before the engines, a glazed nose."""
    g = Model('SB', paints(SOVGREEN, SOVBLUE, line=1.75, size=4)); h = g.part('hull'); Z = 2.15
    secs = [(-7.6, Z + .42, .05, .10, .12), (-6.2, Z + .34, .22, .30, .32), (-4.0, Z + .18, .40, .50, .52), (-1.5, Z + .05, .50, .64, .66), (1.0, Z, .52, .68, .70), (2.6, Z - .02, .51, .62, .68), (3.4, Z - .06, .48, .54, .62)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    nose = [(3.38, Z - .06, .475, .535, .615), (3.9, Z - .08, .46, .50, .56), (4.4, Z - .10, .36, .38, .42), (4.72, Z - .12, .14, .14, .16)]; loft(h, nose, 'canopy', 14, smooth=False); hoops(h, nose, (3.4, 3.85, 4.3), .02)
    for k in range(8): a = tau * (k + .5) / 8; h.sweep([(q[0], cos(a) * q[2] * 1.01, q[1] + sin(a) * (q[3] if sin(a) > 0 else q[4]) * 1.01) for q in nose], .014, 'paint', 4)
    for q in (-.12, .12): h.tube((4.55, q, Z + .02), (5.2, q, Z + .06), .02, 'steel', n=4)
    can = [(.55, Z + .60, .24, .05, .1), (1.0, Z + .62, .36, .42, .1), (2.0, Z + .60, .36, .44, .1), (2.65, Z + .54, .26, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (1.0, 1.5, 2.0), .016)
    back = [(-3.3, Z + .56, .22, .05, .1), (-2.8, Z + .58, .34, .32, .1), (-1.7, Z + .62, .36, .36, .1), (-1.1, Z + .62, .22, .05, .1)]; loft(h, back, 'canopy', 10, smooth=False); hoops(h, back, (-2.8, -2.2, -1.7), .016); h.tube((-2.7, 0, Z + .85), (-3.5, 0, Z + 1.05), .022, 'steel', n=5)
    w = Wing([(.45, 1.45, 3.9, Z - .34, .15), (2.9, 1.35, 3.35, Z - .20, .14), (6.5, .85, 2.35, Z + .16, .12), (9.2, .35, 1.30, Z + .42, .10), (10.0, -.10, .60, Z + .50, .09)]); w.draw(h, 'paint')
    red_stars(h, w, hw, -.45, 8.0, .75, -5.0, Z + .26, .34)
    for s in (-1, 1):
        y = s * 2.75
        with h.at(Matrix.Translation((0, y, 0))):
            loft(h, [(-2.5, Z - .22, .06, .08, .08), (-1.0, Z - .22, .36, .30, .40), (1.0, Z - .16, .50, .46, .58), (2.3, Z - .12, .52, .50, .58), (2.75, Z - .10, .50, .48, .54)], 'paint', 14)
            h.lathe([(-.05, .50), (.06, .47), (.08, .42), (-.10, .40), (-.12, .14)], 14, 'paint', at(2.80, 0, Z - .12), caps=(0, 0)); h.lathe([(-.10, .42), (-.09, 0)], 12, 'soot', at(2.80, 0, Z - .12), caps=(0, 0))
            for k in range(8): a = tau * k / 8; h.beam((2.78, cos(a) * .14, Z - .12 + sin(a) * .14), (2.78, cos(a) * .42, Z - .12 + sin(a) * .42), .03, .02, 'steel')
        exhausts_at(h, y, [1.0 + .22 * k for k in range(5)], .50, Z + .08)
        pod(h, 2.85, y, Z - .16, .52, 2.0, 4.0); propeller(g, (2.90, y, Z - .12), 1.65, spin=(.34, .16), name=f'screw_{1 if s > 0 else 2}', chord=.25, hub='paint', phase=90 if s > 0 else 30); gear(g, y, (1.15, Z - .55), (.25, -1.10), .48, .24, back=100, fork=.20)
    fin(h, [(-5.8, Z + .60), (-6.5, Z + 1.45), (-6.9, Z + 1.75), (-7.4, Z + 1.70), (-7.75, Z + 1.25), (-7.85, Z + .6), (-7.7, Z + .15), (-6.5, Z + .35)], .15, 'paint'); tailplane(h, 2.75, -5.75, 1.75, 1.05, Z + .55); tailwheel(h, -6.9, Z + .05, Z - .42, .18); stands(h, 1.4, 9)
    g.place('muzzle_mg', (5.2, 0, Z)); g.place('muzzle_mg_2', (-3.5, 0, Z + 1.05), (-1, 0, .3)); g.place('bomb', (0, 0, Z - .7)); g.place('seat_1', (1.6, 0, Z))
    return exact(g, 12.57, 20.33).build('aircraft')


def exhausts_at(h, y, xs, d, z):
    for s in (-1, 1):
        with h.levels(0, 1):
            for x in xs: h.beam((x, y + s * d * .92, z), (x - .10, y + s * (d + .08), z - .02), .07, .06, 'soot')


def r5():
    """Polikarpov R-5: length 10.56, span 15.50; scout, light bomber and ground attack aircraft with an M-17 engine and a radiator that hangs behind it."""
    g = Model('R5', paints(SOVGREEN, SOVBLUE, line=1.60, size=3)); h = g.part('hull'); Z = 1.95
    secs = [(-6.4, Z + .34, .05, .12, .14, 3), (-4.6, Z + .24, .22, .30, .34, 3), (-2.4, Z + .10, .42, .46, .54, 3.4), (-.4, Z + .02, .50, .54, .64, 3.6), (1.4, Z, .48, .48, .62, 3.6), (2.7, Z, .40, .40, .52, 3.4), (3.45, Z, .28, .26, .34, 3)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for x in (-.35, -1.75): windscreen(h, x, Z + .52, .22, .26)
    h.lathe([(0, .44), (.08, .44)], 14, 'steel', at(-2.25, 0, Z + .52, ry=-90)); h.tube((-2.45, 0, Z + .66), (-3.2, 0, Z + .95), .022, 'steel', n=5); h.box(.75, 1.15, -.30, .30, Z - 1.02, Z - .50, 'paint2', .06); h.box(1.151, 1.155, -.26, .26, Z - .98, Z - .55, 'soot'); exhausts(h, [1.7 + .22 * k for k in range(6)], .36, Z + .22)
    up = Wing([(.0, 1.55, 2.10, Z + 1.35, .10), (5.6, 1.50, 2.10, Z + 1.42, .10), (7.2, 1.35, 1.75, Z + 1.45, .10), (7.75, .95, .90, Z + 1.46, .08)]); lo = Wing([(.12, .85, 1.65, Z - .56, .10), (4.4, .80, 1.65, Z - .42, .10), (5.6, .60, 1.25, Z - .38, .10), (6.0, .30, .60, Z - .37, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 4.3, (.55, -.45), (1.0, .75, Z + .45)); red_stars(h, lo, hw, .05, 4.6, .55, -3.7, Z + .15, .30, -6.35, Z + .75, .28)
    for s in (-1, 1): star(h, on_wing(up, 1), (.45, s * 6.3), .62); leg(h, 1.25, s * 1.05, .45, .17, (1.45, .38, Z - .58), (.15, .38, Z - .60))
    h.tube((1.25, -1.0, .45), (1.25, 1.0, .45), .045, 'paint2', n=6)
    fin(h, [(-4.9, Z + .50), (-5.5, Z + 1.05), (-5.95, Z + 1.35), (-6.5, Z + 1.35), (-6.85, Z + .95), (-6.85, Z + .1), (-6.6, Z - .05), (-5.4, Z + .3)], .10, 'paint'); tailplane(h, 2.3, -4.85, 1.75, 1.35, Z + .42, struts=-.45); h.beam((-5.7, 0, Z), (-6.1, 0, Z - .62), .06, .07, 'steel')
    propeller(g, (3.50, 0, Z), 1.55, blades=2, spin=(.36, .20), chord=.26, mat='wood', hub='paint'); stands(h, 1.25, 12); g.place('seat_1', (-.8, 0, Z)); g.place('seat_2', (-2.2, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-3.2, 0, Z + .95), (-1, 0, .3)); g.place('bomb', (.3, 2.0, Z - .7))
    for s in (-1, 1): bomb(h, (.15, s * 1.7, Z - .82), .13, 1.2); bomb(h, (.15, s * 2.4, Z - .78), .13, 1.2)
    return exact(g, 10.56, 15.50).build('aircraft')


def tb3():
    """Tupolev TB-3 4M-17F: length 24.40, span 41.80, four engines on the front of a wing as thick as a man is tall, a body like a box, all of corrugated sheet; two wheels behind one another on each side."""
    g = Model('TB3', paints(SOVGREEN, SOVBLUE, line=2.9, size=6)); h = g.part('hull'); Z = 3.45
    secs = [(-14.6, Z + .55, .08, .18, .25, 5), (-10.5, Z + .42, .45, .55, .75, 5), (-6.0, Z + .22, .80, .85, 1.05, 5), (-2.0, Z + .08, .95, 1.0, 1.20, 5), (3.4, Z, .95, 1.0, 1.15, 5), (6.6, Z, .90, .92, 1.05, 4.5), (8.3, Z, .72, .72, .80, 3.4), (8.8, Z, .40, .42, .45, 3)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for x, w_ in ((-3.6, .95), (7.6, .75)): h.lathe([(0, w_ * .62), (.10, w_ * .62)], 14, 'steel', at(x, 0, Z + (.72 if x > 0 else 1.02), ry=-90)); h.tube((x, .1, Z + 1.0 + (.25 if x < 0 else 0)), (x + (1.1 if x > 0 else -1.1), .1, Z + 1.35 + (.25 if x < 0 else 0)), .025, 'steel', n=4)
    windscreen(h, 5.4, Z + .92, .55, .40); h.box(8.0, 8.72, -.42, .42, Z - .62, Z - .20, 'canopy', .1)
    w = Wing([(.90, 3.55, 8.0, Z - .30, .19), (4.2, 3.25, 7.2, Z - .15, .19), (10.0, 2.35, 5.4, Z + .22, .17), (16.0, 1.15, 3.8, Z + .60, .14), (19.8, .30, 2.6, Z + .85, .12), (20.9, -.55, 1.0, Z + .92, .10)]); w.draw(h, 'paint')
    red_stars(h, w, hw, -1.0, 16.5, 1.35, -9.0, Z + .35, .55)
    for i, y in enumerate((4.1, -4.1, 9.0, -9.0)):
        le, z = w.section(y)[1], w.section(y)[3]
        with h.at(Matrix.Translation((0, y, 0))): loft(h, [(le - 2.2, z + .25, .20, .25, .3, 3), (le - .4, z + .10, .46, .62, .60, 3.6), (le + 1.1, z + .06, .46, .58, .62, 3.6), (le + 1.75, z + .02, .30, .36, .42, 3)], 'paint', 12); h.box(le + .45, le + .85, -.34, .34, z - 1.05, z - .45, 'paint2', .06); h.box(le + .851, le + .855, -.30, .30, z - 1.0, z - .5, 'soot')
        pod(h, le + 1.75, y, z, .52, 1.6, 2.4, 4); exhausts_at(h, y, [le + .1 + .24 * k for k in range(5)], .47, z + .36); propeller(g, (le + 1.82, y, z + .02), 1.75, blades=2, spin=(.36, .20), name=f'screw_{i + 1}', chord=.30, mat='wood', phase=(80, 20, 130, 60)[i])
    for s in (-1, 1):
        for x in (1.9, .35): wheel_of(h, (x, s * 3.6, .62), .62, .34); h.beam((x, s * 3.38, .62), (1.1, s * 3.38, .82), .10, .10, 'paint2')
        h.beam((1.1, s * 3.40, .75), (1.3, s * 3.9, Z - .75), .22, .16, 'paint2'); h.beam((1.1, s * 3.36, .75), (-.9, s * 1.0, Z - 1.0), .14, .10, 'paint2'); h.beam((1.1, s * 3.36, .75), (2.2, s * 1.0, Z - 1.0), .14, .10, 'paint2')
        for x in (.6, 1.8): bomb(h, (x, s * 1.6, Z - 1.35), .19, 1.7)
    fin(h, [(-11.2, Z + .95), (-12.4, Z + 2.5), (-13.0, Z + 3.0), (-14.2, Z + 3.0), (-15.1, Z + 2.5), (-15.2, Z + .3), (-14.6, Z + .1), (-12.0, Z + .7)], .24, 'paint'); tailplane(h, 5.0, -10.8, 3.6, 2.4, Z + .95, struts=-.6); h.beam((-13.3, 0, Z + .3), (-13.8, 0, Z - .75), .14, .16, 'steel'); stands(h, 1.4, 8)
    for y in (-.25, .25): h.tube((-14.9, y * 1.6, Z + 1.0), (-15.3, y * 1.6, Z + 1.1), .02, 'steel', n=4)
    g.place('bomb', (0, 0, Z - 1.4)); g.place('muzzle_mg', (8.7, .1, Z + 1.35)); g.place('seat_1', (4.8, .4, Z + .4))
    return exact(g, 24.40, 41.80).build('aircraft')


# ---- France, Britain, the Netherlands ----
def french(line=None, size=2.6): return paints(FRGREY, FRBLUE, line=line, size=size, wave=[(FRKHAKI, .36), (FRBROWN, .26)])
def british(line=None, size=3.0, under=SKY, halves=None): return paints(DKGREEN, under, line=line, size=size, wave=[(DKEARTH, .50)], halves=halves)
def dutch(line, size): return paints((.335, .300, .220), (.330, .240, .190), line=line, wave=[((.52, .47, .34), .30), ((.255, .300, .215), .34)], size=size)
HALVES = ((.74, .74, .70), NIGHT)                               # Fighter Command until June 1940: the right half white below, the left one black
FR = lambda r: [(r, 'star'), (r * .70, 'white'), (r * .36, 'paleblue')]
RB = lambda r: [(r, 'blue'), (r * .42, 'star')]                 # the dull British roundel of red and blue; the bright one with white
RWB = lambda r: [(r, 'blue'), (r * .66, 'white'), (r * .34, 'star')]


def rounds(h, wing, hw, x, y, up=None, low=None, bx=None, bz=0, side=None):
    for s in (-1, 1):
        if up: disc(h, on_wing(wing, 1), (x, s * y), up)
        if low: disc(h, on_wing(wing, -1), (x, s * y), low)
        if side: disc(h, on_body(hw, s), (bx, bz), side)


def stripes(h, xs, z0, z1, fy=(0,), t=.05):
    """The French rudder: red at the edge, white, blue at the hinge. xs: four places from the edge forward."""
    for s in (-1, 1):
        for q in fy:
            put, up = on_fin(q, s, t)
            for k, m in enumerate(('star', 'white', 'paleblue')): patch(h, [(xs[k], z0), (xs[k + 1], z0), (xs[k + 1], z1 - .05 * abs(k - 1)), (xs[k], z1 - .05 * abs(k - 1) - (.12 if k == 0 else 0))], put(1), m, up, 1)


def fighter(name, coat, L, S, Z, secs, can, wing, fin_, tp, marks, engine, prop, gears, bars=(), extra=None, stand=(1.0, 13), seat=-.5, tw=(-4.4, .13)):
    """A low-winged fighter. engine: (front of the cowling, its radius, its length) or None; prop: (x, z, radius, blades, spinner); gears(g, h, side)."""
    g = Model(name, coat); h = g.part('hull'); loft(h, secs, 'paint', 16); hw = half_width(secs)
    if engine: radial(h, engine[0], 0, Z, engine[1], engine[2], 'paint')
    loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, bars or [q[0] for q in can[1:-1]], .016)
    w = Wing(wing); w.draw(h, 'paint'); marks(h, w, hw); fin(h, fin_, .10, 'paint'); tailplane(h, *tp[:5], struts=tp[5] if len(tp) > 5 else None); tailwheel(h, tw[0], Z, tw[2] if len(tw) > 2 else Z - .42, tw[1])
    propeller(g, (prop[0], 0, prop[1]), prop[2], blades=prop[3], spin=prop[4], chord=.24, hub='paint2' if engine else 'black')
    for s in (-1, 1): gears(g, h, s)
    if extra: extra(g, h, hw)
    stands(h, *stand); g.place('muzzle_mg', (1.0, 2.0, Z - .2)); g.place('seat_1', (seat, 0, Z))
    return exact(g, L, S).build('aircraft')


def ms406():
    """Morane-Saulnier M.S.406 C1: length 8.17, span 10.61."""
    Z = 1.62
    def extra(g, h, hw):
        exhausts(h, [1.05 + .2 * k for k in range(6)], .42, Z + .14); loft(h, [(-.75, Z - .62, .14, .1, .04), (-.2, Z - .66, .30, .1, .22, 3), (.75, Z - .66, .32, .1, .26, 3), (.95, Z - .62, .28, .1, .20, 3)], 'paint', 10); h.box(.96, .965, -.24, .24, Z - .80, Z - .62, 'soot'); h.tube((2.9, 0, Z - .05), (3.36, 0, Z - .05), .03, 'steel', n=5)
        stripes(h, (-5.42, -5.26, -5.10, -4.94), Z + .12, Z + 1.10)
    return fighter('MS406', french(1.25), 8.17, 10.61, Z, [(-5.0, Z + .26, .05, .10, .12), (-3.9, Z + .20, .20, .28, .32), (-2.2, Z + .10, .38, .46, .50), (-.4, Z, .46, .56, .60), (1.0, Z - .02, .45, .50, .60), (2.1, Z - .04, .38, .40, .52), (2.72, Z - .05, .29, .29, .34)],
                   [(-2.3, Z + .42, .14, .04, .1), (-1.3, Z + .48, .30, .32, .1), (-.2, Z + .52, .32, .36, .1), (.42, Z + .48, .25, .05, .1)], [(.35, 1.0, 2.35, Z - .42, .15), (2.2, .90, 2.0, Z - .22, .14), (4.3, .62, 1.42, Z + .02, .12), (5.0, .32, .82, Z + .10, .10), (5.3, -.02, .32, Z + .13, .08)],
                   [(-3.9, Z + .35), (-4.55, Z + 1.0), (-4.85, Z + 1.2), (-5.25, Z + 1.18), (-5.45, Z + .9), (-5.42, Z + .05), (-4.6, Z + .15)], (1.65, -3.9, 1.15, .80, Z + .38, -.35), lambda h, w, hw: rounds(h, w, hw, -.05, 4.35, FR(.40), FR(.40)), None, (2.78, Z - .05, 1.50, 3, (.52, .28)),
                   lambda g, h, s: gear(g, s * 1.45, (.62, Z - .30), (.10, -1.0), .33, .14, out=-84), bars=(-1.75, -1.3, -.8, -.2), extra=extra, tw=(-4.5, .12))


def bloch152():
    """Bloch MB.152 C1: length 9.10, span 10.54."""
    Z = 1.75
    return fighter('Bloch152', french(1.35), 9.10, 10.54, Z, [(-5.4, Z + .28, .05, .10, .12), (-4.2, Z + .22, .22, .30, .34), (-2.4, Z + .12, .42, .52, .56), (-.6, Z + .02, .54, .64, .66), (1.2, Z, .60, .62, .64), (1.9, Z, .62, .62, .62)],
                   [(-2.4, Z + .56, .16, .04, .1), (-1.5, Z + .58, .31, .30, .1), (-.4, Z + .60, .33, .36, .1), (.25, Z + .56, .26, .05, .1)], [(.45, .95, 2.30, Z - .48, .15), (2.2, .85, 1.95, Z - .32, .14), (4.2, .60, 1.42, Z - .10, .12), (4.95, .32, .85, Z - .02, .10), (5.27, .0, .34, Z + .02, .08)],
                   [(-4.3, Z + .40), (-4.85, Z + 1.15), (-5.15, Z + 1.38), (-5.6, Z + 1.32), (-5.85, Z + .95), (-5.82, Z + .1), (-5.0, Z + .2)], (1.75, -4.35, 1.25, .85, Z + .42), lambda h, w, hw: rounds(h, w, hw, -.05, 4.25, FR(.42), FR(.42)), (3.05, .72, 1.25), (3.12, Z, 1.50, 3, (.42, .24)),
                   lambda g, h, s: gear(g, s * 1.70, (.60, Z - .36), (.10, -1.05), .35, .15, out=-84), bars=(-1.5, -.9, -.4), extra=lambda g, h, hw: (stripes(h, (-5.82, -5.63, -5.44, -5.25), Z + .15, Z + 1.24), [h.tube((.55, s * 2.6, Z - .27), (1.40, s * 2.6, Z - .27), .025, 'steel', n=4) for s in (-1, 1)]), tw=(-4.9, .13))


def h75():
    """Curtiss H75, the American fighter of the French: length 8.69, span 11.38 (the P-36's)."""
    Z = 1.70
    return fighter('H75', french(1.30), 8.69, 11.38, Z, [(-5.0, Z + .30, .05, .10, .12), (-3.9, Z + .24, .22, .30, .32), (-2.2, Z + .12, .42, .56, .52), (-.6, Z + .02, .52, .64, .60), (1.0, Z, .56, .58, .60), (1.7, Z, .57, .57, .58)],
                   [(-2.6, Z + .52, .18, .04, .1), (-1.6, Z + .56, .31, .30, .1), (-.4, Z + .56, .33, .40, .1), (.25, Z + .54, .26, .05, .1)], [(.45, 1.05, 2.45, Z - .44, .15), (2.2, .95, 2.10, Z - .30, .14), (4.5, .62, 1.45, Z - .08, .12), (5.35, .30, .85, Z + .0, .10), (5.69, -.05, .32, Z + .03, .08)],
                   [(-4.0, Z + .42), (-4.4, Z + 1.05), (-4.75, Z + 1.32), (-5.2, Z + 1.30), (-5.5, Z + .95), (-5.52, Z + .25), (-5.3, Z - .02), (-4.6, Z + .2)], (1.95, -4.0, 1.30, .85, Z + .40), lambda h, w, hw: rounds(h, w, hw, .0, 4.6, FR(.45), FR(.45)), (2.82, .62, 1.15), (2.90, Z, 1.50, 3, (.30, .16)),
                   lambda g, h, s: (gear(g, s * 1.42, (.62, Z - .40), (.12, -.96), .35, .15, out=-84), loft(h, [(-.7, Z - .52, .06, .05, .06), (.2, Z - .52, .16, .1, .14), (.85, Z - .48, .14, .1, .16), (1.05, Z - .46, .06, .06, .08)], 'paint', 8, Matrix.Translation((0, s * 1.32, 0)))), bars=(-1.6, -1.0, -.4), extra=lambda g, h, hw: stripes(h, (-5.50, -5.28, -5.06, -4.84), Z + .12, Z + 1.22), tw=(-4.5, .13))


def hurricane():
    """Hawker Hurricane I: span 12.19 (the page's 40 ft), length 9.58 (remembered; the page's table is of the later IIC, 9.83). Hump behind the pilot, thick wing, radiator bath under the belly."""
    Z = 1.80
    def extra(g, h, hw):
        exhausts(h, [1.45 + .28 * k for k in range(3)], .38, Z + .14, .12); loft(h, [(-1.35, Z - .66, .16, .1, .05), (-.7, Z - .72, .32, .1, .28, 3), (.15, Z - .74, .34, .1, .32, 3), (.28, Z - .72, .30, .1, .27, 3)], 'paint', 10); h.box(.285, .29, -.26, .26, Z - .96, Z - .72, 'soot'); h.beam((-1.7, 0, Z + .75), (-1.8, 0, Z + 1.45), .05, .03, 'wood')
    return fighter('Hurricane', british(1.35, halves=HALVES), 9.58, 12.19, Z, [(-5.7, Z + .20, .05, .14, .16), (-4.4, Z + .16, .20, .36, .36), (-2.6, Z + .10, .40, .58, .52), (-1.2, Z + .04, .48, .68, .64), (.4, Z - .02, .48, .56, .66), (1.7, Z - .05, .42, .44, .56), (2.75, Z - .08, .32, .30, .36)],
                   [(-1.9, Z + .62, .15, .06, .1), (-1.2, Z + .60, .30, .34, .1), (-.2, Z + .54, .33, .48, .1), (.35, Z + .48, .28, .08, .1)], [(.35, 1.15, 2.60, Z - .60, .19), (1.75, 1.10, 2.45, Z - .60, .18), (4.6, .80, 1.75, Z - .34, .15), (5.6, .48, 1.15, Z - .24, .12), (6.09, .0, .40, Z - .20, .09)],
                   [(-4.4, Z + .42), (-4.8, Z + 1.05), (-5.15, Z + 1.34), (-5.6, Z + 1.30), (-5.95, Z + .95), (-5.98, Z + .1), (-5.75, Z - .10), (-4.9, Z + .1)], (1.68, -4.35, 1.35, .95, Z + .32), lambda h, w, hw: rounds(h, w, hw, -.15, 4.5, RB(.62), None, -3.1, Z + .18, RB(.38)), None, (2.80, Z - .08, 1.65, 3, (.50, .30)),
                   lambda g, h, s: gear(g, s * 1.55, (.75, Z - .52), (.10, -.93), .38, .17, out=-84), bars=(-1.2, -.85, -.5, -.2), extra=extra, tw=(-5.1, .15, Z - .50), stand=(.9, 12), seat=-.7)


def spitfire():
    """Supermarine Spitfire I: length 9.12, span 11.23 (remembered). The elliptic wing, one radiator under the right half and the small oil cooler under the left."""
    Z = 1.75; sp = 5.60; ell = lambda y: (1 - (y / (sp + .02)) ** 2) ** .5
    st = [(y, .30 + .72 * ell(y), max(.12, 2.52 * ell(y)), Z - .46 + max(0, y - .9) * .105, .13 - .05 * y / sp) for y in (.38, 1.6, 2.9, 3.9, 4.7, 5.2, 5.48, 5.60)]
    def extra(g, h, hw):
        exhausts(h, [1.25 + .28 * k for k in range(3)], .36, Z + .12, .12); h.beam((-1.55, 0, Z + .6), (-1.65, 0, Z + 1.3), .05, .03, 'wood')
        h.box(-.75, -.05, -2.45, -1.75, Z - .66, Z - .40, 'paint2', .03); h.box(-.05, -.045, -2.40, -1.80, Z - .63, Z - .46, 'soot'); h.lathe([(0, .10), (.45, .10)], 9, 'paint2', at(-.45, 2.0, Z - .48))
    return fighter('Spitfire', british(1.30, halves=HALVES), 9.12, 11.23, Z, [(-5.4, Z + .22, .05, .10, .12), (-4.2, Z + .18, .17, .24, .28), (-2.4, Z + .10, .34, .44, .46), (-.9, Z + .02, .42, .54, .56), (.7, Z - .02, .42, .48, .56), (1.9, Z - .05, .38, .38, .46), (2.65, Z - .07, .30, .29, .33)],
                   [(-2.2, Z + .46, .14, .05, .1), (-1.35, Z + .46, .28, .28, .1), (-.5, Z + .44, .31, .44, .1), (.15, Z + .42, .26, .05, .1)], st,
                   [(-4.35, Z + .34), (-4.85, Z + 1.0), (-5.15, Z + 1.22), (-5.55, Z + 1.18), (-5.85, Z + .8), (-5.88, Z + .15), (-5.65, Z - .05), (-4.8, Z + .1)], (1.60, -4.35, 1.10, .85, Z + .30), lambda h, w, hw: rounds(h, w, hw, -.20, 3.7, RB(.62), None, -3.1, Z + .15, RB(.32)), None, (2.70, Z - .07, 1.62, 3, (.52, .29)),
                   lambda g, h, s: gear(g, s * .62, (.45, Z - .40), (.20, -1.02), .33, .15, out=86, slide=.45), bars=(-1.3, -.55, -.1), extra=extra, tw=(-4.9, .13), stand=(.75, 13), seat=-.75)


def battle():
    """Fairey Battle I: length 12.90, span 16.46; three men under one long roof behind one Merlin."""
    Z = 2.10
    def extra(g, h, hw):
        exhausts(h, [2.3 + .3 * k for k in range(4)], .48, Z + .14, .12); loft(h, [(1.3, Z - .72, .16, .1, .05), (2.2, Z - .72, .36, .1, .24, 3), (3.3, Z - .62, .34, .1, .26, 3), (3.4, Z - .60, .30, .1, .22, 3)], 'paint', 10); h.box(3.405, 3.41, -.26, .26, Z - .80, Z - .62, 'soot'); h.tube((-3.1, 0, Z + .8), (-3.9, 0, Z + 1.0), .022, 'steel', n=5)
    return fighter('Battle', british(1.60, 3.6, NIGHT), 12.90, 16.46, Z, [(-7.6, Z + .24, .05, .12, .14), (-6.0, Z + .20, .24, .34, .38), (-3.6, Z + .12, .46, .56, .60), (-1.0, Z + .04, .56, .66, .72), (1.4, Z - .02, .54, .58, .72), (3.0, Z - .06, .46, .46, .60), (4.15, Z - .08, .34, .33, .40)],
                   [(-3.6, Z + .54, .20, .05, .1), (-3.0, Z + .56, .36, .34, .1), (-1.0, Z + .60, .40, .42, .1), (.5, Z + .58, .40, .46, .1), (1.2, Z + .52, .30, .06, .1)], [(.45, 2.05, 3.55, Z - .56, .17), (2.3, 1.95, 3.25, Z - .44, .16), (6.2, 1.25, 2.10, Z - .10, .13), (7.7, .75, 1.35, Z + .04, .11), (8.23, .20, .50, Z + .10, .08)],
                   [(-6.1, Z + .46), (-6.6, Z + 1.35), (-7.0, Z + 1.75), (-7.6, Z + 1.75), (-8.0, Z + 1.35), (-8.05, Z + .15), (-7.7, Z - .02), (-6.6, Z + .2)], (2.75, -6.0, 1.85, 1.25, Z + .36), lambda h, w, hw: rounds(h, w, hw, -.25, 6.0, RB(.85), None, -4.6, Z + .18, RB(.34)), None, (4.22, Z - .08, 1.70, 3, (.56, .33)),
                   lambda g, h, s: (gear(g, s * 1.75, (1.45, Z - .62), (.12, -1.0), .46, .22, back=92), loft(h, [(-.6, Z - .62, .08, .06, .06), (.5, Z - .62, .26, .1, .24), (1.4, Z - .56, .24, .1, .26), (1.75, Z - .52, .10, .08, .12)], 'paint', 8, Matrix.Translation((0, s * 1.75, 0)))), bars=(-3.0, -2.3, -1.6, -1.0, -.4, .1, .5), extra=extra, tw=(-6.7, .17, Z - .60), stand=(1.55, 11), seat=.2)


def triangle(h, where, c, r):
    """The Dutch mark: an orange triangle with a black edge, one point ahead."""
    put, up = where
    for k, (q, m) in enumerate(((r * 1.22, 'black'), (r, 'orange'))): patch(h, [(c[0] + q * cos(tau * i / 3), c[1] + q * sin(tau * i / 3)) for i in range(3)], put(k + 1), m, up, 4)


def fokker21():
    """Fokker D.XXI: length 8.20, span 11.00; fixed wheels in spats. Dutch: orange triangles edged in black, an orange rudder (the marks from October 1939)."""
    Z = 1.75
    def marks(h, w, hw):
        for s in (-1, 1):
            for wh, c, r in ((on_wing(w, 1), (-.05, s * 4.3), .50), (on_wing(w, -1), (-.05, s * 4.3), .50), (on_body(hw, s), (-2.7, Z + .12), .30)): triangle(h, wh, c, r)
            put, up = on_fin(0, s); patch(h, [(-5.10, Z + .12), (-4.72, Z + .12), (-4.72, Z + 1.12), (-5.02, Z + 1.0)], put(1), 'orange', up, 1)
    return fighter('FokkerD21', dutch(1.2, 2.2), 8.20, 11.00, Z, [(-4.7, Z + .26, .05, .10, .12), (-3.6, Z + .20, .21, .28, .32), (-2.0, Z + .10, .40, .46, .52), (-.4, Z + .02, .50, .54, .58), (1.0, Z, .54, .54, .56), (1.5, Z, .54, .54, .55)],
                   [(-2.6, Z + .44, .13, .05, .1), (-1.6, Z + .50, .29, .30, .1), (-.5, Z + .52, .32, .40, .1), (.15, Z + .50, .25, .05, .1)], [(.40, .95, 2.05, Z - .48, .15), (2.0, .88, 1.85, Z - .36, .14), (4.2, .58, 1.30, Z - .14, .12), (5.1, .28, .78, Z - .04, .10), (5.5, -.05, .30, Z + .0, .08)],
                   [(-3.6, Z + .38), (-4.2, Z + 1.02), (-4.55, Z + 1.2), (-4.9, Z + 1.12), (-5.12, Z + .8), (-5.12, Z + .08), (-4.3, Z + .2)], (1.70, -3.6, 1.20, .80, Z + .36, -.35), marks, (2.55, .62, 1.05), (2.63, Z, 1.50, 3, (.22, .12)),
                   lambda g, h, s: spat(h, .85, s * 1.35, (Z - .42, 1.0), .36, .17), bars=(-1.6, -1.05, -.5), tw=(-4.2, .12), stand=(.85, 13), seat=-.8)


def gladiator():
    """Gloster Gladiator I/II: length 8.36, span 9.83; the last British biplane fighter, with a closed cockpit."""
    g = Model('Gladiator', british(1.35, 2.6)); h = g.part('hull'); Z = 1.70
    secs = [(-5.0, Z + .24, .05, .10, .14), (-3.8, Z + .18, .20, .32, .34), (-2.0, Z + .08, .38, .54, .52), (-.4, Z, .48, .56, .60), (1.0, Z, .54, .54, .56), (1.5, Z, .54, .54, .55)]; loft(h, secs, 'paint', 16); hw = half_width(secs); radial(h, 2.35, 0, Z, .60, .90, 'paint')
    can = [(-1.9, Z + .54, .14, .05, .1), (-1.2, Z + .54, .28, .30, .1), (-.4, Z + .52, .31, .36, .1), (.1, Z + .50, .25, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (-1.2, -.8, -.4), .016); rails(h, can, r=.012); g.materials['canopy'] = lambda: cabin([(-.55, Z + .72)], Z + .52)
    up = Wing([(.0, 1.40, 1.75, Z + 1.18, .11), (3.9, 1.35, 1.72, Z + 1.32, .11), (4.6, 1.10, 1.25, Z + 1.35, .10), (4.91, .70, .45, Z + 1.36, .08)]); lo = Wing([(.12, .62, 1.70, Z - .52, .11), (3.9, .57, 1.68, Z - .36, .11), (4.6, .32, 1.22, Z - .33, .10), (4.90, -.08, .45, Z - .32, .08)]); up.both(h, 'paint'); lo.both(h, 'paint')
    biplane(h, up, lo, 3.05, (.30, -.55), (.75, .75, Z + .45), cross=False); rounds(h, up, hw, .45, 3.75, RB(.50), None, -2.7, Z + .16, RB(.30)); rounds(h, lo, hw, -.25, 3.75, None, RWB(.42))
    for s in (-1, 1): h.box(-.1, .75, s * 1.95 - .06, s * 1.95 + .06, Z - .66, Z - .52, 'paint2', .02); leg(h, .80, s * .92, .36, .16, (.75, .30, Z - .50))
    fin(h, [(-3.9, Z + .42), (-4.35, Z + 1.0), (-4.7, Z + 1.25), (-5.15, Z + 1.22), (-5.45, Z + .85), (-5.45, Z + .1), (-5.2, Z - .12), (-4.4, Z + .1)], .10, 'paint'); tailplane(h, 1.60, -3.85, 1.35, .95, Z + .30, struts=-.38); tailwheel(h, -4.6, Z, Z - .55, .12)
    propeller(g, (2.42, 0, Z), 1.60, blades=2, spin=(.20, .11), chord=.26, mat='wood'); stands(h, .8, 13); g.place('muzzle_mg', (1.4, .4, Z)); g.place('seat_1', (-.7, 0, Z))
    return exact(g, 8.36, 9.83).build('aircraft')


def lysander():
    """Westland Lysander I/II: length 9.30, span 15.24; high wing with a waist at the root, spats with stub wings, glass all round."""
    g = Model('Lysander', british(1.55, 3)); h = g.part('hull'); Z = 1.95
    secs = [(-5.8, Z + .34, .05, .12, .14), (-4.4, Z + .26, .24, .32, .36), (-2.2, Z + .12, .44, .50, .56), (-.4, Z + .02, .52, .58, .66), (1.2, Z, .56, .58, .62), (1.7, Z, .56, .56, .58)]; loft(h, secs, 'paint', 16); hw = half_width(secs); radial(h, 2.75, 0, Z, .68, 1.10, 'paint')
    can = [(-2.7, Z + .52, .22, .06, .1), (-1.9, Z + .54, .42, .50, .1, 2.6), (-.6, Z + .56, .46, .80, .1, 3), (.5, Z + .56, .44, .78, .1, 3), (1.15, Z + .54, .34, .08, .1)]; loft(h, can, 'canopy', 12, smooth=False); hoops(h, can, (-1.9, -1.3, -.6, .0, .5), .018); rails(h, can, 2.8); g.materials['canopy'] = lambda: cabin([(.12, Z + 1.08), (-1.45, Z + .84)], Z + .55); h.tube((-2.2, 0, Z + .9), (-3.0, 0, Z + 1.05), .022, 'steel', n=5)
    w = Wing([(.0, .75, 1.45, Z + 1.36, .11), (.6, .80, 1.50, Z + 1.36, .11), (3.0, 1.25, 2.20, Z + 1.42, .12), (6.4, .55, 1.45, Z + 1.50, .11), (7.3, .15, .85, Z + 1.52, .10), (7.62, -.15, .35, Z + 1.53, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.35, 5.6, RB(.72), RWB(.60), -3.2, Z + .18, RB(.38))
    for s in (-1, 1):
        spat(h, .95, s * 1.45, (Z - .42, 1.0), .42, .20); h.beam((.92, s * 1.25, .95), (.70, s * 3.05, Z + 1.38), .18, .05, 'paint2'); h.beam((.80, s * 1.25, .95), (-.55, s * 3.0, Z + 1.38), .12, .045, 'paint2')
        Wing([(1.62, 1.02, .55, .62, .10), (2.45, .92, .42, .62, .08)]).draw(h, 'paint', (s,)); bomb(h, (.75, s * 2.15, .48), .09, .85)
    fin(h, [(-4.4, Z + .52), (-4.9, Z + 1.25), (-5.3, Z + 1.55), (-5.8, Z + 1.50), (-6.1, Z + 1.1), (-6.1, Z + .15), (-5.0, Z + .3)], .11, 'paint'); tailplane(h, 2.0, -4.45, 1.45, 1.05, Z + .46); tailwheel(h, -5.2, Z + .05, Z - .55, .15)
    propeller(g, (2.83, 0, Z), 1.68, blades=3, spin=(.26, .15), chord=.24); stands(h, .95, 12); g.place('seat_1', (.2, 0, Z + .3)); g.place('seat_2', (-1.4, 0, Z + .3), (-1, 0, 0)); g.place('muzzle_mg', (-3.0, 0, Z + 1.05), (-1, 0, .2))
    return exact(g, 9.30, 15.24).build('aircraft')


def nacelle(g, h, s, y, x, z, r, l, back, prop, blades=3, spin=(.24, .14), gear_=None, depth=1.0):
    """A radial engine on a wing: its cowling, the body behind it that ends in a point, screw, wheel. x: front of the cowling; back: how far behind that it ends."""
    with h.at(Matrix.Translation((0, y, 0))): loft(h, [(x - back, z + .02, .05, .06, .08), (x - back * .62, z, r * .62, r * .55, r * .75 * depth), (x - l * 1.25, z, r * .90, r * .86, r * .95 * depth), (x - l * .85, z, r * .92, r * .92, r * .92)], 'paint', 14)
    radial(h, x, y, z, r, l, 'paint'); pod(h, x, y, z, r, l * 1.2, min(back, l * 3.2)); propeller(g, (x + .10, y, z), prop, blades=blades, spin=spin, name=f'screw_{1 if s > 0 else 2}', chord=.24, phase=90 if s > 0 else 35)
    if gear_: gear(g, y, *gear_[0], **gear_[1])


def glazed(h, nose, bars, n=14, ribs=8, r=.018):
    loft(h, nose, 'canopy', n, smooth=False); hoops(h, nose, bars, r)
    for k in range(ribs):
        a = tau * (k + .5) / ribs
        with h.levels(0, 1): h.sweep([(q[0], cos(a) * q[2] * 1.01, q[1] + sin(a) * (q[3] if sin(a) > 0 else q[4]) * 1.01) for q in nose], r * .7, 'paint', 4)


def potez63():
    """Potez 631/633, twin-engined fighter and light bomber: length 11.07 (remembered; the page gives 10.93 for the 63.11), span 16.00; twin fins."""
    g = Model('Potez63', french(1.65, 3.4)); h = g.part('hull'); Z = 2.05
    secs = [(-6.6, Z + .34, .05, .10, .12), (-5.2, Z + .28, .20, .26, .30), (-3.0, Z + .14, .38, .46, .50), (-.8, Z + .04, .46, .58, .62), (1.4, Z, .47, .56, .62), (2.8, Z - .06, .42, .46, .54), (3.7, Z - .12, .28, .28, .34), (4.05, Z - .14, .10, .10, .12)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    can = [(-2.6, Z + .52, .18, .05, .1), (-2.0, Z + .54, .34, .36, .1), (.0, Z + .58, .38, .42, .1), (1.6, Z + .54, .36, .40, .1), (2.35, Z + .46, .26, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (-2.0, -1.4, -.8, -.2, .4, 1.0, 1.6), .016); h.tube((-2.2, 0, Z + .78), (-3.0, 0, Z + .95), .022, 'steel', n=5)
    w = Wing([(.40, 1.45, 3.05, Z - .34, .15), (2.6, 1.35, 2.70, Z - .24, .14), (5.8, .85, 1.75, Z + .06, .12), (7.4, .45, 1.05, Z + .22, .10), (8.0, .0, .42, Z + .28, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.05, 6.5, FR(.55), FR(.55))
    for s in (-1, 1):
        nacelle(g, h, s, s * 2.35, 2.75, Z - .16, .56, .95, 4.4, 1.50, spin=(.26, .15), gear_=(((1.0, Z - .48), (.12, -1.10), .42, .22), dict(back=100, fork=.18)))
        with h.at(Matrix.Translation((0, s * 2.05, 0))): fin(h, [(-5.5, Z + .55), (-5.75, Z + 1.15), (-6.1, Z + 1.35), (-6.55, Z + 1.2), (-6.75, Z + .7), (-6.7, Z + .05), (-6.4, Z - .25), (-5.9, Z - .15)], .09, 'paint')
    tailplane(h, 2.1, -5.4, 1.35, 1.25, Z + .46, dihedral=.12); stripes(h, (-6.72, -6.56, -6.40, -6.24), Z + .02, Z + 1.02, (-2.05, 2.05), .045); tailwheel(h, -5.9, Z + .1, Z - .45, .15); stands(h, 1.1, 10)
    g.place('seat_1', (1.2, 0, Z)); g.place('muzzle_mg', (4.1, 0, Z - .2)); g.place('muzzle_mg_2', (-3.0, 0, Z + .95), (-1, 0, .2)); g.place('bomb', (0, 0, Z - .6))
    return exact(g, 11.07, 16.00).build('aircraft')


def leo451():
    """Liore et Olivier LeO 451: length 17.17, span 22.52; a thin body, twin fins hung low on a cranked tailplane."""
    g = Model('LeO451', french(2.05, 4.2)); h = g.part('hull'); Z = 2.55
    secs = [(-10.2, Z + .30, .06, .12, .14), (-8.0, Z + .28, .30, .38, .42), (-5.0, Z + .16, .50, .64, .68), (-1.5, Z + .04, .60, .78, .82), (2.0, Z, .60, .76, .80), (4.2, Z - .04, .56, .62, .72)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    glazed(h, [(4.18, Z - .04, .555, .61, .71), (5.0, Z - .08, .50, .50, .60), (5.7, Z - .12, .34, .34, .40), (6.05, Z - .14, .12, .12, .14)], (4.2, 4.7, 5.2, 5.7))
    can = [(1.2, Z + .70, .24, .05, .1), (1.8, Z + .72, .42, .36, .1), (3.0, Z + .68, .42, .38, .1), (3.8, Z + .56, .30, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (1.8, 2.4, 3.0), .018)
    turret(h, -2.6, Z + .74, .42, .36); h.box(-3.4, -2.3, -.38, .38, Z - 1.25, Z - .70, 'paint2', .10)
    w = Wing([(.55, 2.25, 4.45, Z - .28, .16), (3.0, 2.10, 3.85, Z - .12, .15), (7.5, 1.35, 2.65, Z + .36, .13), (10.4, .80, 1.55, Z + .66, .10), (11.26, .20, .60, Z + .75, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.05, 9.2, FR(.75), FR(.75)); tailplane(h, 3.6, -8.3, 2.2, 1.75, Z + .40, dihedral=.45)
    for s in (-1, 1):
        nacelle(g, h, s, s * 3.05, 3.95, Z - .10, .68, 1.35, 6.4, 1.65, spin=(.40, .22), gear_=(((1.6, Z - .60), (.10, -1.42), .55, .28), dict(back=100, fork=.24)), depth=1.15)
        with h.at(Matrix.Translation((0, s * 3.6, 0))): fin(h, [(-8.6, Z + .95), (-8.9, Z + 1.3), (-9.6, Z + 1.35), (-10.5, Z + 1.2), (-10.8, Z + .7), (-10.7, Z - .2), (-10.2, Z - .75), (-9.5, Z - .7), (-8.8, Z + .1)], .12, 'paint')
    stripes(h, (-10.72, -10.45, -10.18, -9.91), Z - .15, Z + 1.0, (-3.6, 3.6), .055); tailwheel(h, -8.9, Z + .1, Z - .75, .22); stands(h, 1.7, 8)
    g.place('seat_1', (2.4, 0, Z + .2)); g.place('muzzle_mg', (6.1, 0, Z)); g.place('muzzle_mg_2', (-3.7, 0, Z + 1.0), (-1, 0, .2)); g.place('bomb', (0, 0, Z - .8))
    return exact(g, 17.17, 22.52).build('aircraft')


def blenheim(name='Blenheim', long=True):
    """Bristol Blenheim IV: length 12.98, span 17.17; the I (length 12.12, remembered) has the short blunt nose."""
    g = Model(name, british(1.70, 3.4, SKY if long else NIGHT)); h = g.part('hull'); Z = 2.10
    secs = [(-7.4, Z + .34, .05, .12, .14), (-5.8, Z + .28, .26, .34, .36), (-3.2, Z + .14, .46, .56, .58), (-.6, Z + .02, .54, .66, .68), (1.6, Z, .54, .64, .68), (2.5, Z - .02, .52, .56, .66)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    if long:
        loft(h, [(2.48, Z - .16, .51, .30, .51), (3.6, Z - .22, .46, .28, .42), (4.3, Z - .26, .36, .24, .32)], 'paint', 14); glazed(h, [(3.9, Z - .20, .43, .30, .36), (4.6, Z - .26, .36, .28, .32), (5.05, Z - .30, .12, .12, .14)], (3.95, 4.3, 4.65), 12)
        can = [(.9, Z + .58, .28, .05, .1), (1.4, Z + .60, .42, .30, .1), (2.3, Z + .50, .44, .34, .1), (2.85, Z + .20, .40, .12, .1)]
    else:
        glazed(h, [(2.48, Z - .02, .515, .555, .655), (3.2, Z - .08, .48, .50, .56), (3.8, Z - .14, .32, .32, .38), (4.05, Z - .16, .10, .10, .12)], (2.5, 2.9, 3.3, 3.7)); can = [(.9, Z + .58, .28, .05, .1), (1.4, Z + .60, .42, .26, .1), (2.2, Z + .54, .44, .26, .1), (2.6, Z + .48, .40, .10, .1)]
    loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, [q[0] for q in can[1:-1]] + [1.8], .016); turret(h, -2.0, Z + .54, .40, .44)
    w = Wing([(.50, 1.60, 3.45, Z - .10, .16), (2.4, 1.50, 3.10, Z - .06, .15), (6.4, 1.00, 2.00, Z + .30, .12), (8.1, .55, 1.10, Z + .46, .10), (8.58, .10, .42, Z + .50, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.05, 6.6, RB(.85), RWB(.6) if long else None, -4.6, Z + .22, RB(.34))
    for s in (-1, 1): nacelle(g, h, s, s * 2.45, 3.05, Z - .08, .60, 1.0, 5.0, 1.65, spin=(.22, .13), gear_=(((1.15, Z - .52), (.10, -1.13), .45, .24), dict(back=100, fork=.20)))
    fin(h, [(-5.9, Z + .54), (-6.4, Z + 1.3), (-6.8, Z + 1.65), (-7.4, Z + 1.6), (-7.75, Z + 1.15), (-7.75, Z + .2), (-7.4, Z + .05), (-6.4, Z + .3)], .13, 'paint'); tailplane(h, 2.45, -5.8, 1.75, 1.15, Z + .42); tailwheel(h, -6.6, Z + .1, Z - .50, .16); stands(h, 1.25, 10)
    g.place('seat_1', (1.8, .1, Z + .1)); g.place('muzzle_mg', (2.0, 1.9, Z)); g.place('muzzle_mg_2', (-3.1, 0, Z + .9), (-1, 0, .2)); g.place('bomb', (0, 0, Z - .7))
    return exact(g, 12.98 if long else 12.12, 17.17).build('aircraft')


def wellington():
    """Vickers Wellington IC: length 19.69, span 26.26; a round body, turrets at both ends, one tall fin, long thin wings."""
    g = Model('Wellington', british(2.6, 4.6, NIGHT)); h = g.part('hull'); Z = 2.95
    secs = [(-10.7, Z + .30, .42, .52, .55), (-9.0, Z + .24, .58, .82, .84), (-6.0, Z + .14, .76, 1.10, 1.08), (-2.0, Z + .04, .84, 1.24, 1.22), (3.0, Z, .84, 1.22, 1.22), (5.4, Z - .04, .78, 1.02, 1.08), (6.9, Z - .10, .60, .66, .76)]; loft(h, secs, 'paint', 18); hw = half_width(secs)
    glazed(h, [(6.88, Z - .10, .58, .62, .70), (7.5, Z - .12, .56, .56, .60), (8.0, Z - .14, .40, .38, .42), (8.25, Z - .16, .14, .14, .16)], (7.0, 7.5, 7.95)); glazed(h, [(-11.55, Z + .28, .14, .16, .18), (-11.3, Z + .30, .36, .40, .42), (-10.68, Z + .30, .43, .52, .55)], (-11.3, -11.0, -10.72))
    for x, d, z in ((8.0, 1, .0), (-11.2, -1, .3)):
        for y in (-.18, .18): h.tube((x, y, Z + z), (x + d * .95, y, Z + z + .05), .024, 'steel', n=5)
    can = [(2.6, Z + 1.10, .30, .05, .1), (3.3, Z + 1.14, .50, .40, .1), (4.6, Z + 1.04, .52, .46, .1), (5.5, Z + .84, .42, .08, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (3.3, 3.9, 4.6, 5.0), .02); h.lathe([(0, .28), (.30, .20), (.38, 0)], 10, 'canopy', at(-1.2, 0, Z + 1.24, ry=-90)); h.beam((.3, 0, Z + 1.2), (.1, 0, Z + 2.0), .06, .04, 'wood')
    for s in (-1, 1): h.box(-7.0, 1.6, s * .66, s * .70, Z + .72, Z + .92, 'canopy')
    w = Wing([(.80, 2.65, 4.75, Z + .22, .17), (3.4, 2.45, 4.20, Z + .32, .16), (8.4, 1.60, 2.85, Z + .66, .13), (12.0, .85, 1.75, Z + .92, .11), (13.13, .10, .55, Z + 1.0, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.15, 10.2, RB(1.10), None, -6.4, Z + .28, RB(.62))
    for s in (-1, 1): nacelle(g, h, s, s * 3.15, 4.75, Z + .16, .76, 1.35, 7.6, 1.90, spin=(.26, .16), gear_=(((2.0, Z - .55), (.14, -1.76), .64, .32), dict(back=98, fork=.28)), depth=1.25)
    fin(h, [(-8.4, Z + 1.05), (-9.2, Z + 2.4), (-9.8, Z + 3.0), (-10.4, Z + 3.0), (-11.0, Z + 2.4), (-11.15, Z + 1.2), (-10.9, Z + .75), (-9.0, Z + .85)], .22, 'paint'); tailplane(h, 4.15, -8.3, 2.75, 1.75, Z + .48); tailwheel(h, -9.3, Z - .4, Z - 1.35, .28); stands(h, 2.1, 8)
    g.place('seat_1', (4.2, .3, Z + .3)); g.place('muzzle_mg', (9.0, 0, Z)); g.place('muzzle_mg_2', (-12.2, 0, Z + .35), (-1, 0, 0)); g.place('bomb', (0, 0, Z - 1.2))
    return exact(g, 19.69, 26.26).build('aircraft')


def whitley():
    """Armstrong Whitworth Whitley: span 25.60, length 21.49 (the V's; the III and IV of 1939 were some 0.4 m shorter, as I remember). A slab of a body, a very thick wing, two fins standing on the tailplane."""
    g = Model('Whitley', british(2.7, 4.6, NIGHT)); h = g.part('hull'); Z = 2.95; e = 4.5
    secs = [(-12.0, Z + .55, .34, .42, .44, e), (-10.0, Z + .46, .50, .66, .66, e), (-6.0, Z + .24, .70, 1.0, .98, e), (-1.0, Z + .04, .80, 1.12, 1.10, e), (4.0, Z, .80, 1.08, 1.10, e), (6.6, Z - .06, .72, .84, .94, e), (7.7, Z - .14, .56, .58, .72, 3.6)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    glazed(h, [(7.68, Z - .10, .54, .55, .64), (8.3, Z - .10, .50, .52, .52), (8.75, Z - .12, .30, .30, .32), (8.9, Z - .13, .10, .10, .12)], (7.8, 8.3, 8.7), 12); glazed(h, [(-12.75, Z + .54, .14, .16, .16), (-12.5, Z + .55, .32, .36, .36), (-11.98, Z + .55, .35, .43, .45)], (-12.5, -12.0), 12); h.tube((8.6, 0, Z - .05), (9.35, 0, Z), .026, 'steel', n=5)
    for y in (-.16, .16):
        for z in (.48, .66): h.tube((-12.5, y, Z + z), (-13.3, y, Z + z + .05), .022, 'steel', n=4)
    can = [(4.1, Z + 1.0, .30, .05, .1), (4.7, Z + 1.04, .56, .36, .1, 3), (6.0, Z + .92, .58, .42, .1, 3), (6.8, Z + .72, .46, .08, .1, 3)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (4.7, 5.3, 6.0), .02)
    w = Wing([(.80, 2.95, 4.75, Z - .16, .20), (3.2, 2.70, 4.30, Z - .12, .19), (8.5, 1.75, 3.10, Z + .20, .16), (11.9, .85, 2.10, Z + .44, .13), (12.8, .15, .75, Z + .50, .09)]); w.draw(h, 'paint'); rounds(h, w, hw, -.10, 10.2, RB(1.10), None, -7.0, Z + .30, RB(.62)); tailplane(h, 3.9, -9.7, 2.6, 1.85, Z + .98)
    for s in (-1, 1):
        nacelle(g, h, s, s * 2.85, 4.85, Z - .08, .72, 1.25, 7.2, 1.90, spin=(.26, .16), gear_=(((2.3, Z - .72), (.12, -1.58), .64, .32), dict(back=98, fork=.28)), depth=1.25)
        with h.at(Matrix.Translation((0, s * 2.55, 0))): fin(h, [(-9.9, Z + 1.0), (-10.6, Z + 2.2), (-11.0, Z + 2.5), (-11.6, Z + 2.5), (-12.1, Z + 2.1), (-12.15, Z + .9), (-10.6, Z + .92)], .14, 'paint')
    tailwheel(h, -10.2, Z, Z - 1.05, .28); stands(h, 2.4, 7); g.place('seat_1', (5.4, .3, Z + .3)); g.place('muzzle_mg', (9.4, 0, Z)); g.place('muzzle_mg_2', (-13.3, 0, Z + .6), (-1, 0, 0)); g.place('bomb', (0, 0, Z - 1.1))
    return exact(g, 21.49, 25.60).build('aircraft')


def fokkerg1():
    """Fokker G.1 (Mercury): length 10.87, span 17.16; two tail booms and a short body between them, eight machine guns in its nose."""
    g = Model('FokkerG1', dutch(1.6, 3)); h = g.part('hull'); Z = 2.0
    secs = [(-3.3, Z + .10, .06, .10, .10), (-2.6, Z + .08, .36, .40, .42), (-1.2, Z + .04, .56, .66, .66), (.8, Z, .60, .70, .72), (2.2, Z - .06, .54, .58, .64), (3.1, Z - .12, .36, .36, .42), (3.5, Z - .14, .12, .12, .14)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    can = [(-.6, Z + .62, .34, .05, .1), (.0, Z + .64, .46, .40, .1), (1.2, Z + .60, .46, .46, .1), (2.0, Z + .46, .34, .06, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (.0, .6, 1.2), .018); glazed(h, [(-3.75, Z + .10, .08, .08, .08), (-3.4, Z + .10, .28, .30, .32), (-2.62, Z + .08, .365, .41, .43)], (-3.4, -3.0, -2.65), 10)
    for k in range(8): a = pi * k / 7; h.tube((3.1, cos(a) * .20, Z - .08 + sin(a) * .16), (3.75, cos(a) * .20, Z - .08 + sin(a) * .16), .018, 'steel', n=4)
    h.tube((-3.6, 0, Z + .1), (-4.4, 0, Z + .2), .022, 'steel', n=4)
    w = Wing([(.50, 1.60, 3.05, Z - .06, .16), (2.5, 1.50, 2.80, Z - .02, .15), (6.2, 1.00, 1.90, Z + .26, .12), (8.0, .55, 1.10, Z + .40, .10), (8.58, .10, .40, Z + .45, .08)]); w.draw(h, 'paint')
    for s in (-1, 1):
        y = s * 2.45; nacelle(g, h, s, y, 2.75, Z - .02, .60, 1.0, 3.8, 1.55, spin=(.22, .13), gear_=(((1.0, Z - .50), (.12, -1.02), .44, .23), dict(back=100, fork=.19)))
        with h.at(Matrix.Translation((0, y, 0))): loft(h, [(-7.0, Z + .34, .06, .10, .12), (-4.0, Z + .18, .22, .28, .30), (-1.0, Z + .02, .42, .44, .50)], 'paint', 12); fin(h, [(-5.9, Z + .45), (-6.3, Z + 1.15), (-6.7, Z + 1.35), (-7.1, Z + 1.2), (-7.3, Z + .75), (-7.25, Z + .1), (-6.2, Z + .25)], .10, 'paint')
        for side in (1, -1): triangle(h, on_wing(w, side), (-.05, s * 6.6), .65)
        for q in (-1, 1): put, up = on_fin(y, q); patch(h, [(-7.24, Z + .15), (-6.85, Z + .15), (-6.85, Z + 1.22), (-7.12, Z + 1.12)], put(1), 'orange', up, 1)
        wheel_of(h, (-6.3, y, Z - .38), .14, .09); h.beam((-6.2, y, Z + .1), (-6.3, y, Z - .36), .05, .05, 'paint2')
    h.box(-7.0, -6.0, -2.45, 2.45, Z + .56, Z + .64, 'paint')
    stands(h, 1.1, 10); g.place('seat_1', (1.0, 0, Z)); g.place('muzzle_mg', (3.8, 0, Z)); g.place('muzzle_mg_2', (-4.4, 0, Z + .2), (-1, 0, 0)); g.place('bomb', (0, 0, Z - .7))
    return exact(g, 10.87, 17.16).build('aircraft')


# ---- For 1936: Spain and the first years of the Luftwaffe ----
def he51():
    """Heinkel He 51 B-1: length 8.40, span 11.00; the Luftwaffe's first fighter, light grey-green all over (RLM 63). Its tail bore a red band with the party's sign in truth: left plain here."""
    g = Model('He51', paints((.585, .610, .555), (.585, .610, .555), size=3)); h = g.part('hull'); Z = 1.75
    secs = [(-5.1, Z + .22, .05, .10, .14), (-3.8, Z + .16, .19, .30, .34), (-2.0, Z + .08, .36, .50, .52), (-.4, Z, .44, .54, .60), (1.0, Z, .44, .48, .60), (2.1, Z - .02, .38, .38, .52), (2.75, Z - .04, .27, .27, .34)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    headrest(h, -1.35, Z + .44, .20, .24, 1.8); windscreen(h, -.55, Z + .52, .20, .27); exhausts(h, [1.0 + .24 * k for k in range(6)], .38, Z + .12); loft(h, [(.35, Z - .56, .16, .1, .04), (.9, Z - .58, .30, .1, .26, 3), (1.75, Z - .54, .30, .1, .28, 3)], 'paint', 10); h.box(1.755, 1.76, -.24, .24, Z - .78, Z - .56, 'soot')
    up = Wing([(.0, 1.30, 1.75, Z + 1.06, .11), (4.1, 1.05, 1.60, Z + 1.14, .11), (5.0, .72, 1.15, Z + 1.17, .10), (5.5, .28, .45, Z + 1.18, .08)]); lo = Wing([(.12, .45, 1.40, Z - .50, .11), (3.0, .35, 1.30, Z - .34, .11), (3.9, .08, .90, Z - .29, .10), (4.3, -.25, .34, Z - .27, .08)]); up.both(h, 'paint'); lo.both(h, 'paint')
    biplane(h, up, lo, 2.85, (.20, -.55), (.75, .70, Z + .44)); spotted(h, up, .22, 4.1, .46, both=False)
    for s in (-1, 1): balken(h, lo, -.35, s * 3.2, .40, -1); cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-2.8, Z + .10), .27, **body_form()); spat(h, .90, s * 1.0, (Z - .46, .5), .36, .16)
    fin(h, [(-3.95, Z + .36), (-4.5, Z + 1.0), (-4.85, Z + 1.18), (-5.3, Z + 1.1), (-5.55, Z + .75), (-5.55, Z + .05), (-5.3, Z - .12), (-4.5, Z + .1)], .10, 'paint'); tailplane(h, 1.65, -3.95, 1.25, .90, Z + .32, struts=-.36); h.beam((-4.5, 0, Z), (-4.85, 0, Z - .52), .05, .06, 'steel')
    propeller(g, (2.82, 0, Z - .04), 1.55, blades=2, spin=(.42, .24), chord=.25, mat='wood', hub='paint'); stands(h, .9, 13); g.place('muzzle_mg', (1.6, .2, Z + .45)); g.place('seat_1', (-1.0, 0, Z))
    return exact(g, 8.40, 11.00).build('aircraft')


def cr32():
    """Fiat CR.32, the "Chirri" of the Spanish Nationalists: length 7.47, span 9.50; W-shaped struts between the wings. Marks of Franco's side: black discs, on the wings with a white cross, a white rudder with a black one."""
    g = Model('CR32', paints((.560, .500, .360), (.610, .625, .610), line=1.10, size=1.6, wave=[((.300, .340, .220), .30), ((.400, .270, .185), .22)])); h = g.part('hull'); Z = 1.55
    secs = [(-4.5, Z + .22, .05, .10, .12), (-3.4, Z + .16, .19, .28, .30), (-1.8, Z + .08, .36, .46, .48), (-.3, Z, .43, .52, .56), (1.0, Z - .02, .42, .44, .56), (1.9, Z - .06, .34, .32, .48), (2.4, Z - .06, .25, .24, .34)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    headrest(h, -1.15, Z + .42, .20, .28, 1.7); windscreen(h, -.38, Z + .50, .20, .27); exhausts(h, [.9 + .22 * k for k in range(6)], .36, Z + .10); loft(h, [(1.1, Z - .56, .20, .1, .05), (1.6, Z - .52, .32, .1, .30, 3), (2.25, Z - .44, .30, .1, .30, 3)], 'paint', 10); h.box(2.255, 2.26, -.25, .25, Z - .70, Z - .46, 'soot')
    up = Wing([(.0, 1.05, 1.55, Z + .98, .11), (3.7, .98, 1.50, Z + 1.0, .11), (4.4, .72, 1.05, Z + 1.0, .10), (4.75, .32, .40, Z + 1.0, .08)]); lo = Wing([(.12, .30, 1.10, Z - .48, .11), (2.6, .26, 1.08, Z - .44, .11), (3.2, .08, .78, Z - .43, .10), (3.5, -.18, .30, Z - .43, .08)]); up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 2.65, (.10, -.45), (.65, .60, Z + .44))
    for s in (-1, 1):                                           # the inner pair of the W
        a, b = (.05, s * 2.6, lo.top(.05, 2.6)), (.75, s * 1.35, up.top(.75, 1.35, -1)); h.beam(a, b, .08, .03, 'paint2'); h.beam(b, (.10, s * .45, Z - .40), .08, .03, 'paint2'); h.beam((-.45, s * 2.6, lo.top(-.45, 2.6)), (.05, s * 1.35, up.top(.05, 1.35, -1)), .07, .03, 'paint2')
        for w, side, x, y in ((up, 1, .25, 3.7), (lo, -1, -.25, 2.75)):
            put, u = on_wing(w, side); disc(h, (put, u), (x, s * y), [(.44, 'black')])
            for t in (45, 135): c_, s_ = cos(radians(t)), sin(radians(t)); patch(h, [(x + p * c_ * .40 - q * s_ * .045, s * y + p * s_ * .40 + q * c_ * .045) for p, q in ((-1, -1), (1, -1), (1, 1), (-1, 1))], put(2), 'white', u, 2)
        disc(h, on_body(hw, s), (-2.5, Z + .10), [(.25, 'black')]); spat(h, .80, s * .92, (Z - .46, .48), .34, .15)
        put, u = on_fin(0, s); patch(h, [(-4.90, Z + .05), (-4.42, Z + .05), (-4.42, Z + 1.0), (-4.80, Z + .85)], put(1), 'white', u, 1)
        for p, q in (((-4.86, Z + .10), (-4.46, Z + .85)), ((-4.46, Z + .10), (-4.80, Z + .82))): patch(h, [(p[0] - .035, p[1]), (p[0] + .035, p[1]), (q[0] + .035, q[1]), (q[0] - .035, q[1])], put(2), 'black', u, 1)
    fin(h, [(-3.5, Z + .34), (-4.0, Z + .95), (-4.3, Z + 1.1), (-4.7, Z + 1.0), (-4.92, Z + .68), (-4.92, Z + .0), (-4.0, Z + .12)], .10, 'paint'); tailplane(h, 1.45, -3.5, 1.10, .80, Z + .30, struts=-.34); h.beam((-3.9, 0, Z), (-4.25, 0, Z - .50), .05, .06, 'steel')
    propeller(g, (2.46, 0, Z - .06), 1.40, blades=2, spin=(.36, .22), chord=.24, hub='paint'); stands(h, .8, 13); g.place('muzzle_mg', (1.4, .2, Z + .45)); g.place('seat_1', (-.85, 0, Z))
    return exact(g, 7.47, 9.50).build('aircraft')


ALL = dict(i16=i16, i15bis=i15bis, i15=i15, sb=sb, r5=r5, tb3=tb3, ms406=ms406, potez63=potez63, bloch152=bloch152, h75=h75, leo451=leo451, hurricane=hurricane, spitfire=spitfire, blenheim=blenheim, blenheim1=lambda: blenheim('Blenheim1', False),
           battle=battle, wellington=wellington, whitley=whitley, lysander=lysander, gladiator=gladiator, fokkerg1=fokkerg1, fokker21=fokker21, he51=he51, cr32=cr32)
ALL['he51_wide'] = late(he51)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')

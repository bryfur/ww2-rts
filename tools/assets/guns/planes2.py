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
    lo = Wing([(.30, .42, 1.30, Z - .46, .11), (low * .72, .38, 1.25, Z - .38, .11), (low * .92, .20, .90, Z - .35, .10), (low, -.08, .34, Z - .34, .08)])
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
        propeller(g, (2.90, y, Z - .12), 1.65, spin=(.34, .16), name=f'screw_{1 if s > 0 else 2}', chord=.25, hub='paint', phase=90 if s > 0 else 30); gear(g, y, (1.15, Z - .55), (.25, -1.10), .48, .24, back=100, fork=.20)
    fin(h, [(-5.8, Z + .60), (-6.5, Z + 1.45), (-6.9, Z + 1.75), (-7.4, Z + 1.70), (-7.75, Z + 1.25), (-7.85, Z + .6), (-7.7, Z + .15), (-6.5, Z + .35)], .15, 'paint'); tailplane(h, 2.75, -5.75, 1.75, 1.05, Z + .55); tailwheel(h, -6.9, Z + .05, Z - .42, .18); stands(h, 1.4, 9)
    g.place('muzzle_mg', (5.2, 0, Z)); g.place('muzzle_mg_2', (-3.5, 0, Z + 1.05), (-1, 0, .3)); g.place('bomb', (0, 0, Z - .7)); g.place('seat_1', (1.6, 0, Z))
    return exact(g, 12.57, 20.33).build('aircraft')


def exhausts_at(h, y, xs, d, z):
    for s in (-1, 1):
        for x in xs: h.beam((x, y + s * d * .92, z), (x - .10, y + s * (d + .08), z - .02), .07, .06, 'soot')


def r5():
    """Polikarpov R-5: length 10.56, span 15.50; scout, light bomber and ground attack aircraft with an M-17 engine and a radiator that hangs behind it."""
    g = Model('R5', paints(SOVGREEN, SOVBLUE, line=1.60, size=3)); h = g.part('hull'); Z = 1.95
    secs = [(-6.4, Z + .34, .05, .12, .14, 3), (-4.6, Z + .24, .22, .30, .34, 3), (-2.4, Z + .10, .42, .46, .54, 3.4), (-.4, Z + .02, .50, .54, .64, 3.6), (1.4, Z, .48, .48, .62, 3.6), (2.7, Z, .40, .40, .52, 3.4), (3.45, Z, .28, .26, .34, 3)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for x in (-.35, -1.75): windscreen(h, x, Z + .52, .22, .26)
    h.lathe([(0, .44), (.08, .44)], 14, 'steel', at(-2.25, 0, Z + .52, ry=-90)); h.tube((-2.45, 0, Z + .66), (-3.2, 0, Z + .95), .022, 'steel', n=5); h.box(.75, 1.15, -.30, .30, Z - 1.02, Z - .50, 'paint2', .06); h.box(1.151, 1.155, -.26, .26, Z - .98, Z - .55, 'soot'); exhausts(h, [1.7 + .22 * k for k in range(6)], .36, Z + .22)
    up = Wing([(.0, 1.55, 2.10, Z + 1.35, .10), (5.6, 1.50, 2.10, Z + 1.42, .10), (7.2, 1.35, 1.75, Z + 1.45, .10), (7.75, .95, .90, Z + 1.46, .08)]); lo = Wing([(.45, .85, 1.65, Z - .56, .10), (4.4, .80, 1.65, Z - .42, .10), (5.6, .60, 1.25, Z - .38, .10), (6.0, .30, .60, Z - .37, .08)])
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
        exhausts_at(h, y, [le + .1 + .24 * k for k in range(5)], .47, z + .36); propeller(g, (le + 1.82, y, z + .02), 1.75, blades=2, spin=(.36, .20), name=f'screw_{i + 1}', chord=.30, mat='wood', phase=(80, 20, 130, 60)[i])
    for s in (-1, 1):
        for x in (1.9, .35): wheel_of(h, (x, s * 3.6, .62), .62, .34); h.beam((x, s * 3.38, .62), (1.1, s * 3.38, .82), .10, .10, 'paint2')
        h.beam((1.1, s * 3.40, .75), (1.3, s * 3.9, Z - .75), .22, .16, 'paint2'); h.beam((1.1, s * 3.36, .75), (-.9, s * 1.0, Z - 1.0), .14, .10, 'paint2'); h.beam((1.1, s * 3.36, .75), (2.2, s * 1.0, Z - 1.0), .14, .10, 'paint2')
        for x in (.6, 1.8): bomb(h, (x, s * 1.6, Z - 1.35), .19, 1.7)
    fin(h, [(-11.2, Z + .95), (-12.4, Z + 2.5), (-13.0, Z + 3.0), (-14.2, Z + 3.0), (-15.1, Z + 2.5), (-15.2, Z + .3), (-14.6, Z + .1), (-12.0, Z + .7)], .24, 'paint'); tailplane(h, 5.0, -10.8, 3.6, 2.4, Z + .95, struts=-.6); h.beam((-13.3, 0, Z + .3), (-13.8, 0, Z - .75), .14, .16, 'steel'); stands(h, 1.4, 8)
    for y in (-.25, .25): h.tube((-14.9, y * 1.6, Z + 1.0), (-15.3, y * 1.6, Z + 1.1), .02, 'steel', n=4)
    g.place('bomb', (0, 0, Z - 1.4)); g.place('muzzle_mg', (8.7, .1, Z + 1.35)); g.place('seat_1', (4.8, .4, Z + .4))
    return exact(g, 24.40, 41.80).build('aircraft')


ALL = dict(i16=i16, i15bis=i15bis, i15=i15, sb=sb, r5=r5, tb3=tb3)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')

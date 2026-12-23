"""Aircraft of September 1939. No swastika anywhere: the tails are plain.
Span and length stand with each aircraft and are forced on it at the end (air.exact). Checked against the tables of the English Wikipedia in December 2026; those pages describe a later mark of the
Ju 87 (length 11.00 of the B remembered), the Bf 109 (8.64 and 9.87 of the E remembered) and have no table for the Hs 126 (remembered).
In the air is the pose as modelled; on the ground (stow) the wheels come down and the tail sinks.
Shapes from photographs on Commons (the one in the RAF Museum, 5954 in Chicago); heights along the body and chords of the wing are read off them: guesses within some 10 cm.
Paint: black green and dark green in splinters above, light blue below, as ordered in 1938 (RLM 70, 71, 65)."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
import check

BLACKGREEN, DARKGREEN, LIGHTBLUE = (.255, .285, .255), (.315, .350, .265), (.560, .640, .670)
KHAKI, POLISHBLUE = (.400, .385, .265), (.560, .650, .680)


def ju87():
    g = Model('Ju87', paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=1.62))
    h = g.part('hull')
    Z = 2.05                                                    # the thrust line; wheels touch the ground at 0
    secs = [(-7.05, Z + .30, .05, .12, .14), (-5.6, Z + .24, .20, .26, .30), (-4.0, Z + .17, .34, .40, .46), (-2.4, Z + .10, .47, .55, .62), (-.9, Z + .04, .56, .70, .74, 2.4), (.6, Z + .0, .58, .66, .80, 2.6), (1.5, Z, .55, .52, .80, 2.8), (2.4, Z, .50, .46, .82, 2.8), (3.1, Z, .42, .38, .74, 2.6), (3.45, Z, .33, .32, .56, 2.4)]
    loft(h, secs, 'paint', 16)
    hw = half_width(secs)
    # radiator bath under the nose, exhausts, coolant header
    loft(h, [(1.7, Z - .62, .30, .2, .22), (2.2, Z - .66, .40, .25, .36, 3), (3.25, Z - .60, .42, .25, .42, 3), (3.42, Z - .58, .40, .22, .38, 3)], 'paint', 12); h.lathe([(0, .33), (.01, .30)], 10, 'soot', at(3.422, 0, Z - .66))
    for s in (-1, 1):
        for k in range(6): h.beam((1.75 + k * .23, s * .49, Z + .10), (1.66 + k * .23, s * .60, Z + .08), .08, .07, 'soot')
    # greenhouse: pilot in front, gunner behind facing the tail
    can = [(-2.55, Z + .58, .20, .10, .1), (-2.0, Z + .56, .36, .44, .1), (-1.1, Z + .58, .42, .58, .1), (.0, Z + .58, .43, .64, .1), (.55, Z + .56, .42, .60, .1), (1.15, Z + .50, .34, .06, .1)]
    loft(h, can, 'canopy', 12, smooth=False)
    for x, b, w, u in ((-2.0, .56, .36, .44), (-1.35, .57, .41, .54), (-.6, .58, .425, .61), (.0, .58, .43, .64), (.55, .56, .42, .60)): h.sweep([(x, w * 1.01 * cos(pi * k / 8), Z + b + u * 1.015 * sin(pi * k / 8)) for k in range(9)], .020, 'paint', 4)
    for y in (-.21, .21): h.sweep([(-2.0, y * .8, Z + .95), (-1.1, y, Z + 1.09), (.0, y, Z + 1.15), (.55, y, Z + 1.09), (1.12, y * .8, Z + .55)], .014, 'paint', 4)
    h.tube((-2.35, 0, Z + .92), (-3.05, 0, Z + 1.10), .022, 'steel', n=6); h.beam((-.35, 0, Z + 1.22), (-.45, 0, Z + 1.95), .05, .03, 'wood')            # rear gun, aerial mast
    # Wing: down from the body, up outside: the bent wing that everybody knew
    wing = Wing([(.40, 1.55, 3.05, Z - .46, .17), (1.95, 1.50, 3.05, Z - .92, .165), (2.10, 1.49, 3.02, Z - .92, .165), (4.6, 1.12, 2.35, Z - .60, .14), (6.4, .78, 1.72, Z - .37, .12), (6.85, .55, 1.15, Z - .31, .10), (6.90, .35, .75, Z - .30, .09)])
    wing.draw(h, 'paint')
    for s in (-1, 1):
        balken(h, wing, .12, s * 5.0, .62); balken(h, wing, .12, s * 5.0, .62, -1)
        # flaps and ailerons hang behind the wing, Junkers' double wing
        Wing([(2.15, -1.42, .46, Z - 1.02, .16), (4.5, -1.14, .38, Z - .72, .16), (6.75, -.62, .30, Z - .42, .16)]).draw(h, 'paint', (s,))
        Wing([(.62, -1.46, .48, Z - .68, .16), (1.95, -1.48, .46, Z - 1.04, .16)]).draw(h, 'paint', (s,))
        # dive brake under each wing, wheel in its trouser
        h.beam((1.02, s * 2.55, Z - 1.18), (.80, s * 4.75, Z - .92), .16, .03, 'paint2')
        for y in (2.7, 3.7, 4.6): h.beam((.98, s * y, Z - 1.16 + (y - 2.7) * .12), (.9, s * y, Z - .98 + (y - 2.7) * .12), .03, .05, 'steel')
        T = Matrix.Translation((.95, s * 1.98, 0))
        loft(h, [(.52, -.10, .16, .16, .14), (.90, .02, .22, .30, .30), (1.03, .0, .20, .38, .34)], 'paint', 10, T @ Matrix.Rotation(-pi / 2, 4, 'Y') @ Matrix.Diagonal((1, 1, -1, 1)), caps=(1, 1))
        loft(h, [(-.82, .47, .04, .04, .04), (-.45, .48, .16, .16, .18), (.10, .50, .21, .30, .26), (.42, .50, .17, .22, .20), (.56, .50, .06, .08, .08)], 'paint', 10, T)
        wheel_of(h, (1.02, s * 1.98, .40), .40, .20)
        h.lathe([(0, .045), (.10, .05), (.16, .03), (.17, 0)], 7, 'steel', at(1.30, s * 1.98, .98)); h.beam((1.42, s * 1.84, .98), (1.42, s * 2.12, .98), .05, .02, 'red')           # siren with its little screw
        with h.levels(3): h.box(.45, 1.45, s * 1.98 - .20, s * 1.98 + .20, .12, 1.12, 'paint')
        # bombs: one under the body, two small ones under each wing
        for y in (3.15, 3.65): bomb(h, (.35, s * y, Z - 1.12 + (y - 3.1) * .12), .10, 1.05)
        cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-3.7, Z + .15), .34, **body_form())
    bomb(h, (.55, 0, Z - 1.10), .18, 1.65)
    # tail
    fin(h, [(-4.95, Z + .42), (-5.38, Z + 1.34), (-5.55, Z + 1.62), (-5.80, Z + 1.72), (-6.85, Z + 1.72), (-7.12, Z + 1.60), (-7.18, Z + 1.30), (-7.18, Z - .02), (-6.7, Z + .05), (-5.4, Z + .30)], .14, 'paint')
    Wing([(.0, -5.15, 1.55, Z + .50, .10), (2.30, -5.22, 1.38, Z + .50, .09), (2.50, -5.30, 1.22, Z + .50, .08)]).draw(h, 'paint')
    for s in (-1, 1): h.beam((-5.7, s * 1.25, Z + .46), (-5.6, s * .18, Z - .02), .07, .04, 'paint2')
    h.beam((-6.2, 0, Z - .04), (-6.55, 0, Z - .42), .07, .09, 'paint2'); wheel_of(h, (-6.6, 0, Z - .48), .17, .11)
    propeller(g, (3.50, 0, Z), 1.70, spin=(.52, .33), chord=.24)
    g.place('muzzle', (1.65, 2.6, Z - .78)); g.place('muzzle_mg', (-3.05, 0, Z + 1.1), (-1, 0, .25)); g.place('bomb', (.55, 0, Z - 1.10)); g.place('seat_1', (.3, 0, Z + .1)); g.place('seat_2', (-1.6, 0, Z + .1), (-1, 0, 0))
    return exact(g, 11.00, 13.80).build('aircraft')


def bomb(p, c, r, l):
    """Pointed nose, fins with a ring."""
    M = Matrix.Translation(c)
    p.lathe([(-l * .5, r * .25), (-l * .18, r * .82), (.05 * l, r), (.28 * l, r * .95), (.44 * l, r * .5), (.5 * l, 0)], 10, 'steel', M, caps=(1, 0))
    for a in (45, 135): p.box(-l * .52, -l * .24, -r * 1.25, r * 1.25, -.006, .006, 'steel', M=M @ at(rx=a))


def spotted(h, wing, x, y, r, both=True):
    for s in (-1, 1):
        balken(h, wing, x, s * y, r)
        if both: balken(h, wing, x, s * y, r, -1)


def he111():
    """He 111 P, H: the glass nose, oval wings, two water-cooled engines. Span 22.60, length 16.40, height 3.40."""
    g = Model('He111', paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=1.95, size=4.2))
    h = g.part('hull'); Z = 2.35
    secs = [(-9.6, Z + .42, .05, .10, .12), (-8.2, Z + .36, .24, .34, .36), (-6.0, Z + .24, .52, .62, .66), (-3.5, Z + .10, .76, .86, .86), (-1.0, Z + .02, .86, .96, .94), (1.8, Z, .87, .98, .92), (3.4, Z - .02, .84, .95, .88), (3.9, Z - .03, .80, .90, .84)]
    loft(h, secs, 'paint', 18); hw = half_width(secs)
    nose = [(3.88, Z - .03, .79, .89, .83), (4.8, Z - .10, .72, .76, .76), (5.6, Z - .18, .54, .54, .58), (6.2, Z - .24, .30, .30, .34), (6.55, Z - .26, .10, .10, .12)]
    loft(h, nose, 'canopy', 16, smooth=False); hoops(h, nose, (3.9, 4.6, 5.3, 5.9, 6.3), .026)
    for k in range(10): a = tau * (k + .5) / 10; h.sweep([(q[0], cos(a) * q[2] * 1.01, q[1] + sin(a) * (q[3] if sin(a) > 0 else q[4]) * 1.01) for q in nose], .016, 'paint', 4)
    top = [(-3.1, Z + .90, .20, .10, .1), (-2.5, Z + .92, .40, .34, .1), (-1.4, Z + .92, .44, .42, .1), (-.6, Z + .92, .34, .12, .1)]; loft(h, top, 'canopy', 10, smooth=False); hoops(h, top, (-2.4, -1.7, -1.0), .016); h.tube((-2.6, 0, Z + 1.18), (-3.4, 0, Z + 1.36), .022, 'steel', n=6)
    loft(h, [(-3.6, Z - .84, .16, .2, .1), (-2.6, Z - .86, .38, .2, .42), (-.4, Z - .88, .42, .2, .44), (.6, Z - .86, .22, .2, .14)], 'paint', 10); h.tube((-3.0, 0, Z - 1.12), (-3.9, 0, Z - 1.24), .022, 'steel', n=6)
    h.tube((6.5, .05, Z - .26), (7.1, .05, Z - .30), .02, 'steel', n=5); h.beam((-.2, 0, Z + .9), (-.4, 0, Z + 1.9), .05, .03, 'wood')
    w = Wing([(.55, 2.35, 4.6, Z - .62, .17), (2.6, 2.25, 4.45, Z - .52, .16), (5.0, 1.85, 3.75, Z - .30, .15), (7.6, 1.20, 2.75, Z - .02, .13), (9.6, .45, 1.85, Z + .18, .11), (10.8, -.15, 1.05, Z + .30, .10), (11.25, -.62, .30, Z + .35, .08)])
    w.draw(h, 'paint'); spotted(h, w, -.25, 8.2, .85)
    for s in (-1, 1):
        y = s * 2.75
        n = [(-1.8, Z - .62, .08, .10, .10), (-.4, Z - .60, .40, .36, .40), (1.6, Z - .52, .50, .48, .62, 2.4), (3.2, Z - .42, .46, .42, .62, 2.6), (4.2, Z - .38, .36, .34, .42, 2.4)]
        with h.at(Matrix.Translation((0, y, 0))):
            loft(h, n, 'paint', 14); loft(h, [(2.6, Z - 1.0, .30, .2, .10), (3.1, Z - .98, .36, .2, .22, 3), (3.9, Z - .92, .34, .2, .22, 3)], 'paint', 10); h.box(3.905, 3.91, -.27, .27, Z - 1.10, Z - .92, 'soot')
            for q in range(6): h.beam((2.5 + q * .24, .44, Z - .22), (2.4 + q * .24, .55, Z - .24), .08, .07, 'soot'); h.beam((2.5 + q * .24, -.44, Z - .22), (2.4 + q * .24, -.55, Z - .24), .08, .07, 'soot')
        pod(h, 4.18, y, Z - .42, .58, 2.0, 4.2); propeller(g, (4.24, y, Z - .38), 1.70, spin=(.62, .34), name=f'screw_{1 if s > 0 else 2}', chord=.27, phase=90 if s > 0 else 50)
        gear(g, y, (2.0, Z - .82), (.10, -1.01), .52, .30, back=96, fork=.24)
        cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-5.2, Z + .22), .48, **body_form())
    fin(h, [(-6.9, Z + .55), (-7.7, Z + 1.45), (-8.2, Z + 1.95), (-8.7, Z + 2.12), (-9.2, Z + 2.0), (-9.6, Z + 1.5), (-9.75, Z + .9), (-9.7, Z + .35), (-9.4, Z + .1), (-7.6, Z + .45)], .18, 'paint')
    tailplane(h, 3.85, -6.9, 2.3, 1.5, Z + .52); h.beam((-7.9, 0, Z), (-8.1, 0, Z - .42), .07, .07, 'paint2'); wheel_of(h, (-8.15, 0, Z - .48), .22, .13)
    stands(h, 2.0, 9)
    g.place('muzzle_mg', (7.1, .05, Z - .3)); g.place('muzzle_mg_2', (-3.4, 0, Z + 1.36), (-1, 0, .3)); g.place('bomb', (0, 0, Z - .95)); g.place('seat_1', (4.0, .3, Z))
    return exact(g, 16.40, 22.60).build('aircraft')


def do17():
    """Do 17 Z, the flying pencil with the big head: span 18.00, length 15.80, height 4.56, twin fins."""
    g = Model('Do17', paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=1.75, size=3.8))
    h = g.part('hull'); Z = 2.35
    secs = [(-9.0, Z + .30, .06, .10, .12), (-7.4, Z + .24, .26, .28, .30), (-5.0, Z + .12, .46, .46, .52), (-2.4, Z + .02, .62, .62, .74), (0, Z - .02, .70, .70, .92, 2.4), (2.4, Z - .02, .72, .72, 1.05, 2.6), (3.9, Z - .05, .70, .72, 1.05, 2.4), (4.7, Z - .10, .66, .68, .92)]
    loft(h, secs, 'paint', 18); hw = half_width(secs)
    nose = [(4.68, Z - .10, .65, .67, .91), (5.3, Z - .22, .60, .60, .74), (5.9, Z - .34, .46, .46, .52), (6.35, Z - .42, .26, .26, .28), (6.55, Z - .44, .08, .08, .08)]
    loft(h, nose, 'canopy', 12, smooth=False); hoops(h, nose, (4.7, 5.3, 5.9, 6.3), .024)
    for k in range(8): a = tau * (k + .5) / 8; h.sweep([(q[0], cos(a) * q[2] * 1.01, q[1] + sin(a) * (q[3] if sin(a) > 0 else q[4]) * 1.01) for q in nose], .018, 'paint', 4)
    can = [(1.2, Z + .62, .28, .10, .1), (1.7, Z + .62, .50, .50, .1, 2.6), (3.2, Z + .60, .56, .62, .1, 2.6), (4.0, Z + .56, .54, .60, .1, 2.6), (4.85, Z + .48, .42, .08, .1)]
    loft(h, can, 'canopy', 12, smooth=False); hoops(h, can, (1.75, 2.4, 3.0, 3.6, 4.1), .022)
    h.tube((1.4, 0, Z + 1.0), (.6, 0, Z + 1.16), .02, 'steel', n=5); h.tube((4.6, .3, Z + .85), (5.3, .3, Z + .90), .02, 'steel', n=5); h.beam((2.6, 0, Z + 1.2), (2.5, 0, Z + 2.0), .05, .03, 'wood')
    w = Wing([(.45, 2.15, 3.95, Z + .52, .16), (2.7, 2.10, 3.90, Z + .50, .155), (5.4, 1.75, 3.10, Z + .60, .14), (7.6, 1.25, 2.20, Z + .72, .12), (8.6, .80, 1.45, Z + .78, .11), (8.98, .25, .55, Z + .80, .09)])
    w.draw(h, 'paint'); spotted(h, w, .1, 6.6, .80)
    for s in (-1, 1):
        y = s * 2.70
        with h.at(Matrix.Translation((0, y, 0))): loft(h, [(-2.6, Z + .10, .06, .08, .10), (-1.0, Z + .10, .40, .42, .46), (.8, Z + .12, .60, .60, .62), (2.2, Z + .12, .62, .62, .62)], 'paint', 14)
        radial(h, 3.35, y, Z + .12, .66, 1.15, 'paint'); h.beam((2.0, y + s * .60, Z - .12), (1.2, y + s * .68, Z - .16), .10, .10, 'soot')
        pod(h, 3.35, y, Z + .12, .66, 1.4, 3.8); propeller(g, (3.42, y, Z + .12), 1.65, spin=(.30, .20), name=f'screw_{1 if s > 0 else 2}', chord=.25, phase=90 if s > 0 else 40)
        gear(g, y, (1.4, Z - .30), (.05, -1.50), .54, .34, back=100, fork=.26)
        with h.at(Matrix.Translation((0, s * 3.05, 0))): fin(h, [(-7.6, Z + .10), (-7.75, Z + 1.0), (-8.05, Z + 1.45), (-8.6, Z + 1.5), (-8.95, Z + 1.2), (-9.05, Z + .2), (-8.9, Z - .35), (-8.4, Z - .5), (-7.8, Z - .35)], .12, 'paint')
        cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-4.7, Z + .10), .36, **body_form())
    Wing([(.0, -7.25, 1.75, Z + .42, .10), (3.05, -7.35, 1.60, Z + .42, .09)]).draw(h, 'paint'); h.beam((-7.4, 0, Z), (-7.6, 0, Z - .42), .07, .07, 'paint2'); wheel_of(h, (-7.65, 0, Z - .5), .20, .12)
    stands(h, 1.45, 9)
    g.place('muzzle_mg', (5.3, .3, Z + .9)); g.place('bomb', (0, 0, Z - .95)); g.place('seat_1', (3.4, .25, Z + .3))
    return exact(g, 15.80, 18.00).build('aircraft')


def bf109():
    """Bf 109 E: span 9.87, length 8.64, height 2.50."""
    g = Model('Bf109', paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=1.40, size=2.6))
    h = g.part('hull'); Z = 1.75
    secs = [(-5.35, Z + .18, .04, .10, .10), (-4.4, Z + .14, .14, .20, .22), (-3.0, Z + .08, .28, .32, .36), (-1.6, Z + .03, .38, .42, .46), (-.4, Z, .42, .50, .52, 2.3), (1.0, Z - .02, .42, .46, .54, 2.6), (2.0, Z - .04, .38, .38, .50, 2.6), (2.72, Z - .06, .31, .30, .36, 2.3)]
    loft(h, secs, 'paint', 16); hw = half_width(secs)
    loft(h, [(1.0, Z - .52, .16, .1, .06), (1.5, Z - .52, .24, .1, .17, 3), (2.35, Z - .46, .22, .1, .16, 3)], 'paint', 10); h.box(2.355, 2.36, -.17, .17, Z - .60, Z - .47, 'soot')
    for s in (-1, 1):
        for k in range(6): h.beam((1.15 + k * .20, s * .37, Z + .06), (1.06 + k * .20, s * .46, Z + .04), .06, .06, 'soot')
    can = [(-1.55, Z + .42, .22, .05, .1), (-1.0, Z + .42, .29, .32, .1, 3), (-.5, Z + .44, .31, .43, .1, 3), (.35, Z + .44, .31, .43, .1, 3), (.95, Z + .40, .26, .05, .1)]
    loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (-1.02, -.5, .0, .37), .016); h.beam((-1.15, 0, Z + .6), (-1.3, 0, Z + 1.15), .04, .02, 'wood')
    w = Wing([(.30, 1.10, 2.20, Z - .42, .15), (2.0, .98, 1.90, Z - .24, .14), (4.0, .82, 1.42, Z - .02, .12), (4.6, .72, 1.16, Z + .04, .11), (4.92, .45, .55, Z + .08, .09)])
    w.draw(h, 'paint'); spotted(h, w, .05, 3.55, .46)
    for s in (-1, 1):
        h.box(-.55, .15, s * 1.35, s * 1.95, Z - .47, Z - .30, 'paint2', .02); h.tube((1.0, s * 2.05, Z - .24), (1.35, s * 2.05, Z - .24), .025, 'steel', n=5)
        gear(g, s * .62, (.85, Z - .34), (.20, -1.06), .33, .15, out=86, slide=.95)
        cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-2.65, Z + .05), .27, **body_form())
    fin(h, [(-4.05, Z + .30), (-4.55, Z + .92), (-4.85, Z + 1.05), (-5.3, Z + 1.0), (-5.55, Z + .72), (-5.62, Z + .2), (-5.45, Z - .02), (-4.6, Z + .15)], .10, 'paint')
    tailplane(h, 1.50, -4.10, 1.05, .72, Z + .56, struts=-.42); h.beam((-4.4, 0, Z - .02), (-4.55, 0, Z - .36), .05, .05, 'paint2'); wheel_of(h, (-4.58, 0, Z - .40), .13, .08)
    propeller(g, (2.75, 0, Z - .06), 1.55, spin=(.56, .31), chord=.23); stands(h, 1.1, 13)
    g.place('muzzle_mg', (2.4, .1, Z + .35)); g.place('muzzle', (1.35, 2.05, Z - .24)); g.place('seat_1', (-.2, 0, Z))
    return exact(g, 8.64, 9.87).build('aircraft')


def bf110():
    """Bf 110 C: span 16.25, length 12.07, height 4.13, twin fins."""
    g = Model('Bf110', paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=1.75, size=3.2))
    h = g.part('hull'); Z = 2.15
    secs = [(-7.0, Z + .20, .05, .10, .10), (-5.6, Z + .16, .20, .24, .26), (-3.6, Z + .08, .36, .40, .44), (-1.4, Z + .02, .46, .52, .56), (1.0, Z - .02, .48, .52, .60), (3.0, Z - .06, .46, .44, .58), (4.3, Z - .12, .36, .34, .44), (4.9, Z - .16, .18, .18, .22), (5.05, Z - .17, .05, .05, .05)]
    loft(h, secs, 'paint', 16); hw = half_width(secs)
    can = [(-2.7, Z + .46, .22, .08, .1), (-2.1, Z + .48, .36, .44, .1, 2.5), (-.4, Z + .50, .40, .56, .1, 2.5), (1.6, Z + .50, .40, .56, .1, 2.5), (2.5, Z + .40, .30, .06, .1)]
    loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (-2.1, -1.4, -.7, .0, .7, 1.2, 1.65), .018); h.tube((-2.3, 0, Z + .75), (-3.0, 0, Z + .92), .02, 'steel', n=5); h.beam((-.6, 0, Z + 1.0), (-.7, 0, Z + 1.7), .05, .025, 'wood')
    for k in range(4): h.tube((4.5, -.21 + .14 * k, Z + .02), (5.2, -.21 + .14 * k, Z - .0), .02, 'steel', n=5)
    w = Wing([(.35, 1.75, 3.15, Z - .36, .16), (2.2, 1.65, 2.95, Z - .26, .155), (5.0, 1.30, 2.20, Z - .02, .13), (7.6, .95, 1.45, Z + .20, .11), (8.1, .60, .75, Z + .24, .09)])
    w.draw(h, 'paint'); spotted(h, w, .2, 6.2, .62)
    for s in (-1, 1):
        y = s * 2.2
        with h.at(Matrix.Translation((0, y, 0))):
            loft(h, [(-2.0, Z - .30, .06, .08, .08), (-.6, Z - .28, .34, .34, .34), (1.4, Z - .22, .44, .40, .48, 2.4), (2.8, Z - .18, .40, .36, .44, 2.5), (3.55, Z - .16, .32, .30, .34, 2.3)], 'paint', 14); h.box(1.6, 2.5, -.20, .20, Z - .86, Z - .60, 'paint2', .04)
            for q in range(6):
                for t in (-1, 1): h.beam((1.95 + q * .22, t * .39, Z - .06), (1.86 + q * .22, t * .48, Z - .08), .07, .06, 'soot')
        pod(h, 3.52, y, Z - .20, .50, 2.0, 4.0); propeller(g, (3.58, y, Z - .16), 1.55, spin=(.54, .31), name=f'screw_{1 if s > 0 else 2}', chord=.24, phase=90 if s > 0 else 40)
        gear(g, y, (1.1, Z - .50), (.10, -1.18), .44, .26, back=100, fork=.20)
        with h.at(Matrix.Translation((0, s * 2.15, 0))): fin(h, [(-6.1, Z + .15), (-6.3, Z + .95), (-6.6, Z + 1.18), (-7.05, Z + 1.05), (-7.25, Z + .5), (-7.2, Z - .1), (-6.8, Z - .32), (-6.3, Z - .2)], .10, 'paint')
        cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-4.1, Z + .10), .32, **body_form())
    Wing([(.0, -5.75, 1.25, Z + .36, .10), (2.15, -5.85, 1.10, Z + .36, .09)]).draw(h, 'paint'); h.beam((-5.9, 0, Z - .02), (-6.05, 0, Z - .42), .05, .05, 'paint2'); wheel_of(h, (-6.08, 0, Z - .48), .17, .10); stands(h, 1.2, 10)
    g.place('muzzle', (5.2, 0, Z)); g.place('muzzle_mg', (-3.0, 0, Z + .92), (-1, 0, .25)); g.place('seat_1', (1.1, 0, Z + .1))
    return exact(g, 12.07, 16.25).build('aircraft')


def spat(h, x, y, top, r=.36, w=.16, mat='paint'):
    """A fixed leg in a trouser with a wheel in its spat."""
    with h.levels(3): h.box(x - r, x + r, y - w, y + w, .05, r * 1.9, mat)
    T = Matrix.Translation((x, y, 0))
    h.beam((x - .02, y, r + .1), (x - .10, y * top[1], top[0]), .10, .26, mat, .10, .34)
    loft(h, [(-.62, r + .06, .03, .03, .03), (-.30, r + .06, w * .75, r * .42, r * .42), (.10, r + .10, w, r * .82, r * .55), (.36, r + .08, w * .7, r * .5, r * .4), (.46, r + .06, w * .2, .08, .08)], mat, 10, T); wheel_of(h, (x + .04, y, r), r, w * 1.1)


def hs123():
    """Hs 123 A, the biplane for close support: span 10.50 above, 8.00 below, length 8.33, height 3.20."""
    g = Model('Hs123', paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=1.25, size=2.6))
    h = g.part('hull'); Z = 1.62
    secs = [(-5.2, Z + .28, .05, .10, .12), (-4.0, Z + .22, .20, .26, .30), (-2.4, Z + .12, .36, .40, .46), (-.8, Z + .04, .46, .54, .56), (.8, Z, .52, .54, .58), (1.9, Z, .55, .55, .55)]
    loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 3.0, 0, Z, .62, 1.05, 'paint')
    for k in range(9):
        a = tau * k / 9 + .35; h.lathe([(0, .02), (.12, .10), (.62, .10), (.80, .02)], 6, 'paint', at(2.05, cos(a) * .60, Z + sin(a) * .60))        # bulges over the valves
    h.lathe([(0, .30), (.01, .26)], 12, 'soot', at(-.78, 0, Z + .52, ry=-78)); h.sheet([(-.42, -.24, Z + .52), (-.42, .24, Z + .52), (-.62, .18, Z + .86), (-.62, -.18, Z + .86)], [(0, 1, 2, 3)], .01, 'screen'); loft(h, [(-2.3, Z + .48, .05, .04, .1), (-1.4, Z + .50, .20, .30, .1), (-1.08, Z + .50, .20, .32, .1)], 'paint', 8)
    up = Wing([(.0, 1.75, 1.85, Z + 1.30, .12), (3.6, 1.55, 1.75, Z + 1.36, .115), (4.9, 1.38, 1.45, Z + 1.40, .10), (5.24, 1.05, .75, Z + 1.41, .09)]); up.both(h, 'paint')
    lo = Wing([(.12, .75, 1.35, Z - .42, .12), (3.3, .62, 1.15, Z - .20, .11), (3.85, .45, .85, Z - .16, .10), (4.0, .28, .5, Z - .15, .09)]); lo.both(h, 'paint')
    for s in (-1, 1):
        balken(h, up, .72, s * 3.7, .52); balken(h, lo, .08, s * 2.75, .40, -1)
        with h.levels(3): h.beam((.30, s * 2.55, Z - .20), (.95, s * 2.95, Z + 1.27), .50, .15, 'paint')
        h.beam((.30, s * 2.55, Z - .20), (.95, s * 2.95, Z + 1.27), .26, .05, 'paint'); h.beam((1.2, s * .30, Z + .48), (1.1, s * .62, Z + 1.22), .16, .04, 'paint'); h.beam((.4, s * .30, Z + .5), (.5, s * .62, Z + 1.24), .12, .04, 'paint')
        spat(h, .95, s * 1.05, (Z - .36, .75)); cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-3.0, Z + .16), .29, **body_form())
        for y in (2.0, 2.4): bomb(h, (.15, s * y, Z - .62 + y * .05), .10, 1.0)
    fin(h, [(-3.9, Z + .42), (-4.55, Z + 1.15), (-4.95, Z + 1.30), (-5.35, Z + 1.18), (-5.55, Z + .8), (-5.5, Z + .1), (-4.4, Z + .3)], .10, 'paint'); tailplane(h, 1.65, -3.95, 1.25, .8, Z + .42, struts=-.35)
    with h.levels(3): h.box(-5.1, -3.95, -1.6, 1.6, Z + .39, Z + .45, 'paint')
    wheel_of(h, (-4.6, 0, Z - .42), .15, .09); h.beam((-4.4, 0, Z), (-4.6, 0, Z - .40), .05, .05, 'paint2'); propeller(g, (3.06, 0, Z), 1.45, blades=2, spin=(.24, .14), chord=.24); stands(h, 1.0, 11)
    g.place('muzzle_mg', (2.6, .2, Z + .58)); g.place('bomb', (.15, 2.0, Z - .55)); g.place('seat_1', (-.8, 0, Z + .1))
    return exact(g, 8.33, 10.50).build('aircraft')


def parasol(name, coat, Z, span, chord, length, wingz, secs, cowl, glass, marks, prop, struts, wheels_, tail, spats=False, sweep=0., mast=True, bare=False, more=None):
    """High-wing scouts: the wing on struts above the body, fixed wheels, two men looking down."""
    g = Model(name, coat); h = g.part('hull')
    loft(h, secs, 'paint', 14); hw = half_width(secs)
    if cowl: radial(h, *cowl[:1], 0, Z + cowl[1], cowl[2], cowl[3], 'paint' if not bare else 'paint2')
    if glass: loft(h, glass, 'canopy', 10, smooth=False); hoops(h, glass, [q[0] for q in glass[1:-1]] + [(a[0] + b[0]) / 2 for a, b in zip(glass[1:-1], glass[2:-1])], .016)
    y = span / 2
    w = Wing([(.0, chord[0], chord[1], wingz, .12), (y * .55, chord[0] - sweep * .5, chord[2], wingz + .06, .12), (y * .88, chord[0] - sweep, chord[3], wingz + .12, .11), (y, chord[0] - sweep - .25, chord[3] * .55, wingz + .13, .09)]); w.draw(h, 'paint'); marks(h, w, hw)
    for s in (-1, 1):
        a, b, u = struts
        for q in (0, 1): h.beam((a - q * .95, s * .38, Z - .30), (chord[0] - .35 - q * .85, s * u, wingz - .05), .13, .045, 'paint2'); h.beam((a - q * .8, s * .34, Z + .42), (chord[0] - .4 - q * .8, s * .55, wingz - .06), .07, .035, 'paint2')
        x, yy, r = wheels_
        if spats: spat(h, x, s * yy, (Z - .30, .42), r, .16)
        else: h.beam((x, s * (yy - .08), r), (x + .1, s * .36, Z - .32), .08, .05, 'paint2'); h.beam((x, s * (yy - .08), r), (x - .9, s * .34, Z - .30), .07, .045, 'paint2'); wheel_of(h, (x, s * yy, r), r, .16)
    x, tz, fx, fz, half, c = tail
    fin(h, [(x + .9, tz), (x + .15, tz + fz * .75), (x - .15, tz + fz), (x - .55, tz + fz * .95), (x - .85, tz + fz * .55), (x - .85, tz - .15), (x + .3, tz - .05)], .09, 'paint'); tailplane(h, half, x + .95, c, c * .66, tz + .05, struts=-.35)
    h.beam((x + .2, 0, tz - .3), (x + .0, 0, tz - .72), .05, .05, 'paint2'); wheel_of(h, (x - .02, 0, tz - .76), .14, .09)
    propeller(g, prop[0], prop[1], blades=prop[2], spin=prop[3], chord=.23, mat=prop[4] if len(prop) > 4 else 'blade')
    if more: more(h)
    if mast: h.tube((glass[0][0] + .1 if glass else -1.2, 0, Z + .75), ((glass[0][0] if glass else -1.2) - .7, 0, Z + .95), .02, 'steel', n=5)
    stands(h, wheels_[0], 11); g.place('seat_1', (.2, 0, Z + .1)); g.place('seat_2', (-1.0, 0, Z + .1)); g.place('muzzle_mg', (-1.9, 0, Z + .95), (-1, 0, .2))
    return exact(g, length, span).build('aircraft')


def german_marks(x, y, r, bx, bz, br):
    def put(h, w, hw):
        spotted(h, w, x, y, r)
        for s in (-1, 1): cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (bx, bz), br, **body_form())
    return put


def hs126():
    """Hs 126 B: span 14.50, length 10.85, height 3.75."""
    Z = 1.95
    CAN = [(-1.9, Z + .50, .30, .05, .1), (-1.2, Z + .52, .40, .42, .1), (.6, Z + .52, .42, .60, .1), (1.2, Z + .48, .34, .05, .1)]
    coat = paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=1.6, size=3.0); coat['canopy'] = lambda: cabin([(.35, Z + .84), (-1.05, Z + .74)], Z + .50)
    return parasol('Hs126', coat, Z, 14.5, (1.55, 2.35, 2.25, 1.70), 10.85, Z + 1.22, [(-6.6, Z + .35, .05, .10, .12), (-5.0, Z + .28, .22, .28, .30), (-3.0, Z + .16, .38, .44, .50), (-1.0, Z + .05, .48, .56, .62), (1.2, Z, .52, .56, .62), (2.4, Z, .55, .55, .56)],
                   (3.45, 0, .64, 1.05), CAN, german_marks(.45, 5.6, .72, -4.1, Z + .22, .36), ((3.52, 0, Z), 1.70, 3, (.26, .16)), (.9, 0, 3.2), (1.05, 1.15, .40), (-5.75, Z + .40, 0, 1.45, 2.0, 1.35), spats=False, more=lambda h: (rails(h, CAN), hoops(h, CAN, (-.75, .15), .014)))


def fi156():
    """Fi 156 Storch: span 14.25, length 9.90, height 3.05, legs like its namesake's."""
    Z = 1.90
    CAN = [(-1.4, Z + .28, .34, .30, .1, 4), (-.9, Z + .30, .52, .58, .3, 4), (.7, Z + .30, .54, .60, .3, 4), (1.35, Z + .28, .36, .05, .1, 4)]
    coat = paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=1.6, size=2.8); coat['canopy'] = lambda: cabin([(.42, Z + .68), (-.72, Z + .66)], Z + .05)
    return parasol('Fi156', coat, Z, 14.25, (1.15, 1.95, 1.95, 1.90), 9.9, Z + .92, [(-6.0, Z + .34, .04, .08, .10), (-4.4, Z + .22, .16, .20, .24), (-2.2, Z + .02, .32, .36, .42), (-.6, Z - .08, .42, .46, .50, 3), (1.0, Z - .10, .42, .42, .46, 3), (2.2, Z - .10, .30, .28, .34, 2.6), (3.0, Z - .14, .16, .16, .20)],
                   None, CAN, german_marks(.15, 5.4, .62, -3.2, Z + .12, .27), ((3.05, 0, Z - .13), 1.30, 2, (.20, .12), 'wood'), (.7, 0, 3.0), (1.10, 1.45, .33), (-5.1, Z + .38, 0, 1.15, 1.9, 1.10), more=lambda h: (rails(h, CAN, 4.0), hoops(h, CAN, (-.55, .28), .014)))


def ju52(name='Ju52', bomber=False):
    """Ju 52/3m: span 29.25, length 18.90, height 4.50, three engines, skin of corrugated sheet. bomber: the g3e of 1936, with an open gunner on the back and another in a "dustbin" let down under the body,
    in the colours of that time: patches of dark brown, green and light grey (RLM 61, 62, 63)."""
    g = Model(name, paints((.375, .420, .315), LIGHTBLUE, line=2.1, size=3.8, wave=[((.330, .265, .235), .36), ((.560, .585, .535), .34)]) if bomber else paints(BLACKGREEN, LIGHTBLUE, DARKGREEN, line=2.1, size=4.6))
    h = g.part('hull'); Z = 2.75
    secs = [(-10.6, Z + .50, .06, .14, .14), (-9.0, Z + .40, .30, .42, .46, 3), (-6.0, Z + .18, .62, .80, .84, 4), (-2.0, Z, .82, 1.0, 1.0, 5), (3.0, Z, .84, 1.0, 1.0, 5), (4.6, Z - .04, .80, .86, .96, 4), (5.6, Z - .10, .66, .62, .80, 3), (6.6, Z - .14, .56, .56, .60)]
    loft(h, secs, 'paint', 16); hw = half_width(secs)
    for s in (-1, 1):
        for k in range(8): h.box(-4.0 + k * .95, -3.5 + k * .95, s * .835, s * .85, Z + .18, Z + .56, 'canopy')
        cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-6.2, Z + .2), .52, **body_form())
    can = [(3.1, Z + .92, .40, .05, .1), (3.5, Z + .90, .62, .40, .1, 3), (4.3, Z + .84, .60, .40, .1, 3), (4.95, Z + .74, .44, .05, .1, 3)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (3.5, 3.9, 4.3), .024)
    radial(h, 7.75, 0, Z - .14, .62, .95, 'paint2'); pod(h, 7.75, 0, Z - .14, .62, 1.2, 2.4); propeller(g, (7.83, 0, Z - .14), 1.45, blades=2, spin=(.18, .12), name='screw_1', chord=.27, mat='bare')
    w = Wing([(.60, 2.6, 5.0, Z - .82, .17), (3.4, 2.35, 4.6, Z - .66, .165), (8.5, 1.35, 3.1, Z - .22, .14), (13.6, .30, 1.75, Z + .22, .12), (14.6, .05, 1.35, Z + .30, .10)]); w.draw(h, 'paint'); spotted(h, w, -.5, 10.4, .92)
    for s in (-1, 1):
        Wing([(1.0, -2.55, .75, Z - .98, .15), (8.0, -1.70, .60, Z - .42, .15), (14.9, -1.45, .42, Z + .20, .15)]).draw(h, 'paint', (s,))
        y = s * 3.55
        with h.at(Matrix.Translation((0, y, 0)) @ Matrix.Rotation(radians(s * 5), 4, 'Z')):
            loft(h, [(1.2, Z - .52, .30, .20, .3), (2.4, Z - .52, .52, .44, .48), (3.0, Z - .52, .58, .56, .56)], 'paint', 12); radial(h, 4.1, 0, Z - .52, .66, 1.1, 'paint')
        pod(h, 4.10, y + s * .36, Z - .52, .66, 1.3, 2.8); propeller(g, (4.20, y + s * .36, Z - .52), 1.45, blades=2, spin=(.18, .12), name=f'screw_{2 if s > 0 else 3}', chord=.27, mat='bare', phase=60)
        h.beam((2.1, s * 2.0, .50), (1.95, s * 2.1, Z - .95), .11, .20, 'paint'); h.beam((2.1, s * 1.95, .50), (1.2, s * .80, Z - .92), .08, .10, 'paint2'); wheel_of(h, (2.1, s * 2.2, .52), .52, .34)
    fin(h, [(-8.4, Z + .85), (-8.9, Z + 2.2), (-9.2, Z + 2.45), (-10.4, Z + 2.45), (-10.75, Z + 2.2), (-10.9, Z + .55), (-10.7, Z + .30), (-9.0, Z + .6)], .18, 'paint'); tailplane(h, 4.6, -8.2, 2.35, 1.75, Z + .60, struts=-.45)
    h.beam((-9.4, 0, Z), (-9.6, 0, Z - .50), .08, .08, 'paint2'); wheel_of(h, (-9.65, 0, Z - .60), .25, .15); h.tube((-2.6, 0, Z + 1.0), (-3.3, 0, Z + 1.35), .024, 'steel', n=5); h.lathe([(0, .42), (.10, .42)], 12, 'paint', at(-2.5, 0, Z + .98, ry=-90)); h.beam((2.4, 0, Z + .98), (2.3, 0, Z + 1.7), .05, .03, 'wood'); stands(h, 2.1, 10)
    g.place('seat_1', (4.0, .35, Z + .3)); g.place('bomb', (-1, 0, Z - 1)); g.place('exit', (-4.6, .9, Z - .5), (0, 1, 0))
    if bomber:
        h.lathe([(0, .48), (1.15, .46), (1.25, .30), (1.26, 0)], 12, 'paint2', at(-1.6, 0, Z - .9, ry=90)); h.tube((-1.9, 0, Z - 1.75), (-2.9, 0, Z - 1.95), .024, 'steel', n=5)
        h.lathe([(0, .56), (.16, .54)], 14, 'steel', at(-3.2, 0, Z + .95, ry=-90)); h.sheet([(-2.6, -.35, Z + 1.0), (-2.6, .35, Z + 1.0), (-2.75, .30, Z + 1.35), (-2.75, -.30, Z + 1.35)], [(0, 1, 2, 3)], .01, 'canopy')
    return exact(g, 18.90, 29.25).build('aircraft')


def pzl11(name='P11', L=7.55, S=10.72):
    """PZL P.11c: span 10.72, length 7.55, height 2.85; the gull wing leaves the pilot a free view. Khaki above, light blue below; chequers set unevenly on the wings."""
    g = Model(name, paints(KHAKI, POLISHBLUE, line=1.30))
    h = g.part('hull'); Z = 1.62
    secs = [(-4.75, Z + .30, .05, .10, .12), (-3.6, Z + .24, .18, .24, .28), (-2.0, Z + .12, .34, .38, .44), (-.6, Z + .04, .44, .50, .52), (.8, Z, .47, .50, .54), (1.6, Z, .50, .50, .50)]
    loft(h, secs, 'paint', 14); hw = half_width(secs)
    if name == 'P7':                                            # a drum round the Jupiter that stands off the body, slits for the air behind it
        radial(h, 2.42, 0, Z, .66, .98, 'paint')
        for k in range(18): a = tau * k / 18; h.box(1.30, 1.42, -.035, .035, .505, .515, 'soot', 0, Matrix.Translation((0, 0, Z)) @ Matrix.Rotation(a, 4, 'X'))
    else: radial(h, 2.42, 0, Z, .60, .75, 'paint')
    h.lathe([(0, .33), (.01, .29)], 12, 'soot', at(-.72, 0, Z + .47, ry=-80)); h.sheet([(-.32, -.20, Z + .48), (-.32, .20, Z + .48), (-.55, .16, Z + .82), (-.55, -.16, Z + .82)], [(0, 1, 2, 3)], .01, 'screen'); loft(h, [(-2.4, Z + .42, .05, .03, .1), (-1.4, Z + .46, .19, .26, .1), (-1.05, Z + .46, .19, .28, .1)], 'paint', 8)
    w = Wing([(.16, 1.10, 1.15, Z + .42, .13), (.55, 1.12, 1.30, Z + .64, .13), (1.45, 1.12, 1.72, Z + .95, .13), (3.6, 1.05, 1.72, Z + .92, .12), (4.9, .90, 1.45, Z + .88, .10), (5.35, .60, .75, Z + .86, .09)]); w.draw(h, 'paint')
    poland(h, w, .35, 3.0, .212, (1,)); poland(h, w, .35, -4.2, .212, (1,)); [poland(h, w, .22, s * 2.85, .54, (-1,), False) for s in (-1, 1)]      # which of the upper two stood further out is a guess
    for s in (-1, 1):
        for q in (0, 1): h.beam((.55 - q * .75, s * .42, Z - .30), (.55 - q * .75, s * 2.35, Z + .82), .12, .04, 'paint2')
        with h.levels(3): h.box(.52, 1.18, s * .97, s * 1.13, .02, .72, 'rubber'); h.beam((.85, s * .95, .5), (.4, s * .38, Z - .38), .12, .12, 'paint2')
        h.beam((.85, s * .95, .36), (.55, s * .38, Z - .38), .10, .06, 'paint2'); h.beam((.85, s * .95, .36), (-.25, s * .36, Z - .36), .08, .05, 'paint2'); wheel_of(h, (.85, s * 1.05, .37), .37, .15)
    fin(h, [(-3.65, Z + .40), (-4.15, Z + 1.05), (-4.5, Z + 1.2), (-4.9, Z + 1.05), (-5.08, Z + .6), (-4.95, Z + .05), (-4.0, Z + .3)], .09, 'paint')
    for s in (-1, 1):
        with h.levels(0, 1): chequer(lambda o, m, k, s=s: h.shell([(x, s * (.055 + .003 * k), z) for x, z in o], [list(range(4)) if s < 0 else list(range(4))[::-1]], m, None, False), (-4.62, Z + .68), .17, s)
    tailplane(h, 1.65, -3.55, 1.15, .75, Z + .40, struts=-.32); h.beam((-4.0, 0, Z), (-4.35, 0, Z - .36), .05, .06, 'steel'); propeller(g, (2.50, 0, Z), 1.35, blades=2, spin=(.34, .17) if name == 'P11' else (.42, .20), chord=.22, hub='paint'); stands(h, .85, 12)
    g.place('muzzle_mg', (1.7, .45, Z + .1)); g.place('seat_1', (-.7, 0, Z + .1))
    return exact(g, L, S).build('aircraft')


def pzl23():
    """PZL.23B Karas, light bomber and scout: span 13.95, length 9.68, height 3.30, spatted wheels, a tub for the bomb aimer under the body."""
    g = Model('P23', paints(KHAKI, POLISHBLUE, line=1.45))
    h = g.part('hull'); Z = 1.90
    secs = [(-6.0, Z + .32, .05, .10, .12), (-4.6, Z + .26, .22, .28, .32), (-2.6, Z + .14, .42, .48, .54), (-.8, Z + .06, .52, .60, .66), (1.2, Z, .56, .58, .64), (2.2, Z, .58, .58, .58)]
    loft(h, secs, 'paint', 16); hw = half_width(secs); radial(h, 3.35, 0, Z, .68, 1.1, 'paint')
    can = [(-2.4, Z + .50, .28, .06, .1), (-1.7, Z + .54, .42, .40, .1), (-.2, Z + .56, .46, .58, .1), (.7, Z + .54, .44, .56, .1), (1.35, Z + .48, .34, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (-1.7, -1.1, -.5, .1, .7), .018); rails(h, can); g.materials['canopy'] = lambda: cabin([(.42, Z + .90), (-1.42, Z + .76)], Z + .55); h.tube((-2.0, 0, Z + .82), (-2.8, 0, Z + 1.0), .022, 'steel', n=5)
    loft(h, [(-2.6, Z - .48, .14, .1, .06), (-1.6, Z - .52, .30, .1, .34, 3), (.1, Z - .54, .32, .1, .38, 3), (.7, Z - .52, .20, .1, .10)], 'paint', 10); h.box(.12, .5, -.20, .20, Z - .86, Z - .62, 'canopy')
    w = Wing([(.42, 1.45, 2.75, Z - .42, .15), (1.8, 1.40, 2.65, Z - .40, .15), (4.6, 1.10, 2.05, Z - .10, .13), (6.5, .80, 1.45, Z + .10, .11), (6.95, .45, .70, Z + .15, .09)]); w.draw(h, 'paint')
    poland(h, w, .25, 3.9, .212, (1,)); poland(h, w, .25, -5.3, .212, (1,)); [poland(h, w, .05, s * 4.6, .50, (-1,), False) for s in (-1, 1)]
    for s in (-1, 1): spat(h, 1.0, s * 1.75, (Z - .50, 1.0), .40, .20)
    fin(h, [(-4.5, Z + .45), (-5.1, Z + 1.25), (-5.5, Z + 1.45), (-6.0, Z + 1.3), (-6.25, Z + .8), (-6.15, Z + .05), (-4.9, Z + .35)], .11, 'paint'); tailplane(h, 2.2, -4.4, 1.45, .95, Z + .46, struts=-.38); h.beam((-5.2, 0, Z), (-5.5, 0, Z - .42), .05, .06, 'paint2'); wheel_of(h, (-5.52, 0, Z - .46), .15, .09)
    for s in (-1, 1):
        with h.levels(0, 1): chequer(lambda o, m, k, s=s: h.shell([(x, s * (.066 + .003 * k), z) for x, z in o], [list(range(4)) if s < 0 else list(range(4))[::-1]], m, None, False), (-5.62, Z + .85), .20, s)
    propeller(g, (3.43, 0, Z), 1.55, blades=2, spin=(.20, .13), chord=.25); stands(h, 1.0, 11); g.place('bomb', (.6, .9, Z - .75)); g.place('muzzle_mg', (-2.8, 0, Z + 1.0), (-1, 0, .2)); g.place('seat_1', (.2, 0, Z + .1))
    return exact(g, 9.68, 13.95).build('aircraft')


def pzl37():
    """PZL.37B Los, Poland's modern bomber: span 17.93, length 12.92, height 5.08, twin fins, two wheels on each leg."""
    g = Model('P37', paints(KHAKI, POLISHBLUE, line=1.90))
    h = g.part('hull'); Z = 2.30
    secs = [(-7.6, Z + .25, .06, .12, .12), (-6.2, Z + .22, .24, .30, .32), (-4.0, Z + .14, .44, .50, .54), (-1.6, Z + .04, .56, .64, .66), (1.2, Z, .60, .68, .70), (3.0, Z - .02, .58, .64, .68), (4.0, Z - .06, .52, .52, .60)]
    loft(h, secs, 'paint', 16); nose = [(3.98, Z - .06, .52, .51, .59), (4.6, Z - .12, .44, .42, .50), (5.05, Z - .18, .28, .28, .32), (5.28, Z - .20, .08, .08, .08)]; loft(h, nose, 'canopy', 12, smooth=False); hoops(h, nose, (4.0, 4.5, 5.0), .022)
    for k in range(8): a = tau * (k + .5) / 8; h.sweep([(q[0], cos(a) * q[2] * 1.01, q[1] + sin(a) * (q[3] if sin(a) > 0 else q[4]) * 1.01) for q in nose], .015, 'paint', 4)
    can = [(-.9, Z + .60, .22, .05, .1), (.9, Z + .60, .36, .36, .1), (2.2, Z + .58, .40, .52, .1), (3.0, Z + .50, .34, .06, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (.9, 1.6, 2.2), .018); h.tube((-2.4, 0, Z + .70), (-3.1, 0, Z + .95), .02, 'steel', n=5); h.tube((5.2, 0, Z - .2), (5.8, 0, Z - .24), .02, 'steel', n=5)
    w = Wing([(.50, 1.95, 3.9, Z - .10, .15), (2.6, 1.80, 3.5, Z - .06, .145), (5.4, 1.10, 2.5, Z + .14, .12), (8.2, .35, 1.45, Z + .36, .10), (8.92, -.10, .65, Z + .42, .08)]); w.draw(h, 'paint'); poland(h, w, .05, 5.0, .26, (1,)); poland(h, w, .05, -6.6, .26, (1,)); [poland(h, w, -.10, s * 5.9, .45, (-1,)) for s in (-1, 1)]
    for s in (-1, 1):
        y = s * 2.55
        with h.at(Matrix.Translation((0, y, 0))): loft(h, [(-2.4, Z - .06, .06, .06, .08), (-.8, Z - .08, .36, .32, .42), (.9, Z - .04, .54, .50, .58), (2.0, Z - .02, .58, .56, .58)], 'paint', 14)
        radial(h, 3.10, y, Z - .02, .62, 1.05, 'paint'); pod(h, 3.10, y, Z - .02, .62, 1.4, 4.0); propeller(g, (3.18, y, Z - .02), 1.60, spin=(.28, .18), name=f'screw_{1 if s > 0 else 2}', chord=.24, phase=90 if s > 0 else 40)
        gear(g, y, (1.1, Z - .45), (.05, -1.42), .42, .20, back=100, fork=.30)
        with h.at(Matrix.Translation((0, s * 2.3, 0))):
            fin(h, [(-6.5, Z + .05), (-6.7, Z + .95), (-7.0, Z + 1.28), (-7.45, Z + 1.28), (-7.7, Z + .95), (-7.75, Z + .1), (-7.55, Z - .38), (-7.1, Z - .45), (-6.65, Z - .25)], .11, 'paint')
            with h.levels(0, 1): chequer(lambda o, m, k, s=s: h.shell([(x, s * (.062 + .003 * k), z) for x, z in o], [list(range(4)) if s < 0 else list(range(4))[::-1]], m, None, False), (-7.12, Z + .55), .20, s)
    with h.levels(3): h.box(-7.5, -6.05, -2.3, 2.3, Z + .24, Z + .31, 'paint')
    Wing([(.0, -5.95, 1.55, Z + .28, .10), (2.3, -6.15, 1.35, Z + .28, .09)]).draw(h, 'paint'); h.beam((-6.3, 0, Z), (-6.5, 0, Z - .45), .06, .06, 'paint2'); wheel_of(h, (-6.52, 0, Z - .5), .19, .11); stands(h, 1.15, 10)
    g.place('muzzle_mg', (5.8, 0, Z - .24)); g.place('bomb', (0, 0, Z - .8)); g.place('seat_1', (2.0, 0, Z + .2))
    return exact(g, 12.92, 17.93).build('aircraft')


def rwd14():
    """RWD-14b Czapla, army scout: span 11.90, length 9.00, height 3.00."""
    Z = 1.80
    def marks(h, w, hw):
        poland(h, w, .15, 4.3, .46); poland(h, w, .15, -4.3, .46)
    can = [(-2.0, Z + .42, .24, .05, .1), (-1.5, Z + .44, .30, .26, .1), (-.2, Z + .46, .32, .34, .1), (.35, Z + .44, .26, .05, .1)]; coat = paints(KHAKI, POLISHBLUE, line=1.4); coat['canopy'] = lambda: cabin([(-.18, Z + .67), (-1.28, Z + .60)], Z + .44)
    return parasol('Rwd14', coat, Z, 11.9, (1.15, 1.95, 1.95, 1.55), 9.0, Z + 1.02, [(-5.6, Z + .32, .05, .10, .12), (-4.2, Z + .24, .20, .24, .28), (-2.4, Z + .12, .34, .38, .44), (-.6, Z + .02, .42, .48, .52, 2.6), (1.0, Z, .44, .46, .50, 2.6), (1.9, Z, .42, .42, .44)],
                   (2.75, 0, .50, .80), can, marks, ((2.82, 0, Z), 1.35, 2, None, 'wood'), (.8, 0, 2.6), (.95, 1.0, .36), (-4.75, Z + .36, 0, 1.2, 1.75, 1.15), more=lambda h: (rails(h, can, r=.013), hoops(h, can, (-.85,), .013)))


ALL = dict(ju87=ju87, he111=he111, do17=do17, bf109=bf109, bf110=bf110, hs123=hs123, hs126=hs126, fi156=fi156, ju52=ju52, ju52b=lambda: ju52('Ju52Bomber', True), pzl11=pzl11, pzl23=pzl23, pzl37=pzl37, rwd14=rwd14)
for k in ('ju87', 'he111', 'do17', 'bf109', 'bf110', 'hs123', 'hs126', 'fi156', 'ju52', 'ju52b'): ALL[k + '_wide'] = late(ALL[k])      # as they looked after 18 October 1939
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')

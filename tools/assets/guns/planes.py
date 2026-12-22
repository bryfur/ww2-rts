"""Aircraft of September 1939. No swastika anywhere: the tails are plain.
  Ju 87 B: span 13.80 m, length 11.00, wing area 31.9 m2, propeller 3.40 (wikipedia, Junkers Ju 87).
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
        # bombs: one under the body, two small ones under each wing
        for y in (3.15, 3.65): bomb(h, (.35, s * y, Z - 1.12 + (y - 3.1) * .12), .10, 1.05)
        cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (-3.7, Z + .15), .34, wide=.42, rim=.11)
    bomb(h, (.55, 0, Z - 1.10), .18, 1.65)
    # tail
    fin(h, [(-4.75, Z + .45), (-5.55, Z + 1.55), (-5.85, Z + 1.72), (-6.75, Z + 1.74), (-7.10, Z + 1.55), (-7.18, Z + .75), (-7.05, Z + .02), (-5.2, Z + .30)], .14, 'paint')
    Wing([(.05, -5.15, 1.55, Z + .50, .10), (2.30, -5.22, 1.38, Z + .50, .09), (2.50, -5.30, 1.22, Z + .50, .08)]).draw(h, 'paint')
    for s in (-1, 1): h.beam((-5.7, s * 1.25, Z + .46), (-5.6, s * .18, Z - .02), .07, .04, 'paint2')
    h.beam((-6.2, 0, Z - .04), (-6.55, 0, Z - .42), .07, .09, 'paint2'); wheel_of(h, (-6.6, 0, Z - .48), .17, .11)
    propeller(g, (3.50, 0, Z), 1.70, spin=(.52, .33), chord=.24)
    g.place('muzzle', (1.65, 2.6, Z - .78)); g.place('muzzle_mg', (-3.05, 0, Z + 1.1), (-1, 0, .25)); g.place('bomb', (.55, 0, Z - 1.10)); g.place('seat_1', (.3, 0, Z + .1)); g.place('seat_2', (-1.6, 0, Z + .1), (-1, 0, 0))
    return g.build('aircraft')


def bomb(p, c, r, l):
    """Pointed nose, fins with a ring."""
    M = Matrix.Translation(c)
    p.lathe([(-l * .5, r * .25), (-l * .18, r * .82), (.05 * l, r), (.28 * l, r * .95), (.44 * l, r * .5), (.5 * l, 0)], 10, 'steel', M, caps=(1, 0))
    for a in (45, 135): p.box(-l * .52, -l * .24, -r * 1.25, r * 1.25, -.006, .006, 'steel', M=M @ at(rx=a))


ALL = dict(ju87=ju87)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft', size=2048)

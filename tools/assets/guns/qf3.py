"""Britain's anti-aircraft gun of 1936 and still that of half its batteries in 1939 and 1940: the QF 3-inch 20 cwt on the sprung four-wheeled platform of 1930.
Measures (English Wikipedia): 76.2 mm, bore 3.45 m, barrel 3.58 m over all, 1020 kg with its breech, -10 to +90, all round, crew of 11; the platform of 1930 had four wheels with pneumatic tyres and the gun fired from it.
Read off photographs of the Imperial War Museums on Commons:
  "3inch20cwtAAgunsideviewHayesCommonMay1940" and "...FrontViewHayesCommonMay1940": the pedestal of two riveted cheeks closed in front, trunnions 1.42 m above its ring (a standing man taken as 1.80 m), the layers sitting left and right with their wheels before them, the swollen muzzle.
  "3inch20cwtAAgun1934": the platform on the road behind its lorry: four wheels under mudguards, axles some 3.3 m apart (wheels taken as 0.92 m), side boards standing up with a cut edge, seats behind.
  "3inch20cwtAAGunsBEF19October1939": in position in France: the wheels stay on, the boards are down, a locker with a rail and two wheels on the end.
  "75mm AA gun in Oulu garrison July2008 002": the same gun from behind: recoil cylinders above the breech.
Guessed: the height of the deck (0.66 m), the jacks under its corners, the tow bar, the width, the shade."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
from aa import mudguard, ammo, lying
import mats, check


def shell(p, x, y, z, M=Matrix.Identity(4)):
    T = M @ at(x, y, z, ry=-90); p.lathe([(0, .044), (.012, .044), (.42, .042), (.45, .039)], 8, 'brass', T, caps=(1, 0)); p.lathe([(.45, .038), (.62, .038), (.72, .026), (.79, .008)], 8, 'paint2', T, caps=(0, 1))


def qf3():
    g = Model('Flak3inch', stuffs(mats.BRITISH), crew=8); D, Z = .66, 2.02; h = g.part('hull')
    # The platform: two long girders, cross pieces, planks on top, a locker with a rail at the end that is drawn
    for s in (-1, 1):
        h.box(-2.12, 2.12, s * .36, s * .46, D - .22, D - .04, 'paint', .012); h.box(-2.12, 2.12, s * .34, s * .50, D - .06, D - .03, 'paint', .004); boltline(h, (-2.0, s * .46, D - .13), (2.0, s * .46, D - .13), 14, (0, s, 0), .012)
        for x in (-1.12, -.40, .40, 1.12): h.beam((x, s * .40, D - .13), (x, s * .60, D - .06), .06, .08, 'paint', .06, .05)
    for x in (-2.08, -1.15, 0, 1.15, 2.08): h.box(x - .05, x + .05, -.40, .40, D - .20, D - .05, 'paint', .01)
    for i in range(5): h.box(-2.12, 2.12, -.50 + .20 * i + .006, -.30 + .20 * i - .006, D - .035, D, 'wood', .004)
    h.box(-2.10, -1.42, -.44, .44, D, D + .30, 'paint', .015); h.box(-2.11, -1.41, -.45, .45, D + .27, D + .315, 'paint', .008)
    for s in (-1, 1):
        for x in (-2.05, -1.47): h.tube((x, s * .40, D + .31), (x, s * .40, D + .46), .012, 'steel', n=5)
        h.tube((-2.05, s * .40, D + .46), (-1.47, s * .40, D + .46), .012, 'steel', n=5); h.handwheel((-2.17, s * .22, D - .10), (-1, 0, 0), .10, 'steel', 3, 10); h.tube((-2.10, s * .22, D - .10), (-2.17, s * .22, D - .10), .014, 'steel', n=5)
    h.tube((-2.05, -.40, D + .46), (-2.05, .40, D + .46), .012, 'steel', n=5); h.box(1.40, 2.08, -.42, .42, D, D + .12, 'wood', .01)
    # Springs, axles, mudguards
    R, TR, AX = .46, .84, 1.65
    for x in (-AX, AX):
        h.tube((x, -TR + .08, R), (x, TR - .08, R), .038, 'steel', n=8); h.lathe([(-.10, .05), (-.05, .09), (.05, .09), (.10, .05)], 10, 'paint', look((x, 0, R), (x, 1, R)))
        for s in (-1, 1):
            h.sweep([(x - .42, s * .41, D - .24), (x - .20, s * .41, R + .015), (x, s * .41, R - .015), (x + .20, s * .41, R + .015), (x + .42, s * .41, D - .24)], .022, 'steel', 4); mudguard(h, x, s * (TR - .14), s * (TR + .16), R, R + .10, 12, 168, 6)
            for q in (30, 150): c, k = cos(radians(q)) * (R + .10), sin(radians(q)) * (R + .10); h.beam((x + c * .9, s * .44, D - .08), (x + c, s * (TR - .10), R + k), .02, .04, 'paint')
    w = g.part('wheel_l1', (AX, TR, R), 'hull'); tyre_wheel(w, R, .21, rim=.58, holes=0, bolts=6, cap=.07)
    for n, x, s in (('wheel_r1', AX, -1), ('wheel_l2', -AX, 1), ('wheel_r2', -AX, -1)): g.copy(w, n, (x, s * TR, R), 0 if s > 0 else 180)
    for s in (-1, 1): h.beam((-2.12, s * .38, D - .14), (-3.30, s * .03, .50), .05, .07, 'paint')
    h.box(-3.42, -3.24, -.05, .05, .46, .55, 'steel', .008); h.ring((-3.50, 0, .505), (0, 0, 1), .055, .018, 'steel', 11, 5); g.place('hitch', (-3.50, 0, .505), (-1, 0, 0), 'hull')
    # Screw jacks at the corners, wound down in position; the side boards, let down to be walked on
    j = g.part('trail_jacks', (0, 0, 0), 'hull', stow=[0, 0, .24, 0, 0, 0])
    for x in (-1.10, 1.10):
        for s in (-1, 1): j.lathe([(0, .12), (.018, .12), (.04, .05), (.06, .028), (.48, .028)], 10, 'steel', at(x, s * .56, 0, ry=-90)); h.lathe([(0, .050), (.18, .050)], 9, 'paint', at(x, s * .56, D - .24, ry=-90)); j.tube((x, s * .56, D + .0 - .20), (x, s * .56, D - .02), .020, 'steel', n=5)
    for s, n in ((1, 'l'), (-1, 'r')):
        b = g.part('trail_board_' + n, (0, s * .53, D - .02), 'hull', stow=[0, 0, 0, s * 88, 0, 0])
        b.prism([(-1.22, .53), (1.22, .53), (1.22, .86), (.62, 1.38), (-.62, 1.38), (-1.22, .86)] if s > 0 else [(-1.22, -.53), (1.22, -.53), (1.22, -.86), (.62, -1.38), (-.62, -1.38), (-1.22, -.86)], D - .035, D - .010, 'paint', 'z')
        for x in (-.95, -.42, .42, .95): b.box(x - .025, x + .025, s * .54, s * (.98 if abs(x) > .9 else 1.34), D - .075, D - .035, 'paint', 0)
        for x in (-.55, .55): b.tube((x, s * 1.30, D - .04), (x, s * 1.34, .02), .016, 'steel', n=5); b.lathe([(0, .05), (.012, .05)], 8, 'steel', at(x, s * 1.34, 0, ry=-90))
    # The pedestal: ring, two leaning cheeks with riveted edges, a plate across the front
    h.lathe([(0, .80), (.03, .80), (.045, .76), (.06, .76)], 26, 'paint2', at(0, 0, D, ry=-90)); t = g.part('turret', (0, 0, D + .06), 'hull'); z0 = D + .06; t.lathe([(0, .73), (.035, .73), (.05, .69)], 26, 'paint', at(0, 0, z0, ry=-90))
    for k in range(12): t.lathe([(0, .022), (.02, .018)], 5, 'steel', at(.655 * cos(k * tau / 12), .655 * sin(k * tau / 12), z0 + .045, ry=-90), caps=(0, 1))
    yb, yt = .40, .305
    for s in (-1, 1):
        a = [(-.56, z0 + .05), (.46, z0 + .05), (.17, Z - .10), (.12, Z + .11), (-.12, Z + .11), (-.20, Z - .10)]; y = lambda z: s * (yb + (yt - yb) * (z - z0) / (Z - z0))
        o = [(x, y(z), z) for x, z in a]; i = [(x, y(z) - s * .022, z) for x, z in a]; f = [tuple(range(6)), tuple(range(11, 5, -1))] + [(q, q + 6, (q + 1) % 6 + 6, (q + 1) % 6) for q in range(6)]
        t.shell([V(q) for q in o + i], f if s < 0 else [q[::-1] for q in f], 'paint', None, False)
        for (x0, za), (x1, zb) in ((a[1], a[2]), (a[0], a[5])):
            t.beam((x0, y(za) + s * .02, za), (x1, y(zb) + s * .02, zb), .045, .045, 'paint'); boltline(t, (x0 * .97, y(za) + s * .044, za + .03), (x1 * .97, y(zb) + s * .044, zb - .03), 8, (0, s, 0), .012)
        t.lathe([(0, .125), (.05, .125), (.065, .09)], 13, 'paint', look((0, y(Z), Z), (0, s * 9, Z))); t.lathe([(.06, .06), (.085, .055)], 9, 'steel', look((0, y(Z), Z), (0, s * 9, Z)))
    t.hexa([(.41, -.40, z0 + .05), (.445, -.40, z0 + .05), (.445, .40, z0 + .05), (.41, .40, z0 + .05)], [(.245, -.335, Z - .42), (.27, -.335, Z - .42), (.27, .335, Z - .42), (.245, .335, Z - .42)], 'paint'); t.box(-.52, -.44, -.36, .36, z0 + .05, z0 + .32, 'paint', .01)
    c = [(.40, .14 + .10 * cos(a), z0 + .52 + .13 * sin(a)) for a in [tau * k / 10 for k in range(11)]]; t.sweep([(x + .30 * (.02) - (z - z0) * .10 + .055, y, z) for x, y, z in c], .014, 'rubber', 4)            # a coil of cable on the front
    # The layers: seats, foot plates, wheels, their boxes and telescopes
    S = D + .74
    for s in (-1, 1):
        seat(t, (-.02, s * .86, S), .16, 'leather'); t.sweep([(-.02, s * .86, S - .02), (-.03, s * .80, S - .22), (-.05, s * .42, S - .30)], .024, 'paint', 6); t.beam((-.05, s * .40, S - .52), (.50, s * .66, D + .22), .05, .04, 'paint'); t.box(.42, .74, s * .64, s * 1.02, D + .16, D + .18, 'steel', .003)
        t.beam((.12, s * .34, S + .26), (.30, s * .56, S + .24), .07, .07, 'paint'); t.box(.18, .42, s * .50, s * .74, S + .12, S + .38, 'paint2', .03); t.lathe([(0, .085), (.05, .085), (.06, .06)], 12, 'steel', look((.30, s * .74, S + .26), (.30, s * 2, S + .26)))
        if s > 0: t.sweep([(.42, .62, S + .24), (.50, .66, S + .24), (.54, .80, S + .24), (.50, .98, S + .25), (.38, 1.02, S + .25)], .026, 'steel', 6); t.tube((.37, 1.02, S + .20), (.37, 1.02, S + .32), .020, 'wood', n=7)       # the left layer's bar
        else: t.handwheel((.45, -.86, S + .32), (-1, 0, 0), .15, 'steel', 4, 14); t.tube((.30, -.74, S + .30), (.45, -.86, S + .32), .016, 'steel', n=6)
        t.turned((-.10, s * .47, Z - .02), (.34, s * .47, Z - .02), [(0, .030), (.12, .024), (.75, .024), (.78, .036), (1, .036)], 'steel', 9); t.beam((.05, s * .36, Z - .10), (.05, s * .47, Z - .05), .05, .05, 'paint')
    # The gun: a sleeve of a cradle, two cylinders above the breech, a long taper with a swollen mouth
    e = g.part('gun', (0, 0, Z), 'turret', arc=[-5, 85]); M = at(0, 0, Z); e.lathe([(-.42, .165), (-.38, .178), (.28, .178), (.31, .200), (.36, .200), (.37, .160)], 16, 'paint', M); e.box(-.40, .30, -.15, .15, Z - .24, Z - .10, 'paint', .035)
    for s in (-1, 1): e.lathe([(-.92, .045), (-.90, .068), (.30, .068), (.33, .080), (.38, .080), (.40, .050)], 11, 'paint', at(0, s * .092, Z + .215)); e.tube((0, s * .15, Z), (0, s * .30, Z), .070, 'steel', n=10)
    for x in (-.38, .20): e.box(x, x + .07, -.17, .17, Z + .08, Z + .27, 'paint', .02)
    e.prism([(-.35, Z - .24), (-.20, Z - .24), (-.05, Z - .56), (-.12, Z - .60), (-.30, Z - .48)], -.030, .030, 'steel'); e.box(-1.30, -.45, .19, .30, Z - .10, Z - .07, 'paint2', .004)                                       # toothed arc below, loading tray
    k = 2.65 - 3.58; b = g.part('barrel', (0, 0, Z), 'gun', recoil=.28)
    barrel(b, 0, Z, [(k + .02, .128), (-.40, .128), (-.36, .150), (.42, .150), (.46, .124), (1.10, .106), (2.30, .072), (2.40, .072), (2.50, .080), (2.62, .080), (2.65, .074)], 'paint', .0381, 16)
    b.box(k, k + .34, -.155, .155, Z - .17, Z + .15, 'paint', .035); b.box(k + .06, k + .22, -.185, .165, Z - .08, Z + .08, 'steel', .01); b.lathe([(-.004, .058), (0, .050)], 10, 'bore', at(k, 0, Z, rz=180)); b.beam((k + .14, -.17, Z + .04), (k + .04, -.26, Z + .20), .03, .035, 'steel'); b.beam((k + .10, 0, Z + .14), (k + .10, 0, Z + .24), .16, .05, 'paint')
    g.place('muzzle', (2.65, 0, Z), parent='barrel')
    with h.levels(3): h.box(-2.1, 2.1, -.5, .5, D - .2, D, 'paint')
    with t.levels(3): t.hexa([(-.56, -.42, z0), (.46, -.42, z0), (.46, .42, z0), (-.56, .42, z0)], [(-.18, -.32, Z + .1), (.16, -.32, Z + .1), (.16, .32, Z + .1), (-.18, .32, Z + .1)], 'paint')
    a = lying(h); K = at(-1.95, 2.05, 0, rz=8)
    for i in range(5): shell(a, -.32 + .15 * i, -.20, 0, K)
    ammo(h, ((-1.75, 2.35, 8), (-2.55, 2.15, -14), (-2.35, -2.0, 24)), 'wood', (.92, .30, .24))
    crew(g, (-.02, .86, 0, S + .03, 'seat'), (-.02, -.86, 0, S + .03, 'seat'), (k - .42, .36, -30, D), (k - .10, -.72, 40, D), (-1.35, 1.75, 60), (-2.95, 1.25, 40), (-1.7, -1.9, 0), (-3.4, -1.7, 0), clips=('', '', 'LoadHigh', 'Serve.1'))
    return g.build('big')


ALL = dict(qf3=qf3)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])

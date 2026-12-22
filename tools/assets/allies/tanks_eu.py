"""Light tanks of the smaller armies: Hungary's 38 M Toldi I and Romania's R-1 (CKD AH-IV-R).
Run: tools/assets/blender tools/assets/allies/tanks_eu.py [R1]

Toldi I: 4.75 x 2.14 x 1.87                                                          en.wikipedia (38M Toldi)
R-1: 3.20 x 1.73 x 1.67                                                              en.wikipedia (AH-IV)
no drawing of either was at hand: shapes and places from photographs, scaled by these measures, +-7 cm: the Toldi I and IIa in the museum at
Kubinka, a turret with its door open and one on the road (all en.wikipedia); an R-1 with a Romanian number and the makers' picture (en.wikipedia)
guessed: decks and sterns, which no picture shows well
paint: Hungary dark green, red-brown and ochre; Romania plain khaki green; tones ours; no crosses
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; import mats, sheet

HUNGARY = [(.33, .375, .235), (.42, .305, .205), (.62, .535, .345)]; ROMANIA = (.385, .40, .275)


def toldi(M):
    m = M.part('hull'); w = .74; W = [1.05, .32, -.42, -1.15]
    side = [(-2.05, .42), (1.70, .36), (2.05, .50), (2.13, .68), (2.02, .78), (.98, 1.09), (.62, 1.24), (-.78, 1.24), (-2.12, 1.05), (-2.20, .72)]
    with m.core(): m.shell(side, w, {4: .11, 6: 0, 7: .11, 8: .11})
    for s in (1, -1): m.rivets((1.95, s * w, .82), (1.0, s * w, 1.07), (0, s, 0), .11, .035)
    with m.core(), m.both():                                             # the fighting room leans out over the tracks, the engine room behind is lower
        A = [(.98, .74, .97), (.62, .98, .97), (-.78, .98, .97), (-1.05, .74, .97)]; B = [(.86, .70, 1.12), (.56, .84, 1.24), (-.74, .84, 1.24), (-.98, .70, 1.21)]
        for a, b, c, d in zip(A, A[1:], B[1:], B): m.poly([a, b, c, d])
        m.poly([B[0], B[1], (.62, .70, 1.24)]); m.poly([B[1], B[2], (-.78, .70, 1.241), (.62, .70, 1.241)]); m.poly([B[2], B[3], (-.78, .70, 1.241)])
        m.hexa([(-2.05, .74, .95), (-1.05, .74, .95), (-1.05, .90, .95), (-2.05, .88, .95)], [(-2.08, .74, 1.05), (-1.02, .74, 1.20), (-1.05, .86, 1.17), (-2.05, .84, 1.04)], False)
    m.mark('body')
    sl = (-1.04, 0, .31)
    with m.frame((2.02, 0, .78), sl, (.31, 0, 1.04)):                    # the long slope of the bow: x runs up it, y to the right of the tank
        m.panel(.10, .60, -.62, -.10, .02); m.hinge(.09, -.22, .12, .018, 90); m.hinge(.09, -.50, .12, .018, 90); m.handle(.45, -.36)
        m.hexa([(.45, .06, 0), (.45, .42, 0), (.92, .42, 0), (.92, .06, 0)][::-1], [(.55, .08, .10), (.55, .40, .10), (.88, .40, .03), (.88, .08, .03)][::-1], False)      # the hump of an air inlet
        with m.frame((.50, .24, .055), (0, 1, 0), (-.10, 0, .10)), m.drawn(), m.of('dark'):
            for i in range(4): m.poly([(-.15, -.05 + .026 * i, .004), (.15, -.05 + .026 * i, .004), (.15, -.036 + .026 * i, .004), (-.15, -.036 + .026 * i, .004)])
        m.rivets((.03, -.70, 0), (.03, .70, 0), (0, 0, 1), .10, .035)
    with m.at((.98, .30, 1.06)):                                         # the driver looks out of a hood, left
        with m.core(2): m.hexa([(.30, -.27, .0), (.30, .27, .0), (-.30, .32, .10), (-.30, -.32, .10)], [(.12, -.17, .20), (.12, .17, .20), (-.28, .20, .22), (-.28, -.20, .22)], False)
        with m.frame((.20, 0, .125), (0, 1, 0), (.20, 0, .17)):
            m.box(-.15, .15, -.05, .05, .01, .035, False, .008)
            with m.of('dark'), m.drawn(): m.box(-.11, .11, -.012, .012, .035, .039)
    m.mark('bow')
    with m.frame((-1.42, 0, 1.149), (-1.34, 0, -.19), (-.19, 0, 1.34)):  # engine covers; x to the rear
        for s in (1, -1): m.box(-.52, .20, *sorted((s * .04, s * .60)), 0, .025, False, .01); m.handle(-.2, s * .3); m.hinge(-.53, s * .15, .1, .016, 90); m.hinge(-.53, s * .48, .1, .016, 90)
        m.box(.26, .64, -.58, .58, 0, .03, False, .01); m.grille(.30, .60, -.54, .54, 7, .03, .02)
    for s in (1, -1):
        with m.frame((-1.42, s * .888, 1.055), (1, 0, -.0), (0, s, .35)):
            m.box(-.24, .24, -.05, .05, 0, .02, False, .006)
            with m.of('dark'), m.drawn():
                for i in range(3): m.poly([(-.21, -.036 + .026 * i, .024), (.21, -.036 + .026 * i, .024), (.21, -.022 + .026 * i, .024), (-.21, -.022 + .026 * i, .024)])
        for x in (.45, -.15, -.65): m.rivets((x, s * .97, 1.0), (x, s * .85, 1.22), (0, s, .5), .07, .035)
    line = [(2.28, .60), (2.24, .74), (2.10, .86), (1.85, .93), (1.40, .96), (-1.9, .945), (-2.18, .88), (-2.32, .76)]
    with m.both(): fender(m, line, .74, 1.07, lip=.045)
    with m.at((0, -.98, .955)): box(m, -2.0, -1.45, -.09, .09, .20, 2); tarp(m, 1.45, .06, .6, .07)
    with m.at((0, .98, .955)): m.shovel(1.35, .03, 1.0); box(m, -1.95, -1.55, -.08, .09, .16, 2)
    headlamp(m, 1.72, -.52, 1.02, .10, (1.66, -.52, .88)); headlamp(m, 1.95, .90, 1.05, .07, (1.92, .90, .93))
    with m.frame((-2.17, 0, .89), (0, -1, 0), (-1, 0, .23)): m.panel(-.60, .60, -.12, .12, .015)
    with m.at((-2.27, 0, .82)), m.of('rust'): m.lathe([(.04, -.55), (.075, -.52), (.075, .30), (.04, .33)], 9, 'y')
    pipe(m, [(-2.12, .42, .98), (-2.24, .40, .92), (-2.27, .32, .82)], .035, 5, False); pipe(m, [(-2.27, -.54, .82), (-2.29, -.66, .80), (-2.38, -.70, .78)], .032, 6)
    for y in (.45, -.45): shackle(m, y, .56, 2.08); shackle(m, y, .56, -2.17, -1)
    rope(m, [(-2.0, -.55, 1.09), (-1.95, .0, 1.09), (-2.0, .55, 1.09)], .014)
    m.mark('fittings')
    with m.both():                                                       # trailing arms from the torsion bars, stops above them
        for x in W: m.prism([(x - .06, .34), (x + .05, .30), (x + .42, .50), (x + .40, .60), (x + .30, .58)], w, w + .06, (False, True))
        for x in (.68, -.80):
            with m.at((x, 0, .78)): m.cyl(.035, w - .01, .86, 6, 'y')
        with m.at((1.72, 0, .56)): m.cyl(.22, w - .01, w + .06, 12, 'y')
        with m.at((-1.86, 0, .55)): m.cyl(.07, w - .01, .84, 8, 'y')
    m.mark('gear')
    path = belt([(-1.86, .55, .265), (-.80, .79, .085), (.68, .79, .085), (1.72, .56, .325)] + [(x, .355, .315) for x in W])
    tracks(M, path, .93, .285, .115, thick=.035, horn=.05)
    def road(q):
        with q.of('rubber'): q.lathe([(.305, -.10), (.315, -.085), (.315, -.02), (.26, -.02)], 14, 'y', caps=False); q.lathe([(.26, .025), (.315, .025), (.315, .085), (.305, .10), (.258, .10)], 14, 'y', caps=False)
        ring(q, .22, .26, .04, .092, 13); spokes(q, .05, .235, .045, .08, 6, .10, .06, back=True); q.lathe([(.08, -.02), (.08, .10), (.05, .135), (0, .135)], 7, 'y', caps=False)
    wheels(M, road, [(i + 1, x, .355) for i, x in enumerate(W)], .93)
    wheels(M, lambda q: road_wheel(q, .085, .18, .025, dish=.015, hub=.45, hub_out=.02, n=9), [(5, .68, .79), (6, -.80, .79)], .93)
    wheels(M, lambda q: (idler_or_sprocket(q, .31, .20, .05, .13, .06, 6, 16, tooth=16, tooth_out=.04, plate=True), holes(q, .10, .012, 8, .16)), [(7, 1.72, .56)], .93)
    wheels(M, lambda q: idler_or_sprocket(q, .25, .18, .045, .07, .04, 6, 14, spoke=(.09, .06)), [(8, -1.86, .55)], .93)
    cx, cy, zb, zr = -.12, .06, 1.255, 1.70
    t = M.part('turret', (cx, cy, zb), 'hull')
    lo = [(.62, .36), (.50, .50), (.18, .63), (-.20, .63), (-.52, .50), (-.86, .34)]; up = [(.50, .33), (.40, .43), (.14, .52), (-.20, .52), (-.48, .43), (-.78, .30)]
    f = lambda h, z, d=0: [(x, y, z - (d if x > .3 else 0)) for x, y in h]
    with t.at((cx, cy, 0)):
        t.lathe([(.62, zb - .02), (.62, zb + .015)], 20, caps=False)
        casting(t, [f(lo, zb + .01), f(between(lo, up, .96), zr - .015, .05), f(up, zr, .05)], smooth=False)
        with t.frame((.585, 0, 1.45), (0, 1, 0), (1, 0, .28)):            # the flat plate of the gun
            t.box(-.40, .40, -.175, .19, -.01, .03, True, 0); t.rivets((-.37, -.15, .03), (.37, -.15, .03), (0, 0, 1), .09, .035); t.rivets((-.37, .165, .03), (.37, .165, .03), (0, 0, 1), .09, .035)
        for s in (1, -1):                                                  # the doors in the sides, with their slits
            with t.frame((-.02, s * .585, 1.475), (1, 0, 0), (0, s, .25)):
                t.panel(-.17, .17, -.15, .15, .022); t.handle(-.10, 0, rz=90); t.hinge(.18, .08, .1, .016, 90); t.hinge(.18, -.08, .1, .016, 90); t.box(-.05, .06, .05, .09, .02, .045, False, .006)
            for p in ((.18, .63, .52), (-.20, .63, .52)): t.rivets((p[0], s * p[1], zb + .05), (p[0], s * p[2] * 1.01, zr - .04), (0, s, .25), .07, .035)
        with t.at((-.22, .10, zr)):                                       # the eight-sided cupola
            o = [(.30 * math.cos(TAU * (i + .5) / 8), .30 * math.sin(TAU * (i + .5) / 8)) for i in range(8)]
            with t.core(2): t.hexa([(x, y, 0) for x, y in o], [(x * .90, y * .90, .135) for x, y in o], False)
            for i in range(0, 8, 2):
                a = TAU * i / 8
                with t.frame((.272 * math.cos(a), .272 * math.sin(a), .07), (-math.sin(a), math.cos(a), 0), (math.cos(a), math.sin(a), .22)):
                    t.box(-.07, .07, -.025, .025, 0, .018, False, .005)
                    with t.of('glass'), t.drawn(): t.box(-.055, .055, -.014, .014, .018, .022)
            h = [(x * .80, y * .80) for x, y in o]
            with t.at((0, 0, .135)): opening(t, h); lid(t, [(x * .86, y * .86) for x, y in o], -.26, -108, .02, more=lambda q: q.handle(.08, 0, rz=90))
        with t.at((.20, -.22, zr - .01)): t.cyl(.045, 0, .13, 7)
        with t.at((.14, .32, zr - .01)): vent(t, .08, .05)
        for x, y in ((.40, .36), (.40, -.36), (-.62, .30), (-.62, -.30)):
            with t.at((x, y, zr - (.05 if x > 0 else 0))): eye(t, .028)
        tarp(t, -.93, 0, .6, .07, 'y', z=1.34)
    tx, tz = cx + .60, 1.46
    g = M.part('gun', (tx, cy, tz), 'turret', arc=[-10, 25])
    with g.at((tx, cy, tz)):
        g.lathe([(.085, .0), (.085, .06), (.06, .09), (.05, .20), (.035, .22)], 10, 'x', caps=False)
        with g.at((.0, -.20, .0)): g.lathe([(.06, .0), (.055, .04), (.03, .06), (.03, .26), (.015, .27), (.015, .36), (0, .36)], 8, 'x')
        g.far_tube((.05, 0, 0), (1.05, 0, 0), .035, .028)
    b = M.part('barrel', (tx, cy, tz), 'gun', recoil=.12)
    with b.at((tx, cy, tz)), b.of('steel'): barrel(b, [(.18, .030), (.50, .026), (.94, .020), (.95, .030), (1.06, .030)], .010, 8)
    M.place('muzzle', (tx + 1.07, cy, tz), 'gun'); M.place('muzzle_mg', (tx + .37, cy - .20, tz), 'gun'); M.place('hatch_commander', (cx - .22, cy + .10, zr + .14), 'turret')
    M.place('exhaust', (-2.38, -.70, .78), turn=math.pi); M.place('hitch', (-2.26, 0, .56), turn=math.pi); M.place('smoke', (-1.6, 0, 1.15))


def r1(M):
    m = M.part('hull'); w = .57; W = [.70, .15, -.40, -.95]
    side = [(-1.40, .34), (1.18, .30), (1.40, .42), (1.44, .66), (.28, 1.03), (.18, 1.26), (-.72, 1.26), (-1.46, .88), (-1.50, .58)]
    with m.core(): m.shell(side, w, {2: .09, 3: .10, 4: .09, 5: .10, 6: .10, 8: .09})
    with m.core(), m.both():                                             # sides that lean out to the mudguards
        a = [(.28, .57, .83), (.26, .80, .83), (-.76, .80, .83), (-.98, .57, .83)]; b = [(.19, .57, 1.26), (.18, .64, 1.26), (-.68, .64, 1.26), (-.74, .57, 1.26)]
        for p, q, r, s in zip(a, a[1:], b[1:], b): m.poly([p, q, r, s])
        m.poly([b[0], b[1], b[2], b[3]])
    for s in (1, -1):
        for x in (.22, -.25, -.72): m.rivets((x, s * .79, .88), (x, s * .65, 1.23), (0, s, .37), .07, .035)
        m.rivets((1.36, s * w, .66), (.32, s * w, .99), (0, s, 0), .10, .035)
        with m.frame((-.45, s * .725, 1.05), (1, 0, 0), (0, s, .37)): m.box(-.08, .08, -.03, .03, 0, .025, False, .008); m.disc(.028, .035, 7)
    m.mark('body')
    with m.frame((1.44, 0, .66), (-1.16, 0, .37), (.37, 0, 1.16)):       # the slope: lid over the gears, handles; x up it, y to the right
        m.panel(.12, .66, -.36, .40, .02); m.handle(.40, .28); m.handle(.40, -.24); m.hinge(.67, .24, .12, .016, 90); m.hinge(.67, -.20, .12, .016, 90); m.rivets((.03, -.54, 0), (.03, .54, 0), (0, 0, 1), .08, .035)
    with m.frame((.235, 0, 1.14), (0, 1, 0), (.23, 0, .10)):              # right: the driver's shutter, his fixed gun beside it
        m.box(-.42, -.14, -.07, .09, 0, .035, False, .01); m.hinge(-.36, .10, .1, .016); m.hinge(-.20, .10, .1, .016)
        with m.of('dark'), m.drawn(): m.box(-.35, -.21, .0, .016, .035, .039)
        with m.at((-.49, -.02, 0)): m.disc(.055, .03, 9)
    with m.at((.24, -.49, 1.12)): mg(m, .42, .014, .026)
    headlamp(m, .34, .05, 1.24, .085, (.25, .05, 1.20))
    with m.frame((-1.09, 0, 1.07), (-.74, 0, -.38), (-.38, 0, .74)):      # engine: two covers with louvres; x to the rear
        for s in (1, -1): m.box(-.34, .34, *sorted((s * .03, s * .48)), 0, .02, False, .008); m.grille(-.26, .24, *sorted((s * .08, s * .43)), 9, .02, .018)
        m.handle(.30, .24, rz=0); m.handle(.30, -.24, rz=0)
    line = [(1.52, .62), (1.44, .78), (1.30, .84), (1.10, .845), (-1.40, .80), (-1.56, .72)]
    with m.both():
        fender(m, line, w, .865, lip=.03)
        m.poly([(1.42, .60, .80), (1.10, .60, .845), (1.38, .60, 1.0)]); m.poly([(1.42, .594, .80), (1.10, .594, .845), (1.38, .594, 1.0)][::-1])      # the little sail that keeps the mud off
    with m.at((-1.15, .73, .806)), m.of('rust'): m.lathe([(.04, -.32), (.075, -.29), (.075, .28), (.04, .31)], 9, 'x')
    for z in (.88,): pipe(m, [(-.86, .73, z), (-.80, .68, z), (-.78, .60, z + .02)], .03, 5, False); pipe(m, [(-1.46, .73, z), (-1.62, .74, z - .02)], .028, 6)
    with m.at((-1.15, -.72, .806)): box(m, -.28, .26, -.09, .10, .15, 2)
    with m.at((.75, -.72, .845)): m.crowbar(.1, .06, .7)
    with m.at((.75, .72, .845)): m.shovel(-.38, 0, .8)
    tarp(m, -.86, 0, .9, .075, 'y', z=1.20); rope(m, [(1.30, .30, .74), (1.05, .0, .82), (1.30, -.30, .74)], .012)
    for y in (.36, -.36): shackle(m, y, .56, 1.42); shackle(m, y, .60, -1.48, -1)
    with m.at((-1.50, 0, .62)): hook(m, 1.0)
    m.mark('fittings')
    with m.both():                                                       # two carriers, a leaf spring over each pair, as on the later 38(t)
        for a, b in ((W[0], W[1]), (W[2], W[3])):
            c = (a + b) / 2
            with m.at((c, 0, .50)): m.lathe([(.07, w), (.07, .84), (0, .84)], 8, 'y', caps=False)
            for i in range(2):
                with m.of('steel'): m.prism([(b - .02 + i * .10, .585), (c, .64 + i * .025), (a + .02 - i * .10, .585), (a + .02 - i * .10, .565), (c, .61 + i * .025), (b - .02 + i * .10, .565)], .64, .72, (False, True))
        with m.at((1.24, 0, .47)): m.cyl(.17, w - .01, w + .06, 10, 'y')
        with m.at((-.12, 0, .70)): m.cyl(.03, w - .01, .68, 6, 'y')
    m.mark('gear')
    path = belt([(-1.40, .44, .215), (-.12, .705, .075), (1.24, .47, .275)] + [(x, .315, .285) for x in W])
    tracks(M, path, .74, .19, .085, thick=.028, horn=.04)
    def road(q):
        with q.of('rubber'): q.lathe([(.27, -.045), (.28, -.03), (.28, .03), (.27, .045), (.235, .045)], 16, 'y', caps=False)
        q.lathe([(.235, .040), (.215, .030), (.10, .045), (.085, .065), (.04, .07), (0, .07)], 16, 'y', caps=False)
    wheels(M, lambda q: (road(q), holes(q, .06, .008, 8, .069)), [(i + 1, x, .315) for i, x in enumerate(W)], .745)
    wheels(M, lambda q: road_wheel(q, .072, .12, .02, dish=.01, hub=.4, hub_out=.02, n=8), [(5, -.12, .705)], .74)
    wheels(M, lambda q: (idler_or_sprocket(q, .265, .13, .04, .09, .035, 6, 16, tooth=18, tooth_out=.03, plate=True), holes(q, .185, .028, 8, .067)), [(6, 1.24, .47)], .74)
    wheels(M, lambda q: (idler_or_sprocket(q, .205, .12, .035, .06, .03, 6, 14, plate=True), holes(q, .13, .03, 8, .062)), [(7, -1.40, .44)], .74)
    cx, cy, zb, zr = -.16, .16, 1.265, 1.64
    t = M.part('turret', (cx, cy, zb), 'hull')
    with t.at((cx, cy, 0)):
        t.lathe([(.43, zb - .01), (.43, zb + .02)], 18, caps=False)
        with t.core(): t.lathe([(.405, zb), (.355, zr - .01), (.345, zr), (0, zr + .008)], 18)
        for a in range(0, 360, 45): q = math.radians(a + 22); t.rivets((.40 * math.cos(q), .40 * math.sin(q), zb + .05), (.362 * math.cos(q), .362 * math.sin(q), zr - .04), (math.cos(q), math.sin(q), .13), .08, .03)
        with t.at((-.06, 0, zr + .006)): o = rounded([(-.24, -.25), (.20, -.25), (.20, .25), (-.24, .25)], .06, 2); opening(t, [(x * .92, y * .92) for x, y in o], .005); lid(t, o, -.25, -105, .02, more=lambda h: h.handle(.10, 0, rz=90))
        q = math.radians(-38)
        with t.frame((.385 * math.cos(q), .385 * math.sin(q), 1.47), (-math.sin(q), math.cos(q), 0), (math.cos(q), math.sin(q), .13)):
            t.box(-.10, .10, -.07, .07, 0, .03, False, .01)
            with t.of('dark'), t.drawn(): t.box(-.07, .07, -.012, .012, .03, .034)
        with t.frame((-.38, 0, 1.46), (0, -1, 0), (-1, 0, .13)): t.disc(.035, .03, 7)
    tx, tz = cx + .36, 1.45
    with t.frame((cx + .372, cy + .02, tz), (0, 1, 0), (1, 0, .13)): t.disc(.15, .03, 14, .01)
    g = M.part('gun', (tx, cy + .02, tz), 'turret', arc=[-10, 25])
    with g.at((tx, cy + .02, tz)):
        with g.core(2): g.lathe([(.115, .03), (.095, .09), (.05, .125), (0, .13)], 12, 'x', caps=False)
        g.prism([(.08, -.06), (.62, -.045), (.62, -.01), (.08, .0)], -.035, .035)                          # the armoured trough under the barrel
        with g.at((.10, 0, .012)): mg(g, .68, .013, .022)
        g.far_tube((.08, 0, 0), (.78, 0, 0), .035, .025)
    M.place('muzzle', (tx + .79, cy + .02, tz), 'gun'); M.place('muzzle_mg', (tx + .79, cy + .02, tz), 'gun'); M.place('muzzle_hull', (.68, -.49, 1.12)); M.place('hatch_commander', (cx - .08, cy, zr + .015), 'turret')
    M.place('exhaust', (-1.62, .74, .86), turn=math.pi); M.place('hitch', (-1.55, 0, .62), turn=math.pi); M.place('smoke', (-1.1, 0, 1.1))


def make(kind='Toldi'):
    M = Model(kind, mats.common({'paint': mats.camo(HUNGARY, seed=181.0, size=1.1, share=[.30, .24], wear=.35, dust=.5, mud_top=.6) if kind == 'Toldi' else mats.paint(ROMANIA, wear=.4, dust=.55, mud_top=.5)}))
    {'Toldi': toldi, 'R1': r1}[kind](M); M.most = {('hull', 1): 830}
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 4.6)

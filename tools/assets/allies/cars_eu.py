"""Armoured cars of the smaller armies: Landsverk L-180 family (Netherlands M 36 and M 38, Ireland) and the Hungarian 39 M Csaba and
the Slovak OA vz. 30.
Run: tools/assets/blender tools/assets/allies/cars_eu.py [Csaba|OA30]

Landsverk: 5.86 x 2.24 x 2.28                                                        en.wikipedia (Landsverk L-180)
  places: read off a side photograph of an L-181 of Lithuania and photographs of a Dutch M 38 in a museum (the same page), scaled by the
  length; the picture is a little askew, so +-10 cm
Csaba: 4.52 x 2.10 x 2.27                                                            tanks-encyclopedia.com (as quoted by a search page)
  shape after two photographs of 1941 (en.wikipedia, Fortepan); wheelbase, the bow and most measures between are a guess of +-10 cm
OA vz. 30: 4.02 x 1.52 x 2.02                                                         en.wikipedia (OA vz. 30)
  shape after a photograph of a Slovak column in Ukraine (the same page); wheelbase, stern and mudguards behind a guess of +-10 cm
paint: Dutch and Irish cars plain dark green; Hungary and Slovakia dark green with
  red-brown and ochre patches; the tones are ours; Slovakia's white double cross as on that photograph
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from wheeled import *; import mats, sheet

DUTCH = (.315, .36, .25); HUNGARY = [(.33, .375, .235), (.42, .305, .205), (.62, .535, .345)]


def stations(m, S, rivet=.10):
    """a body of flat plates through cross sections (x, [(half width, z), ...] from the bottom up), closed at both ends, plates looking outwards"""
    def O(pts):
        n = V()
        for i in range(len(pts)): n += V(pts[i]).cross(V(pts[(i + 1) % len(pts)]))
        c = sum((V(p) for p in pts), V()) / len(pts); m.poly(pts, flip=n.dot(c - V((c.x * .8, 0, 1.0))) < 0)
    with m.core(), m.of(rivet=rivet):
        for (x0, a), (x1, b) in zip(S, S[1:]):
            for s in (1, -1):
                for i in range(len(a) - 1): O([(x0, s * a[i][0], a[i][1]), (x0, s * a[i + 1][0], a[i + 1][1]), (x1, s * b[i + 1][0], b[i + 1][1]), (x1, s * b[i][0], b[i][1])])
            O([(x0, a[-1][0], a[-1][1]), (x0, -a[-1][0], a[-1][1]), (x1, -b[-1][0], b[-1][1]), (x1, b[-1][0], b[-1][1])]); O([(x0, a[0][0], a[0][1]), (x0, -a[0][0], a[0][1]), (x1, -b[0][0], b[0][1]), (x1, b[0][0], b[0][1])])
        for (x, a), f in ((S[0], S[0][0] < S[1][0]), (S[-1], S[-1][0] < S[0][0])): m.poly([(x, y, z) for y, z in a] + [(x, -y, z) for y, z in a[::-1]], flip=f)


def landsverk(M):
    m = M.part('hull'); R = .46; XF, X1, X2 = 2.02, -1.12, -2.12
    stations(m, [(2.72, [(.34, .62), (.34, .90)]), (2.50, [(.36, .58), (.36, 1.32)]), (.95, [(.60, .54), (.62, 1.45)]), (.62, [(.80, .52), (.78, 1.49)]), (.30, [(.84, .52), (.74, 1.73)]), (-1.70, [(.84, .52), (.74, 1.73)]), (-2.20, [(.70, .62), (.60, 1.71)]), (-2.80, [(.52, .72), (.52, .84)])])
    m.mark('body')
    for s in (1, -1):
        with m.frame((1.50, s * .49, 1.10), (1, -s * .155, 0), (.155, s, 0)):     # louvres of the bonnet
            m.box(-.38, .34, -.20, .19, 0, .02, False, .008)
            for i in range(5): m.box(-.35, .31, -.17 + .072 * i, -.115 + .072 * i, .018, .045, False, .014)
        with m.frame((-.10, s * .795, 1.13), (1, 0, 0), (0, s, .08)):                 # door, slits
            m.panel(-.36, .32, -.46, .50, .02, .008); m.handle(-.26 if s > 0 else .22, .05, rz=90); m.hinge(.33 if s > 0 else -.37, -.3, .12, .018, 90); m.hinge(.33 if s > 0 else -.37, .34, .12, .018, 90)
            for x in (.0, -.80): m.box(x - .08, x + .08, .38, .46, .02, .045, False, .008)
        for x in (.27, -.55, -1.68): m.rivets((x, s * .835, .60), (x, s * .755, 1.68), (0, s, .08), .10, .04)
        m.box(-.72, .86, *sorted((s * .83, s * 1.06)), .56, .86, True, .01)          # long box above the step
        for x in (.60, .05, -.48): m.box(x - .012, x + .012, *sorted((s * .84, s * 1.068)), .555, .87)
        m.box(-.70, 1.10, *sorted((s * .86, s * 1.10)), .47, .50)
    with m.both():
        arch(m, XF, R + .02, R + .13, .60, 1.12, -6, 142, 8, .06, [(1.25, .58), (1.10, .50)])
        g = [(-.62, .55), (-.66, .78), (-.80, .96), (-1.05, 1.04), (-2.20, 1.04), (-2.50, .96), (-2.66, .78), (-2.72, .52)]
        for (xa, za), (xb, zb) in zip(g, g[1:]):
            with m.core(2): m.quad((xb, .70, zb), (xa, .70, za), (xa, 1.11, za), (xb, 1.11, zb))
            m.quad((xb, 1.11, zb), (xa, 1.11, za), (xa, 1.115, za - .06), (xb, 1.115, zb - .06)); m.quad((xa, .70, za - .02), (xb, .70, zb - .02), (xb, 1.11, zb - .02), (xa, 1.11, za - .02))
        for x in (XF, X1, X2):
            with m.at((x, 0, R)): m.cyl(.055, .20, .82, 6, 'y')
    with m.frame((2.612, 0, 1.12), (0, 1, 0), (.42, 0, .22)):                         # shutters before the radiator
        for i in range(5): m.box(-.29, .29, -.20 + .085 * i, -.135 + .085 * i, 0, .035, False, .012)
    with m.frame((1.72, 0, 1.385), (-1.55, 0, .13), (.13, 0, 1.55)):
        for y in (.20, -.20): m.panel(-.50, .55, y - .17, y + .17, .014); m.handle(.2, y); m.handle(-.3, y)
    with m.frame((.46, 0, 1.61), (0, 1, 0), (.24, 0, .32)):                           # driver's flap left, bow machine gun right
        m.box(.10, .56, -.13, .13, 0, .03, False, .01); m.box(.22, .44, -.03, .04, .03, .055, False, .008); m.hinge(.2, .14, .1, .016); m.hinge(.46, .14, .1, .016)
        with m.of('dark'), m.drawn(): m.box(.26, .40, .0, .016, .055, .059)
        with m.at((-.30, .0, 0)): m.disc(.17, .03, 14); m.dome(.12, .10, 12, 3, .02)
    with m.at((.52, -.30, 1.62)): m.lathe([(.045, .02), (.045, .34), (.02, .35), (.018, .48), (0, .48)], 8, 'x')
    with m.frame((-2.48, 0, 1.30), (0, -1, 0), (-.87, 0, .60)):                       # the slanting stern: rear driver's flap, spare wheel's place
        m.box(-.24, .24, .16, .42, 0, .03, False, .01); m.hinge(-.1, .43, .1, .016); m.hinge(.1, .43, .1, .016); m.panel(-.42, .42, -.46, .08, .015); m.handle(0, -.1)
        with m.of('dark'), m.drawn(): m.box(-.08, .08, .28, .30, .03, .034)
    with m.at((-1.98, 0, 1.725)): m.box(-.20, .30, -.45, .45, 0, .10, False, .05)
    for y in (.52, -.52): headlamp(m, 2.55, y, 1.02, .115, (2.45, y * .7, .90))
    with m.core(1): m.box(2.72, 2.79, -.80, .80, .56, .66)
    for y in (.30, -.30): shackle(m, y, .72, 2.72); shackle(m, y, .78, -2.80, -1)
    with m.at((-1.62, .90, 1.05)): m.shovel(.1, .02, .95); box(m, -.75, -.25, -.12, .14, .17, 2)
    with m.at((-1.62, -.90, 1.05)): tarp(m, .05, 0, .9, .085); m.crowbar(.5, .14, 1.1)
    rope(m, [(-2.62, .38, 1.02), (-2.74, .1, .92), (-2.66, -.38, 1.0)], .014)
    pipe(m, [(.9, -.55, .50), (-1.4, -.58, .52), (-2.60, -.60, .58)], .035, 6)
    m.mark('fittings')
    wheels(M, lambda q: tyre(q, R, .20, .58, 16, disc='deep'), [(1, XF, R), (2, X1, R), (3, X2, R)], .90)
    cx, zb, zr = -.98, 1.735, 2.24
    t = M.part('turret', (cx, 0, zb), 'hull')
    lo = [(.66, .34), (.52, .50), (.22, .64), (-.12, .67), (-.42, .56), (-.62, .34), (-.68, .12)]; up = [(.50, .27), (.40, .385), (.17, .48), (-.10, .50), (-.33, .42), (-.48, .26), (-.53, .10)]
    ring_ = lambda h, z: [(x, y, z) for x, y in h]
    with t.at((cx, 0, 0)):
        t.lathe([(.66, zb - .02), (.66, zb + .02)], 20, caps=False)
        casting(t, [ring_(lo, zb + .015), ring_(between(lo, up, .97), zr - .012), ring_(up, zr)], smooth=False)
        for s in (1, -1):
            for i, n in ((2, (.35, s, .3)), (4, (-.4, s, .3))): t.rivets((lo[i][0], lo[i][1] * s, zb + .06), (up[i][0] * 1.02, up[i][1] * s * 1.02, zr - .05), n, .07, .035)
            with t.frame((.04, s * .575, 2.04), (1, 0, 0), (-.06, s, .32)): t.box(-.10, .10, -.045, .045, 0, .03, False, .008)
        with t.at((0, 0, zr)):
            o = [(.20, .04), (.20, .36), (-.24, .36), (-.24, .04)]; opening(t, o, .006); lid(t, [(x + .0, y) for x, y in o], -.24, -112, .025, None); t.panel(-.24, .20, -.36, -.03, .028); t.handle(-.02, -.2)
            with t.at((.33, .16, 0)): periscope(t, .11, .05)
            with t.at((-.36, -.12, 0)): vent(t, .09, .05)
    tx, tz = cx + .50, 1.99
    g = M.part('gun', (tx, 0, tz), 'turret', arc=[-8, 25])
    with g.at((tx, 0, tz)):
        g.box(.0, .20, -.30, .24, -.16, .17, True, .03); g.lathe([(.10, .19), (.10, .30), (.075, .33), (.075, .50), (.055, .52)], 10, 'x', caps=False)
        with g.at((.18, -.21, .02)): g.lathe([(.035, 0), (.035, .30), (.016, .31), (.016, .44), (0, .44)], 8, 'x')
        g.far_tube((.15, 0, 0), (.55, 0, 0), .10, .08)
    b = M.part('barrel', (tx, 0, tz), 'gun', recoil=.25)
    with b.at((tx, 0, tz)): barrel(b, [(.40, .045), (.85, .038), (1.45, .030), (1.52, .036)], .0185, 9)
    M.place('muzzle', (tx + 1.53, 0, tz), 'gun'); M.place('muzzle_mg', (tx + .64, -.21, tz + .02), 'gun'); M.place('muzzle_hull', (1.02, -.30, 1.62)); M.place('hatch_commander', (cx - .02, .20, zr + .01), 'turret')
    M.place('exhaust', (-2.62, -.60, .58), turn=math.pi); M.place('hitch', (-2.86, 0, .75), turn=math.pi); M.place('smoke', (1.9, 0, 1.4))
    M.most = {('hull', 2): 255, ('hull', 3): 34, ('turret', 3): 20, ('wheel', 3): 4}


def csaba(M):
    m = M.part('hull'); R = .47; XF, XR = 1.36, -1.42; w = .95
    stations(m, [(2.16, [(.40, .60), (.52, .98), (.42, 1.10)]), (1.02, [(.46, .52), (.80, 1.26), (.60, 1.44)]), (.62, [(.46, .52), (w, 1.27), (.62, 1.58)]), (-.58, [(.46, .52), (w, 1.27), (.62, 1.58)]), (-1.00, [(.46, .52), (.74, 1.26), (.56, 1.46)]), (-2.26, [(.40, .60), (.55, 1.04), (.44, 1.14)])], .08)
    m.mark('body')
    with m.frame((.86, 0, 1.515), (0, 1, 0), (.14, 0, .40)):                          # the front driver looks out of a hood
        m.hexa([(-.30, -.20, 0), (.30, -.20, 0), (.30, .14, 0), (-.30, .14, 0)], [(-.26, -.13, .13), (.26, -.13, .13), (.26, .12, .13), (-.26, .12, .13)], False)
    for y in (-.13, .13):
        with m.frame((1.035, y, 1.515), (0, 1, 0), (.9, 0, .55)), m.of('dark'), m.drawn(): m.box(-.08, .08, -.015, .015, .0, .012)
    with m.frame((1.55, 0, 1.275), (-1.14, 0, .34), (.34, 0, 1.14)): m.panel(-.40, .36, -.40, .40, .014); m.handle(-.1, 0, rz=90); m.hinge(.37, .2, .1, .014, 90); m.hinge(.37, -.2, .1, .014, 90)
    with m.frame((-1.62, 0, 1.31), (-1.26, 0, -.32), (-.32, 0, 1.26)):                # engine cover with its slats
        m.box(-.38, .42, -.38, .38, 0, .02, False, .008); m.grille(-.33, .20, -.34, .34, 12, .02, .018); m.handle(.32, 0, rz=90)
    with m.frame((-.86, 0, 1.52), (0, -1, 0), (-.14, 0, .42)): m.hexa([(-.24, -.16, 0), (.24, -.16, 0), (.24, .12, 0), (-.24, .12, 0)], [(-.20, -.10, .11), (.20, -.10, .11), (.20, .10, .11), (-.20, .10, .11)], False)
    for s in (1, -1):
        with m.frame((.02, s * .72, .93), (1, 0, 0), (0, s * .75, -.49)): m.panel(-.34, .34, -.36, .30, .018); m.handle(-.24, -.05, rz=90); m.hinge(.35, -.2, .11, .016, 90); m.hinge(.35, .2, .11, .016, 90)
        with m.frame((.02, s * .79, 1.425), (1, 0, 0), (0, s * .31, .33)): m.panel(-.52, .52, -.14, .16, .014); m.box(-.10, .10, -.04, .04, .012, .04, False, .008)
        m.rivets((.60, s * w, 1.255), (-.56, s * w, 1.255), (0, s, 0), .09, .04)
        for q in (1, -1):                                                              # flat mudguards with boxes on them
            x = XF if q > 0 else XR
            with m.core(2): m.hexa([(x - .52, *q0, 1.0) for q0 in ((s * .55,),)] + [(x + .52, s * .50, 1.0), (x + .50, s * 1.04, .99), (x - .52, s * 1.04, .99)] if s > 0 else [(x - .52, -1.04, .99), (x + .50, -1.04, .99), (x + .52, -.50, 1.0), (x - .52, -.55, 1.0)], [(x - .52, .55, 1.03), (x + .52, .50, 1.03), (x + .50, 1.04, 1.02), (x - .52, 1.04, 1.02)] if s > 0 else [(x - .52, -1.04, 1.02), (x + .50, -1.04, 1.02), (x + .52, -.50, 1.03), (x - .52, -.55, 1.03)])
            m.poly([(x + .50 * q, s * .52, 1.03), (x + .50 * q, s * 1.04, 1.02), (x + .72 * q, s * 1.02, .82), (x + .72 * q, s * .52, .84)], flip=(s * q) > 0); m.poly([(x + .50 * q, s * .52, 1.01), (x + .50 * q, s * 1.04, 1.0), (x + .71 * q, s * 1.02, .80), (x + .71 * q, s * .52, .82)], flip=(s * q) < 0)
            with m.at((x, s * .86, 1.028)):
                if q < 0 or s < 0: box(m, -.36, .30, -.14, .14, .17, 2)
                else: m.shovel(-.35, 0, .9)
    for x in (XF, XR):
        with m.at((x, 0, R)): m.cyl(.06, -.80, .80, 7, 'y'); m.lathe([(.05, -.17), (.15, -.06), (.15, .06), (.05, .17)], 8, 'y')
    for y in (.42, -.42): headlamp(m, 2.10, y, 1.16, .095, (2.02, y, 1.06))
    with m.fine():                                                                     # the aerial: a rail on posts round the body
        p = [(1.75, .62, 1.52), (.70, .98, 1.72), (-.70, .98, 1.72), (-1.95, .62, 1.50)]
        for s in (1, -1): m.tube([(x, s * y, z) for x, y, z in p], .014, 4)
        m.tube([(1.75, -.62, 1.52), (1.75, .62, 1.52)], .014, 4); m.tube([(-1.95, -.62, 1.50), (-1.95, .62, 1.50)], .014, 4)
        for x, y, z, y1, z1 in ((1.75, .62, 1.52, .50, 1.18), (.70, .98, 1.72, .80, 1.42), (-.70, .98, 1.72, .80, 1.42), (-1.95, .62, 1.50, .48, 1.16)):
            for s in (1, -1): m.tube([(x, s * y, z), (x, s * y1, z1)], .022, 5)
    with m.frame((-2.27, -.02, .84), (0, -1, 0), (-1, 0, 0)), m.of('white'), m.drawn(): m.poly([(x, y, .006) for x, y in ((-.34, -.10), (-.08, -.10), (-.08, .12), (-.34, .12))])
    for y in (.25, -.25): shackle(m, y, .74, 2.16); shackle(m, y, .72, -2.26, -1)
    tarp(m, -1.18, 0, .8, .07, 'y', z=1.40); rope(m, [(2.05, .30, 1.10), (1.9, 0, 1.17), (2.05, -.30, 1.10)], .013)
    pipe(m, [(-1.3, -.50, .60), (-1.9, -.62, .62), (-2.34, -.62, .62)], .035, 6)
    m.mark('fittings')
    wheels(M, lambda q: tyre(q, R, .22, .54, 16, disc='dish', bolts=8), [(1, XF, R), (2, XR, R)], .84)
    cx, zb, zr = .02, 1.59, 2.19
    t = M.part('turret', (cx, 0, zb), 'hull')
    lo = [(.66, .30), (.40, .60), (-.42, .60), (-.74, .34)]; up = [(.46, .24), (.27, .42), (-.32, .42), (-.54, .26)]
    ring_ = lambda h, z: [(x, y, z) for x, y in h]
    with t.at((cx, 0, 0)):
        t.lathe([(.60, zb - .02), (.60, zb + .02)], 18, caps=False)
        with t.of(rivet=.08): casting(t, [ring_(lo, zb + .015), ring_(up, zr)], smooth=False)
        for s in (1, -1):
            with t.frame((-.02, s * .505, 1.90), (1, 0, 0), (0, s, .30)):
                for x in (.16, -.22):
                    with t.at((x, 0, 0)):
                        t.disc(.095, .02, 12)
                        with t.of('dark'), t.drawn(): t.box(-.06, .06, -.018, .018, .02, .024)
        with t.frame((-.645, 0, 1.88), (0, -1, 0), (-1, 0, .33)): t.box(-.20, .20, -.17, .17, 0, .025, False, .008); t.handle(0, .02)
        with t.at((0, 0, zr)):
            o = [(.16, -.26), (.16, .26), (-.30, .26), (-.30, -.26)]; opening(t, o, .006)
            for s in (1, -1): lid(t, [(-.31, *sorted((s * .005, s * .27))[:1]), (.17, sorted((s * .005, s * .27))[0]), (.17, sorted((s * .005, s * .27))[1]), (-.31, sorted((s * .005, s * .27))[1])], s * .28, -112 * s, .022, None, 'x')
            with t.at((.30, -.14, 0)): periscope(t, .10, .05)
    tx, tz = cx + .50, 1.88
    g = M.part('gun', (tx, 0, tz), 'turret', arc=[-10, 30])
    with g.at((tx, 0, tz)):
        g.box(-.02, .12, -.25, .22, -.15, .15, True, .03); g.lathe([(.055, .11), (.055, .20), (.035, .22)], 9, 'x', caps=False)
        with g.at((.10, -.16, .0)): g.lathe([(.032, 0), (.032, .26), (.015, .27), (.015, .38), (0, .38)], 8, 'x')
        g.far_tube((.10, 0, 0), (1.18, 0, 0), .035, .025)
    b = M.part('barrel', (tx, 0, tz), 'gun', recoil=.12)
    with b.at((tx, 0, tz)), b.of('steel'): barrel(b, [(.18, .028), (.55, .024), (1.08, .019), (1.09, .028), (1.20, .028)], .010, 8)
    M.place('muzzle', (tx + 1.21, 0, tz), 'gun'); M.place('muzzle_mg', (tx + .49, -.16, tz), 'gun'); M.place('hatch_commander', (cx - .07, 0, zr + .01), 'turret')
    M.place('exhaust', (-2.34, -.62, .62), turn=math.pi); M.place('hitch', (-2.32, 0, .72), turn=math.pi); M.place('smoke', (-1.6, 0, 1.35))


def oa30(M):
    """a tall plated body on Tatra's light six-wheeled lorry: short sloping bonnet over an air-cooled engine, broad round mudguards"""
    m = M.part('hull'); R = .385; XF, X1, X2 = 1.34, -.62, -1.44
    stations(m, [(1.94, [(.30, .50), (.33, .74)]), (1.02, [(.50, .44), (.52, 1.10)]), (.92, [(.60, .44), (.62, 1.14)]), (.62, [(.69, .44), (.63, 1.47)]), (-1.36, [(.69, .44), (.63, 1.47)]), (-1.88, [(.56, .56), (.47, 1.32)])], .085)
    m.mark('body')
    with m.frame((.77, 0, 1.305), (0, 1, 0), (.33, 0, .30)):                          # driver right, gunner left; y runs up
        m.box(-.42, -.10, -.07, .09, 0, .03, False, .01); m.hinge(-.26, .10, .12, .018)
        with m.of('dark'), m.drawn(): m.box(-.37, -.15, -.02, .03, .03, .034)
        with m.at((.28, -.01, 0)): m.disc(.13, .02, 12); m.dome(.085, .07, 10, 2, .012)
    with m.at((.83, .28, 1.33)): mg(m, .40, .013, .020)
    with m.frame((1.48, 0, .927), (-.92, 0, .36), (.36, 0, .92)): m.panel(-.36, .40, -.30, .30, .014); m.handle(-.2, 0); m.hinge(.41, .2, .1, .014, 90); m.hinge(.41, -.2, .1, .014, 90); m.rivets((-.40, -.33, 0), (.40, -.46, 0), (0, 0, 1), .08, .03); m.rivets((-.40, .33, 0), (.40, .46, 0), (0, 0, 1), .08, .03)
    with m.frame((1.94, 0, .62), (0, 1, 0), (1, 0, 0)): m.disc(.06, .035, 9)
    for s in (1, -1):
        for i in range(4):                                                             # gills of the engine
            with m.frame((1.45 - .11 * i, s * (.42 + .022 * i), .72), (1, -s * .21, 0), (.21, s, 0)): m.box(-.03, .03, -.12, .12, 0, .02, False, .008)
        for x in (.60, -.28, -1.34): m.rivets((x, s * .688, .50), (x, s * .638, 1.42), (0, s, .06), .09, .035)
        with m.frame((.18, s * .665, 1.22), (1, 0, 0), (0, s, .06)): m.box(-.07, .07, -.03, .03, 0, .03, False, .008)
        with m.frame((-.75, s * .665, 1.22), (1, 0, 0), (0, s, .06)): m.box(-.07, .07, -.03, .03, 0, .03, False, .008)
        headlamp(m, 1.02, s * .56, .98, .07, (.98, s * .53, .92))
    with m.both():
        arch(m, XF, R + .01, R + .12, .34, .77, 6, 150, 8, .07, [(.86, .50), (.70, .44)])
        g = [(-.10, .48), (-.16, .70), (-.32, .86), (-.60, .92), (-1.46, .92), (-1.76, .84), (-1.92, .64), (-1.95, .48)]
        for (xa, za), (xb, zb) in zip(g, g[1:]):
            with m.core(2): m.quad((xb, .56, zb), (xa, .56, za), (xa, .77, za), (xb, .77, zb))
            m.quad((xb, .77, zb), (xa, .77, za), (xa, .775, za - .05), (xb, .775, zb - .05)); m.quad((xa, .56, za - .02), (xb, .56, zb - .02), (xb, .77, zb - .02), (xa, .77, za - .02))
        m.box(-.10, .74, .60, .76, .42, .45)
        for x in (XF, X1, X2):
            with m.at((x, 0, R)): m.cyl(.045, .12, .60, 6, 'y')
    m.tube([(1.5, 0, .40), (-1.6, 0, .40)], .07, 7)                                     # the backbone tube
    with m.frame((-1.882, 0, .95), (0, -1, 0), (-1, 0, 0)): m.panel(-.30, .30, -.33, .32, .02); m.handle(.18, 0, rz=90); m.hinge(-.31, .2, .11, .016, 90); m.hinge(-.31, -.22, .11, .016, 90)      # the door is behind
    with m.fine(): m.tube([(.55, .46, 1.47), (.55, .46, 1.54), (.62, 0, 1.55), (.55, -.46, 1.54), (.55, -.46, 1.47)], .012, 4)                   # rail before the turret
    m.box(1.99, 2.04, -.62, .62, .44, .53)
    for y in (.3, -.3): m.box(1.86, 2.0, y - .025, y + .025, .45, .52)
    with m.frame((2.042, -.42, .485), (0, 1, 0), (1, 0, 0)), m.of('white'), m.drawn(): m.poly([(x, y, .004) for x, y in ((-.14, -.04), (.14, -.04), (.14, .04), (-.14, .04))])
    with m.at((-1.05, .665, .925)): box(m, -.28, .28, -.08, .09, .14, 2)
    with m.at((-1.05, -.665, .925)): m.shovel(-.1, .0, .8)
    tarp(m, -1.12, 0, .8, .08, 'y', z=1.47); pipe(m, [(.6, -.40, .40), (-1.2, -.44, .40), (-1.98, -.46, .42)], .026, 6)
    with m.at((-1.92, 0, .60)): hook(m, .9)
    m.mark('fittings')
    wheels(M, lambda q: tyre(q, R, .15, .66, 16, disc='flat', bolts=5), [(1, XF, R), (2, X1, R), (3, X2, R)], .655)
    cx, zb, zr = -.30, 1.475, 1.97
    t = M.part('turret', (cx, 0, zb), 'hull')
    with t.at((cx, 0, 0)):
        with t.core(): t.lathe([(.53, zb), (.53, zb + .03), (.445, zr - .02), (.42, zr), (0, zr + .012)], 18)
        for a in (30, 90, 150, 210, 270, 330): q = math.radians(a); t.rivets((.525 * math.cos(q), .525 * math.sin(q), zb + .06), (.452 * math.cos(q), .452 * math.sin(q), zr - .05), (math.cos(q), math.sin(q), .17), .08, .03)
        for a in (-28, 28, 100, -100, 180):
            q = math.radians(a)
            with t.frame((.482 * math.cos(q), .482 * math.sin(q), 1.79), (-math.sin(q), math.cos(q), 0), (math.cos(q), math.sin(q), .17)):
                t.box(-.075, .075, -.03, .03, 0, .02, False, .006)
                with t.of('dark'), t.drawn(): t.box(-.05, .05, -.008, .008, .02, .024)
        with t.at((-.04, 0, zr + .010)): o = [(x * .30, y * .30) for x, y in circle(1.0, 14)]; opening(t, [(x * .9, y * .9) for x, y in o]); lid(t, o, -.31, -78, .02, more=lambda h: h.handle(.15, 0, rz=90))
        for s in (1, -1):                                                              # Slovakia's double cross
            q = math.radians(62 * s)
            with t.frame((.492 * math.cos(q), .492 * math.sin(q), 1.70), (-math.sin(q), math.cos(q), 0), (math.cos(q), math.sin(q), .17)), t.of('white'), t.drawn():
                for x0, x1, y0, y1 in ((-.018, .018, -.115, .125), (-.065, .065, -.045, -.010), (-.050, .050, .045, .078)): t.poly([(x0, y0, .012), (x1, y0, .012), (x1, y1, .012), (x0, y1, .012)])
    tx, tz = cx + .47, 1.70
    with t.frame((cx + .487, 0, tz), (0, 1, 0), (1, 0, .17)): t.disc(.125, .025, 12, .01)
    g = M.part('gun', (tx, 0, tz), 'turret', arc=[-10, 40])
    with g.at((tx, 0, tz)):
        with g.core(2): g.lathe([(.095, .03), (.08, .075), (.04, .10), (0, .105)], 11, 'x', caps=False)
        with g.at((.08, 0, 0)): mg(g, .46, .012, .019)
        with g.of('steel'): g.box(.06, .10, -.012, .012, .02, .16)                       # its magazine stands up
        g.far_tube((.06, 0, 0), (.54, 0, 0), .03, .02)
    M.place('muzzle', (tx + .55, 0, tz), 'gun'); M.place('muzzle_mg', (tx + .55, 0, tz), 'gun'); M.place('muzzle_hull', (1.24, .28, 1.33)); M.place('hatch_commander', (cx - .04, 0, zr + .015), 'turret')
    M.place('exhaust', (-1.98, -.46, .42), turn=math.pi); M.place('hitch', (-1.98, 0, .60), turn=math.pi); M.place('smoke', (1.5, 0, 1.0))
    M.most = {('hull', 2): 235, ('hull', 3): 40, ('turret', 3): 18, ('wheel', 3): 4}


def make(kind='Landsverk'):
    M = Model(kind, mats.common({'paint': mats.paint(DUTCH, wear=.35, dust=.5, mud_top=.8) if kind == 'Landsverk' else mats.camo(HUNGARY, seed=171.0 if kind == 'Csaba' else 191.0, size=1.0, share=[.30, .24], wear=.35, dust=.5, mud_top=.7)}))
    {'Landsverk': landsverk, 'Csaba': csaba, 'OA30': oa30}[kind](M)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 5.4)

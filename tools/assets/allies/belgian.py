"""Belgian T-13 B3 (47 mm gun in an open-backed turret on a Vickers-Carden-Loyd tractor) and T-15, light tank of the cavalry.
Run: tools/assets/blender tools/assets/allies/belgian.py [T15]

T-13: 3.65 x 1.87 x 1.84; T-15: 3.63 x 1.89 x 1.90                                   en.wikipedia
places of everything: measured, +-2 cm, on the drawings of both by M. C. Bell in scale 1:76 shown there; the look of the T-13 also from the
photograph of one taken in 1940, that of the T-15 from the king's review of 1940 (the same pages)
guessed: the inside of the T-13's turret, small fittings; paint: plain khaki green, the tone is ours
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; import mats, sheet

KHAKI = (.40, .395, .275)


def running(M, W, zw, rw, sprocket, idler, rollers, y, width, pitch=.09):
    (sx, sz, sr), (ix, iz, ir) = sprocket, idler
    path = belt([(ix, iz, ir)] + [(x, z, r + .005) for x, z, r in rollers[::-1]] + [(sx, sz, sr)] + [(x, zw, rw + .01) for x in W])
    tracks(M, path, y, width, pitch, thick=.03, horn=.05)
    def road(q):
        with q.of('rubber'): q.lathe([(rw - .01, -.07), (rw, -.055), (rw, .055), (rw - .01, .07), (rw - .05, .07)], 14, 'y', caps=False)
        ring(q, rw - .075, rw - .048, -.03, .062, 14); spokes(q, .04, rw - .065, .015, .045, 6, .075, .06, back=True); q.lathe([(.055, -.06), (.055, .075), (0, .08)], 8, 'y', caps=False)
    wheels(M, road, [(i + 1, x, zw) for i, x in enumerate(W)], y)
    wheels(M, lambda q: road_wheel(q, rollers[0][2], .13, .03, dish=.015, hub=.4, hub_out=.02, n=9), [(5 + i, x, z) for i, (x, z, r) in enumerate(rollers)], y)
    wheels(M, lambda q: idler_or_sprocket(q, sr - .01, .15, .05, .12, .04, 6, 16, tooth=16, tooth_out=.035, plate=True), [(7, sx, sz)], y)
    wheels(M, lambda q: idler_or_sprocket(q, ir - .01, .14, .04, .06, .03, 6, 14, spoke=(.07, .055)), [(8, ix, iz)], y)


def bogies(m, W, zw, y, w, coil):
    """two wheels on two arms about one axle, a spring between them"""
    with m.both():
        for k, (a, b) in enumerate((W[:2], W[2:])):
            f = 1 if k == 0 else -1; p = (a + b) / 2; far, near = (a, b) if f > 0 else (b, a)
            with m.at((p, 0, zw + .04)): m.lathe([(.065, w), (.065, y + .10), (0, y + .10)], 8, 'y', caps=False)
            def arm(p0, p1, h0, h1):
                d = V((p1[0] - p0[0], 0, p1[1] - p0[1])).normalized(); u, v = -d.z, d.x
                m.prism([(p0[0] - u * h0, p0[1] - v * h0), (p1[0] - u * h1, p1[1] - v * h1), (p1[0] + u * h1, p1[1] + v * h1), (p0[0] + u * h0, p0[1] + v * h0)], y + .085, y + .115, (False, True))
            arm(*(((p - .03 * f, zw + .05), (far, zw)) if f < 0 else ((far, zw), (p - .03 * f, zw + .05))), .035, .035); arm(*(((near, zw), (p + .10 * f, zw + .22)) if f < 0 else ((p + .10 * f, zw + .22), (near, zw))), .04, .04)
            A, B = V((far - .02 * f, y + .10, zw + .10)), V((p + .12 * f, y + .10, zw + .21)) if coil else V((near, y + .10, zw + .09)); n = 5
            with m.of('steel'):
                if coil: m.tube([A.lerp(B, i / (2 * n)) for i in range(2 * n + 1)], [.045 if i % 2 else .030 for i in range(2 * n + 1)], 5)
                else: m.tube([V((far - .20 * f, y + .10, zw + .16)), V((p + .02 * f, y + .10, zw + .13)), V((near + .06 * f, y + .10, zw + .08))], [.05, .04, .02], 4)


def t13(M):
    m = M.part('hull'); w = .60
    low = [(-1.60, .30), (1.55, .28), (1.76, .38), (1.83, .68), (.92, .95), (-1.60, .95), (-1.66, .60)]
    with m.core(): m.shell(low, w, {2: .09, 3: .11, 6: .1}, skip=(4,))
    lo = [(-1.60, -.91), (.92, -.91), (.92, .91), (-1.60, .91)]; hi = [(-1.57, -.905), (.81, -.905), (.81, .905), (-1.57, .905)]
    with m.core(), m.of(rivet=0): m.hexa([(x, y, .84) for x, y in lo], [(x, y, 1.37) for x, y in hi], True)
    m.box(-1.59, .83, -.925, .925, 1.355, 1.385, True, .006)
    for s in (1, -1):
        for x in (.85, .32, -.33, -.58, -1.55): m.rivets((x, s * .912, .88), (x - (.05 if x > .8 else 0), s * .908, 1.31), (0, s, 0), .09, .04)
        m.rivets((.80, s * .912, .87), (-1.5, s * .912, .87), (0, s, 0), .11, .04)
    m.mark('body')
    n = (.53, 0, .11)
    with m.frame((.865, .17, 1.11), (0, 1, 0), n):                       # the driver's flap, left of the middle, with its slit; y runs up
        m.box(-.34, .28, -.18, .25, 0, .02, False, .008); m.box(-.10, .10, -.12, -.02, .02, .05, False, .01)
        with m.of('dark'), m.drawn(): m.box(-.07, .07, -.08, -.06, .05, .054)
        for x in (-.2, .16): m.hinge(x, .255, .09, .015)
    for y in (.70, -.70): headlamp(m, .95, y, 1.15, .095, (.88, y, 1.10))
    with m.frame((1.83, 0, .68), (-.91, 0, .27), (.27, 0, .91)): m.panel(.06, .86, -.55, .55, .012); m.box(.62, .66, .0, .56, .012, .05, False); m.handle(.35, .2); m.handle(.35, -.2)
    with m.frame((1.80, -.02, .52), (0, 1, 0), (.95, 0, -.22)), m.of('white'), m.drawn(): m.poly([(x, y, .006) for x, y in ((-.19, -.045), (.19, -.045), (.19, .045), (-.19, .045))])
    for y in (.48, -.48): shackle(m, y, .62, 1.80)
    with m.at((0, 0, 1.385)):                                            # roof: flaps, lids of the engine, caps, a crank
        m.panel(.46, .80, .10, .56, .015); m.panel(.46, .80, -.35, .06, .015); m.panel(-1.25, -.98, .62, .88, .015); m.panel(-1.25, -.98, -.88, -.62, .015); m.panel(-1.25, -.90, -.58, .58, .012)
        for y in (.36, -.36):
            with m.at((-1.43, y, 0)): m.cyl(.055, 0, .035, 9)
        with m.of('steel'), m.fine(): m.tube([(-1.33, -.80, .03), (-1.33, -.55, .03), (-1.33, -.55, .05), (-1.33, .52, .05)], .018, 4)
        tarp(m, -1.08, 0, 1.0, .075, 'y', z=.012)
    line = [(1.86, .69), (1.80, .76), (1.68, .84), (1.52, .885), (.90, .89)]
    with m.both(): fender(m, line, .60, .895, lip=.04); fender(m, [(-1.58, .82), (-1.70, .74), (-1.76, .60)], .60, .89, lip=.03)
    with m.frame((0, .912, 1.10), (1, 0, 0), (0, 1, 0)):                  # tools on the left side
        m.shovel(-.10, 0, .95, 188); m.crowbar(-.55, .10, .8)
        with m.of('wood'), m.fine(): m.tube([(-.5, -.05, .03), (-1.40, -.05, .03)], .018, 4)
        m.box(-.49, -.41, -.02, .16, .0, .07)
    with m.at((-1.69, 0, .98)), m.of('rust'): m.lathe([(.05, -.32), (.09, -.30), (.09, .42), (.05, .44)], 9, 'y')
    pipe(m, [(-1.60, -.60, 1.02), (-1.68, -.56, 1.0), (-1.69, -.44, .98)], .035, 5, False); pipe(m, [(-1.69, .43, .98), (-1.70, .56, .92), (-1.74, .66, .86)], .035, 6)
    for y in (.30, -.20): m.box(-1.68, -1.58, y - .02, y + .02, .86, .94)
    with m.at((-1.66, 0, .66)): hook(m, 1.3)
    rope(m, [(-1.60, .5, 1.25), (-1.63, .1, 1.12), (-1.62, -.45, 1.25)], .013)
    with m.both():
        for x in (.63, -.53): m.prism([(x - .14, .90), (x + .14, .90), (x + .05, .66), (x - .05, .66)], .88, .905, (False, True))
    m.mark('fittings'); W = [.97, .32, -.21, -.85]; bogies(m, W, .32, .76, w, False)
    running(M, W, .30, .235, (1.52, .51, .29), (-1.38, .50, .25), [(.63, .665, .115), (-.53, .665, .115)], .76, .24, .10)
    # the turret: a round shield open behind, its front cut off sloping, the roof lifting towards the rear
    cx, cy, zb, r = -.24, .15, 1.385, .68; t = M.part('turret', (cx, cy, zb), 'hull'); cut = lambda x: min(1.875, 1.44 + (.45 - x) * 1.045)
    with t.at((cx, cy, 0)):
        t.lathe([(.69, zb), (.69, zb + .03), (.66, zb + .03)], 24, caps=False)
        with t.of('dark'): t.poly([(x, y, zb + .012) for x, y in circle(.66, 16)])
        A = [math.radians(a) for a in (0, 14, 28, 42, 55, 66, 78, 92, 108, 122)]
        with t.core():
            for s in (1, -1):
                p = [(r * math.cos(a), s * r * math.sin(a), cut(cx + r * math.cos(a))) for a in A]
                for a, b in zip(p, p[1:]):
                    t.poly([(a[0], a[1], zb + .01), (b[0], b[1], zb + .01), b, a], flip=s < 0)
                    q = .97; t.poly([(a[0] * q, a[1] * q, zb + .01), (b[0] * q, b[1] * q, zb + .01), (b[0] * q, b[1] * q, b[2]), (a[0] * q, a[1] * q, a[2])], flip=s > 0)
                e = p[-1]; t.poly([(e[0], e[1], zb + .01), (e[0] * .97, e[1] * .97, zb + .01), (e[0] * .97, e[1] * .97, e[2]), e], flip=s < 0)
            f = [(r * math.cos(a), r * math.sin(a), cut(cx + r * math.cos(a))) for a in A if cut(cx + r * math.cos(a)) < 1.87]; x1 = .03 - cx; y1 = math.sqrt(r * r - x1 * x1); f.append((x1, y1, 1.875))
            for a, b in zip(f, f[1:]): t.poly([(a[0], -a[1], a[2]), (a[0], a[1], a[2]), b, (b[0], -b[1], b[2])] if a[1] > 0 else [a, b, (b[0], -b[1], b[2])])
            R = [(x1, y1), (-.02, .665), (-.22, .635), (-.33, .585)]                # the lifted roof with its rim, seen from both sides
            up = lambda x: 1.876 + (x1 - x) * .30
            for a, b in zip(R, R[1:]):
                t.quad((a[0], -a[1], up(a[0])), (a[0], a[1], up(a[0])), (b[0], b[1], up(b[0])), (b[0], -b[1], up(b[0]))); t.quad((b[0], -b[1], up(b[0]) - .02), (b[0], b[1], up(b[0]) - .02), (a[0], a[1], up(a[0]) - .02), (a[0], -a[1], up(a[0]) - .02))
                for s in (1, -1): t.poly([(a[0], s * a[1], 1.85), (b[0], s * b[1], 1.85), (b[0], s * b[1], up(b[0])), (a[0], s * a[1], up(a[0]))], flip=s < 0); t.poly([(a[0], s * a[1] * .98, 1.85), (b[0], s * b[1] * .98, 1.85), (b[0], s * b[1] * .98, up(b[0])), (a[0], s * a[1] * .98, up(a[0]))], flip=s > 0)
            (x, y), z = R[-1], up(R[-1][0])                              # its rear edge
            t.poly([(x, y, z), (x, -y, z), (x, -y, z - .02), (x, y, z - .02)], flip=True)
            for s in (1, -1): t.poly([(x, s * y, 1.85), (x, s * y * .98, 1.85), (x, s * y * .98, z), (x, s * y, z)], flip=s > 0)
        for a in (28, 55, 78, 108):
            for s in (1, -1): x, y = r * math.cos(math.radians(a)), s * r * math.sin(math.radians(a)); t.rivets((x, y, zb + .05), (x, y, cut(cx + x) - .03), (x, y, 0), .08, .035)
        k = V((-.42, 0, .44)).normalized(); nn = (.44, 0, .42)
        with t.frame((.45 - cx, 0, 1.44), k, nn):                       # sight flaps on the slope; x runs up it, y to the right of the tank
            t.panel(.16, .42, -.46, -.20, .02); t.panel(.18, .42, .20, .44, .02); t.hinge(.43, -.33, .1, .014, 90); t.hinge(.43, .32, .1, .014, 90)
            t.rivets((.56, -.42, 0), (.56, .42, 0), (0, 0, 1), .09, .04)
        # what one sees from behind: breech, seat, shells along the wall
        with t.of('steel'): t.box(-.10, .30, -.07, .07, 1.56, 1.72)
        with t.of('leather'): t.box(-.30, -.05, .22, .46, 1.46, 1.51)
        with t.of('wood'): t.box(-.10, .25, -.60, -.36, 1.40, 1.62, False)
    tx, tz = .20, 1.64
    g = M.part('gun', (tx, cy, tz), 'turret', arc=[-8, 20])
    with g.at((tx, cy, tz)):
        with g.core(2): g.prism([(-.02, -.02), (.02, -.19), (.23, -.19), (.23, .15), (.10, .21), (-.02, .21)], -.085, .085)
        g.lathe([(.075, .22), (.075, .27), (.06, .28)], 10, 'x', caps=False)
    b = M.part('barrel', (tx, cy, tz), 'gun', recoil=.3)
    with b.at((tx, cy, tz)): barrel(b, [(.24, .052), (.62, .044), (.66, .047), (.73, .056)], .0235, 10)
    M.place('muzzle', (tx + .74, cy, tz), 'gun'); M.place('muzzle_mg', (tx + .74, cy, tz), 'gun'); M.place('hatch_commander', (cx - .52, cy, 1.56), 'turret')      # no hatch: he stands in the open back
    M.place('exhaust', (-1.74, .66, .86), turn=math.pi); M.place('hitch', (-1.76, 0, .66), turn=math.pi); M.place('smoke', (-1.2, 0, 1.4))


def t15(M):
    m = M.part('hull'); w = .60
    side = [(-1.50, .30), (1.50, .28), (1.70, .38), (1.74, .70), (1.20, .915), (.20, 1.24), (-1.0, 1.24), (-1.24, .92), (-1.50, .90), (-1.56, .55)]
    with m.core(): m.shell(side, w, {3: .10, 4: .10, 5: .11, 6: .1})
    for s in (1, -1): m.rivets((.18, s * w, .95), (.18, s * w, 1.20), (0, s, 0), .06, .035); m.rivets((-1.02, s * w, .95), (-1.02, s * w, 1.20), (0, s, 0), .06, .035); m.rivets((1.1, s * w, .93), (.25, s * w, 1.20), (0, s, 0), .10, .035)
    with m.core(2):                                                      # the driver's hood, left; the box over the left track
        a, b = -.11, .54; o = [(.80, 1.04), (.74, 1.29), (.55, 1.37), (.42, 1.37), (.18, 1.26), (.18, 1.20)]; m.prism(o, a, b)
        m.hexa([(-.70, .60, .915), (-.13, .60, .915), (-.13, .93, .915), (-.70, .93, .915)], [(-.70, .60, 1.24), (-.13, .60, 1.24), (-.13, .93, 1.215), (-.70, .93, 1.215)], False)
    with m.frame((.77, (a + b) / 2, 1.17), (0, 1, 0), (.25, 0, .06)):
        m.box(-.29, .29, -.10, .10, 0, .015, False, .006); m.box(-.11, .11, -.05, .05, .015, .04, False, .008); m.hinge(-.2, .105, .1, .014); m.hinge(.2, .105, .1, .014)
        with m.of('dark'), m.drawn(): m.box(-.08, .08, -.01, .01, .04, .044)
    with m.frame((-.41, .935, 1.07), (1, 0, 0), (0, 1, 0)): m.panel(-.24, .24, -.10, .10, .012); m.handle(0, 0)
    sl = V((-1.0, 0, .325)).normalized()
    with m.frame((.44, -.35, 1.162), sl, (.325, 0, 1.0)): m.box(-.19, .19, -.20, .20, 0, .025, False, .008); m.grille(-.16, .16, -.17, .17, 8, .025, .02)      # x up the slope
    with m.frame((1.20, 0, .915), (-1, 0, .325), (.325, 0, 1)): m.rivets((.03, -.55, 0), (.03, .55, 0), (0, 0, 1), .10, .035)
    with m.frame((1.74, 0, .70), (-.54, 0, .215), (.215, 0, .54)): m.panel(.05, .50, -.54, -.05, .012); m.handle(.28, -.3)
    with m.frame((-1.12, 0, 1.08), (-.24, 0, -.32), (-.32, 0, .24)): m.panel(-.16, .16, -.5, .5, .012); m.grille(-.13, .13, -.45, -.02, 5, .012, .02)
    for y in (.77, -.77):
        with m.at((1.52, y, .91)): m.box(-.06, .02, -.07, .07, 0, .13, False, .02)
        headlamp(m, 1.57, y, 1.0, .08)
    headlamp(m, .72, -.20, 1.24, .065, (.68, -.20, 1.12))
    line = [(1.80, .74), (1.70, .82), (1.58, .885), (1.42, .91), (-1.55, .90), (-1.70, .85), (-1.85, .76)]
    with m.both(): fender(m, line, .59, .945, lip=.035)
    with m.at((0, -.77, 1.03)), m.of('rust'): m.lathe([(.05, -1.24), (.095, -1.21), (.095, -.48), (.05, -.45)], 9, 'x')
    pipe(m, [(-.02, -.60, 1.10), (-.12, -.74, 1.04), (-.46, -.77, 1.03)], .04, 6, False); pipe(m, [(-1.22, -.77, 1.03), (-1.44, -.77, 1.03)], [.04, .085], 8)
    for x in (-.60, -1.10): m.box(x - .015, x + .015, -.86, -.68, .90, .95)
    with m.at((0, .77, .912)): m.shovel(.30, 0, .9); box(m, -1.35, -.85, -.12, .12, .17, 2)
    with m.at((0, -.77, .912)): m.crowbar(.6, .10, 1.1); tarp(m, .60, -.02, .8, .075)
    with m.frame((1.72, 0, .50), (0, 1, 0), (1, 0, 0)), m.of('white'), m.drawn(): m.poly([(x, y, .006) for x, y in ((-.19, -.045), (.19, -.045), (.19, .045), (-.19, .045))])
    for y in (.45, -.45): shackle(m, y, .56, 1.72); shackle(m, y, .66, -1.54, -1)
    with m.at((-1.56, 0, .62)): hook(m, 1.1)
    rope(m, [(-1.52, .45, .88), (-1.58, .1, .78), (-1.52, -.45, .88)], .013)
    m.mark('hull'); W = [.85, .20, -.38, -1.04]; bogies(m, W, .30, .775, w, True)
    running(M, W, .275, .225, (1.46, .49, .285), (-1.53, .48, .25), [(.52, .67, .10), (-.68, .675, .10)], .775, .25, .075)
    cx, cy, zb, zr = -.24, .20, 1.25, 1.85
    t = M.part('turret', (cx, cy, zb), 'hull')
    with t.at((cx, cy, 0)):
        with t.core(): t.lathe([(.465, zb - .01), (.465, zb + .02), (.358, zr - .01), (.345, zr), (0, zr)], 20)
        t.lathe([(.33, zr), (.33, zr + .025), (.31, zr + .03)], 18, caps=False); o = [(x, y) for x, y in circle(.30, 16)]; opening(t, o, zr + .031)
        half = [(x, y) for x, y in circle(.325, 16) if x <= .001]; 
        with t.at((0, 0, zr + .03)): lid(t, [(x, y) for x, y in circle(.325, 14)], -.33, -112, .02, None)
        for a in (70, 180, 250, 290):
            q = math.radians(a); c_, s_ = math.cos(q), math.sin(q); z = 1.52; rr = .465 - (z - zb) * .178
            with t.frame((rr * c_, rr * s_, z), (-s_, c_, 0), (c_, s_, .18)):
                t.box(-.10, .10, -.12, .12, 0, .02, False, .008)
                with t.of('dark'), t.drawn(): t.disc(.018, .003, 6, z=.02)
        for a in (110, -110): q = math.radians(a); t.rivets((.462 * math.cos(q), .462 * math.sin(q), zb + .04), (.362 * math.cos(q), .362 * math.sin(q), zr - .04), (math.cos(q), math.sin(q), .18), .06, .035)
    tx, gy, tz = .12, .08, 1.52
    with t.frame((.165, gy, 1.52), (0, 1, 0), (1, 0, .18)): t.disc(.265, .03, 18, .01)
    g = M.part('gun', (tx, gy, tz), 'turret', arc=[-10, 30])
    with g.at((tx, gy, tz)):
        with g.core(2): g.lathe([(.22, .06), (.20, .13), (.14, .19), (.09, .21), (0, .215)], 14, 'x', caps=False)
        with g.of('steel'): g.lathe([(.032, .20), (.028, .24), (.024, .80), (.034, .81), (.034, .87), (.012, .87)], 8, 'x', caps=False)
        with g.at((0, .0, -.06)): g.lathe([(.045, .16), (.045, .43), (.02, .44), (.02, .47), (0, .47)], 8, 'x', caps=False)
        g.far_tube((.15, 0, 0), (.87, 0, 0), .04, .035)
    M.place('muzzle', (tx + .88, gy, tz), 'gun'); M.place('muzzle_mg', (tx + .48, gy, tz - .06), 'gun'); M.place('hatch_commander', (cx, cy, zr + .03), 'turret')
    M.place('exhaust', (-1.46, -.77, 1.03), turn=math.pi); M.place('hitch', (-1.62, 0, .62), turn=math.pi); M.place('smoke', (-1.1, 0, 1.1))


def make(kind='T13'):
    M = Model(kind, mats.common({'paint': mats.paint(KHAKI, wear=.4, dust=.55, mud_top=.55)}))
    (t15 if kind == 'T15' else t13)(M)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 3.7)

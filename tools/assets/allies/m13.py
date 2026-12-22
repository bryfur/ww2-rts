"""Fiat-Ansaldo M 13/40 and M 11/39, Italian medium tanks. Run: tools/assets/blender tools/assets/allies/m13.py [M11]

M 13/40: length 4.92, width 2.20, height 2.38; M 11/39: 4.73, 2.18, 2.30          en.wikipedia
places of everything: measured on the four-view drawings shown at onwar.com, scaled by the lengths above, +-3 cm; the round nose, the
rivets and the twin guns of the M 13: photograph of the tank at El Alamein (en.wikipedia); the open hatch of the M 11: photograph of 1941
paint: grey-green, plain, as the tanks left the works in 1940; the tone is ours. The sand of Africa comes in through the mask.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; import mats, sheet

GREEN = (.405, .43, .345)
K = {'M13': dict(wheels=[1.515, 1.046, .71, .31, -.116, -.53, -.93, -1.33], sprocket=(2.06, .70, .31), idler=(-2.10, .53, .29), rollers=(1.395, .06, -1.32), r=.175),
     'M11': dict(wheels=[1.38, 1.0, .653, .277, -.133, -.50, -.863, -1.236], sprocket=(1.98, .71, .31), idler=(-2.0, .52, .28), rollers=(1.25, .03, -1.28), r=.16)}
Y = .93


def fender_z(x): return 1.17 - (1.95 - x) * .0605


def lower(M, k, W):
    """the hull below the fighting room: round nose, flat sides, deck, engine room; the same in both but for a few centimetres"""
    m = M.part('hull'); w = .775; d = 0 if k == 'M13' else -.08
    side = [(-1.93 + d * -.6, .43), (1.72 + d, .41), (1.98 + d, .47), (2.15 + d, .62), (2.21 + d, .80), (2.15 + d, .97), (2.02 + d, 1.05), (1.14 + d * 3, 1.17), (-.52, 1.17), (-.52, 1.27), (-1.95 - d * .8, 1.25), (-2.03 - d * .8, 1.0), (-2.03 - d * .8, .62)]
    with m.core(): m.shell(side, w, {6: .10})
    for s in (1, -1):
        m.rivets((1.95 + d, s * w, 1.0), (1.25 + d, s * w, 1.12), (0, s, 0), .11, .035)
        with m.at((W['sprocket'][0], 0, W['sprocket'][1])): m.cyl(.20, *sorted((.76 * s, .83 * s)), 12, 'y')
        with m.at((W['idler'][0], 0, W['idler'][1])): m.cyl(.06, *sorted((.76 * s, .90 * s)), 8, 'y')
        m.box(W['idler'][0] + .20, W['idler'][0] + .56, *sorted((s * .77, s * .86)), .45, .68)
        for x in W['rollers']:
            with m.at((x, 0, fender_z(x) - .25)): m.cyl(.03, *sorted((.76 * s, .92 * s)), 6, 'y')
    # on the round nose: two shackles and a hook; two long lids over the brakes on the slope
    for y in (.62, -.62): shackle(m, y, .84, 2.15 + d)
    with m.frame((2.20 + d, 0, .84), (0, 1, 0), (1, 0, 0)): hook(m, 1.1)
    with m.frame((2.02 + d, 0, 1.05), (-.88, 0, .12), (.12, 0, .88)):    # x runs up the slope, y to the right
        for s in (1, -1):
            with m.of(rivet=.08): m.panel(.03, .54, *sorted((s * .16, s * .60)), .018)
            m.handle(.17, s * .38, rz=90); m.hinge(.54, s * .28, .1, .014, 90); m.hinge(.54, s * .50, .1, .014, 90)
        m.rivets((.62, -.72, 0), (.62, .72, 0), (0, 0, 1), .09, .035)
    m.mark('body')
    line = [(2.35 + d, 1.04), (2.29 + d, 1.12), (2.13 + d, 1.175), (1.90, 1.17), (.5, fender_z(.5)), (-1.0, fender_z(-1.0)), (-2.12, fender_z(-2.12)), (-2.34, .86), (-2.37, .81)]
    with m.both(): fender(m, line, .775, 1.085, lip=.035)
    m.mark('fenders')
    # the engine: two big covers, the narrow ridge between them, two radiators behind, the filler
    for s in (1, -1):
        with m.core(2): m.hexa(*[[(-1.46, *q0, z), (-.56, *q1, z), (-.56, *q2, z), (-1.46, *q3, z)] for z, q0, q1, q2, q3 in (((1.26, (.19,), (.10,), (.73,), (.73,)), (1.415, (.21,), (.12,), (.68,), (.68,))) if s > 0 else ((1.26, (-.73,), (-.73,), (-.10,), (-.19,)), (1.415, (-.68,), (-.68,), (-.12,), (-.21,))))], False)
        with m.at((0, 0, 1.415)):
            m.handle(-1.0, s * .42, .16, .045, 90)
            for x in (-.72, -1.30): m.hinge(x, s * (.16 if x > -1 else .22), .10, .02); m.box(x - .03, x + .03, *sorted((s * .62, s * .70)), -.09, .02, False, .008)
        with m.at((-1.72, 0, 1.25)):
            m.box(-.20, .22, *sorted((s * .20, s * .72)), 0, .085, False, .012)
            with m.at((0, 0, .085)): m.grille(-.16, .18, *sorted((s * .24, s * .68)), 8, 0, .018)
    m.box(-1.46, -.54, -.085, .085, 1.26, 1.36, False, .02)
    m.box(-1.94, -1.50, -.17, .17, 1.25, 1.345, False, .015)
    with m.at((-1.74, 0, 1.345)): round_hatch(m, .10, .03, 10)
    with m.at((-1.0, 0, 1.36)): m.crowbar(-.38, 0, .8)
    m.mark('engine')
    for s in (1, -1):                                                   # silencers in their jackets on the mudguards
        z = fender_z(-1.3) + .125
        with m.at((0, s * .915, z)), m.of('rust'): m.lathe([(.055, -1.70), (.085, -1.67), (.09, -1.10), (.07, -1.07), (.05, -1.02), (.05, -.96), (0, -.96)], 10, 'x')
        for x in (-1.60, -1.18): m.box(x - .02, x + .02, s * .915 - .095, s * .915 + .095, fender_z(x) - .01, z + .03, False, .02)
        pipe(m, [(-.98, s * .91, z), (-.90, s * .86, z + .01), (-.86, s * .77, z + .03)], .045, 6, False); pipe(m, [(-1.68, s * .915, z), (-1.80, s * .915, z)], .035, 7)
    with m.at((-.68, .92, fender_z(-.68) - .003), ry=3.4): box(m, -.20, .18, -.12, .13, .15)
    with m.at((-.68, -.92, fender_z(-.68) - .003), ry=3.4): box(m, -.20, .18, -.13, .12, .15)
    for y in ((.45,) if k == 'M13' else (.47, -.50)):                   # spare wheels leaning on the stern
        with m.at((-2.10 - d * .8, y, 1.12), ry=-28):
            m.box(-.05, .05, -.05, .05, -.14, 0)
            with m.at(rx=90): road_wheel(m, W['r'], .18, .035, dish=.02, hub=.36, hub_out=.02, n=9)
    rope(m, [(-2.04 - d * .8, .60, .66), (-2.07 - d * .8, .3, .56), (-2.07 - d * .8, 0, .53), (-2.07 - d * .8, -.3, .56), (-2.04 - d * .8, -.60, .66)], .014)
    with m.frame((-2.035 - d * .8, 0, .76), (0, -1, 0), (-1, 0, 0)): hook(m, 1.1)
    m.box(-2.10 - d * .8, -2.0 - d * .8, -.70, -.15, .98, 1.14)
    m.mark('fittings')
    ws = W['wheels']
    with m.both():
        for q in (ws[:4], ws[4:]):                                      # four wheels in two rockers under one leaf spring
            c = sum(q) / 4; a, b = (q[0] + q[1]) / 2, (q[2] + q[3]) / 2
            m.prism([(c - .13, .40), (c + .13, .40), (c + .08, .70), (c - .08, .70)], .775, .97, (False, True))
            with m.at((c, 0, .455)): m.cyl(.085, .96, 1.055, 10, 'y')
            with m.of('steel'):
                for i in range(2):
                    L = .47 - i * .17; z = .57 + i * .034; D = .085 * (L / .47) ** 2; m.prism([(c - L, z - D), (c, z + .016), (c + L, z - D), (c + L, z - D - .022), (c, z - .018), (c - L, z - D - .022)], .88, 1.00, (False, True))
            for x in (-.05, .05): m.box(c + x - .012, c + x + .012, .87, 1.01, .50, .69)
            for e in (a, b):
                v = 1 if e > c else -1
                m.prism([(c + v * .06, .40), (e + v * .02, .30), (e + v * .03, .40), (e - v * .02, .47), (c + v * .09, .50)], .985, 1.03, (False, True))
                h = (q[0] - q[1]) / 2
                m.prism([(e - h - .05, .19), (e + h + .05, .19), (e + h + .05, .245), (e + .05, .375), (e - .05, .375), (e - h - .05, .245)], 1.035, 1.06, (False, True))
                for x in (e - h, e + h):
                    with m.drawn(), m.at((x, 0, .22)): m.lathe([(.045, 1.055), (.038, 1.08), (0, 1.08)], 7, 'y', caps=False)
    m.mark('suspension')
    return m


def gear(M, W):
    (sx, sz, sr), (ix, iz, ir) = W['sprocket'], W['idler']; r = W['r']
    path = belt([(ix, iz, ir + .01)] + [(x, fender_z(x) - .25, .125) for x in W['rollers'][::-1]] + [(sx, sz, sr + .01)] + [(x, .045 + r, r + .005) for x in W['wheels']])
    tracks(M, path, Y, .26, .124, thick=.032, horn=.06)
    wheels(M, lambda q: road_wheel(q, r, .19, .04, dish=.02, hub=.36, hub_out=.02, n=10), [(i + 1, x, .045 + r) for i, x in enumerate(W['wheels'])], Y)
    wheels(M, lambda q: road_wheel(q, .12, .17, .035, dish=.015, hub=.4, hub_out=.02, n=8), [(i + 9, x, fender_z(x) - .25) for i, x in enumerate(W['rollers'])], Y)
    wheels(M, lambda q: (idler_or_sprocket(q, sr, .19, .05, .10, .05, 6, 16, tooth=15, tooth_out=.045, plate=True), holes(q, sr * .72, .014, 10, .095)), [(12, sx, sz)], Y)
    wheels(M, lambda q: (idler_or_sprocket(q, ir, .19, .05, .10, .04, 5, 12, spoke=(.12, .10))), [(13, ix, iz)], Y)


def door(m, s, x, z, y, W=.68, H=.40):
    """the door in the side of the fighting room"""
    with m.frame((x, s * y, z), (1, 0, 0), (0, s, .115)):
        m.box(-W / 2, W / 2, -H / 2, H / 2, 0, .03, False, .008); m.box(-W / 2 + .06, W / 2 - .06, -H / 2 + .055, H / 2 - .055, .028, .042, False, .008)
        with m.at((0, 0, .04)): m.handle(-.24, 0, .18, .04, 90)
        for y in (-.12, .12): m.hinge(W / 2 + .01, y, .09, .02, 90)
        with m.of('dark'), m.drawn(): m.box(.02, .10, -.012, .012, .042, .046)


def step(m, s, x0, x1):
    """the iron the crew climbs up by"""
    y = sorted((s * 1.09, s * 1.115))
    for x in (x0, x1): m.box(x - .013, x + .013, *y, .73, 1.06, False)
    m.box(x0 - .013, x1 + .013, *y, .705, .73)


def lamps(m, x, y, z):
    for s in (1, -1): headlamp(m, x, s * y, z, .095, (x - .12, s * (y - .10), z - .05))


def m13(M):
    W = K['M13']; m = lower(M, 'M13', W); zr = 1.63
    A = [(1.16, .34, 1.09), (1.16, .76, 1.09), (.90, .995, 1.09), (-.38, .995, 1.02), (-.53, .775, 1.02), (-.53, .4, 1.02)]
    B = [(1.03, .32, zr), (1.03, .71, zr), (.80, .925, zr), (-.36, .925, zr), (-.49, .73, zr), (-.49, .4, zr)]
    with m.of(rivet=0): casting(m, [A, B], smooth=False)
    for s in (1, -1):
        for x, o in ((.86, .3), (-.34, 0)): m.rivets((x, s * .985, 1.16), (x - .03, s * .932, 1.60), (o, s, .13), .09, .04)
        m.rivets((.78, s * .935, 1.60), (-.33, s * .935, 1.60), (0, s, .13), .10, .04); door(m, s, .20, 1.37, .957)
        with m.of('steel'), m.fine(): step(m, s, .05, .31)
    with m.frame((1.16, .33, 1.13), (0, 1, 0), (.54, 0, .13)):           # driver's plate, on the left; y runs up it
        m.box(-.27, .27, .16, .39, 0, .03, False, .01); m.box(-.12, .12, .20, .32, .03, .055, False, .012)
        with m.of('dark'), m.drawn(): m.box(-.06, .06, .25, .268, .055, .06)
        for y in (.04, .47): m.rivets((-.36, y, 0), (.40, y, 0), (0, 0, 1), .10, .04)
    # the box of the twin guns on the right, a drum standing in its opening
    with m.core(2): m.hexa([(1.02, -.80, 1.11), (1.36, -.77, 1.11), (1.36, -.24, 1.11), (1.02, -.21, 1.11)], [(1.0, -.76, 1.63), (1.21, -.72, 1.63), (1.21, -.30, 1.63), (1.0, -.27, 1.63)], False)
    with m.at((1.20, -.51, 0)): m.lathe([(.18, 1.17), (.20, 1.20), (.20, 1.55), (.18, 1.58), (0, 1.60)], 14)
    with m.at((1.36, -.51, 1.36)):
        m.box(0, .07, -.13, .13, -.08, .08, True, .0)
        for y in (.065, -.065): 
            m.lathe([(.048, .02), (.045, .27), (.03, .29), (.022, .29)], 8, 'x', caps=False) if False else None
            with m.at((0, y, 0)): m.lathe([(.046, .05), (.046, .24), (.03, .26), (.018, .26), (.018, .36), (0, .36)], 8, 'x', caps=False)
    lamps(m, .98, .93, 1.55)
    with m.at((.86, -.90, zr)):
        m.cyl(.035, 0, .10, 7)
        with m.of('steel'), m.fine(): m.tube([(0, 0, .10), (-.05, 0, 1.6)], .006, 3)
    m.mark('box')
    turret13(M)


def turret13(M):
    cx, zb, zr = .10, 1.66, 2.185
    t = M.part('turret', (cx, 0, zb), 'hull'); X = lambda x: x - cx
    lo = [(X(1.0), .33), (X(.93), .43), (X(.58), .655), (X(.2), .79), (X(-.10), .82), (X(-.38), .745), (X(-.58), .55), (X(-.68), .25)]
    up = [(X(.84), .27), (X(.80), .335), (X(.50), .465), (X(.15), .595), (X(-.08), .64), (X(-.28), .58), (X(-.42), .41), (X(-.49), .18)]
    ring = lambda h, z: [(x, y, z) for x, y in h]
    with t.at((cx, 0, 0)):
        t.lathe([(.66, 1.625), (.66, 1.68)], 22, caps=False)
        casting(t, [ring(lo, 1.675), ring(lo, 1.69), ring(between(lo, up, .97), zr - .015), ring(up, zr)], smooth=False)
        for s in (1, -1):
            for i, n in ((2, (.45, s, .4)), (4, (0, s, .4)), (6, (-.8, s * .8, .4))):
                p, q = lo[i], up[i]; e = between([p], [q], .08)[0]; f = between([p], [q], .92)[0]
                t.rivets((e[0], e[1] * s, 1.73), (f[0], f[1] * s, 2.14), n, .09, .04)
            for i in range(1, 6): t.rivets((lo[i][0], lo[i][1] * s * .992, 1.715), (lo[i + 1][0], lo[i + 1][1] * s * .992, 1.715), (0.2 if i < 4 else -.6, s, .4), .12, .04)
            with t.frame((X(.38), s * .635, 1.93), (1, 0, 0), (.42, s, .38)):
                t.disc(.05, .02, 10)
                with t.of('dark'), t.drawn(): t.disc(.02, .003, 6, z=.022)
            with t.at((X(.55), s * .60, 1.76)): eye(t, .03)
        # roof: a big door in two leaves, two sights, the bracket of the gun against aircraft
        with t.at((0, 0, zr)):
            o = [(X(.14), -.30), (X(.14), .30), (X(-.32), .30), (X(-.32), -.30)]
            t.panel(X(-.35), X(.17), -.33, .33, .02)
            left = [(X(.14), .01), (X(.14), .30), (X(-.32), .30), (X(-.32), .01)]
            opening(t, left, .024); t.panel(X(-.32), X(.14), -.30, -.01, .045)
            with t.at((X(-.09), .31, .02), rx=-108):                    # the open leaf, folded out to the left
                t.box(-.23, .23, -.29, 0, 0, .025)
            t.handle(X(-.09), -.15, .12)
            for x, y in ((.24, .37), (-.08, -.46)):
                with t.at((X(x), y, 0)): t.box(-.10, .10, -.08, .08, 0, .03, False, .01); t.lathe([(.055, .03), (.05, .09), (.03, .13), (0, .135)], 9)
            with t.at((X(.42), 0, 0)): t.panel(-.12, .12, -.11, .11, .015); t.handle(0, 0)
            with t.at((X(.24), -.12, 0)): 
                with t.of('steel'), t.fine(): t.tube([(0, -.10, 0), (0, -.08, .10), (0, 0, .15), (0, .08, .10), (0, .10, 0)], .015, 4, False)
            t.rivets((X(.80), -.28, 0), (X(.80), .28, 0), (0, 0, 1), .09, .04)
        with t.frame((X(-.60), 0, 1.92), (0, -1, 0), (-1, 0, .37)): t.box(-.17, .17, -.14, .14, 0, .025, False, .01); t.disc(.04, .02, 8, z=.024); t.hinge(-.18, .0, .2, .018, 90)
        tarp(t, X(-.72), 0, .62, .075, 'y', z=1.70)
    tx, tz = .76, 1.965
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)):
        with g.core(2): g.lathe([(.295, -.255), (.295, .255)], 7, 'y', a0=math.radians(48), a1=math.radians(134), caps=False)
        top = .295 * math.cos(math.radians(48)); q = [(0, top)] + [(.295 * math.sin(a), .295 * math.cos(a)) for a in (math.radians(48 + 86 * i / 7) for i in range(8))] + [(.19, -.205)]
        for y, f in ((-.255, 1), (.255, 0)): g.poly([(x, y, z) for x, z in q], flip=bool(f))
        g.quad((q[1][0], -.255, top), (q[1][0], .255, top), (0, .255, top), (0, -.255, top))
        with g.at((.27, 0, 0)): g.lathe([(.085, 0), (.085, .04), (.06, .06), (.05, .06)], 10, 'x', caps=False)
        for y in (.20, -.21):
            with g.of('dark'), g.drawn(): g.lathe([(.298, y - .02), (.298, y + .02)], 5, 'y', a0=math.radians(68), a1=math.radians(104), caps=False)
        with g.at((.28, -.21, .0)): mg(g, .20, .018, .026)
    b = M.part('barrel', (tx, 0, tz), 'gun', recoil=.28)
    with b.at((tx, 0, tz)): barrel(b, [(.28, .055), (.40, .055), (.64, .048), (.66, .038), (1.24, .031), (1.245, .036), (1.275, .036)], .0235, 10, (.28, .05))
    M.place('muzzle', (tx + 1.28, 0, tz), 'gun'); M.place('muzzle_mg', (tx + .48, -.21, tz), 'gun'); M.place('muzzle_hull', (1.73, -.51, 1.36))
    M.place('hatch_commander', (-.09, .155, zr + .025), 'turret'); M.place('exhaust', (-1.80, .915, 1.09), turn=math.pi); M.place('exhaust_2', (-1.80, -.915, 1.09), turn=math.pi)


def m11(M):
    W = K['M11']; m = lower(M, 'M11', W); zr = 1.60
    # the right half of the front is one bent plate around the big gun, the left a flat one with the driver's flap
    a = [(-.53, .75), (-.32, .97), (.52, .97), (.80, .74), (.80, -.03), (.92, -.12), (1.01, -.30), (1.03, -.48), (.98, -.66), (.88, -.82), (.70, -.97), (-.32, -.97), (-.53, -.75)]
    b = [(-.50, .72), (-.29, .915), (.49, .915), (.70, .70), (.70, -.06), (.79, -.14), (.865, -.30), (.88, -.48), (.84, -.64), (.76, -.78), (.62, -.915), (-.29, -.915), (-.50, -.72)]
    with m.core():
        q0, q1 = m.add([(x, y, 1.04) for x, y in a]), m.add([(x, y, zr) for x, y in b]); n = len(a)
        for i in range(n): j = (i + 1) % n; m.face([q0[j], q0[i], q1[i], q1[j]], 4 <= i <= 9)
        m.face(q1[::-1])
    for s in (1, -1):
        m.rivets((.44, s * .955, 1.14), (.42, s * .925, 1.56), (0, s, .11), .09, .04); m.rivets((-.30, s * .955, 1.14), (-.28, s * .925, 1.56), (0, s, .11), .09, .04); door(m, s, .06, 1.35, .938, .64, .42)
        with m.of('steel'), m.fine(): step(m, s, -.25, .28)
    with m.frame((.80, .34, 1.10), (0, 1, 0), (.56, 0, .11)):
        m.box(-.20, .20, .14, .36, 0, .03, False, .01); m.box(-.12, .12, .18, .31, .03, .05, False, .012); m.hinge(-.14, .37); m.hinge(.14, .37)
        with m.of('dark'), m.drawn(): m.box(-.07, .07, .225, .245, .05, .055)
        for y in (.05, .45): m.rivets((-.32, y, 0), (.36, y, 0), (0, 0, 1), .10, .04)
    with m.frame((.985, -.46, 1.36), (0, 1, 0), (1, 0, .24)):              # the slot the gun swings in
        m.box(-.29, .29, -.12, .12, -.05, .025, False, .015)
        with m.of('dark'), m.drawn(): m.box(-.25, .25, -.09, .09, .025, .028)
    with m.at((-.02, -.55, zr)):                                         # the gunner's door in the roof
        m.box(-.28, .28, -.22, .22, 0, .03, False, .01); m.handle(-.18, .0, .12, .06)
        for y in (.12, -.12): m.hinge(.28, y, .10, .02, 90)
    with m.at((.80, .92, fender_z(.80))): m.cyl(.11, 0, .06, 10); m.cyl(.05, .06, .16, 8); m.cyl(.07, .16, .19, 8)       # jack, standing on the left mudguard
    with m.at((.4, .56, zr)): m.cyl(.03, 0, .04, 6)
    lamps(m, .72, .93, 1.52)
    m.mark('box')
    g = M.part('gun_2', (.78, -.46, 1.37), 'hull', arc=[-8, 12])
    with g.at((.78, -.46, 1.37)):
        with g.core(2): g.lathe([(0, -.13), (.17, -.13), (.245, -.09), (.245, .11), (.17, .14), (0, .14)], 9, 'z', a0=math.radians(-80), a1=math.radians(80))
        g.lathe([(.055, .22), (.055, .52), (.045, .53)], 9, 'x', caps=False)
        with g.at((0, 0, .095)): g.lathe([(.035, .15), (.035, .37), (0, .371)], 8, 'x')
    b = M.part('barrel_2', (.78, -.46, 1.37), 'gun_2', recoil=.3)
    with b.at((.78, -.46, 1.37)): barrel(b, [(.40, .042), (.70, .034), (.96, .030)], .0185, 9, (.24, .05))
    M.place('muzzle_2', (1.745, -.46, 1.37), 'gun_2')
    turret11(M)


def turret11(M):
    cx, cy, zb, zr = -.02, .31, 1.605, 2.075
    t = M.part('turret', (cx, cy, zb), 'hull')
    lo = [(.55, .25), (.50, .27), (.20, .455), (-.05, .525), (-.28, .47), (-.45, .345), (-.55, .16)]
    up = [(.465, .235), (.44, .25), (.17, .37), (-.05, .42), (-.24, .38), (-.385, .28), (-.465, .13)]
    ring = lambda h, z: [(x, y, z) for x, y in h]
    with t.at((cx, cy, 0)):
        t.lathe([(.50, 1.59), (.50, 1.62)], 18, caps=False)
        casting(t, [ring(lo, zb + .01), ring(between(lo, up, .97), zr - .012), ring(up, zr)], smooth=False)
        for s in (1, -1):
            for i, nn in ((1, (.4, s, .2)), (2, (.4, s, .2)), (4, (-.3, s, .2))):
                p, q = lo[i], up[i]; t.rivets((p[0] * .99, p[1] * s * .985, zb + .06), (q[0] * 1.01, q[1] * s * 1.02, zr - .05), nn, .08, .04)
            with t.frame((.30, s * .345, 1.87), (1, 0, 0), (.6, s, .2)): t.box(-.06, .06, -.03, .03, 0, .02, False, .006)
        with t.at((0, 0, zr)):
            o = [(.27, -.20), (.27, .20), (.12, .28), (-.05, .31), (-.21, .27), (-.31, .16), (-.34, 0), (-.31, -.16), (-.21, -.27), (-.05, -.31), (.12, -.28)]
            t.prism_flat([(x * 1.05, y * 1.05) for x, y in o], .015); opening(t, o, .02); lid(t, o, .28, 96, .02, None)
            for y in (.08, -.08): t.hinge(.30, y, .08, .018, 90)
            with t.at((-.08, -.375, 0)): t.box(-.07, .07, -.05, .05, 0, .02, False, .008); t.lathe([(.055, .02), (.05, .10), (.03, .15), (.03, .19), (0, .19)], 9)
        with t.frame((-.51, 0, 1.86), (0, -1, 0), (-1, 0, .18)): t.box(-.10, .10, -.10, .10, 0, .02, False, .01)
    tx, tz = cx + .36, 1.875
    g = M.part('gun', (tx, cy, tz), 'turret')
    with g.at((tx, cy, tz)):
        with g.core(2): g.lathe([(0, -.17), (.24, -.17), (.24, .17), (0, .17)], 8, 'y', a0=math.radians(30), a1=math.radians(150), smooth=False)
        for s in (1, -1): g.box(.10, .27, *sorted((s * .16, s * .185)), -.14, .14)
        for y in (.078, -.078):
            with g.at((0, y, 0)): g.lathe([(.05, .22), (.045, .40), (.03, .42), (.017, .42), (.017, .54), (0, .54)], 8, 'x', caps=False)
        g.far_tube((.2, 0, 0), (.54, 0, 0), .09, .05)
    M.place('muzzle', (tx + .54, cy, tz), 'gun'); M.place('muzzle_mg', (tx + .54, cy, tz), 'gun'); M.place('hatch_commander', (cx - .03, cy, zr + .02), 'turret')
    M.place('exhaust', (-1.80, .915, 1.09), turn=math.pi); M.place('exhaust_2', (-1.80, -.915, 1.09), turn=math.pi)


def make(kind='M13'):
    M = Model(kind, mats.common({'paint': mats.paint(GREEN, wear=.4, dust=.6, mud_top=.55)}))
    m13(M) if kind == 'M13' else m11(M)
    gear(M, K[kind])
    M.place('hitch', (-2.06, 0, .76), turn=math.pi); M.place('smoke', (-1.7, 0, 1.36))
    M.most = {('hull', 1): 860, ('hull', 3): 56}
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 4.95)

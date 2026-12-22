"""Infantry Tank Mk I (A11, Matilda I). Run: tools/assets/blender tools/assets/allies/matilda1.py

length 4.85, width 2.28, height 1.87; track 0.29 with 116 links           onwar.com (Infantry Tank Mk. I), en.wikipedia
places of everything: measured on the four-view drawing shown at onwar.com
guessed: small fittings, stowage, the paint's pattern
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from british import *; import mats, sheet

WHEELS = [1.43, 1.07, .66, .27, -.11, -.48, -.91, -1.28]


def hull(M):
    m = M.part('hull')
    st = [(2.26, .30, .80), (1.60, .42, .97), (1.60, .42, 1.07), (1.34, .47, 1.275), (.42, .60, 1.29), (-.15, .60, 1.29)]      # roof line: x, half width, height
    with m.core():
        for (x0, w0, z0), (x1, w1, z1) in zip(st, st[1:]):
            with m.of(rivet=.10 if z1 - z0 > .02 else 0): m.quad((x0, -w0, z0), (x0, w0, z0), (x1, w1, z1), (x1, -w1, z1))
            for s in (1, -1):
                if x0 > x1: m.poly([(x0, s * w0, .39), (x1, s * w1, .39), (x1, s * w1, z1), (x0, s * w0, z0)], flip=s < 0)
        for s in (1, -1): m.poly([(-.15, s * .60, .39), (-2.10, s * .60, .39), (-2.20, s * .60, .60), (-2.18, s * .60, .90), (-1.78, s * .60, .93), (-.60, s * .60, 1.30), (-.15, s * .60, 1.29)], flip=s < 0)
        m.quad((-.15, -.60, 1.29), (-.15, .60, 1.29), (-.60, .60, 1.30), (-.60, -.60, 1.30)); m.quad((-.60, -.60, 1.30), (-.60, .60, 1.30), (-1.78, .60, .93), (-1.78, -.60, .93)); m.quad((-1.78, -.60, .93), (-1.78, .60, .93), (-2.18, .60, .90), (-2.18, -.60, .90))
        m.quad((-2.18, -.60, .90), (-2.18, .60, .90), (-2.20, .60, .60), (-2.20, -.60, .60)); m.quad((-2.20, -.60, .60), (-2.20, .60, .60), (-2.10, .60, .39), (-2.10, -.60, .39))
        m.poly([(2.26, -.30, .39), (.42, -.60, .39), (-2.10, -.60, .39), (-2.10, .60, .39), (.42, .60, .39), (2.26, .30, .39)])
        # the bow beam that carries the idlers, wider than the body
        o = [(-.79, .52), (-.36, .45), (.36, .45), (.79, .52), (.79, .74), (.40, .82), (-.40, .82), (-.79, .74)]
        a, b = m.add([(2.29, y, z) for y, z in o]), m.add([(2.20, y, z) for y, z in o]); m.face(a); m.face(b[::-1])
        for i in range(8): m.face([a[(i + 1) % 8], a[i], b[i], b[(i + 1) % 8]])
        for s in (1, -1): m.box(1.10, 1.95, *sorted((s * .36, s * .72)), .40, .91)          # tool boxes beside the driver
    m.mark('body')
    for s in (1, -1):
        m.box(1.08, 1.96, *sorted((s * .36, s * .74)), .905, .925)
        for x in (.50, -.47): m.rivets((x, s * .603, .43), (x, s * .603, 1.26), (0, s, 0), .11, .06)
        with m.frame((2.292, s * .63, .64), (0, 1, 0), (1, 0, 0)): m.box(-.08, .08, -.07, .08, 0, .03, False, .015)
        m.tube([(1.08, s * .47, .98), (1.08, s * .52, 1.17), (1.08, s * .98, 1.17)], .022, 5); headlamp(m, 1.10, s * .86, 1.32, .125, (1.07, s * .86, 1.18))
    with m.frame((1.62, 0, 1.03), (0, 1, 0), (1, 0, .0)):
        with m.of('dark'), m.drawn(): m.box(-.11, .11, -.012, .012, .0, .004)
    with m.frame((1.45, 0, 1.185), (0, 1, 0), (.205, 0, .26)): m.lathe([(.10, 0), (.10, .03), (.06, .06), (0, .06)], 10)
    with m.at((1.15, 0, 1.285)): m.panel(-.28, .18, -.30, .30, .02); m.handle(.0, .1); m.hinge(-.29, .2, .1, .014, 90); m.hinge(-.29, -.2, .1, .014, 90)
    with m.frame((1.95, 0, .886), (-.66, 0, .17), (.17, 0, .66)): m.panel(-.26, .20, -.26, .26, .015)
    for s in (1, -1): m.far_tube((1.08, s * .86, 1.17), (1.08, s * .86, 1.44), .11, .11)      # the lamps stand out so far that one misses them
    m.mark('front')
    with m.at((-.38, 0, 1.295)): m.box(-.18, .16, -.42, .42, 0, .05, False, .015)
    with m.frame((-1.15, 0, 1.128), (-1.18, 0, -.37), (-.37, 0, 1.18)):  # engine covers; x to the rear, y to the right
        for s in (1, -1):
            m.box(-.46, .50, *sorted((s * .20, s * .42)), 0, .03, False, .01); m.panel(-.46, .50, *sorted((s * .01, s * .19)), .02); m.handle(0, s * .1); m.panel(-.46, .50, *sorted((s * .43, s * .58)), .02)
            with m.drawn(), m.of('dark'): m.poly([(-.43, min(s * .22, s * .40), .034), (.0, min(s * .22, s * .40), .034), (.0, max(s * .22, s * .40), .034), (-.43, max(s * .22, s * .40), .034)]); m.poly([(.03, min(s * .22, s * .40), .034), (.47, min(s * .22, s * .40), .034), (.47, max(s * .22, s * .40), .034), (.03, max(s * .22, s * .40), .034)])
    with m.at((-1.98, 0, .92)): m.panel(-.13, .16, -.36, .30, .015); m.handle(0, .1)
    with m.at((-1.80, -.40, 1.05)), m.of('rust'): m.lathe([(.05, -.22), (.08, -.19), (.08, .19), (.05, .22)], 9, 'x')
    pipe(m, [(-1.25, -.38, 1.14), (-1.42, -.40, 1.13), (-1.60, -.40, 1.06)], .035, 6, False); pipe(m, [(-2.0, -.40, 1.04), (-2.24, -.42, 1.0)], .035, 6)
    with m.both(): fender(m, [(-1.64, .93), (-1.70, .965), (-2.16, .955), (-2.32, .88), (-2.42, .76)], .73, 1.17); m.box(-1.66, -1.62, .608, .80, .80, .96); m.box(-2.215, -1.9, .608, .74, .62, .895)
    m.mark('engine')
    with m.frame((-.20, .605, 1.08), (1, 0, 0), (0, 1, 0)): m.box(-.15, .17, -.13, .13, 0, .10, False, .01)
    with m.at((.32, .70, 1.0)): m.box(-.30, .30, -.09, .09, 0, .14, False, .01)
    with m.frame((-.4, -.61, .95), (1, 0, 0), (0, -1, 0)):
        with m.of('steel'), m.fine(): m.tube([(.45, 0, .03), (-.55, 0, .03), (-.70, -.05, .03)], .02, 5)
    with m.at((.62, -.63, 1.14), ry=40): m.lathe([(.04, -.10), (.04, .10), (0, .10)], 7, 'x')
    tarp(m, -.42, 0, .8, .08, 'y', z=1.345); rope(m, [(2.1, .1, .85), (1.9, -.15, .92), (1.7, .05, .97), (1.9, .25, .92)], .013)
    shackle(m, .52, .62, 2.32) ; shackle(m, -.52, .62, 2.32); shackle(m, .3, .7, -2.19, -1); shackle(m, -.3, .7, -2.19, -1)
    m.mark('fittings')
    with m.both():
        for xb in (.85, -.70):
            with m.core(2): m.prism(rounded([(xb - .21, .40), (xb + .21, .40), (xb + .21, .86), (xb - .21, .86)], [0, 0, .15, .15], 2), .60, .85, (False, True))
            m.prism([(xb - .10, .20), (xb + .10, .20), (xb + .07, .52), (xb - .07, .52)], .84, 1.10, (False, True))
            for d in (.30, -.30):
                m.prism([(xb + d * .4, .22), (xb + d * 1.95, .14), (xb + d * 2.0, .21), (xb + d * 1.25, .29), (xb + d * .4, .32)], 1.09, 1.13, (False, True))
                with m.of('steel'): m.box(*sorted((xb + d * .3, xb + d * 1.25)), .90, 1.06, .26, .32)
        with m.at((-2.03, 0, .60)): m.cyl(.17, .60, .82, 9, 'y')
        with m.at((2.10, 0, .58)): m.cyl(.05, .74, .90, 6, 'y')
    m.mark('gear')


def turret(M):
    cx, zb = .43, 1.31
    t = M.part('turret', (cx, 0, zb), 'hull'); zr = 1.855
    low = [(.50, .16), (.40, .34), (.20, .46), (-.05, .50), (-.36, .41), (-.55, .30), (-.605, .12)]; high = [(.36, .14), (.30, .27), (.16, .37), (-.05, .40), (-.34, .34), (-.50, .25), (-.545, .11)]
    with t.at((cx, 0, 0)):
        t.lathe([(.53, 1.28), (.53, 1.33)], 18, caps=False)
        with t.core(): t.loft([plan(low, zb), plan(between(low, high, .80), zb + .43), plan(between(low, high, .97), zr - .03), plan(high, zr, .93)], (True, True))
        with t.at((.34, -.09, 1.56)), t.core(2): t.lathe([(0, -.19), (.18, -.185), (.21, -.16), (.21, .15), (.18, .175), (0, .18)], 9, 'y', a0=math.radians(-5), a1=math.radians(180))
        with t.at((0, 0, zr)):
            t.lathe([(.355, -.01), (.355, .02), (.34, .03), (0, .035)], 16) 
            o = [(x, y) for x, y in circle(.31, 16) if x < .03]; opening(t, o, .04)
            with t.at((0, 0, .037)): lid(t, o, .02, 100, .02)
            with t.at((.16, .08, .03)): periscope(t, .09, .06)
        with t.at((.05, -.52, 1.66), ry=-22): t.lathe([(.035, -.22), (.035, -.04), (.055, -.02), (.055, .22), (0, .222)], 8, 'x')
        with t.at((.05, .52, 1.66), ry=-22): t.lathe([(.035, -.22), (.035, -.04), (.055, -.02), (.055, .22), (0, .222)], 8, 'x')
        with t.frame((-.60, 0, 1.6), (0, -1, 0), (-1, 0, .1)): t.panel(-.10, .10, -.14, .14, .01)
    tx, tz = cx + .34, 1.55
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, -.17, tz)):
        g.box(.14, .225, -.09, .15, -.13, .13, True, 0)
        with g.at((.22, 0, 0)): water_mg(g, .32, .065)
        g.far_tube((.10, 0, 0), (.60, 0, 0), .06, .05)
    M.place('muzzle', (tx + .60, -.17, tz), 'gun'); M.place('muzzle_mg', (tx + .60, -.17, tz), 'gun'); M.place('hatch_commander', (cx - .14, 0, zr + .03), 'turret')


def make():
    M = Model('Matilda1', mats.common({'paint': paint(81.0, 1.3, mud_top=.55)}))
    hull(M)
    path = belt([(-2.03, .60, .26), (-.70, .735, .115), (.85, .735, .115), (2.10, .58, .25)] + [(x, .18, .135) for x in WHEELS])
    tracks(M, path, .97, .29, .092, thick=.03)
    wheels(M, lambda q: road_wheel(q, .13, .22, .025, dish=.015, hub=.4, hub_out=.02, n=9), [(i + 1, x, .18) for i, x in enumerate(WHEELS)], .97)
    wheels(M, lambda q: road_wheel(q, .115, .20, .025, dish=.015, hub=.4, hub_out=.02, n=9), [(9, .85, .735), (10, -.70, .735)], .97)
    wheels(M, lambda q: idler_or_sprocket(q, .245, .20, .045, .07, .03, 4, 14, spoke=(.08, .08)), [(11, 2.10, .58)], .97)
    wheels(M, lambda q: (idler_or_sprocket(q, .25, .20, .05, .10, .03, 6, 14, tooth=14, tooth_out=.035, plate=True), holes(q, .15, .03, 8, .102)), [(12, -2.03, .60)], .97)
    turret(M)
    M.place('exhaust', (-2.24, -.42, 1.0), turn=math.pi); M.place('hitch', (-2.25, 0, .6), turn=math.pi); M.place('smoke', (-1.1, 0, 1.25))
    M.most = {('hull', 2): 330, ('hull', 3): 46}
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 4.9)

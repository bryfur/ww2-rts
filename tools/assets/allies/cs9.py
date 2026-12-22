"""Morris CS 9 armoured car of the 12th Lancers. Run: tools/assets/blender tools/assets/allies/cs9.py

length 4.77, width 2.05, height 2.13 (2.21)                             from memory: to be checked; the weight, 4.5 t, is in en.wikipedia (Morris CS9)
no drawing at hand: shape after the Army's photograph of one in France, 1940 (en.wikipedia); +-8 cm
open eight-sided turret with a Boys rifle and a Bren
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import wheels; from fit import *; from british import *; from wheeled import *; import mats, sheet

R, XF, XR = .46, 1.45, -1.08


def make():
    M = Model('CS9', mats.common({'paint': paint(121.0, 1.2, mud_top=.75)}))
    m = M.part('hull')

    def O(pts, rv=0):
        n = V()
        for i in range(len(pts)): n += V(pts[i]).cross(V(pts[(i + 1) % len(pts)]))
        c = sum((V(p) for p in pts), V()) / len(pts)
        with m.of(rivet=rv): m.poly(pts, flip=n.dot(c - V((c.x * .85, 0, 1.0))) < 0)
    # half sections from the bow to the stern: foot, waist, shoulder (y, z)
    S = [(2.18, (.34, .62), (.40, .90), (.30, 1.06)), (1.98, (.40, .60), (.46, .92), (.36, 1.20)), (.92, (.62, .58), (.72, .98), (.52, 1.34)), (.62, (.66, .56), (.82, 1.02), (.56, 1.66)), (-.62, (.66, .56), (.84, 1.05), (.58, 1.70)), (-1.62, (.62, .58), (.80, 1.05), (.52, 1.60)), (-2.22, (.50, .72), (.66, 1.02), (.46, 1.18))]
    with m.core():
        for (x0, *a), (x1, *b) in zip(S, S[1:]):
            for s in (1, -1):
                for k in (0, 1): O([(x0, s * a[k][0], a[k][1]), (x0, s * a[k + 1][0], a[k + 1][1]), (x1, s * b[k + 1][0], b[k + 1][1]), (x1, s * b[k][0], b[k][1])])
            O([(x0, a[2][0], a[2][1]), (x0, -a[2][0], a[2][1]), (x1, -b[2][0], b[2][1]), (x1, b[2][0], b[2][1])]); O([(x0, a[0][0], a[0][1]), (x0, -a[0][0], a[0][1]), (x1, -b[0][0], b[0][1]), (x1, b[0][0], b[0][1])])
        for (x, *a), d in ((S[0], 1), (S[-1], -1)):
            p = [(x, y, z) for y, z in a] + [(x, -y, z) for y, z in a[::-1]]; m.poly(p, flip=d < 0)
    m.mark('body')
    with m.frame((2.185, 0, .84), (0, 1, 0), (1, 0, 0)): m.panel(-.25, .25, -.17, .13, .02); m.hinge(-.12, .14, .1); m.hinge(.12, .14, .1)
    with m.frame((1.45, 0, 1.275), (-1.06, 0, .14), (.14, 0, 1.06)):
        for s in (1, -1): m.panel(-.42, .42, *sorted((s * .01, s * .36)), .015); m.handle(.0, s * .28); m.hinge(-.2, s * .01, .1, .013); m.hinge(.2, s * .01, .1, .013)
    with m.frame((.77, .24, 1.51), (0, 1, 0), (.32, 0, .30)):             # visors; the driver right
        for y in (.0, -.48):
            m.box(y - .17, y + .17, -.10, .12, 0, .05, False, .015)
            with m.of('dark'), m.drawn(): m.box(y - .10, y + .10, -.02, .005, .05, .054)
            m.hinge(y, .13, .14, .016)
    with m.both():
        with m.frame((-.05, .70, 1.37), (1, .0, 0), (0, .62, .26)):       # side door in the upper wall, visors
            m.panel(-.34, .36, -.30, .32, .02, .008); m.handle(-.26, .05, rz=90); m.hinge(.36, -.2, .1, .015, 90); m.hinge(.36, .2, .1, .015, 90); m.box(-.12, .12, -.24, -.12, .018, .045, False, .01)
        with m.frame((-1.12, .685, 1.36), (1, .02, 0), (0, .60, .28)): m.box(-.12, .12, -.06, .06, 0, .03, False, .01)
        with m.frame((1.55, .52, 1.0), (1.06, -.26, 0), (.26, 1.06, 0)):
            for i in range(6): m.box(-.30 + .11 * i, -.24 + .11 * i, -.10, .10, 0, .025, False, .008)
        arch(m, XF, R + .02, R + .13, .58, 1.0, 10, 150, 7, .07, [(XF - .68, .62)])
        arch(m, XR, R + .02, R + .13, .64, 1.0, 20, 165, 7, .07, None)
        m.box(-.42, .74, .66, .96, .54, .60)
        for x in (XF, XR):
            with m.at((x, 0, R)): m.cyl(.05, .30, .78, 6, 'y')
    m.box(-.35, .55, .70, .97, .60, .84); m.box(-.35, .55, -.97, -.70, .60, .80)
    headlamp(m, 2.10, .74, 1.02, .09, (2.02, .66, .88)); headlamp(m, 2.10, -.74, 1.02, .09, (2.02, -.66, .88))
    m.box(2.24, 2.31, -.62, .62, .58, .70)
    for y in (.3, -.3): m.box(2.05, 2.26, y - .03, y + .03, .60, .68); shackle(m, y, .58, 2.30)
    with m.frame((2.315, .30, .64), (0, 1, 0), (1, 0, 0)), m.of('white'), m.drawn(): m.poly([(x, y, .004) for x, y in ((-.22, -.045), (.22, -.045), (.22, .045), (-.22, .045))])
    with m.frame((-2.0, 0, 1.36), (0, -1, 0), (-.42, 0, .60)):
        with m.of('rubber'): m.lathe([(.40, .0), (.44, .04), (.44, .13), (.40, .17), (.25, .16)], 16, caps=False)      # spare wheel on the sloping stern
        m.disc(.25, .13, 12); m.disc(.08, .17, 8)
    tarp(m, -1.30, .0, .95, .09, 'y', z=1.64); 
    with m.at((-.95, .0, 1.67)): m.lathe([(.05, 0), (.045, .10), (.02, .16), (0, .17)], 7)
    with m.of('steel'), m.fine(): m.tube([(-.95, 0, 1.8), (-.95, 0, 3.0)], .005, 3)
    rope(m, [(1.95, .12, 1.21), (1.6, -.2, 1.265), (1.1, .15, 1.33)], .013)
    pipe(m, [(.8, -.52, .52), (-1.4, -.56, .54), (-2.2, -.60, .56)], .035, 6)
    m.mark('fittings')
    wheels(M, lambda q: tyre(q, R, .23, .56, 18, disc='dish'), [(1, XF, R), (2, XR, R)], .82)
    # turret: eight flat plates leaning in, open above
    cx, zb = -.18, 1.70; r = .60
    t = M.part('turret', (cx, 0, zb), 'hull')
    with t.at((cx, 0, 0)):
        t.lathe([(.56, 1.655), (.56, 1.71)], 16, caps=False)
        o = [(r * 1.05, .28), (.30, r * .98), (-.42, r * .98), (-.72, .30)]; u = [(r * .92, .25), (.26, r * .87), (-.38, r * .87), (-.64, .27)]; z1 = 2.10
        A, B, C, D = plan(o, zb), plan(u, z1), plan([(x * .95, y * .95) for x, y in u], z1), plan([(x * .95, y * .95) for x, y in o], zb + .03)
        with t.core():
            a, b = t.add(A), t.add(B)
            for i in range(8):
                with t.of(rivet=.09): t.face([a[i], a[(i + 1) % 8], b[(i + 1) % 8], b[i]])
        b, c = t.add(B), t.add(C); d = t.add(D)
        for i in range(8): j = (i + 1) % 8; t.face([b[i], b[j], c[j], c[i]]); t.face([c[i], c[j], d[j], d[i]])
        with t.of('dark'): t.poly(D)
        for s in (1, -1):
            with t.frame((-.06, s * r * .935, 1.90), (1, 0, 0), (0, s, .16)): t.box(-.08, .08, -.03, .03, 0, .025, False, .008); t.panel(-.28, -.14, -.08, .08, .012)
        with t.of('leather'): t.box(-.34, -.04, -.16, .16, zb + .04, zb + .12, False, .02)
    tx, tz = cx + .46, 2.0
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)):
        g.box(.10, .14, -.24, .24, -.15, .12, True)                        # the shield both weapons share
        with g.at((.12, -.13, .02)): mg(g, .95, .013, .0); g.box(-.42, .02, -.025, .025, -.04, .05); 
        with g.at((1.05, -.13, .02)), g.of('steel'): g.lathe([(.03, 0), (.03, .07), (0, .07)], 6, 'x')
        with g.at((.12, .14, .02)): mg(g, .52, .012, .022); g.box(-.35, .02, -.025, .025, -.05, .05); g.box(-.14, -.06, -.03, .03, .05, .20)
        g.far_tube((.05, -.13, .02), (1.1, -.13, .02), .025, .02)
    M.place('muzzle', (tx + 1.12, -.13, tz + .02), 'gun'); M.place('muzzle_mg', (tx + .66, .14, tz + .02), 'gun'); M.place('hatch_commander', (cx - .2, 0, 1.95), 'turret')
    M.place('exhaust', (-2.2, -.6, .56), turn=math.pi); M.place('hitch', (-2.3, 0, .7), turn=math.pi); M.place('smoke', (1.4, 0, 1.3))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 4.8)

"""Renault FT, still with the infantry and in the second line in 1940. Run: tools/assets/blender tools/assets/allies/ft.py

length 4.95-5.00 with the tail (4.10 without), width 1.74, height 2.14-2.29     onwar.com, en.wikipedia (Renault FT)
places of everything: measured on the four-view drawing by G. Bradford shown at onwar.com; photographs of tanks of the First War
the crew carries the 8 mm Hotchkiss in the riveted eight-sided turret
guessed: small fittings, stowage
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from french import *; import mats, sheet


def hull(M):
    m = M.part('hull')
    # plan: a narrow nose, straight sides, a narrow stern
    def O(pts):                                                        # every plate of the body looks outwards
        n = V(); 
        for i in range(len(pts)): n += V(pts[i]).cross(V(pts[(i + 1) % len(pts)]))
        c = sum((V(p) for p in pts), V()) / len(pts); m.poly(pts, flip=n.dot(c - V((c.x * .8, 0, .95))) < 0)
    def Q(*p): O(p)
    with m.core():
        with m.both(), m.of(rivet=.10):
            O([(.52, .50, .44), (.52, .50, 1.55), (-1.25, .50, 1.55), (-1.52, .50, 1.42), (-1.52, .50, .44)])
            O([(-1.52, .50, 1.42), (-2.07, .19, 1.27), (-2.07, .19, .52), (-1.52, .50, .44)])
            O([(.52, .50, .44), (1.60, .27, .44), (1.62, .27, .98), (.97, .40, 1.25), (.52, .50, 1.25)])
            Q((.97, .20, 1.25), (.52, .50, 1.25), (.52, .50, 1.55), (.86, .20, 1.55)); m.poly([(.97, .20, 1.25), (.97, .40, 1.25), (.52, .50, 1.25)])
        with m.of(rivet=.09):
            Q((.97, -.20, 1.25), (.97, .20, 1.25), (.86, .20, 1.55), (.86, -.20, 1.55)); Q((1.62, -.27, .98), (1.62, .27, .98), (.97, .40, 1.25), (.97, -.40, 1.25))
            Q((1.80, -.16, .62), (1.80, .16, .62), (1.62, .27, .98), (1.62, -.27, .98)); Q((1.60, -.27, .44), (1.60, .27, .44), (1.80, .16, .62), (1.80, -.16, .62))
            with m.both(): O([(1.60, .27, .44), (1.80, .16, .62), (1.62, .27, .98)])
            Q((-2.07, .19, 1.27), (-2.07, -.19, 1.27), (-2.07, -.19, .52), (-2.07, .19, .52))
            O([(.86, .20, 1.55), (.52, .50, 1.55), (-1.25, .50, 1.55), (-1.25, -.50, 1.55), (.52, -.50, 1.55), (.86, -.20, 1.55)])
            Q((-1.25, .50, 1.55), (-1.52, .50, 1.42), (-1.52, -.50, 1.42), (-1.25, -.50, 1.55)); Q((-1.52, .50, 1.42), (-2.07, .19, 1.27), (-2.07, -.19, 1.27), (-1.52, -.50, 1.42))
        O([(1.60, -.27, .44), (.52, -.50, .44), (-1.52, -.50, .44), (-2.07, -.19, .52), (-2.07, .19, .52), (-1.52, .50, .44), (.52, .50, .44), (1.60, .27, .44)])
        # engine cover: raised to the rear, then the long radiator cowl
        with m.of(rivet=.10): m.hexa([(-.30, -.48, 1.54), (-.30, .48, 1.54), (-1.25, .48, 1.54), (-1.25, -.48, 1.54)], [(-.31, -.40, 1.665), (-.31, .40, 1.665), (-1.22, .40, 1.665), (-1.22, -.40, 1.665)], False)
        m.prism([(-.86, 1.60), (-.86, 1.745), (-1.20, 1.745), (-2.02, 1.37), (-2.04, 1.24), (-1.25, 1.45)], -.165, .165)
    m.mark('body')
    with m.frame((.915, 0, 1.40), (0, 1, 0), (.30, 0, .11)):            # driver's flap with its handles; y up
        m.panel(-.19, .19, -.145, .14, .02, .006); 
        with m.of('dark'), m.drawn(): m.box(-.06, .06, -.02, -.008, .02, .024)
        for x in (-.14, .14): m.box(x - .025, x + .025, .05, .14, .018, .045, False, .01)
    with m.frame((1.30, 0, 1.112), (-.65, 0, .27), (.27, 0, .65)):      # the two doors before him
        for s in (1, -1): m.panel(-.30, .33, *sorted((s * .008, s * .30)), .015); m.handle(.0, s * .05, .12); m.hinge(-.2, s * .30, .08, .02); m.hinge(.2, s * .34, .08, .02)
    with m.at((-.78, 0, 1.665)): m.box(-.05, .05, -.27, .27, 0, .06, False, .01)
    for y in (.30, -.30): m.hinge(-.42, y, .1, .02)
    # tail for crossing trenches
    with m.core(2):
        for s in (1, -1):
            m.tube([(-2.06, s * .25, 1.17), (-2.90, s * .25, 1.02)], .025, 4); m.tube([(-2.06, s * .25, .92), (-2.45, s * .25, .72)], .02, 4)
        up = [(-2.06, .485), (-2.62, .755), (-2.88, .99), (-2.945, 1.20)]; lo = [(-2.06, .47), (-2.62, .74), (-2.90, .98), (-2.96, 1.20)]
        for (x0, z0), (x1, z1) in zip(up, up[1:]): m.poly([(x1, -.29, z1), (x0, -.29, z0), (x0, .29, z0), (x1, .29, z1)])
        for (x0, z0), (x1, z1) in zip(lo, lo[1:]): m.poly([(x1, .29, z1), (x0, .29, z0), (x0, -.29, z0), (x1, -.29, z1)])
    with m.at((0, -.56, 1.36)), m.of('rust'): m.lathe([(.05, -1.62), (.085, -1.58), (.085, -.86), (.05, -.82)], 9, 'x')
    with m.at((-.72, .60, 0)): m.box(-.33, .32, -.105, .105, 1.25, 1.47, True); m.box(-.21, -.17, -.11, .115, 1.24, 1.48); m.box(.15, .19, -.11, .115, 1.24, 1.48)
    with m.frame((-1.34, .52, 1.22), (1, 0, 0), (0, 1, 0)), m.of('steel'), m.fine():
        for r in (.18, .14): m.lathe([(r - .02, 0), (r, .02), (r - .02, .04), (r - .035, .02), (r - .02, 0)], 12, caps=False)
    m.mark('fittings')
    # running gear: the long frame beams, the spring, the upper rail with its small rollers
    with m.both():
        with m.core(2): m.prism([(1.60, .46), (1.62, .59), (-.80, .58), (-1.12, .52), (-1.22, .60), (-1.50, .72), (-1.55, .50), (-1.30, .28), (-1.0, .22), (1.05, .22)], .58, .69, (False, True))
        m.rivets((.80, .69, .27), (-.75, .69, .27), (0, 1, 0), .08, .04); m.rivets((.45, .69, .55), (-.75, .69, .55), (0, 1, 0), .08, .04)
        m.prism([(.52, 1.03), (.55, .96), (-1.02, .77), (-1.02, .84)], .60, .68, (False, True))
        with m.of('steel'), m.at((.88, .63, 0)): m.lathe([(.055, .72), (.08, .74), (.055, .79), (.08, .84), (.055, .89), (.08, .94), (.055, .99), (.055, 1.06)], 7)
        m.prism([(.62, .60), (.72, .60), (.72, 1.04), (.62, 1.04)], .59, .68, (False, True)); m.prism([(1.45, .62), (1.50, .70), (.50, .72), (.48, .62)], .62, .72, (False, True))
        with m.of('dark'): m.box(-1.05, 1.02, .58, .80, .13, .24)
        for x in (.38, .10, -.20, -.50, -.80):
            with m.at((x, 0, .97 - (.52 - x) * .125 + .02)): m.lathe([(.055, .60), (.055, .74), (0, .74)], 7, 'y', caps=False)
        with m.at((-1.38, 0, .55)): m.cyl(.10, .48, .60, 8, 'y')
        with m.at((1.48, 0, .66)): m.cyl(.05, .30, .58, 6, 'y')
    m.mark('gear')


def turret(M):
    cx, zb = .27, 1.555
    t = M.part('turret', (cx, 0, zb), 'hull')
    oct_ = lambda rx, z, d=0: [(rx * k * c, rx * s, z - d * max(0, c - .3)) for k, (c, s) in [(1.0, (1.0, .37)), (1.0, (.42, 1.0)), (1.0, (-.42, 1.0)), (1.0, (-1.0, .37)), (1.0, (-1.0, -.37)), (1.0, (-.42, -1.0)), (1.0, (.42, -1.0)), (1.0, (1.0, -.37))]]
    with t.at((cx, 0, 0)):
        with t.core():
            a, b = t.add(oct_(.565, zb)), t.add([(x, y, z) for x, y, z in oct_(.45, 2.08, .14)])
            for i in range(8):
                with t.of(rivet=.085): t.face([a[i], a[(i + 1) % 8], b[(i + 1) % 8], b[i]])
            t.face([b[0], b[1], b[6], b[7]]); t.face([b[1], b[2], b[5], b[6]]); t.face([b[2], b[3], b[4], b[5]])
        t.lathe([(.60, zb - .02), (.60, zb + .005)], 8, a0=math.radians(22.5), a1=math.radians(382.5), smooth=False)
        with t.at((-.17, .12, 2.08)):                                    # the mushroom he looks out under
            t.lathe([(.13, 0), (.13, .10)], 10, caps=False)
            for i in range(5):
                with t.of('dark'), t.drawn(), t.frame((.13 * math.cos(i * 1.257), .13 * math.sin(i * 1.257), .05), (-math.sin(i * 1.257), math.cos(i * 1.257), 0), (math.cos(i * 1.257), math.sin(i * 1.257), 0)): t.box(-.035, .035, -.008, .008, .004, .008)
            t.lathe([(0, .095), (.245, .095), (.25, .13), (.21, .18), (.12, .215), (0, .225)], 16)
        with t.frame((.50, 0, 1.79), (0, 1, 0), (.40, 0, .115)): t.panel(-.155, .155, -.12, .12, .03, .008); t.dome(.07, .05, 9, 2, .025)
        for s in (1, -1):                                                # doors at the back
            with t.frame((-.36, s * .355, 1.80), (-.33, -s * .36, 0), (-.36, s * .33, .10)): opening(t, [(-.18, -.18), (.18, -.18), (.18, .20), (-.18, .20)]); lid(t, [(-.20, -.20), (.20, -.20), (.20, .22), (-.20, .22)], -.21, -125, .018, more=lambda h: h.handle(.13, 0, rz=90)); t.hinge(-.21, .12, .09, .018, 90); t.hinge(-.21, -.12, .09, .018, 90)
        with t.frame((0, .51, 1.90), (1, 0, 0), (0, 1, .25)): t.disc(.03, .025, 6)
    tx, tz = cx + .50, 1.83
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, -.02, tz)):
        with g.of('steel'): g.lathe([(.035, .06), (.035, .30), (.028, .31)], 7, 'x', caps=False); g.tube([(.05, 0, -.045), (.32, 0, -.045)], .018, 5)
        with g.at((.30, 0, 0)), g.of('steel'): g.lathe([(.028, 0), (.018, .02), (.015, .30), (.022, .31), (.022, .34), (0, .34)], 6, 'x', caps=False)
        g.far_tube((.05, 0, 0), (.62, 0, 0), .04, .025)
    M.place('muzzle', (tx + .65, -.02, tz), 'gun'); M.place('muzzle_mg', (tx + .65, -.02, tz), 'gun'); M.place('hatch_commander', (cx - .45, 0, 1.72), 'turret')


def make():
    M = Model('FT', mats.common({'paint': mats.camo([GREEN, (.40, .32, .22), OCHRE], seed=33.0, size=.75, share=[.45, .22], wear=.6, dust=.55, mud_top=.7)}))
    hull(M)
    path = belt([(-1.38, .55, .24), (.92, 1.05, .11), (1.48, .66, .42), (1.10, .16, .10), (-1.0, .16, .10)])
    tracks(M, path, .70, .335, .165, thick=.045, bulge=.0, both=True)
    def front(m):                                                        # the great wooden wheel in its iron rim
        with m.of('steel'): m.lathe([(.36, -.10), (.41, -.10), (.41, .10), (.36, .10)], 20, 'y', caps=False)
        with m.of('wood'): m.lathe([(.36, .085), (.12, .085)], 20, 'y', caps=False); m.lathe([(.12, -.085), (.36, -.085)], 20, 'y', caps=False)
        m.lathe([(.13, .085), (.13, .11), (.06, .12), (.05, .16), (0, .16)], 10, 'y', caps=False)
        with m.drawn(), m.of('dark'):
            for i in range(9): z = -.32 + .08 * i; x = math.sqrt(max(0, .35 ** 2 - z * z)); m.poly([(-x, .09, z - .004), (-x, .09, z + .004), (x, .09, z + .004), (x, .09, z - .004)])
    wheels(M, front, [(1, 1.48, .66)], .70)
    wheels(M, lambda m: idler_or_sprocket(m, .22, .20, .05, .08, .10, 5, 12, tooth=12, tooth_out=.05, spoke=(.08, .06)), [(2, -1.38, .55)], .70)
    turret(M)
    M.place('exhaust', (-1.65, -.56, 1.36), turn=math.pi); M.place('hitch', (-2.1, 0, .6), turn=math.pi); M.place('smoke', (-1.0, 0, 1.75))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 5.0)

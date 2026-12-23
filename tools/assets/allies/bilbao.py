"""Armoured car Bilbao of 1932, built by the shipyard at Sestao on a Dodge lorry's chassis for the Assault Guards; some 50 were made. Run: tools/assets/blender tools/assets/allies/bilbao.py

no measures in print were to be had: es.wikipedia (Vehiculo blindado Bilbao) gives the chassis (Dodge 4x2 of 1930), eight men, two doors, seven windows, a turret with a 7 mm Hotchkiss.
length 5.1, width 1.95, height 2.75 are GUESSED from one photograph on Commons (no. 14, restored, in the car museum; Autometralladora Bilbao 2), taking the front tyre as 0.84 m; +-15 cm. The stern is guessed.
Dark grey as the restored one; the Guards' arms, words and number are left out.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from fit import *; from gear import wheels; from wheeled import *; import mats, sheet

R, XF, XR = .42, 1.92, -1.42


def window(m, x, y, w, h):
    """a plate on hinges over a window, a slit in it; the plate's frame, y runs up"""
    m.panel(x - w, x + w, y - h, y + h, .02, .008); m.hinge(x - w * .5, y + h, .10, .014); m.hinge(x + w * .5, y + h, .10, .014)
    with m.of('dark'), m.drawn(): m.box(x - w * .5, x + w * .5, y - .012, y + .012, .02, .024)


def hull(M):
    m = M.part('hull')
    with m.core(2): m.box(-2.20, 2.35, -.38, .38, .44, .62)
    # the bonnet with a ridge, the flanks that widen from it to the body
    with m.of(rivet=.09), m.core():
        f, b = 2.38, 1.12
        for s in (1, -1):
            q = lambda *p: m.poly([(x, y * s, z) for x, y, z in p], flip=s < 0)
            q((f, .36, .60), (b, .42, .60), (b, .42, 1.42), (f, .36, 1.40)); q((f, .36, 1.40), (b, .42, 1.42), (b, 0, 1.54), (f, 0, 1.50))
            q((b, .42, .56), (.76, .93, .56), (.76, .93, 1.56), (b, .42, 1.42)); q((b, .42, 1.42), (.76, .93, 1.56), (.69, .0, 1.63), (b, 0, 1.54))
        m.poly([(b, .42, .57), (b, -.42, .57), (.76, -.93, .57), (.76, .93, .57)])
        m.poly([(f, -.36, .60), (f, .36, .60), (f, .36, 1.40), (f, 0, 1.50), (f, -.36, 1.40)])
    A = [(.76, .93, .54), (-1.98, .93, .54)]; B = [(.76, .93, 1.56), (-1.98, .93, 1.56)]; C = [(.36, .80, 2.12), (-1.88, .80, 2.12)]
    with m.of(rivet=.09): casting(m, [A, B, C], bottom=True, smooth=False)
    with m.both():
        for x in (.70, -.92, -1.92): m.rivets((x, .932, .62), (x, .932, 1.52), (0, 1, 0), .09, .035)
        for z in (.60, 1.50): m.rivets((-1.92, .932, z), (.70, .932, z), (0, 1, 0), .09, .035)
        m.rivets((-1.90, .925, 1.60), (.66, .925, 1.60), (0, .56, .13), .09, .035); m.rivets((-1.84, .812, 2.085), (.36, .812, 2.085), (0, .56, .13), .09, .035)
        m.rivets((.725, .88, 1.60), (.40, .77, 2.08), (.56, 0, .40), .09, .035)
        with m.frame((.10, .93, 1.13), (-1, 0, 0), (0, 1, 0)): m.panel(-.31, .31, -.50, .42, .02); m.handle(.22, -.05, .12, rz=90); m.hinge(-.31, .25, .13, .015, 90); m.hinge(-.31, -.32, .13, .015, 90)
        with m.frame((.10, .875, 1.80), (-1, 0, 0), (0, .56, .13)): m.panel(-.27, .27, -.23, .12, .02)
        with m.frame((-.62, .868, 1.83), (-1, 0, 0), (0, .56, .13)): window(m, 0, 0, .15, .13)
        with m.frame((-1.62, .868, 1.83), (-1, 0, 0), (0, .56, .13)): window(m, 0, 0, .13, .15)
        with m.frame((1.72, .388, 1.02), (-1.26, .06, 0), (.06, 1.26, 0)):
            m.panel(-.42, .42, -.30, .30, .016)
            with m.at((0, 0, .016)): m.grille(-.35, .35, -.24, .24, 5, 0, .035, False)
    m.mark('body')
    with m.frame((.555, 0, 1.845), (0, 1, 0), (.56, 0, .40)):                 # the windscreen of plate with its two windows
        window(m, .36, .02, .24, .15); window(m, -.36, .02, .24, .15)
    with m.frame((2.38, 0, 1.0), (0, 1, 0), (1, 0, 0)):
        with m.core(2): m.box(-.30, .30, -.34, .38, 0, .03, False, .01)
        with m.at((0, 0, .03)): m.grille(-.23, .23, -.28, .32, 6, 0, .045, False)
        m.rivets((-.33, -.36, .004), (-.33, .36, .004), (0, 0, 1), .08, .035); m.rivets((.33, -.36, .004), (.33, .36, .004), (0, 0, 1), .08, .035)
    for y in (.50, -.50):
        with m.at((2.30, y, 1.16)): m.lathe([(.02, -.30), (.09, -.20), (.13, -.04), (.135, .0)], 12, 'x'); m.lamp(.13, .03)
        with m.fine(): m.tube([(2.16, y, 1.05), (2.12, y * .75, .84)], .03, 5)
    m.mark('front')
    with m.frame((-1.985, 0, 1.12), (0, -1, 0), (-1, 0, 0)): m.panel(-.36, .36, -.48, .42, .02); m.hinge(-.36, .25, .13, .015, 90); m.hinge(-.36, -.3, .13, .015, 90); m.handle(.24, 0, .12, rz=90)
    with m.frame((-1.93, 0, 1.84), (0, -1, 0), (-.56, 0, .10)): window(m, 0, 0, .20, .13)
    with m.both():
        arch(m, XF, R + .05, R + .13, .60, .97, 0, 140, 8, .09, [(XF - .58, .54), (XF - .74, .47)])
        with m.core(2): m.box(-.78, XF - .72, .62, .97, .44, .475)
        # round boxes over the wheels behind
        with m.core(2): m.prism([(XR - .56, .42)] + [(XR + .56 * math.cos(math.radians(a)), .62 + .46 * math.sin(math.radians(a))) for a in range(180, -1, -30)] + [(XR + .56, .42)], .90, 1.17)
        for a0 in range(0, 180, 30):
            a, b = math.radians(a0), math.radians(a0 + 30); m.rivets((XR + .52 * math.cos(a), 1.172, .62 + .42 * math.sin(a)), (XR + .52 * math.cos(b), 1.172, .62 + .42 * math.sin(b)), (0, 1, 0), .09, .035)
        for x, y in ((XF, .70), (XR, .85)):
            with m.at((x, 0, R)): m.cyl(.05, .20, y, 7, 'y')
    with m.core(1), m.of('steel'): m.tube([(2.46, -.92, .56), (2.66, -.66, .55), (2.70, 0, .55), (2.66, .66, .55), (2.46, .92, .56)], .045, 5)
    with m.fine():
        for y in (.32, -.32): m.box(2.30, 2.67, y - .025, y + .025, .52, .57)
    pipe(m, [(.6, -.50, .40), (-1.0, -.52, .36), (-2.30, -.55, .38)], .028, 6)
    with m.at((-.35, -.79, .475)): box(m, -.30, .30, -.13, .13, .20, 2)
    m.mark('fittings')


def turret(M):
    cx, zb, zr = -.72, 2.125, 2.70; r = .60; t = M.part('turret', (cx, 0, zb), 'hull')
    front = [(.60, .24), (.42, .52)]; back = [(r * math.cos(math.radians(a)), r * math.sin(math.radians(a))) for a in (90, 112, 134, 156)]; half = front + back
    with t.at((cx, 0, 0)):
        t.lathe([(.64, zb - .01), (.64, zb + .03), (.60, zb + .035)], 18, caps=False)
        with t.core(), t.of(rivet=.08): t.loft([plan(half, zb + .01), plan(half, zr)], (False, False), False)
        q = plan(half, zr - .03); n = len(q)
        for z in (zb + .07, zr - .04):
            for i in range(n): a, b = q[i], q[(i + 1) % n]; t.rivets((a[0], a[1], z), (b[0], b[1], z), (a[0] + b[0], a[1] + b[1], 0), .09, .035)
        # open above, with a rim; the floor of its shadow inside
        ins = plan(half, zr, .95); o = plan(half, zr)
        for i in range(n): j = (i + 1) % n; t.quad(o[i], o[j], ins[j], ins[i]); t.quad(ins[i], ins[j], (ins[j][0], ins[j][1], zr - .22), (ins[i][0], ins[i][1], zr - .22))
        with t.of('dark'): t.poly([(x, y, zr - .22) for x, y, _ in ins])
        for s in (1, -1):
            with t.frame((.51, s * .38, zb + .38), (.18 * s, -.28, 0), (.28, .18 * s, 0)): t.box(-.06, .06, -.05, .05, 0, .025, False, .008)
    tx, tz = cx + .60, zb + .30; g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)):
        with g.frame((0, 0, 0), (0, 1, 0), (1, 0, 0)): g.panel(-.12, .12, -.16, .16, .03)
        with g.core(2): g.lathe([(.10, .0), (.10, .06), (.06, .10), (0, .105)], 10, 'x', caps=False)
        with g.of('steel'): g.lathe([(.034, .08), (.034, .30), (.018, .32), (.018, .66), (.028, .67), (.028, .72), (0, .722)], 7, 'x'); g.tube([(.10, 0, -.06), (.36, 0, -.05)], .016, 5)
        g.far_tube((.08, 0, 0), (.72, 0, 0), .035, .025)
    M.place('muzzle', (tx + .72, 0, tz), 'gun'); M.place('muzzle_mg', (tx + .72, 0, tz), 'gun'); M.place('hatch_commander', (cx - .1, 0, zr - .1), 'turret')


def make():
    M = Model('Bilbao', mats.common({'paint': mats.paint((.300, .325, .310), wear=.3, dust=.4, mud_top=.6)})); hull(M)
    wheels(M, lambda q: tyre(q, R, .17, .62, 18, disc='flat', bolts=5), [(1, XF, R)], .78); wheels(M, lambda q: tyre(q, R, .16, .62, 16, dual=True, disc='deep', bolts=5), [(2, XR, R)], .87)
    turret(M); M.place('exhaust', (-2.30, -.55, .38), turn=math.pi); M.place('hitch', (-2.2, 0, .5), turn=math.pi); M.place('smoke', (1.8, 0, 1.5)); return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 5.1)

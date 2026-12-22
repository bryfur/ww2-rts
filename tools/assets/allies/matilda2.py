"""Infantry Tank Mk II (A12, Matilda II). Run: tools/assets/blender tools/assets/allies/matilda2.py

length 5.61 (6.00 over all), width 2.59, height 2.51; track 0.355        onwar.com (Matilda Mk. III, the same hull), en.wikipedia
no drawing at hand: shape and places after photographs of the tanks at Saumur (landmarkscout.com) and of a running one (en.wikipedia),
scaled by the measures; +-7 cm. The tanks of 1940 had the higher suspension and a Vickers beside the gun
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from british import *; import mats, sheet


def hull(M):
    m = M.part('hull'); w = .84
    low = [(-2.42, .46), (1.95, .42), (2.30, .56), (2.42, .74), (2.36, .94), (2.0, 1.06), (-2.45, 1.10), (-2.62, .80)]
    with m.core(): m.shell(low, w, {}, skip=())
    # cast nose: a drum between the horns
    with m.at((2.30, 0, .77)), m.core(2): m.lathe([(.0, -.70), (.20, -.68), (.27, -.60), (.27, .60), (.20, .68), (0, .70)], 12, 'y')
    # upper casting, rising to the turret ring; ridge lines run back beside the driver
    A = [(1.98, .30, 1.02), (1.80, .84, 1.02), (.90, .90, 1.02), (-.70, .90, 1.02), (-2.30, .90, 1.02), (-2.52, .60, 1.02)]
    B = [(1.42, .28, 1.30), (1.30, .55, 1.30), (.90, .88, 1.38), (-.70, .88, 1.40), (-2.22, .88, 1.34), (-2.45, .58, 1.30)]
    C = [(1.18, .27, 1.52), (1.08, .46, 1.52), (.80, .74, 1.535), (-.70, .74, 1.535), (-2.05, .72, 1.42), (-2.25, .50, 1.40)]
    casting(m, [A, B, C])
    for s in (1, -1):                                                     # the lockers either side of the driver, sloping to the front
        with m.core(2): m.hexa([(2.16, s * .56, .95), (2.16, s * .86, .95), (1.10, s * .88, .98), (1.30, s * .54, 1.0)][::s], [(2.0, s * .58, 1.10), (2.0, s * .86, 1.10), (1.05, s * .88, 1.36), (1.24, s * .56, 1.33)][::s], False)
    m.mark('body')
    with m.frame((1.70, 0, 1.165), (-.56, 0, .28), (.28, 0, .56)): m.panel(-.30, .22, -.26, .26, .03, .02)
    with m.frame((1.30, 0, 1.415), (0, 1, 0), (.22, 0, .24)):            # driver's visor
        m.box(-.20, .20, -.12, .10, 0, .05, False, .02); m.box(-.12, .12, -.04, .04, .045, .075, False, .01)
        with m.of('dark'), m.drawn(): m.box(-.09, .09, -.012, .012, .075, .079)
    with m.at((.98, .0, 1.53)): m.lathe([(.27, 0), (.27, .03), (.24, .045), (0, .05)], 14)
    for y in (.48, -.48): shackle(m, y, .72, 2.55); shackle(m, y, .68, -2.60, -1)
    for y in (.72, -.72): headlamp(m, 2.16, y, 1.20, .10, (2.06, y, 1.08))
    m.mark('front')
    with m.frame((-1.42, 0, 1.480), (-1.35, 0, -.115), (-.115, 0, 1.35)):  # engine covers: four long ribbed lids, louvres at the back
        for i in range(4): y = -.51 + .34 * i; m.panel(-.62, .40, y - .155, y + .155, .02); m.box(-.55, .34, y - .02, y + .02, .018, .05, False, .01); m.handle(-.45, y + .07)
        m.grille(.46, .78, -.62, .62, 6, 0, .04)
    for s in (1, -1): pipe(m, [(-1.95, s * .70, 1.46), (-2.25, s * .74, 1.42), (-2.50, s * .78, 1.28), (-2.62, s * .76, 1.02)], .055, 7)
    with m.frame((-2.53, 0, 1.18), (0, -1, 0), (-1, 0, .3)): m.panel(-.50, .50, -.10, .10, .02)
    m.mark('engine')
    # side armour outside the tracks with the mud chutes
    sk = [(1.92, .34), (2.30, .62), (2.66, 1.02), (2.60, 1.24), (2.30, 1.36), (-2.30, 1.33), (-2.66, 1.16), (-2.70, .80), (-2.34, .36)]
    with m.both():
        with m.core(2):
            m.poly([(x, 1.29, z) for x, z in sk], flip=True)
        m.poly([(x, 1.255, z) for x, z in sk])                             # one looks behind it past the bow
        for (x0, z0), (x1, z1) in zip(sk, sk[1:] + sk[:1]):
            if min(z0, z1) < 1.1: m.quad((x0, 1.255, z0), (x0, 1.29, z0), (x1, 1.29, z1), (x1, 1.255, z1))
        with m.frame((0, 1.29, 0), (1, 0, 0), (0, 1, 0)):                 # y runs down
            with m.of('dark'), m.drawn():
                for x in (1.42, .84, .26, -.32, -.90, -1.48): m.poly([(x - .20, -1.18, .006), (x + .20, -1.18, .006), (x + .20, -.94, .006), (x - .20, -.94, .006)])
            for x in (1.42, .84, .26, -.32, -.90, -1.48): m.box(x - .215, x + .215, -.94, -.92, 0, .025, False)
            for x in (1.25, .35, -.55, -1.45): m.panel(x - .17, x + .17, -.66, -.48, .015); m.hinge(x, -.67, .12, .014); m.handle(x, -.52, .08)
        m.rivets((-2.3, 1.29, 1.28), (2.3, 1.29, 1.30), (0, 1, 0), .16, .05); m.rivets((-2.2, 1.29, .42), (1.9, 1.29, .40), (0, 1, 0), .16, .05); m.rivets((-2.55, 1.29, .80), (2.35, 1.29, .80), (0, 1, 0), .16, .05)
        with m.core(): m.quad((-2.30, .86, 1.335), (2.30, .86, 1.365), (2.30, 1.29, 1.36), (-2.30, 1.29, 1.33))
        with m.core(2): m.quad((2.30, .86, 1.365), (2.62, .90, 1.24), (2.60, 1.29, 1.24), (2.30, 1.29, 1.36)); m.quad((-2.66, .88, 1.16), (-2.30, .86, 1.335), (-2.30, 1.29, 1.33), (-2.66, 1.29, 1.16))
        with m.of('dark'): m.box(-2.05, 1.95, 1.0, 1.24, .10, .36)       # the many small wheels, in the shade
        with m.core(2): m.box(.55, 1.35, .92, 1.25, 1.36, 1.50, False, .02)
    m.mark('skirts')
    with m.at((1.75, 1.07, 1.365)):
        with m.of('track'):
            for i in range(4): m.box(-.28 + .15 * i, -.15 + .15 * i, -.14, .14, 0, .05, False)
    with m.at((-.6, 1.08, 1.345)): tarp(m, 0, 0, 1.2, .11)
    with m.at((-.6, -1.08, 1.345)): box(m, -.50, .30, -.14, .14, .16, 2); m.shovel(-1.15, 0, .95)
    with m.at((1.75, -1.07, 1.365)): m.crowbar(-.1, 0, 1.0); m.axe(.0, .10, .7)
    rope(m, [(2.0, .35, 1.03), (1.55, .42, 1.20), (1.1, .60, 1.40), (.4, .84, 1.44)], .018)
    m.mark('fittings')


def turret(M):
    cx, zb = .28, 1.545; zr = 2.22
    t = M.part('turret', (cx, 0, zb), 'hull')
    low = [(.80, .24), (.66, .50), (.40, .68), (-.05, .76), (-.48, .74), (-.80, .58), (-.90, .22)]; high = [(.60, .20), (.50, .38), (.30, .52), (-.05, .60), (-.46, .60), (-.72, .48), (-.82, .18)]
    with t.at((cx, 0, 0)):
        t.lathe([(.74, 1.51), (.74, 1.57)], 20, caps=False)
        with t.core(): t.loft([plan(low, zb), plan(low, zb + .10), plan(between(low, high, .92), zr - .05), plan(high, zr, .95)], (True, True))
        with t.at((.56, 0, 1.90)), t.core(2): t.lathe([(0, -.40), (.24, -.39), (.29, -.34), (.30, -.25), (.30, .25), (.29, .34), (.24, .39), (0, .40)], 11, 'y', a0=math.radians(-5), a1=math.radians(165))
        with t.at((-.30, .22, zr)):                                       # cupola of 1940: round, two lids
            with t.core(2): t.lathe([(.31, -.02), (.30, .16), (.27, .18)], 14, caps=False)
            o = circle(.26, 14, a0=TAU / 28, a1=TAU + TAU / 28); t.lathe([(.27, .18), (.25, .182)], 14, caps=False); opening(t, o, .182)
            with t.at((0, 0, .182)): lid(t, [p for p in o if p[0] > -.01], .27, 100, .025); lid(t, [p for p in o if p[0] < .01], -.27, -100, .025)
            with t.frame((.305, 0, .09), (0, 1, 0), (1, 0, 0)):
                t.box(-.08, .08, -.035, .035, -.01, .02, False, .006)
                with t.of('glass'), t.drawn(): t.box(-.06, .06, -.02, .02, .02, .024)
        with t.at((-.28, -.30, zr)): t.box(-.24, .24, -.20, .20, 0, .03, False, .015); t.handle(.1, 0, .12); t.hinge(-.1, -.21, .1); t.hinge(.12, -.21, .1)
        with t.at((.20, .28, zr - .005)): periscope(t, .10, .07)
        for x, y in ((.42, .40), (.42, -.40), (-.62, .44), (-.62, -.44)):
            with t.at((x, y, zr - .02)): eye(t, .035)
        with t.at((-.05, -.80, 1.95)): discharger(t)
        with t.frame((-.10, .69, 1.92), (1, 0, 0), (0, 1, .25)): t.box(-.10, .10, -.05, .05, 0, .02, False, .01); t.disc(.04, .04, 8)
        with t.at((-.78, 0, 2.0)): t.box(-.22, .02, -.42, .42, -.25, .12, True, .02)      # stowage bin on the rear
        with t.at((-.70, .42, zr)): t.lathe([(.05, 0), (.045, .10), (.02, .16), (0, .17)], 7)
        with t.of('steel'), t.fine(): t.tube([(-.70, .42, zr + .15), (-.70, .42, zr + 1.4)], .005, 3)
        with t.at((-.92, 0, 2.15)): tarp(t, 0, 0, .8, .08, 'y')
    tx, tz = cx + .56, 1.90
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)):
        g.lathe([(.315, -.17), (.315, .17)], 7, 'y', a0=math.radians(50), a1=math.radians(125), caps=False)
        for y, f in ((-.17, 0), (.17, 1)): g.poly([(x, y, z) for x, z in circle(.315, 7, a0=math.radians(-35), a1=math.radians(40))], flip=bool(f))
        with g.at((.28, -.26, .02)): water_mg(g, .22, .055)
        g.box(.30, .42, -.08, .08, -.10, .09)
    b = M.part('barrel', (tx, 0, tz), 'gun', recoil=.25)
    with b.at((tx, 0, tz)): pounder(b, .30)
    M.place('muzzle', (tx + 1.42, 0, tz), 'gun'); M.place('muzzle_mg', (tx + .56, -.26, tz), 'gun'); M.place('hatch_commander', (cx - .30, .22, zr + .18), 'turret')


def make():
    M = Model('Matilda2', mats.common({'paint': paint(101.0, 1.6, mud_top=.7)}))
    hull(M)
    path = belt([(-2.34, .80, .36), (-1.5, 1.14, .08), (1.6, 1.16, .08), (2.36, .84, .38), (1.80, .19, .14), (-2.05, .19, .14)])
    tracks(M, path, 1.065, .355, .150, thick=.04, both=True)
    wheels(M, lambda q: idler_or_sprocket(q, .37, .26, .06, .10, .03, 6, 16, plate=True), [(1, 2.36, .84)], 1.065)
    wheels(M, lambda q: idler_or_sprocket(q, .35, .26, .06, .14, .03, 6, 14, tooth=14, tooth_out=.04, plate=True), [(2, -2.34, .80)], 1.065)
    turret(M)
    M.place('exhaust', (-2.62, .76, 1.02), turn=math.pi); M.place('exhaust_2', (-2.62, -.76, 1.02), turn=math.pi); M.place('hitch', (-2.65, 0, .7), turn=math.pi); M.place('smoke', (-1.5, 0, 1.5))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 5.7)

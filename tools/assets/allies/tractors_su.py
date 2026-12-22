"""Soviet artillery tractors: T-20 Komsomolets (armoured, for the 45 mm gun) and STZ-5. Run: tools/assets/blender tools/assets/allies/tractors_su.py [STZ5]

T-20: length 3.45, width 1.86, height 1.58                              en.wikipedia (Komsomolets armored tractor)
STZ-5: length 4.15, width 1.855, height 2.36                            en.wikipedia (STZ-5)
no drawings at hand: shape after photographs there (one T-20 in Moscow, one in Helsinki; an STZ-5 in Hungarian hands from in front);
places scaled by the measures: +-6 cm on the T-20, +-10 cm behind the cab of the STZ-5
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from wheeled import bed, tilt, crates; from soviet import paint; import mats, sheet


def road(q):
    with q.of('rubber'): q.lathe([(.18, -.05), (.185, -.03), (.185, .03), (.18, .05), (.15, .05)], 12, 'y', caps=False)
    q.lathe([(.15, .045), (.13, .01), (.055, .015), (.045, .06), (0, .06)], 12, 'y', caps=False); holes(q, .095, .028, 6, .016)


def t20(M):
    m = M.part('hull'); w = .66
    low = [(-1.55, .36), (1.25, .34), (1.62, .56), (1.66, .74), (.98, .96), (-1.60, .92), (-1.66, .62)]
    with m.core(): m.shell(low, w, {1: .08, 2: .08, 3: .09, 6: .09})
    with m.core(), m.of(rivet=.08):                                      # the cab, leaning in on all sides
        m.hexa([(1.02, -.70, .92), (1.02, .70, .92), (-.12, .76, .90), (-.12, -.76, .90)], [(.62, -.58, 1.42), (.62, .58, 1.42), (-.10, .60, 1.44), (-.10, -.60, 1.44)], False)
    m.mark('body')
    n = (.50, 0, .40)
    with m.frame((.82, 0, 1.17), (0, 1, 0), n):                          # y runs up; gunner right, driver left
        m.box(.10, .44, -.10, .12, 0, .03, False, .01); m.box(.18, .36, -.02, .05, .028, .05, False, .008); m.hinge(.2, .13, .08); m.hinge(.36, .13, .08)
        with m.of('dark'), m.drawn(): m.box(.20, .34, .005, .022, .05, .054)
        with m.at((-.28, .02, 0)): m.lathe([(.17, 0), (.17, .05), (.13, .10), (.09, .11)], 12, caps=False); m.dome(.10, .08, 10, 2, .08)
    with m.at((.96, -.28, 1.26)): mg(m, .38, .014, .024)
    with m.at((.25, 0, 1.432)):
        m.panel(-.28, .30, .02, .52, .02); m.handle(.1, .27); opening(m, [(-.24, -.48), (.26, -.48), (.26, -.06), (-.24, -.06)]); lid(m, [(-.28, -.52), (.30, -.52), (.30, -.02), (-.28, -.02)], -.29, -100, .02, more=lambda h: h.handle(.1, -.27))
        for s in (1, -1): m.hinge(-.29, s * .15, .09, .014, 90); m.hinge(-.29, s * .4, .09, .014, 90)
    with m.both():
        with m.frame((.36, .665, 1.17), (1, .0, 0), (0, .52, .15)): m.box(-.13, .13, -.10, .10, 0, .025, False, .01); m.hinge(-.05, -.11, .08); m.hinge(.08, -.11, .08)
    with m.frame((1.32, 0, .85), (-.68, 0, .22), (.22, 0, .68)):
        with m.of(rivet=.07): m.panel(-.22, .22, -.55, -.05, .012); m.panel(-.22, .22, .05, .55, .012)
        with m.at((.0, .30, .012)):                                      # spare wheel on the nose, right
            with m.of('rubber'): m.lathe([(.16, 0), (.185, .02), (.185, .07), (.16, .09), (.13, .09)], 12, caps=False)
            m.disc(.13, .05, 10)
    headlamp(m, 1.20, .62, 1.06, .075, (1.14, .62, .93)); headlamp(m, 1.20, -.62, 1.06, .075, (1.14, -.62, .93))
    for y in (.42, -.42): shackle(m, y, .62, 1.65)
    m.mark('cab')
    # behind the cab: engine cover in the middle, a bench along each side facing out, their backs folded up
    with m.core(2):
        m.box(-1.60, -.12, -.36, .36, .90, 1.22, False, .02); m.box(-1.62, -.12, -.90, .90, .88, .93)
        for s in (1, -1): m.hexa([(-.14, s * .40, .93), (-.14, s * .92, .93), (-1.55, s * .92, .93), (-1.55, s * .40, .93)][::s], [(-.14, s * .40, 1.17), (-.14, s * .80, 1.17), (-1.55, s * .80, 1.17), (-1.55, s * .40, 1.17)][::s], False)
        m.box(-1.66, -1.62, -.90, .90, .92, 1.36)
    with m.of('leather'), m.core(2):
        for s in (1, -1): m.box(-1.50, -.20, *sorted((s * .42, s * .80)), 1.17, 1.24, False, .02); m.hexa([(-.20, s * .32, 1.22), (-.20, s * .38, 1.22), (-1.50, s * .38, 1.22), (-1.50, s * .32, 1.22)][::s], [(-.20, s * .24, 1.56), (-.20, s * .30, 1.56), (-1.50, s * .30, 1.56), (-1.50, s * .24, 1.56)][::s], False)
    with m.at((-.95, 0, 1.22)): m.grille(-.50, .20, -.18, .18, 9, 0, .02)
    with m.at((-.35, 0, 1.22)): m.disc(.07, .04, 8)
    line = [(1.72, .52), (1.68, .68), (1.55, .81), (1.32, .88), (.95, .905), (-1.55, .885), (-1.72, .78)]
    with m.both(): fender(m, line, .64, .93, lip=.04)
    with m.at((-1.68, 0, .70)): hook(m, 1.3)
    tarp(m, -1.40, 0, .60, .08, 'y', z=1.22); 
    with m.at((-.75, .915, 1.05)): m.shovel(0, 0, .9)
    with m.at((-.75, -.915, 1.05)): m.crowbar(0, 0, 1.0)
    rope(m, [(1.5, -.1, .81), (1.25, -.35, .885), (1.05, .0, .95)], .013); pipe(m, [(-1.4, .5, .60), (-1.74, .52, .56)], .03, 6)
    m.mark('fittings')
    W = [.86, .30, -.28, -.84]
    with m.both():
        for a, b in ((W[0], W[1]), (W[2], W[3])):
            for x, k in ((a, 1), (b, -1)): m.prism([(x - .05, .22), (x + .05, .22), (x - .12 * k + .05, .50), (x - .12 * k - .05, .50)], w + .22, w + .255, (False, True))
            c = (a + b) / 2; m.prism([(c - .06, .24), (c + .06, .24), (c + .05, .54), (c - .05, .54)], w, w + .22, (False, True))
            with m.of('steel'), m.at((0, w + .18, .49)): m.lathe([(.035, b + .13), (.045, b + .16), (.045, a - .16), (.035, a - .13)], 6, 'x')
        for x, z in ((.55, .74), (-.55, .73)):
            with m.at((x, 0, z)): m.cyl(.03, w - .01, w + .08, 6, 'y')
    m.mark('gear')
    path = belt([(-1.40, .46, .19), (-.55, .73, .072), (.55, .74, .072), (1.30, .57, .24)] + [(x, .225, .185) for x in W])
    tracks(M, path, .80, .20, .087, thick=.028, horn=.05)
    wheels(M, road, [(i + 1, x, .225) for i, x in enumerate(W)], .80); wheels(M, lambda m: road_wheel(m, .07, .12, .015, dish=.01, hub=.4, hub_out=.02, n=8), [(5, .55, .74), (6, -.55, .73)], .80)
    wheels(M, lambda m: (idler_or_sprocket(m, .24, .14, .05, .07, .03, 6, 14, tooth=14, tooth_out=.035, plate=True), holes(m, .15, .04, 6, .072)), [(7, 1.30, .57)], .80); wheels(M, lambda m: idler_or_sprocket(m, .19, .14, .035, .05, .03, 6, 12, spoke=(.05, .04)), [(8, -1.40, .46)], .80)
    M.place('hitch', (-1.8, 0, .70), turn=math.pi); M.place('hatch_commander', (.26, -.27, 1.436)); M.place('exhaust', (-1.74, .52, .56), turn=math.pi); M.place('smoke', (-1.0, 0, 1.25)); M.place('muzzle_mg', (1.36, -.28, 1.26)); k = 2
    for s in (1, -1):
        for i in range(3): M.place(f'seat_{k}', (-.42 - .43 * i, s * .53, 1.24), turn=s * math.pi / 2); k += 1


def stz5(M):
    m = M.part('hull')
    for s in (1, -1): m.box(-1.95, 1.95, *sorted((s * .52, s * .40)), .52, .70)
    m.box(-1.95, 1.90, -.42, .42, .42, .66)
    zf = .92; w = .88; f = 1.96
    with m.core():                                                       # the cab over the engine, rounded at its front corners
        o = [(f, .62), (f - .12, w), (.82, w)]; r0 = plan(o, zf); r1 = plan(o, 1.52); r2 = plan([(f - .10, .58), (f - .20, w * .95), (.84, w * .95)], 2.10); r3 = plan([(f - .16, .52), (f - .26, w * .88), (.88, w * .88)], 2.18)
        m.loft([r0, r1, r2, r3], (True, True), False)
    with m.last(): m.hexa([(.82, -w, .60), (f, -w, .60), (f, w, .60), (.82, w, .60)], [(.86, -w * .9, 2.17), (f - .18, -w * .9, 2.17), (f - .18, w * .9, 2.17), (.86, w * .9, 2.17)], False)
    with m.of('glass'):
        X = lambda z: f - .10 * (z - 1.52) / .58 + .006
        for a, b in ((-.56, -.03), (.03, .56)): m.poly([(X(1.58), a, 1.58), (X(1.58), b, 1.58), (X(2.03), b * .95, 2.03), (X(2.03), a * .95, 2.03)])
        for s in (1, -1): m.poly([(1.68, s * (w + .004), 1.56), (1.00, s * (w + .004), 1.56), (1.00, s * (w * .955 + .004), 2.04), (1.66, s * (w * .955 + .004), 2.04)], flip=s < 0)
        m.poly([(.812, -.5, 1.62), (.812, .5, 1.62), (.825, .5, 1.98), (.825, -.5, 1.98)], flip=True)
    with m.frame((f, 0, 1.18), (0, 1, 0), (1, 0, 0)):                     # the narrow radiator
        m.prism_flat(rounded([(-.27, -.44), (.27, -.44), (.27, .36), (-.27, .36)], [0, 0, .08, .08], 2), .05, .05)
        with m.of('steel'): m.poly([(-.21, -.38, .054), (.21, -.38, .054), (.21, .29, .054), (-.21, .29, .054)])
        with m.drawn(), m.of('dark'):
            for i in range(7): y = -.19 + .058 * i; m.poly([(y, -.38, .058), (y + .02, -.38, .058), (y + .02, .29, .058), (y, .29, .058)])
    with m.both():
        with m.drawn(), m.of('dark'):
            for x in (1.74, .94): m.poly([(x, w + .004, 1.0), (x, w + .004, 2.05), (x + .01, w + .004, 2.05), (x + .01, w + .004, 1.0)])
        with m.frame((1.0, w, 1.38), (1, 0, 0), (0, 1, 0)): m.handle(.06, 0, .1)
    headlamp(m, f + .05, .62, 1.36, .10); headlamp(m, f + .05, -.62, 1.36, .10)
    m.box(f - .02, f + .08, -.62, .62, .70, .82); m.mark('cab')
    bed(m, -2.10, .68, .90, 1.06, .42, 3, posts=3); tilt(m, -2.10, .68, .87, 1.48, 2.34, hoops=4, back=False)
    crates(m, -.6, 0, 1.06, [(0, .3, .7, .5, .4, 0), (-.7, -.2, .6, .5, .35, 4)])
    line = [(2.02, .62), (1.96, .78), (1.80, .87), (1.45, .90), (-1.70, .88), (-1.92, .80), (-2.02, .66)]
    with m.both(): fender(m, line, .56, .925, lip=.04)
    with m.both():
        for a, b in ((.95, .42), (-.35, -.88)):
            c = (a + b) / 2; m.prism([(a, .20), (a + .06, .26), (c + .07, .46), (c - .07, .46), (b - .06, .26), (b, .20), (c, .30)], .84, .89, (False, True))
            with m.at((c, 0, .42)): m.lathe([(.06, .52), (.06, .92), (0, .92)], 8, 'y', caps=False)
        for x in (.70, -.62):
            with m.at((x, 0, .74)): m.cyl(.03, .52, .66, 6, 'y')
    with m.at((-1.98, 0, .62)): hook(m, 1.3)
    m.box(-1.6, -.9, .54, .88, .90, .97) ; tarp(m, .74, 0, 1.3, .07, 'y', z=2.18)
    pipe(m, [(.76, -.86, .95), (.76, -.90, 1.9), (.74, -.90, 2.28), (.66, -.90, 2.36)], .035, 6); rope(m, [(2.05, .4, .80), (2.10, 0, .66), (2.05, -.4, .80)], .015)
    m.mark('fittings')
    W = [.95, .42, -.35, -.88]
    path = belt([(-1.62, .47, .22), (-.62, .76, .07), (.70, .77, .07), (1.60, .52, .27)] + [(x, .20, .16) for x in W])
    tracks(M, path, .74, .31, .105, thick=.035, horn=.05)
    wheels(M, lambda q: road_wheel(q, .155, .24, .03, dish=.02, hub=.4, hub_out=.02, n=11), [(i + 1, x, .20) for i, x in enumerate(W)], .74); wheels(M, lambda q: road_wheel(q, .07, .18, .02, dish=.01, hub=.4, hub_out=.02, n=8), [(5, .70, .77), (6, -.62, .76)], .74)
    wheels(M, lambda q: idler_or_sprocket(q, .26, .20, .05, .09, .03, 6, 14, tooth=14, tooth_out=.035, spoke=(.09, .06)), [(7, 1.60, .52)], .74); wheels(M, lambda q: idler_or_sprocket(q, .21, .20, .04, .06, .03, 5, 12, spoke=(.07, .05)), [(8, -1.62, .47)], .74)
    M.place('hitch', (-2.1, 0, .62), turn=math.pi); M.place('seat_driver', (1.25, .4, 1.15)); M.place('exhaust', (.66, -.9, 2.36), turn=math.pi); M.place('smoke', (1.5, 0, 1.5))


def make(kind='Komsomolets'):
    kind = 'STZ5' if kind == 'STZ5' else 'Komsomolets'
    M = Model(kind, mats.common({'paint': paint(mud_top=.6, dust=.55)})); (stz5 if kind == 'STZ5' else t20)(M)
    if kind == 'STZ5': M.most = {('hull', 1): 1300, ('hull', 2): 360}
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 3.9)

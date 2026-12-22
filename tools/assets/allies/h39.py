"""Hotchkiss H 35 and H 39. Run: tools/assets/blender tools/assets/allies/h39.py [H35]

length 4.22, width 1.95, height 2.15                                 onwar.com (H-39), en.wikipedia (Hotchkiss H35)
cast hull 34 mm; six road wheels in three pairs on bell cranks       the same
turret: APX-R, measured on the drawing of the R 35 (see french.py)
no drawing was at hand: heights and places are taken from photographs of the H 39 at Saumur (landmarkscout.com) and at Latrun and of an
H 35 of 1935 (en.wikipedia), scaled by the three measures above; +-6 cm. That is a guess in part.
The H 39 has the high engine cover, the H 35 the low sloping one. Both with the short SA 18 gun, as they were in 1939.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from french import *; import mats, sheet

WHEELS = [1.10, .72, .22, -.17, -.67, -1.06]
TOP = .665


def hull(M, old):
    m = M.part('hull'); w = .60
    low = [(-1.72, .40), (1.62, .38), (1.98, .50), (2.09, .68), (2.04, .86), (1.90, .97), (1.02, 1.07), (-1.88, 1.02), (-1.94, .80)]
    with m.core(): m.shell(low, w, {}, skip=(5,))
    with m.core():                                                    # the nose spreads over the tracks behind the sprockets
        for s in (1, -1): m.poly([(1.90, s * .60, .97), (1.70, s * .72, .985), (1.02, s * .76, 1.03), (1.02, s * .60, 1.07)], flip=s < 0)
        m.quad((1.90, -.60, .97), (1.90, .60, .97), (1.02, .60, 1.07), (1.02, -.60, 1.07))
    e = (-1.55, 1.405) if not old else (-1.58, 1.16); f = 1.40 if not old else 1.27
    A = [(1.05, .40, 1.05), (1.00, .60, 1.05), (.72, .775, 1.02), (-.50, .775, 1.02), (-1.70, .775, 1.01), (-1.82, .69, 1.01), (-1.86, .50, 1.01)]
    B = [(.74, .37, 1.34), (.70, .47, 1.34), (.50, .60, 1.35), (-.50, .60, 1.35), (e[0], .60 if not old else .68, e[1] - .06), (e[0] - .10, .55, e[1] - .07), (e[0] - .13, .42, e[1] - .07)]
    C = [(.67, .34, 1.415), (.63, .42, 1.42), (.46, .53, 1.42), (-.50, .53, 1.42), (e[0] + .02, .54 if not old else .62, e[1]), (e[0] - .06, .50, e[1]), (e[0] - .08, .40, e[1])]
    casting(m, [A, B, C])
    m.mark('body')
    with m.frame((.89, .20, 1.21), (0, 1, 0), (.29, 0, .31)):          # driver's flap, left of the middle; y runs up
        m.box(-.24, .20, -.17, .19, -.01, .035, False, .015); m.box(-.17, .13, -.05, .08, .03, .06, False, .02)
        with m.of('dark'), m.drawn(): m.box(-.10, .07, .0, .025, .06, .064)
        for x in (-.15, .12): m.hinge(x, .20, .10, .018)
    with m.frame((1.02, 0, 1.07), (.88, 0, -.10), (.10, 0, .88)):      # on the nose: two round covers, the name in the casting; y to the left
        for y in (.32, -.27):
            with m.at((.30, y, .0)): m.disc(.20, .025, 14, .015); m.handle(0, 0, .12)
        m.rivets((.62, -.5, 0), (.62, .5, 0), (0, 0, 1), .16, .04)
    with m.frame((2.075, 0, .74), (0, 1, 0), (.2, 0, .02)), m.drawn(): m.panel(-.20, .20, -.05, .05, .012)
    for y in (.38, -.38): shackle(m, y, .56, 2.05); shackle(m, y, .62, -1.90, -1)
    headlamp(m, 1.86, .80, 1.10, .085, (1.80, .80, .985))
    m.mark('front')
    # engine cover
    z = lambda x: 1.42 if x > -.5 else 1.42 + (e[1] - 1.42) * (x + .5) / (e[0] + .5)
    sl = (z(-1.4) - z(-.6)) / .8
    with m.frame((-.55, 0, z(-.55)), (-1, 0, sl), (sl, 0, 1)):
        for s in (1, -1): m.box(.10, .92, *sorted((s * .06, s * .47)), -.01, .02, False, .01)
        with m.at((0, 0, .02)): m.grille(.16, .52, .12, .42, 8, 0, .02); m.grille(.16, .86, -.42, -.12, 14, 0, .02)
        m.handle(.72, .27); m.hinge(.10, .2, .1, .014, 90); m.hinge(.10, -.2, .1, .014, 90)
    m.mark('deck')
    line = [(2.02, .72), (1.99, .84), (1.90, .945), (1.76, .985), (.9, .995), (-1.62, .995), (-1.86, .95), (-2.08, .80)]
    with m.both(): fender(m, line, .60, .975)
    with m.at((0, .88, 0)):                                            # silencer on the left mudguard behind, tail pipe down over the stern
        with m.at((0, 0, 1.13)), m.of('rust'): m.lathe([(.06, -1.45), (.095, -1.42), (.095, -.62), (.06, -.59)], 9, 'x')
        for x in (-1.30, -.75): m.box(x - .02, x + .02, -.10, .10, .99, 1.05, False)
    pipe(m, [(-1.44, .88, 1.13), (-1.62, .87, 1.12), (-1.86, .80, 1.05), (-1.98, .76, .90)], .045, 7)
    with m.at((0, -.86, .997)): box(m, .30, .78, -.09, .10, .14, 2); m.shovel(-.45, .02, .95); m.crowbar(-.3, .11, 1.3)
    with m.at((0, .86, .997)): box(m, .10, .62, -.08, .10, .10, 2); m.axe(-.15, -.06, .6)
    rope(m, [(-1.2, -.80, 1.02), (-1.45, -.92, 1.02), (-1.62, -.80, 1.02), (-1.45, -.68, 1.02), (-1.2, -.76, 1.02)], .015)
    tarp(m, -1.50, 0, .74, .07, 'y', z=z(-1.50) - .005)
    with m.frame((-1.93, 0, .93), (0, -1, 0), (-1, 0, .1)):
        m.box(-.08, .08, -.08, .08, 0, .09, False, .01)
        with m.at((.38, -.02, 0)): cocarde_or_flag(m)
    m.mark('fittings')
    with m.both():                                                     # three pairs of bell cranks with springs between them
        for a, b in zip(WHEELS[::2], WHEELS[1::2]):
            crank(m, a, 1, .235, TOP, .74, .955); crank(m, b, -1, .235, TOP, .74, .955)
            spring(m, b + .03, a - .03, TOP, .86, .055, 4)
            c = (a + b) / 2; m.prism([(c - .06, .28), (c + .06, .28), (c + .05, .52), (c - .05, .52)], .60, .92, (False, True))
    m.mark('suspension')


def cocarde_or_flag(m):
    with m.drawn():
        for i, c in enumerate(('blue', 'white', 'red')):
            with m.of(c): m.poly([(-.03 - .03 * i + .045, -.06, .006), (-.03 - .03 * i + .075, -.06, .006), (-.03 - .03 * i + .075, .06, .006), (-.03 - .03 * i + .045, .06, .006)])


def make(kind='H39'):
    kind, _, rich = kind.partition('.'); old = kind == 'H35'
    M = Model(kind + _ + rich, mats.common({'paint': three_tone(9.0, .85, mud_top=.55) if not old else two_tone(5.0, .75, mud_top=.55)}))
    hull(M, old)
    path = belt([(-1.80, .45, .27), (-1.02, .80, .085), (.35, .80, .085), (1.70, .58, .33)] + [(x, .235, .20) for x in WHEELS])
    tracks(M, path, .81, .26, .095, thick=.03, horn=.05)
    wheels(M, lambda m: road_wheel(m, .20, .20, .035, dish=.02, hub=.35, hub_out=.02, n=11), [(i + 1, x, .235) for i, x in enumerate(WHEELS)], .81)
    wheels(M, lambda m: road_wheel(m, .085, .16, .02, dish=.01, hub=.4, hub_out=.02, n=8), [(7, .35, .80), (8, -1.02, .80)], .81)
    wheels(M, lambda m: (idler_or_sprocket(m, .315, .20, .05, .16, .05, 6, 16, tooth=16, tooth_out=.04, plate=True), [holes(m, .10, .014, 9, .16)]), [(9, 1.70, .58)], .81)
    wheels(M, lambda m: idler_or_sprocket(m, .265, .20, .05, .08, .03, 6, 14, spoke=(.10, .08)), [(10, -1.80, .45)], .81)
    apx_r(M, .02, 1.445)
    M.place('exhaust', (-1.98, .76, .90), turn=math.pi); M.place('hitch', (-2.0, 0, .85), turn=math.pi); M.place('smoke', (-1.0, 0, 1.45))
    if rich: import stow; stow.more(M, kind)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 4.25)

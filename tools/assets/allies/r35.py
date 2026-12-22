"""Renault R 35. Run: tools/assets/blender tools/assets/allies/r35.py

length 4.02, width 1.87, height 2.13-2.15                            onwar.com, en.wikipedia (Renault R35)
cast hull 32-40 mm, turret APX-R, five road wheels                   onwar.com
places of everything: measured on the four-view drawing by G. Bradford shown at onwar.com; photographs of the tank at Saumur
guessed: small fittings, stowage, the camouflage's outline
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from french import *; import mats, sheet

WHEELS = [1.00, .54, -.07, -.53, -1.14]


def hull(M):
    m = M.part('hull'); w = .60
    low = [(-1.72, .38), (1.55, .36), (1.80, .46), (1.845, .70), (1.76, .94), (.90, 1.03), (-1.72, 1.02), (-1.74, .60)]
    with m.core(): m.shell(low, w)
    A = [(.93, .40, 1.03), (.91, .62, 1.03), (.80, .71, 1.02), (.20, .755, 1.01), (-.60, .755, 1.01), (-1.52, .70, 1.01), (-1.66, .60, 1.01), (-1.70, .40, 1.01)]
    B = [(.80, .38, 1.20), (.78, .58, 1.20), (.70, .68, 1.21), (.20, .735, 1.24), (-.60, .735, 1.24), (-1.50, .68, 1.20), (-1.62, .58, 1.19), (-1.66, .40, 1.19)]
    C = [(.58, .32, 1.35), (.56, .46, 1.355), (.50, .56, 1.36), (.15, .64, 1.375), (-.60, .64, 1.37), (-1.44, .60, 1.31), (-1.54, .52, 1.30), (-1.57, .38, 1.30)]
    casting(m, [A, B, C])
    m.mark('body')
    with m.at((1.02, .11, 1.01), ry=5.5): m.panel(-.13, .27, -.27, .27, .02); m.hinge(.28, -.2, .08, .012, 90); m.hinge(.28, .2, .08, .012, 90)      # the driver's two flaps
    with m.frame((.75, .12, 1.24), (0, 1, 0), (.26, 0, .32)):
        m.panel(-.27, .27, -.18, .14, .02); m.box(-.12, .12, -.07, .07, .015, .06, False, .02)
        with m.of('dark'), m.drawn(): m.box(-.08, .08, -.01, .015, .06, .064)
    with m.at((1.40, -.37, .985), ry=6): m.panel(-.18, .20, -.25, .24, .02); m.disc(.10, .035, 12)
    with m.at((1.08, -.38, 1.015), ry=6): m.lathe([(.19, 0), (.19, .02), (.16, .03), (0, .03)], 14); m.handle(0, 0)
    for y in (.40, -.40): shackle(m, y, .72, 1.84); shackle(m, y, .52, -1.75, -1)
    with m.frame((1.835, -.13, .78), (0, 1, 0), (1, 0, .2)), m.drawn(): m.disc(.10, .012, 14)
    headlamp(m, 1.72, .49, 1.10, .085, (1.60, .49, .96)); headlamp(m, 1.42, .83, 1.12, .04, (1.40, .83, 1.02))
    m.mark('front')
    with m.frame((-.60, 0, 1.372), (-.95, 0, -.07), (-.07, 0, .95)):  # engine cover; x runs to the rear, y to the right
        m.box(.16, .92, .03, .56, -.02, .02, False, .01); m.box(.60, .88, -.55, -.03, -.02, .02, False, .01); m.box(.20, .50, -.52, -.16, -.02, .02, False, .01)
        with m.at((0, 0, .02)): m.grille(.44, .86, .08, .50, 9, 0, .02); m.grille(.63, .85, -.50, -.08, 5, 0, .02); m.grille(.23, .46, -.48, -.20, 5, 0, .02)
        with m.at((.54, -.05, 0)): m.disc(.07, .05, 10)
    line = [(1.94, .84), (1.88, .93), (1.76, 1.0), (1.60, 1.018), (-1.45, 1.018), (-1.68, .97), (-1.93, .78)]
    with m.both(): fender(m, line, .60, .935)
    with m.at((0, .845, 1.145)), m.of('rust'): m.lathe([(.07, -1.38), (.105, -1.35), (.105, -.62), (.07, -.59)], 9, 'x')
    for x in (-1.25, -.75): m.box(x - .02, x + .02, .76, .93, 1.018, 1.06, False)
    pipe(m, [(-1.37, .845, 1.17), (-1.62, .80, 1.19), (-1.72, .55, 1.19), (-1.75, .30, 1.17)], .045, 7, False)
    with m.at((0, .12, 1.13)), m.of('rust'): m.lathe([(.05, -1.60), (.09, -1.62), (.09, -1.84), (.05, -1.86)][::-1], 8, 'x')
    with m.frame((-1.74, .16, .83), (0, -1, 0), (-1, 0, 0)):           # spare wheel and doors on the stern
        with m.of('rubber'): m.lathe([(.20, 0), (.20, .07), (.17, .09), (.11, .09)], 14, caps=False)
        m.disc(.11, .06, 10)
    with m.frame((-1.735, 0, .82), (0, -1, 0), (-1, 0, 0)): m.panel(-.52, -.40, -.24, .24, .02); m.panel(.16, .50, -.24, .24, .02); m.handle(.22, 0, rz=90)
    with m.at((0, .85, 1.02)): box(m, .30, .86, -.09, .08, .13, 2); m.shovel(-.10, -.05, .9); m.crowbar(-.1, .03, 1.1)
    with m.at((0, -.83, 1.02)): box(m, .34, .82, -.09, .10, .15, 2); box(m, -1.0, .10, -.09, .10, .12, 3); m.axe(-1.25, .0, .6)
    rope(m, [(1.55, -.80, 1.03), (1.15, -.84, 1.03), (.95, -.76, 1.03)], .014)
    m.mark('fittings')
    with m.both():
        crank(m, 1.00, -1, .235, .62, .735, .93)
        m.prism([(1.36, .30), (1.42, .36), (1.30, .62), (1.20, .66), (1.12, .60)], .70, .80, (False, True)); spring(m, .72, 1.10, .62, .85, .06, 4)
        for a, b in ((.54, -.07), (-.53, -1.14)):
            crank(m, a, 1, .235, .62, .735, .93); crank(m, b, -1, .235, .62, .735, .93); spring(m, b + .10, a - .10, .62, .85, .06, 5)
            c = (a + b) / 2; m.prism([(c - .10, .26), (c + .10, .26), (c + .08, .38), (c - .08, .38)], .74, .94, (False, True))
    m.mark('suspension')


def make(kind='R35'):
    kind, _, rich = kind.partition('.'); M = Model(kind + _ + rich, mats.common({'paint': two_tone(7.0, .9, a=GREEN, b=OCHRE, mud_top=.55)}))
    hull(M)
    path = belt([(-1.70, .38, .245), (-1.20, .765, .08), (-.27, .775, .08), (.62, .78, .08), (1.67, .53, .285)] + [(x, .235, .195) for x in WHEELS])
    tracks(M, path, .785, .265, .09, thick=.03, horn=.05)
    wheels(M, lambda m: road_wheel(m, .195, .20, .035, dish=.02, hub=.35, hub_out=.02, n=11), [(i + 1, x, .235) for i, x in enumerate(WHEELS)], .785)
    wheels(M, lambda m: road_wheel(m, .08, .16, .02, dish=.01, hub=.4, hub_out=.02, n=8), [(6, .62, .775), (7, -.27, .77), (8, -1.20, .76)], .785)
    wheels(M, lambda m: (idler_or_sprocket(m, .275, .20, .05, .13, .05, 6, 16, tooth=16, tooth_out=.04, plate=True), holes(m, .19, .02, 10, .10)), [(9, 1.67, .53)], .785)
    wheels(M, lambda m: (idler_or_sprocket(m, .24, .20, .05, .08, .03, 6, 14, plate=True), holes(m, .135, .04, 6, .102)), [(10, -1.70, .38)], .785)
    apx_r(M, -.19, 1.40)
    M.place('exhaust', (-1.85, .12, 1.13), turn=math.pi); M.place('hitch', (-1.8, 0, .5), turn=math.pi); M.place('smoke', (-1.1, 0, 1.4))
    if rich: import stow; stow.more(M, kind)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 4.05)

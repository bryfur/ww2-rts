"""Renault UE, the little armoured carrier that draws the 25 mm gun. Run: tools/assets/blender tools/assets/allies/ue.py

length 2.80, width 1.74, height 1.25                                 en.wikipedia (Renault UE Chenillette)
no drawing at hand: shape after photographs of the one at Saumur (landmarkscout.com, en.wikipedia), scaled by the measures, +-5 cm
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from french import *; from wheeled import crates; import mats, sheet


def make():
    M = Model('UE', mats.common({'paint': three_tone(40.0, .7, mud_top=.4)}))
    m = M.part('hull'); w = .60
    low = [(-1.20, .30), (1.05, .28), (1.34, .44), (1.38, .62), (.40, .97), (-.30, 1.0), (-.36, .68), (-1.32, .66)]
    with m.core(): m.shell(low, w, {1: .08, 2: .08, 3: .09, 4: .09})
    with m.both(), m.core():                                             # the upper hull spreads over the tracks
        m.poly([(1.05, .60, .735), (.40, .60, .97), (.30, .86, .80), (.95, .86, .66)], flip=True); m.poly([(.40, .60, .97), (-.30, .60, 1.0), (-.40, .86, .82), (.30, .86, .80)], flip=True)
        m.poly([(.95, .86, .66), (.30, .86, .80), (-.40, .86, .82), (-1.30, .86, .80), (-1.30, .86, .62)], flip=True)
        m.poly([(-.30, .60, 1.0), (-1.30, .60, 1.0), (-1.30, .86, .80), (-.40, .86, .82)], flip=True)
        m.poly([(1.05, .60, .735), (.95, .86, .66), (.95, .86, .62), (1.05, .60, .69)], flip=True)
        m.quad((-1.30, .60, .62), (-1.30, .60, 1.0), (-1.30, .86, .80), (-1.30, .86, .62))
    # load tray behind, open, a tailboard that lets down
    with m.core(2):
        for s in (1, -1): m.quad((-.36, s * .59, .68), (-1.32, s * .59, .68), (-1.32, s * .59, 1.0), (-.36, s * .59, 1.0)) if s < 0 else m.quad((-1.32, .59, .68), (-.36, .59, .68), (-.36, .59, 1.0), (-1.32, .59, 1.0))
        m.quad((-.355, .60, .68), (-.355, -.60, .68), (-.305, -.60, 1.0), (-.305, .60, 1.0)); m.box(-1.36, -1.32, -.60, .60, .60, 1.0)
    crates(m, -.62, 0, .685, [(0, .28, .36, .50, .22, 3), (0, -.28, .34, .46, .26, -4)]); tarp(m, -1.05, 0, 1.0, .10, 'y', z=.69)
    m.mark('body')
    with m.at((.02, 0, .988)):                                           # the two heads: round lids that open like shells
        for y in (.32, -.32):
            with m.at((-.02, y, 0)):
                m.lathe([(.20, 0), (.19, .05), (.17, .06)], 14, caps=False); m.dome(.17, .19, 12, 3, .05)
                with m.frame((.165, 0, .12), (0, 1, 0), (1, 0, .3)): m.box(-.07, .07, -.02, .03, -.02, .015, False, .005)
                with m.of('dark'), m.drawn(), m.frame((.165, 0, .12), (0, 1, 0), (1, 0, .3)): m.box(-.055, .055, -.004, .010, .015, .019)
    with m.frame((.62, 0, .892), (-.98, 0, .35), (.35, 0, .98)):         # on the sloping front
        with m.of(rivet=.07): m.panel(-.42, -.05, .06, .46, .012); m.panel(-.42, -.05, -.46, -.06, .012)
        m.handle(-.2, .26); m.handle(-.2, -.26); m.box(.05, .24, -.16, .16, 0, .05, False, .02); m.grille(-.70, -.50, -.40, .40, 4, 0, .02)
    with m.at((.25, 0, .985)): m.box(-.12, .12, -.13, .13, 0, .06, False, .03)
    with m.at((-.60, .74, .915), rx=-37): m.box(-.42, .42, -.10, .10, 0, .10, False, .02); m.grille(-.38, .38, -.08, .08, 9, .10, .02)
    with m.at((-.55, -.80, .80)), m.of('rust'): m.lathe([(.04, -.45), (.06, -.42), (.06, .35), (.04, .38)], 8, 'x')
    headlamp(m, 1.22, .42, .80, .07, (1.18, .42, .69))
    for y in (.38, -.38): shackle(m, y, .52, 1.36)
    with m.at((-1.36, 0, .52)): hook(m, 1.0)
    line = [(1.36, .50), (1.32, .62), (1.20, .69), (1.04, .705), (.92, .665)]
    with m.both(): fender(m, line, .58, .87)
    with m.both():
        m.prism([(-.95, .30), (.72, .30), (.86, .36), (.86, .41), (-.95, .41)], .80, .85, (False, True))
        for x in (.55, -.10, -.72): m.prism([(x - .16, .17), (x + .16, .17), (x + .05, .32), (x - .05, .32)], .80, .83, (False, True))
        with m.at((1.10, 0, .42)): m.cyl(.09, .58, .68, 8, 'y')
    m.mark('fittings')
    W = [.70, .41, .06, -.24, -.58, -.86]
    path = belt([(-1.16, .33, .16), (-.5, .55, .06), (.3, .56, .06), (1.10, .42, .25)] + [(x, .14, .105) for x in W])
    tracks(M, path, .735, .17, .062, thick=.02)
    wheels(M, lambda q: road_wheel(q, .10, .13, .018, dish=.012, hub=.4, hub_out=.015, n=9), [(i + 1, x, .14) for i, x in enumerate(W)], .735)
    wheels(M, lambda q: idler_or_sprocket(q, .235, .13, .04, .06, .03, 6, 16, tooth=16, tooth_out=.03, spoke=(.07, .05)), [(7, 1.10, .42)], .735)
    wheels(M, lambda q: idler_or_sprocket(q, .15, .13, .03, .05, .02, 5, 12, spoke=(.05, .04)), [(8, -1.16, .33)], .735)
    M.place('exhaust', (-1.0, -.8, .8), turn=math.pi); M.place('hitch', (-1.42, 0, .52), turn=math.pi); M.place('smoke', (.3, 0, 1.1)); M.place('seat_driver', (0, .32, .70)); M.place('seat_2', (0, -.32, .70))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 2.8)

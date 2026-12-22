"""AMC Schneider P 16 (M 29), half-track of the French cavalry, on Kegresse's rubber tracks. Run: tools/assets/blender tools/assets/allies/p16.py

length 4.83, width 1.75, height 2.60; 6.8 t; 37 mm gun and a machine gun beside it          en.wikipedia (AMC Schneider P 16)
places along the length and heights: measured on a side view on Commons (AMC Schneider P 16 moving), scaled by the front wheel of 1.05 m and checked with the length; +-4 cm. Widths by eye after the car in Tunis and the parade of 11 November 1934.
guessed: deck behind the turret, the right side. Plain dark green; the squadron's animal and the number are left out.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from fit import *; from gear import *; from wheeled import *; from french import GREEN; import mats, sheet

R, XF, Y = .52, 1.30, .735


def hull(M):
    m = M.part('hull')
    with m.core(2): m.box(-2.20, 1.86, -.44, .44, .50, .90); m.box(-2.22, .50, -.46, .46, .90, 1.07)
    with m.of(rivet=.09): casting(m, [[(1.90, .37, .54), (-.05, .46, .54)], [(1.79, .35, 1.30), (-.05, .50, 1.50)], [(1.76, .20, 1.40), (-.05, .28, 1.66)]], bottom=True, smooth=False)
    # the long lockers over the tracks, then the fighting chamber on them
    with m.core(), m.of(rivet=.12): m.box(-2.32, .52, -.85, .85, 1.07, 1.385)
    with m.both():
        with m.frame((-.90, .85, 1.23), (-1, 0, 0), (0, 1, 0)):              # y runs up
            for x in (-.95, .0, .95): m.panel(x - .44, x + .44, -.12, .10, .014); m.hinge(x - .25, .11, .12); m.hinge(x + .25, .11, .12); m.box(x - .03, x + .03, -.14, -.07, .012, .035, False, .006)
        m.box(-2.32, .52, .83, .875, 1.045, 1.07)
    A = [(.02, .46, 1.38), (-.30, .64, 1.38), (-1.86, .64, 1.38), (-2.34, .52, 1.38)]; B = [(-.02, .45, 1.62), (-.32, .62, 1.62), (-1.82, .62, 1.70), (-2.05, .50, 1.62)]; C = [(-.26, .42, 1.965), (-.44, .57, 1.965), (-1.62, .57, 1.965), (-1.76, .42, 1.965)]
    with m.of(rivet=.09): casting(m, [A, B, C], smooth=False)
    m.mark('body')
    with m.frame((1.85, 0, .92), (0, 1, 0), (1, 0, .14)):                     # the radiator's shutters
        with m.core(2): m.box(-.34, .34, -.32, .36, 0, .04, False, .01)
        with m.at((0, 0, .04)): m.grille(-.28, .28, -.28, .30, 6, 0, .04, False)
    with m.at((1.55, 0, 1.415)): m.lathe([(.07, -.02), (.07, .08), (.05, .10), (0, .10)], 9)      # its filler
    with m.both():
        with m.frame((.95, .435, 1.17), (-1.84, .09, 0), (.05, 1, .10)): m.grille(-.46, .40, -.17, .13, 9, .004, .022)
        with m.frame((.86, .10, 1.525), (-1.81, 0, .26), (.26, 0, 1.81)): m.panel(-.62, .62, -.09, .13, .014); m.hinge(-.3, -.06, .14); m.hinge(.3, -.06, .14); m.handle(0, .09)
        with m.frame((-.62, .60, 1.80), (-1, 0, 0), (0, 1, .15)):            # a flap, the horn before it on the left
            m.box(-.20, -.02, -.09, .10, 0, .03, False, .01)
        with m.frame((-1.42, .60, 1.80), (-1, 0, 0), (0, 1, .15)): m.panel(-.26, .20, -.13, .12, .018); m.hinge(-.15, .13, .1); m.hinge(.1, .13, .1); m.handle(-.02, -.05)
        with m.frame((-1.25, .632, 1.50), (-1, 0, 0), (0, 1, .04)): m.handle(0, .06, .7, .05, r=.012)
        with m.frame((-.26, .515, 1.79), (-.24, .16, 0), (.055, .083, .038)): m.box(-.08, .08, -.10, .09, 0, .03, False, .01)
    with m.at((-.92, .66, 1.77)):
        with m.core(2): m.lathe([(.05, -.05), (.06, .02), (.10, .05), (.15, .075), (.155, .09)], 12, 'y', caps=False)
        with m.of('dark'), m.fine(): m.lathe([(.152, .0895), (0, .090)], 10, 'y', caps=False)
    with m.frame((-.155, 0, 1.80), (0, 1, 0), (.345, 0, .24)):               # the driver's two windows, shut to a slit
        for y in (-.19, .19):
            m.box(y - .165, y + .165, -.12, .11, 0, .03, False, .01); m.hinge(y, .13, .2)
            with m.of('dark'), m.drawn(): m.box(y - .11, y + .11, .0, .03, .03, .034)
    for y in (.27, -.27): headlamp(m, 1.93, y, 1.27, .10, (1.80, y, 1.12))
    m.mark('front')
    # two broad rollers at the end of arms: they carry the nose over a ditch
    with m.both():
        with m.at((2.20, 0, .42)), m.core(2): m.cyl(.215, .05, .47, 14, 'y', .015)
        with m.at((2.20, 0, .42)): m.cyl(.06, .46, .53, 8, 'y')
        with m.core(2): m.prism([(2.24, .37), (2.24, .47), (1.50, .62), (1.50, .50)], .49, .54)
        arch(m, XF, R + .03, R + .08, .58, .82, 40, 112, 5, .03, [(XF - .50, .80)])
        with m.at((XF, 0, R)): m.cyl(.05, .30, .62, 7, 'y')
    m.mark('nose')
    with m.both():                                                            # the bogie: a long arm on a pivot, two pairs of small rollers under it
        with m.core(2): m.prism([(-.72, .30), (-.60, .28), (-.72, .52), (-.86, .60), (-2.20, .56), (-2.20, .44), (-1.05, .44), (-.90, .42)], .82, .87)
        with m.at((-1.03, 0, .52)): m.cyl(.075, .50, .90, 9, 'y')
        m.prism([(-.96, .62), (-1.10, .62), (-1.07, .80), (-.99, .80)], .80, .85)
        for x in (-.72, -1.32):
            m.prism([(x - .17, .14), (x + .17, .14), (x + .13, .22), (x, .33), (x - .13, .22)], .83, .86); 
            with m.at((x, 0, .24)): m.cyl(.04, .60, .885, 7, 'y')
        m.box(-2.18, -1.92, .87, .90, .45, .56)
        with m.at((0, 0, .50)): m.cyl(.05, .40, .70, 7, 'y')
    m.mark('gear')
    with m.at((-2.05, 0, 1.385)): tarp(m, -.13, 0, 1.0, .09, 'y', z=.06)
    with m.at((-.2, -.75, 1.385)): m.shovel(-1.0, 0, .9); m.crowbar(-.95, -.055, 1.2)
    with m.at((.10, .72, 1.385)): box(m, -.28, .26, -.10, .10, .16, 1)
    with m.at((-1.0, .745, 1.385)): m.axe(-.4, 0, .8)
    pipe(m, [(.3, -.50, 1.0), (-1.6, -.52, 1.0), (-2.42, -.54, .98)], .035, 6)
    m.mark('fittings')


def turret(M):
    cx, zb, zr = -1.02, 1.975, 2.41; t = M.part('turret', (cx, 0, zb), 'hull')
    low = [(.72, .28), (.44, .57), (-.46, .57), (-.72, .28)]; high = [(.40, .22), (.24, .36), (-.34, .36), (-.50, .20)]
    with t.at((cx, 0, 0)):
        t.lathe([(.55, zb - .015), (.55, zb + .02)], 16, caps=False)
        with t.core(), t.of(rivet=.08): t.loft([plan(low, zb), plan(high, zr - .01), plan(high, zr, .97)], (True, True), False)
        for s in (1, -1):
            for x in (.02, ):
                with t.frame((x, s * .465, zb + .225), (1, 0, 0), (0, s, .48)):       # the window in the side, its flap down
                    t.box(-.26, .22, -.10, .10, 0, .028, False, .01); t.hinge(-.1, .11 * s, .3)
                    with t.of('dark'), t.drawn(): t.box(-.18, .14, -.012, .015, .028, .032)
        with t.at((-.06, 0, zr)):                                             # the commander's box
            c = [(.32, .15), (.18, .30), (-.18, .30), (-.32, .15)]
            with t.core(2): t.loft([plan(c, -.01), plan(c, .135)], (False, True), False)
            o = [(x * .97, y * .97) for x, y in c] + [(x * .97, -y * .97) for x, y in c[::-1]]; o = o[::-1]; opening(t, o, .137)
            with t.at((0, 0, .130)): lid(t, [(-.31, .0), (.31, .0), (.31, .15), (.17, .29), (-.17, .29), (-.31, .15)], .31, -110, .02, axis='x'); lid(t, [(-.31, .0), (-.31, -.15), (-.17, -.29), (.17, -.29), (.31, -.15), (.31, .0)], -.31, 110, .02, axis='x')
        with t.frame((-.62, 0, zb + .21), (0, -1, 0), (-1, 0, .52)): t.panel(-.17, .17, -.13, .13, .018); t.handle(0, 0, .12)
    tx, tz = cx + .50, zb + .20; g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)):
        with g.core(2): g.box(.02, .38, -.16, .16, -.11, .12, True, .015)
        with g.at((.38, .075, .03)), g.of('steel'): g.lathe([(.032, 0), (.032, .10), (.016, .12), (.016, .34)], 7, 'x')
        for y in (-.17, .17):
            for z in (-.07, .08):
                with g.frame((.10, y, z), (1, 0, 0), (0, 1 if y > 0 else -1, 0)): g.bolt(0, 0); g.bolt(.16, 0)
    b = M.part('barrel', (tx, -.05, tz), 'gun', recoil=.18)
    with b.at((tx, -.05, tz)): barrel(b, [(.36, .050), (.50, .048), (.51, .036), (.78, .030), (.785, .036), (.82, .036)], .0185, 9)
    M.place('muzzle', (tx + .82, -.05, tz), 'gun'); M.place('muzzle_mg', (tx + .72, .075, tz + .03), 'gun'); M.place('hatch_commander', (cx - .06, 0, zr + .15), 'turret')


def make():
    M = Model('SchneiderP16', mats.common({'paint': mats.paint(tuple(.86 * c for c in GREEN), wear=.4, dust=.5, mud_top=.7)})); hull(M)
    path = belt([(-2.0, .50, .385), (0, .50, .355), (-.62, .135, .10), (-1.42, .135, .10)]); tracks(M, path, Y, .25, .085, thick=.035, both=True)
    wheels(M, lambda q: tyre(q, R, .17, .62, 18, disc='flat', bolts=8), [(1, XF, R)], .70)
    wheels(M, lambda q: road_wheel(q, .35, .18, .05, dish=.03, hub=.32, hub_out=.05, n=16, bolts=6, back=True), [(2, 0, .50)], Y)
    wheels(M, lambda q: road_wheel(q, .38, .16, .03, dish=.02, hub=.16, hub_out=.02, n=16, back=True), [(3, -2.0, .50)], Y)
    wheels(M, lambda q: road_wheel(q, .10, .15, .03, dish=.015, hub=.4, hub_out=.02, n=9), [(4, -.60, .14), (5, -.84, .14), (6, -1.20, .14), (7, -1.44, .14)], Y)
    turret(M); M.place('exhaust', (-2.42, -.54, .98), turn=math.pi); M.place('hitch', (-2.25, 0, .66), turn=math.pi); M.place('smoke', (1.0, 0, 1.5)); return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 4.8)

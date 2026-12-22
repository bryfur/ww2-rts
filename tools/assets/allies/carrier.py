"""Universal (Bren) Carrier. Run: tools/assets/blender tools/assets/allies/carrier.py

length 3.65, width 2.06, height 1.57                                    en.wikipedia, ww2db.com (Universal Carrier)
no drawing at hand: shape after two photographs there (a mortar carrier from behind, a carrier from in front), scaled by the measures, +-6 cm
open above: driver right, gunner left with the Bren in his protruding box, room for the section on both sides of the engine
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from british import *; from wheeled import crates; import mats, sheet

WHEELS = [.86, .08, -.62]


def make():
    M = Model('Carrier', mats.common({'paint': paint(111.0, 1.1, mud_top=.5)}))
    m = M.part('hull'); w = .70; t = .018
    low = [(-1.55, .38), (1.45, .34), (1.70, .46), (1.72, .64), (.92, .86), (.90, .795), (-1.52, .795), (-1.62, .60)]
    with m.core(): m.shell(low, w, {1: .08, 2: .08, 3: .08, 7: .09}, skip=(5,))
    # floor low between the tracks, sponsons over them; the walls are thin and seen from both sides
    with m.core():
        m.poly([(.92, -.70, .40), (.92, .70, .40), (-1.52, .70, .40), (-1.52, -.70, .40)])
        for s in (1, -1): m.box(-1.60, .92, *sorted((s * .68, s * 1.02)), .775, .80); m.box(-1.52, .92, *sorted((s * .67, s * .692)), .40, .78, False)
    m.box(-1.58, -1.51, -.70, .70, .40, .82, False); m.box(.90, .95, -.70, .70, .40, .86, False)
    def wall(a, b, z0a, z0b, z1a, z1b, rv=.09):
        """a plate from a to b (x, y), foot heights and top heights at either end, with thickness"""
        A, B = V((a[0], a[1], 0)), V((b[0], b[1], 0)); n = V((0, 0, 1)).cross(B - A).normalized() * t; D = (B - A).normalized() * t / 2; A, B = A - D, B + D
        P = lambda p, z, k: (p.x + n.x * k, p.y + n.y * k, z)
        with m.core(2):
            with m.of(rivet=rv): m.quad(P(A, z0a, -.5), P(B, z0b, -.5), P(B, z1b, -.5), P(A, z1a, -.5))
            m.quad(P(B, z0b, .5), P(A, z0a, .5), P(A, z1a, .5), P(B, z1b, .5))
        m.quad(P(A, z1a, -.5), P(B, z1b, -.5), P(B, z1b, .5), P(A, z1a, .5))
    pts = [(.92, -1.02), (.92, -.04), (1.18, -.04), (1.18, .52), (.92, .52), (.92, 1.02), (-1.36, 1.02), (-1.62, .74), (-1.62, -.74), (-1.36, -1.02), (.92, -1.02)]
    top = [1.42, 1.42, 1.36, 1.36, 1.42, 1.42, 1.28, 1.28, 1.28, 1.28, 1.42]; foot = [.80, .80, .78, .78, .80, .80, .80, .80, .80, .80, .80]
    for i in range(10): wall(pts[i], pts[i + 1], foot[i], foot[i + 1], top[i], top[i + 1])
    with m.last(): m.hexa([(-1.62, -1.02, .80), (1.0, -1.02, .80), (1.0, 1.02, .80), (-1.62, 1.02, .80)], [(-1.62, -1.02, 1.28), (1.0, -1.02, 1.42), (1.0, 1.02, 1.42), (-1.62, 1.02, 1.28)], False); m.hexa([(-1.60, -.70, .36), (1.70, -.70, .36), (1.70, .70, .36), (-1.60, .70, .36)], [(-1.60, -.70, .80), (1.0, -.70, .84), (1.0, .70, .84), (-1.60, .70, .80)], False)
    m.mark('body')
    # driver's visor right, the gunner's slot
    with m.frame((.93, -.55, 1.26), (0, 1, 0), (1, 0, 0)):
        m.box(-.17, .17, -.07, .11, 0, .03, False, .01); m.box(-.10, .10, -.03, .04, .028, .05, False, .008)
        with m.of('dark'), m.drawn(): m.box(-.07, .07, -.008, .012, .05, .054)
        m.hinge(-.1, .12, .08); m.hinge(.1, .12, .08)
    with m.frame((1.19, .25, 1.13), (0, 1, 0), (1, 0, 0)):
        with m.of('dark'), m.drawn(): m.poly([(-.13, -.14, .003), (.13, -.14, .003), (.13, .22, .003), (-.13, .22, .003)])
        for s in (1, -1): m.box(s * .20 - .06, s * .20 + .06, -.18, .22, 0, .03, False, .01)
    with m.frame((1.34, 0, .745), (-.80, 0, .22), (.22, 0, .80)): m.panel(-.28, .20, -.60, -.05, .012); m.panel(-.28, .20, .05, .60, .012); m.handle(-.1, .3); m.handle(-.1, -.3)
    headlamp(m, 1.10, -.86, 1.14, .10, (.95, -.86, 1.02)); headlamp(m, 1.10, .86, 1.14, .10, (.95, .86, 1.02))
    for y in (.45, -.45): shackle(m, y, .52, 1.71)
    with m.frame((1.725, -.28, .56), (0, 1, 0), (1, 0, .05)), m.of('white'), m.drawn(): m.poly([(x, y, .004) for x, y in ((-.18, -.04), (.18, -.04), (.18, .04), (-.18, .04))])
    m.mark('front')
    # the engine in its box in the middle, seats, ammunition, kit
    with m.core(2): m.box(-1.55, -.35, -.26, .26, .40, 1.10, False, .02)
    with m.at((-.95, 0, 1.10)): m.grille(-.50, .10, -.20, .20, 8, 0, .02); m.handle(.35, 0, rz=90); m.panel(.16, .54, -.22, .22, .012)
    with m.of('leather'):
        for y in (-.42, .30): m.box(.10, .48, y - .20, y + .20, .40, .74, False, .02); m.hexa([(.06, y - .20, .74), (.12, y - .20, .74), (.12, y + .20, .74), (.06, y + .20, .74)], [(-.02, y - .20, 1.10), (.04, y - .20, 1.10), (.04, y + .20, 1.10), (-.02, y + .20, 1.10)], False)
    with m.at((.60, -.45, 1.08), ry=-60), m.of('black'), m.fine(): m.lathe([(.17, -.01), (.185, .0), (.17, .012), (.155, .0), (.17, -.01)], 12, caps=False); m.tube([(0, 0, 0), (0, 0, -.35)], .015, 4)
    crates(m, -1.10, .47, .40, [(0, 0, .55, .36, .30, 0)]); crates(m, -1.04, .84, .80, [(0, 0, .60, .26, .24, 2)]); crates(m, -1.05, -.66, .80, [(0, -.16, .60, .24, .22, 2)])
    with m.at((.28, -.86, .80)): can(m, .30, .13, .34)
    with m.at((.28, .86, .80)): can(m, .30, .13, .34)
    with m.of('canvas'):
        for y in (.84, -.84): m.box(-.72, -.24, y - .15, y + .15, .80, .84, False, .01)      # two sit on folded blankets over the tracks, feet in the well
    tarp(m, -1.40, 0, 1.0, .10, 'y', z=1.12); 
    with m.at((-1.70, 0, .95)): tarp(m, 0, -.35, .6, .09, 'y'); box(m, -.05, .10, .05, .60, .20, 1)
    line = [(1.80, .52), (1.76, .66), (1.62, .77), (1.42, .82), (1.10, .84), (.90, .82)]
    with m.both(): fender(m, line, .68, 1.03, lip=.05)
    with m.both(): fender(m, [(-1.55, .81), (-1.74, .74), (-1.82, .62)], .70, 1.03, lip=.04)
    with m.frame((-.4, 1.035, 1.10), (1, 0, 0), (0, 1, 0)): m.shovel(0, 0, .9); m.axe(-.5, -.12, .6)
    with m.frame((-.4, -1.035, 1.10), (-1, 0, 0), (0, -1, 0)): m.crowbar(0, .05, 1.1)
    with m.at((0, -1.045, 1.22)): tarp(m, .25, -.03, .9, .07)
    pipe(m, [(-1.2, -.45, .84), (-1.58, -.50, .74), (-1.80, -.50, .72)], .035, 6); rope(m, [(1.5, .2, .72), (1.35, -.3, .76), (1.0, -.1, .85)], .013)
    m.mark('fittings')
    with m.both():
        a, b = WHEELS[0], WHEELS[1]; p = (a + b) / 2
        with m.at((p, 0, .42)): m.lathe([(.06, .69), (.06, 1.0), (0, 1.0)], 8, 'y', caps=False)
        m.prism([(a - .05, .25), (a + .06, .27), (p + .05, .47), (p - .04, .38)], .97, 1.0, (False, True)); m.prism([(b - .06, .27), (b + .05, .25), (p + .04, .38), (p - .05, .56), (p - .12, .54)], .97, 1.0, (False, True))
        for (x0, z0), (x1, z1) in (((a - .06, .40), (p - .02, .54)), ((-.10, .52), (WHEELS[2] + .08, .36))):
            A, B = V((x0, .985, z0)), V((x1, .985, z1)); k = 6
            with m.of('steel'): m.tube([A.lerp(B, i / (2 * k)) for i in range(2 * k + 1)], [.042 if i % 2 else .030 for i in range(2 * k + 1)], 5)
        m.prism([(WHEELS[2] - .05, .25), (WHEELS[2] + .06, .24), (-.10, .46), (-.16, .54)], .97, 1.0, (False, True))
        with m.at((-1.42, 0, .52)): m.cyl(.12, .69, .76, 8, 'y')
        with m.at((1.42, 0, .52)): m.cyl(.05, .69, .78, 6, 'y')
    m.mark('gear')
    path = belt([(-1.42, .52, .245), (1.42, .53, .235)] + [(x, .275, .245) for x in WHEELS])
    tracks(M, path, .86, .24, .045 * 2, thick=.028, horn=.045)
    def road(q):
        with q.of('rubber'): q.lathe([(.235, -.06), (.245, -.045), (.245, .045), (.235, .06), (.185, .06)], 15, 'y', caps=False)
        ring(q, .165, .187, -.02, .055, 14); spokes(q, .04, .17, .01, .04, 8, .05, .04, back=True); q.lathe([(.05, -.05), (.05, .07), (0, .07)], 8, 'y', caps=False)
    wheels(M, road, [(i + 1, x, .275) for i, x in enumerate(WHEELS)], .86)
    wheels(M, lambda q: idler_or_sprocket(q, .228, .15, .045, .06, .03, 6, 14, spoke=(.07, .05)), [(4, 1.42, .53)], .86)
    wheels(M, lambda q: (idler_or_sprocket(q, .235, .16, .045, .08, .03, 6, 14, tooth=14, tooth_out=.035, plate=True), holes(q, .15, .03, 6, .082)), [(5, -1.42, .52)], .86)
    g = M.part('gun', (1.10, .25, 1.20), 'hull', arc=[-10, 20])           # the Bren in its slot
    with g.at((1.10, .25, 1.20)): mg(g, .55, .014, .024); g.box(-.30, .02, -.03, .03, -.05, .05); g.far_tube((0, 0, 0), (.55, 0, 0), .02, .015)
    M.place('muzzle', (1.66, .25, 1.20), 'gun'); M.place('muzzle_mg', (1.66, .25, 1.20), 'gun'); M.place('exhaust', (-1.8, -.5, .72), turn=math.pi); M.place('hitch', (-1.65, 0, .6), turn=math.pi); M.place('smoke', (-.9, 0, 1.15))
    M.place('seat_driver', (.30, -.42, .74)); M.place('seat_2', (.30, .30, .74)); M.place('seat_3', (-.48, -.82, .84), turn=math.pi / 2); M.place('seat_4', (-.48, .82, .84), turn=-math.pi / 2)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 3.7)

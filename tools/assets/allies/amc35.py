"""AMC 35 (Renault ACG 1), the French cavalry's few and the Belgians' tank. Run: tools/assets/blender tools/assets/allies/amc35.py

length 4.57, width 2.235, height 2.34                                en.wikipedia (AMC 35)
no drawing at hand: places read off the side photograph of the tank at Saumur (landmarkscout.com), scaled by the length, +-6 cm
turret APX 2 with the 47 mm gun, drawn like the APX 3 of the Panhard; colours after that tank
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from french import *; import mats, sheet, p178

WHEELS = [1.36, .55, -.12, -.88, -1.50]


def hull(M):
    m = M.part('hull'); w = .74
    low = [(-2.02, .48), (1.70, .44), (2.10, .62), (2.14, .88), (1.95, 1.06), (.98, 1.14), (-2.10, 1.12), (-2.16, .80)]
    with m.core(): m.shell(low, w, {1: .10, 2: .09, 3: .09, 4: .10, 6: .10})
    a = [(1.10, .58, 1.10), (.78, 1.02, 1.10), (-2.18, 1.02, 1.10), (-2.24, .72, 1.10)]; b = [(.80, .52, 1.56), (.62, .84, 1.56), (-2.08, .90, 1.55), (-2.12, .70, 1.55)]
    with m.core():
        i, j = m.add(plan([(x, y) for x, y, _ in a], 1.10)), m.add([(x, y, z) for x, y, z in b] + [(x, -y, z) for x, y, z in b[::-1]])
        for k in range(8):
            with m.of(rivet=.095): m.face([i[k], i[(k + 1) % 8], j[(k + 1) % 8], j[k]])
        for k in range(3): m.face([j[k], j[k + 1], j[6 - k], j[7 - k]])
    m.mark('body')
    with m.frame((.95, .20, 1.33), (0, 1, 0), (.46, 0, .30)):
        m.box(-.26, .22, -.15, .16, 0, .04, False, .015); m.box(-.14, .10, -.03, .05, .035, .075, False, .015)
        with m.of('dark'), m.drawn(): m.box(-.09, .05, .0, .02, .075, .079)
        for x in (-.15, .12): m.hinge(x, .18, .1, .018)
    with m.frame((.95, -.33, 1.33), (0, 1, 0), (.46, 0, .30)): m.lathe([(.14, 0), (.13, .08), (.07, .14), (0, .15)], 10)
    with m.frame((1.47, 0, 1.10), (-.97, 0, .08), (.08, 0, .97)):
        with m.of(rivet=.08): m.panel(-.36, .24, .06, .62, .015); m.panel(-.36, .24, -.62, -.06, .015)
        for y in (.34, -.34): m.handle(-.05, y); m.hinge(.26, y, .12, .016, 90)
    for y in (.46, -.46): shackle(m, y, .72, 2.12); shackle(m, y, .72, -2.15, -1)
    headlamp(m, 2.02, .90, 1.26, .09, (1.95, .90, 1.11))
    tarp(m, 1.05, -.90, .75, .12, z=1.10); 
    with m.at((-1.45, 0, 1.553)):
        for s in (1, -1): m.box(-.46, .42, *sorted((s * .05, s * .74)), -.01, .025, False, .01)
        with m.at((0, 0, .025)): m.grille(-.42, .38, .10, .70, 10, 0, .02); m.grille(-.42, .38, -.70, -.10, 10, 0, .02)
    with m.frame((-2.18, 0, 1.33), (0, -1, 0), (-1, 0, .12)): m.grille(-.60, .60, -.14, .14, 6, 0, .025, across=False)
    pipe(m, [(-2.10, .35, 1.42), (-2.30, .35, 1.42), (-2.42, .35, 1.30)], .05, 7); pipe(m, [(-2.10, -.35, 1.42), (-2.30, -.35, 1.42), (-2.42, -.35, 1.30)], .05, 7)
    guard = [(2.28, .82), (2.24, .97), (2.12, 1.08), (1.95, 1.115), (-1.95, 1.105), (-2.18, 1.02), (-2.30, .88)]
    with m.both(): fender(m, guard, .72, 1.115)
    for s in (1, -1):
        with m.frame((-.9, s * .965, 1.33), (s, 0, 0), (0, s, .28)): m.handle(-.6, 0); m.handle(.6, 0)
    with m.at((.0, 1.07, 1.11)): m.crowbar(.6, 0, 1.2)
    with m.at((.0, -1.07, 1.11)): m.shovel(-.6, 0, 1.0)
    rope(m, [(1.9, .55, 1.08), (1.4, .72, 1.12), (.9, .60, 1.15)], .015)
    m.mark('fittings')
    with m.both():
        crank(m, WHEELS[0], -1, .275, .72, .84, 1.06); spring(m, .98, 1.55, .72, .96, .075, 5)
        for a_, b_ in ((WHEELS[1], WHEELS[2]), (WHEELS[3], WHEELS[4])):
            crank(m, a_, 1, .275, .72, .84, 1.06); crank(m, b_, -1, .275, .72, .84, 1.06); spring(m, b_ + .10, a_ - .10, .72, .96, .075, 5)
            c = (a_ + b_) / 2; m.prism([(c - .11, .32), (c + .11, .32), (c + .08, .50), (c - .08, .50)], .84, 1.06, (False, True))
    m.mark('suspension')


def make():
    M = Model('AMC35', mats.common({'paint': three_tone(27.0, .9, mud_top=.6)}))
    hull(M)
    path = belt([(-1.95, .60, .235), (-1.3, .93, .09), (-.3, .94, .09), (.8, .95, .09), (1.86, .68, .33)] + [(x, .275, .235) for x in WHEELS])
    tracks(M, path, .95, .285, .115, thick=.03, horn=.05)
    wheels(M, lambda m: road_wheel(m, .235, .22, .045, dish=.025, hub=.35, hub_out=.02, n=12), [(i + 1, x, .275) for i, x in enumerate(WHEELS)], .95)
    wheels(M, lambda m: road_wheel(m, .09, .16, .02, dish=.01, hub=.4, hub_out=.02, n=8), [(6, .8, .94), (7, -.3, .93), (8, -1.3, .92)], .95)
    def drive(m):
        idler_or_sprocket(m, .31, .20, .04, .13, .05, 6, 16, tooth=16, tooth_out=.04, plate=True)
        with m.drawn(), m.of('dark'):
            for i in range(12):                                          # the ribs of its dished face
                a = TAU * i / 12; s, c = math.sin(a), math.cos(a); m.poly([(.14 * s, .101, .14 * c), (.265 * s - .006 * c, .101, .265 * c + .006 * s), (.265 * s + .006 * c, .101, .265 * c - .006 * s)])
    wheels(M, drive, [(9, 1.86, .68)], .95)
    wheels(M, lambda m: (idler_or_sprocket(m, .23, .20, .05, .08, .03, 6, 14, plate=True), holes(m, .13, .035, 6, .102)), [(10, -1.95, .60)], .95)
    p178.turret(M, -.15, 1.60, 2.20, True)
    M.place('exhaust', (-2.42, .35, 1.3), turn=math.pi); M.place('hitch', (-2.2, 0, .7), turn=math.pi); M.place('smoke', (-1.5, 0, 1.6))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 4.6)

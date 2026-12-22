"""Renault AMR 35 (type ZT), reconnaissance tank of the cavalry. Run: tools/assets/blender tools/assets/allies/amr35.py

length 3.84, width 1.76, height 1.88; track 0.22, four top rollers; riveted plates 5 to 13 mm; turret AVIS 1    en.wikipedia (AMR 35)
heights along the length: read off the side view in the French Army's recognition sheet (fr.wikipedia, "Renault AMR 1935 - side"),
the rest from photographs of 1936-37 (parade of 1936; no. 87549) and of the AMR 33 at Saumur, whose running gear is similar
guessed: widths of the turret and the upper hull (+-6 cm), deck fittings behind the turret; roundel on the bow as on the parade photograph
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from french import *; import mats, sheet

WHEELS = [.95, .30, -.34, -.98]


def hull(M):
    m = M.part('hull'); w = .60
    low = [(-1.60, .36), (1.35, .34), (1.74, .52), (1.80, .86), (.62, 1.03), (-1.68, .92), (-1.78, .60)]
    with m.core(): m.shell(low, w, {1: .09, 2: .08, 3: .10, 5: 0, 6: .09})
    m.rivets((-1.6, w, .84), (1.7, w, .84), (0, 1, 0), .09); m.rivets((-1.6, -w, .84), (1.7, -w, .84), (0, -1, 0), .09)
    # the fighting compartment stands out over the tracks
    a = [(.62, -.80, .94), (.62, .80, .94), (-1.72, .80, .90), (-1.72, -.80, .90)]; b = [(.55, -.76, 1.235), (.55, .76, 1.235), (-1.58, .74, 1.225), (-1.58, -.74, 1.225)]
    with m.core(), m.of(rivet=.085): m.hexa(a, b, False)
    m.mark('body')
    up = (0, 0, 1)
    with m.frame((.62, 0, .945), (0, 1, 0), (1, 0, .24)):              # front of the compartment: driver left, louvres right; y runs up
        m.box(.18, .62, .06, .25, 0, .05, False, .015); m.box(.28, .52, .11, .20, .045, .075, False, .015)
        with m.of('dark'), m.drawn(): m.box(.32, .48, .145, .17, .075, .079)
        m.grille(-.70, -.22, .06, .27, 5, 0, .03, across=False, tilt=.7)
    with m.frame((1.80, 0, .86), (-1.18, 0, .17), (.17, 0, 1.18)):     # the bow plate; x up it, y to the right
        with m.at((.70, .36, 0)): m.disc(.23, .02, 16); m.disc(.19, .032, 16)
        with m.of(rivet=.08): m.panel(.55, 1.10, -.60, -.14, .015)
        m.handle(.95, -.37, rz=90); m.panel(.12, .40, -.30, .30, .012)
        for y in (-.52, .52): m.handle(.2, y, .10)
    with m.frame((1.775, .17, .70), (0, 1, 0), (1, 0, -.2)): cocarde(m, .115)
    with m.frame((1.775, -.28, .69), (0, 1, 0), (1, 0, -.2)), m.of('white'), m.drawn(): m.poly([(-.17, -.05, .004), (.17, -.05, .004), (.17, .05, .004), (-.17, .05, .004)])
    for y in (.44, -.44): shackle(m, y, .56, 1.77)
    headlamp(m, 1.62, .70, 1.13, .085, (1.55, .70, .98))
    m.mark('front')
    with m.at((-1.30, 0, 1.228)):                                      # engine deck behind the turret
        m.box(-.24, .17, -.62, -.08, -.01, .02, False, .01); m.box(-.24, .17, .02, .62, -.01, .02, False, .01)
        with m.at((0, 0, .02)): m.grille(-.21, .14, -.58, -.12, 7, 0, .02); m.grille(-.21, .14, .06, .58, 7, 0, .02)
    with m.frame((-1.653, 0, 1.06), (0, -1, 0), (-1, 0, .43)):
        with m.of(rivet=.08): m.panel(-.60, .60, -.12, .12, .012)
        with m.at((-.40, 0, .01)), m.of('red'), m.drawn(): m.poly([(x * .05, y * .05, .012) for x, y in circle(1, 8)])
    line = [(1.96, .60), (1.93, .74), (1.84, .87), (1.68, .945), (1.45, .965), (-1.62, .925), (-1.80, .87), (-1.92, .74)]
    with m.both(): fender(m, line, .60, .88)
    with m.at((0, -.86, 0)):                                           # exhaust along the right side
        with m.at((0, .035, 1.06)), m.of('rust'): m.lathe([(.05, -1.35), (.085, -1.32), (.085, -.62), (.05, -.59)], 9, 'x')
    pipe(m, [(-1.33, -.825, 1.06), (-1.60, -.82, 1.05), (-1.90, -.80, 1.0)], .035, 7)
    with m.at((0, .84, .955), ry=1): m.shovel(.10, 0, .8); m.crowbar(-.55, .0, 1.0)
    with m.at((-1.32, .855, .945)): box(m, -.22, .22, -.04, .05, .12, 2)
    tarp(m, -1.50, -.02, .95, .07, 'y', z=1.225)
    rope(m, [(-1.83, .45, .62), (-1.90, .2, .52), (-1.90, -.2, .52), (-1.83, -.45, .62)], .014)
    m.mark('fittings')
    with m.both():                                                     # forks and rubber cushions between hull and wheels
        for x, z in ((.95, .24), (-.98, .24)):
            s = 1 if x > 0 else -1
            m.prism([(x - .05, z - .05), (x + .05, z - .05), (x - .22 * s + .05, .62), (x - .22 * s - .05, .62)], .66, .72, (False, True))
            with m.of('rubber'), m.at((0, .69, .62)): m.lathe([(.05, x - .24 * s - .13), (.07, x - .24 * s - .10), (.07, x - .24 * s + .10), (.05, x - .24 * s + .13)], 7, 'x')
        m.prism([(.30, .19), (.36, .24), (.06, .52), (-.08, .52), (-.40, .24), (-.34, .19), (-.02, .42)], .66, .72, (False, True))
        with m.of('rubber'), m.at((0, .69, .62)): m.lathe([(.05, -.20), (.07, -.17), (.07, .13), (.05, .16)], 7, 'x')
    m.mark('suspension')


def turret(M):
    cx, cy, zb = -.42, -.08, 1.235
    t = M.part('turret', (cx, cy, zb), 'hull')
    low = [(.62, .34), (.42, .58), (-.40, .58), (-.66, .32)]
    up = [(.56, .27, 1.62), (.36, .44, 1.68), (-.32, .44, 1.80), (-.52, .25, 1.79)]
    with t.at((cx, cy, 0)):
        with t.core():
            i = t.add(plan(low, zb)); j = t.add([(x, y, z) for x, y, z in up] + [(x, -y, z) for x, y, z in up[::-1]]); n = 8
            for k in range(n):
                with t.of(rivet=.075): t.face([i[k], i[(k + 1) % n], j[(k + 1) % n], j[k]])
            for a, b, c, d in ((0, 1, 6, 7), (1, 2, 5, 6), (2, 3, 4, 5)): t.face([j[a], j[b], j[c], j[d]])
        with t.frame((-.06, 0, 1.756), (1, 0, -.176), (.176, 0, 1)):   # roof hatch in two leaves, and the aiming slit
            t.panel(-.28, .20, -.34, -.01, .02); o = [(-.28, .01), (.20, .01), (.20, .34), (-.28, .34)]; opening(t, [(-.26, .03), (.18, .03), (.18, .32), (-.26, .32)]); lid(t, o, .35, -110, .02, axis='x', more=lambda h: h.handle(-.05, .12))
            for y in (-.355, .355):
                for x in (-.18, .10): t.hinge(x, y, .10, .014)
            t.handle(-.05, -.12)
        with t.frame((.30, 0, 1.692), (1, 0, -.176), (.176, 0, 1)): t.panel(-.08, .05, -.12, .12, .03, .01)
        for s in (1, -1):
            with t.frame((.02, s * .515, 1.50), (1, 0, 0), (0, s, .26)):
                t.box(-.12, .12, -.035, .035, 0, .03, False, .01)
                with t.of('dark'), t.drawn(): t.box(-.08, .08, -.008, .008, .03, .034)
            with t.frame((.50, s * .42, 1.50), (-.2, .24 * s, 0), (.24, s * .2, .06)): t.box(-.08, .08, -.03, .03, 0, .03, False, .01)
        with t.frame((.56, .13, 1.46), (0, 1, 0), (1, 0, .2)): t.box(-.07, .07, -.06, .06, 0, .035, False, .01)
        with t.frame((-.582, 0, 1.55), (0, -1, 0), (-1, 0, .24)), t.of(rivet=.07): t.panel(-.18, .18, -.18, .18, .012)
    tx, tz = cx + .52, 1.44; gy = cy - .10
    g = M.part('gun', (tx, cy, tz), 'turret')
    with g.at((tx, gy, tz)):
        g.lathe([(.12, -.12), (.14, -.09), (.14, .09), (.12, .12)], 8, 'y', a0=math.radians(10), a1=math.radians(170), caps=False)
        for y, f in ((-.12, 0), (.12, 1)): g.poly([(x, y, z) for x, z in circle(.12, 8, a0=math.radians(-80), a1=math.radians(80))], flip=bool(f))
        with g.at((.13, 0, 0)): g.lathe([(.05, 0), (.045, .10), (.03, .11)], 8, 'x')
    b = M.part('barrel', (tx, gy, tz), 'gun', recoil=.03)
    with b.at((tx, gy, tz)), b.of('steel'): barrel(b, [(.20, .026), (.42, .026), (.43, .016), (.60, .014), (.605, .020), (.64, .020)], .006, 7)
    M.place('muzzle', (tx + .64, gy, tz), 'gun'); M.place('muzzle_mg', (tx + .64, gy, tz), 'gun'); M.place('hatch_commander', (cx - .10, cy + .17, 1.77), 'turret')


def make():
    M = Model('AMR35', mats.common({'paint': three_tone(12.0, .8, mud_top=.5)}))
    hull(M)
    path = belt([(-1.62, .50, .27), (-1.05, .775, .075), (-.42, .785, .075), (.22, .79, .075), (.86, .79, .075), (1.55, .52, .30)] + [(x, .275, .245) for x in WHEELS])
    tracks(M, path, .74, .22, .08, thick=.025, horn=.04)
    def road(m):
        with m.of('rubber'): m.lathe([(.235, -.06), (.245, -.045), (.245, .045), (.235, .06), (.195, .06)], 14, 'y', caps=False)
        m.lathe([(.195, .055), (.16, .02), (.07, .02), (.055, .07), (0, .07)], 14, 'y', caps=False); holes(m, .115, .025, 6, .023)
    wheels(M, road, [(i + 1, x, .275) for i, x in enumerate(WHEELS)], .75)
    wheels(M, lambda m: road_wheel(m, .072, .14, .02, dish=.01, hub=.4, hub_out=.02, n=8), [(5 + i, x, z) for i, (x, z) in enumerate(((.86, .79), (.22, .79), (-.42, .785), (-1.05, .775)))], .74)
    wheels(M, lambda m: idler_or_sprocket(m, .285, .17, .045, .08, .04, 6, 16, tooth=16, tooth_out=.035, spoke=(.09, .07)), [(9, 1.55, .52)], .74)
    wheels(M, lambda m: idler_or_sprocket(m, .262, .17, .045, .07, .04, 6, 14, spoke=(.08, .06)), [(10, -1.62, .50)], .74)
    turret(M)
    M.place('exhaust', (-1.92, -.80, 1.0), turn=math.pi); M.place('hitch', (-1.8, 0, .55), turn=math.pi); M.place('smoke', (-1.3, 0, 1.3))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 3.85)

"""Vickers Medium Mark IIA, the tank of the British battalions until the cruisers came in 1938. Run: tools/assets/blender tools/assets/allies/vickers_medium.py

length 5.33, width 2.82, height 2.69 (17 ft 6 in, 9 ft 3 in, 8 ft 10 in)      en.wikipedia, Vickers Medium Mark II (read December 2026)
no drawing at hand: shape and places after two photographs on Commons, the Mk IIA that stood at Aberdeen and an Australian one climbing a bank, scaled by those measures; +-10 cm. The front with the engine at its left
and the driver under a drum at its right, the skirts over the wheels, a Vickers in each side, the 3-pounder. Dark green, as the Army painted before 1939; the tone is ours.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from british import water_mg; import mats, sheet

T = 1.235                                                                  # the middle of the track


def hull(M):
    m = M.part('hull')
    with m.core(): m.shell([(-2.36, .62), (-2.0, .42), (1.35, .40), (1.95, .58), (2.22, .92), (2.24, 1.385), (-2.36, 1.385)], .98, {4: .10})
    for s in (1, -1): m.rivets((2.20, s * .92, .95), (2.23, s * .92, 1.33), (1, 0, 0), .10, .04)
    m.mark('belly')
    # mudguards the whole length, thin, over everything
    with m.both():
        with m.core(2): m.box(-2.45, 2.28, .96, 1.41, 1.345, 1.37)
        m.box(-2.45, 2.28, 1.39, 1.41, 1.30, 1.345)
        with m.core(2): m.hexa([(2.24, .97, .82), (2.44, 1.06, .90), (2.44, 1.09, .90), (2.24, 1.0, .82)], [(2.24, .97, 1.36), (2.46, 1.06, 1.36), (2.46, 1.09, 1.36), (2.24, 1.0, 1.36)])       # wings before the tracks
    # the sloping front: a low sill, then up to the fighting chamber; the right side for the driver, the left for the engine
    A = [(2.24, -1.0, 1.37), (2.24, 1.0, 1.37), (.45, 1.14, 1.37), (.45, -1.14, 1.37)]
    B = [(2.16, -.94, 1.53), (2.16, .94, 1.53), (.45, 1.09, 1.53), (.45, -1.09, 1.53)]
    C = [(1.08, -.60, 1.93), (1.08, .52, 1.93), (.45, .80, 1.93), (.45, -.84, 1.93)]
    with m.core(), m.of(rivet=.09): m.hexa(A, B, False, False); m.hexa(B, C, False)
    with m.core(2): m.hexa([(.62, .76, 1.92), (.62, -.80, 1.92), (1.06, -.58, 1.92), (1.06, .50, 1.92)], [(.62, .74, 1.96), (.62, -.78, 1.96), (1.02, -.56, 1.96), (1.02, .48, 1.96)], False)
    for y in (-.93, .93): m.rivets((2.13, y, 1.545), (1.10, y * .63, 1.925), (.35, 0, 1), .10, .04)
    for y in (-.02, .10): m.rivets((2.13, y, 1.548), (1.10, y, 1.935), (.36, 0, 1), .10, .035)
    m.rivets((2.22, -.92, 1.44), (2.22, .92, 1.44), (1, 0, .4), .10, .035)
    with m.at((.98, -.36, 1.90)):                                           # the driver's drum, with a slit and a lid in two halves
        with m.core(2): m.lathe([(.36, -.06), (.36, .20), (.35, .215)], 16, caps=False)
        m.lathe([(.35, .215), (.335, .225), (0, .225)], 16); m.rivets((-.25, -.363, .08), (.25, -.363, .08), (0, -1, 0), .08, .03)
        with m.frame((.36, 0, .10), (0, 1, 0), (1, 0, 0)):
            m.box(-.20, .20, -.065, .085, -.03, .035, False, .008)
            with m.of('dark'), m.drawn(): m.box(-.10, .10, -.012, .016, .035, .039)
        m.hinge(0, -.02, .5, .014); m.handle(.17, 0, .12); m.handle(-.17, 0, .12)
    n = (.36, 0, 1.0)
    with m.frame((1.64, .36, 1.728), (-1, 0, .37), n):                      # over the engine: a hinged cover, the round filler of its cooling air
        m.panel(-.36, .32, -.30, .27, .02); m.hinge(-.2, .27, .14, .014); m.hinge(.16, .27, .14, .014)
        with m.at((-.02, -.02, .018)):
            with m.core(2): m.lathe([(.25, 0), (.25, .075), (.235, .09)], 16, caps=False)
            m.lathe([(.235, .09), (0, .095)], 16, caps=False); m.handle(0, 0, .16)
    with m.frame((1.68, -.42, 1.712), (-1, 0, .37), n): m.panel(-.28, .22, -.22, .24, .02); m.handle(.0, .0, .16); m.hinge(-.28, 0, .3, .014, rz=90)
    for y in (.72, -.72): headlamp(m, 2.30, y, 1.60, .10, (2.16, y, 1.45))
    for y in (.55, -.55): shackle(m, y, .92, 2.24)
    m.mark('front')
    # the fighting chamber: walls a little drawn in, the roof falls to the rear
    lo = [(.64, -1.14, 1.37), (.64, 1.14, 1.37), (-2.32, 1.14, 1.37), (-2.32, -1.14, 1.37)]
    hi = [(.58, -.98, 1.97), (.58, .98, 1.97), (-2.20, .98, 1.93), (-2.20, -.98, 1.93)]
    with m.core(), m.of(rivet=.10): m.hexa(lo, hi, False)
    side = lambda x, z: (x, 1.14 - .16 * (z - 1.37) / .6, z)
    with m.both():
        nn = (0, .6, .16)
        for x in (-.70, -1.42): m.rivets(side(x, 1.42), side(x, 1.92), nn, .09, .04)
        m.rivets(side(-2.24, 1.41), side(.56, 1.41), nn, .09, .035); m.rivets(side(-2.14, 1.895), side(.52, 1.93), nn, .09, .035)
        with m.frame(side(-1.38, 1.66), (1, 0, 0), nn):                      # a Vickers in a round housing
            with m.core(2): m.lathe([(.17, -.02), (.17, .05), (.14, .10), (.08, .13), (0, .135)], 12, caps=False)
            m.disc(.22, .02, 14)
            with m.at((0, 0, .06), ry=-70): water_mg(m, .34, .045)
        with m.frame(side(-.28, 1.66), (1, 0, 0), nn):                       # the door with its frame, standing out
            with m.core(2): m.box(-.26, .26, -.24, .22, 0, .10, False, .02)
            m.panel(-.21, .21, -.19, .17, .115); m.handle(.12, 0, .12, rz=90); m.hinge(-.24, .1, .1); m.hinge(-.24, -.1, .1)
        with m.frame(side(.36, 1.62), (-1, 0, 0), nn): m.grille(-.14, .14, -.12, .12, 5, .01, .03, False)
        with m.frame(side(-1.0, 1.70), (1, 0, 0), nn):
            for q in (-.14, .10): m.handle(q, 0, .12)
    with m.frame((-2.26, 0, 1.65), (0, -1, 0), (-1, 0, .2)):                 # the door at the back
        with m.core(2): m.box(-.38, .38, -.24, .24, 0, .05, False, .015)
        m.handle(.24, 0, .14, rz=90); m.hinge(-.38, .14, .12); m.hinge(-.38, -.14, .12)
        for y in (-.24, .24): m.rivets((-.9, y, .004), (-.45, y, .004), (0, 0, 1), .10, .035); m.rivets((.45, y, .004), (.9, y, .004), (0, 0, 1), .10, .035)
    m.mark('chamber')
    pipe(m, [(1.02, 1.19, 1.44), (-2.40, 1.19, 1.44)], .042, 8, mat='paint'); pipe(m, [(-.0, 1.31, 1.43), (-2.62, 1.31, 1.42)], .036, 8, mat='paint')
    with m.at((1.05, 1.20, 1.45)), m.of('rust'), m.core(2): m.cyl(.085, -.55, .35, 10, 'x', .02)
    for x in (-.4, -1.3, -2.1):
        with m.at((x, 1.25, 1.37)): m.box(-.02, .02, -.13, .13, 0, .10, False, .006)
    with m.at((-.5, -1.27, 1.37)): box(m, -.55, .55, -.12, .12, .20, 2); m.shovel(-1.55, 0, .85); m.crowbar(.7, .05, 1.0); m.axe(.75, -.07, .7)
    with m.at((-1.75, -1.27, 1.46)): tarp(m, 0, 0, .75, .09)
    # what hangs beside the wheels: the skirt that is high before and low behind, the tubes of the springs over it, the rail of the upper run
    sk = [(2.10, .98), (1.42, 1.00), (1.30, .88), (.40, .62), (-1.35, .66), (-1.62, .70), (-1.92, .62), (-1.84, .30), (-1.52, .11), (1.32, .11), (1.72, .28), (2.02, .62)]
    with m.both():
        with m.core(2): m.poly([(x, 1.415, z) for x, z in sk], flip=True)
        m.poly([(x, 1.385, z) for x, z in sk])
        for (x0, z0), (x1, z1) in zip(sk, sk[1:] + sk[:1]): m.quad((x0, 1.385, z0), (x0, 1.415, z0), (x1, 1.415, z1), (x1, 1.385, z1))
        for p, q in zip(sk[:6], sk[1:7]): m.rivets((p[0] - .03, 1.415, p[1] - .06), (q[0] + .03, 1.415, q[1] - .06), (0, 1, 0), .11, .04)
        m.rivets((-1.38, 1.415, .19), (1.0, 1.415, .19), (0, 1, 0), .11, .04)
        with m.frame((0, 1.415, 0), (-1, 0, 0), (0, 1, 0)):                 # y runs up
            for x in (-1.0, -.35, .30, .95): m.panel(x - .09, x + .09, .30, .46, .02); m.bolt(x, .33); m.bolt(x, .43)
            with m.of('dark'), m.drawn(): m.box(-2.0, -1.78, .84, .93, .0, .006)
        with m.at((-1.80, 1.42, .74)): m.tube([(.28, 0, -.08), (-.30, 0, .10)], .05, 6)
        with m.core(2): m.box(-1.6, 1.45, 1.0, 1.06, .32, 1.14)
        for x in (1.05, .45, -.15, -.75, -1.35): m.tube([(x, 1.22, .55), (x, 1.22, .92)], .085, 9); m.tube([(x, 1.22, .92), (x, 1.22, .98)], .11, 9)
        m.box(-1.85, 1.60, 1.36, 1.385, 1.00, 1.05)
        for x in (.75, .15, -.45, -1.05): m.box(x - .015, x + .015, 1.37, 1.39, .66, 1.02)
    m.mark('skirts')


def turret(M):
    cx, zb = -.62, 1.955; zr = 2.50; t = M.part('turret', (cx, 0, zb), 'hull')
    k = 18; out = lambda r, z, back=0.0, sx=1.0: [(r * sx * math.cos(TAU * i / k) - .04, r * math.sin(TAU * i / k), z - back * max(0, -math.cos(TAU * i / k))) for i in range(k)]
    with t.at((cx, 0, 0)):
        t.lathe([(.80, zb - .02), (.80, zb + .03)], 20, caps=False)
        with t.core(): t.loft([out(.86, zb + .02), out(.84, zb + .30), out(.79, zr - .02, .20, .98)], (True, True), smooth=False)
        for z, r, b in ((zb + .07, .862, 0), (zr - .07, .812, .19)):
            q = out(r, z, b)
            for i in range(k): t.rivets(q[i], q[(i + 1) % k], (math.cos(TAU * (i + .5) / k), math.sin(TAU * (i + .5) / k), .1), .09, .035)
        with t.at((-.10, 0, zr - .045)):      # the commander's hood, like a bishop's hat, its two halves shut; the hatch of the loader
            with t.core(2): t.hexa([(.26, -.26, 0), (.26, .26, 0), (-.26, .26, -.10), (-.26, -.26, -.10)], [(.20, -.03, .21), (.20, .03, .21), (-.20, .03, .19), (-.20, -.03, .19)], False)
            t.hinge(0, .27, .3); t.hinge(0, -.27, .3); t.handle(0, .15, .12)
        with t.at((.42, .34, zr - .02)): periscope(t, .08, .05)
        for a in (38, -38, 90, -90, 142, -142):                              # slits
            c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
            with t.frame((.84 * c - .04, .84 * s, zb + .33), (-s, c, 0), (c, s, .08)):
                t.box(-.075, .075, -.10, .10, -.01, .03, False, .01)
                with t.of('dark'), t.drawn(): t.box(-.05, .05, -.012, .012, .03, .034)
        with t.at((-.86, 0, zb + .22)):                                      # the counterweight: a box at the back
            with t.core(2): t.box(-.20, .10, -.32, .32, -.12, .17, True, .015)
            t.handle(-.05, 0, .2)
        with t.frame((.80, 0, zb + .27), (0, 1, 0), (1, 0, .05)):            # the plate of the gun
            with t.core(2): t.box(-.27, .27, -.20, .20, -.06, .05, False, .02)
            for x in (-.22, .22):
                for y in (-.15, .15): t.bolt(x, y)
    tx, tz = cx + .80, zb + .28; g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)):
        with g.core(2): g.lathe([(.15, .02), (.15, .10), (.12, .16), (.05, .165)], 12, 'x', caps=False)
        with g.at((.03, -.19, -.02)): water_mg(g, .36, .045)
    b = M.part('barrel', (tx, 0, tz), 'gun', recoil=.25)
    with b.at((tx, 0, tz)): barrel(b, [(.05, .085), (.42, .08), (.44, .062), (1.10, .050), (1.52, .042), (1.525, .052), (1.60, .052)], .0235, 10)
    M.place('muzzle', (tx + 1.6, 0, tz), 'gun'); M.place('muzzle_mg', (tx + .45, -.19, tz), 'gun'); M.place('hatch_commander', (cx - .10, 0, zr), 'turret')


def make():
    M = Model('VickersMedium', mats.common({'paint': mats.paint((.225, .275, .185), wear=.35, dust=.45, mud_top=.7)}))
    hull(M)
    path = belt([(-2.10, .76, .375), (-1.55, 1.14, .08), (1.55, 1.15, .08), (2.12, .80, .36), (1.55, .17, .13), (-1.62, .17, .13)])
    tracks(M, path, T, .33, .140, thick=.045, both=True)
    wheels(M, lambda q: idler_or_sprocket(q, .355, .22, .06, .10, .03, 6, 16, plate=True), [(1, 2.12, .80)], T)
    wheels(M, lambda q: idler_or_sprocket(q, .35, .22, .06, .12, .03, 6, 14, tooth=16, tooth_out=.04, plate=True), [(2, -2.10, .76)], T)
    turret(M)
    M.place('exhaust', (-2.62, 1.31, 1.42), turn=math.pi); M.place('hitch', (-2.36, 0, .75), turn=math.pi); M.place('smoke', (1.2, .4, 1.9))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 5.4)

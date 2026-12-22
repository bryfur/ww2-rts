"""British cruiser tanks: A9 (Mk I), A10 (Mk II), A13 (Mk III / IV). Run: tools/assets/blender tools/assets/allies/cruisers.py [A10|A13]

A9:  length 5.79, width 2.50, height 2.65; track 0.271 with 78 links      onwar.com (Cruiser Tank Mk. I)
A10: length 5.51 (5.59), width 2.54, height 2.59 (2.65)                   en.wikipedia (Cruiser Mk II)
A13: length 6.02, width 2.54, height 2.59; track 0.246 with 119 links     onwar.com (Cruiser Tank Mk. III), en.wikipedia
places of everything on A9 and A13: measured on the four-view drawings shown at onwar.com (A13 by K. Musgrave)
A10: on the A9's measures; its broad front, the steps of the bow, lamps and machine gun after a photograph of the one at Bovington and one on the
  move (en.wikipedia, Cruiser Mk II), +-6 cm
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from british import *; import mats, sheet


def heavy_hull(M, kind):
    """A9 and A10: Vickers bogies with one large and two small wheels each"""
    m = M.part('hull'); w = .82; a9 = kind == 'A9'
    low = [(-2.62, .50), (2.30, .44), (2.72, .56), (2.76, .80), (2.20, 1.10), (-2.62, 1.12), (-2.72, .78)]
    with m.core(): m.shell(low, w, {1: .08, 2: .08, 3: .09, 5: .10, 6: .10})
    # nose is cut back at the sides
    with m.core():
        with m.of(rivet=.095):
            m.hexa([(.93, -.90, 1.09), (.93, .90, 1.09), (-.50, .90, 1.09), (-.50, -.90, 1.09)], [(.93, -.90, 1.655), (.93, .90, 1.655), (-.50, .90, 1.655), (-.50, -.90, 1.655)], False)
        if a9:
            m.hexa([(2.18, -.27, 1.08), (2.18, .27, 1.08), (.90, .27, 1.08), (.90, -.27, 1.08)], [(1.84, -.23, 1.56), (1.84, .23, 1.56), (.90, .23, 1.56), (.90, -.23, 1.56)], False)
        else:
            with m.of(rivet=.10): m.hexa([(.90, -.99, 1.09), (1.66, -.99, 1.09), (2.02, -.72, 1.09), (2.02, .72, 1.09), (1.66, .99, 1.09), (.90, .99, 1.09)], [(.90, -.93, 1.625), (1.62, -.93, 1.60), (1.95, -.68, 1.585), (1.95, .68, 1.585), (1.62, .93, 1.60), (.90, .93, 1.625)], False)      # wide, its corners cut off
        # engine room: louvred cheeks over the tracks, roof falling to the rear
        m.hexa([(-.50, -.82, 1.09), (-.50, .82, 1.09), (-1.66, .82, 1.09), (-1.66, -.82, 1.09)], [(-.50, -.80, 1.56), (-.50, .80, 1.56), (-1.36, .80, 1.56), (-1.36, -.80, 1.56)], False)
        m.prism([(-1.60, 1.10), (-1.36, 1.55), (-1.50, 1.52), (-2.12, 1.22), (-2.14, 1.10)], -.62, .62)
    m.mark('body')
    if a9:
        for n, y in ((2, .58), (3, -.58)): small_turret(M, n, 1.35, y)
        with m.frame((2.01, 0, 1.32), (0, 1, 0), (.48, 0, .34)):         # driver's hood
            m.box(-.19, .19, -.16, .13, 0, .03, False, .01); m.box(-.10, .10, -.06, .06, .028, .055, False, .01)
            with m.of('dark'), m.drawn(): m.box(-.075, .075, -.015, .01, .055, .059)
        with m.at((1.45, 0, 1.56)): m.panel(-.42, .32, -.20, .20, .015); m.handle(.1, 0)
    else:
        n = (.50, 0, .07)
        with m.frame((1.985, .02, 1.35), (0, 1, 0), n):                 # driver's flap in the middle, a second look-out left, the machine gun right
            m.box(-.18, .18, -.12, .14, 0, .03, False, .01); m.box(-.10, .10, -.03, .06, .028, .055, False, .01); m.box(.36, .56, -.05, .07, 0, .03, False, .01); m.hinge(-.1, .15, .1, .016); m.hinge(.1, .15, .1, .016)
            with m.of('dark'), m.drawn(): m.box(-.075, .075, .0, .025, .055, .059); m.box(.39, .53, .0, .02, .03, .034)
            for y in (-.21, .21): m.rivets((-.64, y, 0), (.62, y, 0), (0, 0, 1), .09, .05)
        with m.frame((1.985, -.46, 1.35), (0, 1, 0), n): ball(m, .09, .15, .03, .32, 12); M.place('muzzle_hull', (2.38, -.46, 1.41))
        with m.at((1.45, .10, 1.605)): m.panel(-.25, .28, -.22, .22, .02); m.handle(.1, .1)
        with m.at((1.45, -.45, 1.605)): m.panel(-.25, .28, -.22, .22, .02); m.handle(.1, .1)
        with m.frame((2.48, 0, .955), (-.56, 0, .30), (.30, 0, .56)):   # four steps across the whole bow
            for i in range(4): m.box(-.25 + .15 * i, -.17 + .15 * i, -.76, .76, 0, .045, False, .015)
        for s in (1, -1):
            for x in (.72, .20, -.32): m.rivets((x, s * .905, 1.14), (x, s * .905, 1.62), (0, s, 0), .11, .06)
    with m.frame((2.48, 0, .955), (-.56, 0, .30), (.30, 0, .56)):         # cooling slits in the bow
        for i in range(3) if a9 else (): m.box(-.14 + .13 * i, -.09 + .13 * i, -.28, .28, 0, .03, False, .012)
    for y in (.62, -.62) if a9 else (.98, -.98): headlamp(m, 2.44 if a9 else 2.20, y, 1.12 if a9 else 1.27, .125, (2.30 if a9 else 2.10, y, .98 if a9 else 1.14))
    for y in (.42, -.42): shackle(m, y, .66, 2.74); shackle(m, y, .70, -2.70, -1)
    m.mark('front')
    for s in (1, -1):
        for i in range(4):                                                # broad horizontal slats of the air intakes
            z = 1.12 + .085 * i; y = 1.20 - .055 * max(0, i - 1)
            m.hexa([(-.52, s * .80, z), (-.52, s * y, z), (-1.64 + .05 * i, s * y, z), (-1.64 + .05 * i, s * .80, z)][::s], [(-.52, s * .80, z + .055), (-.52, s * (y - .03), z + .055), (-1.64 + .05 * i, s * (y - .03), z + .055), (-1.64 + .05 * i, s * .80, z + .055)][::s])
    with m.of('dark'):
        for s in (1, -1): m.box(-1.58, -.53, *sorted((s * .82, s * 1.05)), 1.11, 1.46)
    with m.core(2):
        for s in (1, -1): m.hexa([(-.52, s * .80, 1.46), (-.52, s * 1.10, 1.46), (-1.46, s * 1.06, 1.46), (-1.52, s * .80, 1.46)][::s], [(-.52, s * .80, 1.565), (-.52, s * 1.02, 1.52), (-1.40, s * 1.0, 1.52), (-1.42, s * .80, 1.55)][::s])
    with m.at((-.93, 0, 1.558)):
        with m.core(2): m.hexa([(.33, -.36, 0), (.33, .36, 0), (-.46, .36, 0), (-.46, -.36, 0)], [(.30, -.33, .07), (.30, .33, .07), (-.34, .30, .07), (-.34, -.30, .07)], False)
        for s in (1, -1): m.panel(-.40, .36, *sorted((s * .42, s * .72)), .015); m.handle(0, s * .57)
    with m.frame((-1.78, 0, 1.39), (-.62, 0, -.30), (-.30, 0, .62)): m.panel(-.22, .28, -.50, .50, .015); m.handle(0, .3); m.handle(0, -.3)
    with m.at((-2.36, 0, 1.27)), m.of('rust'): m.lathe([(.10, -.88), (.145, -.84), (.145, .32), (.10, .36)], 11, 'y')
    pipe(m, [(-1.62, .42, 1.48), (-1.80, .40, 1.44), (-2.15, .42, 1.24), (-2.34, .46, 1.26), (-2.36, .34, 1.27)], .045, 7, False); pipe(m, [(-2.36, -.86, 1.27), (-2.36, -1.0, 1.27), (-2.52, -1.02, 1.26)], .045, 7)
    m.mark('engine')
    guard = [(2.86, .92), (2.78, 1.02), (2.60, 1.09), (2.3, 1.10), (-1.68, 1.10), (-1.72, 1.17), (-2.74, 1.17), (-2.86, 1.08)]
    with m.both(): fender(m, guard, .80, 1.245, lip=.05)
    with m.both(): m.poly([(2.86, 1.245, .92), (2.60, 1.245, 1.09), (1.85, 1.245, 1.09), (2.20, 1.245, .90), (2.56, 1.245, .74), (2.62, 1.245, .74)], flip=True)
    for s in (1, -1):
        with m.at((.22, s * 1.07, 1.10)): m.box(-.70, .70, -.14, .16, 0, .30, False, .02); 
        for x in (-.4, .22, .84):
            with m.at((x, s * 1.07, 1.10)): m.box(-.02, .02, -.15, .17, 0, .305, False)
    with m.at((1.6, 1.06, 1.105)): m.axe(-.05, .05, .8); m.crowbar(-.05, -.08, 1.0)
    with m.at((1.55, -1.05, 1.105)): m.shovel(0, 0, .95)
    with m.at((-2.2, .98, 1.175)): tarp(m, 0, 0, .75, .10)
    rope(m, [(2.3, .30, 1.06), (1.9, .60, 1.12), (1.75, .95, 1.12), (1.2, 1.18, 1.12)], .015)
    m.mark('guards')
    with m.both():                                                        # brackets of the bogies with their springs
        for xb, k in ((.80, 1), (-1.28, -1)):
            with m.core(2): m.prism([(xb + .30, 1.02), (xb - .30, 1.02), (xb - .09, .50), (xb + .09, .50)], .84, .93, (False, True))
            with m.at((xb, 0, .62)): m.lathe([(.08, .93), (.08, .97), (0, .98)], 9, 'y', caps=False)
            xs, xe = (.75, .18) if k > 0 else (-1.18, -.67)
            m.prism([(xb + .08 * k, .55), (xb + .62 * k - .0, .40), (xb + .60 * k, .32), (xb - .02 * k, .44)], .90, .98, (False, True)); m.prism([(xs + .10 * k, .24), (xe - .10 * k, .24), (xe, .33), ((xs + xe) / 2, .46), (xs, .33)], .90, .98, (False, True))
            a, b = V((xb - .06 * k, .945, .58)), V((xe + .06 * k, .945, .42)); n = 5
            with m.of('steel'): m.tube([a.lerp(b, i / (2 * n)) for i in range(2 * n + 1)], [.05 if i % 2 else .035 for i in range(2 * n + 1)], 6)
        with m.at((2.40, 0, .68)): m.cyl(.06, .80, 1.0, 6, 'y')
        with m.at((-2.50, 0, .70)): m.cyl(.22, .81, .93, 9, 'y')
    m.mark('gear')
    path = belt([(-2.50, .70, .30), (-1.28, .90, .075), (-.25, .89, .075), (.80, .91, .075), (2.40, .68, .27), (1.30, .325, .285), (.70, .27, .23), (.18, .27, .23), (-.67, .27, .23), (-1.18, .27, .23), (-1.76, .325, .285)])
    tracks(M, path, 1.07, .27, .150, thick=.035, horn=.06)
    big = lambda q: road_wheel(q, .28, .24, .055, dish=.03, hub=.34, hub_out=.02, n=13, bolts=0); small = lambda q: road_wheel(q, .228, .24, .045, dish=.025, hub=.34, hub_out=.02, n=12)
    wheels(M, big, [(1, 1.30, .325), (6, -1.76, .325)], 1.07); wheels(M, small, [(i + 2, x, .27) for i, x in enumerate((.70, .18, -.67, -1.18))], 1.07)
    wheels(M, lambda q: road_wheel(q, .07, .18, .02, dish=.01, hub=.4, hub_out=.02, n=8), [(7, .80, .90), (8, -.25, .88), (9, -1.28, .89)], 1.07)
    wheels(M, lambda q: road_wheel(q, .265, .20, .05, dish=.03, hub=.34, hub_out=.02, n=13), [(10, 2.40, .68)], 1.07)
    wheels(M, lambda q: (idler_or_sprocket(q, .285, .20, .05, .12, .03, 6, 14, tooth=14, tooth_out=.04, plate=True), holes(q, .20, .014, 8, .102)), [(11, -2.50, .70)], 1.07)
    cruiser_turret(M, 0, 0, 'flat')
    M.place('exhaust', (-2.52, -1.02, 1.26), turn=math.pi); M.place('hitch', (-2.75, 0, .7), turn=math.pi); M.place('smoke', (-1.2, 0, 1.6))
    if a9: M.most = {('turret_2', 1): 80, ('turret_3', 1): 80, ('turret_2', 2): 30, ('turret_3', 2): 30, ('turret_2', 3): 10, ('turret_3', 3): 10, ('hull', 3): 43, ('hull', 1): 780}


def small_turret(M, n, cx, cy):
    """the A9's little drum with a Vickers beside the driver"""
    r = .42; zb = 1.10
    t = M.part(f'turret_{n}', (cx, cy, zb), 'hull', arc=[-55, 90] if cy > 0 else [-90, 55])
    with t.at((cx, cy, 0)):
        with t.core(): t.lathe([(r, zb), (r, 1.655), (r * .97, 1.67), (0, 1.67)], 16)
        t.rivets((r * .72, r * .72, 1.14), (r * .72, r * .72, 1.63), (1, 1, 0), .10, .04); t.rivets((r * .72, -r * .72, 1.14), (r * .72, -r * .72, 1.63), (1, -1, 0), .10, .04)
        with t.at((0, 0, 1.67)): t.panel(-.36, .30, -.19, .19, .015); t.hinge(-.05, .19, .1, .014); t.hinge(-.05, -.19, .1, .014); t.handle(.05, .05)
        with t.frame((r - .01, 0, 1.33), (0, 1, 0), (1, 0, 0)):
            t.box(-.17, .17, -.17, .18, -.02, .05, False, .02)
            with t.of('dark'), t.drawn(): t.box(.08, .12, -.05, .10, .05, .054)
        with t.at((r + .03, -.05, 1.32)): water_mg(t, .34, .06)
    M.place(f'muzzle_mg_{n}', (cx + r + .45, cy - .05, 1.32), f'turret_{n}')


def a13(M):
    m = M.part('hull'); w = .80
    low = [(-2.60, .42), (2.42, .36), (2.86, .72), (2.92, 1.14), (2.50, 1.20), (-2.66, 1.18), (-2.72, .90)]
    with m.core(): m.shell(low, w, {1: .09, 2: .09, 3: .10, 5: .10, 6: .10})
    with m.core(), m.of(rivet=.10):
        m.hexa([(1.55, -.88, 1.17), (1.55, .88, 1.17), (-2.16, .88, 1.17), (-2.16, -.88, 1.17)], [(1.53, -.87, 1.475), (1.53, .87, 1.475), (-2.14, .87, 1.475), (-2.14, -.87, 1.475)], False)
        m.hexa([(2.03, -.31, 1.18), (2.03, .31, 1.18), (1.5, .31, 1.18), (1.5, -.31, 1.18)], [(2.0, -.30, 1.47), (2.0, .30, 1.47), (1.5, .30, 1.47), (1.5, -.30, 1.47)], False)
        m.hexa([(-2.10, -.80, 1.17), (-2.10, .80, 1.17), (-2.70, .80, 1.17), (-2.70, -.80, 1.17)], [(-2.12, -.79, 1.47), (-2.12, .79, 1.47), (-2.60, .79, 1.32), (-2.60, -.79, 1.32)], False)
    m.mark('body')
    with m.frame((2.02, 0, 1.33), (0, 1, 0), (1, 0, .1)):
        m.box(-.24, .24, -.11, .11, 0, .03, False, .01); m.box(-.10, .10, -.03, .06, .028, .055, False, .01)
        with m.of('dark'), m.drawn(): m.box(-.075, .075, .0, .025, .055, .059)
    with m.at((1.78, 0, 1.472)): m.panel(-.24, .20, -.28, -.01, .018); m.panel(-.24, .20, .01, .28, .018); m.handle(0, .06); m.handle(0, -.06)
    for s in (1, -1):
        with m.frame((2.42, s * .55, 1.198), (1, 0, -.12), (.12, 0, 1)): m.panel(-.30, .02, -.16, .16, .015); m.panel(.10, .40, -.16, .16, .015); m.handle(-.2, 0); m.handle(.3, 0)
        with m.at((2.30, s * .84, 1.195)): m.box(-.14, .14, -.03, .03, 0, .03, False, .01)
        for x in (1.3, .3, -.7, -1.7): m.rivets((x, s * .885, 1.22), (x, s * .885, 1.45), (0, s, 0), .08, .04)
    with m.frame((2.90, .30, .93), (0, 1, 0), (1, 0, -.12)), m.of('white'), m.drawn(): m.poly([(x, y, .004) for x, y in ((-.22, -.05), (.22, -.05), (.22, .05), (-.22, .05))])
    for y in (.45, -.45): shackle(m, y, .62, 2.80); shackle(m, y, .66, -2.68, -1)
    m.mark('front')
    with m.at((-1.0, 0, 1.475)):                                          # deck: doors in the middle, two louvres either side
        m.panel(-.52, .14, -.34, .34, .018); m.handle(-.35, .1); m.hinge(-.53, .2, .1, .014, 90); m.hinge(-.53, -.2, .1, .014, 90)
        for s in (1, -1):
            for x0, x1 in ((.28, .60), (-.44, .10)):
                y0, y1 = sorted((s * .46, s * .76)); m.box(x0 - .03, x1 + .03, y0 - .03, y1 + .03, 0, .025, False, .01); m.grille(x0, x1, y0, y1, 5 if x1 < .2 else 4, .025, .02, across=False)
        with m.at((-.82, 0, 0)): m.panel(-.25, .25, -.72, .72, .02); m.handle(0, .5); m.handle(0, -.5)
    with m.frame((-2.36, 0, 1.398), (-.48, 0, -.15), (-.15, 0, .48)):
        for i in range(3): m.box(-.16 + .13 * i, -.13 + .13 * i, -.70, -.06, 0, .03, False, .008); m.box(-.16 + .13 * i, -.13 + .13 * i, .06, .70, 0, .03, False, .008)
    pipe(m, [(-2.66, .52, 1.24), (-2.80, .56, 1.24), (-2.82, .78, 1.13), (-2.82, 1.0, 1.12)], .06, 7); pipe(m, [(-2.66, -.52, 1.24), (-2.80, -.56, 1.24), (-2.82, -.78, 1.13), (-2.82, -1.0, 1.12)], .06, 7)
    m.mark('engine')
    guard = [(3.01, .82), (3.0, .98), (2.92, 1.09), (2.78, 1.16), (2.55, 1.19), (1.6, 1.215), (0, 1.235), (-1.4, 1.225), (-2.2, 1.19), (-2.72, 1.10), (-2.92, .99), (-3.0, .82)]
    with m.both():
        fender(m, guard, .78, 1.27, lip=.045)
        m.poly([(3.0, 1.268, .84), (2.92, 1.268, 1.08), (2.55, 1.268, 1.18), (1.35, 1.268, 1.20), (1.35, 1.268, 1.15), (2.1, 1.268, .98)], flip=True); m.poly([(-1.35, 1.268, 1.21), (-2.2, 1.268, 1.18), (-2.92, 1.268, .98), (-3.0, 1.268, .82), (-1.35, 1.268, 1.16)], flip=True)
        with m.core(2): m.box(.02, 1.50, .90, 1.24, 1.22, 1.44, False, .015); m.box(-2.18, -1.34, .90, 1.24, 1.21, 1.46, False, .015)
        for x in (.08, .75, 1.42): m.box(x - .02, x + .02, 1.235, 1.255, 1.24, 1.38)
    headlamp(m, 2.60, 1.08, 1.33, .085, (2.56, 1.08, 1.19)); headlamp(m, 2.60, -1.08, 1.33, .085, (2.56, -1.08, 1.19))
    with m.at((-.65, 1.08, 1.235)): tarp(m, 0, 0, 1.1, .10); 
    with m.at((-.65, -1.08, 1.235)): m.shovel(.1, .05, 1.0); m.axe(.1, -.10, .75)
    for i in range(3):
        with m.at((-1.62 - .16 * i, 1.07, 1.462), rz=90): can(m, .26, .13, .30)
    rope(m, [(2.6, -.30, 1.19), (2.2, -.40, 1.20), (2.1, -.75, 1.20), (1.7, -.80, 1.21)], .015)
    m.mark('guards')
    with m.both():
        for x in (1.67, .45, -.87, -1.71): m.prism([(x - .05, .39), (x + .05, .39), (x + .48, .42), (x + .46, .52)], .80, .88, (False, True))
        with m.at((2.58, 0, .70)): m.cyl(.06, .78, .95, 6, 'y')
        with m.at((-2.52, 0, .62)): m.cyl(.23, .79, .88, 10, 'y')
    m.mark('gear')
    W = [1.67, .45, -.87, -1.71]
    path = belt([(-2.52, .62, .30)] + [(x, .43, .405) for x in W[::-1]] + [(2.58, .70, .245)] + [(x, .43, .395) for x in W])
    tracks(M, path, 1.01, .246, .115, thick=.03, horn=.09)
    wheels(M, lambda q: (road_wheel(q, .395, .20, .05, dish=.035, hub=.30, hub_out=.02, n=18, bolts=0), holes(q, .315, .008, 16, .064), holes(q, .10, .010, 8, .122)), [(i + 1, x, .43) for i, x in enumerate(W)], 1.01)
    wheels(M, lambda q: idler_or_sprocket(q, .24, .17, .045, .07, .03, 5, 14, spoke=(.08, .05)), [(5, 2.58, .70)], 1.01)
    wheels(M, lambda q: (idler_or_sprocket(q, .285, .18, .06, .12, .03, 6, 12, tooth=12, tooth_out=.05, plate=True), holes(q, .20, .014, 8, .092)), [(6, -2.52, .62)], 1.01)
    cruiser_turret(M, .57, -.21, 'eight')
    M.place('exhaust', (-2.82, 1.0, 1.12), turn=math.pi); M.place('exhaust_2', (-2.82, -1.0, 1.12), turn=math.pi); M.place('hitch', (-2.75, 0, .7), turn=math.pi); M.place('smoke', (-1.2, 0, 1.55))


def make(kind='A9'):
    kind, _, rich = kind.partition('.'); kind = kind if kind in ('A10', 'A13') else 'A9'
    M = Model(kind + _ + rich, mats.common({'paint': paint({'A9': 61.0, 'A10': 67.0, 'A13': 73.0}[kind], mud_top=.7)}))
    a13(M) if kind == 'A13' else heavy_hull(M, kind)
    if rich: import stow; stow.more(M, kind)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 6.0)

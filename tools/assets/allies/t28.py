"""T-28 (model of 1934 and later) and T-35, tanks with several turrets. Run: tools/assets/blender tools/assets/allies/t28.py [T35]

T-28: length 7.40, width 2.90, height 2.80, clearance 0.56, track 0.39           onwar.com (T-28 Model 1934)
T-35: length 9.72, width 3.20, height 3.43, clearance 0.53, track 0.50           onwar.com (T-35 Model 1935)
T-28: places of everything measured on the four-view drawing by S. Zaloga shown there.
T-35: no drawing at hand; five turrets in their known order (main turret, 45 mm right in front and left behind, machine guns left in
front and right behind), en.wikipedia; its main and machine-gun turrets are those of the T-28. Places are ours, scaled by the measures: a guess of +-10 cm
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from soviet import *; import mats, sheet


def mg_turret(M, n, cx, cy, zb, arc, rz=0.0, r=.47, h=.48):
    """the small turret of T-28 and T-35: a drum with a flat front, a roof that slopes forward, one machine gun in a ball"""
    t = M.part(f'turret_{n}', (cx, cy, zb), 'hull', arc=list(arc))
    with t.at((cx, cy, 0)):
        pts = [(r * 1.02, .21), (r * .72, .36)] + [(r * math.cos(a), r * math.sin(a)) for a in (math.radians(q) for q in (78, 105, 135, 165))]
        with t.core(): t.loft([plan(pts, zb), [(x, y, z - max(0, x) * .16) for x, y, z in plan(pts, zb + h - .02)], [(x, y, z - max(0, x) * .16) for x, y, z in plan(pts, zb + h, .96)]], (False, True), True)
        with t.at((-.08, 0, zb + h)):
            o = rounded([(-.25, -.24), (.16, -.24), (.16, .24), (-.25, .24)], .08, 2); t.prism_flat(o, .02); t.hinge(.17, .12, .08, .013, 90); t.hinge(.17, -.12, .08, .013, 90); t.handle(-.12, 0, rz=90)
        for s in (1, -1):
            with t.frame((.02, s * r * .995, zb + h * .6), (1, 0, 0), (.0, s, 0)):
                t.box(-.06, .06, -.022, .022, 0, .02, False, .006)
                with t.of('dark'), t.drawn(): t.box(-.045, .045, -.006, .006, .02, .024)
        with t.frame((r * 1.02, 0, zb + h * .45), (0, 1, 0), (1, 0, 0)):
            t.disc(.13, .025, 10); t.dome(.085, .06, 8, 2, .02)
        with t.at((r * 1.10, 0, zb + h * .45)): mg(t, .40, .013, .022)
    M.place(f'muzzle_mg_{n + 1}', (cx + r + .48, cy, zb + h * .45), f'turret_{n}')


def main_turret(M, cx, zb, zr, rail=True):
    """the turret with the 76 mm KT-28; r 0.92, with the box behind it"""
    t, gz = cyl_turret(M, cx, 0, zb, zr, .915, 1.44, .50, zb + .07, open_='l', box=(.36, .60), rail=rail, rear_mg=True)
    with t.frame((cx + .70, -.60, zb + .27), (.60, .70, 0), (.72, -.62, 0)): t.disc(.20, .03, 14); t.dome(.13, .08, 10, 2, .03)       # machine gun beside the gun, on its own
    with t.at((cx + .78, -.67, zb + .29), rz=-20): mg(t, .34, .014, .024)
    tx, tz = cx + .70, zb + .36
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)):
        g.lathe([(.32, -.24), (.32, .24)], 8, 'y', a0=math.radians(45), a1=math.radians(135), caps=False)
        for y, f in ((-.24, 0), (.24, 1)): g.poly([(x, y, z) for x, z in circle(.32, 8, a0=math.radians(-45), a1=math.radians(45))], flip=bool(f))
        g.box(.26, .62, -.12, .12, -.20, -.04)
        for y in (-.30, .30): headlamp(g, .40, y, -.02, .13, (.26, y * .8, -.06))
    b = M.part('barrel', (tx, 0, tz), 'gun', recoil=.5)
    with b.at((tx, 0, tz)): barrel(b, [(.28, .115), (.72, .11), (.73, .072), (.98, .068)], .039, 10)
    M.place('muzzle', (tx + .98, 0, tz), 'gun'); M.place('muzzle_mg', (cx + 1.12, -.78, zb + .29), 'turret')
    return t


def hull28(M):
    m = M.part('hull'); w = .945
    tub = [(-3.30, .62), (2.95, .57), (3.36, .74), (3.40, 1.18), (2.62, 1.56), (-3.42, 1.50), (-3.46, 1.05)]
    with m.core(): m.shell(tub, w, {1: .10, 2: .10, 3: .11, 5: .11, 6: .11})
    # upper works: the driver's cab between the small turrets, the wide middle, the engine room
    with m.core():
        with m.of(rivet=.10): m.hexa([(2.64, -.30, 1.54), (2.64, .30, 1.54), (1.20, .30, 1.54), (1.20, -.30, 1.54)], [(2.56, -.29, 1.97), (2.56, .29, 1.97), (1.20, .29, 1.99), (1.20, -.29, 1.99)], False)
        mid = [(1.42, -.30), (1.42, .30), (1.18, 1.0), (.75, 1.0), (.75, 1.40), (-.36, 1.40), (-.36, 1.0), (-.361, 1.0), (-2.22, .945), (-2.22, -.945), (-.361, -1.0), (-.36, -1.0), (-.36, -1.40), (.75, -1.40), (.75, -1.0), (1.18, -1.0)]
        a = m.add([(x, y, 1.50) for x, y in mid]);
        b = m.add([(x, y, 2.02 if x > -.3605 else 1.90) for x, y in mid])
        for i in range(len(mid)):
            with m.of(rivet=.10): m.face([a[i], a[(i + 1) % len(mid)], b[(i + 1) % len(mid)], b[i]])
        m.poly([(x, y, 2.02) for x, y in mid[:7]] + [(x, y, 2.02) for x, y in mid[11:]]); m.quad((-2.22, -.945, 1.90), (-.36, -1.0, 1.90), (-.36, 1.0, 1.90), (-2.22, .945, 1.90)); m.quad((-.36, 1.0, 1.90), (-.36, -1.0, 1.90), (-.36, -1.0, 2.02), (-.36, 1.0, 2.02))
    m.mark('body')
    with m.frame((2.60, 0, 1.755), (0, 1, 0), (1, 0, .19)):            # driver's door
        m.panel(-.20, .20, -.17, .16, .03, .01); m.box(-.10, .10, .0, .05, .025, .045, False, .006)
        with m.of('dark'), m.drawn(): m.box(-.07, .07, .018, .034, .045, .049)
        m.hinge(-.21, -.1, .1, .015, 90); m.hinge(-.21, .1, .1, .015, 90)
    with m.frame((3.01, 0, 1.37), (0, 1, 0), (.38, 0, .78)):           # glacis: lamp covers, hatch
        m.panel(-.28, .28, -.20, .20, .015)
    for y in (.68, -.68):
        with m.at((3.05, y, 1.42)): m.lathe([(.13, -.05), (.14, .0), (.11, .07), (0, .10)], 10)
    for y in (.72, -.72):
        with m.frame((3.39, y, .93), (0, 0, -1), (1, 0, 0)): m.panel(-.09, .09, -.09, .09, .02); hook(m, 1.0)
    m.mark('front')
    # louvres over the radiators along the sides of the engine room, long boxes and gear on the shelves
    with m.both():
        with m.frame((-1.30, .975, 1.70), (1, 0, 0), (0, 1, 0)): m.box(-.90, .90, -.20, .20, 0, .05, False, .01); m.grille(-.87, .87, -.18, .18, 8, .05, .025, across=False)
        with m.frame((.20, 1.40, 1.76), (1, 0, 0), (0, 1, 0)):
            m.panel(-.52, .52, -.20, .20, .015); 
            for x in (-.35, 0, .35): m.hinge(x, .20, .08, .014)
    with m.at((0, 0, 1.90)):
        with m.core(2): m.box(-1.98, -.62, -.42, .42, -.002, .11, False, .02)
        for q in (1, -1): m.panel(-1.95, -.45, *sorted((q * .48, q * .90)), .02); m.handle(-1.2, q * .7)
        with m.at((-.98, 0, .11)): m.disc(.28, .03, 14); m.dome(.20, .04, 10, 2, .03)
    with m.at((-2.02, 0, 2.02)), m.of('rust'): m.lathe([(.09, -.78), (.14, -.74), (.14, .74), (.09, .78)], 10, 'y')
    for y in (.66, -.66): pipe(m, [(-2.02, y, 2.05), (-2.20, y, 2.10), (-2.42, y, 2.08)], .045, 6)
    # the fan housing over the stern
    with m.core(2): m.hexa([(-3.36, -.74, 1.48), (-2.32, -.74, 1.50), (-2.32, .74, 1.50), (-3.36, .74, 1.48)], [(-3.30, -.72, 1.74), (-2.50, -.72, 2.03), (-2.50, .72, 2.03), (-3.30, .72, 1.74)], False)
    with m.frame((-2.90, 0, 1.885), (-.80, 0, -.29), (-.29, 0, .80)):  # x to the rear
        m.box(-.42, .44, -.52, .52, 0, .03, False, .01)
        for y0, y1 in ((-.49, -.02), (.02, .49)): m.grille(-.38, .40, y0, y1, 12, .03, .02)
    m.mark('deck')
    guard = [(3.62, 1.26), (3.55, 1.42), (3.38, 1.49), (3.1, 1.50), (-3.25, 1.38), (-3.52, 1.28), (-3.68, 1.12)]
    with m.both(): fender(m, guard, .94, 1.42)
    with m.at((0, 1.21, 1.47), ry=1.1): m.shovel(1.95, .05, 1.0); m.crowbar(1.8, -.10, 1.4); box(m, -3.0, -2.45, -.16, .16, .16, 2)
    with m.at((0, -1.21, 1.47), ry=1.1):
        box(m, 1.45, 2.10, -.15, .15, .15, 2)
        for x in (-2.62, -3.0):                                        # spare road wheels
            with m.at((x, 0, 0)):
                with m.of('rubber'): m.lathe([(.165, 0), (.165, .09), (.12, .09)], 10, caps=False)
                m.disc(.12, .085, 8)
    with m.at((-1.35, 1.21, 1.43)): tarp(m, 0, 0, 1.3, .11)
    rope(m, [(2.4, -1.06, 1.52), (1.6, -1.10, 1.52), (.85, -1.32, 1.53)], .018); rope(m, [(2.4, 1.06, 1.52), (1.6, 1.10, 1.52), (.85, 1.32, 1.53)], .018)
    m.mark('shelves')
    with m.both():                                                     # the skirt over the bogies
        with m.core(2): m.prism([(-2.42, .36), (2.66, .36), (2.60, 1.10), (-2.34, 1.10)], 1.33, 1.375, (False, True))
        for z in (.58, .92): m.rivets((-2.3, 1.375, z), (2.55, 1.375, z), (0, 1, 0), .24, .06)
        for x in (1.6, .55, -.5, -1.5): m.rivets((x, 1.375, .38), (x, 1.375, 1.08), (0, 1, 0), .09, .04)
        for x in (2.20, .88, -.65): m.box(x - .20, x + .20, 1.37, 1.40, .88, 1.08)
        with m.at((-3.25, 0, .82)): m.cyl(.27, .94, 1.05, 10, 'y')
        with m.at((3.25, 0, .93)): m.cyl(.08, .94, 1.08, 7, 'y')
    m.mark('skirt')
    return m


def hull35(M):
    m = M.part('hull'); w = 1.05
    tub = [(-4.45, .62), (4.10, .56), (4.62, .84), (4.66, 1.24), (3.98, 1.62), (-4.50, 1.62), (-4.66, 1.20)]
    with m.core(): m.shell(tub, w, {1: .10, 2: .10, 3: .11, 5: .11, 6: .11})
    with m.core():
        with m.of(rivet=.10):
            m.hexa([(3.98, .02, 1.60), (3.98, .78, 1.60), (1.4, .78, 1.60), (1.4, .02, 1.60)], [(3.90, .04, 2.06), (3.90, .76, 2.06), (1.4, .76, 2.06), (1.4, .04, 2.06)], False)       # the driver sits left of the middle
            m.hexa([(3.4, -1.48, 1.60), (3.4, 1.48, 1.60), (-4.30, 1.48, 1.60), (-4.30, -1.48, 1.60)], [(3.38, -1.46, 1.84), (3.38, 1.46, 1.84), (-4.26, 1.46, 1.84), (-4.26, -1.46, 1.84)], False)
            q = [(1.55, -.45), (1.55, .45), (1.05, 1.02), (-.75, 1.02), (-1.25, .45), (-1.25, -.45), (-.75, -1.02), (1.05, -1.02)]        # the drum base of the great turret
            m.hexa([(x, y, 1.82) for x, y in q], [(x * .985, y * .97, 2.62) for x, y in q], False)
    m.mark('body')
    with m.frame((3.94, .40, 1.83), (0, 1, 0), (1, 0, .17)):
        m.panel(-.22, .22, -.17, .17, .03, .01); m.box(-.10, .10, .0, .05, .025, .045, False, .006)
        with m.of('dark'), m.drawn(): m.box(-.07, .07, .018, .034, .045, .049)
    for y in (.70, -.70):
        with m.frame((4.64, y, 1.0), (0, 0, -1), (1, 0, 0)): m.panel(-.09, .09, -.09, .09, .02); hook(m, 1.1)
        headlamp(m, 4.45, y, 1.62, .13, (4.32, y, 1.43))
    with m.frame((4.32, 0, 1.43), (0, 1, 0), (.38, 0, .68)): m.panel(-.45, .45, -.22, .22, .015)
    m.mark('front')
    with m.at((0, 0, 1.84)):                                           # engine deck between and behind the rear turrets
        with m.core(2): m.box(-3.05, -1.35, -.32, .32, 0, .16, False, .03)
        with m.at((-2.2, 0, .16)): m.disc(.24, .03, 12); m.dome(.16, .04, 10, 2, .03)
        with m.core(2): m.hexa([(-4.22, -.62, 0), (-3.18, -.62, 0), (-3.18, .62, 0), (-4.22, .62, 0)], [(-4.15, -.60, .10), (-3.25, -.60, .26), (-3.25, .60, .26), (-4.15, .60, .10)], False)
        with m.frame((-3.70, 0, .18), (-.90, 0, -.16), (-.16, 0, .90)): m.grille(-.40, .40, -.54, .54, 13, 0, .025)
    with m.at((-3.12, 0, 2.10)), m.of('rust'): m.lathe([(.09, -.72), (.14, -.68), (.14, .68), (.09, .72)], 10, 'y')
    with m.both():
        for x0, x1 in ((3.3, 2.2), (2.1, .9), (.8, -.5), (-.6, -1.9), (-2.0, -3.1), (-3.2, -4.2)):
            with m.frame(((x0 + x1) / 2, 1.475, 1.72), (1, 0, 0), (0, 1, 0)): m.panel(-(x0 - x1) / 2, (x0 - x1) / 2, -.09, .09, .015)
    with m.at((.6, 1.25, 1.845)): m.shovel(0, .0, 1.0); m.crowbar(-.4, .12, 1.4)
    with m.at((.4, -1.25, 1.845)): box(m, -.5, .3, -.14, .14, .16, 2); tarp(m, -1.05, 0, .9, .10)
    m.mark('deck')
    guard = [(4.86, 1.28), (4.78, 1.47), (4.58, 1.56), (4.3, 1.58), (-4.40, 1.58), (-4.68, 1.50), (-4.86, 1.30)]
    with m.both(): fender(m, guard, 1.03, 1.58, under=False)
    with m.both():
        with m.core(2): m.prism([(-3.95, .30), (3.55, .30), (4.05, .62), (4.05, 1.34), (-4.10, 1.34), (-4.10, .55)], 1.545, 1.59, (False, True))
        for i in range(6): x = 3.0 - 1.28 * i; m.rivets((x, 1.59, .33), (x, 1.59, 1.32), (0, 1, 0), .11, .05)
        m.rivets((-4.0, 1.59, 1.28), (4.0, 1.59, 1.28), (0, 1, 0), .16, .05); m.rivets((-3.9, 1.59, .36), (3.5, 1.59, .36), (0, 1, 0), .16, .05)
        with m.at((-4.35, 0, .84)): m.cyl(.28, 1.04, 1.12, 10, 'y')
        with m.at((4.32, 0, .90)): m.cyl(.09, 1.04, 1.16, 7, 'y')
    rope(m, [(4.2, 1.10, 1.60), (3.3, 1.55, 1.60), (1.5, 1.56, 1.61)], .02); rope(m, [(4.2, -1.10, 1.60), (3.3, -1.55, 1.60), (1.5, -1.56, 1.61)], .02)
    m.mark('skirt')


def small_gun_turret(M, n, cx, cy, zb, arc, back):
    """45 mm turret of the T-35: the drum of the BT without the box behind"""
    t = M.part(f'turret_{n}', (cx, cy, zb), 'hull', arc=list(arc)); r = .62; h = .58
    with t.at((cx, cy, 0)):
        with t.core(): t.lathe([(r, zb), (r, zb + h - .02), (r * .98, zb + h), (0, zb + h)], 18)
        with t.core(2), t.of(rivet=.09): t.box(r * .72, r * 1.07, -.38, .38, zb + .08, zb + h - .06)
        for s in (1, -1):
            with t.frame((0, s * r, zb + .33), (1, 0, 0), (0, s, 0)): t.box(-.07, .07, -.022, .022, 0, .022, False, .006)
        with t.at((-.14, 0, zb + h)):
            for s in (1, -1): t.prism_flat(rounded([(-.20, s * .19 - .17), (.24, s * .19 - .17), (.24, s * .19 + .17), (-.20, s * .19 + .17)], .06, 1), .02); t.handle(.1, s * .19, rz=90)
        with t.at((.34, .20, zb + h)): t.cyl(.05, 0, .10, 8)
        with t.at((.30, -.12, zb + h)): vent(t, .10, .05)
    gun45(M, cx + .40, cy, zb + .32, .30, f'turret_{n}', n=f'_{n}')


def make(kind='T28'):
    kind = 'T35' if kind == 'T35' else 'T28'
    M = Model(kind, mats.common({'paint': paint(mud_top=.9)}))
    small = lambda r: (lambda m: road_wheel(m, r, .22, .03, dish=.02, hub=.4, hub_out=.02, n=8))
    if kind == 'T28':
        hull28(M); W = [2.80 - .477 * i for i in range(12)]
        path = belt([(-3.25, .82, .38), (-2.58, 1.08, .14), (-.65, 1.13, .15), (.88, 1.16, .15), (2.20, 1.18, .15), (3.25, .93, .36)] + [(W[0], .21, .17), (W[-1], .21, .17)])
        tracks(M, path, 1.21, .39, .133, thick=.04)
        wheels(M, small(.165), [(i + 1, x, .21) for i, x in enumerate(W)], 1.19)
        wheels(M, lambda m: road_wheel(m, .145, .20, .03, dish=.02, hub=.4, hub_out=.02, n=8), [(13, 2.20, 1.17), (14, .88, 1.15), (15, -.65, 1.12), (16, -2.58, 1.07)], 1.23)
        wheels(M, lambda m: (idler_or_sprocket(m, .355, .26, .06, .10, .04, 8, 12, plate=True), holes(m, .20, .045, 8, .132)), [(17, 3.25, .93)], 1.21)
        wheels(M, lambda m: (idler_or_sprocket(m, .37, .26, .06, .22, .05, 6, 12, tooth=12, tooth_out=.045, plate=True), holes(m, .15, .015, 10, .185)), [(18, -3.25, .82)], 1.21)
        main_turret(M, .72, 2.06, 2.69)
        mg_turret(M, 2, 2.05, .68, 1.58, [-10, 155]); mg_turret(M, 3, 2.05, -.68, 1.58, [-155, 10])
        M.place('exhaust', (-2.42, .66, 2.08), turn=math.pi); M.place('exhaust_2', (-2.42, -.66, 2.08), turn=math.pi); M.place('hitch', (-3.5, 0, .9), turn=math.pi); M.place('smoke', (-2.0, 0, 2.1))
        M.most = {('turret_2', 1): 90, ('turret_3', 1): 90, ('turret_2', 2): 34, ('turret_3', 2): 34, ('turret_2', 3): 12, ('turret_3', 3): 12, ('hull', 3): 44, ('turret', 3): 22, ('turret', 1): 340, ('hull', 1): 640, ('hull', 2): 240}
    else:
        hull35(M); W = [3.55 - .95 * i for i in range(8)]
        path = belt([(-4.35, .84, .42), (-3.2, 1.33, .14), (3.2, 1.35, .14), (4.32, .90, .42)] + [(W[0], .33, .28), (W[-1] - .15, .33, .28)])
        tracks(M, path, 1.31, .50, .165, thick=.045)
        def plain(m):                                                 # hidden by the skirt but for their lowest part
            with m.of('rubber'): m.lathe([(.28, -.15), (.28, .15), (.23, .15)], 10, 'y', caps=False)
            m.lathe([(.23, .145), (0, .16)], 10, 'y', caps=False)
        wheels(M, plain, [(i + 1, x, .33) for i, x in enumerate(W)], 1.31)
        wheels(M, lambda m: idler_or_sprocket(m, .41, .30, .06, .10, .04, 6, 14, spoke=(.13, .10)), [(9, 4.32, .90)], 1.31)
        wheels(M, lambda m: idler_or_sprocket(m, .41, .30, .06, .22, .05, 6, 14, tooth=14, tooth_out=.045, plate=True), [(10, -4.35, .84)], 1.31)
        main_turret(M, .25, 2.66, 3.30)
        small_gun_turret(M, 2, 2.45, -.72, 1.86, [-150, 60], False); small_gun_turret(M, 3, -1.95, .72, 1.86, [30, 240], True)
        mg_turret(M, 4, 2.35, .88, 1.86, [-60, 150]); mg_turret(M, 5, -1.85, -.88, 1.86, [-240, -30])
        M.place('exhaust', (-3.4, .5, 2.2), turn=math.pi); M.place('hitch', (-4.7, 0, .9), turn=math.pi); M.place('smoke', (-3.2, 0, 2.3))
        M.most = {(f'turret_{n}', l): {1: 80, 2: 26, 3: 8}[l] for n in (2, 3, 4, 5) for l in (1, 2, 3)}; M.most.update({('hull', 3): 28, ('turret', 3): 18, ('turret', 1): 300, ('hull', 1): 640, ('hull', 2): 200, ('turret', 2): 110, **{(f'gun_{n}', 1): 40 for n in (2, 3)}, **{(f'barrel_{n}', 1): 24 for n in (2, 3)}})
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 7.4)

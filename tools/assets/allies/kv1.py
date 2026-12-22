"""KV-1, heavy tank, model of 1940 (F-32 gun, no added plates). Run: tools/assets/allies/run kv1

length 6.75-6.8, width 3.3, height 2.70-2.71, clearance 0.45, track 0.65 wide with 87-90 links     onwar.com (KV-1 1939 and 1940)
plates: glacis 25, driver's plate 60, turret front 70 and sides 75 degrees from the ground           the same
places of everything else: measured on the four-view plan by G. Bradford shown there (KV-1e, whose bolted plates are left out here),
compared with photographs of the KV-1 at Saumur (landmarkscout.com)
guessed: small fittings; the paint's tone
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; import mats, sheet
from t26 import GREEN

WHEELS = [2.33, 1.38, .49, -.40, -1.29, -2.09]


def hull(M):
    m = M.part('hull'); w = .985
    tub = [(-2.72, .47), (2.95, .50), (3.17, .52), (3.23, .92), (3.10, 1.07), (2.42, 1.48), (2.20, 1.78), (-2.72, 1.78), (-3.02, 1.70), (-3.20, 1.55), (-3.27, 1.36), (-3.14, 1.30), (-3.10, .85), (-2.95, .60)]
    with m.core(): m.prism(tub, -w, w)
    m.mark('body')
    n = V((.42, 0, .68)).normalized()                                # glacis; x up it
    with m.frame((2.42, 0, 1.48), (-.22, 0, .30), (.30, 0, .22)):     # driver's plate: x up it, y to the right of the tank
        L = .372
        with m.of(rivet=0): m.panel(-.01, L, -.90, -.35, .025) ; m.panel(-.01, L, -.17 - .06, .17 + .06, .02); m.panel(-.01, L, .27, .90, .025)
        m.hexa([(.02, -.19, .02), (.29, -.19, .02), (.29, .19, .02), (.02, .19, .02)], [(.06, -.14, .08), (.26, -.14, .08), (.26, .14, .08), (.06, .14, .08)], False)
        with m.of('dark'), m.drawn(): m.box(.10, .115, -.09, .09, .075, .086)
        with m.at((.15, -.53, .02)):
            m.lathe([(.20, 0), (.19, .03), (.15, .035)], 14, caps=False); m.dome(.15, .11, 12, 3, .03)
            with m.frame((0, 0, .12), (0, 1, 0), (-.59, 0, .80)): mg(m, .28, .016, .024)
        with m.at((.16, .46, 0)): pass
    headlamp(m, 2.55, -.46, 1.62, .10, (2.46, -.46, 1.50)); headlamp(m, 2.52, .82, 1.58, .055, (2.44, .82, 1.50))
    for y in (.55, -.55):
        with m.frame((3.21, y, .74), (0, 0, -1), (1, 0, 0)): m.lathe([(.16, -.002), (.12, .03)], 8, caps=False); hook(m, 1.2)
        with m.frame((-3.12, y * .95, 1.0), (0, 0, -1), (-1, 0, 0)): m.lathe([(.14, -.002), (.10, .03)], 8, caps=False); hook(m, 1.1)
    m.mark('front')
    with m.at((0, 0, 1.78)):                                          # the deck
        with m.at((1.75, .57, 0)): round_hatch(m, .27, .03, 14, 0)
        with m.at((1.72, .10, 0)): periscope(m, .12, .08)
        m.panel(-1.72, -.55, -.48, .48, .025)
        with m.at((-1.15, 0, .022)), m.core(2): m.dome(.36, .10, 14, 2)
        for s in (1, -1):
            a, b = sorted((s * .54, s * .84)); m.box(-1.66, -1.05, a, b, 0, .055, False, .01)
            with m.drawn(), m.of('dark'):
                for i in range(3): m.poly([(-1.64 + .195 * i, a + .03, .058), (-1.47 + .195 * i, a + .03, .058), (-1.47 + .195 * i, b - .03, .058), (-1.64 + .195 * i, b - .03, .058)])
            with m.at((-2.53, s * .45, 0)): m.disc(.28, .02, 14); m.handle(0, 0)
            with m.at((-1.86, s * .45, 0), rz=-14 * s), m.of('rust'):
                m.panel(-.09, .09, -.07, .07, .02); m.hexa([(-.13, -.045, 0), (.06, -.045, 0), (.06, .045, 0), (-.13, .045, 0)], [(-.20, -.05, .13), (.0, -.045, .10), (.0, .045, .10), (-.20, .05, .13)], False)
        for x in (-1.98, -2.92): m.rivets((x, -.93, 0), (x, .93, 0), (0, 0, 1), .13, .05)
        for y in (.90, -.90): m.rivets((-1.98, y, 0), (-2.92, y, 0), (0, 0, 1), .13, .05)
    m.mark('deck')
    with m.both(): fender(m, [(3.28, 1.37), (3.18, 1.46), (3.02, 1.52), (2.7, 1.54), (-2.85, 1.55), (-3.08, 1.50), (-3.26, 1.38)], .98, 1.65, under=False)
    for s in (1, -1):
        for x in (3.05, 2.0, .92, -.22, -1.48, -2.80):                 # brackets under the mudguards' upper side
            a, b = .985 * s, 1.62 * s
            for d in (.018, -.018):
                p = [(x + d, a, 1.55), (x + d, b, 1.55), (x + d, b, 1.57), (x + d, a, 1.75)]; m.poly(p, flip=(d > 0) == (s < 0))
            q = [(x + .018, a, 1.75), (x + .018, b, 1.57), (x - .018, b, 1.57), (x - .018, a, 1.75)]; m.poly(q, flip=s < 0)
    # boxes on the mudguards: two on the left, one on the right behind, tracks before it
    def bin_(x0, x1, s):
        a, b = sorted((s * .99, s * 1.63)); za, zb_ = (1.755, 1.68) if s > 0 else (1.68, 1.755)      # high at the hull, lower outside
        with m.core(2): m.hexa([(x0, a, 1.555), (x1, a, 1.555), (x1, b, 1.555), (x0, b, 1.555)], [(x0, a, za), (x1, a, za), (x1, b, zb_), (x0, b, zb_)], False)
        for x in (x0 + .25, x1 - .25): m.box(x - .05, x + .05, *sorted((s * 1.628, s * 1.645)), 1.60, 1.66)
    bin_(-1.45, -.26, 1); bin_(-2.76, -1.52, 1); bin_(-2.76, -1.52, -1)
    with m.of('track'):
        for i in range(5):
            with m.at((-.42 - .185 * i, -1.32, 1.555)): m.box(-.08, .08, -.31, .31, 0, .05, False, .01)
    m.cable([(3.15, .98, 1.2), (2.7, 1.02, 1.56), (1.0, 1.05, 1.57), (-.1, 1.06, 1.57)], .02); m.cable([(3.15, -.98, 1.2), (2.7, -1.02, 1.56), (1.0, -1.05, 1.57), (-.1, -1.06, 1.57)], .02)
    m.mark('fenders')
    with m.both():                                                    # axles and swing arms
        with m.at((2.95, 0, .91)): m.cyl(.09, .95, 1.10, 8, 'y')
        with m.at((-2.97, 0, .88)): m.cyl(.24, .95, 1.12, 8, 'y')
        for x in (1.73, -.13, -1.90):
            with m.at((x, 0, 1.07)): m.cyl(.05, .95, 1.2, 6, 'y')
        for x in WHEELS:
            with m.at((x - .42, 0, .64)): m.lathe([(.15, .97), (.12, 1.09), (0, 1.09)], 7, 'y', caps=False)
            m.prism([(x - .48, .60), (x - .02, .32), (x + .05, .42), (x - .36, .74)], 1.0, 1.09, (False, True))
            m.quad((x + .10, 1.07, .72), (x - .10, 1.07, .72), (x - .08, .986, .88), (x + .08, .986, .88))
    m.mark('gear')


def turret(M):
    cx, zb = .20, 1.80
    t = M.part('turret', (cx, 0, zb), 'hull')
    R = lambda p: [(x, y, z) for x, y, z in p] + [(x, -y, z) for x, y, z in p[::-1]]
    low = R([(1.42, .86, 1.82), (.44, 1.0, 1.82), (.30, .985, 1.82)]); cut = R([(1.367, .815, 2.03), (.44, .955, 2.03), (.30, .945, 2.03)])
    mid = R([(1.367, .815, 2.03), (.44, .955, 2.03), (-1.06, .86, 2.03)]); top = R([(1.20, .66, 2.70), (.44, .80, 2.70), (-.89, .705, 2.70)])
    with t.core():
        def ring(a, b, caps=(False, False)):
            i, j = t.add(a), t.add(b)
            for k in range(6): t.face([i[k], i[(k + 1) % 6], j[(k + 1) % 6], j[k]])
            if caps[0]: t.face(i[::-1])
            if caps[1]: t.face(j)
        ring(mid, top, (True, True))
    with t.core(2): ring(low, cut, (True, False))
    with t.at((cx, 0, 0)): t.lathe([(.76, 1.77), (.76, 2.04)], 20, caps=False)
    with t.at((1.24, 0, 2.255)):                                      # fixed cheeks of the shield
        with t.core(2): t.lathe([(0, -.565), (.25, -.56), (.34, -.53), (.40, -.46), (.42, -.36), (.42, .36), (.40, .46), (.34, .53), (.25, .56), (0, .565)], 12, 'y', a0=math.radians(-30), a1=math.radians(170))
    for s in (1, -1):
        nr = (.02, s * .67, .155)
        with t.frame((.46, s * .845, 2.44), (1, 0, 0), nr):
            t.box(-.07, .07, -.025, .025, 0, .03, False, .008)
            with t.of('dark'), t.drawn(): t.box(-.05, .05, -.008, .008, .03, .034)
        with t.frame((.46, s * .885, 2.24), (1, 0, 0), nr): t.disc(.05, .035, 8)
    with t.at((0, 0, 2.70)):                                          # roof
        with t.at((-.20, 0, 0)): opening(t, circle(.28, 14)); lid(t, circle(.31, 16), -.32, -100, .03, more=lambda h: h.handle(.18, 0, rz=90)); t.hinge(-.33, 0, .16, .018, 90)
        with t.at((.88, 0, 0)): vent(t, .16, .05)
        for s in (1, -1):
            with t.at((.84, s * .41, 0)): t.lathe([(.11, 0), (.09, .13), (0, .20)], 8)
            with t.at((.26, s * .55, 0), rz=90 * s + 8 * s): periscope(t, .11, .10)
            with t.at((-.70, s * .18, 0), rz=180 - 6 * s): periscope(t, .11, .09)
            with t.at((.55, s * .72, 0), rz=8 * s): eye(t, .04)
            with t.at((-.70, s * .60, 0)): eye(t, .04)
    with t.frame((-.975, 0, 2.38), (0, -1, 0), (-.67, 0, .17)): ball(t, .10, .18, .025, .30)
    tx, tz = 1.24, 2.30
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)):
        with g.at((0, 0, -.045)), g.of(rivet=.0):                       # the moving part of the shield
            g.lathe([(.435, -.29), (.435, .29)], 12, 'y', a0=math.radians(5), a1=math.radians(170), caps=False)
            for y, f in ((-.29, 0), (.29, 1)): g.poly([(x, y, z) for x, z in circle(.435, 12, a0=math.radians(-80), a1=math.radians(85))], flip=bool(f))
        r = []
        for x, q in ((.30, [(-.19, -.26), (.19, -.26), (.20, -.08), (.12, .24), (-.12, .24), (-.20, -.08)]), (.66, [(-.16, -.27), (.16, -.27), (.17, -.10), (.09, .18), (-.09, .18), (-.17, -.10)]), (.72, [(-.13, -.24), (.13, -.24), (.14, -.10), (.075, .12), (-.075, .12), (-.14, -.10)])):
            r.append(g.add([(x, y, z) for y, z in q]))
        for a, b in zip(r, r[1:]):
            for i in range(6): j = (i + 1) % 6; g.face([a[i], a[j], b[j], b[i]])
        g.face(r[-1])
        with g.at((.36, -.20, .10)): mg(g, .16, .016)
        with g.of('dark'), g.drawn(), g.frame((.42, .19, .10), (0, 1, 0), (1, 0, .3)): g.poly([(x, y, .01) for x, y in circle(.045, 8)])
    b = M.part('barrel', (tx, 0, tz), 'gun', recoil=.35)
    with b.at((tx, 0, tz + .05)): barrel(b, [(.60, .072), (1.0, .066), (1.70, .056), (1.705, .062), (1.80, .062)], .038)
    M.place('muzzle', (tx + 1.8, 0, tz + .05), 'gun'); M.place('muzzle_mg', (tx + .5, -.2, tz + .1), 'gun'); M.place('muzzle_mg_2', (-1.35, 0, 2.38), 'turret', math.pi)
    M.place('hatch_commander', (-.2, 0, 2.71), 'turret')


def make():
    M = Model('KV1', mats.common({'paint': mats.field(GREEN, wear=.45, mud_top=1.1, seed=17.0)}))
    hull(M)
    path = belt([(-2.97, .88, .40), (-1.90, 1.07, .215), (-.13, 1.07, .215), (1.73, 1.07, .215), (2.95, .91, .37)] + [(x, .36, .30) for x in WHEELS], sag=.012)
    tracks(M, path, 1.36, .67, .165, thick=.055, horn=.10)
    def road(m): road_wheel(m, .30, .56, .035, dish=.05, hub=.36, hub_out=.0, n=11, double=.22, tyre_mat='steel', holes=0); holes(m, .215, .024, 12, .245); holes(m, .16, .02, 6, .245)
    wheels(M, road, [(i + 1, x, .36) for i, x in enumerate(WHEELS)], 1.36)
    wheels(M, lambda m: road_wheel(m, .21, .30, .045, dish=.03, hub=.42, hub_out=.02, n=10), [(i + 7, x, 1.07) for i, x in enumerate((1.73, -.13, -1.90))], 1.36)
    wheels(M, lambda m: idler_or_sprocket(m, .365, .40, .055, .13, .02, 8, 10, spoke=(.12, .08)), [(10, 2.95, .91)], 1.36)
    wheels(M, lambda m: idler_or_sprocket(m, .39, .40, .06, .26, .05, 6, 12, tooth=12, tooth_out=.06, plate=True), [(11, -2.97, .88)], 1.36)
    turret(M)
    for s, n in ((1, 'exhaust'), (-1, 'exhaust_2')): M.place(n, (-2.05, .45 * s, 1.92), turn=math.pi)
    M.place('hitch', (-3.2, 0, .9), turn=math.pi); M.place('smoke', (-1.2, 0, 1.9)); M.place('muzzle_hull', (2.7, .53, 1.62)); import stow; stow.more(M, 'KV1')
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 6.8)

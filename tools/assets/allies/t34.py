"""T-34, model of 1940 with the L-11 gun. Run: tools/assets/allies/run t34

length 5.92, width 3.00, height 2.41, track 0.55, clearance 0.40, 74 links   onwar.com (T-34-76 Model 1940)
plates: glacis 30, hull sides 50, rear 48, turret 60 degrees from the ground     the same
places of wheels, hatches, deck: measured on the four-view plan by G. Bradford shown there, compared with photographs of the
tank at Saumur (landmarkscout.com, a later one)
guessed: heights of small fittings; the paint's tone
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; import mats, sheet
from t26 import GREEN

WHEELS = [1.77, .88, -.12, -.99, -1.86]


def hull(M):
    m = M.part('hull'); w = .90
    # the tub between the tracks
    tub = [(-2.30, .42), (2.30, .42), (2.74, .72), (2.74, .84), (2.20, 1.08), (-2.72, 1.08), (-2.88, .94)]
    with m.core():
        m.shell(tub, w, skip=(3, 4, 5))
    # sloping upper works: glacis, sides, rear, roof
    zf, zt = 1.08, 1.55; yb, yt = 1.30, .885
    F0, F1, R1, R0 = 2.22, 1.40, -2.08, -2.72
    with m.core():
        m.quad((2.74, -w, .84), (2.74, w, .84), (F0, w, zf), (F0, -w, zf))
        m.quad((F0, -yb, zf), (F0, yb, zf), (F1, yt, zt), (F1, -yt, zt))
        with m.of(rivet=.17): m.quad((R0, yb, zf), (R0, -yb, zf), (R1, -yt, zt), (R1, yt, zt))
        with m.of(rivet=.18): m.quad((-2.88, w, .94), (-2.88, -w, .94), (R0, -w, zf), (R0, w, zf))
        with m.both(): m.quad((R0, yb, zf), (R1, yt, zt), (F1, yt, zt), (F0, yb, zf))
        m.quad((-.1, -yt, zt), (F1, -yt, zt), (F1, yt, zt), (-.1, yt, zt))
        # raised engine cover
        a, b = .66, .885; zc = 1.665
        m.hexa([(-2.08, -b, zt), (-.12, -b, zt), (-.12, b, zt), (-2.08, b, zt)], [(-1.88, -a, zc), (-.26, -a, zc), (-.26, a, zc), (-1.88, a, zc)], False)
    m.mark('body')
    with m.at((0, 0, 1.665)):                                        # engine deck
        with m.core(1): m.box(-1.36, -.60, -.26, .26, -.002, .035, False, .02)
        m.hinge(-1.30, .17); m.hinge(-1.30, -.17)
        for s in (1, -1): m.grille(-1.40, -.62, *sorted((s * .30, s * .44)), 3, 0, .014, across=False)
        m.box(-1.95, -1.50, -.68, .68, -.04, .03, False, .02)
        with m.drawn(), m.of('dark'):
            for i in range(5): y = -.54 + .27 * i; m.poly([(-1.90, y - .11, .034), (-1.55, y - .11, .034), (-1.55, y + .11, .034), (-1.90, y + .11, .034)])
    with m.both():                                                  # louvres over the radiators, along the edge of the deck
        with m.frame((-.80, .765, 1.61), (1, 0, 0), (0, .115, .195)): m.box(-.60, .58, -.09, .10, 0, .03, False, .01); m.grille(-.57, .55, -.075, .085, 12, .03, .012)
    m.mark('deck')
    n = (.47, 0, .82)                                               # on the glacis: x up the plate, y to the right of the tank
    with m.frame((F0, 0, zf), (-.82, 0, .47), n):
        with m.at((.50, -.25, 0)):                                  # driver's hatch
            m.panel(-.36, .36, -.33, .33, .015); m.box(-.26, .30, -.25, .25, .01, .05, False, .02)
            m.hexa([(.05, -.17, .05), (.30, -.13, .05), (.30, .13, .05), (.05, .17, .05)], [(.12, -.12, .13), (.28, -.10, .13), (.28, .10, .13), (.12, .12, .13)], False)
            with m.of('dark'), m.drawn(): m.box(.10, .115, -.09, .09, .09, .125)
            m.hinge(.34, -.2, .14, .02, 90); m.hinge(.34, .2, .14, .02, 90)
        with m.at((.36, .48, 0)):                                   # hull machine gun
            m.lathe([(.19, -.002), (.18, .05), (.13, .10), (0, .13)], 14)
            with m.at((-.02, 0, .10), ry=0):
                with m.frame((0, 0, 0), (0, 1, 0), (-.82, 0, .57)): mg(m, .30, .016, .024)
        for y in (.48, -.48): 
            with m.at((-.42, y, 0)): hook(m, 1.1)
        m.rivets((-.52, -.85, 0), (-.52, .85, 0), (0, 0, 1), .19, .05)
    for y in (.78, -.78): headlamp(m, 2.18, y, 1.28, .105, (2.10, y, 1.12))
    m.mark('front')
    with m.both(): fender(m, [(2.97, .82), (2.93, .93), (2.80, 1.03), (2.60, 1.075), (2.2, 1.09), (-2.72, 1.09), (-2.96, .98)], .88, 1.49)
    m.mark('fenders')
    with m.frame((R0, 0, zf), (.64, 0, .47), (-.47, 0, .64)):        # on the rear plate: x up it, y to the left... to the right seen from behind
        m.panel(.20, .62, -.31, .31, .02)
        for y in (.48, -.48):
            with m.at((.32, y, 0)):
                m.lathe([(.16, -.002), (.15, .02)], 12); m.hexa([(-.16, -.10, 0), (.12, -.09, 0), (.12, .09, 0), (-.16, .10, 0)], [(-.15, -.07, .13), (.02, -.05, .09), (.02, .05, .09), (-.15, .07, .13)], False)
            with m.of('rust'): m.tube([(-.30 + .2, y, .05), (-.34 + .2, y, .06), (-.42 + .2, y, .055)], .04, 7)
        for y in (.17, -.17): m.bolt(.25, y, .03, .03)
    for y in (.72, -.72):
        with m.frame((-2.80, y, 1.02), (-.6, 0, -.8), (-.75, 0, .6)): hook(m)
        with m.at((-2.62, 0, .63)): m.cyl(.27, *sorted((y * .87, y * 1.24)), 12, 'y', .03)      # final drives
    with m.both():
        with m.at((2.55, 0, .69)): m.cyl(.06, .8, 1.0, 6, 'y')
        for x in WHEELS: m.prism([(x - .02, .50), (x + .06, .40), (x + .42, .48), (x + .40, .60)], .88, .97, (False, True))
    m.mark('rear')
    with m.both():                                                  # long boxes on the sloping sides, tracks and tools
        nrm = (0, .47, .415)
        with m.frame((0, 1.10, 1.307), (1, 0, 0), nrm):
            box(m, -1.10, .04, -.105, .105, .14, 2); box(m, .07, 1.24, -.105, .105, .14, 2)
            for x in (-1.90, -1.62, -1.35): m.handle(x, -.02, .10, .05, r=.009)
    with m.at((-2.45, -1.36, 1.09)): box(m, -.26, .26, -.10, .10, .16, 2)
    with m.at((0, 1.40, 1.092)): m.crowbar(-.3, 0, 1.4)
    with m.at((-1.2, -1.40, 1.092)): m.shovel(.2, 0, 1.0)
    with m.of('track'):
        for x in (-2.20, -2.38): 
            with m.at((x, 1.36, 1.09)): m.box(-.08, .08, -.11, .11, 0, .05, False)
    m.cable([(2.3, .97, 1.11), (1.2, 1.33, 1.12), (-1.0, 1.34, 1.12), (-2.3, 1.2, 1.11)], .016)
    m.mark('stowage')
    return m


def turret(M):
    cx, zb = .42, 1.60
    t = M.part('turret', (cx, 0, zb), 'hull')
    lo = [(1.00, .42), (1.00, .62), (.80, .71), (.48, .82), (.13, .865), (-.10, .83), (-.45, .69), (-.84, .55), (-1.01, .42), (-1.06, .22)]
    up = [(.72, .40), (.66, .455), (.48, .49), (.28, .525), (.08, .535), (-.15, .50), (-.45, .455), (-.72, .40), (-.83, .34), (-.875, .20)]
    with t.at((cx, 0, zb)):
        with t.core(): t.loft([plan(between(lo, up, .0), .07, .985), plan(lo, .10), plan(between(lo, up, .93), .545), plan(up, .575, .985)], (True, True))
        t.lathe([(.80, -.05), (.80, .09)], 22, caps=False)
        # the cast front between the cheeks
        with t.at((.74, 0, .24)), t.core(2): t.lathe([(0, -.47), (.18, -.46), (.24, -.40), (.265, -.25), (.265, .25), (.24, .40), (.18, .46), (0, .47)], 12, 'y', a0=math.radians(-25), a1=math.radians(200))
        with t.frame((-1.055, 0, .10), (0, -1, 0), (-.47, 0, .19)): 
            with t.of(rivet=.16): t.panel(-.21, .21, .04, .46, .02)
        for s in (1, -1):                                           # sight housings and ports on the sides
            n = (0, s * .47, .31)
            with t.frame((.10, .72 * s, .33), (1, 0, 0), n):
                t.hexa([(-.14, -.13, 0), (.14, -.13, 0), (.14, .13, 0), (-.14, .13, 0)], [(-.10, -.10, .06), (.10, -.10, .06), (.10, .10, .09), (-.10, .10, .09)] if s > 0 else [(-.10, -.10, .09), (.10, -.10, .09), (.10, .10, .06), (-.10, .10, .06)], False)
                with t.of('dark'), t.drawn(): t.box(-.07, .07, -.01, .025, .07, .088)
            with t.frame((.10, .80 * s, .20), (1, 0, 0), n): t.disc(.035, .03, 8)
        with t.at((0, 0, .575)):                                    # roof: one great hatch, sights, ventilator
            o = [(-.60, -.33), (.02, -.48), (.24, -.45), (.24, .45), (.02, .48), (-.60, .33)]; opening(t, [(x * .92 - .015, y * .90) for x, y in o])
            for y in (.34, -.34): t.hinge(.26, y, .14, .02, 90)
            def fittings(h):
                h.handle(-.45, .0, .14, rz=90)
                with h.at((-.14, .19, 0)): h.disc(.18, .025, 14); h.cyl(.09, .02, .125, 8)
                with h.at((.02, -.33, 0)): h.disc(.075, .03, 10)
            lid(t, o, .25, 100, .035, more=fittings)
            with t.at((.47, .33, -.01)): t.cyl(.075, 0, .10, 10); t.lathe([(.055, .10), (.045, .22), (.03, .235)], 8)
            with t.at((.47, -.05, -.01)): vent(t, .11, .05)
            for x, y in ((-.78, 0), (.66, .22), (.66, -.22)):
                with t.at((x, y, -.02), rz=90 if x < 0 else 0): eye(t, .032)
    tx, tz = cx + .80, 1.80
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)):                                         # the shield and the L-11's recoil cylinder in its casing
        g.lathe([(.29, -.31), (.29, .22)], 8, 'y', a0=math.radians(35), a1=math.radians(135), caps=False)
        for y, f in ((-.31, 0), (.22, 1)): g.poly([(x, y, z) for x, z in circle(.29, 8, a0=math.radians(-45), a1=math.radians(55))], flip=bool(f))
        back, front = [(-.17, -.13), (.17, -.13), (.18, .10), (.11, .25), (-.11, .25), (-.18, .10)], [(-.12, -.10), (.12, -.10), (.13, .04), (.08, .12), (-.08, .12), (-.13, .04)]
        with g.core(1):
            A, B, C = [[(x, y, z) for y, z in q] for x, q in ((.20, back), (.40, back), (.56, front))]
            r = [g.add(q) for q in (A, B, C)]
            for a, b in zip(r, r[1:]):
                for i in range(6): j = (i + 1) % 6; g.face([a[i], a[j], b[j], b[i]])
            g.face(r[-1])
        with g.at((.27, -.25, .12)): mg(g, .14, .016)
    b = M.part('barrel', (tx, 0, tz), 'gun', recoil=.32)
    with b.at((tx, 0, tz)): barrel(b, [(.50, .062), (.95, .056), (1.52, .052), (1.525, .058), (1.58, .058)], .038)
    M.place('muzzle', (tx + 1.58, 0, tz), 'gun'); M.place('muzzle_mg', (tx + .4, -.25, tz + .12), 'gun'); M.place('hatch_commander', (cx - .18, .20, zb + .58), 'turret')


def make(kind='T34'):
    kind, _, rich = kind.partition('.'); M = Model(kind + _ + rich, mats.common({'paint': mats.field(GREEN, wear=.45, mud_top=.95, seed=11.0)}))
    hull(M)
    path = belt([(-2.62, .63, .30), (2.55, .69, .26)] + [(x, .465, .415) for x in WHEELS], sag=0)
    # the upper run lies on the wheels
    path = belt([(-2.62, .63, .30), (-1.86, .465, .43), (-.99, .465, .425), (-.12, .465, .425), (.88, .465, .43), (2.55, .69, .26)] + [(x, .465, .415) for x in WHEELS])
    tracks(M, path, 1.21, .55, .172, thick=.05, horn=.10)
    wheels(M, lambda m: road_wheel(m, .415, .40, .07, dish=.05, hub=.34, hub_out=-.0, n=16, double=.07, holes=8), [(i + 1, x, .465) for i, x in enumerate(WHEELS)], 1.21)
    wheels(M, lambda m: idler_or_sprocket(m, .26, .30, .05, .09, .02, 5, 14, plate=True), [(6, 2.55, .69)], 1.21)
    wheels(M, lambda m: (idler_or_sprocket(m, .30, .34, .04, .11, .02, 6, 14, plate=True), [holes(m, .20, .055, 6, .162)]), [(7, -2.62, .63)], 1.21)
    turret(M)
    M.place('exhaust', (-2.85, .48, 1.15), turn=math.pi); M.place('exhaust_2', (-2.85, -.48, 1.15), turn=math.pi); M.place('hitch', (-2.9, 0, .8), turn=math.pi)
    M.place('smoke', (-1.2, 0, 1.7)); M.place('muzzle_hull', (2.35, -.48, 1.33))
    M.most = {('hull', 1): 850}
    if rich: import stow; stow.more(M, kind)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 5.95, )

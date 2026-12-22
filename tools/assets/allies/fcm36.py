"""FCM 36, infantry tank of welded plates. Run: tools/assets/blender tools/assets/allies/fcm36.py

length 4.46, width 2.14, height 2.20-2.28                             en.wikipedia (FCM 36)
places of everything: measured on the four-view drawing by G. Bradford shown at onwar.com; colours after the tank at Saumur
(landmarkscout.com): green, brown and pale blue-green with ochre
guessed: small fittings, stowage
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from french import *; import mats, sheet

WHEELS = [1.18, .77, .43, .04, -.31, -.72, -1.05, -1.46]


def hull(M):
    m = M.part('hull'); w = .60
    low = [(-1.95, .42), (1.80, .40), (2.0, .62), (2.0, .90), (1.32, 1.17), (1.20, 1.52), (-1.05, 1.52), (-1.80, 1.24), (-2.21, 1.06), (-2.12, .78)]
    with m.core(): m.shell(low, w, {}, skip=(3,))
    with m.core(): m.quad((2.0, -w, .90), (2.0, w, .90), (1.32, w, 1.17), (1.32, -w, 1.17))
    def O(pts):                                                        # these plates all look away from the middle of the track
        n = (V(pts[1]) - V(pts[0])).cross(V(pts[2]) - V(pts[0])); c = sum((V(p) for p in pts), V()) / len(pts); m.poly(pts, flip=n.dot(c - V((c.x * .93, .72, .80))) < 0)
    def Q(*p): O(p)
    with m.both(), m.core():
        # the wide sloping sides that hang over the tracks: roof edge, widest line at z .98, then in again
        O([(1.20, .38, 1.52), (.86, .60, 1.52), (.86, .93, 1.18), (1.32, .62, 1.17)])
        O([(.86, .60, 1.52), (-1.05, .60, 1.52), (-1.52, .88, 1.30), (-1.52, 1.07, .98), (1.32, 1.07, .98), (.86, .93, 1.18)])
        O([(-1.05, .60, 1.52), (-1.80, .60, 1.24), (-2.21, 1.0, 1.06), (-1.52, .88, 1.30)]) ; O([(-1.52, .88, 1.30), (-2.21, 1.0, 1.06), (-2.18, 1.03, .92), (-1.52, 1.07, .98)])
        O([(-1.80, .60, 1.24), (-2.21, .60, 1.06), (-2.21, 1.0, 1.06)])
        O([(1.32, .62, 1.17), (.86, .93, 1.18), (1.32, 1.07, .98), (2.0, 1.0, .98), (2.05, .96, 1.07), (2.05, .60, 1.09)])
        Q((2.05, .60, 1.09), (2.05, .96, 1.07), (2.0, 1.0, .98), (2.02, .60, .94)); Q((2.0, 1.0, .98), (1.32, 1.07, .98), (1.32, .97, .89), (2.0, .92, .94))
        # upper strip, openings, lower armour in two bends
        Q((1.32, .97, .73), (1.32, 1.07, .98), (-1.52, 1.07, .98), (-1.52, .97, .73)); Q((1.32, 1.07, .42), (1.32, .97, .73), (-1.52, .97, .73), (-1.52, 1.07, .42)); Q((1.05, .97, .27), (1.32, 1.07, .42), (-1.52, 1.07, .42), (-1.30, .97, .27))
        O([(1.32, 1.07, .42), (1.62, .80, .62), (1.32, .97, .89)]); O([(1.05, .97, .27), (1.62, .70, .42), (1.62, .80, .62), (1.32, 1.07, .42)]); O([(-1.52, 1.07, .42), (-1.52, .97, .73), (-1.52, .66, .73), (-1.68, .66, .44)]); O([(-1.52, 1.07, .42), (-1.68, .66, .44), (-1.30, .97, .27)])
    m.mark('body')
    with m.both():
        nr = (0, .56, .49)                                             # on the slope: frame x forward, y down it
        with m.frame((-.48, .835, 1.25), (1, 0, 0), nr):
            m.box(-.48, .48, -.20, .20, -.01, .035, False, .015); m.grille(-.44, .44, -.17, .17, 8, .035, .02, across=False)
            for x in (-.34, .34): m.box(x - .05, x + .05, .19, .25, -.01, .03, False)
        with m.frame((.76, .84, 1.25), (1, 0, 0), nr): m.box(-.07, .07, -.07, .07, 0, .04, False, .03)
        with m.frame((-1.42, .84, 1.25), (1, 0, 0), nr): m.box(-.07, .07, -.07, .07, 0, .04, False, .03)
        with m.frame((0, 1.02, .855), (1, 0, 0), (0, 1, -.40)), m.of('dark'), m.drawn():
            for x in (.91, .41, -.09, -.59, -1.10): m.box(x - .20, x + .20, -.055, .07, .002, .012)
        for x in (.94, .20, -.54, -1.29): m.rivets((x, 1.02, .57), (x, 1.045, .50), (0, .95, .3), .06, .05)
        with m.frame((1.16, .53, 1.37), (.42, -.38, 0), (.36, .44, .30)): m.box(-.10, .10, -.025, .025, 0, .02, False, .008)
    with m.frame((1.26, 0, 1.345), (0, 1, 0), (.35, 0, .12)):            # driver's flap; y runs up
        m.panel(-.28, .28, -.15, .16, .03, .01); m.box(-.17, .17, -.14, .11, .028, .09, False, .04)
        with m.of('dark'), m.drawn(): m.box(-.10, .10, -.02, .0, .09, .094)
        for x in (-.21, .21): m.hinge(x, .17, .12, .022)
    with m.frame((1.66, 0, 1.035), (-.68, 0, .27), (.27, 0, .68)): m.panel(-.19, .20, -.30, .31, .02); m.hinge(-.1, .33, .1, .018); m.hinge(.12, .33, .1, .018); m.hinge(-.1, -.32, .1, .018); m.hinge(.12, -.32, .1, .018)
    headlamp(m, 1.84, .48, 1.13, .065, (1.80, .48, 1.0))
    with m.at((1.25, .33, 1.38), ry=65): m.lathe([(.03, -.2), (.045, -.15), (.045, .16), (0, .2)], 7, 'x')
    for y in (.37, -.37):
        for d in (.045, -.045): m.prism([(1.98, .63), (2.07, .65), (2.07, .74), (1.98, .76)], y + d - .02, y + d + .02)
        with m.at((-2.12, y, .62)): m.box(-.06, .04, -.07, .07, -.06, .06)
    m.mark('front')
    with m.frame((-1.40, 0, 1.392), (-.75, 0, -.28), (-.28, 0, .75)):    # louvres over the engine; x to the rear
        m.box(-.30, .34, -.50, .50, -.01, .03, False, .012)
        for y0, y1 in ((-.47, -.17), (-.15, .15), (.17, .47)): m.grille(-.27, .31, y0, y1, 11, .03, .02)
    with m.frame((-2.0, 0, 1.15), (-.41, 0, -.18), (-.18, 0, .41)):
        for y in (.30, -.30): m.panel(-.13, .14, y - .23, y + .23, .015); m.handle(0, y); m.hinge(-.05, y * 1.85, .1, .015)
    with m.at((-.64, 0, 1.52)): m.panel(-.38, .30, -.33, .33, .012); m.handle(0, .2)
    for s in (1, -1):                                                    # exhausts over the shoulders
        with m.of('rust'): m.tube([(-1.0, s * .30, 1.58), (-1.0, s * .50, 1.60), (-1.12, s * .58, 1.60), (-1.25, s * .62, 1.55)], .05, 7)
        with m.of('rust'), m.core(2): m.tube([(-1.25, s * .63, 1.55), (-1.75, s * .80, 1.37)], .095, 9)
        pipe(m, [(-1.75, s * .80, 1.37), (-1.98, s * .84, 1.26), (-2.10, s * .70, 1.18), (-2.24, s * .64, 1.13)], .035, 6)
    m.tube([(-.10, .62, 1.52), (-.30, .52, 1.66), (-.42, .25, 1.78), (-.42, -.25, 1.78), (-.30, -.52, 1.66), (-.10, -.62, 1.52)], .015, 4)      # rail for the turret's door
    with m.frame((.10, 1.0, 1.06), (1, 0, 0), (0, .56, .49)): m.shovel(.45, -.05, .9)
    with m.frame((.10, -1.0, 1.06), (-1, 0, 0), (0, -.56, .49)): m.crowbar(-.4, -.05, 1.1)
    rope(m, [(1.9, -.35, .99), (1.7, -.52, 1.07), (1.45, -.45, 1.16)], .014)
    tarp(m, -.72, .0, .95, .075, 'y', z=1.53)
    m.mark('fittings')


def turret(M):
    cx, zb = .45, 1.545
    t = M.part('turret', (cx, 0, zb), 'hull')
    # half outlines: foot, the shoulder where the front steps back, the roof
    with t.at((cx, 0, 0)):
        t.lathe([(.62, 1.50), (.62, 1.56)], 16, caps=False)
        foot = [(.72, .355), (.37, .60), (-.32, .60), (-.72, .37)]; sh = [(.55, .355), (.37, .415), (-.17, .415), (-.47, .28)]; roof = [(.27, .185), (.26, .20), (-.24, .20), (-.26, .185)]
        with t.core():
            a = t.add(plan(foot, zb)); 
            top = t.add(plan(roof, 2.31))
            s_ = t.add([(.60, .36, 1.93), (.37, .42, 1.96), (-.13, .40, 1.93), (-.50, .27, 1.93), (-.50, -.27, 1.93), (-.13, -.40, 1.93), (.37, -.42, 1.96), (.60, -.36, 1.93)])
            for q, r in ((a, s_), (s_, top)):
                for i in range(8): j = (i + 1) % 8; t.face([q[i], q[j], r[j], r[i]])
            t.face(top)
        with t.at((.52, -.09, 1.735)), t.core(2): t.lathe([(0, -.29), (.20, -.285), (.225, -.26), (.225, .24), (.20, .265), (0, .27)], 9, 'y', a0=math.radians(-10), a1=math.radians(170))
        for s in (1, -1):
            for z, y in ((1.83, .47), (2.08, .335)):
                with t.frame((.08, s * y, z), (1, 0, 0), (0, s * .37, .22)):
                    t.box(-.16, .16, -.11, .11, -.01, .055, False, .045)
                    with t.of('dark'), t.drawn(): t.box(-.07, .07, -.012, .012, .055, .059)
            with t.frame((.30, s * .20, 2.27), (1, 0, 0), (.3, s, .5)): eye(t, .035, .014)
        with t.frame((.375, 0, 2.13), (0, 1, 0), (.36, 0, .15)):         # the vision block in the step of the front; y up
            t.box(-.15, .15, -.12, .12, -.01, .055, False, .045)
            with t.of('dark'), t.drawn(): t.box(-.06, .06, -.012, .012, .055, .059)
        with t.at((0, 0, 2.31)): t.panel(-.08, .16, -.10, .10, .02); t.disc(.03, .05, 6)
        with t.frame((-.49, 0, 1.93), (0, -1, 0), (-.77, 0, .46)):       # the rear door
            o = [(-.30, -.36), (.30, -.36), (.20, .36), (-.20, .36)]; opening(t, [(x * .88, y * .90) for x, y in o]); lid(t, o, -.37, 118, .025, axis='x', more=lambda h: (h.handle(0, .15, .14, .04), h.box(-.09, .09, .05, .11, -.005, .025, False, .01)))
            for x in (-.22, .22):
                with t.at((x, -.37, .04)): t.cyl(.05, -.07, .07, 8, 'x')
        with t.frame((-.37, .33, 1.95), (-.30, -.15, .0), (-.35, .45, .28)): cocarde(t, .10)
    tx, tz = cx + .52, 1.735; gy = -.12
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, gy, tz)):
        with g.at((.20, 0, 0)): g.box(0, .05, -.24, .24, -.13, .13, True, .0); g.lathe([(.075, .04), (.06, .16), (.05, .17), (0, .17)], 9, 'x')
        with g.at((.22, 0, -.075)): g.lathe([(.055, 0), (.055, .20), (0, .22)], 8, 'x')
        with g.at((.24, -.15, -.03)): g.cyl(.06, 0, .05, 8, 'x'); mg(g, .16, .014)
        with g.of('dark'), g.drawn(), g.at((.252, .15, 0), ry=90): g.poly([(x, y, 0) for x, y in circle(.028, 7)])
    b = M.part('barrel', (tx, gy, tz), 'gun', recoil=.2)
    with b.at((tx, gy, tz)): barrel(b, [(.34, .048), (.42, .048), (.425, .042), (.52, .042)], .0185, 9)
    M.place('muzzle', (tx + .52, gy, tz), 'gun'); M.place('muzzle_mg', (tx + .42, gy - .15, tz - .03), 'gun'); M.place('hatch_commander', (cx - .62, 0, 1.75), 'turret')


def make():
    M = Model('FCM36', mats.common({'paint': mats.camo([GREEN, BROWN, OCHRE], seed=21.0, size=.8, share=[.42, .28], wear=.35, dust=.45, stretch=(1, 1, 1.4), mud_top=.6)}))
    hull(M)
    path = belt([(-1.88, .70, .27), (-1.0, .93, .05), (1.3, .93, .05), (1.95, .72, .25), (1.58, .33, .10)] + [(x, .165, .13) for x in WHEELS])
    tracks(M, path, .80, .30, .10, thick=.03, horn=.05)
    wheels(M, lambda m: road_wheel(m, .125, .20, .02, dish=.015, hub=.35, hub_out=.02, n=9), [(i + 1, x, .165) for i, x in enumerate(WHEELS)], .82)
    wheels(M, lambda m: idler_or_sprocket(m, .245, .20, .05, .08, .03, 6, 14, plate=True), [(9, 1.95, .72)], .80)
    wheels(M, lambda m: (idler_or_sprocket(m, .25, .20, .05, .10, .03, 6, 14, tooth=14, tooth_out=.04, plate=True), holes(m, .14, .015, 10, .102)), [(10, -1.88, .70)], .80)
    turret(M)
    M.place('exhaust', (-2.24, .64, 1.13), turn=math.pi); M.place('exhaust_2', (-2.24, -.64, 1.13), turn=math.pi); M.place('hitch', (-2.2, 0, .62), turn=math.pi); M.place('smoke', (-1.4, 0, 1.5))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 4.5)

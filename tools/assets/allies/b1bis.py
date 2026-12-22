"""Char B1 bis. Run: tools/assets/blender tools/assets/allies/b1bis.py

length 6.30-6.37, width 2.46-2.50, height 2.74-2.79                    onwar.com, en.wikipedia (Char B1)
hull 60 mm plates, turret APX 4 with 46 mm sides at 22 degrees         onwar.com
places of everything: measured on the four-view drawing by K. Musgrave shown at onwar.com, compared with photographs of
the tank at Saumur (landmarkscout.com)
guessed: links 0.21 long (counted on the drawing), small fittings, stowage, the camouflage's outline (no two tanks were alike)
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from french import *; import mats, sheet


def hull(M):
    m = M.part('hull'); w = .70
    side = [(-2.86, .44), (2.50, .42), (2.86, .72), (2.84, .84), (2.10, 1.34), (1.84, 1.70), (-1.60, 1.70), (-2.90, 1.50)]
    with m.core(): m.shell(side, w, {1: .10, 3: .10, 4: .10, 7: .11})
    # the running gear's boxes, inside the tracks
    skirt = [(-2.02, .22), (2.20, .22), (2.72, .46), (2.92, .84), (2.62, 1.14), (1.00, 1.42), (-1.25, 1.42), (-2.02, 1.24)]; L = (0, 1, 0)
    with m.both():
        with m.core(2): m.poly([(x, 1.13, z) for x, z in skirt], flip=True)
        for (x0, z0), (x1, z1) in zip(skirt, skirt[1:] + skirt[:1]): m.quad((x0, .70, z0), (x0, 1.13, z0), (x1, 1.13, z1), (x1, .70, z1))
        m.rivets((-2.0, 1.13, .50), (2.72, 1.13, .50), L, .09); m.rivets((-1.98, 1.13, 1.19), (-1.98, 1.13, .28), L, .09)
        m.rivets((1.0, 1.13, 1.385), (2.58, 1.13, 1.11), L, .09); m.rivets((-1.25, 1.13, 1.385), (1.0, 1.13, 1.385), L, .09)
        for x in (1.84, 1.10, .13): m.rivets((x, 1.13, .55), (x, 1.13, 1.26 if x > 1.5 else 1.36), L, .09)
        with m.frame((0, 1.13, 0), (1, 0, 0), L):                     # y of the frame runs down
            for x in (1.70, -1.75): m.panel(x - .12, x + .12, -.78, -.55, .03)
            for x in (1.82, .72, -.38, -1.48): m.panel(x - .16, x + .16, -.46, -.34, .02)
    with m.both(), m.of('rubber'): m.box(-1.85, 2.15, .78, 1.09, .08, .26)       # the small wheels, behind the skirts
    m.mark('body')
    # left: the radiators' louvres; right: the door
    with m.frame((0, 1.13, 0), (1, 0, 0), L):
        m.box(-1.13, .11, -1.36, -.60, 0, .03, False, .01); m.grille(-1.09, .07, -1.33, -.63, 8, .03, .035, across=False, tilt=.75)
    with m.frame((0, -1.13, 0), (-1, 0, 0), (0, -1, 0)):
        with m.of(rivet=.10): m.panel(-1.02, -.22, -1.34, -.60, .03)
        for z in (-1.2, -.75): m.hinge(-.22, z, .14, .02, 90)
        m.handle(-.90, -.97, rz=90)
    m.mark('sides')
    # the driver's hood, left
    with m.core(2): m.hexa([(1.70, .02, 1.30), (2.14, .02, 1.33), (2.14, .62, 1.33), (1.70, .62, 1.30)], [(1.70, .04, 1.77), (2.08, .04, 1.74), (2.08, .60, 1.74), (1.70, .60, 1.77)], False)
    with m.frame((2.115, .32, 1.535), (0, 1, 0), (.41, 0, .06)):
        m.box(-.21, .21, -.10, .16, 0, .05, False, .02)
        with m.of('dark'), m.drawn(): m.box(-.14, .14, .0, .06, .05, .054)
        m.hinge(-.2, .18, .08); m.hinge(.2, .18, .08)
    with m.at((1.95, .32, 1.757)): m.panel(-.18, .10, -.22, .22, .02)
    # the 75: a rounded housing low on the right
    with m.at((2.30, -.33, .98)), m.core(2): m.lathe([(0, -.29), (.38, -.27), (.46, -.22), (.46, .22), (.38, .27), (0, .29)], 10, 'y', a0=math.radians(-20), a1=math.radians(125))
    with m.frame((2.84, .30, .84), (-.74, 0, .50), (.5, 0, .74)):     # x up the front plate, y to the right
        with m.at((.24, .0, 0)): tricolour(m, .33, .20)
        with m.fine():
            for y in (.10, .22): m.tube([(.55, y, 0), (.55, y, .05), (.66, y, .06), (.68, y, .0)], .012, 3, False)
    headlamp(m, 2.74, .54, 1.10, .09, (2.60, .54, 1.0))
    with m.at((2.90, 0, .78)):                                        # towing bar across the nose
        m.cyl(.04, -.64, .64, 7, 'y')
        for y in (.62, -.62): m.box(-.12, .05, y - .05, y + .05, -.07, .07)
    m.mark('front')
    guard = [(2.18, 1.47), (1.02, 1.665), (-1.62, 1.665), (-3.12, 1.33)]
    with m.both():
        for (x0, z0), (x1, z1) in zip(guard, guard[1:]):
            with m.core(): m.quad((x1, .69, z1), (x0, .69, z0), (x0, 1.16, z0), (x1, 1.16, z1)); m.quad((x1, 1.16, z1), (x0, 1.16, z0), (x0, 1.24, z0 - .11), (x1, 1.24, z1 - .11))
        with m.of('rust'):                                            # the great silencers
            with m.core(2): m.tube([(-1.78, 1.0, 1.84), (-2.98, 1.0, 1.585)], .125, 9)
            pipe(m, [(-2.97, 1.0, 1.585), (-3.14, 1.0, 1.55)], [.09, .13], 8)
        for x, z in ((-2.0, 1.79), (-2.8, 1.62)): m.box(x - .02, x + .02, .86, 1.14, z - .17, z - .02, False)
    with m.of('rust'): m.tube([(-1.82, .98, 1.835), (-1.70, .94, 1.85), (-1.62, .62, 1.85), (-1.60, 0, 1.86), (-1.62, -.62, 1.85), (-1.70, -.94, 1.85), (-1.82, -.98, 1.835)], .10, 8, False)
    m.mark('guards')
    up = (0, 0, 1)
    with m.at((0, 0, 1.70)):                                          # deck
        for x in (.06, 1.60): m.rivets((x, -.66, 0), (x, .66, 0), up, .08)
        for y in (.66, -.66): m.rivets((-1.55, y, 0), (1.80, y, 0), up, .08)
        with m.at((-.55, .16, 0)):
            for a in (0, -.58): m.panel(a, a + .54, -.17, .17, .03, .015); m.handle(a + .27, 0)
        with m.at((-.36, -.42, 0)): m.grille(-.13, .11, -.27, .27, 7, .005, .02)
        m.panel(-1.52, -1.24, -.64, -.05, .03)
        with m.at((-1.26, .50, 0)):                                   # aerial
            m.disc(.15, .03, 10); m.lathe([(.08, .03), (.06, .12), (.09, .14), (.05, .20), (.02, .34)], 7)
            with m.of('steel'), m.fine(): m.tube([(0, 0, .3), (0, 0, 1.5)], .006, 3)
        m.tube([(-.34, .98, -.03), (-.50, .6, .10), (-.56, 0, .14), (-.50, -.6, .10), (-.34, -.98, -.03)], .02, 5)      # the rail the aerial slides over
        tarp(m, -1.02, .44, .62, .085, 'y')
    with m.frame((-1.60, 0, 1.70), (-1.3, 0, -.20), (-.20, 0, 1.3)):  # engine cover, sloping to the rear; y to the right
        m.panel(.10, .72, -.02, .60, .025)
        for i in range(4): m.bolt(.2 + .4 * (i % 2), .12 + .36 * (i // 2), .02, .02)
        for x in (.18, .54):
            with m.at((x, -.33, 0)): m.grille(-.10, .12, -.28, .28, 5, .004, .02)
        with m.at((1.02, 0, .03)): m.box(-.10, .10, -.55, .55, 0, .07, False, .03)
    with m.frame((-2.88, 0, 1.0), (0, -1, 0), (-1, 0, 0)):            # stern; y of the frame runs down
        for x in (.58, -.58): m.box(x - .08, x + .08, .10, .27, 0, .12, False, .01)
        m.panel(-.62, .08, -.46, -.30, .03); m.panel(.14, .62, -.44, -.32, .06)
    with m.of('steel'), m.fine():
        for y in (.25, -.25): m.tube([(-2.93, y, 1.22), (-2.95, y * .95, .75), (-2.95, y * .5, .47), (-2.95, 0, .42)], .03, 5)
    with m.at((-.1, .93, 1.665)): m.shovel(.5, .06, 1.0); m.crowbar(.4, -.10, 1.3)
    with m.at((.3, -.93, 1.665)): box(m, -.28, .28, -.12, .12, .15)
    rope(m, [(1.0, -.80, 1.69), (-.2, -.78, 1.69), (-1.4, -.80, 1.69)])
    m.mark('deck')


def turret(M):
    cx, cy, zb = .90, .09, 1.86
    t = M.part('turret', (cx, cy, zb), 'hull')
    low = [(.83, .29), (.14, .69), (-.52, .63), (-.80, .13)]; high = [(.54, .24), (.09, .47), (-.40, .43), (-.56, .10)]
    with t.at((cx, cy, 0)):
        t.lathe([(.70, 1.69), (.70, 1.80), (.66, 1.82), (.66, 1.87)], 20, caps=False)
        cast_turret(t, low, high, zb, 2.45, .05)
        face_block(t, .15, .815, zb + .04, 2.33, 2.45, -.375, .345)
        with t.at((-.05, .12, 2.44)): cupola(t, .265, .27)
        with t.at((-.02, -.24, 2.44)): t.disc(.06, .03, 8)
        for s in (1, -1):                                             # sights in the sides, lifting eyes
            with t.frame((-.20, s * .585, 2.12), (1, s * .09, .0), (-.09 * .56, s * .56, .20)):
                t.box(-.15, .13, -.06, .06, -.01, .035, False, .012)
                with t.of('dark'), t.drawn(): t.box(-.10, .08, -.01, .01, .035, .039)
            with t.frame((.40, s * .46, 2.23), (.69, -s * .40, 0), (.35, s * .6, .30)): eye(t, .03)
        with t.frame((-.585, -.33, 2.15), (.28, -.50, 0), (-.50, -.28, .22)):  # the door in the rear
            opening(t, [(-.16, -.19), (.16, -.19), (.16, .17), (-.16, .17)]); lid(t, [(-.19, -.22), (.19, -.22), (.19, .20), (-.19, .20)], -.23, 108, .02, axis='x', more=lambda h: h.handle(.11, 0, rz=90)); t.hinge(-.12, -.24, .1); t.hinge(.12, -.24, .1)
    tx, tz = cx + .66, 2.03
    g = M.part('gun', (tx, cy, tz), 'turret')
    with g.at((tx, cy, tz)):
        for y0, y1 in ((-.36, -.08), (.03, .33)):                     # the gun's and the machine gun's shields side by side
            g.lathe([(.26, y0 + .02), (.285, y0 + .05), (.285, y1 - .05), (.26, y1 - .02)], 8, 'y', a0=math.radians(-25), a1=math.radians(155), caps=False)
            for y, f in ((y0 + .02, 0), (y1 - .02, 1)): g.poly([(x, y, z) for x, z in circle(.26, 8, a0=math.radians(-65), a1=math.radians(115))], flip=bool(f))
        with g.at((.26, -.22, 0)): g.cyl(.10, 0, .10, 10, 'x', .02)
        with g.at((.27, .18, 0)): g.lathe([(.07, 0), (.05, .08), (.03, .10)], 8, 'x'); mg(g, .22, .014)
    b = M.part('barrel', (tx, cy - .22, tz), 'gun', recoil=.25)
    with b.at((tx, cy - .22, tz)): barrel(b, [(.34, .062), (.46, .058), (.48, .045), (1.08, .034), (1.085, .040), (1.13, .040)], .0235, 10)
    M.place('muzzle', (tx + 1.13, cy - .22, tz), 'gun'); M.place('muzzle_mg', (tx + .5, cy + .18, tz), 'gun')
    M.place('hatch_commander', (cx - .72, cy - .42, 2.0), 'turret')   # the APX has no hatch in its roof: he sits in the open door
    # the 75 in the hull only goes up and down
    q = M.part('gun_2', (2.30, -.33, 1.02), 'hull', arc=[-15, 25])
    with q.at((2.30, -.33, 1.02)):
        q.lathe([(.475, -.12), (.475, .12)], 7, 'y', a0=math.radians(40), a1=math.radians(120), caps=False)
        for y, f in ((-.12, 0), (.12, 1)): q.poly([(x, y, z) for x, z in circle(.475, 7, a0=math.radians(-30), a1=math.radians(50))], flip=bool(f))
    b = M.part('barrel_2', (2.30, -.33, 1.02), 'gun_2', recoil=.4)
    with b.at((2.30, -.33, 1.02)): barrel(b, [(.44, .10), (.56, .095), (.57, .072), (.74, .066), (.745, .078), (.82, .078)], .0375, 10)
    M.place('muzzle_2', (3.12, -.33, 1.02), 'gun_2')


def make():
    M = Model('B1bis', mats.common({'paint': three_tone(4.0, 1.15, mud_top=.7)}))
    hull(M)
    path = belt([(-2.50, .76, .42), (-1.30, 1.36, .12), (1.02, 1.36, .12), (2.58, .80, .44), (2.18, .25, .19), (-1.86, .25, .19)])
    tracks(M, path, .955, .48, .213, thick=.03, bulge=.035, both=True)
    wheels(M, lambda m: (idler_or_sprocket(m, .42, .40, .07, .16, .02, 6, 16, plate=True), holes(m, .10, .012, 8, .23)), [(1, -2.50, .76)], .945)
    turret(M)
    M.place('exhaust', (-3.14, 1.0, 1.55), turn=math.pi); M.place('exhaust_2', (-3.14, -1.0, 1.55), turn=math.pi); M.place('hitch', (-2.95, 0, .85), turn=math.pi); M.place('smoke', (-2.1, 0, 1.75))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 6.4)

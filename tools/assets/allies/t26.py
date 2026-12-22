"""T-26, light tank, model of 1939 (conical turret, turret box with sloped sides). Run: tools/assets/blender tools/assets/allies/t26.py

Dimensions, metres                       source
length 4.62-4.65, width 2.44, height 2.33  onwar.com (T-26S 1937, 1939), en.wikipedia T-26 (4.65 x 2.44 x 2.24 for 1933)
track 0.26 wide                          onwar.com
ground clearance 0.38                    onwar.com
plates: glacis 7 mm at 10 degrees, box 23 degrees, turret sides 18 degrees   onwar.com, en.wikipedia
heights and places of wheels, box, turret: measured on photographs of the tank at Saumur (landmarkscout.com) and of one in Spain, +-4 cm
turret 0.18 left of the middle: measured on the photograph from behind; hull width between the tracks 1.56: the same, a guess of +-5 cm
Red stars: the tank at Saumur has one, repainted; photographs of 1939 rarely show any, so none here.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; import mats, sheet

GREEN = (.375, .405, .255)          # 4BO, a little lighter than fresh paint so that it stands out from the ground
WHEELS = [1.47, 1.09, .67, .28, -.12, -.52, -.95, -1.33]


def running_gear(M, y=1.09):
    path = belt([(-1.91, .555, .335), (-1.12, .90, .13), (-.30, .90, .13), (.51, .90, .13), (1.33, .90, .13), (1.89, .80, .345)]
                + [(x, .185, .15) for x in WHEELS])
    M.links = tracks(M, path, y, .26, .092, thick=.03)
    wheels(M, lambda m: road_wheel(m, .15, .21, .035, dish=.025, hub=.36, hub_out=.02, n=10, double=.05), [(i + 1, x, .185) for i, x in enumerate(WHEELS)], y)
    wheels(M, lambda m: road_wheel(m, .13, .16, .03, dish=.02, hub=.42, hub_out=.03, n=8), [(i + 9, x, .90) for i, x in enumerate((1.33, .51, -.30, -1.12))], y + .02)
    wheels(M, lambda m: idler_or_sprocket(m, .345, .16, .055, .10, .06, 6, 16, tooth=16, tooth_out=.045, spoke=(.10, .06)), [(13, 1.89, .80)], y)
    wheels(M, lambda m: idler_or_sprocket(m, .335, .16, .05, .09, .05, 5, 16, spoke=(.085, .06)), [(14, -1.91, .555)], y)


def bogie(m, x, way, y=1.09):
    """a cast rocker over one pair of wheels, leaf springs over the other; way: +1 rocker in front"""
    with m.at((x, 0, 0), scale=(way, 1, 1)):
        with m.at((.03, 0, .47)): m.cyl(.085, .78, y + .13, 9, 'y')
        hump = [(-.05, .40), (.12, .30), (.62, .24), (.70, .20), (.72, .27), (.60, .38), (.42, .53), (.22, .58), (.02, .57)]
        m.prism(hump, .93, y + .12, smooth=True)
        m.prism([(.24, .15), (.62, .15), (.60, .24), (.43, .31), (.26, .24)], .955, y + .135)
        for k in range(3):
            L = .52 - k * .13
            with m.of('steel'): m.prism([(-.02, .42 + k * .022), (-.02, .438 + k * .022), (-L * .6, .40 + k * .022), (-L, .335 + k * .022), (-L, .317 + k * .022), (-L * .6, .382 + k * .022)], y - .06, y + .06)
        m.prism([(-.56, .15), (-.20, .15), (-.25, .24), (-.38, .32), (-.52, .30)], y - .115, y + .135)
        for px in (.62, .24, -.18, -.58):
            with m.at((px, 0, .185)): m.lathe([(.045, y + .10), (.04, y + .15), (0, y + .15)], 6, 'y', caps=False)


def hull(M):
    m = M.part('hull')
    w = .78
    side = [(-1.95, .46), (1.45, .38), (2.03, .58), (2.10, .99), (.95, 1.19), (-.66, 1.19), (-1.93, 1.00)]
    # sides, front, belly, rear as plates
    for y in (w, -w): m.poly([(x, y, z) for x, z in side], flip=y > 0)
    P = lambda i, y: (side[i][0], y, side[i][1])
    for i, rv in ((0, 0), (1, 0), (2, .075), (3, .085), (5, 0), (6, .09)):
        j = (i + 1) % 7
        with m.of(rivet=rv): m.quad(P(i, w), P(i, -w), P(j, -w), P(j, w))
    m.quad(P(4, w), P(4, -w), P(5, -w), P(5, w))
    m.rivets((-1.9, w, 1.10 - .13), (2.05, w, .97), (0, 1, 0)); m.rivets((-1.9, -w, .97), (2.05, -w, .97), (0, -1, 0))
    for s in (1, -1):
        # the final drive and the idler's bearing carry the wheels out to the track
        with m.at((1.89, 0, .80)): m.cyl(.17, .76 * s, .98 * s, 12, 'y') if s > 0 else m.cyl(.17, -.98, -.76, 12, 'y')
        with m.at((-1.91, 0, .555)): m.cyl(.07, *sorted((.74 * s, 1.02 * s)), 8, 'y')
        for x in (1.33, .51, -.30, -1.12):
            with m.at((x, 0, .90)): m.cyl(.04, *sorted((.76 * s, 1.03 * s)), 6, 'y')
    m.mark('hull'); 
    with m.both(): bogie(m, .87, 1); bogie(m, -.72, -1)
    m.mark('bogies')
    with m.both(): fender(m)
    m.mark('fenders')
    with m.frame((2.10, 0, .99), (-1, 0, .174), (.174, 0, 1)):      # x runs up the glacis, y to the right of the tank
        with m.of(rivet=.07): m.panel(.18, .80, -.62, -.16)
        m.handle(.42, -.40, rz=90); m.hinge(.18, -.50, rz=90); m.hinge(.18, -.28, rz=90)
        for y in (-.55, -.25): m.bolt(.72, y)
        with m.at((.74, -.02, 0)): m.dome(.15, .13, 14, 4); m.disc(.18, .012, 14)
        m.panel(.95, 1.14, -.62, .10, .02)
        m.rivets((.04, -.7, 0), (.04, .7, 0), (0, 0, 1), .07)
    for s in (1, -1):                                               # towing eyes
        for y in (.60 * s, .67 * s): m.prism([(2.05, .66), (2.17, .70), (2.17, .78), (2.07, .82)], y - .012, y + .012)
        with m.at((2.15, .635 * s, .74)): m.cyl(.02, -.07, .07, 6, 'y')
        with m.at((-1.96, .60 * s, .62)): m.box(-.10, .02, -.04, .04, -.05, .05)
    m.mark('glacis'); box(m); m.mark('box'); deck(m); m.mark('deck')
    return m


def fender(m):
    line = [(2.37, .95), (2.31, 1.07), (2.18, 1.17), (1.98, 1.225), (1.75, 1.235), (.6, 1.215), (-.6, 1.17), (-1.35, 1.115), (-1.75, 1.05), (-2.05, .95), (-2.26, .80)]
    y0, y1, t = .78, 1.235, .012
    for (x0, z0), (x1, z1) in zip(line, line[1:]):
        m.quad((x0, y0, z0), (x0, y1, z0), (x1, y1, z1), (x1, y0, z1)) if False else m.quad((x1, y0, z1), (x0, y0, z0), (x0, y1, z0), (x1, y1, z1))
        m.quad((x0, y0, z0 - t), (x1, y0, z1 - t), (x1, y1, z1 - t), (x0, y1, z0 - t))
        m.quad((x1, y1, z1 - .035), (x1, y1, z1), (x0, y1, z0), (x0, y1, z0 - .035))
    for x, z in ((1.75, 1.235), (-.72, 1.165), (-1.5, 1.09)):       # stays
        m.quad((x - .02, .79, z + .10), (x + .02, .79, z + .10), (x + .02, 1.21, z + .012), (x - .02, 1.21, z + .012))
        m.quad((x + .02, .79, z + .10), (x - .02, .79, z + .10), (x - .02, 1.21, z + .012), (x + .02, 1.21, z + .012))


def box(m):
    """the turret box: 20 mm sides sloped 23 degrees"""
    z0, z1 = 1.17, 1.585
    lo = [(-.67, -.88), (.83, -.88), (.83, .95), (-.67, .95)]; hi = [(-.62, -.705), (.70, -.705), (.70, .79), (-.62, .79)]
    with m.of(rivet=0): m.hexa([(*p, z0) for p in lo], [(*p, z1) for p in hi], bottom=False)
    with m.at((.03, .18, z1)): m.lathe([(.66, -.001), (.66, .018)], 20, caps=False)                   # turret ring
    # driver's cab, on the right
    a, b = -.72, -.20
    m.hexa([(.6, a, z0 - .01), (1.13, a, z0 - .01), (1.13, b, z0 - .01), (.6, b, z0 - .01)], [(.6, a, z1), (.88, a, z1), (.88, b, z1), (.6, b, z1)], False)
    with m.frame((1.13, (a + b) / 2, z0 - .01), (0, 1, 0), (.425, 0, .25)):                # its front: y runs up the plate
        with m.of(rivet=.06): m.panel(-.235, .235, .25, .46, .022, .004)
        m.hinge(-.14, .47); m.hinge(.14, .47)
        with m.of('dark'): m.box(-.05, .05, .335, .35, .02, .026)
        with m.of(rivet=.06): m.panel(-.235, .235, .03, .22, .012, .003)
    n = (.415, 0, .13)
    with m.frame((.83, .35, z0), (0, 1, 0), n):
        with m.at((-.22, .22, .10), ry=0):
            with m.at(ry=-90, rz=0): pass
        m.disc(.045, .03, 10)
    for y, r in ((.10, .085), (.33, .05)):                          # lamp and horn on the front of the box
        with m.at((.96, y, 1.36), ry=0): m.lamp(r, .09)
        m.tube([(.93, y, 1.33), (.90, y, 1.24), (.80, y, 1.22)], .012, 5)
    with m.frame((0, .87, 1.38), (1, 0, 0), (0, .415, .165)):        # left side: pistol port and joint
        m.disc(.05, .02, 8); m.rivets((-.35, -.19, 0), (-.35, .19, 0), (0, 0, 1), .05)
    with m.frame((0, -.79, 1.38), (-1, 0, 0), (0, -.415, .165)): m.disc(.05, .02, 8); m.rivets((.35, -.19, 0), (.35, .19, 0), (0, 0, 1), .05)


def deck(m):
    """behind the box: air intake, engine cover, air outlet, exhaust across the stern"""
    sl = (1.19 - 1.00) / (1.93 - .66)
    with m.frame((-.66, 0, 1.19), (-1, 0, -sl), (-sl, 0, 1)):       # x runs back along the deck, y to the right
        m.hexa([(.02, -.36, 0), (.58, -.36, 0), (.58, .42, 0), (.02, .42, 0)], [(.02, -.34, .17), (.52, -.34, .15), (.52, .40, .15), (.02, .40, .17)], False)
        with m.at((0, 0, .155), ry=1.5): m.grille(.05, .49, -.31, .37, 11, .004, .018)
        with m.of(rivet=.08): m.panel(.04, .56, -.74, -.40, .012); m.panel(.04, .56, .46, .74, .012)
        m.handle(.30, -.57, rz=0); m.handle(.30, .60, rz=0)
        with m.of(rivet=.07): m.panel(.66, 1.22, .06, .68, .014)    # cover on the right
        for y in (.18, .54): m.hinge(.66, y, rz=90)
        m.handle(1.0, .37, rz=90)
        for y in (.14, .60): m.bolt(1.17, y)
        # outlet hood on the left, open to the rear
        h = .17; x0, x1, y0, y1 = .62, 1.12, -.70, -.08
        m.quad((x0, y1, 0), (x0, y0, 0), (x1, y0, h), (x1, y1, h)) if False else m.quad((x0, y0, .01), (x1, y0, h), (x1, y1, h), (x0, y1, .01))
        m.poly([(x0, y0, 0), (x1, y0, 0), (x1, y0, h), (x0, y0, .01)]); m.poly([(x1, y1, 0), (x0, y1, 0), (x0, y1, .01), (x1, y1, h)])
        with m.of('dark'): m.quad((x1 - .03, y0, 0), (x1 - .03, y1, 0), (x1 - .03, y1, h), (x1 - .03, y0, h))
        for k in range(4):
            z = .02 + k * .04
            m.quad((x1 - .03, y0, z + .02), (x1 + .01, y0, z), (x1 + .01, y1, z), (x1 - .03, y1, z + .02))
        m.panel(1.16, 1.25, -.70, -.08, .01)
    with m.of('rust'):                                              # exhaust: silencer in a perforated jacket
        with m.at((-2.03, 0, .97)): m.cyl(.075, -.34, .42, 12, 'y', .02)
        m.tube([(-1.88, .58, 1.02), (-1.97, .58, 1.03), (-2.03, .52, .98), (-2.03, .40, .97)], .035, 7)
        m.tube([(-2.03, -.33, .97), (-2.05, -.62, .95), (-2.12, -.68, .94)], .028, 7)
    for y in (-.25, .05, .34):
        with m.at((-2.03, y, .97)): m.lathe([(.082, -.02), (.082, .02)], 12, 'y', caps=False)
        m.box(-2.02, -1.92, y - .02, y + .02, .82, .86)
    with m.of(rivet=.08): pass
    with m.frame((-1.952, 0, .68), (0, -1, 0), (-1, 0, .07)): m.disc(.11, .02, 12); m.panel(-.45, -.2, -.1, .1)


def stowage(m):
    with m.at((-.35, .0, 0)):
        pass
    with m.at((0, 1.09, 1.20), ry=1.6): m.crowbar(.2, .06, 1.3); m.shovel(-.05, -.03, .95, 180)
    with m.at((1.20, -1.04, 1.228), ry=1):                           # tool box, right front
        m.box(-.30, .30, -.13, .13, 0, .15, False); 
        for x in (-.16, .16): m.box(x - .02, x + .02, -.137, .02, .10, .156)
    with m.at((-.95, -1.05, 1.145), ry=3): m.box(-.22, .22, -.12, .12, 0, .16, False); m.axe(.55, .02, .6)
    with m.at((-1.0, 1.05, 1.145), ry=3):                            # jack and block
        with m.of('steel'): m.cyl(.045, -.02, .30, 8, 'x'); m.box(-.10, -.02, -.07, .07, 0, .09)
        with m.of('wood'): m.box(.36, .62, -.10, .10, 0, .07)
    m.cable([(-1.96, .52, .60), (-2.02, .3, .52), (-2.02, 0, .49), (-2.02, -.3, .52), (-1.96, -.52, .60)])


def outline(half):
    """a turret's outline from its left half, front to rear"""
    pts = [(x, y) for x, y in half]; r = [(x, -y) for x, y in half if y > 1e-6]
    return r[::-1][::-1][::1] if False else sorted_ring(pts, r)


def sorted_ring(left, right):
    """anticlockwise from above: along the left side to the rear, back along the right side to the front"""
    return left + right[::-1]


def turret(M):
    cx, cy, zb = .03, .18, 1.605
    t = M.part('turret', (cx, cy, zb), 'hull')
    # half outlines about the ring's centre, front to rear, on a common angle order
    lo = [(.60, .34), (.555, .45), (.42, .56), (.22, .625), (-.05, .645), (-.38, .625), (-.70, .555), (-.93, .43), (-1.03, .28), (-1.06, .10)]
    up = [(.45, .28), (.42, .36), (.32, .435), (.15, .475), (-.06, .487), (-.35, .472), (-.62, .42), (-.80, .33), (-.885, .21), (-.905, .08)]
    ring = lambda h, z, k=1.0: [(x * k, y * k, z) for x, y in h] + [(x * k, -y * k, z) for x, y in h[::-1]]
    with t.at((cx, cy, zb)):
        mid = [(a[0] + (b[0] - a[0]) * .94, a[1] + (b[1] - a[1]) * .94) for a, b in zip(lo, up)]
        t.loft([ring(lo, .0), ring(lo, .02), ring(mid, .54), ring(up, .575, .965)], caps=(True, True))
        t.lathe([(.60, -.02), (.60, .01)], 24, caps=False)
        with t.at((.40, 0, .31)):                                   # the rounded front the gun looks out of
            t.lathe([(0, -.40), (.12, -.40), (.21, -.385), (.27, -.34), (.295, -.26), (.295, .26), (.27, .34), (.21, .385), (.12, .40), (0, .40)], 12, 'y', a0=math.radians(-10), a1=math.radians(190))
        with t.of(rivet=0):
            for s in (1, -1):                                       # joint strips, vision slit, pistol port on each side
                g = lambda x0, zz: None
                for (a, b), xx in (((lo[3], up[3]), 0), ((lo[5], up[5]), 0)):
                    p, q = V((a[0], a[1] * s, .05)), V((b[0], b[1] * s, .53)); nrm = V((0, s, .3))
                    if xx == 0 and a == lo[3]: t.rivets(p, q, V((.25, s, .3)), .06, .05)
                with t.frame((-.10, .600 * s, .20), (-1, 0, 0) if s < 0 else (1, 0, 0), (0, s, .29)): t.disc(.04, .03, 8); t.box(-.05, .05, .13, .155, 0, .012); 
                with t.of('dark'), t.frame((-.10, .600 * s, .20), (1, 0, 0), (0, s, .29)): t.box(-.035, .035, .137 * s - .004, .137 * s + .004, 0, .014)
                with t.frame((-.45, .565 * s, .30), (1, 0, 0), (-.08, s, .29)): t.handle(0, 0, .16, .04)
        # roof: two hatches in front, ventilator behind, sight on the left, commander's periscope on the right
        with t.at((0, 0, .575)):
            with t.at((-.02, .19, 0)): t.prism_flat(rounded([(-.24, -.165), (.22, -.165), (.22, .165), (-.24, .165)], [.04, .04, .1, .16], 3), .016)
            with t.at((-.02, -.19, 0)): t.prism_flat(rounded([(-.24, -.165), (.22, -.165), (.22, .165), (-.24, .165)], [.16, .1, .04, .04], 3), .016)
            for y in (.10, .28, -.10, -.28): t.hinge(-.27, y, .08, .012, 90)
            t.handle(.06, .19, rz=90); t.handle(.06, -.19, rz=90)
            with t.at((-.55, 0, 0)): t.disc(.10, .03, 14); t.dome(.075, .05, 12, 2, .03)
            for x, y in ((.30, .27), (.30, -.24)):
                with t.at((x, y, 0)): t.cyl(.05, 0, .10, 10, bevel=.01); t.cyl(.035, .10, .15, 8); 
        # rear machine gun ball
        with t.frame((-1.015, 0, .27), (0, -1, 0), (-1, 0, .28)): t.disc(.13, .025, 14); t.dome(.085, .06, 12, 3, .02)
        with t.of('steel'): t.tube([(-1.08, 0, .30), (-1.30, 0, .33)], .016, 6)
    # the gun in its rounded shield
    tx, tz = cx + .42, 1.915
    g = M.part('gun', (tx, cy, tz), 'turret')
    with g.at((tx, cy, tz)):
        g.lathe([(.306, -.17), (.306, .20)], 6, 'y', a0=math.radians(58), a1=math.radians(122), caps=False)
        for q, w in ((-.17, 0), (.20, 1)): g.poly([(x, q, z) for x, z in circle(.306, 6, a0=math.radians(-32), a1=math.radians(32))], flip=bool(w))
        with g.at((.29, 0, 0)): g.cyl(.10, 0, .05, 12, 'x', .012)
        with g.of(rivet=.05): g.box(.27, .325, -.27, -.13, -.09, .09)
        g.lathe([(.017, .16), (.022, .34), (.022, .37), (.012, .375)], 7, 'x', caps=False) if False else None
        with g.at((0, -.20, 0)), g.of('steel'): g.tube([(.28, 0, 0), (.50, 0, 0)], .017, 6)
        with g.at((0, .20, .05)): g.cyl(.035, .27, .33, 8, 'x')
        with g.of('dark'), g.at((0, .20, .05)): g.lathe([(.022, .331), (0, .3315)], 8, 'x', caps=False)
    b = M.part('barrel', (tx, cy, tz), 'gun', recoil=.27)
    with b.at((tx, cy, tz)):
        b.lathe([(.078, .30), (.078, .38), (.062, .40), (.060, .82), (.046, .84), (.042, .95), (.036, 1.36), (.036, 1.365)], 12, 'x', caps=False)
        with b.of('dark'): b.lathe([(.0225, 1.35), (0, 1.351)], 10, 'x', caps=False)
        b.lathe([(.036, 1.365), (.0225, 1.366), (.0225, 1.35)], 12, 'x', caps=False)
    M.place('muzzle', (tx + 1.37, cy, tz), 'gun'); M.place('muzzle_mg', (tx + .5, cy - .2, tz), 'gun'); M.place('muzzle_mg_2', (cx - 1.30, cy, zb + .33), 'turret', math.pi)
    M.place('seat_commander', (cx - .02, cy - .19, zb + .1), 'turret'); M.place('hatch_1', (cx - .02, cy + .19, zb + .58), 'turret'); M.place('hatch_2', (cx - .02, cy - .19, zb + .58), 'turret')


def prism_flat(self, outline2, t):
    """a flat plate of any outline lying on the surface"""
    a = self.add([(x, y, 0) for x, y in outline2]); c = V((sum(p[0] for p in outline2) / len(a), sum(p[1] for p in outline2) / len(a)))
    b = self.add([(x + (c.x - x) * .04, y + (c.y - y) * .04, t) for x, y in outline2]); n = len(a)
    for i in range(n): self.face([a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]])
    self.face(b)
Mesh.prism_flat = prism_flat


def make():
    M = Model('T26', mats.common({'paint': mats.paint(GREEN, wear=.45, dust=.5)}))
    h = hull(M); stowage(h); h.mark('stowage'); running_gear(M); turret(M)
    M.place('exhaust', (-2.12, -.68, .94), turn=math.pi); M.place('hitch', (-2.0, 0, .62), turn=math.pi); M.place('smoke', (-1.4, 0, 1.2))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    M = make(); M.build(); print('TRIANGLES', M.triangles(), {k: m.triangles() for k, m in M.parts.items()})
    sheet.sheet('T26', M.materials, 4.65)

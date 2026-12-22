"""What the French vehicles share: paint, cast APX turrets, the cupola, marks.

Paint: green, brown and ochre in large patches with hard edges, laid on by brush or gun after no fixed pattern; seen on the tanks at
Saumur (photographs at landmarkscout.com) and in photographs of 1940. The tones are ours, a little lighter than the museum's.
"""
from kit import *; from fit import *; import mats

GREEN, BROWN, OCHRE, GREY = (.335, .375, .245), (.435, .315, .215), (.625, .525, .345), (.47, .50, .47)


def three_tone(seed=0.0, size=1.0, **k): return mats.camo([GREEN, BROWN, OCHRE], seed=seed, size=size, share=[.40, .28], wear=.35, dust=.45, **k)
def two_tone(seed=0.0, size=1.0, line=(.10, .09, .08), a=GREEN, b=OCHRE, **k): return mats.camo([a, b], seed=seed, size=size, share=[.45], outline=line, wear=.35, dust=.45, **k)


def cocarde(m, r=.12):
    """the roundel, on the plate's frame"""
    m.ring_mark(0, r, 'red', 18, .005); m.ring_mark(0, r * .68, 'white', 18, .007); m.ring_mark(0, r * .35, 'blue', 14, .009)


@baked
def tricolour(m, w=.36, h=.20):
    """x up the plate, y to the right of the tank: blue on the right of the tank, as seen from in front on the left"""
    for i, c in enumerate(('blue', 'white', 'red')):
        with m.of(c): m.poly([(-h / 2, w / 2 - w * i / 3 - w / 3, .006), (h / 2, w / 2 - w * i / 3 - w / 3, .006), (h / 2, w / 2 - w * i / 3, .006), (-h / 2, w / 2 - w * i / 3, .006)])


def cast_turret(t, low, high, z0, z1, lip=.05, slope=.0, edge=.955):
    """a cast turret with flat sides: half outlines (front to rear, equally many) at the foot and at the roof, edges a little rounded"""
    a, b = plan(low, z0, .985), plan(low, z0 + lip); c = plan(between(low, high, .94), z0 + (z1 - z0) * .94)
    d = [(x, y, z - slope * max(0, x)) for x, y, z in plan(high, z1, edge)]
    with t.core(): t.loft([a, b, c, d], (True, True))


def cupola(t, r=.27, h=.24):
    """the APX dome: a collar, the dome, slits all round"""
    t.lathe([(r * 1.12, -.01), (r * 1.08, .04), (r, .05), (r * .97, h * .55), (r * .80, h * .85), (r * .45, h), (0, h + .01)], 14)
    for a in (0, 72, 144, 216, 288):
        with t.at((math.cos(math.radians(a)) * r * .97, math.sin(math.radians(a)) * r * .97, h * .42), rz=a):
            t.box(-.02, .035, -.07, .07, -.03, .04, True, .006)
            with t.of('dark'), t.drawn(): t.quad((.037, -.045, 0), (.037, .045, 0), (.035, .045, .015), (.035, -.045, .015))


def shields(g, gun_y, mg_y, r=.285, w=.28, a0=-25, a1=155):
    """the gun's and the machine gun's shields side by side, as the APX turrets with 47 mm guns have them"""
    for y in (gun_y, mg_y):
        y0, y1 = y - w / 2, y + w / 2; q = r - .025
        g.lathe([(q, y0), (r, y0 + .03), (r, y1 - .03), (q, y1)], 8, 'y', a0=math.radians(a0), a1=math.radians(a1), caps=False)
        for yy, f in ((y0, 0), (y1, 1)): g.poly([(x, yy, z) for x, z in circle(q, 8, a0=math.radians(90 - a1), a1=math.radians(90 - a0))], flip=bool(f))
    with g.at((r - .025, gun_y, 0)): g.cyl(.10, 0, .10, 10, 'x', .02)
    with g.at((r - .015, mg_y, 0)): g.lathe([(.07, 0), (.05, .08), (.03, .10)], 8, 'x'); mg(g, .22, .014)


def gun47(b):
    """47 mm SA 35, 1.13 m from the trunnion to the muzzle outside"""
    barrel(b, [(.34, .062), (.46, .058), (.48, .045), (1.08, .034), (1.085, .040), (1.13, .040)], .0235, 10)


def side_sight(t, x, y, z, along, normal, w=.14, h=.06):
    with t.frame((x, y, z), along, normal):
        t.box(-w, w, -h, h, -.01, .035, False, .012)
        with t.of('dark'), t.drawn(): t.box(-w * .7, w * .6, -.01, .01, .035, .039)


def face_block(t, x0, x1, z0, z1, zr, y0, y1):
    """the upright part of an APX turret's front, which carries the shields; it runs back into the sloping sides. zr: the roof's height"""
    with t.core(2): t.prism([(x0, z0), (x1, z0), (x1 - .01, z1 - .14), (x1 - .09, z1 - .02), (x0 + (x1 - x0) * .55, zr - .02), (x0, zr - .02)], y0, y1)


def apx_r(M, cx, zb, cy=0.0, long_gun=False, mark=None):
    """the APX-R turret of the R 35, H 35 and H 39: cast, one man, 37 mm gun with the machine gun beside it. zb: its foot.
    Measured on the drawing of the R 35 by G. Bradford at onwar.com; height with the cupola 0.78."""
    t = M.part('turret', (cx, cy, zb), 'hull'); zr = zb + .56
    low = [(.70, .31), (.62, .50), (.23, .655), (-.27, .655), (-.66, .43), (-.68, .20)]; high = [(.32, .26), (.28, .37), (.10, .455), (-.30, .455), (-.46, .30), (-.48, .14)]
    with t.at((cx, cy, 0)):
        t.lathe([(.60, zb - .05), (.60, zb + .02)], 18, caps=False)
        cast_turret(t, low, high, zb, zr, .06)
        with t.core(2): t.prism([(.20, zb + .05), (.695, zb + .05), (.685, zb + .40), (.62, zb + .45), (.33, zr - .005), (.20, zr - .005)], -.345, .145)      # the front plate with the gun, right
        with t.at((.05, .12, zr - .01)): t.lathe([(.27, 0), (.265, .05), (.25, .06), (.235, .13), (.17, .19), (.06, .215), (0, .215)], 14); t.box(.20, .275, -.07, .07, .06, .12, False, .01)
        side_sight(t, -.05, .555, zb + .33, (1, 0, 0), (0, .56, .20), .13, .09); side_sight(t, -.05, -.555, zb + .33, (1, 0, 0), (0, -.56, .20), .13, .09)
        side_sight(t, .47, .35, zb + .33, (.12, -.39, 0), (.39, .20, .30), .11, .08)
        for s in (1, -1):
            with t.at((-.05, s * .41, zr - .01)): eye(t, .035, .014)
        with t.at((.20, -.12, zr)): t.disc(.045, .03, 8)
        with t.at((-.26, 0, zr)): t.disc(.035, .04, 8)
        nr = (-.56, 0, .20)                                           # the flap in the rear, on which the commander sits when it is down
        with t.frame((-.585, 0, zb + .27), (0, -1, 0), nr):
            opening(t, [(-.20, -.19), (.20, -.19), (.20, .17), (-.20, .17)]); lid(t, [(-.24, -.22), (.24, -.22), (.24, .20), (-.24, .20)], -.24, 110, .025, axis='x', more=lambda h: h.handle(0, -.02, .16, .04))
            for x in (-.17, .17):
                with t.at((x, -.24, .03)): t.cyl(.055, -.10, .10, 8, 'x')
        if mark:
            with t.frame((-.44, .42, zb + .30), (.55, .5, 0), (-.4, .4, .2)): mark(t)
    tx, tz = cx + .52, zb + .27; gy = cy - .19
    g = M.part('gun', (tx, cy, tz), 'turret')
    with g.at((tx, gy, tz)):
        g.box(.10, .20, -.115, .115, -.12, .13, True, .0); g.prism([(.19, -.12), (.19, .11), (.24, .07), (.26, -.08), (.24, -.13)], -.075, .075)
        with g.at((.20, 0, -.075)): g.lathe([(.075, 0), (.075, .30 if not long_gun else .22), (.055, .33 if not long_gun else .25), (0, .33 if not long_gun else .25)], 9, 'x')
        with g.at((.19, .125, -.01)): mg(g, .12, .015)
        with g.of('dark'), g.drawn(), g.at((.205, -.125, .03), ry=90): g.poly([(x, y, 0) for x, y in circle(.025, 6)])
    b = M.part('barrel', (tx, gy, tz), 'gun', recoil=.2)
    with b.at((tx, gy, tz + .03)):
        barrel(b, [(.18, .045), (.36, .042), (.365, .048), (.42, .048)] if not long_gun else [(.18, .045), (.45, .040), (.46, .030), (.86, .027), (.865, .034), (.92, .034)], .0185, 9)
    L = .42 if not long_gun else .92
    M.place('muzzle', (tx + L, gy, tz + .03), 'gun'); M.place('muzzle_mg', (tx + .34, gy + .125, tz), 'gun'); M.place('hatch_commander', (cx - .78, cy, zb + .12), 'turret')


def crank(m, x, way, zw, top, y0, y1, r=.17):
    """the plate that carries one road wheel and leans on the spring: from the wheel at x to its pivot inside the pair"""
    m.prism([(x - .07 * way, zw - .09), (x + .15 * way, zw - .06), (x + .19 * way, zw + .05), (x + .05 * way, zw + .22), (x + .06 * way, top + .05), (x - .02 * way, top + .06), (x - .09 * way, zw + .12)], y0, y1, (False, True))
    with m.at((x, 0, zw)): m.lathe([(.045, y1), (.035, y1 + .03), (0, y1 + .03)], 6, 'y', caps=False)


def spring(m, x0, x1, z, y, r=.055, turns=5):
    """a horizontal spring, in ridges"""
    p = []
    for i in range(turns): a = x0 + (x1 - x0) * i / turns; d = (x1 - x0) / turns; p += [(r * .72, a), (r, a + d * .3), (r, a + d * .7)]
    with m.of('steel'), m.at((0, y, z)): m.lathe(p + [(r * .72, x1)], 6, 'x')

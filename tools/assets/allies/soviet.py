"""What the Soviet vehicles of the thirties share: the 45 mm gun, the cylindrical turret of 1933 and the conical one of 1937, the horseshoe aerial."""
from kit import *; from fit import *; import mats

GREEN = (.325, .355, .215)          # 4BO, a little lighter than fresh paint; mats.field() bleaches and dirties it


def paint(**k): return mats.field(GREEN, **{**dict(wear=.45, dust=.95), **k})


def gun45(M, tx, cy, tz, r=.306, parent='turret', y0=-.17, y1=.20, n='', bulge=True):
    """45 mm 20-K with its machine gun: the moving shield is part of a cylinder of radius r about the trunnion; the barrel reaches 1.37 m from there"""
    g = M.part('gun' + n, (tx, cy, tz), parent)
    with g.at((tx, cy, tz)):
        g.lathe([(r, y0), (r, y1)], 6, 'y', a0=math.radians(58), a1=math.radians(122), caps=False)
        for q, w in ((y0, 0), (y1, 1)): g.poly([(x, q, z) for x, z in circle(r, 6, a0=math.radians(-32), a1=math.radians(32))], flip=bool(w))
        with g.at((r - .016, 0, 0)): g.cyl(.10, 0, .05, 10, 'x', .012)
        with g.of(rivet=.05): g.box(r - .036, r + .02, -.27, -.13, -.09, .09)
        with g.at((r - .02, -.20, 0)): mg(g, .24, .017)
        with g.at((r - .03, .20, .05)): g.cyl(.035, 0, .06, 7, 'x')
        with g.of('dark'), g.fine(), g.at((r + .033, .20, .05), ry=90): g.poly([(x, y, 0) for x, y in circle(.024, 6)])
        with g.at((r - .02, 0, -.10)): g.box(0, .20, -.06, .06, -.05, .04)
    b = M.part('barrel' + n, (tx, cy, tz), 'gun' + n, recoil=.27)
    with b.at((tx, cy, tz)): barrel(b, [(r - .01, .070), (.38, .070), (.40, .060), (.82, .058), (.84, .046), (.95, .042), (1.37, .035)], .0225, 10)
    M.place('muzzle' + n, (tx + 1.37, cy, tz), 'gun' + n); M.place('muzzle_mg' + n, (tx + r + .22, cy - .20, tz), 'gun' + n)


def roof(t, z, hatch, sights, vent_at, open_=None, size=(.46, .33)):
    """two lids side by side, sights, ventilator. hatch: (x of the middle, y of either); open_: 'l' or 'r' leaves that lid standing open"""
    a, b = size[0] / 2, size[1] / 2; hx, hy = hatch
    with t.at((0, 0, z)):
        for s, k in ((1, 'l'), (-1, 'r')):
            o = rounded([(-a, -b), (a, -b), (a, b), (-a, b)], [0, 0, .09, .15] if s > 0 else [.15, .09, 0, 0], 2); o = [(x + hx, y + hy * s) for x, y in o]
            if k == open_:
                opening(t, [(hx + (x - hx) * .92, hy * s + (y - hy * s) * .92) for x, y in o])
                lid(t, o, hx - a, -100, .02)
            else: t.prism_flat(o, .018); t.handle(hx + a * .5, hy * s, rz=90)
            for y in (-.09, .09): t.hinge(hx - a - .02, hy * s + y, .08, .013, 90)
        for x, y in sights:
            with t.at((x, y, 0)): t.cyl(.055, 0, .10, 8); t.cyl(.038, .10, .17, 6)
        with t.at((*vent_at, 0)): vent(t, .10, .05)


def sides(t, places, half, zb, h):
    """vision slit and pistol port in both sides at (x, half width there, lean)"""
    x, y, lean = places
    for s in (1, -1):
        nr = (0, s, lean)
        with t.frame((x, s * y, zb + h * .55), (1, 0, 0), nr):
            t.box(-.07, .07, -.025, .025, 0, .022, False, .008)
            with t.of('dark'), t.drawn(): t.box(-.05, .05, -.007, .007, .022, .026)
        with t.frame((x, s * (y + lean * h * .2), zb + h * .33), (1, 0, 0), nr): t.disc(.045, .03, 8)


def cone_turret(M, cx, cy, zb, zr, low, up, bulge, hatch=(-.02, .19), rear_mg=True, open_=None, ring_r=.62, gun_z=None):
    """the conical turret of 1937. low, up: half outlines about the ring; bulge: (x, radius, half width) of the rounded front"""
    t = M.part('turret', (cx, cy, zb), 'hull'); h = zr - zb; bx, br, bw = bulge; gz = gun_z or zb + h * .535
    with t.at((cx, cy, 0)):
        mid = between(low, up, .94)
        with t.core(): t.loft([plan(low, zb), plan(low, zb + .02), plan(mid, zb + h * .94), plan(up, zr, .965)], (True, True))
        t.lathe([(ring_r, zb - .035), (ring_r, zb + .01)], 16, caps=False)
        with t.at((bx, 0, gz)), t.core(2):
            t.lathe([(0, -bw), (br * .40, -bw), (br * .72, -bw * .965), (br * .92, -bw * .85), (br, -bw * .65), (br, bw * .65), (br * .92, bw * .85), (br * .72, bw * .965), (br * .40, bw), (0, bw)], 12, 'y', a0=math.radians(-10), a1=math.radians(190))
        for s in (1, -1):
            a, b = low[3], up[3]; t.rivets((a[0], a[1] * s, zb + .05), (b[0], b[1] * s, zr - .04), (.25, s, .3), .06, .05)
        lean = (low[4][1] - up[4][1]) / h; sides(t, (-.10, (low[4][1] + up[4][1]) / 2, lean), None, zb, h)
        roof(t, zr, hatch, ((hatch[0] + .32, .27), (hatch[0] + .32, -.24)), (up[-1][0] * .62, 0), open_)
        for x, y in ((up[1][0] - .05, 0), (up[-1][0] + .10, 0)):
            with t.at((x, y, zr)): eye(t, .03)
        if rear_mg:
            k = .47; x = low[-1][0] + (up[-1][0] - low[-1][0]) * k
            with t.frame((x, 0, zb + h * k), (0, -1, 0), (-h, 0, up[-1][0] - low[-1][0])): t.disc(.13, .025, 10); t.dome(.085, .06, 8, 2, .02)
            with t.of('steel'), t.fine(): t.tube([(x - .06, 0, zb + h * k + .02), (x - .28, 0, zb + h * k + .05)], .016, 5)
            M.place('muzzle_mg_2', (cx + x - .28, cy, zb + h * k + .05), 'turret', math.pi)
    M.place('hatch_commander', (cx + hatch[0], cy + hatch[1] * (1 if open_ != 'r' else -1), zr + .01), 'turret')
    return t, gz


def cyl_turret(M, cx, cy, zb, zr, r, rear, rear_w, zn, open_=None, box=(.43, .54), rail=False, rear_mg=False):
    """the turret of 1933: a drum with a box behind it. rear: how far the box reaches behind the ring, rear_w: its half width at the end, zn: its floor"""
    t = M.part('turret', (cx, cy, zb), 'hull'); h = zr - zb; gz = zb + h * .565; n = 20
    with t.at((cx, cy, 0)):
        a = math.radians(108)                                         # where the box leaves the drum
        front = [(r * math.cos(i * a / 7), r * math.sin(i * a / 7)) for i in range(8)]; back = [(-rear * .92, rear_w + .05), (-rear, rear_w - .02)]
        half = front[1:] + back; ring = lambda z, drop=0: [(x, y, z - (drop if x < -r * .4 else 0)) for x, y, _ in [(r, 0, 0)] + plan(half, z)]
        with t.core():
            t.loft([ring(zn), ring(zr - .012, .02), [(x * .985, y * .985, z + .012) for x, y, z in ring(zr - .012, .02)]], (True, True))
            t.lathe([(r * .999, zb), (r * .999, zn + .01)], n, caps=False)
        with t.core(2), t.of(rivet=.10): t.box(r * .80, r * 1.075, -box[0], box[0], gz - box[1] * .47, gz + box[1] * .53)
        with t.at((r * .72, 0, gz)), t.core(2): t.lathe([(0, -box[0] * .85), (.27, -box[0] * .85), (.27, box[0] * .85), (0, box[0] * .85)], 10, 'y', a0=math.radians(10), a1=math.radians(170), smooth=False)
        sides(t, (.05, r * .997, 0), None, zb, h)
        for s in (1, -1): t.rivets((-r * .30, s * (r * .955 + .004), zb + .04 if zn <= zb else zn + .02), (-r * .30, s * (r * .955 + .004), zr - .04), (0, s, 0), .06, .04)
        roof(t, zr, (-r * .28, .19), ((r * .42, .27),), (r * .45, -.12), open_, (.44, .34))
        with t.at((-rear * .72, -.20, zr - .02)): t.cyl(.07, 0, .12, 8)
        with t.frame((-rear, 0, (zn + zr) / 2), (0, -1, 0), (-1, 0, 0)):
            if rear_mg: ball(t, .085, .13, .025, .22, 10)
            else: t.panel(-rear_w * .75, rear_w * .75, -h * .28, h * .28, .02); t.hinge(-rear_w * .6, h * .28, .1); t.hinge(rear_w * .6, h * .28, .1)
        if rail:                                                      # the aerial round the turret, on commanders' tanks
            z = zr + .06; p = [(math.cos(q) * r * 1.38, math.sin(q) * r * 1.38, z) for q in [math.radians(28 + 304 * i / 16) for i in range(17)]]
            with t.fine(): t.tube([(x - (.18 if x < -.1 else 0), y, z) for x, y, z in p], .02, 4)
            for q in (35, 80, 130, 180, 230, 280, 325):
                c, s = math.cos(math.radians(q)), math.sin(math.radians(q)); dx = -.18 if c * r * 1.38 < -.1 else 0
                with t.fine(): t.tube([(c * r * 1.38 + dx, s * r * 1.38, z), (c * r * 1.0 + dx * .9, s * r * (1.0 if abs(s) > .3 or c > 0 else .5), zr - .22)], .012, 3)
    M.place('hatch_commander', (cx - r * .28, cy + (.19 if open_ != 'r' else -.19), zr + .01), 'turret')
    return t, gz

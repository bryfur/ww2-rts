"""Motorcycles and staff cars of the French and the British.
Run: tools/assets/blender tools/assets/allies/cars.py [ReneGillet|NortonBig4|BsaM20|Traction|Snipe]

Norton Big 4, WD: 633 cc, one cylinder; the sidecar stands on the left and its wheel is driven          en.wikipedia (Norton Big 4)
  shape measured on photographs from the left and the right (Commons, '1941 Norton WD Big Four'); wheels 4.00-18 from memory, all else from them, +-4 cm
René Gillet G 1: 750 cc, two cylinders in V, sidecar on the right      after photographs of a model G of 1928 and an L of 1934 (Commons), +-6 cm
BSA M 20: 496 cc, one cylinder, 167 kg                                 en.wikipedia (BSA M20); after a photograph of WD machines (Commons), +-5 cm
Citroën 11 légère ('Traction Avant'): 4.45 x 1.67 x 1.52, wheelbase 2.91        en.wikipedia; after a photograph from in front, without the maker's sign
Humber Snipe, 1938: 4.445 long, wheelbase 2.90, 1.78 wide              en.wikipedia (Humber Snipe, Super Snipe); height 1.65 from memory; after a photograph of 1946
The men sit at the places seat_driver, seat_1 (behind him) and seat_2 (in the sidecar).
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from fit import *; from wheeled import tyre, arch; from trucks_fr import FRENCH; import british, mats, sheet


def body(m, rows, caps=(True, True), smooth=True):
    """rings of (y, z) at places x, from the stern forward; each ring anticlockwise as seen from in front"""
    m.loft([[(x, y, z) for y, z in ring] for x, ring in rows], caps, smooth)


def spoked(q, r, w, n=20, spokes=18, rim='paint'):
    """a wire wheel about its own origin"""
    t = w * .95
    with q.of('rubber'): q.lathe([(r - t, -w * .30), (r - t * .45, -w * .5), (r - .004, -w * .30), (r, 0), (r - .004, w * .30), (r - t * .45, w * .5), (r - t, w * .30)], n, 'y', caps=False)
    with q.of(rim): q.lathe([(r - t, w * .30), (r - t - .022, w * .22), (r - t - .022, -w * .22), (r - t, -w * .30)], n, 'y', caps=False); q.lathe([(.055, -.05), (.075, -.045), (.075, -.02), (.035, -.01), (.035, .045), (0, .055)], 9, 'y')
    with q.of('steel'), q.core(1):
        for i in range(spokes):
            a = TAU * i / spokes; b = a + (.42 if i % 2 else -.42); s = .04 if i % 4 < 2 else -.035; q.tube([(.055 * math.sin(b), s, .055 * math.cos(b)), ((r - t - .015) * math.sin(a), 0, (r - t - .015) * math.cos(a))], .0032, 3, False)
    with q.drawn(), q.of('black'):
        for i in range(n * 2):
            a = TAU * i / (n * 2); s, c = math.sin(a), math.cos(a); d = .010; rr = r + .004; q.poly([(rr * s + d * c, -w * .3, rr * c - d * s), (rr * s - d * c, -w * .3, rr * c + d * s), (rr * s - d * c, w * .3, rr * c + d * s), (rr * s + d * c, w * .3, rr * c - d * s)], flip=True)


def guard(m, x, z, r, a0, a1, w=.078, n=7):
    """a mudguard over a narrow wheel, crowned; closed, so that one may look under it"""
    o = [(-w, 0), (-w * .6, .028), (0, .038), (w * .6, .028), (w, 0), (w * .5, .014), (-w * .5, .014)]; rows = []
    for i in range(n + 1):
        a = math.radians(a0 + (a1 - a0) * i / n); rows.append([(x + (r + k) * math.cos(a), y, z + (r + k) * math.sin(a)) for y, k in o])
    m.loft(rows, (True, True))


def wing(m, path, y0, y1):
    """a car's rounded wing along a path of (x, z) from its nose over the wheel to the rear, closed; it hangs over the wheel outside"""
    w = y1 - y0; o = [(0, -.01), (0, .035), (.30, .080), (.65, .085), (.90, .045), (1, -.03), (.985, -.075), (.95, -.075), (.90, -.01)]; rows = []
    for i, (x, z) in enumerate(path):
        (xa, za), (xb, zb) = path[max(i - 1, 0)], path[min(i + 1, len(path) - 1)]; d = math.hypot(xb - xa, zb - za); nx, nz = (zb - za) / d, -(xb - xa) / d
        k = max(.30, 1 - .7 * max(0, i - 8) / 3) if len(path) > 9 else 1                         # flat where it is the running board
        rows.append([(x + nx * h * k, y0 + w * t, z + nz * h * k) for t, h in o])
    m.loft(rows, (True, True))


def spare(m, r):
    """a wheel hung on the stern, its axle along x"""
    t = r * .71
    with m.of('rubber'), m.core(2): m.lathe([(t, -.05), (r - .045, -.05), (r, -.02), (r, .02), (r - .045, .05), (t, .05)], 16, 'x', caps=False)
    m.lathe([(0, -.03), (.05, -.03), (t * .92, -.01), (t, -.05)], 16, 'x', caps=False); m.lathe([(t, .0), (0, .02)], 16, 'x', caps=False)


class Bike(Model):
    """its far wheels are rings one looks through, not discs"""
    def far_wheel(self, m, n, level=1):
        q = [p - m.origin for p in m.v]; r = max(math.hypot(p.x, p.z) for p in q); w = Mesh(m.name)
        with w.at(m.origin), w.of('rubber'): w.lathe([(r * .74, -.022), (r, -.030), (r, .030), (r * .74, .022), (r * .74, -.022)] if level == 1 else [(r * .70, 0), (r, -.02), (r, .02), (r * .70, 0)] if level == 2 else [(r, -.03), (r, .03)], {1: 12, 2: 9, 3: 6}[level], 'y', caps=False)
        return Mesh.moved(w, m.origin)


def machine(M, wb, r, engine, side=0, solo=False, tank=(.115, .19)):
    """the motorcycle. The saddle is at x 0; side: +1 or -1 where a sidecar stands, 0: none"""
    m = M.part('hull'); f, b = wb * .685, -wb * .315; free = -side or -1                 # the side one can see the engine from
    q = M.part('wheel_l1', (f, 0, r))
    with q.at((f, 0, r)): spoked(q, r, .10)
    M.same('wheel_l2', 'wheel_l1', (b, 0, r))
    with m.last(): m.box(b + .1, f - .25, -.09, .09, .28, .80); m.box(-.35, .16, -.13, .13, .78, .86, False)
    with m.core(2):
        guard(m, f, r, r + .045, 18, 176); guard(m, b, r, r + .045, 25, 192)
    head = (f - .33, 0, .90)
    for s in (1, -1):                                                    # girder fork with its spring, the bars
        with m.core(2): m.tube([(f, s * .075, r), (f - .15, s * .075, .74), (f - .285, s * .05, .97)], .014, 5, False)
        m.tube([(f - .02, s * .078, r + .03), (f - .25, s * .075, .66), (f - .15, s * .075, .74)], .010, 4, False)
        with m.of('steel'): m.tube([(f - .30, 0, 1.0), (f - .30, s * .13, 1.03), (f - .40, s * .30, 1.03), (f - .52, s * .37, .99)], .011, 5)
        with m.of('rubber'): m.tube([(f - .42, s * .318, 1.022), (f - .53, s * .376, .987)], .018, 6)
        with m.fine(), m.of('steel'): m.tube([(f - .39, s * .29, 1.03), (f - .42, s * .36, 1.035), (f - .52, s * .43, 1.0)], .005, 3)
    with m.of('steel'), m.at((f - .215, 0, .80), ry=-16): m.lathe([(p, .0 + i * .012) for i, p in enumerate([.030, .018] * 7)], 7, caps=False)
    with m.at((f - .13, 0, .885)): m.lathe([(.02, -.13), (.075, -.09), (.088, -.01), (.088, .0)], 10, 'x'); m.lamp(.088, .01)
    # Frame
    m.tube([head, (.40, 0, .27), (-.12, 0, .245)], .016, 5); m.tube([head, (.02, 0, .70), (-.05, 0, .30)], .016, 5)
    for s in (1, -1):
        with m.core(2): m.tube([(.0, s * .04, .66), (b, s * .085, r)], .011, 4, False); m.tube([(-.08, s * .05, .27), (b, s * .085, r)], .011, 4, False)
        m.tube([(b, s * .085, r), (b - .14, s * .09, .74), (.0, s * .06, .72)], .009, 4, False)
    # Tank: a drop, blunt in front
    w, h = tank; z0 = .665
    ring = lambda k, zt, zb: [(w * k * a, zb + (zt - zb) * c) for a, c in ((.55, 0), (1, .22), (1, .62), (.70, .92), (.0, 1.0), (-.70, .92), (-1, .62), (-1, .22), (-.55, 0))]
    with m.core(2): body(m, [(.10, ring(.42, z0 + h * .62, z0 + .02)), (.22, ring(.72, z0 + h * .86, z0)), (.42, ring(1, z0 + h, z0)), (f - .44, ring(.96, z0 + h * 1.02, z0 + .02)), (f - .36, ring(.62, z0 + h * .92, z0 + .06))])
    for s in (1, -1):
        with m.of('rubber'), m.frame((.34, s * w * .965, z0 + h * .40), (1, 0, 0), (0, s, 0)): m.disc(.062, .012, 10, .004)
    with m.at((.46, 0, z0 + h)), m.of('steel'), m.fine(): m.disc(.03, .018, 8, .004)
    # Saddle and what is behind it
    with m.of('leather'):
        with m.core(2): m.hexa([(.17, -.035, .80), (.17, .035, .80), (-.10, .125, .79), (-.16, .08, .79), (-.16, -.08, .79), (-.10, -.125, .79)][::1], [(.17, -.030, .835), (.17, .030, .835), (-.09, .115, .845), (-.155, .075, .865), (-.155, -.075, .865), (-.09, -.115, .845)])
    with m.of('steel'):
        for s in (1, -1):
            with m.at((-.10, s * .075, .69)): m.lathe([(p, i * .013) for i, p in enumerate([.026, .016] * 4)], 6, caps=False)
    if not solo:
        with m.of('leather'), m.core(2): m.box(b - .14, b + .15, -.10, .10, .80, .865, False, .02)
        with m.fine(), m.of('steel'): m.tube([(b + .19, -.10, .82), (b + .19, -.09, .95), (b + .19, .09, .95), (b + .19, .10, .82)], .009, 4)
    # Engine, gearbox, exhaust
    with m.of('steel'):
        with m.at((.33, 0, .36)):
            with m.core(2): m.lathe([(.10, -.09), (.135, -.06), (.135, .05), (.09, .085), (0, .09)], 12, 'y')
        with m.at((.08, 0, .33)): m.lathe([(.06, -.10), (.085, -.07), (.085, .06), (0, .075)], 9, 'y')
        m.prism([(.05, .27), (.33, .24), (.45, .32), (.36, .46), (.06, .42)], *sorted((free * .085, free * .115)))
        for a in ((-24, 24) if engine == 'twin' else (0,)):
            top = .24 if engine == 'twin' else .28
            with m.at((.33, 0, .36), ry=a):
                with m.core(2): m.lathe([(.052, .08), (.052, top - .10), (.082, top - .10), (.082, top + .02), (.05, top + .045), (0, top + .05)], 9)
                with m.of('dark'), m.drawn(): [m.lathe([(.0835, top - .09 + .02 * i), (.0835, top - .08 + .02 * i)], 9, caps=False) for i in range(6)]
        with m.at((.18, free * .07, .55)): m.lathe([(.035, -.05), (.035, .03), (.02, .06), (0, .06)], 7)
    for a in ((.40, .27) if engine == 'twin' else (.40,)): pipe(m, [(a, free * .06, .53), (a + .10, free * .11, .46), (a + .06, free * .13, .27), (.18, free * .15, .20)], .019, 5, False, 'steel')
    with m.of('steel'): m.tube([(.18, free * .15, .20), (.06, free * .155, .205), (.02, free * .155, .21), (b - .02, free * .155, .245), (b - .08, free * .155, .25), (b - .32, free * .155, .26)], [.020, .020, .040, .040, .020, .018], 7)
    for s in (1, -1):
        with m.of('rubber'): m.box(.16, .24, *sorted((s * .14, s * .26)), .26, .285)
    m.tube([(.20, -.24, .272), (.20, .24, .272)], .010, 4)
    m.box(-.10, .05, *sorted((free * .05, free * .14)), .42, .60); m.box(-.12, .05, *sorted((-free * .05, -free * .13)), .43, .60)
    with m.at((b, -free * .10, r)), m.of('dark'): m.lathe([(.07, -.01), (.10, 0), (.07, .01)], 10, 'y')
    with m.of('black'), m.at((b - r - .05, 0, r + .17), ry=-12): m.box(-.012, .0, -.085, .085, -.06, .07, True)
    with m.of('red'), m.fine(), m.at((b - r - .075, 0, r + .27)): m.box(-.02, .02, -.022, .022, -.02, .02)
    M.place('seat_driver', (0, 0, .86)); M.place('seat_1', (b, 0, .87)); M.place('exhaust', (b - .32, free * .155, .26), turn=math.pi)
    M.flags = {'aside': 1}; M.most = {('hull', 1): 1100, ('hull', 2): 330, ('hull', 3): 70}
    return m, f, b


def rug(m, x, y, z, w, r=.075): tarp(m, x, y, w, r, 'y', 2, z=z)


def bsa(M):
    m, f, b = machine(M, 1.37, .33, 'single', 0, True, (.12, .20))
    with m.of('canvas'), m.both():                                       # panniers of webbing on their frames, a rolled cape over them
        with m.core(2): m.hexa([(b - .26, .11, .36), (b + .08, .11, .36), (b + .08, .23, .37), (b - .26, .23, .37)], [(b - .27, .11, .71), (b + .09, .11, .71), (b + .09, .245, .68), (b - .27, .245, .68)])
        with m.drawn(), m.of('leather'):
            for x in (b - .17, b - .01): m.poly([(x - .012, .247, .42), (x + .012, .247, .42), (x + .012, .247, .69), (x - .012, .247, .69)], flip=True)
    m.box(b - .24, b + .10, -.11, .11, .755, .77); rug(m, b - .07, 0, .77, .46, .085)


def side_frame(m, s, y, x0, x1, yw, xw, r):
    """what carries a sidecar: two bars from the machine under the body, one to its wheel, struts"""
    for x in (x0, x1): m.tube([(x, s * .06, .30), (x, s * (y + .20), .30)], .017, 5)
    with m.core(2): m.tube([(xw, s * .10, .31), (xw, s * (yw - .02), r)], .02, 5)
    for o in (-.20, .20): m.tube([(x1 + .15, s * (y + o), .31), (x0 - .25, s * (y + o), .31)], .016, 5)
    m.tube([(.05, s * .05, .66), (x0 + .10, s * (y - .20), .33)], .012, 4); m.tube([(.58, s * .03, .70), (x1, s * (y - .20), .33)], .012, 4)


def norton(M):
    m, f, b = machine(M, 1.46, .335, 'single', 1, False, (.115, .20)); r = .335; y, yw, xw, h = .66, 1.10, -.28, .255
    M.same('wheel_l3', 'wheel_l1', (xw, yw, r)); side_frame(m, 1, y, -.35, .62, yw, xw, r)
    X = lambda a: xw + a
    side = [(1.22, .58), (1.14, .46), (.40, .40), (-.42, .40), (-.42, .60), (.36, .60), (.95, 1.10)]
    with m.last(): m.prism([(X(a), z) for a, z in side], y - h, y + h)
    with m.core(2):
        for s in (1, -1): m.poly([(X(a), y + s * h, z) for a, z in side], flip=s < 0)
        P = [(X(a), z) for a, z in side]
        for i, c in ((0, 'paint'), (1, 'dark'), (2, 'dark'), (3, 'paint'), (4, 'dark'), (5, 'canvas'), (6, 'paint')):
            (xa, za), (xb, zb) = P[i], P[(i + 1) % 7]
            with m.of(c): m.quad((xa, y - h, za), (xb, y - h, zb), (xb, y + h, zb), (xa, y + h, za))
    with m.of('canvas'), m.drawn():
        for s in (1, -1): m.poly([(X(a), y + s * (h + .006), z) for a, z in ((.93, 1.08), (.98, .99), (.80, .57), (.42, .57))], flip=s < 0)       # its cover is buttoned down over the sides
    m.tube([(X(1.24), y - h, .56), (X(.95), y - h, 1.12), (X(.95), y + h, 1.12), (X(1.24), y + h, .56)], .012, 5)
    m.tube([(X(.90), y + .05, 1.02), (X(.52), y + .05, 1.20)], .012, 5)
    with m.of('rubber'): m.tube([(X(.60), y + .05, 1.163), (X(.51), y + .05, 1.205)], .019, 6)
    with m.of('leather'):                                                # the bucket seat
        with m.core(2): m.hexa([(X(.02), y - .20, .60), (X(.34), y - .18, .60), (X(.34), y + .18, .60), (X(.02), y + .20, .60)], [(X(.04), y - .20, .72), (X(.36), y - .18, .70), (X(.36), y + .18, .70), (X(.04), y + .20, .72)]); m.hexa([(X(-.06), y - .21, .62), (X(.06), y - .21, .66), (X(.06), y + .21, .66), (X(-.06), y + .21, .62)], [(X(-.16), y - .17, 1.0), (X(-.09), y - .17, 1.02), (X(-.09), y + .17, 1.02), (X(-.16), y + .17, 1.0)])
    with m.core(2): m.box(X(-.44), X(-.17), y - .24, y + .24, .60, .92, False, .01)                              # the box for ammunition, the spare wheel behind it
    for s in (-.18, .18): m.tube([(X(-.41), y + s, .92), (X(-.39), y + s, .985), (X(-.21), y + s, .985), (X(-.19), y + s, .92)], .010, 4)
    with m.at((X(-.52), y, .73)): spare(m, .33)
    with m.core(2), m.at((0, yw, 0)): guard(m, xw, r, r + .05, -8, 188, .085, 8)
    m.tube([(xw + r + .08, yw + .09, .30), (xw, yw + .10, r), (xw - r - .08, yw + .09, .36)], .013, 5)
    M.place('seat_2', (X(.18), y, .72))


def gillet(M):
    m, f, b = machine(M, 1.50, .345, 'twin', -1, False, (.105, .19)); r = .345; y, yw, xw = .68, 1.12, -.30
    M.same('wheel_r3', 'wheel_l1', (xw, -yw, r), math.pi); side_frame(m, -1, y, -.40, .55, yw, xw, r)
    ring = lambda w, z0, z1: [(-y + w * a, z0 + (z1 - z0) * c) for a, c in ((.45, 0), (.80, .10), (1, .60), (.95, .94), (.55, 1), (-.55, 1), (-.95, .94), (-1, .60), (-.80, .10), (-.45, 0))]
    rows = [(-.84, ring(.16, .54, .74)), (-.60, ring(.25, .38, .82)), (-.05, ring(.27, .34, .82)), (.42, ring(.25, .36, .86)), (.80, ring(.17, .45, .78)), (1.00, ring(.06, .60, .72))]
    with m.core(2): body(m, rows)
    with m.last(): m.hexa([(-.8, -y - .24, .38), (.55, -y - .25, .36), (.55, -y + .25, .36), (-.8, -y + .24, .38)], [(-.8, -y - .24, .82), (.98, -y - .08, .74), (.98, -y + .08, .74), (-.8, -y + .24, .82)], False)
    with m.at((0, -y, 0)):
        with m.of('dark'): m.poly([(-.42, -.19, .826), (.20, -.20, .842), (.20, .20, .842), (-.42, .19, .826)])
        with m.of('leather'):
            m.tube([(-.44, -.20, .83), (.21, -.215, .848), (.25, 0, .855), (.21, .215, .848), (-.44, .20, .83)], .020, 5)
            with m.core(2): m.hexa([(-.52, -.20, .78), (-.42, -.20, .78), (-.42, .20, .78), (-.52, .20, .78)], [(-.60, -.18, 1.02), (-.53, -.18, 1.03), (-.53, .18, 1.03), (-.60, .18, 1.02)])
        with m.of('steel'): m.tube([(.24, -.20, .84), (.20, -.17, 1.0), (.20, .17, 1.0), (.24, .20, .84)], .008, 4)
        with m.of('glass'): m.poly([(.238, -.19, .85), (.238, .19, .85), (.202, .165, .99), (.202, -.165, .99)]); m.poly([(.234, .19, .85), (.234, -.19, .85), (.198, -.165, .99), (.198, .165, .99)])
        with m.at((-.93, 0, .70)): spare(m, .345)
        tarp(m, .60, 0, .34, .06, 'y', z=.80)
    with m.core(2), m.at((0, -yw, 0)): guard(m, xw, r, r + .05, -5, 185, .085, 8)
    with m.of('leather'): m.box(b - .24, b + .06, .12, .22, .42, .70, True, .01)
    with m.frame((f + .09, 0, 2 * r + .07), (1, 0, -.22), (.22, 0, 1)), m.of('white'), m.fine(): m.box(-.11, .11, -.004, .004, 0, .075)
    M.place('seat_2', (-.22, -y, .56))


# ---- Saloons ---------------------------------------------------------------------------------------------------------------------------
def saloon(M, c):
    m = M.part('hull'); R, XF, XR, T = c['r'], c['xf'], c['xr'], c['track']
    half = lambda w0, w, zs, zb, zt, k: [(w0, zs), (w, zs + (zb - zs) * .45), (w, zb), (w * k, zt), (0, zt + .02), (-w * k, zt), (-w, zb), (-w, zs + (zb - zs) * .45), (-w0, zs)]
    with m.core(2): body(m, [(x, half(*q)) for x, q in c['body']])
    B = c['roof']                                                        # plan at the belt, under the edge of the roof, on it, at its top: (front, back, half width, z, radius of the corners)
    rings = [[(x, y, z) for x, y in rounded([(f, -w), (f, w), (a, w), (a, -w)], [rr, rr, rr * 1.6, rr * 1.6], 3)] for f, a, w, z, rr in B]
    with m.core(2): m.loft(rings, (False, True))
    with m.last(): (f0, a0, w0, z0, _), (f1, a1, w1, z1, _) = B[0], B[2]; m.hexa([(f0, -w0, z0), (f0, w0, z0), (a0, w0, z0), (a0, -w0, z0)], [(f1, -w1, z1), (f1, w1, z1), (a1, w1, z1), (a1, -w1, z1)], False)
    with m.last(): x0, x1, w = c['body'][0][0], c['body'][-1][0], c['body'][2][1][1]; m.box(x0, x1, -w, w, c['body'][2][1][2], c['body'][2][1][3], False)
    m.mark('body')
    (f0, a0, w0, z0, r0), (f1, a1, w1, z1, r1) = B[0], B[1]; at = lambda x, t, s, o=.010: (x, s * (w0 + (w1 - w0) * t + o), z0 + (z1 - z0) * t)
    with m.drawn():
        for s in (1, -1):
            for x0, x1, x2, x3 in c['windows']:                          # foot from x0 to x1, top from x2 to x3
                o = [at(x0, .14, s), at(x1, .14, s), at(x3, .88, s), at(x2, .88, s)]
                with m.of('glass'): m.poly(o, flip=s < 0)
            with m.of('dark'):
                w0_, w_, zs, zb, *_ = c['body'][2][1]; q = [(w0_, zs), (w_, zs + (zb - zs) * .45), (w_, zb)]
                for x in c['doors']:
                    for (ya, za), (yb, zb_) in zip(q, q[1:]): m.poly([(x - .005, s * (ya + .008), za), (x + .005, s * (ya + .008), za), (x + .005, s * (yb + .008), zb_), (x - .005, s * (yb + .008), zb_)], flip=s > 0)
        with m.of('glass'):
            P = lambda t, y, x0, x1, o: (x0 + (x1 - x0) * t + o, y, z0 + (z1 - z0) * t); g0, g1 = w0 - r0 * .8, w1 - r1 * .8
            for a, b in ((-1, -.02), (.02, 1)) if c.get('split') else ((-1, 1),): m.poly([P(.14, a * g0, f0, f1, .010), P(.14, b * g0, f0, f1, .010), P(.90, b * g1, f0, f1, .010), P(.90, a * g1, f0, f1, .010)])
            m.poly([P(.35, w0 * .45, a0, a1, -.010), P(.35, -w0 * .45, a0, a1, -.010), P(.85, -w1 * .45, a0, a1, -.010), P(.85, w1 * .45, a0, a1, -.010)])
    with m.fine(), m.of('steel'):
        for s in (1, -1):
            for x in c['handles']: m.box(x, x + .11, *sorted((s * (w0 + .02), s * (w0 + .055))), z0 - .10, z0 - .08)
    # The radiator
    x, w, za, zb = c['grille']
    o = rounded([(-w * .82, za), (w * .82, za), (w, zb), (-w, zb)], [.05, .05, .11, .11], 3)
    with m.frame((x, 0, 0), (0, 1, 0), (1, 0, 0)):                       # its y points up
        with m.core(2): a = m.add([(p, q, -.10) for p, q in o]); b = m.add([(p, q, .03) for p, q in o]); [m.face([a[i], a[(i + 1) % len(o)], b[(i + 1) % len(o)], b[i]]) for i in range(len(o))]; m.face(b)
        with m.of('dark'): m.poly([(p * .88, za + (q - za) * .92 + (zb - za) * .04, .034) for p, q in o])
        with m.drawn(), m.of('steel'):
            for i in range(9): y = (i - 4) * w * .19; m.poly([(y - .006, za + .06, .040), (y + .006, za + .06, .040), (y + .006, zb - .07, .040), (y - .006, zb - .07, .040)])
    with m.both():                                                       # wings, running board, lamps, bumpers
        o = lambda x, a0, a1, n, r: [(x + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), R + .02 + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
        with m.core(2):
            wing(m, o(XF, -14, 150, 8, R + .085) + [(XF - .58, .56), (XF - .76, .42), (XF - .96, .37), (XR + R + .16, .37)], c['wing'], T + .13); wing(m, o(XR, 8, 190, 8, R + .075), c['wing'] + .08, T + .115)
    headlamp(m, c['lamp'][0], c['lamp'][1], c['lamp'][2], .105, (c['lamp'][0] - .10, c['lamp'][1] - .06, c['lamp'][2] - .16)); headlamp(m, c['lamp'][0], -c['lamp'][1], c['lamp'][2], .105, (c['lamp'][0] - .10, -c['lamp'][1] + .06, c['lamp'][2] - .16))
    for x, s in ((c['nose'], 1), (c['tail'], -1)):
        with m.core(2): m.hexa([(x - s * .10, -T - .08, .40), (x, -T * .5, .40), (x, T * .5, .40), (x - s * .10, T + .08, .40), (x - s * .13, T + .08, .40), (x - s * .03, T * .5, .40), (x - s * .03, -T * .5, .40), (x - s * .13, -T - .08, .40)][::s], [(x - s * .10, -T - .08, .48), (x, -T * .5, .48), (x, T * .5, .48), (x - s * .10, T + .08, .48), (x - s * .13, T + .08, .48), (x - s * .03, T * .5, .48), (x - s * .03, -T * .5, .48), (x - s * .13, -T - .08, .48)][::s])
        for y in (.32, -.32): m.box(*sorted((x - s * .03, x - s * .34)), y - .02, y + .02, .41, .46)
        with m.frame((x + s * .004, 0 if s > 0 else .12, .46), (0, s, 0), (s, 0, 0)), m.of(c['plate']): m.box(-.21, .21, -.055, .055, 0, .010)
    m.box(XR - .4, XF + .3, -.32, .32, .24, .36); m.tube([(XF, -T + .05, R), (XF, T - .05, R)], .03, 5); m.tube([(XR, -T + .05, R), (XR, T - .05, R)], .035, 5)
    pipe(m, [(.4, -.30, .27), (c['tail'] + .15, -.40, .27)], .024, 6)
    if c.get('spare'):
        x, z = c['spare']
        with m.at((x, 0, z), ry=c.get('leans', 0)): m.lathe([(0, -.05), (R * .55, -.045), (R * .92, -.03), (R * .96, .02), (R * .96, .10)], 16, 'x', caps=False)
    with m.fine(), m.of('steel'):
        for s in (1, -1): m.tube([(f0 + .02, s * .10, z0 + .02), (f1 + .06, s * .30, z0 + .20)], .006, 3)
    from gear import wheels
    wheels(M, lambda q: tyre(q, R, c['tyre'], .62, 16, disc='dish', bolts=5), [(1, XF, R), (2, XR, R)], T)
    d = c['drive']
    M.place('seat_driver', (c['seats'][0], d * .33, .66)); M.place('seat_1', (c['seats'][0], -d * .33, .66)); M.place('seat_2', (c['seats'][1], .32, .68)); M.place('seat_3', (c['seats'][1], -.32, .68))
    M.place('smoke', (XF - .2, 0, 1.0)); M.place('exhaust', (c['tail'] + .15, -.40, .27), turn=math.pi); M.place('hitch', (c['tail'], 0, .42), turn=math.pi)
    M.most = {('hull', 1): 1500, ('hull', 2): 420, ('hull', 3): 74}


# (x, (half width at the sill, half width, sill, shoulder, top, how much narrower the top is))
TRACTION = dict(r=.345, tyre=.165, xf=1.49, xr=-1.42, track=.67, drive=1, plate='white', nose=2.17, tail=-2.24, wing=.38,
    body=[(-2.10, (.40, .46, .42, .62, .70, .80)), (-1.84, (.54, .64, .34, .94, 1.02, .93)), (-1.20, (.62, .71, .30, .98, 1.02, .92)), (.52, (.62, .71, .30, .98, 1.02, .92)), (.74, (.50, .56, .34, .94, 1.04, .70)), (1.40, (.34, .37, .40, .86, .99, .62)), (1.80, (.24, .27, .44, .80, .95, .62))],
    roof=[(.66, -1.74, .665, 1.00, .16), (.36, -1.50, .555, 1.37, .17), (.24, -1.36, .47, 1.475, .17), (-.05, -1.05, .28, 1.52, .15)],
    windows=[(.50, -.10, .25, -.10), (-.18, -.80, -.18, -.80), (-.88, -1.38, -.88, -1.24)], doors=(.52, -.14, -.92), handles=(-.02, -.30), grille=(1.80, .25, .44, .97), lamp=(1.72, .44, .80), spare=(-2.02, .74), leans=22, seats=(-.10, -.92))
SNIPE = dict(r=.365, tyre=.17, xf=1.52, xr=-1.38, track=.70, drive=-1, plate='black', nose=2.20, tail=-2.24, wing=.42,
    body=[(-2.12, (.46, .54, .44, .66, .78, .80)), (-1.88, (.58, .69, .40, 1.02, 1.10, .93)), (-1.20, (.66, .75, .38, 1.06, 1.10, .93)), (.46, (.66, .75, .38, 1.06, 1.10, .93)), (.66, (.52, .58, .42, 1.02, 1.12, .68)), (1.40, (.32, .35, .48, .94, 1.09, .60)), (1.78, (.22, .25, .52, .90, 1.06, .60))],
    roof=[(.58, -1.80, .705, 1.08, .15), (.36, -1.64, .605, 1.48, .16), (.24, -1.50, .52, 1.60, .17), (-.05, -1.15, .30, 1.65, .15)],
    windows=[(.44, -.14, .27, -.14), (-.22, -.84, -.22, -.84), (-.94, -1.46, -.94, -1.38)], doors=(.46, -.18, -.90), handles=(-.06, -.34), grille=(1.80, .20, .50, 1.10), lamp=(1.72, .43, .88), seats=(-.12, -.98))


def make(kind='ReneGillet'):
    khaki = lambda seed, n=1.0: british.paint(seed, n, mud_top=.55)
    bikes = {'NortonBig4': norton, 'BsaM20': bsa, 'ReneGillet': gillet}
    paint = {'NortonBig4': lambda: mats.paint(british.KHAKI, wear=.4, dust=.6, mud_top=.5), 'BsaM20': lambda: mats.paint(british.KHAKI, wear=.4, dust=.6, mud_top=.5), 'ReneGillet': lambda: mats.paint(FRENCH, wear=.4, dust=.6, mud_top=.5),
             'Traction': lambda: mats.paint(FRENCH, wear=.25, dust=.55, mud_top=.6), 'Snipe': lambda: khaki(151.0, 1.4)}[kind]()
    M = (Bike if kind in bikes else Model)(kind, mats.common({'paint': paint}))
    bikes[kind](M) if kind in bikes else saloon(M, TRACTION if kind == 'Traction' else SNIPE)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    a = [a for a in sheet.args() if a and a[0] != '-']; k = a[0] if a else 'ReneGillet'
    sheet.done(make(k), 5.0 if k in ('Traction', 'Snipe') else 3.0)

"""Things many vehicles have: barrels, hatches, lamps, boxes, hooks, machine guns, exhausts. All in the frame of the plate they sit on."""
from kit import *


def barrel(b, profile, bore, n=10, far=None):
    """a gun barrel along x from its own origin: (x, radius)... from the breech to the muzzle"""
    b.lathe([(r, x) for x, r in profile], n, 'x', caps=False)
    x, r = profile[-1]
    b.lathe([(r, x), (bore, x + .001), (bore, x - .02)], n, 'x', caps=False)
    with b.of('dark'), b.fine(): b.lathe([(bore, x - .015), (0, x - .014)], 6, 'x', caps=False)
    a = far or profile[0]
    b.far_tube((a[0], 0, 0), (x, 0, 0), a[1], r)


def mg(m, length=.45, r=.014, jacket=.0):
    """a machine gun's barrel along x"""
    with m.of('steel'), m.fine():
        if jacket: m.tube([(0, 0, 0), (length * .7, 0, 0)], jacket, 6)
        m.tube([(0, 0, 0), (length, 0, 0)], r, 5)


def ball(m, r=.10, collar=.15, t=.03, length=.35, n=12):
    """a machine gun in a ball, looking out along z of the plate"""
    m.disc(collar, t, n); m.dome(r, r * .7, n, 3, t * .6)
    with m.at((0, 0, r * .6), ry=-90): mg(m, length)


def box(m, x0, x1, y0, y1, h, straps=2, along='x', core=2):
    """a stowage box with straps"""
    with m.core(core): m.box(x0, x1, y0, y1, -.002, h, False, .006)
    with m.fine():
        for i in range(straps):
            a = x0 + (x1 - x0) * (i + 1) / (straps + 1) if along == 'x' else y0 + (y1 - y0) * (i + 1) / (straps + 1); w = .014
            if along == 'x': m.hexa([(a - w, y0 - .006, 0), (a + w, y0 - .006, 0), (a + w, y1 + .006, 0), (a - w, y1 + .006, 0)], [(a - w, y0 + .001, h + .006), (a + w, y0 + .001, h + .006), (a + w, y1 - .001, h + .006), (a - w, y1 - .001, h + .006)], False)
            else: m.hexa([(x0 - .006, a - w, 0), (x1 + .006, a - w, 0), (x1 + .006, a + w, 0), (x0 - .006, a + w, 0)], [(x0 + .001, a - w, h + .006), (x1 - .001, a - w, h + .006), (x1 - .001, a + w, h + .006), (x0 + .001, a + w, h + .006)], False)


def hook(m, s=1.0):
    """a towing hook on its plate, opening along x"""
    m.panel(-.08 * s, .08 * s, -.06 * s, .06 * s, .018)
    with m.fine(): m.tube([(-.05 * s, 0, 0), (-.05 * s, 0, .07 * s), (.03 * s, 0, .09 * s), (.06 * s, 0, .05 * s)], .016 * s, 4, False)


def headlamp(m, x, y, z, r=.10, foot=None):
    """a lamp with its stalk; foot: where it stands on the hull"""
    with m.at((x, y, z)): m.lamp(r, r * 1.2)
    if foot:
        with m.fine(): m.tube([(x - r * .5, y, z - r * .7), foot], .014, 4)


def round_hatch(m, r, t=.03, n=16, hinge=180, dome=0.0):
    """a round lid; hinge: at which side, degrees"""
    if dome: m.dome(r, dome, n, 3)
    else: m.lathe([(r, -.002), (r, t * .6), (r - .015, t), (0, t)], n)
    a = math.radians(hinge)
    with m.at((math.cos(a) * r, math.sin(a) * r, 0), rz=hinge + 90): m.hinge(0, 0, .16, .018)
    with m.at((0, 0, t + dome * .97)): m.handle(-math.cos(a) * r * .6, -math.sin(a) * r * .6, rz=hinge + 90)


def periscope(m, h=.13, r=.06):
    """a fixed periscope head looking along x"""
    m.box(-r, r, -r * .8, r * .8, 0, h, False, .012)
    with m.of('glass'), m.drawn(): m.quad((r + .002, -r * .55, h * .45), (r + .002, r * .55, h * .45), (r - .006, r * .5, h * .88), (r - .006, -r * .5, h * .88))


def vent(m, r=.11, h=.05):
    m.cyl(r * .75, 0, h * .6, 8)
    with m.at((0, 0, h * .5)): m.dome(r, h, 12, 2)


def eye(m, r=.035, t=.012):
    """a lifting eye standing on the plate"""
    with m.fine(): m.tube([(-r, 0, 0), (-r * .9, 0, r * 1.2), (0, 0, r * 2), (r * .9, 0, r * 1.2), (r, 0, 0)], t, 4, False)


def exhaust(m, r, x0, x1, n=9):
    """a silencer along x"""
    with m.of('rust'):
        m.cyl(r, x0, x1, n, 'x', r * .25)


def fender(m, line, y0, y1, t=.012, lip=.03, core=3, under=True):
    """a mudguard: a line of (x, z) from front to rear, on the left"""
    for (x0, z0), (x1, z1) in zip(line, line[1:]):
        with m.core(core): m.quad((x1, y0, z1), (x0, y0, z0), (x0, y1, z0), (x1, y1, z1))
        if under: m.quad((x0, y0, z0 - t), (x1, y0, z1 - t), (x1, y1, z1 - t), (x0, y1, z0 - t))
        if lip: m.quad((x1, y1, z1 - lip), (x1, y1, z1), (x0, y1, z0), (x0, y1, z0 - lip))
    (x, z), (u, v) = line[0], line[-1]
    m.quad((x, y0, z - t), (x, y1, z - t), (x, y1, z), (x, y0, z)); m.quad((u, y1, v - t), (u, y0, v - t), (u, y0, v), (u, y1, v))


def plan(half, z, k=1.0):
    """a ring from its left half (front to rear), mirrored"""
    return [(x * k, y * k, z) for x, y in half] + [(x * k, -y * k, z) for x, y in half[::-1]]


def between(a, b, t): return [tuple(p + (q - p) * t for p, q in zip(u, v)) for u, v in zip(a, b)]


# What crews carry on the outside
def tarp(m, x, y, length, r=.09, along='x', straps=2, mat='canvas', z=0.0):
    """a rolled tarpaulin or blanket lying on the plate, a little uneven, tied with straps"""
    with m.at((x, y, z + r * .9), rz=0 if along == 'x' else 90):
        with m.of(mat), m.core(2):
            a = length / 2; m.lathe([(r * .55, -a), (r * .96, -a + .02), (r * 1.04, -a * .4), (r * .95, 0), (r * 1.05, a * .5), (r * .97, a - .02), (r * .55, a)], 8, 'x')
        with m.of('leather'), m.fine():
            for i in range(straps):
                h = -a + length * (i + .5) / straps; m.lathe([(r * 1.09, h - .015), (r * 1.09, h + .015)], 8, 'x', caps=False)


def sheet_over(m, x0, x1, y0, y1, h, mat='canvas', seed=0):
    """a folded cover thrown over something flat"""
    n = 4; f = lambda i, j: h * (.75 + .25 * math.sin(i * 2.1 + seed) * math.cos(j * 1.7 + seed * 2))
    with m.of(mat):
        g = [[(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * j / 2, f(i, j)) for j in range(3)] for i in range(n + 1)]; q = [m.add(r) for r in g]
        for i in range(n):
            for j in range(2): m.face([q[i][j], q[i + 1][j], q[i + 1][j + 1], q[i][j + 1]], True)
        for j, w in ((0, 1), (2, 0)):
            for i in range(n):
                a, b = g[i][j], g[i + 1][j]; p = [(a[0], a[1], 0), (b[0], b[1], 0), b, a]; m.poly(p, flip=not w)
        for i, w in ((0, 0), (n, 1)):
            for j in range(2): a, b = g[i][j], g[i][j + 1]; m.poly([(a[0], a[1], 0), (b[0], b[1], 0), b, a], flip=not w)


def rope(m, points, r=.013, loop=.05, mat='steel'):
    """a tow rope along points with an eye at either end"""
    with m.of(mat), m.fine():
        m.tube(points, r, 4)
        for p, q in ((points[0], points[1]), (points[-1], points[-2])):
            p, q = V(p), V(q); d = (p - q).normalized(); s = d.cross(V((0, 0, 1))).normalized()
            m.tube([p, p + d * loop + s * loop * .7, p + d * loop * 2.2, p + d * loop - s * loop * .7, p], r * 1.1, 3, False)


def bucket(m, r=.12, h=.24):
    with m.fine(): m.lathe([(r * .75, 0), (r, h), (r * .92, h), (r * .7, .03), (0, .03)], 9)


def can(m, w=.32, d=.14, h=.42, mat=None):
    with m.of(mat), m.fine():
        m.box(-w / 2, w / 2, -d / 2, d / 2, 0, h, False, .015)
        with m.at((w * .3, 0, h)): m.cyl(.025, 0, .04, 6)


def lid(m, outline, at, angle, t=.03, lining=None, axis='y', more=None):
    """A hatch, shut, as a moving part of its own: the game opens it when the commander looks out. outline: in the frame of the plate it lies on.
    It turns by the angle about the line x = at (axis 'y') or y = at (axis 'x') of that frame. more(h): what else sits on the lid."""
    M = m.model; k = 1 + sum(n.startswith('hatch_') for n in M.parts); mid = [sum(p[i] for p in outline) / len(outline) for i in (0, 1)]
    r = m.m.to_3x3().normalized(); turn = (r @ Matrix.Rotation(math.radians(angle), 3, axis.upper()) @ r.inverted()).to_euler('XYZ')
    h = M.part(f'hatch_{k}', m.m @ V((at, mid[1], 0) if axis == 'y' else (mid[0], at, 0)), m.name, stow=[0.0, 0.0, 0.0] + [math.degrees(q) for q in turn])
    h.m, h.material, h.rivet = m.m, m.material, m.rivet
    with h.at((0, 0, .006)):
        h.prism_flat(outline, t)
        with h.of(lining): h.poly([(x, y, 0) for x, y in outline], flip=True)
        if more:
            with h.at((0, 0, t)): more(h)
    return h


def opening(m, outline, z=.004):
    """the dark hole a man climbs through, with its rim"""
    with m.of('dark'): m.poly([(x, y, z) for x, y in outline])




def casting(m, rings, cap=True, bottom=False, core=3, smooth=True):
    """a cast or bent body from rings of half outlines (x, y, z), front to rear on the left, equally many, from the bottom up;
    the roof is laid in strips across, so that it may slope"""
    full = [list(r) + [(x, -y, z) for x, y, z in r[::-1]] for r in rings]; n = len(rings[0])
    with m.core(core):
        ids = [m.add(r) for r in full]; k = len(full[0])
        for a, b in zip(ids, ids[1:]):
            for i in range(k):
                j = (i + 1) % k; m.face([a[i], a[j], b[j], b[i]], smooth)
        def strips(q, up):
            for i in range(n - 1):
                f = [q[i], q[i + 1], q[k - 2 - i], q[k - 1 - i]]; m.face(f if up else f[::-1])
        if cap: strips(ids[-1], True)
        if bottom: strips(ids[0], False)


def shackle(m, y, z, x, way=1):
    """a towing shackle hanging on the front (way 1) or the stern (-1)"""
    with m.fine():
        m.box(*sorted((x, x + .05 * way)), y - .05, y + .05, z - .05, z + .05)
        m.tube([(x + .05 * way, y - .05, z), (x + .07 * way, y - .06, z - .12), (x + .07 * way, y, z - .17), (x + .07 * way, y + .06, z - .12), (x + .05 * way, y + .05, z)], .015, 4, False)


def pipe(m, path, r, n=8, mouth=True, mat='rust', core=1):
    """a pipe with a dark mouth at its last point"""
    with m.of(mat), m.core(core): m.tube(path, r, n)
    if mouth:
        a, b = V(path[-2]), V(path[-1]); d = (b - a).normalized(); q = r[-1] if isinstance(r, (list, tuple)) else r
        with m.of('dark'), m.fine(), m.frame(b + d * .003, d.cross(V((0, .3, 1))), d): m.poly([(x, y, 0) for x, y in circle(q * .8, n)])

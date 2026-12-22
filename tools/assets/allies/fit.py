"""Things many vehicles have: barrels, hatches, lamps, boxes, hooks, machine guns, exhausts. All in the frame of the plate they sit on."""
from kit import *


def barrel(b, profile, bore, n=12, far=None):
    """a gun barrel along x from its own origin: (x, radius)... from the breech to the muzzle"""
    b.lathe([(r, x) for x, r in profile], n, 'x', caps=False)
    x, r = profile[-1]
    b.lathe([(r, x), (bore, x + .001), (bore, x - .02)], n, 'x', caps=False)
    with b.of('dark'), b.drawn() if False else b.fine(): b.lathe([(bore, x - .015), (0, x - .014)], 6, 'x', caps=False)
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
    with m.fine(): m.tube([(-.05 * s, 0, 0), (-.05 * s, 0, .07 * s), (.03 * s, 0, .09 * s), (.06 * s, 0, .05 * s)], .016 * s, 5)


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
    m.cyl(r, 0, h * .55, 8)
    with m.at((0, 0, h * .55)): m.box(-r * .8, r * .8, -r * .7, r * .7, 0, h * .45, False, .008)
    with m.of('glass'), m.drawn(): m.quad((r * .82, -r * .5, h * .62), (r * .82, r * .5, h * .62), (r * .74, r * .5, h * .9), (r * .74, -r * .5, h * .9))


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

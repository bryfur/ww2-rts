"""Pieces that many guns and carts share: wheels, handwheels, spades, seats."""
from kit import *


def far_wheel(p, r, w, mat, tread, deep, hub, spokes=12, wide=.06, disc=False):
    """The coarser levels of any wheel. deep: how far tyre and rim reach in."""
    c = p.origin
    M = look(c, c + V((0, 1, 0)))
    h, q = w / 2, r - deep
    def arms(k, wd, two):
        v, f = [], []
        for i in range(k):
            a = tau * (i + .5) / k / (2 if two else 1)
            d, t = V((cos(a), 0, sin(a))), V((-sin(a), 0, cos(a))) * wd / 2
            n = len(v)
            a0, a1 = c + d * (-q if two else hub * .8), c + d * q
            v += [a0 - t, a1 - t, a1 + t, a0 + t]; f += [(n, n + 1, n + 2, n + 3), (n + 3, n + 2, n + 1, n)]
        return v, f
    with p.levels(1):
        p.item(lambda l: ring([(-h, q), (-h * .9, r), (h * .9, r), (h, q)], 15, True), tread, M, True)
        p.item(lambda l: ring([(-h - .01, 0), (-h, hub), (h, hub), (h + .08, .06), (h + .08, 0)], 6), mat, M, True)
        if disc: p.item(lambda l: ring([(-h * .4, 0), (-h * .4, q)], 10) , mat, M, True); p.item(lambda l: ring([(h * .4, q), (h * .4, 0)], 10), mat, M, True)
        else: p.item(lambda l: arms(spokes, wide, False), mat, None, False)
    with p.levels(2):
        p.item(lambda l: ring([(-h, q), (0, r), (h, q)], 9), tread, M, True)
        if disc: p.item(lambda l: ring([(-h * .4, 0), (-h * .4, q)], 6), mat, M, True); p.item(lambda l: ring([(h * .4, q), (h * .4, 0)], 6), mat, M, True)
        else: p.item(lambda l: arms(4, wide * 1.6, True), mat, None, False)
    with p.levels(3): p.item(lambda l: plate8(h * .3, r), tread if disc else mat, M, True)


def plate8(h, r):
    """An upright eight-cornered plate, all that is left of a wheel at two kilometres."""
    v = [(x, r * cos(tau * (k + .5) / 8), r * sin(tau * (k + .5) / 8)) for x in (-h, h) for k in range(8)]
    return v, [tuple(range(8))[::-1], tuple(range(8, 16))]


def ring(pr, n, closed=False):
    """A lathe without ends, for the coarse levels."""
    v, f, rows = [], [], []
    for x, r in pr:
        if r < 1e-5: rows.append([len(v)]); v.append((x, 0, 0))
        else: rows.append(list(range(len(v), len(v) + n))); v += [(x, r * cos(tau * k / n), r * sin(tau * k / n)) for k in range(n)]
    for a, b in list(zip(rows, rows[1:])) + ([(rows[-1], rows[0])] if closed else []):
        for k in range(n):
            j = (k + 1) % n
            if len(a) == 1: f.append((b[j], b[k], a[0]))
            elif len(b) == 1: f.append((a[j], b[0], a[k]))
            else: f.append((a[j], b[j], b[k], a[k]))
    return v, f


def near_only(wheel):
    """The wheel as written is for level 0; the others come from far_wheel."""
    import functools
    @functools.wraps(wheel)
    def made(p, *a, **k):
        with p.levels(0): return wheel(p, *a, **k)
    return made


@near_only
def cast_wheel(p, r, w, mat='wheel', spokes=12, tyre=.055, hub=.21, cap=.13, n=24, tread='rubber', wide=.12, narrow=.05):
    """German cast light-metal wheel with a solid rubber tyre: spokes that widen into the hub. Origin of p is the axle."""
    c = p.origin
    M = look(c, c + V((0, 1, 0)))
    h = w / 2
    p.lathe([(-h, r - tyre), (-h + .008, r - .004), (h - .008, r - .004), (h, r - tyre)], n, tread, M, caps=(0, 0))
    p.lathe([(h, r - tyre), (h * .7, r - tyre - .04), (-h * .7, r - tyre - .04), (-h, r - tyre)], n, mat, M, caps=(0, 0))
    for k in range(spokes):
        a = tau * (k + .5) / spokes
        d = V((cos(a), 0, sin(a)))
        t = V((-sin(a), 0, cos(a)))
        a0, a1 = c + d * hub * .9, c + d * (r - tyre - .02)
        lo = [a0 - t * wide / 2, a1 - t * narrow / 2, a1 + t * narrow / 2, a0 + t * wide / 2]
        # a ridge outside and inside: lozenge in section
        o = [V((0, h * .75, 0)), V((0, h * .55, 0))]
        v = lo + [a0 + o[0], a1 + o[1], a0 - o[0], a1 - o[1]]
        p.shell(v, [(0, 1, 5, 4), (4, 5, 2, 3), (1, 0, 6, 7), (3, 2, 7, 6)] if t.cross(d).y < 0 else [(4, 5, 1, 0), (3, 2, 5, 4), (7, 6, 0, 1), (6, 7, 2, 3)], mat, None, False)
    p.lathe([(-h - .01, 0), (-h - .01, hub * .6), (-h * .7, hub), (h * .7, hub), (h + .01, hub * .6), (h + .01, .085), (h + cap, .07), (h + cap + .012, 0)], 12, mat, M)
    far_wheel(p, r, w, mat, tread, tyre + .035, hub, spokes, (wide + narrow) / 2)
    return p


@near_only
def wood_wheel(p, r, w, mat='wheel', spokes=12, hub=.085, long=.32, n=None, felloe=.075, tyre='steel', spoke=.05):
    """Wooden artillery or cart wheel: iron tyre, felloes, spokes, nave with its iron bands."""
    c = p.origin
    M = look(c, c + V((0, 1, 0)))
    h, n = w / 2, n or spokes * 2
    p.lathe([(-h, r - .014), (-h, r), (h, r), (h, r - .014)], n, tyre, M, closed=True)
    p.lathe([(-h * .92, r - felloe - .012), (-h * .96, r - .012), (h * .96, r - .012), (h * .92, r - felloe - .012)], n, mat, M, closed=True)
    for k in range(spokes):
        a = tau * (k + .5) / spokes
        d = V((cos(a), 0, sin(a)))
        p.beam(c + d * hub * .7, c + d * (r - felloe), spoke, spoke * .8, mat, spoke * .8, spoke * .62, up=(0, 1, 0))
    l = long / 2
    p.lathe([(-l, 0), (-l, hub * .72), (-l * .45, hub), (l * .45, hub), (l, hub * .72), (l, .035), (l + .035, .03), (l + .035, 0)], 12, mat, M)
    for x in (-l * .8, l * .8): p.lathe([(x - .02, hub * .8), (x - .02, hub * .9), (x + .02, hub * .9), (x + .02, hub * .8)], 12, tyre, M, closed=True)
    far_wheel(p, r, w, mat, mat, felloe + .012, hub, spokes, spoke)
    return p


@near_only
def tyre_wheel(p, r, w, mat='wheel', rim=.55, n=24, holes=6, dish=.03, cap=.05, bolts=0):
    """A pneumatic (or foam-filled) tyre on a pressed disc. rim: its radius as a part of the whole."""
    c = p.origin
    M = look(c, c + V((0, 1, 0)))
    h, q = w / 2, r * rim
    p.lathe([(-h * .72, q), (-h, r - (r - q) * .55), (-h * .82, r - .018), (-h * .45, r), (h * .45, r), (h * .82, r - .018), (h, r - (r - q) * .55), (h * .72, q)], n, 'rubber', M, closed=True)
    p.lathe([(-h * .45, 0), (-h * .45, q * .55), (-h * .1, q * .72), (-h * .7, q * .93), (-h * .78, q + .012), (h * .78, q + .012), (h * .7, q * .93), (h * .3 - dish, q * .8), (h * .45 + dish, q * .45),
             (h * .5 + dish, q * .32), (h * .5 + cap, q * .26), (h * .5 + cap, 0)], max(12, n - 8), mat, M)
    for k in range(holes):                                      # dark, just proud of the disc: holes would cost far more
        a = tau * k / holes
        o = V((h * .3 - dish + .5 * (.15 * h + 2 * dish) + .006, cos(a) * q * .62, sin(a) * q * .62))
        N = M @ Matrix.Translation(o)
        p.lathe([(-.01, q * .10), (.004, q * .10)], 6, 'bore', N)
    for k in range(bolts):
        a = tau * (k + .5) / bolts
        p.lathe([(0, .014), (.02, .012)], 5, 'steel', M @ Matrix.Translation((h * .5 + dish, cos(a) * q * .38, sin(a) * q * .38)))
    far_wheel(p, r, w, mat, 'rubber', r - q, q * .3, disc=True)
    return p


def seat(p, c, r=.17, mat='leather', post=None, iron='paint'):
    """A round dished seat; post: where its bracket starts."""
    p.lathe([(-.012, 0), (-.012, r * .8), (.03, r), (.045, r * .9), (.015, 0)], 10, mat, Matrix.Translation(c) @ Matrix.Rotation(-pi / 2, 4, 'Y'))
    if post: p.beam(post, V(c) - V((0, 0, .02)), .05, .025, iron)


def barrel(p, y, z, profile, mat='paint', bore=.05, n=16, end='steel'):
    """profile: (x, radius) from breech to muzzle; hollow for four calibres at the end."""
    M = at(0, y, z)
    m = profile[-1]
    p.lathe(profile + [(m[0], bore), (m[0] - bore * 3, bore)], n, mat, M, caps=(1, 0))
    p.lathe([(m[0] - bore * 3, bore * .97), (m[0] - bore * 3 + .004, 0)], n, 'bore', M)


def stow(fired, road, move=(0, 0, 0)):
    """The property `stow` for a part modelled with rotation `fired` that lies with rotation `road` on the march."""
    e = (road @ fired.inverted()).to_euler('XYZ')
    return [*move, *(math.degrees(a) for a in e)]

"""Cars, lorries and tractors on tyres: wheels with treaded tyres, cabs, bodies, canvas tilts."""
from kit import *; from fit import *; from gear import ring
import math


def tyre(m, r, width, rim=.55, n=16, dual=False, disc='dish', bolts=6, tread=True):
    """a pneumatic tyre on its wheel about its own origin, outer face to +y; dual: two side by side; rim: its radius as a share"""
    y1 = width / 2; q = r * rim
    def one(y, face):
        with m.of('rubber'):
            m.lathe([(q, y - width), (r * .93, y - width), (r, y - width * .80), (r, y - width * .20), (r * .93, y), (q, y - width * .06)] if face else [(q, y - width), (r * .93, y - width), (r, y - width * .80), (r, y - width * .20), (r * .93, y)], n, 'y', caps=False)
            if tread:
                with m.drawn(), m.of('black'):
                    for i in range(n * 2):
                        a = TAU * i / (n * 2); s, c = math.sin(a), math.cos(a); d = .014; rr = r * .9985 + .004
                        m.poly([(rr * s + d * c, y - width * .80, rr * c - d * s), (rr * s - d * c, y - width * .80, rr * c + d * s), (rr * s - d * c, y - width * .20, rr * c + d * s), (rr * s + d * c, y - width * .20, rr * c - d * s)], flip=True)
        if face:
            f = y - width * .06
            prof = {'dish': [(q, f), (q * .90, f - .01), (q * .82, f - .045), (q * .42, f - .025), (q * .36, f + .02), (0, f + .03)],
                    'flat': [(q, f), (q * .86, f - .035), (q * .34, f - .035), (q * .28, f + .035), (0, f + .035)],
                    'deep': [(q, f), (q * .90, f - .03), (q * .80, f - .11), (q * .45, f - .12), (q * .38, f - .02), (0, f - .02)]}[disc]
            m.lathe(prof, n, 'y', caps=False)
            for i in range(bolts):
                a = TAU * i / bolts; e = q * .60
                with m.drawn(), m.of('dark'), m.at((e * math.sin(a), f - .03, e * math.cos(a)), rx=-90): m.lathe([(q * .09, .012), (0, .0125)], 6, caps=False)
    one(y1 + (width * .55 if dual else 0), True)
    if dual: one(y1 - width * .55, False)
    m.lathe([(0, -y1 - (width * .55 if dual else 0) + .01), (q, -y1 - (width * .55 if dual else 0) + .01)], n, 'y', caps=False)


def arch(m, x, z, r, y0, y1, a0, a1, n=6, crown=.04, tail=None, lip=.05, core=2):
    """a rounded mudguard over a wheel at x, z, on the left: from the angle a0 (degrees, 0 is forwards, 90 up) round to a1, crowned across its width.
    tail: further points (x, z) from its rear end, for the running board"""
    p = [(x + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), z + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)] + list(tail or [])
    ym = (y0 + y1) / 2; N = []
    with m.last():                                                    # from far one plate over the wheel, sloping at its ends
        h = r * .55; m.poly([(x + r, y0, z + h), (x + r, y1, z + h), (x - r, y1, z + h), (x - r, y0, z + h)]) if tail and getattr(m, 'far', None) else None
    for i in range(len(p)):
        (xa, za), (xb, zb) = p[max(i - 1, 0)], p[min(i + 1, len(p) - 1)]; d = math.hypot(xb - xa, zb - za); N.append(((zb - za) / d, -(xb - xa) / d))      # outwards
    R = [[(q[0], y0, q[1]), (q[0] + n[0] * crown, ym, q[1] + n[1] * crown), (q[0], y1, q[1]), (q[0] - n[0] * lip, y1 + .004, q[1] - n[1] * lip), (q[0] - n[0] * .02, y0, q[1] - n[1] * .02), (q[0] - n[0] * .02, y1 - .004, q[1] - n[1] * .02)] for q, n in zip(p, N)]
    for A, B in zip(R, R[1:]):
        with m.core(core):
            for i in range(2): m.face(m.add([A[i], A[i + 1], B[i + 1], B[i]]), True)
        m.poly([A[2], A[3], B[3], B[2]]); m.poly([B[4], B[5], A[5], A[4]])


def boards(m, pts, along, n, mat='dark', w=.008):
    """dark joints between planks on a flat panel given by four corners a, b, c, d (a-b along the planks): n planks"""
    a, b, c, d = [V(p) for p in pts]; nr = (b - a).cross(d - a).normalized() * .004
    with m.drawn(), m.of(mat):
        for i in range(1, n):
            t = i / n; p, q = a.lerp(d, t), b.lerp(c, t); s = (d - a).normalized() * w / 2; m.poly([p - s + nr, q - s + nr, q + s + nr, p + s + nr])


BED = 'paint'           # what load beds are made of; a wreck shows the burnt wood (wreck.py)


def bed(m, x0, x1, w, z, side, planks=3, t=.035, floor_planks=9, front=0.0, mat=None, posts=3, tail=True):
    """a load bed with drop sides: floor at z, boards `side` high, iron straps. x0 the rear end, x1 the front"""
    mat = mat or BED
    with m.last(), m.of(mat): m.box(x0, x1, -w, w, z - .09, z + side, False)
    with m.of(mat):
        with m.core(): m.box(x0, x1, -w, w, z - .09, z)
        with m.core(2):
            for s in (1, -1): m.box(x0, x1, *sorted((s * w, s * (w - t))), z, z + side, False)
            m.box(x1 - t, x1, -w + t, w - t, z, z + side + front, False)
            if tail: m.box(x0, x0 + t, -w + t, w - t, z, z + side, False)
        boards(m, [(x0, -w + t, z), (x1, -w + t, z), (x1, w - t, z), (x0, w - t, z)], 'x', floor_planks)
        for s in (1, -1):
            a = [(x0, s * w, z), (x1, s * w, z), (x1, s * w, z + side), (x0, s * w, z + side)]; boards(m, a if s < 0 else [a[1], a[0], a[3], a[2]], 'x', planks)
            b = [(x0, s * (w - t), z), (x1, s * (w - t), z), (x1, s * (w - t), z + side), (x0, s * (w - t), z + side)]; boards(m, b if s > 0 else [b[1], b[0], b[3], b[2]], 'x', planks)
        boards(m, [(x0, w, z), (x0, -w, z), (x0, -w, z + side), (x0, w, z + side)], 'y', planks)
    with m.fine():
        for s in (1, -1):
            for i in range(posts):
                x = x0 + (x1 - x0) * (i + .5) / posts; m.box(x - .025, x + .025, *sorted((s * w, s * (w + .015))), z - .10, z + side)
        for y in (-w * .55, w * .55): m.box(x0 - .015, x0, y - .025, y + .025, z - .10, z + side)


def tilt(m, x0, x1, w, z0, z1, hoops=4, mat='canvas', arch_h=.18, back=True):
    """a canvas cover on hoops over a bed, sagging a little between them, the rear flap rolled up or closed"""
    prof = [(w, z0), (w, z1 - arch_h * .9), (w * .86, z1 - arch_h * .35), (w * .45, z1), (0, z1 + .02), (-w * .45, z1), (-w * .86, z1 - arch_h * .35), (-w, z1 - arch_h * .9), (-w, z0)]
    xs = []
    for i in range(hoops):
        a = x0 + (x1 - x0) * i / (hoops - 1); xs.append((a, 1.0))
        if i < hoops - 1: xs.append((a + (x1 - x0) / (hoops - 1) / 2, .975))
    with m.of(mat), m.last(): m.hexa([(x0, -w, z0), (x1, -w, z0), (x1, w, z0), (x0, w, z0)], [(x0, -w * .93, z1), (x1, -w * .93, z1), (x1, w * .93, z1), (x0, w * .93, z1)], False)
    with m.of(mat), m.core(2):
        r = [m.add([(x, y * (k + (1 - k) * .5), z0 + (z - z0) * k) for y, z in prof]) for x, k in xs]
        for a, b in zip(r, r[1:]):
            for i in range(len(prof) - 1): m.face([a[i], a[i + 1], b[i + 1], b[i]], True)
        m.face(r[-1])
        if back: m.face(r[0][::-1])
    if not back:
        with m.of('dark'): m.poly([(x0 + .16, y * .98, z0 + (z - z0) * .965) for y, z in prof[::-1]])
        with m.of(mat):                                               # its inside, as far as one sees in
            for (y0, a), (y1, b) in zip(prof, prof[1:]): m.poly([(x0, y0, a), (x0 + .17, y0 * .975, z0 + (a - z0) * .96), (x0 + .17, y1 * .975, z0 + (b - z0) * .96), (x0, y1, b)])
        tarp(m, x0 + .02, 0, w * 1.7, .06, 'y', z=z1 - arch_h * .9)


def open_bed(m, x0, x1, w, z, side):
    """canvas and hoops taken down and tied to the head board; the load comes from the game, at the place `load`"""
    tarp(m, x1 - .13, 0, w * 1.75, .10, 'y', 3, z=z + side - .02)
    with m.of('wood'), m.fine():
        for k in range(3): m.tube([(x0 + .3, w - .09 - k * .04, z + .03), (x1 - .3, w - .09 - k * .04, z + .03)], .018, 4)
    m.model.place('load', ((x0 + x1) / 2 - .10, 0, z))


def crates(m, x, y, z, items, mat='wood'):
    """boxes: (dx, dy, length, width, height, turn)"""
    for dx, dy, l, w, h, rz in items:
        with m.at((x + dx, y + dy, z), rz=rz), m.of(mat):
            m.box(-l / 2, l / 2, -w / 2, w / 2, 0, h, False)
            with m.drawn(), m.of('dark'):
                for k in (.33, .66): m.poly([(-l / 2, -w / 2 - .004, h * k), (l / 2, -w / 2 - .004, h * k), (l / 2, -w / 2 - .004, h * k + .008), (-l / 2, -w / 2 - .004, h * k + .008)]); m.poly([(-l / 2, w * (k - .5), h + .004), (l / 2, w * (k - .5), h + .004), (l / 2, w * (k - .5) + .008, h + .004), (-l / 2, w * (k - .5) + .008, h + .004)])


def bonnet(m, x0, x1, w0, w1, zb, z0, z1, louvres=8, round_=.07, grille='wire', cap=True):
    """an engine cover from the radiator at x0 back to the scuttle at x1: half widths w0, w1, top heights z0, z1, foot zb; louvres in the sides"""
    prof = lambda w, zt: [(w, zb), (w, zt - round_ * 1.3), (w - round_ * .5, zt - round_ * .35), (w * .45, zt), (-w * .45, zt), (-w + round_ * .5, zt - round_ * .35), (-w, zt - round_ * 1.3), (-w, zb)]
    with m.core(2):
        a = m.add([(x0, y, z) for y, z in prof(w0, z0)]); b = m.add([(x1, y, z) for y, z in prof(w1, z1)])
        for i in range(7): m.face([b[i], b[i + 1], a[i + 1], a[i]], True)
        m.face(a)
    with m.last(): m.hexa([(x0, -w0, zb), (x0, w0, zb), (x1, w1, zb), (x1, -w1, zb)], [(x0, -w0 * .85, z0), (x0, w0 * .85, z0), (x1, w1 * .85, z1), (x1, -w1 * .85, z1)], False)
    q = prof(w0 * .86, z0 - .05); q[0] = (w0 * .86, zb + .06); q[-1] = (-w0 * .86, zb + .06)
    m.poly([(x0 + .004, y, z) for y, z in q])                    # shell, then the core
    with m.of('steel' if grille == 'wire' else 'dark'): m.poly([(x0 + .010, y * .96, z) for y, z in q])
    with m.drawn(), m.of('dark'):
        n = 11
        for i in range(n): y = (i - (n - 1) / 2) * w0 * 1.5 / n; m.poly([(x0 + .014, y - .006, zb + .08), (x0 + .014, y + .006, zb + .08), (x0 + .014, y + .006, z0 - .10), (x0 + .014, y - .006, z0 - .10)])
    if cap:
        with m.at((x0 - .02, 0, z0 - .01)): m.lathe([(.035, 0), (.035, .03), (.015, .06), (0, .06)], 7)
    d = V((x1 - x0, w1 - w0, 0)).normalized()
    with m.drawn():
        for s in (1, -1):
            for i in range(louvres):
                t = .30 + .55 * i / louvres; x = x0 + (x1 - x0) * t; y = (w0 + (w1 - w0) * t) * s; zc = zb + (min(z0, z1) - zb) * .48; h = (z0 - zb) * .22
                with m.of('dark'): m.poly([(x, y + .005 * s, zc - h), (x - .012, y + .005 * s, zc - h), (x - .012, y + .005 * s, zc + h), (x, y + .005 * s, zc + h)], flip=s < 0)
        m.poly([(x0, -.004, z0 + .004), (x1, -.004, z1 + .004), (x1, .004, z1 + .004), (x0, .004, z0 + .004)], flip=True)


def cab(m, x0, x1, w, zb, zs, zr, lean=.10, door=True, roof='paint', back=True, screen=2, window=.42):
    """a closed cab: scuttle at x0 (front), back at x1; zs the foot of the windscreen, zr the roof"""
    f = x0 - lean
    with m.last(): m.hexa([(x1, -w, zb), (x0, -w, zb), (x0, w, zb), (x1, w, zb)], [(x1, -w * .95, zr + .06), (f, -w * .95, zr + .06), (f, w * .95, zr + .06), (x1, w * .95, zr + .06)], False)
    with m.core(2):
        for s in (1, -1): m.poly([(x0, s * w, zb), (x0, s * w, zs), (f, s * w * .97, zr), (x1, s * w * .97, zr), (x1, s * w, zb)], flip=s > 0)
        m.quad((x0, -w, zs - .28), (x0, w, zs - .28), (x0, w, zs), (x0, -w, zs)); m.quad((x0, -w, zs), (x0, w, zs), (f, w * .97, zr), (f, -w * .97, zr)); m.quad((x1, w, zb), (x1, -w, zb), (x1, -w * .97, zr), (x1, w * .97, zr))
        with m.of(roof):
            o = [(f + .06, -w * 1.0), (f + .06, w * 1.0), (x1 - .02, w * 1.0), (x1 - .02, -w * 1.0)]; m.hexa([(x, y, zr - .01) for x, y in o][::1], [(x + (.05 if x == x1 - .02 else -.08), y * .90, zr + .07) for x, y in o], False)
    with m.of('glass'):
        y1 = w * .86; k0, k1 = .12, .90; P = lambda t, y: (x0 + (f - x0) * t + .006, y, zs + (zr - zs) * t)
        for a, b in ([(-y1, -.02), (.02, y1)] if screen == 2 else [(-y1, y1)]): m.poly([P(k0, a), P(k0, b), P(k1, b), P(k1, a)])
        for s in (1, -1):
            a, b = x0 - lean - .10, x1 + .12; z = zs + .02; m.poly([(a + .06, s * (w + .004), z), (a, s * (w * .975 + .004), zr - .10), (b, s * (w * .975 + .004), zr - .10), (b, s * (w + .004), z)], flip=s > 0) if window else None
        m.poly([(x1 - .006, -w * .55, zs + .06), (x1 - .006, -w * .55, zr - .16), (x1 - .006, w * .55, zr - .16), (x1 - .006, w * .55, zs + .06)])
    if door:
        with m.drawn(), m.of('dark'):
            for s in (1, -1):
                for x in (x0 - .10, x1 + .06): m.poly([(x, s * (w + .004), zb + .05), (x + .010, s * (w + .004), zb + .05), (x + .010, s * (w + .004), zs), (x, s * (w + .004), zs)], flip=s > 0)
        with m.fine():
            for s in (1, -1): m.tube([(x1 + .12, s * w, zs - .10), (x1 + .12, s * (w + .04), zs - .10), (x1 + .22, s * (w + .04), zs - .10)], .010, 4)


def chassis(m, x0, x1, z, axles, track, w=.40, far=True):
    """two frame members, axles with their differentials, springs, the propeller shaft"""
    with m.last(): 
        for s in (1, -1) if far else (): m.poly([(x0, s * w, z - .16), (x1, s * w, z - .16), (x1, s * w, z + .10), (x0, s * w, z + .10)], flip=s > 0)
    for s in (1, -1):
        with m.core(2): m.box(x0, x1, *sorted((s * w, s * (w - .07))), z - .07, z + .07)
        for x, za in axles:
            with m.of('steel'), m.fine(): m.tube([(x - .48, s * (w - .02), z - .02), (x - .22, s * (w - .02), za + .06), (x + .22, s * (w - .02), za + .06), (x + .48, s * (w - .02), z - .02)], .028, 4)
    for i, (x, za) in enumerate(axles):
        with m.at((x, 0, za)):
            m.cyl(.045, -track / 2 + .05, track / 2 - .05, 6, 'y')
            if i: m.lathe([(.05, -.17), (.15, -.06), (.15, .06), (.05, .17)], 8, 'y')
    m.tube([(axles[0][0] - .4, 0, z - .05), (axles[-1][0], 0, axles[-1][1])], .035, 5)

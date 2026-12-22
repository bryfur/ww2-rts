"""Shapes for aircraft on top of kit.py: lofted bodies, wings with a real section, cowlings, propellers, markings that lie on the skin.
An aircraft is modelled as it flies, x forward, origin under the middle of its weight at the height of its wheels' tread. On the ground (stow) its wheels come out."""
from kit import *
from pieces import *
import mats


def oval(n, w, up, down, e=2.0, e2=None):
    """A section: half width, height above and below the middle, how square (2 is an ellipse) above and below."""
    out = []
    for k in range(n):
        a = tau * (k + .5) / n
        c, s = cos(a), sin(a)
        q = e if s >= 0 or e2 is None else e2
        m = (abs(c) ** q + abs(s) ** q) ** (-1 / q)
        out.append((c * m * w, s * m * (up if s >= 0 else down)))
    return out


def loft(p, secs, mat, n=16, M=None, caps=(1, 1), smooth=True):
    """secs: (x, middle height, half width, up, down[, squareness above, below]) from tail to nose."""
    def draw(level):
        m = (n, max(8, n * 5 // 8 // 2 * 2), 6, 4)[level]
        ss = secs
        if level:
            keep, tol = [0], (0, .03, .10, .25)[level]
            i = 0
            while i < len(secs) - 1:                            # the longest stretch that a straight line follows
                j = len(secs) - 1
                while j > i + 1:
                    a, b = secs[i], secs[j]
                    if all(max(abs(a[q] + (b[q] - a[q]) * (c[0] - a[0]) / (b[0] - a[0] or 1) - c[q]) for q in (1, 2, 3, 4)) < tol for c in secs[i + 1:j]): break
                    j -= 1
                keep.append(j); i = j
            ss = [secs[i] for i in keep]
        v, f = [], []
        for s in ss: v += [(s[0], y, s[1] + z) for y, z in oval(m, *s[2:5], *(s[5:7] or (2.0,)))]
        for i in range(len(ss) - 1):
            for k in range(m): j = (k + 1) % m; f.append((i * m + k, (i + 1) * m + k, (i + 1) * m + j, i * m + j)[::-1])
        if caps[0]: f.append(list(range(m))[::-1])
        if caps[1]: f.append(list(range((len(ss) - 1) * m, len(ss) * m)))
        return v, f
    return p.item(draw, mat, M, smooth)


FOIL = [(0, 0), (.04, .42), (.14, .80), (.32, 1.0), (.60, .72), (1, .0)]                                        # part of the chord from the front, height of the upper side
class Wing:
    """stations: (y, x of the leading edge, chord, z, thickness as a part of the chord), from the middle to the left tip; the right side is its mirror."""
    def __init__(s, stations, under=.45): s.st, s.under = stations, under
    def section(s, y):
        y = min(abs(y), s.st[-1][0])
        for a, b in zip(s.st, s.st[1:]):
            if a[0] <= y <= b[0]: t = (y - a[0]) / (b[0] - a[0] or 1); return [a[k] + (b[k] - a[k]) * t for k in range(5)]
        return list(s.st[0])
    def top(s, x, y, side=1):
        """Height of the skin over a place; side 1 above, -1 below."""
        _, le, c, z, t = s.section(y)
        u = max(0, min(1, (le - x) / c))
        for a, b in zip(FOIL, FOIL[1:]):
            if a[0] <= u <= b[0]: h = a[1] + (b[1] - a[1]) * (u - a[0]) / (b[0] - a[0]); break
        return z + (h * t * c * .62 if side > 0 else -h * t * c * .62 * s.under)
    def draw(s, p, mat, sides=(1, -1), M=None):
        for sd in sides:
            def go(level, sd=sd):
                foil = (FOIL, [FOIL[i] for i in (0, 2, 3, 5)], [FOIL[i] for i in (0, 3, 5)], [FOIL[i] for i in ((0, 3, 5) if max(q[2] for q in s.st) > 1.6 else (0, 5))])[level]
                st = s.st
                if level > 1:                                   # leave out the stations that a straight line passes near enough
                    keep, i = [0], 0
                    while i < len(st) - 1:
                        j = len(st) - 1
                        while j > i + 1 and any(abs(st[i][k] + (st[j][k] - st[i][k]) * (q[0] - st[i][0]) / (st[j][0] - st[i][0]) - q[k]) > (.12, .22)[level - 2] * (1 if k < 3 else .6) for q in st[i + 1:j] for k in (1, 2, 3)): j -= 1
                        keep.append(j); i = j
                    st = [st[i] for i in keep]
                loop = foil + [(u, -h * s.under) for u, h in foil[-2:0:-1] if level < 3]
                n, v, f = len(loop), [], []
                for y, le, c, z, t in st: v += [(le - u * c, sd * y, z + h * t * c * .62) for u, h in loop]
                if n == 2:                                      # two sides of a sheet
                    k = len(v)                                  # each side has its own points: Blender throws away a face that has the same points as another
                    for i in range(len(st) - 1): q = (i * 2, i * 2 + 2, i * 2 + 3, i * 2 + 1); f += [q, tuple(k + j for j in q[::-1])]
                    return v + v, f
                for i in range(len(st) - 1):
                    for k in range(n): j = (k + 1) % n; q = (i * n + k, i * n + j, (i + 1) * n + j, (i + 1) * n + k); f.append(q[::-1] if sd > 0 else q)
                e = list(range((len(st) - 1) * n, len(st) * n)); f.append(e[::-1] if sd > 0 else e)
                return v, f
            p.item(go, mat, M, True)
        return s
    def mark(s, p, outline, mat, side=1, lift=.006, M=None, levels=(0, 1)):
        """A flat shape (x, y) laid on the skin."""
        x0, x1, y0, y1 = min(q[0] for q in outline), max(q[0] for q in outline), min(q[1] for q in outline), max(q[1] for q in outline)
        le, c = s.section((y0 + y1) / 2)[1:3]                   # cut where the section bends, so that it does not sink into the skin
        xs = [x0] + sorted(le - u * c for u, _ in FOIL if x0 + .02 < le - u * c < x1 - .02) + [x1]
        ys = [y0] + sorted(k * q[0] for q in s.st for k in (-1, 1) if y0 + .02 < k * q[0] < y1 - .02) + [y1]
        v = [(x, y, s.top(x, y, side) + lift * side) for x in xs for y in ys]; n = len(ys)
        f = [((i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1, i * n + j) for i in range(len(xs) - 1) for j in range(n - 1)]
        with p.levels(*levels): p.shell(v, [q if side > 0 else q[::-1] for q in f], mat, M, False)


def fin(p, pts, t, mat, M=None):
    """An upright surface: an outline (x, z), thick t in the middle, sharp at the edge."""
    n = len(pts)
    cx, cz = sum(q[0] for q in pts) / n, sum(q[1] for q in pts) / n
    def draw(level):
        o = simple(list(pts), (0, .02, .08, .2)[level], True)
        if sum(o[i - 1][0] * o[i][1] - o[i][0] * o[i - 1][1] for i in range(len(o))) < 0: o.reverse()
        m = len(o)
        inner = [(cx + (x - cx) * .62, cz + (z - cz) * .80) for x, z in o]
        if level > 1: return [(x, 0, z) for x, z in o] * 2, [list(range(m)), list(range(m, 2 * m))[::-1]]
        v = [(x, 0, z) for x, z in o] + [(x, t / 2, z) for x, z in inner] + [(x, -t / 2, z) for x, z in inner]
        f = [list(range(m, 2 * m))[::-1], list(range(2 * m, 3 * m))]
        for i in range(m): j = (i + 1) % m; f += [(i, m + i, m + j, j), (i, j, 2 * m + j, 2 * m + i)]
        return v, f
    return p.item(draw, mat, M, True)


def cross_(p, put, c, r, long=1., white='white', black='black', wide=.30, rim=.055):
    """A Balkenkreuz: put(u, v, k) lays a point of the flat figure on the skin, k: how far above it. c: its middle; r: half its size."""
    for size, w, mat, k in ((r, wide * r, white, 1), (r, (wide - 2 * rim) * r, black, 2)):
        for a in (0, 1):
            q = [(-size, -w / 2), (size, -w / 2), (size, w / 2), (-size, w / 2)]
            o = [(c[0] + (v if a else u), c[1] + (u if a else v)) for u, v in (q if not a else q[::-1])]
            put(o, mat, k)


def balken(p, wing, x, y, r, side=1, bar=None, M=None):
    """On a wing. Early crosses of 1939 have narrow white edges, on many aircraft of the Polish campaign wide ones."""
    cross_(p, lambda o, m, k: wing.mark(p, o, m, side, .004 + .004 * k, M), (x, y), r, wide=.42, rim=.11)


def body_mark(p, y, o, mat, k=1, s=1):
    """On the side of a body that is flat enough there: outline (x, z); y: half width at a place, a function of (x, z)."""
    if len(o) == 4:                                             # cut across, so that it follows the curve
        P = [V((*q, 0)) for q in o]
        if (P[1] - P[0]).length < (P[2] - P[1]).length: P = P[1:] + P[:1]
        n = 6; row = lambda t: (P[0].lerp(P[1], t), P[3].lerp(P[2], t))
        pts = [q for i in range(n + 1) for q in row(i / n)]; f = [(2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) for i in range(n)]
    else: pts, f = [V((*q, 0)) for q in o], [tuple(range(len(o)))]
    q = f[0]; a = sum(pts[q[i - 1]].x * pts[q[i]].y - pts[q[i]].x * pts[q[i - 1]].y for i in range(len(q)))
    v = [(q.x, s * (y(q.x, q.y) + .004 + .004 * k), q.y) for q in pts]
    with p.levels(0, 1): p.shell(v, [q if (a > 0) != (s > 0) else q[::-1] for q in f], mat, None, False)


def half_width(secs):
    """The skin's distance from the middle at (x, z), for body_mark."""
    ss = sorted(secs)
    def y(x, z):
        for a, b in zip(ss, ss[1:]):
            if a[0] <= x <= b[0]:
                t = (x - a[0]) / (b[0] - a[0] or 1); m, w, u, d = [a[k] + (b[k] - a[k]) * t for k in (1, 2, 3, 4)]
                e = a[5] if len(a) > 5 else 2.0
                q = min(.999, abs(z - m) / (u if z > m else d))
                return w * (1 - q ** e) ** (1 / e)
        return .1
    return y


def propeller(g, at_, r, blades=3, mat='blade', hub='paint2', spin=(.42, .19), tip='yellow', chord=.17, parent='hull', name='screw', phase=90):
    """Spinner and blades; turns about x."""
    p = g.part(name, at_, parent)
    x, y, z = at_
    M = Matrix.Translation(at_)
    if spin: p.lathe([(-.05, spin[1]), (spin[0] * .25, spin[1] * .97), (spin[0] * .6, spin[1] * .72), (spin[0] * .9, spin[1] * .32), (spin[0], 0)], 12, hub, M, caps=(1, 0))
    else: p.lathe([(-.08, .09), (.10, .08), (.16, .05), (.17, 0)], 8, 'steel', M)
    for k in range(blades):
        a = tau * k / blades + radians(phase)
        d, t = V((0, cos(a), sin(a))), V((0, -sin(a), cos(a)))
        def blade(level, d=d, t=t):
            rs = [(.10, .35, 60), (.30, .95, 48), (.62, 1.0, 30), (.90, .72, 20), (1.0, .30, 16)] if level < 2 else [(.10, .7, 55), (1.0, .7, 18)]
            v, f = [], []
            for q, c, tw in rs:
                w = (t * cos(radians(tw)) + V((1, 0, 0)) * sin(radians(tw))) * chord * c / 2; n = d.cross(w).normalized() * .014 * (1.6 - q)
                o = d * r * q
                v += [o - w, o + n, o + w, o - n]
            for i in range(len(rs) - 1):
                for j in range(4): m = (j + 1) % 4; f.append((4 * i + j, 4 * i + 4 + j, 4 * i + 4 + m, 4 * i + m))
            f += [(0, 1, 2, 3), tuple(4 * (len(rs) - 1) + j for j in range(4))[::-1]]
            return v, f
        p.item(blade, mat, M, True)
    return p


def frames(p, pts, r, mat='paint', n=4):
    for q in pts: p.sweep(q, r, mat, n)


def skin(rgb, under, spots=None, name='skin', line=None, size=3.2, share=.46, wear=.25):
    """Aircraft paint: hard-edged splinters of a second colour on what faces up, another colour below. line: height under which the sides are light too."""
    from common import mat
    n = mat.Nodes(name)
    c = n.tone(rgb, n.add(.92, n.mul(n.noise(.8, 4), .16)))
    if spots:
        v = n.at((1 / size, 1.35 / size, .02), (3.1, 1.7, 0))
        f = n.math('GREATER_THAN', n.cells(1.0, v, out='Color'), 1 - share)
        c = n.mix(c, n.tone(spots, n.add(.92, n.mul(n.noise(.8, 4), .16))), f)
    below = n.step(n.nz, -.12, -.30)
    if line is not None: below = n.most(below, n.mul(n.step(n.z, line + .04, line - .04), n.step(n.nz, .50, .30)))       # sides, not the upper side of a low wing
    c = n.mix(c, n.tone(under, n.add(.90, n.mul(n.noise(1.3, 4), .18))), below)
    c = n.tone(c, n.sub(1.0, n.mul(n.most(n.rows(n.x, .92, .018), n.rows(n.y, 1.15, .014)), .22)))            # joints of the sheets
    c = n.mix(c, n.tone(c, .72), n.mul(n.step(n.noise(2.2, 5, .6, n.at((.25, 1.6, 1.6))), .58, .80), .30))      # oil and smoke drawn out along the body
    worn = n.mul(n.mul(n.edge(.03), n.step(n.noise(9, 4), .55, .7)), wear)
    return n.finish(n.mix(c, (.62, .62, .60), worn), n.add(.55, n.mul(n.noise(3, 3), .15)), n.mul(worn, .7), .9)


def paints(top, under, spots=None, line=None, engine=None, **k):
    m = mats.mat
    c = mats.coats(top)
    c.update(paint=lambda: skin(top, under, spots, line=line, **k), paint2=lambda: skin(top, under, None, 'plain', line), blade=lambda: m.paint((.20, .22, .20), 'blade', .3, .05, mud=0), black=lambda: m.marking((.09, .09, .09), 'black', .15), white=lambda: m.marking((.88, .88, .85), 'white', .15),
             yellow=lambda: m.marking((.78, .62, .16), 'yellow', .15), red=lambda: m.marking((.62, .14, .11), 'red', .15), canopy=lambda: m.glass((.30, .36, .40), 'canopy'), steel=lambda: m.steel((.24, .24, .25), 'steel', .45, .1, .05, .1), engine=lambda: m.steel((.17, .165, .16), 'engine', .6, .05, .1, .1),
             soot=lambda: m.steel((.10, .095, .09), 'soot', .8, .1, 0, .1), rubber=lambda: m.rubber(dust=.3, mud=.1), bare=lambda: m.steel((.60, .61, .62), 'bare', .35, .02, .05, .1))
    return c


def chequer(put, c, r):
    """The Polish chessboard: white and red, a border of the other colour round it, the field towards nose and up is red."""
    x, z = c
    R = r * 1.18
    put([(x - R, z), (x + R, z), (x + R, z + R), (x - R, z + R)], 'white', 1); put([(x - R, z - R), (x + R, z - R), (x + R, z), (x - R, z)], 'white', 1)
    for a, b in ((0, 0), (-1, -1)): put([(x + a * r, z + b * r), (x + a * r + r, z + b * r), (x + a * r + r, z + b * r + r), (x + a * r, z + b * r + r)], 'red', 2)
    t = r * .18
    for q in ([(x - R, z), (x - r, z), (x - r, z + R), (x - R, z + R)], [(x - r, z + r), (x, z + r), (x, z + R), (x - r, z + R)], [(x, z - R), (x + R, z - R), (x + R, z - r), (x, z - r)], [(x + r, z - r), (x + R, z - r), (x + R, z), (x + r, z)]): put(q, 'red', 2)


def wheel_of(p, c, r, w):
    M = look(c, V(c) + V((0, 1, 0)))
    p.lathe([(-w * .36, r * .55), (-w * .5, r * .80), (-w * .28, r), (w * .28, r), (w * .5, r * .80), (w * .36, r * .55)], 16, 'rubber', M, caps=(0, 0))
    p.lathe([(-w * .30, 0), (-w * .34, r * .57)], 12, 'steel', M, caps=(0, 0)); p.lathe([(w * .34, r * .57), (w * .30, 0)], 12, 'steel', M, caps=(0, 0))


def stands(h, wheel, tail):
    """The attitude on the ground for a tail wheel: nose up by `tail` degrees about where the wheels touch (`wheel` metres before the origin)."""
    h.props['stow'] = [0, 0, -sin(radians(tail)) * wheel, 0, -tail, 0]


def gear(g, y, pivot, leg, r, w, back=100, out=0, strut='paint2', name=None, parent='hull', fork=.0, slide=0.):
    """A wheel on a leg that is folded away in the air and comes down on the ground. pivot: its hinge; leg: from there to the hub, (dx, dz); back: degrees it turns up to the rear; out: sideways instead; slide: metres it also goes back, to lie inside the wing."""
    s = 1 if y > 0 else -1
    P = V((pivot[0], y, pivot[1]))
    p = g.part(name or f"hatch_gear_{'l' if s > 0 else 'r'}", P - V((slide, 0, 0)), parent, stow=[slide, 0, 0, -s * out, -back if not out else 0, 0])
    up = Matrix.Translation(P - V((slide, 0, 0))) @ (Matrix.Rotation(radians(s * out), 4, 'X') if out else Matrix.Rotation(radians(back), 4, 'Y')) @ Matrix.Translation(-P)
    with p.at(up):
        hub = P + V((leg[0], 0, leg[1]))
        for q in ((-fork, fork) if fork else (0,)): p.tube(P + V((0, q, 0)), hub + V((0, q, 0)), .055 if r > .35 else .04, strut, n=7)
        if fork: p.tube(hub + V((0, -fork, 0)), hub + V((0, fork, 0)), .04, 'steel', n=6)
        wheel_of(p, hub + V((0, 0 if fork else s * (w * .5 + .05), 0)), r, w)
    return p


def radial(h, x, y, z, r, l, cowl='paint2', n=16, cyl=9, open_=True):
    """A round cowling with its nine or so cylinders showing in front. x: its front."""
    M = Matrix.Translation((x, y, z))
    h.lathe([(-l, r * .93), (-l * .75, r), (-l * .25, r), (-.04, r * .93), (0, r * .84), (-.03, r * .74), (-l * .35, r * .74)], n, cowl, M, caps=(1, 0))
    h.lathe([(-l * .35, r * .76), (-l * .34, 0)], n, 'soot', M, caps=(0, 0)); h.lathe([(-l * .34, r * .30), (-.02, r * .24), (.03, r * .12), (.03, 0)], 10, 'steel', M, caps=(0, 0))
    with h.levels(0, 1):
        for k in range(cyl): a = tau * k / cyl; h.beam((x - l * .24, y + cos(a) * r * .28, z + sin(a) * r * .28), (x - l * .24, y + cos(a) * r * .72, z + sin(a) * r * .72), r * .20, r * .22, 'engine')


def hoops(h, can, xs, r=.018, mat='paint', over=1.012):
    """Frames round a canopy given as loft sections; rails along it are added by hand."""
    for x in xs:
        for a, b in zip(can, can[1:]):
            if a[0] <= x <= b[0]:
                t = (x - a[0]) / (b[0] - a[0]); z, w, u = [a[k] + (b[k] - a[k]) * t for k in (1, 2, 3)]
                e = a[5] if len(a) > 5 else 2.0
                pts = []
                for k in range(9):
                    c, q = cos(pi * k / 8), sin(pi * k / 8); m = (abs(c) ** e + abs(q) ** e) ** (-1 / e); pts.append((x, c * m * w * over, z + q * m * u * over))
                h.sweep(pts, r, mat, 4); break


def tailplane(h, y, x, c0, c1, z, t=.10, struts=None, dihedral=0.):
    w = Wing([(.03, x, c0, z, t), (y * .82, x - (c0 - c1) * .45, c0 + (c1 - c0) * .8, z + dihedral * .82, t * .9), (y, x - (c0 - c1) * .9, c1 * .72, z + dihedral, t * .8)])
    w.draw(h, 'paint')
    for s in (-1, 1) if struts else (): h.beam((x - c0 * .4, s * y * .55, z - .035 + dihedral * .55), (x - c0 * .4, s * .12, z + struts), .06, .03, 'paint2')
    return w


def poland(h, wing, x, y, r, sides=(1, -1)):
    """Chequers on a wing, above and below; Poland's pilots put them unevenly on the two wings of a fighter, which a caller does with two calls."""
    for side in sides: chequer(lambda o, m, k: wing.mark(h, o, m, side, .004 + .004 * k), (x, y), r)

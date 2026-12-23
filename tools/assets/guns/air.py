"""Shapes for aircraft on top of kit.py: lofted bodies, wings with a real section, cowlings, propellers, markings that lie on the skin.
An aircraft is modelled as it flies, x forward, origin under the middle of its weight at the height of its wheels' tread. On the ground (stow) its wheels come out."""
from kit import *
from pieces import *
import mats, kit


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
    def __init__(s, stations, under=.45): s.st, s.under, s.wide = stations, under, {}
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
    def both(s, p, mat):
        """For a biplane: the farthest level has this wing too, as a bare sheet from middle to tip."""
        with p.levels(0, 1, 2): s.draw(p, mat)
        a, c = s.st[0], s.st[-1]; b = max(s.st[1:-1], key=lambda q: q[0] if q[0] < c[0] * .95 else 0)
        for sd in (1, -1):
            v = [(q, sd * y, z) for y, le, ch, z in ((a[0], a[1], a[2], a[3]), (b[0], b[1], b[2], b[3]), (c[0], b[1] * .4 + c[1] * .6, b[2] * .55, c[3])) for q in (le, le - ch)]
            f = [(0, 2, 3, 1), (2, 4, 5, 3)]
            with p.levels(3): p.shell([(x, y, z + .05) for x, y, z in v] + [(x, y, z - .02) for x, y, z in v], [q if sd > 0 else q[::-1] for q in f] + [tuple(k + 6 for k in (q[::-1] if sd > 0 else q)) for q in f], mat, None, False)
        return s
    def draw(s, p, mat, sides=(1, -1), M=None):
        if len(s.st) > 3: p.props['cage'] = max(p.props.get('cage', 0), min(.2, .05 + .155 * max(q[2] * q[4] for q in s.st)))      # seen from afar a deep wing lies well inside the near one: the bake must begin above the marks on that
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
                    for i in range(len(st) - 1): q = (i * 2, i * 2 + 2, i * 2 + 3, i * 2 + 1); f += [q if sd > 0 else q[::-1], tuple(k + j for j in (q[::-1] if sd > 0 else q))]      # the first set of points is the upper side
                    c = st[0][2] * st[0][4] * .22
                    return [(x, y, z + c) for x, y, z in v] + [(x, y, z - c * s.under) for x, y, z in v], f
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


    def afar(s, p, o, mat, side, k, mid):
        """The same in a few flat pieces on the simpler wings of levels 1 and 2: small triangles each with their own scrap of the far texture bleed into one another. o: convex.
        mid: the middle of the whole mark. All its layers lie on the same few planes, which touch the wing there; laid each by its own corners on a wing that twists, one would come out through the next."""
        if sum(o[i - 1][0] * o[i][1] - o[i][0] * o[i - 1][1] for i in range(len(o))) < 0: o = o[::-1]
        for level, foil in ((1, [FOIL[i] for i in (0, 2, 3, 5)]), (2, [FOIL[i] for i in (0, 3, 5)])):
            if level == 2 and side < 0: continue
            def skin(x, y):                                     # the wing of this level
                _, le, c, z, t = s.section(y); u = max(0, min(1, (le - x) / c)); a, b = next((a, b) for a, b in zip(foil, foil[1:]) if u <= b[0])
                return z + side * (a[1] + (b[1] - a[1]) * (u - a[0]) / (b[0] - a[0])) * t * c * .62 * (1 if side > 0 else s.under)
            _, le, c, _, _ = s.section(mid[1]); lines = [le - q[0] * c for q in foil]; rise = (skin(mid[0], mid[1] + .4) - skin(mid[0], mid[1] - .4)) / .8
            def flat(x, y):
                a, b = next(((a, b) for a, b in zip(lines, lines[1:]) if x >= b), lines[-2:]); ha, hb = skin(a, mid[1]), skin(b, mid[1])
                return ha + (hb - ha) * (x - a) / (b - a) + rise * (y - mid[1])
            R = max(math.hypot(q[0] - mid[0], q[1] - mid[1]) for q in o); R = max(R, s.wide.get(mid, 0)); s.wide[mid] = R
            lift = max(.006, max(side * (skin(mid[0] + a * R / 4, mid[1] + b * R / 4) - flat(mid[0] + a * R / 4, mid[1] + b * R / 4)) for a in range(-4, 5) for b in range(-4, 5) if a * a + b * b <= 17)) + .006
            for a, b in zip(lines, lines[1:]):                  # a is ahead of b
                v = o
                for line, way in ((a, 1), (b, -1)):
                    w = []
                    for i in range(len(v)):
                        q, r = v[i - 1], v[i]; gq, gr = (line - q[0]) * way, (line - r[0]) * way
                        if gq * gr < 0: t = gq / (gq - gr); w.append((q[0] + (r[0] - q[0]) * t, q[1] + (r[1] - q[1]) * t))
                        if gr >= 0: w.append(r)
                    v = w
                    if len(v) < 3: break
                if len(v) < 3 or abs(sum(v[i - 1][0] * v[i][1] - v[i][0] * v[i - 1][1] for i in range(len(v)))) < 1e-3: continue
                h = lambda x, y: skin(a, mid[1]) + (skin(b, mid[1]) - skin(a, mid[1])) * (x - a) / (b - a) + rise * (y - mid[1])
                w = [(x, y, h(x, y) + side * (lift + .012 * k)) for x, y in v]; f = [tuple(range(len(w)))]
                with p.levels(level): p.shell(w, f if side > 0 else [q[::-1] for q in f], mat, None, False)


def fin(p, pts, t, mat, M=None):
    """An upright surface: an outline (x, z), thick t in the middle, sharp at the edge."""
    n = len(pts)
    cx, cz = sum(q[0] for q in pts) / n, sum(q[1] for q in pts) / n
    def draw(level):
        o = simple(list(pts), (0, .02, .08, .2)[level], True)
        if sum(o[i - 1][0] * o[i][1] - o[i][0] * o[i - 1][1] for i in range(len(o))) < 0: o.reverse()
        m = len(o)
        inner = [(cx + (x - cx) * .62, cz + (z - cz) * .80) for x, z in o]
        if level > 1: return [(x, -t * .45, z) for x, z in o] + [(x, t * .45, z) for x, z in o], [list(range(m)), list(range(m, 2 * m))[::-1]]        # apart: in one plane, inside the near one, the bake finds no paint for them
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


LATE = [False]                                                  # is the model made for the time after 18 October 1939?
WIDE = dict(wide=1., rim=.25)                                   # below the wings and on the body from 18 October 1939 on: white edges an eighth of the length (measured in the regulation drawings on Commons by The PIPE; above the wing a twentieth)
NARROW = dict(wide=.70, rim=.10)


def body_form(): return WIDE if LATE[0] else NARROW


def late(make):
    """The same aircraft as it looked after the order of 18 October 1939; its name ends in Wide."""
    def go():
        LATE[0], kit.SUFFIX[0] = True, 'Wide'
        try: return make()
        finally: LATE[0], kit.SUFFIX[0] = False, ''
    return go


def balken(p, wing, x, y, r, side=1, bar=None, M=None):
    """On a wing. The cross of 1935 to 1939, in all six places: a black core a quarter as wide as the whole is long, narrow white edges, open ends (photographs of the He 111 dated September 1939, Bundesarchiv 101I-317).
    Broad white edges below the wings and on the body came with the order of 18 October 1939, very large crosses on the wings in and after the Polish campaign."""
    def put(o, m, k):
        wing.mark(p, o, m, side, .004 + .004 * k, M, (0, 1) if M else (0,))
        if not M: wing.afar(p, o, m, side, k, (x, y))
    cross_(p, put, (x, y), r, **(WIDE if LATE[0] and side < 0 else NARROW))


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


def skin(rgb, under, spots=None, name='skin', line=None, size=3.2, share=.46, wear=.25, wave=None, halves=None):
    """Aircraft paint: hard-edged splinters of a second colour on what faces up, another colour below. line: height under which the sides are light too."""
    from common import mat
    n = mat.Nodes(name)
    c = n.tone(rgb, n.add(.92, n.mul(n.noise(.8, 4), .16)))
    if spots:
        v = n.at((1 / size, 1.35 / size, .02), (3.1, 1.7, 0))
        f = n.math('GREATER_THAN', n.cells(1.0, v, out='Color'), 1 - share)
        c = n.mix(c, n.tone(spots, n.add(.92, n.mul(n.noise(.8, 4), .16))), f)
    for i, (c2, part) in enumerate(wave or []):                  # soft-edged bands: more than one further colour
        f = n.noise(1 / size, .8, .4, n.at((1, 1.25, .5), (i * 17.3, 5.1 + i * 9.7, 2.2)))
        c = n.mix(c, n.tone(c2, n.add(.92, n.mul(n.noise(.8, 4), .16))), n.step(f, .5 + (.5 - part) * .42, .515 + (.5 - part) * .42))
    if halves: under = n.mix(halves[0], halves[1], n.math('GREATER_THAN', n.y, 0.0))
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
             yellow=lambda: m.marking((.78, .62, .16), 'yellow', .15), blue=lambda: m.marking((.13, .20, .38), 'blue', .15), paleblue=lambda: m.marking((.22, .36, .60), 'paleblue', .15), orange=lambda: m.marking((.82, .42, .12), 'orange', .15), wire=lambda: m.steel((.20, .20, .20), 'wire', .6, 0, 0, 0), star=lambda: m.marking((.70, .13, .10), 'star', .15), red=lambda: m.marking((.62, .14, .11), 'red', .15), canopy=lambda: m.glass((.30, .36, .40), 'canopy'), screen=lambda: m.glass((.155, .19, .21), 'screen'), steel=lambda: m.steel((.24, .24, .25), 'steel', .45, .1, .05, .1), engine=lambda: m.steel((.17, .165, .16), 'engine', .6, .05, .1, .1),
             soot=lambda: m.steel((.10, .095, .09), 'soot', .8, .1, 0, .1), rubber=lambda: m.rubber(dust=.3, mud=.1), bare=lambda: m.steel((.60, .61, .62), 'bare', .35, .02, .05, .1))
    return c


def chequer(put, c, r, mu=1, mv=1, white=True):
    """The Polish chessboard: whoever looks at it with the nose, or on a side the tail's top, upwards sees red above left and below right (decree of 1930); each field has a border of the other colour.
    (u, v): v is up on a side, to the left on a wing; mu, mv = -1 mirror it for the side on which left and right are changed.
    white=False: red fields and red border alone, as under the wings of fighters since 1932 (the P.11c in Cracow)."""
    x, z = c; R = r * 1.18; t = R - r
    def lay(a0, a1, b0, b1, mat, k):
        u, v = sorted((x + mu * a0, x + mu * a1)), sorted((z + mv * b0, z + mv * b1)); put([(u[0], v[0]), (u[1], v[0]), (u[1], v[1]), (u[0], v[1])], mat, k)
    if white: lay(-R, R, 0, R, 'white', 1); lay(-R, R, -R, 0, 'white', 1)
    lay(0, r, 0, r, 'red', 2); lay(-r, 0, -r, 0, 'red', 2)
    lay(-R, -r, 0, R, 'red', 2); lay(-r, 0, r, R, 'red', 2); lay(0, R, -R, -r, 'red', 2); lay(r, R, -r, 0, 'red', 2)
    if not white: lay(0, R, r, R, 'red', 2); lay(r, R, 0, r, 'red', 2); lay(-R, 0, -R, -r, 'red', 2); lay(-R, -r, -r, 0, 'red', 2)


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


def pod(h, x, y, z, r, l, back, n=5):
    """An engine on a wing for level 2, whose place is sure: from x back by l at full thickness, then to a point `back` behind x."""
    with h.levels(2): loft_n(h, [(x - back, z, r * .12), (x - l, z, r * .95), (x, z, r * .9)], n, Matrix.Translation((0, y, 0)))


def loft_n(h, rings, n, M):
    v = [(x, r * 1.06 * cos(tau * (k + .5) / n), z + r * 1.06 * sin(tau * (k + .5) / n)) for x, z, r in rings for k in range(n)]
    f = [(i * n + k, (i + 1) * n + k, (i + 1) * n + (k + 1) % n, i * n + (k + 1) % n) for i in range(len(rings) - 1) for k in range(n)]
    f = [q[::-1] for q in f] + [tuple(range(n))[::-1], tuple(range((len(rings) - 1) * n, len(rings) * n))]
    h.shell(v, f, 'paint', M, False)


def cabin(men, floor, name='canopy'):
    """The glass of a cabin with few panes: dark, the sky on what looks up, and behind the side panes the shapes of seats and men. men: (x, height of the head) of each."""
    from common import mat
    if not hasattr(mat, 'Nodes') or type(mat.Nodes).__name__ == 'function': return (.17, .20, .22)
    n = mat.Nodes(name); c = n.tone((.105, .125, .135), n.add(.85, n.mul(n.noise(3, 2), .3))); side = n.sub(1.0, n.step(n.math('ABSOLUTE', n.nz), .55, .85))
    def blob(c, x, z, rx, rz, rgb):
        d = n.math('SQRT', n.add(n.math('POWER', n.math('DIVIDE', n.sub(n.x, x), rx), 2.0), n.math('POWER', n.math('DIVIDE', n.sub(n.z, z), rz), 2.0)))
        return n.mix(c, rgb, n.mul(n.mul(n.step(d, 1.12, .86), side), .85))
    for x, z in men:
        c = blob(c, x - .20, z - .22, .10, .42, (.045, .042, .038)); c = blob(c, x, z - .34, .22, .26, (.155, .165, .150)); c = blob(c, x + .02, z, .115, .135, (.215, .150, .105)); c = blob(c, x + .085, z - .02, .055, .075, (.43, .31, .24))
    front = n.step(n.nx, .35, .6)
    for ry, z, rz, rgb in ((.24, men[0][1] - .33, .24, (.155, .165, .150)), (.105, men[0][1], .135, (.215, .150, .105)), (.075, men[0][1] - .035, .080, (.43, .31, .24))):       # the pilot through the windscreen
        d = n.math('SQRT', n.add(n.math('POWER', n.math('DIVIDE', n.y, ry), 2.0), n.math('POWER', n.math('DIVIDE', n.sub(n.z, z), rz), 2.0))); c = n.mix(c, rgb, n.mul(n.mul(n.step(d, 1.12, .86), front), .7))
    c = n.mix(c, (.40, .47, .51), n.mul(n.mul(n.step(n.nz, .45, 1.0), n.step(n.noise(1.6, 2, .5, n.at((1, 1, 1), (5, 2, 8))), .30, .70)), .60)); c = n.mix(c, (.40, .47, .51), n.mul(n.mul(side, n.step(n.z, floor + .30, floor + .75)), .16))
    return n.finish(c, .14)


def rails(h, can, e=2.0, r=.016, sides=True):
    """Along a canopy: the lower edge and the corner of the roof on each side, a line on top."""
    k = .5 ** (1 / e)
    with h.levels(0, 1):
        for s in (-1, 1):
            if sides: h.sweep([(q[0], s * q[2] * 1.008, q[1] + .01) for q in can], r, 'paint', 4)
            h.sweep([(q[0], s * q[2] * k * 1.012, q[1] + q[3] * k * 1.012) for q in can], r, 'paint', 4)
            a, b = can[-2:]; h.sweep([(q[0], s * q[2] * .36, q[1] + q[3] * (1 - .36 ** e) ** (1 / e) * 1.01) for q in (a, b)], r, 'paint', 4)           # posts of the windscreen


def hoops(h, can, xs, r=.018, mat='paint', over=1.012):
    """Frames round a canopy given as loft sections; rails along it are added by hand."""
    with h.levels(0, 1):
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
    w = Wing([(.0, x, c0, z, t), (y * .82, x - (c0 - c1) * .45, c0 + (c1 - c0) * .8, z + dihedral * .82, t * .9), (y, x - (c0 - c1) * .9, c1 * .72, z + dihedral, t * .8)])
    w.draw(h, 'paint')
    for s in (-1, 1) if struts else (): h.beam((x - c0 * .4, s * y * .55, z - .035 + dihedral * .55), (x - c0 * .4, s * .12, z + struts), .06, .03, 'paint2')
    return w


def poland(h, wing, x, y, r, sides=(1, -1), white=True):
    """Chequers on a wing, above (seen from there left is +y) and below (left is -y). On fighters and bombers of the thirties the upper ones were small, half a metre, and one stood further out than the other."""
    R = r * 1.18; box = lambda a, b, c, d: [(x + a, y + c), (x + b, y + c), (x + b, y + d), (x + a, y + d)]
    for side in sides:
        chequer(lambda o, m, k: wing.mark(h, o, m, side, .004 + .004 * k, None, (0,)), (x, y), r, 1, side, white)
        if white: wing.afar(h, box(-R, R, -R, R), 'white', side, 1, (x, y))
        for a in (-1, 1): wing.afar(h, box(min(0, a * R), max(0, a * R), min(0, a * side * R), max(0, a * side * R)), 'red', side, 2, (x, y))


# ---- What came later, for the other air forces ----
def exact(g, length, span):
    """Stretches the finished shape to the looked-up length and span (guns and masts do not count). Drawn by eye, a shape is some per cent out; more than 9 is a mistake."""
    v = np.array([T @ V(q) for p in g.parts for draw, mat, T, _, shown in p.items if 0 in shown and mat not in ('steel', 'soot', 'bare', 'wire') for q in draw(0)[0]])
    lo, hi = v.min(0), v.max(0); k = (length / (hi[0] - lo[0]), span / (hi[1] - lo[1]))
    if max(abs(q - 1) for q in k) > .09: print(f'LOOK: {g.name} drawn {hi[0] - lo[0]:.2f} long and {hi[1] - lo[1]:.2f} wide, should be {length} and {span}')
    D = Matrix.Diagonal((*k, 1, 1))
    for p in g.parts: p.items = [(draw, mat, D @ T, smooth, shown) for draw, mat, T, smooth, shown in p.items]; p.origin = D @ p.origin
    g.places = [(n, D @ at_, d, parent) for n, at_, d, parent in g.places]
    return g


def patch(p, o, put, mat, up=True, n=3, levels=(0, 1)):
    """A flat figure laid on a curved skin: outline o (u, v) counter-clockwise round its middle, cut into small triangles; put(u, v) gives the place on the skin. up: its face looks along u x v."""
    c = (sum(q[0] for q in o) / len(o), sum(q[1] for q in o) / len(o)); v, f = [], []
    for i in range(len(o)):
        a, b = o[i], o[(i + 1) % len(o)]; k = len(v); row = []
        for r in range(n + 1):
            row.append(len(v)); v += [put(*(c[q] + (a[q] - c[q]) * (r - t) / n + (b[q] - c[q]) * t / n for q in (0, 1))) for t in range(r + 1)]
        for r in range(n):
            for t in range(r + 1):
                f.append((row[r] + t, row[r + 1] + t, row[r + 1] + t + 1))
                if t < r: f.append((row[r] + t, row[r + 1] + t + 1, row[r] + t + 1))
    with p.levels(*levels): p.shell(v, f if up else [q[::-1] for q in f], mat, None, False)


def on_wing(wing, side=1, lift=.017):
    def put(k): return lambda u, v: (u, v, wing.top(u, v, side) + side * lift * k)
    put.wing = wing; return put, side > 0
def on_body(hw, s, lift=.010): return lambda k: (lambda u, v: (u, s * (hw(u, v) + lift * k), v)), s < 0
def on_fin(y, s, t=.05): return lambda k: (lambda u, v: (u, y + s * (t + .004 * k), v)), s < 0


def disc(p, where, c, rings, n=14):
    """A roundel: rings = [(radius, material)...] from the outside in."""
    put, up = where
    far = hasattr(put, 'wing')
    for k, (r, mat) in enumerate(rings): patch(p, [(c[0] + r * cos(tau * i / n), c[1] + r * sin(tau * i / n)) for i in range(n)], put(k + 1), mat, up, 2 if r < .5 else 3, (0,) if far else (0, 1))
    if far:
        for k, (r, mat) in enumerate(rings): put.wing.afar(p, [(c[0] + r * cos(tau * (i + .5) / 8), c[1] + r * sin(tau * (i + .5) / 8)) for i in range(8)], mat, 1 if up else -1, k + 1, tuple(c))


def star(p, where, c, r, mat='star', rim=None, turn=0):
    """The five-pointed star; turn = 90 for one that stands upright on a side."""
    put, up = where; far = hasattr(put, 'wing')
    for k, (q, m) in enumerate(([(r * 1.14, rim)] if rim else []) + [(r, mat)]):
        if far:                                                 # its middle and its five points, each flat
            w = [(c[0] + q * (1 if i % 2 == 0 else .40) * cos(radians(turn + 36 * i)), c[1] + q * (1 if i % 2 == 0 else .40) * sin(radians(turn + 36 * i))) for i in range(10)]
            for o in [w[1::2]] + [[w[i - 1], w[i], w[(i + 1) % 10]] for i in range(0, 10, 2)]: put.wing.afar(p, o, m, 1 if up else -1, k + 1, tuple(c))
        patch(p, [(c[0] + q * (1 if i % 2 == 0 else .40) * cos(radians(turn + 36 * i)), c[1] + q * (1 if i % 2 == 0 else .40) * sin(radians(turn + 36 * i))) for i in range(10)], put(k + 1), m, up, 2, (0,) if far else (0, 1))


def biplane(h, up, lo, y, x=(.45, -.65), cabane=(.42, .5, 0.), cross=True, mat='paint2', wide=.11, inner=None, single=False):
    """Struts between two wings at distance y: two uprights and a slanting one; the short ones that carry the upper wing over the body (x of the front one, height above which they start: z)."""
    for s in (-1, 1):
        with h.levels(3): m = (x[0] + x[1]) / 2; m1 = m + (up.section(y)[1] - lo.section(y)[1]) * .9; h.beam((m, s * y, lo.top(m, y)), (m1, s * y, up.top(m1, y, -1)), .55, .16, mat)       # stout, so that from two kilometres it is still a biplane
        for yy in (y,) + ((inner,) if inner else ()):
            if single:                                          # one broad strut that spreads at both ends
                m = (x[0] + x[1]) / 2; dx = up.section(yy)[1] - lo.section(yy)[1]; z0, z1 = lo.top(m, yy), up.top(m + dx, yy, -1); q = lambda t: m + dx * t
                h.prism([(q(0) - .42, z0), (q(0) + .42, z0), (q(.12) + .17, z0 + .16), (q(.86) + .17, z1 - .20), (q(1) + .52, z1), (q(1) - .52, z1), (q(.86) - .17, z1 - .20), (q(.12) - .17, z0 + .16)], s * yy - .022, s * yy + .022, mat); continue
            a = [(q, s * yy, lo.top(q, yy)) for q in x]; dx = up.section(yy)[1] - lo.section(yy)[1]; b = [(q + dx * .9, s * yy * 1.02, up.top(q + dx * .9, yy, -1)) for q in x]
            for q in (0, 1): h.beam(a[q], b[q], wide, .035, mat)
            if cross: h.beam(a[1], b[0], wide * .8, .03, mat)
        cx, cy, cz = cabane; dx = .55
        for q in (0, -dx): h.beam((cx + q, s * .30, cz), (cx + q * .9 + .08, s * cy, up.top(cx + q, cy, -1)), .08, .03, mat)
        # wires
        h.tube((x[0], s * .35, lo.top(x[0], .4)), (x[0] + .1, s * y, up.top(x[0], y, -1)), .008, 'wire', n=3); h.tube((x[0], s * y, lo.top(x[0], y)), (x[0] + .1, s * .4, up.top(x[0], .4, -1)), .008, 'wire', n=3)


def leg(h, x, y, r, w, top, rear=None, mat='paint2'):
    """A fixed leg without a spat. top, rear: (x, y, z) where its struts meet the body."""
    s = 1 if y > 0 else -1; hub = (x, y - s * (w * .5 + .02), r)
    with h.levels(3): h.box(x - r * .9, x + r * .9, y - w * .7, y + w * .7, .04, r * 1.9, 'rubber')
    h.beam(hub, (top[0], s * top[1], top[2]), .09, .055, mat)
    if rear: h.beam(hub, (rear[0], s * rear[1], rear[2]), .07, .045, mat)
    wheel_of(h, (x, y, r), r, w)


def windscreen(h, x, z, w=.20, t=.32):
    """Before an open cockpit, whose dark hole lies behind it."""
    h.sheet([(x, -w, z), (x, w, z), (x - .22, w * .8, z + t), (x - .22, -w * .8, z + t)], [(0, 1, 2, 3)], .01, 'screen'); h.lathe([(0, w * 1.45), (.012, w * 1.3)], 12, 'soot', at(x - .45, 0, z - .015, ry=-90))
    for s in (-1, 1): h.sheet([(x, s * w, z), (x - .22, s * w * 1.15, z), (x - .22, s * w * .8, z + t)], [(0, 1, 2) if s > 0 else (2, 1, 0)], .01, 'screen')
    with h.levels(0, 1):                                        # its frame: round the edge, and a post on each side
        h.sweep([(x + .004, -w, z), (x - .216, -w * .8, z + t), (x - .216, w * .8, z + t), (x + .004, w, z)], .010, 'paint', 4)
        for s in (-1, 1): h.sweep([(x - .22, s * w * 1.15, z), (x - .22, s * w * .8, z + t)], .009, 'paint', 4)


def turret(h, x, z, r, height, guns=1, back=True, y=0):
    """A glazed gun turret."""
    h.lathe([(0, r), (height * .45, r * .98), (height * .8, r * .72), (height, r * .25), (height + .01, 0)], 12, 'canopy', at(x, y, z, ry=-90)); d = -1 if back else 1
    for k in range(6): a = tau * k / 6; h.sweep([(x + r * q * cos(a), y + r * q * sin(a), z + height * e) for q, e in ((1.01, 0), (1.0, .45), (.75, .8), (.27, 1.0))], .016, 'paint', 4)
    for k in range(guns): q = (k - (guns - 1) / 2) * .22; h.tube((x + d * r * .5, y + q, z + height * .45), (x + d * (r + .75), y + q, z + height * .60), .022, 'steel', n=5)

"""Wheels, sprockets and tracks. A wheel lies about its own origin with the axle along y and its outer face to +y (left)."""
import math
from kit import *


def ring(m, r0, r1, y0, y1, n=20, bevel=0.0):
    p = [(r0, y0), (r1 - bevel, y0), (r1, y0 + bevel), (r1, y1 - bevel), (r1 - bevel, y1), (r0, y1), (r0, y0)] if bevel else [(r0, y0), (r1, y0), (r1, y1), (r0, y1), (r0, y0)]
    m.lathe(p, n, 'y', caps=False)


def road_wheel(m, r, width, tyre=.04, dish=.03, hub=.3, hub_out=.02, n=16, double=0.0, bolts=0, holes=0, tyre_mat='rubber', back=False):
    """a disc wheel with a tyre; double: the gap between two of them, width is over both. Of the inner one only the tread is there."""
    y1 = width / 2; w = (width - double) / 2 if double else width; ri = r - tyre
    with m.of(tyre_mat):
        m.lathe([(r, y1 - w), (r, y1 - .012), (r - .012, y1), (ri, y1)] if r > .25 else [(r, y1 - w), (r, y1 - .006), (ri, y1)], n, 'y', caps=False)
        if double: m.lathe([(r, -y1), (r, -y1 + w), (0, -y1 + w)] if r > .25 else [(r, -y1), (r, -y1 + w)], n, 'y', caps=False)
    prof = [(ri, y1 - .004), (ri * .86, y1 - dish), (r * hub, y1 - dish), (r * hub * .8, y1 + hub_out), (0, y1 + hub_out + .004)]
    if r < .2: del prof[1]
    if r > .38: prof.insert(1, (ri * .93, y1 - .004))
    m.lathe(prof, n, 'y', caps=False)
    if back: m.lathe([(0, -y1 + dish), (r, -y1 + dish)], n, 'y', caps=False)                  # its inner side, where one can see it
    for i in range(holes):
        a = TAU * (i + .5) / holes; q = ri * .62
        with m.of('dark'), m.drawn(), m.at((q * math.sin(a), y1 - dish + .006, q * math.cos(a)), rx=-90): m.lathe([(ri * .15, 0), (0, .0003)], 8, caps=False)
    for i in range(bolts):
        a = TAU * i / bolts; q = r * hub * .62
        with m.drawn(), m.at((q * math.sin(a), y1 + hub_out, q * math.cos(a)), rx=-90): m.lathe([(.013, -.001), (.011, .012)], 4, smooth=False)


def spokes(m, r0, r1, y0, y1, count, w0, w1, turn=0.0, back=False):
    """flat spokes from r0 to r1, w wide, between y0 and y1"""
    for i in range(count):
        a = TAU * i / count + turn; c, s = math.cos(a), math.sin(a)
        P = lambda r, o, y: (r * s + o * c, y, r * c - o * s)
        lo = [P(r0, -w0 / 2, y0), P(r1, -w1 / 2, y0), P(r1, w1 / 2, y0), P(r0, w0 / 2, y0)]; hi = [(x, y1, z) for x, _, z in lo]
        b, t = m.add(lo), m.add(hi)
        m.face(t); m.face(b[::-1]) if back else None
        m.face([b[0], b[1], t[1], t[0]]); m.face([b[2], b[3], t[3], t[2]])


def teeth(m, r0, r1, y, w, count, thick=.02, base=.05):
    for i in range(count):
        a = TAU * i / count
        P = lambda r, o, yy: ((r * math.sin(a) + o * math.cos(a)), yy, (r * math.cos(a) - o * math.sin(a)))
        a0, a1 = P(r0, -base / 2, y - thick / 2), P(r0, base / 2, y - thick / 2); b0, b1 = P(r0, -base / 2, y + thick / 2), P(r0, base / 2, y + thick / 2)
        t0, t1 = P(r1, 0, y - thick / 2), P(r1, 0, y + thick / 2)
        i_ = m.add([a0, a1, b0, b1, t0, t1])
        for f in ([i_[1], i_[4], i_[0]], [i_[2], i_[5], i_[3]], [i_[4], i_[5], i_[2], i_[0]], [i_[3], i_[5], i_[4], i_[1]]): m.face(f)


def idler_or_sprocket(m, r, width, rim=.06, hub=.09, hub_out=.05, count=6, n=20, tooth=0, tooth_out=.04, spoke=(.09, .06), rims=2, plate=False, thick=.022):
    """two rims on a spoked (or plated) wheel; tooth: how many teeth, 0 for an idler"""
    y = width / 2
    for k, e in enumerate((y, -y + thick) if rims == 2 else (thick / 2,)):
        if k == 0: ring(m, r - rim, r, e - thick, e, n)
        else: m.lathe([(r - rim, e), (r - rim if not plate else hub * .8, e - thick), (r, e - thick), (r, e), (r - rim, e)] if not plate else [(hub * .8, e - thick), (r, e - thick), (r, e), (hub * .8, e)], n, 'y', caps=False)
        if tooth and k == 0: teeth(m, r - .004, r + tooth_out, e - thick / 2, thick * .8, tooth, base=TAU * r / tooth * .55)
        if plate and k == 0: m.lathe([(r - rim, e - thick * .3), (hub * .88, e - thick * .3)] if e > 0 else [(hub * .88, e - thick * .7), (r - rim, e - thick * .7)], n, 'y', caps=False)
        elif k == 0: spokes(m, hub * .8, r - rim + .004, e - thick * 1.4, e - thick * .1, count, *spoke, back=True)
    m.lathe([(hub, -y * .8), (hub, y - thick * .2), (hub * .75, y + hub_out * .5), (hub * .5, y + hub_out), (0, y + hub_out)], max(8, n // 2), 'y', caps=False)


def holes(m, at, r, count, y, turn=0.0, n=7):
    """dark round holes in a wheel's face"""
    for i in range(count):
        a = TAU * i / count + turn
        with m.of('dark'), m.drawn(), m.at((at * math.sin(a), y, at * math.cos(a)), rx=-90): m.lathe([(r, 0), (0, .0005)], n, caps=False)


def track(m, outline, width, pitch, thick=.035, horn=0.0, horn_y=(0,), horn_w=.03, side=1, both=True, bulge=0.0):
    """The chain, every link with its own corners; m.next says where the next link has the same corner, so that the game can let it run.
    side: the outer edge, +1 left; both: the inner edge too, which one sees before the bow and behind the stern. Local y = 0 is the middle. The paint draws the link from the plate's own measure."""
    L = [0.0]; pts = outline + outline[:1]
    for a, b in zip(pts, pts[1:]): L.append(L[-1] + math.dist(a, b))
    n = round(L[-1] / pitch); real = L[-1] / n; at = []; k = 0
    for i in range(n):
        s = L[-1] * i / n
        while L[k + 1] < s: k += 1
        t = (s - L[k]) / (L[k + 1] - L[k]); at.append(tuple(p + (q - p) * t for p, q in zip(pts[k], pts[k + 1])))
    y = width / 2; h = real * .497
    corners = [(-h, -y, 0), (h, -y, 0), (h, y, 0), (-h, y, 0), (-h, -y, thick), (h, -y, thick), (h, y, thick), (-h, y, thick)]
    faces = [[4, 5, 6, 7], [3, 2, 1, 0], [6, 2, 3, 7] if side > 0 else [4, 0, 1, 5]]
    if bulge:                                                           # pressed links, arched outwards
        corners = [(-h, -y, 0), (h, -y, 0), (h, y, 0), (-h, y, 0), (-h, -y, thick * .3), (-h * .55, -y, thick + bulge), (h * .55, -y, thick + bulge), (h, -y, thick * .3)] + [(-h, y, thick * .3), (-h * .55, y, thick + bulge), (h * .55, y, thick + bulge), (h, y, thick * .3)]
        faces = [[4, 5, 9, 8], [5, 6, 10, 9], [6, 7, 11, 10], [3, 2, 1, 0]] + ([[3, 8, 9, 10, 11, 2]] if side > 0 or both else []) + ([[0, 1, 7, 6, 5, 4]] if side < 0 or both else [])
    elif both: faces.append([4, 0, 1, 5] if side > 0 else [6, 2, 3, 7])
    for hy in (horn_y if horn else ()):
        b = len(corners); corners += [(-h * .5, hy - horn_w, 0), (-h * .5, hy + horn_w, 0), (h * .5, hy + horn_w, 0), (h * .5, hy - horn_w, 0), (0, hy, -horn)]
        faces += [[b + 1, b + 2, b + 4], [b + 3, b, b + 4]]            # its two flanks; the narrow ends are left out
    frames = []
    for i in range(n):
        (x0, z0), (x1, z1) = at[i - 1], at[(i + 1) % n]; d = math.hypot(x1 - x0, z1 - z0); frames.append((at[i], (x1 - x0) / d, (z1 - z0) / d))
    def spot(i, c):
        (x, z), dx, dz = frames[i % n]; return (x + dx * c[0] - dz * c[2], c[1], z + dz * c[0] + dx * c[2])
    first = len(m.v)
    with m.of('track'):
        for i in range(n):
            q = m.add([spot(i, c) for c in corners])
            for f in faces: m.face([q[j] for j in f])
    m.link = [len(corners), len(faces)]
    k = len(corners); v = m.v[first:]
    m.next = [v[(i + k) % len(v)] - p for i, p in enumerate(v)]; m.pitch = real
    return n


def tracks(M, outline, y, width, pitch, **k):
    """both tracks as parts track_l and track_r"""
    for s, name in ((1, 'track_l'), (-1, 'track_r')):
        t = M.part(name, (0, 0, 0), 'hull')
        with t.at((0, s * y, 0)): n = track(t, outline, width, pitch, side=s, **k)
        M.props[name]['pitch'] = t.pitch
    M.slab = outline, y - width / 2, y + width / 2, k.get('thick', .035)
    return n


def wheels(M, make, places, y, name='wheel'):
    """places: (number, x, z). make(mesh) builds the first; the others share its mesh. The right ones are turned half round."""
    first = None
    for i, x, z in places:
        for side in 'lr':
            nm = f'{name}_{side}{i}'; o = (x, y if side == 'l' else -y, z)
            if first is None:
                first = nm; p = M.part(nm, o, 'hull')
                with p.at(o): make(p)
            else: M.same(nm, first, o, math.pi if side == 'r' else 0)

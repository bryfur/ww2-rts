"""Pieces of wheeled vehicles: tyres, bonnets, cabs, mudguards, bodies, tilts. As in parts.py, `p` is the kit.Part they are added to."""
import math
from kit import T, R, frame, plate, AXIS, Vector
from parts import ring, circle_bolts


def tyre(v, name, at, r, w, rim=.60, sides=18, dual=0.0, holes=6, dish=.05, hub=.26, paint='paint', tread=True, extra=None):
    """A wheel with a pneumatic tyre about y. dual: distance between the middles of twin tyres. rim: share of the radius. extra(p, h): more on its face."""
    p = v.part(name, at, radius=r); n = v.seg(sides); L = v.level; h = w / 2
    with p.at(T(*at)):
        o = dual / 2
        if L >= 2:
            k = [(-h - o, r), (h + o, r), (h + o, 0)] if L == 2 else [(h + o, r), (h + o, 0)]
            return p.lathe(k, max(6, n), axis='y', mat=['rubber'] * 2, lod=3) or p
        def one(y, face):
            prof = [(y - h, r * rim), (y - h, r * .90), (y - h * .72, r), (y + h * .72, r), (y + h, r * .90), (y + h, r * rim)]; ms = ['rubber'] * 5
            if L == 1: prof, ms = [(y - h, r), (y + h, r), (y + h, r * rim)], ['rubber'] * 2
            if face: prof += [(y + h - dish, r * (rim - .06)), (y + h - dish * 1.2, r * hub), (y + h - dish * .4, r * hub * .8), (y + h - dish * .4, 0)] if L == 0 else [(y + h - dish, 0)]; ms += [paint] * (4 if L == 0 else 1)
            p.lathe(prof, n, axis='y', mat=ms, lod=1)
        one(o, True)
        if dual: one(-o, False)
        if L == 0:
            with p.at(AXIS['y'], T(0, 0, o + h - dish * 1.1)): ring(p, holes, r * (rim + hub) * .52, r * .085, 'gap', 10, .012); circle_bolts(p, 6, r * hub * 1.18, .012, .012, .004)
            if tread:
                for y in ((o, -o) if dual else (0,)):
                    for i in range(sides * 2):
                        a = 2 * math.pi * i / (sides * 2)
                        with p.at(T(0, y, 0), R('Y', math.degrees(a))): p.box(-r * .030, r * .010, -h * .74, h * .74, r - .012, r + .002, 'gap', -1)
            if extra: extra(p, o + h)
    return p


def arch(hw, zb, zs, zt, r=.5, n=4):
    """Half a rounded cross-section from the foot up to the middle: (y, z)."""
    return [(hw, zb), (hw, zs)] + [(hw * (1 - r) + hw * r * math.cos(math.pi / 2 * k / n), zs + (zt - zs) * math.sin(math.pi / 2 * k / n)) for k in range(1, n)] + [(0, zt)]


def shell(p, stations, mat='paint', lod=3, caps='both', smooth=True):
    """A skin over arches: stations = [(x of the foot, x of the top, half width, z foot, z shoulder, z top)], from the back forward."""
    n = {0: 5, 1: 3}.get(p.v.level, 2); rings = []
    for x0, x1, hw, zb, zs, zt in stations:
        half = arch(hw, zb, zs, zt, .62, n); full = half + [(-y, z) for y, z in reversed(half[:-1])]
        rings.append([(x0 + (x1 - x0) * (z - zb) / max(.01, zt - zb), y, z) for y, z in full])
    p.loft(rings, mat, lod, caps, smooth)


def bonnet(p, st, side=True, louvres=16, z=None, handle=True, seam=True):
    """The engine's cover: stations as in shell; louvres painted on both sides between its middle stations."""
    shell(p, st)
    if p.v.level: return
    b, f = st[0], st[-1]
    for s in p.mirror():
        a, c = Vector((b[0], b[2], b[3])), Vector((f[0], f[2], f[3])); up = Vector((b[0], b[2], b[4]))
        with p.at(plate(c, a, c + (up - a), (.5, 0))):
            l = (a - c).length; h = min(b[4] - b[3], f[4] - f[3]); y = z if z is not None else h * .55
            for i in range(louvres):
                x = -l * .34 + l * .62 * i / (louvres - 1); p.box(x - .009, x + .007, y - h * .20, y + h * .20, 0, .008, 'gap', -1, 'z-'); p.box(x + .007, x + .016, y - h * .20, y + h * .20, 0, .012, 'paint', -1, 'z-')
            if seam: p.line([(-l * .48, h * .98), (l * .48, h * .98)], .010, closed=False, z=.004)


def grille(p, x0, x1, hw0, hw1, z0, z1, bars=13, mat='gap', bar='chrome', frame_='paint', horizontal=False):
    """The front of the radiator, painted on a leaning plane from (x0, z0) up to (x1, z1); half widths below and above."""
    a, b, c = (x0, -hw0, z0), (x0, hw0, z0), (x1, -hw0, z1); l = math.hypot(x1 - x0, z1 - z0)
    with p.at(plate(a, b, c, (.5, .5))):
        p.poly([(-hw0, -l / 2, .003), (hw0, -l / 2, .003), (hw1, l / 2, .003), (-hw1, l / 2, .003)], mat, -1)
        for i in range(bars):
            t = -1 + 2 * (i + .5) / bars
            if horizontal: y = t * l / 2; w = hw0 + (hw1 - hw0) * (t + 1) / 2; p.box(-w, w, y - l / bars * .22, y + l / bars * .22, .003, .010, bar, -1, 'z-')
            else: p.poly([(t * hw0 - .006, -l / 2, .010), (t * hw0 + .006, -l / 2, .010), (t * hw1 + .006, l / 2, .010), (t * hw1 - .006, l / 2, .010)], bar, -1)
        for s in (1, -1): p.poly([(s * hw0 - .012, -l / 2, .012), (s * hw0 + .012, -l / 2, .012), (s * hw1 + .012, l / 2, .012), (s * hw1 - .012, l / 2, .012)], frame_, -1)
        p.box(-hw1, hw1, l / 2 - .02, l / 2 + .02, 0, .012, frame_, -1, 'z-')


def cab(p, rings, windows=True, corner=.16, front=(.42, .30), doors=True, back=True, split=True, mat='paint', glass=True, sill=1, lod=3):
    """A closed cab. rings: [(x back, x front, half width, z)] from the bottom to the crown; windows sit between ring `sill` and the next."""
    n = {0: 4, 1: 2}.get(p.v.level, 1); out = []
    if p.v.level == 3: rings = [rings[0], rings[sill], rings[-2]]
    for x0, x1, hw, z in rings:
        c = min(corner, hw * .5, (x1 - x0) * .4); q = []
        for cx, cy, a0 in ((x1 - c, hw - c, 0), (x0 + c, hw - c, 90), (x0 + c, -hw + c, 180), (x1 - c, -hw + c, 270)):
            for k in range(n): a = math.radians(a0 + (90 * k / (n - 1) if n > 1 else 45)); q.append((cx + math.cos(a) * c * (1 if n > 1 else 1.2), cy + math.sin(a) * c * (1 if n > 1 else 1.2), z))
        out.append(q)
    p.loft(out, mat, lod, 'hi', True)
    if p.v.level or not windows: return
    (x0, x1, w0, z0), (u0, u1, w1, z1) = rings[sill], rings[sill + 1]; h = math.hypot(z1 - z0, x1 - u1)
    with p.at(plate((x1, -w0, z0), (x1, w0, z0), (u1, -w0, z1), (.5, .5))):                            # windscreen
        a, b = w0 - corner * .75, w1 - corner * .75
        p.poly([(-a, -h * .40, .004), (a, -h * .40, .004), (b, h * .40, .004), (-b, h * .40, .004)], 'glass', -1); p.line([(-a, -h * .40), (a, -h * .40), (b, h * .40), (-b, h * .40)], .014, 'gap', z=.006)
        if split: p.box(-.012, .012, -h * .42, h * .42, .004, .012, mat, -1, 'z-')
        for s in (1, -1): p.box(s * .22 - .006, s * .22 + .006, -h * .1, h * .40, .010, .016, 'steel', -1, 'z-')
    for s in p.mirror():
        hs = math.hypot(z1 - z0, w0 - w1); l = min(x1, u1) - max(x0, u0) - corner * 1.6
        with p.at(plate((x1, w0, z0), (x0, w0, z0), (x1, w1, z1), (.5, .5))):
            m = ((x1 + x0) / 2 - (min(x1, u1) + max(x0, u0)) / 2)
            q = [(-l / 2 + m, -hs * .42), (l / 2 + m, -hs * .42), (l / 2 + m, hs * .38), (-l / 2 + m + .06, hs * .38)]
            p.poly([(*a, .004) for a in q], 'glass', -1); p.line(q, .014, 'gap', z=.006)
        if doors:
            zb = rings[0][3] + .06; d = z0 - zb
            with p.at(plate((x1, rings[0][2], rings[0][3]), (x0, rings[0][2], rings[0][3]), (x1, w0, z0), (.5, .5))):
                p.line([(-l / 2 - .04, d * .52), (-l / 2 - .04, -d * .46), (l / 2 + .04, -d * .46), (l / 2 + .04, d * .52)], .010, closed=False)
                p.box(l / 2 - .10, l / 2 + .0, d * .30, d * .33, .0, .025, 'steel', -1, 'z-')
                for y in (-d * .3, d * .3): p.box(-l / 2 - .06, -l / 2 - .02, y - .03, y + .03, 0, .015, mat, -1, 'z-')
    if back:
        with p.at(plate((x0, w0, z0), (x0, -w0, z0), (u0, w0, z1), (.5, .55))): p.poly([(-.34, -.12, .004), (.34, -.12, .004), (.34, .12, .004), (-.34, .12, .004)], 'glass', -1); p.rect(.70, .26, w=.014, z=.006)


def mudguard(p, path, y0, y1, drop=.05, mat='paint', lod=2, t=.012, keep=None):
    """A mudguard along a path (x, z), from y0 (inside) to y1 (outside), its outer edge rounded down by `drop`. y may be negative with a mirror."""
    L = p.v.level
    if L == 3 and lod >= 2:                                      # only its shape from above
        xs = sorted(x for x, _ in path); z = max(q for _, q in path) - .03; a, b = xs[0] + .12, xs[-1] - .12; return p.poly([(a, y0, z), (b, y0, z), (b, y1, z), (a, y1, z)], mat, 3)
    pts = path if L == 0 or keep is None else [path[i] for i in keep]; m = len(pts); rings = []
    for i in range(m):
        a, b = pts[max(0, i - 1)], pts[min(m - 1, i + 1)]; dx, dz = b[0] - a[0], b[1] - a[1]; l = math.hypot(dx, dz); nx, nz = dz / l, -dx / l
        if nz < 0 and abs(nz) > .3: nx, nz = -nx, -nz
        x, z = pts[i]; at = lambda y, d: (x + nx * d, y, z + nz * d)
        top = [(y0, 0), (y1 - drop * 1.3, 0), (y1 - drop * .35, -drop * .35), (y1, -drop * 1.2)] if L == 0 else [(y0, 0), (y1 - drop * .5, 0), (y1, -drop * 1.3)] if L == 1 else [(y0, 0), (y1, 0)]
        rings.append([at(y, d) for y, d in top + ([(y1 - t, -drop * 1.2), (y1 - drop * .5, -drop * .35 - t), (y0, -t)] if L == 0 else [])])
    # the way goes from the front over the wheel to the back; outwards must be up
    p.loft(rings, mat, lod, 'both' if L == 0 else '', True, closed=L == 0)


def chassis(p, x0, x1, z=.74, w=.42, h=.17, mat='dark', lod=2):
    for s in (1, -1): p.box(x0, x1, s * w - .035, s * w + .035, z - h / 2, z + h / 2, mat, lod)
    for i in range(4): x = x0 + (x1 - x0) * (i + .5) / 4; p.box(x - .04, x + .04, -w, w, z - .06, z + .06, mat, 0)
def axle(p, x, r, half, mat='dark', ball=True):
    p.tube([(x, -half, r), (x, half, r)], .05, 5, mat, 0, caps=False)
    if ball: p.lathe([(-.14, 0), (-.08, .13), (.08, .13), (.14, 0)], 8, (x, 0, r), 'y', mat, 0)
    for s in (1, -1): p.box(x - .48, x + .48, s * half * .56 - .03, s * half * .56 + .03, r + .10, r + .17, mat, 0)


def body(p, x0, x1, hw, z, h, boards=3, posts=4, mat='boards', post='paint', tail=True, floor='boards', beams=4, lod=3, t=.035, front=True, stakes=0.0):
    """An open lorry body: floor, sideboards of `boards` planks between posts. x0 rear, x1 front; z floor, h height of the sides."""
    L = p.v.level
    if L < 3: p.box(x0, x1, -hw, hw, z - .05, z, floor, lod)
    walls = [((x0, x1), (hw - t, hw)), ((x0, x1), (-hw, -hw + t))] + ([((x1 - t, x1), (-hw + t, hw - t))] if front else []) + ([((x0, x0 + t), (-hw + t, hw - t))] if tail else [])
    if L == 3: p.box(x0, x1, -hw, hw, z - .05, z + h, mat, 3)
    for (a, b), (c, d) in walls if L < 3 else (): p.box(a, b, c, d, z - .02, z + h, mat, lod, 'z-')
    if L == 0:
        for i in range(beams): x = x0 + (x1 - x0) * (i + .5) / beams; p.box(x - .04, x + .04, -hw * .92, hw * .92, z - .16, z - .05, 'dark', 0, 'z+')
        for i in range(1, boards):
            zz = z + h * i / boards
            for y, sg in ((hw, 1), (-hw, -1)): p.box(x0, x1, min(y, y + sg * .003), max(y, y + sg * .003), zz - .006, zz + .006, 'gap', -1); yy = y - sg * t; p.box(x0, x1, min(yy, yy - sg * .003), max(yy, yy - sg * .003), zz - .006, zz + .006, 'gap', -1)
            for x, sg in ((x0, -1), (x1, 1)): p.box(min(x, x + sg * .003), max(x, x + sg * .003), -hw, hw, zz - .006, zz + .006, 'gap', -1)
        for i in range(9): y = -hw + 2 * hw * (i + 1) / 10; p.box(x0 + .03, x1 - .03, y - .005, y + .005, z, z + .003, 'gap', -1)
        for i in range(posts):
            x = x0 + .04 + (x1 - x0 - .08) * i / (posts - 1)
            for s in (1, -1): p.box(x - .025, x + .025, min(s * hw, s * (hw + .02)), max(s * hw, s * (hw + .02)), z - .10, z + h + stakes, post, 0, 'z- y-' if s > 0 else 'z- y+')
        for s in (1, -1):
            p.box(x0 - .02, x0, s * hw * .62 - .025, s * hw * .62 + .025, z - .1, z + h, post, 0, 'z- x+')
            for i in range(posts - 1): x = x0 + (x1 - x0) * (i + .5) / (posts - 1); p.box(x - .05, x + .05, min(s * hw, s * (hw + .015)), max(s * hw, s * (hw + .015)), z + h - .07, z + h - .03, 'steel', -1)


def tilt(p, x0, x1, hw, z0, z1, zt, bows=4, mat='tilt', sag=.035, r=.55, lod=3, open_back=False, windows=False):
    """A canvas over bows, from z0 at the sides to zt in the middle; between the bows it hangs in a little."""
    L = p.v.level; k = {0: 5, 1: 3}.get(L, 2); xs = []
    for i in range(bows):
        x = x0 + (x1 - x0) * i / (bows - 1); xs.append((x, 0))
        if i < bows - 1 and L == 0: xs.append((x + (x1 - x0) / (bows - 1) / 2, sag))
    if L >= 2: xs = [(x0, 0), (x1, 0)]
    rings = []
    for x, d in xs:
        half = arch(hw - d * .7, z0, z1, zt - d, r, k)
        if d: half[0] = (hw, z0)
        rings.append([(x, y, z) for y, z in half + [(-y, z) for y, z in reversed(half[:-1])]])
    p.loft(rings, mat, lod, 'both', True)
    if L: return
    for i in range(bows):                                        # the bows press through; ropes at the foot; seams
        x = x0 + (x1 - x0) * i / (bows - 1); half = arch(hw + .003, z0, z1, zt + .003, r, 8); full = half + [(-y, z) for y, z in reversed(half[:-1])]
        for a, b in zip(full, full[1:]): p.poly([(x - .012, a[0], a[1]), (x + .012, a[0], a[1]), (x + .012, b[0], b[1]), (x - .012, b[0], b[1])], mat, -1)
    for s in (1, -1):
        n = int((x1 - x0) / .28)
        for i in range(n): x = x0 + (x1 - x0) * (i + .5) / n; p.box(x - .006, x + .006, min(s * hw, s * (hw + .006)), max(s * hw, s * (hw + .006)), z0 - .10, z0 + .06, 'rope', -1)
    w = hw * .80
    if open_back:
        with p.at(frame((x0, 0, 0), (-1, 0, 0))): p.poly([(-w, z0 + .02, .004), (w, z0 + .02, .004), (w, z1 + .02, .004), (w * .8, zt - .16, .004), (-w * .8, zt - .16, .004), (-w, z1 + .02, .004)], 'dark', -1)
    else:
        with p.at(frame((x0, 0, 0), (-1, 0, 0))): p.line([(0, z0), (0, zt - .05)], .012, closed=False, z=.004); p.line([(-w, z0), (-w, z1)], .008, closed=False, z=.004); p.line([(w, z0), (w, z1)], .008, closed=False, z=.004)
    if windows:
        for s in p.mirror():
            for i in range(bows - 1):
                x = x0 + (x1 - x0) * (i + .5) / (bows - 1)
                with p.at(frame((x, hw - sag * .7, (z0 + z1) / 2 + .06), (0, 1, 0))): p.poly([(-.26, -.16, .012), (.26, -.16, .012), (.26, .16, .012), (-.26, .16, .012)], 'gap', -1); p.box(-.28, .28, .15, .24, .0, .03, mat, -1, 'z-')


def steering(p, at, r=.21, lean=38):
    x, y, z = at
    with p.at(T(x, y, z), R('Y', -lean)):
        p.tube([(math.cos(2 * math.pi * i / 8) * r, math.sin(2 * math.pi * i / 8) * r, 0) for i in range(8)], .014, 3, 'black', 0, closed=True); p.tube([(0, 0, 0), (.02, 0, -.5)], .02, 4, 'dark', 0, caps=False)
        for a in (0, 120, 240): p.tube([(0, 0, 0), (math.cos(math.radians(a)) * r, math.sin(math.radians(a)) * r, 0)], .010, 3, 'black', 0, caps=False)
def seat(p, x, y, z, w=.46, d=.44, h=.48, mat='leather', lod=0):
    """A padded seat facing forward: cushion top at z."""
    p.box(x - d / 2, x + d / 2, y - w / 2, y + w / 2, z - .12, z, mat, lod, 'z-'); p.box(x - d / 2 - .10, x - d / 2, y - w / 2, y + w / 2, z - .10, z + h, mat, lod, 'z-', top=(x - d / 2 - .18, x - d / 2 - .10, y - w / 2, y + w / 2))
def bumper(p, x, hw, z, h=.11, t=.045, bend=.10, mat='paint'):
    p.prism([(x, -hw * .75), (x, hw * .75), (x - bend, hw), (x - bend - t, hw), (x - t, hw * .75), (x - t, -hw * .75), (x - bend - t, -hw), (x - bend, -hw)] if p.v.level == 0 else [(x, -hw), (x, hw), (x - t, hw), (x - t, -hw)], z - h / 2, z + h / 2, 'z', mat, 1)
def crate(p, x, y, z, l=.6, w=.36, h=.28, mat='crate', turn=0, lod=1):
    with p.at(T(x, y, z), R('Z', turn)):
        p.box(-l / 2, l / 2, -w / 2, w / 2, 0, h, mat, lod, 'z-')
        for a in (-l * .36, l * .36): p.box(a - .03, a + .03, -w / 2 - .004, w / 2 + .004, 0, h + .004, 'boards', -1)
def barrel_(p, x, y, z, r=.29, h=.88, mat='paint'):
    """A 200 l fuel drum, standing."""
    p.lathe([(0, r), (h * .33, r), (h * .35, r * 1.03), (h * .37, r), (h * .63, r), (h * .65, r * 1.03), (h * .67, r), (h, r), (h, 0)] if p.v.level == 0 else [(0, r), (h, r), (h, 0)], p.v.seg(12), (x, y, z), mat=mat, lod=1)
def sack(p, x, y, z, l=.6, w=.36, h=.2, turn=0):
    with p.at(T(x, y, z), R('Z', turn)): p.convex([(sx * l / 2, sy * w * .32, h * .5) for sx in (1, -1) for sy in (1, -1)] + [(sx * l * .36, sy * w * .5, q) for sx in (1, -1) for sy in (1, -1) for q in (h * .18, h * .62)] + [(sx * l * .28, sy * w * .28, q) for sx in (1, -1) for sy in (1, -1) for q in (0, h)], 'sack', 0)
def number_plate(p, w=.46, h=.11):
    """In a plate's frame: white with dark strokes; no real number."""
    p.poly([(-w / 2, -h / 2, .004), (w / 2, -h / 2, .004), (w / 2, h / 2, .004), (-w / 2, h / 2, .004)], 'white', -1); p.digits('117042', h * .62, 'black', .0055)

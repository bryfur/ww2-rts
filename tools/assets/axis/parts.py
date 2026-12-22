"""Pieces that many vehicles share. `p` is the kit.Part they are added to; things that sit on a plate are drawn in the frame in force
(x right, y up the plate, z out of it), so call them within `with p.at(frame(...))`. Sizes in metres; where nothing else is said they are guesses from photographs."""
import math
from kit import T, R, frame, AXIS


# ---- Running gear -------------------------------------------------------------------------------------------------------------------
def road_wheel(v, name, at, r, w, gap=0.0, rubber=.18, dish=.03, hub=.26, sides=14, holes=0, bolts=8, paint='paint', spokes=0, hub_out=.02, hole_r=.09, hole_at=.58, wedge=0.0):
    """A rubber-tyred steel wheel about y. w: its whole width; gap: between the tyres of a double wheel (0: a single one). rubber: share of the radius that is tyre.
    holes and bolts are painted on; spokes > 0 cuts nothing, but draws that many ribs."""
    p = v.part(name, at, radius=r); n = v.seg(sides); L = v.level; h = w / 2; a = gap / 2; ri = r * (1 - rubber)
    with p.at(T(*at)):
        if L >= 2: p.disc_y(h, r, n, 'rubber', 2); return p
        if L == 1: p.lathe([(-h, r), (h, r), (h, ri), (h - dish * .5, 0)], n, axis='y', mat=['rubber', 'rubber', paint], lod=1)
        elif gap:                                                # two tyres; nobody sees the inner faces
            p.lathe([(a, r), (h, r), (h, ri), (h - dish, r * (hub + .10)), (h + hub_out, r * hub), (h + hub_out, 0)], n, axis='y', mat=['rubber', 'rubber', paint, paint, paint])
            p.lathe([(-h, r), (-a, r), (-a, r * .5)], n, axis='y', mat=['rubber', paint])
        else: p.lathe([(-h, r * .5), (-h, r), (h, r), (h, ri), (h - dish, r * (hub + .10)), (h + hub_out, r * hub), (h + hub_out, 0)], n, axis='y', mat=[paint, 'rubber', 'rubber', paint, paint, paint])
        if L: return p
        k0 = r * (hub + .10); slope = dish / (ri - k0)                # the face falls from the tyre to the hub
        with p.at(AXIS['y'], T(0, 0, h - dish)):
            ring(p, holes, r * hole_at, r * hole_r, 'gap', 12, .004 + slope * (r * hole_at - k0), slope, wedge); circle_bolts(p, bolts, r * (hub + .06), .010)
            for i in range(spokes):
                with p.at(R('Z', 360 / spokes * i)): p.box(r * hub, ri * .95, -.012, .012, 0, .012, paint, -1, 'z-')
    return p


def ring(p, n, at, r, mat, sides=10, z=.003, slope=0.0, wedge=0.0):
    """n round holes painted on a circle; on a dished wheel the surface rises by `slope` for every metre outwards. wedge: openings between spokes, drawn out that much along the circle."""
    for i in range(n):
        a = 2 * math.pi * i / n; pts = []
        for k in range(sides):
            b = 2 * math.pi * (k + .5) / sides; q = at + math.copysign(abs(math.cos(b)) ** (.6 if wedge else 1), math.cos(b)) * r; t = a + math.copysign(abs(math.sin(b)) ** (.6 if wedge else 1), math.sin(b)) * (wedge or r / at)
            pts.append((math.cos(t) * q, math.sin(t) * q, z + slope * (q - at)))
        p.poly(pts, mat, -1)
def circle_bolts(p, n, at, r=.010, h=.008, z=0.0, turn=0.0): p.bolts([(math.cos(2 * math.pi * (i + turn) / n) * at, math.sin(2 * math.pi * (i + turn) / n) * at, z) for i in range(n)], r=r, h=h)


def sprocket(v, name, at, r, w, teeth, windows=6, hub=.38, sides=16, face=.0, tooth=.05):
    """The toothed driving wheel: two toothed rings on a drum. r: to the tips of the teeth."""
    p = v.part(name, at, radius=r); n = v.seg(sides); L = v.level; h = w / 2; rr = r - tooth + .005
    with p.at(T(*at)):
        if L >= 2: p.disc_y(h, r, n, 'steel', 2); return p
        if L == 0:
            for s, skip in ((1, ''), (-1, '')):
                k = teeth; pts = []
                for i in range(k):
                    for da, q in ((-.27, r - tooth), (0, r)): a = 2 * math.pi * (i + .25 + da) / k; pts.append((math.cos(a) * q, math.sin(a) * q))
                y0, y1 = (h - .022, h) if s > 0 else (-h, -h + .022)
                p.prism(pts, y0, y1, 'y', ['steel'] * (2 * k) + ['paint'], 0, skip='lo' if s > 0 else 'hi')
            p.lathe([(-h, rr * .8), (h, rr * .8)], n, axis='y', mat='paint')
            p.lathe([(h, rr * .86), (h + face, r * hub * 1.25), (h + face + .03, r * hub), (h + face + .045, r * hub * .8), (h + face + .045, 0)], n, axis='y')
        else: p.lathe([(-h, r * .93), (h, r * .93), (h + face + .03, r * hub), (h + face + .03, 0)], n, axis='y', mat=['steel', 'paint', 'paint'], lod=1)
        k0, k1 = r * hub * 1.25, rr * .86; sl = -face / (k1 - k0)
        with p.at(AXIS['y'], T(0, 0, h)): ring(p, windows, r * .64, r * .13, 'gap', 8, .003 - sl * (k1 - r * .64), sl)
        with p.at(AXIS['y'], T(0, 0, h + face + .03)): circle_bolts(p, 10, r * hub * .9)
    return p


def spoked_idler(v, name, at, r, w, spokes=8, sides=15, tube=.028):
    """The rear wheel of the Panzer IV: a steel rim on welded spokes, open between them."""
    p = v.part(name, at, radius=r); n = v.seg(sides); L = v.level; h = w / 2
    with p.at(T(*at)):
        if L >= 2: p.disc_y(h, r, n, 'steel', 2); return p
        if L == 1: p.lathe([(-h, r), (h, r), (h * .6, r * .84), (h + .02, 0)], n, axis='y', mat=['steel', 'paint', 'paint'], lod=1); return p
        p.lathe([(-h, r * .86), (-h, r), (h, r), (h, r * .84), (-h, r * .86)], n, axis='y', mat=['paint', 'steel', 'paint', 'paint'])
        p.lathe([(-h, r * .24), (h, r * .24), (h + .03, r * .20), (h + .03, 0)], v.seg(10), axis='y')
        for y in (h * .4,):
            for i in range(spokes): a = 2 * math.pi * i / spokes; p.tube([(math.cos(a) * r * .2, y, math.sin(a) * r * .2), (math.cos(a) * r * .88, y, math.sin(a) * r * .88)], tube, 3, 'paint', caps=False)
    return p


def disc_idler(v, name, at, r, w, windows=8, sides=16, dish=.04, hub=.25, win_r=.13, win_at=.62, mat='paint'):
    p = v.part(name, at, radius=r); n = v.seg(sides); L = v.level; h = w / 2
    with p.at(T(*at)):
        if L >= 2: p.disc_y(h, r, n, 'steel', 2); return p
        prof = [(-h, 0), (-h, r), (h, r), (h, r * .86), (h - dish, r * .80), (h - dish, r * (hub + .08)), (h + .01, r * hub), (h + .02, 0)] if L == 0 else [(-h, r), (h, r), (h - dish, r * .8), (h + .02, 0)]
        p.lathe(prof, n, axis='y', mat=([mat, 'steel', mat, mat, mat, mat, mat] if L == 0 else ['steel', mat, mat]), lod=1)
        with p.at(AXIS['y'], T(0, 0, h - dish + .001)): ring(p, windows, r * win_at, r * win_r, 'gap', 8)
    return p


def roller(v, name, at, r, w, sides=10, rubber=True):
    p = v.part(name, at, radius=r); n = v.seg(sides); h = w / 2; m = 'rubber' if rubber else 'steel'
    with p.at(T(*at)):
        if v.level >= 2: return p
        p.lathe([(-h, r), (h, r), (h, r * .72), (h - .01, 0)] if v.level == 0 else [(-h, r), (h, r), (h, 0)], n, axis='y', mat=[m, m, 'paint'] if v.level == 0 else [m, 'paint'], lod=1)
    return p


def gear(v, wheels, y, track_w, pitch, thick, link, sides=('l', 'r')):
    """The tracks round wheels = [(x, z, r)] in the order of kit.way, r to the inner face of the track. link(p, pitch, w, thick): one link.
    Near: real links; then a band; at level 3 solid from side to side, with the wheels painted on it."""
    from kit import way, belt
    pts = way(wheels); n = round(sum(math.dist(a, b) for a, b in zip(pts, pts[1:] + pts[:1])) / pitch)
    if v.level == 0:
        P, real = belt(pts, n); link(v.part('link'), real, track_w, thick)
        for s in sides: v.tracks.append(dict(name='track_' + s, points=P, y=y if s == 'l' else -y, side=1 if s == 'l' else -1, pitch=real))
        return n
    if v.level < 3:                                             # open: one sees the ground and the hull between the wheels
        q = simplify(pts, 22 if v.level == 1 else 11); k = len(q)
        for s in sides:
            c = y if s == 'l' else -y; rings = []
            for i in range(k):
                dx, dz = q[(i + 1) % k][0] - q[i - 1][0], q[(i + 1) % k][1] - q[i - 1][1]; l = math.hypot(dx, dz); o = (dz / l * thick, -dx / l * thick); x, z = q[i]; w = track_w / 2
                rings.append([(x, c - w, z), (x + o[0], c - w, z + o[1]), (x + o[0], c + w, z + o[1]), (x, c + w, z)])
            v.part('track_' + s).loft(rings + rings[:1], 'track', 2, '')
        return n
    out = [(x, z, q + thick) for x, z, q in wheels]
    hullpts = simplify(way(out), 7)
    for s in sides:
        p = v.part('track_' + s); sg = 1 if s == 'l' else -1; y0, y1 = sorted((sg * (y - track_w / 2), sg * (y + track_w / 2)))
        p.prism(hullpts, y0, y1, 'y', ['track'] * len(hullpts) + ['dark'], 3, skip='lo' if sg > 0 else 'hi')
    return n


def simplify(pts, n):
    """Leaves n points of a closed outline, those whose loss would hurt most."""
    p = list(pts)
    while len(p) > n:
        cost = [abs((p[i - 1][0] - p[i][0]) * (p[(i + 1) % len(p)][1] - p[i][1]) - (p[i - 1][1] - p[i][1]) * (p[(i + 1) % len(p)][0] - p[i][0])) for i in range(len(p))]
        p.pop(cost.index(min(cost)))
    return p


def link_german(p, pitch, w, t):
    """A cast link: a plate with a bar across it (12 triangles). The openings and the joint are painted."""
    a = pitch / 2; h = w / 2
    p.prism([(-a, 0), (a, 0), (a * .38, t), (-a * .30, t)], -h, h, 'y', 'track', 1)
    with p.at(T(-a * .66, 0, t * .42)):
        for y in (-h * .62, 0, h * .62): p.box(-a * .22, a * .10, y - h * .20, y + h * .20, 0, t * .12, 'gap', -1, 'z-')
    for y in (-h * .98, h * .98): p.box(-a * .9, a * .9, min(y, y * 1.02), max(y, y * 1.02), -.001, t * .35, 'gap', -1)


# ---- On plates ----------------------------------------------------------------------------------------------------------------------
def hatch(p, w, h, t=.018, r=.04, hinge='left', lod=0, handle=True, port=False, mat='paint', bolts=False):
    """A flap in its frame, with hinges on one side, a grip and perhaps a round signal port."""
    p.slab(w, h, t, r, mat, lod, edge=.006); p.rect(w + .012, h + .012, w=.010)
    s = {'left': (-1, 0), 'right': (1, 0), 'up': (0, 1), 'down': (0, -1)}[hinge]
    for k in (-.3, .3):
        x, y = (s[0] * (w / 2 + .01), k * h) if s[0] else (k * w, s[1] * (h / 2 + .01)); a, b = (.03, .035) if s[0] else (.035, .03)
        with p.at(T(x, y, 0)): p.box(-a, a, -b * .6, b * .6, 0, t + .010, mat, 0, 'z-')
    if handle and p.v.level == 0:
        x, y = (-s[0] * w * .33, 0) if s[0] else (0, -s[1] * h * .33); d = (0, .06) if s[0] else (.06, 0)
        p.tube([(x - d[0], y - d[1], t), (x - d[0], y - d[1], t + .03), (x + d[0], y + d[1], t + .03), (x + d[0], y + d[1], t)], .008, 4, mat, -1)
    if port:
        with p.at(T(0, 0, t)): p.lathe([(0, .085), (.012, .080), (.012, 0)], p.v.seg(10), mat=mat, lod=-1)


def lid(p, pts, z, hinge, deg=105, t=.016, r=.02, grip=True, mat='paint', hole=.80, number=None):
    """A door in a roof that the game opens: a part hatch_N on p, shut in the model. pts: its outline (x, y) at the height z, in vehicle coordinates; hinge: the side it turns
    about, 'front', 'back', 'left' or 'right'. Under it lies a dark opening. Only near; further off the roof is whole and the door painted."""
    v = p.v
    if v.level: return
    xs, ys = [q[0] for q in pts], [q[1] for q in pts]; cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
    at, turn = {'front': ((max(xs), cy, z), (0, deg, 0)), 'back': ((min(xs), cy, z), (0, -deg, 0)), 'left': ((cx, max(ys), z), (-deg, 0, 0)), 'right': ((cx, min(ys), z), (deg, 0, 0))}[hinge]
    n = number or 1 + sum(k.startswith('hatch_') for k in v.parts); d = v.part(f'hatch_{n}', at, p.name, stow=[0.0, 0.0, 0.0, *map(float, turn)])
    d.prism([tuple(q) for q in pts], z + .001, z + .001 + t, 'z', mat)
    with p.at(T(0, 0, z + .002)): p.poly([(cx + (x - cx) * hole, cy + (y - cy) * hole, 0) for x, y in (pts if sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(pts, pts[1:] + pts[:1])) > 0 else pts[::-1])], 'dark', -1)
    ax, ay = (0, 1) if hinge in ('front', 'back') else (1, 0)
    for k in (-.55, .55): x, y = at[0] + ax * k * (max(xs) - min(xs)) / 2, at[1] + ay * k * (max(ys) - min(ys)) / 2; p.box(x - .03, x + .03, y - .03, y + .03, z, z + t + .008, mat, 0, 'z-')
    if grip: gx, gy = cx + (cx - at[0]) * .35, cy + (cy - at[1]) * .35; d.tube([(gx - ax * .05, gy - ay * .05, z + t), (gx - ax * .05, gy - ay * .05, z + t + .03), (gx + ax * .05, gy + ay * .05, z + t + .03), (gx + ax * .05, gy + ay * .05, z + t)], .008, 4, mat, -1)
def box_lid(p, x, y, w, l, z, hinge, **k): lid(p, [(x - l / 2, y - w / 2), (x + l / 2, y - w / 2), (x + l / 2, y + w / 2), (x - l / 2, y + w / 2)], z, hinge, **k)
def half_lids(p, x, y, r, z, split='y', n=6):
    """The two leaves of a round hatch; split 'y': they part along the line of driving and fall to the sides, 'x': to front and back."""
    for s in (1, -1):
        a0 = 0 if split == 'y' else -90; a = [math.radians(a0 + (180 * i / n if s > 0 else 180 + 180 * i / n)) for i in range(n + 1)]
        lid(p, [(x + math.cos(q) * r + (0 if split == 'y' else s * .004), y + math.sin(q) * r + (s * .004 if split == 'y' else 0)) for q in a], z, ('left' if s > 0 else 'right') if split == 'y' else ('front' if s > 0 else 'back'))


def visor(p, w=.24, h=.10, t=.045, mat='paint', slit=True, lod=0):
    """A bulging vision flap with a slit."""
    p.convex([(sx * w / 2, sy * h / 2, 0) for sx in (1, -1) for sy in (1, -1)] + [(sx * w * .36, sy * h * .30, t) for sx in (1, -1) for sy in (1, -1)], mat, lod, skip=lambda n, c: n.z < -.5)
    p.rect(w + .03, h + .03, w=.012)
    if slit: p.box(-w * .30, w * .30, -.006, .006, t - .002, t + .001, 'gap', -1, 'z-')


def slit(p, w=.12, mat='paint'): p.box(-w * .7, w * .7, -.03, .03, 0, .012, mat, -1, 'z-'); p.box(-w / 2, w / 2, -.007, .007, .012, .014, 'gap', -1, 'z-')


def louvres(p, w, h, n, frame_=.03, t=.03, mat='paint', deep='dark'):
    """An opening with slats, on a plate: a frame, dark inside, n slats that lean."""
    p.poly([(-w / 2, -h / 2, .002), (w / 2, -h / 2, .002), (w / 2, h / 2, .002), (-w / 2, h / 2, .002)], deep, 0)
    step = h / n
    for i in range(n):
        y = -h / 2 + step * (i + .5)
        p.add([(-w / 2, y - step * .42, .006), (w / 2, y - step * .42, .006), (w / 2, y + step * .30, t), (-w / 2, y + step * .30, t)], [(0, 1, 2, 3)], mat, lod=0)
        p.add([(-w / 2, y + step * .30, t), (w / 2, y + step * .30, t), (w / 2, y + step * .36, .004), (-w / 2, y + step * .36, .004)], [(0, 1, 2, 3)], deep, lod=-1)
    f = frame_
    for x0, x1, y0, y1 in ((-w / 2 - f, -w / 2, -h / 2 - f, h / 2 + f), (w / 2, w / 2 + f, -h / 2 - f, h / 2 + f), (-w / 2, w / 2, -h / 2 - f, -h / 2), (-w / 2, w / 2, h / 2, h / 2 + f)): p.box(x0, x1, y0, y1, 0, t, mat, -1, 'z-')


def cupola(p, at, r, h, visors=5, turn=0.0, lod=3, sides=14, lids='two', base=None, drop=.12):
    """A drum with vision ports all round and a lid of two halves."""
    n = p.v.seg(sides); L = p.v.level; b = base or r
    prof = [(-drop, b * 1.02), (h * .38, r), (h * .40, r * 1.05), (h * .56, r * 1.05), (h * .58, r * .97), (h * .92, r * .97), (h, r * .90), (h, 0)]
    if L == 1: prof = [(-drop, b), (h * .5, r * 1.03), (h, r * .92), (h, 0)]
    if L >= 2: prof = [(-drop, b), (h, r * .95), (h, 0)]
    p.lathe(prof, n, at, lod=lod, smooth=True)
    x, y, z = at
    for i in range(visors):
        a = 2 * math.pi * (i + turn) / visors
        with p.at(T(x, y, z), R('Z', math.degrees(a)), frame((r * 1.05, 0, h * .48), (1, 0, 0))): p.box(-.10, .10, -h * .09, h * .09, -.01, .018, 'paint', 0, 'z-'); p.box(-.075, .075, -.010, .010, .018, .020, 'gap', -1, 'z-')
    if lids == 'two': half_lids(p, x, y, r * .80, z + h)
    else: lid(p, [(x + math.cos(2 * math.pi * i / 10) * r * .72, y + math.sin(2 * math.pi * i / 10) * r * .72) for i in range(10)], z + h, 'back')


# ---- Carried about ------------------------------------------------------------------------------------------------------------------
def headlamp(p, at, r=.085, cover=False, stalk=.10, lod=1, mat='paint', facing='x'):
    x, y, z = at
    p.lathe([(-.10, 0), (-.095, r * .45), (-.03, r * .95), (.02, r), (.02, r * .9), (.025, 0)][0 if p.v.level == 0 else 1:], p.v.seg(9), at, facing, [mat, mat, mat, mat, 'lamp' if not cover else 'leather'][0 if p.v.level == 0 else 1:], lod)
    p.tube([(x - .03, y, z - r * .8), (x - .03, y, z - r - stalk)], .014, 4, mat, 0, caps=False)


def shovel(p, n=5):
    """Lying along x in its frame, 1.1 m long."""
    p.tube([(-.55, 0, .03), (.25, 0, .03)], .017, n, 'wood', 0); p.box(.25, .55, -.10, .10, .012, .035, 'steel', 0, 'z-', top=(.25, .50, -.085, .085)); p.box(-.60, -.55, -.06, .06, .015, .045, 'wood', 0, 'z-')
def axe(p): p.tube([(-.42, 0, .03), (.42, 0, .03)], .016, 5, 'wood', 0); p.box(.32, .40, -.14, .05, .015, .045, 'steel', 0, 'z-')
def bar(p, l=1.3, r=.014, mat='steel'): p.tube([(-l / 2, 0, .03), (l / 2, 0, .03)], r, 4, mat, 0)
def clamps(p, xs, w=.05, h=.05): [p.box(x - .015, x + .015, -w, w, 0, h, 'paint', -1, 'z-') for x in xs]
def jack(p):
    """The 10 t lifting jack: a foot, a housing, a rack with a claw; 0.75 m."""
    p.box(-.38, .30, -.035, .035, .02, .09, 'steel', 0, 'z-'); p.box(-.40, -.08, -.075, .075, 0, .12, 'steel', 0, 'z-', top=(-.36, -.10, -.05, .05)); p.box(.28, .38, -.06, .06, 0, .10, 'steel', 0, 'z-')
def block(p, w=.32, d=.22, h=.14):
    p.box(-w / 2, w / 2, -d / 2, d / 2, 0, h, 'wood', 0, 'z-')
    for x in (-w * .32, w * .32): p.box(x - .012, x + .012, -d / 2 - .004, d / 2 + .004, 0, h + .004, 'steel', -1, 'z-')
def extinguisher(p): p.lathe([(-.22, 0), (-.21, .05), (-.18, .062), (.14, .062), (.18, .04), (.23, .018), (.23, 0)], p.v.seg(8), (0, 0, .065), 'x', 'paint', 0)
def chest(p, l, w, h, mat='paint', lod=1):
    """A sheet-metal or wooden box, its lid drawn."""
    p.box(-l / 2, l / 2, -w / 2, w / 2, 0, h, mat, lod, 'z-')
    if p.v.level == 0:
        p.box(-l / 2 - .004, l / 2 + .004, -w / 2 - .004, w / 2 + .004, h * .78, h * .80, 'gap', -1)
        for x in (-l * .3, l * .3): p.box(x - .015, x + .015, w / 2, w / 2 + .01, h * .62, h * .86, 'steel', -1)
def jerrycan(p, white=False):
    """The 20 l can: 0.47 by 0.345 by 0.165 m (Wehrmacht-Einheitskanister, 1937), standing, narrow side forward."""
    p.convex([(sx * .172, sy * .082, z) for sx in (1, -1) for sy in (1, -1) for z in (0, .36)] + [(sx * .13, sy * .07, .42) for sx in (1, -1) for sy in (1, -1)], 'paint', 0); p.tube([(-.09, 0, .42), (-.09, 0, .465), (.10, 0, .465), (.10, 0, .42)], .012, 4, 'paint', 0)
    with p.at(frame((0, .083, .19), (0, 1, 0))): p.line([(-.13, -.12), (.13, .12)], .02, 'paint', False, .004); p.line([(.13, -.12), (-.13, .12)], .02, 'paint', False, .0045)
    if white:
        with p.at(frame((0, .083, .19), (0, 1, 0))): p.cross(.24)
def cable(p, path, r=.014, ends=True, n=5):
    p.tube(path, r, n, 'rope', 0)
def tarpaulin(p, l, r, mat='canvas', straps=2, lod=0, n=8):
    """A rolled sheet, along x, lying on its plate."""
    p.lathe([(-l / 2, 0), (-l / 2, r * .85), (-l * .46, r), (l * .46, r * .97), (l / 2, r * .85), (l / 2, 0)], p.v.seg(n), (0, 0, r * .9), 'x', mat, lod)
    for i in range(straps): x = -l * .3 + l * .6 * i / max(1, straps - 1); p.lathe([(x - .015, r * 1.02), (x + .015, r * 1.02)], 12, (0, 0, r * .9), 'x', 'leather', -1)
def muffler(p, a, b, r, bands=3, lod=1, n=10, mat='rust'):
    """A silencer drum from a to b."""
    import mathutils
    a, b = mathutils.Vector(a), mathutils.Vector(b); d = (b - a).normalized(); l = (b - a).length
    p.tube([a, a + d * .03, b - d * .03, b], r, p.v.seg(n), mat, lod)
    for i in range(bands): c = a + d * l * (i + .5) / bands; p.tube([c - d * .02, c + d * .02], r * 1.03, 16, 'paint', -1)
def antenna(v, name, at, h=2.0, parent='hull', r=.011, lod=0):
    """The rod of the wireless; its foot at `at`. A part of its own, so that it can be left out or laid down. Only near: from afar it flickers."""
    p = v.part(name, at, parent); x, y, z = at
    p.tube([(x, y, z), (x, y, z + .16)], .035, 5, 'rubber', lod, r2=.018); p.tube([(x, y, z + .16), (x, y, z + h)], r, 3, 'steel', lod, caps=False, r2=r * .55)
def grab(p, w=.16, h=.04, r=.009): p.tube([(-w / 2, 0, 0), (-w / 2, 0, h), (w / 2, 0, h), (w / 2, 0, 0)], r, 4, 'paint', -1)
def tow_shackle(p, lod=0):
    """A pair of lugs with a pin, in the plate's frame."""
    for x in (-.045, .045): p.box(x - .013, x + .013, -.07, .07, 0, .11, 'paint', lod, 'z-', top=(x - .013, x + .013, -.03, .03))
    p.tube([(-.08, 0, .07), (.08, 0, .07)], .016, 5, 'steel', lod)
def machine_gun(p, at, l=.45, r=.018, jacket=True, axis='x', mat='steel', lod=1):
    """The barrel of a machine gun out of its mount."""
    x, y, z = at; p.tube([(x, y, z), (x + l, y, z)], r, 5, mat, lod)
    if jacket: p.tube([(x + l * .92, y, z), (x + l, y, z)], r * 1.25, 8, mat, -1)


def running_gear(v, y, road, drive, idle, tops, track, link=None, first=1):
    """Wheels and tracks on both sides, mirrored. road: (list of x, z, make(name, at)); drive, idle: (x, z, radius of the track's inner face, make);
    tops: ([(x, z)], radius, make); track: (width, pitch, thickness). make builds the left wheel; the others are copies of it. first: number of the first wheel (half-tracks have others before)."""
    xs, z, mk = road; one = f'wheel_l{first}'; mk(one, (xs[0], y, z)); r = v.parts[one].props['radius']
    for i, x in enumerate(xs):
        if i: v.copy(f'wheel_l{i + first}', one, (x, y, z))
        v.copy(f'wheel_r{i + first}', one, (x, -y, z), True)
    for w, n in ((drive, 'drive'), (idle, 'idler')):
        w[3](f'wheel_l_{n}', (w[0], y, w[1])); v.copy(f'wheel_r_{n}', f'wheel_l_{n}', (w[0], -y, w[1]), True)
    pts, tr, mk = tops
    for i, (x, zz) in enumerate(pts):
        if i: v.copy(f'wheel_l_top{i + 1}', 'wheel_l_top1', (x, y, zz))
        else: mk('wheel_l_top1', (x, y, zz))
        v.copy(f'wheel_r_top{i + 1}', 'wheel_l_top1', (x, -y, zz), True)
    lo = [(x, z, r) for x in (min(xs), max(xs))]
    front, back = (drive, idle) if drive[0] > idle[0] else (idle, drive)
    loop = [back[:3]] + lo + [front[:3]] + [(x, zz, tr) for x, zz in sorted(pts, reverse=True)]
    return gear(v, loop, y, *track, link or link_german)


# ---- Angular armoured hulls ---------------------------------------------------------------------------------------------------------
def faceted(p, stations, mat='paint', lod=3, caps='both', floor=True, open_=()):
    """Plates between cross-sections. stations: [(x, [(half width, z), ...])] from the stern forward; each half section from the middle of the roof
    outwards and down to the belly. Twisted plates are cut into two triangles later. open_: numbers of the lengths without a roof."""
    rings = []
    for x, half in stations: rings.append([(x, y, z) for y, z in half] + [(x, -y, z) for y, z in reversed(half)])
    k = len(rings[0]); v = [q for r in rings for q in r]; f = []
    for a in range(len(rings) - 1):
        for i in range(k):
            j = (i + 1) % k
            if not floor and i == len(stations[0][1]) - 1 or i == k - 1 and a in open_: continue
            f.append((a * k + j, a * k + i, (a + 1) * k + i, (a + 1) * k + j))
    if caps in ('both', 'lo'): f.append(tuple(range(k)))
    if caps in ('both', 'hi'): f.append(tuple(range(len(rings) * k - 1, (len(rings) - 1) * k - 1, -1)))
    p.add(v, f, mat, lod=lod)


def on(p, a, b, c, at=(.5, .5)):
    """Work on the plate through a (lower left), b (lower right), c (upper left) as seen from outside."""
    from kit import plate
    return p.at(plate(a, b, c, at))


def net(p, pts, wires=.055):
    """A frame with wire mesh, seen from above as dark with fine wires: corners (x, y) in the frame in force, level with it."""
    p.poly([(x, y, 0) for x, y in pts], 'dark', 0)
    xs, ys = [q[0] for q in pts], [q[1] for q in pts]
    def inside(x, y): return all((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]) > -.001 for a, b in zip(pts, pts[1:] + pts[:1]))
    n = int((max(xs) - min(xs)) / wires); m = int((max(ys) - min(ys)) / wires)
    for i in range(n):
        for j in range(m):
            x, y = min(xs) + (i + .5) * wires, min(ys) + (j + .5) * wires
            if inside(x, y): p.box(x - wires / 2, x + wires / 2, y - .005, y + .005, .001, .004, 'steel', -1, 'z-'); p.box(x - .005, x + .005, y - wires / 2, y + wires / 2, .001, .0045, 'steel', -1, 'z-')
    p.line(pts, .030, 'paint', z=.008)


def stowage(p, m, w, l, seed):
    """What a crew ties on: rolled sheets, tins, boxes, a bucket or a sack, on a deck w wide (y) and l long (x); m: its middle, z up, x forward."""
    if p.v.level > 1: return
    import random
    rnd = random.Random(seed)
    with p.at(m):
        y = -w / 2
        with p.at(T(-l * .42, 0, 0), R('Z', 90)): tarpaulin(p, w * rnd.uniform(.55, .85), rnd.uniform(.08, .11), rnd.choice(('canvas', 'tilt')), 3, 1)
        for i in range(rnd.randint(2, 4)):
            x, yy = rnd.uniform(-.18, .42) * l, rnd.uniform(-.38, .38) * w; k = rnd.choice(('can', 'box', 'roll', 'sack')); a = rnd.uniform(-25, 25)
            if p.v.level == 1:
                with p.at(T(x, yy, 0), R('Z', a)): p.box(-.24, .24, -.14, .16, 0, {'can': .42, 'box': .24, 'roll': .14, 'sack': .2}[k], 'crate', 1, 'z-')
                continue
            with p.at(T(x, yy, 0), R('Z', a)):
                if k == 'can': [(jerrycan_at(p, dy)) for dy in (0, .19)]
                if k == 'box': p.box(-.28, .28, -.17, .17, 0, .24, 'crate', 0, 'z-'); p.box(-.285, .285, -.175, .175, .17, .18, 'gap', -1)
                if k == 'roll': tarpaulin(p, .55, .07, 'cloth', 2)
                if k == 'sack': p.convex([(sx * .26, sy * .10, .10) for sx in (1, -1) for sy in (1, -1)] + [(sx * .20, sy * .17, z) for sx in (1, -1) for sy in (1, -1) for z in (.04, .14)] + [(sx * .14, sy * .08, .20) for sx in (1, -1) for sy in (1, -1)] + [(sx * .2, sy * .1, 0) for sx in (1, -1) for sy in (1, -1)], 'sack', 0)
def jerrycan_at(p, dy):
    with p.at(T(0, dy, 0)): jerrycan(p)

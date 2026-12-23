"""Pieces that many guns and carts share: wheels, handwheels, spades, seats."""
from kit import *


def far_wheel(p, r, w, mat, tread, deep, hub, spokes=12, wide=.06, disc=False, four=False):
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
            o = d.cross(t).normalized() * h * .8                                      # on the outer sides, where the paint is to be taken from
            v += [a0 - t + o, a1 - t + o, a1 + t + o, a0 + t + o, a0 - t - o, a1 - t - o, a1 + t - o, a0 + t - o]; f += [(n, n + 1, n + 2, n + 3), (n + 7, n + 6, n + 5, n + 4)]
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
    with p.levels(3): p.item(lambda l: plate(h, r, 6 if four else 8, 2 if four else 3 if h < .1 * r else 4), tread if disc else mat, M, False)


def plate(h, r, n, rim):
    """An upright plate with n corners, all that is left of a wheel at two kilometres; `rim` pieces of the tread, those that face forward and up first."""
    v = [(x, r * cos(tau * (k + .5) / n), r * sin(tau * (k + .5) / n)) for x in (-h, h) for k in range(n)]
    return v, [tuple(range(n))[::-1], tuple(range(n, 2 * n))] + [(k, (k + 1) % n, (k + 1) % n + n, k + n)[::-1] for k in ((7, 0, 1, 6) if n == 8 else (5, 0, 1))[:rim]]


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
def wood_wheel(p, r, w, mat='wheel', spokes=12, hub=.085, long=.32, n=None, felloe=.075, tyre='steel', spoke=.05, four=False):
    """Wooden artillery or cart wheel: iron tyre, felloes, spokes, nave with its iron bands."""
    c = p.origin
    M = look(c, c + V((0, 1, 0)))
    h, n = w / 2, n or spokes * 2
    p.lathe([(-h, r - .016), (-h, r), (h, r), (h, r - .016)], n, tyre, M, caps=(0, 0))
    p.lathe([(h, r - .016), (h * .92, r - felloe - .012), (-h * .92, r - felloe - .012), (-h, r - .016)], n, mat, M, caps=(0, 0))
    for k in range(spokes):
        a = tau * (k + .5) / spokes
        d = V((cos(a), 0, sin(a)))
        p.beam(c + d * hub * .7, c + d * (r - felloe), spoke, spoke * .8, mat, spoke * .8, spoke * .62, up=(0, 1, 0))
    l = long / 2
    p.lathe([(-l, 0), (-l, hub * .72), (-l * .45, hub), (l * .45, hub), (l, hub * .72), (l, .035), (l + .035, 0)], 10, mat, M)
    for x in (-l * .8, l * .8): p.lathe([(x - .02, hub * .86), (x + .02, hub * .86)], 10, tyre, M, caps=(0, 0))
    far_wheel(p, r, w, mat, mat, felloe + .012, hub, spokes, spoke, four=four)
    return p


@near_only
def tyre_wheel(p, r, w, mat='wheel', rim=.55, n=20, holes=6, dish=.03, cap=.05, bolts=0, four=False):
    """A pneumatic (or foam-filled) tyre on a pressed disc. rim: its radius as a part of the whole."""
    c = p.origin
    M = look(c, c + V((0, 1, 0)))
    h, q = w / 2, r * rim
    p.lathe([(-h * .72, q), (-h, r - (r - q) * .55), (-h * .62, r - .008), (h * .62, r - .008), (h, r - (r - q) * .55), (h * .72, q)], n, 'rubber', M, caps=(0, 0))
    p.lathe([(-h * .4, 0), (-h * .4, q * .8), (-h * .74, q + .01)], 14, mat, M, caps=(0, 0))
    p.lathe([(h * .74, q + .01), (h * .7, q * .92), (h * .3 - dish, q * .8), (h * .45 + dish, q * .45), (h * .5 + dish, q * .32), (h * .5 + cap, q * .26), (h * .5 + cap, 0)], 14, mat, M, caps=(0, 0))
    for k in range(holes):                                      # dark, just proud of the disc: holes would cost far more
        a = tau * k / holes
        o = V((h * .3 - dish + .5 * (.15 * h + 2 * dish) + .006, cos(a) * q * .62, sin(a) * q * .62))
        N = M @ Matrix.Translation(o)
        p.lathe([(-.01, q * .10), (.004, q * .10)], 6, 'bore', N)
    for k in range(bolts):
        a = tau * (k + .5) / bolts
        p.lathe([(0, .014), (.02, .012)], 5, 'steel', M @ Matrix.Translation((h * .5 + dish, cos(a) * q * .38, sin(a) * q * .38)))
    far_wheel(p, r, w, mat, 'rubber', r - q, q * .3, disc=True, four=four)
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


def split_trail(g, hinge, length, splay, leg, spade=None, foot=.10, close=None, level=0., pivot=None, swing=-172, eye=None, eye_on='l'):
    """Two trail legs that open for firing and close for the road, in frames whose x runs forward along the leg from the hinge (so a leg lies on -x).
    leg(p, s): draws one, s is +1 left, -1 right; spade(p, s): draws its spade about `pivot` (in the leg's frame), which swings by `swing` degrees onto the leg.
    foot: height of the leg's end when firing; close: degrees the leg turns in past straight, by itself such that the ends meet; level: degrees the closed leg slopes up;
    eye: the towing eye in the leg's frame."""
    hinge = V(hinge)
    down = math.degrees(math.asin((hinge.z - foot) / length))
    if close is None: close = math.degrees(math.asin(max(0, hinge.y - .07) / length))
    for s, n in ((1, 'l'), (-1, 'r')):
        o = V((hinge.x, s * hinge.y, hinge.z))
        fired = Matrix.Rotation(radians(-s * splay), 3, 'Z') @ Matrix.Rotation(radians(-down), 3, 'Y')
        road = Matrix.Rotation(radians(s * close), 3, 'Z') @ Matrix.Rotation(radians(level), 3, 'Y')
        T = Matrix.Translation(o) @ fired.to_4x4()
        t = g.part('trail_' + n, o, 'hull', stow=stow(fired, road))
        with t.at(T): leg(t, s)
        if spade:
            p = g.part('spade_' + n, T @ V(pivot), 'trail_' + n, stow=stow(Matrix.Identity(3), fired @ Matrix.Rotation(radians(swing), 3, 'Y') @ fired.inverted()))
            with p.at(T): spade(p, s)
        if eye and n == eye_on: g.place('hitch', T @ V(eye), T.to_3x3() @ V((-1, 0, 0)), 'trail_' + n)


def dished(p, x, z, w, h, mat='paint', back=.18, t=.012):
    """A spade blade: from (x, z) it goes back and down by h, bulging backwards. w: half width."""
    v = [(x - back * a, y * w * b, z - h * c) for a, b, c in ((0, 1, 0), (.75, 1, .24), (1, 1, .62), (.8, .92, 1)) for y in (-1, 1)]
    p.sheet(v, [(1, 0, 2, 3), (3, 2, 4, 5), (5, 4, 6, 7)], t, mat)


def within(g, x, y, a, clip):
    """Moves a man along so that the hand wheel he turns lies .38 m ahead of him, or his round ends at the breech, .6 m ahead, from the side, out of the way of the recoil: the reach of the movements in tools/assets/men/moves.py."""
    if clip == 'LoadLow': a = -math.copysign(radians(32), y)     # behind the wheel, not in it
    elif clip.startswith('Load') and abs(math.sin(a)) < .7: a = -math.copysign(radians(30), y)
    d = V((cos(a), sin(a)))
    if clip in ('Serve', 'ServeLow', 'ServeHigh'):               # not Serve.1, who brings the rounds
        hubs = [V(q[:2]) for q in g.hubs if q.y * y >= 0]
        if not hubs: return x, y, a
        c = min(hubs, key=lambda q: (q - V((x, y)) - d * .38).length); return *(c - d * .38), a
    if clip.startswith('Load'):
        b = next((p for p in g.parts if p.name == 'barrel'), None)
        if not b: return x, y, a
        end = V((min((T @ V(v)).x for draw, _, T, _, shown in b.items if 0 in shown for v in draw(0)[0]) - (.12 if clip == 'LoadLow' else .28), 0))
        return (*(end - d * .6), a) if (end - V((x, y)) - d * .6).length < .8 else (x, y, a)
    return x, y, a


def mortar_crew(g, muzzle, *others, load='Load', lay='ServeLow'):
    """Number 1 kneels at the sight on the left, 2 lets the bomb slide into the muzzle from the right, .6 m ahead of him; the others wait."""
    x, y, a = within(g, muzzle[0] - .45, .55, radians(-60), lay); g.place('crew_1', (x, y, 0), (cos(a), sin(a), 0), None, lay)
    a = radians(75); g.place('crew_2', (muzzle[0] - .6 * cos(a), -.6 * sin(a), 0), (cos(a), sin(a), 0), None, load)
    for i, (x, y, a) in enumerate(others): g.place(f'crew_{i + 3}', (x, y, 0), (cos(radians(a)), sin(radians(a)), 0), None, 'Serve.1')


def crew(g, *spots, clips=None):
    """Where men stand: (x, y) or (x, y, heading in degrees); without a heading they look at the breech. (x, y, heading, z) stands on the mount, and turns with it;
    (x, y, heading, z, 'seat') sits there. Number 1 lays the gun, 2 is the man on its other side, 3 loads; at the low guns 2 loads and 3 hands him the rounds.
    clips: their movements (tools/assets/men/moves.py), else after the height of the bore, for which these were made: rounds at 0.70, 0.98, 1.26, 1.52 m."""
    bore = next((p.origin.z for p in g.parts if p.name == 'barrel'), 0)
    clips = clips or (() if not bore else ('ServeLow', 'LoadLow') if bore < .85 else ('Serve', 'Serve', 'Load') if bore < 1.15 else ('ServeHigh', 'ServeHigh', 'LoadHigh' if bore < 1.38 else 'LoadUp'))
    rest = [i for i in range(len(spots)) if i >= max(2, len(clips)) or i < len(clips) and not clips[i] and len(spots[i]) < 5]; idle = dict(zip(rest, ['Serve.1', 'Serve.1', 'StandEasy', 'StandEasy']))      # they bring the rounds up, or wait
    if rest: idle[rest[-1]] = 'Observe'                         # the last one leads the gun and looks where it hits
    for i, q in enumerate(spots):
        clip = 'LaySeat' if len(q) > 4 else (clips[i] if i < len(clips) else '') or idle.get(i, '')
        if len(q) > 3:
            a = radians(q[2]); g.place(('seat_' if len(q) > 4 else 'crew_') + str(i + 1), (q[0], q[1], q[3]), (cos(a), sin(a), 0), 'turret' if any(p.name == 'turret' for p in g.parts) else None, clip); continue
        a = radians(q[2]) if len(q) > 2 else math.atan2(-q[1], -.35 - q[0])
        x, y, a = within(g, q[0], q[1], a, clip)
        if i in rest:                                           # nobody stands in another's back: they give way to the rear
            men = [p for n, p, *_ in g.places if n.startswith(('crew_', 'seat_'))]
            while any(math.hypot(p.x - x, p.y - y) < .85 for p in men): x -= .1
        g.place(f'crew_{i + 1}', (x, y, 0), (cos(a), sin(a), 0), None, clip)


def belt(h, pts, w=.054, step=.0155, brass='brass'):
    """A cloth belt with its cartridges, from the box to the gun: pts lie in a plane across the gun, the cartridges along it."""
    P = [V(p) for p in pts]; Q = []                              # rounded, for cloth has no corners
    for i in range(len(P) - 1):
        for k in range(4):
            t = k / 4; a, b, c, d = P[max(0, i - 1)], P[i], P[i + 1], P[min(len(P) - 1, i + 2)]
            Q.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    Q.append(P[-1]); n = len(Q)
    h.sheet([(q.x + s * w / 2, q.y, q.z) for q in Q for s in (-1, 1)], [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(n - 1)], .004, 'beltcloth')
    left = 0.0
    with h.levels(0):
        for a, b in zip(Q, Q[1:]):
            l = (b - a).length; d = (b - a) / max(l, 1e-6); u = V((1, 0, 0)).cross(d)
            while left < l:
                c = a + d * left + u * .004
                h.lathe([(-.040, .0062), (.012, .0060), (.016, .0042), (.034, .0036), (.041, .0008)], 5, brass, at(c.x, c.y, c.z), caps=(1, 1)); left += step
            left -= l
    with h.levels(1): h.sheet([(q.x + s * w * .42, q.y, q.z + .006) for q in Q for s in (-1, 1)], [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(n - 1)], .010, brass)


def belt_chest(h, x, y, a, mat='paint2', l=.30, w=.115, t=.205):
    """The box a belt comes from: lid with a rim folded back, a handle, a catch."""
    M = at(x, y, 0, rz=a); h.box(-l / 2, l / 2, -w / 2, w / 2, 0, t, mat, .006, M); h.box(-l / 2 + .012, l / 2 - .012, -w / 2 + .012, w / 2 - .012, t - .004, t + .0015, 'shade', 0, M)
    h.box(-l / 2 - .004, l / 2 + .004, w / 2 + .004, w / 2 + .016, t - .10, t + .012, mat, .003, M)                # the lid hangs open on the far side
    h.sweep([M @ V(p) for p in ((-.05, w / 2 + .017, t - .035), (-.045, w / 2 + .034, t - .05), (.045, w / 2 + .034, t - .05), (.05, w / 2 + .017, t - .035))], .0045, 'steel', 4)
    for q in (-l * .32, l * .32): h.box(q - .008, q + .008, -w / 2 - .006, w / 2 + .002, .01, t - .006, mat, 0, M)
    h.box(-.012, .012, -w / 2 - .010, -w / 2, t - .05, t - .012, 'steel', 0, M)


def wheels(g, draw, track, r, toe=0):
    """toe: degrees by which the front edges stand closer together in position; on the road they run straight."""
    o = V((0, track, r)); w = g.part('wheel_l1', o, 'hull', turn=-toe, **(dict(stow=[0, 0, 0, 0, 0, toe]) if toe else {}))
    with w.at(Matrix.Translation(o) @ Matrix.Rotation(radians(-toe), 4, 'Z') @ Matrix.Translation(-o)): draw(w)
    c = g.copy(w, 'wheel_r1', (0, -track, r), 180 + toe)
    if toe: c.props['stow'] = [0, 0, 0, 0, 0, -toe]
    return c


def boltline(p, a, b, n, axis, r, mat='paint'):
    p.rivets([mix(a, b, (k + .5) / n) for k in range(n)], axis, r, mat)


def one_trail(g, r, length, draw, foot=.06, rise=.58, eye=None, x=0.):
    """A trail in one piece: draw(t) makes it as it stands when firing, its end on the ground; on the road it turns about the axle until the eye is `rise` high.
    eye: (x, y, z) when firing."""
    e = V(eye or (-length, 0, foot))
    d = V((e.x - x, 0, e.z - r))
    want = math.asin(max(-1, min(1, (rise - r) / d.length)))
    have = math.asin(d.z / d.length)
    t = g.part('trail', (x, 0, r), 'hull', stow=[0, 0, 0, 0, math.degrees(want - have), 0])
    draw(t)
    g.place('hitch', e, (-1, 0, 0), 'trail')
    return t

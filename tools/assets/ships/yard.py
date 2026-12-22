"""A shipyard: a ship from a page of measures. Ship() makes the hull from a few numbers; its methods set blocks, platforms, funnels, masts, guns, tubes and boats at
(x forward of amidships, y to port, z above the water) and remember them, so that the two far levels are made by themselves from what fills most of the outline."""
import random
from ship import *
import sea

GREY = dict(hull=(.50, .525, .535), upper=(.62, .645, .65))              # Germany: hull and superstructure, tones ours


def curve(L, half, fore, aft, stern, mid=(-.12, .12), nose=.0, n=14, round_=0.0):
    """half breadths along a ship: full between mid[0] and mid[1] (parts of the length from amidships), running to the bow with the power `fore`, to the stern with `aft`, where stern is left of the breadth;
    round_: over which part of the length the stern is rounded off, 0 for one cut square"""
    out = []
    for u in sorted({-.5 + i / n for i in range(n + 1)} | ({-.5 + round_ * q for q in (.06, .16, .32, .55, .8, 1.0)} if round_ else set())):
        if u > mid[1]: v = 1 - ((u - mid[1]) / (.5 - mid[1])) ** fore * (1 - nose)
        elif u < mid[0]: v = stern + (1 - stern) * (1 - ((mid[0] - u) / (mid[0] + .5)) ** aft)
        else: v = 1.0
        if round_ and u + .5 < round_: v *= math.sqrt(max(0.0, 1 - (1 - (u + .5) / round_) ** 2))
        out.append((u * L, max(.02, half * v)))
    return out


class Ship:
    def __init__(s, name, L, B, T, sheer, colours=GREY, deck='plate', fore=(1.9, 1.7), aft=(2.6, 2.2), stern=(.45, .20), mid=(-.12, .10), rake=(1.5, 3.0, 1.0), rows=(), upper_rows=(), big=False, extra=None, boot=(-.5, .45), decks=None, low=None, transom=False):
        """sheer: [(x, height of the deck)]; the same x twice is a step in the deck. fore, aft, stern: for the deck and for the waterline.
        rake: how far the stem falls back from the deck to the water, from there to the keel, and the stern"""
        M = s.M = Model(name, sea.common(colours['hull'], colours['upper'], rows, upper_rows, deck=colours.get('deck', (.565, .515, .43)), extra=extra)); s.m = M.part('hull'); s.colours = colours; s.L, s.B, s.T, s.big = L, B, T, big
        s.sheer = sorted(sheer, key=lambda p: p[0]); top = max(z for _, z in sheer); a = L / 2; s.rough, s.stacks, s.poles, s.barrels, s.guns = [], [], [], [], 0; s.rnd = random.Random(name)
        e = 0.0 if transom else max(.02, min(.05, stern[0] * B / L * .8)); h = s.h = Hull(curve(L, B / 2, fore[0], aft[0], stern[0], mid, round_=e), curve(L, B / 2 * (low or .985), fore[1], aft[1], stern[1], mid, round_=e), s.sheer, T, [(-T, a - rake[0] - rake[1]), (-T * .5, a - rake[0] - rake[1] * .35), (0, a - rake[0]), (top, a)], [(-T, -a + L * .06), (-T * .45, -a + L * .03), (0, -a + rake[2]), (top, -a)])
        steps = [x for (x, _), (y, _) in zip(s.sheer, s.sheer[1:]) if x == y]; ks = [0] + ([.015, .05] if transom else [e * .10, e * .38, e * 1.05]) + [.10, .17, .25, .33, .42, .5, .58, .67, .75, .82, .88, .93, .965, .988, 1.0]
        s.e = e; s.stations(ks, steps, deck, decks or [], boot); s.deck = deck
        s.m.mark('hull')

    def top(s, x, ahead=True):
        """height of the deck at x"""
        hits = [z for q, z in s.sheer if q == x]
        if len(hits) > 1: return hits[-1] if ahead else hits[0]
        run, last = [[s.sheer[0]]], s.sheer[0]
        for p in s.sheer[1:]:
            if p[0] == last[0]: run.append([])
            run[-1].append(p); last = p
        for r in run:
            if x <= r[-1][0]: return at(r, x)
        return at(run[-1], x)

    def stations(s, ks, steps, deck, decks, boot):
        h, m, L = s.h, s.m, s.L; at_ = sorted([(-L / 2 + L * k, 0) for k in ks if k in (0, 1) or all(abs(-L / 2 + L * k - x) > L * .012 for x in steps)] + [(x, w) for x in steps for w in (-1, 1)])
        mats_ = ['bottom', 'bottom', 'bottom', 'bottom', 'black', 'hull', 'hull']; R = []
        for x, w in at_:
            z1 = s.top(x, w >= 0); k = (x + L / 2) / L; zs = [-s.T, -s.T * .97, -s.T * .80, -s.T * .45, boot[0], boot[1], z1 * .5, z1]; end = k in (0, 1); r = []
            for i, z in enumerate(zs):
                y = 0.0 if i == 0 or (end and z < boot[1] and k == 1) else s.width(x, z, s.top(x, True) if s.top(x, True) > s.top(x, False) else s.top(x, False)); r.append((h.end(x, z, k), y, z))
            R.append(r)
        s.R = R; s.at_ = at_
        for a, b, (xa, wa), (xb, wb) in zip(R, R[1:], at_, at_[1:]):
            if xa == xb:                                                 # the step: a bulkhead across the ship
                lo, hi = (a, b) if a[-1][2] < b[-1][2] else (b, a); f = a is lo
                with m.of('paint'), m.core(2): side = [lo[-1]] + [p for p in hi if p[2] > lo[-1][2] + .05]; m.poly([(x, -y, z) for x, y, z in side[:1]] + side + [(x, -y, z) for x, y, z in side[:0:-1]], flip=f)
                continue
            for sd in (1, -1):
                for i, q in enumerate(mats_):
                    p = [(a[i][0], sd * a[i][1], a[i][2]), (b[i][0], sd * b[i][1], b[i][2]), (b[i + 1][0], sd * b[i + 1][1], b[i + 1][2]), (a[i + 1][0], sd * a[i + 1][1], a[i + 1][2])]
                    with m.of(q), m.core(2): ids = m.add(p); m.face(ids[::-1] if sd > 0 else ids, True)
            x = (xa + xb) / 2; q = next((d for lo, hi, d in decks if lo <= x <= hi), deck)
            with m.of(q), m.core(2): m.quad((a[-1][0], -a[-1][1], a[-1][2]), (b[-1][0], -b[-1][1], b[-1][2]), (b[-1][0], b[-1][1], b[-1][2]), (a[-1][0], a[-1][1], a[-1][2]))
        with m.of('hull'):
            for e, f in ((R[0], False), (R[-1], True)):
                pts = [p for p in e if p[1] > .05 and p[2] >= boot[0]]
                if len(pts) > 1: m.poly((pts + [(x, -y, z) for x, y, z in pts[::-1]])[::-1], flip=f)

    def width(s, x, z, z1=None):
        """half breadth of the hull"""
        h = s.h; z1 = z1 or s.top(x); w, d = at(h.water, x), at(h.deck, x)
        if z >= 0: return w + (d - w) * min(1, z / z1) ** 1.4
        t = -z / s.T; full = w / (s.B / 2); return w * max(0.0, 1 - t ** (1.4 + 6.5 * full)) ** (.9 - .45 * full)

    # What stands on the deck. z None: on the deck there
    def note(s, x0, x1, w, z0, z1, y=0.0, mat='paint', weight=1.0): s.rough.append((weight * ((x1 - x0) * (z1 - z0) + (x1 - x0) * w * .6 + w * (z1 - z0) * .5), (min(x0, x1), max(x0, x1), w, z0, z1, w, mat, y, weight)))

    def block(s, x0, x1, w, z0, z1, cut=.8, lean=.0, roof='plate', mat='paint', shape=None, bridge=False):
        half = shape or (oval(x0, x1, w) if cut == 'round' else [(x1, w * .45), (x1 - cut * 1.6, w * .92), (x1 - cut * 2.6, w), (x0 + cut, w), (x0, w - cut)] if bridge else rect(x0, x1, w, min(cut, w * .6, abs(x1 - x0) * .4)))
        block(s.m, half, z0 if z0 is not None else s.top((x0 + x1) / 2) - .1, z1, lean, mat, roof); s.note(x0, x1, w, z0 if z0 is not None else s.top((x0 + x1) / 2), z1, mat=mat); return half

    def under(s, x, y, z):
        """height of what a thing at (x, y, z) stands on: the highest house roof below it, else the deck"""
        return max([b[4] for _, b in s.rough if b[0] - .2 <= x <= b[1] + .2 and abs(y - b[7]) <= b[2] + .2 and b[4] <= z + .5 and b[6] == 'paint'] + [min(z, s.top(x))])

    def windows(s, x0, x1, w, z, h=.55, front=True, sides=True):
        """a row of bridge windows round the front of a block, drawn on it"""
        with s.m.of('glass'):
            if front: n = max(2, int(w * 1.1)); [s.m.quad((x1 + .04, -w + 2 * w * (i + .15) / n, z), (x1 + .04, -w + 2 * w * (i + .85) / n, z), (x1 + .04, -w + 2 * w * (i + .85) / n, z + h), (x1 + .04, -w + 2 * w * (i + .15) / n, z + h)) for i in range(n)]

    def platform(s, x0, x1, w, z, wall=1.05, cut=.8, roof='plate', legs=(), round_=False):
        half = oval(x0, x1, w, 6) if round_ else [(x1, w * .5), (x1 - cut * 1.4, w), (x0 + cut, w), (x0, w * .7)]
        deckhouse(s.m, half, z, None, wall, roof=roof, core=2); s.note(x0, x1, w, z, z + wall + .2)
        for x, y, z0 in legs: pipe(s.m, [(x, y, z0), (x, y, z)], .09, 4); pipe(s.m, [(x, -y, z0), (x, -y, z)], .09, 4)

    def funnel(s, x, z0, z1, a, b, casing=None, rake=.0, cap='black'):
        z0 = s.top(x) if z0 is None else z0; funnel(s.m, x, z0, z1, a, b, casing, rake=rake, cap=cap); s.stacks.append((x, a, b, z0, z1, rake, cap))
        k = sum(n.startswith('smoke') for n, *_ in s.M.places); s.M.place('smoke' if k == 0 else f'smoke_{k + 1}', (x - rake * (z1 - z0), 0, z1 + .2))
        for y in (.4 * b, -.4 * b): pipe(s.m, [(x + a + .12, y, z0 + 1), (x + a + .12 - rake * (z1 - z0), y, z1 + .3)], .09, 4)

    def mast(s, x, z0, z1, r=.3, rake=.0, yards=(), top=None, legs=0.0):
        mast(s.m, x, z0, z1, r, r * .45, rake=rake, n=6); s.poles.append((x - rake * (z1 - z0) * .5, z0, z1, max(r * 1.3, .35)))
        for z, w in yards: yard(s.m, x - rake * (z - z0), z, w, .06)
        if legs:
            for y in (legs, -legs): mast(s.m, x - legs * .8, z0, z0 + (z1 - z0) * .55, r * .6, r * .5, y=y, n=5, core=1)
        if top: s.platform(x - rake * (top - z0) - 1.3, x - rake * (top - z0) + 1.3, 1.3, top, .9, round_=True)

    def turret(s, x, z, r, h, guns, bearing=0, arc=(-140, 140), plan=None, up=(-8, 35), y=0.0, base=None, recoil=.6, roof=None):
        """an armoured turret or a gun house. guns: (y of each, length, calibre, trunnion ahead of the ring's middle)"""
        s.guns += 1; z = s.top(x) + (base or .35) if z is None else z
        plan = plan or [(r * 1.18, r * .42), (r * .95, r * .82), (r * .1, r * .98), (-r * .85, r * .85), (-r * 1.15, r * .45)]
        round_turret(s.M, s.guns, x, z, r * .85, h, plan, guns, arc, up, roof, bearing, y, sight=r > 2.5, recoil=recoil); a = max(p for p, _ in plan); b = min(p for p, _ in plan); f = 1 if abs(bearing) < 90 else -1
        with s.m.core(1), s.m.at((x, y, 0)): s.m.lathe([(r * .88, z - max(.6, base or .6)), (r * .88, z - .1)], 14, caps=False)
        s.note(x + min(a * f, b * f), x + max(a * f, b * f), max(q for _, q in plan) * .9, z - max(0, (base or 0) - 1.2), z + h, y, weight=2.5 if r > 2.6 else 1.0); s.barrels.append((x + guns[3] * f, y, z + h * .52, bearing, guns[1], guns[2] * 1.3, guns[0]))

    def gun(s, x, z=None, bearing=0, cal=.105, L=4.5, y=0.0, shield=True, twin=False, r=1.1, arc=(-150, 150), up=(-8, 70)):
        s.guns += 1; z = s.top(x) if z is None else z; flak(s.M, s.guns, x, y, z, bearing, cal, L, shield, twin, arc, r, up)
        if shield and r > .9: s.note(x - r * .6, x + r * .6, r * .8, z + .4, z + 2.3, y)

    def tubes(s, x, n=3, L=7.4, z=None, bearing=0, y=0.0, moves=True):
        """torpedo tubes on their ring"""
        z = s.top(x) if z is None else z
        if moves: s.guns += 1; t = s.M.part(f'turret_{s.guns}' if s.guns > 1 else 'turret', (x, y, z), 'hull', arc=[-150, 150], turn=math.radians(bearing))
        else: t = s.m
        with t.at((x, y, z), rz=bearing):
            t.lathe([(1.1, 0), (1.1, .5)], 10, caps=False)
            with t.core(2 if not moves else 1):
                for i in range(n):
                    with t.at((0, (i - (n - 1) / 2) * .72, .95)): t.lathe([(0, -L * .5), (.31, -L * .5), (.33, L * .5), (.27, L * .5), (.27, L * .5 - .5), (0, L * .5 - .5)], 7, 'x', caps=False)
            t.box(-.7, .9, -.36 * n - .1, .36 * n + .1, 1.2, 1.75, False, .1)
        s.note(x - L * .5, x + L * .5, .36 * n, z + .6, z + 1.4, y)

    def light(s, x, z, y=0.0, r=.5, rz=0): light(s.m, x, y, z, r, rz)
    def boat(s, x, y, z=None, l=6.5, w=1.9, h=.95, davit=True, cover='canvas', hull='white'):
        z = s.top(x) + 1.3 if z is None else z; boat(s.m, x, y, z, l, w, h, cover, hull); s.note(x - l * .42, x + l * .42, w * .4, z, z + h, y, 'canvas', .4)
        if davit: davits(s.m, x, y - math.copysign(w * .55, y), z - 1.3, l, 2.8, 1.1)

    def range(s, x, z, w=2.4, r=.8):
        """a rangefinder or director"""
        with s.m.at((x, 0, z)):
            with s.m.core(1): s.m.cyl(r, 0, 1.3, 9)
            s.m.box(-.3, .3, -w / 2, w / 2, .7, 1.15, True, .08)
        s.note(x - r, x + r, r, z, z + 1.3)

    def vents(s, spots, h=1.2, r=.3, z=None):
        for x, y in spots:
            with s.m.at((x, y, s.top(x) if z is None else z)): s.m.cyl(r, 0, h, 6); s.m.lathe([(r * 1.6, h), (r * 1.4, h + r), (0, h + r * 1.2)], 7)

    def hatches(s, spots, z=None):
        for x, y, l, w in spots:
            with s.m.at((x, y, s.top(x) if z is None else z)): s.m.box(-l / 2, l / 2, -w / 2, w / 2, 0, .55, False, .08)

    def deckwork(s, bow=.40, stern=-.45, breakwater=None, anchors=True):
        """capstan, cables, bollards, breakwater, jack and ensign staff, anchors"""
        m, L = s.m, s.L; x = L * bow; w = lambda q: s.width(q, s.top(q)) - .5
        k = min(1.0, max(.42, L / 90))
        with m.at((x, 0, s.top(x)), scale=(k, k, k)): winches(m, [(0, 0)], 0)
        for q in (.43, .30, -.30, -.42):
            for sg in (1, -1):
                with m.at((q * L, sg * w(q * L), s.top(q * L)), scale=(k, k, k)): bollards(m, [(0, 0)], 0)
        for sg in (1, -1):
            with m.of('black'), m.fine(): m.tube([(x, sg * .5, s.top(x) + .3), (L * .452, sg * .7, s.top(L * .45) + .1)], .10, 4)
            if anchors: q = L * .455; z = s.top(q) * .70; anchor(m, s.h.end(q, z, .955), sg * (s.width(q, z) + .05), z, .35 + L / 260, sg)
        if breakwater:
            q = breakwater; b = s.width(q, s.top(q)) * .85; z = s.top(q)
            for sg in (1, -1): p = [(q + 1.6, 0, z), (q, sg * b, z), (q, sg * b, z + .75), (q + 1.6, 0, z + .95)]; m.poly(p, flip=sg < 0); m.poly([(e - .1, f, g) for e, f, g in p[::-1]], flip=sg < 0)
        f = max(.3, min(1.0, L / 45)); mast(m, L * .488, s.top(L * .488), s.top(L * .488) + 3.2 * f, .07 * f, .04 * f, n=4, core=1); e = -L * .49; z = s.top(e); e = s.h.end(e, z, .01) + .2; mast(m, e, z, z + 3.6 * f, .07 * f, .04 * f, n=4, core=1, rake=.15)
        s.M.place('ensign', (e - .5 * f, 0, z + 3.2 * f), turn=math.pi)

    def merged(s):
        """for the furthest level: what stands on each other becomes one block; the tallest and longest first"""
        R = [list(b) for _, b in s.rough if b[4] - b[3] > .8]; again = True
        while again:
            again = False
            for a in R:
                for b in R:
                    if a is b or abs(a[7] - b[7]) > .5 or a[8] > 1 or b[8] > 1: continue
                    o = min(a[1], b[1]) - max(a[0], b[0])
                    if o > .55 * max(a[1] - a[0], b[1] - b[0]) and b[3] < a[4] + .4 and a[3] < b[4] + .4:
                        A = [(q[1] - q[0]) * (q[4] - q[3]) for q in (a, b)]; mix = lambda i: (a[i] * A[0] + b[i] * A[1]) / sum(A)
                        a[:] = [mix(0), mix(1), mix(2), min(a[3], b[3]), max(a[4], b[4]), mix(2), a[6], a[7], a[8]]; R.remove(b); again = True; break
                if again: break
        return sorted(R, key=lambda b: -(b[1] - b[0] + b[2]) * (b[4] - b[3]) ** 1.5 * b[8])

    def stays(s, pairs):
        for a, b in pairs: stay(s.m, a, b)

    def done(s, screws=(0,), rudder=True):
        """underwater gear, places, far levels; returns the Model"""
        M, m, L, T = s.M, s.m, s.L, s.T; r = min(T * .28, 2.2)
        s.h.keel(m, [(-L * (.455 if y == 0 else .435), y, -T * .62) for y in screws], (-L * .475, -L * .455, -T * .9, -T * .25), r)
        M.ship = s; M.place('wake', (-L / 2 + 1.0, 0, 0), turn=math.pi)
        lim2, lim3 = (780, 146) if s.big else (390, 74 if len(s.stacks) < 3 else 90); best = [b for _, b in sorted(s.rough, key=lambda q: -q[0])]; tall = s.merged(); poles = sorted(s.poles, key=lambda p: -(p[2] - p[1]))
        for level, lim, ks in ((2, lim2, (0, .05, .17, .33, .5, .67, .82, .93, 1.0)), (3, lim3, (0, .17, .5, .82, 1.0))):
            steps = [x for x, w in s.at_ if w < 0]; xs = sorted([(-L / 2 + L * k, 0) for k in ks if k in (0, 1) or all(abs(-L / 2 + L * k - x) > L * (.03 if level == 2 else .10) for x in steps)] + [(x, w) for x in steps for w in (-1, 1)]); P = []
            for x, w in xs: z = s.top(x, w >= 0); k = (x + L / 2) / L; xw = max(x, -L / 2 + L * s.e * .45) if k == 0 else x; P.append((s.h.end(x, -.4, k), at(s.h.water, xw) if k < 1 else 0.0, s.h.end(x, z, k), at(s.h.deck, xw) if k < 1 else .05, z, x))
            used = 0
            with m.last(level):
                for a, b in zip(P, P[1:]):
                    if a[5] == b[5]:
                        lo, hi = (a, b) if a[4] < b[4] else (b, a)
                        with m.of('paint'): m.poly([(lo[2], -lo[3], lo[4]), (lo[2], lo[3], lo[4]), (hi[2], hi[3], hi[4]), (hi[2], -hi[3], hi[4])], flip=a is lo); used += 2
                        continue
                    with m.of('hull'): m.quad((b[0], b[1], -.4), (a[0], a[1], -.4), (a[2], a[3], a[4]), (b[2], b[3], b[4])); m.quad((a[0], -a[1], -.4), (b[0], -b[1], -.4), (b[2], -b[3], b[4]), (a[2], -a[3], a[4]))
                    with m.of(s.deck): m.quad((a[2], -a[3], a[4]), (b[2], -b[3], b[4]), (b[2], b[3], b[4]), (a[2], a[3], a[4]))
                    used += 6
                S = [list(q) for q in s.stacks]
                while level == 3 and not s.big and len(S) > 3:            # pairs of funnels become one
                    i = min(range(len(S) - 1), key=lambda i: abs(S[i][0] - S[i + 1][0])); p, q = S[i], S.pop(i + 1); l, h = min(p[0] - p[1], q[0] - q[1]), max(p[0] + p[1], q[0] + q[1]); p[0], p[1] = (l + h) / 2, (h - l) / 2
                for x, a, b, z0, z1, k, cap in S:
                    zc = z1 - max(1.0, (z1 - z0) * .16); c = lambda z: x - k * (z - z0)
                    for lo, hi, q in ((z0, zc, 'paint'), (zc, z1, cap)) if level == 2 else ((z0, z1, 'paint'),):
                        with m.of(q): m.hexa([(c(lo) - a, -b, lo), (c(lo) + a, -b, lo), (c(lo) + a, b, lo), (c(lo) - a, b, lo)], [(c(hi) - a, -b, hi), (c(hi) + a, -b, hi), (c(hi) + a, b, hi), (c(hi) - a, b, hi)], False)
                        used += 10
                for x, z0, z1, q in poles[:2 if level == 3 else 4]:
                    for d in ((q, 0), (0, q)) if level == 2 else ((q, 0),):
                        p = [(x - d[0], -d[1], z0), (x + d[0], d[1], z0), (x + d[0] * .4, d[1] * .4, z1), (x - d[0] * .4, -d[1] * .4, z1)]; o = V((d[1], -d[0], 0)).normalized() * .05; m.poly([V(e) + o for e in p]); m.poly([V(e) - o for e in p[::-1]]); used += 4
                if level == 2:
                    for x, y, z, b, l, q, ys in s.barrels:
                        if used + 6 * len(ys) > lim * .72: break
                        c, d = math.cos(math.radians(b)), math.sin(math.radians(b)); [tube2(m, x - e * d, y + e * c, z, b, l, q) for e in ys]; used += 6 * len(ys)
                for x0, x1, w, z0, z1, u, q, y, _ in best if level == 2 else tall:
                    if used + 10 > lim: break
                    with m.of(q): m.box(x0, x1, y - w, y + w, z0, z1, False)
                    used += 10
        big = [n[6:].strip('_') or '1' for n in M.parts if n.startswith('turret') and M.parts[n].triangles() > 120]; quota(M, tuple(big))
        others = sum(v for (n, l), v in M.most.items() if l == 1 and n in M.parts); M.FAR = {1: {'hull': (3400 if s.big else 1700) - others}, 2: {'hull': lim2}, 3: {'hull': lim3}}
        return M

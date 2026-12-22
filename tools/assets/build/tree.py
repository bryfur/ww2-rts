# How our trees are made. A crown is a handful of overlapping lumps; a skeleton grows through it towards scattered points of light
# (space colonization, Runions 2007); its ends carry cards with painted twigs. Each lump has its own middle, and the normals of its cards
# point away from it, so a crown shows light and dark masses instead of one ball. Cards take their light from those normals, never flipped.
from kit import *
import random

# ---- the page of cards: 16 kinds, 8 to a half, each a block of 1024 x 512 texels
TW, TH = 2048, 4096
KINDS = ['oak', 'beech', 'lime', 'birch', 'poplar', 'willow', 'apple', 'alder', 'pine', 'spruce', 'fir', 'larch', 'thorn', 'reed', 'olive', 'cypress']
PARTS = {'spray0': (0, 0, 288, 288), 'spray1': (288, 0, 288, 288), 'bough0': (576, 0, 288, 288), 'bark': (864, 0, 128, 512), 'bough1': (0, 288, 224, 224), 'top': (224, 288, 224, 224), 'top1': (448, 288, 224, 224), 'dead': (672, 288, 144, 224), 'split': (816, 288, 48, 224)}
INSET = 5
def cellof(kind, part):
    """x, y, width, height in texels, y from the bottom."""
    i = KINDS.index(kind); x, y, w, h = PARTS[part]; return ((i % 2) * 1024 + x, (i // 2) * 512 + y, w, h)
def tuv(kind, part, u, v): x, y, w, h = cellof(kind, part); return ((x + INSET + u * (w - 2 * INSET)) / TW, (y + INSET + v * (h - 2 * INSET)) / TH)

class Card(Mesh):
    """A Mesh whose faces wear the trees' page."""
    def __init__(s): super().__init__(0); s.solid = set()
    def quad(s, P, N, kind, part, tone, sway):
        s.fan([(p, n, tuv(kind, part, u, v), (*t, w)) for p, n, (u, v), t, w in zip(P, N, ((0, 0), (1, 0), (1, 1), (0, 1)), tone, sway)])
    def tube(s, P, R, n, kind, tone=(1, 1, 1), sway=None, tall=3.2, part='bark', warm=None):
        """A limb through the points P with the radii R. The bark runs once round it, and up and down again along it. warm: for each point whether a pine wears its orange bark there."""
        pine = kind == 'pine' and part == 'bark'; tall = 1.6 if pine else tall; sway = sway or [0.0] * len(P); warm = warm or [0] * len(P)
        if n > 3 and max(R) > .13:                                      # a ring wherever the picture turns round, or it would be drawn out between two far ones
            Q, v = [(tuple(P[0]), R[0], sway[0], warm[0])], 0.0
            for i in range(1, len(P)):
                L = math.dist(P[i], P[i - 1]); t = [(j * tall - v) / L for j in range(int(v / tall) + 1, int((v + L) / tall) + 1)] if min(R[i], R[i - 1]) > .08 else []
                Q += [(tuple(a + (b - a) * f for a, b in zip(P[i - 1], P[i])), R[i - 1] + (R[i] - R[i - 1]) * f, sway[i - 1] + (sway[i] - sway[i - 1]) * f, warm[i - 1 if f < .5 else i]) for f in t if .02 < f < .98] + [(tuple(P[i]), R[i], sway[i], warm[i])]; v += L
            P, R, sway, warm = (list(q) for q in zip(*Q))
        first = len(s.tri); ring, v, side = [], 0.0, (1.0, 0.0, 0.0); x, y, w, h = cellof(kind, part)
        for i, p in enumerate(P):
            d = unit(sub(P[min(i + 1, len(P) - 1)], P[max(i - 1, 0)])); up = cross(d, side); up = unit(up) if dot(up, up) > .02 else unit(cross(d, (0.0, 1.0, 0.0))); side = cross(up, d)
            if i: v += math.dist(p, P[i - 1]) / tall
            f = v % 2; f = f if f <= 1 else 2 - f; f = (.51 if warm[i] else .02) + .47 * f if pine else f; row = []
            for k in range(n + 1): a = 6.283185 * k / n; o = add(tuple(c * math.cos(a) for c in side), up, math.sin(a)); row.append((add(p, o, R[i]), o, ((x + 2 + (w - 4) * k / n) / TW, (y + 3 + (h - 6) * f) / TH), (*tone, sway[i] if sway else 0.0)))
            ring.append(row)
        for a, b in zip(ring, ring[1:]):
            for k in range(n): s.fan([a[k], a[k + 1], b[k + 1], b[k]])
        s.solid |= set(range(first, len(s.tri)))

# ---- growing
def lumps(rng, h, base, wide, n=7, flat=1.0, egg=.45, part=.52, wild=.35):
    """Lumps that make a crown from height `base` to h, `wide` across: a middle one and n round it, the more uneven the wilder.
    Returns (x, y, z, rx, rz)."""
    mid = base + (h - base) * egg; out = [(0.0, 0.0, mid, wide * .34, (h - base) * .40)]; a = rng.random() * 6.283; turn = rng.random() * 3.1416; oval = 1 - .32 * wild * rng.random()
    for i in range(n):
        a += 2.39996 + rng.gauss(0, .5 * wild); e = -.55 + 1.45 * (i + .5) / n; c = math.sqrt(max(0, 1 - e * e)); r = wide / 2 * part * rng.uniform(.84 - .34 * wild, 1.14 + .30 * wild)
        if rng.random() < .30 * wild and i < n - 1: continue            # a gap where a limb was lost
        d = max(0, wide / 2 * (1 + rng.uniform(-.22, .16) * wild) - r); z = mid + e * (h - base) * .5 * (1 - part * .75) + rng.gauss(0, .5) * wild; x, y = d * c * math.cos(a), d * c * math.sin(a) * oval
        out.append((x * math.cos(turn) - y * math.sin(turn), x * math.sin(turn) + y * math.cos(turn), min(z, h - r * .8 * flat), r, r * .85 * flat))
    return out
def forked(h, base, wide, n=6, split=.5, flat=1.1):                      # two leaders, each with a crown of its own, one higher
    def f(r):
        a = r.random() * 6.28; out = []
        for sg, top, w in ((1, h, .62), (-1, h * r.uniform(.80, .90), .55)): out += [(x + sg * math.cos(a) * wide * .27, y + sg * math.sin(a) * wide * .27, z, rx, rz) for x, y, z, rx, rz in lumps(r, top, base + (h - base) * r.uniform(0, .15), wide * w, n, flat, .48, .55, .8)]
        return out
    return f
def onesided(h, base, wide, n=7, flat=1.0, lean=.30):                    # crowded by a neighbour: all of the crown to one side
    def f(r): a = r.random() * 6.28; return [(x + math.cos(a) * wide * lean * (z - base) / (h - base), y + math.sin(a) * wide * lean * (z - base) / (h - base), z, rx, rz) for x, y, z, rx, rz in lumps(r, h, base, wide, n, flat, .5, .5, 1.1) if x * math.cos(a) + y * math.sin(a) > -wide * .16]
    return f
def umbrella(h, base, wide, n=9, deep=.42):                              # a flat, spreading head
    return lambda r: [(0, 0, h - 1.5, wide * .22, 1.3)] + [(math.cos(a) * d, math.sin(a) * d, h - 1.0 - deep * (d / wide * 2) ** 2 * (h - base) - r.uniform(0, .6), q, q * .62) for i in range(n) for a, d, q in ((i * 2.4 + r.uniform(-.3, .3), wide * (.16 + .26 * ((i * 5) % n) / n), wide * r.uniform(.13, .19)),)]
def ragged(h, base, wide, n=8):                                          # an old tree that has lost its top and half its limbs: tufts with sky between
    return lambda r: [(math.cos(a) * d, math.sin(a) * d, z, q, q * r.uniform(.7, .95)) for i in range(n) for a, d, z, q in ((i * 2.4 + r.uniform(-.6, .6), wide * r.uniform(.12, .40), base + (h - base) * r.uniform(.08, .92), wide * r.uniform(.10, .20)),)]
def grow(rng, L, trunk, lean=(0, 0), N=700, step=.55, reach=3.6, kill=.9, up=.12, shell=.35, bend=.010):
    """Skeleton: nodes and their parents. The trunk goes straight to height `trunk`; from there it seeks points spread through the lumps."""
    V = np.array([l[3] ** 2 * l[4] for l in L]); V = V / V.sum(); r_ = np.random.default_rng(rng.randrange(1 << 30)); pts = []
    for _ in range(N):
        l = L[r_.choice(len(L), p=V)]; d = r_.standard_normal(3); d /= np.linalg.norm(d); q = (shell + (1 - shell) * r_.random()) ** .5; pts.append((l[0] + d[0] * l[3] * q, l[1] + d[1] * l[3] * q, l[2] + d[2] * l[4] * q))
    A = np.array(pts); n = max(2, round(trunk / step)); a = trunk * 7.3; sw = lambda t: (trunk * bend * math.sin(math.pi * t), trunk * bend * .5 * math.sin(6.283 * t)); P = [np.array([lean[0] * (i / n) ** 1.5 + math.cos(a) * u - math.sin(a) * v, lean[1] * (i / n) ** 1.5 + math.sin(a) * u + math.cos(a) * v, trunk * i / n - (.5 if i == 0 else 0)]) for i in range(n + 1) for u, v in (sw(i / n),)]; par = [-1] + list(range(n))
    while P[-1][2] < L[0][2] - L[0][4] * .3: P.append(P[-1] + np.array([rng.uniform(-.1, .1), rng.uniform(-.1, .1), step])); par.append(len(P) - 2)      # a leader into the crown
    for turn in range(90):
        Q = np.array(P); D = np.linalg.norm(A[:, None] - Q[None], axis=2); w = D.argmin(1); m = D[np.arange(len(A)), w]; ok = m < (reach if turn else 99); new = []
        for i in np.unique(w[ok]):
            v = A[ok & (w == i)] - Q[i]; v = (v / np.linalg.norm(v, axis=1)[:, None]).sum(0); v = v / (np.linalg.norm(v) + 1e-9) + np.array([0, 0, up]) + r_.normal(0, .10, 3); q = Q[i] + v / np.linalg.norm(v) * step
            if np.linalg.norm(Q - q, axis=1).min() > step * .35: new.append((int(i), q))
        if not new: break
        for i, q in new: P.append(q); par.append(i)
        Q = np.array(P[-len(new):]); A = A[np.linalg.norm(A[:, None] - Q[None], axis=2).min(1) > kill]
        if len(A) == 0: break
    return np.array(P), np.array(par)
def radii(P, par, r0, tip=.012, power=2.35):                            # a limb is as thick as all it carries
    r = np.zeros(len(P)); kids = np.zeros(len(P), int)
    for i in range(len(P) - 1, 0, -1): kids[par[i]] += 1
    order = sorted(range(len(P)), key=lambda i: -depth(par, i))
    for i in order:
        if kids[i] == 0: r[i] = tip ** power
        if par[i] >= 0: r[par[i]] += r[i]
    r = r ** (1 / power); return np.maximum(r * r0 / r[0], tip * .8), kids
def depth(par, i, memo={}):
    n = 0
    while par[i] >= 0: i = par[i]; n += 1
    return n
def limbs(P, par, r, least):
    """Runs of nodes thicker than `least`: from each fork the thickest child carries on, the others begin limbs of their own."""
    C = [[] for _ in P]
    for i in range(1, len(P)): C[par[i]].append(i)
    out, todo = [], [(0, None)]
    while todo:
        i, frm = todo.pop(); run = ([frm] if frm is not None else []) + [i]
        while True:
            c = sorted((k for k in C[i] if r[k] >= least), key=lambda k: -r[k])
            if not c: break
            todo += [(k, i) for k in c[1:]]; i = c[0]; run.append(i)
        if len(run) > 1: out.append(run)
    return out
def thin(run, P, tol):                                                  # leave out nodes that lie nearly on the line
    keep = [0]; i = 0
    while i < len(run) - 1:
        j = len(run) - 1
        while j > i + 1:
            a, b = P[run[i]], P[run[j]]; d = (b - a) / (np.linalg.norm(b - a) + 1e-9); q = P[run[i + 1:j]] - a
            if np.linalg.norm(q - (q @ d)[:, None] * d, axis=1).max() <= tol: break
            j -= 1
        keep.append(j); i = j
    return [run[k] for k in keep]
def spread(rng, P, ends, count, apart):
    """Picks places for `count` cards on the thin ends, evenly."""
    ends = list(ends); rng.shuffle(ends); out = []
    while len(out) < count and apart > .05:
        for i in ends:
            if len(out) >= count: break
            if all(np.linalg.norm(P[i] - P[j]) > apart for j in out): out.append(i)
        t = set(out); ends = [i for i in ends if i not in t]; apart *= .8
    first = list(out)
    while first and len(out) < count: out.append(first[rng.randrange(len(first))])      # more cards than ends: some carry two or three
    return out
class Crown:
    """What a tree's four levels share: the lumps, the skeleton, and where the light falls."""
    def __init__(s, seed, kind, h, base, wide, r0, trunk, lum=None, lean=(0, 0), N=700, card=1.35, droop=.25, up=.12, step=.55, sway=1.0, dark=.62, limb=.035, face=.25, skirt=.38, clump=True, torn=None, top='top', count=(850, 250, 48), **shape):
        s.rng = random.Random(seed); s.kind, s.h, s.base, s.wide, s.card, s.droop, s.sway, s.dark, s.limb, s.face, s.top, s.count, s.skirt, s.clump = kind, h, base, wide, card, droop, sway, dark, limb, face, top, count, skirt, clump
        s.skeleton(lum, trunk, lean, N, up, step, r0, shape)
        if torn: s.tear(*torn)
        s.torn = torn; s.LA = np.array(s.L); s.mid = np.array([lean[0], lean[1], base + (h - base) * .35]); far = np.zeros(len(s.P), int)
        for i in sorted(range(len(s.P)), key=lambda i: -depth(s.par, i)):
            if s.par[i] >= 0: far[s.par[i]] = max(far[s.par[i]], far[i] + 1)
        s.ends = [i for i in range(len(s.P)) if far[i] <= 3 and s.P[i][2] > s.base * .8]; s.leafy = s.P[s.ends]                   # the outermost two metres of each limb carry leaves
    def tear(s, high, keep):
        """Shellfire: the stem snapped at height `high`, and of the limbs only the share `keep` left."""
        ok = np.zeros(len(s.P), bool); gone = s.rng.random; ok[0] = True
        for i in sorted(range(1, len(s.P)), key=lambda i: depth(s.par, i)):
            j = s.par[i]; fork = s.r[i] < s.r[j] * .8; ok[i] = ok[j] and not (s.P[i][2] > high and s.r[i] > .035) and not (fork and gone() > keep ** .5) and (gone() > .05 or s.r[i] > .06)
        new = np.cumsum(ok) - 1; s.par = np.array([-1] + [int(new[s.par[i]]) for i in range(1, len(s.P)) if ok[i]]); s.P, s.r = s.P[ok], s.r[ok]
    def skeleton(s, lum, trunk, lean, N, up, step, r0, shape):
        s.L = lum(s.rng) if lum else lumps(s.rng, s.h, s.base, s.wide, **shape)
        s.P, s.par = grow(s.rng, s.L, trunk, lean, N, up=up, step=step, bend=.022 if s.kind == 'pine' else .010); s.r, s.kids = radii(s.P, s.par, r0)
    def out(s, p):                                                      # away from the middle of the nearest lump, and of the whole crown
        q = (np.asarray(p) - s.LA[:, :3]) / s.LA[:, [3, 3, 4]]; d = np.linalg.norm(q, axis=1); w = np.exp(-(d - d.min()) * 7); v = (q / (d[:, None] + 1e-6) * w[:, None]).sum(0) / w.sum(); m = np.asarray(p) - s.mid
        v = v * .72 + m / (np.linalg.norm(m) + 1e-6) * .42 + np.array([0, 0, .22]); return tuple(float(x) for x in v / (np.linalg.norm(v) + 1e-9))
    def light(s, p, reach=2.6):                                         # how much leaf lies above and outside: 1 open .. 0 buried
        v = s.leafy - np.asarray(p); d = np.linalg.norm(v, axis=1); n = np.asarray(s.out(p)) * .6 + np.array([0, 0, .6]); c = (v @ n) / (d + 1e-6); k = ((d < reach) & (d > .3) & (c > .35)).sum() / 9
        low = np.clip((p[2] - s.base) / (s.h - s.base + 1e-6), 0, 1); return float(np.clip(1.08 - .30 * k, 0, 1) * .75 + .25 * low)
    def tone(s, p): return s.dark + (1 - s.dark) * s.light(p)
    def wood(s, m, least, n, tol):
        for run in limbs(s.P, s.par, s.r, least):
            q = thin(run, s.P, tol * (.3 if run[0] == 0 and n > 3 else 1)); R = [float(s.r[i]) for i in q]
            if q[0] == 0: R[0] *= 1.45                                  # the foot of the trunk
            m.tube([tuple(map(float, s.P[i])) for i in q], R, n if run[0] == 0 else min(n, 6) if R[0] > .10 else max(3, min(n, 6) - 2), s.kind, (.92,) * 3, [max(0, .30 * s.sway * (s.P[i][2] / s.h - .25)) for i in q], warm=[q[0] > 0 or s.P[i][2] > s.h * .36 for i in q])
    def cards(s, m, count, size, parts, seed=5, apart=.55, bend=.55, clump=False):
        rng = random.Random(seed)
        seen = set()
        for i in spread(rng, s.P, s.ends, count, size * apart):
            p = s.P[i] + (np.array([rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, .7)]) * size * .28 if i in seen else 0); seen.add(i); j = s.par[i]; d = p - s.P[j] if j >= 0 else np.array([0, 0, 1.0]); n = np.array(s.out(p)); d = d / (np.linalg.norm(d) + 1e-9) * .5 + n * .8 + np.array([rng.gauss(0, .35), rng.gauss(0, .35), rng.gauss(0, .25) - s.droop]); d /= np.linalg.norm(d)
            f = n * .75 + np.array([rng.gauss(0, bend), rng.gauss(0, bend), rng.gauss(0, bend * .7) + s.face]); w = np.cross(d, f); w /= np.linalg.norm(w) + 1e-9; z = size * rng.uniform(.82, 1.2); o = p - d * z * .28; vary = .08
            if clump:                                                   # a round clump facing outwards, turned any way
                f = n + np.array([rng.gauss(0, .42), rng.gauss(0, .42), rng.gauss(0, .30) + .12]); f /= np.linalg.norm(f); d = np.cross(f, np.array([rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1)])); d /= np.linalg.norm(d); w = np.cross(d, f); o = p - d * z * .5; vary = .13
            P = [tuple(map(float, q)) for q in (o - w * z / 2, o + w * z / 2, o + w * z / 2 + d * z, o - w * z / 2 + d * z)]; a, b = rng.uniform(-vary, vary), rng.uniform(-.06, .06); h = p[2] / s.h
            T = [(min(1, t * (1 + a + b)), min(1, t * (1 + a)), min(1, t * (1 + a - b))) for t in map(s.tone, P)]
            m.quad(P, [s.out(q) for q in P], s.kind, parts[rng.randrange(len(parts))], T, [min(1, s.sway * (.18 + .35 * h))] * 2 + [min(1, s.sway * (.45 + .55 * h))] * 2)
    def reach(s): return max(math.hypot(p[0], p[1]) for p in s.leafy) + s.card * .75       # half the side of the picture from above
    def roof(s, x, y):                                                  # height of the crown's upper side
        b = [lz + rz * math.sqrt(q) for lx, ly, lz, rx, rz in s.L for q in (1 - ((x - lx) ** 2 + (y - ly) ** 2) / (rx * 1.08) ** 2,) if q > 0]; return max(b) if b else s.base + (s.h - s.base) * .15
    def dome(s, m, n=7, ring=.6):
        """The farthest level: a cap in the shape of the crown wearing its picture from above, and a sliver of trunk."""
        R = s.reach(); A = [(math.cos(6.283185 * k / n), math.sin(6.283185 * k / n)) for k in range(n)]; low = s.base + (s.h - s.base) * s.skirt
        def at(x, y, z, t): return ((x, y, z), s.out((x * .9, y * .9, max(z, low))), tuv(s.kind, s.top, .5 + x / R * .5, .5 + y / R * .5), (t, t, t, .4))
        o = [at(c * R * .97, q * R * .97, low, .75) for c, q in A]; i = [at(c * R * ring, q * R * ring, s.roof(c * R * ring, q * R * ring), .95) for c, q in A]; c = at(0, 0, s.roof(0, 0), 1.0)
        for k in range(n): j = (k + 1) % n; m.fan([o[k], o[j], i[j], i[k]]); m.fan([i[k], i[j], c])
        t = s.P[0]; r = float(s.r[0]) * 1.3
        for a, b in ((1, 0), (0, 1)): m.fan([((float(t[0]) + a * k * r, float(t[1]) + b * k * r, z), (b * .9, -a * .9, .3), tuv(s.kind, 'bark', u, v), (.8, .8, .8, 0)) for k, z, u, v in ((-1, -.5, 0, 0), (1, -.5, 1, 0), (0, s.base + 1.5, .5, 1))])
    def levels(s):
        near, mid, far = s.count
        if s.torn: return s.wrecked()
        a, b, c, d = Card(), Card(), Card(), Card()
        s.wood(a, s.limb, 8 if s.kind == 'pine' else 6, .16); s.cards(a, near, s.card, ('spray0', 'spray1'))
        if s.kind == 'spruce' and s.base > 1.5:                         # below the living crown: short dead boughs that hang
            r = random.Random(11)
            for k in range(16): z = s.base * r.uniform(.35, 1.25); g = k * 2.4 + r.uniform(-.4, .4); L = r.uniform(.7, 1.3); x, y = math.cos(g), math.sin(g); w = L * .32; e = z - L * r.uniform(.35, .75); a.quad([(y * w, -x * w, z), (-y * w, x * w, z), (x * L - y * w, y * L + x * w, e), (x * L + y * w, y * L - x * w, e)], [(x * .5, y * .5, .7)] * 4, s.kind, 'dead', [(.7,) * 3] * 4, [0, 0, .15, .15])
        s.wood(b, min(max(.09, s.limb * 2), s.r[1] * .7), 4, .30); s.cards(b, mid, s.card * 1.55, ('bough0', 'bough1'), 6, clump=s.clump)
        s.wood(c, min(max(.17, s.limb * 3), s.r[1] * .7), 3, .8); s.cards(c, far, s.card * (2.25 if s.clump else 2.8), ('bough0', 'bough1'), 7, .5, .4, clump=s.clump)
        s.dome(d); return [a, b, c, d]

    def wrecked(s):
        out = []
        for l, (least, n, tol) in enumerate(((.02, 6, .10), (.05, 4, .25), (.09, 3, .7), (.12, 3, 2.0))):
            m = Card(); s.wood(m, min(least, s.r[1] * .7), n, tol)
            if l < 2: s.cards(m, (s.count[0], s.count[0] // 3)[l], s.card * (1.1, 1.8)[l], ('dead', 'dead', 'dead', 'spray0'), 9)
            stem = [r for r in limbs(s.P, s.par, s.r, s.r[1] * .6)][0]; e = s.P[stem[-1]]; r = float(s.r[stem[-1]])
            for k in range((5, 3, 0, 0)[l]):                            # pale splinters where it broke
                a = 6.283 * k / 5 + 1; q = (math.cos(a) * r * .6, math.sin(a) * r * .6); t = float(e[2]) + r * (2.2 + 3.5 * s.rng.random()); w = r * .55; N = unit((q[0], q[1], r))
                m.fan([((float(e[0]) + q[0] - q[1] * w / r, float(e[1]) + q[1] + q[0] * w / r, float(e[2]) - r), N, tuv(s.kind, 'split', 0, 0), (1, 1, 1, 0)), ((float(e[0]) + q[0] + q[1] * w / r, float(e[1]) + q[1] - q[0] * w / r, float(e[2]) - r), N, tuv(s.kind, 'split', 1, 0), (1, 1, 1, 0)), ((float(e[0]) + q[0] * .5, float(e[1]) + q[1] * .5, t), N, tuv(s.kind, 'split', .5, 1), (1, 1, 1, 0))])
            out.append(m)
        return out

class Spire(Crown):
    """Spruce, fir and larch: one straight stem, whorls of boughs from it, each lower and longer than the one above. wide: across the lowest boughs."""
    def __init__(s, seed, kind, h, base, wide, r0, sag=.35, gap=.75, boughs=6, **k):
        s.sag, s.gap, s.boughs = sag, gap, boughs; super().__init__(seed, kind, h, base, wide, r0, h, **{**dict(face=1.3, skirt=.02, clump=False), **k})
        if kind in ('spruce', 'fir', 'larch'): s.ends = [i for i in s.boughs_ if math.hypot(s.P[i][0], s.P[i][1]) > .22 * s.full(min(h, float(s.P[i][2])))]           # needles all along the bough, not only at its end: nobody looks through to the stem
    def skeleton(s, lum, trunk, lean, N, up, step, r0, shape):
        rng = s.rng; H = s.h; P = [np.array([0, 0, -.5])]; par = [-1]; r = [r0 * 1.0]; z = 0.0; n = round(H / .5)
        for i in range(1, n + 1): P.append(np.array([0, 0, H * i / n])); par.append(i - 1); r.append(max(.012, r0 * (1 - i / n) ** .9))
        z = s.base; a = rng.random() * 6.28; full = s.full
        while z < H - .35:
            m = s.boughs if z < H * .75 else max(3, s.boughs - 2)
            for b in range(m):
                a += 6.283 / m + rng.gauss(0, .22); L = full(z) * rng.uniform(.72, 1.12); i = min(n, max(0, round(z / H * n))); k = max(1, round(L / .45)); q = P[i] * 1.0; q[2] = z + rng.uniform(-.2, .2); j = i
                for t in range(1, k + 1): f = t / k; p = q + np.array([math.cos(a) * L * f, math.sin(a) * L * f, L * (-s.sag * f + s.sag * .75 * f ** 3)]); P.append(p); par.append(j); r.append(max(.012, (.034 if s.kind == 'spruce' else .045) * L / 3 * (1 - f) + .012)); j = len(P) - 1
            a += .9; z += s.gap * (1 - .45 * (z - s.base) / (H - s.base)) * rng.uniform(.85, 1.15)
        s.boughs_ = range(n + 1, len(P)); s.P, s.par, s.r, s.kids = np.array(P), np.array(par), np.array(r), None; s.L = [(0, 0, s.base + (H - s.base) * t, full(s.base + (H - s.base) * t), (H - s.base) * .13) for t in (.06, .22, .4, .58, .76, .92)]
    def full(s, z): return s.wide / 2 * max(.05, (1 - (z - s.base) / (s.h - s.base))) ** .85            # how far the boughs reach at height z
    rise = .62
    def out(s, p): d = math.hypot(p[0], p[1]) + 1e-6; k = min(1, d / .5); return unit((p[0] / d * k, p[1] / d * k, s.rise + .5 * (1 - k)))
    def light(s, p, reach=0): f = math.hypot(p[0], p[1]) / (s.full(min(p[2], s.h)) + .1); return float(np.clip(.15 + .85 * f, 0, 1) * .8 + .2 * np.clip((p[2] - s.base) / (s.h - s.base), 0, 1))
    def roof(s, x, y): d = math.hypot(x, y) / (s.wide / 2); return s.base + (s.h - s.base) * max(0, 1 - min(1, d) ** 1.15)

class Column(Spire):
    """Lombardy poplar and cypress: many thin branches rising close along the stem. fat: where it is widest, 0 foot .. 1 top."""
    rise = .30
    def __init__(s, seed, kind, h, base, wide, r0, fat=.35, **k): s.fat = fat; super().__init__(seed, kind, h, base, wide, r0, sag=-1.7, **{**dict(gap=.62, boughs=6), **k})
    def full(s, z): t = min(1, max(0, (z - s.base) / (s.h - s.base))); q = abs(t - s.fat) / (s.fat if t < s.fat else 1 - s.fat); return s.wide / 2 * max(.12, 1 - (.55 if t < s.fat else .92) * q ** 2.2)
    def roof(s, x, y): d = math.hypot(x, y) / (s.wide / 2); return s.base + (s.h - s.base) * max(.2, 1 - .65 * min(1, d) ** 2.5)
def join(*parts):
    """Several trees as one model: (levels, x, y, turn, size)."""
    out = [Card() for _ in range(4)]
    for i, (lv, x, y, turn, size) in enumerate(parts):
        for l, (m, q) in enumerate(zip(out, lv)):
            if l == 3:                                                  # from afar one cap stands for them all
                if i: continue
                size *= 1.5
            n = len(m.tri); m.put(q, turn, (x, y, 0), size); m.solid |= {i + n for i in q.solid}
    return out
def patch(seed, kind, w, d, h, count):
    """Standing plants (reeds, corn left over): upright cards in all directions."""
    rng = random.Random(seed); out = []
    for l, n in enumerate((count, count // 3, count // 9, 3)):
        m = Card()
        for i in range(n):
            a = rng.random() * 3.1416 if l < 3 else i * 1.047; x, y = (rng.uniform(-w / 2, w / 2), rng.uniform(-d / 2, d / 2)) if l < 3 else (0, 0); z = h * rng.uniform(.8, 1.1) * (1 if l == 0 else 1.05); s = z * (1, 1.5, 2.4, 2.4)[l]; c, q = math.cos(a) * s / 2, math.sin(a) * s / 2; t = rng.uniform(.82, 1.0); part = 'spray%d' % (i % 2) if l == 0 else 'bough%d' % (i % 2)
            N = [unit((-q * .4, c * .4, 1)), unit((-q * .4, c * .4, 1)), unit((c * .5, q * .5, 1.5)), unit((-c * .5, -q * .5, 1.5))]
            m.quad([(x - c, y - q, -.1), (x + c, y + q, -.1), (x + c, y + q, z), (x - c, y - q, z)], N, kind, part, [(t * .72,) * 3] * 2 + [(t,) * 3] * 2, [0, 0, .9, .9])
        out.append(m)
    return out
def litter(seed, things, wide, deep, size, near, mid, turn=.75, low=False):
    """Plants of the forest floor: a few cards rooted in the ground, leaning outwards. things: (kind, picture, share, height / width)."""
    out = []
    for l, n in enumerate((near, mid, 4, 2)):
        rng = random.Random(seed); m = Card()
        for i in range(n):
            u = rng.random(); k = next((t for t in things if (u := u - t[2]) <= 0), things[0]); a = rng.random() * 6.283; r = math.sqrt(rng.random()); x, y = (math.cos(a) * r * wide / 2, math.sin(a) * r * deep / 2) if l < 3 else ((i - .5) * wide * .3, 0); b = rng.random() * 6.283 if l < 3 else i * 1.57; s = size * rng.uniform(.75, 1.2) * (1, 1.25, 1.9, 2.2)[l]; h = s * k[3] * (1, 1, .8, .7)[l]; lean = turn * rng.uniform(.5, 1.2) * (1, 1, 1.3, 1.3)[l]
            if low and i % 2 and l < 2: s *= .72; h *= .5; lean *= .6                                     # every second one small, close to the ground
            c, q = math.cos(b), math.sin(b); o = (-q, c); P = [(x - c * s / 2, y - q * s / 2, -.06), (x + c * s / 2, y + q * s / 2, -.06), (x + c * s / 2 + o[0] * h * math.sin(lean), y + q * s / 2 + o[1] * h * math.sin(lean), h * math.cos(lean)), (x - c * s / 2 + o[0] * h * math.sin(lean), y - q * s / 2 + o[1] * h * math.sin(lean), h * math.cos(lean))]
            t = rng.uniform(.80, 1.0); N = [unit((-o[0] * .35, -o[1] * .35, 1))] * 4; g = (1 + rng.uniform(-.10, .10), 1, 1 + rng.uniform(-.1, .1)); m.quad(P, N, k[0], k[1], [tuple(min(1, t * .60 * v) for v in g)] * 2 + [tuple(min(1, t * v) for v in g)] * 2, [0, 0, .5, .5])
        out.append(m)
    return out
def deadwood(seed, kind, long, r0, boughs=2):
    """A fallen stem with a few bare boughs, cheap: under 60 triangles."""
    out = []; rng = random.Random(seed); bend = rng.uniform(-.3, .3)
    for l, n in enumerate((6, 4, 3, 3)):
        m = Card(); P = [(-long / 2, 0, r0 * .7), (long * .05, bend, r0 * .8), (long / 2, bend * .3, r0 * .45)]; P = P if l < 2 else P[::2]; m.tube(P, [r0, r0 * .8, r0 * .45] if l < 2 else [r0, r0 * .45], n, kind)
        if l < 2: m.fan([((-long / 2, -r0 * math.cos(6.283 * k / n), r0 * .7 + r0 * math.sin(6.283 * k / n)), (-1, 0, .2), tuv(kind, 'split', .5 + .45 * math.cos(6.283 * k / n), .5 + .2 * math.sin(6.283 * k / n)), (.75, .7, .62, 0)) for k in range(n)])
        for k in range(boughs if l < 3 else 0): x = long * (.02 + .26 * k); a = .9 * (-1) ** k; q = long * .34; c = (math.sin(a), math.cos(a)); m.quad([(x - .35 * q, bend * .5, r0 * .5), (x + .35 * q, bend * .5, r0 * .5), (x + .6 * q, c[0] * q, .1 + c[1] * q * .55), (x - .1 * q, c[0] * q, .1 + c[1] * q * .55)], [(0, 0, 1)] * 4, kind, 'dead', [(.85,) * 3] * 4, [0, 0, .2, .2])
        out.append(m)
    return out
def thrown(c):
    """A living tree blown over: its foot at the origin with the torn-up roots, the crown towards +x, crushed underneath."""
    out = []; rng = random.Random(5); r0 = float(c.r[0]); up = r0 + .35; R = max(.8, r0 * 4.2)
    low = lambda q: q * .62 + up if q > 0 else up * math.exp(q / (c.wide * .5 + .1) * 1.6) + .02                                     # what was at -x lies under the stem
    for l, t in enumerate(c.levels()):
        m = Card(); m.solid = set(t.solid); m.tri = [tuple(((p[2] + .1, p[1] * 1.08, low(-p[0])), unit((n[2], n[1], -n[0] + .35)), uv, (*q[:3], 0.0)) for p, n, uv, q in v)[::1] for v in t.tri]
        if l < 3:
            n = (11, 8, 5)[l]; P = [(rng.uniform(-.25, .1), R * rng.uniform(.75, 1.15) * math.cos(6.283 * k / n), max(-.1, up * .6 + R * rng.uniform(.75, 1.15) * math.sin(6.283 * k / n))) for k in range(n)]
            for sg, tone in ((-1, .42), (1, .34)):
                for k in range(n): a, b = P[k], P[(k + 1) % n]; q = [a, b, (-.45 * (sg < 0) + .15, 0, up * .8)]; q = q if sg > 0 else q[::-1]; m.fan([(p, (sg, 0, .15), tuv(c.kind, 'bark', .5 + p[1] / R * .45, .5 + (p[2] - up) / R * .2), (tone * 1.1, tone * .9, tone * .7, 0)) for p in q])
        out.append(m)
    return out
def felled(seed, kind, long, r0, twigs=0):
    """A stem lying on the ground, and the stump it came from."""
    out = []; rng = random.Random(seed)
    for l, n in enumerate((8, 6, 4, 3)):
        m = Card(); z = r0 * .85; P = [(-long / 2, 0, z), (-long * .1, .12 * long / 9, z * .95), (long / 2, 0, z * .7)]; m.tube(P, [r0, r0 * .85, r0 * .6], n, kind)
        for (x, y, h), r, sg in ((P[0], r0, -1), (P[2], r0 * .6, 1)): m.fan([((x, y + r * math.cos(6.283 * k / n) * -sg, h + r * math.sin(6.283 * k / n)), (sg, 0, .2), tuv(kind, 'split', .5 + .45 * math.cos(6.283 * k / n), .5 + .2 * math.sin(6.283 * k / n)), (.95, .9, .85, 0)) for k in range(n)])
        if l < 3:
            x = -long / 2 - 1.2; m.tube([(x, .2, -.4), (x, .2, .45)], [r0 * 1.35, r0 * 1.02], n, kind); m.fan([((x + r0 * 1.02 * math.cos(6.283 * k / n), .2 + r0 * 1.02 * math.sin(6.283 * k / n), .45), (0, 0, 1), tuv(kind, 'split', .5 + .45 * math.cos(6.283 * k / n), .5 + .2 * math.sin(6.283 * k / n)), (1, .95, .9, 0)) for k in range(n)])
        for k in range((twigs, twigs // 2, 0, 0)[l]):
            x = long * rng.uniform(.05, .5); a = rng.uniform(-1, 1) * 1.2; q = rng.uniform(1.2, 2.0); c = (math.sin(a), math.cos(a)); m.quad([(x - .6 * q / 2, c[0] * .1, z), (x + .6 * q / 2, c[0] * .1, z), (x + .9 * q, c[0] * q, z * .5 + max(.05, c[1] * q)), (x - .1 * q, c[0] * q, z * .5 + max(.05, c[1] * q))], [(0, 0, 1)] * 4, kind, rng.choice(('dead', 'spray0')), [(.8,) * 3] * 4, [0, 0, .3, .3])
        out.append(m)
    return out

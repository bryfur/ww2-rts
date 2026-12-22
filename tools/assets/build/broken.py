# Houses that have been hit, made from the living ones: X_STEM_Holed_n has a shell hole in roof and front wall towards its right end (x > 0, y < 0), X_STEM_Half_n has lost that end, X_STEM_Burning_n the cover of its
# roof in the middle, rafters charred. Same number, same footprint, same place as X_STEM_n, so that one can take the other's place. Also fences and walls that lie flat, and single pieces that fly.
# Made for the physics agent, who chooses by what hit the house. How it is done: triangles near the hole are cut smaller, those inside it are left out, the edge is blackened, and what shows then is added:
# loft, floors, a wall across, rafters, rubble. The game draws both sides of a face, so walls need no inner side of their own.
# Sources: photographs of damaged villages and towns of 1939 in general; sizes and shapes of the holes are ours.
import sys, os, importlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from works import *
import ruins
CHAR, SOOT, PLANK = (.022, .019, .017), .30, (1.0, .9, .72)
STEMS = ('Polish', 'Log', 'Prussian', 'Silesian', 'German', 'French', 'Ukrainian', 'Dutch', 'LowGerman', 'Russian', 'British', 'Norman', 'Mediterranean'); KINDS = ('Cottage', 'Barn', 'Stable', 'TownHouse', 'Tenement', 'Shed')
import kit
class Blind:                                                            # windows without glass or frames: black holes
    def __enter__(s): s.old = kit.Mesh.cell; old = s.old; kit.Mesh.cell = lambda m, o, al, up, w, h, name, tint=1.0, a=0.0, flip=False: None if name.startswith('shutter') else old(m, o, al, up, w, h, 'dark', .5)
    def __exit__(s, *a): kit.Mesh.cell = s.old
def living(names=None):
    """{name: its four meshes}, from the modules that make them."""
    out = {}
    for k in ('farm_pl', 'farm_east', 'farm_west', 'farm_rest', 'towns', 'yard', 'west'):
        M = importlib.import_module(k); keep = M.model, folk_model(M); grab = lambda name, levels, *a, **q: list(levels); M.model = grab; old = keep[1]
        if old: old.model = grab
        try: out |= {n: v for n, v in M.build(names).items() if n.split('_')[0] in KINDS and n.split('_')[1] in STEMS and len(n.split('_')) == 3}
        finally:
            M.model = keep[0]
            if old: old.model = REAL
    return out
import folk; REAL = folk.model
def folk_model(M): return folk
class Shape:
    """What is known of a house from its mesh: half length and depth of the walls, height of the eaves and the ridge, and how its roof lies."""
    def __init__(s, m):
        W = [t for t in m.tri if all(abs(v[1][2]) < .12 for v in t) and min(v[0][2] for v in t) < .6]; big = lambda i: max((abs(v[0][i]) for t in W for v in t if abs(v[1][i]) > .9), default=max(abs(v[0][i]) for t in m.tri for v in t) - .4)
        s.a, s.b = big(0), big(1)
        F = [t for t in m.tri if t[0][1][1] < -.12 and t[0][1][2] > .3 and all(abs(v[0][0]) < s.a + 1 for v in t)]; area = lambda t: math.sqrt(dot(*(cross(sub(t[1][0], t[0][0]), sub(t[2][0], t[0][0])),) * 2)); s.top = max((v[0][2] for t in m.tri for v in t if t[0][1][2] > .3 and abs(v[0][1]) < s.b * .35), default=max(v[0][2] for t in m.tri for v in t))
        if F: n = [sum(area(t) * unit(cross(sub(t[1][0], t[0][0]), sub(t[2][0], t[0][0])))[i] for t in F) for i in range(3)]; s.slope = max(.05, -n[1] / n[2]); big = max(F, key=area); c = [sum(v[0][i] for v in big) / 3 for i in range(3)]; s.eave = c[2] - s.slope * (c[1] + s.b)
        else: s.slope, s.eave = .1, s.top - .6
        s.eave = min(max(s.eave, 1.9), s.top - .2); s.big = max(1.0, (s.a * s.eave / 42) ** .6)     # large houses break into larger pieces
    def roof(s, y): return s.eave + s.slope * (s.b - abs(y))
def halve(t):
    """A triangle cut in two across its longest side."""
    k = max(range(3), key=lambda i: math.dist(t[i][0], t[(i + 1) % 3][0])); a, b, c = t[k], t[(k + 1) % 3], t[(k + 2) % 3]; m = tuple(tuple((x + y) / 2 for x, y in zip(p, q)) for p, q in zip(a, b)); return (a, m, c), (m, b, c)
def cut(m, out, fine_, soot, dark=SOOT):
    """Leaves out what lies where out(p) > 0 (metres inside, roughly), cutting the triangles at the edge down to `fine_`; blackens within `soot` metres of it."""
    done, todo = [], list(m.tri)
    while todo:
        t = todo.pop(); d = [out(v[0]) for v in t]; c = out(tuple(sum(v[0][i] for v in t) / 3 for i in range(3))); L = max(math.dist(t[i][0], t[(i + 1) % 3][0]) for i in range(3))
        if L > fine_:                                                   # does the edge run through it?
            e = d + [c] + [out(tuple((x + y) / 2 for x, y in zip(t[i][0], t[(i + 1) % 3][0]))) for i in range(3)]
            if min(e) <= 0 < max(e): todo += halve(t); continue
        if c > 0: continue
        done.append(tuple((p, n, uv, (*(x * (1 - (1 - dark) * max(0.0, 1 + e / soot)) if e > -soot else x for x in q[:3]), q[3])) for (p, n, uv, q), e in zip(t, d)))
    m.tri = done
def jag(seed): r = random.Random(seed); P = [r.random() * 6.283 for _ in range(6)]; return lambda x, y, z: .5 * (math.sin(x * 2.1 + P[0]) + math.sin(y * 2.7 + z * 1.3 + P[1])) + .35 * (math.sin(z * 4.9 + P[2]) + math.sin(x * 5.3 + y * 3.1 + P[3])) + .2 * math.sin(x * 9.7 + z * 8.3 + P[4])
def mats(m, name):                                                      # what falls: walls of wood, or of brick
    return ('logs', .55) if m.page == 0 and not name.startswith(('Cottage_Ukrainian',)) else ('plaster', .62) if m.page == 0 else ('brick', .78)
def mess(m, l, s, name, x0, x1, y0, y1, high, seed, n=34):                # rubble and broken beams over a box on the ground
    r = random.Random(seed); wood = mats(m, name)[0] == 'logs'; k = (1, 3, 6, 14)[l]; cx, cy, a, b = (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2
    if l < 3: N = (12, 9, 6)[l]; P = [(cx + a * 1.05 * math.cos(6.283 * i / N) * r.uniform(.85, 1.1), cy + b * 1.05 * math.sin(6.283 * i / N) * r.uniform(.85, 1.1), -.05) for i in range(N)]; T = (cx + r.uniform(-.2, .2) * a, cy + r.uniform(-.2, .2) * b, high); Q = [tuple((u * .5 + v * .5) if i < 2 else high * r.uniform(.45, .75) for i, (u, v) in enumerate(zip(p, T))) for p in P]; c = ('thatch', .34) if wood else ('dirt', (.95, .86, .76)); [(m.poly([P[i], P[(i + 1) % N], Q[(i + 1) % N]], *c), m.poly([P[i], Q[(i + 1) % N], Q[i]], *c), m.poly([Q[i], Q[(i + 1) % N], T], *c)) for i in range(N)]
    for i in range(n // k):
        x, y = cx + a * r.uniform(-1.1, 1.1), cy + b * r.uniform(-1.1, 1.1); e = max(0, 1 - ((x - cx) / a) ** 2 * .7 - ((y - cy) / b) ** 2 * .7); z = high * e * .8
        if i % 3 == 0: q, t, w = r.uniform(1.2, 3.0), r.uniform(0, 3.14), .16 * (1 + .6 * (l > 1)); m.beam((x - q / 2 * math.cos(t), y - q / 2 * math.sin(t), z * r.uniform(.5, 1)), (x + q / 2 * math.cos(t), y + q / 2 * math.sin(t), z + r.uniform(.1, 1.0)), w, w, 'flat' if i % 6 else 'boards', CHAR if i % 6 else PLANK, ends=l == 0)
        elif not wood: h = r.uniform(.12, .34) * (1 + .7 * (l > 0)); m.box(-h, -h * .6, -.3, h, h * .6, z + h, *mats(m, name), turn=r.uniform(0, 3), at=(x, y, 0))
        else: q, t = r.uniform(.8, 2.2), r.uniform(0, 3.14); m.beam((x - q / 2 * math.cos(t), y - q / 2 * math.sin(t), z + .1), (x + q / 2 * math.cos(t), y + q / 2 * math.sin(t), z + .15), .22, .2, 'logs', .5, ends=l == 0)
def rafters(m, l, s, X, col, both=True, lath=True, r=None):              # from the eaves to the ridge, on the given places, with laths over them
    w = (.13, .16, .26, .4)[l]; y_ = s.b * .97; c = ('flat', col) if len(col) == 3 and max(col) < .2 else ('boards', col)
    for x in X:
        for g in (-1, 1) if both else (-1,): e = r.uniform(0, .5) if r else 0; m.beam((x, g * y_, s.roof(y_) - .12), (x, g * y_ * e, s.roof(y_ * e) - .12), w, w * 1.2, *c, ends=False)
    if lath and l < 2 and len(X) > 1: [m.beam((min(X) - .2, g * y_ * (1 - t), s.roof(y_ * (1 - t)) - .02), (max(X) + .2, g * y_ * (1 - t), s.roof(y_ * (1 - t)) - .02), .06, .05, *c, ends=False) for g in ((-1, 1) if both else (-1,)) for t in ((.2, .45, .7) if l == 0 else (.45,))]
def sheet(m, x0, x1, y, z, mat, tint): m.poly([(x0, -y, z), (x1, -y, z), (x1, y, z), (x0, y, z)], mat, tint); m.poly([(x0, y, z - .12), (x1, y, z - .12), (x1, -y, z - .12), (x0, -y, z - .12)], mat, dim(tint, .6))
def storeys(s): n = max(1, round((s.eave - .3) / 3.2)); return [s.eave / n * i for i in range(1, n + 1)]
def holed(m, l, s, name, seed):
    r = random.Random(seed); j = jag(seed); cx = s.a * r.uniform(.30, .48); R = min(2.3, s.b * .62) * r.uniform(.9, 1.1); my = -s.b * .55; mz = s.roof(my); wz = s.eave * (.55 if s.eave < 4 else .72); wr = min(1.7, s.eave * .42)
    if s.slope < .5: mz -= .1
    def out(p):
        a = R - math.sqrt((p[0] - cx) ** 2 + ((p[1] - my) * 1.0) ** 2 + ((p[2] - mz) * .8) ** 2) + j(*p) * .42; b = (wr - math.sqrt((p[0] - cx + .3) ** 2 * .7 + (p[2] - wz) ** 2) + j(*p) * .34) if p[1] < -s.b + .45 else -9.0; return max(a, b)
    if l == 3: m.poly([(cx - R * .8, my - R * .6, s.roof(my - R * .6) + .4), (cx + R * .8, my - R * .5, s.roof(my - R * .5) + .4), (cx + R * .5, my + R * .6, s.roof(my + R * .6) + .4), (cx - R * .5, my + R * .6, s.roof(my + R * .6) + .4)], 'flat', CHAR); return m
    cut(m, out, (.8, 1.5, 3.0)[l] * s.big, 1.1); rafters(m, l, s, [cx - .8, cx + .15, cx + 1.0][:(3, 3, 1)[l]], PLANK, both=False, r=r)
    for z in storeys(s): sheet(m, -s.a * .2, s.a * .96, s.b * .95, z - .1, 'boards', dim(PLANK, .75))
    m.poly([(-s.a * .95, -s.b * .95, .06), (s.a * .95, -s.b * .95, .06), (s.a * .95, s.b * .95, .06), (-s.a * .95, s.b * .95, .06)], 'dirt', .6); mess(m, l, s, name, cx - 2.2, cx + 1.8, -s.b - 2.4, -s.b + .3, .75, seed + 1, 26); return m
def half(m, l, s, name, seed):
    r = random.Random(seed); j = jag(seed + 5); x0 = s.a * r.uniform(-.05, .18); lean = r.uniform(.10, .28); stub = lambda x, y: .5 + .5 * j(x, y, 0) + (.8 if y > 0 else 0)
    out = lambda p: min(p[0] - x0 - lean * (s.eave - p[2]) * .8 + j(*p) * .55, (p[2] - max(.15, stub(p[0], p[1]))) * 1.2)
    if l == 3: cut(m, lambda p: p[0] - x0, 6.0 * s.big, .5); m.poly([(x0, -s.b, 0), (x0, s.b, 0), (x0, s.b, s.eave), (x0, 0, s.top), (x0, -s.b, s.eave)], *mats(m, name), plain=True); m.poly([(x0, -s.b, .1), (s.a, -s.b, .1), (s.a, s.b, .1), (x0, s.b, .1)], 'flat', (.06, .055, .05)); return m
    cut(m, out, (.95, 2.1, 4.0)[l] * s.big, .7, .5); x = x0 - .7; c = ('plaster', (.86, .84, .78)); Z = [0, *storeys(s)]
    for z0, z1 in zip(Z, Z[1:]): m.poly([(x, -s.b * .96, z0), (x, s.b * .96, z0), (x, s.b * .96, z1), (x, -s.b * .96, z1)], c[0], dim(c[1], r.uniform(.75, 1.0))); m.cell((x + .03, s.b * r.uniform(-.4, .3), z0 + .05), (0, 1, 0), (0, 0, 1), .95, min(2.0, z1 - z0 - .3), 'dark') if l < 2 else None; sheet(m, -s.a * .5, x0 + r.uniform(.1, 1.3), s.b * .95, z1 - .05, 'boards', dim(PLANK, .75))       # a wall across, a door in it, the floor above broken off
    m.poly([(x - .3, -s.b * .95, s.eave), (x - .3, s.b * .95, s.eave), (x - .3, 0, s.roof(0) - .25)], 'boards', .45) if s.slope > .3 else None
    rafters(m, l, s, [x0 - .3, x0 + .5, x0 + 1.3][:(3, 2, 1)[l]], PLANK, r=r); m.poly([(-s.a * .95, -s.b * .95, .06), (s.a * .97, -s.b * .95, .06), (s.a * .97, s.b * .95, .06), (-s.a * .95, s.b * .95, .06)], 'dirt', .7)
    mess(m, l, s, name, x0 + .6, s.a + 1.2, -s.b - .6, s.b + .5, min(2.4, .55 + s.eave * .16), seed + 2, 60); return m
def burning(m, l, s, name, seed):
    r = random.Random(seed); j = jag(seed + 9); w = s.a * r.uniform(.42, .58); c = s.a * r.uniform(-.2, .2); roofy = lambda p: p[2] > s.roof(p[1]) - .75 and p[2] > s.eave - .5
    if l < 3: cut(m, lambda p: (w - abs(p[0] - c) + j(*p) * .8) * .8 if roofy(p) else -9.0, (.9, 1.7, 3.0)[l] * s.big, 2.6, .10)
    z0 = s.eave * .5; m.tri = [tuple((p, n, uv, (*(x * (max(.22, 1 - .75 * max(0, (p[2] - z0) / (s.top - z0)))) for x in q[:3]), q[3])) for p, n, uv, q in t) for t in m.tri]
    if l < 3: rafters(m, l, s, list(np.arange(c - w - .6, c + w + .7, (.95, 1.3, 2.6)[l])), CHAR, lath=False); sheet(m, -s.a * .96, s.a * .96, s.b * .95, s.eave - .05, 'flat', (.03, .025, .022)); m.beam((c - w - 1, 0, s.roof(0) - .2), (c + w + 1, 0, s.roof(0) - .2), .16, .2, 'flat', CHAR, ends=False)
    return m
def ruined(m, l, s, name, seed):
    """What is left in the end: masonry stands with broken tops, of timber hardly more than the lowest logs, and the chimney."""
    r = random.Random(seed); j = jag(seed + 13); wood = mats(m, name)[0] == 'logs'; lo, var = (.10, .10) if wood else (.55, .30); near = lambda x, y: math.exp(-min(math.hypot(abs(x) - s.a, abs(y) - s.b), 9) / 1.6)
    if not wood: m.tri = [t for t in m.tri if not (abs(unit(cross(sub(t[1][0], t[0][0]), sub(t[2][0], t[0][0])))[2]) > .3 and max(v[0][2] for v in t) > 1.2)]          # floors and roofs are gone
    P = [r.random() * 6.28 for _ in range(2)]; slow = lambda x, y: .5 * math.sin(x * .62 + P[0]) + .5 * math.sin(y * .55 + P[1])      # broken in long slopes, ragged only by a hand or two
    top = lambda x, y: max(.12, min(s.eave, s.eave * (lo + var * slow(x, y) + (.05 if wood else .32) * near(x, y)) + (.12 if wood else .45) * j(x, y, 0))); cut(m, lambda p: p[2] - (top(p[0], p[1]) if l < 3 else s.eave * lo), (1.1, 2.4, 4.5, 30)[l] * s.big, 2.2, .22)
    m.poly([(-s.a * .97, -s.b * .97, .06), (s.a * .97, -s.b * .97, .06), (s.a * .97, s.b * .97, .06), (-s.a * .97, s.b * .97, .06)], 'flat', (.05, .045, .042))
    if l < 3: mess(m, l, s, name, -s.a * .85, s.a * .85, -s.b * .8, s.b * .8, .5 if wood else 1.1 + s.eave * .06, seed + 3, 44); mess(m, l, s, name, r.uniform(-.5, 0) * s.a, r.uniform(.2, .8) * s.a, -s.b - 1.8, -s.b, .5, seed + 4, 16)
    if not wood: m.tri = [tuple((p, no, uv, (*(c * (.80 - .30 * min(1, max(0, p[2]) / s.eave)) for c in q[:3]), q[3])) for p, no, uv, q in t) for t in m.tri]          # soot
    if name.startswith(('Cottage', 'TownHouse')): x = r.uniform(-.3, .3) * s.a; m.box(x - .34, -.34, 0, x + .34, .34, s.top - .4, 'plaster' if wood else 'brick', .6, top='felt', plain=l > 2)
    return m
def flat(l, kind):                                                       # 5 m of fence driven to the ground, or a wall fallen towards -y
    from yard import fence
    if kind == 'wall': m = Mesh(1); m.coarse = l > 1; m.box(-2.6, -.3, -.6, 2.6, .3, .35, 'fieldstone', .9, plain=l > 2); s = Mesh(1); rubble(s, l, 2.5, .8, .5, 3, 'fieldstone', .95, (30, 40, 24, 9)[l]); m.put(s, 0, (0, -.9, 0)); m.shadow(rays=10); return m
    q = fence(l, kind); m = Mesh(q.page); c, z = math.cos(1.45), math.sin(1.45); turn = lambda p: (p[0], p[1] * c - p[2] * z, p[1] * z + p[2] * c)           # laid down about its foot; what stood in the ground stays there
    f = lambda p: (lambda x, y, h: (x - .10 * y, y, h + .07 + .04 * math.sin(x * 2)))(*turn(p)); m.tri = [tuple((f(p), turn(n), uv, k) for p, n, uv, k in t) for t in q.tri if min(v[0][2] for v in t) > -.25]; return m
def piece(l, kind):
    m = Mesh(1 if kind in ('tile', 'brick', 'stone') else 0); r = random.Random(4)
    if kind == 'beam': m.beam((-1.1, 0, 0), (1.1, 0, .05), .16, .18, 'boards', .8)
    elif kind == 'board': m.beam((-.8, 0, 0), (.8, .1, .04), .18, .035, 'boards', 1.1)
    elif kind == 'straw': P = [(.5 * math.cos(a) * r.uniform(.7, 1.1), .4 * math.sin(a) * r.uniform(.7, 1.1), r.uniform(-.06, .06)) for a in np.arange(0, 6.2, 1.05)]; [m.poly([P[i], P[(i + 1) % 6], (0, 0, .2)], 'thatch', .95) for i in range(6)]; [m.poly([P[(i + 1) % 6], P[i], (0, 0, -.16)], 'thatch', .8) for i in range(6)]
    elif kind == 'tile': m.box(-.2, -.13, -.02, .2, .13, .02, 'plain', 1.0, bottom=True)
    elif kind == 'brick': m.box(-.25, -.17, -.12, .22, .15, .12, 'brick', .95, bottom=True, turn=.2); m.box(-.05, -.12, -.1, .33, .2, .09, 'brick', .85, bottom=True, turn=-.3)
    elif kind == 'stone': P = [(.26 * math.cos(a) * r.uniform(.8, 1.2), .22 * math.sin(a) * r.uniform(.8, 1.2), r.uniform(-.05, .05)) for a in np.arange(0, 6.2, 1.05)]; [m.poly([P[i], P[(i + 1) % 6], (.03, 0, .18)], 'fieldstone', 1.0) for i in range(6)]; [m.poly([P[(i + 1) % 6], P[i], (0, .02, -.16)], 'fieldstone', .8) for i in range(6)]
    else: m.pole((-.9, 0, 0), (.9, .15, .1), .06, .025, 4, 'boards', .7, both=True); m.pole((.1, .06, .05), (.6, -.35, .25), .03, .012, 3, 'boards', .7)
    if l > 1 and kind in ('straw', 'stone'): m.tri = m.tri[::2] if l == 2 else m.tri[:20]
    if l > 1 and kind == 'branch': m.tri = m.tri[:22]
    return m
def trim(m, most):                                                       # still too many: the smallest pieces go
    if m.count() > most: size = lambda t: -dot(*(cross(sub(t[1][0], t[0][0]), sub(t[2][0], t[0][0])),) * 2); m.tri = sorted(m.tri, key=size)[:most]
    return m
STATES = {'Holed': holed, 'Half': half, 'Burning': burning, 'Ruin': ruined}
SMALL = {f'Fence_{k}_Flat_1': (lambda l, k=k: flat(l, k)) for k in ('board', 'picket', 'rail', 'wattle')} | {'Wall_Flat_1': lambda l: flat(l, 'wall')} | {f'Debris_{k}_1': (lambda l, k=k: piece(l, k)) for k in ('beam', 'board', 'straw', 'tile', 'brick', 'stone', 'branch')}
def build(only=None):
    out = {}; want = {n.rsplit('_', 2)[0] + '_' + n.rsplit('_', 1)[1] for n in only or () if n.split('_')[-2] in STATES} if only else None
    alive = living(want) if want is None or want else {}
    with Blind(): dead = living(want) if alive else {}                   # what is burnt out has no glass and no doors
    for n, L in alive.items():
        if not L[0].tri: print('nothing in', n, [len(m.tri) for m in L]); continue
        s = Shape(L[0]); burns = L[0].page == 0; seed = sum(map(ord, n))
        for k, f in STATES.items():
            q = n.rsplit('_', 1); w = f'{q[0]}_{k}_{q[1]}'
            if only and w not in only or k == 'Burning' and not burns or w in ruins.MODELS: continue           # ruins.py has its own for the commonest
            M = []
            for l in range(4):
                big = s.big
                for _ in range(5):                                      # larger pieces until it is within its number of triangles
                    m = Mesh(L[l].page); m.coarse = l > 1; m.tri = list((dead[n] if k == 'Ruin' else L)[l].tri); f(m, l, s, n, seed)
                    if m.count() <= (4500, 1500, 300, 60)[l]: break
                    s.big *= 1.4
                s.big = big; M.append(trim(m, (4500, 1500, 300, 60)[l]))
            out[w] = model(w, M, thin=1, kind='broken')
    return out | {n: model(n, [f(l) for l in range(4)], thin=1, kind='small') for n, f in SMALL.items() if not only or n in only}
if __name__ == '__main__': start(); export('broken', build().values(), 'broken')

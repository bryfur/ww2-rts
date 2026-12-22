# The blocks of city.py and the works of mill.py after shells, bombs and fire: Lot_Polish_Ruin_1 has the number, ground and place of Lot_Polish_1, and so on. Holed: a shell through the front and its roof; Half: a bomb has taken the end towards +x, floors
# hang in the air, rubble lies in the street; Burning: the roof has burnt off, rafters and floors char, soot over the windows; Ruin: burnt out, the street front stands with the sky in its windows, what was behind it has fallen in.
# Sources: photographs of Warsaw after 25 September 1939 in general. Heights and shapes of what is left are ours. The rules of broken.py hold: the game draws both sides of a face.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from broken import *
import kit, city, mill
BR = ('brick', (.55, .50, .47))
class Blind:                                                            # windows without glass or frames: black holes
    def __enter__(s): s.old = kit.Mesh.cell; old = s.old; kit.Mesh.cell = lambda m, o, al, up, w, h, name, tint=1.0, a=0.0, flip=False: old(m, o, al, up, w, h, 'dark', .5)
    def __exit__(s, *a): kit.Mesh.cell = s.old
def floors(m, l, b, x0, x1, tint=.55, skip=0):
    X0, X1, Y0, Y1, H, n = b; st = (H - .6) / n
    if l > 2: return
    for i in range(1, n + (0 if skip else 1)): z = i * st; m.poly([(x0, Y0 + .3, z), (x1, Y0 + .3, z), (x1, Y1 - .3, z), (x0, Y1 - .3, z)], 'boards', tint); m.poly([(x0, Y1 - .3, z - .3), (x1, Y1 - .3, z - .3), (x1, Y0 + .3, z - .3), (x0, Y0 + .3, z - .3)], 'plaster', .5)
def pile(m, l, x0, x1, y0, y1, h, seed, n=60):                          # a hill of bricks with beams sticking out of it
    r = random.Random(seed); cx, cy, a, b = (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2; N = (14, 10, 7, 5)[l]
    R = lambda k, z, q: [(cx + a * k * math.cos(6.2832 * i / N) * q[i], cy + b * k * math.sin(6.2832 * i / N) * q[i], z * (.8 + .4 * q[-1 - i])) for i in range(N)]
    q = [[r.uniform(.82, 1.12) for _ in range(N)] for _ in range(3)]; A, B = R(1.15, .0, q[0]), R(.62, h * .62, q[1]); T = (cx + a * r.uniform(-.2, .2), cy + b * r.uniform(-.2, .2), h)
    A = [(x, y, -.05) for x, y, _ in A]
    for i in range(N): j = (i + 1) % N; m.poly([A[i], A[j], B[j], B[i]], 'rubble', dim((.60, .51, .44), r.uniform(.84, 1.04)), plain=l > 2); m.poly([B[i], B[j], T], 'rubble', dim((.68, .59, .52), r.uniform(.88, 1.06)), plain=l > 2)
    if l > 1: return
    for i in range(n // (1, 3)[l]):
        x, y = cx + a * r.uniform(-1.1, 1.1), cy + b * r.uniform(-1.1, 1.1); e = max(0, 1 - max(abs(x - cx) / a, abs(y - cy) / b)); z = h * min(1, e * 1.6) * .8
        if i % 4 == 0: q, t = r.uniform(1.5, 4.0), r.uniform(0, 6.28); m.beam((x, y, z - .4), (x + q * math.cos(t), y + q * math.sin(t), z + r.uniform(.2, 1.8)), .2, .2, 'flat', CHAR, ends=l == 0)
        else: s = r.uniform(.2, .55); m.box(-s, -s * .7, -.4, s, s * .7, z + s, 'brick' if i % 4 < 3 else 'plaster', r.uniform(.45, .7), turn=r.uniform(0, 3), at=(x, y, 0))
def crest(seed, low, high, step=2.6):                                   # how high a wall still stands, along x + y: steps at the windows
    r = random.Random(seed); K = [r.uniform(low, high) for _ in range(64)]
    def f(x, y): u = (x * 1.0 + y * .83 + 60) / step; i = int(u) % 63; t = u - int(u); return K[i] + (K[i + 1] - K[i]) * max(0, min(1, (t - .55) / .3))
    return f
def ruin(f, l, seed):
    r = random.Random(seed); B = f.bodies; X0, X1, Y0, Y1, H, n = B[0]
    if l == 3:                                                          # walls alone, seen from both sides
        m = Mesh(1); k = dict(plain=True)
        for i, (x0, x1, y0, y1, h, _) in enumerate(B[:3]):
            a, b, c, d = [(1.0 if i == 0 and v < 2 else .72) * h * r.uniform(.8, 1.0) if i < 2 else h * r.uniform(.4, .8) for v in range(4)]; P = [(x0, y0, a), (x1, y0, b), (x1, y1, c), (x0, y1, d)]
            for j in range(4): p, q = P[j], P[(j + 1) % 4]; m.poly([(p[0], p[1], -1), (q[0], q[1], -1), (q[0], q[1], q[2]), (p[0], p[1], p[2])], 'plaster' if i == 0 and j == 0 else 'brick', .5, **k)
            m.poly([(x0, y0, h * .22), (x1, y0, h * .22), (x1, y1, h * .2), (x0, y1, h * .2)], 'brick', .34, **k)
        return m
    with Blind(): m = f(l)
    tops = [crest(seed + i, .82 if i == 0 else .45, 1.02 if i == 0 else .92) for i in range(len(B))]
    front = lambda p: p[1] < Y0 + .7
    def out(p):
        if front(p): return p[2] - H * tops[0](p[0], 0) + .15 * math.sin(p[0] * 5.1 + seed)
        z = 1e9
        for i, (x0, x1, y0, y1, h, _) in enumerate(B):
            if x0 - .5 < p[0] < x1 + .5 and y0 - .5 < p[1] < y1 + .5: z = min(z, h * (tops[i](p[0], p[1]) - (.12 if i == 0 else 0)))
        return p[2] - z if z < 1e9 else -9.0                         # what stands beside the houses stays: chimneys of works, walls of yards
    m.tri = [t for t in m.tri if not (abs(unit(cross(sub(t[1][0], t[0][0]), sub(t[2][0], t[0][0])))[2]) > .25 and max(v[0][2] for v in t) > 2.5)]      # floors, roofs, balconies are gone
    cut(m, out, (1.3, 2.4, 5.0)[l], 1.4, .35); m.tri = [t for t in m.tri if max(math.dist(t[i][0], t[(i + 1) % 3][0]) for i in range(3)) > 2.8 or max(out(v[0]) for v in t) < -.05]       # no windows without a wall
    m.tri = [tuple((p, no, uv, (*(c * (1.0 - .42 * min(1, max(0, p[2]) / H)) * .74 for c in q[:3]), q[3])) for p, no, uv, q in t) for t in m.tri]          # soot
    for x in (X0 + 5.2, X1 - 5.0):                                      # walls across
        h = H * r.uniform(.45, .85); m.poly([(x, Y0, 0), (x, Y1, 0), (x, Y1, h * .8), (x, (Y0 + Y1) / 2, h), (x, Y0, h * .9)], *BR)
    for i, (x0, x1, y0, y1, h, _) in enumerate(B): pile(m, l, x0 + .8, x1 - .8, y0 + .8, y1 - .8, h * (.30 if i == 0 else .24), seed + 7 + i, 50 if i == 0 else 22)
    if l < 2: pile(m, l, r.uniform(-6, -2), r.uniform(1, 6), Y0 - 3.0, Y0 + .2, 1.5, seed + 20, 24)
    return m
def half(f, l, seed):
    r = random.Random(seed); X0, X1, Y0, Y1, H, n = f.bodies[0]; at = (X0 + X1) / 2 + r.uniform(-1.0, 2.2); j = jag(seed); m = f(l); st = (H - .6) / n
    deep = Y1 + 7
    def out(p):
        if p[1] > deep: return -9.0
        z = max(0.0, p[2]); lean = at + 2.6 * (1 - z / H) + 1.0 * j(p[0] * .4, p[1] * .7, p[2]); return min(p[0] - lean, (deep - p[1]) * .8, z - (1.2 + 1.4 * j(p[0], p[1], 0)) + .5 * max(0, X1 - 1 - p[0]) * 0)
    cut(m, out, (1.2, 2.2, 5.0, 11.0)[l], .9, .55)
    if l == 3: m.poly([(at + 1, Y0, 0), (at + 1, Y1, 0), (at, Y1, H), (at, Y0, H)], 'plaster', .45, plain=True); m.poly([(at, Y0 - 1, 0), (X1, Y0 - 1, 0), (X1, Y1, 3.2), (at, Y1, 3.2)], 'brick', .5, plain=True); return m
    b = f.bodies[0]; floors(m, l, b, X0 + .3, at + .6, .6)
    for x, h in ((at - 3.6, H), ): m.poly([(x, Y0 + .1, 0), (x, Y1 - .1, 0), (x, Y1 - .1, h), (x, Y0 + .1, h)], 'plaster', (.62, .66, .60))        # the wallpaper of the rooms behind
    pile(m, l, at - .5, X1 + .3, Y0 - 3.4, Y1 + 1.5, 4.6, seed + 3, 90); return m
def holed(f, l, seed):
    r = random.Random(seed); X0, X1, Y0, Y1, H, n = f.bodies[0]; j = jag(seed); m = f(l); st = (H - .6) / n; cx, cz = r.uniform(1.5, 4.5), H - st * r.uniform(.4, 1.6); R = r.uniform(2.4, 3.1)
    out = lambda p: R - math.sqrt((p[0] - cx) ** 2 + ((p[1] - Y0 - 1.2) * .7) ** 2 + ((p[2] - cz) * .9) ** 2) + .55 * j(*p)
    if l == 3: m.poly([(cx - R * .8, Y0 - .1, cz - R * .7), (cx + R * .8, Y0 - .1, cz - R * .6), (cx + R * .5, Y0 - .1, cz + R * .7), (cx - R * .6, Y0 - .1, cz + R * .6)], 'flat', CHAR); return m
    cut(m, out, (.9, 1.8, 3.6)[l], 1.2); b = f.bodies[0]
    for i in range(1, n + 1):
        z = i * st
        if abs(z - cz) < R + st: m.poly([(cx - 5, Y0 + 1.0, z), (min(X1 - .3, cx + 5), Y0 + 1.0, z), (min(X1 - .3, cx + 5), Y1 - .3, z), (cx - 5, Y1 - .3, z)], 'boards', .5)
    m.poly([(cx - 5, Y0 + 4.6, cz - R - 1), (min(X1 - .3, cx + 5), Y0 + 4.6, cz - R - 1), (min(X1 - .3, cx + 5), Y0 + 4.6, H - .2), (cx - 5, Y0 + 4.6, H - .2)], 'plaster', (.50, .52, .46))
    pile(m, l, cx - 2.6, cx + 2.4, Y0 - 3.2, Y0 - .1, 1.1, seed + 3, 34); return m
def burning(f, l, seed):
    r = random.Random(seed); m = f(l); B = f.bodies; X0, X1, Y0, Y1, H, n = B[0]
    up = lambda t: abs(unit(cross(sub(t[1][0], t[0][0]), sub(t[2][0], t[0][0])))[2]) > .25 and min(v[0][2] for v in t) > H - .8 and all(Y0 - .9 < v[0][1] < Y1 + .9 for v in t)
    m.tri = [t for t in m.tri if not up(t)]
    def dark(p, c): k = (1.0 - .72 * max(0, min(1, (p[2] - H * .55) / (H * .45)))) if Y0 - .6 < p[1] < Y1 + .6 else 1.0; return (*(x * k for x in c[:3]), c[3])
    if l < 2: cut(m, lambda p: -9.0, 99, .1)
    m.tri = [tuple((p, no, uv, dark(p, c)) for p, no, uv, c in t) for t in m.tri]; m.poly([(X0 + .2, Y0 + .2, H - .5), (X1 - .2, Y0 + .2, H - .5), (X1 - .2, Y1 - .2, H - .5), (X0 + .2, Y1 - .2, H - .5)], 'flat', (.035, .028, .024))
    if l == 3: return m
    ym = (Y0 + Y1) / 2; hz = H + 2.0
    for i in range((13, 7, 4)[l]):
        x = X0 + .6 + (X1 - X0 - 1.2) * (i + .5) / (13, 7, 4)[l]
        for s, y in ((-1, Y0), (1, Y1)): t = 1 if r.random() < .6 else r.uniform(.3, .8); m.beam((x, y - s * .1, H - .1), (x + r.uniform(-.3, .3), y + (ym - y) * t, H - .1 + (hz - H) * t), (.16, .24, .4)[l], .2, 'flat', CHAR, ends=False)
    pile(m, l, X0 + 2, X1 - 2, Y0 + 2, Y1 - 2, .1, seed, 4); return m
STATES = {'Holed': holed, 'Half': half, 'Burning': burning, 'Ruin': ruin}
def build(only=None):
    out = {}
    for name, f in (city.MODELS | mill.MODELS).items():
        if not hasattr(f, 'bodies'): continue
        kind, stem, n = name.split('_')
        for i, (state, g) in enumerate(STATES.items()):
            q = f'{kind}_{stem}_{state}_{n}'
            if only and q not in only: continue
            seed = int(n) * 13 + i * 7 + len(kind) * 101
            def level(l):
                m = g(f, l, seed); m.shadow(rays=(18, 12, 8, 6)[l], reach=6.0, strength=.35) if l < 3 else None; return m
            out[q] = model(q, [level(l) for l in range(4)], thin=1, kind='big')
    return out
if __name__ == '__main__': start(); export('city_broken', build().values(), 'big')

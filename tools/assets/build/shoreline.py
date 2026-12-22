# Straight lines of the water's edge from what water.cpp prints: a list of polylines in cells for each box, the land on their left hand. Used by harbour_table.py.
import math
def boxes(path):
    L = open(path).read().split('\n'); i = 0; out = {}
    while i < len(L) - 1: n, w, h, x0, y0, s = L[i].split(); w, h = int(w), int(h); out[n] = (w, h, float(x0), float(y0), float(s), [bytearray(int(c) for c in r) for r in L[i + 1:i + 1 + h]]); i += h + 1
    return out
def clean(g, w, h, least=60):
    """Without specks of land in the water and of water on the land."""
    seen = [bytearray(w) for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if seen[y][x]: continue
            v, q, k = g[y][x], [(x, y)], 0; seen[y][x] = 1
            while k < len(q):
                a, b = q[k]; k += 1
                for c, d in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                    if 0 <= c < w and 0 <= d < h and not seen[d][c] and g[d][c] == v: seen[d][c] = 1; q.append((c, d))
            if len(q) < least:
                for a, b in q: g[b][a] = 1 - v
    return g
def loops(g, w, h):
    """Edges between water and land, chained, land on the left."""
    nxt = {}; W = lambda x, y: g[y][x] if 0 <= x < w and 0 <= y < h else None
    for y in range(h):
        for x in range(w):
            if g[y][x] != 1: continue
            for a, b, p, q in ((x, y - 1, (x + 1, y), (x, y)), (x + 1, y, (x + 1, y + 1), (x + 1, y)), (x, y + 1, (x, y + 1), (x + 1, y + 1)), (x - 1, y, (x, y), (x, y + 1))):
                if W(a, b) == 0: nxt.setdefault(p, []).append(q)
    out = []
    into = {q for v in nxt.values() for q in v}
    for p in [p for p in nxt if p not in into] + list(nxt):
        while nxt.get(p):
            c = [p]
            while nxt.get(c[-1]): c.append(nxt[c[-1]].pop())
            if len(c) > 12: out.append(c)
    return out
def simple(c, tol):
    if c[0] == c[-1]: k = max(range(len(c)), key=lambda i: math.dist(c[0], c[i])); a, b = simple(c[:k + 1], tol), simple(c[k:], tol); return a + b[1:]
    keep, st = {0, len(c) - 1}, [(0, len(c) - 1)]
    while st:
        i, j = st.pop(); (ax, ay), (bx, by) = c[i], c[j]; L = math.hypot(bx - ax, by - ay) or 1; d, k = max(((abs((bx - ax) * (ay - y) - (ax - x) * (by - ay)) / L, k) for k, (x, y) in enumerate(c[i + 1:j], i + 1)), default=(0, 0))
        if d > tol: keep.add(k); st += [(i, k), (k, j)]
    return [c[k] for k in sorted(keep)]
def lines(box, tol=2.6): w, h, *_, g = box; return [simple(c, tol) for c in loops(clean(g, w, h), w, h)]

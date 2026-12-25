# Ordinary houses of great cities, each city with a page of its own (stone.Page): a street front is written down once, as a list of windows, shops, balconies and mouldings. Near by it is built from
# that list; from afar the house wears a picture painted from the very same list, so that near and far agree and a far house costs a few triangles.
# Kinds and footprints as src/map/things.cpp sets them out: Tenement 15.8 x 13, Lot 15.8 x 40, Lotshort 15.8 x 26, Corner 15.8 x 15.8 (fronts to -y and -x). Side walls are blind; within a city all cornices lie at one height.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arch import *
import stone
from tex import noise, lerp, step
W, D = 15.8, 12.8
class Front:
    """w x h metres of a street front. items: (cell, u of its middle, z, w, h); bands: (strip, z, high, out); balconies: (u0, u1, z, deep); base: up to where the wall is `below`."""
    def __init__(s, w, h, wall='lime', tint=(1, 1, 1), base=0.0, below='rust', dye=.16):
        s.w, s.h, s.wall, s.tint, s.base, s.below, s.dye, s.items, s.bands, s.balconies, s.piers, s.bays, s.top = w, h, wall, tint, base, below, dye, [], [], [], [], [], (.9, .7)
    def row(s, z, cells, n, w=None, h=None, page=None, u0=None, u1=None, skip=()):
        """n of them side by side; cells: a name or several in turn."""
        a, b = (-s.w / 2 + .25 if u0 is None else u0), (s.w / 2 - .25 if u1 is None else u1); names = [cells] if isinstance(cells, str) else cells
        for i in range(n):
            k = names[i % len(names)]
            if k and i not in skip: s.items.append((k, a + (b - a) * (i + .5) / n, z, w, h))
        return s
    def put(s, cell, u, z, w=None, h=None): s.items.append((cell, u, z, w, h)); return s
    def band(s, strip, z, high, out=.12): s.bands.append((strip, z, high, out)); return s
    def balcony(s, z, u0=None, u1=None, deep=.75): s.balconies.append((-s.w / 2 + .1 if u0 is None else u0, s.w / 2 - .1 if u1 is None else u1, z, deep)); return s
    def pier(s, u, z0, z1, w=.6, out=.12): s.piers.append((u, z0, z1, w, out)); return s
    def bay(s, cell, u, z, w, h, deep=.8, wood=(.30, .19, .11)): s.bays.append((cell, u, z, w, h, deep, wood)); return s                  # a box that stands out over the street
    # ---- the picture of it from afar
    def picture(s, page, ppm=16, over=2):
        """Colour, roughness and opacity of the whole front, painted at ppm * over and brought down."""
        p = ppm * over; n, m = round(s.h * ppm) * over, round(s.w * ppm) * over; c = np.zeros((n, m, 3)); r = np.full((n, m), .92); y = (np.arange(n) + .5) / p; x = (np.arange(m) + .5) / p - s.w / 2
        def strip(name, rows): q, k, t = page().strip[name]; a, rr, o = next(f(k, stone.W) for nn, _, _, f in page().strips if nn == name); return a[np.clip((np.asarray(rows) % 1 * k).astype(int), 0, k - 1)][:, (np.arange(m) * stone.PPM // p) % stone.W], t
        for z0, z1, name in ((0, s.base, s.below), (s.base, s.h, s.wall)):
            i = (y >= z0) & (y < z1)
            if i.any(): _, t = strip(name, [0]); c[i] = strip(name, y[i] / t)[0]
        c *= np.array(s.tint) ** (1 / 2.2)
        def lay(a, o, u, z, w, h, rr=None):
            i0, i1, j0, j1 = max(0, round(z * p)), min(n, round((z + h) * p)), max(0, round((u - w / 2 + s.w / 2) * p)), min(m, round((u + w / 2 + s.w / 2) * p))
            if i1 <= i0 or j1 <= j0: return
            ii, jj = ((np.arange(i0, i1) + .5 - z * p) / (h * p) * a.shape[0]).astype(int).clip(0, a.shape[0] - 1), ((np.arange(j0, j1) + .5 - (u - w / 2 + s.w / 2) * p) / (w * p) * a.shape[1]).astype(int).clip(0, a.shape[1] - 1); q = a[ii][:, jj]; k = o[ii][:, jj][..., None]; c[i0:i1, j0:j1] = c[i0:i1, j0:j1] * (1 - k) + q * k
            if rr is not None: r[i0:i1, j0:j1] = np.where(k[..., 0] > .5, rr[ii][:, jj], r[i0:i1, j0:j1])
        def shadow(z0, z1, u0, u1, k): i, j = (y > z0) & (y < z1), (x > u0) & (x < u1); c[np.ix_(i, j)] *= 1 - k * np.clip((y[i] - z0) / (z1 - z0), 0, 1)[:, None, None]
        for u, z0, z1, w, out in s.piers: j = (x > u - w / 2) & (x < u + w / 2); i = (y > z0) & (y < z1); c[np.ix_(i, j)] *= 1.08; j = (x > u + w / 2) & (x < u + w / 2 + out); c[np.ix_(i, j)] *= .7
        for k, u, z, w, h in s.items: a, rr, o = page().painted(k); w, h = w or page().size[k][0], h or page().size[k][1]; lay(a, o, u, z, w, h, rr)
        for k, u, z, w, h, d, wood in s.bays: a, rr, o = page().painted(k); shadow(z - d * 1.7, z, u - w / 2, u + w / 2 + d * .6, .6); lay(a, o, u, z, w, h, rr)
        for name, z, h, out in s.bands: q, t = strip(name, np.linspace(0, .999, max(2, round(h * p)))); lay(q, np.ones(q.shape[:2]), 0, z, s.w, h); shadow(z - out * 2.2, z, -99, 99, .5)
        for u0, u1, z, d in s.balconies:
            shadow(z - 1.5, z - .15, u0, u1, .55); i = (y > z - .2) & (y < z); j = (x > u0) & (x < u1); c[np.ix_(i, j)] = np.array(stone.PALE) * .9; _, k, t = page().strip['railing']; a, rr, o = next(f(k, stone.W) for nn, _, _, f in page().strips if nn == 'railing'); q = round((u1 - u0) * stone.PPM); lay(a[:, :q], o[:, :q] * .85, (u0 + u1) / 2, z, u1 - u0, 1.0)
        z, d = (s.h - s.top[0] * .75, s.top[1]) if s.top else (0, 0)
        if s.top and 'cornice' in page().strip: q, t = strip('cornice', np.linspace(0, .999, max(2, round(s.top[0] * p)))); shadow(z - d * 1.6, z, -99, 99, .55); lay(q, np.ones(q.shape[:2]), 0, z, s.w, s.top[0])
        f = lambda a: a.reshape(n // over, over, m // over, over, -1).mean((1, 3)); return np.clip(f(c), 0, 1), f(r)[..., 0], np.ones((n // over, m // over))
    # ---- built
    def build(s, m, p, q, far, corn=True):
        """On the wall from p to q (its outside to the right). far: the name of its picture on the page."""
        al, o, L = side(p, q); a3 = (*al, 0); k = L / s.w; F = lambda u, d, z: (p[0] + al[0] * (L / 2 + u * k) + o[0] * d, p[1] + al[1] * (L / 2 + u * k) + o[1] * d, z); d_ = s.dye; T = s.tint
        if m.l > 1: m.poly([F(-s.w / 2, 0, -1.5), F(s.w / 2, 0, -1.5), F(s.w / 2, 0, .02), F(-s.w / 2, 0, .02)], s.wall, dim_(T, .8), plain=True) if m.l < 3 else None; m.cell(F(-s.w / 2, 0, 0), a3, (0, 0, 1), L, s.h, far, 1.0, d_); return
        if s.base: m.poly([F(-s.w / 2, 0, -1.5), F(s.w / 2, 0, -1.5), F(s.w / 2, 0, s.base), F(-s.w / 2, 0, s.base)], s.below, T, d_)
        m.poly([F(-s.w / 2, 0, s.base or -1.5), F(s.w / 2, 0, s.base or -1.5), F(s.w / 2, 0, s.h), F(-s.w / 2, 0, s.h)], s.wall, T, d_)
        for c, u, z, w, h in s.items: w, h = w or m.page_.size[c][0], h or m.page_.size[c][1]; m.cell(F(u - w / 2, .05, z), a3, (0, 0, 1), w * k, h, c, 1.0, d_ * .5)
        for name, z, h, out in s.bands:
            if name in ('smooth', 'lime', 'brick', 'plaster', 'stone'):
                if m.l: m.poly([F(-s.w / 2, 0, z), F(s.w / 2, 0, z), F(s.w / 2, out, z + h * .5), F(-s.w / 2, out, z + h * .5)], name, dim_(T, 1.0), d_)
                else: m.poly([F(-s.w / 2, out, z), F(s.w / 2, out, z), F(s.w / 2, out, z + h), F(-s.w / 2, out, z + h)], name, T, d_); m.poly([F(-s.w / 2, out, z + h), F(s.w / 2, out, z + h), F(s.w / 2, 0, z + h + .03), F(-s.w / 2, 0, z + h + .03)], name, dim_(T, .95), d_); m.poly([F(-s.w / 2, 0, z), F(s.w / 2, 0, z), F(s.w / 2, out, z), F(-s.w / 2, out, z)], name, dim_(T, .55), d_)
            else: m.band(F(-s.w / 2, out, z), F(s.w / 2, out, z), h, name, T)
        for u, z0, z1, w, out in s.piers: m.poly([F(u - w / 2, out, z0), F(u + w / 2, out, z0), F(u + w / 2, out, z1), F(u - w / 2, out, z1)], s.wall if s.wall != 'lime' else 'smooth', T, d_); m.l or [m.poly([F(u + e * w / 2, 0, z0), F(u + e * w / 2, out, z0), F(u + e * w / 2, out, z1), F(u + e * w / 2, 0, z1)][::-e], 'smooth', dim_(T, .8), d_) for e in (-1, 1)]
        for u0, u1, z, d in s.balconies:
            m.poly([F(u0, d, z), F(u1, d, z), F(u1, 0, z + .02), F(u0, 0, z + .02)], 'smooth', .9); m.poly([F(u0, 0, z - .22), F(u1, 0, z - .22), F(u1, d, z - .16), F(u0, d, z - .16)], 'smooth', .5); m.band(F(u0, d, z), F(u1, d, z), 1.0, 'railing')
            if m.l == 0: m.poly([F(u0, d, z - .16), F(u1, d, z - .16), F(u1, d, z), F(u0, d, z)], 'smooth', 1.0); m.band(F(u0, 0, z), F(u0, d, z), 1.0, 'railing'); m.band(F(u1, d, z), F(u1, 0, z), 1.0, 'railing'); n = max(2, round((u1 - u0) / 1.55)); [m.box(-.14, 0, -.45, .14, d * .8, 0, 'smooth', .9, turn=math.atan2(al[1], al[0]) + math.pi, at=F(u0 + (u1 - u0) * i / n, 0, z - .16), top=False) for i in range(n + 1)]
        for c, u, z, w, h, d, wood in s.bays:
            x0, x1 = u - w / 2, u + w / 2; m.cell(F(x0, d, z), a3, (0, 0, 1), w * k, h, c, 1.0, d_ * .5); [m.poly([F(x, 0, z), F(x, d, z), F(x, d, z + h), F(x, 0, z + h)][::e], 'smooth', wood, d_ * .5) for x, e in ((x1, -1), (x0, 1))]; m.poly([F(x0, 0, z), F(x1, 0, z), F(x1, d, z), F(x0, d, z)][::-1], 'smooth', dim_(wood, .5)); m.poly([F(x0 - .08, d + .1, z + h), F(x1 + .08, d + .1, z + h), F(x1 + .08, 0, z + h + .16), F(x0 - .08, 0, z + h + .16)], 'smooth', dim_(wood, 1.15))
        if corn and s.top: cornice(m, [p, q], s.h - s.top[0] * .75, *s.top, closed=False, tint=T, top='zinc' if 'zinc' in m.page_.strip else 'smooth')
class Home(Stone):
    pass
def quad(m, x0, y0, x1, y1, z0, z1, mat, tint=1.0, a=0.0): m.poly([(x0, y0, z0), (x1, y1, z0), (x1, y1, z1), (x0, y0, z1)], mat, tint, a)
def stacks(m, x, y, z, n, long_=2.6, high=1.5, mat='brick', tint=(.52, .47, .44), pots=6, wide=.55):
    """Chimneys along a fire wall at x: `n` of them about y, with their rows of clay pots."""
    if m.l > 1: return
    for i in range(n):
        yy = y + (i - (n - 1) / 2) * 5.2; m.box(x - wide / 2, yy - long_ / 2, z - 2.5, x + wide / 2, yy + long_ / 2, z + high, mat, tint)
        if m.l == 0: [m.pole((x, yy - long_ / 2 + .25 + (long_ - .5) * k / (pots - 1), z + high), (x, yy - long_ / 2 + .25 + (long_ - .5) * k / (pots - 1), z + high + .55), .12, .10, 4, 'flat', (.34, .13, .075), cap=False) for k in range(pots)]
def rooms(m, x0, x1, y0, y1, H, page, back='court', wall=('smooth', 1.0), roof='zinc', shed=None, blind=None):
    """What stands in a yard: plain walls with small windows, a flat roof of zinc that falls one way. shed: 'l', 'r', 'f': where to."""
    P = rect(x0, y0, x1, y1); lo = 1.6 if shed else 0; blind = blind or PARTY
    for i, (p, q) in edges_(P):
        if back[i] == '0': continue
        if back[i] == 'x': m.poly([(*p, -1), (*q, -1), (*q, H + lo + .5), (*p, H + lo + .5)], *blind); continue
        L = math.dist(p, q); al, o, _ = side(p, q); n = max(1, round(L / 7.9)); m.poly([(*p, -1), (*q, -1), (*q, H), (*p, H)], *wall, .1) if m.l < 3 else None
        for j in range(n if m.l < 3 else 1): a, b = (j / n, (j + 1) / n) if m.l < 3 else (0, 1); m.cell((p[0] + (q[0] - p[0]) * a + o[0] * .04, p[1] + (q[1] - p[1]) * a + o[1] * .04, 0), (*al, 0), (0, 0, 1), L * (b - a), H, 'yard', 1.0, .1)
    z = {'l': (H, H + lo, H + lo, H), 'r': (H + lo, H, H, H + lo), 'f': (H, H, H + lo, H + lo), None: (H,) * 4}[shed]; m.poly([(*c, t) for c, t in zip(P, z)], roof, .85, .1)
PARTY = ('fire1', 1.0)                                                   # a picture on the city's page
def firewall(seed, wall=(.50, .48, .44), brick=(.40, .30, .25), ad=None, w=13.0, h=24.0, ppm=18, storey=3.2):
    """The blind wall of a house whose neighbour is lower or gone: old plaster in patches over brick, soot along the flues, what is left of the rooms that stood there; ad: a painted advertisement in that colour,
    for nothing that ever was sold: a sign nobody can read and a drawing."""
    r = np.random.default_rng(seed); c = stone.Cell(w, h, ppm, wall, seed=seed); n, m = c.z.shape; X, Y = c.X, c.Y; c.c = lerp(np.array(wall) * .86, np.array(wall) * 1.14, noise(n, m, seed, 60, (.6, 1), 1.4)); by, bx = stone.grid(n, m)
    for i in range(7): x0, y0, a, b = r.uniform(-1, w - 2), r.uniform(0, h - 3), r.uniform(1.5, 5), r.uniform(1.5, 6); c.c = np.where((c.box(x0, y0, x0 + a, y0 + b) & (noise(n, m, seed + 20 + i, 14) > .36))[..., None], c.c * r.uniform(.80, 1.16), c.c)      # mended again and again
    row = np.sin(by / ppm / .16 * np.pi) ** 2; off = step(.67, .75, noise(n, m, seed + 1, 34, (.8, 1), 1.3)); c.c = lerp(c.c, lerp(np.array(brick) * .75, np.array(brick) * 1.15, np.clip(row * .6 + noise(n, m, seed + 2, 3) * .6, 0, 1)), off * .9); c.z = c.z - .03 * off
    if ad is None:                                                       # the rooms of the house that was pulled down: floors, papers, the flue of a stove
        top = h * r.uniform(.42, .60); x1 = w * r.uniform(.55, .9)
        for i in range(int(top / storey)):
            for j in range(3):
                if r.random() < .75: q = c.box(x1 * j / 3 + .12, storey * i + .15, x1 * (j + 1) / 3 - .12, storey * (i + 1) - .15); k = [(.52, .49, .40), (.43, .46, .43), (.50, .42, .38), (.55, .53, .47), (.40, .42, .46)][int(r.integers(5))]; c.c = np.where((q & (noise(n, m, seed + 40 + i * 3 + j, 9) > .34))[..., None], c.c * .35 + np.array(k) * .65, c.c)
            c.put(c.box(0, storey * (i + 1) - .12, x1, storey * (i + 1) + .10), .05, np.array(brick) * .8)
        e = np.abs(Y - (top + 1.6 - np.abs(X - x1 / 2) * 3.2 / x1)); c.put((e < .12) & (X < x1), .05, (.27, .26, .25))
    for x in r.uniform(.8, w - .8, 4): d = np.abs(X - x - .25 * np.sin(Y * .5 + x)); k = np.exp(-(d / (.30 + .03 * Y)) ** 2) * np.clip(Y / h * 1.1, .1, 1) * (.45 + .6 * noise(n, m, seed + int(x * 9), 20, (.15, 1))); c.c = c.c * (1 - .62 * k[..., None])          # soot above the flues
    if ad is not None:
        x0, x1, y0, y1 = 1.0, w - 1.0, h * .36, h * .72; q = c.box(x0, y0, x1, y1); base = np.array(ad); P = np.broadcast_to(base, (n, m, 3)).copy(); u, v = (X - x0) / (x1 - x0), (Y - y0) / (y1 - y0); pale = np.array((.72, .68, .56))
        P[(u < .025) | (u > .975) | (v < .03) | (v > .97)] = pale; f = np.hypot((u - .22) * (x1 - x0), (v - .42) * (y1 - y0)); P[(f < 1.75)] = pale; P[(f < 1.45)] = base * .55; k = np.abs((u - .22) * (x1 - x0)); vv = (v - .42) * (y1 - y0); P[((k < .42) & (vv > -1.1) & (vv < .35)) | ((k < .17) & (vv >= .35) & (vv < 1.1))] = pale * .95          # a bottle in a ring
        for ya, yb, a0, a1, cnt in ((.60, .88, .08, .94, 7), (.34, .50, .47, .94, 9), (.14, .26, .47, .94, 12)):
            t = (u - a0) / (a1 - a0) * cnt; i = np.floor(t).astype(int); g = t - i; V = (v - ya) / (yb - ya); L = r.random((cnt + 2, 5)); L = L[np.clip(i, 0, cnt + 1)]; on = (t > 0) & (t < cnt) & (V > 0) & (V < 1) & (L[..., 0] > .08) & (((g > .08) & (g < .26)) | ((g > .64) & (g < .82) & (L[..., 1] > .3)) | ((V > .84) & (g > .08) & (g < .82) & (L[..., 2] > .4)) | ((V < .16) & (g > .08) & (g < .82) & (L[..., 3] > .45)) | ((np.abs(V - .5) < .08) & (g > .08) & (g < .82) & (L[..., 4] > .5))); P[on] = pale
        worn = np.clip(.78 - .75 * step(.52, .80, noise(n, m, seed + 5, 22, (.7, 1), 1.2)) - .25 * noise(n, m, seed + 6, 5), .05, .8); c.c = np.where(q[..., None], lerp(c.c, P, worn), c.c)
    c.c = c.c * (1 - .30 * np.clip(1 - Y / 1.6, 0, 1) * (.4 + noise(n, m, seed + 9, 16)))[..., None]; return c.done(1.0)
def fires(wall, brick, colour, **k): return [('fire1', 13.0, 24.0, lambda: firewall(701, wall, brick, **k)), ('fire2', 13.0, 24.0, lambda: firewall(711, wall, brick, colour, **k))]
FIRE = {'fire1': 18, 'fire2': 18}
def ad(name, s): return 'fire2' if (name, s) in (('front2', 1), ('front5', -1), ('front7', 1)) else 'fire1'       # on some houses only, and seen only where the neighbour is missing
def yard_picture(w, h, storey, ppm=20, seed=3, wall=None, page=None, win='small'):
    """Two windows to a storey on a plain wall: the backs of houses."""
    c = stone.Cell(w, h, ppm, (.60, .575, .52) if wall is None else wall, seed=seed); n = int(h / storey)
    for i in range(n):
        z = h * i / n + .9
        for k, x in enumerate((w * .19, w * .5, w * .81)):
            t = (1.35, .75, 1.35)[k]; b = c.box(x - .5 * t / 1.35, z, x + .5 * t / 1.35, z + 1.75); c.glass(b, .5 * t / 1.35, .58, x - .5 * t / 1.35, z, .10); c.put(c.box(x - .6, z - .14, x + .6, z), .12)
    for x in (w * .345, w * .655): c.put(np.abs(c.X - x) < .06, .16, (.33, .33, .32))                        # pipes
    return c.done(1.1)
class City:
    """The houses of one city. fronts: {name: Front}; roof(m, P, H, sides): how its roofs are made; H: the height of all cornices; back: height of the houses in the yards."""
    def __init__(s, page, fronts, corner_fronts, roof, H, yard=13.0, party=1.6, blind=None): s.blind = blind or PARTY; s.page, s.fronts, s.corners, s.roof, s.H, s.yard, s.party = page, fronts, corner_fronts, roof, H, yard, party
    def mesh(s, l): m = Stone(l); m.page_ = s.page; m.coarse = l > 1; return m
    def head(s, m, name, y0, deep=D, back='front'):                      # a front house: x -7.9 to 7.9, from y0 back
        f = s.fronts[name]; x = W / 2; y1 = y0 + deep; f.build(m, (-x, y0), (x, y0), name); p = s.party
        m.cell((x, y1 + .02, 0), (-1, 0, 0), (0, 0, 1), W, s.H, 'yard2', 1.0, .1); m.poly([(x, y1, -1), (-x, y1, -1), (-x, y1, .02), (x, y1, .02)], *s.blind) if m.l < 2 else None; m.l < 2 and m.poly([(x, y1, s.H - .05), (-x, y1, s.H - .05), (-x, y1, s.H + .36), (x, y1, s.H + .36)], *s.blind)
        s.roof(m, -x, y0, x, y1, s.H, name)
    def tenement(s, name):
        def f(l): m = s.mesh(l); s.head(m, name, -6.4); return m.finish(6)
        f.bodies = [(-7.9, 7.9, -6.4, 6.4, s.H, 6)]; return f
    def lot(s, name, total, sidewing=1, rear=True, both=False, wide=5.2, seed=1):
        def f(l):
            m = s.mesh(l); y0 = -total / 2; s.head(m, name, y0); a = y0 + D; b = total / 2 - (9.0 if rear else 0); h = s.yard
            for k in ((1, -1) if both else (sidewing,)): x0, x1 = (W / 2 - wide, W / 2) if k > 0 else (-W / 2, -W / 2 + wide); rooms(m, x0, x1, a, b, h, s.page, ('0', 'x', '0' if rear else 'x', 'w') if k > 0 else ('0', 'w', '0' if rear else 'x', 'x'), shed='l' if k > 0 else 'r', blind=s.blind)
            if rear: rooms(m, -W / 2, W / 2, b, total / 2, h + (seed % 2) * 2.4 - 1.0, s.page, 'wxxx', shed='f', blind=s.blind)
            elif l < 3: m.box(-W / 2, b - .3, -1, W / 2, b, 2.6, *s.blind)
            m.poly([(-W / 2, a, .05), (W / 2, a, .05), (W / 2, b, .05), (-W / 2, b, .05)], 'setts', .8) if l < 3 else None; return m.finish(8)
        f.bodies = [(-7.9, 7.9, -total / 2, -total / 2 + D, s.H, 6)] + ([(-7.9, 7.9, total / 2 - 9, total / 2, s.yard, 4)] if rear else []) + [(*sorted((k * W / 2, k * (W / 2 - wide))), -total / 2 + D, total / 2 - (9 if rear else 0), s.yard, 4) for k in ((1, -1) if both else (sidewing,))]; return f
    def corner(s, a, b, c, cut=3.6, top='dome'):
        """Fronts a (towards -y) and b (towards -x), c on the corner that is cut off between them."""
        def f(l):
            m = s.mesh(l); h = W / 2; P = [(-h, h), (-h, -h + cut), (-h + cut, -h), (h, -h), (h, h)]; s.corners[b].build(m, P[0], P[1], b); s.corners[c].build(m, P[1], P[2], c); s.corners[a].build(m, P[2], P[3], a)
            if l < 3: [m.poly([(*p, -1), (*q, -1), (*q, s.H + 1.0), (*p, s.H + 1.0)], *s.blind) for p, q in ((P[3], P[4]), (P[4], P[0]))]
            else: [m.poly([(*p, 0), (*q, 0), (*q, s.H), (*p, s.H)], *s.blind) for p, q in ((P[3], P[4]), (P[4], P[0]))]
            s.roof(m, *P[0], *P[3], s.H, c, plan=P, top=top); return m.finish(6)
        f.bodies = [(-7.9, 7.9, -7.9, 7.9, s.H, 6)]; return f
def colours(page, roofs, fronts, city):
    """Mean colours for the ground beyond the houses: sRGB of a roof and of a wall."""
    lin = lambda c: np.where(np.asarray(c) <= .04045, np.asarray(c) / 12.92, ((np.asarray(c) + .055) / 1.055) ** 2.4); back = lambda c: np.where(c <= .0031308, c * 12.92, 1.055 * np.maximum(c, 0) ** (1 / 2.4) - .055)
    print('roof', *((n, back(lin(page.mean(n)) * np.array(t)).round(3)) for n, t in roofs)); print('wall', back(np.mean([lin(f.picture(lambda: page)[0]).mean((0, 1)) for f in fronts.values()], 0)).round(3))

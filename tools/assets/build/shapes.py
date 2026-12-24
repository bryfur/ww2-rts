# Forms that more than one great city needs, gathered from the scripts that made them first: palaces round courts, churches of the seventeenth century, onion domes, tents, arches, columns, ruins; and a few more.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gothic import *
from paris import palace, pavilion, pavilion_top, drum, holed, shed_, mansard
from rome import block, domechurch, temple, pillar, triumph, ruin, over, centred, ell, arcade, basilica
from moscow import onion, tent, finial, cathedral5, yellow, merlons
from london import station
import bridges
WHITE = (1.0, 1.0, 1.02); STONE = (.80, .78, .74); DARKST = (.60, .58, .56); SAND = (.92, .84, .70); YEL = (1.0, .80, .44); GREEN = (.40, .60, .48); COPPER = (.46, .72, .58); GOLD = (.58, .42, .14); BZ = (.17, .20, .16); PAN = (1.0, .86, .72); RED = (.86, .62, .56)
B_ = lambda *a, **k: (lambda l: bridges.fin(bridges.bridge(l, *a, **k)))
def cupola(m, x, y, r, z0, z1, zt, n=16, mat='zinc', tint=COPPER, wall=STONE, wins=8, k=.92, lantern=True):
    """A drum from z0 to z1, a dome over it, a lantern up to zt; mat, tint: its copper."""
    turned(m, x, y, [(r, z0), (r, z1 - .6), (r * 1.07, z1 - .2), (r * 1.07, z1)], n, 'lime', wall); m.l < 2 and wins and [m.cell((x + (r + .1) * math.cos(a) + math.sin(a) * r * .16, y + (r + .1) * math.sin(a) - math.cos(a) * r * .16, z0 + (z1 - z0) * .16), (-math.sin(a), math.cos(a), 0), (0, 0, 1), r * .32, (z1 - z0) * .66, 'arched', wall) for a in [TAU * i / wins for i in range(wins)]]
    h = (zt - z1) * (.66 if lantern else .92); turned(m, x, y, bowl(r * 1.02, z1, h, 6, r * .16, k), n, mat, tint)
    if lantern: q = r * .17; z = z1 + h; turned(m, x, y, [(q, z), (q, z + (zt - z) * .4), (q * 1.3, z + (zt - z) * .42), (q * .5, z + (zt - z) * .66), (.05, zt)], 8 if m.l < 2 else 4, mat, tint)
    else: turned(m, x, y, [(r * .16, z1 + h), (.05, zt)], 6, mat, tint)
def baroque_tower(m, x, y, w, zb, zt, mat='smooth', tint=WHITE, roof=COPPER, rows=((.5, 'arched', .16), (.76, 'arched', .16)), clock=False):
    """A square tower with a double onion of copper over it."""
    Q = rect(x - w, y - w, x + w, y + w); walls(m, Q, -3, zb, mat, tint); m.l < 2 and [cornice(m, Q, zb * q, 1.0, .6, tint=tint, top='smooth') for q in (.42, .70, 1.0)]; [openings(m, a, b, zb * z, c, 1, w * .8, zb * h, tint=tint) for i, (a, b) in edges_(Q) for z, c, h in rows]; h = zt - zb
    if clock and m.l < 2: [m.cell((*[(x - w * .5, y - w - .1), (x + w + .1, y - w * .5), (x + w * .5, y + w + .1), (x - w - .1, y + w * .5)][i], zb * .92), [(1, 0, 0), (0, 1, 0), (-1, 0, 0), (0, -1, 0)][i], (0, 0, 1), w, w, 'clock') for i in range(4)]
    turned(m, x, y, [(w * 1.34, zb), (w * 1.30, zb + h * .06), (w * 1.12, zb + h * .20), (w * .60, zb + h * .34), (w * .52, zb + h * .38), (w * .52, zb + h * .50), (w * .70, zb + h * .53), (w * .62, zb + h * .62), (w * .22, zb + h * .74), (.12, zb + h * .84), (.05, zt)], 8, 'zinc', roof, a0=math.pi / 8)
def minaret(m, x, y, r, h, balconies=2, tint=(.92, .90, .84), cap=(.36, .38, .40), base=.18, n=10):
    """A Turkish one: thin, round, a pointed cap of lead; the balconies on corbels."""
    n = (n, 8, 5, 4)[m.l]; zc = h * .80; prof = [(r * 1.5, -2), (r * 1.5, h * base), (r, h * (base + .06))]; b = [h * (.46 + .34 * (i + 1) / balconies) - h * .05 for i in range(balconies)]
    for z in b: prof += [(r * (.98), z - h * .025), (r * 1.6, z), (r * 1.6, z + h * .014), (r * .92, z + h * .015)]
    turned(m, x, y, prof + [(r * .88, zc)] if m.l < 3 else [(r * 1.3, -2), (r, zc)], n, 'smooth', tint); turned(m, x, y, [(r * 1.08, zc), (r * .96, zc + .3), (.08, h)], n, 'lead', cap)
def ottoman(L, H, r, top, semi=2, yard=True, minarets=((1, 1), (-1, 1)), mh=60, mr=1.7, bal=2, tint=(.86, .84, .80), drums=8, small=True):
    """A great mosque: a square of side L, its dome on 2 or 4 half domes, a court of arcades before it (-y); minarets at (x, y) in halves of the square, y = -3 the far corners of the court."""
    def f(l):
        m = Stone(l); T = tint; a = L / 2; D = (.62, .66, .68); y0 = 0 if not yard else L * .42; Q = rect(-a, y0 - a, a, y0 + a); palace(m, Q, H * .52, [(1.4, 'sash3', 1.6, 3.0), (H * .24, 'arched', 1.8, H * .2)], L / 9, tint=T, corn=(1.0, .7), roof=('flat',), flat='lead'); k = r * 1.12; W = rect(-k, y0 - k, k, y0 + k); walls(m, W, H * .5, H, 'lime', T); lid(m, W, H, 'lead', D); l < 2 and [openings(m, p, q, H * .60, 'arched', 5, r * .22, H * .26, tint=T) for i, (p, q) in edges_(W)]
        S = [(0, -1), (0, 1), (-1, 0), (1, 0)][:semi]; n = 24
        for sx, sy in S: turned(m, sx * k, y0 + sy * k, [(r * .82, H * .5), (r * .82, H * .60)] + bowl(r * .82, H * .60, H * .34, 5, .3), n, 'lead', D)
        for sx, sy in [(p, q) for p in (-1, 1) for q in (-1, 1)] if small else (): turned(m, sx * a * .74, y0 + sy * a * .74, [(a * .20, H * .5), (a * .20, H * .60)] + bowl(a * .20, H * .60, a * .17, 4, .2), 12, 'lead', D); l < 3 and turned(m, sx * k, y0 + sy * k, [(r * .16, H * .5), (r * .16, H * 1.10), (r * .19, H * 1.11)] + bowl(r * .17, H * 1.11, r * .2, 3, .1), 8, 'lead', D)
        d = (top - H) * .22; turned(m, 0, y0, [(r, H - .5), (r, H + d), (r * 1.03, H + d + .2)], 28, 'lime', T); l < 2 and [m.cell(((r + .1) * math.cos(t) + math.sin(t) * r * .05, y0 + (r + .1) * math.sin(t) - math.cos(t) * r * .05, H + d * .12), (-math.sin(t), math.cos(t), 0), (0, 0, 1), r * .10, d * .74, 'arched', T) for t in [TAU * i / (24 if l == 0 else 12) for i in range(24 if l == 0 else 12)]]; turned(m, 0, y0, bowl(r * .99, H + d, (top - H - d) * .92, 8, .3), 32, 'lead', D); m.pole((0, y0, H + d + (top - H - d) * .9), (0, y0, top + 3), .18, .06, 5, 'flat', GOLD)
        if yard:
            y1 = y0 - a; y2 = y1 - L * .84; h = H * .26; O = [(-a, y1), (-a, y2), (a, y2), (a, y1)]; walls(m, O, -2, h, 'lime', T, closed=False); I = rect(-a + 6, y2 + 6, a - 6, y1 - 6); arcade(m, [I[1], I[0], I[3], I[2], I[1]][::1], 0, h, None, dim_(T, .8)); l < 2 and [openings(m, I[(i + 1) % 4], I[i], .2, 'arch', 7, L / 11, h * .8, tint=T) for i in range(4)]; [m.poly([(*p, h) for p in q], 'lead', D, n=(0, 0, 1)) for q in ([(-a, y2), (a, y2), (a - 6, y2 + 6), (-a + 6, y2 + 6)], [(a, y2), (a, y1), (a - 6, y1 - 6), (a - 6, y2 + 6)], [(-a, y1), (-a, y2), (-a + 6, y2 + 6), (-a + 6, y1 - 6)], [(-a + 6, y1 - 6), (a - 6, y1 - 6), (a, y1), (-a, y1)])]; lid(m, I, .05, 'setts', .9)
            if l < 2: c = 9 if l == 0 else 5; [turned(m, x, y, [(2.3, h - .1)] + bowl(2.3, h, 1.7, 3, .1), 8, 'lead', D) for i in range(c) for x, y in ((-a + 3 + (L - 6) * i / (c - 1), y2 + 3), (-a + 3, y2 + 3 + (L * .84 - 6) * i / (c - 1)), (a - 3, y2 + 3 + (L * .84 - 6) * i / (c - 1)))]
            turned(m, 0, (y1 + y2) / 2, [(3, 0), (3, 4), (3.6, 4.2), (.1, 6.4)], 8, 'lead', D)
        for sx, sy in minarets: minaret(m, sx * (a + mr * .6), (y0 + sy * a) if sy > -2 else y0 - a - L * .84, mr, mh, bal)
        return m.finish()
    return f
def horse(m, x, y, z, k=1.0, tint=BZ, turn=0.0):                        # a rider in bronze on his horse, head to -y
    if m.l > 2: return m.box(x - k, y - 2 * k, z, x + k, y + 2 * k, z + 5 * k, 'flat', tint)
    b = lambda *q: m.box(*[v * k for v in q], 'flat', tint, turn=turn, at=(x, y, z)); b(-.5, -1.4, 1.7, .5, 1.4, 2.9); b(-.3, -2.2, 2.4, .3, -1.2, 4.0); b(-.25, -2.8, 3.4, .25, -2.0, 4.0); [b(a - .14, c - .16, 0, a + .14, c + .16, 1.8) for a in (-.32, .32) for c in (-1.1, 1.1)]; b(-.34, -.4, 2.8, .34, .3, 4.3); b(-.2, -.25, 4.3, .2, .15, 4.9)
def hollow(m, P, d, z0, z1, mat, tint, top='smooth', foot=None):
    """A thick wall round a court: its outer face, the walk on it, its inner face; one piece, so that the inner face is known for what it is."""
    I = outset(P, -d); n = len(P); walls(m, P, z0, z1, mat, tint); walls(m, I[::-1], z0 if foot is None else foot, z1, mat, tint); [m.poly([(*P[i], z1), (*P[(i + 1) % n], z1), (*I[(i + 1) % n], z1), (*I[i], z1)], top, tint, n=(0, 0, 1)) for i in range(n)]

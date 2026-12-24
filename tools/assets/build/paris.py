# Paris as it stood in 1936 to 1939, placed by data/map/landmarks.tsv. The main front looks to -y, x runs along it to its right; metres. A church has its west front at -y and the choir at +y.
# Sources: lengths, widths and heights from the English and French Wikipedia (articles of the buildings; also the numbers P2048, P2043, P2049 of Wikidata):
#  Eiffel Tower: base 124.9 m, platforms at 57.6, 115.7 and 276.1 m, arches 74.2 m wide; 312 m to the flag until 1957. Notre-Dame: 127 x 48 m, front 41 m, towers 69 m, spire of Viollet-le-Duc 96 m (stood until 2019).
#  Arc de Triomphe: 44.8 x 22.2 x 49.5 m, great arch 29.2 x 14.6 m, small ones 18.7 x 8.4 m. Sacre-Coeur: 85 x 35 m, dome 83 m, bell tower 91 m. Invalides: north front 195 m, dome 107 m. Pantheon: 110 x 84 x 83 m, columns 19 m.
#  Opera: 155 x 70 m (101 m over the side pavilions), stage house 56 m. Madeleine: 108 x 43 m, 52 columns of 20 m. Grand Palais: front 240 m, nave 200 x 50 m, dome 45 m. Gare du Nord: front 180 m, great arch 36 m high. Gare de Lyon: tower 67 m.
#  Gare d'Orsay: 188 x 75 m. Hotel de Ville: 143 x 80 m, bell turret 50 m. Saint-Sulpice: 113 x 58 m, towers 73 and 68 m. Vendome column 44 m, column of July 47 m, Saint-Jacques 54 m, Porte Saint-Denis 24.7 m, obelisk 23 m on a base of 9 m.
# Plans of the Louvre and the other palaces: from the streets round them as the map has them. Guessed: heights of cornices, storeys, all details; they follow the general look of the buildings.
# Architects dead for more than seventy years, all of them; the Palais de Chaillot (Carlu, Boileau, Azema) stands as a plain mass for that reason.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arch import *
BRUN = (.250, .170, .105)                                               # the tower's yellowish brown of 1907 to 1947
GOLD = (.55, .40, .14)
def curve(T, z):
    for (a, x), (b, y) in zip(T, T[1:]):
        if z <= b: return x + (y - x) * (z - a) / (b - a)
    return T[-1][1]

def eiffel(l):
    m = Stone(l); I = BRUN; OUT = [(0, 62.4), (57.6, 34.2), (115.7, 18.9), (135, 15.6), (160, 12.6), (190, 9.9), (220, 8.0), (250, 6.3), (276, 5.1)]; LEG = [(0, 25.0), (57.6, 16.2), (115.7, 10.4), (135, 9.6), (160, 9.4), (190, 9.9)]; o, w = lambda z: curve(OUT, z), lambda z: curve(LEG, z); dk = dim_(I, .8)
    Z = [3, 16, 29, 41, 53, 62, 76, 89, 101.5, 113] if l < 2 else [3, 29, 55, 86, 115.7]; U = [118, 129, 140, 151, 162, 173, 184, 195, 206, 217, 228, 239, 250, 261, 272] if l < 2 else [115.7, 150, 190, 235, 276]
    for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1)):
        c = 50.0; h = 14.5; m.poly([(sx * c - h, sy * c - h, 2.6), (sx * c + h, sy * c - h, 2.6), (sx * c + h, sy * c + h, 2.6), (sx * c - h, sy * c + h, 2.6)], 'smooth', .9) if l < 3 else None
        for i, (px, py) in enumerate(((-1, -1), (1, -1), (1, 1), (-1, 1))): m.box(sx * c + px * 11.5 - 3.6, sy * c + py * 11.5 - 3.6, -3, sx * c + px * 11.5 + 3.6, sy * c + py * 11.5 + 3.6, 3.4, 'rust', .95) if l < 2 else None
        if l > 1: m.box(sx * c - h, sy * c - h, -3, sx * c + h, sy * c + h, 2.6, 'lime', .85)
        K = lambda z: [(sx * o(z), sy * o(z)), (sx * (o(z) - w(z)), sy * o(z)), (sx * (o(z) - w(z)), sy * (o(z) - w(z))), (sx * o(z), sy * (o(z) - w(z)))][::1 if sx * sy > 0 else -1]
        for z0, z1 in zip(Z, Z[1:]):
            A, B = K(z0), K(z1)
            for k in range(4):
                j = (k + 1) % 4; a, b, c_, d = (*A[k], z0), (*A[j], z0), (*B[j], z1), (*B[k], z1)
                if l == 3: m.poly([a, b, c_, d], 'flat', dim_(I, .36)); continue
                t = 1.25 - .004 * z0; m.beam(a, d, t, t, 'plate', I, ends=False)
                n = normal([a, b, c_, d])
                if l == 2: m.band(a, b, math.dist(a, d), 'lattice', I, unit(sub(d, a)), u=1.6 * 2, n=n); continue
                q = 1.5 - .006 * z0; X = lambda e, f: m.band(add(e, unit(cross(n, sub(f, e))), -q / 2), add(f, unit(cross(n, sub(f, e))), -q / 2), q, 'lattice', I, unit(cross(n, sub(f, e))), u=round(math.dist(e, f) / q) * 1.6, n=n); X(a, c_); X(b, d); X(d, c_)
                if l == 0: s_ = lambda e, f, k: tuple(x + (y - x) * k for x, y in zip(e, f)); X(s_(a, d, .5), s_(b, c_, .5)); X(s_(a, b, .5), s_(d, c_, .5)); [m.band(add(e, n, -.9), add(f, n, -.9), math.dist(a, d) * .5, 'lattice', dk, unit(sub(d, a)), u=1.6 * 2, n=n) for e, f in ((a, b), (s_(a, d, .5), s_(b, c_, .5)))]
    for z0, z1 in zip(U, U[1:]):                                        # above the second platform the four legs draw together
        for k in range(4):
            c, s = [(1, 0), (0, 1), (-1, 0), (0, -1)][k]; R = lambda u, r, z: (u * c + r * s, u * s - r * c, z); a, b, e, d = R(-o(z0), o(z0), z0), R(o(z0), o(z0), z0), R(o(z1), o(z1), z1), R(-o(z1), o(z1), z1); n = normal([a, b, e, d])
            if l == 3: m.poly([a, b, e, d], 'flat', dim_(I, .45)); continue
            m.beam(a, d, .9, .9, 'plate', I, ends=False)
            if l == 2: m.band(a, b, math.dist(a, d), 'lattice', I, unit(sub(d, a)), u=1.6 * 2, n=n); continue
            q = .95; X = lambda e, f: m.band(add(e, unit(cross(n, sub(f, e))), -q / 2), add(f, unit(cross(n, sub(f, e))), -q / 2), q, 'lattice', I, unit(cross(n, sub(f, e))), u=max(1, round(math.dist(e, f) / q)) * 1.6, n=n); g = max(0.0, o(z0) - w(min(z0, 190))) if z0 < 190 else 0; g1 = max(0.0, o(z1) - w(min(z1, 190))) if z1 < 190 else 0
            X(d, e)
            if g > .6 or g1 > .6:                                       # legs still apart
                for sg in (-1, 1): p0, p1, r1, r0 = R(sg * o(z0), o(z0), z0), R(sg * g, o(z0), z0), R(sg * g1, o(z1), z1), R(sg * o(z1), o(z1), z1); X(p0, r1); X(p1, r0); m.beam(p1, r1, .7, .7, 'plate', I, ends=False)
            else: X(a, e); X(b, d); m.beam(R(0, o(z0), z0), R(0, o(z1), z1), .6, .6, 'plate', I, ends=False) if l == 0 else None
    # the arches under the first platform, in the slope of the legs
    N = (22, 14, 8, 0)[l]
    for k in range(4 if N else 0):
        c, s = [(1, 0), (0, 1), (-1, 0), (0, -1)][k]; F = lambda r, a: (lambda u, z: (u * c + (o(z) + .4) * s, u * s - (o(z) + .4) * c, z))(r * math.cos(a), 3.0 + r * .985 * math.sin(a)); A = [math.pi * i / N for i in range(N + 1)]
        for a0, a1 in zip(A, A[1:]):
            q = [F(37.2, a1), F(37.2, a0), F(41.6, a0), F(41.6, a1)]; n = normal(q); n = n if n[0] * s - n[1] * c > 0 else tuple(-x for x in n); m.band(q[0], q[1], 4.4, 'lattice', dim_(I, 1.1), unit(sub(q[3], q[0])), u=1.6 * (2 if l < 2 else 3), n=n)
            if l < 2: [m.beam(F(r, a0), F(r, a1), .5, 1.0, 'plate', I, ends=False) for r in (37.2, 41.6)]
    def deck(half, z0, z1, over, hole, rail, tint=I):
        P = rect(-half, -half, half, half); walls(m, P, z0, z1, 'plate', tint); Q = outset(P, over)
        for i in range(4): j = (i + 1) % 4; m.poly([(*P[i], z1), (*P[j], z1), (*Q[j], z1 + over * .7), (*Q[i], z1 + over * .7)], 'plate', dim_(tint, .8)); m.poly([(*Q[i], z1 + over * .7), (*Q[j], z1 + over * .7), (*Q[j], z1 + over * .7 + .5), (*Q[i], z1 + over * .7 + .5)], 'plate', dim_(tint, 1.15)) if l < 3 else None
        zt = z1 + over * .7 + .5; H_ = [(-hole, -hole), (hole, -hole), (hole, hole), (-hole, hole)]
        for i in range(4):
            j = (i + 1) % 4
            for z, r in ((zt, 0), (z0, 1)): B = P if r else Q; q = [(*B[i], z), (*B[j], z), (*H_[j], z), (*H_[i], z)] if hole else [(*B[i], z), (*B[j], z), (0, 0, z)]; m.poly(q[::-1] if r else q, 'plate', dim_(tint, .6 if r else .9))
        if l < 2 and rail: [m.band((*a, zt), (*b, zt), rail, 'railing', (3.0 * tint[0] / .25,) * 3) for i, (a, b) in edges_(Q)]
        return zt
    zt = deck(34.4, 53.5, 57.0, 1.4, 14.0, 1.2); [m.band((*a, 57.0 - 7.0), (*b, 57.0 - 7.0), 3.4, 'lattice', I) for i, (a, b) in edges_(rect(-35, -35, 35, 35))] if l < 2 else None
    if l < 3:                                                           # the covered walk round the first floor and the restaurants on it
        for k in range(4):
            c, s = [(1, 0), (0, 1), (-1, 0), (0, -1)][k]; R = lambda u, r, z: (u * c + r * s, u * s - r * c, z); m.poly([R(-34, 35.4, zt + 4.0), R(34, 35.4, zt + 4.0), R(34, 31.5, zt + 4.3), R(-34, 31.5, zt + 4.3)], 'plate', dim_(I, .9)); [m.beam(R(u, 35.2, zt), R(u, 35.2, zt + 4), .3, .3, 'plate', I, ends=False) for u in range(-34, 35, 4)] if l == 0 else None
            P = [R(-15, 30.5, 0)[:2], R(15, 30.5, 0)[:2], R(15, 19.5, 0)[:2], R(-15, 19.5, 0)[:2]]; walls(m, P, zt, zt + 5.5, 'panes', (.9, .8, .7)); mansard(m, P, zt + 5.5, 1.6, 2.5, 'zinc', (.7, .6, .5))
    zt = deck(19.6, 112.6, 115.6, 1.0, 5.0, 1.2); P = rect(-11, -11, 11, 11); walls(m, P, zt, zt + 5, 'plate', dim_(I, .9)); lid(m, P, zt + 5, 'plate', dim_(I, .9))
    if l < 2: [openings(m, a, b, zt + 1.6, 'shop3', 6, 2.6, 2.6) for i, (a, b) in edges_(P)]
    P = rect(-6.6, -6.6, 6.6, 6.6); walls(m, rect(-5.1, -5.1, 5.1, 5.1), 270.5, 274, 'plate', I); [m.poly([(*a, 274), (*b, 274), (*c_, 276.2), (*d, 276.2)], 'plate', dim_(I, .8)) for (_, (a, b)), (_, (d, c_)) in zip(edges_(rect(-5.1, -5.1, 5.1, 5.1)), edges_(outset(P, 1.8)))]; T = outset(P, 1.8); walls(m, T, 276.2, 279.6, 'plate', dim_(I, 1.05)); lid(m, T, 279.6, 'plate', I)
    if l < 2: [openings(m, a, b, 277.2, 'shop3', 6, 1.9, 1.7) for i, (a, b) in edges_(T)]; [m.band((*a, 279.6), (*b, 279.6), 2.6, 'railing', (2, 1.6, 1.2)) for i, (a, b) in edges_(rect(-6, -6, 6, 6))]
    turned(m, 0, 0, [(3.2, 279.6), (3.0, 284.0), (3.3, 284.2), (1.8, 289.0), (1.5, 294.5), (2.1, 294.7), (2.1, 297.0), (1.7, 299.0), (.5, 300.6), (.28, 301), (.12, 312)], 8, 'plate', I, smooth=False)
    if l < 3: [m.beam((sx * 4.6, sy * 4.6, 279.6), (sx * 1.2, sy * 1.2, 292), .4, .4, 'plate', I, ends=False) for sx in (-1, 1) for sy in (-1, 1)]
    return m.finish(8, .45)

def spirelet(m, x, y, z0, z1, r, tint=.75, n=8):
    turned(m, x, y, [(r, z0), (r, z0 + (z1 - z0) * .22), (r * 1.15, z0 + (z1 - z0) * .23), (.05, z1)], n, 'lead', tint, smooth=False)
def flyer(m, x0, y, z0, x1, z1, w=.9, tint=1.0):                         # a flying buttress from the pier at x0 to the wall at x1
    if m.l > 1: return
    d = 2.0; a, b = (x0, z0), (x1, z1)
    for s in (-1, 1): q = [(x0, y + s * w / 2, z0 - d), (x1, y + s * w / 2, z1 - d * .7), (x1, y + s * w / 2, z1), (x0, y + s * w / 2, z0)]; m.poly(q if (x1 > x0) == (s < 0) else q[::-1], 'smooth', dim_(tint, .92))
    q = [(x0, y - w / 2, z0), (x1, y - w / 2, z1), (x1, y + w / 2, z1), (x0, y + w / 2, z0)]; m.poly(q if x1 > x0 else q[::-1], 'smooth', tint); q = [(x0, y - w / 2, z0 - d), (x1, y - w / 2, z1 - d * .7), (x1, y + w / 2, z1 - d * .7), (x0, y + w / 2, z0 - d)]; m.poly(q[::-1] if x1 > x0 else q, 'smooth', dim_(tint, .6)) if m.l == 0 else None
def notredame(l):
    m = Stone(l); S = 1.0; y0 = -63.5; yf = y0 + 15.0; T = .82          # the front looks west; the right hand (+x) is the river's side
    # the front: three doors, the row of kings, the rose, the open gallery, two towers
    P = rect(-20.5, y0, 20.5, yf); walls(m, P, -3, 46.0, 'lime', S); lid(m, P, 46.0, 'lead', T); f = [(-20.5, y0), (20.5, y0)]
    if l < 2:
        for x, w, h, k in ((-13.4, 7.6, 10.6, 'portal'), (0, 9.0, 12.4, 'portal'), (13.4, 7.6, 10.6, 'portal')): m.cell((x - w / 2, y0 - .15, 0), (1, 0, 0), (0, 0, 1), w, h, k)
        m.band((-20.5, y0 - .55, 15.8), (20.5, y0 - .55, 15.8), 3.6, 'tracery'); [m.cell((-20.2 + 1.46 * i, y0 - .35, 16.0), (1, 0, 0), (0, 0, 1), 1.1, 3.0, 'statue', .95) for i in range(28)] if l == 0 else None; m.poly([(-20.5, y0 - .02, 15.8), (20.5, y0 - .02, 15.8), (20.5, y0 - .02, 19.2), (-20.5, y0 - .02, 19.2)], 'smooth', .42)
        m.cell((-5.0, y0 - .2, 21.6), (1, 0, 0), (0, 0, 1), 10.0, 10.0, 'rose'); m.poly([(-5.8, y0 - .06, 21.0), (5.8, y0 - .06, 21.0), (5.8, y0 - .06, 33.0), (-5.8, y0 - .06, 33.0)], 'smooth', .85)
        for x in (-13.4, 13.4): [m.cell((x + d - 1.7, y0 - .1, 21.4), (1, 0, 0), (0, 0, 1), 3.4, 9.6, 'lancet') for d in (-1.95, 1.95)]
        m.poly([(-20.5, y0 - .03, 34.6), (20.5, y0 - .03, 34.6), (20.5, y0 - .03, 42.6), (-20.5, y0 - .03, 42.6)], 'smooth', .38); m.band((-20.5, y0 - .75, 34.4), (20.5, y0 - .75, 34.4), 8.4, 'tracery', u=41 * .46)
        for z, h, o in ((14.6, 1.1, .8), (19.6, .8, .9), (33.4, .9, .9), (43.0, 1.0, 1.0)): course(m, f, z, h, o, 1.02, False)
        m.band((-20.5, y0 - .9, 19.9 + .5), (20.5, y0 - .9, 20.4), 1.2, 'baluster'); [m.band((*a, 46.0), (*b, 46.0), 1.3, 'baluster') for i, (a, b) in edges_(outset(P, .3))]
    else: dark(m, *f, 34.6, 42.6, .5); dark(m, *f, 15.8, 19.4, .4); (m.poly([(-5, y0 - .06, 21.6), (5, y0 - .06, 21.6), (5, y0 - .06, 31.6), (-5, y0 - .06, 31.6)], 'flat', .10), [m.poly([(x - w / 2, y0 - .06, 0), (x + w / 2, y0 - .06, 0), (x + w / 2, y0 - .06, h), (x, y0 - .06, h + 2.4), (x - w / 2, y0 - .06, h)], 'flat', .09) for x, w, h in ((-13.4, 4.4, 6), (0, 5, 7), (13.4, 4.4, 6))]) if l == 2 else None
    if l < 3:
        for x in (-19.6, -7.3, 7.3, 19.6): m.box(x - 1.15, y0 - 1.5, -3, x + 1.15, y0, 34.0, 'lime', 1.02, top='smooth'); m.box(x - .95, y0 - 1.05, 34, x + .95, y0, 43.5, 'lime', 1.02, top='smooth')
        for sx in (-1, 1): [m.box(sx * 20.5 - (0 if sx > 0 else 1.5), y - 1.1, -3, sx * 20.5 + (1.5 if sx > 0 else 0), y + 1.1, 43.0, 'lime', .98, top='smooth') for y in (y0 + 1.2, yf - 1.2)]
    for sx in (-1, 1):
        cx = sx * 13.4; w = 6.5; yc = y0 + 7.4; Q = rect(cx - w, yc - w, cx + w, yc + w); walls(m, Q, 46.0, 67.4, 'lime', S); lid(m, Q, 67.4, 'lead', T); cornice(m, Q, 65.6, 1.8, 1.1, top='smooth')
        if l < 2:
            for i, (a, b) in edges_(Q): [m.cell(add((a[0] + (b[0] - a[0]) * t + side(a, b)[1][0] * .12, a[1] + (b[1] - a[1]) * t + side(a, b)[1][1] * .12, 47.5), (*side(a, b)[0], 0), -1.9), (*side(a, b)[0], 0), (0, 0, 1), 3.8, 17.0, 'louvre') for t in (.31, .69)]
            [m.box(cx + ex * w - 1.2, yc + ey * w - 1.2, 46, cx + ex * w + 1.2, yc + ey * w + 1.2, 65.8, 'smooth', 1.0) for ex in (-1, 1) for ey in (-1, 1)]; [m.band((*a, 67.4), (*b, 67.4), 1.7, 'baluster') for i, (a, b) in edges_(outset(Q, .9))]
        elif l == 2: [dark(m, a, b, 48, 64, .7, margin=1.8) for i, (a, b) in edges_(Q)]
    # nave and choir: chapels and aisles, the gallery above them, the high vessel with its roof
    yt0, yt1, ye = 4.0, 18.0, 43.0; k = 7.6; R = 7.6; apse = lambda r, n=10: [(r * math.sin(a), ye + r * math.cos(a)) for a in [math.pi / 2 - math.pi * i / n for i in range(n + 1)]]; n = (10, 8, 6, 4)[l]
    low = [(-20.0, yf), (20.0, yf), (20.0, ye)] + apse(20.2, n)[1:-1] + [(-20.0, ye)]; mid = [(-13.6, yf), (13.6, yf), (13.6, ye)] + apse(13.7, n)[1:-1] + [(-13.6, ye)]; high = [(-k, yf), (k, yf), (k, ye)] + apse(R, n)[1:-1] + [(-k, ye)]
    walls(m, low, -3, 10.6, 'lime', .98); walls(m, mid, 10.6, 20.5, 'lime', .97); walls(m, high, 20.5, 33.6, 'lime', 1.0)
    def shed(A, B, z0, z1, tint=T):
        for i, (a, b) in edges_(A): j = (i + 1) % len(A); m.poly([(*A[i], z0), (*A[j], z0), (*B[j], z1), (*B[i], z1)], 'lead', tint) if i else None
    shed(low, mid, 10.6, 12.6); shed(mid, high, 20.5, 23.0); zr = 44.0
    A = outset(high, .5); q = [(*p, 33.6) for p in A]; ridge = [(0, yf, zr), (0, ye, zr)]; m.poly([q[1], q[2], ridge[1], ridge[0]], 'lead', T); m.poly([q[-1], q[0], ridge[0], ridge[1]], 'lead', T); [m.poly([q[i], q[i + 1], ridge[1]], 'lead', T) for i in range(2, len(q) - 1)]; m.poly([(k + .5, yf + .01, 33.6), (-k - .5, yf + .01, 33.6), (0, yf + .01, zr)][::1], 'lime', .9)
    if l < 2:
        bays = [yf + (yt0 - yf) * (i + .5) / 9 for i in range(9)] + [yt1 + (ye - yt1) * (i + .5) / 5 for i in range(5)]
        for y in bays:
            for sx in (-1, 1): al = (0, sx, 0); [m.cell((sx * (x + .1), y - sx * w / 2, z), al, (0, 0, 1), w, h, c) for x, w, h, z, c in ((20.0, 3.8, 7.8, 1.6, 'lancet'), (13.6, 3.0, 5.6, 13.4, 'lancet'), (k, 3.9, 9.6, 22.6, 'lancet'))]
        piers_ = [yf + (yt0 - yf) * i / 9 for i in range(1, 10)] + [yt1 + (ye - yt1) * i / 5 for i in range(0, 6)]
        for y in piers_:
            for sx in (-1, 1): m.box(sx * 20.6 - 1.4, y - .6, -3, sx * 20.6 + 1.4, y + .6, 20.0, 'smooth', .97, top=False); pinnacle(m, sx * 20.6, y, 20.0, 27.5, 1.5); flyer(m, sx * 19.6, y, 21.0, sx * k, 31.0); m.box(sx * (k + .2) - .45, y - .55, 23, sx * (k + .2) + .45, y + .55, 34.0, 'smooth', .98)
        for i in range(n):
            a = math.pi / 2 - math.pi * (i + .5) / n; d, e = (math.cos(a), -math.sin(a)), (math.sin(a), math.cos(a))
            for r, w, h, z, c in ((20.0, 4.6, 7.4, 1.8, 'lancet'), (13.55, 2.9, 5.6, 13.4, 'lancet'), (7.45, 1.7, 9.2, 22.6, 'lancet1')): r = r * math.cos(math.pi / n / 2) + .18; m.cell((e[0] * r + d[0] * -w / 2 * 1, ye + e[1] * r + d[1] * -w / 2, z), (d[0], d[1], 0), (0, 0, 1), w, h, c, n=(e[0], e[1], 0)) if 0 else m.cell((e[0] * r + d[0] * w / 2, ye + e[1] * r + d[1] * w / 2, z), (-d[0], -d[1], 0), (0, 0, 1), w, h, c)
            a = math.pi / 2 - math.pi * i / n
            if 0 < i:
                e = (math.sin(a), math.cos(a)); p, q_ = (e[0] * 20.4, ye + e[1] * 20.4), (e[0] * 7.6, ye + e[1] * 7.6); s = Stone(l); s.box(-.6, -1.4, -3, .6, 1.4, 20, 'smooth', .97, top=False); m.put(s, -a, (p[0], p[1], 0)); pinnacle(m, *p, 20, 27.5, 1.5); d = unit((-e[1], e[0], 0)); u = lambda P, o, z: (P[0] + d[0] * o, P[1] + d[1] * o, z)
                m.poly([u(p, -.45, 21), u(q_, -.45, 31), u(q_, .45, 31), u(p, .45, 21)], 'smooth', 1.0, n=(0, 0, 1)); m.poly([u(p, -.45, 19), u(q_, -.45, 29.6), u(q_, -.45, 31), u(p, -.45, 21)], 'smooth', .9); m.poly([u(p, .45, 21), u(q_, .45, 31), u(q_, .45, 29.6), u(p, .45, 19)], 'smooth', .9)
        for sx in (-1, 1): [m.band((sx * (k + .55), a, 33.6), (sx * (k + .55), b, 33.6), 1.1, 'baluster') for a, b in (((yf, yt0) if sx > 0 else (yt0, yf)), ((yt1, ye) if sx > 0 else (ye, yt1)))]
    elif l == 2: [dark(m, *e, z0, z1, .45) for e in (((k, yf), (k, ye)), ((-k, ye), (-k, yf))) for z0, z1 in ((24, 32),)]; [dark(m, *e, 3, 9, .4) for e in (((20.0, yf), (20.0, ye)), ((-20.0, ye), (-20.0, yf)))]
    for sx in (-1, 1):                                                  # the arms of the cross, each with a rose
        X = sx * 24.0; P = rect(min(0, X), yt0, max(0, X), yt1); yc = (yt0 + yt1) / 2; walls(m, P, -3, 33.6, 'lime', 1.0, skip=(3,) if sx > 0 else (1,)); g = [(X, yt0, 33.6), (X, yt1, 33.6), (X, yc, zr + .8)]; m.poly(g if sx > 0 else g[::-1], 'lime', 1.0)
        for s_ in (-1, 1): q = [(0, yc + s_ * 7.5, 33.6), (X, yc + s_ * 7.5, 33.6), (X, yc, zr), (0, yc, zr)]; m.poly(q if s_ * sx < 0 else q[::-1], 'lead', T)
        if l < 2: al = (0, sx, 0); m.cell((X + sx * .15, yc - sx * 6.2, 17.4), al, (0, 0, 1), 12.4, 12.4, 'rose'); m.cell((X + sx * .2, yc - sx * 3.6, 0), al, (0, 0, 1), 7.2, 9.4, 'portal'); [m.cell((X + sx * .1, yc + d - sx * .7, 11.2), al, (0, 0, 1), 1.4, 5.6, 'lancet1') for d in (-5.4, -3.6, -1.8, 0, 1.8, 3.6, 5.4)]; [pinnacle(m, X, y, -3, 45.0, 2.4, .2) for y in (yt0 + .4, yt1 - .4)]; m.cell((X + sx * .1, yc - sx * 1.6, 35.2), al, (0, 0, 1), 3.2, 3.2, 'rose')
        elif l == 2: q = [(X + sx * .1, yc - sx * 5.5, 18), (X + sx * .1, yc + sx * 5.5, 18), (X + sx * .1, yc + sx * 5.5, 29), (X + sx * .1, yc - sx * 5.5, 29)]; m.poly(q, 'flat', .11)
    yc = (yt0 + yt1) / 2; turned(m, 0, yc, [(2.6, 40), (2.4, 48), (2.7, 48.2), (2.2, 56), (2.5, 56.3), (1.75, 62), (.12, 94)], 8, 'lead', T * .95, smooth=False, keep=True)
    if l < 2: [spirelet(m, 2.9 * math.cos(a), yc + 2.9 * math.sin(a), 47, 61, .35, T, 4) for a in (math.pi / 4, 3 * math.pi / 4, 5 * math.pi / 4, 7 * math.pi / 4)]; m.box(-.06, yc - .06, 93, .06, yc + .06, 96.5, 'flat', .05); m.box(-.9, yc - .06, 95, .9, yc + .06, 95.2, 'flat', .05)
    return m.finish()

def holed(m, F, L, z0, z1, u, w, h, mat='lime', tint=1.0, n=10, deep=None, inner='smooth', vault=None):
    """A wall from F(0) to F(L) with a round-headed opening of width w and height h about u. F(u, d, z): d metres behind the front. deep: how far the passage goes."""
    l = m.l; n = (n, 8, 6, 4)[l]; r = w / 2; zs = h - r; a = [(u - r, z0), (u - r, zs)] + [(u - r * math.cos(math.pi * i / n), zs + r * math.sin(math.pi * i / n)) for i in range(1, n)] + [(u + r, zs), (u + r, z0)]
    m.poly([F(0, 0, z0), F(u - r, 0, z0), F(u - r, 0, z1), F(0, 0, z1)], mat, tint); m.poly([F(u + r, 0, z0), F(L, 0, z0), F(L, 0, z1), F(u + r, 0, z1)], mat, tint)
    for (x0, y0), (x1, y1) in zip(a[1:-1], a[2:-1]): m.poly([F(x0, 0, y0), F(x1, 0, y1), F(x1, 0, z1), F(x0, 0, z1)], mat, tint)
    if deep:
        for (x0, y0), (x1, y1) in zip(a, a[1:]): m.poly([F(x0, 0, y0), F(x0, deep, y0), F(x1, deep, y1), F(x1, 0, y1)], inner, dim_(tint, .72)) if y0 != y1 or x0 != x1 else None
def arc(l):
    m = Stone(l); A, B = 22.4, 11.1; Z = 38.0; S = .97; W0 = 0 if l < 3 else -3
    for s in (-1, 1): F = lambda u, d, z, s=s: (s * (u - A), s * (-B + d), z); holed(m, F, 2 * A, -3, Z, A, 14.62, 29.2, tint=S, n=14, deep=B); G = lambda u, d, z, s=s: (s * (A - d), s * (u - B), z); holed(m, G, 2 * B, -3, Z, B, 8.44, 18.7, tint=S, n=10, deep=A - 7.31)
    P = rect(-A, -B, A, B); cornice(m, P, 36.6, 2.0, 1.5, top='smooth'); Q = outset(P, -.5); walls(m, Q, Z, 46.6, 'lime', S); cornice(m, Q, 46.0, 1.3, .9, top='smooth'); T = outset(Q, -.6); walls(m, T, 47.2, 49.5, 'lime', S); lid(m, T, 49.5, 'smooth', .8)
    if l < 2:
        for s in (-1, 1):
            al = (s, 0, 0); m.band((-A * s, -s * (B + .12), 33.6), (A * s, -s * (B + .12), 33.6), 2.2, 'frieze'); m.band((-A * s, -s * (B + .2), 35.0), (A * s, -s * (B + .2), 35.0), .5, 'frieze')
            for sx in (-1, 1):
                x = sx * 14.9; m.cell((s * x - s * 4.4, -s * (B + .16), 21.2), al, (0, 0, 1), 8.8, 5.6, 'carved'); m.box(s * x - 4.0, -s * (B + 1.5) - 1.5, -1, s * x + 4.0, -s * (B + 1.5) + 1.5, 5.8, 'smooth', 1.0)      # the four great groups on their bases
                for t in range(3 if l == 0 else 1): d = 1.9 - .55 * t; k = 1 - .04 * t; m.cell((s * x - s * 4.0 * k, -s * (B + d), 5.8), al, (0, 0, 1), 8.0 * k, 12.6 * k, 'group', 1.0 - .12 * t)      # three cards behind each other have some depth
                if l == 0: m.box(s * x - 2.6, -s * (B + .7) - .7, 5.8, s * x + 2.6, -s * (B + .7) + .7, 10.0, 'smooth', .8)
            n = 15; [m.cell((s * (-A + 1.6 + (2 * A - 3.2) * i / n + .45), -s * (B - .5 + .12), 39.6), al, (0, 0, 1), 2.0, 2.0, 'shield', .95) for i in range(n)]      # shields with the names of battles
            m.cell((-6.8 if s > 0 else 6.8, -s * (B + .1), 30.2), al, (0, 0, 1), 13.6, 3.0, 'crowd')
    elif l == 2: [dark(m, *e, 33.6, 36.4, .3) for i, e in edges_(P)]
    lid(m, outset(P, 0), 29.6, 'smooth', .5) if 0 else None; return m.finish(12)
def halftone(x): return x

def sacrecoeur(l):
    m = Stone(l); C = (1.0, 1.0, 1.0); K, D = 'chalk', 'scales'; y0 = -42.5
    body = [(-14.5, y0 + 9), (14.5, y0 + 9), (14.5, y0 + 18), (21.5, y0 + 18), (21.5, 14), (14.5, 14), (14.5, 24)] + [(14.5 * math.sin(a), 24 + 14.5 * math.cos(a)) for a in [math.pi / 2 - math.pi * i / 8 for i in range(1, 8)]] + [(-14.5, 24), (-14.5, 14), (-21.5, 14), (-21.5, y0 + 18), (-14.5, y0 + 18)]
    walls(m, body, -4, 21.0, K, C); lid(m, body, 21.0, K, .9); course(m, body, 20.0, 1.0, .7, C, mat=K); course(m, body, 8.0, .5, .3, C, mat=K)
    if l < 2:
        for i, (a, b) in edges_(body):
            L = math.dist(a, b); openings(m, a, b, 10.6, 'arched', max(1, round(L / 4.6)), 2.0, 6.2, tint=C) if L > 4 else None
    # porch with three arches, two riders on it, steps
    P = rect(-11.5, y0, 11.5, y0 + 9); [holed(m, lambda u, d, z: (-11.5 + 7.6667 * i + u, y0 + d, z), 7.6667, -4, 13.0, 3.8333, 5.0, 9.6, K, C, 10, 3.0, K) for i in range(3)]; walls(m, P, -4, 13, K, C, skip=(0,)); lid(m, P, 13, K, .95); cornice(m, P, 12.2, 1.4, .9, tint=C, top='smooth')
    if l < 3: m.poly([(-11.5, y0 + 3.0, 0), (11.5, y0 + 3.0, 0), (11.5, y0 + 3.0, 12), (-11.5, y0 + 3.0, 12)], K, .28); [walls_band(m, P, 13.6, 1.1, 'baluster', C)] if l < 2 else None
    for sx in (-1, 1):
        if l < 2: m.box(sx * 9.4 - 1.2, y0 + .6, 13, sx * 9.4 + 1.2, y0 + 4.6, 15.2, K, C); g = (.36, .52, .44); m.box(sx * 9.4 - .5, y0 + .9, 16.8, sx * 9.4 + .5, y0 + 4.2, 18.2, 'flat', g); figure(m, sx * 9.4, y0 + 2.4, 17.8, 2.9, g, 'flat'); [m.pole((sx * 9.4 + ex * .35, y0 + 1.2 + 2.6 * ey, 15.2), (sx * 9.4 + ex * .35, y0 + 1.2 + 2.6 * ey, 17), .14, .2, 4, 'flat', g, cap=False) for ex in (-1, 1) for ey in (0, 1)]; m.pole((sx * 9.4, y0 + 1.0, 17.8), (sx * 9.4, y0 + .3, 19.4), .4, .25, 5, 'flat', g)
    stairs(m, (-15, y0), (15, y0), .1, 1); [m.box(-13 - i * .8, y0 - 1.2 * (i + 1), -4, 13 + i * .8, y0 - 1.2 * i, -.0 - .45 * i, K, .93) for i in range(8 if l == 0 else 3 if l == 1 else 1)]
    m.poly([(-7, y0 + 9 - .1, 21), (7, y0 + 9 - .1, 21), (0, y0 + 9 - .1, 30)], K, C); [m.poly(q, K, .92) for q in ([(7, y0 + 9, 21), (7, y0 + 22, 21), (0, y0 + 22, 30), (0, y0 + 9, 30)], [(-7, y0 + 22, 21), (-7, y0 + 9, 21), (0, y0 + 9, 30), (0, y0 + 22, 30)])]; figure(m, 0, y0 + 8.2, 21.6, 5.0, C, K)
    def oval(x, y, r, z0, zd, zt, n, win, lan=True):                    # a drum with columns, an egg-shaped dome of stone scales, a lantern
        turned(m, x, y, [(r * 1.06, z0), (r * 1.06, z0 + (zd - z0) * .22), (r, z0 + (zd - z0) * .24), (r, zd - r * .12), (r * 1.1, zd - r * .06), (r * 1.1, zd), (r * .98, zd + .02)], n, K, C, smooth=n > 12); h = (zt - zd) * .76; turned(m, x, y, [(r * .98 * math.cos(math.pi / 2 * t) ** .78 if t < 1 else 0, zd + h * (math.sin(math.pi / 2 * t) ** 1.0)) for t in [0, .16, .32, .48, .62, .75, .86, .93]], n, D, C)
        rl = r * .24; lan = l < 3 or r > 6; zl = zd + h * .965; lan and turned(m, x, y, [(rl, zl), (rl, zl + (zt - zl) * .5), (rl * 1.25, zl + (zt - zl) * .54), (rl * .9, zl + (zt - zl) * .72), (.06, zt)], 8, K, C)
        if l < 2:
            for i in range(win): a = TAU * (i + .5) / win; w = TAU * r / win * .52; h_ = (zd - z0) * .56; e = (math.cos(a), math.sin(a)); d = (-e[1], e[0]); m.cell((x + e[0] * (r + .08) - d[0] * w / 2, y + e[1] * (r + .08) - d[1] * w / 2, z0 + (zd - z0) * .28), (*d, 0), (0, 0, 1), w, h_, 'arched', C); b = a + TAU / win / 2; m.pole((x + math.cos(b) * r * 1.03, y + math.sin(b) * r * 1.03, z0 + (zd - z0) * .24), (x + math.cos(b) * r * 1.03, y + math.sin(b) * r * 1.03, zd - r * .1), r * .05, r * .045, 6 if l == 0 else 4, K, C, cap=False)
    oval(0, 0 - 2.0, 9.4, 21.0, 50.0, 83.0, 32, 20)
    for sx in (-1, 1):
        for y in (-18.0, 13.0 - .5): m.box(sx * 14.2 - 5.0, y - 5.0, 20, sx * 14.2 + 5.0, y + 5.0, 27.0, K, C); oval(sx * 14.2, y, 4.5, 27.0, 36.0, 51.0, 16, 10)
    # the bell tower behind the choir
    x, y, w = 0, 38.5, 4.6; Q = rect(x - w, y - w, x + w, y + w); walls(m, Q, -4, 66.0, K, C); lid(m, Q, 66, K, C); cornice(m, Q, 64.4, 1.6, 1.0, tint=C, top='smooth'); cornice(m, Q, 40, 1.0, .5, tint=C, top='smooth')
    if l < 2: [(openings(m, a, b, 44, 'arched', 2, 2.6, 17, tint=C), openings(m, a, b, 26, 'arched', 2, 1.6, 8, tint=C)) for i, (a, b) in edges_(Q)]
    turned(m, x, y, [(4.3, 66), (4.3, 70.5), (4.7, 71), (4.2, 74), (3.2, 78), (1.7, 82), (1.2, 82.5), (1.1, 86), (.1, 91)], 16, D, C); return m.finish()

# ---- palaces: storeys of windows round a plan
FRENCH = [(1.6, 'arched', 2.1, 4.2), (7.6, ['gable', 'bow'], 1.9, 4.1), (13.0, 'sash3', 1.4, 2.3)]
def palace(m, P, H, rows, pitch=4.4, base=0.0, skip=(), blank=(), pier=None, courses_=(), roof=('mansard', 6.0, 2.6), z0=-3.0, corn=(1.3, .9), balus=0.0, dorm=None, rmat='slate', rtint=1.0, tint=1.0, mat='lime', ridge=None, flat='zinc', dpitch=None, edge=2.2, trim=None):
    """skip: sides that stand against another building and are not drawn; blank: walls without windows; trim: the tint of all that is not wall (plaster in two colours). rows: (z, cells, w, h). pier: (from, to, width, out, cell or None)."""
    l = m.l; E = [e for e in edges_(P) if e[0] not in skip]; t_ = trim or 1.03; tw, tint = tint, trim or tint
    if base and l < 2: walls(m, P, z0, base, 'rust', tw, skip=skip); walls(m, P, base, H, mat, tw, skip=skip)
    else: walls(m, P, z0, H, mat, tw, skip=skip)
    for i, (p, q) in E:
        L = math.dist(p, q)
        if i in blank or L < 2.4: continue
        g = min(edge, L * .12); n = max(1, round((L - 2 * g) / pitch))
        for z, c, w, h in rows:
            if l < 2: openings(m, p, q, z, c, n, w, h, margin=g, tint=min(1, tint) if isinstance(tint, float) else tint)
            else: dark(m, p, q, z + .3, z + h * .86, w / pitch * .85, margin=g)
        if pier: [piers(m, p, q, a, b, n, w, o, 'smooth', c, t_, margin=g) for a, b, w, o, c in (pier if isinstance(pier, list) else [pier])]
    for c in ((base,) if base else ()) + tuple(courses_): course(m, P, c - .3, .35, .22, trim or 1.02, skip=skip)
    cornice(m, P, H - corn[0] * .75, *corn, skip=skip, tint=tint)
    zr = H + corn[0] * .25
    if balus and l < 2: walls_band(m, outset(P, corn[1] * .35), zr, balus, 'baluster', tint, skip=skip)
    if roof[0] == 'mansard': mansard(m, outset(P, -.1), zr if l < 2 else H, roof[1], roof[2], rmat, rtint, flat, ridge=ridge)
    elif roof[0] == 'flat': lid(m, P, H + .02, flat, .9)
    elif roof[0] == 'hip': (x0, y0), (x1, y1) = P[0], P[2]; hip(m, x0, y0, x1, y1, zr if l < 2 else H, roof[1], rmat, rtint, .1)
    if dorm: name, w, h, inset, up = dorm; dormers(m, outset(P, -.1), zr + up, name, dpitch or pitch, inset, w, h, only=[i for i, e in E if i not in blank and math.dist(*e) > 5], margin=edge)
def pavilion(m, P, H, rows, rise, back, top=2.0, **k):                   # a taller block with a steep, square dome of slate
    k = {**dict(pitch=4.6, corn=(1.5, 1.1)), **k}; palace(m, P, H, rows, roof=('none',), **k); z = H + k['corn'][0] * .25; Q = P
    for i in range(3):                                                  # the roof bulges
        t0, t1 = i / 3, (i + 1) / 3; f = lambda t: back * (1 - math.sqrt(max(0, 1 - t ** 2.2))); A, B = outset(P, -.1 - f(t0)), outset(P, -.1 - f(t1)); [m.poly([(*A[i_], z + rise * t0), (*A[(i_ + 1) % len(A)], z + rise * t0), (*B[(i_ + 1) % len(A)], z + rise * t1), (*B[i_], z + rise * t1)], 'slate', 1.0) for i_ in range(len(A))] if m.l < 2 or i == 0 else None
        if m.l > 1 and i == 0: B = outset(P, -.1 - back); [m.poly([(*A[i_], z), (*A[(i_ + 1) % len(A)], z), (*B[(i_ + 1) % len(A)], z + rise), (*B[i_], z + rise)], 'slate', 1.0) for i_ in range(len(A))]; break
    lid(m, B, z + rise, 'lead'); course(m, B, z + rise - .2, .6, .3, .7, mat='lead')
    if m.l == 0: walls_band(m, B, z + rise + .4, 1.0, 'railing')
def strip_(p0, p1, d):                                                  # a wing from p0 to p1 (its right-hand face), d deep to the left
    o = side(p0, p1)[1]; return [p0, p1, (p1[0] - o[0] * d, p1[1] - o[1] * d), (p0[0] - o[0] * d, p0[1] - o[1] * d)]
LOUVRE = [(1.4, 'arched', 2.2, 5.0), (8.2, ['gable', 'bow'], 2.0, 4.3), (14.2, 'sash3', 1.5, 2.4)]
LK = dict(base=0.0, courses_=(7.2, 13.4), balus=1.1, dorm=('oeil', 1.7, 1.9, 1.0, .9), dpitch=8.8, pier=(7.4, 17.4, .9, .28, 'pilaster'))
def louvre_court(l):
    """The Cour Carree: four wings round a court of 122 m; Perrault's row of columns to the east, which is the front here (-y)."""
    m = Stone(l); a, b = 84.0, 61.0; f = -a
    E = rect(-91.0, f, 91.0, f + 24.0); palace(m, E, 27.5, [(2.4, 'bow', 1.9, 4.2)], 6.4, 10.5, roof=('flat',), balus=1.6, corn=(2.0, 1.5)); y = f - .9
    if l < 3:
        for sx in (-1, 1): [columns(m, (sx * 15.5, y + d), (sx * 77.0, y + d), 8, 10.6, 25.0, .62) for d in ((0,) if l else (0, 1.9))]; m.poly([(sx * 46 - 32, f - .02, 10.8), (sx * 46 + 32, f - .02, 10.8), (sx * 46 + 32, f - .02, 25.2), (sx * 46 - 32, f - .02, 25.2)], 'smooth', .48); openings(m, (sx * 46 - 32, f), (sx * 46 + 32, f), 12.4, 'arched', 9, 2.2, 5.6, tint=.8); m.box(-80 if sx < 0 else 13, f - 2.0, 25.0, -13 if sx < 0 else 80, f, 26.6, 'smooth', 1.0, bottom=True); m.box(-80 if sx < 0 else 13, f - 2.4, -3, -13 if sx < 0 else 80, f, 10.6, 'rust', 1.0); openings(m, (-80 if sx < 0 else 13, f - 2.4), (-13 if sx < 0 else 80, f - 2.4), 2.4, 'bow', 9, 1.9, 4.2)
        M = rect(-13, f - 3.2, 13, f + 3); walls(m, M, -3, 26.6, 'lime', 1.0); columns(m, (-11, f - 4.0), (11, f - 4.0), 8, 10.6, 25.0, .62); m.box(-13, f - 5.0, 25.0, 13, f, 26.6, 'smooth', 1.0, bottom=True); m.box(-13, f - 5.0, -3, 13, f, 10.6, 'rust', 1.0); pediment(m, (-13, f - 5.0), (13, f - 5.0), 27.6, 5.4, 8.0); m.cell((-2.6, f - 5.1, .1), (1, 0, 0), (0, 0, 1), 5.2, 8.0, 'coach') if l < 2 else None
    for P, sk in ((rect(-a, a - 22, a, a), ()), (rect(-a, f + 24, -b, a - 22), (0, 2)), (rect(b, f + 24, a, a - 22), (0, 2))): palace(m, P, 20.5, LOUVRE, 4.4, skip=sk, roof=('mansard', 5.4, 3.0), **LK)
    pavilion(m, rect(-11, a - 24, 11, a + 2.0), 29.0, LOUVRE + [(20.4, 'arched', 2.2, 5.0)], 12.0, 6.0); [pavilion(m, rect(*r), 24.0, LOUVRE + [], 6.0, 3.4) for r in ((-a - 1.5, -9, -b + 1.0, 9), (b - 1.0, -9, a + 1.5, 9), (-a - 1, a - 24, -a + 20, a + 1), (a - 20, a - 24, a + 1, a + 1))]; lid(m, rect(-b, f + 24, b, a - 22), .05, 'setts', 1.0)
    return m.finish()
def louvre_wing(l, north):
    """The two long arms towards the Tuileries. x runs along the street with the Tuileries' pavilion at one end; the street front is -y. south: 485 m on the quay, Flore at the left (west) end; north: 490 m on the rue de Rivoli, Marsan at the right (west) end."""
    m = Stone(l); s = -1 if north else 1; L = 243.0; X = lambda a, b: (min(s * a, s * b), max(s * a, s * b))      # a: from the west end
    R = lambda a, b, y0, y1: rect(X(a, b)[0], y0, X(a, b)[1], y1); D = 17.0
    rows = LOUVRE; K = dict(LK)
    west, block = (-L + 26, -10.0), (14.0, L - 4)
    palace(m, R(*west, -38, -38 + D), 20.5, rows, 4.6, skip=(1, 3), roof=('mansard', 5.6, 3.0), **K); palace(m, R(-10 + 22, L, -38, -38 + D), 20.5, rows, 4.6, skip=(), roof=('mansard', 5.6, 3.0), **K)
    pavilion(m, R(-L, -L + 28, -40, -8), 26.0, rows + [(20.0, 'bow', 2.0, 3.6)], 13.5, 7.0); palace(m, R(-L + 1.5, -L + 24, -8, 24), 21.5, rows, 4.6, skip=(0,), roof=('mansard', 7.0, 4.0), **K)       # Flore, Marsan and what was left of the Tuileries' side when they burnt in 1871
    [pavilion(m, R(c - 10, c + 10, -39.5, -38 + D + 1.5), 24.0, rows, 9.0, 4.6) for c in (0.0, -118.0)]; y1 = 36.0
    a, b = block; palace(m, R(a + 8, b, y1 - 17, y1), 20.5, rows, 4.6, roof=('mansard', 5.6, 3.0), **K)                                          # the front on the great court
    for c in (a + 14, (a + b) / 2 - 36, (a + b) / 2 + 36, b - 9): palace(m, R(c - 8, c + 8, -38 + D, y1 - 17), 20.5, rows, 5.6, skip=(0, 2), roof=('mansard', 5.4, 3.0), balus=1.1)
    for c, w in ((a + 14, 12.5), ((a + b) / 2, 14.0), (b - 12, 12.5)): pavilion(m, R(c - w, c + w, y1 - 19, y1 + 3.5), 27.0, rows + [(20.6, 'arched', 2.0, 4.4)], 12.0, 6.4)
    if l == 0:                                                          # statues of great men along the great court, on the arcade
        n = 26; [figure(m, s * (a + 24 + (b - a - 48) * i / n), y1 + .6, 7.3, 2.6) for i in range(n + 1)]
    return m.finish()
def carrousel(l):
    m = Stone(l); A, B, Z = 11.4, 3.7, 11.6; P = rect(-A, -B, A, B)
    for s in (-1, 1):
        F = lambda u, d, z: (s * (u - A), s * (-B + d), z); [holed(m, lambda u, d, z, a=a: F(u + a, d, z), L, -3, Z, L / 2, w, h, tint=.95, n=8, deep=B) for a, L, w, h in ((0, 7.4, 2.8, 5.4), (7.4, 8.0, 4.4, 7.9), (15.4, 7.4, 2.8, 5.4))]
        G = lambda u, d, z: (s * (A - d), s * (u - B), z); m.poly([G(0, 0, -3), G(2 * B, 0, -3), G(2 * B, 0, Z), G(0, 0, Z)], 'lime', .95); columns(m, (-A + 1.0, -s * (B + .6)), (A - 1.0, -s * (B + .6)), 4, 1.6, 9.8, .42, mat='smooth', tint=(.95, .66, .56)) if l < 3 else None
        if l < 2: [m.cell((s * x - s * 1.8, -s * (B + .06), 6.3), (s, 0, 0), (0, 0, 1), 3.6, 2.0, 'carved') for x in (-7.7, 7.7)]; [m.box(x - .8, -s * (B + .6) - .8, -1, x + .8, -s * (B + .6) + .8, 1.6, 'smooth', .95) for x in (-10.4, -3.47, 3.47, 10.4)]; [figure(m, x, -s * (B + .5), 11.6, 2.5) for x in (-10.4, -3.47, 3.47, 10.4)]
    cornice(m, P, 10.2, 1.4, 1.2, top='smooth'); Q = outset(P, -.8); walls(m, Q, 11.6, 14.6, 'lime', .97); cornice(m, Q, 14.0, .7, .4, top='smooth'); lid(m, Q, 14.65, 'smooth', .9); g = (.20, .27, .23); [m.box(x - .4, -2.6, 14.7, x + .4, .2, 16.8, 'flat', g) for x in (-2.1, -.8, .8, 2.1)] if l < 3 else None; figure(m, 0, 1.4, 14.7, 4.3, g, 'flat'); return m.finish()

def invalides(l):
    """The front (-y) is the north, on the esplanade. Behind it the great court, the soldiers' church and the dome."""
    m = Stone(l); rows = [(1.2, 'arched', 1.8, 3.6), (6.2, 'sash3', 1.4, 2.6), (10.4, 'sash3', 1.4, 2.4)]; K = dict(rows=rows, pitch=4.6, roof=('mansard', 6.2, 5.0), courses_=(5.6,), corn=(1.0, .7), dorm=('dormer2', 1.6, 2.6, 1.0, .4), dpitch=9.2); f = -140.0; H = 14.8
    palace(m, rect(-97.5, f, 97.5, f + 16), H, **K)
    for x in (-97.5, -66.0, -36.0, 20.0, 50.0, 81.5): palace(m, rect(x, f + 16, x + 16, f + 136), H, skip=(0,), **K)
    for y in (f + 68, f + 120): [palace(m, rect(a, y, b, y + 14), H, skip=(1, 3), **K) for a, b in ((-81.5, -66.0), (-50.0, -36.0), (36.0, 50.0), (66.0, 81.5))]
    palace(m, rect(-20, f + 120, 20, f + 136), H, **K); lid(m, rect(-20, f + 16, 20, f + 120), .05, 'setts')
    if l < 3:                                                           # the great doorway, under a round gable
        m.box(-13, f - 1.2, -3, 13, f, 17.0, 'lime', 1.0); m.cell((-6, f - 1.35, 0), (1, 0, 0), (0, 0, 1), 12, 18.0, 'great') if l < 2 else None; [turned(m, 0, f - .6, [(12.6, 17), (12.6, 17.01)], 4) for _ in ()]; q = [(13 * math.cos(math.pi * i / 10), f - 1.2, 17 + 6.0 * math.sin(math.pi * i / 10)) for i in range(11)]; m.poly(q[::-1] if normal(q)[1] > 0 else q, 'lime', 1.0); [m.poly([a, (a[0], a[1] + 6, a[2]), (b[0], b[1] + 6, b[2]), b][::1], 'lead', .8) for a, b in zip(q, q[1:])]
    # church of the soldiers, then the dome
    y = f + 136; k = 11.0; palace(m, rect(-19, y, 19, y + 76), 11.5, [(3.0, 'arched', 1.8, 5.0)], 7.0, roof=('mansard', 3.0, 7.5), rmat='slate', corn=(.8, .5)); walls(m, rect(-k, y, k, y + 76), 11, 21, 'lime'); hip(m, -k, y, k, y + 76, 21, 10, over=.4)
    if l < 2: [openings(m, a, b, 14.6, 'arched', 9, 1.8, 4.6) for a, b in (((k, y), (k, y + 76)), ((-k, y + 76), (-k, y)))]
    cy = y + 76 + 28; w = 28.0; P = rect(-w, cy - w, w, cy + w); palace(m, P, 27.0, [(3.0, 'arched', 2.4, 7.0), (17.0, 'arched', 2.2, 6.0)], 8.0, 0, roof=('flat',), courses_=(14.0,), balus=1.4, corn=(1.5, 1.1), pier=[(1.0, 13.4, 1.3, .4, 'pilaster'), (15.0, 25.6, 1.2, .4, 'pilaster')])
    if l < 3: portico(m, (9, cy + w + 3.2), (-9, cy + w + 3.2), 2.0, 13.4, 6, .7, 3.0, 1.8, None, 1); portico(m, (9, cy + w + 2.6), (-9, cy + w + 2.6), 15.6, 26.0, 6, .62, 2.4, 2.0, 5.0, 1, steps=0)
    drum(m, 0, cy, 27.0, 14.6, [(27.0, 'arched', 12, 10.4), (43.0, 'arched', 12, 5.6)], 60.0, 23.0, ribs=12, gold=True); return m.finish()
def drum(m, cx, cy, z0, r, rows, zd, rise, ribs=0, gold=False, cols=None, n=32, lantern=None, mat='lead', tint=.8, top=None, k=.92):
    """A drum of one or two storeys with windows and columns, a dome from zd up, a lantern."""
    l = m.l; prof = [(r + 1.4, z0), (r + 1.4, z0 + 1.6), (r, z0 + 1.7)]
    for z, *_ in rows[1:]: prof += [(r, z - 1.6), (r + 1.5, z - 1.0), (r + 1.5, z - .3), (r * .97, z - .2)]
    prof += [(r * .97, zd - 1.6), (r * 1.06, zd - 1.0), (r * 1.06, zd - .2), (r * .95, zd)]; turned(m, cx, cy, prof if l < 2 else [(r, z0), (r, zd)], n, 'lime', 1.0)
    if l < 2:
        for j, (z, c, cnt, h) in enumerate(rows):
            for i in range(cnt):
                a = TAU * (i + .5) / cnt; e = (math.cos(a), math.sin(a)); d = (-e[1], e[0]); w = min(SIZE[c][0] * 1.15, TAU * r / cnt * .5); m.cell((cx + e[0] * (r + .12) - d[0] * w / 2, cy + e[1] * (r + .12) - d[1] * w / 2, z + 2.0), (*d, 0), (0, 0, 1), w, h - 2, c); b = a + TAU / cnt / 2
                if j == 0 or cols: [m.pole((cx + math.cos(b + q) * (r + .9), cy + math.sin(b + q) * (r + .9), z + 1.6), (cx + math.cos(b + q) * (r + .9), cy + math.sin(b + q) * (r + .9), z + h + 1.6), .55, .48, 8 if l == 0 else 4, 'smooth', 1.04, cap=False) for q in (-.045, .045)]
    D = [(r * .95 * math.cos(math.pi / 2 * t) ** k if t < 1 else 0, zd + rise * math.sin(math.pi / 2 * t)) for t in [0, .12, .25, .38, .5, .62, .74, .86]]; turned(m, cx, cy, D, n, mat, tint)
    if l < 2 and ribs:
        for i in range(ribs):
            a = TAU * i / ribs; e = (math.cos(a), math.sin(a)); d = (-e[1], e[0]); w0 = r * .075
            for (r0, za), (r1, zb) in zip(D, D[1:]): q = [(cx + e[0] * (r0 + .28) - d[0] * w0 * (r0 / r + .2), cy + e[1] * (r0 + .28) - d[1] * w0 * (r0 / r + .2), za + .15), (cx + e[0] * (r0 + .28) + d[0] * w0 * (r0 / r + .2), cy + e[1] * (r0 + .28) + d[1] * w0 * (r0 / r + .2), za + .15), (cx + e[0] * (r1 + .28) + d[0] * w0 * (r1 / r + .2), cy + e[1] * (r1 + .28) + d[1] * w0 * (r1 / r + .2), zb + .15), (cx + e[0] * (r1 + .28) - d[0] * w0 * (r1 / r + .2), cy + e[1] * (r1 + .28) - d[1] * w0 * (r1 / r + .2), zb + .15)]; m.poly(q, 'flat' if gold else 'smooth', GOLD if gold else 1.0)
    zl = D[-1][1]; rl = D[-1][0] * .92; t = (top or zd + rise * 2.05) - zl; turned(m, cx, cy, [(rl, zl - .2), (rl * .82, zl + t * .04), (rl * .82, zl + t * .34), (rl, zl + t * .36), (rl * .6, zl + t * .48), (.45, zl + t * .56), (.06, zl + t)], 8, 'flat' if gold else 'smooth', GOLD if gold else 1.0)
def pantheon(l):
    m = Stone(l); f = -55.0; a, b = 16.0, 42.0; yc = 5.0; W = 16.5
    P = [(-W, f + 14), (W, f + 14), (W, yc - W), (b, yc - W), (b, yc + W), (W, yc + W), (W, 55), (-W, 55), (-W, yc + W), (-b, yc + W), (-b, yc - W), (-W, yc - W)]; walls(m, P, -3, 21.0, 'lime', .98); lid(m, P, 21.0, 'lead', .9); entablature(m, P, 19.6, 4.6); walls_band(m, P, 24.3, 1.3, 'baluster') if l < 2 else None; walls(m, outset(P, -.2), 21, 24.2, 'smooth') ; lid(m, outset(P, -.2), 23.6, 'lead', .9)
    if l == 0: [m.band((*add2(p, q, .04), 15.0), (*add2(p, q, .96), 15.0), 1.6, 'frieze', .97, n=(*side(p, q)[1], 0)) for i, (p, q) in edges_(outset(P, .06))]
    portico(m, (-15.2, f + 1.2), (15.2, f + 1.2), 2.4, 19.6, 6, .95, 12.0, 4.6, 7.4, 3, steps=11); m.cell((-2.6, f + 13.9, 2.4), (1, 0, 0), (0, 0, 1), 5.2, 9.4, 'coach') if l < 2 else None
    Q = rect(-14.5, yc - 14.5, 14.5, yc + 14.5); walls(m, Q, 23, 29.5, 'lime'); lid(m, Q, 29.5, 'smooth', .85); cornice(m, Q, 28.6, 1.0, .7, top='smooth')
    z, r = 29.5, 11.6; turned(m, 0, yc, [(r + 4.6, z), (r + 4.6, z + 2.2), (r, z + 2.25), (r, z + 15.0)], 36, 'lime', .97)     # the ring of thirty-two columns
    if l < 3: [m.pole((math.cos(TAU * (i + .5) / 32) * (r + 3.6), yc + math.sin(TAU * (i + .5) / 32) * (r + 3.6), z + 2.2), (math.cos(TAU * (i + .5) / 32) * (r + 3.6), yc + math.sin(TAU * (i + .5) / 32) * (r + 3.6), z + 13.6), .58, .50, (8, 5, 3)[l], 'smooth', 1.05, cap=False) for i in range(32 if l < 2 else 16)]
    turned(m, 0, yc, [(r + 3.0, z + 13.5), (r + 4.3, z + 13.55), (r + 4.4, z + 15.6), (r + 5.0, z + 15.8), (r + 5.0, z + 16.4), (r, z + 16.5), (r, z + 24.0), (r + .9, z + 24.4), (r + .9, z + 25.0), (r - .4, z + 25.2)], 36, 'smooth', 1.0, keep=l == 2)
    if l < 2: [m.cell((math.cos(a) * (r + .1) + math.sin(a) * 1.0, yc + math.sin(a) * (r + .1) - math.cos(a) * 1.0, z + 17.6), (-math.sin(a), math.cos(a), 0), (0, 0, 1), 2.0, 5.2, 'arched') for a in [TAU * (i + .5) / 16 for i in range(16)]]
    zd = z + 25.2; turned(m, 0, yc, bowl(r - .4, zd, 12.4, 7, 2.6, .94), 32, 'lead', .8); turned(m, 0, yc, [(3.2, zd + 12.3), (3.2, zd + 13), (2.2, zd + 13.1), (2.2, zd + 17.6), (2.7, zd + 18), (1.9, zd + 20.0), (.5, zd + 21.2), (.1, zd + 24)], 12, 'smooth', 1.0); return m.finish()
def opera(l):
    m = Stone(l); f = -77.0; W = 35.0; rows = [(1.0, 'arch', 3.2, 6.6)]
    # the front: seven arches, the loggia with pairs of columns, the attic with gilded groups at its ends
    P = rect(-W, f, W, f + 22); walls(m, P, -3, 26.0, 'lime', 1.0); lid(m, P, 26.0, 'lead', (.62, .92, .80)); cornice(m, P, 19.4, 1.4, 1.1, top='smooth'); cornice(m, P, 25.0, 1.4, 1.0, top='smooth')
    if l < 2:
        openings(m, (-23, f), (23, f), .6, 'arch', 7, 4.0, 6.8); m.poly([(-23, f - .03, 8.6), (23, f - .03, 8.6), (23, f - .03, 18.8), (-23, f - .03, 18.8)], 'smooth', .55); openings(m, (-23, f), (23, f), 9.0, 'great', 7, 3.6, 7.4); [columns(m, (-23 + 46 * i / 7 - .95, f - 1.2), (-23 + 46 * i / 7 + .95, f - 1.2), 2, 8.6, 18.8, .5) for i in range(8)]; m.box(-25, f - 2.0, 7.8, 25, f, 8.6, 'smooth', 1.0, bottom=True); m.box(-25, f - 2.0, 18.8, 25, f, 19.8, 'smooth', 1.0, bottom=True); m.band((-25, f - 2.02, 8.6), (25, f - 2.02, 8.6), 1.1, 'baluster'); m.band((-W, f - .1, 21.0), (W, f - .1, 21.0), 3.4, 'frieze', (.98, .92, .72), u=30); m.band((-W, f - .4, 19.0), (W, f - .4, 19.0), 1.0, 'frieze', (1, .85, .5))
        for sx in (-1, 1): x = sx * 29; m.box(x - 5.6, f - 1.6, -3, x + 5.6, f, 20.6, 'lime', 1.0); m.cell((x - 2.2, f - 1.75, 9.0), (1, 0, 0), (0, 0, 1), 4.4, 8.0, 'gable'); m.cell((x - 2.0, f - 1.75, .6), (1, 0, 0), (0, 0, 1), 4.0, 6.8, 'arch'); [figure(m, x + d, f - .4, 26.4, h, GOLD, 'flat') for d, h in ((-1.6, 5.0), (0, 7.4), (1.6, 5.0))]; [figure(m, sx * u, f - 2.4, .8, 3.6) for u in (9.8, 16.4, 25.0)]
        stairs(m, (-30, f - 2), (30, f - 2), .7, 5)
    elif l == 2: dark(m, (-W, f), (W, f), 1, 7, .55); dark(m, (-W, f), (W, f), 9, 18, .5)
    K = dict(rows=[(1.6, 'sash3', 1.5, 3.2), (8.6, 'gable', 1.9, 4.2), (15.0, 'small', 1.4, 1.9)], pitch=4.8, base=7.6, corn=(1.2, .9), balus=1.1)
    palace(m, rect(-28, f + 22, 28, 30), 21.0, skip=(0,), roof=('flat',), **K); palace(m, rect(-28, 46, 28, 77), 20.0, roof=('mansard', 4.0, 3.0), rmat='zinc', **K)
    for sx in (-1, 1): x = sx * 38.0; turned(m, x, -8, [(11.5, -3), (11.5, 16.5), (12.4, 17), (12.4, 17.8), (11, 18)], 24, 'lime', 1.0); turned(m, x, -8, bowl(11.0, 18.0, 7.5, 5, 1.5), 24, 'lead', (.58, .92, .78)); m.box(min(sx * 28, x), -14, -3, max(sx * 28, x), -2, 17.5, 'lime', 1.0); [m.cell((x + math.cos(a) * 11.6 + math.sin(a) * 1.0, -8 + math.sin(a) * 11.6 - math.cos(a) * 1.0, 8.0), (-math.sin(a), math.cos(a), 0), (0, 0, 1), 2.0, 5.4, 'arched') for a in [TAU * i / 14 for i in range(14)] if math.cos(a) * sx > -.4] if l < 2 else None
    turned(m, 0, -24, [(17.5, 21), (17.5, 30.5), (18.4, 31), (18.4, 32), (17, 32.2)], 32, 'lime', .97); turned(m, 0, -24, bowl(17.0, 32.2, 10.0, 6, 3.4, 1.0), 32, 'lead', (.52, .86, .72)); turned(m, 0, -24, [(3.6, 42), (3.6, 44.4), (4.2, 44.7), (2.2, 47.4), (.3, 49)], 12, 'flat', GOLD)     # over the hall
    if l < 2: [m.cell((math.cos(a) * 17.6 + math.sin(a) * .9, -24 + math.sin(a) * 17.6 - math.cos(a) * .9, 24.5), (-math.sin(a), math.cos(a), 0), (0, 0, 1), 1.8, 1.9, 'oeil') for a in [TAU * i / 20 for i in range(20)]]
    S = rect(-26, 0, 26, 46); walls(m, S, 20, 44.0, 'lime', .97); cornice(m, S, 43.0, 1.3, .9, top='smooth'); x0, x1 = -26.5, 26.5                                                                                                                        # the stage house with its gable to the front
    m.poly([(x0, 0, 44), (x1, 0, 44), (0, 0, 55)], 'lime', .97); m.poly([(x1, 46, 44), (x0, 46, 44), (0, 46, 55)], 'lime', .95); g = (.55, .86, .74); m.poly([(x1 + .4, -.5, 44), (x1 + .4, 46.5, 44), (0, 46.5, 55.3), (0, -.5, 55.3)], 'lead', g); m.poly([(x0 - .4, 46.5, 44), (x0 - .4, -.5, 44), (0, -.5, 55.3), (0, 46.5, 55.3)], 'lead', g)
    if l < 2: [(figure(m, 0, .2, 55, 7.0, (.3, .42, .36), 'flat'), [figure(m, x, .2, 44.6, 5.0, (.3, .42, .36), 'flat') for x in (-25, 25)])]; openings(m, (26, 0), (26, 46), 30, 'arched', 6, 2.0, 5.0); openings(m, (-26, 46), (-26, 0), 30, 'arched', 6, 2.0, 5.0)
    return m.finish()
def madeleine(l):
    m = Stone(l); a, b = 21.0, 53.0; z0, z1 = 4.0, 22.6; P = rect(-a, -b, a, b); m.box(-a - .6, -b - .6, -3, a + .6, b + .6, z0, 'lime', .92); C = rect(-14.6, -b + 9.5, 14.6, b - 7); walls(m, C, z0, z1, 'lime', .92)
    if l < 3:
        r = .98; [columns(m, p, q, n, z0, z1, r, mat='flutes') for p, q, n in (((-a + 1.4, -b + 1.4), (a - 1.4, -b + 1.4), 8), ((-a + 1.4, b - 1.4), (a - 1.4, b - 1.4), 8), ((-a + 1.4, -b + 7.3), (-a + 1.4, b - 7.3), 16), ((a - 1.4, -b + 7.3), (a - 1.4, b - 7.3), 16))]; columns(m, (-a + 7, -b + 7), (a - 7, -b + 7), 6, z0, z1, r, mat='flutes') if l == 0 else None
        if l < 2: [m.cell((s * 14.75, -b + 16 + 6.1 * i + (0 if s > 0 else 1.6), 8.0), (0, s, 0), (0, 0, 1), 1.6, 4.4, 'niche') for s in (-1, 1) for i in range(13)]; m.cell((-3.0, -b + 9.3, z0), (1, 0, 0), (0, 0, 1), 6.0, 12.0, 'coach')
    else: walls(m, P, z0, z1, 'lime', .60)
    lid(m, P, z1, 'smooth', .5); m.poly([(-a, -b, z1), (-a, b, z1), (a, b, z1), (a, -b, z1)], 'smooth', .45) if l < 2 else None; entablature(m, P, z1, 4.0); [pediment(m, p, q, z1 + 4.0, 6.0, b + .1) for p, q in (((-a, -b), (a, -b)), ((a, b), (-a, b)))]; stairs(m, (-a, -b - .6), (a, -b - .6), z0, 24, .36); stairs(m, (a, b + .6), (-a, b + .6), z0, 24, .36); return m.finish()
def grandpalais(l):
    """The front looks east (-y) on the avenue Alexandre III; the great nave of glass runs along it, a second hall goes back to the west."""
    m = Stone(l); f = -60.0; L = 120.0; H = 18.5; K = dict(corn=(1.4, 1.1), balus=1.2)
    P = rect(-L, f, L, f + 16); walls(m, P, -3, H, 'lime'); lid(m, P, H, 'zinc'); entablature(m, P, 15.2, 3.4)
    if l < 3:
        for sx in (-1, 1): columns(m, (sx * 20, f - 2.4), (sx * (L - 16), f - 2.4), 18, 2.6, 15.2, .58) if l < 2 else None; m.box(min(sx * 18, sx * (L - 14)), f - 3.4, 15.2, max(sx * 18, sx * (L - 14)), f, 18.4, 'smooth', 1.0, bottom=True); m.box(min(sx * 18, sx * (L - 14)), f - 3.4, -3, max(sx * 18, sx * (L - 14)), f, 2.6, 'lime', 1.0); m.band((sx * 62 - 44, f - .06, 10.6), (sx * 62 + 44, f - .06, 10.6), 3.2, 'frieze', (1, .9, .7), u=70) if l < 2 else dark(m, (sx * 62 - 44, f - 2), (sx * 62 + 44, f - 2), 3, 15, .5); [m.box(sx * (L - 7) - 7, f - 4, -3, sx * (L - 7) + 7, f + 4, 21.0, 'lime', 1.0), figure(m, sx * (L - 7), f - 2, 21, 5.0, (.3, .42, .36), 'flat')]; openings(m, (sx * 62 - 44, f), (sx * 62 + 44, f), 3.2, 'sash3', 17, 2.2, 5.4)
        m.box(-18, f - 6, -3, 18, f, 21.5, 'lime', 1.0); m.band((-18, f - 6.1, 18.3), (18, f - 6.1, 18.3), 2.2, 'frieze'); [m.cell((x - 3.4, f - 6.15, 2.4), (1, 0, 0), (0, 0, 1), 6.8, 12.4, 'arch') for x in (-10.4, 0, 10.4)] if l < 2 else dark(m, (-18, f - 6), (18, f - 6), 2, 14, .6); [columns(m, (x - .9, f - 7.4), (x + .9, f - 7.4), 2, 2.4, 16.4, .66) for x in (-16, -5.2, 5.2, 16)]; m.box(-18, f - 8.2, 16.4, 18, f - 6, 18.2, 'smooth', 1.0, bottom=True); cornice(m, rect(-18, f - 6, 18, f), 20.6, 1.4, 1.0, top='smooth'); stairs(m, (-18, f - 8.4), (18, f - 8.4), 2.4, 8); [figure(m, x, f - 7.2, 18.4, 4.4) for x in (-15, 15)] if l < 2 else None
    G = (.92, 1.0, .98); m0 = f + 16; barrel(m, -98, 98, m0, m0 + 46, 14, 22.0, 'panes', 14, G); s = Stone(l); barrel(s, -26, 60, -23, 23, 14, 22.0, 'panes', 14, G, ends=(1, 0)); m.put(s, math.pi / 2, (0, m0 + 23, 0))      # nave and the arm across it
    turned(m, 0, m0 + 23, [(23.6, 27.5), (24.0, 31.0), (24.0, 32.0), (21.5, 36.0), (16.0, 40.0), (8.0, 42.6), (4.4, 43.2), (4.4, 45.5), (2.0, 47.4), (.2, 48), (.12, 60)], 32, 'panes', G); [turned(m, 0, m0 + 23, [(24.2, 31.0), (24.6, 31.4), (24.2, 32)], 32, 'plate', (.35, .42, .38))] if l < 2 else None
    walls(m, rect(-L, m0, L, m0 + 48), -3, 14.2, 'lime'); lid(m, rect(-L, m0, L, m0 + 48), 14.1, 'zinc', .8); openings(m, (L, m0), (L, m0 + 48), 3, 'great', 7, 4.2, 8.6); openings(m, (-L, m0 + 48), (-L, m0), 3, 'great', 7, 4.2, 8.6); [openings(m, (a, m0 + 48), (b, m0 + 48), 3, 'great', 13, 4.2, 8.6) for a, b in ((L, 34), (-34, -L))]
    palace(m, rect(-32, m0 + 48, 32, m0 + 104), 17, [(2.6, 'arched', 2.4, 6.0), (10.4, 'sash3', 1.6, 3.2)], 6.0, roof=('flat',), **K); y = m0 + 104; Q = rect(-52, y, 52, y + 20); palace(m, Q, H, [(2.6, 'sash3', 2.0, 5.0), (10.0, 'arched', 2.2, 5.0)], 6.2, roof=('flat',), **K)     # towards the avenue d'Antin: the Palais de la Decouverte of 1937
    turned(m, 0, y - 10, [(15, 17), (15, 22), (15.8, 22.4), (13.5, 27.5), (8, 31), (2, 32.6), (.2, 34)], 24, 'lead', .9); portico(m, (15, y + 22), (-15, y + 22), 2.6, 15.2, 8, .62, 2.0, 3.2, None, 1); return m.finish()
def petitpalais(l):
    m = Stone(l); f = -40; P = [(-62, f), (62, f), (62, 6), (34, 40), (-34, 40), (-62, 6)]; walls(m, P, -3, 15, 'lime'); entablature(m, P, 12.2, 2.9); lid(m, P, 15.0, 'zinc', .9); walls_band(m, P, 15.2, 1.2, 'baluster') if l < 2 else None
    if l < 3:
        for sx in (-1, 1): columns(m, (sx * 15, f - 2.0), (sx * 48, f - 2.0), 8, 3.0, 12.2, .52, order='ring'); m.box(min(sx * 13, sx * 50), f - 3, 12.2, max(sx * 13, sx * 50), f, 15.0, 'smooth', 1.0, bottom=True); m.box(min(sx * 13, sx * 50), f - 3, -3, max(sx * 13, sx * 50), f, 3.0, 'lime', 1.0); openings(m, (sx * 31.5 - 17, f), (sx * 31.5 + 17, f), 3.6, 'arched', 7, 2.6, 7.4); x = sx * 56; m.box(x - 6.5, f - 4.0, -3, x + 6.5, f + 6, 17.5, 'lime', 1.0); m.cell((x - 2.2, f - 4.1, 4), (1, 0, 0), (0, 0, 1), 4.4, 8.6, 'arched') if l < 2 else None; mansard(m, rect(x - 6.5, f - 4, x + 6.5, f + 6), 17.5, 5.0, 4.0, 'slate')
        m.box(-12, f - 4, -3, 12, f + 8, 18.5, 'lime', 1.0); m.cell((-7.0, f - 4.15, 2.8), (1, 0, 0), (0, 0, 1), 14.0, 14.4, 'great') if l < 2 else dark(m, (-12, f - 4), (12, f - 4), 3, 15, .6); stairs(m, (-9, f - 4), (9, f - 4), 3.0, 14); cornice(m, rect(-12, f - 4, 12, f + 8), 17.4, 1.2, .9, top='smooth')
    openings(m, (62, f), (62, 6), 4, 'arched', 8, 2.4, 6.6); openings(m, (-62, 6), (-62, f), 4, 'arched', 8, 2.4, 6.6); [m.box(x0, y0, 14.9, x1, y1, 17.2, 'panes', (.9, 1, .97)) for x0, y0, x1, y1 in ((-50, -30, -20, -20), (20, -30, 50, -20), (-48, -14, -38, 2), (38, -14, 48, 2), (-24, 28, 24, 36))]; [m.poly([(18 * math.cos(a), 2 + 16 * math.sin(a), 15.12) for a in [math.pi * i / 10 for i in range(11)]], 'turf', .8)]; turned(m, 0, f + 4, [(10.5, 18), (10.8, 21), (10.2, 24), (8.4, 28), (5.4, 31), (2.4, 32.4), (2.0, 34), (.3, 37)], 24, 'slate', 1.0); return m.finish()

def shed_(m, x0, x1, y0, y1, z, rise, glass=.35, tint=(.95, 1.0, .98), n=2):
    """A station's hall: gabled roofs of zinc side by side along y, each with a strip of glass at its ridge."""
    w = (x1 - x0) / n
    for i in range(n):
        a, b = x0 + w * i, x0 + w * (i + 1); c = (a + b) / 2; g = w / 2 * glass; zg = z + rise * (1 - glass)
        for s, e in ((1, b), (-1, a)): q = [(e, y0, z), (e, y1, z), (c + s * g, y1, zg), (c + s * g, y0, zg)]; m.poly(q if s > 0 else q[::-1], 'zinc', .85); q = [(c + s * g, y0, zg), (c + s * g, y1, zg), (c, y1, z + rise), (c, y0, z + rise)]; m.poly(q if s > 0 else q[::-1], 'panes', tint)
        for y, s in ((y0, 1), (y1, -1)): m.poly([(a, y, z), (b, y, z), (c, y, z + rise)][::s], 'panes', dim_(tint, .8))
def garedunord(l):
    m = Stone(l); f = -118.0; m0 = f + 14; H = 15.0; P = rect(-90, f, 90, m0); F = lambda u, d, z: (u - 26, f - 3 + d, z)
    palace(m, P, H, [(1.4, 'great', 3.6, 9.6)], 6.4, 0, roof=('flat',), corn=(1.3, 1.0), pier=(.4, 13.6, 1.1, .4, 'pilaster'))
    for sx in (-1, 1): Q = rect(sx * 82 - 9, f - 4, sx * 82 + 9, m0 + 2); palace(m, Q, 20.0, [(1.4, 'great', 4.0, 10.0), (14.4, 'sash3', 1.6, 3.0)], 6.0, roof=('flat',), corn=(1.4, 1.0)); [m.poly(q, 'zinc', .9) for q in ()]; pediment(m, (sx * 82 - 9, f - 4), (sx * 82 + 9, f - 4), 20.4, 4.2, 20)
    # the middle: one great arch between two small ones under a gable, with the statues of cities
    C = [(-27, f - 3), (27, f - 3), (27, m0 + 4), (-27, m0 + 4)]; walls(m, C, -3, 22.0, 'lime', 1.0); m.poly([(-27, f - 3, 22.0), (27, f - 3, 22.0), (12, f - 3, 32.5), (-12, f - 3, 32.5)], 'lime', 1.0); m.poly([(27, m0 + 4, 22), (-27, m0 + 4, 22), (-12, m0 + 4, 32.5), (12, m0 + 4, 32.5)], 'lime', .95); [m.poly(q, 'zinc', .95) for q in ([(27.6, f - 3.6, 22), (27.6, m0 + 4, 22), (12, m0 + 4, 32.9), (12, f - 3.6, 32.9)], [(12, f - 3.6, 32.9), (12, m0 + 4, 32.9), (-12, m0 + 4, 32.9), (-12, f - 3.6, 32.9)], [(-12, f - 3.6, 32.9), (-12, m0 + 4, 32.9), (-27.6, m0 + 4, 22), (-27.6, f - 3.6, 22)])]
    if l < 2:
        m.cell((-9.5, f - 3.2, .4), (1, 0, 0), (0, 0, 1), 19.0, 26.0, 'great'); [m.cell((sx * 18.4 - 4.2, f - 3.2, .4), (1, 0, 0), (0, 0, 1), 8.4, 16.6, 'great') for sx in (-1, 1)]; [m.box(x - 1.5, f - 4.6, -3, x + 1.5, f - 3, 19.0, 'smooth', 1.0) for x in (-25.4, -11.6, 11.6, 25.4)]; [figure(m, x, f - 4, z, 5.0) for x, z in ((-25.4, 22.6), (-13, 32.9), (0, 33.6), (13, 32.9), (25.4, 22.6))]; [figure(m, x, f - 4.2, 13.2, 4.4) for x in (-60, -51, -42, 42, 51, 60)]
    else: m.poly([(-9, f - 3.1, 1), (9, f - 3.1, 1), (9, f - 3.1, 19), (0, f - 3.1, 26), (-9, f - 3.1, 19)], 'flat', .10)
    walls(m, rect(-90, m0, 90, 118), -3, 11.5, 'lime', .9, skip=(0, 2)); [openings(m, a, b, 2.0, 'arched', 28, 2.8, 6.4) for a, b in (((90, m0), (90, 118)), ((-90, 118), (-90, m0)))]; shed_(m, -36, 36, m0, 118, 14.0, 14.0, .4, n=1); [shed_(m, *x, m0, 118, 11.5, 7.0, .35, n=1) for x in ((-90, -63), (-63, -36), (36, 63), (63, 90))]
    for x in (-36, 36): [m.poly([(x, m0, 8), (x, 118, 8), (x, 118, 14), (x, m0, 14)][::s], 'panes', .8) for s in (1, -1)]
    lid(m, rect(-90, m0, 90, 118), .9, 'setts', .7) if l < 2 else None; return m.finish()
def garedelest(l):
    """Two halves alike since 1931: the old one to the west, its twin to the east, a court of lower wings between them."""
    m = Stone(l); f = -92.0; K = dict(rows=[(1.0, 'arch', 3.0, 5.4), (7.2, 'arched', 2.0, 4.2), (12.4, 'sash3', 1.4, 2.4)], pitch=4.8, courses_=(6.6,), corn=(1.2, .9), balus=1.0, roof=('mansard', 4.0, 3.0))
    palace(m, rect(-90, f + 8, 90, f + 24), 16.0, **K)
    for c in (-58.0, 58.0):
        [palace(m, rect(c + s * 25 - 7, f, c + s * 25 + 7, f + 24), 18.5, **K) for s in (-1, 1)]; y = f + 4; x0, x1 = c - 18, c + 18; walls(m, rect(x0, y, x1, f + 26), -3, 19, 'lime'); [m.poly([(x0, yy, 19), (x1, yy, 19), (c, yy, 29.5)][::s], 'lime', 1.0) for yy, s in ((y, 1), (f + 26, -1))]; [m.poly(q, 'zinc', .95) for q in ([(x1 + .5, y - .6, 18.7), (x1 + .5, f + 26, 18.7), (c, f + 26, 30), (c, y - .6, 30)], [(x0 - .5, f + 26, 18.7), (x0 - .5, y - .6, 18.7), (c, y - .6, 30), (c, f + 26, 30)])]
        if l < 2: m.cell((c - 9.0, y - .12, 8.0), (1, 0, 0), (0, 0, 1), 18.0, 17.0, 'great'); [m.cell((c - 14.2 + 5.7 * i, y - .1, .6), (1, 0, 0), (0, 0, 1), 4.6, 6.6, 'arch') for i in range(5)]; m.cell((c - 1.5, y - .3, 24.4), (1, 0, 0), (0, 0, 1), 3.0, 3.0, 'clock'); figure(m, c, y + .4, 29.8, 4.6)
        else: m.poly([(c - 8.5, y - .1, 9), (c + 8.5, y - .1, 9), (c + 7, y - .1, 19), (c, y - .1, 24), (c - 7, y - .1, 19)], 'flat', .11)
    walls(m, rect(-90, f + 24, 90, 92), -3, 9.0, 'lime', .9); [openings(m, a, b, 1.8, 'arched', 24, 2.6, 5.6) for a, b in (((90, f + 24), (90, 92)), ((-90, 92), (-90, f + 24)))]; shed_(m, -90, 90, f + 24, 92, 9.0, 6.0, .4, n=6); return m.finish()
def garedelyon(l):
    m = Stone(l); f = -98.0; K = dict(rows=[(8.0, ['gable', 'bow'], 1.9, 4.2), (13.4, 'sash3', 1.5, 2.6)], pitch=6.2, corn=(1.4, 1.1), balus=1.1, courses_=(7.4,), roof=('mansard', 6.0, 3.4), dorm=('dormer', 1.7, 2.6, 1.0, .3)); P = rect(-50, f, 50, f + 22); palace(m, P, 18.0, **K); palace(m, rect(-50, f + 22, -32, f + 120), 16.0, **{**K, 'balus': 0})
    if l < 2: openings(m, (-50, f), (50, f), .5, 'great', 14, 5.2, 6.8); [m.box(-50 + 100 * i / 14 - .5, f - .5, -3, -50 + 100 * i / 14 + .5, f, 17, 'smooth', 1.0) for i in range(15)]
    else: dark(m, (-50, f), (50, f), 1, 6.5, .6)
    x, y, w = 45.4, f + 2, 4.6; Q = rect(x - w, y - w, x + w, y + w); walls(m, Q, -3, 53, 'lime', 1.0); cornice(m, Q, 52, 1.8, 1.6, top='smooth'); [cornice(m, Q, z, .8, .6, top='smooth') for z in (22, 40)]     # the clock tower, 67 m
    if l < 2: [m.cell((*add2(a, b, .5 - 3.2 / 9.2), 42.4)[:2] + (42.4,), (*side(a, b)[0], 0), (0, 0, 1), 6.4, 6.4, 'clock') if 0 else m.cell((a[0] + side(a, b)[0][0] * 1.0 + side(a, b)[1][0] * .2, a[1] + side(a, b)[0][1] * 1.0 + side(a, b)[1][1] * .2, 43.2), (*side(a, b)[0], 0), (0, 0, 1), 7.2, 7.2, 'clock') for i, (a, b) in edges_(Q)]; [openings(m, a, b, z, 'arched', 1, 2.0, 8.0) for i, (a, b) in edges_(Q) for z in (10, 27)]
    pavilion_top(m, rect(x - w, y - w, x + w, y + w), 53.6, 9.0, 3.4); turned(m, x, y, [(1.3, 62), (1.3, 64), (.1, 67.5)], 8, 'zinc')
    walls(m, rect(-32, f + 22, 58, 98), -3, 10, 'lime', .9, skip=(0,)); openings(m, (58, f + 22), (58, 98), 2, 'arched', 28, 2.8, 6.0); shed_(m, -32, 58, f + 22, 98, 10, 11.0, .4, n=2); return m.finish()
def pavilion_top(m, P, z, rise, back, mat='slate', n=3):
    f = lambda t: back * (1 - math.sqrt(max(0, 1 - t ** 2.2))); T = [i / n for i in range(n + 1)] if m.l < 2 else [0, 1]
    for t0, t1 in zip(T, T[1:]): A, B = outset(P, -f(t0)), outset(P, -f(t1)); [m.poly([(*A[i], z + rise * t0), (*A[(i + 1) % len(A)], z + rise * t0), (*B[(i + 1) % len(A)], z + rise * t1), (*B[i], z + rise * t1)], mat, 1.0) for i in range(len(A))]
    lid(m, B, z + rise, 'lead')
def saintlazare(l):
    m = Stone(l); f = -100.0; K = dict(rows=[(1.0, 'arch', 3.0, 5.0), (7.2, 'bow', 1.9, 3.8), (12.0, 'sash3', 1.5, 2.6)], pitch=4.6, courses_=(6.6,), corn=(1.2, .9), balus=1.0, dorm=('dormer', 1.7, 2.6, 1.0, .3)); palace(m, rect(-95, f, 95, f + 20), 16.0, roof=('mansard', 5.0, 3.0), **K)
    [pavilion(m, rect(c - 13, f - 2.5, c + 13, f + 22), 20.0, [*K['rows'], (16.2, 'small', 1.5, 1.9)], 8.0, 5.0, pitch=5.0) for c in (-82, 0, 82)]; walls(m, rect(-95, f + 20, 95, 100), -3, 9.5, 'lime', .85); openings(m, (95, f + 20), (95, 100), 2, 'arched', 24, 2.6, 5.4); openings(m, (-95, 100), (-95, f + 20), 2, 'arched', 24, 2.6, 5.4); shed_(m, -95, 95, f + 20, 100, 9.5, 7.0, .45, n=5); return m.finish()
def orsay(l):
    """On the quay, which is the front (-y): seven great arches between two pavilions with clocks, and the vault of glass behind them."""
    m = Stone(l); f = -37.5; L = 94.0; K = dict(corn=(1.5, 1.1), balus=1.2); P = rect(-L + 22, f, L - 30, f + 20); walls(m, P, -3, 21.0, 'lime'); lid(m, P, 21, 'zinc'); cornice(m, P, 20.0, 1.6, 1.2, top='smooth')
    if l < 2: openings(m, P[0], P[1], 1.2, 'great', 7, 11.5, 17.6, margin=2); [m.box(P[0][0] + 2 + (P[1][0] - P[0][0] - 4) * i / 7 - 1.4, f - 1.2, -3, P[0][0] + 2 + (P[1][0] - P[0][0] - 4) * i / 7 + 1.4, f, 19.8, 'smooth', 1.0) for i in range(8)]; walls_band(m, outset(P, .5), 21.4, 1.4, 'baluster', skip=(1, 3)); [figure(m, P[0][0] + (P[1][0] - P[0][0]) * t, f - .4, 21.5, 6.0) for t in (.12, .5, .88)]
    else: dark(m, P[0], P[1], 2, 17, .7)
    for x0, x1 in ((-L, -L + 22), (L - 30, L - 8)):
        Q = rect(x0, f - 1.5, x1, f + 24); pavilion(m, Q, 25.0, [(2, 'arched', 3.0, 8.0), (13.0, 'gable', 2.2, 4.4)], 9.0, 6.0, pitch=7.0); c = (x0 + x1) / 2
        if l < 2: m.box(c - 5.2, f - 2.2, 17.5, c + 5.2, f, 27.5, 'lime', 1.0); m.cell((c - 4.2, f - 2.35, 18.6), (1, 0, 0), (0, 0, 1), 8.4, 8.4, 'clock')
    pts = 16; barrel(m, -L + 14, L - 14, f + 18, f + 60, 14, 18.0, 'panes', 14, (.9, .95, .93), ends=(1, 1)); walls(m, rect(-L, f + 20, L, 37.5), -3, 14.5, 'lime', .95); lid(m, rect(-L, f + 60, L, 37.5), 14.4, 'zinc'); [mansard(m, rect(-L, y0, L, y1), 14.4, 5.0, 3.0, 'slate') for y0, y1 in ((f + 60, 37.5),)]; openings(m, (L, f + 24), (L, 37.5), 2, 'arched', 9, 2.6, 6.0)
    palace(m, rect(L - 30, f + 24, L, 37.5), 24.0, [(1.4, 'arched', 2.2, 4.6), (7.6, 'gable', 1.9, 3.8), (12.6, 'sash3', 1.5, 2.9), (16.8, 'sash3', 1.5, 2.9), (20.4, 'small', 1.4, 1.8)], 4.8, roof=('mansard', 6.0, 3.0), dorm=('dormer', 1.7, 2.6, 1.0, .3), **K); openings(m, (L, 37.5), (-L, 37.5), 2, 'arched', 28, 2.6, 6.0); return m.finish()      # the hotel at the west end
def montparnasse(l):
    m = Stone(l); f = -70.0; K = dict(rows=[(1.0, 'arch', 3.0, 5.2), (7.4, 'arched', 2.0, 4.0), (12.4, 'small', 1.3, 1.6)], pitch=4.8, courses_=(6.8,), corn=(1.1, .8), roof=('mansard', 3.4, 3.0)); [palace(m, rect(c - 11, f, c + 11, f + 60), 15.0, **K) for c in (-37, 37)]; palace(m, rect(-26, f + 4, 26, f + 14), 14.0, rows=[(1.0, 'arch', 3.4, 5.6)], pitch=5.2, corn=(1.0, .8), roof=('flat',))
    for c in (-12.5, 12.5): m.poly([(c - 12.5, f + 9, 13), (c + 12.5, f + 9, 13), (c, f + 9, 24)], 'lime'); m.cell((c - 7.5, f + 8.9, 13.6), (1, 0, 0), (0, 0, 1), 15, 8.6, 'great') if l < 2 else None
    walls(m, rect(-48, f + 14, 48, 70), -3, 9, 'lime', .9); shed_(m, -25, 25, f + 9, 70, 13, 10.5, .4, n=2); lid(m, rect(-48, f + 14, 48, 70), 9, 'zinc'); return m.finish()

def austerlitz(l):                                                      # the great hall of 1869 between two long wings, the head towards the bridge (-y)
    m = Stone(l); f = -145.0; K = dict(rows=[(1.0, 'arch', 2.8, 5.0), (7.0, 'sash3', 1.6, 3.0), (11.6, 'small', 1.3, 1.6)], pitch=5.0, courses_=(6.6,), corn=(1.1, .8), roof=('mansard', 4.0, 3.2)); [palace(m, rect(*sorted((s * 26, s * 42)), 0, 0)[:0] or rect(min(s * 26, s * 42), f + 12, max(s * 26, s * 42), 120), 14.2, **K) for s in (-1, 1)]; palace(m, rect(-42, f, 42, f + 14), 13.0, **K)
    shed_(m, -26, 26, f + 14, 145, 15.0, 13.0, .4, n=1); [m.poly([(x, f + 14, 13), (x, 145, 13), (x, 145, 15), (x, f + 14, 15)][::s], 'plate', .5) for x, s in ((26, 1), (-26, -1))]; return m.finish()
def hoteldeville(l):
    m = Stone(l); f = -40.0; L = 71.5; rows = [(1.4, 'arched', 1.9, 4.2), (7.6, 'gable', 2.0, 4.6), (13.4, 'sash3', 1.4, 2.0)]; K = dict(pitch=4.7, corn=(1.3, .9), balus=1.1, courses_=(6.6, 12.8), pier=(7.0, 12.6, 1.4, .35, 'niche'), dorm=('dormer2', 2.4, 4.6, 1.0, .1), dpitch=9.4)
    for P, sk in ((rect(-L, f, L, f + 18), ()), (rect(-L, 40 - 18, L, 40), ()), (rect(-L, f + 18, -L + 18, 22), (0, 2)), (rect(L - 18, f + 18, L, 22), (0, 2)), (rect(-24, f + 18, -10, 22), (0, 2)), (rect(10, f + 18, 24, 22), (0, 2))): palace(m, P, 16.6, rows, skip=sk, roof=('mansard', 9.0, 4.6), **K)
    for c in (-28.0, 28.0): pavilion(m, rect(c - 7.5, f - 2.2, c + 7.5, f + 19), 24.0, [(0.6, 'coach', 4.4, 6.0), rows[1], (14.0, 'gable', 2.0, 4.0), (19.4, 'small', 1.5, 2.0)], 13.0, 4.4, pitch=4.8)
    for c in (-L + 8, L - 8): [pavilion(m, rect(c - 9, y - 1.4 * (y < 0), c + 9, y + 18 + 1.4 * (y > 0)), 21.0, rows + [(16.4, 'sash3', 1.4, 2.6)], 11.0, 5.0, pitch=4.8) for y in (f, 22)]
    if l < 3: m.box(-5.4, f - .8, 14, 5.4, f + 2, 24.0, 'lime', 1.0); m.cell((-2.6, f - .95, 16.6), (1, 0, 0), (0, 0, 1), 5.2, 5.2, 'clock') if l < 2 else None; pediment(m, (-5.4, f - .8), (5.4, f - .8), 24.0, 3.0, 2.6, cell=None)
    turned(m, 0, f + 9, [(3.0, 25), (3.0, 30), (3.6, 30.4), (2.4, 32), (2.2, 38), (2.8, 38.5), (1.8, 42), (.7, 44), (.6, 47), (.1, 51)], 8, 'lead', .95, smooth=False); [figure(m, x, f - .2, 17.6, 3.0) for x in range(-66, 67, 9) if abs(abs(x) - 28) > 8 and abs(x) > 6] if l == 0 else None; return m.finish()
def saintsulpice(l):
    m = Stone(l); f = -56.5; W = 28.0; m0 = f + 14
    P = rect(-W, f, W, m0); walls(m, P, -3, 30.0, 'lime'); lid(m, P, 30, 'smooth', .85)
    if l < 3: [(columns(m, (-W + 13, f - 1.6), (W - 13, f - 1.6), 6, z0, z1, r, order='ring'), m.box(-W + 11, f - 2.8, z1, W - 11, f, z1 + 2.4, 'smooth', 1.0, bottom=True)) for z0, z1, r in ((2.0, 12.6, .95), (15.0, 26.6, .85))]; m.poly([(-W + 12, f - .05, 2), (W - 12, f - .05, 2), (W - 12, f - .05, 26), (-W + 12, f - .05, 26)], 'smooth', .42); m.box(-W + 11, f - 2.8, -3, W - 11, f, 2.0, 'lime', .95); [cornice(m, P, z, 1.4, 1.0, top='smooth') for z in (13.2, 28.6)]; walls_band(m, rect(-W + 11, f - 2.4, W - 11, m0), 29.2, 1.3, 'baluster') if l < 2 else None
    for sx, top in ((-1, 73.0), (1, 68.0)):                              # the north tower (left) is finished, the south one never was
        x = sx * (W - 6.5); w = 6.5; y = f + 7; Q = rect(x - w, y - w, x + w, y + w); walls(m, Q, 30, 48, 'lime', 1.0 if sx < 0 else .94); cornice(m, Q, 47, 1.4, 1.0, top='smooth'); lid(m, Q, 48, 'smooth')
        if l < 2: [openings(m, a, b, 32, 'arched', 1, 4.0, 12.5) for i, (a, b) in edges_(Q)]; [openings(m, P[0], P[1], z, 'arched', 1, 3.0, 8.0, margin=0) for z in ()]; [piers(m, a, b, 31, 46.6, 1, 1.4, .4, 'smooth', 'pilaster', margin=1.2) for i, (a, b) in edges_(Q)]
        turned(m, x, y, [(5.6, 48), (5.6, top - 9), (6.3, top - 8), (6.3, top - 7), (5.0, top - 6.8), (5.0, top - (1.5 if sx < 0 else 6))], 16 if sx < 0 else 8, 'lime', 1.0 if sx < 0 else .94); lid(m, ring(x, y, 5.0, 8), top - (1.5 if sx < 0 else 6), 'smooth'); [m.cell((x + math.cos(a) * 5.75 + math.sin(a) * .9, y + math.sin(a) * 5.75 - math.cos(a) * .9, 50.0), (-math.sin(a), math.cos(a), 0), (0, 0, 1), 1.8, 7.0, 'arched') for a in [TAU * i / 8 for i in range(8)]] if l < 2 else None
    nave = [(-28, m0), (28, m0), (28, 34)] + [(28 * math.sin(a), 34 + 20 * math.cos(a)) for a in [math.pi / 2 - math.pi * i / 8 for i in range(1, 8)]] + [(-28, 34)]; walls(m, nave, -3, 14, 'lime', .97); k = 9.5; hi = [(-k, m0), (k, m0), (k, 34)] + [(k * math.sin(a), 34 + k * math.cos(a)) for a in [math.pi / 2 - math.pi * i / 6 for i in range(1, 6)]] + [(-k, 34)]
    lid(m, nave, 14.0, 'zinc', .85); course(m, nave, 13.2, 1.0, .6); walls(m, hi, 14, 28, 'lime'); [m.poly([(*hi[i], 28), (*hi[(i + 1) % len(hi)], 28), *(((0, 34, 38), (0, m0, 38)) if i == 1 else ((0, m0, 38), (0, 34, 38)) if i == len(hi) - 1 else ((0, 34, 38),))], 'slate', 1.0) for i in range(1, len(hi))]
    for sx in (-1, 1): Q = rect(min(0, sx * 28.5), 2, max(0, sx * 28.5), 17); walls(m, Q, -3, 28, 'lime', 1.0, skip=(3,) if sx > 0 else (1,)); X = sx * 28.6; q = [(X, 2, 28), (X, 17, 28), (X, 9.5, 36)]; m.poly(q if sx > 0 else q[::-1], 'lime'); [m.poly(q if s * sx < 0 else q[::-1], 'slate') for s in (-1, 1) for q in ([(0, 9.5 + s * 7.8, 28), (X, 9.5 + s * 7.8, 28), (X, 9.5, 36.3), (0, 9.5, 36.3)],)]; openings(m, *(((28.5, 2), (28.5, 17)) if sx > 0 else ((-28.5, 17), (-28.5, 2))), 16, 'arched', 1, 4, 9)
    if l < 2: [openings(m, a, b, z, 'arched', n, w, h) for a, b, z, n, w, h in (((28, m0), (28, 2), 3, 7, 2.6, 7.5), ((-28, 2), (-28, m0), 3, 7, 2.6, 7.5), ((k, m0), (k, 34), 17.5, 11, 2.6, 7.5), ((-k, 34), (-k, m0), 17.5, 11, 2.6, 7.5), ((28, 17), (28, 34), 3, 3, 2.6, 7.5), ((-28, 34), (-28, 17), 3, 3, 2.6, 7.5))]
    return m.finish()
def shaft(m, x, y, z0, z1, r, tint, mat='smooth', n=16, bands=0): turned(m, x, y, [(r, z0), (r * .98, z0 + (z1 - z0) * .4), (r * .88, z1)], n, mat, tint)
def vendome(l):
    m = Stone(l); g = (.24, .34, .29); m.box(-2.9, -2.9, -2, 2.9, 2.9, 6.6, 'plate', g); m.box(-3.4, -3.4, 6.3, 3.4, 3.4, 7.2, 'plate', g, bottom=True); m.box(-3.6, -3.6, -2, 3.6, 3.6, 1.0, 'lime', .9); turned(m, 0, 0, [(2.4, 7.2), (2.0, 8.6), (1.95, 20), (1.75, 36.0), (2.5, 37.4)], 20, 'plate', g); m.box(-2.6, -2.6, 37.4, 2.6, 2.6, 38.2, 'plate', g, bottom=True)
    if l < 2:                                                           # the band of reliefs that winds up the shaft
        N = 16 if l == 0 else 8; T = 22 if l == 0 else 11
        for i in range(N * T // (1 if l == 0 else 1)): a0, a1 = TAU * i / N, TAU * (i + 1) / N; z = 8.6 + 27.0 * i / (N * T); r = 2.03 - .2 * (z - 8.6) / 27; m.poly([(r * math.cos(a0), r * math.sin(a0), z), (r * math.cos(a1), r * math.sin(a1), z + .06), (r * 1.05 * math.cos(a1), r * 1.05 * math.sin(a1), z + .22), (r * 1.05 * math.cos(a0), r * 1.05 * math.sin(a0), z + .16)], 'plate', dim_(g, 1.5))
    turned(m, 0, 0, [(1.4, 38.2), (1.4, 39.6), (1.0, 40.4), (0, 40.7)], 10, 'plate', g); figure(m, 0, 0, 40.4, 3.9, g, 'plate', 8); return m.finish()
def bastille(l):
    m = Stone(l); g = (.20, .30, .25); turned(m, 0, 0, [(9.0, -2), (9.0, 1.4), (8.8, 1.5)], 24, 'lime', .95); lid(m, ring(0, 0, 8.8, 24 if l < 2 else 8), 1.5, 'smooth'); m.box(-3.6, -3.6, 1.4, 3.6, 3.6, 8.4, 'smooth', 1.0); m.box(-4.0, -4.0, 8.2, 4.0, 4.0, 9.2, 'smooth', 1.0, bottom=True); turned(m, 0, 0, [(2.7, 9.2), (2.05, 10.4), (1.95, 24), (1.75, 40.5), (2.9, 43.4)], 24, 'plate', g); [turned(m, 0, 0, [(2.1, z), (2.25, z + .2), (2.1, z + .5)], 20, 'plate', GOLD) for z in (16.2, 23.0, 29.8)] if l < 2 else None; m.box(-3.0, -3.0, 43.4, 3.0, 3.0, 44.0, 'plate', g, bottom=True)
    if l < 2: walls_band(m, rect(-2.9, -2.9, 2.9, 2.9), 44, 1.1, 'railing')
    turned(m, 0, 0, [(1.1, 44), (1.0, 46.6), (.9, 47.2), (0, 47.8)], 10, 'flat', GOLD); figure(m, 0, 0, 47.0, 4.2, GOLD, 'flat', 8); [m.poly(q, 'flat', GOLD) for s in (-1, 1) for q in ([(0, .2, 49.4), (s * 2.2, .9, 51.6), (s * .8, .5, 48.8)], [(s * .8, .5, 48.8), (s * 2.2, .9, 51.6), (0, .2, 49.4)])] if l < 2 else None; return m.finish()
def obelisk(l):
    m = Stone(l); c = (.95, .66, .56); m.box(-3.6, -3.6, -2, 3.6, 3.6, 1.2, 'lime', .9); m.box(-2.1, -2.1, 1.2, 2.1, 2.1, 8.6, 'smooth', (.85, .66, .6)); m.box(-2.4, -2.4, 4.4, 2.4, 2.4, 5.0, 'smooth', (.85, .66, .6), bottom=True); a, b = 1.21, .77; P = rect(-a, -a, a, a); Q = rect(-b, -b, b, b); [(m.poly([(*P[i], 8.9), (*P[j], 8.9), (*Q[j], 30.2), (*Q[i], 30.2)], 'smooth', c), m.poly([(*Q[i], 30.2), (*Q[j], 30.2), (0, 0, 31.8)], 'smooth', c)) for i, j in ((0, 1), (1, 2), (2, 3), (3, 0))]; lid(m, P, 8.9, 'smooth'); return m.finish()
def saintjacques(l):
    m = Stone(l); w = 5.0; Q = rect(-w, -w, w, w); walls(m, Q, -2, 51, 'lime', .97); lid(m, Q, 51, 'smooth'); [course(m, Q, z, .8, .5) for z in (11, 24, 36, 50)]
    if l < 2: [(openings(m, a, b, 1, 'lancet', 1, 5.4, 9.4), openings(m, a, b, 13, 'lancet1', 2, 1.8, 9), openings(m, a, b, 26, 'lancet1', 2, 1.8, 9), openings(m, a, b, 37.4, 'louvre', 2, 2.5, 11.6)) for i, (a, b) in edges_(Q)]; walls_band(m, outset(Q, .4), 51, 1.8, 'tracery')
    [pinnacle(m, x * 5.0, y * 5.0, -2, 57.0 if (x, y) != (-1, 1) else 53, 2.0, .10) for x in (-1, 1) for y in (-1, 1)]; [pinnacle(m, x * 5.6, y * 5.6, 8, 45, .8, .2) for x in (-1, 1) for y in (-1, 1)] if l == 0 else None; figure(m, -5, 5, 52, 4.0); return m.finish()
def portesaintdenis(l, small=0):
    m = Stone(l); A, B, Z, w, h = (12.3, 2.6, 21.0, 8.0, 15.4) if not small else (8.7, 2.3, 14.4, 5.0, 10.6); P = rect(-A, -B, A, B)
    for s in (-1, 1):
        holed(m, lambda u, d, z: (s * (u - A), s * (-B + d), z), 2 * A, -2, Z, A, w, h, tint=.97, n=12, deep=B); q = [(s * A, -s * B, -2), (s * A, s * B, -2), (s * A, s * B, Z), (s * A, -s * B, Z)]; m.poly(q, 'lime', .97)
        if l < 2: [m.cell((s * x - s * 1.9, -s * (B + .12), 3.6), (s, 0, 0), (0, 0, 1), 3.8, Z * .72, 'niche' if not small else 'carved') for x in (-A * .72, A * .72)]; m.cell((-s * w * .62, -s * (B + .12), h + .5), (s, 0, 0), (0, 0, 1), w * 1.24, 3.6, 'crowd')
    entablature(m, P, Z, 3.6 if not small else 2.8, out=1.2); lid(m, P, Z + (3.6 if not small else 2.8), 'smooth'); return m.finish()
def chaillot(l):                                                        # not free yet: a plain mass without any of its architects' forms but its outline
    m = Stone(l); K = (.98, .96, .92)
    for s in (-1, 1):
        n = 8 if l < 2 else 4; A = [math.radians(8 + 62 * i / n) for i in range(n + 1)]; R0, R1 = 150.0, 171.0; cy = -128.0; pt = lambda r, a: (s * (30 + (r - 150) * .4 + r * math.sin(a) * .98), cy + r * math.cos(a)); inner, outer = [pt(R0, a) for a in A], [pt(R1, a) for a in A]; P = inner + outer[::-1]; P = P if s > 0 else P[::-1]; walls(m, P, -8, 17.0, 'smooth', K); [m.poly([(*inner[i], 17.0), (*inner[i + 1], 17.0), (*outer[i + 1], 17.0), (*outer[i], 17.0)][::s], 'smooth', .85, n=(0, 0, 1)) for i in range(n)]
        m.box(*sorted((s * 30, s * 62)), 14, 0, 14) if 0 else None; x0, x1 = sorted((s * 28, s * 60)); m.box(x0, 12, -8, x1, 46, 27.0, 'smooth', K, top='smooth')
    m.box(-28, 14, -8, 28, 44, .6, 'smooth', .95); return m.finish()
def bourbon(l):                                                         # the Chamber: twelve columns on the quay (-y), the wings and the court behind
    m = Stone(l); rows = [(1.2, 'arched', 1.8, 4.0), (7.2, 'sash3', 1.5, 3.0)]; K = dict(rows=rows, pitch=4.6, courses_=(6.4,), corn=(1.1, .8), balus=1.0); f = -50.0
    palace(m, rect(-55, f + 12, 55, f + 32), 12.6, roof=('flat',), **K); portico(m, (-15.4, f + 2), (15.4, f + 2), 5.6, 16.4, 12, .62, 6.0, 2.6, 5.6, 1, steps=20); m.box(-16.5, f + 8, -3, 16.5, f + 14, 19.0, 'lime', .95); [palace(m, rect(*r), 12.6, roof=('mansard', 3.6, 3.0), **K) for r in ((-55, f + 32, -40, 50), (40, f + 32, 55, 50), (-40, f + 58, 40, f + 70))]; turned(m, 0, f + 34, [(16, 12), (16, 16), (15.6, 16.4), (1.6, 20.4)], 20, 'zinc'); return m.finish()
def luxembourg(l):                                                      # the front (-y) is the garden's side, the south
    m = Stone(l); rows = [(1.2, 'arched', 1.8, 3.8), (6.8, 'sash3', 1.5, 3.0), (11.8, 'sash3', 1.4, 2.2)]; K = dict(rows=rows, pitch=4.4, courses_=(6.0, 11.0), corn=(1.1, .8), balus=1.0, pier=[(.4, 5.8, .9, .25, 'pilaster'), (6.4, 10.9, .9, .25, 'pilaster')]); f = -48.0
    palace(m, rect(-46, f + 4, 46, f + 22), 15.0, roof=('mansard', 5.0, 3.6), **K); [palace(m, rect(x, f + 22, x + 13, 34), 14.0, roof=('mansard', 4.0, 3.4), **K) for x in (-46, 33)]; palace(m, rect(-46, 34, 46, 48), 8.0, rows=rows[:1], pitch=4.4, corn=(1.0, .7), roof=('flat',), balus=1.0)
    [pavilion(m, rect(cx - 9.5, cy - 11, cx + 9.5, cy + 11), 19.0, rows + [(15.4, 'small', 1.4, 1.9)], 8.0, 5.0) for cx in (-39, 39) for cy in (f + 11, 38)]; pavilion(m, rect(-10, f, 10, f + 24), 20.0, rows + [(15.6, 'sash3', 1.4, 2.4)], 8.5, 5.0); m.box(-6, 32, -3, 6, 49, 14, 'lime'); turned(m, 0, 40.5, [(5.0, 14), (5.0, 19), (5.5, 19.4), (4.6, 22), (2.6, 24.6), (1.2, 25.2), (1.2, 27.6), (.2, 30)], 16, 'lead', .9); return m.finish()
def institut(l):                                                        # on the quay (-y): the dome between two wings bent forward
    m = Stone(l); rows = [(1.2, 'arched', 1.9, 4.2), (7.0, 'sash3', 1.5, 3.0)]; K = dict(rows=rows, pitch=4.4, corn=(1.1, .8), balus=1.0, roof=('mansard', 4.6, 3.2), courses_=(6.2,)); f = -36.0
    for s in (-1, 1): n = 5; A = [math.radians(-6 + 80 * i / n) for i in range(n + 1)]; pt = lambda r, a: (s * (16 + r * math.sin(a)), f + 30 - r * math.cos(a) + 0) ; I = [(s * (14 + 26 * math.sin(a)), f + 40 - 26 * math.cos(a) - 0) for a in A]; Q = [(s * 14, f + 22), (s * 30, f + 18), (s * 40, f + 4), (s * 40, f), (s * 58, f), (s * 58, f + 20), (s * 50, f + 26), (s * 36, f + 36), (s * 14, f + 38)]; Q = Q if s > 0 else [(x, y) for x, y in Q][::-1]; palace(m, Q, 12.0, **K)
    m.box(-15, f + 16, -3, 15, f + 46, 16.0, 'lime'); cornice(m, rect(-15, f + 16, 15, f + 46), 15.0, 1.2, .9, top='smooth'); portico(m, (-7.6, f + 13.5), (7.6, f + 13.5), 1.6, 13.6, 4, .75, 3.0, 2.4, 4.2, 1); drum(m, 0, f + 31, 16.0, 11.4, [(16.0, 'arched', 10, 9.6)], 28.5, 10.5, ribs=10, top=45.0, mat='slate', tint=1.0); [palace(m, rect(-40, f + 46, 40, f + 60), 12.0, **K)]; return m.finish()
def saintechapelle(l):
    m = Stone(l); w = 8.5; f = -18.0; e = 12.0; P = [(-w, f), (w, f), (w, e)] + [(w * math.sin(a), e + w * math.cos(a) * .9) for a in [math.pi / 2 - math.pi * i / 5 for i in range(1, 5)]] + [(-w, e)]; walls(m, P, -2, 30, 'lime'); A = outset(P, .3); z = 42.0
    [m.poly([(*A[i], 30), (*A[(i + 1) % len(A)], 30), *(((0, e, z), (0, f, z)) if i == 1 else ((0, f, z), (0, e, z)) if i == len(A) - 1 else ((0, e, z),))], 'slate', 1.0) for i in range(1, len(A))]; m.poly([(-w, f, 30), (w, f, 30), (0, f, z)], 'lime')
    if l < 2:
        for i, (a, b) in edges_(P): L = math.dist(a, b); n = 4 if L > 20 else 1; (openings(m, a, b, 11.5, 'lancet', n, min(L / n * .84, 5.4), 17.5), openings(m, a, b, 2.0, 'arched', n, 3.0, 5.0)) if i else None; [pinnacle(m, *add2(a, b, k / n), -2, 36.5, 1.7, .14) for k in range(n)]
        m.cell((-4.6, f - .1, 18.4), (1, 0, 0), (0, 0, 1), 9.2, 9.2, 'rose'); m.box(-w, f - 6, -2, w, f, 16, 'lime'); [m.cell((-3.4, f - 6.1, z0), (1, 0, 0), (0, 0, 1), 6.8, 7.6, 'portal') for z0 in (0, 8.4)]; walls_band(m, outset(P, .4), 30, 1.3, 'tracery', skip=(0,))
    else: [dark(m, a, b, 12, 28, .6) for i, (a, b) in edges_(P)]
    turned(m, 0, 0, [(1.3, 40), (1.3, 50), (1.7, 50.4), (.08, 75)], 8, 'lead', .9, smooth=False); return m.finish()
def conciergerie(l):                                                    # the Palace's front on the quay (-y): three round towers, the clock tower at the corner
    m = Stone(l); K = dict(rows=[(3.0, 'small', 1.2, 1.7), (8.0, 'lancet', 1.8, 4.6), (13.6, 'sash3', 1.3, 2.0)], pitch=5.0, corn=(.8, .5), roof=('hip', 10.0)); palace(m, rect(-50, -9, 50, 9), 16.5, **K)
    for x, r, z in ((-36, 5.2, 18), (4, 5.0, 21), (16, 5.0, 21)): turned(m, x, -9.5, [(r, -3), (r, z), (r + .5, z + .4), (r + .5, z + .9), (.1, z + 13.5)], 16, 'lime', .92) if 0 else (turned(m, x, -9.5, [(r, -3), (r, z), (r + .5, z + .3), (r + .5, z + .9)], 16, 'lime', .93), turned(m, x, -9.5, [(r + .6, z + .9), (.1, z + 13.5)], 16, 'slate'))
    x, y, w = 46.5, -6.0, 4.4; Q = rect(x - w, y - w, x + w, y + w); walls(m, Q, -3, 33, 'lime', .95); cornice(m, Q, 32, 1.2, .8, top='smooth'); pavilion_top(m, Q, 33, 9.0, 4.0, 'slate', 2); turned(m, x, y, [(1.2, 42), (1.2, 44.5), (.1, 47)], 8, 'lead', .9); [m.cell((a[0] + side(a, b)[0][0] * 2.6 + side(a, b)[1][0] * .1, a[1] + side(a, b)[0][1] * 2.6 + side(a, b)[1][1] * .1, 9.0), (*side(a, b)[0], 0), (0, 0, 1), 3.6, 3.6, 'clock') for a, b in ((Q[0], Q[1]), (Q[1], Q[2]))] if l < 2 else None; return m.finish()
def palaisdejustice(l):
    m = Stone(l); rows = [(1.0, 'arched', 1.8, 4.0), (6.8, 'sash3', 1.5, 3.0), (11.2, 'sash3', 1.4, 2.6)]; K = dict(rows=rows, pitch=4.8, corn=(1.1, .8), courses_=(6.0,), roof=('mansard', 5.0, 3.6)); f = -65.0
    for r in ((-62, f, -44, 65), (44, f, 62, 65), (-44, 47, 44, 65), (-44, f + 50, 44, f + 66), (-8, f + 66, 8, 47)): palace(m, rect(*r), 15.0, **K)
    palace(m, rect(-24, f + 26, 24, f + 50), 17.0, **K); portico(m, (-10, f + 25), (10, f + 25), 5.0, 16.6, 4, .85, 3.0, 2.4, None, 1, steps=16); S = rect(-15, f + 28, 15, f + 48); walls(m, S, 17, 23, 'lime'); pavilion_top(m, S, 23, 8.0, 6.0, 'slate'); lid(m, rect(-44, f, 44, f + 26), .05, 'setts'); return m.finish()
def ecolemilitaire(l):
    m = Stone(l); rows = [(1.2, 'arched', 1.7, 3.8), (6.6, 'sash3', 1.5, 3.0), (11.0, 'small', 1.3, 1.6)]; K = dict(rows=rows, pitch=4.4, corn=(1.0, .8), courses_=(5.9,), balus=1.0, roof=('mansard', 4.6, 3.4)); f = -45.0; palace(m, rect(-105, f, 105, f + 16), 13.6, **K); [palace(m, rect(x - 8, f + 16, x + 8, 45), 13.6, skip=(0,), **K) for x in (-97, -40, 40, 97)]; Q = rect(-14, f - 3, 14, f + 20); walls(m, Q, -3, 22, 'lime'); cornice(m, Q, 21, 1.5, 1.1, top='smooth'); openings(m, Q[0], Q[1], 4, 'arched', 3, 3.0, 9.0) if l < 2 else None; [columns(m, (-13, f - 4.4), (13, f - 4.4), 8, 1.0, 18.4, .8), m.box(-14.4, f - 5.6, 18.4, 14.4, f - 3, 21, 'smooth', 1.0, bottom=True)] if l < 3 else None; pediment(m, (-14, f - 5), (14, f - 5), 21.8, 5.0, 8.0); pavilion_top(m, outset(Q, -.5), 22, 11, 8.0, 'slate'); return m.finish()
def valdegrace(l):
    m = Stone(l); f = -32.0; W = 13.0; P = rect(-W, f + 6, W, 0); walls(m, P, -2, 20, 'lime'); hip(m, *P[0], *P[2], 20, 8, over=.3, ends=(0, 1)); m.poly([(-W, f + 6, 20), (W, f + 6, 20), (0, f + 6, 28)], 'lime'); portico(m, (-9, f + 2), (9, f + 2), 2.0, 11.4, 4, .72, 4.0, 2.0, 3.6, 1); m.box(-8, f + 5.2, 13, 8, f + 7, 22, 'lime'); pediment(m, (-8, f + 5.2), (8, f + 5.2), 22, 3.6, 3.0); m.cell((-1.8, f + 5.1, 14), (1, 0, 0), (0, 0, 1), 3.6, 6.4, 'arched') if l < 2 else None
    Q = [(-17, 2), (-12, -3), (12, -3), (17, 2), (17, 24), (12, 29), (-12, 29), (-17, 24)][::1]; walls(m, Q, -2, 20, 'lime'); lid(m, Q, 20, 'lead'); cornice(m, Q, 19, 1.2, .9, top='smooth'); drum(m, 0, 13, 20, 9.6, [(20, 'arched', 16, 9.0)], 31, 10.0, ribs=16, top=44.0, cols=1, k=1.0); [turned(m, x, y, [(2.2, 20), (2.2, 27), (2.6, 27.4), (1.8, 29.5), (.2, 31)], 8, 'lime') for x in (-12.5, 12.5) for y in (1, 25)]; return m.finish()
def saintaugustin(l):
    m = Stone(l); f = -47; P = [(-9, f), (9, f), (22, 16), (22, 36), (10, 47), (-10, 47), (-22, 36), (-22, 16)]; walls(m, P, -2, 20, 'lime'); lid(m, P, 20, 'zinc'); cornice(m, P, 19, 1.2, .8, top='smooth'); m.box(-9, f, -2, 9, f + 6, 30, 'lime'); m.poly([(-9, f, 30), (9, f, 30), (0, f, 37)], 'lime'); [m.poly(q, 'zinc') for q in ([(9, f, 30), (9, 10, 30), (0, 10, 37), (0, f, 37)], [(-9, 10, 30), (-9, f, 30), (0, f, 37), (0, 10, 37)])]; walls(m, rect(-9, f + 6, 9, 14), 20, 30, 'lime')
    if l < 2: m.cell((-4.5, f - .1, 17), (1, 0, 0), (0, 0, 1), 9, 9, 'rose'); [m.cell((x - 2.4, f - .1, .4), (1, 0, 0), (0, 0, 1), 4.8, 9, 'portal') for x in (-5.6, 0, 5.6)]; [openings(m, a, b, 6, 'arched', 8, 3.0, 9) for a, b in ((P[1], P[2]), (P[7], P[0]))]
    drum(m, 0, 26, 20, 12.5, [(20, 'arched', 16, 16)], 40, 16.0, ribs=16, top=80.0, tint=(.75, .8, .76), k=.86); [turned(m, x, y, [(2.8, 20), (2.8, 34), (3.2, 34.4), (.2, 44)], 8, 'lime') for x in (-15, 15) for y in (11, 41)]; return m.finish()
def trinite(l):
    m = Stone(l); f = -45; palace(m, rect(-17, f + 12, 17, 45), 17, [(3, 'arched', 2.6, 8.0)], 7.0, roof=('mansard', 4, 7.0)); walls(m, rect(-9, f + 12, 9, 40), 17, 29, 'lime'); hip(m, -9, f + 12, 9, 40, 29, 8, 'zinc'); Q = rect(-15, f, 15, f + 14); walls(m, Q, -2, 27, 'lime'); cornice(m, Q, 26, 1.4, 1.0, top='smooth'); lid(m, Q, 27, 'smooth'); m.poly([(-15, f, 27.4), (15, f, 27.4), (0, f, 36)], 'lime') if 0 else None
    if l < 2: openings(m, Q[0], Q[1], .4, 'arch', 3, 6.4, 11.6); openings(m, Q[0], Q[1], 14, 'arched', 3, 3.4, 9.0); openings(m, (9, f + 14), (9, 40), 19, 'arched', 9, 2.4, 7); openings(m, (-9, 40), (-9, f + 14), 19, 'arched', 9, 2.4, 7)
    w = 5.4; T = rect(-w, f + 1.6, w, f + 1.6 + 2 * w); walls(m, T, 27, 46, 'lime'); cornice(m, T, 45, 1.3, 1.0, top='smooth'); lid(m, T, 46, 'smooth'); [openings(m, a, b, 30, 'arched', 1, 4.6, 12.5) for i, (a, b) in edges_(T)]; c = f + 1.6 + w; turned(m, 0, c, [(4.2, 46), (4.2, 53), (4.8, 53.4), (3.6, 57), (1.8, 60), (1.3, 60.4), (1.3, 62.5), (.1, 65.5)], 8, 'lime', smooth=False); [turned(m, x, f + 4, [(2.6, 27), (2.6, 33), (3.0, 33.4), (.2, 39)], 8, 'lime') for x in (-11.5, 11.5)]; return m.finish()
def sainteustache(l):
    m = Stone(l); f = -52; n = 6; w = 22.0; k = 7.5; e = 36; P = [(-w, f), (w, f), (w, e)] + [(w * math.sin(a), e + 16 * math.cos(a)) for a in [math.pi / 2 - math.pi * i / 6 for i in range(1, 6)]] + [(-w, e)]; walls(m, P, -2, 15, 'lime'); hi = [(-k, f), (k, f), (k, e)] + [(k * math.sin(a), e + k * math.cos(a)) for a in [math.pi / 2 - math.pi * i / 6 for i in range(1, 6)]] + [(-k, e)]; [m.poly([(*P[i], 15), (*P[(i + 1) % len(P)], 15), (*hi[(i + 1) % len(P)], 19), (*hi[i], 19)], 'slate') for i in range(1, len(P))]; walls(m, hi, 15, 34, 'lime'); z = 45
    [m.poly([(*hi[i], 34), (*hi[(i + 1) % len(hi)], 34), *(((0, e, z), (0, f, z)) if i == 1 else ((0, f, z), (0, e, z)) if i == len(hi) - 1 else ((0, e, z),))], 'slate') for i in range(1, len(hi))]; m.poly([(-k, f, 34), (k, f, 34), (0, f, z)], 'lime')
    if l < 2:
        [openings(m, a, b, z_, 'lancet', n_, w_, h) for a, b, z_, n_, w_, h in (((w, f), (w, e), 3, 13, 4.0, 10.5), ((-w, e), (-w, f), 3, 13, 4.0, 10.5), ((k, f), (k, e), 20, 13, 4.0, 13), ((-k, e), (-k, f), 20, 13, 4.0, 13))]
        for i in range(14):
            y = f + (e - f) * i / 13
            for s in (-1, 1): m.box(s * w - 1.2, y - .55, -2, s * w + 1.2, y + .55, 20, 'smooth', .97, top=False); pinnacle(m, s * w, y, 20, 25, 1.3); flyer(m, s * (w - 1), y, 21, s * k, 30)
        portico(m, (-14, f - 5), (14, f - 5), 1.4, 12, 6, .8, 5.0, 2.2, None, 1, order='ring'); m.box(-15, f - 1, 14, 15, f + 1, 26, 'lime')
    for s in (-1, 1): X = s * 24; Q = rect(min(0, X), 4, max(0, X), 17); walls(m, Q, -2, 34, 'lime', skip=(3,) if s > 0 else (1,)); q = [(X, 4, 34), (X, 17, 34), (X, 10.5, z)]; m.poly(q if s > 0 else q[::-1], 'lime'); [m.poly(q if t * s < 0 else q[::-1], 'slate') for t in (-1, 1) for q in ([(0, 10.5 + t * 6.7, 34), (X, 10.5 + t * 6.7, 34), (X, 10.5, z), (0, 10.5, z)],)]; (m.cell((X + s * .1, 10.5 - s * 4.5, 20), (0, s, 0), (0, 0, 1), 9, 9, 'rose'), m.cell((X + s * .1, 10.5 - s * 3.6, 0), (0, s, 0), (0, 0, 1), 7.2, 9, 'portal')) if l < 2 else None
    turned(m, 0, 10.5, [(2.4, 42), (2.4, 50), (2.9, 50.4), (1.6, 53), (1.2, 57), (.1, 61)], 8, 'lead', .85); return m.finish()
def saintgermain(l):
    m = Stone(l); f = -33; w = 5.0; T = rect(-w, f, w, f + 10); walls(m, T, -2, 37, 'lime', .92); spire_(m, 0, f + 5, w, 37, 51.5, 'slate'); [openings(m, a, b, z, 'arched', 2, 1.6, 4.6) for i, (a, b) in edges_(T) for z in (22, 30)]; P = rect(-10.5, f + 10, 10.5, 28); walls(m, P, -2, 9.5, 'lime', .92); k = 5.4; hip(m, -10.5, f + 10, 10.5, 28, 9.5, 5, 'slate'); walls(m, rect(-k, f + 10, k, 26), 9, 19, 'lime', .92); hip(m, -k, f + 10, k, 26, 19, 8, 'slate'); m.box(-16, 0, -2, 16, 9, 17, 'lime', .92); hip(m, -16, 0, 16, 9, 17, 6, 'slate', ends=(0, 0)); [m.poly(q, 'lime', .92) for q in ([(16, 0, 17), (16, 9, 17), (16, 4.5, 23)], [(-16, 9, 17), (-16, 0, 17), (-16, 4.5, 23)])]; turned(m, 0, 28, [(9.8, -2), (9.8, 9), (5, 14)], 12, 'lime', .92)
    if l < 2: openings(m, (k, f + 10), (k, 26), 12, 'arched', 9, 1.6, 4.6); openings(m, (-k, 26), (-k, f + 10), 12, 'arched', 9, 1.6, 4.6); openings(m, (10.5, f + 10), (10.5, 28), 3, 'arched', 9, 1.6, 4.6); openings(m, (-10.5, 28), (-10.5, f + 10), 3, 'arched', 9, 1.6, 4.6); m.cell((-2, f - .1, 0), (1, 0, 0), (0, 0, 1), 4, 6, 'portal')
    return m.finish()
def spire_(m, x, y, h, z0, z1, mat='slate', tint=1.0, over=.3): q = rect(x - h - over, y - h - over, x + h + over, y + h + over); [m.poly([(*q[i], z0), (*q[(i + 1) % 4], z0), (x, y, z1)], mat, tint) for i in range(4)]
def bourse(l):
    m = Stone(l); a, b, z0, z1 = 20.5, 34.5, 3.0, 13.0; P = rect(-a, -b, a, b); m.box(-a - .5, -b - .5, -2, a + .5, b + .5, z0, 'lime', .95); C = rect(-16, -b + 5, 16, b - 5); walls(m, C, z0, z1, 'lime', .85); [columns(m, p, q, n, z0, z1, .6) for p, q, n in (((-a + 1, -b + 1), (a - 1, -b + 1), 14), ((-a + 1, b - 1), (a - 1, b - 1), 14), ((-a + 1, -b + 4), (-a + 1, b - 4), 19), ((a - 1, -b + 4), (a - 1, b - 4), 19))] if l < 3 else walls(m, P, z0, z1, 'lime', .6); [openings(m, p, q, 4, 'arched', n, 2.0, 5.0) for i, (p, q) in edges_(C) for n in ((12, 20, 12, 20)[i],)]; entablature(m, P, z1, 2.6); lid(m, P, z1 + 2.6, 'zinc'); Q = rect(-14, -b + 9, 14, b - 9); walls(m, Q, 15, 20, 'lime'); hip(m, -14, -b + 9, 14, b - 9, 20, 4, 'panes', over=.2); stairs(m, (-a, -b - .5), (a, -b - .5), z0, 14); [m.box(s * (a - 1.5) - 1.5, -b - 5, -2, s * (a - 1.5) + 1.5, -b, 2.6, 'lime') for s in (-1, 1)] if l < 2 else None; return m.finish()
def palaisroyal(l):                                                     # the palace on its square (-y), and the long garden court with arcades behind
    m = Stone(l); rows = [(.6, 'arch', 2.6, 5.4), (7.0, 'sash3', 1.4, 2.8), (10.8, 'small', 1.2, 1.5)]; K = dict(rows=rows, pitch=3.6, corn=(1.0, .7), balus=1.0, roof=('mansard', 4.6, 3.4), pier=(.6, 12.4, .7, .22, 'pilaster')); f = -160.0; F = dict(rows=[(1.0, 'arched', 1.8, 4.2), (7.0, 'gable', 1.9, 3.6), (12.0, 'small', 1.4, 1.6)], pitch=4.4, corn=(1.1, .9), balus=1.0, roof=('mansard', 4.6, 3.4))
    palace(m, rect(-38, f + 30, 38, f + 44), 14.6, **F); [palace(m, rect(x, f, x + 13, f + 74), 14.6, **F) for x in (-51, 38)]; [palace(m, rect(-50, y, 50, y + 12), 13.4, **K) for y in (f + 74, 148)]; [palace(m, rect(x, f + 86, x + 12, 148), 13.4, skip=(0, 2), **K) for x in (-50, 38)]
    if l < 3: portico(m, (-8, f + 28.6), (8, f + 28.6), 1.0, 6.6, 6, .5, 1.6, 1.2, None, 1, steps=0, order='ring'); pediment(m, (-9, f + 29.6), (9, f + 29.6), 14.9, 4.0, 6.0)
    lid(m, rect(-38, f + 86, 38, 148), .06, 'gravel'); [lid(m, rect(-22, y, 22, y + 60), .10, 'turf') for y in (f + 100, 70)]; return m.finish()
def halles(l):                                                          # Baltard's halls of iron: ten pavilions in two rows, streets with roofs between them
    m = Stone(l); I = (.42, .45, .44); s = 21.0
    for i in range(5):
        for j in range(2):
            x, y = (i - 2) * 54.0, (j - .5) * 58.0; a = s; P = rect(x - a, y - a, x + a, y + a); walls(m, P, -2, 2.6, 'brick', .9); walls(m, P, 2.6, 9.0, 'panes', (.62, .66, .64)); Q = rect(x - 11, y - 11, x + 11, y + 11); [m.poly([(*A, 9.0), (*B, 9.0), (*D, 13.4), (*C, 13.4)], 'zinc', .85) for (A, B), (C, D) in [((outset(P, .8)[k], outset(P, .8)[(k + 1) % 4]), (Q[k], Q[(k + 1) % 4])) for k in range(4)]]; walls(m, Q, 13.4, 18.0, 'panes', (.62, .66, .64)); [m.poly([(*A, 18.0), (*B, 18.0), (x, y, 23.5)], 'zinc', .9) for A, B in [(outset(Q, .8)[k], outset(Q, .8)[(k + 1) % 4]) for k in range(4)]]; m.box(x - 2.4, y - 2.4, 22, x + 2.4, y + 2.4, 24.6, 'panes', .7, top='zinc') if l < 2 else None
            if l == 0: [m.box(px - .25, py - .25, -1, px + .25, py + .25, 9.0, 'plate', I, top=False) for t in range(0, 7) for px, py in ((x - a + 7 * t, y - a - .1), (x - a + 7 * t, y + a + .1), (x - a - .1, y - a + 7 * t), (x + a + .1, y - a + 7 * t))]
    for i in range(4): x = (i - 1.5) * 54.0; q = lambda x0, x1, z0, z1: m.poly([(x0, -50, z0), (x1, -50, z1), (x1, 50, z1), (x0, 50, z0)][::1], 'zinc', .8, n=None); q(x - 6.4, x, 11, 14.4); q(x, x + 6.4, 14.4, 11)
    for a, b, za, zb in ((-8.4, 0, 11, 14.4), (0, 8.4, 14.4, 11)): m.poly([(-129, a, za), (129, a, za), (129, b, zb), (-129, b, zb)], 'zinc', .8)
    return m.finish()
def moulinrouge(l):
    m = Stone(l); R = (.42, .07, .05); palace(m, rect(-14, -5, 14, 14), 8.0, [(.4, 'shop2', 3.4, 3.6), (4.8, 'sash3', 1.4, 2.4)], 4.6, roof=('flat',), corn=(.8, .5)); turned(m, 0, -1, [(4.2, 8), (3.0, 16.0), (3.4, 16.2), (2.6, 18.4), (.2, 20)], 12, 'plate', R)
    if l < 3:
        for k in range(4): a = math.pi / 4 + k * math.pi / 2; d = (math.cos(a), math.sin(a)); p, q = (d[0] * .6, -4.4, 15 + d[1] * .6), (d[0] * 8.6, -4.4, 15 + d[1] * 8.6); m.beam(p, q, .3, .3, 'flat', R); up = (-d[1], 0, d[0]); m.band(p, q, 1.8, 'lattice', (.7, .5, .45), up)
        m.pole((0, -4.8, 15), (0, -1, 15), .4, .4, 6, 'flat', R)
    return m.finish()
NOT_YET = {}
MODELS = {'Eiffel': eiffel, 'NotreDame': notredame, 'ArcDeTriomphe': arc, 'SacreCoeur': sacrecoeur, 'LouvreCourt': louvre_court, 'LouvreSouth': lambda l: louvre_wing(l, 0), 'LouvreNorth': lambda l: louvre_wing(l, 1), 'ArcCarrousel': carrousel, 'Invalides': invalides, 'PantheonParis': pantheon, 'OperaGarnier': opera, 'Madeleine': madeleine, 'GrandPalais': grandpalais, 'PetitPalais': petitpalais,
          'GareDuNord': garedunord, 'GareDeLEst': garedelest, 'GareDeLyon': garedelyon, 'GareSaintLazare': saintlazare, 'GareDOrsay': orsay, 'GareMontparnasse': montparnasse, 'HotelDeVille': hoteldeville, 'SaintSulpice': saintsulpice, 'Vendome': vendome, 'Bastille': bastille, 'Obelisk': obelisk, 'SaintJacques': saintjacques, 'PorteSaintDenis': portesaintdenis, 'PorteSaintMartin': lambda l: portesaintdenis(l, 1),
          'Chaillot': chaillot, 'PalaisBourbon': bourbon, 'Luxembourg': luxembourg, 'Institut': institut, 'SainteChapelle': saintechapelle, 'Conciergerie': conciergerie, 'PalaisDeJustice': palaisdejustice, 'EcoleMilitaire': ecolemilitaire, 'ValDeGrace': valdegrace, 'SaintAugustin': saintaugustin, 'Trinite': trinite, 'SaintEustache': sainteustache, 'SaintGermain': saintgermain, 'Bourse': bourse, 'PalaisRoyal': palaisroyal, 'Halles': halles, 'MoulinRouge': moulinrouge, 'GareDAusterlitz': austerlitz}
def build(only=None): return {n: model_('Landmark_' + n + '_1', f) for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__':
    start(); a = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []; a = [x for x in a if x[0] != '-']; part = int(a[0]) if a else 0; names = list(MODELS)[part * 9:part * 9 + 9]; export(f'paris{part}', build(names).values(), 'landmark', 'stone')

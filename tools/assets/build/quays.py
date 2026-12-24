# The walls of a river in a great city, laid piece by piece like harbour quays (Fixture): x along the wall, the water towards -y, z = 0 the paving, water about 5.5 m below. A piece is 12 m, its ends plain and blind, so that two may overlap at a bend.
# No shadows are worked out for a piece: its neighbours are not known to it, and every joint would show. The dark at the foot of the parapet is painted. Guessed: all measures but those the city asks for.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arch import *
X, WET, DAMP, WALL, CAP, FLAGS = 6.0, (.22, .26, .25), (.40, .44, .44), (.545, .583, .675), (.607, .664, .793), (.501, .547, .645)
def face(m, x0, x1, y, z0, z1, mat='lime', t=WALL): x1 > x0 + 1e-3 and m.poly([(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)], mat, t)                      # looks to the water
def back(m, x0, x1, y, z0, z1, mat='lime', t=WALL): x1 > x0 + 1e-3 and m.poly([(x1, y, z0), (x0, y, z0), (x0, y, z1), (x1, y, z1)], mat, t)
def flat_(m, x0, x1, y0, y1, z, mat='smooth', t=CAP): x1 > x0 + 1e-3 and m.poly([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], mat, t)
def parapet(m, x0, x1):                                                 # over the coping, which it stands on
    l = m.l
    if l > 1: face(m, x0, x1, -6, 0, .9, t=CAP); flat_(m, x0, x1, -6, -5.5, .9); return l < 3 and back(m, x0, x1, -5.5, 0, .9)
    face(m, x0, x1, -6, -.04, .74); back(m, x0, x1, -5.55, 0, .74, t=dim_(WALL, .8)); face(m, x0, x1, -6.06, .74, .9, 'smooth', CAP); back(m, x0, x1, -5.49, .74, .9, 'smooth', CAP); flat_(m, x0, x1, -6.06, -5.49, .9)
    if l == 0: m.poly([(x0, -6, .74), (x0, -6.06, .74), (x1, -6.06, .74), (x1, -6, .74)], 'smooth', dim_(CAP, .5)); flat_(m, x0, x1, -5.55, -5.2, .012, 'lime', dim_(FLAGS, .66))
def wall(m, gap=None):
    l = m.l
    if l > 1: face(m, -X, X, -6, -9, 0, t=dim_(WALL, .94))
    else:
        face(m, -X, X, -6, -9, -5.1, t=WET); face(m, -X, X, -6, -5.1, -4.3, t=DAMP); face(m, -X, X, -6, -4.3, -.34); face(m, -X, X, -6.14, -.34, -.04, 'smooth', CAP); flat_(m, -X, X, -6.14, -6, -.04)
        l == 0 and m.poly([(-X, -6, -.34), (-X, -6.14, -.34), (X, -6.14, -.34), (X, -6, -.34)], 'smooth', dim_(CAP, .5))
    [parapet(m, a, b) for a, b in ([(-X, X)] if not gap else [(-X, gap[0]), (gap[1], X)])]
    if l > 1: return flat_(m, -X, X, -6 if gap else -5.5, 6, 0, 'lime', FLAGS)
    flat_(m, -X, X, -6, 5.5, 0, 'lime', FLAGS); flat_(m, -X, X, 5.5, 5.8, .02, 'smooth', dim_(CAP, .86)); flat_(m, -X, X, 5.8, 6, -.12, 'setts', .7); back(m, -X, X, 5.8, -.12, .02, 'smooth', dim_(CAP, .7))
def plain_(l): m = Stone(l); wall(m); return m
def stair(l):                                                           # down along the wall to a landing a metre over the water
    m = Stone(l); g = (-5.4, -3.6); wall(m, g if l < 3 else None); z = -4.5; a, b, y0, y1 = -3.6, 3.6, -8.2, -6.0; n = 24 if l == 0 else 6
    if l == 3: face(m, -5.6, 5.6, -8.2, -9, z); return flat_(m, -5.6, 5.6, -8.2, -6, z) or m
    L = 'lime'; face(m, -5.6, 5.6, -10, -9, -4.9, L, WET if l < 2 else WALL); face(m, -5.6, 5.6, -10, -4.9, z, 'smooth', CAP); flat_(m, -5.6, 5.6, -10, y0, z, L, FLAGS); flat_(m, b, 5.6, y0, y1, z, L, FLAGS)
    [m.poly([(s * 5.6, -10, -9), (s * 5.6, -6, -9), (s * 5.6, -6, z), (s * 5.6, -10, z)][::s], L, WET if l < 2 else WALL, n=(s, 0, 0)) for s in (-1, 1)]
    m.poly([(-5.6, y1, z), (-5.6, y0, z), (-5.6, y0, 0), (-5.6, y1, 0)], L, WALL, n=(-1, 0, 0)); face(m, -5.6, a, y0, z, 0); flat_(m, -5.6, a, y0, y1, 0, L, FLAGS); m.poly([(a, y0, z), (b, y0, z), (a, y0, 0)], L, WALL)
    if l > 1: m.poly([(a, y0, 0), (b, y0, z), (b, y1, z), (a, y1, 0)], L, FLAGS)
    else:
        for i in range(n):
            x0, x1, zt = a + (b - a) * i / n, a + (b - a) * (i + 1) / n, z * (i + 1) / n; flat_(m, x0, x1, y0, y1, zt, 'smooth', FLAGS); m.poly([(x0, y0, zt), (x0, y1, zt), (x0, y1, zt - z / n), (x0, y0, zt - z / n)], 'smooth', dim_(WALL, .72), n=(1, 0, 0))
        m.beam((a, y0 + .14, .12), (b, y0 + .14, z + .12), .28, .3, 'smooth', CAP); m.box(-5.6, y0, 0, a, y0 + .3, .8, 'smooth', CAP); m.box(-5.6, y0, 0, -5.3, y1, .8, 'smooth', CAP)
        for x in (-5.45, -3.55): m.box(x - .3, -6.1, 0, x + .3, -5.4, 1.15, 'smooth', CAP)          # posts at the gap in the parapet
        l == 0 and [m.pole((x, -9.6, z), (x, -9.6, z + .6), .13, .1, 6, 'flat', (.05, .055, .05)) for x in (-4.6, 0, 4.6)]
    return m
MODELS = {'Embankment_1': plain_, 'Embankment_2': stair}
def build(only=None): return {n: model_(n, f, 'small') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('quays', build().values(), 'small', 'stone')

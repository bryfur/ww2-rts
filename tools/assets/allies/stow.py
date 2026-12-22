"""What crews hang and tie on their tanks beyond the issue: the second look of the commonest ones (T34.1, R35.1, ...), army by army.

Red Army: an unditching beam along the side, tarpaulins, spare links on the bow, a bucket; France: rolled covers and kit bags over the engine, a
crate, chains; Britain: bed rolls, a net rolled on the bow, flimsy petrol tins in a row. After photographs of the time in general, no one tank.
A thing is laid on whatever plate lies below it (lie()), so that it does not float or sink.
"""
from kit import *; from fit import *


def height(m, x, y):
    """how high the part is at that place, seen from above"""
    best = None
    for f, d in zip(m.f, m.deep):
        if d < 0 or d == 9: continue
        p = [m.v[i] for i in f]
        for i in range(1, len(p) - 1):
            a, b, c = p[0], p[i], p[i + 1]; e = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)
            if e < 1e-7: continue
            u = ((x - a.x) * (c.y - a.y) - (y - a.y) * (c.x - a.x)) / e; v = ((b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x)) / e
            if u >= 0 and v >= 0 and u + v <= 1: z = a.z + u * (b.z - a.z) + v * (c.z - a.z); best = z if best is None else max(best, z)
    return best


def over(m, p, q, n=9):
    """the highest place between two points"""
    z = [height(m, p[0] + (q[0] - p[0]) * i / (n - 1), p[1] + (q[1] - p[1]) * i / (n - 1)) for i in range(n)]; return max(h for h in z if h is not None)


def beam(m, x0, x1, y, r=.10, z=None):
    z = (z if z is not None else over(m, (x0, y), (x1, y))) + r * .9
    with m.at(((x0 + x1) / 2, y, z)):
        a = (x1 - x0) / 2
        with m.of('wood'), m.core(2): m.lathe([(r * .92, -a), (r, -a * .3), (r * .95, a * .4), (r * .84, a)], 8, 'x')
        with m.of('steel'), m.fine():
            for x in (-a * .6, a * .55): m.lathe([(r * 1.08, x - .02), (r * 1.08, x + .02)], 8, 'x', caps=False)


def log(m, x0, x1, y, r=.12):
    """a beam for models that have no triangles to spare"""
    with m.at(((x0 + x1) / 2, y, over(m, (x0, y), (x1, y)) + r * .85)), m.of('wood'), m.core(2): a = (x1 - x0) / 2; m.lathe([(r * .9, a), (r, -a)] if a < 0 else [(r * .9, -a), (r, a)], 6, 'x')


def roll(m, x, y, length, r=.09, along='x', straps=2, mat='canvas'):
    d = (length / 2, 0) if along == 'x' else (0, length / 2); tarp(m, x, y, length, r, along, straps, mat, z=over(m, (x - d[0], y - d[1]), (x + d[0], y + d[1])))


def bag(m, x, y, rz=0.0, l=.46, w=.30, h=.24, mat='canvas'):
    with m.at((x, y, over(m, (x - l * .3, y), (x + l * .3, y), 5) - .01), rz=rz), m.of(mat):
        A = [(-l * .5, -w * .30), (-l * .36, -w * .5), (l * .36, -w * .5), (l * .5, -w * .30), (l * .5, w * .30), (l * .36, w * .5), (-l * .36, w * .5), (-l * .5, w * .30)]
        with m.core(1): m.loft([[(p * .92, q * .92, 0) for p, q in A], [(p, q, h * .55) for p, q in A], [(p * .78, q * .70, h) for p, q in A]], (False, True))


def links(m, x, y, n, w, rz=0.0, slope=0.0, pitch=.14):
    """spare links of the track lying in a row across, on a plate that slopes down to the front by so many degrees"""
    z = height(m, x, y)
    with m.at((x, y, z), ry=slope, rz=rz), m.of('steel'):
        for i in range(n): m.box(-w / 2, w / 2, (i - n / 2) * pitch + .01, (i - n / 2 + 1) * pitch - .01, 0, .05, False, .012)


def tins(m, x, y, n, along='x'):
    """four-gallon petrol tins"""
    for i in range(n):
        p, q = (x + .27 * i, y) if along == 'x' else (x, y + .27 * i)
        with m.at((p, q, over(m, (p - .08, q), (p + .08, q), 3)), rz=3 * (i % 3) - 3), m.of('steel'), m.core(1):
            m.box(-.12, .12, -.12, .12, 0, .34, False, .008)


def crate(m, x, y, rz=0.0, l=.60, w=.34, h=.26):
    with m.at((x, y, over(m, (x - l * .4, y), (x + l * .4, y), 5)), rz=rz):
        with m.of('wood'), m.core(1): m.box(-l / 2, l / 2, -w / 2, w / 2, 0, h, False)
        with m.of('wood'), m.fine():
            for s in (1, -1): m.box(s * l * .32 - .03, s * l * .32 + .03, -w / 2 - .012, w / 2 + .012, .0, h + .012, False)


def pail(m, x, y):
    with m.at((x, y, height(m, x, y))), m.of('steel'): bucket(m, .12, .23)


def bt7(m): roll(m, -1.78, 0, 1.15, .10, 'y', 3); beam(m, -1.50, .55, -1.01, .085); links(m, 2.02, 0, 3, .22, slope=35, pitch=.17); pail(m, -.72, .66); bag(m, -1.05, -.62, 8)
def t34(m): beam(m, -2.10, .30, -1.30, .11); roll(m, -1.55, -.10, 1.3, .12, 'y', 3); links(m, 1.95, -.05, 4, .16, slope=30, pitch=.17); roll(m, .1, 1.30, 1.1, .09); pail(m, -2.05, .62)
def r35(m): roll(m, -1.28, 0, .95, .10, 'y', 3); bag(m, -.97, .44, 85); bag(m, -.98, -.44, 95, mat='leather'); crate(m, .55, .84, 0, .55, .24, .22); roll(m, -.45, -.82, .8, .075)
def h39(m): roll(m, -1.30, .05, .90, .11, 'y', 3); bag(m, -.98, .42, 88); bag(m, -.98, -.42, 86, mat='leather'); crate(m, -.55, -.86, 0, .60, .22, .22)
def a13(m): roll(m, 1.55, .0, 1.1, .12, 'y', 3, 'paint'); roll(m, -1.30, -.45, .9, .10, 'y'); tins(m, -.95, -1.06, 4); bag(m, -1.35, .42, 90); bag(m, -1.72, .15, 84)
def mk6(m): roll(m, 1.42, .30, .62, .085, 'y', 2, 'paint'); tins(m, -.80, .84, 3); roll(m, .55, -.84, .75, .08); bag(m, -1.35, .30, 90); bag(m, -1.35, -.05, 86)

def kv1(m): log(m, -.4, -2.6, 1.42, .12)
def t37(m): roll(m, -1.10, .0, .9, .08, 'y', 2); bag(m, .55, .78, 4)


KINDS = {'Bt7': bt7, 'T34': t34, 'R35': r35, 'H39': h39, 'A13': a13, 'Mk6': mk6, 'KV1': kv1, 'T37': t37}


def more(M, kind):
    """call it when hull and turret stand; kind without the .1"""
    KINDS[kind](M.parts['hull'])

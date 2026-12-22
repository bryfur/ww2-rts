"""Cars, lorries and tractors on tyres: wheels with treaded tyres, cabs, bodies, canvas tilts."""
from kit import *; from fit import *; from gear import ring
import math


def tyre(m, r, width, rim=.55, n=16, dual=False, disc='dish', bolts=6, tread=True):
    """a pneumatic tyre on its wheel about its own origin, outer face to +y; dual: two side by side; rim: its radius as a share"""
    y1 = width / 2; q = r * rim
    def one(y, face):
        with m.of('rubber'):
            m.lathe([(q, y - width), (r * .93, y - width), (r, y - width * .80), (r, y - width * .20), (r * .93, y), (q, y - width * .06)] if face else [(q, y - width), (r * .93, y - width), (r, y - width * .80), (r, y - width * .20), (r * .93, y)], n, 'y', caps=False)
            if tread:
                with m.drawn(), m.of('black'):
                    for i in range(n * 2):
                        a = TAU * i / (n * 2); s, c = math.sin(a), math.cos(a); d = .014; rr = r * .9985 + .004
                        m.poly([(rr * s + d * c, y - width * .80, rr * c - d * s), (rr * s - d * c, y - width * .80, rr * c + d * s), (rr * s - d * c, y - width * .20, rr * c + d * s), (rr * s + d * c, y - width * .20, rr * c - d * s)], flip=True)
        if face:
            f = y - width * .06
            prof = {'dish': [(q, f), (q * .90, f - .01), (q * .82, f - .045), (q * .42, f - .025), (q * .36, f + .02), (0, f + .03)],
                    'flat': [(q, f), (q * .86, f - .035), (q * .34, f - .035), (q * .28, f + .035), (0, f + .035)],
                    'deep': [(q, f), (q * .90, f - .03), (q * .80, f - .11), (q * .45, f - .12), (q * .38, f - .02), (0, f - .02)]}[disc]
            m.lathe(prof, n, 'y', caps=False)
            for i in range(bolts):
                a = TAU * i / bolts; e = q * .60
                with m.drawn(), m.of('dark'), m.at((e * math.sin(a), f - .03, e * math.cos(a)), rx=-90): m.lathe([(q * .09, .012), (0, .0125)], 6, caps=False)
    one(y1 + (width * .55 if dual else 0), True)
    if dual: one(y1 - width * .55, False)
    m.lathe([(0, -y1 - (width * .55 if dual else 0) + .01), (q, -y1 - (width * .55 if dual else 0) + .01)], n, 'y', caps=False)

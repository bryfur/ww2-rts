"""What stands on the deck of an aircraft carrier: `CarrierDeckload`, a range of Swordfish with folded wings and a few Skuas and Gladiators at the after end. deckload.py [--look]
A load for the place `load` of ArkRoyal, Courageous and Illustrious: x forward, z = 0 on the flight deck, origin at its foremost aircraft's nose; 62 m long, 24 m wide.
Shapes: the aircraft of naval_air.py and ../guns/planes2.py made again with few faces; wings folded back along the body as photographs show, memory"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from yard import *

GREY1, GREY2, SKY = (.285, .300, .300), (.345, .350, .330), (.56, .58, .59)


def craft(m, x, y, turn, kind):
    """one parked aircraft, tail on the deck where it has its wheel there"""
    bi = kind != 'skua'; L = 8.4 if kind == 'gladiator' else 10.8; Z = 1.7 if kind == 'gladiator' else 2.0; mat = 'grey1' if kind != 'gladiator' else 'grey2'; w = 4.9 if kind == 'gladiator' else 6.9
    with m.at((x, y, 0), rz=turn), m.at((0, 0, .1), ry=-math.degrees(math.atan2(Z * .52, L * .62))):
        f = L * .28; b = f - L
        with m.of(mat), m.core(1): m.loft([[(q, r * h * math.cos(TAU * i / 8), Z * .82 + dz + r * math.sin(TAU * i / 8)) for i in range(8)] for q, r, h, dz in ((b, .14, .4, .30), (b * .55, .40, .8, .12), (-.2, .60, .85, 0), (f - 1.2, .58, .95, 0), (f - .9, .66, 1, 0), (f - .3, .64, 1, 0))], (True, True))
        with m.of('dark'), m.core(1): m.poly([(f - .27, .5 * math.cos(TAU * i / 8), Z * .82 + .5 * math.sin(TAU * i / 8)) for i in range(8)])
        with m.of('dark'), m.fine():
            for a in (.3, 2.4, 4.5): m.tube([(f, 0, Z * .82), (f, 1.6 * math.cos(a), Z * .82 + 1.6 * math.sin(a))], .07, 3)
        with m.of('glass'), m.core(1):
            if kind == 'skua': m.box(-2.9, 1.0, -.33, .33, Z * .82 + .4, Z * .82 + 1.0, False, .15)
            elif kind == 'gladiator': m.box(-1.5, -.2, -.26, .26, Z * .82 + .4, Z * .82 + .8, False, .12)
        with m.of(mat), m.core(1):                                             # fin and tailplane
            m.hexa([(b + .1, -.05, Z * .82 + .4), (b + 1.9, -.05, Z * .82 + .4), (b + 1.9, .05, Z * .82 + .4), (b + .1, .05, Z * .82 + .4)], [(b + .0, -.05, Z * .82 + 1.6), (b + 1.1, -.05, Z * .82 + 1.6), (b + 1.1, .05, Z * .82 + 1.6), (b + .0, .05, Z * .82 + 1.6)], False)
            m.box(b + .4, b + 1.8, -2.0, 2.0, Z * .82 + .36, Z * .82 + .46)
        rows = ((Z * .82 + 1.35, 1.0), (Z * .82 - .52, .7)) if bi else ((Z * .82 - .30, .9),)
        for zw, xw in rows:
            with m.of(mat), m.core(1):
                if kind == 'gladiator': m.box(xw - 1.6, xw, -w, w, zw, zw + .16)
                else:                                                         # folded: the outer wings lie back along the body
                    m.box(xw - 1.8, xw, -1.5, 1.5, zw, zw + .17)
                    for sg in (1, -1):
                        if kind == 'skua': m.hexa([(xw - 6.6, sg * 1.62 - .1, zw + .1), (xw - .2, sg * 1.72 - .1, zw + .1), (xw - .2, sg * 1.72 + .1, zw + .1), (xw - 6.6, sg * 1.62 + .1, zw + .1)], [(xw - 6.4, sg * 1.62 - .1, zw + 1.3), (xw - .3, sg * 1.72 - .1, zw + 1.9), (xw - .3, sg * 1.72 + .1, zw + 1.9), (xw - 6.4, sg * 1.62 + .1, zw + 1.3)])
                        else: m.hexa([(xw - 6.6, sg * 1.9 - .8, zw), (xw - .6, sg * 2.3 - .9, zw), (xw - .6, sg * 2.3 + .9, zw), (xw - 6.6, sg * 1.9 + .7, zw)], [(xw - 6.6, sg * 1.9 - .8, zw + .15), (xw - .6, sg * 2.3 - .9, zw + .15), (xw - .6, sg * 2.3 + .9, zw + .15), (xw - 6.6, sg * 1.9 + .7, zw + .15)])
        if bi:
            with m.of('dark'):
                for sg in (1, -1):
                    for q in (.4, -.6): m.tube([(q, sg * (3.2 if kind == 'gladiator' else 1.4), rows[1][0]), (q + .3, sg * (3.2 if kind == 'gladiator' else 1.4), rows[0][0])], .05, 3, False)
    with m.at((x, y, 0), rz=turn), m.of('dark'), m.core(1):
        for sg in (1, -1):
            with m.at((.9, sg * 1.0, .42)): m.lathe([(0, -.1), (.42, -.1), (.42, .1), (0, .1)], 8, 'y', caps=False)
            m.tube([(.9, sg * 1.0, .4), (.6, sg * .5, 1.4)], .06, 3, False)


def make(name='CarrierDeckload'):
    M = Model(name, sea.common(GREY1, GREY1, extra={'grey1': sea.painted('grey1', GREY1, wear=.1), 'grey2': sea.painted('grey2', GREY2, wear=.1)})); m = M.part('hull'); spots = []; R = random.Random(4)
    for i in range(9): spots.append((-4.0 - (i // 3) * 12.6 - (i % 3) * 1.6, (i % 3 - 1) * 7.4, R.uniform(-3, 3), 'swordfish'))
    for i in range(3): spots.append((-43.0 - i * 1.4, (i - 1) * 7.2, R.uniform(-3, 3), 'skua'))
    spots += [(-57.4, 5.6, 2, 'gladiator'), (-58.8, -5.4, -3, 'gladiator')]
    for p in spots: craft(m, *p)
    m.mark('aircraft')
    for level in (2, 3):
        with m.last(level):
            for x, y, t, k in spots:
                L, Z = (8.4, 1.6) if k == 'gladiator' else (10.8, 1.8); w = 4.9 if k == 'gladiator' else 1.5
                with m.at((x, y, 0), rz=t), m.of('grey1' if k != 'gladiator' else 'grey2'):
                    if level == 2: m.hexa([(L * .27 - L, -.2, .5), (L * .27, -.6, Z - .3), (L * .27, .6, Z - .3), (L * .27 - L, .2, .5)], [(L * .27 - L, -.2, 1.0), (L * .27, -.6, Z + .9), (L * .27, .6, Z + .9), (L * .27 - L, .2, 1.0)], False); m.box(-.8, 1.0, -max(w, 2.6), max(w, 2.6), Z + 1.2, Z + 1.35, False)
                    else: m.poly([(1.0, -max(w, 2.6), Z + 1.0), (1.0, max(w, 2.6), Z + 1.0), (L * .27 - L, 1.0, 1.2), (L * .27 - L, -1.0, 1.2)])
    quota(M, ()); M.FAR = {1: {'hull': 2400}, 2: {'hull': 700}, 3: {'hull': 140}}; return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); done(make(), 62.0, 1024)

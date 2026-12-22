"""Building battleships, cruisers and coast defence ships from pages of numbers; the ships are in german_big.py, royal_navy.py, french_big.py, other_big.py.
Everything in metres, x forward of amidships, y to port, heights above the waterline. What has a y stands on both sides; y = 0 stands once.
blocks: (x0, x1, half breadth, z0, z1, how): how is any of  r round ends, b a bridge (pointed front, windows, a wall round its roof), w a wall round the roof, l leaning in, k a dark cap"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from yard import *

# turret kinds: front and rear of the house from its middle, half breadth, height, y of the guns, their length from the trunnion, calibre, trunnion before the middle. Lengths of houses: memory of plans, +-0.5 m
KINDS = {
    '41T': (8.0, 8.0, 6.6, 3.6, (2.5, 0, -2.5), 15.5, .406, 4.2), '38D': (6.2, 6.8, 4.7, 3.3, (1.25, -1.25), 13.6, .381, 3.4), '38G': (6.6, 6.8, 5.2, 3.6, (1.5, -1.5), 15.6, .38, 3.6), '38T': (8.0, 8.0, 6.4, 3.6, (2.5, 0, -2.5), 16.5, .381, 4.2),
    '38Q': (8.6, 8.8, 7.0, 3.9, (3.5, 1.4, -1.4, -3.5), 15.4, .38, 4.8), '24D': (3.5, 3.6, 2.8, 2.5, (.8, -.8), 7.6, .24, 2.0), '34D': (5.6, 5.8, 4.4, 3.1, (1.15, -1.15), 12.6, .34, 3.0), '33Q': (7.6, 7.8, 6.6, 3.8, (3.1, 1.3, -1.3, -3.1), 14.0, .33, 4.0), '32T': (6.0, 6.2, 5.0, 3.1, (1.9, 0, -1.9), 12.0, .32, 3.2), '32D': (5.4, 5.8, 4.2, 3.0, (1.1, -1.1), 12.0, .32, 3.0),
    '30T': (5.6, 5.8, 4.9, 3.0, (1.9, 0, -1.9), 12.4, .305, 3.0), '30D': (5.2, 5.4, 4.1, 2.9, (1.1, -1.1), 11.4, .305, 2.8), '28T': (5.6, 6.2, 5.2, 3.1, (2.2, 0, -2.2), 11.6, .283, 3.6), '28D': (4.8, 5.0, 3.8, 2.8, (1.0, -1.0), 10.6, .283, 2.6), '25D': (4.4, 4.6, 3.5, 2.6, (.9, -.9), 9.6, .254, 2.4),
    '21S': (2.9, 3.1, 2.4, 2.3, (0,), 8.0, .21, 1.6), '20D': (4.6, 5.4, 3.5, 2.7, (1.08, -1.08), 9.6, .203, 2.8), '20W': (4.4, 4.8, 3.7, 2.8, (1.05, -1.05), 8.9, .203, 2.8), '20I': (4.2, 4.6, 3.3, 2.6, (.55, -.55), 8.9, .203, 2.8), '19S': (2.6, 2.2, 2.2, 2.2, (0,), 7.4, .19, 1.1), '18T': (4.2, 4.6, 3.6, 2.6, (.85, 0, -.85), 8.6, .18, 2.6),
    '36Q': (6.8, 7.0, 6.6, 3.5, (3.4, 1.2, -1.2, -3.4), 14.6, .356, 3.8), '36D': (5.6, 5.8, 4.6, 3.4, (1.2, -1.2), 14.4, .356, 3.2), '13E': (2.7, 2.7, 2.5, 2.2, (.85, -.85), 5.6, .133, 1.4),
    '15T': (4.0, 4.4, 3.6, 2.6, (1.2, 0, -1.2), 7.6, .152, 2.5), '15W': (3.3, 3.5, 2.8, 2.4, (.95, -.95), 6.6, .152, 2.0), '15D': (2.8, 3.1, 2.5, 2.1, (.7, -.7), 6.6, .15, 1.5), '15S': (2.1, 2.0, 1.75, 2.0, (0,), 6.2, .15, 1.0), '15O': (2.0, 1.7, 1.6, 1.9, (0,), 5.9, .152, .8),
    '13Q': (3.6, 3.8, 3.3, 2.5, (1.3, .5, -.5, -1.3), 5.0, .13, 2.0), '13S': (1.8, 1.5, 1.5, 1.9, (0,), 6.6, .13, .8), '13D': (2.4, 2.4, 2.2, 2.1, (.6, -.6), 5.0, .13, 1.2), '11D': (2.6, 2.8, 2.4, 2.2, (.7, -.7), 4.4, .114, 1.4)}


def plan(f, r, w): return [(f, w * .50), (f * .80, w * .86), (f * .15, w), (-r * .62, w * .92), (-r, w * .55)]


def plane(s, x, y, z, rz=0.0, k=1.0):
    """a seaplane on its floats; what is made is grey, without marks"""
    m = s.m
    with m.at((x, y, z), rz=rz, scale=(k, k, k)):
        with m.of('paint'), m.core(1): m.lathe([(0, -5.2), (.22, -5.0), (.55, -1.5), (.70, 1.6), (.66, 4.2), (0, 4.6)], 8, 'x', caps=False); m.hexa([(-.9, -6.2, .25), (.7, -6.2, .25), (1.6, 0, .25), (1.6, 0, .25)], [(-.9, -6.2, .38), (.7, -6.2, .38), (1.6, 0, .5), (1.6, 0, .5)])
        with m.of('paint'):
            with m.core(1): m.box(-.9, 1.4, -6.2, 6.2, .2, .4); m.box(-5.0, -3.9, -2.0, 2.0, .1, .22)
            m.box(-5.1, -4.0, -.07, .07, .1, 1.6)
            for q in (1.5, -1.5):
                with m.at((.6, q, -1.7)): m.lathe([(0, -3.4), (.40, -1.0), (.42, 1.8), (0, 3.6)], 6, 'x', caps=False)
                m.tube([(.2, q, -1.4), (.2, q * .3, 0)], .07, 3, False); m.tube([(1.4, q, -1.4), (1.4, q * .3, 0)], .07, 3, False)
        with m.of('glass'): m.box(-1.2, 1.2, -.42, .42, .5, .95, False, .15)


def capital(name, L, B, T, sheer, colours, blocks, funnels, masts, main, second=(), flak=(), tubes=(), boats=(), cranes=(), lights=(), ranges=(), catapult=None, casemates=(), rows=None, deck='deck', fore=(1.9, 1.55), aft=(2.4, 2.0), stern=(.42, .16), mid=(-.16, .10), rake=(3.0, 3.5, 3.0),
            low=.97, breakwater=.36, extra=None, screws=None, up=None, decks=None, chain=.40, transom=False):
    a = L / 2; h = at(sorted(sheer), 0) if len({x for x, _ in sheer}) == len(sheer) else sheer[-1][1]
    s = Ship(name, L, B, T, sheer, colours, deck, fore=fore, aft=aft, stern=stern, mid=mid, rake=rake, big=True, low=low, boot=(-.7, .6), decks=decks, transom=transom,
             rows=rows if rows is not None else [(-a * .92, a * .88, h * .72, 2.1, .19), (a * .30, a * .84, h * .42, 2.2, .19), (-a * .90, -a * .40, h * .40, 2.2, .19)], upper_rows=up or [(-a, a, h + 1.5, 2.2, .19), (-a * .3, a * .4, h + 4.0, 2.1, .19)])
    m, top = s.m, s.top
    for x0, x1, w, z0, z1, *how in blocks:
        q = how[0] if how else ''
        for (p, zp), (r_, zr) in zip(s.sheer, s.sheer[1:]):                 # a house that reaches over a step in the deck stands on the lower deck too
            if p == r_ and x0 < p - .5 < x1 and z0 - min(zp, zr) < 4.5 and z0 <= max(zp, zr) + .3 and zp < zr: s.block(x0, p + .1, w, zp - .1, z0 + .1, cut=1.3 if w > 4 else .8)
        s.block(x0, x1, w, z0, z1, cut='round' if 'r' in q else 1.3 if w > 4 else .8, bridge='b' in q, lean=.5 if 'l' in q else 0, roof='black' if 'k' in q else 'plate')
        if 'b' in q: s.windows(x0, x1, w * .45, z1 - 1.25, .7)
        if 'w' in q or 'b' in q: s.platform(x0 + .2, x1 + .2, w * 1.05, z1 - .1, 1.1, cut=1.0, round_='r' in q)
    m.mark('blocks')
    for x, z0, z1, p, q, k, *cas in funnels: s.funnel(x, z0, z1, p, q, (cas[0], cas[1]) if cas else None, k)
    m.mark('funnels')
    for x, z0, z1, r, k, *legs in masts:                                     # legs: how far apart the feet of a tripod stand, how far behind
        f = z0 + (z1 - z0) * .62; s.mast(x, z0, z1, r, k, ((f, 7.5), (z0 + (z1 - z0) * .84, 4.0)))
        if legs:
            w, b, *d = legs
            for y in (w, -w): mast(m, x + b, z0, f, r * .75, r * .6, y=y, n=6, core=1); m.tube([(x + b * .5, y * .5, (z0 + f) / 2), (x, 0, (z0 + f) / 2)], .1, 3)
    m.mark('masts')
    for (x, z, b, k, *y) in main:
        f, r, w, hh, ys, l, cal, tx = KINDS[k]; y = y[0] if y else 0.0; zb = z if z is not None else top(x) + .7
        for sg in ((1, -1) if y else (1,)): s.turret(x, zb, w * .95, hh, (ys, l, cal, tx), sg * b if y else b, (-140, 140) if not y else (-75, 75), plan(f, r, w), up=(-5, 35), y=sg * y, base=max(.7, zb - top(x) + .1), recoil=min(1.0, cal * 3))
    for x, y, z, b, k in second:
        f, r, w, hh, ys, l, cal, tx = KINDS[k]; zb = z if z is not None else top(x) + .3
        for sg in ((1, -1) if y else (1,)): s.turret(x, zb, w * .95, hh, (ys, l, cal, tx), sg * b, (-80, 80), plan(f, r, w), up=(-8, 60), y=sg * y, base=max(.4, zb - top(x) + .1), recoil=.4)
    for x, y, z, b, cal, twin, *l in flak:
        for sg in ((1, -1) if y else (1,)): s.gun(x, z, sg * b if y else b, cal, l[0] if l else (cal * 44 if cal > .06 else 2.4), sg * y, shield=cal > .07, twin=bool(twin), r=1.6 if cal > .07 else .75, up=(-8, 80))
    for x, y, n in tubes:
        for sg in ((1, -1) if y else (1,)): s.tubes(x, n, 7.6, top(x) + .3, 180 if x < 0 else 0, sg * y, moves=False)
    m.mark('guns')
    for x, z, y, l in boats:
        if z < top(x) + .3: y, z = z, y                                    # either order may be written: a boat never lies below the deck
        for sg in ((1, -1) if y else (1,)): s.boat(x, sg * y, z, l if sg > 0 else l * .86, l * .26, l * .125, davit=False)
    for x, y, z, hh, reach, yaw in cranes:
        for sg in ((1, -1) if y else (1,)): crane(m, x, sg * y, z, hh, reach, yaw if sg > 0 else 360 - yaw)
    for x, y, z, r in lights:
        for sg in ((1, -1) if y else (1,)):
            near = any(abs(x - f[0]) < f[3] + 1.5 for f in funnels); u = z - 1.6 if near else s.under(x, y, z)                    # those round a funnel hang on it
            pipe(m, [(x, sg * y, u), (x, sg * y, z)], .3 if z - u > 3 else .22, 5); s.light(x, z, sg * y, r, 90 * sg if y else 0)
            if near:
                f = min(funnels, key=lambda f: abs(x - f[0])); m.box(x - .8, x + .8, sg * min(y, f[4] * .6), sg * (y + .7), z - .15, z) if sg > 0 else m.box(x - .8, x + .8, sg * (y + .7), sg * min(y, f[4] * .6), z - .15, z)
    for x, y, z, w, r in ranges:                                             # directors with their rangefinders
        u = s.under(x, y, z)
        for sg in ((1, -1) if y else (1,)):
            if z - u > .4: pipe(m, [(x, sg * y, u), (x, sg * y, z)], r * .62, 8)
            with m.at((x, sg * y, z)):
                with m.core(1): m.lathe([(r * .8, -.3), (r, 0), (r, r * 1.1), (r * .7, r * 1.45), (0, r * 1.5)], 10)
                m.box(-.4, .4, -w / 2, w / 2, r * .45, r * .45 + .75, True, .12)
        if not y: s.note(x - r, x + r, r, z, z + r * 1.4)
    if catapult:
        x, y, z, l, yaw, air = catapult
        with m.at((x, y, z), rz=yaw):
            with m.core(1): m.box(-l / 2, l / 2, -.75, .75, 0, .7, False)
            m.cyl(1.2, -1.0, 0, 9)
        if air: plane(s, x, y, z + 3.0, yaw)
    for x, z, yaw, cal, l in casemates:                                      # guns in the ship's side
        y = s.width(x, z)
        for sg in (1, -1):
            with m.of('hull'), m.core(1): m.hexa([(x + 2.6, sg * (y - .8), z - 1.1), (x + 1.8, sg * (y + .45), z - 1.1), (x - 1.8, sg * (y + .45), z - 1.1), (x - 2.6, sg * (y - .8), z - 1.1)][::sg], [(x + 2.6, sg * (y - .8), z + 1.1), (x + 1.8, sg * (y + .45), z + 1.1), (x - 1.8, sg * (y + .45), z + 1.1), (x - 2.6, sg * (y - .8), z + 1.1)][::sg])
            with m.at((x, sg * (y + .3), z), rz=sg * yaw):
                with m.of('dark'): m.box(-.3, .5, -1.1, 1.1, -.6, .7)
                with m.core(1): m.lathe([(cal * 2.4, .2), (cal * 2, 1.0), (cal * 1.2, 1.1), (cal * .7, l), (0, l)], 7, 'x', caps=False)
            s.barrels.append((x, sg * y, z, sg * yaw, l, cal, (0,)))
    m.mark('gear')
    free = [q * L for q in (.44, .30, -.33, -.38, -.43) if not any(abs(q * L - g[0]) < 8 for g in main)]
    s.hatches([(x, sg * 1.7 if i % 2 else 0, 1.8, 1.4) for i, x in enumerate(free) for sg in ((1, -1) if i % 2 else (1,))]); s.vents([(x + 2.6, sg * s.width(x, top(x)) * .55) for x in free for sg in (1, -1)], 1.2, .32)
    if extra: extra(s)
    s.deckwork(bow=chain, breakwater=breakwater * L if breakwater else None)
    if len(masts) > 1:
        p, q = masts[0], masts[-1]; e = lambda t: (t[0] - t[4] * (t[2] - t[1]) * .8, t[1] + (t[2] - t[1]) * .8); (xa, za), (xb, zb) = e(p), e(q)
        s.stays([((xa, sg * 1.5, za), (xb, sg * 1.5, zb)) for sg in (1, -1)] + [((xa, 0, za), (a * .93, 0, top(a * .93))), ((xb, 0, zb), (-a * .95, 0, top(-a * .95)))])
    return s.done(screws=screws or (0, B * .22, -B * .22))

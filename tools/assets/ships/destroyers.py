"""Destroyers and large torpedo boats, each from a page of numbers. destroyers.py NAME [--look]; the numbers are in SPEC below.

Z1934, Z1936   German, types 1934/1934A and 1936: read off the side views at german-navy.de (6 pixels a metre, +-0.2 m)
ClassAI, ClassVW, Tribal, ClassJKN    British: overall measures en.wikipedia, positions and heights read off the side views in ONI 201-I, "Index to warships of the British Commonwealth",
Soldati       Italian: ONI 202 (its page for the Maestrale class, of which the Soldati are an improved copy);   Sleipner, Wicher: ONI 204;   Bourrasque: ONI 203 (scan at Wikimedia Commons)
               all by the US Navy, Division of Naval Intelligence, 1942/43 (works of the US government, public domain; scans at ibiblio.org/hyperwar), 3.5 to 23 pixels a metre, +-0.3 to 0.5 m; taken back to 1939 from memory
               ClassVW: the drawing has one funnel left, the thin fore one, the second set of tubes and gun Y are put back from memory
all others     overall measures en.wikipedia or memory; positions along the ship: memory of photographs. The six drawings above showed that my memory puts everything 3 to 8 m too far forward,
               so those numbers are moved by the mean of these errors (see moved()), which leaves +-2 m; heights guessed
breadths of everything on deck, boats, vents and the shape under water: guessed. Tones ours, no pendant numbers, no flags.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from yard import *

GER = GREY
POL = dict(hull=(.53, .56, .56), upper=(.57, .60, .60)); RNH = dict(hull=(.30, .33, .35), upper=(.33, .36, .38)); RNM = dict(hull=(.52, .54, .54), upper=(.56, .58, .58)); FRA = dict(hull=(.44, .47, .49), upper=(.47, .50, .52)); SOV = dict(hull=(.42, .46, .47), upper=(.46, .50, .50))
ITA = dict(hull=(.58, .60, .59), upper=(.62, .64, .63)); NOR = dict(hull=(.45, .48, .49), upper=(.48, .51, .52)); SWE = dict(hull=(.47, .50, .51), upper=(.50, .53, .54))


def destroyer(name, L, B, T, deck, colours, bridge, funnels, masts, guns, tubes, houses=(), boats=(), lights=(), flak=(), platforms=(), rake=(2.2, 2.6, 1.8), stern=(.45, .2), brk=None, vents=(), bow=2.0, low=None, cal=.12, extra=None, mines=True, seen=False):
    """deck: heights (stern, midships, at the forecastle's end, bow); brk: where the forecastle ends. guns: (x, height over its deck, bearing, kind[, length]); kind: s single shield, t twin shield, o open, h one gun in a house, H two guns in a house
    bridge: (x0, x1, half breadth, floors [z over the forecastle]); funnels: (x, top, half length, half breadth, rake); masts: (x, top, rake); tubes: (x, how many)"""
    a = L / 2; d0, d1, d2, d3 = deck; b0, b1, bw, floors = bridge
    s = Ship(name, L, B, T, [(-a, d0), (-a * .3, d1), (brk, d1), (brk, d2), ((brk + a) / 2, d2 + .25), (a, d3)] if brk is not None else [(-a, d0), (0, d1), (a * .5, d2), (a, d3)], colours, fore=(bow, 1.5), aft=(2.6, 2.1), stern=stern, mid=(-.15, .06), rake=rake, low=low,
             rows=[(-a * .92, -a * .42, d1 * .68, 1.8, .16), ((brk or a * .2) + 1, a * .86, d2 * .84, 2.0, .16), (a * .42, a * .78, d2 * .42, 2.2, .16)], upper_rows=[(b0, b1, d2 + 1.3, 1.6, .16), (-a, 0, d1 + 1.4, 2.0, .16)])
    top = s.top; fd = d2
    # houses: the low one that carries tubes and funnels, those the raised guns stand on
    for x0, x1, w, h in houses: s.block(x0, x1, w, None, top((x0 + x1) / 2) + h, cut=.5)
    for x, h, b, k, *l in guns:
        if h > 1 and not any(p[0] <= x <= p[1] and p[3] > h - .3 for p in houses): f = 1 if abs(b) < 90 else -1; x0, x1 = sorted((x + f * 2.4, (b0 - 1 if f > 0 else x - f * 3.2))); s.block(x0, x1, min(2.6, B * .27), None, top(x) + h, cut=.8)
    s.m.mark('houses')
    zs = [fd + z for z in floors]; w = bw * .84
    for i, (z0, z1) in enumerate(zip([None] + zs[:-1], zs)): s.block(b0 + i * .5, b1 - i * .3, w + (bw - w) * min(1, i), z0, z1, bridge=True, lean=0)
    zt = zs[-1]; s.windows(b0, b1 - .3 * (len(zs) - 1), bw * .45, zt - .95); s.platform(b0 + .3, b1 - .3 * len(zs) + .55, bw * 1.08, zt - .1, 1.1); s.platform(b0 - 2.4, b0 + .4, bw * .95, zs[-2] if len(zs) > 1 else zt - 2, .95, legs=[(b0 - 2.0, bw * .7, fd)])
    m_ = (b0 + b1) / 2; s.range(m_ - .6, zt + .1, 3.0, .75); s.block(m_ - 3.0, m_ - 1.9, .9, zt, zt + 1.7, cut=.25); s.light(b0 - 1.0, zs[-2] + .3 if len(zs) > 1 else zt - 1.7, 1.6, .42, 90); s.light(b0 - 1.0, zs[-2] + .3 if len(zs) > 1 else zt - 1.7, -1.6, .42, -90); s.m.mark('bridge')
    for x, zz, p, q, k in funnels: z0 = top(x); s.block(x - p - 1.2, x + p + 1.2, min(q + 1.0, B * .3), None, z0 + 1.5, cut=.6); s.funnel(x, z0 + 1.4, zz, p, q, (z0 + (zz - z0) * .55, .12), k)
    s.m.mark('funnels')
    for i, (x, zz, k) in enumerate(masts):
        z0 = top(x); s.mast(x, z0, zz, .17 if i == 0 else .12, k, ((z0 + (zz - z0) * .74, 4.6), (z0 + (zz - z0) * .60, 2.4)) if i == 0 else ((z0 + (zz - z0) * .8, 2.2),), legs=0)
        if i == 0: xc = x - k * (zz - z0) * .5; s.platform(xc - .1, xc + 1.9, .8, z0 + (zz - z0) * .5, .8, round_=True)
    for x, n in tubes: z = top(x); s.block(x - 1.6, x + 1.6, 1.3, None, z + .55, cut='round'); s.tubes(x, n, 7.4, z + .55)
    for x, z, *y in lights: z0 = top(x); s.block(x - .8, x + .8, .8, None, z0 + z, cut=.2); s.platform(x - 1.2, x + 1.2, 1.2, z0 + z - .1, .75, round_=True); s.light(x, z0 + z + .15, r=.55)
    for x0, x1, w, h in platforms: z = top((x0 + x1) / 2) + h; s.platform(x0, x1, w, z, .9, legs=[(x0 + .8, w * .6, top(x0)), (x1 - .8, w * .6, top(x1))])
    s.m.mark('waist')
    for x, y, l in boats:
        for sg in ((1, -1) if y > 0 else (1,)): s.boat(x, sg * abs(y), top(x) + 1.6, l if sg > 0 else l * .82, 1.8, .85)
    for x, h, b, k, *l in guns:
        n = l[0] if l else cal * 43; z = top(x) + h; arc = (-140, 140)
        if k in 'hH': r = 1.75 if k == 'h' else 2.15; s.turret(x, z + .25, r, 2.3, ((0,) if k == 'h' else (.55, -.55), n, cal, .7), b, arc, base=.25, up=(-10, 40), recoil=.45)
        else: s.gun(x, z, b, cal, n, shield=k != 'o', twin=k == 't', r=1.9 if k == 't' else 1.4, arc=arc, up=(-10, 40))
    for x, y, h, c, b in flak:
        for sg in ((1, -1) if y > 0 else (1,)): s.gun(x, top(x) + h, sg * b if y else b, c, 2.4 if c > .03 else 1.7, sg * y, False, r=.55, up=(-8, 80))
    s.vents(list(vents) or [(x, sg * B * .33) for x in (-a * .22, -a * .5, 3.0) for sg in (1, -1)], .95, .27); s.hatches([(x, 0, 1.4, 1.1) for x in (-a * .80, -a * .88, a * .84)] + [(-a * .62, sg * 1.9, .9, .8) for sg in (1, -1)])
    if mines:
        for y in (1, -1):
            x0, x1 = -a * .97, -a * .55; e = B * .30
            with s.m.of('black'), s.m.fine(): s.m.tube([(x0, y * e * .62, d0 + .1), (x1, y * e, top(x1) + .1)], .07, 3)
            for i in range(3):
                with s.m.at((-a * .95 + i * .9, y * e * .55, d0)), s.m.of('black'), s.m.fine(): s.m.cyl(.25, 0, .8, 7)
    if extra: extra(s)
    s.deckwork(bow=.385, breakwater=a * (.74 if len(guns) > 1 else .66)); f, t = masts[0][1] - 5, masts[0]; x = t[0] - t[2] * (f - top(t[0]))
    end = (masts[1][0], 0, masts[1][1] - .8) if len(masts) > 1 else (-a * .9, 0, d0 + 1); s.stays([((x, 0, f), (a * .9, 0, top(a * .9))), ((x, 0, f), end)] + ([(end, (-a * .92, 0, d0))] if len(masts) > 1 else []) + [((x, 0, f - 2), (x - 4.5, sg * B * .42, top(x - 4.5))) for sg in (1, -1)])
    return s.done(screws=(B * .2, -B * .2))


SPEC = dict(
    # Germany
    Z1934=dict(L=119.0, B=11.3, T=4.23, deck=(3.1, 3.1, 5.3, 5.4), brk=14.0, colours=GER, bridge=(20, 28.6, 3.1, (3.1, 4.7, 6.8)), funnels=[(16.2, 15.0, 2.2, 1.45, .03), (-1.4, 13.0, 1.9, 1.35, .03)], masts=[(20.2, 29.0, .08), (-21.0, 14.2, .07)], cal=.127, rake=(1.0, 2.4, 1.8),
               guns=[(39.6, .1, 0, 'h', 5.5), (33.0, 2.2, 0, 'h', 5.5), (-25.6, 2.0, 0, 'h', 5.5), (-35.6, 2.0, 180, 'h', 5.5), (-42.2, .1, 180, 'h', 5.5)], tubes=[(8.0, 4), (-14.6, 4)], houses=[(-38.6, -21.0, 2.4, 2.0), (-33.0, -28.0, 2.0, 4.1), (-20.6, 13.6, 2.2, .7), (31.0, 38.0, 2.6, 2.2)], boats=[(14.6, 4.0, 7.2), (-7.0, 3.6, 5.2)],
               platforms=[(-10.2, -4.0, 2.2, 4.6), (-33.6, -27.4, 2.3, 4.2)], flak=[(-32.2, 1.2, 4.3, .037, 120), (-28.6, 1.2, 4.3, .037, 60), (22.0, 3.6, .1, .02, 60), (-8.4, 1.4, 4.8, .02, 100)]),
    Z1936=dict(L=123.4, B=11.8, T=4.0, deck=(2.5, 2.5, 4.9, 5.9), brk=12.6, colours=GER, bridge=(20, 29.5, 3.2, (2.6, 3.9, 6.2)), funnels=[(15.2, 12.6, 2.4, 1.5, .03), (-2.6, 11.0, 1.9, 1.35, .03)], masts=[(20.0, 26.5, .06), (-33.2, 13.0, .05)], cal=.127, rake=(1.2, 2.4, 1.8), bow=1.9,
               guns=[(41.5, .1, 0, 'h', 5.5), (34.5, 2.2, 0, 'h', 5.5), (-28.6, 2.1, 0, 'h', 5.5), (-39.0, 2.1, 180, 'h', 5.5), (-45.6, .1, 180, 'h', 5.5)], tubes=[(5.6, 4), (-18.0, 4)], houses=[(-42.0, -23.6, 2.5, 2.1), (-34.8, -31.6, 1.9, 4.2), (-23, 12, 2.2, .8), (31.5, 38.0, 2.6, 2.2)], boats=[(14.5, 4.2, 8.0), (-10, 3.7, 5.6)],
               platforms=[(-12.0, -8.4, 1.9, 3.6), (-35.2, -31.2, 2.2, 4.3), (-7.0, -4.0, 1.6, 5.4)], flak=[(-34.4, 1.3, 4.4, .037, 130), (-32.0, 1.3, 4.4, .037, 50), (22.0, 3.8, .1, .02, 60), (-10.6, 1.0, 3.8, .02, 100)]),
    # Poland (measures: en.wikipedia; Grom: memory)
    Wicher=dict(L=106.9, B=10.5, T=3.5, deck=(2.6, 2.6, 5.6, 6.6), brk=8.0, colours=POL, bridge=(14.0, 20.6, 2.9, (2.6, 4.6, 7.0)), funnels=[(10.2, 12.8, 1.5, 1.15, .16), (2.0, 12.0, 1.4, 1.1, .16), (-4.6, 11.4, 1.4, 1.1, .16)], masts=[(13.2, 25.6, .16), (-28.0, 16.4, .12)], cal=.13, seen=True,
                guns=[(31.0, .4, 0, 's', 5.2), (24.8, 2.4, 0, 's', 5.2), (-33.4, 2.2, 180, 's', 5.2), (-39.0, .2, 180, 's', 5.2)], tubes=[(-11.0, 3), (-24.4, 3)], houses=[(-37.0, -27.0, 2.3, 2.2), (17.0, 28.6, 2.4, 2.2), (-3.4, 8.0, 2.2, 3.2)], boats=[(5.4, 3.9, 7.0), (-1.6, 3.9, 5.6)], lights=[(-17.6, 2.2)], flak=[(-29.4, 1.4, 2.3, .04, 90), (15.4, 3.2, 2.6, .0132, 60)]),
    Grom=dict(L=114.0, B=11.3, T=3.3, deck=(2.9, 2.9, 5.6, 6.8), brk=9.0, colours=POL, bridge=(20.5, 29.5, 3.2, (2.6, 4.9, 7.0)), funnels=[(13.4, 13.6, 3.0, 1.7, .10)], masts=[(18.6, 25.0, .08), (-21.8, 14.0, .05)], rake=(3.0, 3.0, 2.0),
              guns=[(42.6, .1, 0, 's', 6.0), (35.6, 2.4, 0, 't', 6.0), (-28.8, 2.4, 180, 't', 6.0), (-38.8, .1, 180, 't', 6.0)], tubes=[(-1.4, 3), (-12.6, 3)], houses=[(-33.0, -20.6, 2.5, 2.4), (33, 39.4, 2.6, 2.4), (-20, 8, 2.0, .6)], boats=[(8.8, 4.0, 7.6), (3.6, 3.8, 5.8)], lights=[(-7.2, 2.4)], flak=[(-23.2, 0, 2.5, .04, 180), (22.6, 3.4, 2.7, .04, 60)]),
    # Royal Navy
    ClassAI=dict(L=98.5, B=10.1, T=3.8, deck=(2.3, 2.4, 4.9, 5.6), brk=12.6, colours=RNH, bridge=(12.6, 22.0, 2.9, (2.4, 4.0, 6.2)), funnels=[(8.2, 10.8, 1.6, 1.15, .08), (-3.8, 9.8, 1.6, 1.2, .08)], masts=[(11.4, 24.0, .10), (-19.0, 9.0, .10)], cal=.12, rake=(.4, 2.6, 1.6), seen=True,
                 guns=[(33.4, .3, 0, 's', 5.0), (26.4, 2.3, 0, 's', 5.0), (-33.0, 2.8, 180, 's', 5.0), (-40.2, .2, 180, 's', 5.0)], tubes=[(-11.0, 4), (-21.6, 4)], houses=[(-37.4, -25.6, 2.2, 2.8), (17.0, 29.6, 2.4, 2.3)], boats=[(5.4, 3.7, 7.6), (9.2, 3.8, 5.0)], lights=[(-16.4, 2.8)], flak=[(2.4, 0, 2.6, .0127, 60)], extra=lambda s: s.block(.4, 4.0, 1.4, None, 5.0, cut=.3)),
    ClassVW=dict(L=95.1, B=9.0, T=3.3, deck=(2.8, 2.8, 5.1, 5.7), brk=17.6, colours=RNH, bridge=(17.8, 24.2, 2.7, (2.2, 4.0, 6.0)), funnels=[(12.2, 11.4, .85, .85, .06), (3.4, 9.2, 1.4, 1.1, .06)], masts=[(17.2, 22.0, .06), (-14.8, 13.0, .02)], cal=.102, rake=(.5, 2.4, 1.6), seen=True,
                 guns=[(34.0, .3, 0, 's', 4.6), (25.6, 2.3, 0, 's', 4.6), (-32.0, 2.3, 180, 's', 4.6), (-39.6, .2, 180, 's', 4.6)], tubes=[(-9.2, 3), (-19.0, 3)], houses=[(-36.2, -28.4, 1.9, 2.3), (21.6, 30.0, 2.2, 2.3)], boats=[(8.6, 3.4, 7.2), (14.4, 3.5, 5.0)], lights=[(-14.2, 2.2)], flak=[(-4.4, 0, 1.9, .04, 90)], extra=lambda s: s.block(-5.6, -3.2, 1.2, None, 4.7, cut=.3)),
    Tribal=dict(L=115.1, B=11.1, T=4.0, deck=(3.1, 3.1, 5.8, 7.2), brk=10.2, colours=RNH, bridge=(10.4, 22.6, 3.3, (2.4, 4.4, 6.3)), funnels=[(6.6, 13.0, 2.0, 1.3, .08), (-6.6, 11.6, 1.5, 1.2, .08)], masts=[(9.2, 26.6, .02), (-22.8, 11.0, .06)], rake=(2.8, 3.0, 1.0), seen=True,
                guns=[(37.8, .3, 0, 't', 5.4), (28.0, 2.7, 0, 't', 5.4), (-35.6, 3.3, 180, 't', 5.4), (-46.4, .3, 180, 't', 5.4)], tubes=[(-13.4, 4)], houses=[(-42.0, -18.0, 2.6, 3.2), (22.0, 34.0, 2.7, 2.6), (-9.8, 8.4, 2.4, 1.6)], boats=[(1.4, 4.1, 7.8), (-3.4, 4.0, 5.6)], lights=[(-26.0, 5.6)], flak=[(-20.0, 0, 3.3, .04, 180), (-.6, 2.0, 2.0, .0127, 90)]),
    ClassJKN=dict(L=108.7, B=10.9, T=4.0, deck=(2.5, 2.5, 5.3, 7.2), brk=13.0, colours=RNH, bridge=(10.2, 22.6, 3.2, (2.4, 4.4, 6.4)), funnels=[(3.6, 12.6, 2.7, 1.55, .05)], masts=[(8.4, 27.4, .08), (-19.4, 11.6, .05)], rake=(2.0, 2.8, 1.2), seen=True,
                  guns=[(35.4, .4, 0, 't', 5.4), (27.0, 2.8, 0, 't', 5.4), (-38.4, 2.9, 180, 't', 5.4)], tubes=[(-10.6, 5), (-23.6, 5)], houses=[(-43.4, -28.0, 2.5, 2.8), (20.0, 32.0, 2.7, 2.8), (-7.0, 1.0, 2.2, 2.4)], boats=[(8.0, 4.2, 7.8), (1.4, 4.0, 5.0)], lights=[(-18.0, 4.2)], flak=[(-3.0, 0, 2.5, .04, 180), (-15.0, 2.0, 2.0, .0127, 90)], platforms=[(-19.8, -13.6, 2.4, 2.6)]),
    # France
    Bourrasque=dict(L=106.0, B=9.7, T=3.5, deck=(3.0, 3.0, 5.7, 6.6), brk=7.0, colours=FRA, bridge=(14.6, 21.4, 2.8, (2.8, 4.6, 7.8)), funnels=[(10.2, 13.4, 1.25, 1.05, .18), (2.2, 12.8, 1.25, 1.05, .18), (-4.4, 12.0, 1.25, 1.05, .18)], masts=[(13.6, 27.0, .13), (-27.4, 18.0, .11)], cal=.13, rake=(3.0, 2.6, -1.2), seen=True,
                    guns=[(32.4, .4, 0, 's', 5.0), (25.6, 2.8, 0, 's', 5.0), (-32.8, 2.2, 180, 's', 5.0), (-39.4, .3, 180, 's', 5.0)], tubes=[(-10.0, 3), (-23.0, 3)], houses=[(-36.6, -27.0, 2.2, 2.2), (17.6, 28.8, 2.3, 2.6), (-3.6, 7.0, 1.9, 3.0)], boats=[(5.6, 3.7, 7.0), (-1.4, 3.7, 5.6)], lights=[(-17.4, 2.0)], flak=[(-29.0, 1.4, 2.3, .037, 90)]),
    Chacal=dict(L=126.8, B=11.1, T=4.1, deck=(3.2, 3.2, 5.8, 7.0), brk=19.6, colours=FRA, bridge=(27.4, 34.4, 3.1, (2.5, 4.9, 7.0)), funnels=[(22.6, 14.8, 1.7, 1.25, .05), (12.4, 13.8, 1.6, 1.2, .05), (2.6, 12.8, 1.6, 1.2, .05)], masts=[(26.4, 27.0, .06), (-27.6, 16.0, .05)], cal=.13,
                guns=[(46.4, .1, 0, 's', 5.2), (39.4, 2.3, 0, 's', 5.2), (-10.6, .8, 180, 's', 5.2), (-35.4, 2.3, 180, 's', 5.2), (-44.6, .1, 180, 's', 5.2)], tubes=[(-4.0, 3), (-20.6, 3)], houses=[(-39.8, -29.0, 2.4, 2.3), (37.4, 43.6, 2.6, 2.3), (-13, -8.4, 2.0, .8)], boats=[(17.4, 4.0, 7.6), (7.4, 4.0, 6.4)], lights=[(-26.0, 2.6)], flak=[(-31.6, 1.5, 2.4, .037, 90)]),
    Guepard=dict(L=130.2, B=11.8, T=4.5, deck=(3.3, 3.3, 6.0, 7.4), brk=18.0, colours=FRA, bridge=(27.0, 34.4, 3.2, (2.5, 4.9, 7.0)), funnels=[(22.0, 14.6, 1.6, 1.25, .07), (15.6, 14.4, 1.6, 1.25, .07), (-4.4, 13.2, 1.6, 1.2, .07), (-10.8, 13.0, 1.6, 1.2, .07)], masts=[(25.8, 27.0, .07), (-29.4, 16.0, .05)], cal=.138,
                 guns=[(47.4, .1, 0, 's', 5.6), (40.2, 2.3, 0, 's', 5.6), (-17.4, .9, 180, 's', 5.6), (-36.6, 2.3, 180, 's', 5.6), (-46.0, .1, 180, 's', 5.6)], tubes=[(5.4, 3), (-25.0, 3)], houses=[(-41.0, -30.6, 2.5, 2.3), (38.2, 44.4, 2.7, 2.3), (-20, -15, 2.1, .9)], boats=[(11.4, 4.2, 7.8), (-.4, 4.2, 6.4)], lights=[(1.0, 2.8)], flak=[(-32.6, 1.5, 2.4, .037, 90)]),
    Fantasque=dict(L=132.4, B=12.0, T=4.5, deck=(3.2, 3.2, 6.0, 7.6), brk=16.0, colours=FRA, bridge=(25.6, 33.6, 3.4, (2.6, 5.0, 7.4)), funnels=[(20.0, 14.6, 2.6, 1.6, .10), (-6.6, 13.4, 2.4, 1.6, .10)], masts=[(24.0, 27.0, .08), (-27.0, 15.0, .05)], cal=.138, rake=(3.2, 3.0, 2.0),
                   guns=[(47.6, .1, 0, 's', 6.6), (39.8, 2.4, 0, 's', 6.6), (-18.0, 2.2, 180, 's', 6.6), (-36.8, 2.4, 180, 's', 6.6), (-46.8, .1, 180, 's', 6.6)], tubes=[(9.6, 3), (.8, 3), (-28.0, 3)], houses=[(-41.6, -32.6, 2.6, 2.4), (37.4, 44.4, 2.8, 2.4), (-21.0, -13.0, 2.4, 2.2)], boats=[(14.6, 4.3, 7.8), (4.8, 4.4, 6.4)], lights=[(-11.4, 4.0)], flak=[(-32.8, 1.6, 2.5, .037, 90), (27.0, 3.8, .2, .0132, 60)]),
    # Soviet Union
    Novik=dict(L=98.0, B=9.3, T=3.2, deck=(2.7, 2.7, 4.9, 6.0), brk=22.0, colours=SOV, bridge=(24.0, 29.6, 2.4, (2.3, 4.4)), funnels=[(17.6, 11.6, 1.5, 1.0, .02), (8.2, 11.6, 1.5, 1.0, .02), (-1.2, 11.6, 1.5, 1.0, .02)], masts=[(22.8, 21.0, .05), (-19.0, 17.0, .05)], cal=.102,
               guns=[(38.6, .1, 0, 's', 6.0), (-23.4, .3, 180, 's', 6.0), (-32.0, .1, 180, 's', 6.0), (-39.4, .1, 180, 's', 6.0)], tubes=[(3.4, 3), (-7.6, 3), (-14.4, 3)], houses=[(-22.0, -17.6, 1.7, 2.1)], boats=[(12.8, 3.5, 6.8), (22.4, 3.0, 5.2)], lights=[(-11.0, 2.2)], flak=[(-20.2, 0, 2.2, .076, 180)]),
    Gnevny=dict(L=112.8, B=10.2, T=3.8, deck=(2.9, 2.9, 5.6, 7.4), brk=14.6, colours=SOV, bridge=(21.6, 30.0, 3.1, (2.5, 4.8, 7.2)), funnels=[(14.8, 13.8, 2.3, 1.45, .08), (-1.0, 12.4, 2.1, 1.35, .08)], masts=[(20.0, 26.0, .08), (-22.8, 14.0, .05)], cal=.13, rake=(3.2, 3.0, 2.0),
                guns=[(42.0, .1, 0, 's', 6.5), (35.4, 2.4, 0, 's', 6.5), (-29.4, 2.4, 180, 's', 6.5), (-39.0, .1, 180, 's', 6.5)], tubes=[(7.2, 3), (-10.4, 3)], houses=[(-34.0, -24.4, 2.3, 2.4), (33.2, 39.4, 2.5, 2.4), (-9, -4.4, 1.7, 1.6)], boats=[(12.4, 3.8, 7.6), (-5.4, 3.7, 5.8)], lights=[(-17.6, 2.8)], flak=[(-26.2, 0, 2.5, .076, 180), (-20.8, 1.4, 2.5, .045, 90)]),
    Leningrad=dict(L=127.5, B=11.7, T=4.1, deck=(3.1, 3.1, 5.9, 7.4), brk=16.0, colours=SOV, bridge=(26.0, 34.6, 3.4, (2.6, 5.0, 7.6)), funnels=[(15.8, 14.6, 2.2, 1.5, .06), (-7.2, 13.4, 2.0, 1.45, .06)], masts=[(24.6, 28.0, .07), (-27.0, 15.0, .05)], cal=.13, rake=(3.2, 3.0, 2.0),
                   guns=[(48.2, .1, 0, 's', 6.5), (41.0, 2.4, 0, 's', 6.5), (21.6, .2, 0, 's', 6.5), (-34.2, 2.4, 180, 's', 6.5), (-44.6, .1, 180, 's', 6.5)], tubes=[(5.6, 4), (-17.0, 4)], houses=[(-39.4, -28.6, 2.6, 2.4), (39, 45.4, 2.7, 2.4)], boats=[(11.0, 4.2, 7.8), (-1.6, 4.2, 6.0)], lights=[(-11.6, 3.0)], flak=[(-30.8, 0, 2.5, .076, 180), (-23.4, 1.6, .8, .045, 90)]),
    # Italy
    Soldati=dict(L=106.7, B=10.2, T=3.6, deck=(2.2, 2.2, 4.3, 5.4), brk=10.6, colours=ITA, bridge=(12.8, 24.8, 3.0, (2.6, 4.4)), funnels=[(7.0, 11.4, 2.3, 1.5, 0)], masts=[(13.4, 23.0, .06), (-28.4, 18.2, .06)], rake=(2.4, 2.8, 1.0), seen=True,
                 guns=[(30.8, .3, 0, 't', 5.0), (-33.2, 2.6, 180, 't', 5.0)], tubes=[(-9.4, 3), (-22.0, 3)], houses=[(-40.0, -30.0, 2.4, 2.6), (-3.4, 11.4, 2.2, 2.0)], boats=[(1.6, 3.8, 6.4), (8.6, 3.8, 6.4)], lights=[], flak=[(-1.6, 2.0, 2.2, .02, 90), (18.0, 3.4, 2.7, .02, 60), (-37.0, 1.6, 2.7, .02, 120)],
                 extra=lambda s: (s.block(-18.6, -15.0, 1.6, None, 4.8, cut='round'), s.gun(-16.8, 4.8, 180, .12, 1.9, r=1.0), s.block(14.0, 16.4, 1.1, 8.6, 13.4, cut='round'), s.range(15.2, 13.4, 3.6, 1.1), s.block(4.0, 10.6, 1.9, 3.6, 6.8, lean=.4))),
    Navigatori=dict(L=107.3, B=10.2, T=3.6, deck=(2.9, 2.9, 5.6, 6.8), brk=16.0, colours=ITA, bridge=(22.6, 30.4, 3.1, (2.6, 5.0, 7.6)), funnels=[(16.8, 14.6, 2.0, 1.35, .04), (-5.4, 12.6, 2.0, 1.35, .04)], masts=[(21.4, 26.0, .06), (-24.0, 14.0, .05)],
                    guns=[(38.4, .1, 0, 't', 6.0), (1.6, 1.4, 180, 't', 6.0), (-31.0, 2.3, 180, 't', 6.0)], tubes=[(9.2, 3), (-14.6, 3)], houses=[(-36.0, -24.0, 2.3, 2.3), (-1.4, 4.8, 2.1, 1.4)], boats=[(13.6, 3.8, 7.4), (-10.0, 3.7, 5.6)], lights=[(-20.0, 2.6)], flak=[(-26.4, 1.5, 2.4, .037, 100)]),
    Turbine=dict(L=93.2, B=9.2, T=3.0, deck=(2.6, 2.6, 5.0, 6.2), brk=15.6, colours=ITA, bridge=(20.6, 27.0, 2.6, (2.4, 4.5, 6.3)), funnels=[(15.6, 12.4, 1.6, 1.1, .03), (2.4, 11.0, 1.5, 1.05, .03)], masts=[(19.6, 22.0, .05), (-18.0, 12.5, .04)],
                 guns=[(34.0, .1, 0, 't', 5.4), (-27.0, 2.0, 180, 't', 5.4)], tubes=[(-5.6, 3), (-14.6, 3)], houses=[(-31.4, -21.0, 2.0, 2.0)], boats=[(11.4, 3.4, 6.8), (6.4, 3.4, 5.4)], lights=[(-10.2, 2.2)], flak=[(-23.2, 1.4, 2.1, .04, 100)]),
    # Norway, Sweden (memory)
    Sleipner=dict(L=74.3, B=7.8, T=2.1, deck=(1.9, 1.9, 4.0, 4.6), brk=13.6, colours=NOR, bridge=(14.0, 22.4, 2.5, (2.2, 3.4, 5.0)), funnels=[(5.0, 10.2, 2.0, 1.2, .02)], masts=[(14.0, 23.0, .08), (-7.2, 9.8, .02)], cal=.102, rake=(1.4, 1.8, .8), seen=True,
                  guns=[(23.8, .2, 0, 's', 3.6), (-17.4, 2.5, 180, 's', 3.6), (-22.6, .2, 180, 's', 3.6)], tubes=[(-3.4, 2)], houses=[(-20.8, -13.8, 1.9, 2.4), (-13.8, 1.0, 1.7, 1.6), (1.6, 13.0, 1.9, 2.0)], boats=[(11.0, 2.9, 5.6)], lights=[], flak=[(-9.4, 0, 1.7, .04, 180)]),
    Draug=dict(L=69.2, B=7.3, T=2.9, deck=(2.2, 2.2, 4.2, 5.0), brk=19.0, colours=NOR, bridge=(20.0, 23.8, 2.0, (2.2, 3.6)), funnels=[(13.6, 9.8, 1.0, .85, .02), (5.8, 9.8, 1.0, .85, .02), (-2.0, 9.8, 1.0, .85, .02)], masts=[(18.6, 17.0, .04), (-15.4, 15.0, .04)], cal=.076,
               guns=[(28.6, .1, 0, 'o', 3.6), (-12.2, .1, 180, 'o', 3.6), (-27.0, .1, 180, 'o', 3.6)], tubes=[(-7.0, 1), (-19.6, 1)], boats=[(9.6, 2.7, 5.6)], lights=[(-10.0, 1.8)], extra=lambda s: [s.gun(x, None, sg * 90, .076, 3.4, sg * 2.7, False, r=.7) for x in (17.0, 2.0) for sg in (1, -1)], stern=(.3, .1), rake=(.3, 1.8, 1.6)),
    Goteborg=dict(L=94.6, B=9.0, T=3.0, deck=(2.6, 2.6, 5.2, 6.4), brk=16.0, colours=SWE, bridge=(19.8, 26.6, 2.8, (2.4, 4.6, 6.4)), funnels=[(15.4, 12.6, 1.7, 1.1, .05), (-1.8, 11.4, 1.7, 1.1, .05)], masts=[(18.8, 22.0, .06), (-19.4, 13.0, .04)],
                  guns=[(34.8, .1, 0, 's', 5.4), (6.8, 1.6, 180, 's', 5.4), (-33.4, .1, 180, 's', 5.4)], tubes=[(-9.4, 3), (-17.0, 3)], houses=[(-28.4, -21.4, 2.0, 2.1), (4.4, 9.2, 1.8, 1.6)], boats=[(12.2, 3.4, 6.8)], lights=[(-13.2, 2.2)], flak=[(-24.6, 1.2, 2.2, .04, 130), (2.6, 0, 1.0, .04, 90)]),
)


def moved(L, **q):
    """the arrangement of a ship drawn from memory, moved aft by the mean error found on those that could be measured: 7 per cent of the length amidships, 4 at the ends"""
    f = lambda x: x - L * at([(-.5, .025), (-.36, .028), (-.25, .042), (-.08, .045), (0, .07), (.28, .07), (.40, .045), (.5, .03)], x / L); g = lambda T, n=1: [tuple(f(v) if i < n else v for i, v in enumerate(t)) for t in T]
    q['brk'] = q['brk'] - L * .02 if q.get('brk') is not None else None; b = q['bridge']; q['bridge'] = (f(b[0]), f(b[1]), *b[2:]); q['funnels'] = [(f(x), z * .94, *r) for x, z, *r in q['funnels']]
    for k in ('masts', 'guns', 'tubes', 'boats', 'lights', 'flak'): q[k] = g(q.get(k, ()))
    for k in ('houses', 'platforms'): q[k] = g(q.get(k, ()), 2)
    q.pop('extra', None) if q.get('extra') and L not in (69.2,) else None; return dict(L=L, **q)


def make(name='Z1934'): return destroyer(name, **(SPEC[name] if SPEC[name].get('seen') or name in ('Z1934', 'Z1936') else moved(**SPEC[name])))


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); n = [a for a in sheet.args() if a and a[0] != '-'][0]; done(make(n), SPEC[n]['L'], 2048 if SPEC[n]['L'] > 100 else 1024)

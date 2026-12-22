"""Aircraft carriers of the Royal Navy, 1939 and 1940. carriers.py NAME [--look]; SPEC below.

ArkRoyal 243.8 x 28.9 x 8.5 m;  Courageous 239.8 x 27.6 x 8.4 m (Courageous, Glorious; near enough for Furious, Eagle, Bearn)      en.wikipedia
Illustrious 229.6 x 29.2 x 8.8 m (from May 1940): read off the side and deck views in ONI 201, "Recognition manual, United Kingdom naval vessels", US Navy, Division of Naval Intelligence
(public domain; scan at ibiblio.org/hyperwar), 5.2 pixels a metre, +-0.4 m
the other two: where the island, funnel, lifts and guns stand: memory of photographs, +-4 m; heights of the flight decks: memory, +-1 m. No aircraft on deck: place `load` takes CarrierDeckload (deckload.py). No marks except the plain white lines
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from capital import *
from royal_navy import HOME
from ship import funnel as stack


def carrier(name, L, B, T, hull, deck, island, chimney, mast_, lifts, guns, flak=(), low=None, legs=True, rake=(3.0, 4.0, 4.0)):
    """hull: sheer of the hull proper; deck: (x0, x1, half breadth, z) of the flight deck; low: (x0, x1, half breadth, z) of a second one below its fore end; island: boxes (x0, x1, half breadth, z0, z1) about y = -its distance"""
    s = Ship(name, L, B, T, hull, HOME, 'plate', fore=(1.9, 1.5), aft=(2.4, 2.0), stern=(.55, .2), mid=(-.18, .12), rake=rake, big=True, boot=(-.7, .6), rows=[(-L * .46, L * .42, 6.2, 2.3, .2), (-L * .42, L * .40, 9.4, 2.3, .2)], upper_rows=[(-L * .4, L * .4, 14.6, 4.0, .4)],
             extra={'flight': sea.steel_deck('flight', (.27, .285, .29))}); m = s.m
    x0, x1, w, z = deck; top = max(h for _, h in hull)
    s.block(x0 + L * .07, x1 - L * .09, B * .47, None, z - .5, cut=3.0, roof='plate')                         # the hangar's sides
    half = [(x1, w * .55), (x1 - L * .05, w * .82), (x1 - L * .14, w), (x0 + L * .08, w), (x0, w * .80)]
    block(m, half, z - .7, z, 0, 'paint', 'flight', bottom=True); s.note(x0, x1 - L * .05, w * .94, z - .8, z, mat='flight', weight=5)
    for q in (.10, .055, .02) if legs else ():                                                                                    # legs under the two ends
        for sg in (1, -1): xa, xb = x0 + L * q, x1 - L * q; pipe(m, [(xa, sg * w * .6, s.top(xa)), (xa, sg * w * .7, z - .6)], .3, 5); pipe(m, [(xb, sg * w * .35, s.top(min(xb, L * .47))), (xb, sg * w * .5, z - .6)], .3, 5)
    with m.of('white'):
        for y in (0.0,): m.quad((x0 + 4, y - .3, z + .03), (x1 - 4, y - .3, z + .03), (x1 - 4, y + .3, z + .03), (x0 + 4, y + .3, z + .03))
        for x in (x0 + L * .06, x1 - L * .16): m.quad((x, -w * .8, z + .03), (x + .5, -w * .8, z + .03), (x + .5, w * .8, z + .03), (x, w * .8, z + .03))
    for x, l, b in lifts:
        with m.of('dark'):
            for a, c, d, e in ((x - l / 2, x + l / 2, -b / 2, -b / 2 + .18), (x - l / 2, x + l / 2, b / 2 - .18, b / 2), (x - l / 2, x - l / 2 + .18, -b / 2, b / 2), (x + l / 2 - .18, x + l / 2, -b / 2, b / 2)): m.quad((a, d, z + .03), (c, d, z + .03), (c, e, z + .03), (a, e, z + .03))
    for x in [x0 + L * (.10 + .05 * i) for i in range(5)]:
        with m.of('steel'), m.fine(): m.tube([(x, -w * .85, z + .12), (x, w * .85, z + .12)], .05, 3)
    if low: a, b, c, d = low; block(m, [(b, c * .35), (b - L * .05, c * .75), (b - L * .12, c), (a, c)], d - .6, d, 0, 'paint', 'flight', bottom=True); s.note(a, b - L * .05, c * .8, d - .6, d, mat='flight', weight=4)
    m.mark('flight deck')
    y, boxes = island
    with m.at((0, y, 0)):
        for i, (a, b, c, d, e) in enumerate(boxes):
            block(m, [(b, c * .5), (b - 1.5, c), (a + 1.0, c), (a, c * .6)], d, e, .2 if i else 0, 'paint', 'plate'); s.note(a, b, c, d, e, y, weight=3)
            if i == len(boxes) - 1: bulwark(m, [(b, c * .5), (b - 1.5, c), (a + 1.0, c), (a, c * .6)], e, 1.1)
        a, b, c, d = chimney; stack(m, a, z, b, c, d, (z + (b - z) * .5, .3)); s.note(a - c, a + c, d, z, b, y, weight=4)
        q, h, r, legs = mast_; mast(m, q, z, h, r, r * .5); yard(m, q, z + (h - z) * .7, 9.0, .08); yard(m, q, z + (h - z) * .85, 5.0, .06)
        for k in (1.6, -1.6) if legs else (): mast(m, q - 3.0, z, z + (h - z) * .6, r * .7, r * .5, y=k, core=1, n=6); m.tube([(q - 1.5, k * .5, z + (h - z) * .3), (q, 0, z + (h - z) * .3)], .1, 3)
        with m.at((boxes[-1][1] - 3.5, 0, boxes[-1][4])): m.cyl(1.2, 0, 2.0, 9); m.box(-.4, .4, -2.6, 2.6, .8, 1.5, True, .1)
        s.light(a + c + 2.0, z + 6.0, 0, .8)
    s.poles.append((q, z, h, r * 1.6)); s.M.place('smoke', (a, y, b + .4)); s.M.place('load', (x0 + 70.0, 0, z + .04)); m.mark('island')
    for x, gz, k, b in guns:
        for sg in (1, -1):
            yy = w * .90; r_ = KINDS[k][1]
            with m.at((x, sg * yy, 0)), m.core(2): m.lathe([(0, gz - 3.4), (2.2, gz - 2.6), (3.2, gz - .5), (3.2, gz)], 10)
            f, r, ww, hh, ys, l, cal, tx = KINDS[k]; s.turret(x, gz + .3, ww * .95, hh, (ys, l, cal, tx), sg * b, (-80, 80), plan(f, r, ww), up=(-5, 80), y=sg * (yy + .4), base=.4, recoil=.4)
    for x, fz, cal, b in flak:
        for sg in (1, -1): s.gun(x, fz, sg * b, cal, 4.6 if cal > .06 else 2.0, sg * (w - .8), shield=cal > .06, twin=cal < .06, r=1.2, up=(-8, 80))
    for x in (-L * .30, -L * .24, L * .20):
        for sg in (1, -1): s.boat(x, sg * (B * .47 + 1.0), hull[0][1] + 2.4, 9.0, 2.5, 1.1, davit=False)
    m.mark('gear'); s.deckwork(bow=.44, anchors=True); return s.done(screws=(0, B * .24, -B * .24))


SPEC = dict(
    ArkRoyal=dict(L=243.8, B=28.9, T=8.5, hull=[(-122, 11.0), (0, 11.4), (80, 12.0), (122, 14.6)], deck=(-124, 116, 14.4, 19.6), island=(-12.4, [(6, 34, 2.4, 19.6, 25.0), (14, 32, 2.2, 25.0, 29.0), (19, 30, 1.9, 29.0, 32.0)]), chimney=(9.6, 34.0, 4.2, 2.2), mast_=(17.0, 48.0, .5, True), lifts=[(74, 14, 7.6), (4, 14, 7.6), (-58, 14, 7.6)],
                  guns=[(64, 16.2, '11D', 60), (54, 16.2, '11D', 80), (-56, 16.2, '11D', 100), (-67, 16.2, '11D', 120)], flak=[(-24, 19.7, .04, 100), (40, 19.7, .04, 80)]),
    Courageous=dict(L=239.8, B=27.6, T=8.4, hull=[(-120, 7.4), (0, 8.6), (62, 9.4), (120, 11.6)], deck=(-120, 58, 15.0, 18.4), low=(56, 100, 9.0, 13.2), island=(-13.6, [(2, 30, 2.4, 18.4, 23.4), (12, 28, 2.2, 23.4, 27.4), (16, 26, 1.9, 27.4, 30.4)]), chimney=(5.6, 32.0, 4.4, 2.4), mast_=(14.6, 46.0, .5, True), lifts=[(46, 14, 14), (-46, 14, 14)],
                    guns=[(-34, 12.6, '13D', 90), (-74, 12.6, '13D', 110), (70, 9.8, '13D', 70)], flak=[(20, 18.5, .04, 80), (-60, 18.5, .04, 100)]),
    Illustrious=dict(L=229.6, B=29.2, T=8.8, hull=[(-114.8, 9.4), (0, 9.6), (60, 9.8), (92, 11.4), (114.8, 12.0)], deck=(-114, 104, 14.6, 12.4), island=(-13.0, [(-4.2, 35, 2.4, 12.4, 17.6), (2.0, 34.6, 2.3, 17.6, 19.6), (26, 34.6, 2.4, 19.6, 21.6)]), chimney=(13.8, 27.6, 5.0, 2.2), mast_=(23.2, 44.0, .5, True), lifts=[(72, 14, 7), (-85, 14, 7)],
                     guns=[(75.0, 10.6, '11D', 60), (67.6, 10.6, '11D', 80), (-81.6, 10.6, '11D', 100), (-89.0, 10.6, '11D', 120)], flak=[(-14, 12.5, .04, 100), (44, 12.5, .04, 80)], legs=False),
)


def make(name='ArkRoyal'): return carrier(name, **SPEC[name])


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); n = [a for a in sheet.args() if a and a[0] != '-'][0]; done(make(n), SPEC[n]['L'], 2048)

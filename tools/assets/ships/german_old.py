"""Schleswig-Holstein and her sister Schlesien, training ships of the German navy, as in September 1939.
Run: tools/assets/blender tools/assets/ships/german_old.py [Schlesien] [--look]

length 127.6, beam 22.2, draught 8.25; four 28 cm guns in two turrets, ten 15 cm in the sides, 10.5 cm against aircraft        en.wikipedia
lengths and heights along the ship: read off the side view at german-navy.de (page "Schleswig-Holstein", 5.5 pixels a metre, +-0.4 m) and compared with
a photograph from the side after the refit (Bundesarchiv, en.wikipedia); breadths of the deck: the plan of 1906 in Brassey's (en.wikipedia), +-0.5 m
(the first version was measured on a view at the-blueprints.com, before its robots.txt was read, which keeps programs like this one out; checked and
corrected with the drawing named above: the bridge, the funnels and the fore mast are now 2 to 4 m lower; positions along the ship agreed within 1.5 m)
the bridge, the turrets with their round tops and the stern: photographs of 1939 in the same pages
guessed: positions athwart of boats, cranes, light guns; everything below the water; which light guns stood where
paint: light grey, the hull a little darker; tones ours. No flag: the ensign of the time is not shown.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ship import *; import sea

LIGHT, HULL = (.55, .575, .58), (.50, .525, .535)
DECK = [(-63.6, .2), (-63.3, 1.5), (-62.6, 2.8), (-61.2, 4.0), (-57, 5.7), (-50, 7.4), (-42, 9.0), (-32, 10.3), (-20, 11.0), (-5, 11.1), (10, 11.1), (22, 10.6), (32, 9.5), (41, 7.8), (49, 5.7), (56, 3.4), (61, 1.3), (63, .25)]
WATER = [(-63.6, .1), (-62.8, 1.3), (-60, 3.0), (-54, 5.2), (-46, 7.6), (-36, 9.6), (-22, 10.9), (-5, 11.1), (10, 11.1), (22, 10.4), (32, 8.9), (41, 6.8), (49, 4.5), (56, 2.4), (61, .9), (63.8, .1)]
SHEER = [(-64, 5.8), (-40, 5.7), (0, 5.7), (30, 5.8), (50, 6.1), (64, 6.6)]


def ship(M):
    m = M.part('hull')
    h = Hull(DECK, WATER, SHEER, 7.9, [(-7.9, 57.0), (-4.5, 62.6), (-1.5, 63.9), (.5, 63.4), (6.6, 62.2)], [(-7.9, -50.0), (-3.4, -56.5), (-.6, -61.8), (2.5, -63.0), (5.8, -63.6)]).make(m, side='hull')
    M.lines = h; h.keel(m, [(-52.5, 0, -4.9), (-49.0, 4.8, -4.6), (-49.0, -4.8, -4.6)], (-59.5, -54.5, -7.6, -1.8))
    m.mark('hull')
    # the battery: a bulge of the side amidships with the 15 cm guns looking out of it
    top = lambda x: at(SHEER, x)
    for s in (1, -1):
        for x, yaw in ((-20.5, 166), (-11.0, 162), (.0, 20), (11.0, 18), (20.0, 14)):
            y = h.y(x, 4.0)
            with m.of('hull'), m.core(2): m.hexa([(x + 3.1, s * (y - 1.0), 2.5), (x + 2.1, s * (y + .55), 2.5), (x - 2.1, s * (y + .55), 2.5), (x - 3.1, s * (y - 1.0), 2.5)][::s], [(x + 3.1, s * (y - 1.0), 5.35), (x + 2.1, s * (y + .55), 5.35), (x - 2.1, s * (y + .55), 5.35), (x - 3.1, s * (y - 1.0), 5.35)][::s])
            with m.at((x, s * (y + .35), 3.95), rz=s * yaw):
                with m.of('dark'): m.box(-.3, .5, -1.3, 1.3, -.7, .8)
                with m.core(1): m.lathe([(.42, .2), (.36, .9), (.20, 1.1), (.15, 4.6), (.10, 5.6), (0, 5.6)], 8, 'x', caps=False)
    m.mark('battery')
    # first house over the whole middle, the open waist for boats between its two ends
    block(m, [(27.0, 3.2), (24.6, 6.8), (21.5, 8.2), (4.5, 8.8), (-13.0, 8.8), (-24.5, 8.0), (-27.6, 6.0), (-28.9, 3.0)], 5.65, 8.0, roof='deck')
    block(m, [(26.6, 3.0), (24.2, 6.2), (21.5, 7.4), (10.8, 7.6), (10.8, 0)], 8.0, 10.45, roof='deck'); block(m, [(-5.6, 6.6), (-13.0, 7.8), (-24.0, 7.2), (-27.2, 5.2), (-28.4, 2.6)], 8.0, 10.45, roof='deck')
    m.mark('houses')
    # bridge: armoured tower, charthouse, open platforms on their legs round the foot of the mast
    block(m, oval(17.0, 27.2, 4.0, 8), 10.45, 12.9, roof='plate'); deckhouse(m, [(27.6, 2.2), (26.4, 4.6), (23.5, 6.2), (17.5, 6.4), (15.0, 5.0), (14.0, 2.4)], 12.6, 12.85, 1.2, roof='deck')
    block(m, oval(17.2, 23.6, 2.6, 8), 12.8, 16.2, roof='plate')
    deckhouse(m, [(27.2, 2.6), (26.0, 6.6), (23.8, 7.4), (21.5, 7.0), (14.5, 5.2), (12.9, 3.0)], 16.0, 16.25, 1.2, roof='deck'); block(m, oval(19.0, 24.4, 2.4, 6), 16.2, 18.7, roof='plate')
    deckhouse(m, [(25.8, 1.8), (24.6, 3.8), (17.0, 3.6), (15.8, 1.8)], 18.6, 18.85, 1.2, roof='deck')
    for s in (1, -1):
        for x, y in ((24.5, 6.2), (20.5, 6.0), (15.5, 4.2)): pipe(m, [(x, s * y * .82, 12.8), (x, s * y, 16.0)], .13)
        with m.at((24.2, s * 5.2, 13.0)): m.cyl(.8, 0, 1.4, 8); m.box(-.5, .6, -1.5, 1.5, 1.4, 2.0)                        # rangefinders on the wings
        with m.at((22.0, s * 5.6, 16.5)): m.cyl(.45, 0, 1.3, 7)
    with m.at((23.0, 0, 18.9)): m.cyl(1.0, 0, 1.0, 9); m.box(-.5, .5, -3.0, 3.0, 1.0, 1.7, True, .1)
    m.mark('bridge')
    fx = 21.2
    mast(m, fx, 12.8, 32.4, 1.15, .85, n=10)
    with m.at((fx, 0, 0)):
        with m.core(2): m.lathe([(.95, 30.2), (1.9, 32.3), (1.9, 34.7), (1.55, 35.2), (0, 35.3)], 12)
        with m.of('dark'): m.lathe([(1.92, 33.5), (1.92, 34.1)], 12, caps=False)
        m.box(-.35, .35, -2.4, 2.4, 35.9, 36.5); m.cyl(.3, 35.2, 35.9, 6)
        for z in (20.9, 24.4):
            deckhouse(m, oval(-1.9, 2.1, 1.9, 6), z, None, .95, roof='plate', core=1); light(m, 1.2, 0, z + .25, .62)
        for s in (1, -1): light(m, -.2, s * 1.45, 21.15, .62, 90 * s)
    yard(m, fx + .6, 31.0, 13.0); yard(m, fx - .6, 26.8, 7.0, .07); mast(m, fx - 1.6, 32.0, 41.5, .12, .05, n=4, core=1)
    m.mark('foremast')
    # funnels: the wide one of two boiler rooms, the narrow one behind, the pipe that joins them
    funnel(m, 7.8, 8.0, 24.4, 2.65, 1.75, (16.9, .55)); funnel(m, -1.5, 8.0, 24.4, 1.75, 1.55, (16.6, .35))
    for s in (1, -1): pipe(m, [(5.3, s * .9, 19.6), (2.2, s * 1.1, 18.6), (.6, s * 1.4, 17.2), (.2, s * 1.6, 14.5), (.2, s * 1.6, 9.0)], .30, 6); pipe(m, [(10.6, s * .6, 10.4), (10.7, s * .6, 24.8)], .14); pipe(m, [(-3.5, s * .5, 10.4), (-3.5, s * .5, 24.6)], .12)
    pipe(m, [(12.6, 0, 13.6), (10.4, 0, 16.2)], .7, 6)
    for x, y in ((3.0, 4.6), (3.0, -4.6), (-3.8, 4.4), (-3.8, -4.4), (12.4, 5.6), (12.4, -5.6), (-9.0, 5.2), (-9.0, -5.2)):                          # ventilators
        with m.at((x, y, 8.0 if -5.5 < x < 10.5 else 10.4)): m.cyl(.55, 0, 2.0, 8); m.lathe([(.55, 2.0), (.95, 2.5), (.85, 3.0), (0, 3.1)], 8)
    m.mark('funnels')
    ax = -16.2
    block(m, oval(-21.4, -13.4, 2.8, 7), 10.45, 13.1, roof='plate'); deckhouse(m, oval(-19.6, -13.0, 3.4, 6), 16.0, 16.25, 1.15, roof='deck'); block(m, oval(-18.0, -14.4, 1.4, 6), 13.1, 16.1, roof='plate')
    mast(m, ax, 13.0, 27.5, .55, .32, n=8); mast(m, ax, 27.3, 39.5, .22, .06, n=5, core=1); yard(m, ax, 27.0, 9.0, .08); yard(m, ax, 30.5, 5.0, .06)
    for x, y, r in ((-14.0, 1.6, 0), (-14.0, -1.6, 0), (-18.6, 1.6, 180), (-18.6, -1.6, 180)): light(m, x, y, 16.25, .72, r)
    m.mark('mainmast')
    # boats in the waist, on the after house, cranes that lift them
    for s in (1, -1):
        boat(m, 1.6, s * 7.4, 8.5, 10.5, 2.6, 1.2, hull='white'); boat(m, -9.6, s * 6.6, 10.9, 9.5, 2.4, 1.1, hull='white'); davits(m, 1.6, s * 8.6, 8.0, 10.0, 3.0, 1.2)
        crane(m, 9.0, s * 6.6, 8.0, 9.0, 8.5, 180 - s * 14); boat(m, 6.0, s * 4.4, 8.4, 7.0, 2.0, 1.0, hull='white')
    boat(m, -8.2, 0, 10.9, 11.0, 2.9, 1.4, hull='white', cover='wood')
    # deck: breakwater, capstans, bollards, skylights, reels, gangway
    top = lambda x: at(SHEER, x)
    winches(m, [(51.0, 1.7), (51.0, -1.7), (45.5, 0), (-55.0, 0)], 6.05); bollards(m, [(57, 2.2), (57, -2.2), (42, 6.4), (42, -6.4), (-45, 7.4), (-45, -7.4), (-58, 4.4), (-58, -4.4), (30, 8.8), (30, -8.8)], top)
    with m.of('black'):
        for s in (1, -1):
            with m.fine(): m.tube([(51.0, s * 1.7, 6.35), (57.5, s * 1.9, 6.6), (60.2, s * 1.4, 6.55)], .14, 4)
            anchor(m, 57.6, s * (h.y(57.6, 4.6) + .05), 4.6, 1.2, s)
    with m.of('hull'): m.quad((43.6, 0, 6.05), (41.4, 6.4, 6.0), (41.5, 6.4, 6.9), (43.7, 0, 7.05)); m.quad((41.4, -6.4, 6.0), (43.6, 0, 6.05), (43.7, 0, 7.05), (41.5, -6.4, 6.9)); m.quad((41.35, 6.4, 6.0), (43.55, 0, 6.05), (43.65, 0, 7.05), (41.45, 6.4, 6.9)); m.quad((43.55, 0, 6.05), (41.35, -6.4, 6.0), (41.45, -6.4, 6.9), (43.65, 0, 7.05))
    for x, y, l, w in ((47.8, 0, 2.2, 1.6), (54.0, 0, 1.4, 1.2), (-46.5, 2.2, 2.4, 1.6), (-46.5, -2.2, 2.4, 1.6), (-50.5, 0, 2.6, 2.0), (39.6, 5.6, 1.4, 1.2), (39.6, -5.6, 1.4, 1.2)):
        with m.at((x, y, top(x))): m.box(-l / 2, l / 2, -w / 2, w / 2, 0, .8, False, .1)
    for x, y in ((48.5, 3.6), (48.5, -3.6), (-42.6, 6.0), (-42.6, -6.0), (-54.0, 3.0), (-54.0, -3.0)):
        with m.at((x, y, top(x))): m.cyl(.32, 0, 1.0, 7); m.lathe([(.55, 1.0), (.5, 1.4), (0, 1.5)], 7)
    mast(m, 61.6, 6.5, 13.0, .10, .05, n=4, core=1); mast(m, -63.0, 5.8, 12.4, .10, .05, n=4, core=1, rake=.18)
    for s in (1, -1):                                                                   # walk round the stern, rigging
        stay(m, (fx, s * .9, 30.5), (9.0, s * 7.2, 10.5)); stay(m, (fx, s * .9, 30.5), (12.0, s * 7.2, 10.5)); stay(m, (ax, 0, 27), (-24.0, s * 6.0, 10.5)); stay(m, (ax, 0, 27), (-10.0, s * 7.2, 10.5))
    stay(m, (fx, 0, 32), (58, 0, 6.6)); stay(m, (fx, 0, 31.5), (ax, 0, 33)); stay(m, (ax, 0, 33), (-58, 0, 6))
    m.mark('deck')
    B = [(-28.5, 26.8, 8.2, 5.7, 8.0, 8.2, 'paint'), (-28, -5.6, 7.2, 8.0, 10.45), (10.8, 26.4, 7.2, 8.0, 10.45), (14.2, 27.4, 5.8, 12.6, 14.0, 6.0), (13.2, 27.0, 6.6, 16.0, 17.4, 6.8), (5.2, 10.4, 1.8, 8.0, 24.4, 1.8, 'paint'), (-3.25, .25, 1.6, 8.0, 24.4), (-19.6, -13, 3.0, 13.5, 17.4),
         (28.6, 38.6, 3.6, 6.2, 9.2, 3.4), (-40.2, -30.4, 3.6, 6.2, 9.2, 3.4)]
    T = [(21.2, 10, 35.3, 1.6), (-16.2, 10, 39.5, .5)]
    def more(q):
        q.box(17.0, 27.2, -3.6, 3.6, 10.4, 12.7, False); q.box(19.2, 23.2, -1.9, 1.9, 32.2, 35.2); q.box(16.0, 25.6, -3.6, 3.6, 18.6, 20.0, False)
        for y in (1.05, -1.05): tube2(q, 37, y, 7.9, 0, 7.5, .32); tube2(q, -38.5, y, 7.9, 180, 7.5, .32)
        for s_ in (1, -1):
            for x, b in ((-20.5, 166), (-11, 162), (0, 20), (11, 18), (20, 14)): tube2(q, x, s_ * (h.y(x, 4) + .4), 4.0, s_ * b, 5.4, .22)
        with q.of('canvas'):
            for x, y in ((1.6, 7.4), (1.6, -7.4), (-9.6, 6.6), (-9.6, -6.6)): z = 8.3 if x > 0 else 10.7; q.hexa([(x - 4.6, y - .9, z), (x + 4.9, y - .5, z), (x + 4.9, y + .5, z), (x - 4.6, y + .9, z)], [(x - 4.4, y - .5, z + 1.5), (x + 4.6, y - .2, z + 1.5), (x + 4.6, y + .2, z + 1.5), (x - 4.4, y + .5, z + 1.5)], False)
        with q.of('black'): q.box(5.0, 10.6, -1.9, 1.9, 23.6, 24.5); q.box(-3.4, .4, -1.7, 1.7, 23.6, 24.5)
        yard(q, 21.8, 31.0, 13.0, .16)
    h.distant(m, B, T, more)
    plan = [(5.2, 1.3), (4.7, 3.0), (3.2, 3.8), (.4, 4.0), (-2.4, 3.8), (-4.0, 2.9), (-4.7, 1.3)]
    for n, x, b, a in ((1, 33.4, 0, (-135, 135)), (2, -35.2, 180, (-135, 135))): round_turret(M, n, x, at(SHEER, x) + .75, 3.9, 2.75, plan, ((1.05, -1.05), 11.4, .28, 1.2), a, bearing=b, roof='paint')
    with m.core(2):
        for x in (33.4, -35.2):
            with m.at((x, 0, 0)): m.lathe([(4.1, 5.4), (4.1, 6.55)], 20, caps=False)
    n = 3                                                                               # light guns: six of 10.5 cm, four of 3.7 cm
    for x, y, z, b in ((-24.8, 4.6, 10.45, 150), (-24.8, -4.6, 10.45, -150), (-21.6, 5.4, 10.45, 100), (-21.6, -5.4, 10.45, -100), (12.6, 6.0, 10.45, 70), (12.6, -6.0, 10.45, -70)): flak(M, n, x, y, z, b, .105, 4.4); n += 1
    for x, y, z, b in ((24.8, 5.4, 16.25, 30), (24.8, -5.4, 16.25, -30), (-18.0, 2.4, 16.25, 150), (-18.0, -2.4, 16.25, -150)): flak(M, n, x, y, z, b, .037, 2.6, shield=False, r=.7); n += 1
    M.place('smoke', (7.8, 0, 24.6)); M.place('smoke_2', (-1.5, 0, 24.6)); M.place('ensign', (-63.8, 0, 11.6), turn=math.pi); M.place('wake', (-61.0, 0, 0), turn=math.pi)


def lower(M, x0=-10.0, z0=10.45, k=.827):
    """bridge, funnels and fore mast were built too high: everything above the upper deck house before x0 is brought down to the heights of the drawing"""
    f = lambda v: V((v[0], v[1], z0 + (v[2] - z0) * k)) if v[0] > x0 and v[2] > z0 else V(v)
    for m in M.parts.values(): m.v = [f(v) for v in m.v]; m.origin = f(m.origin)
    M.places = [(n, f(p), *q) for n, p, *q in M.places]


def living(M):
    """what shipwreck.py wants to know of a ship, as the builder in yard.py knows it of its own"""
    import types
    f = lambda x, z: 10.45 + (z - 10.45) * .827 if x > -10 and z > 10.45 else z; S = types.SimpleNamespace(L=127.6, B=22.2, T=7.9, big=True, colours=dict(hull=HULL, upper=LIGHT), h=M.lines); S.top = lambda x, ahead=True: at(SHEER, x); S.width = lambda x, z, z1=None: M.lines.y(x, z)
    S.stacks = [(7.8, 2.65, 1.75, 8.0, f(0, 24.4), 0, 'black'), (-1.5, 1.75, 1.55, 8.0, f(0, 24.4), 0, 'black')]; S.poles = [(21.2, 12.0, f(20, 41.5), .8), (-16.2, 13.0, 39.5, .5)]
    S.rough = [(1, (x0, x1, w, f(x1, z0), f(x1, z1), w, 'paint', 0.0, 1.0)) for x0, x1, w, z0, z1 in ((-28.5, 26.8, 8.2, 5.7, 8.0), (-28, -5.6, 7.2, 8.0, 10.45), (10.8, 26.4, 7.2, 8.0, 10.45), (14.2, 27.4, 5.8, 12.6, 14.0), (13.2, 27.0, 6.6, 16.0, 17.4))]; M.ship = S


def make(kind='SchleswigHolstein'):
    rows = [(-61, 58, 4.55, 1.9, .20), (30, 57, 2.6, 2.4, .20), (-60, -30, 2.6, 2.1, .20)]; up = [(-28, 26, 7.1, 1.7, .22), (11, 26, 9.4, 1.7, .22), (-28, -6, 9.4, 1.7, .22)]
    M = Model(kind, sea.common(HULL, LIGHT, rows, up)); ship(M); lower(M); living(M); quota(M, ('1', '2')); return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); done(make(*[a for a in sheet.args() if a and a[0] != '-']), 127.6)

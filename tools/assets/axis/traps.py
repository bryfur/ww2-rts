"""What engineers leave behind: mines, wire on reels, barriers, signs. (Wire fences, logs across the road, hedgehogs and teeth are build/field.py.)
Tellermine 35: 318 mm across, 76 mm high (Wikipedia, Tellermine); S-mine 35: 102 mm across, 130 mm high without its fuse (Wikipedia, S-mine). The rest free, after photographs from memory. Stands on z = 0."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import colours
from kit import *
from parts import *
from carts import write


def tmine(h, x=0, y=0, z=0, turn=0, lod=3):
    with h.at(T(x, y, z), R('Z', turn)):
        h.lathe([(0, .150), (.045, .159), (.060, .150), (.062, .110), (.076, .095), (.076, 0)] if h.v.level == 0 else [(0, .155), (.055, .155), (.076, 0)], h.v.seg(16), (0, 0, 0), 'z', 'paint', lod)
        h.lathe([(.076, .035), (.090, .032), (.092, 0)], 8, mat='steel', lod=0); h.tube([(-.05, .150, .04), (-.05, .195, .045), (.05, .195, .045), (.05, .150, .04)], .006, 3, 'steel', 0)
def mine(v): tmine(v.part('hull'))
def mine_laid(v):
    """In its hole, half covered: a ring of thrown-up earth, the plate still showing."""
    h = v.part('hull'); tmine(h, z=-.045); h.lathe([(0, .42), (.045, .27), (.030, .17), (.0, .165)] if v.level < 2 else [(0, .40), (.04, .22), (.0, .16)], v.seg(12), (0, 0, 0), 'z', 'sand', 2)
def mines(v):
    """A stack of them by the roadside, with their carrying crate."""
    h = v.part('hull'); L = v.level
    if L > 1: h.box(-.34, .34, -.34, .34, 0, .20, 'paint', 3)
    else: [tmine(h, x, y, z * .078, x * 700 + z * 31, 2) for x, y, n in ((-.18, -.18, 3), (.18, -.16, 2), (-.16, .19, 2), (.19, .19, 1)) for z in range(n)]
    h.box(.48, 1.05, -.2, .2, 0, .36, 'crate', 3); h.box(.47, 1.06, -.21, .21, .28, .31, 'wood', 0); [h.tube([(x, -.08, .24), (x + d, -.08, .20), (x + d, .08, .20), (x, .08, .24)], .008, 3, 'rope', 0) for x, d in ((.48, -.05), (1.05, .05))]
def smine(v):
    h = v.part('hull'); h.lathe([(0, .051), (.128, .051), (.132, .045), (.132, 0)], v.seg(12), mat='paint', lod=3); h.lathe([(.132, .012), (.165, .010), (.165, 0)], 6, mat='steel', lod=1); [h.tube([(0, 0, .160), (math.cos(a) * .035, math.sin(a) * .035, .195)], .0025, 3, 'steel', 0) for a in (0, 2.1, 4.2)]


def reel(v, turning=False):
    """A roll of barbed wire on its wooden drum; `Trestle`: on a stand to run out from."""
    h = v.part('hull'); n = v.seg(14); z = .34 if not turning else .62
    h.lathe([(-.30, 0), (-.30, .33), (-.27, .33), (-.27, .27), (.27, .27), (.27, .33), (.30, .33), (.30, 0)] if v.level < 2 else [(-.30, 0), (-.30, .30), (.30, .30), (.30, 0)], n, (0, 0, z), 'y', ['wood', 'wood', 'wood', 'galvan', 'wood', 'wood', 'wood'] if v.level < 2 else ['wood', 'galvan', 'wood'], 3)
    if v.level == 0:
        for i in range(6): h.lathe([(-.24 + i * .09, .272), (-.215 + i * .09, .284), (-.19 + i * .09, .272)], 14, (0, 0, z), 'y', 'galvan', 0)
    if turning:
        h.tube([(0, -.62, z), (0, .62, z)], .022, 6, 'steel', 1)
        for s in (1, -1): [h.tube([(x, s * .46, 0), (0, s * .42, z)], .035, v.seg(5), 'wood', 2) for x in (-.40, .40)]; h.tube([(-.28, s * .445, .2), (.28, s * .445, .2)], .025, 4, 'wood', 0)
        h.tube([(-.05, .62, z), (.0, .62, z - .2)], .015, 4, 'steel', 0)
def reel_carrier(v):
    """Two men's load: the drum on an iron bar with a handle at each end."""
    reel(v); h = v.part('hull'); h.tube([(0, -.85, .34), (0, .85, .34)], .018, v.seg(6), 'steel', 2); v.place('crew_1', (0, 1.0, 0), (1, 0, 0)); v.place('crew_2', (0, -1.0, 0), (1, 0, 0))
def wire_heap(v):
    """Coils and pickets thrown off a lorry."""
    h = v.part('hull'); L = v.level
    if L == 3: h.box(-.9, .75, -.5, .45, 0, .25, 'galvan', 3)
    for x, y, z, a in ((-.55, 0, .02, 0), (-.50, .08, .22, 1), (.35, -.12, .02, 2)) if L < 3 else (): h.lathe([(0, .24), (0, .36), (.09, .40), (.18, .36), (.18, .24), (.09, .21), (0, .24)] if L == 0 else [(0, .24), (0, .38), (.18, .38), (.18, .24), (0, .24)] if L == 1 else [(0, .38), (.18, .38), (.18, 0)], v.seg(13), (x, y, z), 'z', 'galvan', 2)
    for i in range((7, 3, 2, 0)[L]): h.tube([(-.75 + .02 * i, .55 + .07 * (i % 4), .03 + .055 * (i // 4)), (.85 + .03 * (i % 3), .58 + .07 * (i % 4), .03 + .055 * (i // 4))], .026, v.seg(5), 'log', 2)


def post(h, z, x=0, y=0, r=.045, mat='log', lod=3): h.tube([(x, y, -.4), (x, y, z)], r, h.v.seg(7), mat, lod)
def board(h, x, y, z, w, high, text=(), mat='oldplank', ink='black', arrow=0, lod=3, size=.4, turn=0):
    """A board facing x at (x, y, z); text: its lines. arrow: it ends in a point to the right (1) or left (-1), as seen."""
    with h.at(frame((x, y, z), (1, 0, 0)), R('Z', turn)):
        a, b = w / 2, high / 2; tip = high * .45; q = [(-a, -b), (a, -b), (a, b), (-a, b)]
        if arrow > 0: q = [(-a, -b), (a - tip, -b), (a, 0), (a - tip, b), (-a, b)]
        if arrow < 0: q = [(-a + tip, -b), (a, -b), (a, b), (-a + tip, b), (-a, 0)]
        h.prism(q, -.012, .012, 'z', mat, lod); n = len(text)
        for i, t in enumerate(text): 
            hh = high * size / max(1, n * .72) if n else 0; w0 = len(t) * hh * .725
            if w0 > w * .86: hh *= w * .86 / w0
            with h.at(T((-tip * .35 if arrow > 0 else tip * .35 if arrow < 0 else 0), high * (.5 - (i + .5) / n) * .86, .012)): write(h, t, hh, ink)


def sign_mines(v):
    """`Minen` on a board, black on white."""
    h = v.part('hull'); post(h, 1.05); board(h, .055, 0, .86, .62, .36, ('MINEN',), 'white', size=.40)
def sign_mines_polish(v): h = v.part('hull'); post(h, 1.05); board(h, .055, 0, .86, .62, .36, ('MINY',), 'white', 'red', size=.45)
def sign_road(v, names, k=0):
    """A post with pointing boards such as grew at every crossroads: what an army writes on them, and none with a town, since they may stand anywhere."""
    h = v.part('hull'); L = v.level; post(h, 2.45, r=.055); z = 2.25
    for i, t in enumerate(names):
        w = .95 + .06 * ((i * 7 + k) % 4); s = 1 if (i + k) % 2 else -1; board(h, .068, s * -.20, z, w, .20, (t,) if t else (), 'white' if (i + k) % 3 == 1 else 'oldplank', arrow=s, size=.50, turn=2 * math.sin(i * 3 + k), lod=2 if L else 3); z -= .245
    if L == 3: h.box(.05, .08, -.6, .6, z + .1, 2.35, 'oldplank', 3)
def sign_place(v, name, polish=False):
    """The board at the edge of a village, on two posts."""
    h = v.part('hull'); [post(h, 2.0, y=y, r=.04, mat='galvan' if not polish else 'log') for y in (-.55, .55)]; board(h, .05, 0, 1.68, 1.35, .52, (name,), 'white' if polish else 'warn', size=.42)
    with h.at(frame((.0635, 0, 1.68), (1, 0, 0))): h.rect(1.28, .46, w=.014, mat='black', z=.002)


def rider(v):
    """A Spanish rider: a beam three metres long on crossed legs, wound with wire."""
    h = v.part('hull'); L = v.level; h.tube([(0, -1.6, .72), (0, 1.6, .72)], .05, v.seg(6), 'log', 3, caps=L < 2)
    for y in (-1.35, 0, 1.35) if L < 2 else (-1.35, 1.35): [h.tube([(s * .60, y + s * .03, 0), (-s * .38, y + s * .03, 1.18)], .042, v.seg(6), 'log', 3, caps=L < 2) for s in ((1, -1) if L < 3 else (1 if y > 0 else -1,))]
    if L < 2:
        hold = lambda k, z: ((.60 - .98 * z / 1.18) * k, z)
        for k in (1, -1):
            for z in (.18, .5, .95): x = hold(k, z)[0]; h.tube([(x, -1.4, z), (x * 1.04, -.7, z - .05), (x, 0, z), (x * 1.04, .7, z - .05), (x, 1.4, z)], .006, 3, 'steel', 1, caps=False)
            h.tube([(hold(k, .18)[0], -1.4, .18), (hold(k, .95)[0], 0, .95), (hold(k, .18)[0], 1.4, .18)], .006, 3, 'steel', 0, caps=False); h.tube([(hold(k, .95)[0], -1.4, .95), (hold(k, .18)[0], 0, .18), (hold(k, .95)[0], 1.4, .95)], .006, 3, 'steel', 0, caps=False)
def pole_barrier(v, col='red'):
    """A pole across the road, white and red, that goes up: customs, sentries, works. It lies along y."""
    h = v.part('hull'); L = v.level; y0 = -2.6; h.box(-.09, .09, y0 - .09, y0 + .09, -.4, 1.12, 'white', 3); h.box(-.09, .09, 2.5, 2.62, -.4, .92, 'white', 2); h.box(-.10, .10, 2.44, 2.68, .92, .98, 'white', 0)
    n = 9; g = h
    if L < 2: [g.tube([(0, y0 - .9 + i * 6.2 / n, 1.0), (0, y0 - .9 + (i + 1) * 6.2 / n, 1.0)], .045, v.seg(7), ('white', col)[i % 2], 1, caps=i in (0, n - 1)) for i in range(n)]
    else: g.tube([(0, y0 - .9, 1.0), (0, 2.7, 1.0)], .05, 4, 'white', 3)
    g.box(-.16, .16, y0 - 1.05, y0 - .75, .82, 1.18, 'steel', 1)
def barrier(v, words=('SPERRE',)):
    """A trestle with a board for a road under repair or shut."""
    h = v.part('hull'); L = v.level
    for y in (-.95, .95): [h.tube([(s * .32, y, 0), (0, y, 1.08)], .035, v.seg(5), 'wood', 2) for s in (1, -1)]; h.box(-.22, .22, y - .02, y + .02, .30, .36, 'wood', 0)
    h.box(-.025, .025, -1.25, 1.25, .86, 1.10, 'white', 3)
    for s in (1, -1):
        with h.at(frame((s * .026, 0, .98), (s, 0, 0))): [h.poly([(x, -.12, .003), (x + .22, -.12, .003), (x + .34, .12, .003), (x + .12, .12, .003)], 'red', -1) for x in (-1.2, -.76, .42, .86)]; write(h, words[0], .14)
    h.lathe([(0, .055), (.16, .055), (.20, .03), (.22, 0)], v.seg(7), (0, .95, 1.10), mat=['red', 'steel', 'steel'], lod=1)


def thin(f):
    """Small and full of holes: the outlines of the levels are not compared."""
    def g(v): v.props['thin'] = 1; f(v)
    return g


S = 'small'
KINDS = {'MineT': (mine, 'german1940', (1, 0, 0), S), 'MineTLaid': (mine_laid, 'german1940', (1, 0, 1), S), 'MineTStack': (mines, 'german1940', (1, 0, 2), S), 'MineS': (smine, 'german1940', (1, 0, 3), S),
    'WireReel': (reel, 'german1940', (1, 0, 4), S), 'WireReelStand': (lambda v: reel(v, True), 'german1940', (1, 0, 5), S), 'WireReelCarried': (reel_carrier, 'german1940', (1, 0, 6), S), 'WireHeap': (wire_heap, 'german1940', (1, 0, 7), S), 'SpanishRider': (rider, 'german1940', (1, 0, 8), S),
    'SignMines': (sign_mines, 'german1940', (1, 1, 0), S), 'SignMinesPolish': (sign_mines_polish, 'german1940', (1, 1, 5), S), 'SignRoad': (lambda v: sign_road(v, ('LAZARETT', 'FURT', '', 'TANKSTELLE', '')), 'german1940', (1, 1, 1), S), 'SignRoad.1': (lambda v: sign_road(v, ('', 'BRÜCKE', 'UMLEITUNG'), 1), 'german1940', (1, 1, 2), S),
    'SignRoadPolish': (lambda v: sign_road(v, ('SZPITAL', 'MOST', 'OBJAZD'), 2), 'german1940', (1, 1, 6), S), 'RoadPole': (pole_barrier, 'german1940', (1, 1, 3), S), 'RoadTrestle': (barrier, 'german1940', (1, 1, 4), S)}
KINDS = {n: (thin(k[0]), *k[1:]) for n, k in KINDS.items()}

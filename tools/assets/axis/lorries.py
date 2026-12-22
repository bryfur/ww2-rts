"""Lorries of the German army in 1939: the standard 3-ton Opel Blitz, and what was called up from firms: Mercedes, Ford, older ones."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from parts import *
from cars import *


def wheels(v, axles, r, w, sides=18, **k):
    """axles: [(x, half track, twin distance)]; on each side a wheel, the same mesh for every wheel of one kind."""
    kinds = {}
    for i, (x, y, dual) in enumerate(axles):
        for s, n in ((1, 'l'), (-1, 'r')):
            name = f'wheel_{n}{i + 1}'; key = dual
            if key in kinds: v.copy(name, kinds[key], (x, s * y, r), s < 0)
            else: tyre(v, name, (x, s * y, r), r, w, sides=sides, dual=dual, **k); kinds[key] = name


def underside(h, k):
    ax = [a[0] for a in k['axles']]; r = k['r']; chassis(h, k['bed'][0] + .1, k.get('nose', ax[0] + .97), k.get('frame', .74), .36)
    for i, x in enumerate(ax): axle(h, x, r, k['axles'][i][1] - .05, ball=i > 0)
    h.tube([(ax[0] - .6, 0, .62), (ax[-1] + .1, 0, r)], .035, 5, 'dark', 0, caps=False)


def over(cx, r, a0, a1, n, z0): return [(cx + math.cos(math.radians(a0 + (a1 - a0) * i / (n - 1))) * r, z0 + math.sin(math.radians(a0 + (a1 - a0) * i / (n - 1))) * r) for i in range(n)]


# Opel Blitz 3,6-36 S, 3 t, 4x2: length 6.02, width 2.265, height of the cab 2.175 to 2.30, wheelbase 3.60 m, tyres 7.25-20 or 190-20 (0.93 m), body 3.5 by 2.1 m
# (Wikipedia, Opel Blitz; truck-encyclopedia.com; proportions of the cab from side views there and photographs). Height with the tilt, 2.8 m: from photographs.
def blitz(v, load='tilt', slats=False):
    h = v.part('hull'); L = v.level; ax = 1.97; k = dict(axles=[(ax, .80, 0), (-1.63, .80, .24)], r=.465, bed=(-3.0, .02))
    wheels(v, k['axles'], .465, .195); underside(h, k)
    bonnet(h, [(1.18, 1.14, .60, .72, 1.42, 1.68), (2.0, 1.98, .43, .72, 1.42, 1.66), (2.76, 2.64, .30, .62, 1.38, 1.60)], louvres=20)
    grille(h, 2.768, 2.655, .25, .235, .72, 1.42, 13)
    with h.at(frame((2.70, 0, 1.52), (1, 0, .12))): h.box(-.20, .20, -.022, .022, 0, .012, 'chrome', -1)
    cab(h, [(.12, 1.20, .86, .56), (.12, 1.20, .86, 1.64), (.15, 1.02, .76, 2.10), (.18, .97, .69, 2.20), (.27, .84, .54, 2.28)], corner=.20)
    for s in h.mirror():
        path = [(2.60, .62)] + over(ax, .60, 25, 135, 6, .56) + [(1.36, .74), (1.16, .56)]
        mudguard(h, path, .42, 1.02, .07, keep=(0, 2, 4, 6, 8) if L == 1 else (0, 2, 5, 8))
        h.box(.10, 1.20, .84, 1.02, .50, .56, 'paint', 1)
        if L == 0: h.poly([(2.60, .44, .62), (2.52, .44, .82), (2.27, .44, 1.08), (1.97, .44, 1.16), (1.6, .44, 1.05), (1.4, .50, .8), (1.4, .50, .62)][::-1], 'paint', 0)
    for s in (1, -1): headlamp(h, (2.50, s * .52, 1.12), .105, stalk=.06, lod=1)
    bumper(h, 3.01, .98, .62)
    with h.at(frame((3.012, 0, .62), (1, 0, 0))): number_plate(h)
    for s in (1, -1): h.tube([(2.93, s * .96, .66), (2.93, s * .96, 1.05)], .008, 3, 'white', 0); h.lathe([(0, 0), (.0, .025), (.05, .025), (.05, 0)], 5, (2.93, s * .96, 1.05), mat='white', lod=-1)
    body(h, -3.0, .02, 1.13, 1.04, .48, 3, 4, floor='boards')
    if L < 2:
        with h.at(T(-.55, .88, .80), R('Y', 0)): h.box(-.34, .34, -.16, .14, -.22, .12, 'paint', 1)                                              # tool box on the left, tank on the right
        h.tube([(-.95, -.84, .74), (-.25, -.84, .74)], .20, v.seg(8), 'paint', 1)
        h.lathe([(0, .44), (.05, .46), (.16, .46), (.18, .28), (.12, .24), (.12, 0)], v.seg(12), (-2.55, 0, .72), 'z', ['rubber'] * 3 + ['paint'] * 2, 0)          # the spare wheel under the tail
        h.tube([(.3, -.45, .52), (-.9, -.45, .52)], .07, 7, 'rust', 0)
    with h.at(frame((-3.03, .72, .84), (-1, 0, 0))): number_plate(h, .36, .16); h.box(.55, .65, -.04, .04, 0, .04, 'red', -1)
    loads(v, h, load, (-3.0, .02, 1.10, 1.04, 1.52), 2.80)
    v.place('hitch', (-3.05, 0, .74), (-1, 0, 0)); v.place('exhaust', (-1.0, -.6, .5), (-1, -.3, 0)); v.place('seat_driver', (.55, .38, 1.30)); v.place('seat_1', (.55, -.38, 1.30))


def loads(v, h, load, bed, top, bows=4, mat='tilt'):
    """What a lorry carries: a tilt, men's benches, or a load to see."""
    x0, x1, hw, z, zs = bed; L = v.level; rnd = random.Random(v.name + load); l = x1 - x0
    if load.startswith('tilt'): tilt(h, x0 + .01, x1 - .01, hw + .02, zs - .03, zs + (top - zs) * .58, top, bows, mat, open_back=load == 'tilt_open')
    if load == 'men':
        for s in (1, -1): h.box(x0 + .15, x1 - .1, min(s * (hw - .10), s * (hw - .42)), max(s * (hw - .10), s * (hw - .42)), z + .40, z + .44, 'boards', 1)
        n = int((l - .3) / .52)
        for s, a in ((1, 0), (-1, n)):
            for i in range(n): v.place(f'seat_{2 + a + i}', (x1 - .40 - i * .52, s * (hw - .28), z + .44), (0, -s, 0))
    if load == 'crates':
        for i in range(int((l - .3) / .66)) if L < 2 else ():
            for y in (-.62, -.22, .20, .62):
                n = rnd.choice((1, 2, 2, 3, 3))
                for q in range(n): crate(h, x1 - .42 - i * .66 + rnd.uniform(-.02, .02), y + rnd.uniform(-.02, .02), z + q * .285, turn=rnd.uniform(-4, 4))
        if L >= 2: h.box(x0 + .1, x1 - .08, -hw + .15, hw - .1, z, z + .70, 'crate', 3, 'z-')
    if load == 'drums':
        if L == 3: h.box(x0 + .1, x1 - .1, -hw + .10, hw - .10, z, z + .87, 'paint', 3, 'z-')
        for i in range(int((l - .2) / .62)):
            for y in (-.68, 0, .68):
                if rnd.random() < .92: barrel_(h, x1 - .38 - i * .62, y, z)
        if L == 2: h.box(x0 + .1, x1 - .1, -hw + .10, hw - .10, z, z + .87, 'paint', 2, 'z-')
    if load == 'sheet':                                          # a load under a lashed sheet
        pts = [(x0 + .10, hw - .08, zs - .05), (x1 - .08, hw - .08, zs - .05), (x0 + .35, hw * .72, zs + .52), (x1 - .30, hw * .70, zs + .62), (x0 + l * .45, hw * .55, zs + .78), (x0 + .5, hw * .2, zs + .66)]
        if L == 3: pts = [pts[i] for i in (0, 1, 2, 3)]
        h.convex([(x, s * y, q) for x, y, q in pts for s in (1, -1)], 'canvas', 3, skip=lambda q, c: q.z < -.9)
        for i in range(4):
            x = x0 + .5 + (l - .9) * i / 3
            for s in (1, -1): h.tube([(x, s * (hw + .01), zs - .3), (x, s * (hw - .08), zs - .02), (x, s * hw * .74, zs + .55 + .02)], .010, 3, 'rope', 0, caps=False)


# Mercedes-Benz L 3000: 6.24 by 2.35 by 2.60 m, wheelbase 3.80 m, upright radiator, high wooden body over its own mudguards
# (truck-encyclopedia.com; proportions from a side and front view there).
def mercedes(v, load='tilt'):
    h = v.part('hull'); L = v.level; ax = 2.24; k = dict(axles=[(ax, .84, 0), (-1.56, .82, .25)], r=.475, bed=(-3.1, .46), frame=.78, nose=3.09)
    wheels(v, k['axles'], .475, .20, holes=8, rim=.64); underside(h, k)
    bonnet(h, [(1.36, 1.36, .62, .80, 1.44, 1.72), (2.0, 2.0, .42, .80, 1.40, 1.60), (2.62, 2.62, .33, .74, 1.36, 1.53)], louvres=18)
    grille(h, 2.63, 2.63, .28, .28, .80, 1.42, 11)
    with h.at(frame((2.62, 0, 1.0), (1, 0, 0))): h.line([(math.cos(a / 16 * 6.2832) * .12, math.sin(a / 16 * 6.2832) * .12 + .12) for a in range(16)], .016, 'chrome', z=.016)
    cab(h, [(.52, 1.42, .84, .80), (.52, 1.42, .84, 1.62), (.55, 1.26, .74, 2.10), (.58, 1.18, .66, 2.22), (.72, 1.0, .44, 2.29)], corner=.18)
    for s in h.mirror():
        path = [(2.78, .60)] + over(ax, .60, 22, 150, 6, .60) + [(1.50, .62)]
        mudguard(h, path, .42, 1.06, .06, keep=(0, 2, 4, 6, 7) if L == 1 else (0, 2, 5, 7))
        mudguard(h, over(-1.56, .62, 15, 165, 6, .56), .60, 1.12, .04, keep=(0, 2, 3, 5) if L == 1 else (0, 2, 3, 5))
        h.box(.58, 1.50, .80, 1.06, .57, .61, 'dark', 1)
        h.box(-.32, .10, .74, 1.02, .58, .90, 'paint', 1)
        if L == 0: h.poly([(2.78, .43, .62), (2.6, .43, .98), (2.24, .43, 1.18), (1.8, .43, 1.02), (1.6, .43, .7)][::-1], 'paint', 0)
    for s in (1, -1): headlamp(h, (2.66, s * .56, 1.13), .105, stalk=.10, lod=1); h.tube([(2.98, s * 1.05, .70), (2.98, s * 1.05, 1.25)], .010, 3, 'white', 0)
    bumper(h, 3.13, 1.05, .70, .12)
    with h.at(frame((3.132, 0, .70), (1, 0, 0))): number_plate(h)
    body(h, -3.12, .46, 1.16, 1.30, .78, 5, 4)
    if L < 2:
        h.lathe([(0, .46), (.05, .475), (.16, .475), (.18, .30), (.12, .26), (.12, 0)], v.seg(12), (-.45, .62, 1.05), 'z', ['rubber'] * 3 + ['paint'] * 2, 0); h.tube([(-.75, -.86, .78), (.05, -.86, .78)], .19, v.seg(8), 'paint', 1)
        for x in (-2.6, -.75, .2):
            for s in (1, -1): h.box(x - .04, x + .04, s * .40 - .05, s * .40 + .05, .84, 1.26, 'dark', 0, 'z+ z-')
    with h.at(frame((-3.14, .72, 1.10), (-1, 0, 0))): number_plate(h, .36, .16); h.box(.55, .65, -.04, .04, 0, .04, 'red', -1)
    loads(v, h, load, (-3.12, .46, 1.13, 1.30, 2.08), 2.98, 4, 'canvas')
    v.place('hitch', (-3.2, 0, .78), (-1, 0, 0)); v.place('exhaust', (-1.0, -.6, .5), (-1, -.3, 0)); v.place('seat_driver', (.90, .38, 1.35)); v.place('seat_1', (.90, -.38, 1.35))


# Ford G 917 T (3 t, 1939): 6.4 by 2.25 m, wheelbase 3.99 m: numbers from memory of the V 3000 family, unchecked; the oval front from photographs.
def ford(v, load='tilt'):
    h = v.part('hull'); L = v.level; ax = 2.16; k = dict(axles=[(ax, .80, 0), (-1.74, .80, .24)], r=.46, bed=(-3.15, .28), nose=3.01)
    wheels(v, k['axles'], .46, .19, holes=10, rim=.62); underside(h, k)
    bonnet(h, [(1.42, 1.38, .60, .74, 1.36, 1.68), (2.05, 2.02, .44, .72, 1.36, 1.64), (2.62, 2.54, .34, .66, 1.24, 1.56), (2.80, 2.70, .22, .66, 1.14, 1.42)], louvres=6)
    grille(h, 2.806, 2.735, .15, .17, .74, 1.28, 13, horizontal=True)
    cab(h, [(.38, 1.44, .86, .58), (.38, 1.44, .86, 1.62), (.44, 1.16, .74, 2.08), (.50, 1.06, .64, 2.20), (.62, .90, .44, 2.25)], corner=.24)
    for s in h.mirror():
        path = [(2.84, .60)] + over(ax, .62, 20, 140, 7, .55) + [(1.48, .72), (1.30, .56)]
        mudguard(h, path, .42, 1.04, .10, keep=(0, 2, 4, 6, 9) if L == 1 else (0, 2, 5, 9)); h.box(.34, 1.34, .84, 1.02, .50, .56, 'paint', 1)
        if L == 0: h.poly([(2.82, .44, .62), (2.68, .44, .9), (2.40, .44, 1.1), (2.1, .44, 1.17), (1.7, .44, 1.0), (1.5, .5, .7)][::-1], 'paint', 0)
        h.lathe([(-.16, 0), (-.13, .06), (-.02, .105), (.02, .10), (.03, 0)][0 if L == 0 else 1:], v.seg(9), (2.58, .72, 1.12), 'x', ['paint', 'paint', 'paint', 'lamp'][0 if L == 0 else 1:], 1)
    bumper(h, 3.05, 1.0, .58, .13)
    with h.at(frame((3.052, 0, .58), (1, 0, 0))): number_plate(h)
    body(h, -3.15, .28, 1.12, 1.10, .52, 3, 5)
    if L < 2:
        h.tube([(-.70, -.84, .74), (0, -.84, .74)], .20, v.seg(8), 'paint', 1); h.box(-.4, .1, .72, 1.0, .58, .88, 'paint', 1); h.lathe([(0, .44), (.05, .455), (.16, .455), (.18, .28), (.12, .24), (.12, 0)], v.seg(12), (-2.72, 0, .76), 'z', ['rubber'] * 3 + ['paint'] * 2, 0)
    with h.at(frame((-3.17, .72, .90), (-1, 0, 0))): number_plate(h, .36, .16); h.box(.55, .65, -.04, .04, 0, .04, 'red', -1)
    loads(v, h, load, (-3.15, .28, 1.09, 1.10, 1.62), 2.78, 4, 'canvas')
    v.place('hitch', (-3.2, 0, .74), (-1, 0, 0)); v.place('exhaust', (-1.0, -.6, .5), (-1, -.3, 0)); v.place('seat_driver', (.80, .38, 1.32)); v.place('seat_1', (.80, -.38, 1.32))


# An older lorry of about 1930 (the kind of a Magirus M 30 or Hansa-Lloyd): square cab, upright screen, flat mudguards. 5.9 by 2.2 m. No single type: a free composition.
def old(v, load='sheet'):
    h = v.part('hull'); L = v.level; ax = 2.0; k = dict(axles=[(ax, .78, 0), (-1.60, .80, .24)], r=.46, bed=(-2.95, .34), nose=2.92)
    wheels(v, k['axles'], .46, .19, holes=5, rim=.66); underside(h, k)
    bonnet(h, [(1.36, 1.36, .50, .80, 1.42, 1.60), (2.42, 2.42, .36, .80, 1.36, 1.52)], louvres=14)
    h.box(2.42, 2.50, -.38, .38, .74, 1.56, 'chrome', 1); grille(h, 2.502, 2.502, .32, .32, .80, 1.48, 9, bar='steel', frame_='chrome')
    cab(h, [(.42, 1.38, .82, .82), (.42, 1.38, .82, 1.60), (.42, 1.36, .80, 2.10), (.44, 1.36, .78, 2.18), (.58, 1.2, .5, 2.24)], corner=.07)
    for s in h.mirror():
        mudguard(h, [(2.62, .74), (2.52, .98), (2.22, 1.06), (1.80, 1.05), (1.48, .86), (1.30, .58)], .44, 1.0, .025, keep=(0, 1, 3, 5) if L else None); h.box(.40, 1.32, .82, 1.02, .52, .57, 'boards', 1)
    for s in (1, -1): headlamp(h, (2.56, s * .55, 1.16), .11, stalk=.10, lod=1, mat='chrome')
    bumper(h, 2.95, .96, .62, .09)
    with h.at(frame((2.952, 0, .62), (1, 0, 0))): number_plate(h)
    body(h, -2.95, .34, 1.10, 1.12, .58, 4, 4)
    if L < 2: h.box(-.5, .1, .70, 1.0, .60, .92, 'paint', 1); h.tube([(-.65, -.84, .76), (.05, -.84, .76)], .19, v.seg(8), 'paint', 1)
    with h.at(frame((-2.97, .70, .92), (-1, 0, 0))): number_plate(h, .36, .16)
    loads(v, h, load, (-2.95, .34, 1.07, 1.12, 1.70), 2.75, 4, 'canvas')
    v.place('hitch', (-3.0, 0, .74), (-1, 0, 0)); v.place('exhaust', (-1.0, -.6, .5), (-1, -.3, 0)); v.place('seat_driver', (.85, .38, 1.34)); v.place('seat_1', (.85, -.38, 1.34))


# Krupp L 2 H 143 'Protze', Kfz. 70 with benches and Kfz. 69 (tractor of the 3.7 cm gun): 5.10 by 1.93 by 1.96 m (hood down), wheelbase 2.445 + 0.910 m, track 1.565 m
# (Wikipedia, Krupp Protze; lonesentry.com). A flat twin-row engine, hence the falling nose; spare wheels at the sides roll over humps. Measured on side views (truck-encyclopedia.com).
def krupp(v, load='men'):
    from armoured_cars import guard
    from halftracks import windscreen, tow_hook
    h = v.part('hull'); L = v.level; r = .42
    wheels(v, [(1.82, .78, 0), (-.68, .78, 0), (-1.595, .78, 0)], r, .17, holes=0, rim=.60, hub=.28, dish=.03)
    chassis(h, -2.30, 2.45, .58, .34, .15); axle(h, 1.82, r, .74, ball=False); axle(h, -.68, r, .74); axle(h, -1.595, r, .74)
    bonnet(h, [(1.17, 1.17, .50, .66, 1.16, 1.34), (1.9, 1.88, .37, .64, .92, 1.08), (2.44, 2.38, .28, .58, .80, .93)], louvres=8); grille(h, 2.445, 2.39, .24, .23, .60, .82, 7, bar='paint', horizontal=True)
    for s in h.mirror():
        mudguard(h, [(2.40, .62)] + over(1.82, .55, 25, 140, 6, .47) + [(1.24, .56)], .42, .96, .07, keep=(0, 2, 4, 6, 7) if L == 1 else (0, 2, 5, 7)); guard(h, [(-.09, .48), (-.34, 1.04), (-1.94, 1.04), (-2.16, .47)][::-1], .56, .965)
        h.box(-.10, 1.24, .62, .92, .50, .55, 'paint', 1); h.lathe([(-.06, r * .5), (-.07, r * .93), (0, r), (.07, r * .93), (.06, r * .6), (.03, r * .3), (.05, 0)] if L == 0 else [(-.07, r), (.07, r), (.05, 0)], v.seg(16), (.44, .86, .68), 'y', ['rubber'] * 4 + ['paint'] * 2 if L == 0 else ['rubber', 'paint'], 2)
        h.box(-.02, .08, .30, .66, .56, 1.30, 'paint', 1)
    for s in (1, -1): headlamp(h, (2.40, s * .46, .92), .095, stalk=.05, lod=1); h.tube([(2.30, s * .93, .95), (2.30, s * .93, 1.30)], .008, 3, 'white', 0)
    bumper(h, 2.55, .80, .56, .09, bend=.02)
    with h.at(frame((2.552, 0, .56), (1, 0, 0))): number_plate(h, .40, .085)
    # The open cab
    if L == 3: [h.poly([(1.3, a, .98), (2.35, a, .98), (2.35, b, .98), (1.3, b, .98)], lod=3) for a, b in ((.42, .96), (-.96, -.42))]; h.box(.05, 1.18, -.90, .90, .55, .95, 'leather', 3, 'z-')
    h.box(.05, 1.18, -.66, .66, .60, .66, 'boards', 2); h.box(1.10, 1.18, -.66, .66, .60, 1.30, 'paint', 2, 'z-'); windscreen(h, 1.12, 1.30, .64, .50, .10)
    if L < 2:
        steering(h, (.74, .33, 1.24), .20, 40)
        for y in (.33, -.33): seat(h, .40, y, 1.04, .52, .48, .46, 'leather')
    # The body
    x0, x1, hw, z, zt = -2.21, .02, .95, 1.06, 1.62
    body(h, x0, x1, hw, z, zt - z, 1, 5, mat='paint', floor='boards', beams=3, t=.03)
    if L == 0:
        for s in h.mirror():
            with h.at(frame(((x0 + x1) / 2, hw + .001, (z + zt) / 2), (0, 1, 0))): h.line([(-.55, -.24), (-.55, .24)], closed=False); h.line([(.55, -.24), (.55, .24)], closed=False)
    if load == 'men':
        for s in (1, -1): h.box(x0 + .1, x1 - .1, min(s * .50, s * .88), max(s * .50, s * .88), z + .38, z + .44, 'leather', 1)
        for i in range(8): s = 1 if i < 4 else -1; v.place(f'seat_{i + 2}', (x1 - .38 - (i % 4) * .50, s * .68, z + .44), (0, -s, 0))
        h.tube([(x0 + .06, -.9, zt + .07), (x0 + .06, .9, zt + .07)], .09, v.seg(7), 'canvas', 1)
    else: tilt(h, x0 + .01, x1 - .01, hw + .015, zt - .03, zt + .30, zt + .60, 4, 'tilt', open_back=True)
    with h.at(T(x0 - .12, 0, .60)): tow_hook(h)
    with h.at(frame((x0 - .02, .60, .92), (-1, 0, 0))): number_plate(h, .30, .15); h.box(.24, .34, -.04, .04, 0, .04, 'red', -1)
    v.place('hitch', (x0 - .22, 0, .60), (-1, 0, 0)); v.place('exhaust', (-.4, -.7, .45), (-1, -.3, 0)); v.place('seat_driver', (.42, .33, 1.04)); v.place('seat_1', (.42, -.33, 1.04))


KINDS = {        # the game picks among GermanTruck, .1, .2 ... by chance
    'GermanTruck': (lambda v: blitz(v, 'tilt'), 'german1939', (2.2, 3.3, .1)),
    'GermanTruck.1': (lambda v: blitz(v, 'crates'), 'field', (4.1, 8.3, .2)),
    'GermanTruck.2': (lambda v: mercedes(v, 'tilt'), 'field', (3.1, 6.3, .6)),
    'GermanTruck.3': (lambda v: ford(v, 'tilt_open'), 'civil_brown', (6.6, 4.4, .9)),
    'GermanTruck.4': (lambda v: old(v, 'sheet'), 'civil_green', (1.9, 5.4, .3)),
    'GermanTruck.5': (lambda v: blitz(v, 'men'), 'german1939', (7.7, 1.3, .4)),
    'GermanTruck.6': (lambda v: mercedes(v, 'drums'), 'german1939', (11.1, 2.3, .6)),
    'GermanTruck.8': (lambda v: krupp(v, 'men'), 'german1939', (4.8, 7.3, .5)),
    'GermanTruck.9': (lambda v: krupp(v, 'tilt'), 'german1939', (10.2, 3.9, .2)),
    'GermanTruck.7': (lambda v: old(v, 'tilt'), 'civil_blue', (8.9, 5.0, .7)),
}

"""Traffic of the towns and roads, 1936 to 1939 and on into the war: cars, taxi, vans, buses, tram and trailer, lorries, tank lorry, fire engines, tractor, motorcycle, carts. No maker's badge or name anywhere.
Lengths, widths, heights, wheelbases from Wikipedia: Opel P4 3.34 by 1.425 by 1.64, 2.286; Opel Kadett 3.80 by 1.375 by 1.50, 2.337; DKW F7 3.985 by 1.48 by 1.50, 2.61; Mercedes 170 V 4.27 by 1.57 by 1.56, 2.845;
Mercedes 260 D 4.55 by 1.63 by 1.60, 3.05; Polski Fiat 508 III 3.515 by 1.40 by 1.51, 2.30; Hanomag 2/10 2.78 by 1.18 by 1.60, 1.92; tram 10.4 by 2.16 by 3.3 m, 3.0 m between its axles (pl.wikipedia, Konstal N; a two-axled car of
the usual size); Ursus C-45, like the Lanz it copies, 3.43 by 1.80 by 2.26. Buses and carts: free, sizes from memory. Bodies: from memory of photographs; colours are guesses."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import colours, lorries, paint, small_cars
from kit import *
from parts import *
from cars import *
from lorries import wheels, over
from small_cars import car, KSTAFF
from carts import *
up = (1, 0, 0)

P4 = dict(fx=.98, rx=-1.306, y=.57, r=.335, w=.12, z0=.40, hw=.64, bonnet=[(.44, .42, .44, .58, .98, 1.12), (.9, .88, .33, .58, .96, 1.10), (1.30, 1.26, .25, .52, .94, 1.08)], grille=(1.305, 1.265, .21, .20, .54, 1.0), shell='chrome', bar='chrome',
    wing=[(.64, .56), (.46, .40)], lamp=(1.26, .42, .84), lampcol='chrome', nose=1.52, closed=[(-1.70, .44, .60, .40), (-1.66, .44, .67, 1.02), (-1.54, .34, .62, 1.46), (-1.38, .26, .52, 1.59), (-1.0, 0, .36, 1.64)], spare=[(-1.76, 0, .74, '-x')], louvres=14)
KADETT = dict(fx=1.12, rx=-1.217, y=.56, r=.32, w=.13, z0=.36, hw=.63, bonnet=[(.58, .54, .44, .56, .92, 1.08), (1.1, 1.06, .34, .54, .88, 1.03), (1.62, 1.44, .19, .48, .78, .93)], grille=(1.625, 1.455, .15, .13, .50, .84), bar='chrome',
    wing=[(.78, .56), (.60, .36)], lamp=(1.42, .47, .80), nose=1.80, closed=[(-1.86, .58, .57, .36), (-1.74, .56, .665, .97), (-1.02, .18, .54, 1.40), (-.80, .06, .44, 1.48), (-.55, -.10, .28, 1.50)], louvres=10)
DKW = dict(fx=1.34, rx=-1.27, y=.60, r=.34, w=.13, z0=.38, hw=.68, bonnet=[(.66, .62, .44, .58, .96, 1.12), (1.1, 1.06, .35, .56, .93, 1.08), (1.60, 1.46, .22, .50, .88, 1.04)], grille=(1.605, 1.47, .19, .16, .52, .96), shell='chrome', bar='chrome',
    wing=[(.98, .58), (.76, .38)], lamp=(1.60, .42, .84), lampcol='chrome', nose=1.86, closed=[(-1.96, .66, .58, .38), (-1.90, .66, .68, .98), (-1.62, .40, .62, 1.36), (-1.42, .30, .52, 1.47), (-1.0, .10, .34, 1.50)], spare=[(-2.0, 0, .74, '-x')], louvres=12)
M170 = dict(fx=1.36, rx=-1.485, y=.66, r=.35, w=.14, z0=.40, hw=.74, bonnet=[(.70, .66, .44, .60, 1.0, 1.16), (1.25, 1.22, .32, .60, .97, 1.12), (1.80, 1.72, .23, .52, .93, 1.07)], grille=(1.805, 1.73, .19, .18, .56, 1.0), shell='chrome', bar='chrome',
    wing=[(.96, .60), (.74, .40)], lamp=(1.68, .43, .87), lampcol='chrome', nose=2.06, closed=[(-2.14, .70, .62, .40), (-1.96, .68, .725, 1.02), (-1.38, .40, .60, 1.44), (-1.20, .28, .52, 1.53), (-.90, .04, .36, 1.56)], louvres=16)
FIAT = dict(fx=1.10, rx=-1.20, y=.585, r=.325, w=.125, z0=.40, hw=.66, bonnet=[(.50, .46, .43, .56, .95, 1.10), (.95, .92, .32, .56, .92, 1.07), (1.42, 1.33, .22, .50, .88, 1.03)], grille=(1.425, 1.34, .18, .16, .52, .94), shell='chrome', bar='chrome',
    wing=[(.74, .56), (.56, .38)], lamp=(1.36, .41, .83), lampcol='chrome', nose=1.64, closed=[(-1.78, .50, .58, .40), (-1.72, .50, .66, .98), (-1.50, .30, .60, 1.38), (-1.32, .22, .50, 1.48), (-.95, 0, .34, 1.51)], spare=[(-1.82, 0, .74, '-x')], louvres=14)
TAXI = dict(fx=1.52, rx=-1.53, y=.67, r=.37, w=.15, z0=.44, hw=.78, bonnet=[(.86, .84, .48, .64, 1.08, 1.26), (1.4, 1.38, .36, .64, 1.05, 1.22), (1.96, 1.92, .26, .58, 1.02, 1.19)], grille=(1.965, 1.925, .22, .21, .60, 1.10), shell='chrome', bar='chrome',
    wing=[(1.10, .64), (.86, .44)], lamp=(1.86, .46, .94), lampcol='chrome', nose=2.22, closed=[(-2.18, .86, .70, .44), (-2.12, .86, .76, 1.10), (-1.98, .74, .70, 1.56), (-1.80, .66, .60, 1.68), (-1.4, .40, .40, 1.72)], spare=[(-2.22, 0, .84, '-x')], louvres=16)


def fine(v, k):
    """Bright strips and a second pair of windows, which the makers of car() left out for the army; doors stand between them."""
    h = v.part('hull')
    if v.level: return
    c = k['closed']; i = next(i for i, q in enumerate(c) if q[3] > .9); (b0, b1, bw, bz), (w0, w1, ww, wz) = c[i], c[i + 1]
    for s in h.mirror():
        with on(h, (b1, bw, k['z0']), (b0, bw, k['z0']), (b1, bw, bz), (.5, .5)): h.line([(-(b1 - b0) * .47, (bz - k['z0']) * .47), ((b1 - b0) * .47, (bz - k['z0']) * .47)], .014, 'chrome', closed=False, z=.008)
    h.box(k['nose'] - .02, k['nose'] + .012, -.34, .34, k['r'] + .03, k['r'] + .09, 'chrome', -1)
def saloon(k, more=None):
    def b(v):
        car(v, k); fine(v, k)
        if more: more(v, k)
    return b


def taxi(v, k):
    """A chequered band round the waist, as Berlin's taxis wore it, a sign on the roof, a meter outside."""
    h = v.part('hull'); (b0, b1, bw, bz) = k['closed'][1]; n = 26; w = (b1 - b0) * .94 / n
    if v.level == 0:
        for s in h.mirror():
            with on(h, (b1, bw, k['z0']), (b0, bw, k['z0']), (b1, bw, bz), (.5, .88)):
                for j in range(2):
                    for i in range(n): x = -(b1 - b0) * .47 + i * w; h.poly([(x, j * w - w, .004), (x + w, j * w - w, .004), (x + w, j * w, .004), (x, j * w, .004)], 'white' if (i + j) % 2 else 'black', -1)
    zt = k['closed'][-1][3]; xt = k['closed'][-1][1] - .06; xb, hb, zb = k['bonnet'][0][0], k['hw'], k['bonnet'][0][5]
    h.box(xt - .08, xt, -.17, .17, zt - .05, zt + .07, 'white', 1, 'z-')
    if v.level == 0:
        with h.at(frame((xt + .002, 0, zt + .015), (1, 0, 0))): write(h, 'TAXI', .075)
        h.box(xb - .06, xb + .06, -hb * .86 - .05, -hb * .86 + .03, zb - .08, zb + .12, 'steel', 0)


def panes(h, x0, x1, y, z0, z1, n, gap=.10, curtain=None):
    """A row of windows on the left side wall (use inside mirror)."""
    w = (x1 - x0) / n
    for i in range(n):
        a, b = x0 + i * w + gap / 2, x0 + (i + 1) * w - gap / 2
        with h.at(frame(((a + b) / 2, y, (z0 + z1) / 2), (0, 1, 0))): h.poly([(-(b - a) / 2, -(z1 - z0) / 2, .004), ((b - a) / 2, -(z1 - z0) / 2, .004), ((b - a) / 2, (z1 - z0) / 2, .004), (-(b - a) / 2, (z1 - z0) / 2, .004)], 'glass', -1); h.rect(b - a, z1 - z0, w=.016, z=.006)
def coach(h, x0, x1, hw, z0, zw, zt, mat='paint', roof='roof', lean=.0, round_=.26, below=None):
    """A long body with an arched roof: below the windows, the windows' band, the roof."""
    L = h.v.level; n = (4, 2, 1, 1)[L]; zs = zt - round_
    arc = [(hw - round_ + round_ * math.cos(math.pi / 2 * i / (n + 1)), zs + (zt - .05 - zs) * math.sin(math.pi / 2 * i / (n + 1))) for i in range(1, n + 1)] + [(hw * .5, zt - .012), (0, zt)]
    half = [(hw - .04, z0), (hw, z0 + .12), (hw, zw), (hw - .01, zs)] + arc; full = half + [(-y, z) for y, z in reversed(half[:-1])]; m = len(full)
    v = [(x + (lean * (z - zw) / (zt - zw) if x == x1 and z > zw else 0), y, z) for x in (x0, x1) for y, z in full]; f = []; ms = []
    for i in range(m): j = (i + 1) % m; f.append((i, j, m + j, m + i)); z = (full[i][1] + full[j][1]) / 2; ms.append(roof if z > zs + .02 else (below or mat) if z < zw - .01 else mat)
    f += [tuple(range(m - 1, -1, -1)), tuple(range(m, 2 * m))]; ms += [mat, mat]; h.add(v, f, ms, False, 3)


def bus(v, polish=False):
    """A town or country bus with its engine in front under a bonnet, 8.9 by 2.3 by 2.75 m."""
    h = v.part('hull'); L = v.level; fx, rx, r = 3.15, -1.75, .47
    wheels(v, [(fx, .90, 0), (rx, .84, .25)], r, .21, holes=8, rim=.62); chassis(h, -4.2, 4.2, .70, .40)
    axle(h, fx, r, .84, ball=False); axle(h, rx, r, .80)
    bonnet(h, [(2.62, 2.58, .60, .78, 1.40, 1.62), (3.3, 3.28, .46, .76, 1.36, 1.56), (4.05, 3.98, .33, .68, 1.30, 1.50)], louvres=20); grille(h, 4.055, 3.985, .28, .26, .74, 1.38, 13); coach(h, -4.45, 2.70, 1.14, .62, 1.46, 2.74, below='second' if polish else None)
    for s in h.mirror(): mudguard(h, [(3.86, .66)] + over(fx, .62, 25, 135, 6, .55) + [(2.45, .70), (2.25, .50)], .52, 1.12, .07, keep=(0, 2, 4, 6, 8) if L == 1 else (0, 2, 5, 8)); mudguard(h, over(rx, .62, 8, 172, 6, .50), 1.0, 1.17, .02, keep=(0, 2, 3, 5))
    for s in (1, -1): headlamp(h, (3.86, s * .52, 1.12), .125, stalk=.08, lod=1, mat='chrome')
    bumper(h, 4.32, 1.02, .60, .12, bend=.05, mat='chrome'); h.box(-4.62, -4.48, -.9, .9, .55, .64, 'dark', 1)
    v.place('seat_driver', (2.05, .55, 1.35)); v.place('exhaust', (-4.5, -.6, .45), (-1, 0, 0))
    for i in range(8): v.place(f'seat_{i + 1}', (1.0 - (i // 2) * .85, .62 * (1 if i % 2 else -1), 1.30), (1, 0, 0))
    if L: return
    with h.at(frame((2.702, 0, 1.86), (1, 0, 0))): [h.poly([(a, -.28, .004), (b, -.28, .004), (b, .30, .004), (a, .30, .004)], 'glass', -1) for a, b in ((-1.02, -.04), (.04, 1.02))]
    for s in h.mirror():
        panes(h, -4.15, 1.55, 1.136, 1.50, 2.22, 6); panes(h, 1.62, 2.55, 1.136, 1.50, 2.22, 1)
        with h.at(frame((-.9, 1.141, 1.40), (0, 1, 0))): h.box(-3.5, 3.5, -.02, .02, 0, .016, 'chrome', -1, 'z-')
        for x in ((1.2, -3.7) if s < 0 else (2.08,)):
            with h.at(frame((x, 1.141, 1.45), (0, 1, 0))): h.rect(.74, 1.56, w=.014); h.box(-.30, -.26, -.2, .0, 0, .03, 'chrome', -1, 'z-')
    with h.at(frame((-4.452, 0, 1.86), (-1, 0, 0))): h.poly([(-.62, -.26, .004), (.62, -.26, .004), (.62, .26, .004), (-.62, .26, .004)], 'glass', -1); h.rect(1.24, .52, w=.016, z=.006)
    with h.at(frame((2.703, 0, 2.40), (1, 0, 0))): h.poly([(-.55, -.12, .006), (.55, -.12, .006), (.55, .12, .006), (-.55, .12, .006)], 'black', -1); write(h, 'DWORZEC' if polish else 'BAHNHOF', .15, 'white', .009)
    with h.at(T(-1.2, 0, 2.76)): [h.box(-2.4, 1.6, y - .02, y + .02, .06, .10, 'steel', 0) for y in (-.75, .75)]; [h.tube([(x, y, -.05), (x, y, .08)], .012, 3, 'steel', 0) for x in (-2.3, -.4, 1.5) for y in (-.75, .75)]
    with h.at(frame((-4.456, .55, 1.02), (-1, 0, 0))): number_plate(h, .40, .16)


def inset(q, d):
    """A convex outline drawn in by d on every side, so that the slopes between two of them are flat."""
    n = len(q); out = []; P = [Vector(p) for p in q]
    for i in range(n):
        a, b, c = P[i - 1], P[i], P[(i + 1) % n]; e, f = (b - a).normalized(), (c - b).normalized(); m = Vector((-e.y - f.y, e.x + f.x)); m /= max(.2, m.dot(Vector((-e.y, e.x)))); out.append(tuple(b + m * d))
    return out
def tram(v, motor=True, col='BAHNHOF'):
    """A two-axled tram, driver's platforms at both ends; z = 0 is the top of the rail, gauge 1.435 m. `Trailer`: without collector and lamps."""
    h = v.part('hull'); L = v.level; r = .39
    for i, x in enumerate((1.5, -1.5)):
        for s, n in ((1, 'l'), (-1, 'r')):
            if i or s < 0: v.copy(f'wheel_{n}{i + 1}', 'wheel_l1', (x, s * .72, r), s < 0)
            else:
                p = v.part('wheel_l1', (x, .72, r), radius=r)
                p.lathe([(-.09, 0), (-.09, .42), (-.05, .42), (-.05, r), (.06, r), (.06, r - .07), (.03, r - .08), (.03, .11), (.07, .10), (.07, 0)] if L == 0 else [(-.07, 0), (-.07, r), (.06, r), (.06, 0)], v.seg(16), (x, .72, r), 'y', 'steel', 3)
        h.tube([(x, -.7, r), (x, .7, r)], .06, 5, 'dark', 1, caps=False)
    for s in (1, -1): h.box(-2.3, 2.3, s * .92 - .05, s * .92 + .05, .34, .56, 'dark', 2); [h.box(x - .16, x + .16, *sorted((s * .84, s * 1.0)), .28, .50, 'steel', 1) for x in (1.5, -1.5)]
    h.box(-3.0, 3.0, -.80, .80, .50, .76, 'dark', 2)
    n = (3, 2, 1, 1)[L]; ends = [(5.05, .62), (4.75, .92)] if L < 3 else [(4.95, .85)]
    plan = [(x, s * w) for s in (-1, 1) for x, w in (ends if s > 0 else ends[::-1])]; plan = [(3.55, -1.08)] + plan + [(3.55, 1.08)]
    full = plan + [(-x, -y) for x, y in plan]                                       # the body seen from above, against the clock
    h.prism(full, .72, 1.62, 'z', 'paint', 3, 'hi'); h.prism([(x * .998, y * .995) for x, y in full], 1.62, 2.62 if L < 3 else 3.02, 'z', 'second', 3, 'lo hi'); k = [(0, 2.62), (.03, 2.78), (.16, 2.96), (.50, 3.08)] if L < 2 else [(0, 2.62), (.24, 3.04)] if L == 2 else [(.05, 3.02)]
    h.loft([[(x, y, z) for x, y in inset(full, q)] for q, z in k], 'roof', 3, 'hi') if L < 3 else h.poly([(x, y, 3.02) for x, y in full], 'roof', 3); h.box(-3.3, 3.3, -.62, .62, 3.02, 3.26, 'roof', 1, 'z-', top=(-3.25, 3.25, -.52, .52))
    for e in (1, -1):
        if L < 2: h.box(*sorted((e * 5.0, e * 5.28)), -.10, .10, .52, .66, 'steel', 1); h.box(*sorted((e * 4.2, e * 4.7)), -.80, .80, .22, .28, 'dark', 1); [h.box(*sorted((e * 4.6, e * 4.7)), *sorted((s * .5, s * .56)), .22, .74, 'dark', 1) for s in (1, -1)]
        if L == 0:
            with h.at(R('Z', 0 if e > 0 else 180)):
                with h.at(frame((5.052, 0, 2.10), (1, 0, 0))): h.poly([(-.56, -.36, .004), (.56, -.36, .004), (.56, .40, .004), (-.56, .40, .004)], 'glass', -1); h.rect(1.12, .76, 0, .02, w=.02, z=.006)
                for s in h.mirror():
                    with on(h, (5.05, .62, 1.74), (4.75, .92, 1.74), (5.05, .62, 2.50), (.5, .5)): h.poly([(-.15, -.36, .004), (.15, -.36, .004), (.15, .40, .004), (-.15, .40, .004)], 'glass', -1)
                    with h.at(frame((4.15, 1.0, 1.60), (.13, 1, 0))): h.rect(.86, 1.62, w=.018); h.poly([(-.36, .12, .004), (.36, .12, .004), (.36, .88, .004), (-.36, .88, .004)], 'glass', -1); h.box(.36, .40, -.3, .5, 0, .03, 'brass', -1, 'z-')
                    h.box(3.8, 4.5, .86, 1.06, .40, .44, 'boards', 0); [h.box(x - .02, x + .02, .84, .90, .40, .74, 'dark', 0) for x in (3.85, 4.45)]
                if motor:
                    with h.at(frame((5.054, 0, 1.18), (1, 0, 0))): h.lathe([(0, .13), (.05, .13), (.06, .11), (.06, 0)], 12, mat=['chrome', 'chrome', 'lamp'], lod=0)
                    with h.at(frame((4.98, 0, 2.84), (1, 0, .3))): h.box(-.55, .55, -.12, .12, 0, .05, 'black', 0, 'z-'); 
                    with h.at(frame((5.03, 0, 2.855), (1, 0, .3))): write(h, col, .14, 'white', .008)
                with h.at(frame((5.054, 0, 1.45), (1, 0, 0))): h.box(-.14, .14, -.07, .07, 0, .006, 'white', -1, 'z-'); write(h, 'XV', .10)
    for s in h.mirror():
        if L == 0: panes(h, -3.4, 3.4, 1.075, 1.72, 2.48, 7, .12); 
        if L == 0:
            with h.at(frame((0, 1.081, 1.64), (0, 1, 0))): h.box(-3.5, 3.5, -.03, .03, 0, .02, 'wood', -1, 'z-'); h.line([(-3.5, -.62), (3.5, -.62)], .02, 'second', closed=False)
    if motor:                                                    # a bow that slides along the wire at 5.2 m
        z = 3.26
        if L < 3: [h.tube([(-.5, s * .5, z), (.6, s * .62, 5.10)], .022, 4 if L == 0 else 3, 'steel', 2) for s in (1, -1)]; h.tube([(.6, -.85, 5.02), (.6, -.62, 5.12), (.6, .62, 5.12), (.6, .85, 5.02)], .028, 4 if L == 0 else 3, 'steel', 2)
        else: h.poly([(-.5, -.5, z), (.6, -.62, 5.1), (.6, .62, 5.1), (-.5, .5, z)], 'steel', 9)
        h.box(-.8, .1, -.6, .6, z, z + .10, 'steel', 1)
    v.place('seat_driver', (4.35, 0, 1.0)); v.place('hitch', (-5.28, 0, .59), (-1, 0, 0)); v.place('tow', (5.28, 0, .59), (1, 0, 0))


def bare(v, f, *a):
    """One of the army's lorries without its body: what follows is put on the empty frame."""
    old = lorries.body, lorries.loads; lorries.body = lambda *a, **k: None; lorries.loads = lambda *a, **k: None
    try: f(v, *a)
    finally: lorries.body, lorries.loads = old
def tanker(v):
    """A petrol lorry: an oval tank in three compartments; no company's name."""
    bare(v, lorries.old); h = v.part('hull'); L = v.level; n = v.seg(16); x0, x1, zc = -3.0, .28, 1.66
    e = lambda k, x: [(x, math.cos(2 * math.pi * (i + .5) / n) * .98 * k, zc + math.sin(2 * math.pi * (i + .5) / n) * .62 * k) for i in range(n)]
    h.loft([e(.86, x0 - .06), e(1, x0), e(1, x1), e(.86, x1 + .06)] if L < 2 else [e(1, x0), e(1, x1)], 'paint', 3, smooth=L < 2)
    for s in (1, -1): h.box(x0, x1, s * .50 - .06, s * .50 + .06, .84, 1.16, 'dark', 2)
    for x in (-2.45, -1.36, -.27): h.lathe([(0, .24), (.10, .24), (.12, .20), (.12, 0)], v.seg(10), (x, 0, 2.26), mat='paint', lod=1)
    if L: return
    for x in (-1.92, -.82): h.loft([[(xx, y * 1.006, zc + (z - zc) * 1.006) for _, y, z in e(1, 0)] for xx in (x - .03, x + .03)], 'chrome', 0, '')
    h.box(x0, x1, -.30, .30, 2.265, 2.285, 'boards', 0); h.box(x0 - .02, x0 + .30, -.80, .80, .60, 1.0, 'paint', 0); [h.tube([(x0 - .1, s * .22, .5), (x0 - .1, s * .22, 2.4), (x0 + .2, s * .22, 2.42)], .016, 4, 'steel', 0) for s in (1, -1)]
    for i in range(6): h.tube([(x0 - .1, -.22, .7 + i * .27), (x0 - .1, .22, .7 + i * .27)], .012, 3, 'steel', 0)


def fire(v, polish=False):
    """A fire engine: crew cab as wide as the pump body behind it, lockers with shutters, a ladder on the roof, a hose reel at the back."""
    if polish:
        import polish as P; keep = P.body; P.body = lambda *a, **k: None
        try: P.fiat(v, 'none')
        finally: P.body = keep
    else: bare(v, lorries.mercedes)
    h = v.part('hull'); L = v.level; x0, x1, hw, z0, zt = (-3.0, .06, 1.04, .86, 2.16) if polish else (-3.2, .46, 1.12, .92, 2.24)
    h.box(x0, x1, -hw, hw, z0, zt, 'paint', 3, top=(x0 + .04, x1, -hw + .05, hw - .05))
    for s in h.mirror():
        if L: break
        n = 4; w = (x1 - x0 - .2) / n
        with h.at(plate((x1, hw, z0), (x0, hw, z0), (x1, hw - .05, zt), (.5, .5))):
            for i in range(n):
                x = -(x1 - x0) / 2 + .1 + (i + .5) * w
                if i == 0: h.poly([(x - w * .40, .06, .004), (x + w * .40, .06, .004), (x + w * .40, .52, .004), (x - w * .40, .52, .004)], 'glass', -1); h.rect(w * .86, 1.16, x, 0, w=.014); h.box(x + w * .28, x + w * .36, -.08, -.05, 0, .03, 'chrome', -1, 'z-')
                else: h.rect(w * .90, 1.12, x, 0, w=.016); [h.box(x - w * .43, x + w * .43, -.52 + j * .085, -.515 + j * .085, 0, .010, 'gap', -1, 'z-') for j in range(13)]; h.box(x - .10, x + .10, -.50, -.47, 0, .03, 'chrome', -1, 'z-')
        h.box(x0 + .2, x1 + .9, hw - .02, hw + .10, .52, .57, 'boards', 0); h.tube([(x0 + .1, hw - .05, zt + .06), (x1 - .1, hw - .05, zt + .06)], .02, 4, 'chrome', 0)
    for q in (0, 1):                                              # the ladder, two lengths one on the other
        z = zt + .14 + q * .12
        for s in (1, -1): h.box(x0 - .35 + q * .3, x1 + 1.0 - q * .2, s * (.30 - q * .05) - .025, s * (.30 - q * .05) + .025, z - .035, z + .035, 'wood', 2 if q == 0 else 1)
        if L == 0: [h.tube([(x0 - .2 + i * .30, -.27, z), (x0 - .2 + i * .30, .27, z)], .014, 4, 'wood', 0) for i in range(int((x1 - x0 + 1.0) / .30))]
    for x in (x0 + .3, x1 - .2): h.box(x - .03, x + .03, -.40, .40, zt, zt + .10, 'steel', 1)
    for s in (1, -1): h.lathe([(-.05, 0), (-.05, .34), (.05, .34), (.05, 0)], v.seg(14), (x0 - .20, s * .62, 1.0), 'y', ['wood', 'rope', 'wood'], 1)
    h.lathe([(-.40, 0), (-.40, .22), (.40, .22), (.40, 0)], v.seg(10), (x0 - .22, 0, 1.3), 'y', 'canvas', 1); h.lathe([(0, .09), (.10, .10), (.16, .06), (.17, 0)], 9, (x1 + .75, 0, 2.36 if not polish else 2.24), mat='brass', lod=0)
    v.place('seat_2', (x1 - .5, .4, 1.36)); v.place('seat_3', (x1 - .5, -.4, 1.36)); v.place('ladder', (x0, 0, zt + .2), (1, 0, 0))


def bulldog(v, pneumatic=False):
    """The one-cylinder hot-bulb tractor of German and Polish farms: a tall block with the lamp-shaped head in front, a flywheel on each side, a pipe on top. Iron wheels with cleats, or tyres."""
    h = v.part('hull'); L = v.level; fx, rx, rf, rr = 1.02, -.86, .38, .66
    for i, (x, y, r, w) in enumerate(((fx, .56, rf, .15), (rx, .68, rr, .32))):
        name = f'wheel_l{i + 1}'
        if pneumatic: tyre(v, name, (x, y, r), r, w, rim=.55, sides=18, holes=6, hub=.24)
        else:
            p = v.part(name, (x, y, r), radius=r)
            with p.at(T(x, y, r)):
                if L >= 2: p.lathe([(-w / 2, 0), (-w / 2, r), (w / 2, r), (w / 2, 0)], v.seg(14), axis='y', mat='steel', lod=3)
                else:
                    p.lathe([(-w / 2, r - .02), (-w / 2, r), (w / 2, r), (w / 2, r - .02), (-w / 2, r - .02)], v.seg(20), axis='y', mat='steel', lod=1, smooth=False); p.lathe([(-w * .35, 0), (-w * .35, .10), (w * .5, .08), (w * .5, 0)], v.seg(9), axis='y', mat='steel', lod=1)
                    for a in range(10 if i else 8): t = 2 * math.pi * a / (10 if i else 8); p.tube([(math.cos(t) * .07, w * .25 * (-1) ** a, math.sin(t) * .07), (math.cos(t) * (r - .015), w * .32 * (-1) ** a, math.sin(t) * (r - .015))], .016, 4 if L == 0 else 3, 'steel', 1, caps=False)
                    for a in range(18 if i else 0):
                        with p.at(R('Y', a * 20)): p.box(-.02, .02, -w * .48 if a % 2 else 0, 0 if a % 2 else w * .48, r - .005, r + .05, 'steel', 0, 'z-')
                    if not i: p.lathe([(-.015, r), (0, r + .03), (.015, r)], v.seg(20), axis='y', mat='steel', lod=0)
        v.copy(f'wheel_r{i + 1}', name, (x, -y, r), True)
    h.tube([(fx, -.52, rf), (fx, .52, rf)], .05, 6, 'steel', 1); h.box(fx - .10, fx + .10, -.14, .14, rf, .62, 'steel', 1); h.tube([(rx, -.6, rr), (rx, .6, rr)], .10, 7, 'steel', 1, caps=False)
    h.box(-.95, .10, -.27, .27, .46, 1.02, 'paint', 3); h.box(.05, 1.28, -.27, .27, .55, 1.30, 'paint', 3, top=(.05, 1.26, -.24, .24))                                        # gearbox and engine block
    h.lathe([(0, .17), (.10, .16), (.14, .12), (.22, .10), (.23, 0)], v.seg(12), (1.27, 0, .92), 'x', 'steel', 2); h.lathe([(0, .10), (.10, .11), (.11, 0)], 9, (1.27, 0, 1.18), 'x', ['chrome', 'lamp'], 0)
    for s in (1, -1): h.lathe([(0, .31), (.10, .31), (.10, .26), (.07, .25), (.07, 0)] if L == 0 else [(0, .31), (.10, .31), (.10, 0)], v.seg(16), (.55, s * .30, .92), 'y' if s > 0 else '-y', 'steel', 2)
    h.box(.16, .92, -.26, .26, 1.28, 1.42, 'paint', 1, 'z-', top=(.20, .90, -.18, .18)); h.tube([(.86, -.10, 1.36), (.86, -.10, 2.02)], .055, v.seg(8), 'rust', 2); h.lathe([(0, .10), (.26, .10), (.30, .05), (.30, 0)], 9, (.86, -.10, 1.62), mat='rust', lod=0)
    for s in h.mirror(): h.prism([(rx + math.cos(math.radians(a)) * (rr + .10), rr + math.sin(math.radians(a)) * (rr + .10)) for a in (15, 45, 75, 105, 135)] + [(rx + math.cos(math.radians(a)) * (rr + .085), rr + math.sin(math.radians(a)) * (rr + .085)) for a in (135, 105, 75, 45, 15)], .50, .86, 'y', 'paint', 2) if L < 2 else h.box(rx - .5, rx + .55, .50, .86, 1.36, 1.42, 'paint', 3)
    h.box(-1.20, -.10, -.50, .50, .70, .75, 'steel', 1); h.box(-1.02, -.60, -.22, .22, 1.10, 1.16, 'steel', 1); h.box(-1.06, -1.02, -.22, .22, 1.14, 1.40, 'steel', 1); h.tube([(-.85, 0, .75), (-.85, 0, 1.12)], .04, 5, 'steel', 0)
    if L < 2: steering(h, (-.42, 0, 1.46), .21, 35); h.tube([(-.38, 0, 1.44), (.10, 0, 1.18)], .02, 4, 'steel', 0)
    if L == 0:
        for s in h.mirror():
            with h.at(frame((.66, .262, .80), (0, 1, 0))): h.row((-.5, -.2), (.5, -.2), 8, r=.014)
            with h.at(frame((1.05, .255, 1.10), (0, 1, 0))): louvres(h, .28, .30, 6, t=.012)
        h.tube([(-.3, .3, .8), (-.3, .34, 1.2)], .014, 4, 'steel', 0)
    h.box(-1.36, -1.10, -.05, .05, .52, .60, 'steel', 1)
    v.place('seat_driver', (-.80, 0, 1.16)); v.place('hitch', (-1.36, 0, .56), (-1, 0, 0)); v.place('exhaust', (.86, -.10, 2.05), (0, 0, 1))


def cart(v, what):
    """A town cart behind a pair: coal in sacks and loose, milk in cans, barrels, or a load of bricks."""
    h = v.part('hull'); L = v.level; xf, xr, rf, rr, z = 1.05, -1.05, .42, .54, .92; w = 'paint'
    for n, x, r in ((1, xf, rf), (2, xr, rr)): wood_wheel(v, f'wheel_l{n}', (x, .70, r), r, .07, mat=w); v.copy(f'wheel_r{n}', f'wheel_l{n}', (x, -.70, r), True); carriage(h, x, r, .62, z, w) if L < 2 else None
    h.box(-1.75, 1.65, -.78, .78, z, z + .07, 'oldplank', 3); team(v, h, xf + .1, rf + .08, wood=w)
    h.box(1.25, 1.62, -.62, .62, z + .46, z + .52, 'oldplank', 2); [h.box(1.28, 1.58, *sorted((s * .50, s * .56)), z + .07, z + .46, w, 1) for s in (1, -1)]; v.place('seat_driver', (1.42, .25, z + .52)); v.place('seat_1', (1.42, -.25, z + .52))
    if what == 'coal':
        for a, b, c, d in ((-1.75, 1.15, .74, .78), (-1.75, 1.15, -.78, -.74), (-1.75, -1.71, -.74, .74), (1.11, 1.15, -.74, .74)): h.box(a, b, c, d, z + .07, z + .40, w, 2, 'z-')
        h.convex([(-1.7, s * .72, z + .34) for s in (1, -1)] + [(1.1, s * .72, z + .34) for s in (1, -1)] + [(-1.1, .25, z + .66), (.3, .3, z + .72), (-.4, -.3, z + .70), (.8, -.2, z + .56)], 'coal', 3)
        S = [(-1.3, .3), (-1.35, -.32), (-.75, -.05), (.55, .35)] if L < 2 else []
        for i, (x, y) in enumerate(S): h.lathe([(0, .18), (.10, .24), (.42, .22), (.55, .12), (.62, .15), (.62, 0)] if L == 0 else [(0, .2), (.45, .22), (.6, 0)], v.seg(8), (x, y, z + .48 + .1 * (i % 2)), mat='sack', lod=1)
    if what == 'milk':
        for x in ([-1.45 + .42 * i for i in range(6)] if L < 2 else ()):
            for y in (-.50, 0, .50): h.lathe([(0, .16), (.40, .16), (.50, .10), (.56, .10), (.57, .12), (.62, .11), (.62, 0)] if L == 0 else [(0, .16), (.42, .16), (.62, .09), (.62, 0)], (8, 5)[L], (x, y, z + .07), mat='milkcan', lod=1)
        if L >= 2: h.box(-1.6, .80, -.65, .65, z + .07, z + .60, 'milkcan', 3)
        for y in (-.76, .76): h.box(-1.72, 1.1, y - .02, y + .02, z + .34, z + .42, w, 1); [h.box(x - .025, x + .025, y - .025, y + .025, z, z + .42, w, 1) for x in (-1.7, -.3, 1.05)]
    if what == 'beer':
        for i, x in enumerate((-1.3, -.62, .06, .74) if L < 2 else (-1.3, .06) if L == 2 else (-.3,)):
            for y in ((-.38, .38) if L < 3 else (0,)): h.lathe([(-.35, 0), (-.35, .24), (-.12, .30), (.12, .30), (.35, .24), (.35, 0)] if L < 2 else [(-.35, 0), (-.35, .34), (.35, .34), (.35, 0)] if L == 2 else [(-1.35, 0), (-1.35, .5), (1.35, .5), (1.35, 0)], v.seg(10), (x, y, z + .38 if L < 3 else z + .3), 'y' if L < 3 else 'x', ['wood', 'oldplank', 'wood', 'oldplank', 'wood'] if L < 2 else 'wood', 3)
        for x in ((-.96, -.28, .40) if L < 2 else ()): h.lathe([(-.35, 0), (-.35, .24), (-.12, .30), (.12, .30), (.35, .24), (.35, 0)], v.seg(10), (x, 0, z + .87), 'y', ['wood', 'oldplank', 'wood', 'oldplank', 'wood'], 1)


def trike(v):
    """The small shopkeeper's van on three wheels: one in front under a short nose, a box behind."""
    h = v.part('hull'); L = v.level; r = .30; tyre(v, 'wheel_l1', (1.12, 0, r), r, .12, sides=14, holes=5); tyre(v, 'wheel_l2', (-.95, .58, r), r, .12, sides=14, holes=5); v.copy('wheel_r2', 'wheel_l2', (-.95, -.58, r), True)
    cab(h, [(.05, 1.10, .60, .34), (.05, 1.10, .62, .92), (.05, .72, .58, 1.46), (.10, .62, .50, 1.56), (.2, .5, .34, 1.60)], corner=.14); h.convex([(x, s * w, z) for s in (1, -1) for x, w, z in ((1.0, .40, .50), (1.0, .42, .92), (1.52, .20, .52), (1.50, .20, .86))], lod=2)
    h.box(-1.55, .02, -.66, .66, .52, 1.62, 'paint', 3, top=(-1.55, .02, -.64, .64)); h.box(-1.5, 1.0, -.30, .30, .34, .52, 'dark', 1); h.tube([(-.95, -.55, r), (-.95, .55, r)], .035, 5, 'dark', 0)
    for s in (1, -1): headlamp(h, (1.30, s * .34, .86), .075, stalk=.04, lod=1)
    mudguard(h, over(1.12, r + .07, 20, 160, 5, r), -.10, .10, .04)
    if L == 0:
        for s in h.mirror():
            with h.at(frame((-.76, .656, 1.07), (0, 1, .02))): h.rect(1.40, .96, w=.012); h.poly([(-.52, -.16, .003), (.52, -.16, .003), (.52, .20, .003), (-.52, .20, .003)], 'second', -1); write(h, 'KOLONIALWAREN', .10)
        with h.at(frame((-1.552, 0, 1.07), (-1, 0, 0))): h.rect(1.16, .96, w=.012); h.line([(0, -.48), (0, .48)], .012, closed=False)
    v.place('seat_driver', (.42, 0, .86)); v.place('exhaust', (-1.6, -.4, .35), (-1, 0, 0))


C = {}
def add(name, f, scheme, seed): C[name] = (f, scheme, seed)
for i, (k, scheme) in enumerate(((P4, 'black'), (KADETT, 'mouse'), (DKW, 'maroon'), (M170, 'black'), (P4, 'bottle'), (KADETT, 'navy'), (M170, 'navy'), (DKW, 'cream'), (KSTAFF, 'black'))): add('CivilCar' + (f'.{i}' if i else ''), saloon(k), scheme, (i, 3, 7))
for i, (k, scheme) in enumerate(((FIAT, 'black'), (FIAT, 'bottle'), (FIAT, 'maroon'), (M170, 'black'), (KSTAFF, 'maroon'))): add('CivilCarPolish' + (f'.{i}' if i else ''), saloon(k), scheme, (i, 5, 7))
add('Taxi', saloon(TAXI, taxi), 'black', (1, 1, 7)); add('TaxiPolish', saloon(FIAT, lambda v, k: taxi(v, {**k})), 'black', (1, 2, 7)); add('DeliveryTrike', trike, 'bottle', (2, 1, 7)); add('DeliveryTrike.1', trike, 'civil_blue', (2, 2, 7))
add('Bus', bus, 'bus_ivory', (3, 1, 7)); add('Bus.1', bus, 'bus_red', (3, 2, 7)); add('BusPolish', lambda v: bus(v, True), 'bus_red', (3, 3, 7)); add('PostBus', bus, 'post', (3, 4, 7))
add('Tram', tram, 'bus_ivory', (4, 1, 7)); add('TramTrailer', lambda v: tram(v, False), 'bus_ivory', (4, 2, 7)); add('TramPolish', lambda v: tram(v, True, 'PRAGA'), 'bus_red', (4, 3, 7)); add('TramPolishTrailer', lambda v: tram(v, False), 'bus_red', (4, 4, 7))
def polish_lorry(load):
    def b(v): import polish; polish.fiat(v, load)
    return b
add('CivilTruck', lambda v: lorries.old(v, 'sheet'), 'civil_brown', (5, 1, 7)); add('CivilTruck.1', lambda v: lorries.blitz(v, 'open'), 'civil_blue', (5, 2, 7)); add('CivilTruck.2', lambda v: lorries.mercedes(v, 'open'), 'civil_green', (5, 3, 7)); add('CivilTruck.3', lambda v: lorries.ford(v, 'tilt'), 'maroon', (5, 4, 7))
add('CivilTruckPolish', polish_lorry('open'), 'civil_green', (5, 5, 7)); add('CivilTruckPolish.1', polish_lorry('tilt'), 'civil_brown', (5, 6, 7)); add('CivilTruckPolish.2', lambda v: lorries.old(v, 'sheet'), 'civil_blue', (5, 7, 7)); add('TankTruck', tanker, 'fire_red', (5, 8, 7)); add('TankTruck.1', tanker, 'mouse', (5, 9, 7))
add('FireEngine', fire, 'fire_red', (6, 1, 7)); add('FireEngine_1938', fire, 'fire_green', (6, 2, 7)); add('FireEnginePolish', lambda v: fire(v, True), 'fire_red', (6, 3, 7))
add('Tractor', bulldog, 'lanz', (7, 1, 7)); add('Tractor.1', lambda v: bulldog(v, True), 'lanz', (7, 2, 7)); add('TractorPolish', bulldog, 'bottle', (7, 3, 7))
add('CivilMotorcycle', lambda v: small_cars.motorcycle(v, False), 'black', (8, 1, 7)); add('CivilMotorcycle.1', lambda v: small_cars.motorcycle(v, True), 'maroon', (8, 2, 7))
add('CoalCart', lambda v: cart(v, 'coal'), 'coal', (9, 1, 7)); add('MilkCart', lambda v: cart(v, 'milk'), 'milk', (9, 2, 7)); add('BeerCart', lambda v: cart(v, 'beer'), 'bottle', (9, 3, 7))
def clear(f):
    """Windows that mirror the sky: on a dark car the army's dark glass could not be told from the paint, seen from 42 m."""
    def g(v): paint.LOOK['glass'] = ((.350, .410, .440), .10, 0, .2); f(v)
    return g
KINDS = {n: (clear(f), *k) for n, (f, *k) in C.items()}

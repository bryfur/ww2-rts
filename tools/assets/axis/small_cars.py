"""Cars and motorcycles: the open cross-country car Kfz. 1 on a Mercedes 170 V (the 'Kuebelwagen' of 1939; the Volkswagen came in 1940), the medium car Kfz. 15,
a staff saloon, the BMW R 12 with and without sidecar; for Poland the Polski Fiat 508 III 'Lazik' and the Sokol 1000; the bicycle of both."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import colours
from kit import *
from parts import *
from cars import *
from lorries import wheels, over
from halftracks import windscreen
up = (1, 0, 0)


def tub(p, rows, mat='paint', wall=.03, floor=.30, lod=3):
    """An open car body: rows = [(x, half width, z of the foot, z of the rim)] from the stern forward; the inside is lined and has a floor."""
    L = p.v.level; n = len(rows); v = []; f = []; m = []
    for x, w, z0, z1 in rows:
        i = w * (.90 + .10 * max(0, min(1, (floor - z0) / (z1 - z0) / .45))) - wall                    # the lining stays inside the slanting foot
        v += [(x, w * .90, z0), (x, w, z0 + (z1 - z0) * .45), (x, w, z1), (x, w - wall, z1), (x, i, floor), (x, -i, floor), (x, -w + wall, z1), (x, -w, z1), (x, -w, z0 + (z1 - z0) * .45), (x, -w * .90, z0)]
    k = 10; paints = [mat, mat, mat, 'leather', 'boards', 'leather', mat, mat, mat, 'dark']
    if L >= 2:
        k = 4; paints = [mat, 'dark', mat, 'dark']; v = [(x, y, z) for x, w, z0, z1 in rows for y, z in ((w * .9, z0), (w, z1), (-w, z1), (-w * .9, z0))]
    for a in range(n - 1):
        for i in range(k): j = (i + 1) % k; f.append((a * k + i, a * k + j, (a + 1) * k + j, (a + 1) * k + i)); m.append(paints[i])
    e = k * (n - 1)
    if L >= 2: f += [tuple(range(k - 1, -1, -1)), tuple(range(e, k * n))]; m += [mat, mat]
    else:                                                        # whole walls at both ends, lined
        o = (0, 1, 2, 7, 8, 9); f += [o[::-1], tuple(e + i for i in o)]; m += [mat, mat]
        for q, d in ((0, .02), (e, -.02)):
            c = len(v); v += [(v[q + i][0] + d, v[q + i][1], v[q + i][2]) for i in (4, 3, 6, 5)]; f.append((c, c + 1, c + 2, c + 3) if d > 0 else (c + 3, c + 2, c + 1, c)); m.append('leather')
    p.add(v, f, m, lod=lod)


def folded_top(p, x, z, hw, l=.45, mat='canvas'):
    """The hood of an open car, laid back over the stern."""
    p.convex([(x + a, s * hw, z + b) for s in (1, -1) for a, b in ((0, 0), (l * .2, .11), (-l * .8, .16), (-l, .06), (-l * .7, -.05))], mat, 2)
    for s in (1, -1):
        for i in range(3): p.tube([(x - l * .15 * i, s * (hw + .01), z + .05 + .03 * i), (x - l * (.6 + .1 * i), s * (hw + .01), z + .02 + .05 * i)], .012, 4, 'steel', 0)


def car(v, k):
    v.stretch = k.get('stretch'); h = v.part('hull'); L = v.level; fx, rx, y, r = k['fx'], k['rx'], k['y'], k['r']
    wheels(v, [(fx, y, 0), (rx, y, 0)], r, k.get('w', .15), sides=16, holes=k.get('holes', 5), rim=.64)
    for q in (1, -1): h.box(fx + .2, k['nose'] - .05, q * .30 - .02, q * .30 + .02, r + .02, r + .08, 'dark', 1)
    h.box(rx - .3, fx + .35, -.36, .36, k['z0'] - .08, k['z0'] + .02, 'dark', 1); h.tube([(fx, -y, r), (fx, y, r)], .035, 4, 'dark', 0, caps=False); h.tube([(rx, -y, r), (rx, y, r)], .04, 4, 'dark', 0, caps=False)
    bonnet(h, k['bonnet'], louvres=k.get('louvres', 14)); grille(h, *k['grille'], bars=k.get('bars', 11), bar=k.get('bar', 'chrome'), frame_=k.get('shell', 'paint'))
    a = r + .11; hw = k['hw']
    for s in h.mirror():
        path = [(fx + a, r + .02)] + over(fx, a, 20, 130, 6, r + .02) + k['wing']
        mudguard(h, path, y - .20, y + .13, .07, keep=(0, 2, 4, 6, len(path) - 1)); mudguard(h, over(rx, a, 5, 178, 7, r + .02), min(hw - .06, y - .18), y + .13, .06, keep=(0, 2, 4, 6))
        h.box(rx + a * .9, k['wing'][-1][0] + .02, hw - .10, y + .11, k['wing'][-1][1] - .03, k['wing'][-1][1], 'paint', 1)
    for s in (1, -1): headlamp(h, (k['lamp'][0], s * k['lamp'][1], k['lamp'][2]), .095, stalk=.05, lod=1, mat=k.get('lampcol', 'paint'))
    bumper(h, k['nose'], y + .06, r + .06, .07, .03, .05, k.get('bar', 'paint'))
    with h.at(frame((k['nose'] + .002, 0, r + .06), (1, 0, 0))): number_plate(h, .36, .08)
    xc = k['bonnet'][0][0]; zc = k['bonnet'][0][5]
    if k.get('closed'):                                          # a saloon
        cab(h, k['closed'], corner=.22, doors=False, sill=1); (b0, b1, bw, bz), (w0, w1, ww, wz) = k['closed'][1], k['closed'][2]
        for s in h.mirror():
            with on(h, (b1, bw, k['z0']), (b0, bw, k['z0']), (b1, bw, bz), (.5, .5)):
                for x in (-.10, .32): h.line([(x * (b1 - b0), -.30), (x * (b1 - b0), .32)], .010, closed=False); h.box(x * (b1 - b0) + .06, x * (b1 - b0) + .17, .17, .19, 0, .02, 'chrome', -1, 'z-')
            with on(h, (b1, bw, bz), (b0, bw, bz), (b1, ww, wz), (.5, .5)): h.box(-.03, .03, -.2, .2, .004, .012, 'paint', -1, 'z-')
    else:
        tub(h, k['tub'], floor=k['z0'] + .04)
        windscreen(h, xc - .04, zc - .02, k.get('screenw', hw - .10), k['screen'], .12)
        if L < 2:
            sx, sy, _ = k['seats'][0]; steering(h, (sx + .42, sy, k['z0'] + .73), .19, 42)
            for x, yy, w in k['seats']: seat(h, x, yy, k['z0'] + .40, w, .46, .44, k.get('seat', 'seat'))
        folded_top(h, *k['top'])
        if L == 0:
            for s in h.mirror():
                for x0, x1 in k['doors']:
                    zt = k['tub'][1][3]; w = max(q[1] for q in k['tub'])
                    if k.get('cut'):                             # no doors, only canvas across the opening
                        with h.at(frame(((x0 + x1) / 2, w + .001, zt - .20), (0, 1, 0))): h.poly([(-(x1 - x0) / 2, -.17, .004), ((x1 - x0) / 2, -.17, .004), ((x1 - x0) / 2, .20, .004), (-(x1 - x0) / 2, .20, .004)], 'canvas', -1); h.line([(-(x1 - x0) / 2, -.17), ((x1 - x0) / 2, -.17), ((x1 - x0) / 2, .20), (-(x1 - x0) / 2, .20)], .010, z=.006)
                    else:
                        with h.at(frame(((x0 + x1) / 2, w + .001, (zt + k['z0']) / 2 + .03), (0, 1, 0))): h.rect(x1 - x0, (zt - k['z0']) * .84); h.box((x1 - x0) * .32, (x1 - x0) * .42, .12, .14, 0, .02, 'steel', -1, 'z-')
    for x, yy, z, way_ in k.get('spare', []):
        h.lathe([(-.07, r * .55), (-.07, r * .94), (0, r), (.07, r * .94), (.07, r * .62), (.03, r * .3), (.05, 0)] if L == 0 else [(-.07, r), (.07, r), (.06, 0)], v.seg(14), (x, yy, z), axis=way_, mat=['rubber'] * 4 + ['paint'] * 2 if L == 0 else ['rubber', 'paint'], lod=1)
    x0 = k['tub'][0][0] if 'tub' in k else k['closed'][0][0]
    with h.at(frame((x0 - .004, .42, k['z0'] + .20), (-1, 0, 0))): number_plate(h, .30, .15)
    v.place('hitch', (x0 - .05, 0, k['z0']), (-1, 0, 0)); v.place('exhaust', (x0, -.4, k['z0'] - .1), (-1, 0, 0))
    for i, (x, yy, w) in enumerate(k.get('seats', [(.3, .35, 0), (.3, -.35, 0), (-.6, .35, 0), (-.6, -.35, 0)])): v.place('seat_driver' if i == 0 else f'seat_{i}', (x, yy, k['z0'] + .40))


# Mercedes-Benz 170 VK, Kfz. 1/2: about 4.05 by 1.58 m, a guess: the saloon 170 V has 4.27 by 1.57, wheelbase 2.845 m (Wikipedia); body after photographs: canvas instead of doors.
K170 = dict(fx=1.36, rx=-1.485, y=.66, r=.36, z0=.42, hw=.74, bonnet=[(.62, .60, .40, .60, .98, 1.14), (1.2, 1.18, .30, .60, .96, 1.10), (1.74, 1.66, .23, .52, .92, 1.06)], grille=(1.745, 1.675, .19, .18, .56, .98), bar='paint',
    wing=[(.92, .60), (.70, .40)], lamp=(1.62, .42, .86), nose=1.98, tub=[(-1.92, .52, .52, .96), (-1.72, .66, .46, 1.02), (.30, .74, .42, 1.02), (.60, .62, .44, 1.06), (.64, .46, .46, 1.08)], screen=.44, screenw=.62,
    seats=[(.08, .34, .46), (.08, -.34, .46), (-.88, .33, .50), (-.88, -.33, .50)], top=(-1.42, 1.06, .62, .50), doors=[(-.36, .34), (-1.22, -.52)], cut=True, spare=[(-2.0, 0, .84, '-x')], louvres=16)
# Medium car (Horch 901 / Wanderer 901), Kfz. 15: 4.75 by 1.93 by 2.00 m (truck-encyclopedia.com), wheelbase 3.10 m, spare wheels at the sides that roll over humps. Measured on a side view (truck-encyclopedia.com) and photographs.
K15 = dict(stretch=(1.055, 1.037, 1.03), fx=1.68, rx=-1.40, y=.76, r=.43, w=.19, z0=.52, hw=.86, bonnet=[(.72, .70, .48, .72, 1.24, 1.42), (1.4, 1.38, .36, .72, 1.18, 1.36), (2.10, 1.98, .26, .60, 1.10, 1.30)], grille=(2.105, 1.99, .22, .20, .66, 1.18), bar='paint',
    wing=[(1.14, .72), (.90, .50)], lamp=(1.98, .47, 1.12), nose=2.33, tub=[(-2.14, .62, .62, 1.30), (-1.9, .80, .56, 1.31), (.40, .86, .50, 1.31), (.70, .74, .52, 1.36), (.74, .54, .54, 1.38)], screen=.54, screenw=.72,
    seats=[(.12, .40, .50), (.12, -.40, .50), (-.95, .42, .54), (-.95, -.42, .54)], top=(-1.55, 1.325, .74, .62), doors=[(.02, .62), (-1.05, -.42)], spare=[(-.12, .86, .80, 'y'), (-.12, -.86, .80, '-y')], louvres=16, holes=0, seat='leather')
# A staff saloon of the size of a Mercedes 230/320 or Opel Admiral: about 4.7 by 1.75 by 1.6 m. A free composition, no single type.
KSTAFF = dict(fx=1.55, rx=-1.40, y=.72, r=.36, w=.16, z0=.40, hw=.80, bonnet=[(.80, .76, .46, .58, 1.02, 1.18), (1.4, 1.36, .33, .58, .98, 1.13), (2.0, 1.90, .24, .50, .92, 1.08)], grille=(2.005, 1.91, .20, .19, .54, 1.0), shell='chrome', lampcol='chrome',
    wing=[(1.12, .66), (.86, .42)], lamp=(1.86, .43, .90), nose=2.30, closed=[(-2.06, .84, .74, .40), (-1.96, .84, .78, 1.06), (-1.42, .52, .66, 1.44), (-1.24, .38, .58, 1.54), (-.95, .12, .40, 1.58)], spare=[(-2.10, 0, .80, '-x')], louvres=16)
# Polski Fiat 508 III W 'Lazik': about 3.45 by 1.40 m, a guess: the 508 saloon has 3.14 by 1.40 by 1.53 (Wikipedia); body after photographs: a plain open box with canvas.
K508 = dict(fx=1.16, rx=-1.14, y=.60, r=.335, w=.13, z0=.42, hw=.66, bonnet=[(.50, .48, .38, .58, .94, 1.08), (1.0, .98, .28, .58, .92, 1.05), (1.50, 1.45, .21, .50, .90, 1.02)], grille=(1.505, 1.46, .18, .17, .54, .95), bar='paint',
    wing=[(.80, .56), (.62, .40)], lamp=(1.42, .38, .82), nose=1.74, tub=[(-1.62, .60, .50, 1.02), (-1.5, .64, .46, 1.03), (.20, .66, .42, 1.03), (.50, .56, .44, 1.02), (.54, .42, .46, 1.02)], screen=.42, screenw=.56,
    seats=[(.02, .30, .42), (.02, -.30, .42), (-.86, .29, .46), (-.86, -.29, .46)], top=(-1.22, 1.06, .58, .46), doors=[(-.42, .22), (-1.24, -.58)], cut=True, spare=[(-1.70, 0, .82, '-x')], louvres=12)


# Volkswagen Type 82 (Kfz. 1), from 1940: 3.74 by 1.60 by 1.65 m (1.11 with top and windscreen down), wheelbase 2.40 m (Wikipedia, Volkswagen Kuebelwagen). Places measured on a side view (truck-encyclopedia.com), widths after photographs.
def vw82(v, top=False):
    """The Volkswagen of the army; top: with its canvas roof up."""
    h = v.part('hull'); L = v.level; fx, rx, y, r = 1.23, -1.17, .68, .33; hw = .68; z0 = .38
    wheels(v, [(fx, y, 0), (rx, y, 0)], r, .14, sides=16, holes=5, rim=.64)
    h.box(-1.5, 1.45, -.34, .34, z0 - .10, z0 + .02, 'dark', 1); h.tube([(fx, -y, r), (fx, y, r)], .035, 4, 'dark', 0, caps=False); h.tube([(rx, -y, r), (rx, y, r)], .04, 4, 'dark', 0, caps=False)
    # Flat, folded sheets: a hood falling to a blunt nose with no grille, a stern over the engine falling likewise
    front = [(.67, [(.42, 1.09), (.62, 1.03), (.64, .42)]), (.875, [(.40, 1.05), (.58, .98), (.60, .42)]), (1.62, [(.27, .82), (.38, .75), (.42, .42)]), (1.75, [(.24, .70), (.32, .66), (.34, .48)])]
    back = [(-1.79, [(.40, .74), (.50, .70), (.50, .44)]), (-1.71, [(.44, .88), (.56, .82), (.56, .40)]), (-1.28, [(.56, 1.08), (.66, 1.04), (.66, .40)])]
    if L == 3: front = [front[0], front[3]]; back = [back[0], back[2]]
    faceted(h, front); faceted(h, back)
    tub(h, [(-1.30, .65, .42, 1.07), (-1.1, hw, .40, 1.08), (.45, hw, .40, 1.08), (.69, .64, .42, 1.09)], floor=z0 + .04)
    windscreen(h, .66, 1.08, .56, .46, .10)
    for s in h.mirror():
        a = r + .10
        mudguard(h, [(fx + a, r + .06)] + over(fx, a, 25, 125, 5, r + .02) + [(.76, .52), (.60, .36)], .40, .80, .06, keep=(0, 2, 4, 6)); mudguard(h, over(rx, a, 5, 175, 6, r + .02), .50, .80, .06, keep=(0, 2, 3, 5))
        h.box(rx + a, .62, .60, .78, .33, .36, 'paint', 1)
    if L < 2:
        steering(h, (.42, .32, z0 + .70), .19, 45)
        for x, yy, w in ((.02, .32, .44), (.02, -.32, .44), (-.86, .31, .50), (-.86, -.31, .50)): seat(h, x, yy, z0 + .36, w, .44, .44, 'seat')
    if top: h.prism([(-1.40, 1.08), (-1.36, 1.44), (-1.05, 1.60), (-.2, 1.65), (.42, 1.60), (.56, 1.54), (.42, 1.57), (-.2, 1.62), (-1.0, 1.57), (-1.30, 1.42), (-1.34, 1.08)] if L < 2 else [(-1.40, 1.08), (-1.36, 1.44), (-1.05, 1.60), (.0, 1.65), (.56, 1.54), (.0, 1.58), (-1.0, 1.54), (-1.30, 1.08)], -.60, .60, 'y', 'canvas', 3)
    else: folded_top(h, -1.22, 1.10, .60, .52)
    # Spare wheel on the hood, lamps on the fenders, the Notek lamp, the silencers under the stern
    with h.at(frame((1.24, 0, .945), (.31, 0, 1), (1, 0, 0))): h.lathe([(0, r * .55), (0, r * .94), (.06, r), (.13, r * .94), (.13, r * .62), (.10, r * .3), (.12, 0)] if L == 0 else [(0, r), (.13, r), (.12, 0)], v.seg(16), (0, 0, 0), 'z', ['rubber'] * 4 + ['paint'] * 2 if L == 0 else ['rubber', 'paint'], 2)
    for s in (1, -1): headlamp(h, (1.36, s * .60, .90), .085, stalk=.07, lod=1)
    bumper(h, 1.86, .52, .46, .06, .03, .03); h.tube([(1.86, .42, .50), (1.80, .42, .66), (1.80, -.42, .66), (1.86, -.42, .50)], .018, 5, 'paint', 0)
    for s in h.mirror():
        h.lathe([(0, .055), (.30, .055), (.30, 0)], v.seg(7), (-1.92, .32, .36), 'x', 'rust', 0)
        # doors: four, each pressed with a rib along and one round; hinges between them
        for x0, x1 in ((.02, .58), (-.92, -.36)):
            with h.at(frame(((x0 + x1) / 2, hw + .001, .76), (0, 1, 0))):
                w = x1 - x0; h.rect(w, .60)
                for a, b in ((-.20, -.17), (.13, .16)): h.box(-w * .40, w * .40, a, b, 0, .012, 'paint', -1, 'z-')
                for a, b in ((-w * .40, -w * .34), (w * .34, w * .40)): h.box(a, b, -.17, .13, 0, .012, 'paint', -1, 'z-')
                h.box(w * .28, w * .42, .20, .22, 0, .025, 'steel', 0, 'z-')
        with h.at(frame((-.17, hw + .001, .76), (0, 1, 0))): h.box(-.012, .012, -.29, .29, 0, .014, 'paint', -1, 'z-')
        with on(h, (1.62, .42, .42), (.875, .60, .42), (1.62, .38, .75), (.5, .65)): h.box(-.30, .30, .02, .045, 0, .010, 'paint', -1, 'z-')
    if L == 0:
        with on(h, (-1.79, .50, .50), (-1.79, -.50, .50), (-1.79, .42, .72), (.5, .5)): h.rect(.76, .20); louvres(h, .5, .12, 4, t=.012)
        with on(h, (-1.71, .44, .88), (-1.71, -.44, .88), (-1.28, .56, 1.08), (.5, .5)): h.rect(.70, .36); [h.box(x - .012, x + .012, -.14, .14, 0, .010, 'paint', -1, 'z-') for x in (-.2, 0, .2)]
        with h.at(frame((1.752, 0, .60), (1, 0, 0))): number_plate(h, .34, .08)
        with h.at(frame((.12, .69, .36), (0, 0, 1), (0, 1, 0))): shovel(h)
    with h.at(frame((-1.795, .34, .58), (-1, 0, 0))): number_plate(h, .26, .13)
    v.place('hitch', (-1.82, 0, z0), (-1, 0, 0)); v.place('exhaust', (-1.94, -.32, .34), (-1, 0, 0))
    for n, x, yy in (('seat_driver', .02, .32), ('seat_1', .02, -.32), ('seat_2', -.86, .31), ('seat_3', -.86, -.31)): v.place(n, (x, yy, z0 + .36))


# ---- Two wheels -----------------------------------------------------------------------------------------------------------------------
def spoked_wheel(v, name, at, r, w, spokes=10, rim_mat='paint', hub=.07):
    p = v.part(name, at, radius=r); L = v.level; n = v.seg(16)
    with p.at(T(*at)):
        if L == 3:
            if w > .06: p.lathe([(-w / 2, 0), (-w / 2, r), (w / 2, r), (w / 2, 0)], 5, axis='y', mat='rubber', lod=3)
            else: p.lathe([(0, r - .07), (0, r)], 7, axis='y', mat='rubber', lod=3); p.lathe([(0, r), (0, r - .07)], 7, axis='y', mat='rubber', lod=3); p.lathe([(-.005, 0), (-.005, r * .62)], 5, axis='y', mat='steel', lod=3); p.lathe([(.005, r * .62), (.005, 0)], 5, axis='y', mat='steel', lod=3); p.lathe([(-w / 2, r), (w / 2, r)], 7, axis='y', mat='rubber', lod=3)
            return p
        if L == 2:
            q = r - w * .95; p.lathe([(w / 2, q), (0, r), (-w / 2, q)][::-1], 11 if w > .06 else 16, axis='y', mat='rubber', lod=2, smooth=False); p.lathe([(-w * .2, q), (w * .2, q)][::-1], 11 if w > .06 else 16, axis='y', mat='rubber', lod=2, smooth=False)
            n = spokes * 3 // 4 if w > .06 else spokes
            for i in range(n): a = 2 * math.pi * i / n; p.tube([(0, 0, 0), (math.cos(a) * q, 0, math.sin(a) * q)], .014, 3, 'steel', 2, caps=False)
            return p
        p.lathe([(-w * .32, r - w * .95), (-w / 2, r - w * .5), (0, r), (w / 2, r - w * .5), (w * .32, r - w * .95), (-w * .32, r - w * .95)], n, axis='y', mat=['rubber'] * 4 + [rim_mat], lod=1)
        p.lathe([(-.06, 0), (-.06, hub), (.06, hub), (.06, 0)], v.seg(8), axis='y', mat=rim_mat, lod=1)
        for i in range(spokes):
            a = 2 * math.pi * i / spokes; b = a + (.5 if i % 2 else -.5); s = .035 if i % 4 < 2 else -.035
            p.tube([(math.cos(b) * hub * .9, s, math.sin(b) * hub * .9), (math.cos(a) * (r - w * .8), 0, math.sin(a) * (r - w * .8))], .0045 if L == 0 else .007, 3, 'steel', 1, caps=False)
    return p


def motorcycle(v, sidecar=True, polish=False):
    """BMW R 12: 2.10 m long, 0.94 high, wheelbase 1.38 m, wheels 3.50-19 (0.66 m); pressed steel frame, flat twin of 745 cc (Wikipedia, BMW R 12).
    Sokol 1000 (CWS M 111): a V twin of 995 cc in a tubular frame, 2.27 by 0.80 by 1.135 m, wheelbase 1.464 m (Wikipedia), wheels 4.00-19. Seats at x 0 and -0.62, sidecar at y -0.72: where the game puts the men."""
    h = v.part('hull'); L = v.level; f, r = (.73, .345) if polish else (.69, .33); w = .10
    if sidecar: v.props['aside'] = 1                             # its middle is the machine's, not the whole's
    spoked_wheel(v, 'wheel_l1', (f, 0, r), r, w); v.copy('wheel_l2', 'wheel_l1', (-f, 0, r))
    if L >= 2:
        h.convex([(x, s * y, z) for s in (1, -1) for x, y, z in ((.46, .05, .94), (.28, .13, .74), (-.12, .10, .80), (-.18, .12, .60), (.36, .06, .28), (-.45, .06, .24), (-.62, .06, .36))], lod=3, skip=lambda q, c: q.z < -.7)
        h.tube([(.04, -.34, .40), (.04, .34, .40)], .075, 4 if L == 2 else 3, 'steel', 3); h.tube([(.40, -.40, .985), (.40, .40, .985)], .030, 3, 'steel', 3, caps=False)
        for x in (.0, -.62) if L == 2 else (): h.convex([(x + .17, 0, .79), (x - .17, .13, .82), (x - .17, -.13, .82), (x - .1, 0, .74)], 'leather', 2)
        h.convex([(f - .22, .09, .86), (f - .22, -.09, .86), (f - .08, .09, .92), (f - .08, -.09, .92), (f - .08, 0, .78)], lod=2)
        for x, s0, s1 in ((f, 150, 40), (-f, 170, 25)): mudguard(h, over(x, r + .05, s0, s1, 4, r)[::-1], -.075, .075, .0, lod=2)
        for s in (1, -1): h.tube([(f, s * .08, r), (f - .25, s * .06, .96)], .025, 3, 'paint', 2, caps=False); h.tube([(-.05, s * .17, .22), (-1.02, s * .15, .26)], .035, 3, 'steel', 2, caps=False) if s > 0 or not sidecar else None
        if not sidecar: h.box(-.95, -.55, -.24, .24, .39, .73, 'leather', 3)
        h.box(-1.09, -1.05, -.10, .10, .45, .62, 'white', 2); h.box(.12, .32, -.30, .30, .24, .26, 'rubber', 2); h.box(-.95, -.40, .10, .22, .22, .28, 'steel', 2)
    else:
        # Mudguards, forks, bars
        for x in (f, -f): mudguard(h, over(x, r + .05, 168 if x > 0 else 185, 40 if x > 0 else 20, 7, r)[::-1], -.075, .075, .02, keep=(0, 2, 4, 6), lod=1)
        for s in (1, -1): h.tube([(f, s * .08, r), (f - .16, s * .085, .72), (f - .25, s * .06, .96)], .020, 5, 'paint', 1, caps=False)
        h.tube([(f - .30, .36, .98), (f - .22, .20, 1.02), (f - .20, 0, 1.0), (f - .22, -.20, 1.02), (f - .30, -.36, .98)], .013, 4, 'steel', 1); [h.tube([(f - .30, s * .36, .98), (f - .34, s * .42, .972)], .019, 5 if L == 0 else 3, 'rubber', 1) for s in (1, -1)]
        h.lathe([(-.12, 0), (-.10, .055), (0, .088), (.03, .088), (.035, 0)], v.seg(8), (f - .10, 0, .86), 'x', ['paint', 'paint', 'paint', 'lamp'], 1)
        # Tank and frame
        if polish: h.tube([(f - .24, 0, .88), (.05, 0, .82), (-.42, 0, .62), (-f, 0, r)], .022, 5, 'paint', 1); h.tube([(f - .22, 0, .82), (.30, 0, .30), (-.30, 0, .26), (-f, 0, r)], .022, 5, 'paint', 1)
        else:
            for s in h.mirror(): h.prism([(f - .22, .92), (.06, .74), (-.42, .60), (-f + .02, .36), (-f + .02, .30), (-.40, .30), (.28, .28), (.36, .36), (.30, .62)], .035, .075, 'y', lod=1)
        h.convex([(x, s * y, z) for s in (1, -1) for x, y, z in ((.42, .05, .92), (.36, .11, .84), (.30, .13, .72), (-.10, .10, .70), (-.14, .08, .80), (.10, .11, .88), (.28, .07, .95))], lod=1)
        for x in (.0, -.62):                                      # saddles on springs
            h.convex([(x + a, s * b, z) for s in (1, -1) for a, b, z in ((.17, .035, .80), (-.12, .13, .82), (-.17, .10, .79), (.0, .10, .815), (-.13, .10, .75), (.12, .02, .765))], 'leather', 1)
            for s in (1, -1): h.tube([(x - .12, s * .08, .60 if x == 0 else .70), (x - .12, s * .08, .77)], .022, 5, 'steel', 0)
        # Engine
        if polish:
            h.box(-.22, .20, -.10, .10, .26, .44, 'steel', 1)
            for a in (24, -24):
                with h.at(T(0, 0, .42), R('Y', a)): h.lathe([(0, .075), (.17, .075), (.18, .088), (.24, .088), (.25, 0)], v.seg(8), mat='steel', lod=1); [h.lathe([(.04 + .03 * i, .078), (.044 + .03 * i, .086), (.052 + .03 * i, .086), (.056 + .03 * i, .078)], 12, mat='steel', lod=-1) for i in range(5)]
        else:
            h.box(-.20, .22, -.085, .085, .26, .56, 'steel', 1)
            for s in h.mirror(): h.lathe([(.08, .068), (.27, .068), (.28, .080), (.34, .070), (.34, 0)], v.seg(8), (.04, 0, .40), 'y', 'steel', 1); [h.lathe([(.11 + .03 * i, .07), (.113 + .03 * i, .079), (.123 + .03 * i, .079), (.126 + .03 * i, .07)], 12, (.04, 0, .40), 'y', 'steel', -1) for i in range(5)]
        for s in ((1,) if sidecar else (1, -1)): h.tube([(.06, s * .24, .34), (.0, s * .20, .20), (-.35, s * .15, .20), (-1.02, s * .15, .26)], .020, 5 if L == 0 else 3, 'steel', 1); h.tube([(-.42, s * .15, .205), (-.95, s * .15, .25)], .035, 6 if L == 0 else 3, 'steel', 1)
        for s in (1, -1): h.box(.12, .32, *sorted((s * .16, s * .30)), .24, .26, 'rubber', 1)
        if not sidecar:
            for s in h.mirror(): h.convex([(-.55, .10, .74), (-.95, .10, .70), (-.55, .24, .72), (-.95, .24, .68), (-.55, .10, .40), (-.95, .10, .38), (-.55, .22, .42), (-.95, .22, .40)], 'leather', 1)
        with h.at(frame((f + .30, 0, .74), (1, 0, .4))): h.box(-.11, .11, -.045, .045, 0, .006, 'white', 1)
        with h.at(frame((-1.075, 0, .52), (-1, 0, .2))): h.box(-.10, .10, -.07, .07, 0, .008, 'white', 1); h.box(-.03, .03, .09, .14, 0, .03, 'red', 0)
    if sidecar:
        y = -.72; v.copy('wheel_r1', 'wheel_l1', (-.35, -1.16, r), True)
        S = [(-.86, .17, .56, .74), (-.62, .25, .40, .80), (-.10, .27, .36, .80), (.42, .23, .36, .74), (.80, .13, .42, .62), (.92, .05, .48, .56)]
        if L >= 1: S = [S[i] for i in ((0, 1, 3, 5) if L == 1 else (0, 1, 5))]
        rings = []
        for x, hw, z0, z1 in S:
            c = [(1, .55), (.92, .92), (.55, 1), (-.55, 1), (-.92, .92), (-1, .55), (-.75, .08), (-.4, 0), (.4, 0), (.75, .08)] if L < 2 else [(1, .7), (.6, 1), (-.6, 1), (-1, .7), (-.6, 0), (.6, 0)]
            rings.append([(x, y + a * hw, z0 + b * (z1 - z0)) for a, b in c])
        h.loft(rings, 'paint', 3, 'both', True)
        if L >= 2:
            mudguard(h, over(-.35, r + .05, 170, 10, 4, r)[::-1], -1.24, -1.08, .0, lod=2); h.lathe([(-.05, r), (.05, r), (.05, 0)], 8, (-.93, y, .66), '-x', 'rubber', 2); h.poly([(-1.0, y - .3, .70), (-.86, y - .3, .70), (-.86, y + .3, .70), (-1.0, y + .3, .70)], 'rubber', 3) if L == 3 else None; h.box(-.63, -.52, y - .18, y + .18, .78, .98, 'leather', 3); h.tube([(.08, y - .05, 1.0), (.82, y - .05, 1.02)], .025, 3, 'steel', 2); h.tube([(-.45, -1.08, .30), (-.45, -.08, .30)], .03, 3, 'paint', 2, caps=False)
        if L < 2:
            with h.at(frame((-.22, y, .802), (0, 0, 1), up)): h.poly([(-.19, -.30, .002), (.19, -.30, .002), (.20, .24, .002), (-.20, .24, .002)], 'dark', 1); h.line([(-.19, -.30), (.19, -.30), (.20, .24), (-.20, .24)], .035, 'leather', z=.012)
            h.box(-.60, -.50, y - .19, y + .19, .78, .98, 'leather', 0, 'z-', top=(-.66, -.58, y - .17, y + .17))
            mudguard(h, over(-.35, r + .05, 170, 10, 6, r)[::-1], -1.24, -1.08, .02, keep=(0, 2, 3, 5), lod=1)
            for x in (.32, -.45): h.tube([(x, -.08, .30), (x, -1.08, .30)], .022, 4, 'paint', 1)
            for s in (y - .20, y + .20): h.tube([(-.80, s, .34), (.60, s, .34)], .018, 4, 'paint', 0)
            h.lathe([(-.05, r * .5), (-.05, r * .92), (0, r * .96), (.05, r * .92), (.05, 0)], v.seg(12), (-.93, y, .66), '-x', ['rubber'] * 3 + ['paint'], 1)           # spare wheel on its stern
            h.tube([(.16, y - .05, .80), (.16, y - .05, .98)], .014, 4, 'steel', 0); h.box(.06, .30, y - .085, y - .015, .98, 1.05, 'steel', 0); h.tube([(.30, y - .05, 1.02), (.82, y - .05, 1.02)], .014, 5, 'steel', 0)          # its machine gun
            v.place('muzzle', (.84, y - .05, 1.02))
        v.place('seat_2', (-.18, -.72, .52))
    v.place('seat_driver', (0, 0, .82)); v.place('seat_1', (-.62, 0, .82)); v.place('exhaust', (-1.0, .15, .26), (-1, 0, 0))


def bicycle(v):
    """The army bicycle (Truppenfahrrad 38 and its Polish like): wheels 28 inch (0.70 m), wheelbase 1.13 m, dull black or grey."""
    h = v.part('hull'); L = v.level; r = .345; x = .56
    spoked_wheel(v, 'wheel_l1', (x, 0, r), r, .045, 14, 'steel', .028); v.copy('wheel_l2', 'wheel_l1', (-x, 0, r))
    B, S, H, F, Rr = (-.10, 0, .29), (-.24, 0, .84), (.36, 0, .82), (x, 0, r), (-x, 0, r)
    n = 5 if L == 0 else 3; m = 'black'
    for a, b in ((B, S), (B, (.39, 0, .72)), ((-.225, 0, .80), H)): h.tube([a, b], .015 if L < 2 else .028, n, m, 3, caps=False)
    for s in (1, -1): h.tube([B, (Rr[0], s * .05, Rr[2])], .010, 3, m, 2, caps=False); h.tube([(-.22, 0, .76), (Rr[0], s * .05, Rr[2])], .009, 3, m, 2, caps=False); h.tube([(F[0], s * .05, F[2]), (.42, s * .035, .70)], .012, 3, m, 2, caps=False)
    h.tube([(.44, 0, .66), (.33, 0, .98)], .016, n, m, 2, caps=False)
    h.tube([(.18, .27, .98), (.30, .22, 1.0), (.35, 0, .99), (.30, -.22, 1.0), (.18, -.27, .98)], .011 if L < 2 else .018, 4 if L == 0 else 3, 'steel', 2)
    for s in (1, -1): h.tube([(.18, s * .27, .98), (.09, s * .28, .975)], .016, 4 if L == 0 else 3, 'rubber', 2)
    h.convex([(-.24 + a, q * b, z) for q in (1, -1) for a, b, z in ((.14, .02, .91), (-.10, .10, .92), (-.13, .07, .90), (-.10, .08, .87))] if L < 2 else [(-.10, 0, .91), (-.36, .09, .91), (-.36, -.09, .91), (-.33, 0, .84)], 'leather', 3)
    if L >= 2: h.box(-.75, -.45, -.05, .05, .735, .85, 'canvas', 3, 'z- x+ x-'); h.tube([(.25, -.27, .985), (.25, .27, .985)], .022, 3, 'steel', 3, caps=False) if L == 3 else None; h.tube([(-.10, -.15, .29), (-.10, .15, .29)], .03, 3, 'steel', 3, caps=False); h.tube([(.33, 0, .98), (x, 0, r)], .022, 3, m, 3, caps=False)
    if L == 3: h.tube([(-.10, 0, .29), (-x, 0, r)], .02, 3, m, 3, caps=False); h.tube([(-.23, 0, .80), (-x, 0, r)], .02, 3, m, 3, caps=False); h.box(-.18, -.02, -.02, .02, .21, .37, 'steel', 3)
    if L < 3:
        for cx in (x, -x): mudguard(h, over(cx, r + .025, 150 if cx > 0 else 170, 30 if cx > 0 else 40, 6, r)[::-1], -.03, .03, .008, mat='black', keep=(0, 2, 3, 5), lod=2, t=.005)
    if L < 2:
        h.lathe([(0, .085), (.006, .085), (.006, 0)], v.seg(12), (B[0], -.035, B[2]), '-y', 'steel', 0)
        for s, a in ((1, 60), (-1, 240)):
            c, q = math.cos(math.radians(a)) * .17, math.sin(math.radians(a)) * .17; h.tube([(B[0], s * .05, B[2]), (B[0] + c, s * .07, B[2] + q)], .009, 3, 'steel', 1); h.box(B[0] + c - .04, B[0] + c + .04, *sorted((s * .07, s * .16)), B[2] + q - .012, B[2] + q + .012, 'rubber', 1)
        h.box(-.80, -.40, -.06, .06, .735, .75, 'steel', 1); [h.tube([(-.78, s * .055, .74), (-x, s * .05, r)], .006, 3, 'steel', 0, caps=False) for s in (1, -1)]
        with h.at(T(-.60, 0, .75)): tarpaulin(h, .30, .055, 'canvas', 2, 1)
        h.lathe([(-.05, 0), (-.04, .03), (.01, .042), (.02, 0)], v.seg(7), (.42, 0, .84), 'x', ['black', 'black', 'lamp'], 0)


KINDS = {'Kubelwagen82': (vw82, 'german1940', (1, 7, 2)), 'Kubelwagen82.1': (lambda v: vw82(v, True), 'german1940', (5, 3, 8)),
    
    'Motorcycle': (lambda v: motorcycle(v), 'german1940', (1, 2, 3)), 'MotorcycleSolo': (lambda v: motorcycle(v, False), 'german1940', (3, 2, 1)),
    'Sokol1000': (lambda v: motorcycle(v, True, True), 'polish_green', (2, 2, 2)), 'Bicycle': (bicycle, 'german1940', (0, 0, 0)),
    'Kubelwagen': (lambda v: car(v, K170), 'german1939', (4.2, 8.8, .3)), 'Kfz15': (lambda v: car(v, K15), 'german1939', (9.6, 1.4, .8)), 'StaffCar': (lambda v: car(v, KSTAFF), 'german1939', (5.1, 3.6, .9)),
    'Fiat508': (lambda v: car(v, K508), 'polish_green', (2.7, 4.6, .4)),
}

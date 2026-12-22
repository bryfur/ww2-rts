"""The railways of Germany and Poland, 1936 to 1941: engines, goods wagons, coaches, a hospital train, and three armoured trains by name.
z in the shapes counts from the top of the rails, which lie RAIL above the ground. x forward. All on a-guns' tools (trains.py: wheels, frames, bogies).

Sourced (German Wikipedia, pages of each class): lengths over buffers, wheels and wheelbases of G 8.1 (18.290 m; 1.35; 4.70), G 10 (18.912; 1.40; 6.00), P 8 (18.585; 1.75 and 1.00; 4.58 of 8.35), T 3 (8.591; 1.10;
3.00), G 5.3 (16.168; 1.35 and 1.00), Ty23 (20.065; 1.45 and 1.00; 9.05), Ok22 (18.612; 1.75 and 1.00; 4.625 high); goods wagons of the Verbandsbauart: O Nuernberg (6.60; axles 3.00; 5.30 by 2.812 inside),
Om (walls 1.55), V Altona (8.55; 4.00), SS Koeln (15.80; bogies 10.00 apart; deck 15.06 by 2.75; twelve stanchions, a truss below).
Read off works photographs, public domain (Commons: WP Preussische P 8 - Coeln 2401, G 10 - Halle 6019, G 5.3; Preussische T3 1741): what stands where on P 8, G 10, T 3; on the G 8.1 after
Bundesarchiv 183-15765-0013 (CC BY-SA, only looked at). Ty23: the front after a photograph in Karsznice, the rest and the Ok22 from memory. After 1920 Poland ran the same Prussian engines (G 8.1 as Tp4, P 8 as Ok1, T 3 as TKh1).
Armoured trains: "Danuta" (no. 11) by a side drawing at tank-afv.com (17.2 m the artillery wagon, 10.6 m the assault wagon), photographs of 1935 and 1939 (Commons: Pociag pancerny Danuta z 1939 r.; Panzerzug Danuta,
Artilleriewagen mit 10-cm-Kanone; N. Witczak-Witaczynski): 100 mm howitzer in the lower turret, 75 mm gun in the upper, machine guns in the sides, one more turret with one between; engine a Ti3 (the G 5.3 under plates).
"Smialy" (no. 53): its artillery wagon after a photograph (Commons: Smialy wagon altyleryjski): two broad turrets of one height, rounded low ends with slits, a raised middle; its length is reckoned from the picture, within a metre; the
assault wagon half round, 11.6 m (tank-afv.com). Panzerzug 3: no drawing or photograph found that shows its wagons of September 1939; shaped from memory of pictures of the trains of 1938 to 1940: a guess.
Colours: German engines black, wheels and frame red (rule of the Reichsbahn); that Polish ones had black wheels is a guess. Red crosses are left out: a hospital train carries plain white panels."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from trains import coat, frame, bogie_, running_gear, mg_port, rows_of_bolts, flat, RAIL, BUFFER, FLOOR
import mats, check

UP = at(0, 0, RAIL)
ARMOUR = (mats.POLISH_SAND, [(mats.POLISH, .42, 3.6), (mats.POLISH_BROWN, .37, 3.6)])          # broad bands and patches, a third each, as on the drawing and the photographs of Danuta
GREEN, GREEN_PL, BLACK = (.235, .275, .215), (.215, .290, .205), (.17, .17, .17)


def axle_pair(g, n, x, r, parent='hull', mat='grime', spokes=6):
    """A pair of rail wheels, a disc with raised spokes: one part, turning together. Fewer faces than a-guns' in the coarser levels: an engine has ten pairs."""
    p = g.part(f'wheel_{n}', (x, 0, RAIL + r), parent)
    with p.levels(0): p.tube((x, -.72, RAIL + r), (x, .72, RAIL + r), .07, 'steel', n=6)
    for s in (-1, 1):
        M = look((x, s * .75, RAIL + r), (x, s * 1.75, RAIL + r))
        with p.levels(0):
            m = 18 if r > .6 else 14; p.lathe([(-.08, r * .5), (-.08, r + .028), (-.055, r), (.065, r), (.065, r * .84), (.02, r * .80), (.02, 0)], m, mat, M); p.lathe([(.02, r * .30), (.08, r * .24)], 7, mat, M, caps=(0, 1)); p.lathe([(.067, r * .995), (.069, r * .90)], m, 'tyre', M, caps=(0, 0))
            for k in range(spokes): a = tau * k / spokes; p.beam(M @ V((.03, cos(a) * r * .3, sin(a) * r * .3)), M @ V((.03, cos(a) * r * .82, sin(a) * r * .82)), .05, .03, mat, up=(0, 1, 0))
        with p.levels(1): p.item(lambda l: plate(.065, r + .01, 14, 0), mat, M, False); p.lathe([(.067, r * .995), (.069, r * .90)], 14, 'tyre', M, caps=(0, 0))
        with p.levels(2): p.item(lambda l: plate(.06, r, 8, 0), mat, M, False)
    return p


def loft(h, stations, mat, m=14, smooth=True):
    """A tunnel: sections (x, half width, bottom, where the arch begins, top) joined; ends closed."""
    def draw(level):
        n = (m, max(4, m * 5 // 8), 4, 2)[level]; v, f = [], []
        for x, w, z0, zs, zt in stations: v += [(x, w, z0)] + [(x, w * cos(pi * k / n), zs + (zt - zs) * sin(pi * k / n)) for k in range(n + 1)] + [(x, -w, z0)]
        c = n + 3
        for i in range(len(stations) - 1): f += [(i * c + k, i * c + (k + 1) % c, (i + 1) * c + (k + 1) % c, (i + 1) * c + k) for k in range(c)]
        return v, f + [list(range(c))[::-1], list(range((len(stations) - 1) * c, len(stations) * c))]
    return h.item(draw, mat, None, smooth)


def heap(h, x0, x1, w, z, high, mat, seed=2):
    """Something poured: coal, sand, beets."""
    def draw(level):
        import random; r = random.Random(seed); nx, ny = ((16, 8), (8, 6), (3, 3), (2, 3))[level]; rough = .075 if level < 2 else 0
        v = [(x0 + (x1 - x0) * i / (nx - 1), w * (1 - 2 * j / (ny - 1)), z + high * (1 - (2 * j / (ny - 1) - 1) ** 2) * (.45 + .55 * min(1, 5 * i / (nx - 1), 5 - 5 * i / (nx - 1))) + r.uniform(-rough, rough)) for i in range(nx) for j in range(ny)]
        return v, [((i + 1) * ny + j, (i + 1) * ny + j + 1, i * ny + j + 1, i * ny + j)[::-1] for i in range(nx - 1) for j in range(ny - 1)]
    h.item(draw, mat, None, False)


def buffers(h, x, s, r=.20):
    for y in (-.875, .875): h.lathe([(0, .10), (.30, .085), (.31, .055), (.46, .055), (.47, r), (.52, r * .93)], 10, 'grime', look((x, y, 1.05), (x + s, y, 1.05)))
    h.beam((x, 0, 1.08), (x + s * .32, 0, 1.03), .06, .07, 'steel')


# ---- engines ---------------------------------------------------------------------------------------------------------------------------------------------------------------
def tender(g, h, t, red):
    """x0, x1: its box; axles; bogies or not; z: of the water box; coal: higher than that."""
    x0, x1, z = t['x0'], t['x1'], t.get('z', 2.75); w = t.get('w', 1.42)
    with h.at(UP):
        h.box(x0 - .02, x1, -.72, .72, .78, 1.12, red); h.box(x0, x1, -w, w, 1.12, z, 'black', .04)
        h.box(x0 + 1.6, x1 - .05, -w * .80, w * .80, z, z + .42, 'black', .03, top=(.25, 0, 0, 0)); h.box(x0 + 2.0, x1 - .3, -w * .74, w * .74, z + .40, z + .43, 'coal'); heap(h, x0 + 2.0, x1 - .3, w * .72, z + .38, .34, 'coal')
        for s in (-1, 1):
            h.box(x0, x1, s * w, s * (w + .015), z - .05, z, 'edge')
            for x in (x0 + .05, (x0 + x1) / 2, x1 - .05): h.box(x - .03, x + .03, s * w, s * (w + .012), 1.14, z - .05, 'edge')
            h.box(x1 - .55, x1 - .20, s * 1.15, s * 1.42, .45, .50, 'black'); h.beam((x0 - .03, s * .95, .85), (x0 - .03, s * .95, z + .1), .03, .04, 'edge'); h.lathe([(0, .12), (.13, .11), (.14, 0)], 9, 'glass', look((x0 - .02, s * .88, 1.42), (x0 - 1, s * .88, 1.42)))
        h.lathe([(0, .30), (.12, .30)], 12, 'black', at(x0 + .85, 0, z - .02, ry=-90)); h.box(x0 - .12, x0 - .02, -1.35, 1.35, .82, 1.28, 'red' if t.get('redbeam', 1) else 'black'); buffers(h, x0 - .10, -1)
        a = t['axles']
        for x in a:
            for s in (-1, 1): h.box(x - .13, x + .13, s * .98, s * 1.12, .34, .64, 'grime', .02)
        for s in (-1, 1):
            if t.get('bogies'):
                for p, q in ((a[0], a[1]), (a[2], a[3])): h.prism([(p - .38, .66), (p - .30, .42), (q + .30, .42), (q + .38, .66), ((p + q) / 2 + .3, .84), ((p + q) / 2 - .3, .84)], s * .96, s * 1.05, 'grime')
            else:
                h.box(x0 + .1, x1 - .1, s * .92, s * .98, .62, 1.02, red)
                for x in a: h.prism([(x - .52, .98), (x, .90), (x + .52, .98), (x + .52, .92), (x, .80), (x - .52, .92)], s * .99, s * 1.07, 'grime')
    for i, x in enumerate(a): axle_pair(g, 20 + i, x, .50, mat=red if red == 'redgear' else 'grime', spokes=6)


def steam(name, s, nation='German'):
    """An engine by its measures: see ENGINES."""
    red = 'redgear' if nation == 'German' else 'grime'; g = Model(name, coat(BLACK)); h = g.part('hull'); half, R, B = s['half'], s['R'], s['board']; d = s['drive']; ax, br, sr = s['axis'], s['br'], s.get('sr', s['br'] + .05); b0, b1 = s['boiler']; k0, k1 = s['smoke']
    for i, x in enumerate(d): axle_pair(g, i + 1, x, R, mat=red, spokes=s.get('spokes', 10))
    for i, x in enumerate(s.get('lead', ())): axle_pair(g, 10 + i, x, s.get('lr', .5), mat=red, spokes=8)
    back = s['back']; front = half - .50
    with h.levels(3): h.box(min(d) - R * .8, max(d) + R * .8, -.8, .8, .15, 1.5, 'grime')
    with h.at(UP):
        h.box(back, front - .05, -.60, .60, R - .12, R + .42, red); h.box(back + .01, front - .06, -.59, .59, R + .42, R + .43, 'grime'); h.box(front - .06, front + .06, -1.35, 1.35, .82, 1.28, 'red'); buffers(h, front + .04, 1); h.box(k1 - .2, front - .05, -.95, .95, R + .42, R + .45, 'black')
        # boiler, its lagging bands, smoke box with its door
        T = at(0, 0, ax); h.lathe([(b0, br + .03), (b0 + 1.7, br + .03), (b0 + 1.8, br), (b1, br - .01)], 20, 'black', T, caps=(1, 0)); h.lathe([(k0 - .03, br - .02), (k0, sr), (k1, sr), (k1 + .05, sr - .06), (k1 + .14, sr * .55), (k1 + .16, 0)], 20, 'smokebox', T, caps=(0, 0))
        n = max(3, round((b1 - b0) / 1.05))
        for q in range(n): x = b0 + .15 + (b1 - b0 - .3) * q / (n - 1); r = br + (.04 if x < b0 + 1.8 else .008); h.lathe([(x - .035, r), (x + .035, r)], 20, 'band', T, caps=(0, 0))
        h.lathe([(k1 + .145, sr * .33), (k1 + .19, sr * .30), (k1 + .20, 0)], 12, 'band', T, caps=(0, 0)); h.beam((k1 + .20, -.20, ax), (k1 + .20, .20, ax), .03, .05, 'tyre'); h.box(k0 + .25, k1 - .25, -.50, .50, R + .35, ax - sr * .7, 'smokebox')
        h.box(b0, b0 + 2.1, -.62, .62, .95, ax - .3, 'black', .04)                  # the firebox between the frames
        if s.get('apron'): h.hexa([(k1 - .25, -.55, B), (front - .3, -.95, B - .28), (front - .3, .95, B - .28), (k1 - .25, .55, B)], [(k1 - .25, -.50, ax - .55), (k1 + .05, -.50, ax - .55), (k1 + .05, .50, ax - .55), (k1 - .25, .50, ax - .55)], 'black')
        x, top, r = s['chimney']; h.lathe([(ax + sr - .10, r * 1.45), (ax + sr + .06, r * 1.08), (top - .12, r), (top - .10, r * 1.18), (top, r * 1.18), (top, r * .85), (top - .3, r * .85)], 14, 'smokebox', at(x, 0, 0, ry=-90), caps=(1, 0)); g.place('smoke', (x, 0, top + RAIL), (0, 0, 1))
        for kind, x, r in s['top']:
            z = ax + br - .08
            if kind == 'dome': h.lathe([(z, r * 1.06), (z + .12, r), (z + r * 1.05, r * .96), (z + r * 1.45, r * .70), (z + r * 1.62, r * .3), (z + r * 1.65, 0)], 14, 'black', at(x, 0, 0, ry=-90))
            else:
                h.box(x - r, x + r, -.36, .36, z, z + .52, 'black', .04)
                with h.levels(0, 1): h.box(x - r - .03, x + r + .03, -.39, .39, z + .52, z + .56, 'black', .01)
        h.lathe([(ax + br, .05), (ax + br + .35, .04)], 6, 'brass', at(b0 + .9, .1, 0, ry=-90)); h.lathe([(ax + br, .05), (ax + br + .35, .04)], 6, 'brass', at(b0 + .9, -.1, 0, ry=-90))
        cx0, cx1, cz = s['cab']; cyl = s['cyl']; c0, c1 = cyl - .55, cyl + .55; crank = d[s['crank']]
        for y in (-1, 1):
            step = s.get('step')                                                # the running board, lower in front if it steps down
            h.box(cx1 - .1, step or front, y * .82, y * 1.42, B - .05, B, 'black'); h.box(cx1 - .1, step or front, y * 1.42, y * 1.435, B - .09, B + .01, 'edge')
            if step: h.beam((step, y * 1.12, B - .02), (step + .32, y * 1.12, B - .32), .60, .05, 'black'); h.box(step + .3, front, y * .82, y * 1.42, B - .36, B - .31, 'black')
            # cylinder and valve chest, crosshead on its bars, rods
            z = s.get('cz', R + .02); h.lathe([(c0 - .06, .20), (c0, .33), (c1, .33), (c1 + .06, .20)], 12, 'black', at(0, y * 1.10, z)); h.lathe([(c0 - .12, .17), (c1 + .12, .17)], 9, 'black', at(0, y * 1.06, z + .50)); h.box(c0 + .05, c1 - .05, y * .80, y * 1.36, z, z + .58, 'black', .05)
            for zz in (-.14, .14): h.beam((c0 - 1.0, y * 1.08, z + zz), (c0, y * 1.08, z + zz), .06, .035, 'bright')
            h.box(c0 - .95, c0 - .68, y * 1.03, y * 1.15, z - .16, z + .16, 'bright', .02); h.beam((min(d), y * .93, R - .20), (max(d), y * .93, R - .20), .05, .10, 'bright'); h.beam((crank, y * 1.02, R - .20), (c0 - .8, y * 1.08, z), .05, .11, 'bright')
            for x in d: h.lathe([(0, .10), (.12, .09)], 8, 'bright', look((x, y * .88, R - .20), (x, y * 2, R - .20)))
            h.beam((crank, y * 1.10, R + .10), (c0 - 1.1, y * 1.12, z + .52), .035, .05, 'bright'); h.beam((c0 - 1.12, y * 1.12, z + .20), (c0 - 1.12, y * 1.12, z + .82), .05, .08, 'bright', up=(1, 0, 0)); h.beam((c0 - 1.1, y * 1.10, z + .55), (c0, y * 1.06, z + .50), .035, .05, 'bright')
            # hand rail, pipes, lamps, ladder, number plates
            with h.levels(0):                                                    # on the coarser ones they come with the picture on the boiler
                h.tube((b0 + .1, y * (br * .96 + .08), ax + .32), (k1 - .1, y * (br * .96 + .08), ax + .32), .019, 'edge', n=5)
                for q in range(5): x = b0 + .3 + (k1 - b0 - .6) * q / 4; h.tube((x, y * br * .94, ax + .32), (x, y * (br * .96 + .08), ax + .32), .02, 'edge', n=4)
            with h.levels(0) if b1 - b0 > 5 else h.levels(): h.sweep([(b0 + .1, y * (br + .04), ax - .25), (b0 + 2.4, y * (br + .02), ax - .28), (b0 + 2.7, y * (br - .04), ax - .42), (b1 - .4, y * (br - .05), ax - .45), (b1 - .2, y * (br - .06), ax - .75)], .030, 'band', 5)
            for kind, x, r in s['top']:
                if kind == 'box':
                  with h.levels(0):
                    for q in (-1, 1): h.sweep([(x + q * .1, y * .34, ax + br - .05), (x + q * .3, y * br * .95, ax + .25), (x + q * .55, y * (br + .03), ax - .5), (x + q * .55, y * .95, B)], .018, 'band', 4)
            h.lathe([(0, .13), (.14, .12), (.15, 0)], 9, 'glass', at(front + .02, y * .86, 1.46)); h.box(front - .1, front, y * .80, y * .92, 1.28, 1.36, 'black'); h.tube((k0 + .6, y * sr * .82, ax - .3), (cyl, y * 1.02, z + .55), .11, 'smokebox', n=8)
            h.box(k0 + .5, k0 + 1.0, y * (sr + .005), y * (sr + .02), ax - .02, ax + .13, 'edge'); h.box((cx0 + cx1) / 2 - .3, (cx0 + cx1) / 2 + .3, y * 1.42, y * 1.435, B + .42, B + .57, 'edge')
        if not s.get('tank'): h.lathe([(0, .15), (.38, .15), (.42, .10), (.50, .10), (.54, .17), (.95, .17)], 9, 'black', at(k0 - .5, 1.10, B, ry=-90)); h.lathe([(0, .19), (1.2, .19)], 9, 'black', at(b0 + 2.6, -1.14, B - .26))      # air pump, air vessel
        # the cab: sides with windows, front wall, a bent roof
        w = 1.42; low = s.get('cablow', B - .32); sill = low + 1.32; eave = cz - .42
        h.box(cx1 - .05, cx1, -w, w, low + .3, eave + .05, 'black'); h.box(cx0 + .1, cx1, -w + .1, w - .1, low, low + .06, 'black')
        for y in (-1, 1):
            h.box(cx0 + .35, cx1, y * (w - .04), y * w, low, sill, 'black'); h.box(cx0 + .30, cx0 + .38, y * (w - .05), y * w, sill, eave, 'black'); h.box(cx1 - .30, cx1, y * (w - .04), y * w, sill, eave, 'black'); h.box(cx0 + .38, cx1 - .30, y * (w - .06), y * (w - .04), sill, eave, 'glass')
            h.box(cx0 + .35, cx1, y * w, y * (w + .012), sill - .05, sill, 'edge'); h.tube((cx0 + .28, y * w, low), (cx0 + .28, y * w, eave - .2), .018, 'edge', n=5); h.box(cx0 + .05, cx0 + .35, y * 1.1, y * 1.40, .42, .46, 'black'); h.beam((cx0 + .2, y * 1.36, .44), (cx0 + .2, y * 1.36, low), .05, .02, 'black')
            h.box(cx1, cx1 + .02, y * .72, y * 1.25, ax + .28, eave - .12, 'glass')
        loft(h, [(cx0 - .35, w + .06, eave - .02, eave, cz), (cx1 + .12, w + .06, eave - .02, eave, cz)], 'black', 8); h.box(cx0 + .3, cx1 - .3, -.42, .42, cz - .03, cz + .12, 'black', .02)
        if s.get('tank'):
            for y in (-1, 1): h.box(cx1 - .05, s['tank'], y * .62, y * 1.40, B, B + .98, 'black', .03); h.box(cx1, s['tank'], y * 1.40, y * 1.412, B + .92, B + .97, 'edge')
            h.box(back - .02, cx0 + .4, -1.40, 1.40, low, cz - .5, 'black', .03); h.box(back - .02, back + .6, -1.40, 1.40, cz - .52, cz - .40, 'coal', .04); h.box(back - .10, back, -1.35, 1.35, .82, 1.28, 'red'); buffers(h, back - .08, -1)
            for y in (-1, 1): h.lathe([(0, .13), (.14, .12), (.15, 0)], 9, 'glass', look((back - .08, y * .86, 1.46), (back - 1, y * .86, 1.46)))
            h.lathe([(0, .13), (.06, .19), (.26, .16), (.30, .05), (.42, .03)], 9, 'brass', at(s['chimney'][0] - .55, 0, ax + br, ry=-90))              # the bell
    if s.get('tender'): tender(g, h, s['tender'], red)
    g.place('seat_1', ((cx0 + cx1) / 2 + .2, .85, s.get('cablow', B - .32) + RAIL + .1)); g.place('tow', (-half, 0, BUFFER), (-1, 0, 0))
    return g.build('big')


THREE = lambda x0, x1, a: dict(x0=x0, x1=x1, axles=a, z=2.55)
FOUR = lambda x0, x1, a, z=2.95: dict(x0=x0, x1=x1, axles=a, z=z, bogies=1)
ENGINES = dict(
    g81=dict(half=9.145, R=.675, drive=(5.55, 3.98, 2.42, .85), crank=2, axis=2.70, br=.80, boiler=(-1.25, 6.55), smoke=(6.55, 7.95), chimney=(7.25, 4.25, .20), top=(('box', 5.55, .36), ('dome', 3.05, .38), ('box', 1.75, .36)), cab=(-3.0, -1.2, 3.85), board=1.62, cyl=6.95, back=-3.1, tender=THREE(-8.55, -3.35, (-7.6, -5.95, -4.3))),
    g10=dict(half=9.456, R=.70, drive=(5.6, 4.1, 2.6, 1.1, -.4), crank=2, axis=2.85, br=.80, sr=.88, boiler=(-1.75, 6.6), smoke=(6.6, 8.2), chimney=(7.45, 4.45, .21), top=(('dome', 5.55, .42), ('box', 4.55, .38), ('dome', 3.6, .36), ('box', 2.55, .38)), cab=(-3.5, -1.7, 4.0), board=1.70, cyl=7.05, back=-3.6, tender=THREE(-8.86, -3.85, (-7.9, -6.25, -4.6))),
    p8=dict(half=9.293, R=.875, spokes=14, drive=(3.99, 2.14, -.59), crank=1, lead=(7.77, 5.57), axis=2.75, br=.80, sr=.88, boiler=(-.35, 6.1), smoke=(6.1, 8.05), chimney=(7.14, 4.50, .22), top=(('dome', 5.07, .43), ('box', 3.85, .36)), cab=(-2.1, -.40, 4.10), cablow=1.40, board=1.76, step=7.95, cyl=6.70, cz=1.05, back=-2.2, tender=FOUR(-8.70, -2.6, (-7.75, -6.05, -4.65, -2.95))),
    t3=dict(half=4.295, R=.55, spokes=10, drive=(1.77, .10, -1.23), crank=1, axis=1.90, br=.52, boiler=(-1.5, 2.15), smoke=(2.15, 3.10), chimney=(2.53, 4.05, .17), top=(('dome', .94, .36), ('box', -.15, .24)), cab=(-3.2, -1.5, 3.37), cablow=1.12, board=1.22, cyl=2.68, cz=.62, back=-3.72, tank=-.55),
    ty23=dict(half=10.032, R=.725, drive=(5.65, 4.05, 2.45, .85, -.75), crank=2, lead=(8.3,), axis=3.10, br=.90, sr=.94, boiler=(-1.35, 7.0), smoke=(7.0, 8.9), chimney=(8.1, 4.42, .27), top=(('box', 5.9, .40), ('dome', 4.6, .42), ('box', 3.2, .40)), cab=(-3.1, -1.3, 4.20), board=1.95, step=8.75, cyl=7.10, cz=.95, apron=1, back=-3.2, tender=FOUR(-9.44, -3.4, (-8.7, -7.0, -5.0, -3.8), 3.0)),
    ok22=dict(half=9.306, R=.875, spokes=14, drive=(3.99, 2.14, .25), crank=1, lead=(7.77, 5.57), axis=3.05, br=.86, sr=.92, boiler=(-.6, 6.1), smoke=(6.1, 8.0), chimney=(7.1, 4.60, .24), top=(('dome', 4.7, .42), ('box', 3.3, .38)), cab=(-2.3, -.55, 4.15), cablow=1.45, board=1.88, step=7.95, cyl=6.70, cz=1.05, apron=1, back=-2.4, tender=FOUR(-8.72, -2.75, (-7.8, -6.1, -4.7, -3.0), 3.0)))


# ---- goods wagons ----------------------------------------------------------------------------------------------------------------------------------------------------------
RED, GREY_W = (.42, .26, .20), (.34, .335, .325)


def wagon(name, half, base, rgb=RED, mat='oxide'):
    g = Model(name, coat(rgb)); h = g.part('hull'); frame(h, half, mat=mat, two=base); running_gear(g, h, base); h.box(.64 - half, half - .64, -.96, .96, BUFFER - .12, FLOOR - .08, 'grime'); g.place('tow', (-half, 0, BUFFER), (-1, 0, 0)); return g, h


def cabin(h, x, z0, z1, mat='boards'):
    """The brakeman's little house at an end, with its steps."""
    h.box(x - .42, x + .42, -.75, .75, z0, z1, mat, .02); h.box(x - .55, x + .55, -.88, .88, z1, z1 + .06, 'grime', .02)
    for s in (-1, 1): h.box(x - .22, x + .22, s * .755, s * .765, z1 - .75, z1 - .28, 'glass'); h.beam((x - .3, s * 1.25, .70), (x - .3, s * .95, z0 + .1), .05, .03, 'grime'); h.beam((x + .3, s * 1.25, .70), (x + .3, s * .95, z0 + .1), .05, .03, 'grime'); [h.box(x - .3, x + .3, s * 1.0, s * 1.28, z, z + .03, 'grime') for z in (.70, 1.0)]


def open_wagon(name='WagonOpen', load=None):
    """Om, sample sheet A10: the most numerous wagon of all; boards between steel posts, straps running down to a plated door."""
    g, h = wagon(name, 4.55, 2.25); L, w, z = 3.90, 1.42, 1.55
    with h.at(at(0, 0, FLOOR)):
        h.box(-L, L, -w, w, -.09, 0, 'oldwoody'); x0 = -L
        for s in (-1, 1):
            h.box(-L, -.78, s * (w - .05), s * w, 0, z, 'boards'); h.box(.78, L, s * (w - .05), s * w, 0, z, 'boards'); h.box(-.76, .76, s * (w - .03), s * (w + .02), .02, z - .06, 'oxide', .01); h.box(-L - .03, L + .03, s * (w - .03), s * (w + .05), z - .05, z + .06, 'oxide'); h.box(-.02, .02, s * (w + .02), s * (w + .05), .05, z - .1, 'grime')
            for x in (-L + .05, -2.85, -1.8, -.80, .80, 1.8, 2.85, L - .05): h.beam((x, s * (w + .035), -.12), (x, s * (w + .035), z - .04), .08, .07, 'oxide', up=(1, 0, 0))
            for q in (-1, 1): h.beam((q * (L - .05), s * (w + .02), z - .1), (q * .85, s * (w + .02), .05), .07, .02, 'oxide', up=(0, 1, 0)); h.beam((q * .45, s * (w + .03), .4), (q * .45, s * (w + .06), 1.1), .06, .03, 'grime', up=(1, 0, 0))
        for q in (-1, 1):
            h.box(q * (L - .05), q * L, -w, w, 0, z + .04, 'boards')
            for y in (-1.3, -.5, .5, 1.3): h.beam((q * (L + .03), y, -.1), (q * (L + .03), y, z), .08, .06, 'oxide', up=(1, 0, 0))
        if load == 'coal': h.box(-L + .06, L - .06, -w + .06, w - .06, .3, 1.25, 'coal'); heap(h, -L + .06, L - .06, w - .06, 1.22, .42, 'coal', 4)
        elif load == 'beets': h.box(-L + .06, L - .06, -w + .06, w - .06, .3, 1.15, 'load'); heap(h, -L + .06, L - .06, w - .06, 1.12, .40, 'load', 7)
        elif load == 'crates':                                              # an army's stores under a sheet, boxes in the rest
            loft(h, [(-L + .1, w - .08, .02, 1.5, 1.72), (-1.2, w - .08, .02, 1.6, 1.98), (.6, w - .08, .02, 1.55, 1.85)], 'canvas', 6)
            for i, (x, y, dz) in enumerate(((1.2, -.9, .5), (1.2, .0, .5), (1.2, .9, .9), (2.2, -.8, .9), (2.2, .4, .5), (3.2, -.5, .5), (3.2, .6, .8))): h.box(x - .42, x + .42, y - .38, y + .38, .0, dz + .5, 'wood' if i % 3 else 'oldwood', .02)
    if load == 'beets': g.materials['load'] = lambda: mats.mat.cloth((.52, .43, .33), 'load', folds=1.2)
    return g.build('big')


def coal_short():
    """O Nuernberg, sample sheet A6: the short iron coal wagon of the mines, its ends on hinges."""
    g, h = wagon('WagonCoal', 3.30, 1.50, GREY_W, 'paint2'); L, w, z = 2.68, 1.43, 1.32
    with h.at(at(0, 0, FLOOR)):
        h.box(-L, L, -w, w, -.09, .02, 'paint2')
        for s in (-1, 1):
            h.box(-L, L, s * (w - .02), s * w, 0, z, 'paint'); h.box(-L, L, s * (w - .02), s * (w + .05), z - .02, z + .06, 'paint2'); h.box(-.72, .72, s * w, s * (w + .025), .05, z - .05, 'paint2', .01); h.beam((-.4, s * (w + .04), .75), (.4, s * (w + .04), .75), .05, .04, 'grime')
            for x in (-L + .05, -1.75, -.82, .82, 1.75, L - .05): h.beam((x, s * (w + .035), -.1), (x, s * (w + .035), z), .08, .07, 'paint2', up=(1, 0, 0))
        for q in (-1, 1): h.box(q * (L - .02), q * L, -w, w, 0, z + .16, 'paint'); [h.beam((q * (L + .03), y, -.1), (q * (L + .03), y, z + .1), .08, .06, 'paint2', up=(1, 0, 0)) for y in (-1.2, -.4, .4, 1.2)]; h.tube((q * L, -w - .06, z + .12), (q * L, w + .06, z + .12), .04, 'grime', n=6)
        h.box(-L + .04, L - .04, -w + .04, w - .04, .3, 1.10, 'coal'); heap(h, -L + .04, L - .04, w - .04, 1.08, .40, 'coal', 9)
    return g.build('big')


def tank_wagon(name='WagonTank', rgb=(.30, .30, .295)):
    """A tank for petrol on the common underframe: a riveted boiler on saddles, a filling dome with its walk, ladders."""
    g, h = wagon(name, 4.40, 2.0, rgb, 'paint2'); z = FLOOR + 1.02; r = .98; L = 3.35
    h.box(-3.9, 3.9, -1.2, 1.2, FLOOR - .10, FLOOR - .03, 'paint2'); T = at(0, 0, z)
    h.lathe([(-L - .16, 0), (-L - .12, r * .55), (-L, r), (L, r), (L + .12, r * .55), (L + .16, 0)], 20, 'paint', T)
    for x in (-L + .02, -1.7, 0, 1.7, L - .02): h.lathe([(x - .05, r + .012), (x + .05, r + .012)], 20, 'paint2', T, caps=(0, 0))
    for x in (-2.5, -.85, .85, 2.5): h.prism([(-1.05, FLOOR - .05), (1.05, FLOOR - .05), (.92, z - .35), (.55, z - .75), (-.55, z - .75), (-.92, z - .35)], x - .07, x + .07, 'paint2', axis='x')
    h.lathe([(0, .36), (.42, .36), (.44, .40), (.50, .40), (.58, .2), (.59, 0)], 14, 'paint', at(0, 0, z + r - .06, ry=-90))
    for s in (-1, 1):
        h.box(-1.5, 1.5, s * .48, s * .80, z + r - .02, z + r + .01, 'oldwood'); [h.beam((x, s * .75, z + .5), (x, s * .75, z + r), .03, .04, 'paint2', up=(1, 0, 0)) for x in (-1.4, 1.4)]; h.sweep([(-1.45, s * .80, z + r), (-1.45, s * .80, z + r + .75), (1.45, s * .80, z + r + .75), (1.45, s * .80, z + r)], .018, 'steel', 4)
        for x in (-.2, .2): h.beam((x, s * 1.32, FLOOR - .1), (x, s * .82, z + r), .03, .03, 'steel')
        for q in range(6): t = (q + .5) / 6; h.beam((-.2, s * (1.32 - .50 * t), FLOOR - .1 + (r + 1.12) * t), (.2, s * (1.32 - .50 * t), FLOOR - .1 + (r + 1.12) * t), .025, .025, 'steel')
        h.beam((-3.85, s * 1.0, FLOOR), (-L + .4, s * .72, z + .55), .06, .06, 'paint2'); h.beam((3.85, s * 1.0, FLOOR), (L - .4, s * .72, z + .55), .06, .06, 'paint2'); h.box(-.5, .5, s * (r + .02), s * (r + .03), z - .12, z + .18, 'edge')
    h.tube((0, 0, .75), (0, 0, z - r + .05), .09, 'steel', n=7); h.tube((0, -1.2, .82), (0, 1.2, .82), .05, 'steel', n=6)
    return g.build('big')


def stock_wagon():
    """V Altona, sample sheet A8: two floors behind slats, for pigs, sheep and geese; horses go in covered wagons."""
    g, h = wagon('WagonStock', 4.275, 2.0); L, w, z = 3.55, 1.40, 2.25
    with h.at(at(0, 0, FLOOR)):
        h.box(-L, L, -w, w, -.09, 0, 'oldwoody'); h.box(-L + .05, L - .05, -w + .10, w - .10, 0, z, 'shade'); loft(h, [(-L - .1, w + .08, z, z + .02, z + .42), (L + .1, w + .08, z, z + .02, z + .42)], 'grime', 8)
        for s in (-1, 1):
            for q in range(12): zz = .06 + q * z / 12; h.box(-L, L, s * (w - .035), s * w, zz, zz + .10, 'boards')
            for x in (-L + .04, -2.4, -1.2, -.72, .72, 1.2, 2.4, L - .04): h.beam((x, s * (w + .02), -.1), (x, s * (w + .02), z), .08, .05, 'oxide', up=(1, 0, 0))
            h.box(-L, L, s * (w - .01), s * (w + .02), z * .5 - .07, z * .5 + .06, 'oxide'); h.beam((-.7, s * (w + .035), .1), (.7, s * (w + .035), 1.0), .07, .02, 'oxide', up=(0, 1, 0)); h.beam((-.7, s * (w + .035), 1.2), (.7, s * (w + .035), 2.1), .07, .02, 'oxide', up=(0, 1, 0))
        for q in (-1, 1):
            for k in range(12): zz = .06 + k * z / 12; h.box(q * (L - .035), q * L, -w, w, zz, zz + .10, 'boards')
            for y in (-1.3, -.45, .45, 1.3): h.beam((q * (L + .02), y, -.1), (q * (L + .02), y, z + .1), .08, .05, 'oxide', up=(1, 0, 0))
    return g.build('big')


def heavy_flat():
    """SS Koeln, sample sheet A3: the long flat wagon on two bogies, on which tanks and half-tracks went; twelve stanchions folded down, a truss below, the brakeman's house at one end."""
    g = Model('FlatcarLong', coat(RED)); h = g.part('hull'); half, D = 7.90, 7.20; frame(h, half, mat='oxide')
    for i, x in enumerate((-6.0, -4.0, 4.0, 6.0)): axle_pair(g, i + 1, x, .47, mat='grime')
    for x in (-5.0, 5.0): bogie_(h, x, .47, 2.0)
    h.box(-7.53, 7.53, -1.36, 1.36, FLOOR - .09, FLOOR, 'oldwoody'); h.box(-7.4, 7.4, -.75, .75, BUFFER - .12, FLOOR - .08, 'oxide')
    for s in (-1, 1):
        h.box(-7.53, 7.53, s * 1.36, s * 1.40, FLOOR - .22, FLOOR + .01, 'oxide'); h.sweep([(-4.1, s * .95, BUFFER - .25), (-1.4, s * .95, .55), (1.4, s * .95, .55), (4.1, s * .95, BUFFER - .25)], .035, 'grime', 5); [h.beam((x, s * .95, .55), (x, s * .95, BUFFER - .2), .07, .07, 'grime', up=(1, 0, 0)) for x in (-1.4, 1.4)]
        for q in range(6): x = -6.6 + 2.64 * q; h.box(x - .08, x + .08, s * 1.40, s * 1.48, FLOOR - .30, FLOOR - .02, 'oxide'); h.beam((x + .05, s * 1.46, FLOOR - .08), (x + 1.15, s * 1.46, FLOOR - .08), .06, .07, 'oxide')
    for q in (-1, 1): h.box(q * 7.49, q * 7.53, -1.36, 1.36, FLOOR, FLOOR + .10, 'oxide')
    for x, n in ((3.6, 'load_1'), (-3.6, 'load_2')): g.place(n, (x, 0, FLOOR), (1, 0, 0))
    g.place('load', (0, 0, FLOOR), (1, 0, 0)); g.place('tow', (-half, 0, BUFFER), (-1, 0, 0)); return g.build('big')


def van():
    """The guard's van at the head of a goods train, with his raised look-out: after Prussia's pattern of 1914, from memory."""
    g, h = wagon('WagonGuard', 4.25, 2.35); L, w = 3.55, 1.38
    with h.at(at(0, 0, FLOOR)):
        h.box(-L, L, -w, w, -.08, 2.12, 'boards'); loft(h, [(-L - .12, w + .08, 2.1, 2.12, 2.50), (L + .12, w + .08, 2.1, 2.12, 2.50)], 'grime', 8); h.box(-.2, 1.3, -.95, .95, 2.3, 2.92, 'boards', .02); loft(h, [(-.3, 1.05, 2.9, 2.92, 3.08), (1.4, 1.05, 2.9, 2.92, 3.08)], 'grime', 6)
        for q, x in ((-1, -.2), (1, 1.3)): [h.box(x, x + q * .012, y - .24, y + .24, 2.52, 2.82, 'glass') for y in (-.5, .5)]
        h.lathe([(2.4, .07), (2.95, .07), (2.97, .12), (3.05, .12)], 7, 'grime', at(-1.6, .4, 0, ry=-90))
        for s in (-1, 1):
            for x in (-L + .04, -2.5, -1.3, -.2, 1.3, 2.5, L - .04): h.beam((x, s * (w + .02), -.1), (x, s * (w + .02), 2.12), .07, .05, 'oxide', up=(1, 0, 0))
            h.box(-1.25, -.25, s * w, s * (w + .04), .02, 1.95, 'boards'); h.box(-1.4, .9, s * (w + .02), s * (w + .05), 1.98, 2.03, 'steel'); [h.box(x - .22, x + .22, s * w, s * (w + .015), 1.15, 1.65, 'glass') for x in (.55, 1.9, 3.0)]; [h.box(x - .3, x + .3, s * 1.35, s * 1.62, -.52, -.48, 'oldwood') for x in (-.75, 2.9)]
    return g.build('big')


def loaded_flat(kind):
    """The R Stuttgart with what an army sends: rails and sleepers for the railway troops."""
    return flat('FlatcarRails', 'rails', 6.10, 3.25, 5.06, 8)


# ---- coaches -------------------------------------------------------------------------------------------------------------------------------------------------------------
def coach(name, half, body, axles, rgb, doors, windows, bogies=0, platform=0, hospital=False, roof=.52, clere=False, ww=.31):
    """body: half its length; doors, windows: their middles along the side; platform: how much of each end is an open platform."""
    c = coat(rgb); c.update(roofing=lambda: mats.mat.paint((.36, .36, .35), 'roofing', .15, .45, .8, mud=.1), cream=lambda: mats.mat.paint((.80, .79, .73), 'cream', .2, .3, mud=.25)); g = Model(name, c); h = g.part('hull'); frame(h, half, mat='black'); h.box(.64 - half, half - .64, -.96, .96, BUFFER - .12, FLOOR - .10, 'black'); b = body - platform; w = 1.42
    for i, x in enumerate(axles): axle_pair(g, i + 1, x, .50, mat='grime')
    if bogies: [bogie_(h, (p + q) / 2, .50, q - p) for p, q in (axles[:2], axles[2:])]
    else:
        with h.levels(3): [h.box(x - .48, x + .48, -.9, .9, RAIL, 1.0, 'grime') for x in axles]
        for x in axles:
            for s in (-1, 1): h.box(x - .13, x + .13, s * .98, s * 1.12, RAIL + .36, RAIL + .64, 'grime', .02); h.prism([(x - .80, .94), (x, .84), (x + .80, .94), (x + .80, .88), (x, .76), (x - .80, .88)], s * .99, s * 1.08, 'grime')
    with h.at(at(0, 0, FLOOR)):
        h.box(-body, body, -w, w, -.12, 0, 'black'); h.box(-b, b, -w, w, -.14, 2.22, 'paint', .02)
        loft(h, [(-body - .06, w + .07, 2.18, 2.22, 2.22 + roof), (body + .06, w + .07, 2.18, 2.22, 2.22 + roof)], 'roofing', 10)
        if clere: h.box(-b + .6, b - .6, -.62, .62, 2.6, 2.98, 'paint', .02); loft(h, [(-b + .5, .72, 2.96, 2.98, 3.10), (b - .5, .72, 2.96, 2.98, 3.10)], 'roofing', 6)
        for x in [-b + 1.2 + (2 * b - 2.4) * q / 4 for q in range(5)]: h.lathe([(2.15 + roof, .06), (2.38 + roof, .06), (2.39 + roof, .11), (2.45 + roof, .11)], 7, 'grime', at(x, .35, 0, ry=-90))
        for s in (-1, 1):
            h.box(-b, b, s * w, s * (w + .012), .86, .92, 'edge' if not hospital else 'cream'); h.box(-b, b, s * w, s * (w + .012), 1.78, 1.82, 'paint2')
            for x in windows: h.box(x - ww - .05, x + ww + .05, s * w, s * (w + .014), .96, 1.74, 'cream'); h.box(x - ww, x + ww, s * (w + .012), s * (w + .02), 1.01, 1.69, 'glass')
            for x in doors: h.box(x - .34, x + .34, s * w, s * (w + .018), -.02, 1.90, 'paint2', .008); h.box(x - .22, x + .22, s * (w + .012), s * (w + .026), 1.04, 1.68, 'glass'); h.box(x - .05, x + .22, s * (w + .02), s * (w + .05), .80, .84, 'brass')
            for x in doors: h.box(x - .30, x + .30, s * 1.38, s * 1.66, -.40, -.36, 'oldwood'); h.box(x - .30, x + .30, s * 1.38, s * 1.72, -.72, -.68, 'oldwood')
            if len(doors) > 3: h.box(-b, b, s * 1.40, s * 1.68, -.40, -.36, 'oldwood')
            h.box(-1.6, 1.6, s * .55, s * 1.05, -.62, -.18, 'grime', .03)
            if hospital:
                for x in (-b * .55, b * .55): h.box(x - .62, x + .62, s * (w + .013), s * (w + .021), .10, .84, 'cream')
        if hospital: [h.box(x - .85, x + .85, -.62, .62, 2.22 + roof * .90, 2.23 + roof + .012, 'cream') for x in (-b * .55, b * .55)]
        for q in (-1, 1):
            if platform:
                for s in (-1, 1): h.box(q * body, q * (body - .05), s * .55, s * w, 0, .98, 'paint'); h.beam((q * (body - .04), s * (w - .04), .9), (q * (body - .04), s * (w - .04), 2.2), .05, .05, 'paint2', up=(1, 0, 0)); h.box(q * (b + .1), q * (body - .1), s * 1.38, s * 1.66, -.42, -.38, 'oldwood')
                h.box(q * b, q * (b + .012), -.36, .36, .02, 1.92, 'paint2'); h.box(q * (b + .01), q * (b + .02), -.22, .22, 1.05, 1.7, 'glass')
            elif bogies: h.box(q * body, q * (half - .12), -.48, .48, .05, 2.12, 'grime', .04)                       # bellows between express coaches
            else: [h.box(q * b, q * (b + .012), y - .25, y + .25, 1.05, 1.65, 'glass') for y in (-.75, .75)]
    g.place('tow', (-half, 0, BUFFER), (-1, 0, 0)); return g.build('big')


def span(a, b, n): return [a + (b - a) * k / (n - 1) for k in range(n)]
def compartments(name, rgb, hospital=False):
    """A compartment coach of Prussia on three axles, a door to each compartment; both states ran thousands. 12.6 m, from memory."""
    d = span(-4.7, 4.7, 6); return coach(name, 6.30, 5.55, (-3.75, 0, 3.75), rgb, d, [x + q for x in d for q in (-.60, .60)], hospital=hospital, clere=True, roof=.42, ww=.19)
def platforms(name='CoachPlatform'):
    """The Reichsbahn's two-axled coach of 1928 with open ends (Donnerbuechse): 13.92 m, axles 8.50 m apart (from memory)."""
    return coach(name, 6.96, 6.30, (-4.25, 4.25), GREEN, [], span(-4.75, 4.75, 9), platform=.85)
def express(name, hospital=False):
    """An express coach on two bogies, some 20 m, from memory; a hospital train was made up of such coaches."""
    return coach(name, 10.10, 9.45, (-7.9, -5.7, 5.7, 7.9), GREEN, [-8.75, 8.75], span(-7.6, 7.6, 11), bogies=1, hospital=hospital, roof=.60)


# ---- armoured trains -------------------------------------------------------------------------------------------------------------------------------------------------------
def big_turret(g, name, x, z, r, tall, muzzle, cal, gunz, back=False, num='', sink=.0, cap=False, barrel_low=True):
    """The Polish turret: a broad drum with an overhanging, slightly rising roof, plated upright in front, the gun in a slot; it stands in a ring let into the arch of the wagon."""
    d = -1 if back else 1; t = g.part(name, (x, 0, z), 'hull', turn=180 if back else 0, arc=[-135, 135])
    with t.at(at(x, 0, z, rz=180 if back else 0)):
        def drum(level):
            m = (24, 14, 8, 5)[level]; ring = [(r * cos(tau * k / m), r * sin(tau * k / m)) for k in range(m)]; lift = lambda px: tall + .16 * (px / r)
            v = [(px, py, -sink) for px, py in ring] + [(px, py, lift(px)) for px, py in ring]
            return v, [(k, (k + 1) % m, m + (k + 1) % m, m + k) for k in range(m)] + [list(range(m))[::-1], list(range(m, 2 * m))]
        t.item(drum, 'paint', None, True)
        def lid(level):
            m = (24, 14, 8, 5)[level]; q = r + .06; ring = [(q * cos(tau * k / m), q * sin(tau * k / m)) for k in range(m)]; lift = lambda px: tall + .16 * (px / r)
            v = [(px, py, lift(px)) for px, py in ring] + [(px, py, lift(px) + .05) for px, py in ring]
            return v, [(k, (k + 1) % m, m + (k + 1) % m, m + k) for k in range(m)] + [list(range(m))[::-1], list(range(m, 2 * m))]
        t.item(lid, 'paint2', None, False)
        t.box(r * .60, r + .05, -.42, .42, .02, tall + .10, 'paint', .03); t.box(r + .04, r + .07, -.17, .17, .08, tall + .02, 'bore')
        for y in (-.62, .62): t.box(r * .60, r * .86, y - .02, y + .02, tall * .5, tall * .8, 'paint2')
        for q in range(18):
            a = tau * q / 18
            if abs(cos(a)) < .93: t.rivets([(cos(a) * r, sin(a) * r, .08), (cos(a) * r, sin(a) * r, tall - .16)], (cos(a), sin(a), 0), .022, 'paint')
        for y in (-1, 1): t.box(-r * .3, r * .15, y * r * .97, y * (r * .97 + .03), .16, tall - .22, 'paint2', .01)
        if cap: t.lathe([(tall, .24), (tall + .24, .24), (tall + .27, .20), (tall + .28, 0)], 12, 'paint', at(-r * .55, r * .35, 0, ry=-90))
        else: t.box(-.45, .10, -.5, .5, tall + .02, tall + .08, 'paint2', .01)
    e = g.part('gun' + num, (x + d * r * .55, 0, z + gunz), name, turn=180 if back else 0, arc=[-5, 37])
    with e.at(at(x, 0, z + gunz, rz=180 if back else 0)):
        e.lathe([(r * .7, cal * 2.4), (r + .30, cal * 2.3), (r + .32, cal * 1.7), (muzzle - .18, cal * 1.45), (muzzle - .16, cal * 1.8), (muzzle, cal * 1.7), (muzzle, cal), (muzzle - .3, cal)], 12, 'paint2'); e.lathe([(r * .7, cal * 1.7), (muzzle - .55, cal * 1.7), (muzzle - .50, cal)], 8, 'steel', at(0, 0, -cal * 3.4 if barrel_low else cal * 3.4))
        e.box(muzzle - .95, muzzle - .80, -cal * 1.5, cal * 1.5, -cal * 4.6, cal * 1.4, 'paint2')
    g.place('muzzle' + num, (x + d * muzzle, 0, z + gunz), (d, 0, 0), 'gun' + num); return t


def small_turret(g, name, x, z, r, tall, num, back=False):
    """The turret with one machine gun, also against aircraft."""
    d = -1 if back else 1; t = g.part(name, (x, 0, z), 'hull', turn=180 if back else 0, arc=[-180, 180]); U = at(x, 0, z, ry=-90)
    t.lathe([(-.06, r + .10), (.03, r + .10), (.04, r), (tall, r), (tall + .04, r * .9), (tall + .06, 0)], 16, 'paint', U)
    e = g.part('gun' + num, (x + d * r * .8, 0, z + tall * .55), name, turn=180 if back else 0, arc=[-10, 60]); e.lathe([(r * .7, .13), (r + .08, .11), (r + .12, .055), (r + .62, .055), (r + .63, .03), (r + .78, .025)], 8, 'steel', at(x, 0, z + tall * .55, rz=180 if back else 0)); g.place('muzzle' + num, (x + d * (r + .78), 0, z + tall * .55), (d, 0, 0), 'gun' + num)


def plates(h, x0, x1, w, z0, z1, axles, n=6):
    """The skirt over wheels and bogies: plates with their seams, caps before the axle boxes."""
    h.hexa([(x0, -w, z0), (x1, -w, z0), (x1, w, z0), (x0, w, z0)], [(x0, -w, z1), (x1, -w, z1), (x1, w, z1), (x0, w, z1)], 'paint', .02)
    for s in (-1, 1):
        rows_of_bolts(h, x0 + .15, x1 - .15, s * w, (z1 - .06,), 21, s); [h.box(x - .008, x + .008, s * w, s * (w + .008), z0 + .02, z1 - .02, 'bore') for x in span(x0, x1, n)[1:-1]]
        for x in axles: h.lathe([(0, .13), (.05, .11), (.055, 0)], 9, 'paint2', look((x, s * w, z0 + .12), (x, s * (w + 1), z0 + .12)))


def arches(h, xs, w, zs, zt, n=9):
    """Rows of rivets over the arch where plates meet."""
    for x in xs:
        for k in range(n + 1): a = pi * k / n; h.rivets([(x, w * cos(a), zs + (zt - zs) * sin(a))], (0, cos(a) * (zt - zs), sin(a) * w), .020, 'paint')


def danuta_guns():
    g = Model('DanutaGuns', coat(*ARMOUR)); h = g.part('hull'); half = 8.60; frame(h, half); wheels = (-5.3, -3.73, 3.68, 5.25)
    for i, x in enumerate(wheels): axle_pair(g, i + 1, x, .47)
    for x in (-4.52, 4.46): bogie_(h, x, .47, 1.57)
    with h.at(UP):
        plates(h, -7.88, 7.85, 1.50, .32, .86, wheels, 9)
        loft(h, [(-7.88, 1.46, .84, 1.45, 3.03), (2.17, 1.46, .84, 1.45, 3.03), (3.66, 1.46, .84, 1.30, 2.36), (7.55, 1.46, .84, 1.95, 2.30), (7.85, 1.36, .84, 1.95, 2.28)], 'paint', 16)
        arches(h, (-7.7, -6.4, -3.1, -1.8, -.75, .95, 2.1), 1.465, 1.45, 3.035)
        h.lathe([(.0, 1.22), (.62, 1.22), (.66, 1.16)], 22, 'paint', at(4.87, 0, 1.78, ry=-90)); h.lathe([(.0, 1.20), (.78, 1.20), (.82, 1.14)], 22, 'paint', at(-4.5, 0, 2.30, ry=-90))        # rings of the turrets, let into the arch
        for s in (-1, 1):
            for x in (-1.5, 2.49): h.box(x - .20, x + .20, s * 1.36, s * 1.52, 1.74, 2.26, 'paint2', .02); mg_port(h, x, s * 1.34, 2.0, s)
            h.box(-.47, .62, s * 1.40, s * 1.50, .93, 2.34, 'paint2', .012); h.box(.065, .085, s * 1.50, s * 1.506, .95, 2.32, 'bore'); h.beam((-.42, s * 1.51, 1.85), (-.18, s * 1.51, 1.85), .02, .04, 'steel'); h.box(-.3, .3, s * 1.46, s * 1.70, .70, .74, 'steel')
            for x in (-6.2, -3.0, 3.85, 6.3): h.box(x - .15, x + .15, s * 1.40, s * 1.485, 1.52, 1.76, 'paint2', .01); h.box(x - .10, x + .10, s * 1.485, s * 1.49, 1.60, 1.67, 'bore')
            h.box(6.95, 7.80, s * 1.40, s * 1.475, 1.62, 1.92, 'bore'); h.box(7.84, 7.87, s * .62, s * 1.30, 1.62, 1.92, 'bore'); h.box(7.0, 7.82, s * 1.47, s * 1.60, 1.98, 2.01, 'paint2')
            h.lathe([(0, .15), (.16, .14), (.17, 0)], 10, 'glass', at(7.90, s * .92, 1.30))
        h.box(7.85, 7.88, -.42, .42, .95, 2.20, 'paint2', .01); h.box(-7.91, -7.88, -.36, .36, .95, 2.40, 'paint2', .01); h.tube((-7.88, .62, 1.9), (-8.30, .62, 1.9), .04, 'steel', n=6); h.lathe([(0, .20), (.10, .18), (.12, .08)], 10, 'paint', look((-7.88, .62, 1.9), (-9, .62, 1.9)))
        for q in range(6): h.beam((-7.94, -.75, 1.0 + .3 * q), (-7.94, -1.05, 1.0 + .3 * q), .03, .03, 'steel')
    big_turret(g, 'turret', 4.87, 2.42 + RAIL, 1.10, .84, 2.47, .05, .42); big_turret(g, 'turret_2', -4.5, 3.10 + RAIL, 1.08, .78, 2.30, .0375, .36, True, '_2'); small_turret(g, 'turret_3', .21, 3.03 + RAIL, .56, .66, '_3')
    return g.build('big')


def danuta_assault():
    """Upright sides with rounded upper edges; six pairs of posts carry the aerial."""
    g = Model('DanutaAssault', coat(*ARMOUR)); h = g.part('hull'); half = 5.30; frame(h, half, two=2.5)
    for i, x in enumerate((-2.5, 2.5)): axle_pair(g, i + 1, x, .50)
    with h.at(UP):
        plates(h, -4.60, 4.60, 1.50, .32, .86, (-2.5, 2.5), 5); w = 1.46
        def body(level):
            n = (5, 3, 1, 0)[level]; arc = [(w - .42 + .42 * cos(pi / 2 * k / max(1, n)), 2.58 + .42 * sin(pi / 2 * k / max(1, n))) for k in range(n + 1)] if n else [(w, 2.95)]; ring = [(w, .84)] + arc + [(-y, z) for y, z in arc[::-1]] + [(-w, .84)]; c = len(ring)
            return [(x, y, z) for x in (-4.60, 4.60) for y, z in ring], [(k, (k + 1) % c, c + (k + 1) % c, c + k) for k in range(c)] + [list(range(c))[::-1], list(range(c, 2 * c))]
        h.item(body, 'paint', None, True)
        for s in (-1, 1):
            rows_of_bolts(h, -4.45, 4.45, s * w, (2.50,), 19, s); [rows_of_bolts(h, x, x + .001, s * w, span(1.0, 2.4, 7), 2, s) for x in (-4.5, -1.6, 1.6, 4.5)]
            h.box(-.50, .50, s * w, s * (w + .03), .95, 2.42, 'paint2', .012); h.box(-.01, .01, s * (w + .03), s * (w + .036), .97, 2.40, 'bore'); h.box(-.3, .3, s * 1.46, s * 1.70, .70, .74, 'steel')
            for x in (-3.2, 3.2): mg_port(h, x, s * (w - .02), 1.85, s)
            for x in (-2.1, 2.1): h.box(x - .14, x + .14, s * w, s * (w + .02), 1.80, 1.90, 'bore'); h.box(x - .19, x + .19, s * w, s * (w + .035), 1.92, 2.04, 'paint2', .01)
            for x in span(-4.1, 4.1, 6): h.beam((x, s * .95, 2.95), (x, s * .95, 3.90), .035, .035, 'steel', up=(1, 0, 0))
            h.tube((-4.1, s * .95, 3.88), (4.1, s * .95, 3.88), .018, 'steel', n=4); h.beam((-4.1, s * .95, 3.88), (-3.6, s * .95, 3.0), .02, .02, 'steel'); h.beam((4.1, s * .95, 3.88), (3.6, s * .95, 3.0), .02, .02, 'steel')
        for q in (-1, 1): h.box(q * 4.60, q * 4.63, -.38, .38, .95, 2.40, 'paint2', .01)
        for x in (-2.6, 0, 2.6): h.box(x - .30, x + .30, -.30, .30, 2.98, 3.06, 'paint2', .012)
    return g.build('big')


def armoured_engine(name='ArmourEngine'):
    """Ti3, the Prussian G 5.3, under plates: tall funnel, dome, high cab, the commander's cupola at the head of the tender."""
    g = Model(name, coat(*ARMOUR)); h = g.part('hull'); half = 8.08; frame(h, half); rear = -7.45; front = 7.35
    for i, x in enumerate((3.9, 2.32, .60)): axle_pair(g, i + 1, x, .675, spokes=11)
    axle_pair(g, 4, 6.55, .50, spokes=8); [axle_pair(g, 5 + i, x, .50, spokes=8) for i, x in enumerate((-2.9, -4.5, -6.1))]
    with h.at(UP):
        plates(h, -1.45, front, 1.50, .32, 1.16, (), 6); plates(h, rear, -2.15, 1.50, .32, 1.16, (), 5); w = 1.46
        loft(h, [(.92, w, 1.14, 2.85, 3.38), (front, w, 1.14, 2.85, 3.38)], 'paint', 12); h.lathe([(0, 1.05), (.12, .90), (.24, .45), (.26, 0)], 16, 'paint', at(front - .02, 0, 2.05))
        h.box(-2.05, .94, -w, w, 1.14, 3.40, 'paint', .02); loft(h, [(-2.05, w, 3.38, 3.42, 3.76), (.94, w, 3.38, 3.42, 3.76)], 'paint', 8); h.box(rear, -2.05, -w, w, 1.14, 2.72, 'paint', .02)
        h.box(rear + .65, -2.15, -w * .86, w * .86, 2.72, 3.12, 'paint2', .01); h.box(rear + .75, -2.25, -w * .80, w * .80, 3.10, 3.14, 'coal'); heap(h, rear + .8, -2.3, w * .78, 3.06, .32, 'coal', 3)
        for s in (-1, 1):
            rows_of_bolts(h, rear + .15, front - .15, s * w, (1.24,), 25, s); rows_of_bolts(h, rear + .15, -2.2, s * w, (2.64,), 11, s); rows_of_bolts(h, -1.95, .85, s * w, (3.30,), 7, s)
            for x in (5.85, 3.9, 2.3, .5): h.box(x - .30, x + .30, s * 1.50, s * 1.525, .52, 1.02, 'paint2', .01)
            for x in (6.0, 3.95, .94, -.15, -1.2): h.box(x - .008, x + .008, s * w, s * (w + .008), 1.18, 2.9, 'bore')
            h.box(4.85, 4.93, s * w, s * (w + .05), 1.95, 2.45, 'paint2', .01); h.box(-.95, -.45, s * w, s * (w + .025), 2.40, 2.95, 'paint2', .01); h.box(-1.15, -.85, s * w, s * (w + .03), 1.75, 2.05, 'paint2', .01); h.box(-1.98, -1.55, s * w, s * (w + .02), 1.2, 3.2, 'paint2', .01); h.box(-2.12, -1.48, s * 1.36, s * 1.44, .40, 1.10, 'bore')
            for z in (.45, .75): h.box(-2.1, -1.5, s * 1.40, s * 1.60, z, z + .03, 'steel')
            h.lathe([(0, .14), (.15, .13), (.16, 0)], 10, 'glass', at(front + .12, s * .95, 1.55)); h.tube((front + .1, s * .95, 1.2), (front + .1, s * .95, 1.45), .03, 'grime', n=5)
        h.lathe([(3.30, .33), (3.42, .25), (4.18, .25), (4.20, .30), (4.28, .30), (4.28, .21), (4.0, .21)], 12, 'paint', at(6.35, 0, 0, ry=-90), caps=(1, 0)); h.lathe([(3.2, .52), (3.98, .49), (4.02, .46), (4.03, 0)], 16, 'paint', at(4.05, 0, 0, ry=-90)); h.box(2.1, 2.8, -.35, .35, 3.36, 3.44, 'paint2', .01)
        h.lathe([(3.5, .56), (4.0, .54), (4.02, .60), (4.10, .60), (4.12, .54), (4.24, .40), (4.25, 0)], 16, 'paint', at(-2.55, 0, 0, ry=-90)); h.box(-3.2, -2.0, -.72, .72, 2.7, 3.62, 'paint', .03); h.box(-.5, .1, -.4, .4, 3.72, 3.82, 'paint2', .01)
        for a in range(6): c, s_ = cos(a * tau / 6), sin(a * tau / 6); h.box(-.08, .08, .555, .565, 3.78, 3.90, 'bore', M=at(-2.55, 0, 0, rz=a * 60))
        for x in (-3.2, rear - .05): h.beam((x, .5, 2.7), (x, .5, 4.55), .035, .035, 'steel', up=(1, 0, 0))
        h.sweep([(-3.2, .5, 4.52), ((-3.2 + rear) / 2, .5, 4.42), (rear - .05, .5, 4.52)], .010, 'steel', 3)
    g.place('smoke', (6.35, 0, 4.3 + RAIL), (0, 0, 1)); return g.build('big')


def smialy_guns():
    """Two turrets of one height on low, rounded ends, between them the raised middle with the machine gun's."""
    g = Model('SmialyGuns', coat(ARMOUR[0], [(mats.POLISH_BROWN, .40, 3.8), (mats.POLISH, .37, 3.8)])); h = g.part('hull'); half = 7.90; frame(h, half); wheels = (-5.6, -3.9, 3.9, 5.6)
    for i, x in enumerate(wheels): axle_pair(g, i + 1, x, .47)
    for x in (-4.75, 4.75): bogie_(h, x, .47, 1.7)
    with h.at(UP):
        plates(h, -7.10, 7.10, 1.50, .30, 1.20, wheels, 8); w = 1.48
        loft(h, [(-7.10, w * .86, 1.18, 2.10, 2.52), (-6.55, w, 1.18, 2.10, 2.62), (-2.75, w, 1.18, 1.75, 2.70), (-1.75, w, 1.18, 1.60, 3.22), (1.75, w, 1.18, 1.60, 3.22), (2.75, w, 1.18, 1.75, 2.70), (6.55, w, 1.18, 2.10, 2.62), (7.10, w * .86, 1.18, 2.10, 2.52)], 'paint', 16); arches(h, (-1.6, 0, 1.6), w + .005, 1.60, 3.225)
        for q in (-1, 1):
            for s in (-1, 1):
                h.box(q * 5.55, q * 6.60, s * 1.42, s * 1.495, 1.72, 2.06, 'bore'); h.box(q * 5.50, q * 6.65, s * 1.48, s * 1.56, 2.07, 2.10, 'paint2'); h.box(q * 7.09, q * 7.12, s * .35, s * 1.05, 1.72, 2.02, 'bore'); h.box(q * 1.65, q * 2.85, s * 1.40, s * 1.51, 1.26, 2.32, 'paint2', .012); mg_port(h, q * .95, s * 1.38, 2.05, s); h.lathe([(0, .15), (.16, .14), (.17, 0)], 10, 'glass', look((q * 7.12, s * .95, 1.42), (q * 9, s * .95, 1.42)))
            h.box(q * 2.24, q * 2.26, -1.515, -1.51, 1.28, 2.30, 'bore')
        for s in (-1, 1): h.box(-.42, .42, s * 1.42, s * 1.52, 1.26, 2.36, 'paint2', .012); h.box(-.45, .45, s * 1.46, s * 1.70, .85, .89, 'steel'); rows_of_bolts(h, -7.0, 7.0, s * 1.50, (.40,), 25, s)
    big_turret(g, 'turret', 4.75, 2.62 + RAIL, 1.15, .90, 2.35, .0375, .42, cap=True); big_turret(g, 'turret_2', -4.75, 2.62 + RAIL, 1.15, .90, 2.40, .05, .42, True, '_2', cap=True); small_turret(g, 'turret_3', 0, 3.20 + RAIL, .58, .62, '_3')
    return g.build('big')


def smialy_assault():
    """The half-round assault wagon that Smialy, Glowacki and Poznanczyk had: 11.6 m."""
    g = Model('SmialyAssault', coat(ARMOUR[0], [(mats.POLISH_BROWN, .40, 3.8), (mats.POLISH, .37, 3.8)])); h = g.part('hull'); half = 5.80; frame(h, half, two=2.9)
    for i, x in enumerate((-2.9, 2.9)): axle_pair(g, i + 1, x, .50)
    with h.at(UP):
        plates(h, -5.10, 5.10, 1.50, .30, 1.0, (-2.9, 2.9), 6); w = 1.48; loft(h, [(-5.10, w, .98, 1.50, 2.98), (5.10, w, .98, 1.50, 2.98)], 'paint', 16); arches(h, (-4.9, -2.6, 0, 2.6, 4.9), w + .005, 1.50, 2.985)
        for s in (-1, 1):
            h.box(-.50, .50, s * 1.38, s * 1.52, 1.06, 2.38, 'paint2', .012); h.box(-.01, .01, s * 1.52, s * 1.526, 1.08, 2.36, 'bore'); h.box(-.3, .3, s * 1.46, s * 1.70, .72, .76, 'steel')
            for x in (-3.6, 3.6): mg_port(h, x, s * 1.40, 1.95, s)
            for x in (-2.1, 2.1): h.box(x - .16, x + .16, s * 1.42, s * 1.50, 1.60, 1.78, 'paint2', .01); h.box(x - .10, x + .10, s * 1.50, s * 1.505, 1.66, 1.72, 'bore')
            for x in span(-4.4, 4.4, 5): h.beam((x, s * .8, 2.70), (x, s * .8, 3.75), .035, .035, 'steel', up=(1, 0, 0))
            h.tube((-4.4, s * .8, 3.73), (4.4, s * .8, 3.73), .018, 'steel', n=4)
        for q in (-1, 1): h.box(q * 5.10, q * 5.13, -.38, .38, 1.05, 2.45, 'paint2', .01)
        h.lathe([(2.9, .34), (3.22, .32), (3.30, .2), (3.31, 0)], 12, 'paint', at(-1.6, 0, 0, ry=-90))
    return g.build('big')


GER = (mats.GREY, [(mats.BROWN, .33, 2.6)])
def german_turret(g, h, x, z, back=False):
    """An eight-sided turret with the 75 mm field gun."""
    t = g.part('turret', (x, 0, z), 'hull', arc=[-135, 135]); r = 1.22; tall = .98
    def drum(level):
        m = 8; ring = [(cos(tau * (k + .5) / m), sin(tau * (k + .5) / m)) for k in range(m)]; v = [(x + a * r, b * r, z) for a, b in ring] + [(x + a * r * .86, b * r * .86, z + tall) for a, b in ring]
        return v, [(k, (k + 1) % m, m + (k + 1) % m, m + k) for k in range(m)] + [list(range(m))[::-1], list(range(m, 2 * m))]
    t.item(drum, 'paint', None, False); t.lathe([(0, .30), (.22, .28), (.30, .16), (.31, 0)], 12, 'paint', at(x - .45, .40, z + tall - .02, ry=-90)); t.box(x - .1, x + .45, -.7, -.15, z + tall, z + tall + .06, 'paint2', .01)
    t.box(x + .85, x + 1.16, -.36, .36, z + .18, z + .88, 'paint', .05); e = g.part('gun', (x + .8, 0, z + .52), 'turret', arc=[-5, 30]); c = .0375
    e.lathe([(1.0, c * 2.8), (1.32, c * 2.6), (1.34, c * 1.9), (1.9, c * 1.6), (1.92, c * 1.45), (2.40, c * 1.35), (2.42, c * 1.8), (2.55, c * 1.7), (2.55, c), (2.3, c)], 12, 'paint2', at(x, 0, z + .52)); e.lathe([(1.0, c * 1.8), (1.95, c * 1.8), (2.0, c)], 8, 'steel', at(x, 0, z + .52 - c * 3.6)); g.place('muzzle', (x + 2.55, 0, z + .52), (1, 0, 0), 'gun')


def panzerzug_guns():
    """Gun wagon: a two-axled goods wagon under sloped plates, its turret on the low end, the look-out behind."""
    g = Model('Panzerzug3Guns', coat(*GER)); h = g.part('hull'); half = 5.40; frame(h, half, two=3.0)
    for i, x in enumerate((-3.0, 3.0)): axle_pair(g, i + 1, x, .50)
    with h.at(UP):
        plates(h, -4.80, 4.80, 1.46, .55, 1.12, (-3.0, 3.0), 6)
        h.hexa([(-4.80, -1.46, 1.10), (4.80, -1.46, 1.10), (4.80, 1.46, 1.10), (-4.80, 1.46, 1.10)], [(-4.74, -1.40, 2.10), (4.60, -1.40, 2.10), (4.60, 1.40, 2.10), (-4.74, 1.40, 2.10)], 'paint', .02)
        h.hexa([(-4.74, -1.40, 2.08), (1.15, -1.40, 2.08), (1.15, 1.40, 2.08), (-4.74, 1.40, 2.08)], [(-4.60, -1.02, 2.95), (.72, -1.02, 2.95), (.72, 1.02, 2.95), (-4.60, 1.02, 2.95)], 'paint', .02)
        for s in (-1, 1):
            rows_of_bolts(h, -4.6, 4.5, s * 1.45, (1.18,), 17, s); h.box(-1.45, -.55, s * 1.41, s * 1.475, 1.16, 2.02, 'paint2', .012); h.box(-1.4, -.6, s * 1.42, s * 1.66, .72, .76, 'steel')
            for x in (-4.0, -2.5, .1, 1.8, 4.1): h.box(x - .17, x + .17, s * 1.425, s * 1.45, 1.72, 1.80, 'bore'); h.box(x - .21, x + .21, s * 1.42, s * 1.46, 1.83, 1.93, 'paint2', .01)
            mg_port(h, -3.3, s * 1.36, 1.62, s)
            for a, b in ((.07, .27), (.27, .07)): h.box(.85 - a, .85 + a, s * 1.405, s * 1.448, 1.58 - b, 1.58 + b, 'white')                                        # plain white cross of September 1939
            h.sweep([(-4.3, s * .85, 2.95), (-4.3, s * .85, 3.45), (.4, s * .85, 3.45), (.4, s * .85, 2.95)], .022, 'steel', 4); h.lathe([(0, .14), (.15, .13), (.16, 0)], 9, 'glass', at(4.82, s * .92, 1.42))
        h.lathe([(2.93, .50), (3.30, .48), (3.40, .34), (3.42, 0)], 14, 'paint', at(-3.3, 0, 0, ry=-90)); [h.box(.485, .50, -.09, .09, 3.12, 3.20, 'bore', M=at(-3.3, 0, 0, rz=60 * q)) for q in range(6)]; [h.box(x - .28, x + .28, -.34, .34, 2.94, 2.99, 'paint2', .01) for x in (-1.9, -.4)]
    german_turret(g, h, 3.0, 2.10 + RAIL); return g.build('big')


def panzerzug_men():
    """Wagon for the infantry: a covered wagon, plated, with a radio frame on its roof."""
    g = Model('Panzerzug3Men', coat(*GER)); h = g.part('hull'); half = 4.80; frame(h, half, two=2.25)
    for i, x in enumerate((-2.25, 2.25)): axle_pair(g, i + 1, x, .50)
    with h.at(UP):
        plates(h, -4.10, 4.10, 1.46, .55, 1.12, (-2.25, 2.25), 5); h.box(-4.10, 4.10, -1.42, 1.42, 1.10, 2.72, 'paint', .02); h.hexa([(-4.10, -1.42, 2.70), (4.10, -1.42, 2.70), (4.10, 1.42, 2.70), (-4.10, 1.42, 2.70)], [(-3.95, -.80, 3.12), (3.95, -.80, 3.12), (3.95, .80, 3.12), (-3.95, .80, 3.12)], 'paint', .02)
        for s in (-1, 1):
            rows_of_bolts(h, -3.95, 3.95, s * 1.42, (1.20, 2.62), 15, s); h.box(-.75, .75, s * 1.42, s * 1.46, 1.16, 2.60, 'paint2', .012); h.box(-1.6, 1.6, s * 1.42, s * 1.47, 2.62, 2.68, 'steel'); h.box(-.6, .6, s * 1.42, s * 1.66, .72, .76, 'steel')
            for x in (-3.5, -2.6, -1.5, 1.5, 2.6, 3.5): h.box(x - .16, x + .16, s * 1.42, s * 1.435, 1.86, 1.94, 'bore'); h.box(x - .20, x + .20, s * 1.42, s * 1.46, 1.97, 2.07, 'paint2', .01)
            mg_port(h, -2.05, s * 1.38, 1.62, s); mg_port(h, 2.05, s * 1.38, 1.62, s)
            for a, b in ((.07, .27), (.27, .07)): h.box(3.05 - a, 3.05 + a, s * 1.422, s * 1.43, 1.55 - b, 1.55 + b, 'white')
            h.sweep([(-3.6, s * .9, 3.0), (-3.6, s * .9, 3.62), (3.6, s * .9, 3.62), (3.6, s * .9, 3.0)], .022, 'steel', 4)
        for q in (-1, 1): h.box(q * 4.10, q * 4.13, -.36, .36, 1.12, 2.55, 'paint2', .01); h.tube((q * 3.6, -.9, 3.62), (q * 3.6, .9, 3.62), .022, 'steel', n=4)
    return g.build('big')


def panzerzug_engine():
    """The G 10 (class 57), its cab and tender under plates, the boiler bare, as the first German trains went."""
    s = dict(ENGINES['g10']); g = Model('Panzerzug3Engine', coat(*GER)); h = g.part('hull'); half = 9.456; frame(h, half)
    for i, x in enumerate(s['drive']): axle_pair(g, i + 1, x, .70, spokes=11)
    for i, x in enumerate(s['tender']['axles']): axle_pair(g, 20 + i, x, .50, spokes=8)
    ax, br = s['axis'], .86
    with h.at(UP):
        plates(h, -8.86, 8.2, 1.46, .62, 1.62, (), 9); w = 1.44
        h.lathe([(-1.75, br), (6.6, br - .02)], 20, 'paint', at(0, 0, ax)); h.lathe([(6.57, br), (6.6, .90), (8.2, .90), (8.26, .82), (8.34, .45), (8.36, 0)], 20, 'paint2', at(0, 0, ax), caps=(0, 0)); [h.lathe([(x - .035, br + .01), (x + .035, br + .01)], 20, 'paint2', at(0, 0, ax), caps=(0, 0)) for x in span(-.6, 6.3, 7)]
        h.hexa([(-1.2, -1.40, 1.6), (6.2, -1.40, 1.6), (6.2, 1.40, 1.6), (-1.2, 1.40, 1.6)], [(-1.2, -.86, 2.5), (6.0, -.86, 2.5), (6.0, .86, 2.5), (-1.2, .86, 2.5)], 'paint', .02); h.box(6.9, 7.7, -.5, .5, 1.6, ax - .5, 'paint2')
        x, top, r = s['chimney']; h.lathe([(ax + .78, r * 1.45), (ax + .95, r * 1.08), (top - .12, r), (top - .10, r * 1.18), (top, r * 1.18), (top, r * .85), (top - .3, r * .85)], 14, 'paint2', at(x, 0, 0, ry=-90), caps=(1, 0))
        for kind, x, r in s['top']:
            z = ax + br - .08
            if kind == 'dome': h.lathe([(z, r * 1.06), (z + .12, r), (z + r * 1.05, r * .96), (z + r * 1.45, r * .70), (z + r * 1.62, r * .3), (z + r * 1.65, 0)], 14, 'paint', at(x, 0, 0, ry=-90))
            else: h.box(x - r, x + r, -.36, .36, z, z + .52, 'paint', .04)
        h.box(-3.7, -1.2, -w, w, 1.6, 3.55, 'paint', .02); h.hexa([(-3.7, -w, 3.53), (-1.2, -w, 3.53), (-1.2, w, 3.53), (-3.7, w, 3.53)], [(-3.6, -.85, 4.0), (-1.3, -.85, 4.0), (-1.3, .85, 4.0), (-3.6, .85, 4.0)], 'paint', .02); h.box(-8.8, -3.85, -w, w, 1.6, 2.85, 'paint', .02); h.box(-8.0, -4.0, -1.15, 1.15, 2.83, 3.25, 'paint2', .02); h.box(-7.9, -4.1, -1.05, 1.05, 3.22, 3.27, 'coal'); heap(h, -7.9, -4.1, 1.03, 3.18, .28, 'coal', 5)
        for y in (-1, 1):
            rows_of_bolts(h, -8.7, 8.1, y * 1.46, (1.54,), 25, y); h.box(-2.95, -2.1, y * w, y * (w + .025), 1.7, 3.35, 'paint2', .01); h.box(-2.75, -2.3, y * (w + .02), y * (w + .032), 2.85, 2.98, 'bore'); h.box(-1.95, -1.4, y * w, y * (w + .02), 2.85, 2.98, 'bore'); h.box(6.45, 7.6, y * 1.30, y * 1.52, .55, 1.45, 'paint', .05); h.lathe([(0, .14), (.15, .13), (.16, 0)], 9, 'glass', at(8.95, y * .92, 1.42)); h.box(8.85, 8.98, y * .7, y * 1.3, 1.24, 1.30, 'grime')
            for a, b in ((.07, .27), (.27, .07)): h.box(-6.3 - a, -6.3 + a, y * (w + .001), y * (w + .010), 2.2 - b, 2.2 + b, 'white')
    x, top, r = s['chimney']; g.place('smoke', (x, 0, top + RAIL), (0, 0, 1)); return g.build('big')


NAMES = dict(g81='LocoG81', g10='LocoG10', p8='LocoP8', t3='LocoT3', ty23='LocoTy23', ok22='LocoOk22')
ALL = dict(
    g81=lambda: steam('LocoG81', ENGINES['g81']), g10=lambda: steam('LocoG10', ENGINES['g10']), p8=lambda: steam('LocoP8', ENGINES['p8']), t3=lambda: steam('LocoT3', ENGINES['t3']),
    tp4=lambda: steam('LocoTp4', ENGINES['g81'], 'Polish'), ok1=lambda: steam('LocoOk1', ENGINES['p8'], 'Polish'), tkh1=lambda: steam('LocoTKh1', ENGINES['t3'], 'Polish'), ty23=lambda: steam('LocoTy23', ENGINES['ty23'], 'Polish'), ok22=lambda: steam('LocoOk22', ENGINES['ok22'], 'Polish'),
    open=open_wagon, opencoal=lambda: open_wagon('WagonOpenCoal', 'coal'), openbeets=lambda: open_wagon('WagonOpenBeets', 'beets'), opencrates=lambda: open_wagon('WagonOpenStores', 'crates'), coal=coal_short, tank=tank_wagon, stock=stock_wagon, long=heavy_flat, guard=van, rails=lambda: loaded_flat('rails'),
    platforms=platforms, compartments=lambda: compartments('CoachCompartment', GREEN), compartmentspl=lambda: compartments('CoachCompartmentPolish', GREEN_PL), express=lambda: express('CoachExpress'), hospital=lambda: express('CoachHospital', True), hospitalpl=lambda: compartments('CoachHospitalPolish', GREEN_PL, True),
    danuta_guns=danuta_guns, danuta_assault=danuta_assault, armour_engine=armoured_engine, smialy_guns=smialy_guns, smialy_assault=smialy_assault, pz3_guns=panzerzug_guns, pz3_men=panzerzug_men, pz3_engine=panzerzug_engine)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='big')

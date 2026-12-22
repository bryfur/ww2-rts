"""German half-tracks of 1939: tractors Sd.Kfz. 10 (1 t), 11 (3 t), 7 (8 t), and the armoured personnel carrier Sd.Kfz. 251/1 Ausf. A."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
import crosses
from parts import *
from cars import *
up = (1, 0, 0)

# Sd.Kfz. 10: 4.75 by 1.93 by 1.62 m (hood down 2.00 with it), tracks 240 mm. Sd.Kfz. 11: 5.55 by 2.00 by 2.15 m, tracks 280 mm. Sd.Kfz. 7: 6.85 by 2.35 by 2.62 m, tracks 360 mm.
# Sd.Kfz. 251: 5.80 by 2.10 by 1.75 m, tracks 280 mm. (Lengths, widths, heights: Wikipedia; tracks from memory.) Places of wheels, bonnets and seats: measured on side views
# (truck-encyclopedia.com, tank-afv.com) scaled to these lengths; the Sd.Kfz. 11 has the running gear of the 251 and a body after photographs.


def half_gear(v, y, front, drive, axles, r, z, track, holes=8, hole_r=.12, dr=None, tyre_w=.17, front_holes=5):
    """front: (x, half track, radius); drive: (x, z, radius of the track); axles: [(x, 'o' or 'i')] from the front back, the last one raised by its third number.
    The wheels overlap: 'o' stands outside, 'i' behind it."""
    w, pitch, t = track
    fx, fy, fr = front; tyre(v, 'wheel_l1', (fx, fy, fr), fr, tyre_w, holes=front_holes, rim=.62, sides=16); v.copy('wheel_r1', 'wheel_l1', (fx, -fy, fr), True)
    sprocket(v, 'wheel_l_drive', (drive[0], y, drive[1]), drive[2] + .015, w * .62, 14, windows=0, hub=.34, sides=16, face=.02, tooth=.03); v.copy('wheel_r_drive', 'wheel_l_drive', (drive[0], -y, drive[1]), True)
    first = {}
    for i, a in enumerate(axles):
        x, row = a[0], a[1]; zz = z + (a[2] if len(a) > 2 else 0); dy = w * .30 if row == 'o' else w * .06
        for s, n in ((1, 'l'), (-1, 'r')):
            name = f'wheel_{n}{i + 2}'
            if row in first: v.copy(name, first[row], (x, s * (y + dy), zz), s < 0)
            else: road_wheel(v, name, (x, s * (y + dy), zz), r, w * .20, rubber=.13, dish=.022, hub=.22, sides=14, holes=holes, hole_at=.60, hole_r=hole_r, bolts=6); first[row] = name
    last = axles[-1]; lz = z + (last[2] if len(last) > 2 else 0); mid = [a[0] for a in axles[:-1]]
    loop = [(last[0], lz, r), (min(mid), z, r), (max(mid), z, r), (drive[0], drive[1], drive[2])]
    gear(v, loop, y, w, pitch, t, link_pad)


def link_pad(p, pitch, w, t):
    """A link with a rubber pad: 12 triangles."""
    a = pitch / 2; h = w / 2
    p.prism([(-a, 0), (a, 0), (a * .55, t), (-a * .55, t)], -h, h, 'y', 'track', 1)
    p.box(-a * .5, a * .5, -h * .62, h * .62, t, t + .003, 'rubber', -1)
    for y in (-h * .8, h * .8): p.box(-a * .95, a * .95, y - h * .07, y + h * .07, t * .1, t * .12, 'gap', -1)


def windscreen(p, x, z, hw, h, lean=.16, panes=2):
    """A folding frame with glass; one sees through it, so only the frame is there, and thin panes."""
    t = .018; x1 = x - lean
    if p.v.level >= 2:                                           # far off a dark sheet
        q = [(x, -hw, z), (x, hw, z), (x1, hw, z + h), (x1, -hw, z + h)]; p.add(q + [(a - .01, b, c) for a, b, c in q], [(0, 1, 2, 3), (7, 6, 5, 4)], 'dark', lod=3); return
    for a, b in (((x, -hw, z), (x1, -hw, z + h)), ((x, hw, z), (x1, hw, z + h)), ((x1, -hw, z + h), (x1, hw, z + h)), ((x, -hw, z + .02), (x, hw, z + .02))): p.tube([a, b], t, 4, 'paint', 1, caps=False)
    if panes == 2: p.tube([(x, 0, z), (x1, 0, z + h)], t * .7, 4, 'paint', 0, caps=False)
    with p.at(plate((x, -hw, z), (x, hw, z), (x1, -hw, z + h), (.5, .5))): p.poly([(-hw, h * .12, 0), (hw, h * .12, 0), (hw, h * .5, 0), (-hw, h * .5, 0)][::1], 'glass', -1)


def tractor(v, k):
    h = v.part('hull'); L = v.level; z = k['deck']; hw = k['hw']; x0 = k['rear']; xc = k['cowl']
    half_gear(v, k['y'], k['front'], k['drive'], k['axles'], k['r'], k['z'], k['track'], holes=k.get('holes', 6), hole_r=k.get('hole_r', .13), tyre_w=k.get('tyre', .17))
    # Frame and tub under the deck, track covers
    h.box(x0 + .05, xc, -k['y'] + k['track'][0] / 2 + .02, k['y'] - k['track'][0] / 2 - .02, .42, z - .06, 'paint', 3, 'z+'); h.box(xc - .1, k['front'][0] + .35, -.30, .30, .45, .72, 'dark', 1, 'x-')
    h.tube([(k['front'][0], -k['front'][1], k['front'][2]), (k['front'][0], k['front'][1], k['front'][2])], .045, 5, 'dark', 0, caps=False)
    dz = z - .045
    h.box(x0, xc + .02, -hw, hw, dz, z, 'paint', 3, 'z-' if L else '')
    for s in h.mirror():
        fx, fy, fr = k['front']; a = fr + .15
        path = [(fx + a * 1.02, fr + .20)] + [(fx + math.cos(math.radians(q)) * a, fr + .04 + math.sin(math.radians(q)) * a) for q in (28, 55, 85, 115)] + k['wing']
        mudguard(h, path, fy - .26, fy + .15, .06, keep=(0, 2, 3, 5, len(path) - 1))
        if L == 0:
            for i in range(int((xc - x0) / .5)): h.box(x0 + .3 + i * .5, x0 + .31 + i * .5, hw - .28, hw, z, z + .006, lod=-1)
            h.box(x0 + .02, xc, hw - .008, hw, dz - .05, dz, lod=0)
    bonnet(h, k['bonnet'], louvres=k.get('louvres', 18)); g = k['grille']; grille(h, *g, bars=k.get('bars', 11), bar=k.get('bar', 'paint'))
    b0 = k['bonnet'][0]; shell(h, [(xc - .05, xc - .07, b0[2] + .10, z - .05, b0[4] + .02, b0[5] + .03), (b0[0], b0[1], b0[2], z - .05, b0[4], b0[5])], lod=3)
    for s in (1, -1): headlamp(h, (k['lamp'][0], s * k['lamp'][1], k['lamp'][2]), .10, stalk=.05, lod=1); h.tube([(k['front'][0] + .3, s * (hw - .02), k['front'][2] * 2 + .16), (k['front'][0] + .3, s * (hw - .02), k['front'][2] * 2 + .62)], .008, 3, 'white', 0)
    bumper(h, k['nose'], k['front'][1] + .02, k['front'][2] + .12, .10, bend=.02)
    with h.at(frame((k['nose'] + .002, 0, k['front'][2] + .12), (1, 0, 0))): number_plate(h, .40, .09)
    windscreen(h, xc - .08, b0[5] + .02, b0[2] + .12, k['screen'], .16)
    if L < 2: sx = k['seats'][0][0] + .05; steering(h, (sx + .42, hw * .375, z + .67), .20, 40)
    # Rows of seats with their side plates, then the lockers for tools and ammunition
    for j, (x, back) in enumerate(k['seats']):
        h.box(x - .22, x + .24, -hw + .10, hw - .10, z, z + .34, 'leather', 2, 'z-'); h.box(x - .30, x - .22, -hw + .06, hw - .06, z, z + back, 'paint', 2, 'z-', top=(x - .38, x - .30, -hw + .08, hw - .08))
        if L == 0:
            h.box(x - .24, x - .21, -hw + .10, hw - .10, z + .34, z + back - .05, 'leather', 0, 'z- x-', top=(x - .31, x - .28, -hw + .10, hw - .10))
            for s in h.mirror(): h.prism([(x - .36, z), (x + .10, z), (x + .04, z + back * .55), (x - .12, z + back * .92), (x - .38, z + back)], hw - .05, hw - .025, 'y', lod=0); h.box(x + .30, x + .52, hw - .02, hw + .10, z - .30, z - .27, 'steel', 0)
        n = 2 if j == 0 else 3
        for i in range(n): y = (i - (n - 1) / 2) * (hw * 1.5 / n) * -1; v.place('seat_driver' if j == 0 and i == 0 else f'seat_{j * 3 + i + 1}', (x + .05, y, z + .34))
    for x1, x2, top in k['lockers']:
        h.box(x1, x2, -hw + .04, hw - .04, z, z + top, 'paint', 3, 'z-')
        if L == 0:
            for s in h.mirror():
                with h.at(frame(((x1 + x2) / 2, hw - .04, z + top / 2), (0, 1, 0))): h.rect((x2 - x1) * .46, top * .82, -(x2 - x1) * .25); h.rect((x2 - x1) * .46, top * .82, (x2 - x1) * .25); h.box(-.04, .04, top * .1, top * .16, 0, .02, 'steel', -1, 'z-')
            with h.at(frame(((x1 + x2) / 2, 0, z + top), (0, 0, 1), up)): h.rect(hw * 1.8, (x2 - x1) * .9); h.line([(0, -(x2 - x1) * .45), (0, (x2 - x1) * .45)], closed=False)
            h.tube([(x1 + .06, -hw + .1, z + top), (x1 + .06, -hw + .1, z + top + .12), (x2 - .06, -hw + .1, z + top + .12), (x2 - .06, -hw + .1, z + top)], .012, 4, 'paint', 0); h.tube([(x1 + .06, hw - .1, z + top), (x1 + .06, hw - .1, z + top + .12), (x2 - .06, hw - .1, z + top + .12), (x2 - .06, hw - .1, z + top)], .012, 4, 'paint', 0)
    if k.get('hood'):                                            # the folded hood behind the last seat
        x, l, zz = k['hood']; h.tube([(x, -hw + .06, zz), (x, hw - .06, zz)], .11, v.seg(7), 'canvas', 2)
        for y in (-.5, .5): h.tube([(x, y - .02, zz), (x, y + .02, zz)], .113, 14, 'leather', -1)
    with h.at(T(x0 - .05, 0, .62)): tow_hook(h)
    with h.at(frame((x0 - .004, -hw + .28, z - .20), (-1, 0, 0))): number_plate(h, .30, .15)
    if L < 2:
        muffler(h, (xc - .3, -hw + .12, z - .16), (xc - 1.1, -hw + .12, z - .16), .06, 2, lod=0, n=6); h.box(x0 + .02, x0 + .05, -hw * .8, hw * .8, z - .32, z - .05, 'paint', 0)
        for s in h.mirror():
            with h.at(frame((xc - .55, hw - .10, z), (0, 0, 1), (0, 1, 0))): shovel(h) if s > 0 and k.get('tools', True) else None
    v.place('hitch', (x0 - .12, 0, .62), (-1, 0, 0)); v.place('exhaust', (xc - 1.15, -hw + .08, z - .18), (-1, -.4, 0))


def tow_hook(p): p.box(-.04, .10, -.06, .06, -.06, .06, 'steel', 1); p.tube([(-.04, 0, 0), (-.12, 0, .04), (-.12, 0, -.05), (-.05, 0, -.05)], .022, 4, 'steel', 0)


KZ10 = dict(y=.76, front=(1.895, .74, .415), drive=(.80, .47, .285), axles=[(.14, 'o'), (-.21, 'i'), (-.575, 'o'), (-.93, 'i'), (-1.30, 'o'), (-1.70, 'i', .06)], r=.30, z=.345, track=(.24, .14, .042), holes=5, hole_r=.17,
    deck=.91, hw=.93, rear=-2.15, cowl=.92, wing=[(1.42, .86), (1.20, .66)], bonnet=[(.92, .90, .44, .84, 1.13, 1.30), (1.6, 1.58, .37, .84, 1.08, 1.22), (2.18, 2.10, .30, .74, .98, 1.12)], grille=(2.185, 2.125, .25, .22, .76, 1.02), bars=9,
    lamp=(2.16, .47, 1.02), nose=2.36, screen=.40, seats=[(.14, .52), (-.72, .52)], lockers=[(-1.55, -1.12, .40)], hood=(-1.88, 0, 1.02), louvres=20, tyre=.15)
KZ11 = dict(y=.80, front=(2.20, .80, .44), drive=(1.02, .54, .32), axles=[(.42, 'i'), (.03, 'o'), (-.34, 'i'), (-.72, 'o'), (-1.09, 'i'), (-1.47, 'o'), (-1.94, 'i', .08)], r=.32, z=.365, track=(.28, .14, .045), holes=8, hole_r=.12,
    deck=1.02, hw=1.0, rear=-2.62, cowl=1.06, wing=[(1.66, .94), (1.40, .70)], bonnet=[(1.06, 1.04, .50, .94, 1.36, 1.56), (1.9, 1.88, .40, .94, 1.30, 1.48), (2.58, 2.48, .30, .80, 1.18, 1.36)], grille=(2.585, 2.50, .26, .23, .82, 1.24), bars=11,
    lamp=(2.50, .52, 1.12), nose=2.77, screen=.46, seats=[(.36, .62), (-1.62, .60)], lockers=[(-1.25, -.10, .58)], hood=(-2.12, 0, 1.56))
KZ7 = dict(y=.92, front=(2.78, .98, .51), drive=(1.246, .62, .40), axles=[(.42, 'o'), (-.05, 'i'), (-.50, 'o'), (-.95, 'i'), (-1.40, 'o'), (-1.85, 'i'), (-2.42, 'o', .10)], r=.40, z=.445, track=(.36, .17, .05), holes=6, hole_r=.15,
    deck=1.30, hw=1.17, rear=-3.34, cowl=1.36, wing=[(2.16, 1.12), (1.86, .82)], bonnet=[(1.36, 1.34, .56, 1.0, 1.58, 1.84), (2.2, 2.18, .48, 1.0, 1.54, 1.78), (3.04, 2.96, .40, .84, 1.46, 1.68)], grille=(3.05, 2.975, .35, .33, .90, 1.52), bars=13,
    lamp=(3.06, .62, 1.12), nose=3.40, screen=.56, seats=[(.74, .62), (-.16, .62), (-1.10, .62)], lockers=[(-3.26, -1.55, .62)], hood=(-1.72, 0, 2.04), tyre=.20)


def spw(v, kind='1'):
    """The armoured carrier: open on top, sides kinked at the middle, a machine gun in front and one behind. kind '10': the platoon leader's with the 3.7 cm Pak and its shield in front; '3': wireless, with a frame aerial over the room."""
    h = v.part('hull'); L = v.level
    half_gear(v, .80, (2.34, .80, .44), (1.143, .55, .32), [(.52, 'i'), (.13, 'o'), (-.24, 'i'), (-.62, 'o'), (-.99, 'i'), (-1.37, 'o'), (-1.84, 'i', .08)], .32, .365, (.28, .14, .045), holes=8, tyre_w=.18)
    kx = 1.35
    ST = [(-2.88, [(.52, 1.40), (.55, 1.34), (.50, 1.28)]), (-2.50, [(.62, 1.76), (.94, kx), (.74, .86)]), (-.25, [(.65, 1.76), (.97, kx), (.74, .86)]), (.49, [(.66, 1.76), (.98, kx), (.74, .86)]), (.66, [(.68, 1.56), (.98, 1.30), (.74, .86)]), (1.40, [(.56, 1.47), (.80, 1.20), (.60, .80)]), (2.45, [(.42, 1.36), (.54, 1.10), (.42, .72)]), (2.74, [(.38, .96), (.44, .92), (.38, .74)])]
    if L >= 2: ST = [ST[i] for i in ((0, 1, 3, 4, 6, 7) if L == 2 else (0, 1, 4, 7))]
    faceted(h, ST, open_=(1,) if L == 0 else ()); h.box(-2.5, 1.2, -.62, .62, .42, .88, 'paint', 2, 'z+')
    for s in h.mirror():
        h.box(-2.42, 1.10, .66, 1.05, .86, .90, 'paint', 2) if L else guard_flat(h, [(1.42, .62), (1.24, .90), (-2.36, .90), (-2.54, .60)], .62, 1.05)
        guard_flat(h, [(2.80, 1.04), (2.68, 1.10), (1.98, 1.10), (1.72, .68)], .50, 1.0) if L < 3 else None
    # The open room: a dark floor inside a rim, benches, and the gunner's shieldless mount
    with h.at(frame((0, 0, 1.76), (0, 0, 1), up)):
        rim = [(-.62, -2.50), (.62, -2.50), (.65, -.25), (-.65, -.25)]
        if L == 0:
            room(h, [(x, y) for x, y in rim], .80)
        else: h.poly([(x, y, .001) for x, y in rim], 'dark', 3)
    if L < 2:
        for s in h.mirror():
            h.box(-2.35, -.35, .26, .58, 1.16, 1.22, 'leather', 0); h.box(-2.40, -.30, .565, .60, 1.26, 1.60, 'boards', 0)
            for x in (-.05, -.85, -1.65):
                with on(h, (.49, .98, kx), (-2.50, .94, kx), (.49, .66, 1.76), ((.49 - x) / 2.99, .55)): visor(h, .20, .10, .03)
            with on(h, (.49, .98, kx), (-2.50, .94, kx), (.49, .66, 1.76), (.585, .5)): h.cross(.28)
            for i in range(3): h.box(.44 - i * .56 - .50, .44 - i * .56, .82, 1.0, .92, 1.16, lod=1, skip='z- y-', top=(.44 - i * .56 - .50, .44 - i * .56, .82, .98))
            with on(h, (-1.45, .80, .95), (-2.40, .78, .95), (-1.45, .94, kx), (.5, .6)): bar(h, .8, .012); shovel(h)
            with on(h, (1.40, .80, 1.20), (.66, .98, 1.30), (1.40, .56, 1.47), (.5, .5)): hatch(h, .44, .18, .012, .02, 'up', handle=False)
        for s in (1, -1): headlamp(h, (2.62, s * .62, 1.22), .095, stalk=.05, lod=1); h.tube([(2.5, s * .97, 1.10), (2.5, s * .97, 1.55)], .008, 3, 'white', 0)
        with on(h, (.66, -.68, 1.56), (.66, .68, 1.56), (.49, -.66, 1.76), (.5, .5)):
            for x in (.30, -.30):
                with h.at(T(x, 0, 0)): visor(h, .30, .12, .035)
        with on(h, (2.45, -.42, 1.36), (2.45, .42, 1.36), (1.40, -.56, 1.47), (.5, .4)): hatch(h, .60, .60, .014, .04, 'up'); h.line([(0, -.3), (0, .3)], z=.016, closed=False)
        with on(h, (2.74, -.38, .96), (2.74, .38, .96), (2.45, -.42, 1.36), (.5, .5)): h.row((-.34, -.2), (-.38, .2), 5, r=.009); h.row((.34, -.2), (.38, .2), 5, r=.009); h.cross(.22)
        with on(h, (-2.88, .52, 1.40), (-2.88, -.52, 1.40), (-2.50, .62, 1.76), (.5, .5)): h.line([(0, -.24), (0, .24)], .012, closed=False)
        with on(h, (-2.50, .74, .86), (-2.50, -.74, .86), (-2.88, .50, 1.28), (.5, .5)): hatch(h, 1.0, .46, .016, .03, 'left', handle=False); h.line([(0, -.23), (0, .23)], .012, closed=False, z=.018)
        bumper(h, 2.90, .62, .62, .09, bend=.02); h.box(2.6, 2.9, -.30, .30, .56, .66, 'dark', 0)
        with h.at(T(-2.62, 0, .62)): tow_hook(h)
        antenna(v, 'antenna', (.30, -.80, 1.60), 1.8)
    if kind == '10': pak(v, .12, 1.76)
    else:
        g = v.part('gun', (.36, 0, 1.92), 'hull'); g.box(.02, .42, -.03, .03, 1.89, 1.96, 'steel', 1); g.tube([(.42, 0, 1.93), (.92, 0, 1.93)], .018, 5 if L == 0 else 3, 'steel', 2); g.tube([(.92, 0, 1.93), (1.04, 0, 1.93)], .010, 4, 'steel', 0); h.tube([(.36, 0, 1.74), (.36, 0, 1.90)], .02, 5, 'steel', 0)
    g2 = v.part('gun_2', (-2.44, 0, 1.92), 'hull'); g2.box(-2.50, -2.10, -.03, .03, 1.96, 2.03, 'steel', 1); g2.tube([(-2.50, 0, 2.0), (-3.0, 0, 2.05)], .018, 5 if L == 0 else 3, 'steel', 2); h.tube([(-2.44, 0, 1.74), (-2.44, 0, 1.98)], .02, 5, 'steel', 0)
    v.place('muzzle', (1.06, 0, 1.93), (1, 0, 0), 'gun') if kind != '10' else None; v.place('muzzle_mg', (-3.02, 0, 2.05), (-1, 0, 0), 'gun_2'); v.place('seat_driver', (.20, .34, 1.20)); v.place('seat_1', (.20, -.34, 1.20)); v.place('exhaust', (1.0, -.95, .7), (0, -1, 0)); v.place('hitch', (-2.75, 0, .62), (-1, 0, 0)); v.place('smoke', (1.9, 0, 1.4), (0, 0, 1))
    for i in range(8): s = 1 if i < 4 else -1; v.place(f'seat_{i + 2}', (-.70 - (i % 4) * .50, s * .45, 1.22), (0, -s, 0))
    if kind == '3' and L < 3: frame_aerial(h, [(-2.40, .60), (-2.40, -.60), (.10, -.64), (.10, .64)], 2.36, [(-2.38, .60), (-1.1, .63), (.05, .64)], 1.76)


def pak(v, x, z0):
    """The 3.7 cm Pak 36 on a post at the front of the open room, behind its cut-down shield."""
    h = v.part('hull'); L = v.level; gz = z0 + .28; t = v.part('turret', (x, 0, z0), 'hull', arc=[-20, 20]); g = v.part('gun', (x, 0, gz), 'turret', arc=[-5, 20]); b = v.part('barrel', (x + .3, 0, gz), 'gun', recoil=.3)
    q = [(.24, .62, -.10), (.24, -.62, -.10), (.14, -.60, .44), (.14, .60, .44)]; s = lambda d: [(x + a + d, y, z0 + c) for a, y, c in q]
    t.poly(s(.012)[::-1], 'paint', 3); t.poly(s(0), 'paint', 3)
    if L < 2:
        t.poly([(x + .10, .20, z0 - .06), (x + .18, .20, z0 + .20), (x - .06, .18, z0 + .20), (x - .10, .18, z0 - .06)], 'paint', 0); t.box(x - .10, x + .10, -.10, .10, z0 - .30, gz - .08, 'paint', 1)
        g.box(x - .28, x + .02, -.07, .07, gz - .07, gz + .07, 'steel', 1); g.box(x - .10, x + .70, -.055, .055, gz - .11, gz - .035, lod=1)
    b.lathe([(-.10, .045), (.62, .040), (.64, .032), (1.20, .026), (1.21, .034), (1.29, .034), (1.29, .019), (1.26, 0)] if L == 0 else [(-.1, .045), (1.29, .03), (1.29, 0)], v.seg(8), (x + .1, 0, gz), 'x', 'steel', 3)
    v.place('muzzle', (x + 1.41, 0, gz), (1, 0, 0), 'barrel')


def frame_aerial(h, corners, z, feet, zf):
    """The tube aerial of the wireless vehicles, on posts over the open room."""
    L = h.v.level; n = 5 if L == 0 else 3
    h.tube([(x, y, z) for x, y in corners], .020, n, 'paint', 2, closed=True)
    for s in (1, -1):
        for x, y in feet: h.tube([(x, s * y, zf), (x, s * y, z)], .013, n, 'paint', 1, caps=False)
    if L == 0:
        for q in (.33, .67): h.tube([(corners[0][0] + (corners[2][0] - corners[0][0]) * q, .61, z), (corners[0][0] + (corners[2][0] - corners[0][0]) * q, -.61, z)], .012, 4, 'paint', 0, caps=False)


# Sd.Kfz. 250/1 Ausf. A, 1941: 4.56 by 1.945 by 1.66 m, half a squad (Wikipedia, Sd.Kfz. 250). Places measured on a side view (tank-afv.com) scaled to 4.56 m; tracks 240 mm from memory.
def light(v, kind='1'):
    h = v.part('hull'); L = v.level; Y = .80
    half_gear(v, Y, (1.736, .80, .385), (.533, .436, .25), [(-.015, 'i'), (-.42, 'o'), (-.76, 'i'), (-1.107, 'o'), (-1.50, 'i', .075)], .24, .335, (.24, .13, .040), holes=6, tyre_w=.16)
    ST = [(-2.08, [(.44, 1.06), (.46, 1.00), (.42, .62)]), (-1.80, [(.50, 1.53), (.80, 1.10), (.66, .60)]), (-1.20, [(.54, 1.53), (.95, 1.12), (.68, .78)]), (.02, [(.56, 1.53), (.95, 1.15), (.68, .78)]), (.23, [(.56, 1.48), (.92, 1.13), (.66, .78)]), (.36, [(.54, 1.30), (.88, 1.08), (.64, .76)]), (1.15, [(.46, 1.24), (.68, 1.00), (.52, .70)]), (1.94, [(.36, 1.12), (.46, .92), (.38, .62)]), (2.16, [(.32, .78), (.37, .74), (.33, .60)])]
    if L >= 2: ST = [ST[i] for i in ((0, 1, 4, 5, 7, 8) if L == 2 else (0, 1, 5, 8))]
    faceted(h, ST, open_=(1, 2) if L == 0 else ()); h.box(-1.8, 1.0, -.60, .60, .42, .80, 'paint', 2, 'z+')
    for s in h.mirror():
        if L: h.box(-1.80, .60, .62, .96, .80, .84, 'paint', 2)
        else: guard_flat(h, [(.86, .62), (.66, .84), (-1.78, .84), (-1.98, .60)], .60, .965)
        guard_flat(h, [(2.16, .92), (2.02, 1.00), (1.46, 1.00), (1.16, .66)], .44, .96) if L < 3 else None
    with h.at(frame((0, 0, 1.53), (0, 0, 1), up)):
        rim = [(-.50, -1.78), (.50, -1.78), (.54, -1.20), (.56, 0), (-.56, 0), (-.54, -1.20)]
        if L == 0: room(h, rim, .72)
        else: h.poly([(x, y, .001) for x, y in rim], 'dark', 3)
    if L < 2:
        for s in h.mirror():
            h.box(-1.55, -.40, .22, .50, 1.02, 1.08, 'leather', 0)
            h.box(-1.55, -.05, .74, .93, .84, 1.06, lod=1, skip='z- y-', top=(-1.55, -.05, .74, .92))
            for x in (.18, .55):
                with on(h, (.02, .95, 1.15), (-1.20, .95, 1.12), (.02, .56, 1.53), (x, .5)): visor(h, .20, .10, .03) if x < .5 else h.cross(.26)
            with on(h, (-1.20, .95, 1.12), (-1.80, .80, 1.10), (-1.20, .54, 1.53), (.5, .5)): h.row((-.22, -.2), (.22, -.2), 5, r=.009)
            with on(h, (1.15, .68, 1.00), (.36, .88, 1.08), (1.15, .46, 1.24), (.5, .5)): hatch(h, .40, .16, .012, .02, 'up', handle=False)
        for s in (1, -1): headlamp(h, (2.0, s * .60, 1.10), .085, stalk=.05, lod=1); h.tube([(1.98, s * .94, 1.0), (1.98, s * .94, 1.42)], .008, 3, 'white', 0)
        with on(h, (.36, -.54, 1.30), (.36, .54, 1.30), (.23, -.56, 1.48), (.5, .5)):
            for x in (.27, -.27):
                with h.at(T(x, 0, 0)): visor(h, .28, .11, .035)
        with on(h, (1.94, -.36, 1.12), (1.94, .36, 1.12), (1.15, -.46, 1.24), (.5, .5)): hatch(h, .52, .56, .014, .04, 'up'); h.line([(0, -.28), (0, .28)], z=.016, closed=False)
        with on(h, (2.16, -.32, .78), (2.16, .32, .78), (1.94, -.36, 1.12), (.5, .5)): h.row((-.28, -.16), (-.31, .16), 4, r=.009); h.row((.28, -.16), (.31, .16), 4, r=.009); h.cross(.18)
        with on(h, (-2.08, .44, 1.06), (-2.08, -.44, 1.06), (-1.80, .50, 1.53), (.5, .5)): h.rect(.74, .42); h.box(.24, .34, -.02, .02, 0, .03, 'steel', 0, 'z-')
        with on(h, (-2.08, .42, .62), (-2.08, -.42, .62), (-2.08, .46, 1.00), (.5, .5)): h.rect(.74, .36); h.cross(.18)
        bumper(h, 2.24, .52, .56, .08, bend=.02); h.box(2.0, 2.24, -.28, .28, .50, .60, 'dark', 0)
        with h.at(T(-2.10, 0, .55)): tow_hook(h)
        antenna(v, 'antenna', (.12, -.76, 1.32), 1.8)
        with h.at(frame((-1.42, .73, 1.32), (0, .72, .69), up)): stowroll(h)
    if kind == '10': pak(v, -.10, 1.53)
    else:
        g = v.part('gun', (.10, 0, 1.68), 'hull'); g.box(-.24, .16, -.03, .03, 1.66, 1.73, 'steel', 1); g.tube([(.16, 0, 1.70), (.66, 0, 1.70)], .018, 5 if L == 0 else 3, 'steel', 2); g.tube([(.66, 0, 1.70), (.78, 0, 1.70)], .010, 4, 'steel', 0); h.tube([(.10, 0, 1.50), (.10, 0, 1.67)], .02, 5, 'steel', 0)
        if L < 3:                                                # its small bent shield
            for s in h.mirror(): h.poly([(.30, .05, 1.52), (.20, .40, 1.52), (.14, .36, 1.88), (.24, .05, 1.88)], 'paint', 2); h.poly([(.292, .05, 1.52), (.232, .05, 1.88), (.132, .36, 1.88), (.192, .40, 1.52)], 'paint', 2)
        v.place('muzzle', (.80, 0, 1.70), (1, 0, 0), 'gun')
    if kind == '3' and L < 3: frame_aerial(h, [(-1.74, .50), (-1.74, -.50), (-.10, -.54), (-.10, .54)], 2.05, [(-1.72, .50), (-.12, .54)], 1.53)
    for i in range(4): s = 1 if i < 2 else -1; v.place(f'seat_{i + 2}', (-.70 - (i % 2) * .55, s * .36, 1.08), (0, -s, 0))
    v.place('seat_driver', (.0, .28, 1.05)); v.place('seat_1', (.0, -.28, 1.05)); v.place('exhaust', (.8, -.9, .6), (0, -1, 0)); v.place('hitch', (-2.15, 0, .55), (-1, 0, 0)); v.place('smoke', (1.4, 0, 1.2), (0, 0, 1))


def stowroll(h):
    """A rolled canvas strapped on."""
    h.tube([(0, -.28, .07), (0, .28, .07)], .07, 7, 'canvas', 0)


def guard_flat(p, pts, y0, y1):
    from armoured_cars import guard
    guard(p, pts, y0, y1)


def room(p, rim, floor_z):
    """An open well under a rim given in the frame in force (z up): walls going down to the height floor_z above the ground, and a floor."""
    top = p.m.translation.z; d = floor_z - top; n = len(rim)
    v = [(x, y, 0) for x, y in rim] + [(x * .97, y, d) for x, y in rim]
    p.add(v, [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [tuple(range(n, 2 * n))], ['paint'] * n + ['boards'], lod=0)        # facing inwards
    p.line(rim, .03, 'paint', z=.006)


KINDS = {'HalfTrack': (lambda v: tractor(v, KZ11), 'german1939', (3.2, 5.5, .4)), 'SdKfz10': (lambda v: tractor(v, KZ10), 'german1939', (7.4, 2.8, .1)), 'SdKfz7': (lambda v: tractor(v, KZ7), 'german1939', (1.1, 9.3, .7)),
    'SdKfz251_10': (lambda v: spw(v.of('A'), '10'), 'german1939', (3.3, 6.1, .8)), 'SdKfz251_3': (lambda v: spw(v.of('A'), '3'), 'german1939', (8.1, 3.4, .6)), 'SdKfz251_1940': (lambda v: spw(v.of('A')), 'german1939', (2.7, 9.9, .3)),
    'SdKfz250': (lambda v: light(v.of('A')), 'german1940', (4.2, 7.3, .5)), 'SdKfz250.1': (lambda v: light(v.of('A'), '3'), 'german1940', (6.6, 1.2, .9)), 'SdKfz250.2': (lambda v: light(v.of('A'), '10'), 'german1940', (9.2, 8.3, .1)),
    'SdKfz251': (spw, 'german1939', (5.9, 6.4, .2))}

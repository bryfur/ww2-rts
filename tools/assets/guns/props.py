"""What lies and stands about a gun position and a camp: ammunition boxes, cases, baskets, tents, a camouflage net, piled arms.
Sizes: ammunition boxes and rounds after the calibres; the German four-man tent of four Zeltbahnen is 2.0 m square and 1.3 m high (each triangle 2.50 x 2.02 x 2.02 m); the rest is invented."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
import mats, check, random


def stuff(rgb=mats.GREY):
    c, m = stuffs(rgb), mats.mat
    c.update(wicker=lambda: m.wood((.55, .45, .30), 'wicker', 'z'), zelt=lambda: m.camo((.52, .50, .36), [((.36, .40, .28), .36, .55), ((.42, .32, .22), .26, .4)], 'zelt', wear=.05, rough=.9),
             wood=lambda: m.wood((.40, .35, .265), dust=.75, mud=.55), olivecloth=lambda: m.cloth((.44, .43, .31), 'olivecloth', mask=.6), earth=lambda: m.earth(), net=lambda: mats.garnish(), linen=lambda: m.cloth((.70, .67, .58), 'linen'))
    return c


def crate(h, x, y, z, a, l=.80, w=.36, t=.26, mat='wood', lid=True):
    """A nailed box with battens and rope handles."""
    M = at(x, y, z, rz=a)
    h.box(-l / 2, l / 2, -w / 2, w / 2, 0, t, mat, .006, M)
    for q in (-.32, .32): h.box(l * q - .03, l * q + .03, -w / 2 - .014, w / 2 + .014, -.0, t + .014, mat, 0, M)
    if lid: h.box(-l / 2 - .008, l / 2 + .008, -w / 2 - .008, w / 2 + .008, t, t + .018, mat, 0, M)
    for s in (-1, 1): h.sweep([M @ V(q) for q in ((s * l / 2, -.07, t * .66), (s * (l / 2 + .035), -.05, t * .5), (s * (l / 2 + .035), .05, t * .5), (s * l / 2, .07, t * .66))], .010, 'rope', 4)


def round_(h, M, r, l, case=.62, mat='paint2'):
    h.lathe([(0, r * 1.04), (.012, r * 1.04), (.014, r * .98), (l * case, r * .95), (l * case + .01, r * .80)], 10, 'brass', M, caps=(1, 0)); h.lathe([(l * case, r * .80), (l * (case + .18), r * .78), (l * .93, r * .35), (l, 0)], 8, mat, M, caps=(0, 0))


def crates(name, seed, rgb):
    g = Model(name, stuff(rgb)); h = g.part('hull'); r = random.Random(seed)
    if seed == 1:
        for x, y, z, a in ((0, 0, 0, 3), (.02, .41, 0, -2), (-.03, .20, .28, 6), (.95, .1, 0, 84), (.95, .15, .28, 80), (-.75, -.55, 0, 30)): crate(h, x, y, z, a)
    elif seed == 2:                                             # opened: rounds showing in one of them
        for x, y, z, a in ((0, 0, 0, 3), (.05, -.42, 0, 8), (.02, -.40, .28, 2)): crate(h, x, y, z, a)
        crate(h, -.1, .55, 0, -10, .95, .46, .22, lid=False); M = at(-.1, .55, 0, rz=-10); h.box(-.45, .45, -.21, .21, .215, .222, 'shade', 0, M)
        for k in range(4): round_(h, M @ at(-.40, -.15 + .10 * k, .235), .042, .72)
        h.box(-.48, .48, -.02, .02, 0, .44, 'wood', 0, at(-.18, .83, .0, rz=-10, rx=-14))
    else:                                                       # sheet steel boxes, belts and a petrol can
        for x, y, z, a in ((0, 0, 0, 0), (.02, .19, 0, 4), (0, .38, 0, -3), (.0, .10, .24, 2), (.45, .1, 0, 70)): h.box(-.20, .20, -.085, .085, 0, .22, 'paint', .012, at(x, y, z, rz=a)); h.sweep([at(x, y, z, rz=a) @ V(q) for q in ((-.07, 0, .22), (-.06, 0, .26), (.06, 0, .26), (.07, 0, .22))], .008, 'steel', 4)
        h.box(-.17, .17, -.08, .08, 0, .44, 'paint2', .03, at(-.5, .3, 0, rz=20)); h.sweep([at(-.5, .3, .44, rz=20) @ V(q) for q in ((-.12, 0, 0), (-.10, 0, .04), (.10, 0, .04), (.12, 0, 0))], .010, 'paint2', 4)
    return g.build('gun')


def cases():
    """Fired cases thrown in a heap beside a howitzer, and a few of the baskets the rounds came in."""
    g = Model('ShellCases', stuff()); h = g.part('hull'); r = random.Random(4)
    for k in range(16):
        l, q = .155, .056                                       # 105 mm leFH 18: the case is only 155 mm long
        x, y = r.gauss(0, .38), r.gauss(0, .30); z = q if k < 11 else q * 2.6
        if k < 6:
            with h.levels(3): h.box(x - .10, x + .10, y - .08, y + .08, 0, .11, 'brass')
        h.lathe([(0, q * 1.05), (.010, q * 1.05), (.012, q), (l, q), (l, q * .92), (l * .5, q * .9)], 9, 'brass', at(x, y, z, rz=r.uniform(0, 360), ry=r.uniform(-12, 12)), caps=(1, 1))
    for x, y, a in ((.9, .3, 0), (1.05, -.05, 0)): basket(h, x, y, 0, a)
    basket(h, .75, -.5, .13, 40, lying=True)
    with h.levels(3): h.box(.78, 1.18, -.18, .43, 0, .62, 'wicker'); h.box(.62, 1.2, -.62, -.10, 0, .26, 'wicker')
    g.build('gun'); getattr(g, 'collection', {})['thin'] = True              # a heap this small may lose cases far off
    return g


def basket(h, x, y, z, a, lying=False, l=.62):
    M = at(x, y, z, rz=a) @ (Matrix.Identity(4) if lying else at(ry=-90))
    h.lathe([(0, .115), (.02, .125), (l * .5, .13), (l - .02, .125), (l, .12), (l, .10), (l - .05, .10)], 10, 'wicker', M, caps=(1, 0)); h.lathe([(l - .05, .10), (l - .049, 0)], 10, 'shade', M, caps=(0, 0))
    for q in (.06, l * .5, l - .06): h.lathe([(q - .015, .134), (q + .015, .134)], 10, 'wicker', M, caps=(0, 0))


def baskets():
    g = Model('ShellBaskets', stuff()); h = g.part('hull')
    for i in range(3):
        for j in range(4): basket(h, i * .29 - .29 + (j % 2) * .03, j * .28 - .42, 0, 0)
    with h.levels(3):
        for i in range(3): h.box(i * .29 - .40, i * .29 - .15, -.55, .55, 0, .62, 'wicker')
        h.box(.48, 1.34, -.36, .29, 0, .25, 'wicker')
    for j in range(3): basket(h, .62 + .28 * j, -.35 + .03 * j, .13, 90 - 3 * j, True)                 # empty ones, laid down side by side
    return g.build('gun')


def pyramid(name='Tent', mat='zelt'):
    """Four men's shelter quarters buttoned to a pyramid."""
    g = Model(name, stuff()); h = g.part('hull')
    a, t = 1.02, 1.32
    def faces(level):
        v, f = [(0, 0, t)], []
        m = (4, 3, 2, 1)[level]
        ring = lambda k: [(p[0] * k * (1 - (.05 if level < 2 and 0 < k < 1 else 0)), p[1] * k * (1 - (.05 if level < 2 and 0 < k < 1 else 0)), t * (1 - k)) for p in ((a, a), (0, a * .97), (-a, a), (-a * .97, 0), (-a, -a), (0, -a * .97), (a, -a), (a * .97, 0))]
        for i in range(1, m + 1): v += ring(i / m)
        for k in range(8): f.append((0, 1 + k, 1 + (k + 1) % 8))
        for i in range(m - 1):
            for k in range(8): p, q = 1 + 8 * i, 9 + 8 * i; f.append((p + k, q + k, q + (k + 1) % 8, p + (k + 1) % 8))
        return v, f
    h.item(faces, mat, None, False)
    h.sheet([(a * .985, -.30, .03), (a * .985, .34, .03), (a * .36, .03, .86)], [(0, 1, 2)], .004, 'shade')
    h.sheet([(a * 1.0, .30, .02), (a * 1.32, .62, .02), (a * .40, .06, .84)], [(0, 1, 2)], .012, mat)             # flap turned back
    h.tube((0, 0, t - .02), (0, 0, t + .07), .014, 'wood', n=5)
    for x, y in ((a, a), (-a, a), (-a, -a), (a, -a), (0, a), (0, -a), (-a, 0)): h.tube((x * 1.03, y * 1.03, .10), (x * 1.0, y * 1.0, 0), .012, 'wood', n=4)
    return g.build('small')


def ridge(name='TentPolish', mat='olivecloth', l=4.6, w=2.3, t=2.35, wall=.75):
    """A larger wall tent for staffs, dressing stations and stores."""
    g = Model(name, stuff(mats.POLISH)); h = g.part('hull')
    def cover(level):
        n = (6, 4, 2, 2)[level]
        v, f = [], []
        for i in range(n):
            x = l * (i / (n - 1) - .5); sag = (.09 if level < 2 else 0) * sin(pi * i / (n - 1))
            v += [(x, w / 2 + .03, .02), (x, w / 2, wall), (x, w / 2 + .22, wall - .08), (x, w * .24, (t + wall) / 2 - .06 - sag * .5), (x, 0, t - sag), (x, -w * .24, (t + wall) / 2 - .06 - sag * .5), (x, -w / 2 - .22, wall - .08), (x, -w / 2, wall), (x, -w / 2 - .03, .02)]
        for i in range(n - 1):
            for k in range(8): p, q = i * 9 + k, (i + 1) * 9 + k; f.append((p + 1, q + 1, q, p))
        ends = [0, 1, 3, 4, 5, 7, 8]
        f += [[k for k in ends][::-1], [(n - 1) * 9 + k for k in ends]]
        return v, f
    h.item(cover, mat, None, False)
    x = l / 2 + .008
    h.prism([(-.42, .03), (.42, .03), (.30, 1.5), (0, 1.95), (-.30, 1.5)], x - .004, x, 'shade', 'x')
    h.sheet([(x + .01, .42, .03), (x + .30, .80, .03), (x + .02, .08, 1.92)], [(0, 1, 2)], .015, mat); h.sheet([(x + .30, -.80, .03), (x + .01, -.42, .03), (x + .02, -.08, 1.92)], [(0, 1, 2)], .015, mat)
    for s in (-1, 1):
        h.tube((s * (l / 2 + .03), 0, 0), (s * (l / 2 + .03), 0, t + .10), .028, 'wood', n=6); h.sweep([(s * (l / 2 + .03), 0, t + .02), (s * (l / 2 + 1.35), 0, .05)], .008, 'rope', 3); h.tube((s * (l / 2 + 1.33), 0, .14), (s * (l / 2 + 1.37), 0, 0), .016, 'wood', n=4)
        for k in range(4):
            q = l * (k / 3 - .5) * .92
            h.sweep([(q, s * (w / 2 + .21), wall - .07), (q, s * (w / 2 + .95), .05)], .007, 'rope', 3); h.tube((q, s * (w / 2 + .93), .13), (q, s * (w / 2 + .97), 0), .015, 'wood', n=4)
    return g.build('gun')


def net():
    """A garnished net on poles over a gun: the sides come down to pegs. Room for a light howitzer: 7.6 by 7 m, 2.5 m high in the middle."""
    g = Model('CamoNet', stuff()); h = g.part('hull'); r = random.Random(12)
    poles = [(1.6, 1.7, 2.35), (1.6, -1.7, 2.35), (-1.7, 1.6, 2.45), (-1.7, -1.6, 2.4), (0, 0, 2.65)]
    X, Y = 3.8, 3.5
    jit = [[r.uniform(-1, 1) for _ in range(20)] for _ in range(20)]
    def height(x, y):
        z = 0
        for a, b, c in poles: z = max(z, c - .20 * math.hypot(x - a, y - b) ** 1.2)
        e = min(1, (1 - max(abs(x) / X, abs(y) / Y)) / .38)
        return max(.03, z * max(0, e) ** .55)
    def cover(level):
        n = (15, 9, 5, 5)[level]
        v = []
        for i in range(n):
            for j in range(n):
                x, y = X * (2 * i / (n - 1) - 1), Y * (2 * j / (n - 1) - 1)
                k = .09 if level < 2 and 0 < i < n - 1 and 0 < j < n - 1 else 0
                v.append((x + k * jit[i][j], y + k * jit[j][i], height(x, y) + k * jit[(i * 3) % 19][j]))
        f = [(i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1) for i in range(n - 1) for j in range(n - 1)]
        m = len(v)
        return v + [(x, y, z - .012) for x, y, z in v], f + [tuple(m + q for q in c[::-1]) for c in f]
    h.item(cover, 'net', None, True)
    for a, b, c in poles: h.tube((a, b, 0), (a, b, c + .03), .03, 'oldwood', n=6)
    for x, y in ((X, Y), (X, 0), (X, -Y), (0, Y), (0, -Y), (-X, Y), (-X, 0), (-X, -Y)): h.tube((x * 1.02, y * 1.02, .16), (x * 1.0, y * 1.0, 0), .018, 'wood', n=4)
    r = g.build('gun'); getattr(g, 'collection', {})['net'] = True               # seen from both sides, and through: no check for the backs of faces
    return r


def bomb250():
    """A 250 kg bomb of the usual German shape (SC 250: body .37 across, about 1.64 m long), nose forward; no lettering."""
    g = Model('Bomb', stuff()); h = g.part('hull')
    h.lathe([(-.82, .02), (-.80, .055), (-.40, .160), (-.28, .184), (.30, .184), (.48, .176), (.62, .145), (.73, .095), (.80, .045), (.82, 0)], 14, 'paint2')
    for k in range(4):
        T = at(0, 0, 0, rx=45 + 90 * k); h.sheet([T @ V(q) for q in ((-.80, .05, 0), (-.42, .15, 0), (-.55, .255, 0), (-.82, .255, 0))], [(0, 1, 2, 3)], .006, 'paint2')
        a, b = [at(0, 0, 0, rx=45 + 90 * (k + j)) for j in (0, 1)]; h.tube(a @ V((-.70, .25, 0)), b @ V((-.70, .25, 0)), .010, 'steel', n=5)
    h.lathe([(-.02, .187), (.02, .187)], 14, 'steel'); h.box(-.05, .05, -.012, .012, .18, .225, 'steel', .005)
    return g.build('gun')


def arms():
    """Piled arms: four rifles 1.10 m long leaning together, a helmet's height of nothing else. The rifle's outline fits the German, Polish and Soviet ones."""
    g = Model('ArmsStack', stuff()); h = g.part('hull')
    for k in range(4):
        t = tau * k / 4 + .3; a, b = V((cos(t) * .36, sin(t) * .36, .0)), V((-cos(t) * .045, -sin(t) * .045, 1.04)); M = look(a, b) @ at(0, 0, 0, rx=0)
        h.hexa([(0, -.021, -.055), (.34, -.021, -.018), (.34, .021, -.018), (0, .021, -.055)], [(0, -.021, .065), (.34, -.021, .028), (.34, .021, .028), (0, .021, .065)], 'wood', .004, M)
        h.beam(M @ V((.33, 0, .003)), M @ V((.95, 0, .012)), .036, .044, 'wood', .026, .030); h.lathe([(.40, .013), (1.10, .0085)], 7, 'steel', M @ at(0, 0, .030))
        h.box(.34, .52, -.016, .016, .020, .048, 'steel', .003, M); h.tube(M @ V((.40, 0, .035)), M @ V((.40, -.065, .020)), .007, 'steel', n=5); h.box(.36, .44, -.012, .012, -.055, -.015, 'steel', 0, M); h.box(1.06, 1.075, -.003, .003, .035, .058, 'steel', 0, M)
        for q in (.62, .90): h.box(q, q + .02, -.020, .020, -.014, .040, 'steel', 0, M)
        h.sweep([M @ V(q) for q in ((.10, 0, -.05), (.30, .012, -.085), (.55, .012, -.075), (.70, 0, -.02))], .008, 'leather', 4)
    return g.build('gun')


def household(name='Household_Cart', more=False):
    """What a family took along in September 1939, packed for a ladder wagon: stands on its bed (place `load` of PeasantCart), 2.9 m long, narrow below, wide above. seat_*: where its people sit on top."""
    m = mats.mat; g = Model(name, stuff((.44, .40, .33))); h = g.part('hull'); r = random.Random(9 if more else 4)
    g.materials.update(tick=lambda: m.cloth((.66, .60, .56), 'tick'), red=lambda: m.cloth((.47, .22, .19), 'redcloth'), blue=lambda: m.cloth((.28, .33, .42), 'bluecloth'), chest=lambda: m.wood((.31, .36, .33), 'chest'), dark=lambda: m.wood((.30, .21, .15), 'dark'), pot=lambda: m.steel((.40, .42, .45), 'pot', .5, .1, .2))
    def soft(x0, x1, y0, y1, z0, z1, mat, a=0, sag=.06):        # a feather bed or pillow: a cushion that hangs over
        def draw(level):
            nx, ny = ((6, 5), (4, 4), (3, 3), (2, 2))[level]; v = []
            for i in range(nx + 1):
                for j in range(ny + 1):
                    u, w = 2 * i / nx - 1, 2 * j / ny - 1; k = (max(0, 1 - u * u) * max(0, 1 - w * w)) ** .35; v.append(((x0 + x1) / 2 + u * (x1 - x0) / 2, (y0 + y1) / 2 + w * (y1 - y0) / 2, z0 + (z1 - z0) * (.35 + .65 * k) - sag * w * w + (r_[(i * 7 + j) % 16] if level < 2 else 0)))
            n = len(v); v += [(x, y, z - (z1 - z0) * .35 - .02) for x, y, z in v]; c = lambda i, j: i * (ny + 1) + j
            f = [(c(i, j), c(i + 1, j), c(i + 1, j + 1), c(i, j + 1)) for i in range(nx) for j in range(ny)]; f += [tuple(n + q for q in p[::-1]) for p in f]
            rim = [c(i, 0) for i in range(nx)] + [c(nx, j) for j in range(ny)] + [c(i, ny) for i in range(nx, 0, -1)] + [c(0, j) for j in range(ny, 0, -1)]
            return v, f + [(rim[q], rim[q - 1], n + rim[q - 1], n + rim[q]) for q in range(len(rim))]
        r_ = [r.uniform(-.015, .015) for _ in range(16)]; h.item(draw, mat, at(0, 0, 0, rz=a), True)
    def bundle(x, y, z, q, mat):                                # goods tied up in a sheet, its four corners knotted on top
        h.lathe([(0, q * .55), (q * .25, q * .95), (q * .75, q), (q * 1.25, q * .62), (q * 1.45, q * .18), (q * 1.52, .0)], 9, mat, at(x, y, z, ry=-90))
        for k in range(4): a = tau * k / 4 + .6; h.beam((x, y, z + q * 1.42), (x + q * .42 * cos(a), y + q * .42 * sin(a), z + q * 1.62), q * .28, q * .10, mat, q * .05, q * .03)
    # below: chest, box, sacks; above: bedding; on top and between: what was grabbed last
    h.box(-1.32, -.42, -.30, .30, .0, .46, 'chest', .02); h.box(-1.34, -.40, -.32, .32, .46, .52, 'chest', .02)
    for x in (-1.15, -.60): h.box(x - .03, x + .03, -.33, .33, .0, .535, 'steel')
    h.box(-.36, .22, -.32, .26, .0, .40, 'wood', .012); h.lathe([(0, .10), (.05, .17), (.52, .18), (.62, .07)], 8, 'canvas', at(.44, -.12, .0, ry=-90)); h.lathe([(0, .10), (.05, .16), (.46, .17), (.55, .07)], 8, 'canvas', at(.44, .20, .0, ry=-86))
    soft(-1.30, .30, -.62, .62, .50, .84, 'linen'); soft(-1.18, -.10, -.56, .50, .74, 1.02, 'red' if more else 'tick', 4); soft(-1.22, -.72, -.44, .10, .96, 1.18, 'linen', -8, .02)
    bundle(.62, .28, .56, .27, 'blue'); bundle(.50, -.34, .54, .24, 'linen')
    if more: bundle(-.35, .28, .90, .22, 'tick')
    with h.levels(3): h.box(-1.32, .28, -.34, .34, 0, .62, 'chest'); h.box(-1.30, .30, -.60, .60, .60, .98, 'linen', top=(.12, .12, .2, .2)); h.box(.34, .90, -.55, .55, 0, .92, 'blue', top=(.1, .1, .1, .1)); h.box(-.24, .26, -.40, .02, 1.38, 1.84, 'dark')
    # a chair with its legs in the air
    C = at(.02, -.18, 1.40, rz=24, rx=172)
    h.box(-.21, .21, -.20, .20, 0, .035, 'dark', .008, C)
    for x in (-.18, .18):
        for y in (-.17, .17): h.beam(C @ V((x, y, 0)), C @ V((x * 1.08, y * 1.08, -.43)), .034, .034, 'dark')
    for y in (-.17, .17): h.beam(C @ V((-.19, y, .03)), C @ V((-.25, y, .46)), .034, .030, 'dark')
    for z in (.24, .42): h.beam(C @ V((-.225, -.17, z)), C @ V((-.225, .17, z)), .015, .06, 'dark')
    # a sewing machine on its board, a basket, a pail, a wash tub tied behind
    S = at(1.02, -.06, .40, rz=80); h.box(-.26, .26, -.12, .12, -.40, .0, 'wood', .01, S); h.box(-.22, .22, -.09, .09, 0, .03, 'dark', 0, S); h.box(.10, .16, -.035, .035, .03, .26, 'steel', .008, S); h.box(-.17, .16, -.035, .035, .20, .27, 'steel', .01, S); h.box(-.17, -.11, -.03, .03, .08, .22, 'steel', .006, S); h.handwheel(S @ V((.21, 0, .20)), S.to_3x3() @ V((1, 0, 0)), .07, 'steel', 3, 9, False, .008)
    h.lathe([(0, .13), (.20, .18), (.21, .18), (.20, .165), (.05, .13)], 10, 'wicker', at(1.05, .34, .30, ry=-90), caps=(1, 1)); h.sweep([(1.05, .34 - .17, .50), (1.05, .34 - .13, .66), (1.05, .34, .72), (1.05, .34 + .13, .66), (1.05, .34 + .17, .50)], .012, 'wicker', 5)
    h.lathe([(0, .10), (.24, .14), (.245, .135), (.03, .095)], 10, 'pot', at(-1.46, .24, .36, ry=-90), caps=(1, 1)); h.lathe([(0, .30), (.02, .31), (.20, .36), (.205, .345), (.04, .30)], 12, 'oldwood', at(-1.42, -.05, .36, ry=170), caps=(1, 1))
    for x in (-.95, -.05): h.sweep([(x, -.66, .42), (x, -.60, .86), (x, -.30, 1.05), (x, .20, 1.05), (x, .60, .86), (x, .66, .42)], .011, 'rope', 4)
    g.place('seat_1', (-.55, .34, 1.02), (0, 1, 0), clip='SitSeat'); g.place('seat_2', (-1.05, -.05, 1.12), (-1, 0, 0), clip='SitWait.1'); g.place('seat_3', (-.62, -.38, 1.00), (0, -1, 0), clip='SitSeat')
    return g.build('gun')


ALL = dict(household=(household,), household_1=(lambda: household('Household_Cart.1', True),), bomb=(bomb250,), arms=(arms,), crates=(lambda: crates('Crates', 1, mats.GREY), lambda: crates('Crates.1', 2, mats.GREY), lambda: crates('Crates.2', 3, mats.GREY)), cases=(cases,), baskets=(baskets,), tents=(pyramid, ridge), net=(net,))
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(*ALL[f])

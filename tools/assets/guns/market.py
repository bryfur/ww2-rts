"""Market day and field work in a village, wanted by docs/villages.md: three stalls, what lies beside them, a bench, a harrow. Sizes by eye: a trestle table is 2.4 x 0.9 m and 0.78 m high, an awning clears a man's hat.
Places crew_seller and crew_seller_2 stand behind the table (its front looks along +x)."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs, heap
from props import stuff, crate, basket
import mats, check, random


def wares(**k):
    m = mats.mat; c = stuff((.46, .40, .32))
    c.update(red=lambda: m.cloth((.50, .20, .17), 'redcloth'), blue=lambda: m.cloth((.24, .31, .44), 'bluecloth'), flower=lambda: m.cloth((.60, .52, .36), 'flowercloth'), dark=lambda: m.cloth((.20, .20, .22), 'darkcloth'), white=lambda: m.cloth((.80, .77, .69), 'whitecloth'),
             awning=lambda: m.cloth((.72, .67, .54), 'awning', mask=.5), jute=lambda: m.cloth((.52, .43, .29), 'jute'), potato=lambda: m.earth((.50, .39, .24), 'potato'), cabbage=lambda: m.wood((.40, .52, .27), 'cabbage', 'z'), apple=lambda: m.marking((.62, .22, .13), 'apple', .1), carrot=lambda: m.marking((.72, .36, .11), 'carrot', .15),
             onion=lambda: m.marking((.62, .43, .22), 'onion', .1), clay=lambda: m.marking((.50, .27, .17), 'clay', .1), glaze=lambda: m.marking((.76, .73, .65), 'glaze', .1), brownglaze=lambda: m.marking((.27, .16, .10), 'brownglaze', .1), blueglaze=lambda: m.marking((.22, .30, .47), 'blueglaze', .1), straw_=lambda: m.wood((.62, .52, .30), 'strawbed', 'x'))
    return c


def trestle(h, w=2.4, d=.90, z=.78, wood='oldwoody'):
    """A loose board on two trestles; long along y."""
    for k in range(4): h.box(-d / 2 + k * d / 4 + .006, -d / 2 + (k + 1) * d / 4 - .006, -w / 2, w / 2, z - .035, z, wood)
    for s in (-1, 1):
        y = s * (w / 2 - .32); h.beam((-d / 2 + .05, y, z - .075), (d / 2 - .05, y, z - .075), .07, .07, wood)
        for q in (-1, 1): h.beam((q * (d / 2 - .20), y, z - .09), (q * (d / 2 - .02), y, 0), .05, .05, wood)
        h.beam((-d / 2 + .11, y, .30), (d / 2 - .11, y, .30), .03, .05, wood)


def awning(h, w=2.7, front=1.95, back=2.30, x0=-.75, x1=.95, mat='awning'):
    """Four poles and a sheet that hangs a little between them, a strip down in front."""
    for x, z in ((x0, back), (x1 - .10, front)):
        for s in (-1, 1): h.tube((x, s * w / 2, 0), (x, s * w / 2, z + .05), .024, 'oldwood', n=5)
        h.tube((x, -w / 2 - .06, z), (x, w / 2 + .06, z), .020, 'oldwood', n=5)
    def draw(level):
        nx, ny = ((5, 6), (3, 4), (2, 2), (1, 1))[level]; v = []
        for i in range(nx + 1):
            for j in range(ny + 1): u, q = i / nx, 2 * j / ny - 1; v.append((x0 - .08 + (x1 - x0 + .08) * u, q * (w / 2 + .10), back + .03 + (front - back) * u - .10 * (1 - q * q) * sin(pi * u)))
        k = len(v); v += [(x1 + .02, q * (w / 2 + .10), front - .22 - (.03 if j % 2 and level < 2 else 0)) for j, q in enumerate(2 * j / ny - 1 for j in range(ny + 1))]
        c = lambda i, j: i * (ny + 1) + j; f = [(c(i, j), c(i + 1, j), c(i + 1, j + 1), c(i, j + 1)) for i in range(nx) for j in range(ny)] + [(c(nx, j), k + j, k + j + 1, c(nx, j + 1)) for j in range(ny)]
        n = len(v); return v + [(x - (.004 if i >= k else 0), y, z - (.012 if i < k else 0)) for i, (x, y, z) in enumerate(v)], f + [tuple(n + q for q in p[::-1]) for p in f]
    h.item(draw, mat, Matrix.Identity(4), False)


def bolt_(h, x, y, z, a, mat, l=.75, r=.065):                      # a roll of cloth
    h.lathe([(0, r), (l, r)], 10, mat, at(x, y, z + r, rz=a)); h.lathe([(-.03, .014), (l + .03, .014)], 6, 'wood', at(x, y, z + r, rz=a))


def sack(h, x, y, z, t, r, mat='jute', open_=None, a=0):
    """Standing; open_: its rim rolled down over what is inside."""
    prof = [(0, r * .80), (t * .12, r), (t * .55, r * 1.03), (t * .86, r * .93)] + ([(t, r * .98), (t * 1.02, r * .90), (t * .96, r * .84)] if open_ else [(t * .97, r * .50), (t * 1.02, r * .22), (t * 1.12, r * .34), (t * 1.13, 0)])
    h.lathe(prof, 10, mat, at(x, y, z, ry=-90, rx=a), caps=(1, 0))
    if open_: h.lathe([(t * .95, r * .86), (t * 1.03, r * .55), (t * 1.06, 0)], 9, open_, at(x, y, z, ry=-90), caps=(0, 0))


def balls(h, r, x0, x1, y0, y1, z, q, mat, n, seed=1, high=.0):
    """Fruit and roots in a box or on a cloth: the upper layer alone."""
    d = random.Random(seed)
    for k in range(n):
        x, y = d.uniform(x0, x1), d.uniform(y0, y1); m = 1 - max(abs(2 * (x - x0) / (x1 - x0) - 1), abs(2 * (y - y0) / (y1 - y0) - 1)); c = r * d.uniform(.85, 1.15)
        h.lathe([(-c, 0), (-c * .6, c * .8), (c * .1, c), (c * .7, c * .7), (c, 0)], 6 if n > 12 else 8, mat, at(x, y, z + high * m, rz=d.uniform(0, 360), ry=d.uniform(-30, 30)), caps=(0, 0))


def seller(g):
    g.place('crew_seller', (-.95, .35, 0), clip='Trade'); g.place('crew_seller_2', (-1.05, -.65, 0), clip='StandEasy')


def stall1():
    """Cloth, kerchiefs and caps under an awning."""
    g = Model('MarketStall_1', wares()); h = g.part('hull'); trestle(h); awning(h); d = random.Random(3)
    h.box(-.46, .47, -1.22, 1.22, .784, .797, 'white'); h.sheet([(.475, -1.22, .796), (.475, 1.22, .796), (.50, 1.24, .42), (.50, -1.24, .42)], [(1, 0, 3, 2)], .008, 'white')
    for k, m in enumerate(('red', 'blue', 'flower', 'dark', 'red', 'white', 'blue')): bolt_(h, -.36, -1.08 + k * .155, .795, 0, m)
    for k, m in enumerate(('blue', 'dark', 'flower')): bolt_(h, -.36, -.98 + k * .155, .92, 2, m)
    for k in range(5): x, y = -.22 + .30 * (k % 2), .22 + .20 * k; [h.box(x - .13, x + .13, y - .085, y + .085, .796 + .028 * q, .822 + .028 * q, ('flower', 'red', 'white', 'blue', 'dark')[(k + q) % 5], .006) for q in range(2 + k % 3)]
    for k, m in enumerate(('red', 'flower', 'blue', 'white', 'dark')):      # kerchiefs and shawls over a line at the back
        y = -1.05 + k * .52; h.sheet([(-.75, y - .22, 2.24), (-.75, y + .22, 2.24), (-.73, y + .20, 1.48 + .1 * (k % 2)), (-.73, y - .20, 1.48 + .1 * (k % 2))], [(1, 0, 3, 2)], .010, m)
    crate(h, .05, -.75, 0, 4); crate(h, -.02, .70, 0, 92, .60, .40, .30, lid=False); seller(g)
    with h.levels(3): h.box(-.44, .46, -1.2, 1.2, .40, .95, 'white'); h.box(-.76, -.74, -1.2, 1.2, 1.5, 2.2, 'red')
    return g.build('gun')


def stall2():
    """Vegetables: boxes on the board and before it, open sacks, a pair of scales."""
    g = Model('MarketStall_2', wares()); h = g.part('hull'); trestle(h)
    for k, (m, r, n) in enumerate((('apple', .042, 18), ('carrot', .036, 18), ('onion', .040, 18), ('potato', .044, 16))):
        y = -.90 + k * .56; h.box(-.02, .42, y - .25, y + .25, .78, .80, 'wood'); [h.box(x0, x1, y0, y1, .78, .92, 'wood') for x0, x1, y0, y1 in ((-.02, 0, y - .25, y + .25), (.40, .42, y - .25, y + .25), (0, .40, y - .25, y - .23), (0, .40, y + .23, y + .25))]
        h.box(0, .40, y - .23, y + .23, .80, .885, m); balls(h, r, .04, .36, y - .19, y + .19, .89, 0, m, n, k + 2, .03)
    for k, (x, y) in enumerate(((.74, -.85), (.80, -.40), (.72, .85))): balls(h, .11, x - .14, x + .14, y - .14, y + .14, .10, 0, 'cabbage', 4, k + 9); balls(h, .10, x - .05, x + .05, y - .05, y + .05, .26, 0, 'cabbage', 1, k + 20)
    sack(h, .72, .02, 0, .52, .21, open_='potato'); sack(h, .76, .44, 0, .48, .20, open_='onion'); sack(h, -.10, -.80, 0, .62, .20); sack(h, .04, .55, 0, .60, .20, a=6)
    with h.levels(2): h.box(-.44, .44, -1.2, 1.2, .72, .80, 'oldwoody'); [h.box(0, .42, y - .24, y + .24, .80, .93, m) for y, m in ((-.90, 'apple'), (-.34, 'carrot'), (.22, 'onion'), (.78, 'potato'))]; [h.box(.52, .98, y - .22, y + .22, 0, .42, m) for y, m in ((-.62, 'cabbage'), (.02, 'potato'), (.44, 'onion'), (.86, 'cabbage'))]
    with h.levels(3): h.box(-.40, .44, -1.2, 1.2, .05, .92, 'oldwood'); h.box(.50, .96, -1.0, 1.0, 0, .40, 'cabbage')
    # scales: a post, a beam, two pans
    h.lathe([(0, .10), (.02, .09), (.03, .02), (.42, .014)], 10, 'brass', at(-.26, .80, .78, ry=-90)); h.beam((-.26, .55, 1.20), (-.26, 1.05, 1.18), .014, .022, 'brass')
    for y, z in ((.56, 1.20), (1.04, 1.18)): h.lathe([(0, .02), (.012, .11), (.016, .11), (.006, .0)], 10, 'brass', at(-.26, y, z - .26, ry=-90)); [h.tube((-.26, y, z), (-.26 + q[0], y + q[1], z - .25), .0025, 'steel', n=3) for q in ((.10, 0), (-.05, .087), (-.05, -.087))]
    seller(g); return g.build('gun')


def pot(h, x, y, z, r, t, mat, lid=False, M=None):
    M = M or at(x, y, z, ry=-90); h.lathe([(0, r * .62), (t * .10, r * .74), (t * .55, r), (t * .85, r * .80), (t, r * .92), (t * .985, r * .82), (t * .80, r * .70), (t * .5, r * .5)], 7, mat, M, caps=(1, 1))
    if lid: h.lathe([(t, r * .94), (t * 1.10, r * .55), (t * 1.14, r * .12), (t * 1.22, r * .16), (t * 1.23, 0)], 7, mat, M, caps=(0, 0))


def stall3():
    """Crockery on straw: bowls, jugs, crocks for cabbage, spread on the ground and on one low board."""
    g = Model('MarketStall_3', wares()); h = g.part('hull'); d = random.Random(8)
    heap(h, -.35, 1.10, 1.25, 0, .07, 'straw_', 6, .02); h.box(-.62, -.30, -1.15, 1.15, .30, .34, 'oldwood'); [h.box(-.58, -.34, y - .10, y + .10, 0, .30, 'wood') for y in (-.95, 0, .95)]
    for k in range(9): pot(h, -.46, -1.0 + k * .25, .34, d.uniform(.075, .10), d.uniform(.14, .24), ('glaze', 'blueglaze', 'brownglaze', 'clay')[k % 4], k % 3 == 0)
    for k in range(8): pot(h, .02 + .02 * (k % 3), -1.02 + k * .29, .055, d.uniform(.12, .15), d.uniform(.22, .34), ('brownglaze', 'clay', 'glaze')[k % 3], k % 4 == 1)
    for k in range(7):                                          # bowls in one another
        x, y = .42 + .07 * (k % 2), -.95 + k * .32
        for q in range(3): r = .15 - .008 * q; h.lathe([(.0, r * .45), (.02, r * .55), (.085, r), (.085, r * .94), (.03, r * .5)], 8, ('glaze', 'clay', 'blueglaze')[(k + q) % 3], at(x, y, .055 + q * .035, ry=-90), caps=(1, 1))
    for k in range(6): pot(h, .82, -.90 + k * .36, .05, .11, .17, ('clay', 'glaze', 'brownglaze')[(k + 1) % 3])
    crate(h, -1.35, -1.15, 0, 20, .8, .5, .4, lid=False); h.box(-.35, .35, -.20, .20, .34, .43, 'straw_', .03, at(-1.35, -1.15, 0, rz=20)); seller(g)
    with h.levels(3): h.box(-.35, 1.05, -1.2, 1.2, 0, .24, 'clay'); h.box(-.60, -.32, -1.1, 1.1, 0, .52, 'glaze')
    return g.build('gun')


def potatoes():
    """Lifted potatoes in a heap at the edge of a field, straw at hand to cover it, a basket and a sack."""
    g = Model('PotatoHeap', wares()); h = g.part('hull')
    h.lathe([(0, 1.05), (.10, .98), (.32, .62), (.50, .26), (.56, 0)], 14, 'potato', at(0, 0, 0, ry=-90), caps=(0, 0)); d = random.Random(5)
    for k in range(70):
        a, u = d.uniform(0, tau), d.random() ** .6; r = 1.02 * u; c = d.uniform(.04, .06); q = [(1.05, 0), (.98, .10), (.62, .32), (.26, .50), (0, .56)]; z = next(z1 + (z0 - z1) * (r - r1) / (r0 - r1) for (r0, z0), (r1, z1) in zip(q, q[1:]) if r >= r1) + c * .35
        with h.levels(0, 1): h.lathe([(-c * 1.2, 0), (-c * .6, c * .8), (c * .6, c * .8), (c * 1.2, 0)], 4, 'potato', at(r * cos(a), r * sin(a), z, rz=d.uniform(0, 360)), caps=(0, 0))
    basket_(h, 1.25, .35, 0, 'potato'); basket_(h, 1.15, -.45, 0, None); sack(h, -1.20, .2, 0, .78, .23); return g.build('gun')


def basket_(h, x, y, z, full, r=.23, t=.26):
    h.lathe([(0, r * .72), (t * .5, r * .92), (t, r), (t, r * .93), (t * .4, r * .80)], 12, 'wicker', at(x, y, z, ry=-90), caps=(1, 1)); h.sweep([(x, y - r, z + t - .02), (x, y - r * .8, z + t + .14), (x, y, z + t + .21), (x, y + r * .8, z + t + .14), (x, y + r, z + t - .02)], .012, 'wicker', 5)
    for q in (.3, .62, .94): h.lathe([(t * q - .012, r * (.72 + .28 * q) + .006), (t * q + .012, r * (.72 + .28 * q) + .008)], 12, 'wicker', at(x, y, z, ry=-90), caps=(0, 0))
    if full: h.lathe([(t * .92, r * .92), (t * 1.12, r * .5), (t * 1.18, 0)], 10, full, at(x, y, z, ry=-90), caps=(0, 0))


def sacks():
    """Sacks of corn and baskets with what a farmer's wife brings to town."""
    g = Model('SacksAndBaskets', wares()); h = g.part('hull')
    with h.levels(2): [h.box(x - .20, x + .20, y - .20, y + .20, 0, .82, 'jute') for x, y in ((0, 0), (.05, .50), (-.44, .20))]; h.box(-.15, .68, -.92, -.52, 0, .42, 'jute'); [h.box(x - .22, x + .22, y - .22, y + .22, 0, .28, 'wicker') for x, y in ((.62, -.36), (.95, .05), (.72, .62))]
    with h.levels(3): h.box(-.62, .25, -.2, .70, 0, .80, 'jute'); h.box(.30, 1.1, -.6, .8, 0, .27, 'wicker')
    for x, y, t, a in ((0, 0, .82, 0), (.05, .50, .80, 5), (-.44, .20, .84, -4)): sack(h, x, y, 0, t, .235, a=a)
    h.lathe([(0, .10), (.06, .21), (.62, .24), (.78, .10), (.86, .13)], 9, 'jute', at(-.15, -.72, .22, rz=12)); sack(h, .50, .15, 0, .50, .21, open_='onion')
    basket_(h, .62, -.36, 0, 'apple'); basket_(h, .95, .05, 0, 'white', .25, .24); basket_(h, .72, .62, 0, 'cabbage', .27, .22); return g.build('gun')


def bench_():
    """Before a house: a plank on two stumps, a back of one board against the wall."""
    g = Model('VillageBench', wares()); h = g.part('hull')
    h.box(-.17, .17, -.95, .95, .42, .47, 'oldwoody', .008)
    for s in (-1, 1): h.box(-.13, .13, s * .70 - .06, s * .70 + .06, 0, .42, 'oldwood'); h.beam((-.15, s * .70, .40), (-.24, s * .70, .92), .05, .06, 'oldwood')
    h.beam((-.215, -.95, .80), (-.215, .95, .80), .03, .17, 'oldwoody')
    for k, y in enumerate((-.60, 0, .60)): g.place(f'seat_{k + 1}', (.0, y, .47 if k == 1 else .09), clip='SitWait' if k != 1 else 'SitSeat')      # SitWait counts from the ground: it sits .38 above that
    return g.build('small')


def harrow():
    """A wooden frame with twenty-five iron teeth, 1.4 m wide, drawn by one corner chain; the hook lies at (0.8, 0, 0.15) as docs/villages.md has it."""
    g = Model('Harrow', wares()); h = g.part('hull'); z = .17
    for k in range(5): y = -.62 + k * .31; h.beam((-.60, y - .05, z), (.55, y + .05, z), .06, .075, 'oldwood')
    for x in (-.42, .36): h.beam((x, -.72, z + .055), (x, .72, z + .055), .055, .035, 'oldwood')
    for k in range(5):
        for q in range(5): x = -.52 + q * .25; y = -.62 + k * .31 + (x + .02) * .087; h.beam((x, y, z + .07), (x + .035, y, .0), .018, .018, 'steel', .008, .008)
    with h.levels(3): h.box(-.60, .55, -.66, .66, z - .02, z + .05, 'oldwood')
    for s in (-1, 1): h.tube((.36, s * .50, z + .07), (.74, s * .03, .155), .010, 'steel', n=4)
    h.ring((.78, 0, .15), (0, 1, 0), .035, .008, 'steel', 10, 4); g.place('hitch', (.80, 0, .15), (1, 0, 0)); g.place('crew_1', (-2.0, 0, 0), clip='Walk')
    return g.build('small')


ALL = dict(stall1=stall1, stall2=stall2, stall3=stall3, potatoes=potatoes, sacks=sacks, bench=bench_, harrow=harrow)
SMALL = ('bench', 'harrow')
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='small' if f in SMALL else 'gun')

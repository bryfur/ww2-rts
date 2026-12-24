# Farms and town houses of Asia between 1937 and 1945: northern China (NorthChina), the Yangtze (Yangtze), the south of China (SouthChina), Japan (Japan), Korea (Korea), Tonkin and Annam
# (Tonkin), Burma, Siam, Laos and Cambodia (Siam), Malaya, Sumatra, Borneo and the Philippines (Malay), Java and Bali (Java), Bengal and Assam (Bengal), India's north and centre (India),
# and the shop houses of the ports from Rangoon to Shanghai (ShopHouse). Which land has which: data/map/regions_asia.tsv.
# Sources: general knowledge of these house landscapes, no survey read yet. North: one storey of grey brick or rammed earth, low, windows of paper to the south alone, roof of grey tiles or flat of
#   mud; Yangtze: limed walls, dark tiles, a storey and a half, gable walls stepped over the roof against fire; Japan: walls of dark boards and white plaster, a steep roof of straw with a hip
#   below its gable, or grey tiles, wide eaves; Korea: low, of clay, a mushroom of straw; Burma to Borneo: teak or bamboo on posts, so high that a man walks under it, a steep roof of palm leaves;
#   India: clay with a flat roof, or low tiles; Bengal: straw hipped low over bamboo mats; ports: two or three storeys, shutters above, a walk behind pillars below. Guessed: all measures.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from folk import *
from kit import Mesh
LIME, OCHRE, CLAY, MUD = (1.05, 1.04, 1.0), (1.02, .84, .58), (.86, .70, .50), (.74, .62, .47)
GREY, DARK, PALM = (.66, 1.08, 1.26), (.50, .40, .32), (.72, .62, .46)          # bricks burnt grey; boards that were tarred or have gone dark; a roof of leaves
def half(f, a): return (('half', f, a),) * 2
def hip(a): return (('hip', a),) * 2
def P1(**k): return dict(page=1, **k)
def TH(**k): return dict(page=1, **{**dict(plinth=('fieldstone', .35), over=(.45, .0), back='w d w w', sill=.95), **k})
def firewalls(h, R, l, r, up=.55, tint=LIME):                           # the horse's head: end walls in three steps over the roof
    if l > 2: return
    for sg in (-1, 1):
        x = sg * h.L / 2; a, b = sorted((x - sg * .06, x + sg * .22))
        for y, z in ((h.D / 2 + .15, h.plate + .55), (h.D / 3.2, (h.plate + R.ridge) / 2 + .55), (h.D / 7, R.ridge + up)): h.m.box(a, -y, h.plate - .3, b, y, z, 'plaster', tint, .3); h.m.box(a - .08, -y - .1, z, b + .08, y + .1, z + .12, 'slate', .75) if l < 2 else None
EXTRA['firewalls'] = firewalls
def arcade(h, R, l, r, deep=2.3, z=3.1):                                # the walk before the shops, five feet wide by the law of Singapore
    if l > 2: return
    y = -h.D / 2 - deep; n = 3
    h.m.box(-h.L / 2, y, z, h.L / 2, -h.D / 2, z + .28, h.wall, h.tint, h.a, bottom=l < 2)
    if l < 2: [h.m.box(x - .22, y, -.5, x + .22, y + .44, z, h.wall, h.tint, h.a, top=False) for x in (-h.L / 2 + .22 + (h.L - .44) * i / n for i in range(n + 1))]
EXTRA['arcade'] = arcade
T = {
 'Cottage_NorthChina_1': P1(size=(11.4, 5.4, 3.0), pitch=27, over=(.45, .15), wall=('brick', GREY, 0), roof=('slate', (0.99, 0.95, 0.90)), front='w w D w w', back='.', chimneys=((4.6, .2, .3),), seed=901, plinth=('ashlar', .45)),
 'Cottage_NorthChina_2': dict(size=(10.2, 5.0, 2.8), pitch=5, over=(.30, .20), wall=('plaster', CLAY, .6), roof=('dirt', (1.15, 1.05, .85)), front='w D w w', back='.', chimneys=((-4, .2, .5),), seed=902, plinth=None),
 'Cottage_NorthChina_3': dict(size=(12.0, 5.2, 2.9), pitch=30, over=(.45, .3), wall=('plaster', MUD, .6), roof=('thatch', (.84, .78, .62)), front='w D w w', back='.', chimneys=((5, .2, .2),), seed=903, plinth=('fieldstone', .4)),
 'Barn_NorthChina_1': dict(size=(9.0, 4.6, 2.5), pitch=5, over=(.25, .20), wall=('plaster', MUD, .6), roof=('dirt', (1.10, 1.0, .82)), front='h . o', back='.', chimneys=(), seed=904, plinth=None),
 'TownHouse_NorthChina_1': TH(size=(12.2, 7.2, 3.8), pitch=28, over=(.7, .1), wall=('brick', GREY, 0), roof=('slate', (0.97, 0.93, 0.88)), front='P P P', back='w d w', chimneys=(), extra=(('sign', 0.0, 6.0, 3.0, (.10, .02, .02)),), seed=905),
 'TownHouse_NorthChina_2': TH(size=(12.2, 7.6, 6.4), pitch=27, over=(.6, .1), wall=('brick', GREY, 0), roof=('slate', (0.97, 0.93, 0.88)), front='P D P/w w w w w', back='w d w/w w w', storey=3.1, chimneys=(), extra=(('balcony', 0.0, 3.2, 8.0),), seed=906),
 'Cottage_Yangtze_1': P1(size=(11.8, 6.8, 4.4), pitch=26, over=(.55, .0), wall=('plaster', LIME, .5), roof=('slate', (0.80, 0.77, 0.73)), front='w D w w/. w . w', back='w d w', storey=2.6, chimneys=(), seed=911, extra=('firewalls',), plinth=('ashlar', .4)),
 'Cottage_Yangtze_2': P1(size=(10.8, 6.0, 3.1), pitch=28, over=(.55, .3), wall=('plaster', LIME, .7), roof=('slate', (0.78, 0.75, 0.71)), front='w D w w', back='w d', chimneys=((4, .2, .2),), seed=912, plinth=('ashlar', .3)),
 'Cottage_Yangtze_3': dict(size=(10.4, 5.4, 2.7), pitch=38, over=(.6, .4), wall=('plaster', MUD, .5), roof=('thatch', (.90, .84, .66)), front='w D w', back='v', chimneys=(), seed=913, plinth=None),
 'Barn_Yangtze_1': dict(size=(9.6, 5.2, 2.5), pitch=36, over=(.6, .4), wall=('wattle', .9, 0), roof=('thatch', (.84, .78, .60)), front='h . o', back='.', chimneys=(), seed=914, plinth=None),
 'TownHouse_Yangtze_1': TH(size=(12.2, 10.4, 6.4), pitch=26, over=(.7, .0), wall=('plaster', LIME, .5), roof=('slate', (0.78, 0.75, 0.71)), front='P P P/w w w w w', back='w d w w/w w w', storey=3.1, chimneys=(), extra=('firewalls',), seed=915),
 'TownHouse_Yangtze_2': TH(size=(12.2, 9.6, 6.2), pitch=27, over=(.8, .0), wall=('plaster', LIME, .5), upper=(3.0, 'boards', (.62, .40, .28), 0), roof=('slate', (0.78, 0.75, 0.71)), front='P D P/w w w w w w', back='w d w w/w w w', storey=3.0, chimneys=(), extra=(('sign', 0.0, 7.0, 2.7, (.12, .02, .02)),), seed=916),
 'Cottage_SouthChina_1': P1(size=(10.8, 7.4, 4.2), pitch=25, over=(.25, .0), wall=('brick', (.95, .92, .84), 0), roof=('slate', (0.87, 0.84, 0.80)), front='v D v', back='.', chimneys=(), seed=921, extra=('firewalls',), plinth=('ashlar', .8)),
 'Cottage_SouthChina_2': P1(size=(10.2, 6.4, 3.0), pitch=26, over=(.4, .2), wall=('plaster', OCHRE, .6), roof=('pan', (.58, .72, .82)), front='v D v', back='.', chimneys=(), seed=922, plinth=('fieldstone', .5)),
 'Cottage_Japan_1': dict(size=(12.6, 7.4, 2.8), pitch=50, ends=half(.62, 52), over=(.9, .5), wall=('boards', DARK, 0), roof=('thatch', (.78, .74, .62)), front='g g D g g', back='w d w', left='w', chimneys=(), seed=931, plinth=('fieldstone', .3)),
 'Cottage_Japan_2': dict(size=(11.4, 6.8, 3.0), pitch=46, ends=half(.55, 50), over=(.8, .5), wall=('plaster', (1.0, .97, .88), .4), roof=('thatch', (.84, .80, .66)), front='g D g g', back='w d', chimneys=(), seed=932, extra=('posts',), plinth=('fieldstone', .3)),
 'Cottage_Japan_3': P1(size=(11.2, 7.0, 5.0), pitch=26, ends=half(.5, 28), over=(.8, .6), wall=('boards', DARK, 0), upper=(2.7, 'plaster', LIME, .3), roof=('slate', (0.78, 0.75, 0.71)), front='w D w w/. w w .', back='w d w', storey=2.6, chimneys=(), seed=933),
 'Barn_Japan_1': P1(size=(7.6, 5.6, 4.8), pitch=27, over=(.45, .35), wall=('boards', DARK, 0), upper=(1.6, 'plaster', LIME, .2), roof=('slate', (0.78, 0.75, 0.71)), front='. D ./. v .', back='.', storey=2.7, chimneys=(), seed=934, plinth=('ashlar', .5)),
 'TownHouse_Japan_1': TH(size=(12.2, 9.8, 5.8), pitch=25, over=(.8, .15), wall=('boards', (.58, .45, .34), 0), roof=('slate', (0.78, 0.75, 0.71)), front='P P P/w w w w w', back='w d w w/w w w', storey=2.9, chimneys=(), extra=(('posts', 4.0, .8),), seed=935),
 'TownHouse_Japan_2': TH(size=(12.2, 9.4, 5.6), pitch=26, over=(.8, .15), wall=('boards', (.50, .39, .30), 0), upper=(2.9, 'plaster', (.98, .95, .86), .3), roof=('slate', (0.76, 0.73, 0.69)), front='P D w w/w w w w', back='w d w w/w w w', storey=2.8, chimneys=(), seed=936),
 'Cottage_Korea_1': dict(size=(9.8, 4.8, 2.3), pitch=33, ends=hip(36), over=(.7, .7), wall=('plaster', CLAY, .5), roof=('thatch', (.96, .88, .66)), front='g D g', back='v', chimneys=(), seed=941, plinth=('fieldstone', .4), sag=.02),
 'Cottage_Korea_2': P1(size=(11.0, 5.4, 2.7), pitch=27, ends=half(.5, 28), over=(.9, .6), wall=('plaster', LIME, .4), roof=('slate', (0.81, 0.78, 0.74)), front='w D w w', back='v', chimneys=(), seed=942, plinth=('ashlar', .5)),
 'Cottage_Tonkin_1': dict(size=(11.0, 5.4, 2.4), pitch=38, ends=half(.7, 42), over=(.8, .5), wall=('wattle', (1.0, .92, .74), 0), roof=('thatch', PALM), front='o D o . D', back='.', chimneys=(), seed=951, plinth=None),
 'Cottage_Tonkin_2': P1(size=(11.4, 5.8, 2.7), pitch=30, over=(.8, .3), wall=('plaster', (1.0, .92, .76), .5), roof=('pan', (.80, .78, .74)), front='d d d', back='v', chimneys=(), seed=952, extra=('posts',), plinth=('ashlar', .35)),
 'Cottage_Bengal_1': dict(size=(9.4, 5.2, 2.2), pitch=40, ends=hip(46), over=(.9, .9), wall=('wattle', (.94, .84, .64), 0), roof=('thatch', (.80, .72, .54)), front='D . o', back='.', chimneys=(), seed=961, plinth=('dirt', .6), sag=-.05),
 'Cottage_Bengal_2': dict(size=(8.2, 5.0, 2.4), pitch=36, ends=hip(40), over=(.8, .8), wall=('plaster', MUD, .5), roof=('thatch', (.88, .80, .60)), front='v D', back='.', chimneys=(), seed=962, plinth=('dirt', .5), sag=-.04),
 'Cottage_India_1': dict(size=(9.2, 6.4, 3.0), pitch=4, over=(.12, .12), wall=('plaster', CLAY, .7), roof=('dirt', (1.25, 1.08, .82)), front='v D v', back='.', chimneys=(), seed=971, plinth=None),
 'Cottage_India_2': dict(size=(10.4, 5.6, 2.8), pitch=4, over=(.12, .12), wall=('plaster', (.96, .84, .64), .7), roof=('dirt', (1.18, 1.02, .78)), front='D . v', back='.', chimneys=(), seed=972, plinth=None, extra=(('leanto', 5.0, 2.4, .2, -1, 'boards', 'thatch', .8),)),
 'Cottage_India_3': P1(size=(10.0, 5.8, 2.6), pitch=22, over=(.7, .3), wall=('plaster', LIME, .7), roof=('pan', (.96, .90, .84)), front='v D v', back='.', chimneys=(), seed=973, extra=(('gallery', .6),), plinth=('dirt', .3)),
 'TownHouse_India_1': TH(size=(12.2, 9.6, 7.0), pitch=4, over=(.15, .15), wall=('plaster', (1.05, .96, .78), .9), roof=('dirt', (1.3, 1.15, .95)), front='P P P/S S S S', back='w d w w/w w w', storey=3.3, chimneys=(), extra=(('balcony', 0.0, 3.4, 7.0), ('cornice', ())), seed=974),
 'TownHouse_ShopHouse_1': TH(size=(12.2, 11.0, 7.4), pitch=27, over=(.4, .05), wall=('plaster', (.96, .98, .92), .9), roof=('pan', (.86, .76, .68)), front='A A A/S S S S S', back='w d w w/w w w', storey=3.5, chimneys=(), extra=(('arcade',), ('cornice', ())), seed=981),
 'TownHouse_ShopHouse_2': TH(size=(12.2, 11.0, 10.4), pitch=26, over=(.4, .05), wall=('plaster', (1.02, .92, .70), .9), roof=('pan', (.84, .74, .66)), front='A A A/S S S S S/S S S S S', back='w d w w/w w w/w w w', storey=3.4, chimneys=(), extra=(('arcade',), ('cornice', ())), seed=982),
}
# On posts: name -> (how high the floor lies, metres; the rest as above).
RAISED = {
 'Cottage_Siam_1': (2.0, dict(size=(9.6, 6.4, 2.5), pitch=48, over=(.8, .6), wall=('boards', (.70, .52, .38), 0), roof=('thatch', PALM), front='w D w', back='v', left='w', chimneys=(), seed=1001, plinth=None)),
 'Cottage_Siam_2': (1.6, dict(size=(8.6, 5.4, 2.3), pitch=42, ends=half(.7, 46), over=(.7, .5), wall=('wattle', (1.0, .88, .66), 0), roof=('thatch', (.80, .70, .52)), front='D v', back='v', chimneys=(), seed=1002, plinth=None)),
 'Cottage_Malay_1': (1.7, dict(size=(9.0, 6.0, 2.5), pitch=42, ends=half(.6, 45), over=(.8, .6), wall=('boards', (.80, .62, .44), 0), roof=('thatch', (.62, .54, .42)), front='s D s', back='', chimneys=(), seed=1003, plinth=None)),
 'Cottage_Malay_2': (1.2, dict(size=(8.0, 5.2, 2.2), pitch=46, ends=hip(52), over=(.6, .6), wall=('wattle', (.98, .86, .62), 0), roof=('thatch', (.70, .62, .46)), front='D v', back='v', chimneys=(), seed=1004, plinth=None)),
 'Cottage_Java_1': (.5, P1(size=(10.4, 7.2, 2.6), pitch=34, ends=hip(38), over=(.9, .9), wall=('plaster', (1.0, .90, .70), .6), roof=('pan', (.88, .82, .76)), front='v D v', back='v', chimneys=(), seed=1005, plinth=None)),
}
def raised(l, up, **k):
    """The house `up` metres above the ground on its posts, with a stair before the door."""
    o = dwelling(l, **k); m = Mesh(o.page); L, D, H = k['size']
    for t in o.tri:
        t = tuple((((p[0], p[1], max(p[2], -.12) + up)), n, uv, c) for p, n, uv, c in t); m.fan(list(t))
    if l < 3: m.poly([(-L / 2, D / 2, up - .12), (L / 2, D / 2, up - .12), (L / 2, -D / 2, up - .12), (-L / 2, -D / 2, up - .12)], 'boards', .45)
    if l < 3 and up > .8:
        nx, ny = (4, 3) if l < 2 else (3, 2)
        for i in range(nx):
            for j in range(ny): x, y = -L / 2 + .25 + (L - .5) * i / (nx - 1), -D / 2 + .25 + (D - .5) * j / (ny - 1); m.box(x - .11, y - .11, -.6, x + .11, y + .11, up - .1, 'boards', .62, top=False, **(dict(grain=True) if l < 1 else {}))
    if l < 2:
        n = max(2, round(up / .28)); s = -D / 2
        for sx in (-.45, .45): m.beam((sx, s - .75 * up, -.05), (sx, s - .02, up), .07, .16, 'boards', .8, ends=False)
        if l == 0: [m.box(-.45, s - .75 * up * (1 - i / n) - .12, up * i / n - .04, .45, s - .75 * up * (1 - i / n) + .12, up * i / n, 'boards', .9, bottom=True) for i in range(1, n)]
    return m
def build(only=None):
    out = register(T)(only)
    out.update({n: model(n, [raised(l, up, **k) for l in range(4)]) for n, (up, k) in RAISED.items() if not only or n in only})
    return out
if __name__ == '__main__': start(); export('farm_asia', build().values(), 'house')

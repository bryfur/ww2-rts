# Towns of the west and north for 1940: Holland (Dutch), Belgium (Belgian), Normandy, Picardy and the mining north (Norman), Norway and Sweden (Nordic), Denmark (Danish), with their wharves, and a church each.
# A plot of the map (12.3 m for a TownHouse, 15.8 m for a Tenement) holds one wide house or a row of two to four narrow ones, each with its own height, front and roof; gables may face the street.
# Sources
#  ProReno, sheets on town houses of the north of France: 3.5 to 6 m wide, brick, one or two floors above the ground floor or only a roof storey, ceilings about 2.6 m, roofs of interlocking tiles or slate, often
#    mansards towards the street. en.wikipedia Coron: rows of miners' houses in Wallonia and the Nord.
#  UNESCO and Riksantikvaren on Bryggen in Bergen: long narrow rows with their gables to the harbour, log houses with galleries, boarded outside, narrow passages between; two or three floors above the wharf.
#  Guessed: the Dutch, Belgian, Danish and Norwegian measures (fronts of 4 to 6 m, storeys of 2.8 to 3.6 m), colours, gables: general knowledge of these towns.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from folk import *
from sacred import church
BK, DK, PALE, WHITE, CREAM, OCHRE, ROSE, GREY, BLUE = ('brick', .95), ('brick', (.80, .74, .74)), ('ashlar', (1.0, .84, .58)), ('plaster', (1.07, 1.06, 1.02)), ('plaster', (1.03, .99, .86)), ('plaster', (1.08, .86, .52)), ('plaster', (1.0, .78, .68)), ('plaster', (.82, .82, .80)), ('plaster', (.78, .86, .92))
def B(r, g, b): return ('paint', (r, g, b))                            # painted boards
FALU, YEL, WB, OCK = B(.33, .07, .045), B(.82, .60, .20), B(1.0, 1.0, .97), B(.62, .36, .10)
def side(w, D, H, front, st=3.1, wall=BK, roof=('pan', .95), pitch=46, page=1, **k):    # a house with its ridge along the street
    n = front.count('/') + 1; q = dict(page=page, size=(w, D, H), pitch=pitch, over=(.28, .0), wall=(*wall, 0 if wall[0] == 'brick' else 1), roof=roof, front=front, back='/'.join(['d w' if i == 0 else 'w w' for i in range(n)]), storey=st, sill=.9, plinth=('ashlar', .3) if page else ('fieldstone', .35), chimneys=((-w / 2 + .5, .05, .9),), seed=int(w * 10 + H * 7)); q.update(k); return lambda l: (dwelling(l, **q), 0)
def gable(w, D, H, front, st=3.1, wall=BK, roof=('pan', .95), pitch=52, page=1, steps=0, flue=True, hoist=False, **k):   # one with its gable to the street
    q = dict(page=page, size=(D, w, H), pitch=pitch, over=(.12, .05 if not k.pop('barge', 0) else .3), wall=(*wall, 0 if wall[0] == 'brick' else 1), roof=roof, left=front, right='w w' + '/w w' * front.count('/'), storey=st, sill=.9, plinth=('ashlar', .3) if page else ('fieldstone', .35), chimneys=((1.5, .1, .7),) if flue else (), extra=((('firewall', .3, wall[0], wall[1], 'l', steps),) if steps else (('firewall', .25, wall[0], wall[1], 'l'),) if page and wall[0] != 'paint' else ()), seed=int(w * 10 + H * 7)); q.update(k)
    def f(l):
        m = dwelling(l, **q)
        if hoist and l < 2: z = H + w / 2 * math.tan(math.radians(pitch)) - .9; m.beam((-D / 2 + .3, 0, z), (-D / 2 - .9, 0, z), .14, .18, 'boards', .5)
        return m, 1.5708
    return f
def terrace(*units, D=9.4, total=12.3, tint=None):
    """Houses side by side; from very far one body with an even roof."""
    W = [u[0] for u in units]; k = total / sum(W)
    def f(l):
        m = Mesh(1 if units[0][3].get('page', 1) else 0); x = -total / 2
        if l == 3:
            H = sum(u[2] * u[0] for u in units) / sum(W); h = House(m, l, total, D, H, *units[0][3].get('wall', BK), 0); R = Roof(total, D, H, 38, over=.2, overg=0.0); h.walls(roof=R); R.crisp(m, *units[0][3].get('roof', ('pan', .95)), l); return m
        for w, kind, H, q in units: o, turn = (gable if kind == 'g' else side)(w * k, D, H, **q)(l); m.put(o, turn, (x + w * k / 2, 0, 0)); x += w * k
        return m
    return f
def g(w, H, front, **k): return (w, 'g', H, dict(front=front, **k))
def s(w, H, front, **k): return (w, 's', H, dict(front=front, **k))
def one(**k): return lambda l: dwelling(l, **k)
SL, PL_, PN = ('slate', .95), ('plain', .92), ('pan', .95)
def dorm(*x, w=1.4, h=1.3): return tuple(('dormer', a, w, h) for a in x)
TOWN = {
 'TownHouse_Dutch_3': terrace(g(4.0, 6.2, 'P D/W W/.1 v .1', steps=6, wall=BK), g(4.2, 7.0, 'W D/W W/.1 v .1', steps=5, wall=DK, hoist=True), g(4.1, 5.8, 'P D/W W/.1 v .1', wall=WHITE)),
 'TownHouse_Dutch_4': one(page=1, size=(12.3, 9.4, 5.6), pitch=50, over=(.7, 0), wall=('brick', (.95, .88, .84), 0), roof=('pan', 1.0), front='D W W D W W/W W W W', back='d w d w/w w w w', storey=2.8, sill=.8, chimneys=((-5.6, .02, .8), (0, .02, .8), (5.6, .02, .8)), extra=(*dorm(-3.1, 3.1, w=2.6), ('bands', (2.7,), 'flat', (.62, .60, .54), .16)), seed=264),       # a row of about 1930
 'TownHouse_Belgian_1': terrace(s(4.1, 9.3, 'P D/W W/W W', wall=BK, pitch=40), s(4.0, 8.4, 'D W/W W/W W', wall=CREAM, pitch=42, st=2.8, extra=(('cornice', (2.7,)),)), s(4.2, 10.0, 'P D/W W/W W', st=3.3, wall=PALE, pitch=36, roof=SL, extra=(('balcony', 0, 3.4, 1.8),))),
 'TownHouse_Belgian_2': terrace(g(4.6, 7.2, 'W D/W W/.1 v .1', steps=6, wall=BK), s(3.9, 6.3, 'P D/W W', wall=WHITE, extra=dorm(0)), g(3.8, 6.6, 'D W/W W/.1 v .1', steps=5, wall=PALE)),
 'TownHouse_Belgian_3': one(page=1, size=(12.3, 9.6, 6.6), pitch=66, mansard=(2.5, 26), over=(.3, 0), wall=('brick', (1.0, .92, .88), 0), roof=SL, front='P D P W/W W W W W', back='w d w w/w w w w', storey=3.3, sill=.9, chimneys=((-5.6, .03, 1.0), (5.6, .03, 1.0)), extra=(('cornice', (3.15,), 'ashlar', 1.0), *(('dormer', x, 1.3, 1.6, None, -1, None, 'window6', .6) for x in (-3.4, 0, 3.4))), seed=266),
 'TownHouse_Norman_1': terrace(s(4.1, 3.4, 'D W', wall=BK, pitch=44, extra=dorm(.6, w=1.2, h=1.2)), s(4.1, 3.4, 'W D', wall=BK, pitch=44, extra=dorm(-.6, w=1.2, h=1.2)), s(4.1, 3.4, 'D W', wall=BK, pitch=44, extra=dorm(.6, w=1.2, h=1.2))),      # miners' row
 'TownHouse_Norman_2': terrace(s(6.2, 6.0, 'P D/S S', wall=BK, pitch=42, st=2.95, roof=SL, extra=(('bands', (2.85,), 'ashlar', 1.05), *dorm(0))), s(6.1, 5.7, 'S D S/S S', wall=('rubble', 1.0), pitch=44, st=2.8, roof=PL_)),
 'TownHouse_Norman_3': one(page=1, size=(12.3, 9.2, 6.4), pitch=50, over=(.35, 0), wall=('brick', .92, 0), upper=(3.0, 'timbered', (1.05, 1.0, .92), 0), roof=SL, front='P D S P/w w w w w', back='w d w w/w w w w', storey=3.1, chimneys=((-4.0, .03, 1.0), (4.2, .03, 1.0)), extra=dorm(-2.6, 2.6), seed=267),
 'TownHouse_Nordic_2': one(size=(12.2, 9.0, 6.0), pitch=36, over=(.45, .1), wall=(*WB, 1), gable=WB, roof=('pan', .84), front='w w D w w/w w w w w', back='w d w w/w w w w', storey=2.95, chimneys=((-2.4, .03, .9), (2.4, .03, .9)), extra=(('step', 0),), seed=268),
 'TownHouse_Nordic_3': terrace(s(6.2, 3.4, 'w D w', wall=YEL, page=0, pitch=42, roof=('pan', .85), extra=dorm(0)), s(6.0, 5.8, 'w D/w w w', wall=FALU, page=0, pitch=36, st=2.9, roof=('pan', .80))),
 'TownHouse_Danish_1': one(page=1, size=(12.3, 8.6, 3.5), pitch=48, over=(.3, 0), wall=('plaster', (1.10, .88, .50), 1), roof=('pan', 1.0), front='w D w w D w', back='w d w w', storey=3.2, chimneys=((-2.6, .03, .9), (3.2, .03, .9)), extra=(('band', .45, 'flat', (.05, .045, .04)), *dorm(-3.4, 3.4)), seed=269),
 'TownHouse_Danish_2': terrace(s(6.4, 6.4, 'P D/w w w', wall=PALE, pitch=44, roof=('pan', 1.0), extra=(('cornice', (3.1,)),)), s(5.9, 5.8, 'w D w/w w w', wall=('timbered', (1.05, .92, .70)), pitch=48, st=2.8, roof=('pan', .95))),
 'TownHouse_Danish_3': one(page=1, size=(12.3, 9.4, 6.8), pitch=42, over=(.35, 0), wall=('brick', (1.05, .95, .90), 0), roof=('pan', .98), front='P D P w/w w w w w', back='w d w w/w w w w', storey=3.35, chimneys=((-4.6, .03, .9), (4.6, .03, .9)), extra=(('cornice', (3.2,)), ('cross', 0, 4.0, 2.2, -1, None, 'sash')), seed=270),
 'Tenement_Dutch_1': one(page=1, size=(15.8, 11.4, 12.4), pitch=48, over=(.5, 0), wall=('brick', (.98, .84, .78), 0), roof=('pan', .94), front='W D W W D W/W W W W W W/W W W W W W/W W W W W W', back='w d w d w/w w w w w/w w w w w/w w w w w', storey=3.0, sill=.8, chimneys=((-7.6, .02, .8), (0, .02, .8), (7.6, .02, .8)), extra=(('bands', (2.9, 11.9), 'flat', (.55, .53, .47), .2), *dorm(-4, 4, w=2.2)), seed=271),
 'Tenement_Dutch_2': terrace(g(5.3, 11.2, 'W D W/W W W/W W W/w w/.1 v .1', st=2.95, steps=0, wall=DK, hoist=True), g(5.1, 12.2, 'W D W/W W W/W W W/W W W/.1 v .1', st=3.0, steps=6, wall=BK, hoist=True), g(5.4, 10.6, 'W W D/W W W/W W W/w w/.1 v .1', st=2.8, wall=GREY, hoist=True), D=12.4, total=15.8),    # houses on a canal
 'Tenement_Belgian_1': terrace(s(5.4, 13.2, 'P D/T T/T T/T T', st=3.35, wall=CREAM, pitch=34, roof=SL, extra=(('cornice', (3.2, 6.6)), ('balcony', 0, 3.5, 2.2))), s(5.2, 12.0, 'P D/T T/T T/T T', st=3.1, wall=BK, pitch=38, extra=(('cornice', (3.0,)),)), s(5.2, 14.0, 'P D/T T/T T/T T', st=3.5, wall=('ashlar', 1.0), pitch=30, roof=SL, extra=(('balcony', 0, 3.6, 2.0),)), D=12.2, total=15.8),
 'Tenement_Nordic_1': one(page=1, size=(15.8, 12.4, 13.4), pitch=40, over=(.4, 0), wall=('plaster', (1.05, .92, .66), 1), roof=('sheet', (.55, .78, .66)), front='P D P P/T T T T T T/T T T T T T/T T T T T T', back='w w d w w/w w w w w/w w w w w/w w w w w', storey=3.35, chimneys=((-6.8, .05, 1.0), (6.8, .05, 1.0)), extra=(('cornice', (3.2,)), *dorm(-4.4, 0, 4.4)), seed=272),
 'Tenement_Nordic_2': one(page=1, size=(15.8, 12.0, 11.4), pitch=38, over=(.4, 0), wall=('plaster', (.86, .74, .58), 1), roof=('pan', .86), front='P D P P/T T T T T/T T T T T', back='w w d w w/w w w w w/w w w w w', storey=3.7, chimneys=((-6.8, .05, 1.0), (0, .05, 1.0), (6.8, .05, 1.0)), extra=(('cornice', (3.5, 7.2)), *dorm(-5, 5)), seed=278),
 'Tenement_Nordic_3': one(page=1, size=(15.8, 12.4, 16.6), pitch=6, over=(.15, 0), wall=('plaster', (.98, .96, .90), 1), roof=('felt', .95), front='P P D P/w w w w w w/w w w w w w/w w w w w w/w w w w w w', back='w w d w w/w w w w w/w w w w w/w w w w w/w w w w w', storey=3.2, chimneys=((-6, .1, 1.0), (6, .1, 1.0)), extra=(('bands', (3.05,), 'flat', (.30, .29, .27)), ('balcony', .3, 3.3, 2.6), ('balcony', .3, 6.5, 2.6), ('balcony', .3, 9.7, 2.6)), seed=279),       # 1930s
 'Tenement_Nordic_4': one(page=1, size=(15.8, 12.2, 13.2), pitch=40, over=(.4, 0), wall=('brick', .92, 0), roof=('slate', .95), front='P D P P/T T T T T T/T T T T T T/T T T T T T', back='w w d w w/w w w w w/w w w w w/w w w w w', storey=3.3, chimneys=((-6.8, .05, 1.0), (6.8, .05, 1.0)), extra=(('cornice', (3.15,)), ('cross', 0, 4.4, 2.6, -1, None, 'sash')), seed=280),
 'Tenement_Danish_1': one(page=1, size=(15.8, 11.8, 14.6), pitch=44, over=(.35, 0), wall=('brick', (1.0, .88, .82), 0), roof=('pan', .92), front='P D P P/T T T T T T/T T T T T T/T T T T T T/w w w w w w', back='w w d w w/w w w w w/w w w w w/w w w w w', storey=2.95, sill=.85, chimneys=((-7, .04, .9), (0, .04, .9), (7, .04, .9)), extra=(('cornice', (2.85,)), *dorm(-4.6, 0, 4.6)), seed=273),
 'Cottage_Danish_1': one(size=(14.0, 6.2, 2.5), pitch=46, ends=(('half', .5, 58),) * 2, over=(.5, .4), wall=('plaster', (1.08, 1.07, 1.03), 1), gable=('boards', .8), roof=('thatch', .9), front='w w d w w h', back='w . w v', left='w w', right='w', chimneys=((-1.8, .02, .9), (2.6, .02, .9)), seed=274),
 'Cottage_Danish_2': one(page=1, size=(12.4, 7.4, 3.0), pitch=46, over=(.3, .1), wall=('plaster', (1.08, 1.0, .82), 1), roof=('pan', 1.0), front='w w D w w', back='w d w', left='w w/.1 v .1', right='w w/.1 v .1', chimneys=((0, .02, .9),), extra=(('cross', 0, 3.6, 2.0), ('band', .4, 'flat', (.05, .045, .04))), seed=275),
 'Barn_Danish_1': one(page=1, size=(16.8, 8.4, 3.5), pitch=44, over=(.35, .1), wall=('plaster', (1.05, 1.04, 1.0), 1), roof=('pan', .92), front='h A . i i A', back='i A i', left='i i', chimneys=(), seed=276)}
def wharf(l, v):
    """Boathouses and warehouses on the water of a Norwegian town, gables to the quay (-y); v 1 stands on piles and hangs over the water."""
    U = [(5.2, 8.4, OCK, 3), (4.8, 7.6, FALU, 3), (5.6, 8.8, WB, 3), (4.9, 8.0, B(.42, .15, .08), 3)] if v == 0 else [(6.4, 8.0, FALU, 3), (6.0, 7.4, YEL, 3), (6.8, 8.6, B(.36, .43, .32), 3)]; D = 18.0; m = Mesh(0); T = sum(u[0] for u in U) + .5 * (len(U) - 1); x = -T / 2
    for i, (w, H, wall, n) in enumerate(U):
        o, turn = gable(w, D, H, 'w H1 w/' + '/'.join(['w w w'] * (n - 1)) + '/.1 v .1', st=2.65, wall=wall, page=0, pitch=44, roof=('pan', .84) if i % 2 == 0 else ('shingle', .85), flue=False, hoist=True, barge=1, gable=wall, plinth=None if v else ('fieldstone', .3))(l); m.put(o, turn, (x + w / 2, 0, 0)); x += w + .5
        if v and l < 3: [m.pole((x - .5 - w * t, y, -9), (x - .5 - w * t, y, .1), .17, .16, (6, 4, 3)[l], 'boards', .5, cap=False) for t in ((.08, .5, .92) if l < 2 else (.1, .9)) for y in ((-8.6, -6.2, -3.8) if l < 2 else (-8.6,))]
    if v and l < 2: m.box(-T / 2, -D / 2 - 1.4, -.2, T / 2, -D / 2, .06, 'boards', .8, bottom=True)
    return m
def boathouse(l): return dwelling(l, 0, (8.0, 5.0, 2.4), 40, ('gable', 'gable'), (.3, .3), (*FALU, 0), FALU, ('shingle', .85), ('fieldstone', .5), '. .', 'v .', 'H1', 'd', 2.4, .9, (), (), 277)
WH = {'Wharf_Nordic_1': lambda l: wharf(l, 0), 'Wharf_Nordic_2': lambda l: wharf(l, 1), 'Boathouse_Nordic_1': boathouse}
CH = {'Church_Danish_1': dict(wall=('plaster', (1.08, 1.07, 1.03)), roof=('pan', .98), nave=(17, 9.0, 6.4), pitch=50, chancel=(6, 6.8, 5.8), apse_=False, tower=dict(w=6.2, h=15.5, top=('saddle', 5.0, 1)), win=('arch', 1.1, 2.4), steps=6, porch_=True),
      'Church_Dutch_1': dict(wall=('brick', .95), roof=('slate', .95), nave=(18, 10.0, 7.6), pitch=52, chancel=(6, 8.0, 7.2), tower=dict(w=6.0, h=20, top=('spire', 13), roof=('slate', .95)), win=('pointed', 1.3, 4.2), buttresses=1),
      'Church_Belgian_1': dict(wall=('brick', (1.0, .90, .86)), roof=('slate', .95), nave=(18, 9.0, 9.6), pitch=48, aisles=(3.0, 5.4), chancel=(6.5, 7.6, 9.0), tower=dict(w=6.4, h=22, top=('spire', 16), roof=('slate', .95), pinnacles=True), win=('pointed', 1.2, 3.8), buttresses=1),
      'Church_Nordic_1': dict(page=0, wall=WB, roof=('pan', .84), nave=(15, 8.8, 5.6), pitch=44, chancel=(5, 6.2, 5.0), apse_=False, tower=dict(w=4.6, h=11.5, top=('spire', 9.0), wall=WB, roof=('shingle', .8), louvre='hatch'), win=('window6', 1.2, 2.2), gable=WB, porch_=True)}
def build(only=None):
    ok = lambda n: not only or n in only
    return {n: model(n, [f(l) for l in range(4)], kind='broken' if getattr(f, '__qualname__', '').startswith('terrace') else 'house') for n, f in TOWN.items() if ok(n)} | {n: model(n, [f(l) for l in range(4)], kind='big') for n, f in WH.items() if ok(n)} | {n: model(n, [church(l, **k) for l in range(4)], kind='big') for n, k in CH.items() if ok(n)}
if __name__ == '__main__': start(); export('west', build().values(), 'house')

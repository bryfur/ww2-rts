# Farmsteads of central Poland (Mazovia, Lowicz, Leczyca, Sieradz) as they stood in 1939.
# Sources
#  P. Czepas, Tradycyjne budownictwo chlopskie w Polsce srodkowej w XIX i XX wieku, Zeszyty Wiejskie (summary of a thesis on 1,750 surveyed buildings):
#    95 % of peasant houses timber, 99 % of roofs straw until the end of the 1930s; one or one and a half rooms deep; long side to the yard.
#  Ostatni gliniany dom z Chorek, Zeszyty Wiejskie: house 10.30 x 4.50 m, half-hipped straw roof, gables boarded upright, two-winged windows of
#    three panes a wing, plank door with a light of three panes over it, no openings in the end walls; photographs of the 1960s (limewashed).
#  I. Pieczul, Zabytkowa chalupa w Swiatnikach, Rocznik Muzeum Narodowego w Kielcach 12 (1982): sill 28-35 cm, wall logs 22-33 cm, log ends 20-25 cm
#    past the corner, joist ends 54-58 cm past the wall, rafters of 12-16 cm poles, thatch of bundles, door 1.61 x 1.00 m, joists 17 x 19 cm.
#  A. Godlewska and others, Inventory materials of wooden country houses in Soce (2022): ceiling 2.52 m, ridge 5.81 m, for the farms of the east.
#  Poskladane z okruchow, Zeszyty Wiejskie: barn from Leka, second half of the 19th century: hipped roof, two bays and a threshing floor, posts and planks.
# Guessed: joists 2.2 m above the ground outside, pitch 47-50 degrees, thickness of the straw 0.28 m, barn 15 x 8 m (not given in the text), colours.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from house import *

def cottage(l, v=0):
    """v 0: limewashed logs, half-hipped. 1: bare logs, hipped, longer. 2: clay house of the poor (Chorki). 3: board-gabled with shingles, new in the 1930s."""
    m = Mesh(0); r = random.Random(100 + v)
    L, D, plate = [(11.4, 5.9, 2.75), (12.6, 6.1, 2.75), (10.3, 4.9, 2.6), (11.0, 6.4, 2.8)][v]
    wall, tint = [('limed', 1.0), ('logs', .95), ('plaster', (1.0, .97, .90)), ('logs', 1.05)][v]
    ends = [(('half', .52, 58),) * 2, (('hip', 55),) * 2, (('half', .60, 60),) * 2, ('gable',) * 2][v]
    R = Roof(L, D, plate, [48, 48, 50, 42][v], ends, [.66, .66, .5, .5][v], [.45, .5, .35, .45][v], [.28, .30, .26, .07][v])
    h = House(m, l, L, D, plate, wall, tint, 1.0 if v in (0, 2) else 0.0); h.walls(roof=R, gable='boards', gtint=.95 if v < 3 else 1.05)
    if v != 2: h.plinth(.24)
    if v in (0, 1, 3): h.corners()
    h.joists(R, 1.15, [.46, .46, .34, .36][v])
    if v < 3: R.soft(m, [1.0, .88, .95][v], l, r)
    else: R.crisp(m, 'shingle', 1.0, l)
    w = ['window6b', 'window6', 'window6', 'window6g'][v]
    if v == 0:                                                          # chamber, room, hall with the door, room
        for u in (-4.3, -1.7, 3.6): h.cell('f', u, .85, .92, 1.08, w, 2)
        h.cell('f', 1.15, .16, 1.05, 2.0, 'doorp', 2); h.cell('b', 1.15, .16, .95, 1.85, 'door', 1)
        for u in (-3.6, 3.0): h.cell('b', u, .9, .85, 1.0, w, 1)
        h.cell('l', 0, .95, .8, .95, w, 1); h.cell('r', .2, 2.95, .45, .45, 'hatch', 0)
    elif v == 1:
        for u in (-4.6, -2.2, 3.3, 5.0): h.cell('f', u, .85, .85, 1.0, w, 2)
        h.cell('f', .6, .16, 1.0, 1.9, 'door', 2); h.cell('b', .6, .16, .95, 1.85, 'door', 1); h.cell('b', -3.4, .9, .8, .95, w, 1); h.cell('l', .4, .9, .8, .95, w, 1)
    elif v == 2:
        for u in (-3.3, 2.9): h.cell('f', u, .8, .85, 1.0, w, 2)
        h.cell('f', .1, .05, 1.0, 1.95, 'doorp', 2); h.cell('b', -2.6, .85, .8, .95, w, 1); h.cell('b', 2.6, .85, .8, .95, w, 1)
    else:
        for u in (-3.9, -1.5, 3.4): h.cell('f', u, .95, .95, 1.15, w, 2); h.shutters('f', u, .95, .95, 1.15)
        h.cell('f', 1.0, .2, 1.05, 2.15, 'doorp', 2)
        for u in (-1.5, 1.5):
            for k in 'lr': h.cell(k, u, .95, .95, 1.15, w, 1)
        for k in 'lr': h.cell(k, 0, 3.1, .6, .7, 'window4', 1)
    cx = [.1, -.4, .9, -.2][v]; chimney(m, l, cx, 0, R.ridge - .8, R.ridge + [1.05, .95, .95, .9][v], .6, .6, 'plaster' if v != 3 else 'brick', .92)
    if l == 0:
        dx = [1.15, .6, .1, 1.0][v]; y = -D / 2; m.box(dx - .75, y - .75, -.4, dx + .75, y - .08, .13, 'fieldstone', 1.0)                 # door step
        bx = [-3.0, -3.4, -1.6, -2.7][v]; m.box(bx - .9, y - .46, .40, bx + .9, y - .14, .45, 'boards', 1.05, bottom=True)                     # bench by the wall
        for d in (-.75, .75): m.box(bx + d - .05, y - .42, -.2, bx + d + .05, y - .18, .40, 'boards', .8, top=False, grain=True)
    m.shadow(rays=40 if l < 2 else 20)
    return m

def barn(l, v=0):
    """v 0: one threshing floor, thatch. 1: longer, with a lean-to shed at the back. 2: boarded, gabled, tarred felt, new in the 1930s."""
    m = Mesh(0); r = random.Random(200 + v); L, D, plate = [(15.0, 8.0, 3.0), (17.6, 8.4, 3.1), (14.4, 7.8, 3.3)][v]
    R = Roof(L, D, plate, [46, 47, 38][v], [(('hip', 52),) * 2, (('hip', 54), ('half', .55, 60)), ('gable',) * 2][v], .6, .45, [.30, .30, .06][v])
    h = House(m, l, L, D, plate, 'boards' if v != 1 else 'logs', [.92, .9, .85][v], 0.0); h.walls(roof=R, gable='boards', gtint=.85); h.plinth(.2)
    gx = [0.0, 2.2, -.8][v]
    for k, u in (('f', gx), ('b', -gx)): h.cell(k, u, .05, 3.5, 2.85, 'gated' if v != 2 else 'gate', 2, .07)
    if l == 0:
        P = sorted({-L / 2 + .1, L / 2 - .1, gx - 1.9, gx + 1.9, (gx - 1.9 - L / 2) / 2, (gx + 1.9 + L / 2) / 2})                             # posts that hold the planks
        for x in P:
            m.box(x - .13, -D / 2 - .07, 0, x + .13, -D / 2, plate, 'boards', .72, top=False, sides='frl', grain=True); m.box(-x - .13, D / 2, 0, -x + .13, D / 2 + .07, plate, 'boards', .72, top=False, sides='brl', grain=True)
        for y in (-D / 2 + .1, 0, D / 2 - .1):
            for sx in (-1, 1): m.box(sx * L / 2 - .07, y - .13, 0, sx * L / 2 + .07, y + .13, plate, 'boards', .72, top=False, grain=True)
        h.cell('r', 1.6, .15, .95, 1.8, 'door', 0)
        m.poly([(gx - 1.9, -D / 2 - 2.4, .015), (gx + 1.9, -D / 2 - 2.4, .015), (gx + 1.8, -D / 2, .16), (gx - 1.8, -D / 2, .16)], 'dirt', .95)          # trodden ramp to the gate
    if v < 2: R.soft(m, [.86, .92][v], l, r, .10)
    else: R.crisp(m, 'felt', 1.0, l, 0)
    m.shadow(rays=40 if l < 2 else 20)
    return m
MODELS = [(f'Cottage_Polish_{v + 1}', cottage, v) for v in range(4)] + [(f'Barn_Polish_{v + 1}', barn, v) for v in range(3)]
def build(only=None): return {n: model(n, [f(l, v) for l in range(4)]) for n, f, v in MODELS if not only or n in only}
if __name__ == '__main__': start(); export('farm_pl', build().values(), 'house')

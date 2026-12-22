# A farmstead by a road with trees and a wood, seen as in the game (its field of view, tilt and levels of detail): shots/look/yard_*.png
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from look import *
import random, farm_pl, trees
stage(); ground(3000); os.makedirs(OUT, exist_ok=True)
H, T = farm_pl.build(), trees.build()
for c in (*H.values(), *T.values()):
    for o in c.all_objects: o.hide_render = True
r = random.Random(4); P = math.pi; things = []
def farm(x, y, side, a, b):                                             # cottage gable to the road (which runs along x), barn across the yard behind
    things.append((H[a], (x, y + side * 9, 0), P / 2 * side)); things.append((H[b], (x + 9, y + side * 34, 0), 0 if side < 0 else P))
    things.append((T[r.choice(['Oak_field_1', 'Oak_field_2', 'Birch_field_1'])], (x + 15, y + side * 8 + r.uniform(-3, 3), 0), r.random() * 6))
    for _ in range(4): things.append((T['Oak_young_1'], (x + r.uniform(-14, -6), y + side * r.uniform(18, 50), 0), r.random() * 6))
C, B = [n for n in H if n[0] == 'C'], [n for n in H if n[0] == 'B']
farm(0, 0, 1, 'Cottage_Polish_1', 'Barn_Polish_1')
for i in range(-5, 6):
    if i: farm(i * 27 + r.uniform(-3, 3), 0, 1, r.choice(C), r.choice(B))
    farm(i * 27 + r.uniform(-3, 13), -7, -1, r.choice(C), r.choice(B))
for i in range(60):
    for j in range(30):
        x, y = -230 + i * 7.6 + r.uniform(-3, 3), 90 + j * 7.6 + r.uniform(-3, 3)
        if (x / 230) ** 2 + ((y - 200) / 115) ** 2 > 1 + .12 * math.sin(x * .05) + .1 * math.sin(y * .09): continue
        k = 'Pine_wood_1' if r.random() < .7 - .003 * (x + 100) else r.choice(['Birch_wood_1', 'Oak_wood_1', 'Spruce_wood_1']); things.append((T[k], (x, y, 0), r.random() * 6.28))
road = Mesh(0); road.poly([(-900, -6, .02), (900, -6, .02), (900, -1, .02), (-900, -1, .02)], 'dirt', 1.0, 0, (1, 0, 0)); road.object('road', bpy.context.scene.collection)
def draw(l):
    clear()
    for c, at, a in things: o = show(c, l, at, a); k = .88 + .24 * ((at[0] * 7.7 + at[1] * 3.1) % 1); o.scale = (k, k, k) if at[1] > 60 else (1, 1, 1)
draw(0); [man(x, y) for x, y in ((4, -3), (5.2, -3.4), (-6, 1.5))]
shoot('yard_near', (4, 9, 1.5), 42, -28, 32, 1280, 720); shoot('yard_60', (2, 14, 1), 60, 20, 45, 1280, 720); draw(1); shoot('yard_250', (0, 60, 0), 250, -20, 42, 1280, 720); draw(2); shoot('yard_900', (0, 80, 0), 900, -20, 50, 1280, 720)
draw(3); shoot('yard_2500', (0, 80, 0), 2500, -20, 55, 1280, 720)

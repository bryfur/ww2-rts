# A village street with farmyards, trees and a wood, seen as in the game (its field of view, tilt and levels of detail): shots/look/v_*.png
#   tools/assets/blender tools/assets/build/village.py [polish|log|prussian|silesian|ukrainian|german|french]
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from look import *
import random, farm_pl, farm_east, farm_west, yard, trees, sacred, public
a = [q for q in sys.argv[sys.argv.index('--') + 1:] if q]; who = a[0] if a else 'polish'
STEM, CHURCH, GABLE = {'polish': ('Polish', 'Church_Polish_3', 1), 'log': ('Log', 'EastChurch_Log_1', 1), 'prussian': ('Prussian', 'Church_Prussian_1', 0), 'silesian': ('Silesian', 'Church_Silesian_1', 1), 'ukrainian': ('Ukrainian', 'EastChurch_Ukrainian_1', 0), 'german': ('German', 'Church_German_1', 0), 'french': ('French', 'Church_French_2', 0)}[who]
stage(); ground(3000); os.makedirs(OUT, exist_ok=True); H = {}
for m in (farm_pl, farm_east, farm_west):
    T_ = getattr(m, 'T', None) or {n: 0 for n, *_ in m.MODELS}; n = [q for q in T_ if q.split('_')[1] == STEM]
    if n: H |= m.build(n)
Y = yard.build(); T = trees.build([n for n in trees.TREES if n.split('_')[0] in ('Oak', 'Birch', 'Pine', 'Lime', 'Apple', 'Cherry', 'Willow', 'Bush', 'Thicket', 'Spruce', 'Alder', 'Fern', 'Bramble', 'Edge', 'Deadwood') and 'torn' not in n and 'felled' not in n]); C = sacred.build([CHURCH]); W = public.build(['Windmill_post_1'])
for c in (*H.values(), *Y.values(), *T.values(), *C.values(), *W.values()):
    for o in c.all_objects: o.hide_render = True
r = random.Random(4); P = math.pi; things = []
of = lambda D, s: [n for n in D if n.startswith(s)]; put = lambda D, n, x, y, t=0.0, k=1.0: things.append((D[n], (x, y, 0), t, k))
def farm(x, y, s):                                                      # s: +1 north of the road, -1 south; x: the middle of the plot, 27 m wide
    a, b = r.choice([n for n in of(H, 'Cottage') if n != 'Cottage_Polish_4' or r.random() < .2]), r.choice([n for n in of(H, 'Barn') if n != 'Barn_Polish_3' or r.random() < .2]); f = P if s > 0 else 0
    put(H, a, x - 6, y + s * (10 if GABLE else 9), P / 2 * s if GABLE else 0 if s > 0 else P); put(H, b, x + 1, y + s * r.uniform(36, 41), 0 if s > 0 else P)
    if of(H, 'Stable') or STEM == 'Polish': S_ = of(H, 'Stable') and H or Y; put(S_, r.choice(of(S_, 'Stable')), x + 9.5, y + s * 21, P / 2 * -s)
    put(Y, r.choice(('Yard_1', 'Yard_2')), x + 1.5, y + s * 24, r.random() * 6.28); put(Y, r.choice(('Well_sweep_1', 'Well_roof_1')), x + 3, y + s * r.uniform(9, 13), r.random() * 6.28)
    if r.random() < .5: put(Y, r.choice(('Haystack_1', 'Rick_1', 'Hayroof_1')), x + r.uniform(-9, 9), y + s * r.uniform(50, 58), r.random() * 6)
    for i in range(5):
        if i != 3: put(Y, 'Fence_picket_1', x - 13.5 + 2.5 + i * 5.2, y + s * 2.2, f)
    for i in range(8): put(Y, r.choice(('Fence_wattle_1', 'Fence_rail_1')), x + 13.3, y + s * (4.6 + i * 5), P / 2)
    for _ in range(r.randint(1, 3)): put(T, r.choice(('Oak_field_1', 'Oak_field_2', 'Oak_field_3', 'Oak_field_4', 'Oak_field_5', 'Lime_field_1', 'Lime_field_2', 'Birch_field_3', 'Lime_avenue_2', 'Birch_field_1', 'Birch_field_2', 'Willow_1')), x + r.uniform(4, 11), y + s * r.uniform(5, 13), r.random() * 6, r.uniform(.6, 1.1))
    for _ in range(r.randint(4, 8)): put(T, r.choice(('Apple_1', 'Apple_2', 'Cherry_1', 'Cherry_1')), x + r.uniform(-12, 12), y + s * r.uniform(46, 66), r.random() * 6, r.uniform(.7, 1.15))
    for _ in range(r.randint(3, 7)): put(T, r.choice(('Bush_1', 'Bush_2', 'Bush_3')), x + r.uniform(-12.5, 12.5), y + s * r.choice((3.4, r.uniform(28, 60))), r.random() * 6, r.uniform(.6, 1.1))
for i in range(-6, 7):
    if i != 2: farm(i * 27.5, 0, 1)
    farm(i * 27.5 + 11, -7, -1)
put(C, CHURCH, 55, 26, .1, .75); put(Y, 'Cross_1', 38, 5); put(W, 'Windmill_post_1', -205, -60, .6)
for a_ in range(14): q = 6.283 * a_ / 14; put(T, r.choice(('Lime_field_1', 'Lime_avenue_1')), 55 + 24 * math.cos(q), 26 + 15 * math.sin(q), r.random() * 6, r.uniform(.8, 1.0))
inside = lambda x, y: (x / 235) ** 2 + ((y - 215) / 115) ** 2 - 1 - .14 * math.sin(x * .05) - .10 * math.sin(y * .09 + x * .02)
for i in range(66):
    for j in range(34):
        x, y = -245 + i * 7.5 + r.uniform(-3.4, 3.4), 85 + j * 7.5 + r.uniform(-3.4, 3.4); d = inside(x, y)
        if d > 0: continue
        if d > -.13: n = r.choice(('Thicket_1', 'Thicket_2', 'Oak_young_1', 'Oak_young_2', 'Birch_young_1', 'Pine_young_1', 'Pine_young_2', 'Bush_3', 'Birch_wood_2')); k = r.uniform(.7, 1.15)
        else: n = r.choice([q for q in T if q.startswith('Pine_wood')]) if r.random() < .68 - .003 * (x + 90) else r.choice([q for q in T if '_wood_' in q and q[:4] != 'Pine']); k = r.uniform(.72, 1.12)
        put(T, n, x, y, r.random() * 6.28, k)
        if abs(x) < 90 and y < 200:                                     # the floor, only where it is looked at
            for _ in range(2): q = r.random(); put(T, r.choice([w for w in T if w.startswith(('Edge_grass' if d > -.1 or q < .3 else 'Fern' if q < .7 else 'Bramble' if q < .93 else 'Deadwood'))]), x + r.uniform(-4, 4), y + r.uniform(-4, 4), r.random() * 6.28, r.uniform(.8, 1.3))
for _ in range(16): put(T, r.choice(('Oak_field_2', 'Birch_field_2', 'Willow_pollard_1', 'Willow_pollard_2', 'Pine_field_2', 'Thicket_1', 'Bush_3')), r.uniform(-260, 260), r.choice((r.uniform(75, 100), r.uniform(-140, -85))), r.random() * 6, r.uniform(.6, 1.0))
road = Mesh(0); road.poly([(-1200, -6, .02), (1200, -6, .02), (1200, -1, .02), (-1200, -1, .02)], 'dirt', 1.0, 0, (0, 1, 0)); road.object('road', bpy.context.scene.collection)
def draw(l):
    clear()
    for c, at, t, k in things: show(c, l, at, t).scale = (k, k, k)
draw(0); [man(x, y) for x, y in ((4, -3), (5.2, -3.4), (-1, 1.0))]
shoot('v_near', (0, 14, 1.5), 48, -24, 34, 1280, 720); shoot('v_100', (8, 14, 1), 100, 20, 45, 1280, 720); shoot('v_wood', (-20, 118, 2), 62, -20, 36, 1280, 720); shoot('v_wood2', (-10, 150, 2), 130, 25, 48, 1280, 720); draw(1); shoot('v_250', (0, 55, 0), 260, -20, 42, 1280, 720); draw(2); shoot('v_900', (0, 80, 0), 800, -20, 50, 1280, 720)

"""Men and horses together: blender pairs.py -- OUT.png"""
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
bpy.ops.wm.read_factory_settings(use_empty=True)
import numpy as np, view, paint, dress, kit, skel, moves, horse
a = sys.argv[sys.argv.index('--') + 1:]
mats = paint.materials(paint.to_blender())
view.scene(1900, 1500, 48, sun=(48, 300), sky=0.75, ground='#6d6b48')
make = {'man': (dress.LOOKS['GermanRifle'][0], skel.BONES), 'riding': (horse.riding, horse.BONES), 'draught': (horse.draught, horse.BONES), 'grey': (lambda q: horse.riding(q, 'grey'), horse.BONES), 'black': (lambda q: horse.riding(q, 'black'), horse.BONES), 'bare': (lambda q: horse.riding(q, 'dun', tack=False), horse.BONES), 'dbay': (lambda q: horse.draught(q, 'bay'), horse.BONES)}
obs = {}


def put(what, clip, t, x, y, yaw=0):
    if what not in obs:
        f, b = make[what]
        obs[what] = kit.to_blender(f(0), what, mats, b)
        obs[what].hide_render = True
        print(what, len(obs[what].data.polygons))
    n, _, k = clip.partition('.')
    mv = (moves if what == 'man' else horse).MOVES[n][int(k or 0)]
    s = mv.solve() if mv.solved is None else mv.solved
    view.posed(obs[what], s[int(t * (len(s) - (not mv.loop)) + 0.5) % len(s)], (x, y, 0), yaw)


for i, (h, clip, ride, t) in enumerate((('riding', 'HorseStand', 'Ride.1', 0), ('riding', 'HorseWalk', 'Ride', 0.2), ('black', 'HorseTrot', 'RideTrot', 0.4), ('grey', 'HorseGallop', 'RideGallop', 0.3), ('grey', 'HorseGallop', 'RideGallop', 0.75))):
    put(h, clip, t, 0, (i - 2) * 3.0, 65)
    put('man', ride, t, 0, (i - 2) * 3.0, 65)
for i in range(3):                              # a team of six, the drivers on the near horses
    for s in (0, 1):
        put('draught' if (i + s) % 2 else 'dbay', 'HorsePull', 0.37 * i + 0.21 * s, 5 + 0, 0, 0) if False else put('draught' if (i + s) % 2 else 'dbay', 'HorsePull', 0.37 * i + 0.21 * s, 5 + (0.42 if s else -0.42), -4.5 + i * 2.9, 90)
put('bare', 'HorseGraze', 0.1, 5, 5.0, 60)
put('man', 'LeadHorse', 0.3, 10.2, -3.6, 90)
put('riding', 'HorseWalk.1', 0.3, 9.6 + 1.0, -4.4 - 0.25, 90)
put('man', 'Groom', 0.3, 10.8, 0.2, 180)
put('black', 'HorseStand.1', 0.3, 10, 0.2, 90)
put('man', 'Carry', 0.2, 10, 3.0, 60)
put('man', 'Carried', 0.2, 10, 3.0, 60)
put('man', 'PullGun', 0.2, 10, 4.6, 60)
put('man', 'StretcherCarry', 0.2, 10, 6.2, 60)
put('man', 'CarryHeavy', 0.2, 10, -6.5, 60)
put('man', 'Point', 0.5, 13, 5, 40)
put('man', 'RaiseArm', 0.4, 13, 3.4, 40)
view.camera((5.6, 0, 0.6), 0, 32, 40, 85)
view.shoot(a[0])

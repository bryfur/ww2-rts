"""Models side by side from two sides: blender parade.py -- OUT.png [front|above] Name[.variant]..."""
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
bpy.ops.wm.read_factory_settings(use_empty=True)
import numpy as np, view, paint, dress, kit, skel, moves, horse
a = sys.argv[sys.argv.index('--') + 1:]
mats = paint.materials(paint.to_blender())
names = a[2:]
n = len(names)
wide = 1.05 * n + 0.2
W = 1800
view.scene(W, int(W * 4.35 / wide), 14, sun=(48, 300), sky=0.75, ground='#6d6b48')
for i, name in enumerate(names):
    name, _, clip = name.partition(':')
    m, _, v = name.partition('.')
    o = kit.to_blender(dress.LOOKS[m][int(v or 0)](0), name, mats, skel.BONES)
    o.hide_render = True
    armed = any(k in m for k in ('Rifle', 'Lmg', 'Nco', 'Winter'))
    clip, _, k = (clip or ('Stand.0' if armed else 'Talk.1')).partition('.')
    s = moves.MOVES[clip][int(k or 0)].solve()
    y = (i - (n - 1) / 2) * 1.05
    view.posed(o, s[3], (1.6, y, 0), 25)
    view.posed(o, s[3], (-1.6, y, 0), 205)
view.camera((0, 0, 0.75), 0, 33 if a[1] == 'front' else 55, 40, ortho=wide)
view.shoot(a[0])

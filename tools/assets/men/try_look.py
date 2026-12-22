"""Close looks: blender try_look.py -- LOOK OUT.png [yaw tilt dist height lens q]"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
bpy.ops.wm.read_factory_settings(use_empty=True)
import numpy as np, view, paint, dress, kit, skel
a = sys.argv[sys.argv.index('--') + 1:]
mats = paint.materials(paint.to_blender())
view.scene(1800, 1000, 48)
rest = (np.repeat(np.eye(3)[None], 20, 0), skel.JOINT.copy())
rest[1][skel.WEAPON] = (0.3, 0, 1.0)
v = [float(x) for x in a[2:]] or [20, 10, 1.9, 1.45, 60, 0]
o = kit.to_blender(dress.LOOKS[a[0]][0](int(v[5])), a[0], mats, skel.BONES)
o.hide_render = True
n = 3
import math
for i, y in enumerate([v[0], v[0] + 90, v[0] + 180]):
    view.posed(o, rest, (0, (i - 1) * 0.95, 0), y)
view.camera((0, 0, v[3]), 0, v[1], v[2], v[4])
view.shoot(a[1])

import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
bpy.ops.wm.read_factory_settings(use_empty=True)
import numpy as np, view, paint, dress, kit, skel
t = time.time()
mats = paint.materials(paint.to_blender())
print('paint', time.time() - t)
view.scene(1800, 1000, 48)
name = sys.argv[sys.argv.index('--') + 1]
import horse
man = name in dress.LOOKS
J = skel.JOINT if man else horse.JOINT
rest = (np.repeat(np.eye(3)[None], len(J), 0), J.copy())
obs = []
for q in range(4):
    m = (dress.LOOKS[name][0] if man else getattr(horse, name))(q)
    print(name, q, m.triangles())
    o = kit.to_blender(m, f'{name}_{q}', mats, skel.BONES if man else horse.BONES)
    obs.append(o)
    o.hide_render = True
out = sys.argv[-1]
for i, (q, yaw) in enumerate([(0, 0), (0, 90), (0, 180), (0, 230), (0, 320), (1, 320), (2, 320), (3, 320)]):
    view.posed(obs[q], rest, (0, (i - 3.5) * (1.12 if man else 2.0), 0), yaw)
view.camera((0, 0, 0.92), 0, 8, 20 if man else 36, 78)
view.shoot(out)

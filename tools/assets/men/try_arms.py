"""All small arms side by side, from the left: blender try_arms.py -- OUT.png [q]"""
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
bpy.ops.wm.read_factory_settings(use_empty=True)
import numpy as np, view, paint, kit, skel, arms
a = sys.argv[sys.argv.index('--') + 1:]
q = int(a[1]) if len(a) > 1 else 0
mats = paint.materials(paint.to_blender())
view.scene(1900, 1500, 48, sun=(50, 60), sky=0.9, ground='#7d7a5c')
for i, (n, f) in enumerate(arms.GUNS.items()):
    m = kit.Mesh()
    f(m, q)
    p = np.concatenate(m.p)
    b = np.array(m.b0) >= skel.BILEG
    lo, hi = p[~b, 0].min(), p[~b, 0].max()
    p[b] += skel.BIPOD
    m.p = [p]
    o = kit.to_blender(m, n, mats)
    o.location = ((i % 2) * 2.1 - 1.5, 0, 3.3 - (i // 2) * 0.55)
    print(n, m.triangles(), 'length %.3f' % (hi - lo), 'should be', arms.MEASURE[n][0])
    view.text(n, (o.location[0] + 0.3, 0.2, o.location[2] - 0.36), 0.07, 180)
bpy.data.objects['ground'].hide_render = True
view.camera((0.1, 0, 1.6), 90, 8, 20, ortho=4.4)
view.shoot(a[0])

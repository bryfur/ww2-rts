"""Our own sheet of a man: views, levels, movements, and how he looks from the height of play. blender sheet.py -- LOOK OUT.png"""
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import bpy
bpy.ops.wm.read_factory_settings(use_empty=True)
import numpy as np, view, paint, dress, kit, skel, moves
from common.finish import picture
from common import sheet as common_sheet
a = sys.argv[sys.argv.index('--') + 1:]
W = 1920
mats = paint.materials(paint.to_blender())
s = view.scene(W, 100, 64, sun=(48, 300), sky=0.75, ground='#6d6b48')
obs = [kit.to_blender(dress.LOOKS[a[0]][0](q), f'{a[0]}_{q}', mats, skel.BONES) for q in range(4)]
tris = [len(o.data.polygons) for o in obs]
for o in obs:
    o.hide_render = True
fixed = set(o.name for o in bpy.context.scene.collection.objects)
rows = []


def strip(h, people, cam, notes, samples=64):
    """people: (level, movement, step, x, y, yaw); notes: (text, x)"""
    for o in list(bpy.context.scene.collection.objects):
        if o.name not in fixed:
            bpy.data.objects.remove(o)
    for q, name, f, x, y, yaw in people:
        n, _, k = name.partition('.')
        mv = moves.MOVES[n][int(k or 0)]
        m = mv.solve()
        view.posed(obs[q], m[int(round(f * (len(m) - (not mv.loop)))) % len(m)], (x, y, 0), yaw)
    view.camera(**cam)
    s.render.resolution_y, s.cycles.samples = h, samples
    f = os.path.join(bpy.app.tempdir, 'strip.png')
    view.shoot(f)
    i = bpy.data.images.load(f, check_existing=False)
    i.colorspace_settings.name = 'Non-Color'
    p = np.empty(W * h * 4, np.float32)
    i.pixels.foreach_get(p)
    bpy.data.images.remove(i)
    p = p.reshape(h, W, 4)[..., :3].copy()
    for text, x in notes:
        common_sheet.letters(p, text, x, h - 36, 20)
    rows.append(p)


g = 1.10
strip(620, [(0, 'Stand.0', 0.1, 0, (i - 3) * g, y) for i, y in enumerate((0, 45, 90, 180, 230, 300))] + [(0, 'Stand.2', 0.1, 0, 3 * g, 20)],
      dict(at=(0, 0, 0.93), yaw=0, tilt=12, dist=30, ortho=7.0 * g), [(a[0], 10)])
strip(520, [(q, 'Advance.0', 0.15, 0, (i - 3) * g * 1.1, 45) for i, q in enumerate((0, 1, 2, 3))] + [(0, 'Kneel.0', 0, 0, 1.4, 60), (0, 'Prone.0', 0, 0.3, 3.1, 80)],
      dict(at=(0, 0, 0.75), yaw=0, tilt=20, dist=30, ortho=7.4 * g), [(f'levels of detail: {tris[0]}, {tris[1]}, {tris[2]}, {tris[3]} triangles', 10), ('firing', 1240)])
strip(420, [(0, 'March.0', i / 10, 0, (i - 4.5) * 1.35, 90) for i in range(10)], dict(at=(0, 0, 0.93), yaw=0, tilt=4, dist=30, ortho=13.5), [('one round of the march; the foot on the ground does not slide', 10)])
rng = np.random.default_rng(4)
crowd = []
for i in range(9):
    for j in range(4):
        crowd.append((0, f'March.{rng.integers(0, 3)}', rng.random(), 5.5 - 1.5 * i + rng.normal(0, 0.06), (j - 1.5) * 0.95 + rng.normal(0, 0.05) - 5.5, 0))
for i in range(7):
    crowd.append((0, rng.choice(['Prone.0', 'Prone.1', 'Kneel.0', 'Kneel.1', 'FireKneel.0', 'Hug.0', 'FireProne.1']), rng.random(), 4.5 + rng.normal(0, 0.7), -1.5 + i * 1.7, rng.normal(0, 8)))
for i in range(7):
    crowd.append((0, rng.choice(['Advance.0', 'Advance.1', 'Run.0', 'Run.1']), rng.random(), -1.5 + rng.normal(0, 0.9), -1.5 + i * 1.7, rng.normal(0, 10)))
strip(760, crowd, dict(at=(0.3, 0.2, 0.2), yaw=-62, tilt=38, dist=27, lens=58), [('a column on the march; a squad firing, another going forward', 10)])
strip(380, crowd, dict(at=(0.3, 0.2, 0.2), yaw=-62, tilt=48, dist=60, lens=86), [('from 60 m, the pixels of a screen 1080 high', 10)])
picture(a[1], np.concatenate(rows[::-1], 0))

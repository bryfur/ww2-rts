"""A film strip of movements: blender strip.py -- LOOK OUT.png [yaw=40] [tilt=15] [n=8] [q=0] [w=1900] Clip.variant ..."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
bpy.ops.wm.read_factory_settings(use_empty=True)
import numpy as np, view, paint, dress, kit, skel, moves, horse
a = sys.argv[sys.argv.index('--') + 1:]
opt = dict(yaw=40, tilt=15, n=8, q=0, w=1900, gap=1.25, high=2.1, v=0)
opt.update({k: float(v) for k, v in (x.split('=') for x in a[2:] if '=' in x)})
clips = [x for x in a[2:] if '=' not in x]
mats = paint.materials(paint.to_blender())
n, w = int(opt['n']), int(opt['w'])
import math
up = opt['high']
h = int(w * (up * len(clips)) / (opt['gap'] * n))
view.scene(w, h, 12)
isman = a[0] in dress.LOOKS
allmoves = moves.MOVES if isman else horse.MOVES
look = dress.LOOKS[a[0]][int(opt['v'])] if isman else getattr(horse, a[0])
o = kit.to_blender(look(int(opt['q'])), a[0], mats, skel.BONES if isman else horse.BONES)
o.hide_render = True
t = math.radians(opt['tilt'])
for j, c in enumerate(clips):
    name, _, k = c.partition('.')
    mv = allmoves[name][int(k or 0)]
    s = mv.solve()
    worst = {}
    for msg in mv.warn:
        k, v = msg.split(' short by ')
        worst[k] = max(worst.get(k, 0), float(v[:-3]))
    if worst:
        print('WARN', c, worst)
    for i in range(n):
        x = (len(clips) - 1) / 2 - j           # rows go away from the camera
        f = int(i * len(s) / n) if mv.loop else round(i * (len(s) - 1) / max(1, n - 1))
        view.posed(o, s[f], (-x * up / math.sin(t) if False else 0, (i - (n - 1) / 2) * opt['gap'], x * up), opt['yaw'])
g = bpy.data.objects.get('ground')
if len(clips) > 1:
    g.hide_render = True
    for j in range(len(clips)):
        d = g.copy()
        d.hide_render = False
        d.location = (0, 0, ((len(clips) - 1) / 2 - j) * up)
        d.scale = (0.012, 1, 1)
        d.visible_shadow = False
        bpy.context.scene.collection.objects.link(d)
view.camera((0, 0, up / 2 - 0.12), 0, opt['tilt'], 60, ortho=max(opt['gap'] * n, up * len(clips)))
view.shoot(a[1])

# A made-up tank, to try the shared code: tools/assets/blender tools/assets/common/try_tank.py
import sys, os; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from common import scene, mat, track, finish
scene.clean()
grey = mat.camo((0.33, 0.35, 0.37), [((0.35, 0.29, 0.25), 0.33, 1.6)], wear=0.6)
steel, iron, white, gum = mat.steel(), mat.tracks(), mat.marking(), mat.rubber()
c = scene.collection('TryTank')
hull = scene.add(c, 'hull', scene.join([scene.prism([(-2.7, 0.9), (-2.4, 0.45), (2.1, 0.45), (2.6, 0.85), (2.2, 1.15), (1.2, 1.25), (1.1, 1.7), (-1.4, 1.7), (-2.7, 1.35)], -0.95, 0.95, grey, 0.02),
    scene.box((5.4, 0.48, 0.03), (0, 1.17, 1.12), grey, 0.008), scene.box((5.4, 0.48, 0.03), (0, -1.17, 1.12), grey, 0.008), scene.box((0.6, 0.35, 0.3), (-1.8, 1.17, 1.28), grey, 0.02)]))
for s in (-1, 1):                                               # crosses: no triangles in the game, only paint
    for size in ((0.5, 0.004, 0.14), (0.14, 0.004, 0.5)): scene.add(c, 'cross', scene.box(size, (0.2, s * 0.957, 1.45), white), parent=hull, bake_only=1)
tower = scene.add(c, 'turret', scene.join([scene.lathe([(0, 0.95), (0.05, 0.97), (0.55, 0.82), (0.58, 0.7)], 8, 'z', material=grey), scene.lathe([(0.55, 0.3), (0.85, 0.28)], 12, 'z', (-0.45, 0, 0), grey)]), (0.1, 0, 1.7), hull)
gun = scene.add(c, 'gun', scene.cylinder(0.2, 0.5, 12, 'y', material=grey), (0.85, 0, 2.0), tower)
barrel = scene.add(c, 'barrel', scene.lathe([(0, 0.07), (1.2, 0.055), (1.21, 0.075), (1.4, 0.075)], 12, 'x', material=steel), (0.95, 0, 2.0), gun, recoil=0.4)
scene.place(c, 'muzzle', (2.35, 0, 2.0), barrel)['clip'] = 'Serve'
wheel = scene.join([scene.lathe([(-0.16, 0.2), (-0.16, 0.30), (0.16, 0.30), (0.16, 0.2)], 16, 'y', material=gum), scene.lathe([(-0.17, 0.05), (-0.12, 0.22), (0.12, 0.22), (0.17, 0.05)], 12, 'y', material=grey)])
for i in range(6):
    for s, n in ((1, 'l'), (-1, 'r')): scene.add(c, f'wheel_{n}{i + 1}', wheel, (-1.9 + i * 0.75, s * 1.17, 0.35), hull)
way = track.wrap([(-2.5, 0.62, 0.3), (2.5, 0.68, 0.32), (1.85, 0.35, 0.31), (-1.9, 0.35, 0.31)], 0.03)
for s, n in ((1, 'l'), (-1, 'r')):
    me, pitch = track.chain(way, 0.38, 0.12, iron)
    scene.add(c, 'track_' + n, me, (0, s * 1.17, 0), hull, pitch=pitch)
finish(c, family='common')

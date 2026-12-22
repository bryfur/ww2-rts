"""All men, for the game: one file with every model, one skeleton with all movements, and the shared atlas `men`.
    tools/assets/blender tools/assets/men/men.py                 # everything
    tools/assets/blender tools/assets/men/men.py --only German   # only models whose names begin so, to try"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
sys.path.append(os.path.join(here, '..'))
import bpy
from common import scene, finish, atlas
from common.finish import folder
import kit, skel, moves, paint, dress

args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
only = args[args.index('--only') + 1] if '--only' in args else ''
scene.clean()
arm = skel.armature()
for name, variants in moves.MOVES.items():
    for i, m in enumerate(variants):
        skel.action(arm, name if i == 0 else f'{name}.{i}', m.solve(), {'metres': m.metres, 'seconds': m.seconds}, loop=m.loop)
mat = bpy.data.materials.new('men')
out = []
for name, build in dress.LOOKS.items():
    if not name.startswith(only):
        continue
    c = scene.collection(name)
    for q in range(4):
        l = scene.collection(f'{name}_{q}', c)
        o = kit.to_blender(build(q), f'{name}.body.{q}', {'men': mat}, skel.BONES, l, game=True)
        o['part'] = 'body'
        o.modifiers.new('Man', 'ARMATURE').object = arm
    out.append(c)
finish(out, family='men', name='men' + only, kind='man', atlas='men', sheet=False)
atlas('men', 'men', *paint.atlas(folder('men')))

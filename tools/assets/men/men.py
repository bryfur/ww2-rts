"""All men, for the game: one file with every model, one skeleton with all movements, and the shared atlas `men`.
    tools/assets/blender tools/assets/men/men.py                 # everything
    tools/assets/blender tools/assets/men/men.py --only German   # only models whose names begin so (more with a comma between), to try
    tools/assets/blender tools/assets/men/men.py --part people   # one of four parts: soldiers, five (Italy, Britain of 1936, Spain, special dress), people, beasts (with the atlas)"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
sys.path.append(os.path.join(here, '..'))
import bpy
from common import scene, finish, atlas
from common.finish import folder
import kit, skel, moves, paint, dress, horse

args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
only = args[args.index('--only') + 1] if '--only' in args else ''
part = args[args.index('--part') + 1] if '--part' in args else ''        # soldiers, five, people or beasts: four runs, since one of all takes too long
PEOPLE, LANDS5 = {**dress.civil.LOOKS, **dress.services.LOOKS, **dress.g.PROPS}, dress.LANDS5
scene.clean()
arm = skel.armature()
for name, variants in moves.MOVES.items() if part != 'beasts' else ():
    for i, m in enumerate(variants):
        skel.action(arm, name if i == 0 else f'{name}.{i}', m.solve(), {'metres': m.metres, 'seconds': m.seconds, 'of': 'Man', **m.more}, loop=m.loop)
mat = bpy.data.materials.new('men')


def export(kind, looks, arm, bones, file=''):
    """Every variant is a model of its own: Name, Name.1, Name.2..."""
    out = []
    for name, variants in looks.items():
        if not name.startswith(tuple(only.split(','))):
            continue
        for i, build in enumerate(variants):
            full = name if i == 0 else f'{name}.{i}'
            c = scene.collection(full)
            c['size'] = {**dress.SIZE, **horse.SIZE}.get(name, 1.0)
            for q in range(4):
                l = scene.collection(f'{full}_{q}', c)
                o = kit.to_blender(build(q), f'{full}.body.{q}', {'men': mat}, bones, l, game=True)
                o['part'] = 'body'
                o.modifiers.new(arm.name, 'ARMATURE').object = arm
            out.append(c)
    if out:
        finish(out, family='men', name=(file or {'man': 'men', 'horse': 'horses'}[kind]) + only.replace(',', '+'), kind=kind, atlas='men', sheet=False)


if part in ('', 'soldiers'):
    export('man', {k: v for k, v in dress.LOOKS.items() if k not in PEOPLE and k not in LANDS5}, arm, skel.BONES)
if part in ('', 'people'):
    export('man', {k: v for k, v in dress.LOOKS.items() if k in PEOPLE}, arm, skel.BONES, 'people')
if part in ('', 'five'):
    export('man', LANDS5, arm, skel.BONES, 'five')
if part in ('', 'beasts'):                      # and the picture all of them share
    stable = skel.armature('Horse', horse.BONES, horse.PARENT, horse.JOINT, horse.TAILS)
    for name, variants in horse.MOVES.items():
        for i, m in enumerate(variants):
            act = skel.action(stable, name if i == 0 else f'{name}.{i}', m.solved, {'metres': m.metres, 'seconds': m.seconds, 'of': 'Horse'}, horse.BONES, horse.PARENT, horse.JOINT, loop=m.loop)
    export('horse', horse.LOOKS, stable, horse.BONES)
    flock = skel.armature('Bird', horse.yard.BONES, horse.yard.PARENT, horse.yard.JOINT, horse.yard.TAILS)
    for name, variants in horse.yard.FLOCK.items():
        for i, m in enumerate(variants):
            skel.action(flock, name if i == 0 else f'{name}.{i}', m.solved, {'metres': m.metres, 'seconds': m.seconds, 'of': 'Bird'}, horse.yard.BONES, horse.yard.PARENT, horse.yard.JOINT, loop=m.loop)
    export('horse', horse.yard.BIRDS, flock, horse.yard.BONES, 'birds')
    atlas('men', 'men', *paint.atlas(folder('men')))

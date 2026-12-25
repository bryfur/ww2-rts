"""All men, for the game: one file with every model, one skeleton with all movements, and the shared atlas `men`.
    tools/assets/blender tools/assets/men/men.py                 # everything
    tools/assets/blender tools/assets/men/men.py --only German   # only models whose names begin so (more with a comma between), to try
    tools/assets/blender tools/assets/men/men.py --near German    # the men of an army (or of several, with commas) as one sees them from near by (near.py), with the page of textures they share
    tools/assets/blender tools/assets/men/men.py --part people   # one of four parts: soldiers, five (Italy, Britain of 1936, Spain, special dress), people, beasts (with the atlas)"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
sys.path.append(os.path.join(here, '..'))
import bpy
from common import scene, finish, atlas
from common.finish import folder, remember, picture as finish_picture
import kit, skel, moves, paint, dress, horse

args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
only = args[args.index('--only') + 1] if '--only' in args else ''
part = args[args.index('--part') + 1] if '--part' in args else ''        # soldiers, five, people or beasts: four runs, since one of all takes too long
army = args[args.index('--near') + 1] if '--near' in args else ''
PEOPLE, LANDS5 = {**dress.civil.LOOKS, **dress.services.LOOKS, **dress.g.PROPS}, dress.LANDS5
scene.clean()
arm = skel.armature()
for name, variants in moves.MOVES.items() if part != 'beasts' else ():
    for i, m in enumerate(variants):
        skel.action(arm, name if i == 0 else f'{name}.{i}', m.solve(), {'metres': m.metres, 'seconds': m.seconds, 'of': 'Man', **m.more}, loop=m.loop)
mat = bpy.data.materials.new('men')


def export(kind, looks, arm, bones, file='', sheet='men', levels=4):
    """Every variant is a model of its own: Name, Name.1, Name.2..."""
    out = []
    for name, variants in looks.items():
        if not name.startswith(tuple(only.split(','))):
            continue
        for i, build in enumerate(variants):
            full = name if i == 0 else f'{name}.{i}'
            c = scene.collection(full)
            c['size'] = {**dress.SIZE, **horse.SIZE}.get(name, 1.0)
            for q in range(levels):
                l = scene.collection(f'{full}_{q}', c)
                o = kit.to_blender(build(q), f'{full}.body.{q}', {'men': mat}, bones, l, game=True)
                o['part'] = 'body'
                o.modifiers.new(arm.name, 'ARMATURE').object = arm
            out.append(c)
    if out:
        finish(out, family='men', name=(file or {'man': 'men', 'horse': 'horses'}[kind]) + only.replace(',', '+'), kind=kind, atlas=sheet, sheet=False)


if army:
    import glob, armies
    remember.more += [os.path.abspath(f) for f in glob.glob(os.path.join(here, 'sewn', '*.npz')) + [os.path.join(here, 'base', 'body.npz')]]        # made again when these change
    for one in army.split(','):
        if one == 'Horses':                     # and mules: stud.py
            import stud
            arm.name = 'unused'
            w, looks, kind = stud.Herd(stud.NAMES), horse.LOOKS, 'horse'
            bones, frame_ = horse.BONES, skel.armature('Horse', horse.BONES, horse.PARENT, horse.JOINT, horse.TAILS)
            for act in list(bpy.data.actions):
                bpy.data.actions.remove(act)
            for name, variants in horse.MOVES.items():
                for i, m in enumerate(variants):
                    skel.action(frame_, name if i == 0 else f'{name}.{i}', m.solved, {'metres': m.metres, 'seconds': m.seconds, 'of': 'Horse'}, horse.BONES, horse.PARENT, horse.JOINT, loop=m.loop)
        else:
            w, looks, kind, bones, frame_ = armies.ARMIES[one](), dress.LOOKS, 'man', skel.BONES, arm
        painted = w.pictures(one)               # first: the tints of the men are reckoned against the page
        only = ''
        export(kind, w.looks(looks), frame_, bones, 'near_' + one.lower(), 'men_' + one.lower(), 5)
        pictures = []
        for name, p in zip(('base', 'surface'), painted):
            pictures.append(os.path.join(folder('men'), f'near_{one.lower()}.{name}.png'))
            finish_picture(pictures[-1], p[::-1])
        atlas('men_' + one.lower(), 'men', *pictures, fine=True)
        for c in list(bpy.data.collections):    # room for the next
            for o in list(c.objects):
                bpy.data.objects.remove(o)
            bpy.data.collections.remove(c)
        for me in list(bpy.data.meshes):
            if not me.users:
                bpy.data.meshes.remove(me)
    sys.exit()
import armies, stud
near_by = {k for looks in armies.PAGES.values() for k in looks} | set(stud.NAMES)         # what is left here: things for the hands, cows, birds
if part in ('', 'soldiers'):
    export('man', {k: v for k, v in dress.LOOKS.items() if k not in near_by and k not in PEOPLE and k not in LANDS5}, arm, skel.BONES)
if part in ('', 'people'):
    export('man', {k: v for k, v in dress.LOOKS.items() if k in PEOPLE and k not in near_by}, arm, skel.BONES, 'people')
if part in ('', 'five'):
    export('man', {k: v for k, v in LANDS5.items() if k not in near_by}, arm, skel.BONES, 'five')
if part in ('', 'beasts'):                      # and the picture all of them share
    stable = skel.armature('Horse', horse.BONES, horse.PARENT, horse.JOINT, horse.TAILS)
    for name, variants in horse.MOVES.items():
        for i, m in enumerate(variants):
            act = skel.action(stable, name if i == 0 else f'{name}.{i}', m.solved, {'metres': m.metres, 'seconds': m.seconds, 'of': 'Horse'}, horse.BONES, horse.PARENT, horse.JOINT, loop=m.loop)
    export('horse', {k: v for k, v in horse.LOOKS.items() if k not in near_by}, stable, horse.BONES)
    flock = skel.armature('Bird', horse.yard.BONES, horse.yard.PARENT, horse.yard.JOINT, horse.yard.TAILS)
    for name, variants in horse.yard.FLOCK.items():
        for i, m in enumerate(variants):
            skel.action(flock, name if i == 0 else f'{name}.{i}', m.solved, {'metres': m.metres, 'seconds': m.seconds, 'of': 'Bird'}, horse.yard.BONES, horse.yard.PARENT, horse.yard.JOINT, loop=m.loop)
    export('horse', horse.yard.BIRDS, flock, horse.yard.BONES, 'birds')
    atlas('men', 'men', *paint.atlas(folder('men')))

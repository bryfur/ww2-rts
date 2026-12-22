"""Pictures to judge a model by: side, front, above, three quarters, firing and on the road, beside a man. Not the team's sheet."""
import bpy, numpy as np, os
from kit import *

def dummy():
    """A man 1.75 m tall, only to measure by."""
    m = bpy.data.materials.new('man'); m.use_nodes = True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.16, .15, .13, 1)
    M = Model('man', {'man': lambda: m}); p = M.part('man')
    for s in (-1, 1): p.tube((0, .10 * s, 0), (0, .10 * s, .86), .06, 'man', .085, 8), p.tube((0, .25 * s, .85), (0, .20 * s, 1.42), .04, 'man', .055, 8), p.box(-.08, .18, .10 * s - .05, .10 * s + .05, 0, .08, 'man')
    p.turned((0, 0, .82), (0, 0, 1.50), [(0, .15), (.3, .14), (.8, .19), (1, .08)], 'man', 10)
    p.lathe([(0, .05), (.05, .09), (.15, .115), (.25, .07), (.265, 0)], 10, 'man', Matrix.Translation((0, 0, 1.485)) @ Matrix.Rotation(-pi / 2, 4, 'Y'))
    M.build(levels=())
    o = M.objects['man']; bpy.context.scene.collection.objects.link(o)
    bpy.data.collections.remove(M.near); bpy.data.collections.remove(M.collection)
    return o

def pose(M, road=False, elev=0, folded=None):
    for p in M.parts:
        o = M.objects[p.name]
        if not hasattr(p, 'rest'): p.rest = o.matrix_basis.copy()
        o.matrix_basis = p.rest
        st = p.props.get('stow')
        if road and st:
            from mathutils import Euler
            o.matrix_basis = Matrix.Translation(V(st[:3])) @ p.rest @ Euler([radians(a) for a in st[3:]], 'XYZ').to_matrix().to_4x4()
        elif p.name == 'gun' and elev and not road: o.matrix_basis = p.rest @ Matrix.Rotation(-radians(elev), 4, 'Y')
    bpy.context.view_layer.update()

def studio(w, h, ground=(.17, .155, .095)):
    if 'cam' in bpy.data.objects: return bpy.data.objects['cam']
    s = bpy.context.scene
    import mats
    from common import scene
    scene.gpu(); s.cycles.samples, s.cycles.use_denoising = 10, True
    s.render.resolution_x, s.render.resolution_y = w, h
    s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'; s.view_settings.exposure = .35
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (.42, .52, .68, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .9
    sun = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN')); s.collection.objects.link(sun)
    sun.data.energy, sun.data.color, sun.data.angle = 4.2, (1, .93, .82), .02
    sun.matrix_world = look((0, 0, 0), (.35, .62, .70)) @ Matrix.Rotation(pi / 2, 4, 'Y')
    g = bpy.data.meshes.new('ground'); g.from_pydata([(-60, -60, 0), (60, -60, 0), (60, 60, 0), (-60, 60, 0)], [], [(0, 1, 2, 3)])
    m = bpy.data.materials.new('ground'); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = (*ground, 1); b.inputs['Roughness'].default_value = 1
    g.materials.append(m); s.collection.objects.link(bpy.data.objects.new('ground', g))
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); s.collection.objects.link(cam); s.camera = cam
    cam.data.clip_end = 5000
    return cam

def shoot(cam, eye, to, path, ortho=None, lens=60):
    d = V(to) - V(eye)
    cam.matrix_world = look(eye, to) @ Matrix(((0, 0, -1, 0), (-1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))
    cam.data.type = 'ORTHO' if ortho else 'PERSP'
    if ortho: cam.data.ortho_scale = ortho
    else: cam.data.lens = lens
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)

def join(files, cols, out):
    ims = []
    for f in files:
        i = bpy.data.images.load(f); i.colorspace_settings.name = 'Non-Color'
        a = np.empty(len(i.pixels), 'f4'); i.pixels.foreach_get(a); ims.append(a.reshape(i.size[1], i.size[0], 4)); bpy.data.images.remove(i)
    h, w = ims[0].shape[:2]
    rows = (len(ims) + cols - 1) // cols
    s = np.zeros((rows * h, cols * w, 4), 'f4'); s[..., 3] = 1
    for k, a in enumerate(ims):
        r, c = rows - 1 - k // cols, k % cols
        s[r * h:r * h + h, c * w:c * w + w] = a
    o = bpy.data.images.new('sheet', cols * w, rows * h); o.colorspace_settings.name = 'Non-Color'
    o.pixels.foreach_set(s.ravel()); o.filepath_raw = out; o.file_format = 'PNG'; o.save()
    for f in files: os.remove(f)

def sheet(M, elev=20, size=None, out=None, man=(-1.3, 1.7), views=None):
    """Six pictures: left side, front, above; three quarters from the front, from behind, and on the road."""
    out = out or os.path.join(os.getcwd(), 'shots', M.name + '.png'); os.makedirs(os.path.dirname(out), exist_ok=True)
    cam = studio(640, 460)
    d = bpy.data.objects.get('man') or dummy(); d.location = (*man, 0)
    pts = [o.matrix_world @ V(c) for o in M.objects.values() for c in o.bound_box]
    lo = V([min(p[i] for p in pts) for i in range(3)]); hi = V([max(p[i] for p in pts) for i in range(3)])
    c, L = (lo + hi) / 2, size or max((hi - lo).x, (hi - lo).y, 1.4 * (hi - lo).z, 2.2)
    f = []
    def go(name, eye, to, **k): f.append(f'{out[:-4]}.{name}.png'); shoot(cam, eye, to, f[-1], **k)
    road = any('stow' in p.props for p in M.parts)
    pose(M); z = max(c.z, .7)
    go('a', (c.x, 40, z), (c.x, 0, z), ortho=L * 1.12)
    go('b', (40, 0, z), (0, 0, z), ortho=max(L * .7, 3))
    go('c', (c.x, -.01, 60), (c.x, 0, 0), ortho=L * 1.12)
    pose(M, elev=elev); r = L * .84 + .9
    go('d', (c.x + r * 1.15, r * .95, r * .75), (c.x + .1 * L, 0, z * .8), lens=50)
    go('e', (c.x - r * 1.15, -r * .75, r * .85), (c.x, 0, z * .7), lens=50)
    if road: pose(M, road=True)
    go('g', (c.x - r * .95, r * 1.1, r * .6), (c.x - .05 * L, 0, z * .7), lens=50)
    pose(M)
    for i in (1, 2, 3):                                         # the coarser levels, large as life
        c_ = next((k for k in M.collection.children if k.name.endswith(f'_{i}')), None)
        if not c_: continue
        M.near.hide_render, c_.hide_render = True, False
        go(f'l{i}', (c.x + r * 1.15, r * .95, r * .75), (c.x + .1 * L, 0, z * .8), lens=52)
        M.near.hide_render, c_.hide_render = False, True
        print(f'level {i}:', sum(M.tri(o) for o in c_.objects), {o['part']: M.tri(o) for o in c_.objects})
    join(f, 3, out)
    t = M.triangles()
    print('SHEET', out, 'triangles', sum(t.values()), t, 'size', [round(v, 2) for v in hi - lo], 'from', [round(v, 2) for v in lo], 'to', [round(v, 2) for v in hi])

def run(*makers, name=None, kind='gun', size=1024, far=None, **k):
    """What every script ends with: `--look` makes my own quick pictures, otherwise the models are finished for the game."""
    import sys, mats
    from common import scene
    scene.clean()
    made = [m() for m in makers]
    if '--look' in sys.argv:
        for m in made:
            for o in made:
                o.near.hide_render = o is not m
            sheet(m, **k)
        return
    from common import finish
    finish([m.collection for m in made], 'guns', name=name or made[0].name, kind=kind, size=size, far=far)

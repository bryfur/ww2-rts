"""Pictures of a vehicle: from the player's height, the front, the side, the top, the rear, beside a man of 1.75 m."""
import bpy, math, os, sys
from mathutils import Vector as V

LIGHT = None


def stage():
    s = bpy.context.scene
    s.render.engine = 'CYCLES'; s.cycles.samples = 48; s.cycles.use_denoising = True
    try:
        p = bpy.context.preferences.addons['cycles'].preferences; p.compute_device_type = 'OPTIX'; p.get_devices()
        for d in p.devices: d.use = d.type == 'OPTIX'
        s.cycles.device = 'GPU'
    except Exception as e: print('no OptiX', e)
    s.view_settings.view_transform = 'Standard'; s.view_settings.exposure = 0
    s.render.film_transparent = False; s.render.image_settings.file_format = 'PNG'
    w = bpy.data.worlds.new('sky'); s.world = w; w.use_nodes = True; b = w.node_tree.nodes['Background']; b.inputs[0].default_value = (.62, .72, .88, 1); b.inputs[1].default_value = .75
    sun = bpy.data.lights.new('sun', 'SUN'); sun.energy = 3.6; sun.angle = .02; sun.color = (1, .95, .86)
    o = bpy.data.objects.new('sun', sun); o.rotation_euler = (math.radians(42), math.radians(8), math.radians(128)); s.collection.objects.link(o)
    me = bpy.data.meshes.new('ground'); me.from_pydata([(-60, -60, 0), (60, -60, 0), (60, 60, 0), (-60, 60, 0)], [], [(0, 1, 2, 3)])
    g = bpy.data.objects.new('ground', me); s.collection.objects.link(g)
    m = bpy.data.materials.new('ground'); m.use_nodes = True; m.node_tree.nodes['Principled BSDF'].inputs[0].default_value = (.16, .17, .075, 1); m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = 1
    me.materials.append(m)


def done(M, length, extra=()):
    """what every script ends with: --draft: only my own pictures; else unwrap, bake, reduce, check and export with common/"""
    M.build(); n = {k: m.triangles() for k, m in M.parts.items()}
    print('TRIANGLES', M.name, M.triangles(), n, {of: 1 + sum(c[1] == of for c in M.copies) for of in {c[1] for c in M.copies}})
    if '--look' in sys.argv:
        for k in (1, 2, 3):
            for o in M.levels[k].objects: o.hide_render = True
    if '--look' in sys.argv: sheet(M.name, M.materials, length, extra=extra); return
    here = os.path.dirname(os.path.abspath(__file__)); own = os.path.join(here, '..')
    sys.path.insert(0, own if os.path.isdir(os.path.join(own, 'common')) else os.path.join(here, '../../../../assets/tools/assets'))
    from common import finish
    if not bpy.context.scene.world: bpy.context.scene.world = bpy.data.worlds.new('world')
    finish([M.name], 'allies', kind=M.kind, **({'size': M.size} if M.size else {}))


def man(pos):
    """a plain figure, only for the size"""
    import kit
    m = kit.Mesh('man')
    with m.of('canvas'), m.at(pos):
        for y in (-.10, .10): m.lathe([(.055, 0), (.075, .45), (.09, .85)], 8)if False else None
        with m.at((0, -.10, 0)): m.lathe([(.06, 0), (.075, .45), (.09, .86)], 8)
        with m.at((0, .10, 0)): m.lathe([(.06, 0), (.075, .45), (.09, .86)], 8)
        with m.at(scale=(.62, 1, 1)): m.lathe([(.18, .82), (.17, 1.05), (.22, 1.38), (.10, 1.48), (.06, 1.52)], 12)
        m.lathe([(.05, 1.50), (.10, 1.58), (.105, 1.66), (.07, 1.73), (0, 1.75)], 12)
        for y in (-.26, .26):
            with m.at((0, y, 0)): m.lathe([(.04, .78), (.05, 1.1), (.055, 1.40)], 6)
    return m


def shoot(path, target, direction, width, ortho=False, res=(900, 640), lens=70):
    s = bpy.context.scene; c = bpy.data.cameras.new('c'); o = bpy.data.objects.new('c', c); s.collection.objects.link(o)
    t = V(target); d = V(direction).normalized()
    if ortho: c.type = 'ORTHO'; c.ortho_scale = width; o.location = t + d * max(30, width * 1.2)
    else: c.lens = lens; o.location = t + d * (width * lens / 36)
    c.clip_end = 4000
    o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
    s.camera = o; s.render.resolution_x, s.render.resolution_y = res; s.render.filepath = path
    bpy.ops.render.render(write_still=True); bpy.data.objects.remove(o)


def sheet(name, materials, length=5, out='shots/assets', mid=0.9, extra=()):
    """views into out/name_*.png and all together into out/name.png"""
    os.makedirs(out, exist_ok=True); stage(); L = length
    for q in materials.values():                                    # what is seen from behind is inside out: magenta
        t = q.node_tree; o = next(n for n in t.nodes if n.type == 'OUTPUT_MATERIAL'); b = next(n for n in t.nodes if n.type == 'BSDF_PRINCIPLED')
        g, e, x = t.nodes.new('ShaderNodeNewGeometry'), t.nodes.new('ShaderNodeEmission'), t.nodes.new('ShaderNodeMixShader'); e.inputs[0].default_value = (1, 0, .8, 1); e.inputs[1].default_value = 2
        t.links.new(g.outputs['Backfacing'], x.inputs[0]); t.links.new(b.outputs[0], x.inputs[1]); t.links.new(e.outputs[0], x.inputs[2]); t.links.new(x.outputs[0], o.inputs[0])
    m = bpy.data.objects.new('man', man((L * .05, L * .5 + .4, 0)).data(materials)); bpy.context.scene.collection.objects.link(m)
    views = [('a', (0, 0, mid * .7), (1, .75, .75), L * 1.25, False), ('b', (0, 0, mid * .7), (-1, -.75, .80), L * 1.25, False),
             ('side', (0, 0, mid), (0, 1, 0.0001), L * 1.12, True), ('front', (0, 0, mid * 1.15), (1, 0, 0.0001), L * .95, True),
             ('top', (0, 0, 0), (0, .001, 1), L * 1.12, True), ('rear', (0, 0, mid * 1.2), (-1, 0, .0001), L * .95, True)] + list(extra)
    files = []
    for k, t, d, w, o in views:
        f = os.path.abspath(f'{out}/{name}_{k}.png'); m.hide_render = k in ('top', 'side'); shoot(f, t, d, w, o); files.append(f)
    join(files, os.path.abspath(f'{out}/{name}.png'), 2)


def join(files, out, cols):
    import numpy as np
    ims = []
    for f in files:
        i = bpy.data.images.load(f); w, h = i.size; a = np.empty(w * h * 4, np.float32); i.pixels.foreach_get(a); ims.append(a.reshape(h, w, 4)); os.remove(f)
    h, w = max(a.shape[0] for a in ims), max(a.shape[1] for a in ims); rows = -(-len(ims) // cols)
    S = np.ones((h * rows, w * cols, 4), np.float32) * .5
    for k, a in enumerate(ims):
        r, c = k // cols, k % cols; y = h * (rows - 1 - r); S[y:y + a.shape[0], c * w:c * w + a.shape[1]] = a
    i = bpy.data.images.new('sheet', w * cols, h * rows); i.pixels.foreach_set(S.ravel()); i.filepath_raw = out; i.file_format = 'PNG'; i.save()
    print('SHEET', out)


def args(): return sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []

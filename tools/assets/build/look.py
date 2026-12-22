# Pictures of our models to judge them by: tools/assets/blender tools/assets/build/look.py MODULE MODEL[,MODEL...] [views|levels|game|yard]
# Writes small pictures to shots/look/; tools/assets/build/paste.py joins them to a sheet with captions (plain python, any machine).
import sys, os, math, importlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector
from kit import Mesh, material, cycles
OUT = os.getcwd() + '/shots/look'

def stage(sky=.75, sun=3.6):
    s = bpy.context.scene
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    cycles(14, 1); s.view_settings.view_transform = 'Standard'; s.render.film_transparent = False
    s.render.image_settings.file_format = 'PNG'; s.render.resolution_percentage = 100
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; b = w.node_tree.nodes['Background']; b.inputs[0].default_value = (.60, .72, .90, 1); b.inputs[1].default_value = sky
    l = bpy.data.lights.new('sun', 'SUN'); l.energy = sun; l.color = (1, .945, .85); l.angle = .012; o = bpy.data.objects.new('sun', l); o.rotation_euler = (math.radians(48), 0, math.radians(38)); s.collection.objects.link(o)
    c = bpy.data.cameras.new('cam'); o = bpy.data.objects.new('cam', c); s.collection.objects.link(o); s.camera = o; c.clip_end = 20000
def ground(size=400, col=((.115, .13, .045), (.20, .19, .075))):
    me = bpy.data.meshes.new('ground'); me.from_pydata([(-size, -size, 0), (size, -size, 0), (size, size, 0), (-size, size, 0)], [], [(0, 1, 2, 3)]); o = bpy.data.objects.new('ground', me); bpy.context.scene.collection.objects.link(o)
    m = bpy.data.materials.new('ground'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; g = N.new('ShaderNodeNewGeometry'); n = N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = .35; n.inputs['Detail'].default_value = 9; r = N.new('ShaderNodeMix'); r.data_type = 'RGBA'
    r.inputs[6].default_value = (*col[0], 1); r.inputs[7].default_value = (*col[1], 1); L.new(g.outputs['Position'], n.inputs['Vector']); L.new(n.outputs[0], r.inputs[0]); L.new(r.outputs[2], N['Principled BSDF'].inputs['Base Color']); N['Principled BSDF'].inputs['Roughness'].default_value = 1; N['Principled BSDF'].inputs['Specular IOR Level'].default_value = 0; me.materials.append(m)
def man(x, y):                                                          # 1.75 m, only for scale
    m = Mesh(0); c = (.16, .15, .12)
    for sx in (-.1, .1): m.pole((x + sx, y, 0), (x + sx, y, .85), .07, .09, 6, 'flat', c)
    m.pole((x, y, .8), (x, y, 1.45), .17, .20, 8, 'flat', c); m.pole((x, y, 1.45), (x, y, 1.55), .06, .06, 6, 'flat', (.5, .33, .24)); m.pole((x, y, 1.52), (x, y, 1.75), .09, .08, 8, 'flat', (.5, .33, .24))
    for sx in (-.26, .26): m.pole((x + sx, y, .8), (x + sx * .85, y, 1.42), .045, .06, 6, 'flat', c)
    return m.object('man', bpy.context.scene.collection)
def shoot(name, target, dist, yaw, tilt, w=640, h=400, fov=.70, ortho=None):
    """yaw: 0 looks at the front; tilt: degrees down; fov is that of the game (vertical, radians)."""
    s = bpy.context.scene; o = s.camera; c = o.data; y, t = math.radians(yaw), math.radians(tilt); v = Vector((math.sin(y) * math.cos(t), -math.cos(y) * math.cos(t), math.sin(t)))
    o.location = Vector(target) + v * dist; o.rotation_euler = v.to_track_quat('Z', 'Y').to_euler() if tilt < 89 else (0, 0, y); c.sensor_fit = 'VERTICAL'; c.type = 'ORTHO' if ortho else 'PERSP'; c.clip_start = max(.1, dist * .02)
    if ortho: c.ortho_scale = ortho
    else: c.angle = fov
    s.render.resolution_x, s.render.resolution_y = w, h; s.render.filepath = f'{OUT}/{name}.png'; bpy.ops.render.render(write_still=True)
def show(col, level=None, at=(0, 0, 0), turn=0.0):
    """Puts copies of a model's level on the stage, shares the mesh."""
    o = bpy.data.objects[f'{col.name}_{level or 0}']; q = bpy.data.objects.new('i', o.data); q.location = at; q.rotation_euler = (0, 0, turn); bpy.context.scene.collection.objects.link(q); return q
def clear():
    for o in [o for o in bpy.data.objects if o.name.split('.')[0] in ('i', 'man')]: bpy.data.objects.remove(o)
def size(col): b = bpy.data.objects[col.name + '_0'].bound_box; return [max(p[i] for p in b) - min(p[i] for p in b) for i in range(3)], max(p[2] for p in b)
def views(c, man_=True):
    d, top = size(c); r = math.hypot(d[0], d[1]); show(c); n = c.name; o = (0, 0, top * .45)
    bpy.data.objects['ground'].location.z = -c.get('shown', 0)          # what goes below the ground is shown over lower ground
    if man_: man(-d[0] * .5 - 1.2, -d[1] * .5 - .6)
    shoot(n + '_front', (0, 0, top / 2), 60, 0, 0, ortho=max(top * 1.25, d[0] * .85)); shoot(n + '_side', (0, 0, top / 2), 60, 90, 0, ortho=max(top * 1.25, d[0] * .85)); shoot(n + '_above', (0, 0, 0), 60, 0, 90, ortho=max(d[1] * 1.25, d[0] * .85))
    shoot(n + '_34', o, max(r, top * 1.2) * 1.55, -35, 25, 960, 600); shoot(n + '_34b', o, max(r, top * 1.2) * 1.55, 145, 45, 960, 600); clear()
def levels(c):
    d, top = size(c); r = max(math.hypot(d[0], d[1]), top * 1.2)
    for l in range(4): show(c, l); shoot(f'{c.name}_l{l}', (0, 0, top * .4), r * 1.6, -35, 35, 480, 320); clear()
def parade(M, name, gap, across, tilt=30, yaw=-20, w=1900, h=1100, level=0, dist=None):
    """All models side by side, `across` in a row, with their names (written by paste.py from the .txt beside the picture)."""
    from bpy_extras.object_utils import world_to_camera_view; rows = math.ceil(len(M) / across); at = [(((i % across) - (across - 1) / 2) * gap, (-(i // across) + (rows - 1) / 2) * gap * 1.15, 0) for i in range(len(M))]
    for c, q in zip(M, at): show(c, level, q); 
    man(at[0][0] - gap * .45, at[0][1] - gap * .4); shoot(name, (0, 0, 2), dist or gap * across * .93, yaw, tilt, w, h, .70); cam = bpy.context.scene.camera; bpy.context.view_layer.update()
    with open(f'{OUT}/{name}.txt', 'w') as f:
        for c, q in zip(M, at): v = world_to_camera_view(bpy.context.scene, cam, Vector((q[0], q[1] - gap * .42, 0))); f.write(f'{v.x:.4f} {1 - v.y:.4f} {c.name} {len(bpy.data.objects[c.name + "_0"].data.polygons)}\n')
    clear()
def job(module, names, what):
    stage(); ground(); os.makedirs(OUT, exist_ok=True); M = importlib.import_module(module).build(names.split(',') if names != 'all' else None)
    for c in M.values():
        for o in c.all_objects: o.hide_render = True
    if 'parade' in what: g = what.split(':'); parade(list(M.values()), g[1], float(g[2]), int(g[3]), *(float(x) for x in g[4:6]), level=int(g[6]) if len(g) > 6 else 0)
    for c in M.values():
        if 'views' in what: views(c)
        if 'levels' in what: levels(c)
if __name__ == '__main__':                                              # several jobs in one run: MODULE MODELS WHAT + MODULE MODELS WHAT ...
    a = ' '.join(sys.argv[sys.argv.index('--') + 1:])
    for q in a.split('+'):
        w = q.split()
        if w[0] == 'paint': import tex; tex.paint(os.getcwd() + '/out/assets/build'); [bpy.data.images.remove(i) for i in list(bpy.data.images) if i.name.startswith('build')]
        elif w[0] == 'run': bpy.ops.wm.read_factory_settings(use_empty=True); sys.argv[sys.argv.index('--') + 1:] = w[2:]; exec(compile(open(os.path.dirname(os.path.abspath(__file__)) + '/' + w[1]).read(), w[1], 'exec'), {'__file__': os.path.abspath(__file__), '__name__': '__main__'})
        else: bpy.ops.wm.read_factory_settings(use_empty=True); job(*w)
        print('done', q, flush=True)

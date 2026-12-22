"""Pictures of a vehicle to judge it by: from in front, the side, above, behind; three quarters from the player's height, beside a man; all levels."""
import bpy, math, os
from mathutils import Vector
import paint


def man(col, at):
    """A plain figure 1.75 m tall, only to measure by."""
    import kit
    v = kit.Vehicle('man', 0); p = v.part('man')
    p.lathe([(1.50, .05), (1.54, .085), (1.62, .10), (1.70, .085), (1.75, .03), (1.75, 0)], 10, mat='cloth'); p.box(-.12, .12, -.21, .21, .88, 1.48, 'cloth', top=(-.09, .09, -.18, .18))
    for s in (1, -1): p.cyl((0, s * .11, .9), (0, s * .12, 0), .09, 8, 'cloth', r2=.065); p.cyl((0, s * .24, 1.42), (.03, s * .29, .80), .055, 6, 'cloth', r2=.045)
    o = bpy.data.objects.new('man', kit.mesh_of(p, 'main')); col.objects.link(o); o.location = at


def stage():
    import kit
    s = bpy.context.scene; s.render.engine = 'CYCLES'
    p = bpy.context.preferences.addons['cycles'].preferences                       # the graphics card where there is one
    try: p.compute_device_type = 'OPTIX'; p.get_devices(); cards = [d for d in p.devices if d.type == 'OPTIX']
    except TypeError: cards = []
    for d in p.devices if cards else (): d.use = d.type == 'OPTIX'
    if cards: s.cycles.device = 'GPU'
    s.cycles.samples = 32 if cards else 12; s.cycles.use_denoising = True; s.render.threads_mode = 'FIXED'; s.render.threads = 4
    s.view_settings.view_transform = 'Standard'; s.view_settings.exposure = 0
    c = kit.collection('stage'); w = bpy.data.worlds.new('sky'); s.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .68, .90, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .75
    sun = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN')); c.objects.link(sun); sun.data.energy = 4.6; sun.data.angle = .01; sun.data.color = (1, .95, .87); sun.rotation_euler = (math.radians(42), 0, math.radians(-125))
    me = bpy.data.meshes.new('ground'); me.from_pydata([(-300, -300, 0), (300, -300, 0), (300, 300, 0), (-300, 300, 0)], [], [(0, 1, 2, 3)]); g = bpy.data.objects.new('floor', me); c.objects.link(g)
    m = bpy.data.materials.new('field'); m.use_nodes = True; n = paint.Nodes(m.node_tree); geo = m.node_tree.nodes.new('ShaderNodeNewGeometry').outputs[0]
    n.put(m.node_tree.nodes['Principled BSDF'].inputs['Base Color'], n.mix(paint.lin((.42, .45, .27)), paint.lin((.52, .47, .32)), n.step(n.noise(geo, .8, 5), .4, .6))); m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = 1
    me.materials.append(m)
    return c


def shot(path, eye, look, w, h, lens=None, ortho=None):
    s = bpy.context.scene; cam = bpy.data.objects.get('cam')
    if not cam: cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); s.collection.objects.link(cam); cam.data.clip_end = 5000
    eye, look = Vector(eye), Vector(look); d = look - eye; cam.location = eye
    cam.rotation_euler = (0, 0, 0) if abs(d.normalized().z) > .999 else d.to_track_quat('-Z', 'Y').to_euler()
    cam.data.type = 'ORTHO' if ortho else 'PERSP'
    if ortho: cam.data.ortho_scale = ortho
    if lens: cam.data.lens = lens
    s.camera = cam; s.render.resolution_x, s.render.resolution_y, s.render.resolution_percentage = w, h, 62; s.render.filepath = path; s.render.image_settings.file_format = 'PNG'; bpy.ops.render.render(write_still=True)


def sheet(name, levels, out, args):
    os.makedirs(out, exist_ok=True); c = stage()
    def vis(L, on):
        for o in levels[L][1].objects: o.hide_render = not on
    if 'open' in args:                                           # with the hatches open, as `stow` says
        for ob in levels[0][2].values():
            if 'stow' in ob: q = list(ob['stow']); ob.location = ob.location + Vector(q[:3]); ob.rotation_euler = [math.radians(a) for a in q[3:]]
        bpy.context.view_layer.update()
    pts = [o.matrix_world @ v.co for o in levels[0][2].values() if not o['part'].startswith('antenna') for v in o.data.vertices]
    hi = Vector(max(p[i] for p in pts) for i in range(3)); lo = Vector(min(p[i] for p in pts) for i in range(3)); mid = (hi + lo) / 2; L = max(hi.x - lo.x, 1.7 * hi.z + .5); D = 60
    for k in range(4): vis(k, k == 0)
    p = lambda k: os.path.join(os.path.abspath(out), f'{name}_{k}.png')
    only = [a[5:].split(',') for a in args if a.startswith('only=')]; want = lambda k: not only or k in only[0]
    man(c, (0, 99, 0)); fig = bpy.data.objects['man']; o = L * 1.08
    if want('side'): shot(p('side'), (mid.x, D, hi.z / 2), (mid.x, 0, hi.z / 2), 900, 520, ortho=o)
    if want('top'): shot(p('top'), (mid.x, 0, D), (mid.x, 0, 0), 900, 520, ortho=o)
    fig.location = (0, hi.y + .8, 0)
    if want('front'): shot(p('front'), (D, .4, hi.z / 2), (0, .4, hi.z / 2), 900, 520, ortho=o)
    if want('rear'): shot(p('rear'), (-D, .4, hi.z / 2), (0, .4, hi.z / 2), 900, 520, ortho=o)
    fig.location = (hi.x * .5, hi.y + 1.0, 0); dist = L * 2.9
    def orbit(yaw, tilt, d): a, e = math.radians(yaw), math.radians(tilt); return Vector((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e))) * d + Vector((mid.x, 0, hi.z * .4))
    at = (mid.x, .2, hi.z * .42)
    if want('q1'): shot(p('q1'), orbit(38, 32, dist), at, 1350, 900, lens=78)
    if want('q2'): shot(p('q2'), orbit(218, 42, dist), at, 1350, 900, lens=78)
    fig.location = (0, 99, 0)
    if want('levels'):
        for k in range(4):
            vis(k, True)
            for ob in levels[k][1].objects:
                if not ob.parent: ob.location.y += (hi.y * 2 + 1.6) * (1.5 - k)
        shot(p('levels'), orbit(20, 38, L * 6.3), (mid.x, 0, .4), 1800, 640, lens=66)

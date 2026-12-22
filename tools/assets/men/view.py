"""Pictures for judging: a scene with sun, sky and ground, and rows of figures."""
import math
import bpy
import numpy as np
from mathutils import Matrix, Vector


def scene(w=1920, h=1080, samples=48, ground='#5b5a3c', sun=(42, 215), strength=3.4, sky=0.55):
    s = bpy.context.scene
    s.render.engine = 'CYCLES'
    pr = bpy.context.preferences.addons['cycles'].preferences
    pr.compute_device_type = 'OPTIX'
    pr.get_devices()
    for d in pr.devices:
        d.use = d.type == 'OPTIX'
    s.cycles.device = 'GPU'
    s.cycles.samples, s.cycles.use_denoising = samples, True
    s.render.resolution_x, s.render.resolution_y, s.render.resolution_percentage = w, h, 100
    s.view_settings.view_transform = 'Standard'
    s.render.image_settings.file_format = 'PNG'
    world = bpy.data.worlds.new('sky')
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs[0].default_value = (0.62, 0.74, 0.95, 1)
    world.node_tree.nodes['Background'].inputs[1].default_value = sky
    s.world = world
    l = bpy.data.lights.new('sun', 'SUN')
    l.energy, l.angle, l.color = strength, 0.01, (1.0, 0.93, 0.80)
    o = bpy.data.objects.new('sun', l)
    o.rotation_euler = (math.radians(90 - sun[0]), 0, math.radians(sun[1]))
    s.collection.objects.link(o)
    if ground:
        from kit import srgb
        me = bpy.data.meshes.new('ground')
        me.from_pydata([(-60, -60, 0), (60, -60, 0), (60, 60, 0), (-60, 60, 0)], [], [(0, 1, 2, 3)])
        g = bpy.data.objects.new('ground', me)
        m = bpy.data.materials.new('ground')
        m.use_nodes = True
        m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (*srgb(ground), 1)
        m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = 1
        me.materials.append(m)
        s.collection.objects.link(g)
    return s


def camera(at, yaw, tilt, dist, lens=50, ortho=None):
    """Looks at `at` from that far; yaw 0 looks at a man's front, tilt is how far from above, in degrees."""
    c = bpy.data.cameras.new('cam')
    c.lens = lens
    c.clip_end = 5000
    if ortho:
        c.type, c.ortho_scale = 'ORTHO', ortho
    o = bpy.data.objects.new('cam', c)
    bpy.context.scene.collection.objects.link(o)
    y, t = math.radians(yaw), math.radians(tilt)
    d = Vector((math.cos(y) * math.cos(t), math.sin(y) * math.cos(t), math.sin(t)))
    o.location = Vector(at) + d * dist
    o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
    bpy.context.scene.camera = o
    return o


def shoot(path):
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def posed(ob, rt, at=(0, 0, 0), yaw=0.0, scale=1.0, bones=None, joint=None, name=None):
    """A copy of a figure frozen in a pose, worked out as the game does: two bones to a vertex."""
    import skel
    if bones is None and 'barrel' in ob.vertex_groups:
        import horse
        bones, joint = horse.BONES, horse.JOINT
    joint = skel.JOINT if joint is None else joint
    bones = bones or skel.BONES
    m = ob.data.copy()
    n = len(m.vertices)
    p = np.zeros(n * 3, np.float32)
    m.vertices.foreach_get('co', p)
    p = p.reshape(-1, 3).astype(float)
    w = np.zeros((n, len(bones)))
    idx = [bones.index(g.name) for g in ob.vertex_groups]
    for i, v in enumerate(m.vertices):
        for g in v.groups:
            w[i, idx[g.group]] = g.weight
    r, t = rt
    M = np.concatenate([r, (t - np.einsum('bij,bj->bi', r, joint))[..., None]], 2)
    nor = np.zeros(len(m.loops) * 3, np.float32)
    m.corner_normals.foreach_get('vector', nor)
    li = np.zeros(len(m.loops), int)
    m.loops.foreach_get('vertex_index', li)
    q = np.einsum('vb,bij,vj->vi', w, M[..., :3], p) + w @ M[..., 3]
    nn = np.einsum('vb,bij->vij', w, M[..., :3])[li]
    nn = np.einsum('vij,vj->vi', nn, nor.reshape(-1, 3))
    nn /= np.linalg.norm(nn, axis=1, keepdims=True) + 1e-9
    m.vertices.foreach_set('co', q.astype(np.float32).ravel())
    m.normals_split_custom_set(nn.tolist())
    m.update()
    o = bpy.data.objects.new(name or ob.name + ' posed', m)
    o.matrix_world = Matrix.Translation(at) @ Matrix.Rotation(math.radians(yaw), 4, 'Z') @ Matrix.Scale(scale, 4)
    bpy.context.scene.collection.objects.link(o)
    return o


def text(s, at, size=0.12, yaw=90, tilt=90):
    c = bpy.data.curves.new('t', 'FONT')
    c.body, c.size, c.align_x = s, size, 'CENTER'
    o = bpy.data.objects.new('t', c)
    o.location = at
    o.rotation_euler = (math.radians(tilt), 0, math.radians(yaw))
    m = bpy.data.materials.new('t')
    m.use_nodes = True
    m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.9, 0.88, 0.8, 1)
    c.materials.append(m)
    bpy.context.scene.collection.objects.link(o)
    return o

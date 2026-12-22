# An empty scene, collections, and small helpers for building meshes. x forward, y left, z up; metres.
import bpy, bmesh, math
from mathutils import Vector, Matrix

def clean():
    """Remove everything, so that a script run again gives the same model."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.unit_settings.system, s.unit_settings.scale_length = 'METRIC', 1
    s.view_settings.view_transform = 'Standard'
    if not s.world: s.world = bpy.data.worlds.new('World')
    gpu()
    return s

def slow():
    """Whether pictures are worked out on the processor: then fewer samples."""
    return bpy.context.scene.cycles.device == 'CPU'

def gpu():
    """Cycles on the graphics card if there is one."""
    s = bpy.context.scene
    s.render.engine = 'CYCLES'
    try:
        import addon_utils
        addon_utils.enable('cycles', default_set=True)
        p = bpy.context.preferences.addons['cycles'].preferences
        for kind in ('OPTIX', 'CUDA'):
            try: p.compute_device_type = kind
            except TypeError: continue
            p.refresh_devices()
            for d in p.devices: d.use = d.type == kind
            if any(d.use for d in p.devices): s.cycles.device = 'GPU'; return
    except KeyError: pass
    s.cycles.device = 'CPU'

def collection(name, parent=None):
    c = bpy.data.collections.new(name)
    (parent or bpy.context.scene.collection).children.link(c)
    return c

def turned(turn): return Matrix.Rotation(math.radians(turn[2]), 4, 'Z') @ Matrix.Rotation(math.radians(turn[1]), 4, 'Y') @ Matrix.Rotation(math.radians(turn[0]), 4, 'X')

def add(coll, name, mesh, at=(0, 0, 0), parent=None, turn=(0, 0, 0), **props):
    """An object for a moving part or a piece of one. `at` is its origin in the model (not relative to the parent); `turn` in degrees."""
    o = bpy.data.objects.new(name, mesh)
    coll.objects.link(o)
    o.matrix_basis = Matrix.Translation(at) @ turned(turn)
    if parent: attach(o, parent)
    for k, v in props.items(): o[k] = v
    return o

def world(o):
    """Where an object is, without waiting for the scene to be evaluated."""
    if not o.parent: return o.matrix_basis.copy()
    if o.parent_type == 'BONE': return o.matrix_world.copy()
    return world(o.parent) @ o.matrix_parent_inverse @ o.matrix_basis

def attach(o, parent):
    """Parent without moving."""
    w = world(o)
    o.parent = parent
    o.matrix_parent_inverse = Matrix.Identity(4)
    o.matrix_basis = world(parent).inverted() @ w

def place(coll, name, at, parent=None, turn=(0, 0, 0)):
    """An empty: muzzle, hitch, seat_1 ... its x points the way the thing points."""
    return add(coll, name, None, at, parent, turn)

# ---- Meshes. Each returns a new mesh around the origin; join() puts several together. ----

def mesh_of(bm, name='m', material=None, smooth=None):
    me = bpy.data.meshes.new(name)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me); bm.free()
    if material: me.materials.append(material)
    if smooth is not None: smooth_by_angle(me, smooth)
    return me

def smooth_by_angle(me, degrees=35):
    """Smooth faces, with hard edges where the surface turns by more than so much."""
    bm = bmesh.new(); bm.from_mesh(me)
    lim = math.radians(degrees)
    for f in bm.faces: f.smooth = True
    for e in bm.edges: e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(0) < lim
    bm.to_mesh(me); bm.free()
    return me

def bevelled(bm, by, least=0.3, segments=1):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bmesh.ops.bevel(bm, geom=[e for e in bm.edges if e.calc_face_angle(0) > least], offset=by, segments=segments, affect='EDGES', profile=0.5)

def box(size, at=(0, 0, 0), material=None, bevel=0.0, segments=1):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1, matrix=Matrix.Translation(at) @ Matrix.Diagonal((*size, 1)))
    if bevel: bevelled(bm, bevel, segments=segments)
    return mesh_of(bm, 'box', material, 35 if bevel else None)

def cylinder(r, length, sides=16, axis='z', at=(0, 0, 0), r2=None, material=None, bevel=0.0):
    bm = bmesh.new()
    turn = {'z': Matrix.Identity(4), 'x': Matrix.Rotation(math.pi / 2, 4, 'Y'), 'y': Matrix.Rotation(-math.pi / 2, 4, 'X')}[axis]
    bmesh.ops.create_cone(bm, cap_ends=True, segments=sides, radius1=r, radius2=r if r2 is None else r2, depth=length, matrix=Matrix.Translation(at) @ turn)
    if bevel: bevelled(bm, bevel, 0.9)
    return mesh_of(bm, 'cylinder', material, 50)

def lathe(profile, sides=16, axis='x', at=(0, 0, 0), material=None, angle=35):
    """A body turned about an axis. profile: [(along, radius)...]; ends close by themselves."""
    bm = bmesh.new()
    spot = {'x': lambda a, r, t: (a, r * math.cos(t), r * math.sin(t)), 'y': lambda a, r, t: (r * math.sin(t), a, r * math.cos(t)), 'z': lambda a, r, t: (r * math.cos(t), r * math.sin(t), a)}[axis]
    rings = [[bm.verts.new(spot(a, r, 2 * math.pi * i / sides)) for i in range(sides if r > 1e-6 else 1)] for a, r in profile]
    for p, q in zip(rings, rings[1:]):
        for i in range(sides):
            f = list(dict.fromkeys([p[i % len(p)], p[(i + 1) % len(p)], q[(i + 1) % len(q)], q[i % len(q)]]))
            if len(f) > 2: bm.faces.new(f)
    for r in (rings[0], rings[-1]):
        if len(r) > 2: bm.faces.new(r)
    bmesh.ops.translate(bm, verts=bm.verts, vec=at)
    return mesh_of(bm, 'lathe', material, angle)

def prism(outline, y0, y1, material=None, bevel=0.0):
    """An outline seen from the side, [(x, z)...], given width along y."""
    bm = bmesh.new()
    a, b = [bm.verts.new((x, y0, z)) for x, z in outline], [bm.verts.new((x, y1, z)) for x, z in outline]
    bm.faces.new(a), bm.faces.new(b[::-1])
    for i in range(len(a)):
        j = (i + 1) % len(a)
        bm.faces.new((a[i], b[i], b[j], a[j]))
    if bevel: bevelled(bm, bevel)
    return mesh_of(bm, 'prism', material, 35 if bevel else None)

def solid(verts, faces, material=None, bevel=0.0):
    """From points and faces (lists of point numbers)."""
    bm = bmesh.new()
    v = [bm.verts.new(p) for p in verts]
    for f in faces: bm.faces.new([v[i] for i in f])
    if bevel: bevelled(bm, bevel)
    return mesh_of(bm, 'solid', material, 35 if bevel else None)

def tube(points, r, sides=8, material=None):
    """A pipe, rail or handle along points."""
    bm = bmesh.new()
    pts = [Vector(p) for p in points]
    rings, up = [], None
    for i, p in enumerate(pts):
        d = ((pts[min(i + 1, len(pts) - 1)] - p).normalized() + (p - pts[max(i - 1, 0)]).normalized()).normalized()
        u = (up - d * up.dot(d)).normalized() if up else d.orthogonal().normalized()
        up, w = u, d.cross(u)
        rings.append([bm.verts.new(p + (u * math.cos(t) + w * math.sin(t)) * r) for t in (2 * math.pi * k / sides for k in range(sides))])
    for a, b in zip(rings, rings[1:]):
        for k in range(sides): bm.faces.new((a[k], a[(k + 1) % sides], b[(k + 1) % sides], b[k]))
    bm.faces.new(rings[0]), bm.faces.new(rings[-1])
    return mesh_of(bm, 'tube', material, 50)

def moved(me, at=(0, 0, 0), turn=(0, 0, 0), size=(1, 1, 1)):
    """The same mesh, scaled, turned (degrees about x, then y, then z) and moved. Changes and returns it."""
    m = Matrix.Translation(at) @ turned(turn) @ Matrix.Diagonal((*size, 1))
    me.transform(m)
    if m.determinant() < 0: me.flip_normals()
    return me

def mirrored(me, axis='y'):
    """A copy on the other side."""
    return moved(me.copy(), size=(1, -1, 1) if axis == 'y' else (-1, 1, 1))

def join(meshes, name='part'):
    """One mesh of several, keeping materials, hard edges and attributes."""
    objs = []
    for me in meshes:
        o = bpy.data.objects.new('tmp', me.copy())
        bpy.context.scene.collection.objects.link(o); objs.append(o)
    with bpy.context.temp_override(active_object=objs[0], object=objs[0], selected_objects=objs, selected_editable_objects=objs): bpy.ops.object.join()
    out = objs[0].data
    bpy.data.objects.remove(objs[0])
    out.name = name
    return out

def triangles(me): return sum(len(p.vertices) - 2 for p in me.polygons)

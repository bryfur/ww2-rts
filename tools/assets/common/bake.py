# From procedural materials to textures: unwrap, bake with Cycles, and the small far texture projected from the near model.
import bpy, bmesh, math, time
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from . import scene, bc7

UV = 'atlas'

def applied(o):
    """A copy of an object's mesh with its modifiers done (but not an armature's) in the model's own space."""
    off = [m for m in o.modifiers if m.type == 'ARMATURE' and m.show_viewport]
    for m in off: m.show_viewport = False
    d = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(d), preserve_all_data_layers=True, depsgraph=d)
    for m in off: m.show_viewport = True
    for k in ('way', 'wide', 'thick', 'link'):
        if k in o.data: me[k] = o.data[k]
    if any(s.material and s.link == 'OBJECT' for s in o.material_slots):
        for i, s in enumerate(o.material_slots): me.materials[i] = s.material
    return me

def only(objs):
    for o in bpy.context.view_layer.objects: o.select_set(False)
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]

def link(o): bpy.context.scene.collection.objects.link(o); return o

def unwrap(ob, size, angle=62, belly=0.55):
    """One set of islands for the joined object. What only a mole sees gets less of the texture."""
    me = ob.data
    if UV not in me.uv_layers: me.uv_layers.new(name=UV)
    me.uv_layers.active = me.uv_layers[UV]
    only([ob])
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(angle), island_margin=0.0, area_weight=0.0, correct_aspect=True, scale_to_bounds=False)
    bpy.ops.uv.average_islands_scale()
    bpy.ops.object.mode_set(mode='OBJECT')
    if belly < 1:                                               # shrink islands that face down
        uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[UV].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2)
        nz = np.empty(len(me.polygons) * 3, np.float32); me.polygons.foreach_get('normal', nz); nz = nz.reshape(-1, 3)[:, 2]
        start = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('loop_start', start)
        count = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('loop_total', count)
        face = np.repeat(np.arange(len(count)), count)
        order = np.argsort(np.repeat(start, count), kind='stable')
        low = np.zeros(len(uv), bool); low[start.repeat(count) + (np.arange(len(face)) - np.repeat(np.cumsum(count) - count, count))] = nz[face] < -0.75
        uv[low] *= belly                                        # about the corner; the packing below puts them anywhere
        me.uv_layers[UV].data.foreach_set('uv', uv.ravel())
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.pack_islands(rotate=True, margin_method='FRACTION', margin=3.0 / size, shape_method='CONVEX')
    bpy.ops.object.mode_set(mode='OBJECT')

def emission(m, channel):
    """Make a material send out what is to be baked. Returns how to undo it."""
    t = m.node_tree
    out = next((n for n in t.nodes if n.type == 'OUTPUT_MATERIAL' and n.is_active_output), None) or next(n for n in t.nodes if n.type == 'OUTPUT_MATERIAL')
    if not out.inputs['Surface'].links: raise SystemExit(f'material {m.name}: nothing on its output')
    was = out.inputs['Surface'].links[0].from_socket
    b = was.node
    if b.type != 'BSDF_PRINCIPLED': raise SystemExit(f'material {m.name} must end in a Principled BSDF, not {b.type}')
    made = []
    def node(kind): n = t.nodes.new(kind); made.append(n); return n
    def feed(sock, src):
        if isinstance(src, float): sock.default_value = src
        elif src.links: t.links.new(src.links[0].from_socket, sock)
        elif src.type == 'RGBA': sock.default_value = src.default_value
        else: sock.default_value = src.default_value
    e = node('ShaderNodeEmission')
    if channel == 'colour': feed(e.inputs[0], b.inputs['Base Color'])
    else:
        c = node('ShaderNodeCombineColor')
        t.links.new(c.outputs[0], e.inputs[0])
        if channel == 'surface':
            feed(c.inputs[0], b.inputs['Roughness']), feed(c.inputs[1], b.inputs['Metallic'])
            ao = node('ShaderNodeAmbientOcclusion'); ao.samples = 8
            ao.inputs['Distance'].default_value = emission.reach
            t.links.new(ao.outputs['AO'], c.inputs[2])
        else:
            mask = next((n for n in t.nodes if n.label == 'mask' or n.name == 'mask'), None)
            if mask and mask.outputs: t.links.new(mask.outputs[0], c.inputs[0])
            else: c.inputs[0].default_value = float(m.get('mask', 0.0))
            feed(c.inputs[1], b.inputs['Alpha'])
    t.links.new(e.outputs[0], out.inputs['Surface'])
    def undo():
        t.links.new(was, out.inputs['Surface'])
        for n in made: t.nodes.remove(n)
    return undo
emission.reach = 0.6

def bake(target, sources, size, reach, cage=0.025, samples=24, ground=True):
    """Colour and surface of `target` (its UV layer `atlas`), from itself or from `sources` lying just above it.
    What else is visible in the scene throws its shadow. Returns two (size, size, 4) float arrays, the first row at the bottom."""
    s = bpy.context.scene
    if scene.slow(): samples = min(samples, 12)
    s.render.engine, s.cycles.samples, s.cycles.use_denoising = 'CYCLES', samples, False
    s.cycles.use_adaptive_sampling = False
    emission.reach = reach
    floor = None
    if ground:
        me = bpy.data.meshes.new('floor'); r = 60; me.from_pydata([(-r, -r, -0.01), (r, -r, -0.01), (r, r, -0.01), (-r, r, -0.01)], [], [(0, 1, 2, 3)])
        floor = link(bpy.data.objects.new('floor', me))
    img = bpy.data.images.new('bake', size, size, alpha=False, float_buffer=True)
    img.colorspace_settings.name = 'Non-Color'
    lost = bpy.data.materials.new('none'); lost.use_nodes = True
    if not target.data.materials: target.data.materials.append(lost)
    got = {}
    mats = {m for o in [target] + sources for m in o.data.materials if m}
    # The target needs an image to bake into in every one of its materials; if it also gives the colours they are the same.
    for m in mats:
        n = m.node_tree.nodes.new('ShaderNodeTexImage'); n.image, n.name = img, 'baketo'; m.node_tree.nodes.active = n
        for q in m.node_tree.nodes: q.select = q == n
    target.data.uv_layers.active = target.data.uv_layers[UV]
    for u in target.data.uv_layers:
        if u.name == UV: u.active_render = False
    channels = ['colour', 'surface', 'mask']
    for ch in channels:
        s.cycles.samples = {'colour': samples * 2 // 3, 'surface': samples, 'mask': samples // 2}[ch]
        undo = [emission(m, ch) for m in mats]
        only([target] + sources); bpy.context.view_layer.objects.active = target
        bpy.ops.object.bake(type='EMIT', use_selected_to_active=bool(sources), cage_extrusion=cage if sources else 0, max_ray_distance=cage * 2.5 if sources else 0,
                            margin=max(4, size // 48), margin_type='EXTEND', use_clear=True, target='IMAGE_TEXTURES', uv_layer=UV)
        px = np.empty(size * size * 4, np.float32); img.pixels.foreach_get(px)
        got[ch] = px.reshape(size, size, 4).copy()
        for u in undo: u()
    for m in mats: m.node_tree.nodes.remove(m.node_tree.nodes['baketo'])
    bpy.data.images.remove(img)
    if floor: bpy.data.objects.remove(floor)
    base = np.concatenate([bc7.to_srgb(got['colour'][..., :3]), got['mask'][..., 1:2]], 2)
    surf = np.concatenate([np.clip(got['surface'][..., :3], 0, 1), np.clip(got['mask'][..., :1], 0, 1)], 2)
    return base.astype(np.float32), surf.astype(np.float32)

def links(me):
    """How many links a track has, if it says how one is made and they all are alike; else 0."""
    if 'link' not in me or 'to_next' not in me.attributes: return 0
    v, f = me['link']
    return len(me.polygons) // f if f and len(me.polygons) % f == 0 and len(me.vertices) == len(me.polygons) // f * v and len(me.loops) % (len(me.polygons) // f) == 0 else 0

def one_link(me, m):
    """Only the foremost link of a track, where light and dust reach it."""
    n, f = links(me), me['link'][1]
    front = max(range(n), key=lambda k: (m @ me.polygons[k * f].center).x)
    me = me.copy()
    bm = bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[q for q in bm.faces if q.index // f != front], context='FACES')
    bm.to_mesh(me); bm.free()
    return me

def corners(me):
    """Triangles of a mesh as arrays: points (n, 3, 3), corner normals (n, 3, 3), UVs (n, 3, 2)."""
    me.calc_loop_triangles()
    n = len(me.loop_triangles)
    lt = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get('loops', lt)
    vt = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get('vertices', vt)
    co = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', co)
    no = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get('vector', no)
    uv = np.zeros(len(me.loops) * 2, np.float32)
    if UV in me.uv_layers: me.uv_layers[UV].data.foreach_get('uv', uv)
    return co.reshape(-1, 3)[vt].reshape(-1, 3, 3), no.reshape(-1, 3)[lt].reshape(-1, 3, 3), uv.reshape(-1, 2)[lt].reshape(-1, 3, 2)

def sample(img, uv):
    """Bilinear, uv (n, 2), first row at the bottom."""
    s = img.shape[0]
    p = np.clip(uv, 0, 1) * s - 0.5
    i = np.floor(p).astype(int); f = (p - i).astype(np.float32)
    x0, y0, x1, y1 = [np.clip(v, 0, s - 1) for v in (i[:, 0], i[:, 1], i[:, 0] + 1, i[:, 1] + 1)]
    fx, fy = f[:, :1], f[:, 1:]
    return (img[y0, x0] * (1 - fx) + img[y0, x1] * fx) * (1 - fy) + (img[y1, x0] * (1 - fx) + img[y1, x1] * fx) * fy

def project(far, whose, nears, base, surf, size, reach):
    """The far texture: every texel of the coarse meshes looks for the near model just above or below it. far: a joined mesh;
    whose: for each of its loops which of `nears` it belongs to; nears: joined meshes of whole near models."""
    P, U, trees, start = [], [], [], [0]
    for q in nears:
        a, _, b = corners(q)
        trees.append(BVHTree.FromPolygons(a.reshape(-1, 3).tolist(), np.arange(len(a) * 3).reshape(-1, 3).tolist(), all_triangles=True))
        P.append(a), U.append(b), start.append(start[-1] + len(a))
    P, U = np.concatenate(P), np.concatenate(U)
    p, n, u = corners(far)
    lt = np.empty(len(p) * 3, np.int32); far.loop_triangles.foreach_get('loops', lt); whose = np.asarray(whose)[lt[::3]]
    out = [np.zeros((size, size, 4), np.float32), np.zeros((size, size, 4), np.float32)]
    have = np.zeros((size, size), bool)
    at, hits = [], []
    for t in range(len(p)):
        q = u[t] * size
        lo, hi = np.maximum(np.floor(q.min(0) - 1), 0).astype(int), np.minimum(np.ceil(q.max(0) + 1), size).astype(int)
        if (hi <= lo).any(): continue
        ys, xs = np.mgrid[lo[1]:hi[1], lo[0]:hi[0]]
        c = np.stack([xs.ravel() + 0.5, ys.ravel() + 0.5], 1)
        a, b, d = q[1] - q[0], q[2] - q[0], c - q[0]
        det = a[0] * b[1] - a[1] * b[0]
        if abs(det) < 1e-9: continue
        v, w = (d[:, 0] * b[1] - d[:, 1] * b[0]) / det, (a[0] * d[:, 1] - a[1] * d[:, 0]) / det
        e = 0.7 / max(1e-3, math.sqrt(abs(det)))                # texels that only touch the edge count too
        ok = (v > -e) & (w > -e) & (v + w < 1 + e) & ~have[c[:, 1].astype(int), c[:, 0].astype(int)]
        if not ok.any(): continue
        v, w, c = np.clip(v[ok], 0, 1), np.clip(w[ok], 0, 1), c[ok].astype(int)
        have[c[:, 1], c[:, 0]] = True
        g = np.cross(p[t][1] - p[t][0], p[t][2] - p[t][0]); l = np.linalg.norm(g)
        if l < 1e-12: continue
        g /= l
        tree, offset = trees[whose[t]], start[whose[t]]
        pts = p[t][0] + (p[t][1] - p[t][0]) * v[:, None] + (p[t][2] - p[t][0]) * w[:, None]
        for x, (cx, cy) in zip(pts, c):
            d = Vector(-g)
            hit = tree.ray_cast(Vector(x) + Vector(g) * reach, d, reach * 2.5)
            if hit[0] is None or hit[1].dot(d) > 0.2: hit = tree.find_nearest(Vector(x))
            if hit[0] is None: continue
            at.append((cy, cx)), hits.append((hit[2] + offset, *hit[0]))
    at, hits = np.array(at), np.array(hits, np.float64)
    f = hits[:, 0].astype(int); x = hits[:, 1:]
    a, b, c = P[f][:, 0].astype(np.float64), P[f][:, 1].astype(np.float64), P[f][:, 2].astype(np.float64)
    v0, v1, v2 = b - a, c - a, x - a
    d00, d01, d11, d20, d21 = (v0 * v0).sum(1), (v0 * v1).sum(1), (v1 * v1).sum(1), (v2 * v0).sum(1), (v2 * v1).sum(1)
    det = np.maximum(d00 * d11 - d01 * d01, 1e-18)
    v, w = np.clip((d11 * d20 - d01 * d21) / det, 0, 1)[:, None], np.clip((d00 * d21 - d01 * d20) / det, 0, 1)[:, None]
    uv = U[f][:, 0] * (1 - v - w) + U[f][:, 1] * v + U[f][:, 2] * w
    small = [m for m in (shrink(base, 2), shrink(surf, 2))]     # one far texel covers several near ones
    for o, m in zip(out, small): o[at[:, 0], at[:, 1]] = sample(m, uv)
    return spread(out[0], have), spread(out[1], have)

def shrink(img, by):
    s = img.shape[0] // by
    return img.reshape(s, by, s, by, 4).mean((1, 3))

def spread(img, have, steps=12):
    """Carry the edge of every island outwards, and fill the rest with the average, so that far mip levels stay clean."""
    img, have = img.copy(), have.copy()
    for _ in range(steps):
        if have.all(): break
        s, k = np.zeros_like(img), np.zeros(have.shape, np.float32)
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            h = np.roll(have, (dy, dx), (0, 1)); s += np.roll(img, (dy, dx), (0, 1)) * h[..., None]; k += h
        new = ~have & (k > 0)
        img[new] = s[new] / k[new][:, None]; have |= new
    if not have.all(): img[~have] = img[have].mean(0)
    return img

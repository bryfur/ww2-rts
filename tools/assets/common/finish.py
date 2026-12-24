# finish([collections], family): from modelled objects to a file for the packer: applies modifiers, unwraps, bakes, reduces
# what levels are missing, checks, writes out/assets/<family>/<name>.wm, and draws the sheet beside it (<name>.png).
import bpy, os, sys, json, math, time, hashlib, tempfile
import numpy as np
from mathutils import Vector, Matrix
from . import scene, parts, bake, levels, bc7
from .parts import name_of

VERSION = 3
VERTEX = np.dtype([('p', '<u2', 3), ('b', 'u1', 2), ('n', '<i2', 2), ('uv', '<f4', 2), ('c', 'u1', 4)])
FRAMES = 32                                                     # steps of a movement at most

def arguments():
    return [a for a in (sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []) if a]
DRAFT = '--draft' in arguments()                                # small and quick, to look at shapes
NOSHEET = '--no-sheet' in arguments()

def octahedral(n):
    n = n / np.maximum(np.abs(n).sum(1, keepdims=True), 1e-9)
    s = np.where(n[:, :2] >= 0, 1.0, -1.0)
    q = np.where(n[:, 2:] < 0, (1 - np.abs(n[:, 1::-1])) * s, n[:, :2])
    return np.clip(np.round(q * 32767), -32767, 32767).astype(np.int16)

def raw(me, uv_name, bones=None):
    """A mesh in model space as loose corners: three a triangle."""
    me.calc_loop_triangles()
    n = len(me.loop_triangles)
    lt = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get('loops', lt)
    vt = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get('vertices', vt)
    mi = np.empty(n, np.int32); me.loop_triangles.foreach_get('material_index', mi)
    co = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', co)
    no = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get('vector', no)
    uv = np.zeros(len(me.loops) * 2, np.float32)
    if uv_name in me.uv_layers: me.uv_layers[uv_name].data.foreach_get('uv', uv)
    out = {'p': co.reshape(-1, 3)[vt], 'n': no.reshape(-1, 3)[lt], 'uv': uv.reshape(-1, 2)[lt]}
    c = np.full((n * 3, 4), 255, np.uint8)
    a = me.color_attributes.get('col') or me.color_attributes.get('tone')
    if a:
        v = np.empty(len(a.data) * 4, np.float32); a.data.foreach_get('color_srgb' if a.data_type == 'BYTE_COLOR' else 'color', v)
        c = np.clip(v.reshape(-1, 4)[lt if a.domain == 'CORNER' else vt] * 255 + 0.5, 0, 255).astype(np.uint8)
    out['c'] = c
    t = me.attributes.get('to_next')
    if t and t.domain == 'POINT':
        v = np.empty(len(t.data) * 3, np.float32); t.data.foreach_get('vector', v); out['next'] = v.reshape(-1, 3)[vt]
    cut = np.array([bool(m and m.get('cut')) for m in me.materials] or [False])
    out['cut'] = cut[np.clip(mi, 0, len(cut) - 1)]
    out['b'] = np.zeros((n * 3, 2), np.uint8)
    return out, vt

def weights(o, me, vt, bones):
    """The two bones that hold each vertex most, and the share of the first."""
    names = [g.name for g in o.vertex_groups]
    b, w = np.zeros((len(me.vertices), 2), np.uint8), np.ones(len(me.vertices), np.float32)
    lost = 0
    for v in me.vertices:
        g = sorted(((x.weight, bones[names[x.group]]) for x in v.groups if x.group < len(names) and names[x.group] in bones and x.weight > 0), reverse=True)[:2]
        if not g: lost += 1; continue
        b[v.index] = (g[0][1], g[-1][1]); w[v.index] = g[0][0] / sum(x[0] for x in g)
    if lost: bad(f'{o.name}: {lost} vertices without a bone')
    return b[vt], np.round(w[vt] * 255).astype(np.uint8)

def near_one(P, given): return 1 not in given and not any(p.kind == parts.TRACK for p in P)        # whether level 1 keeps the near texture

problems, remarks = [], []
def bad(text): problems.append(text); print('BAD: ' + text)
def remark(text): remarks.append(text); print('LOOK: ' + text)       # to be looked at by its maker; the file counts all the same

def weld(r, lo, ext):
    """Corners to shared vertices and indices, solid triangles before those with holes, in an order kind to the vertex cache."""
    v = np.zeros(len(r['p']), VERTEX)
    v['p'] = np.clip(np.round((r['p'] - lo) / ext * 65535), 0, 65535)
    v['b'], v['n'], v['uv'], v['c'] = r['b'], octahedral(r['n']), r['uv'], r['c']
    tri = np.arange(len(v)).reshape(-1, 3)
    p = v['p'].astype(np.int64)
    key = p[:, 0] << 32 | p[:, 1] << 16 | p[:, 2]
    good = (key[tri[:, 0]] != key[tri[:, 1]]) & (key[tri[:, 1]] != key[tri[:, 2]]) & (key[tri[:, 0]] != key[tri[:, 2]])
    tri, cut = tri[good], r['cut'][good]
    order = np.argsort(cut, kind='stable')
    tri, cut = tri[order], cut[order]
    flat = v[tri.ravel()]
    _, first, inverse = np.unique(flat.view(np.dtype((np.void, VERTEX.itemsize))).ravel(), return_index=True, return_inverse=True)
    rank = np.argsort(np.argsort(first))                        # number them as they are first used
    return flat[np.sort(first)], rank[inverse.ravel()].astype(np.uint32), int((~cut).sum()) * 3

def skeleton(arm):
    """Bones and movements of an armature."""
    bones = [b for b in arm.data.bones if b.use_deform]
    if len(bones) > 32: bad(f'{arm.name}: {len(bones)} bones, 32 at most')
    index = {b.name: i for i, b in enumerate(bones)}
    rest = [np.array(b.matrix_local.inverted()) for b in bones]
    clips, mats, s = [], [], bpy.context.scene
    if arm.animation_data is None: arm.animation_data_create()
    for act in sorted(bpy.data.actions, key=lambda a: a.name):
        if act.get('of', arm.name) != arm.name: continue
        paths = [f.data_path for l in getattr(act, 'layers', []) for st in l.strips for cb in st.channelbags for f in cb.fcurves]
        if paths and not any(f'"{b}"' in p for p in paths for b in index): continue           # belongs to another skeleton
        arm.animation_data.action = act
        if getattr(act, 'slots', None): arm.animation_data.action_slot = act.slots[0]
        a, b = act.frame_range
        loop = bool(act.get('loop', not act.name.startswith(('Fall', 'HorseFall'))))
        n = int(min(FRAMES, max(1, round(b - a) + (0 if loop else 1))))
        clips.append({'name': act.name, 'first': len(mats), 'count': n, 'loop': loop, 'kick': float(act.get('kick', -1)), 'from': str(act.get('from', '')), 'to': str(act.get('to', '')), 'metres': float(act.get('metres', 0)), 'seconds': float(act.get('seconds', (b - a) / 24))})
        for i in range(n):
            f = a + (b - a) * (i / n if loop else i / max(1, n - 1))
            s.frame_set(int(math.floor(f)), subframe=f - math.floor(f))
            mats.append([(np.array(arm.pose.bones[q.name].matrix) @ r)[:3] for q, r in zip(bones, rest)])
    arm.animation_data.action = None
    for q in arm.pose.bones: q.matrix_basis = Matrix.Identity(4)
    parent = [index.get(b.parent.name, -1) if b.parent else -1 for b in bones]
    def group(b):                                               # what turns with the chest, what with the head, what stays on the ground
        g = b.get('group') or ('legs' if b.name.lower().startswith(('hips', 'pelvis', 'thigh', 'shin', 'foot', 'toe')) else 'head' if b.name.lower().startswith('head') else 'chest')
        return {'legs': 0, 'chest': 1, 'head': 2}[g]
    joints = [[*map(float, b.matrix_local.translation), group(b)] for b in bones]
    return {'name': arm.name, 'bones': [b.name for b in bones], 'parent': parent, 'joints': joints, 'clips': clips}, np.array(mats or [[np.eye(4)[:3]] * len(bones)], np.float32)

def silhouette(p, axis, lo, size, n=96):
    """Which of n x n cells a set of triangles covers, seen along an axis."""
    keep = [i for i in range(3) if i != axis]
    q = (p.reshape(-1, 3, 3)[..., keep] - lo[keep]) / size * (n - 4) + 2
    grid = np.zeros((n, n), bool)
    for t in q:
        a, b = np.floor(t.min(0)).astype(int), np.ceil(t.max(0)).astype(int) + 1
        ys, xs = np.mgrid[a[1]:b[1], a[0]:b[0]]
        x, y = xs + 0.5, ys + 0.5
        d = lambda i, j: (t[j, 0] - t[i, 0]) * (y - t[i, 1]) - (t[j, 1] - t[i, 1]) * (x - t[i, 0])
        e = np.stack([d(0, 1), d(1, 2), d(2, 0)])
        grid[a[1]:b[1], a[0]:b[0]] |= ((e >= -0.6).all(0) | (e <= 0.6).all(0))[:n, :n]
    return grid

def inside_out(p):
    """Share of the surface that belongs to closed pieces whose faces look inwards."""
    v = np.round(p.reshape(-1, 3) * 2000).astype(np.int64)
    _, ids = np.unique(v[:, 0] << 42 ^ (v[:, 1] & 0x1fffff) << 21 ^ (v[:, 2] & 0x1fffff), return_inverse=True)
    t = ids.reshape(-1, 3); root = np.arange(ids.max() + 1)
    for _ in range(64):                                         # pieces: every point takes the least number among its neighbours
        low = root[t].min(1); new = root.copy()
        for k in range(3): np.minimum.at(new, t[:, k], low)
        new = new[new]
        if (new == root).all(): break
        root = new
    piece = root[t[:, 0]]
    q = p.reshape(-1, 3, 3).astype(np.float64)
    g = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
    n = piece.max() + 1
    area, open_ = np.bincount(piece, np.linalg.norm(g, axis=1), n), np.zeros(n)
    for k in range(3): open_ += np.bincount(piece, g[:, k], n) ** 2
    mid = np.stack([np.bincount(piece, q[:, :, k].mean(1), n) for k in range(3)], 1) / np.maximum(np.bincount(piece, minlength=n), 1)[:, None]
    volume = np.bincount(piece, ((q[:, 0] - mid[piece]) * g).sum(1), n)
    wrong = (volume < 0) & (np.sqrt(open_) < 0.05 * area)       # closed: its faces add up to nothing
    return area[wrong].sum() / max(area.sum(), 1e-9)

def wider(g): return g | np.roll(g, 1, 0) | np.roll(g, -1, 0) | np.roll(g, 1, 1) | np.roll(g, -1, 1)

def check(m, raws):
    """The conventions of docs/assets.md. Whatever breaks them is printed; the file is written all the same, the build fails."""
    name, kind, limit = m['name'], m['kind'], parts.LIMITS[m['kind'] if len(raws) < 5 else 'near ' + m['kind']]
    lo, hi = np.array(m['lo']), np.array(m['hi'])
    if name.startswith('Prop_'): return                         # what a man holds: drawn in his pose, one triangle from afar
    foot = m['footprint'][2] if kind in ('man', 'horse') else lo[2]         # theirs is a box for all, larger than each of them
    if kind in ('vehicle', 'gun', 'man', 'horse') and not (-0.6 if kind == 'gun' else -0.12) < foot < 0.12: bad(f'{name}: stands {foot:+.2f} m from the ground')
    if kind in ('vehicle', 'aircraft') and not m.get('aside') and abs(lo[1] + hi[1]) > 0.35: bad(f'{name}: not in the middle, sides at {lo[1]:.2f} and {hi[1]:.2f}')
    if kind in ('vehicle', 'gun', 'aircraft', 'ship') and not m.get('net'):
        from . import backs                                     # what lies open must face the eye: the bake is black on the backs of faces
        share, where = backs.backs(r0 := raws[0]['p'].astype(np.float64), np.arange(len(r0)))
        if share > 0.07: bad(f'{name}: {share:.0%} of what one sees are the backs of faces, at ' + ' '.join(str(tuple(float(x) for x in k)) for k in where))
    for i, r in enumerate(raws):
        n = len(r['p']) // 3
        if n > limit[i]: bad(f'{name}_{i}: {n} triangles, {limit[i]} at most')
        g = np.cross(r['p'][1::3] - r['p'][::3], r['p'][2::3] - r['p'][::3])
        size = np.linalg.norm(g, axis=1)
        off = ((g * r['n'].reshape(-1, 3, 3).sum(1)).sum(1) < 0) & (size > 1e-7)
        if off.mean() > (0.02 if i < 2 else 0.1) and kind != 'tree': bad(f'{name}_{i}: {off.mean():.0%} of the triangles face against their normals')
        if i < 2 and kind != 'tree' and (w := inside_out(r['p'])) > 0.01: bad(f'{name}_{i}: {w:.0%} of the surface is inside out (turn its faces outwards)')
        if (size < 1e-9).mean() > 0.03: bad(f'{name}_{i}: {(size < 1e-9).sum()} empty triangles')
    whole = [silhouette(raws[0]['p'], a, lo, (hi - lo).max()) for a in range(3)]
    for i, least in ((1, 0.90), (2, 0.79), (3, 0.62)) if kind in ('man', 'horse') else ((1, 0.94), (2, 0.87), (3, 0.72)):      # men and horses are measured with arms and straps spread out, as nobody sees them
        if i >= len(raws): continue
        fit = [min((w & wider(s)).sum() / max(1, w.sum()), (s & wider(w)).sum() / max(1, s.sum())) for w, s in ((w, silhouette(raws[i]['p'], a, lo, (hi - lo).max())) for a, w in enumerate(whole))]
        m['levels'][i]['fit'] = [round(float(f), 3) for f in fit]
        if not m.get('thin') and min(fit) < least and kind != 'tree': remark(f'{name}_{i}: outline differs from _0 (from the front, side, above {fit[0]:.0%} {fit[1]:.0%} {fit[2]:.0%}; at least {least:.0%} wanted)')

def folder(family):
    d = os.path.join(os.getcwd(), 'out', 'assets', family)
    os.makedirs(d, exist_ok=True)
    return d

def texture(arrays, i, base, surf, cut=False, fine=False):
    """Compress a base and a surface map into the file. Rows from the top, as the graphics card wants them. fine: a page of men/near.py, whose base has a use for its opacity
    and whose surface is two numbers."""
    b8, s8 = [(np.clip(x, 0, 1) * 255 + 0.5).astype(np.uint8)[::-1] for x in (base, surf)]
    if not cut and not fine: b8[..., 3] = 255
    if b8[..., :3].std() < 1 or (cut and (b8[..., 3] > 127).mean() < 0.01): bad('a texture with nothing on it')
    bm, sm = bc7.mips(b8, True, cut), bc7.mips(s8, False)
    for k, (b, s) in enumerate(zip(bm, sm)): arrays[f't{i}_base_{k}'], arrays[f't{i}_surf_{k}'] = bc7.compress(b), (bc7.compress_pairs if fine else bc7.compress)(s)
    return {'width': b8.shape[1], 'height': b8.shape[0], 'mips': len(bm), 'cut': cut}

def remember(outputs):
    """Which files this script used, so that tools/assets/make runs it again only when one of them changed."""
    root = os.getcwd()
    script = os.path.abspath(sys.argv[sys.argv.index('--python') + 1])
    used = {script} | {os.path.abspath(m.__file__) for m in list(sys.modules.values()) if getattr(m, '__file__', None) and '/tools/assets/' in os.path.abspath(m.__file__)}
    used |= set(remember.more)
    own = [a for a in arguments() if a not in ('--draft', '--no-sheet', '--again')]
    path = os.path.join(root, 'out', 'assets', 'made', '.'.join([os.path.relpath(script, os.path.join(root, 'tools', 'assets')).replace('/', '.')] + own) + '.json')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    remember.outputs += [os.path.relpath(o, root) for o in outputs]
    # A script that somebody changed while this ran was not the one that made it: no number, so that it is made again.
    def number(u): return hashlib.sha256(open(u, 'rb').read()).hexdigest() if os.path.getmtime(u) < STARTED else 'changed while this was made'
    with open(path, 'w') as f:
        json.dump({'script': os.path.relpath(script, root), 'version': VERSION, 'draft': DRAFT, 'good': not problems, 'remarks': remarks, 'outputs': remember.outputs,
                   'files': {os.path.relpath(u, root): number(u) for u in sorted(used)}}, f, indent=1)
remember.outputs, remember.more = [], []
def started():
    # by the clock of the disk the scripts are on, which is another machine's
    with tempfile.NamedTemporaryFile(dir=os.path.dirname(os.path.abspath(__file__)), prefix='.now') as f: f.write(b'0'); f.flush(); os.fsync(f.fileno()); return os.path.getmtime(f.name)
STARTED = started()

def fingerprint(models, settings, paint=False):
    """A number of everything that goes into the bake: shapes, places, properties, materials. The same number, the same file.
    paint: only of what the textures depend on; places and how parts move are left out."""
    h = hashlib.sha256(json.dumps([VERSION, settings], sort_keys=True, default=str).encode())
    def value(v):
        if isinstance(v, (str, set)): return str(sorted(v)) if isinstance(v, set) else v
        try: return [round(float(x), 6) for x in v]
        except (TypeError, ValueError): return round(v, 6) if isinstance(v, float) else str(v) if not isinstance(v, bpy.types.ID) else v.name
    def props(o): return {k: value(o[k]) for k in sorted(o.keys()) if k != '_RNA_UI'}
    def tree(t):
        out = []
        for n in t.nodes:
            own = [(p.identifier, value(getattr(n, p.identifier))) for p in n.bl_rna.properties if not p.is_readonly and p.type != 'POINTER' and p.identifier not in ('name', 'location', 'location_absolute', 'select', 'width', 'height', 'show_options')]
            if n.type == 'GROUP' and n.node_tree: own.append(tree(n.node_tree))
            if n.type == 'VALTORGB': own.append([(e.position, value(e.color)) for e in n.color_ramp.elements])
            if n.type == 'TEX_IMAGE' and n.image:
                px = np.empty(len(n.image.pixels), np.float32); n.image.pixels.foreach_get(px); own.append(hashlib.sha256(px.tobytes()).hexdigest())
            out.append((n.bl_idname, own, [value(i.default_value) for i in n.inputs if hasattr(i, 'default_value')]))
        at = {n.name: i for i, n in enumerate(t.nodes)}
        return out, sorted((at[l.from_node.name], l.from_socket.identifier, at[l.to_node.name], l.to_socket.identifier) for l in t.links)
    mats = {}
    for coll in models:
        h.update(json.dumps([coll.name, coll.get('kind') if paint else props(coll)], default=str).encode())
        for o in sorted(coll.all_objects, key=lambda o: o.name):
            if paint and o.type != 'MESH': continue
            own = {k: v for k, v in props(o).items() if k in ('part', 'bake_only', 'bake_for', 'cage')} if paint else props(o)
            h.update(json.dumps([o.name, [c.name for c in o.users_collection], o.parent.name if o.parent and not paint else '', o.parent_bone, value([x for r in scene.world(o) for x in r]), own, [(m.type, m.name) for m in o.modifiers]], default=str).encode())
            if o.type != 'MESH': continue
            me = o.data
            for item, name, kind, n in ((me.vertices, 'co', np.float32, 3), (me.loops, 'vertex_index', np.int32, 1), (me.polygons, 'loop_total', np.int32, 1), (me.polygons, 'material_index', np.int32, 1), (me.corner_normals, 'vector', np.float32, 3)):
                a = np.empty(len(item) * n, kind); item.foreach_get(name, a); h.update((np.round(a, 5) + 0).tobytes())
            for a in me.attributes:
                if a.name.startswith('.') or a.name == 'position': continue
                key, n, kind = {'FLOAT_VECTOR': ('vector', 3, np.float32), 'FLOAT_COLOR': ('color', 4, np.float32), 'BYTE_COLOR': ('color', 4, np.float32), 'FLOAT2': ('vector', 2, np.float32), 'FLOAT': ('value', 1, np.float32)}.get(a.data_type, (None, 0, None))
                if key: v = np.empty(len(a.data) * n, kind); a.data.foreach_get(key, v); h.update(a.name.encode()); h.update((np.round(v, 5) + 0).tobytes())
            for m in me.materials:
                if m and m.name not in mats: mats[m.name] = json.dumps([props(m), tree(m.node_tree)], default=str)
    for k in sorted(mats): h.update(k.encode()), h.update(mats[k].encode())
    return h.hexdigest()

def finish(models, family, name=None, size=1024, far=None, kind='vehicle', atlas=None, ground=True, sheet=True):
    """models: collections (or their names) that share one texture. kind: man, horse, gun, vehicle, aircraft, house, tree, small, big
    (a collection's property `kind` wins). size: of the texture for _0 and _1; far: for the coarser levels.
    atlas: the name of a shared texture made with atlas(); then nothing is unwrapped, baked or reduced."""
    t0 = time.time()
    models = [bpy.data.collections[m] if isinstance(m, str) else m for m in (models if isinstance(models, (list, tuple)) else [models])]
    name = name or models[0].name
    if DRAFT: size, far = min(size, 256), 256
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    path = os.path.join(folder(family), name + '.wm')
    skins = any(q.type == 'ARMATURE' for m in models for o in m.all_objects for q in o.modifiers)
    mark = '' if skins or DRAFT else fingerprint(models, [size, far, kind, atlas, ground])
    if mark and os.path.exists(path) and '--again' not in arguments():
        old = json.loads(bytes(np.load(path)['header']).decode())
        if old.get('mark') == mark:
            remarks.extend(old.get('remarks', []))
            os.utime(path)
            remember([path])
            print('%s: nothing has changed, kept (%.0f s)' % (path, time.time() - t0))
            return path
    # Textures already baked from the very same shapes and materials serve again; only places, joints and the like are written anew.
    paint, baked = '' if skins or DRAFT or atlas else fingerprint(models, [size, far, kind, ground], True), None
    if paint and os.path.exists(path) and '--again' not in arguments():
        a = np.load(path); old = json.loads(bytes(a['header']).decode())
        if old.get('paint') == paint and len(old['textures']) == 2: baked = ({k: a[k] for k in a.files if k[0] == 't'}, old['textures'])
    mine = {o for m in models for o in m.all_objects}
    header = {'version': VERSION, 'name': name, 'family': family, 'atlas': atlas or '', 'textures': [], 'models': [], 'skeletons': []}
    arrays, work, seen = {}, [], {}
    arms = {}
    for coll in models:
        lv = parts.levels_of(coll)
        if 0 not in lv: raise SystemExit(f'{coll.name}: no level _0')
        extra = [o for o in lv[0] if o.get('bake_only')]
        near = [o for o in lv[0] if not o.get('bake_only')]
        P, of = parts.parts_of(near)
        arm = next((q.object for o in near for q in o.modifiers if q.type == 'ARMATURE'), None)
        if arm and arm.name not in arms: arms[arm.name] = skeleton(arm)
        meshes = {}                                             # mesh data shared by objects stays shared
        def items(objs, index):
            out = []
            for o in objs:
                key = (o.data.name, len(o.modifiers) and o.name)
                if key not in meshes: meshes[key] = bake.applied(o); meshes[key].name = o.data.name + '.done'; meshes[key]['from'] = o.name
                w = scene.world(o)
                if any(abs(s - 1) > 1e-3 for s in w.to_scale()): bad(f'{coll.name}: {o.name} has a scale of {tuple(round(s, 3) for s in w.to_scale())}; apply it')
                out.append((meshes[key], index(o), w))
            return out
        lod = {0: items(near, of)}
        for i in (1, 2, 3, 4):
            if i in lv: lod[i] = items(lv[i], lambda o: parts.part_index(P, of, o))
        details = [(bake.applied(o), 0, scene.world(o)) for o in extra]
        for k, (me, _, _) in enumerate(details):                # two pieces at the very same height would fight for the ray: each lies a hair above the last
            n = np.empty(len(me.vertices) * 3, np.float32); me.vertex_normals.foreach_get('vector', n)
            co = np.empty_like(n); me.vertices.foreach_get('co', co)
            me.vertices.foreach_set('co', co + n * 0.0003 * (k % 8 + 1)); me.update()
        work.append((coll, P, lod, details, arm, [k for k in lv]))

    def joined(items, label):
        """One object of several, in model space; returns it and which loops came from where."""
        spans, at, tmp = [], 0, []
        for me, part, m in items:
            c = me.copy(); c.transform(m)
            if m.determinant() < 0: c.flip_normals()
            spans.append((at, at + len(c.loops))); at += len(c.loops)
            tmp.append(bake.link(bpy.data.objects.new(label, c)))
        bake.only(tmp)
        if len(tmp) > 1: bpy.ops.object.join()
        o = bpy.context.view_layer.objects.active
        o.name = label
        return o, spans

    for o in mine: o.hide_render = True
    tex_size, near_base, near_surf = 0, None, None
    if not atlas:
        # The near texture: every mesh once, where it stands, with the rest of its model around it.
        unique, owner = [], []
        for k, (coll, P, lod, *_ ) in enumerate(work):
            for me, part, m in lod[0]:
                if me.name not in seen: seen[me.name] = len(unique); unique.append((me, part, m)); owner.append(k)
        whole = unique
        unique = [(bake.one_link(me, m) if bake.links(me) else me, part, m) for me, part, m in whole]
        J, spans = joined(unique, 'near')
        bake.unwrap(J, size)
        uv = np.empty(len(J.data.loops) * 2, np.float32); J.data.uv_layers[bake.UV].data.foreach_get('uv', uv)
        for (me, _, _), (a, b) in zip(whole, spans):            # a track repeats the UVs of its one link
            (me.uv_layers.get(bake.UV) or me.uv_layers.new(name=bake.UV)).data.foreach_set('uv', np.tile(uv[a * 2:b * 2], bake.links(me) or 1))
        for (me, _, _), (a, b) in zip(unique, spans): (me.uv_layers.get(bake.UV) or me.uv_layers.new(name=bake.UV)).data.foreach_set('uv', uv[a * 2:b * 2]) if len(me.loops) == b - a else None
        if baked: arrays.update(baked[0]); header['textures'] = baked[1]
        near_base, near_surf, had = None, None, np.zeros((size, size), bool)
        for k, (coll, P, lod, details, arm, given) in enumerate(work):
            own = [u for u, w in zip(unique, owner) if w == k]
            if not own or baked: continue
            T = J if len(work) == 1 else joined(own, 'part')[0]
            if len(work) > 1: J.hide_render = True
            rest = []                                           # what is not baked here but throws its shadow
            firsts = {id(m) for _, _, m in own}
            for me, part, m in lod[0]:
                if id(m) in firsts: continue
                o = bake.link(bpy.data.objects.new('around', me)); o.matrix_basis = m; rest.append(o)
            src = []
            if details:
                src = [joined([(me, p, m) for me, p, m in own] + details, 'fine')[0]]
            all_p = np.concatenate([bake.corners(T.data)[0].reshape(-1, 3)])
            tall = float(all_p[:, 2].max() - all_p[:, 2].min())
            cage = max([o.get('cage', 0) for o in coll.all_objects] + [0]) or 0.025
            b, s = bake.bake(T, src, size, min(3.0, max(0.12, tall * 0.28)), cage, 8 if DRAFT else 24, ground and kind not in ('aircraft', 'ship'))
            if near_base is None: near_base, near_surf = b, s
            else:
                here = cover(T.data, size)
                near_base[here], near_surf[here] = b[here], s[here]
            for o in rest + src + ([T] if T is not J else []): bpy.data.objects.remove(o)
        if len(work) > 1 and not baked:
            here = cover(J.data, size, 0)
            near_base, near_surf = bake.spread(near_base, here, size // 48), bake.spread(near_surf, here, size // 48)
        cut = any(m and m.get('cut') for m in J.data.materials)
        if not baked: header['textures'].append(texture(arrays, 0, near_base, near_surf, cut))

        # Coarser levels.
        flat = []
        for k, (coll, P, lod, details, arm, given) in enumerate(work):
            q = coll.get('kind', kind)
            lo_hi = bake.corners(J.data)[0].reshape(-1, 3)
            reach = float((lo_hi.max(0) - lo_hi.min(0)).max())
            for i in (1, 2, 3):
                if i in lod: flat += [(k, i, it) for it in lod[i]]
                else:
                    lod[i] = levels.reduce_level(lod[i - 1], parts.LIMITS[q][i], reach, i, [p.kind for p in P])
                    if i > 1 or not near_one(P, given): flat += [(k, i, it) for it in lod[i]]
        far = far or (256 if all(near_one(w[1], w[5]) for w in work) else 512)
        done, use = {}, []
        for k, i, (me, part, m) in flat:
            if me.name not in done: done[me.name] = 1; use.append((me, part, m, k))
        F, spans = joined([u[:3] for u in use], 'far')
        whose = np.repeat([u[3] for u in use], [b - a for a, b in spans])
        for u in list(F.data.uv_layers):
            if u.name == bake.UV: F.data.uv_layers.remove(u)
        bake.unwrap(F, far, 66, 0.4)
        uv = np.empty(len(F.data.loops) * 2, np.float32); F.data.uv_layers[bake.UV].data.foreach_get('uv', uv)
        nears = [] if baked else [joined(lod[0], 'whole')[0] for _, _, lod, *_ in work]
        if not baked: fb, fs = bake.project(F.data, whose, [o.data for o in nears], near_base, near_surf, far, reach * 0.05)
        for o in nears: bpy.data.objects.remove(o)
        if not baked: header['textures'].append(texture(arrays, 1, fb, fs, cut))
        for (me, *_), (a, b) in zip(use, spans):
            u = me.uv_layers.get('far') or me.uv_layers.new(name='far')
            u.data.foreach_set('uv', uv[a * 2:b * 2])
        bpy.data.objects.remove(F)

    for j, (coll, P, lod, details, arm, given) in enumerate(work):
        q = coll.get('kind', kind)
        sk = arms.get(arm.name)[0] if arm else None
        bones = {b: i for i, b in enumerate(sk['bones'])} if sk else None
        raws = []
        for i in sorted(lod):
            layer = 'uv' if atlas else bake.UV if i == 0 or (i == 1 and near_one(P, given)) else 'far'
            rows = []
            for me, part, m in lod[i]:
                c = me.copy()
                if bones is not None:
                    o = bpy.data.objects.get(me.get('from', ''))
                    r, vt = raw(c, layer)
                    r['b'], w = weights(o, c, vt, bones)
                    r['c'][:, 3] = w
                else:
                    r, vt = raw(c, layer)
                    r['b'][:] = part
                    if 'next' in r and P[part].kind == parts.TRACK and P[part].size > 0:
                        v = np.einsum('ij,kj->ki', np.array(m.to_3x3(), np.float32), r['next']) / (P[part].size * 1.25)
                        r['c'][:, :3] = np.clip(np.round(v * 127), -127, 127).astype(np.int8).view(np.uint8)
                    elif P[part].kind == parts.TRACK: r['c'][:, :3] = 0
                M = np.array(m, np.float32)
                r['p'] = r['p'] @ M[:3, :3].T + M[:3, 3]
                r['n'] = r['n'] @ M[:3, :3].T
                if m.determinant() < 0:
                    order = np.arange(len(r['p'])).reshape(-1, 3)[:, ::-1].ravel()
                    for key in ('p', 'n', 'uv', 'c', 'b'): r[key] = r[key][order]
                bpy.data.meshes.remove(c)
                rows.append(r)
            raws.append({key: np.concatenate([r[key] for r in rows]) for key in ('p', 'n', 'uv', 'c', 'b', 'cut')})
        lo, hi = raws[0]['p'].min(0), raws[0]['p'].max(0)
        for r in raws[1:]: lo, hi = np.minimum(lo, r['p'].min(0)), np.maximum(hi, r['p'].max(0))
        if len(raws) == 5:                                      # men and horses from near by: one box for all, so that what they share is the same to the last bit
            wide = (np.array([-1.0, -0.9, -0.15]), np.array([1.4, 0.9, 2.1])) if q == 'man' else (np.array([-2.5, -1.0, -0.15]), np.array([2.0, 1.0, 2.5]))
            lo, hi = np.minimum(lo, wide[0]), np.maximum(hi, wide[1])
        ext = np.maximum(hi - lo, 1e-3)
        m = {'name': coll.name, 'kind': q, 'lo': [float(v) for v in lo], 'hi': [float(v) for v in hi], 'skeleton': arm.name if arm else '',
             'weight': int(coll.get('weight', 10)), 'thin': bool(coll.get('thin')), 'aside': bool(coll.get('aside')), 'net': bool(coll.get('net')), 'depth': float(coll.get('depth', 0)), 'size': float(coll.get('size', 1)), 'footprint': [float(v) for v in raws[0]['p'].min(0)] + [float(v) for v in raws[0]['p'].max(0)], 'levels': [],
             'parts': [{'name': p.name, 'kind': p.kind, 'parent': p.parent, 'pivot': list(p.pivot), 'axis': list(p.axis), 'ahead': list(p.ahead), 'size': float(p.size),
                        'stow': [float(v) for v in p.stow], 'arc': [float(v) for v in p.arc]} for p in P], 'places': parts.places_of(coll, P)}
        for i, r in enumerate(raws):
            v, idx, solid = weld(r, lo, ext)
            if len(v) > 65535: bad(f'{coll.name}_{i}: {len(v)} vertices')
            tex = 0 if atlas or i == 0 or (i == 1 and near_one(P, given)) else 1
            m['levels'].append({'texture': tex, 'vertices': len(v), 'indices': len(idx), 'solid': solid, 'triangles': len(idx) // 3})
            arrays[f'm{j}_v{i}'], arrays[f'm{j}_i{i}'] = v, idx.astype(np.uint16)
        for p in P:
            if p.name and parts.kind_of(p.name) is None and not any(p.stow): bad(f'{coll.name}: what is "{p.name}"?')
        check(m, raws)
        header['models'].append(m)
        print('%s: %s triangles, %d parts, %d places' % (coll.name, ' '.join(str(l['triangles']) for l in m['levels']), len(P), len(m['places'])))
    for n, (sk, mats) in arms.items():
        arrays[f's{len(header["skeletons"])}'] = mats; header['skeletons'].append(sk)
        print('%s: %d bones, %d movements' % (n, len(sk['bones']), len(sk['clips'])))

    header['mark'], header['paint'], header['remarks'], header['good'] = mark, paint, remarks, not problems
    if problems: header['mark'] = ''
    arrays['header'] = np.frombuffer(json.dumps(header).encode(), np.uint8)
    with open(path + '.new', 'wb') as f: np.savez(f, **arrays)
    os.replace(path + '.new', path)
    if not atlas and not baked:
        for i, (b, s) in enumerate(((near_base, near_surf), (fb, fs))): picture(os.path.join(folder(family), f'{name}.base{i}.png'), b), picture(os.path.join(folder(family), f'{name}.surface{i}.png'), s[..., :3])
    print('%s: %.0f kB, %.0f s' % (path, os.path.getsize(path) / 1e3, time.time() - t0))
    if sheet and not NOSHEET and not (sheet == 'auto' and atlas):
        from . import sheet as sh
        sh.draw(path, os.path.join(folder(family), name + '.png'))
    remember([path])
    for p in problems: print('BAD: ' + p)
    print('%d problems' % len(problems) if problems else 'good', '%.0f s' % (time.time() - t0))
    return path

def finish_sheet(name, family, base, surface, cut=False, fine=False):
    """A texture shared by many models: two pictures, (rgb + opacity) and (roughness, metal, shadow, mask), 2048 wide, 2048 or 4096 high."""
    def load(f):
        img = bpy.data.images.load(os.path.abspath(f)); img.colorspace_settings.name = 'Non-Color'
        w, h = img.size
        px = np.empty(w * h * 4, np.float32); img.pixels.foreach_get(px)
        remember.more.append(os.path.abspath(f)) if '/tools/' in os.path.abspath(f) else None
        return px.reshape(h, w, 4)
    b, s = load(base), load(surface)
    header, arrays = {'version': VERSION, 'name': name, 'family': family, 'atlas': name, 'textures': [], 'models': [], 'skeletons': [], 'shared': True}, {}
    for i in range(b.shape[0] // 2048): header['textures'].append(texture(arrays, i, b[i * 2048:(i + 1) * 2048], s[i * 2048:(i + 1) * 2048], cut, fine))
    path = os.path.join(folder(family), 'atlas_' + name + '.wm')
    arrays['header'] = np.frombuffer(json.dumps(header).encode(), np.uint8)
    with open(path + '.new', 'wb') as f: np.savez(f, **arrays)
    os.replace(path + '.new', path)
    remember([path])
    return path
atlas = finish_sheet

def cover(me, size, grow=6):
    """Which texels the islands of a mesh own, and a little around them."""
    _, _, u = bake.corners(me)
    have = np.zeros((size, size), bool)
    for t in u * size:
        a, b = np.maximum(np.floor(t.min(0)), 0).astype(int), np.minimum(np.ceil(t.max(0)) + 1, size).astype(int)
        if (b <= a).any(): continue                             # in a draft the margins may push an island over the edge
        ys, xs = np.mgrid[a[1]:b[1], a[0]:b[0]]
        x, y = xs + 0.5, ys + 0.5
        d = lambda i, j: (t[j, 0] - t[i, 0]) * (y - t[i, 1]) - (t[j, 1] - t[i, 1]) * (x - t[i, 0])
        e = np.stack([d(0, 1), d(1, 2), d(2, 0)])
        have[a[1]:b[1], a[0]:b[0]] |= (e >= -0.7).all(0) | (e <= 0.7).all(0)
    for _ in range(grow): have |= np.roll(have, 1, 0) | np.roll(have, -1, 0) | np.roll(have, 1, 1) | np.roll(have, -1, 1)
    return have

def picture(path, img):
    """Write (h, w, 3 or 4) floats, first row at the bottom, as a PNG."""
    h, w = img.shape[:2]
    if img.shape[2] == 3: img = np.concatenate([img, np.ones((h, w, 1), np.float32)], 2)
    i = bpy.data.images.new('out', w, h, alpha=True)
    i.colorspace_settings.name = 'Non-Color'
    i.pixels.foreach_set(np.ascontiguousarray(img, np.float32).ravel())
    i.filepath_raw, i.file_format = path, 'PNG'
    i.save(); bpy.data.images.remove(i)

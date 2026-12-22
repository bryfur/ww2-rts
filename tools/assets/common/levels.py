# Coarser levels by reduction, where the modeller gives none. Small loose pieces go first, then edges collapse; the far texture
# brings back as paint what is lost as shape.
import bpy, bmesh, math
import numpy as np
from . import scene, bake, track
from .parts import TRACK, WHEEL

def loose(bm):
    """Groups of faces that hang together."""
    seen, out = set(), []
    for f in bm.faces:
        if f in seen: continue
        todo, group = [f], []
        seen.add(f)
        while todo:
            g = todo.pop(); group.append(g)
            for e in g.edges:
                for h in e.link_faces:
                    if h not in seen: seen.add(h); todo.append(h)
        out.append(group)
    return out

def reduced(me, target, least, keep_uv):
    """A copy with at most `target` triangles, without loose pieces smaller than `least` metres."""
    me = me.copy()
    bm = bmesh.new(); bm.from_mesh(me)
    if not keep_uv: bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.002)
    groups = loose(bm)
    def reach(g):
        c = np.array([v.co for f in g for v in f.verts]); d = np.sort(c.max(0) - c.min(0))
        return float(d[2] * 0.4 + d[1] * 0.6)
    size = sorted(((reach(g), i) for i, g in enumerate(groups)), reverse=True)
    drop = [f for r, i in size[1:] if r < least for f in groups[i]]
    bmesh.ops.delete(bm, geom=drop, context='FACES')
    bmesh.ops.triangulate(bm, faces=bm.faces)
    n = len(bm.faces)
    bm.to_mesh(me); bm.free()
    if n > target:
        o = bake.link(bpy.data.objects.new('reduce', me))
        d = o.modifiers.new('d', 'DECIMATE'); d.ratio, d.use_collapse_triangulate = max(target / n, 0.0005), True
        g = bpy.context.evaluated_depsgraph_get()
        new = bpy.data.meshes.new_from_object(o.evaluated_get(g), preserve_all_data_layers=True, depsgraph=g)
        bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
        me = new
    return me

def belt(me, count):
    """A plain band instead of links: along the way the track was made of, or around its outline from the side."""
    if 'way' in me: w = list(me['way']); pts, wide, thick, y = list(zip(w[::2], w[1::2])), me['wide'], me['thick'], 0.0
    else:
        from mathutils.geometry import convex_hull_2d
        v = [(p.co.x, p.co.z) for p in me.vertices]
        pts, ys = [v[i] for i in convex_hull_2d(v)][::-1], [p.co.y for p in me.vertices]
        wide, y, thick = max(ys) - min(ys), (max(ys) + min(ys)) / 2, -0.05          # inwards from the outline
    if count <= 4:                                              # from there it is a slab, wheels and all
        if thick > 0:
            c = np.mean(pts, 0); pts = [tuple(np.array(p) + (np.array(p) - c) * thick / max(np.linalg.norm(np.array(p) - c), 0.1)) for p in pts]
        out = scene.prism([tuple(p) for p in track.fewer(pts, count)], -wide / 2, wide / 2, me.materials[0])
    else: out = track.band(track.fewer(pts, count), wide, thick, me.materials[0])
    return scene.moved(out, (0, y, 0)) if y else out

def disc(me, sides, tracked):
    """A wheel as a short prism; between tracks only its two faces."""
    v = np.array([p.co for p in me.vertices]); r, y0, y1 = max(np.ptp(v[:, 0]), np.ptp(v[:, 2])) / 2, v[:, 1].min(), v[:, 1].max()
    bm = bmesh.new()
    a, b = [[bm.verts.new((r * math.sin(2 * math.pi * k / sides), y, r * math.cos(2 * math.pi * k / sides))) for k in range(sides)] for y in (y0, y1)]
    bm.faces.new(a[::-1]), bm.faces.new(b)
    if not tracked:
        for k in range(sides): bm.faces.new((a[k], a[(k + 1) % sides], b[(k + 1) % sides], b[k]))
    out = bpy.data.meshes.new(me.name + '.disc')
    if tracked:
        bm.normal_update()
        bmesh.ops.reverse_faces(bm, faces=[f for f in bm.faces if (f.normal.y > 0) != (f.calc_center_median().y > (y0 + y1) / 2)])
    else: bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(out); bm.free(); out.materials.append(me.materials[0])
    return out

def area(me): return sum(p.area for p in me.polygons)

def reduce_level(items, limit, size, level, kinds):
    """items: [(mesh in its own space, part number, matrix)...] of a finer level; returns the same for a coarser one.
    Triangles go to objects by the root of their surface, so that thin things keep a few. Wheels and tracks become plain ones."""
    first, out, used = {}, [], 0
    tracked = TRACK in kinds
    for me, part, m in items: first.setdefault(me.name, []).append((me, part, m))
    for k in list(first):
        v = first[k]; kind = kinds[v[0][1]]
        if kind == TRACK: me = belt(v[0][0], (28, 10, 4)[level - 1])
        elif kind == WHEEL and level > 1:
            if level == 3 and tracked: del first[k]; continue
            me = disc(v[0][0], 8 if level == 2 else 5, tracked)
        else: continue
        del first[k]
        out += [(me, part, m) for _, part, m in v]; used += scene.triangles(me) * len(v)
    least = size * (0.0, 0.012, 0.035, 0.09)[level]
    want = {k: math.sqrt(area(v[0][0])) for k, v in first.items()}
    total = sum(want[k] * len(v) for k, v in first.items())
    for k, v in first.items():
        have = scene.triangles(v[0][0])
        share = int((limit * 0.96 - used) * want[k] / total)
        if share < 4 and v[0][1] != 0: continue                 # too small to be seen from there
        me = reduced(v[0][0], max(4, min(have, share)), least, level == 1)
        if level > 1: scene.smooth_by_angle(me, 38)
        if len(me.polygons): out += [(me, part, m) for _, part, m in v]
    return out

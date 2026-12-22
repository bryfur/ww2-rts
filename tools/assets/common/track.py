# Tank tracks whose links run when the vehicle moves.
# Each vertex knows where the same vertex of the next link stands (point attribute `to_next`); the game moves it there by the
# way gone since the last whole link, so that the chain seems to run. The object carries `pitch`, the length of a link in metres.
import bpy, bmesh, math
from mathutils import Vector
from . import scene

def wrap(circles, sag=0.0, steps=6):
    """The way of a track around wheels: circles [(x, z, r)...] in the order the chain passes them: forward along the top,
    down in front, back along the ground, up behind. Returns closed points [(x, z)...]. sag: how far the upper run hangs."""
    pts, n = [], len(circles)
    def leaving(a, b):                                          # direction from the centre to the outer tangent on the left of the way
        dx, dz = b[0] - a[0], b[1] - a[1]
        return math.atan2(dz, dx) + math.acos(max(-1, min(1, (a[2] - b[2]) / math.hypot(dx, dz))))
    ang = [leaving(circles[i], circles[(i + 1) % n]) for i in range(n)]
    for i, (x, z, r) in enumerate(circles):
        a, b = ang[i - 1], ang[i]
        while b > a + 1e-6: b -= 2 * math.pi
        while b < a - 2 * math.pi: b += 2 * math.pi
        k = max(1, math.ceil((a - b) / (math.pi / 2) * steps))
        pts += [(x + r * math.cos(a + (b - a) * j / k), z + r * math.sin(a + (b - a) * j / k)) for j in range(k + 1)]
        x1, z1, r1 = circles[(i + 1) % n]
        p, q = Vector(pts[-1]), Vector((x1 + r1 * math.cos(b), z1 + r1 * math.sin(b)))
        if sag and q.x > p.x and (q - p).length > 0.3:          # going forward: the upper run
            for s in (0.25, 0.5, 0.75): w = p.lerp(q, s); pts.append((w.x, w.y - sag * 4 * s * (1 - s)))
    return pts

def around(points, count):
    """`count` places at even distances along a closed line; and that distance."""
    p = [Vector(q) for q in points]
    seg = [(p[(i + 1) % len(p)] - p[i]).length for i in range(len(p))]
    total, out, i, at = sum(seg), [], 0, 0.0
    for k in range(count):
        want = total * k / count
        while i < len(seg) - 1 and at + seg[i] <= want: at += seg[i]; i += 1
        out.append(p[i].lerp(p[(i + 1) % len(p)], (want - at) / max(seg[i], 1e-9)))
    return out, total / count

def chain(points, width, pitch, material, link=None, thick=0.03):
    """Real links. link: a mesh of one, x along the way, y across, z outwards (away from the wheels), as long as the pitch;
    without it a plate with a cross bar (18 triangles). Returns the mesh, around y = 0, and the pitch as it came out."""
    n = max(8, round(sum((Vector(points[i]) - Vector(points[i - 1])).length for i in range(len(points))) / pitch))
    at, real = around(points, n)
    if link is None:
        s, w, t, h = real * 0.47, width / 2, thick, thick * 1.9
        v = [(-s, -w, 0), (s, -w, 0), (s, w, 0), (-s, w, 0), (-s, -w, t), (s, -w, t), (s, w, t), (-s, w, t), (-s * 0.3, -w, h), (s * 0.3, -w, h), (s * 0.3, w, h), (-s * 0.3, w, h)]
        link = scene.solid(v, [(0, 3, 2, 1), (0, 1, 5, 9, 8, 4), (2, 3, 7, 11, 10, 6), (1, 2, 6, 5), (3, 0, 4, 7), (4, 8, 11, 7), (9, 5, 6, 10), (8, 9, 10, 11)], material)
    base, faces = [v.co.copy() for v in link.vertices], [list(f.vertices) for f in link.polygons]
    frames = []
    for k in range(n):
        d = (at[(k + 1) % n] - at[k - 1]).normalized()
        frames.append((at[k], d, Vector((-d.y, d.x))))          # outwards is left of the way: up on the upper run
    def spot(k, p):
        c, d, o = frames[k % n]
        q = c + d * p.x + o * p.z
        return Vector((q.x, p.y, q.y))
    out = bpy.data.meshes.new('track')
    out.from_pydata([spot(k, p) for k in range(n) for p in base], [], [[k * len(base) + i for i in f] for k in range(n) for f in faces])
    out.materials.append(material)
    out['way'], out['wide'], out['thick'] = [float(c) for p in points for c in p], float(width), float(max(p.z for p in base))      # for the far levels
    out['link'] = [len(base), len(faces)]                       # all links are alike: they share one place in the texture
    a = out.attributes.new('to_next', 'FLOAT_VECTOR', 'POINT')
    a.data.foreach_set('vector', [c for k in range(n) for p in base for c in (spot(k + 1, p) - spot(k, p))])
    bm = bmesh.new(); bm.from_mesh(out); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(out); bm.free()
    return out, real

def fewer(points, count):
    """The points of a closed line that matter most for its shape."""
    p = [Vector(q) for q in points]
    p = [a for a, b in zip(p, p[1:] + p[:1]) if (a - b).length > 1e-4]
    def loss(i):
        a, b, c = p[i - 1], p[i], p[(i + 1) % len(p)]
        return abs((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x))
    while len(p) > count: del p[min(range(len(p)), key=loss)]
    return p

def band(points, width, thick, material):
    """A plain closed band, for the far levels."""
    p, bm, rows = [Vector(q) for q in points], bmesh.new(), []
    for i in range(len(p)):
        d = (p[(i + 1) % len(p)] - p[i - 1]).normalized(); o = Vector((-d.y, d.x)) * thick
        rows.append([bm.verts.new(v) for v in ((p[i].x, -width / 2, p[i].y), (p[i].x, width / 2, p[i].y), (p[i].x + o.x, width / 2, p[i].y + o.y), (p[i].x + o.x, -width / 2, p[i].y + o.y))])
    for a, b in zip(rows, rows[1:] + rows[:1]):
        for k in range(4): bm.faces.new((a[k], a[(k + 1) % 4], b[(k + 1) % 4], b[k]))
    return scene.mesh_of(bm, 'band', material)

# Architecture out of the page `stone` (stone.py): walls along any plan, storeys of windows, cornices that turn corners, mansards, columns, domes, vaults of glass, girders. Everything takes the level of
# detail l, 0 near to 3 far, so that the outline holds. Metres; the main front looks to -y; foundations to -3 m. Used by paris.py and its like.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
import kit, stone
TAU = 2 * math.pi

class Stone(kit.Mesh):
    """kit.Mesh with the page `stone`: poly() for walls and roofs, cell() for windows, band() for what runs along (cornices, railings); parts with holes are kept for the shader that cuts."""
    page_ = stone.PAGE
    def __init__(s, l=0): super().__init__(0); s.l, s.coarse, s.cuts = l, l > 1, []
    def white(s): x, y, w, h = s.page_.cell['white']; return ((x + w / 2) / stone.W, (y + h / 2) / stone.H)
    def v(s, row): return row / stone.H
    def poly(s, p, mat, tint=1.0, a=0.0, along=None, base=None, shift=0.0, n=None, smooth=None, plain=None):
        if mat in s.page_.cell and mat != 'white': return s.pane(p, mat, tint, a)
        if s.l > 2 if plain is None else plain:
            if mat != 'flat': c = (tint,) * 3 if isinstance(tint, (int, float)) else tuple(tint); tint = tuple(x * y for x, y in zip(c, linear(s.page_.mean(mat)))); mat = 'flat'
        n = n or normal(p); c = (tint,) * 3 if isinstance(tint, (int, float)) else tuple(tint)
        if mat == 'flat': w = s.white(); return s.fan([(q, smooth(q) if smooth else n, w, (*c, a)) for q in p])
        if along is None: along = unit(cross((0, 0, 1), n)) if abs(n[2]) < .999 else (1, 0, 0)
        up = cross(n, along); base = base or (0, 0, 0); y0, rows, tall = s.page_.strip[mat]; f = lambda q: dot(sub(q, base), up); big = (1, 4, 8, 8)[s.l]; tall *= big; lo, hi = min(map(f, p)), max(map(f, p)); tall *= min(STRETCH.get(mat, 1), max(1, math.ceil((hi - lo) / tall))); i = math.floor(lo / tall + 1e-4); k = stone.PPM / stone.W / big       # far off stones may be larger, and need fewer cuts
        E = [dot(r, along) for r in p]; e0, e1 = min(E) * k, max(E) * k; free = 1 - (e1 - e0)       # every course begins elsewhere on the page, so that no stain comes again above itself
        U = lambda r, i=0: dot(r, along) * k + ((i * .377 + shift) % 1 * free - e0 if free > 0 else 0)
        if s.coarse: g = min(1, tall / max(hi - lo, 1e-6)); return s.wide([(r, smooth(r) if smooth else n, (U(r), s.v(y0 + (f(r) - lo) * g * rows / tall)), (*c, a)) for r in p])
        while i * tall < hi - 1e-4:
            q = clip(p, f, i * tall)
            if len(q) > 2: q = clip(q, lambda r: -f(r), -(i + 1) * tall)
            if len(q) > 2: s.wide([(r, smooth(r) if smooth else n, (U(r, i), s.v(y0 + (f(r) - i * tall) * rows / tall)), (*c, a)) for r in q])
            i += 1
    def pane(s, p, name, tint=1.0, a=0.0):
        """An upright polygon that wears one cell as a picture, its foot at z = 0: a fire wall."""
        n = normal(p); w, h = s.page_.size[name]; x, y, tw, th = s.page_.cell[name]
        if abs(n[2]) > .5: x, y, tw, th = x + tw * .4, y + th * .5, 8, 8
        al = unit(cross((0, 0, 1), n)) if abs(n[2]) < .9 else (1, 0, 0); E = [dot(q, al) for q in p]; e0 = min(E); w = max(w, max(E) - e0) if max(E) - e0 > w * .5 else w; c = (tint,) * 3 if isinstance(tint, (int, float)) else tuple(tint)
        s.fan([(q, n, ((x + min(1, (e - e0) / w) * tw) / stone.W, s.v(y + min(1, max(0, q[2] / h)) * th)), (*c, a)) for q, e in zip(p, E)])
    def wide(s, c):                                                     # U must stay within the page
        while True:
            m = min(q[2][0] for q in c); m = math.floor(m + 1e-6)
            if max(q[2][0] for q in c) <= m + 1 + 1e-6: return s.fan([(p, n, (min(1, max(0, uv[0] - m)), uv[1]), t) for p, n, uv, t in c])
            one, rest = halve(c, m + 1); s.fan([(p, n, (min(1, max(0, uv[0] - m)), uv[1]), t) for p, n, uv, t in one]); c = rest
            if len(c) < 3: return
    def cell(s, o, along, up, w, h, name, tint=1.0, a=0.0, flip=False, n=None):
        x, y, tw, th = s.page_.cell[name]; n = n or unit(cross(along, up)); c = (tint,) * 3 if isinstance(tint, (int, float)) else tuple(tint)
        q = [(add(add(o, along, w * u), up, h * v), n, ((x + (1 - u if flip else u) * tw) / stone.W, s.v(y + v * th)), (*c, a)) for u, v in ((0, 0), (1, 0), (1, 1), (0, 1))]
        s.fan(q) if name not in HOLES else s.cuts.extend([(q[0], q[1], q[2]), (q[0], q[2], q[3])])
    def band(s, p, q, high, name, tint=1.0, up=(0, 0, 1), u=None, n=None):
        """The strip `name` once from p to q, `high` metres up; u: metres of the strip it shows, else as many as keep its proportions. The game draws both sides of every face."""
        d = sub(q, p); L = math.sqrt(dot(d, d)); al = unit(d); y0, rows, tall = s.page_.strip[name]; u = u or L * tall / high; k = stone.PPM / stone.W; n = n or unit(cross(al, up)); c = (tint,) * 3 if isinstance(tint, (int, float)) else tuple(tint); at, out = 0.0, s.cuts if name in stone.CUT else s.tri
        while at < u - 1e-4:
            to = min(u, at + 1 / k); A, B = add(p, al, L * at / u), add(p, al, L * to / u); C = [(A, n, (0, s.v(y0)), (*c, 0)), (B, n, ((to - at) * k, s.v(y0)), (*c, 0)), (add(B, up, high), n, ((to - at) * k, s.v(y0 + rows)), (*c, 0)), (add(A, up, high), n, (0, s.v(y0 + rows)), (*c, 0))]
            for t in ((0, 1, 2), (0, 2, 3)): out.append(tuple(C[i] for i in t))
            at = to
    def put(s, o, turn=0.0, at=(0, 0, 0), size=1.0, mirror=False):
        super().put(o, turn, at, size, mirror); t = kit.Mesh(0); t.tri = o.cuts; z = kit.Mesh(0); z.put(t, turn, at, size, mirror); s.cuts += z.tri; return s
    def count(s): return len(s.tri) + len(s.cuts)
    def object(s, name, collection, mat=None):
        import bpy
        T = s.tri + s.cuts; solid = len(s.tri); key, F, keep = {}, [], []
        for i, t in enumerate(T):
            f = [key.setdefault(tuple(round(x, 3) for x in p), len(key)) for p, *_ in t]
            if len(set(f)) == 3: F.append(f); keep.append(i)
        me = bpy.data.meshes.new(name); me.from_pydata(list(key), [], F); uv = me.uv_layers.new(name='uv'); col = me.color_attributes.new('col', 'FLOAT_COLOR', 'CORNER'); C = [c for i in keep for c in T[i]]
        uv.data.foreach_set('uv', [x for c in C for x in c[2]]); col.data.foreach_set('color', [min(1.0, x) for c in C for x in c[3]]); me.polygons.foreach_set('use_smooth', [True] * len(me.polygons)); me.normals_split_custom_set([c[1] for c in C]); me.materials.append(material_(s.page_.name, False)); me.materials.append(material_(s.page_.name, True))
        me.polygons.foreach_set('material_index', [int(i >= solid) for i in keep]); o = bpy.data.objects.new(name, me); collection.objects.link(o); return o
    def finish(s, reach=9.0, strength=.60, rays=None):
        s.shadow(rays=rays or (26, 16, 10, 8)[s.l], reach=reach, strength=strength); return s
STRETCH = {'smooth': 12, 'flutes': 30, 'plate': 12, 'zinc': 6, 'lead': 6, 'gravel': 8, 'setts': 4, 'turf': 8, 'chalk': 2, 'panes': 2}         # what has no courses may be drawn out upwards: fewer cuts
HOLES = {'group', 'shield', 'statue', 'dormer', 'dormer2', 'oeil', 'gable', 'bow', 'clock', 'rose', 'lancet', 'lancet1', 'louvre', 'portal', 'arched', 'great', 'arch'}
def halve(c, at):
    """A polygon of corners (place, normal, uv, colour) cut where U is `at`."""
    out = [[], []]
    for i in range(len(c)):
        a, b = c[i], c[(i + 1) % len(c)]; ka, kb = a[2][0] - at, b[2][0] - at
        if ka <= 1e-7: out[0].append(a)
        if ka >= -1e-7: out[1].append(a)
        if ka * kb < -1e-14: t = ka / (ka - kb); m = tuple(tuple(x + (y - x) * t for x, y in zip(p, q)) for p, q in zip(a, b)); out[0].append(m); out[1].append(m)
    return out
def material_(page, cut):
    import bpy
    name = page + '_cut' * cut; m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m['cut'] = int(cut); N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']; t = N.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(f'{kit.FOLDER}/{page}_base.png', check_existing=True); t.image.alpha_mode = 'CHANNEL_PACKED'
    u = N.new('ShaderNodeUVMap'); u.uv_map = 'uv'; a = N.new('ShaderNodeVertexColor'); a.layer_name = 'col'; x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; L.new(u.outputs[0], t.inputs[0]); L.new(t.outputs[0], x.inputs[6]); L.new(a.outputs[0], x.inputs[7]); L.new(x.outputs[2], b.inputs['Base Color'])
    b.inputs['Roughness'].default_value = .9; b.inputs['Specular IOR Level'].default_value = .25
    if cut: g = N.new('ShaderNodeMath'); g.operation = 'GREATER_THAN'; g.inputs[1].default_value = .5; L.new(t.outputs[1], g.inputs[0]); L.new(g.outputs[0], b.inputs['Alpha'])
    return m

# ---- plans: lists of points, counter-clockwise from above, so that the outside is on the right hand
def rect(x0, y0, x1, y1): return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
def ring(cx, cy, r, n, a0=0.0): return [(cx + r * math.cos(a0 + TAU * k / n), cy + r * math.sin(a0 + TAU * k / n)) for k in range(n)]
def side(p, q): d = math.dist(p, q); return ((q[0] - p[0]) / d, (q[1] - p[1]) / d), ((q[1] - p[1]) / d, -(q[0] - p[0]) / d), d       # along, outwards, length
def outset(P, d, closed=True):
    """The plan moved outwards by d, its corners mitred."""
    n = len(P); out = []
    for i in range(n):
        a, b, c = P[i - 1], P[i], P[(i + 1) % n]
        if not closed and i in (0, n - 1): o = side(b, c)[1] if i == 0 else side(a, b)[1]; out.append((b[0] + o[0] * d, b[1] + o[1] * d)); continue
        o1, o2 = side(a, b)[1], side(b, c)[1]; k = d / max(.25, 1 + o1[0] * o2[0] + o1[1] * o2[1]); out.append((b[0] + (o1[0] + o2[0]) * k, b[1] + (o1[1] + o2[1]) * k))
    return out
def ears(P):
    """Triangles of a plan of any shape."""
    I = list(range(len(P))); out = []; ar = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    for _ in range(4 * len(P)):
        if len(I) < 3: break
        for k in range(len(I)):
            a, b, c = P[I[k - 1]], P[I[k]], P[I[(k + 1) % len(I)]]
            if ar(a, b, c) <= 1e-9: continue
            if any(ar(a, b, P[j]) >= 0 and ar(b, c, P[j]) >= 0 and ar(c, a, P[j]) >= 0 for j in I if P[j] not in (a, b, c)): continue
            out.append((a, b, c)); I.pop(k); break
        else: break
    return out
def lid(m, P, z, mat='zinc', tint=.9, **k):
    if len(P) < 5 and len(P) > 2 and all(((P[(i + 1) % len(P)][0] - P[i][0]) * (P[(i + 2) % len(P)][1] - P[i][1]) - (P[(i + 1) % len(P)][1] - P[i][1]) * (P[(i + 2) % len(P)][0] - P[i][0])) > 0 for i in range(len(P))): return m.poly([(*p, z) for p in P], mat, tint, n=(0, 0, 1), **k)
    for t in ears(P): m.poly([(*p, z) for p in t], mat, tint, n=(0, 0, 1), **k)
def walls(m, P, z0, z1, mat='lime', tint=1.0, closed=True, skip=(), a=0.0):
    for i in range(len(P) if closed else len(P) - 1):
        if i in skip: continue
        p, q = P[i], P[(i + 1) % len(P)]; m.poly([(*p, z0), (*q, z0), (*q, z1), (*p, z1)], mat, tint, a)
def sweep(m, P, prof, mat='smooth', tint=1.0, closed=True, skip=()):
    """A moulding round a plan: prof = [(outwards, height) ...] from below up."""
    R = [outset(P, o, closed) for o, _ in prof]; N = len(P)
    for i in range(N if closed else N - 1):
        if i in skip: continue
        for k in range(len(prof) - 1):
            if prof[k] == prof[k + 1]: continue
            j = (i + 1) % N; under = prof[k + 1][0] > prof[k][0] + 1e-6 and prof[k + 1][1] - prof[k][1] < .02; m.poly([(*R[k][i], prof[k][1]), (*R[k][j], prof[k][1]), (*R[k + 1][j], prof[k + 1][1]), (*R[k + 1][i], prof[k + 1][1])], mat, dim_(tint, .62 if under else 1))
def dim_(t, k): return t * k if isinstance(t, (int, float)) else tuple(x * k for x in t)
def course(m, P, z, high=.3, out=.18, tint=1.02, closed=True, mat='smooth', skip=()):      # a plain string course
    if m.l == 0: sweep(m, P, [(0, z), (out, z), (out, z + high), (0, z + high + out * .3)], mat, tint, closed, skip)
    elif m.l == 1: sweep(m, P, [(0, z), (out, z + high * .3), (0, z + high)], mat, tint, closed, skip)
def cornice(m, P, z, high=1.0, out=.8, closed=True, tint=1.0, skip=(), top='zinc'):
    """The great cornice: a band of brackets and mouldings that leans outwards, then its own small roof."""
    if m.l > 2: return
    if m.l == 2: return sweep(m, P, [(0, z), (out, z + high), (0, z + high * 1.05)], 'smooth', tint, closed, skip)
    N = len(P); A, B, C = outset(P, .06, closed), outset(P, out, closed), outset(P, -1.0, closed)
    for i in range(N if closed else N - 1):
        if i in skip: continue
        j = (i + 1) % N; p, q = (*A[i], z), (*A[j], z); e = side(P[i], P[j]); up = (e[1][0] * (out - .06) * .55, e[1][1] * (out - .06) * .55, high * .86); m.band(p, q, 1.0, 'cornice', tint, up, u=math.dist(p, q) * .9 / high, n=(e[1][0], e[1][1], 0))
        m.poly([(*add2(A[i], B[i], .55), z + high * .86), (*add2(A[j], B[j], .55), z + high * .86), (*B[j], z + high * .86), (*B[i], z + high * .86)], 'smooth', dim_(tint, .55)); m.poly([(*B[i], z + high * .86), (*B[j], z + high * .86), (*B[j], z + high), (*B[i], z + high)], 'smooth', dim_(tint, 1.04)); m.poly([(*B[i], z + high), (*B[j], z + high), (*C[j], z + high + .06), (*C[i], z + high + .06)], top, .95)
def add2(a, b, t): return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
def mansard(m, P, z, rise, back, mat='slate', tint=1.0, top='zinc', skip=(), crest=.0, ridge=None):
    """A steep roof round a plan, `back` metres in at the top of `rise`; over it a flat of zinc, or a low hip up to `ridge`."""
    Q = outset(P, -back)
    for i in range(len(P)):
        if i not in skip: j = (i + 1) % len(P); m.poly([(*P[i], z), (*P[j], z), (*Q[j], z + rise), (*Q[i], z + rise)], mat, tint)
    if ridge and len(P) == 4:
        (x0, y0), (x1, y1) = Q[0], Q[2]; w, d = x1 - x0, y1 - y0; e = min(w, d) / 2; h = z + rise + ridge; a, b = ((x0 + e, (y0 + y1) / 2, h), (x1 - e, (y0 + y1) / 2, h)) if w >= d else (((x0 + x1) / 2, y0 + e, h), ((x0 + x1) / 2, y1 - e, h)); q = [(*p, z + rise) for p in Q]
        for f in (([q[0], q[1], b, a], [q[1], q[2], b], [q[2], q[3], a, b], [q[3], q[0], a]) if w >= d else ([q[0], q[1], a], [q[1], q[2], b, a], [q[2], q[3], b], [q[3], q[0], a, b])): m.poly(f, top, .92)
    else: lid(m, Q, z + rise, top)
    if m.l == 0 and crest: walls_band(m, Q, z + rise, crest, 'railing')
    elif m.l == 0: sweep(m, Q, [(.06, z + rise - .10), (.16, z + rise), (0, z + rise + .16)], 'lead', .9)
def walls_band(m, P, z, high, name, tint=1.0, closed=True, skip=()):
    for i in range(len(P) if closed else len(P) - 1):
        if i not in skip: m.band((*P[i], z), (*P[(i + 1) % len(P)], z), high, name, tint)
def hip(m, x0, y0, x1, y1, z, rise, mat='slate', tint=1.0, over=.3, ends=(1, 1)):
    """A roof over a rectangle, the ridge along its longer side; ends: 1 hipped, 0 a gable (which is not drawn)."""
    x0, y0, x1, y1 = x0 - over, y0 - over, x1 + over, y1 + over; w, d = x1 - x0, y1 - y0; e = min(w, d) / 2; h = z + rise; long_ = w >= d; q = [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)]
    a, b = ((x0 + e * ends[0], (y0 + y1) / 2, h), (x1 - e * ends[1], (y0 + y1) / 2, h)) if long_ else (((x0 + x1) / 2, y0 + e * ends[0], h), ((x0 + x1) / 2, y1 - e * ends[1], h))
    for f in (([q[0], q[1], b, a], [q[1], q[2], b], [q[2], q[3], a, b], [q[3], q[0], a]) if long_ else ([q[0], q[1], a], [q[1], q[2], b, a], [q[2], q[3], b], [q[3], q[0], a, b])): m.poly(f, mat, tint)
# ---- openings along a wall
SIZE = stone.PAGE.size
def openings(m, p, q, z, name, n, w=None, h=None, out=.06, far=1, margin=0.0, tint=1.0, skip=(), only=None, pitch=None):
    """n windows of one row between p and q; name may be a list, taken in turn. far: the last level that shows them singly. pitch: metres from one to the next, instead of the whole width."""
    al, o, L = side(p, q); al3 = (*al, 0)
    if m.l > far: return
    names = [name] if isinstance(name, str) else name; S = pitch * n if pitch else L - 2 * margin; m0 = (L - S) / 2
    for i in range(n):
        if i in skip or (only is not None and i not in only): continue
        k = names[i % len(names)]; W, H_ = w or m.page_.size[k][0], h or m.page_.size[k][1]; u = m0 + S * (i + .5) / n - W / 2; m.cell((p[0] + al[0] * u + o[0] * out, p[1] + al[1] * u + o[1] * out, z), al3, (0, 0, 1), W, H_, k, tint)
def piers(m, p, q, z0, z1, n, w=.9, out=.25, mat='smooth', cell=None, tint=1.03, ends=True, far=1, margin=0.0):
    """Pilasters between the bays: n + 1 of them. cell: 'pilaster' paints flutes and a capital on their face."""
    al, o, L = side(p, q)
    if m.l > far: return
    for i in range(n + 1):
        if not ends and i in (0, n): continue
        u = margin + (L - 2 * margin) * i / n; u = min(max(u, w / 2), L - w / 2); a, b = u - w / 2, u + w / 2; F = lambda u, d, z: (p[0] + al[0] * u + o[0] * d, p[1] + al[1] * u + o[1] * d, z)
        if cell: m.cell(F(a, out, z0), (*al, 0), (0, 0, 1), w, z1 - z0, cell, tint)
        else: m.poly([F(a, out, z0), F(b, out, z0), F(b, out, z1), F(a, out, z1)], mat, tint)
        if m.l == 0: m.poly([F(b, out, z0), F(b, 0, z0), F(b, 0, z1), F(b, out, z1)], mat, tint); m.poly([F(a, 0, z0), F(a, out, z0), F(a, out, z1), F(a, 0, z1)], mat, tint)
def dark(m, p, q, z0, z1, share=.45, tint=(.10, .105, .105), out=.05, margin=.0, wall='lime'):    # far off a row of windows is one darker band
    if m.l != 2: return
    al, o, L = side(p, q); c = tuple(x * share + y * (1 - share) for x, y in zip(tint, linear(m.page_.mean(wall)))); u0, u1 = margin, L - margin; F = lambda u, z: (p[0] + al[0] * u + o[0] * out, p[1] + al[1] * u + o[1] * out, z); m.poly([F(u0, z0), F(u1, z0), F(u1, z1), F(u0, z1)], 'flat', c)
def dormers(m, P, z, name='dormer', pitch=4.0, inset=.9, w=1.6, h=2.4, only=None, deep=2.2, margin=2.0):
    """Windows standing in the foot of a mansard, with small roofs behind them."""
    if m.l > 1: return
    for i in range(len(P)):
        if only is not None and i not in only: continue
        p, q = P[i], P[(i + 1) % len(P)]; al, o, L = side(p, q); n = max(1, round((L - 2 * margin) / pitch))
        for k in range(n):
            u = margin + (L - 2 * margin) * (k + .5) / n - w / 2; F = lambda u, d, z: (p[0] + al[0] * u - o[0] * d, p[1] + al[1] * u - o[1] * d, z); m.cell(F(u, inset * .3, z), (*al, 0), (0, 0, 1), w, h, name)
            if m.l == 0 and name != 'oeil':
                T = z + h * .84
                for a, b in ((u + w * .94, 1), (u + w * .06, -1)): g = [F(a, inset * .3 + .03, z), F(a, deep, z), F(a, deep, T), F(a, inset * .3 + .03, T)]; m.poly(g if b > 0 else g[::-1], 'zinc', .8)
                m.poly([F(u + w * .06, inset * .3 + .03, T), F(u + w * .94, inset * .3 + .03, T), F(u + w * .94, deep, T + .1), F(u + w * .06, deep, T + .1)], 'zinc', 1.0)
# ---- round things
def turned(m, cx, cy, prof, n, mat='smooth', tint=1.0, a0=0.0, smooth=True, a1=None, keep=False, per=None):
    """A body turned about the upright: prof = [(radius, height) ...]; per: how often the strip goes round (else as it falls)."""
    l = m.l; N = (n if n <= 8 else max(8, round(n * (1, .66, .4)[l] / 2) * 2)) if l < 3 else 6; prof = prof if l < 2 or keep and l < 3 else thin_(prof, 4 if l > 2 else 6); span = (a1 - a0) if a1 is not None else TAU
    pt = lambda r, k: (cx + r * math.cos(a0 + span * k / N), cy + r * math.sin(a0 + span * k / N))
    for (r0, z0), (r1, z1) in zip(prof, prof[1:]):
        L = math.hypot(r0 - r1, z1 - z0)
        if L < 1e-6: continue
        sl, cz = (r0 - r1) / L, (z1 - z0) / L; sm = (lambda p, sl=sl, cz=cz: unit((( p[0] - cx) * cz, (p[1] - cy) * cz, sl * max(1e-3, math.hypot(p[0] - cx, p[1] - cy))))) if smooth and N > 8 else None
        for k in range(N):
            q = [(*pt(r0, k), z0), (*pt(r0, k + 1), z0), (*pt(r1, k + 1), z1), (*pt(r1, k), z1)]; q = [q[0], q[2], q[3]] if r0 < 1e-3 else q[:3] if r1 < 1e-3 else q; m.poly(q, mat, tint, 0.0, None if r0 > 1e-3 else unit(sub((*pt(r1, k + 1), 0), (*pt(r1, k), 0))), (*pt(r0, k), z0), smooth=sm)
def thin_(p, n):
    if len(p) <= n: return p
    keep = {0, len(p) - 1}
    while len(keep) < n:                                                # the point farthest from the line stays
        K = sorted(keep); best = max(((abs((p[b][0] - p[a][0]) * (p[a][1] - p[i][1]) - (p[a][0] - p[i][0]) * (p[b][1] - p[a][1])) / (math.dist(p[a], p[b]) or 1), i) for a, b in zip(K, K[1:]) for i in range(a + 1, b)), default=None)
        if not best: break
        keep.add(best[1])
    return [p[i] for i in sorted(keep)]
def bowl(r, z, rise, n=6, r1=0.0, k=1.0):                                # the curve of a dome from radius r at z up to r1 at z + rise; k below 1: more pointed
    a1 = math.acos(min(1, (r1 / r) ** k)); return [(r * max(0, math.cos(a1 * i / n)) ** (1 / k), z + rise * math.sin(a1 * i / n) / math.sin(a1)) for i in range(n + 1)]
def column(m, x, y, z0, z1, r, order='leaf', n=12, mat='smooth', tint=1.04, base=True):
    if m.l > 1: return m.box(x - r * .85, y - r * .85, z0, x + r * .85, y + r * .85, z1, 'smooth', dim_(tint, .92), top=False) if m.l == 2 else None
    h = z1 - z0; c = min(r * 2.3, h * .14); n = n if m.l == 0 else 6
    if base and m.l == 0: m.box(x - r * 1.35, y - r * 1.35, z0, x + r * 1.35, y + r * 1.35, z0 + r * .5, 'smooth', tint)
    m.pole((x, y, z0 + (r * .5 if base else 0)), (x, y, z1 - c), r, r * .85, n, mat, tint, cap=False)
    if order == 'leaf':
        if m.l == 0: [m.cell((x + r * 1.02 * math.cos(a + math.pi / 4) * 1.12, y + r * 1.02 * math.sin(a + math.pi / 4) * 1.12, z1 - c), (-math.sin(a + math.pi / 2), math.cos(a + math.pi / 2), 0), unit((math.cos(a + math.pi / 2) * .18, math.sin(a + math.pi / 2) * .18, 1)), r * 1.6, c, 'capital', tint) for a in (0, math.pi / 2, math.pi, 3 * math.pi / 2)]
        else: m.box(x - r * 1.05, y - r * 1.05, z1 - c, x + r * 1.05, y + r * 1.05, z1, 'smooth', dim_(tint, .87), top=False)
        if m.l == 0: m.box(x - r * 1.35, y - r * 1.35, z1 - r * .28, x + r * 1.35, y + r * 1.35, z1, 'smooth', tint, bottom=True)
    else: m.box(x - r * 1.2, y - r * 1.2, z1 - r * .55, x + r * 1.2, y + r * 1.2, z1, 'smooth', tint, bottom=True)
def columns(m, p, q, n, z0, z1, r, ends=True, **k):
    for i in range(n):
        t = i / (n - 1) if ends else (i + .5) / n; column(m, p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t, z0, z1, r, **k)
def pediment(m, p, q, z, rise, deep, tint=1.0, cell='carved', roof='zinc', out=.4):
    """A gable over a front from p to q, its roof going back `deep` metres."""
    al, o, L = side(p, q); F = lambda u, d, z: (p[0] + al[0] * u + o[0] * d, p[1] + al[1] * u + o[1] * d, z); t = .13 * rise + .25
    m.poly([F(0, -.35, z), F(L, -.35, z), F(L / 2, -.35, z + rise)], 'smooth', dim_(tint, .92))
    if m.l < 2 and cell: h = rise * .62; w = L * (1 - h / rise) * .98; m.cell(F(L / 2 - w / 2, -.28, z), (*al, 0), (0, 0, 1), w, h, cell, tint); m.poly([F(0, -.30, z), F(L / 2 - w / 2, -.30, z), F(L / 2 - w / 2, -.30, z + h * .98)], 'smooth', tint) if m.l == 0 else None
    for a, b in ((0, 1), (1, 0)):
        u0, u1 = (-out, L / 2) if a == 0 else (L / 2, L + out); z0, z1 = (z - out * rise * 2 / L, z + rise) if a == 0 else (z + rise, z - out * rise * 2 / L); m.poly([F(u0, out, z0 + t), F(u1, out, z1 + t), F(u1, -deep, z1 + t), F(u0, -deep, z0 + t)], roof, 1.0)
        if m.l < 3: m.poly([F(u0, out, z0), F(u1, out, z1), F(u1, out, z1 + t), F(u0, out, z0 + t)], 'smooth', dim_(tint, 1.05)); m.poly([F(u0, out, z0), F(u0, -.35, z0), F(u1, -.35, z1), F(u1, out, z1)], 'smooth', dim_(tint, .6))
def portico(m, p, q, z0, z1, n, r, deep, ent=2.6, rise=None, rows=1, cell='carved', steps=8, order='leaf', tint=1.0):
    """Columns before a front from p to q (the line of the columns' middles), what they carry, and a gable."""
    al, o, L = side(p, q); F = lambda u, d: (p[0] + al[0] * u - o[0] * d, p[1] + al[1] * u - o[1] * d); [columns(m, F(0, d * deep / rows), F(L, d * deep / rows), n, z0, z1, r, order=order, tint=dim_(tint, 1.04)) for d in range(rows)]
    a = r * 1.25; P = [F(-a, -a), F(L + a, -a), F(L + a, deep + a), F(-a, deep + a)]; entablature(m, P, z1, ent, tint=tint)
    m.poly([(*F(-a, deep + a), z1), (*F(L + a, deep + a), z1), (*F(L + a, -a), z1), (*F(-a, -a), z1)], 'smooth', .5) if m.l < 2 else None
    if rise: pediment(m, F(-a, -a), F(L + a, -a), z1 + ent, rise, deep + a, tint, cell)
    else: lid(m, P, z1 + ent)
    if steps: stairs(m, F(-a, -a), F(L + a, -a), z0, steps, tint=tint)
def entablature(m, P, z, ent, closed=True, tint=1.0, frieze_=True, out=None, skip=()):
    walls(m, P, z, z + ent * .72, 'smooth', dim_(tint, 1.02), closed, skip)
    if m.l == 0: sweep(m, P, [(0, z + ent * .30), (.10, z + ent * .32), (.10, z + ent * .38), (0, z + ent * .38)], 'smooth', tint, closed, skip); [m.band((*p, z + ent * .40), (*q, z + ent * .40), ent * .30, 'frieze', tint) for i, (p, q) in edges_(outset(P, .03, closed), closed) if i not in skip] if frieze_ else None
    cornice(m, P, z + ent * .70, ent * .30, out or ent * .30, closed, tint, skip)
def edges_(P, closed=True): return [(i, (P[i], P[(i + 1) % len(P)])) for i in range(len(P) if closed else len(P) - 1)]
def stairs(m, p, q, z, n, tread=.42, ends=0.0, tint=1.0):
    """Steps down from height z to the ground before the line p to q."""
    if m.l > 1 or z <= 0: return
    al, o, L = side(p, q); n = n if m.l == 0 else max(2, n // 3); t = z / n; d = tread * (n if m.l else n) / n * (1 if m.l == 0 else 3); F = lambda u, e, zz: (p[0] + al[0] * u + o[0] * e, p[1] + al[1] * u + o[1] * e, zz)
    for i in range(n): h, e = z - t * i, d * (i + 1); m.poly([F(0, d * i, h), F(L, d * i, h), F(L, e, h), F(0, e, h)][::-1] if 0 else [F(0, e, h), F(L, e, h), F(L, d * i, h), F(0, d * i, h)], 'smooth', tint); m.poly([F(0, e, h - t - (.5 if i == n - 1 else 0)), F(L, e, h - t - (.5 if i == n - 1 else 0)), F(L, e, h), F(0, e, h)], 'smooth', dim_(tint, .85))
    for u in (0, L): Q = [F(u, 0, -.5), F(u, d * n, -.5), F(u, d * n, t), F(u, 0, z)]; m.poly(Q if u else Q[::-1], 'smooth', dim_(tint, .95))
def figure(m, x, y, z, h, tint=1.0, mat='smooth', n=6):                 # a statue seen from below: robe, chest, head
    if m.l > 1: return m.pole((x, y, z), (x, y, z + h), h * .16, h * .06, 4, mat, tint, cap=False) if m.l == 2 and h > 5 else None
    n = n if m.l == 0 else 4; P = [(.17, 0), (.13, .30), (.16, .62), (.17, .74), (.07, .82), (.075, .86), (.08, .93), (.0, 1.0)] if m.l == 0 else [(.16, 0), (.16, .7), (.06, 1.0)]
    for (r0, a), (r1, b) in zip(P, P[1:]): m.pole((x, y, z + a * h), (x, y, z + b * h), r0 * h, max(r1 * h, .001), n, mat, tint, cap=False)
def pinnacle(m, x, y, z0, z1, w, spire=.45, tint=1.0, mat='smooth'):
    """A small gothic tower: a square shaft with a steep pyramid."""
    if m.l > 2: return
    zs = z1 - (z1 - z0) * spire; m.l == 1 and z1 - z0 < 9 or m.box(x - w / 2, y - w / 2, z0, x + w / 2, y + w / 2, zs, mat, tint, top=False); e = w * .62; zs = z0 if m.l == 1 and z1 - z0 < 9 else zs; c = [(x - e, y - e, zs), (x + e, y - e, zs), (x + e, y + e, zs), (x - e, y + e, zs)]
    for i in range(4): m.poly([c[i], c[(i + 1) % 4], (x, y, z1)], mat, dim_(tint, .96))
def barrel(m, x0, x1, y0, y1, z, rise, mat='panes', n=10, tint=1.0, ends=(1, 1), end='panes', ridge=0.0):
    """A vault along x over y0..y1."""
    n = max(4, round(n * (1, .8, .6, .4)[m.l] / 2) * 2); c, h = (y0 + y1) / 2, (y1 - y0) / 2; P = [(c - h * math.cos(math.pi * i / n), z + rise * math.sin(math.pi * i / n)) for i in range(n + 1)]
    sm = lambda p: unit((0, (p[1] - c) / h / h, (p[2] - z) / rise / rise + 1e-4))
    for (a, za), (b, zb) in zip(P, P[1:]): m.poly([(x0, a, za), (x1, a, za), (x1, b, zb), (x0, b, zb)], mat, tint, smooth=sm)
    for x, e, s_ in ((x0, ends[0], -1), (x1, ends[1], 1)):
        if e:
            q = [(x, a, b) for a, b in P]; q = q if s_ < 0 else q[::-1]
            q = q[::-1] if normal(q)[0] * s_ < 0 else q; m.poly(q, end, dim_(tint, .9))
def girder(m, p, q, high, tint, up=(0, 0, 1), name='lattice', per=None, n=None):
    """An iron girder, seen through: the strip `lattice` between two places; per: metres from cross to cross, else as it falls."""
    L = math.dist(p, q); m.band(p, q, high, name, tint, up, u=(round(L / per) or 1) * 1.6 if per else max(1, round(L / high)) * 1.6, n=n)
def boxgirder(m, p, q, w, h, tint, up=(0, 0, 1), per=None):              # four of them round a square
    d = unit(sub(q, p)); s_ = unit(cross(d, up)); u = cross(s_, d); c = [(-1, -1), (1, -1), (1, 1), (-1, 1)]; P = [[add(add(e, s_, i * w / 2), u, j * h / 2) for i, j in c] for e in (p, q)]
    for k in range(4): j = (k + 1) % 4; girder(m, P[0][k], P[1][k], math.dist(P[0][k], P[0][j]), tint, unit(sub(P[0][j], P[0][k])), per=per)
def parts(city, build, MODELS, per=10):
    """The end of a script of landmarks: `per` models to a file; arguments: which files, or `all`, one after the other in one run."""
    a = [x for x in (sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []) if x[0] != '-']; n = math.ceil(len(MODELS) / per)
    bad = []
    for p in range(n) if 'all' in a else [int(x) for x in a or '0']:
        start(); q = build(list(MODELS)[p * per:(p + 1) * per]).values()
        try: export(f'{city}{p}', q, 'landmark', 'stone')
        except SystemExit: f = sys.modules['common.finish']; bad += f.problems; f.problems.clear()          # the other files are made all the same
    if bad: raise SystemExit(1)
def model_(name, f, kind='landmark', page='stone', **props):
    """Four levels of one builder f(l), as a collection."""
    return kit.model(name, [f(l) for l in range(4)], atlas=page, kind=kind, thin=1, **props)

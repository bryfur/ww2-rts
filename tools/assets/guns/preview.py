#!/usr/bin/env -S uv run --no-project --with mathutils --with numpy --with pillow python
"""Quick pictures of a model's shape without Blender (a few seconds, no waiting for a place): plain colours, one light, no shadows.
  tools/assets/guns/preview.py at.py pak36 [--elev=20] [--big=side,front,...]   ->   shots/p.Pak36.png
Side, front, above; three quarters firing and from behind; on the road; the three coarser levels."""
import sys, os, types, math
import numpy as np
from PIL import Image, ImageDraw
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here)

# What stands in for Blender: materials are colours, building does nothing.
class Colours(types.ModuleType):
    plain = dict(steel=(.32, .32, .33), rubber=(.17, .17, .17), canvas=(.52, .50, .40), rope=(.50, .42, .29), leather=(.27, .19, .13), wood=(.48, .38, .27), glass=(.1, .12, .13), marking=(.9, .9, .87), cloth=(.5, .5, .4))
    def __getattr__(s, name):
        if name.startswith('__'): raise AttributeError(name)
        return lambda *a, **k: a[0] if a and isinstance(a[0], tuple) else k.get('rgb', s.plain.get(name, (.5, .4, .3)))
bpy = types.ModuleType('bpy'); sys.modules['bpy'] = bpy
common = types.ModuleType('common'); common.mat = Colours('common.mat'); common.__path__ = []; sys.modules['common'] = common; sys.modules['common.mat'] = common.mat
from mathutils import Matrix, Vector as V, Euler
import kit, check
kit.Model.build = lambda s, kind='gun', levels=(1, 2, 3): (setattr(s, 'kind', kind), s)[1]

def ears(w):
    """A flat outline, perhaps with bays in it, cut into triangles."""
    n = sum((w[j - 1].cross(w[j]) for j in range(len(w))), V((0, 0, 0)))
    left, out = list(range(len(w))), []
    side = lambda a, b, c: (b - a).cross(c - a).dot(n)
    while len(left) > 3:
        for k in range(len(left)):
            i, j, l = left[k - 1], left[k], left[(k + 1) % len(left)]
            if side(w[i], w[j], w[l]) > 0 and not any(side(w[i], w[j], w[q]) > 0 and side(w[j], w[l], w[q]) > 0 and side(w[l], w[i], w[q]) > 0 for q in left if q not in (i, j, l)): break
        out.append((left[k - 1], left[k], left[(k + 1) % len(left)])); left.pop(k)
    return out + [tuple(left)]

def triangles(m, level):
    """{part: (n, 3, 3) points in the model, (n, 3) colours, (n,) smooth}"""
    keep = m.choose(level, kit.LIMITS[m.kind][level]) if level else None
    out = {}
    for p in m.parts:
        q = p.same or p
        if keep is not None and q.name not in keep: continue
        T, C = [], []
        shift = Matrix.Translation(p.origin) @ Matrix.Rotation(math.radians(p.turn - q.turn), 4, 'Z') @ Matrix.Translation(-q.origin) if p.same else Matrix.Identity(4)
        for i, (draw, mat, F, smooth, shown) in enumerate(q.items):
            if level not in shown or keep is not None and i not in keep[q.name]: continue
            v, f = draw(level)
            M = shift @ F
            w = [M @ V(x) for x in v]
            flip = M.determinant() < 0
            c = m.materials[mat]()
            for g in f:
                g = list(g)[::-1] if flip else list(g)
                if len(g) <= 4: tri = [(0, k, k + 1) for k in range(1, len(g) - 1)]
                else: tri = ears([w[j] for j in g])
                for t in tri: T.append([w[g[j]] for j in t]); C.append(c)
        if T: out[p.name] = np.array(T, 'f4'), np.array(C, 'f4')
    return out

def turned_in(m):
    """Closed shells whose faces look inwards, level 0 and 1."""
    bad = []
    for p in m.parts:
        for i, (draw, mat, F, smooth, shown) in enumerate(p.items):
            for level in range(4):
                if level not in shown: continue
                v, f = draw(level)
                if not f: continue
                w = [F @ V(x) for x in v]; mid = sum(w, V((0, 0, 0))) / len(w); flip = -1 if F.determinant() < 0 else 1
                if len({frozenset(g) for g in f}) < len(f): bad.append(f'{p.name}[{i}] {mat} level {level}: two faces on the same points')
                edges = {(g[k - 1], g[k]) for g in f for k in range(len(g))}
                if any((b, a) not in edges for a, b in edges): continue
                vol, area, open_ = 0, 0, V((0, 0, 0))
                for g in f:
                    for k in range(1, len(g) - 1): n = (w[g[k]] - w[g[0]]).cross(w[g[k + 1]] - w[g[0]]) * flip; vol += (w[g[0]] - mid).dot(n); area += n.length; open_ += n
                if vol < -1e-7 and open_.length < .05 * area: bad.append(f'{p.name}[{i}] {mat} level {level}')
    return bad

def pose(m, road=False, elev=0, recoil=0):
    """Matrix by part, from the firing position."""
    by, out = {p.name: p for p in m.parts}, {}
    def of(n):
        if n in out: return out[n]
        p = by[n]
        up = of(p.parent) if p.parent else Matrix.Identity(4)
        O, I = Matrix.Translation(p.origin), Matrix.Translation(-p.origin)
        L = Matrix.Identity(4)
        st = p.props.get('stow')
        if road and st: L = Matrix.Translation(V(st[:3])) @ O @ Euler([math.radians(a) for a in st[3:]], 'XYZ').to_matrix().to_4x4() @ I
        elif n == 'gun' and elev and not road: L = O @ Matrix.Rotation(-math.radians(elev), 4, 'Y') @ I
        elif n == 'barrel' and recoil: L = Matrix.Translation((-recoil * p.props.get('recoil', 0), 0, 0))
        out[n] = up @ L; return out[n]
    for p in m.parts: of(p.name)
    return out

SUN = np.array((.42, .52, .74)); SUN = SUN / np.linalg.norm(SUN)
def render(parts, pm, eye, to, w, h, ortho=None, lens=1.9, man=None):
    """A z-buffer. eye, to: points; ortho: metres across."""
    im, z = np.full((h, w, 3), (.70, .73, .77), 'f4'), np.full((h, w), 1e9, 'f4')
    F = np.array(kit.look(eye, to))[:3, :3].T                   # rows: ahead, left, up
    E = np.array(eye, 'f4')
    lots = [(np.array(pm[n], 'f4') if n in pm else np.eye(4, dtype='f4'), t, c) for n, (t, c) in parts.items()]
    if man is not None: lots.append((np.eye(4, dtype='f4'), man[0], man[1]))
    if abs(F[0][2]) > .02 and F[0][2] < 0:
        g = np.array([[(-30, -30, 0), (30, -30, 0), (30, 30, 0)], [(-30, -30, 0), (30, 30, 0), (-30, 30, 0)]], 'f4') if ortho else None
        im[:] = (.55, .53, .42)
    for M, t, c in lots:
        q = t @ M[:3, :3].T + M[:3, 3]
        nor = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]); l = np.linalg.norm(nor, axis=1); ok = l > 1e-12
        nor = nor / np.maximum(l, 1e-12)[:, None]
        e = (q - E) @ F.T
        if ortho: s = w / ortho; x, y, d = w / 2 - e[..., 1] * s, h / 2 - e[..., 2] * s, e[..., 0]; face = nor @ F[0] < 0
        else: d = e[..., 0]; s = w * lens; x, y = w / 2 - e[..., 1] / d * s, h / 2 - e[..., 2] / d * s; face = ((E - q[:, 0]) * nor).sum(1) > 0
        sh = np.clip(nor @ SUN, 0, 1) * .75 + .30 + .14 * nor[:, 2]
        col = np.clip(c * sh[:, None], 0, 1)
        for i in np.nonzero(ok & face & (d.min(1) > .1))[0]:
            X, Y, D = x[i], y[i], d[i]
            x0, x1, y0, y1 = max(0, int(X.min())), min(w, int(X.max()) + 2), max(0, int(Y.min())), min(h, int(Y.max()) + 2)
            if x1 <= x0 or y1 <= y0: continue
            gx, gy = np.arange(x0, x1) + .5, (np.arange(y0, y1) + .5)[:, None]
            det = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0])
            if abs(det) < 1e-9: continue
            a = ((gx - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (gy - Y[0])) / det
            b = ((X[1] - X[0]) * (gy - Y[0]) - (gx - X[0]) * (Y[1] - Y[0])) / det
            dd = D[0] + a * (D[1] - D[0]) + b * (D[2] - D[0])
            Z = z[y0:y1, x0:x1]
            hit = (a >= -1e-3) & (b >= -1e-3) & (a + b <= 1.001) & (dd < Z)
            Z[hit] = dd[hit]; im[y0:y1, x0:x1][hit] = col[i]
    with np.errstate(invalid='ignore'):                         # thin dark lines where the depth jumps: shapes read better
        j = np.zeros_like(z, bool); zz = np.where(z > 1e8, 1e3, z)
        j[1:] |= np.abs(zz[1:] - zz[:-1]) > .10; j[:, 1:] |= np.abs(zz[:, 1:] - zz[:, :-1]) > .10
    im[j] *= .55
    return Image.fromarray((np.clip(im, 0, 1) * 255).astype('u1'))

def dummy(at):
    M = kit.Model('man', {'man': lambda: (.45, .43, .40)}); p = M.part('man')
    for s in (-1, 1): p.tube((0, .10 * s, 0), (0, .10 * s, .86), .06, 'man', .085, 8), p.tube((0, .25 * s, .85), (0, .20 * s, 1.42), .04, 'man', .055, 8), p.box(-.08, .18, .10 * s - .05, .10 * s + .05, 0, .08, 'man')
    p.turned((0, 0, .82), (0, 0, 1.50), [(0, .15), (.3, .14), (.8, .19), (1, .08)], 'man', 10)
    p.lathe([(0, .05), (.05, .09), (.15, .115), (.25, .07), (.265, 0)], 10, 'man', Matrix.Translation((0, 0, 1.485)) @ Matrix.Rotation(-math.pi / 2, 4, 'Y'))
    M.kind = 'gun'; t, c = triangles(M, 0)['man']
    return t + np.array((*at, 0), 'f4'), c

def show(m, elev=20, man=(-1.3, 1.5), **k):
    for a in sys.argv:
        if a.startswith('--elev='): elev = float(a[7:])
    lv = [triangles(m, i) for i in range(4)]
    P = np.concatenate([t.reshape(-1, 3) for t, _ in lv[0].values()]); lo, hi = P.min(0), P.max(0)
    c, L = (lo + hi) / 2, max((hi - lo)[0], (hi - lo)[1], 1.35 * (hi - lo)[2], 1.2)
    man_ = dummy(man) if L > .1 else None
    still, up, road = pose(m), pose(m, elev=elev), pose(m, road=True)
    r = L * 1.35 + 1.2; mid = (c[0], c[1], c[2] * .85)
    f = lambda a, b, u: (c[0] + r * a, c[1] + r * b, c[2] + r * u)
    W, H = 760, 520
    big = next((a[6:].split(',') for a in sys.argv if a.startswith('--big=')), None)
    if big: W, H = 1500, 1000
    has_road = any('stow' in p.props for p in m.parts)
    v = dict(side=lambda: render(lv[0], still, (c[0], 50, c[2]), c, W, H, ortho=L * 1.08, man=man_), front=lambda: render(lv[0], still, (50, 0, c[2]), (0, 0, c[2]), W, H, ortho=max((hi - lo)[1], (hi - lo)[2] * 1.5) * 1.12, man=man_),
             above=lambda: render(lv[0], still, (c[0], c[1] - .01, 60), (c[0], c[1], 0), W, H, ortho=L * 1.08), ahead=lambda: render(lv[0], up, f(.72, .6, .45), mid, W, H, man=man_),
             behind=lambda: render(lv[0], up, f(-.72, -.45, .5), mid, W, H, man=man_), road=lambda: render(lv[0], road if has_road else still, f(-.6, .72, .35), mid, W, H, man=man_ if not has_road else None))
    for i in (1, 2, 3): v[f'level{i}'] = lambda i=i: render(lv[i], still, f(.72, .6, .45), mid, W, H)
    names = big or list(v)
    n = min(3, len(names)); rows = (len(names) + n - 1) // n
    s = Image.new('RGB', (n * W, rows * H))
    for i, q in enumerate(names):
        im = v[q](); ImageDraw.Draw(im).text((6, 4), q, fill=(0, 0, 0)); s.paste(im, (i % n * W, i // n * H))
    os.makedirs('shots', exist_ok=True); out = f'shots/p.{m.name}.png'; s.save(out)
    for b in turned_in(m): print('INSIDE OUT:', m.name, b)
    print(out, 'fit', m.fits, 'triangles', [sum(len(t) for t, _ in l.values()) for l in lv], {n: len(t) for n, (t, _) in lv[0].items()}, 'size', np.round(hi - lo, 2), 'from', np.round(lo, 2), 'to', np.round(hi, 2))

if __name__ == '__main__':
    check.run = lambda *makers, **k: [show(mk(), **{a: b for a, b in k.items() if a in ('elev', 'man')}) for mk in makers]
    script = sys.argv[1]
    import air; air.skin = lambda rgb, *a, **k: rgb
    src = open(os.path.join(here, script)).read()
    exec(compile(src, os.path.join(here, script), 'exec'), {'__name__': '__main__', '__file__': os.path.join(here, script)})

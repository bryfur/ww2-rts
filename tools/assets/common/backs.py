"""Looks at every baked model from 26 sides and says how much of what one sees are the backs of faces: there the bake is black.
tools/assets/blender tools/assets/common/backs.py [family ...]      (out/assets/<family>/*.wm; one line for each above 3%)"""
import glob, itertools, json, os, sys
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

DIRS = [Vector(d).normalized() for d in itertools.product((-1, 0, 1), repeat=3) if any(d) and d[2] >= 0]      # nobody looks from below

def backs(p, idx):
    t = idx.reshape(-1, 3); q = p[t]
    g = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]); area = np.linalg.norm(g, axis=1) / 2
    keep = area > 1e-7; t, q, g, area = t[keep], q[keep], g[keep], area[keep]
    n = g / (2 * area[:, None]); mid = q.mean(1)
    tree = BVHTree.FromPolygons([Vector(v) for v in p.tolist()], t.tolist(), all_triangles=True)
    big = np.argsort(-area)[:1500]                          # the large faces are what shows
    seen = wrong = 0.0; worst = {}
    for d in DIRS:
        for i in big:
            c = float(n[i] @ np.array(d))
            if abs(c) < 0.15: continue
            _, _, hit, _ = tree.ray_cast(Vector(mid[i]) + d * 0.004, d)      # on its way to the eye it must meet nothing
            if hit is not None: continue
            seen += area[i] * abs(c)
            if c < 0: wrong += area[i] * abs(c); k = tuple(np.round(mid[i], 1)); worst[k] = worst.get(k, 0) + area[i] * abs(c)
    return wrong / max(seen, 1e-9), sorted(worst, key=worst.get, reverse=True)[:3]

if __name__ == '__main__':
    fams = [a for a in (sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []) if a[0] != '-'] or ['axis', 'allies', 'guns']
    out = []
    for f in fams:
        for path in sorted(glob.glob(f'out/assets/{f}/*.wm')):
            a = np.load(path); h = json.loads(bytes(a['header']).decode())
            for j, m in enumerate(h['models']):
                if m['kind'] in ('tree', 'man', 'horse'): continue
                lo, hi = np.array(m['lo']), np.array(m['hi'])
                p = lo + a[f'm{j}_v0']['p'] / 65535.0 * np.maximum(hi - lo, 1e-3)
                w, where = backs(p, a[f'm{j}_i0'].astype(np.int64))
                if w > 0.03: out.append((w, f"{f}/{m['name']}", where))
    for w, n, where in sorted(out, reverse=True): print(f'BACKS {w:5.1%} {n} at', ' '.join(str(tuple(float(x) for x in k)) for k in where))
    print('looked at', *fams)

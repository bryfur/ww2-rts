# Builds the models without Blender, as a check of the geometry: python3 tools/assets/build/dry.py MODULE [MODEL,...]
# Prints triangles against the limits of docs/assets.md and how much of each model is inside out (faces whose back is seen from far outside).
import sys, os, types, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
class Any:                                                              # stands in for bpy
    def __getattr__(s, k): return Any()
    def __call__(s, *a, **k): return Any()
sys.modules['bpy'] = Any()
import numpy as np, kit, importlib
LIMITS = {'house': (2500, 700, 150, 30), 'tree': (2500, 600, 120, 24), 'small': (1500, 400, 100, 24), 'big': (12000, 4000, 900, 200), 'broken': (4500, 1500, 300, 60), 'landmark': (20000, 9000, 1200, 320)}
SHADOW = '--shadow' in sys.argv
kit.Mesh.shadow = lambda s, *a, **k: s
rows = []
def model(name, levels, atlas='build', mat=None, **p): rows.append((name, levels, p)); return Any()
kit.model = model
def inside_out(m, n=160):
    """Looks from six sides with a depth buffer: the share of what is seen that shows its back."""
    if not m.tri: return 0
    P = np.array([[c[0] for c in t] for t in m.tri], float); N = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); lo, hi = P.min((0, 1)), P.max((0, 1)); size = (hi - lo).max() * 1.02; seen = back = 0
    for d in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (.5, -.6, .62), (-.6, .5, .62)):
        d = np.array(d, float); d /= np.linalg.norm(d); u = np.cross((0, 0, 1) if abs(d[2]) < .9 else (0, 1, 0), d); u /= np.linalg.norm(u); v = np.cross(d, u); c = (P - (lo + hi) / 2); X, Y, Z = (c @ u / size / 1.8 + .5) * n, (c @ v / size / 1.8 + .5) * n, c @ d; F = N @ d > 0
        z, f = np.full((n, n), -1e9), np.zeros((n, n), bool)
        for x, y, w, front in zip(X, Y, Z, F):
            x0, x1, y0, y1 = int(max(0, np.floor(x.min()))), int(min(n - 1, np.ceil(x.max()))), int(max(0, np.floor(y.min()))), int(min(n - 1, np.ceil(y.max()))); a = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
            if abs(a) < 1e-6 or x1 < x0 or y1 < y0: continue
            gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + .5, np.arange(y0, y1 + 1) + .5); b = ((gx - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (gy - y[0])) / a; c_ = ((x[1] - x[0]) * (gy - y[0]) - (gx - x[0]) * (y[1] - y[0])) / a; i = (b >= -1e-6) & (c_ >= -1e-6) & (b + c_ <= 1 + 1e-6)
            q = w[0] + b * (w[1] - w[0]) + c_ * (w[2] - w[0]); Q = z[y0:y1 + 1, x0:x1 + 1]; G = f[y0:y1 + 1, x0:x1 + 1]; i &= q > Q + 1e-4; Q[i] = q[i]; G[i] = front
        on = z > -1e8; seen += on.sum(); back += (on & ~f).sum()
    return back / max(1, seen)
if __name__ == '__main__':
    a = [q for q in sys.argv[1:] if q[0] != '-']; M = importlib.import_module(a[0]); t = time.time()
    for q in ('model',): setattr(M, q, model)
    import folk; folk.model = model
    M.build(a[1].split(',') if len(a) > 1 else None); kind0 = {'sacred': 'big', 'trees': 'tree', 'yard': 'small'}.get(a[0], 'house')
    for name, lv, p in rows:
        L = LIMITS[p.get('kind', kind0)]; c = [m.count() for m in lv]; B = [np.array([v[0] for t_ in lv[0].tri for v in t_])]; s = B[0].max(0) - B[0].min(0); io = [inside_out(m) for m in lv[:2]] if a[0] != 'trees' else [0, 0]
        bad = ' TOO MANY' * any(x > y for x, y in zip(c, L)) + ' INSIDE OUT' * bool(max(io) > .004); print(f'{name:26s} {" ".join(f"{x:5d}" for x in c)}   {s[0]:5.1f} x {s[1]:5.1f}, top {B[0][:, 2].max():5.1f} m   backs {io[0]:.2%} {io[1]:.2%}{bad}', flush=True)
    print(f'{len(rows)} models, {time.time() - t:.0f} s')

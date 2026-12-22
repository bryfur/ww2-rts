# Reading a .wm file back, and moving its parts and bones as shaders/models.vert does. Used by the sheet; so what the sheet shows
# is what went into the file.
import json, math
import numpy as np
from . import bc7

class Wm:
    def __init__(self, path):
        self.a = np.load(path)
        self.h = json.loads(bytes(self.a['header']).decode())
    def texture(self, i, what):
        return bc7.decode(self.a[f't{i}_{what}_0'])[::-1].astype(np.float32) / 255
    def level(self, j, i):
        m = self.h['models'][j]
        i = min(i, len(m['levels']) - 1)
        v, idx = self.a[f'm{j}_v{i}'], self.a[f'm{j}_i{i}']
        lo, hi = np.array(m['lo']), np.array(m['hi'])
        p = lo + v['p'] / 65535.0 * np.maximum(hi - lo, 1e-3)
        n = v['n'] / 32767.0
        z = 1 - np.abs(n).sum(1)
        xy = np.where(z[:, None] < 0, (1 - np.abs(n[:, ::-1])) * np.where(n >= 0, 1, -1), n)
        n = np.concatenate([xy, z[:, None]], 1); n /= np.linalg.norm(n, axis=1, keepdims=True)
        return p, n, v['uv'], v['c'], v['b'], idx.reshape(-1, 3), m['levels'][i]['texture']
    def posed(self, j, i, stow=0.0, aim=0.0, pitch=0.0, recoil=0.0, roll=0.0, clip=None, phase=0.0):
        m = self.h['models'][j]
        p, n, uv, c, b, idx, tex = self.level(j, i)
        p, n = p.copy(), n.copy()
        if m['skeleton']:
            k = next(k for k, s in enumerate(self.h['skeletons']) if s['name'] == m['skeleton'])
            cl = next((q for q in self.h['skeletons'][k]['clips'] if q['name'] == clip), None)
            if cl:
                M = self.a[f's{k}'][cl['first'] + min(cl['count'] - 1, int(phase * cl['count']))]
                w = c[:, 3:4] / 255.0
                f = M[b[:, 0]] * w[..., None] + M[b[:, 1]] * (1 - w[..., None])
                n = np.einsum('nij,nj->ni', f[:, :, :3], n)
                p = np.einsum('nij,nj->ni', f[:, :, :3], p) + f[:, :, 3]
            return p, n, uv, idx, tex
        for k, q in enumerate(m['parts']):
            on = b[:, 0] == k
            while on.any():
                pv = np.array(q['pivot'])
                x, y = p[on] - pv, n[on]
                turn = {1: np.clip(math.degrees(aim), *q['arc']), 2: np.clip(math.degrees(pitch), *q['arc']), 4: math.degrees(roll / max(q['size'], 0.05))}.get(q['kind'], 0) * (1 - stow if q['kind'] in (1, 2) else 1)
                R = rotation(np.array(q['axis']), math.radians(turn))
                x, y = x @ R.T, y @ R.T
                if q['kind'] == 3: x = x - np.array(q['ahead']) * recoil * q['size']
                if stow and any(q['stow']):
                    s = q['stow']
                    R = rotation((0, 0, 1), math.radians(s[5] * stow)) @ rotation((0, 1, 0), math.radians(s[4] * stow)) @ rotation((1, 0, 0), math.radians(s[3] * stow))
                    x, y = x @ R.T + np.array(s[:3]) * stow, y @ R.T
                p[on], n[on] = x + pv, y
                if q['parent'] < 0: break
                q = m['parts'][q['parent']]
        return p, n, uv, idx, tex

def rotation(axis, a):
    x, y, z = axis; c, s = math.cos(a), math.sin(a); t = 1 - c
    return np.array([[t * x * x + c, t * x * y - s * z, t * x * z + s * y], [t * x * y + s * z, t * y * y + c, t * y * z - s * x], [t * x * z - s * y, t * y * z + s * x, t * z * z + c]])

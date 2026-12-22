"""Pictures of men and horses without Blender: a small software renderer in numpy, for looking at the work while Blender is busy.
    tools/dev/run python3 tools/assets/men/draw.py OUT.png [yaw=25] [tilt=20] [w=1800] [gap=1.05] [high=2.0] [q=0] ROW ...
A ROW is a comma list of  Model[.variant][:Clip[.variant][@time]][/yaw]  ; or  Model:Clip.v*8  for a film strip of eight steps."""
import hashlib, math, os, sys
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
import numpy as np
import kit, skel, paint, dress, horse, moves
from kit import V, unit


def picture():
    key = hashlib.md5(open(os.path.join(here, 'paint.py'), 'rb').read() + open(os.path.join(here, 'kit.py'), 'rb').read()).hexdigest()[:10]
    f = os.path.join(here, '..', '..', '..', 'out', f'men-paint-{key}.npy')
    if not os.path.exists(f):
        os.makedirs(os.path.dirname(f), exist_ok=True)
        p = paint.picture().astype(np.float32).reshape(2048, 2, 2048, 2, 4).mean((1, 3))
        np.save(f'{f}.{os.getpid()}.npy', p.astype(np.float16))
        os.replace(f'{f}.{os.getpid()}.npy', f)
    return np.load(f).astype(np.float32)


def raster(p, tri, w, h, ids=True):
    """p: screen x, y (pixels) and depth (larger is nearer). Returns depth, the triangle seen and its two weights."""
    z = np.full((h, w), -1e9, np.float32)
    who, wa, wb = np.full((h, w), -1, np.int32), np.zeros((h, w), np.float32), np.zeros((h, w), np.float32)
    a, b, c = p[tri[:, 0]], p[tri[:, 1]], p[tri[:, 2]]
    area = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (b[:, 1] - a[:, 1]) * (c[:, 0] - a[:, 0])
    x0, x1 = np.floor(np.minimum(np.minimum(a[:, 0], b[:, 0]), c[:, 0])).astype(int), np.ceil(np.maximum(np.maximum(a[:, 0], b[:, 0]), c[:, 0])).astype(int)
    y0, y1 = np.floor(np.minimum(np.minimum(a[:, 1], b[:, 1]), c[:, 1])).astype(int), np.ceil(np.maximum(np.maximum(a[:, 1], b[:, 1]), c[:, 1])).astype(int)
    ok = (np.abs(area) > 1e-9) & (x1 > 0) & (y1 > 0) & (x0 < w) & (y0 < h)
    if ids:
        ok &= area > 0                          # what faces away is not drawn, as in the game
    for i in np.nonzero(ok)[0]:
        xa, xb, ya, yb = max(x0[i], 0), min(x1[i] + 1, w), max(y0[i], 0), min(y1[i] + 1, h)
        X, Y = np.arange(xa, xb) + 0.5, (np.arange(ya, yb) + 0.5)[:, None]
        A, B, D = a[i], b[i], area[i]
        cc = c[i]
        u = ((B[0] - X) * (cc[1] - Y) - (B[1] - Y) * (cc[0] - X)) / D
        v = ((cc[0] - X) * (A[1] - Y) - (cc[1] - Y) * (A[0] - X)) / D
        t = 1 - u - v
        d = u * A[2] + v * B[2] + t * cc[2]
        s = z[ya:yb, xa:xb]
        k = (u >= -1e-6) & (v >= -1e-6) & (t >= -1e-6) & (d > s)
        if k.any():
            s[k] = d[k]
            if ids:
                who[ya:yb, xa:xb][k], wa[ya:yb, xa:xb][k], wb[ya:yb, xa:xb][k] = i, u[k], v[k]
    return z, who, wa, wb


def view(yaw, tilt):
    y, t = math.radians(yaw), math.radians(tilt)
    d = V(math.cos(y) * math.cos(t), math.sin(y) * math.cos(t), math.sin(t))       # towards the eye
    r = V(-math.sin(y), math.cos(y), 0)
    return np.stack([r, np.cross(d, r), d])


def render(things, w, h, wide, at, yaw=0.0, tilt=20.0, sun=(300, 48), ground=(0.16, 0.155, 0.065), tex=None, ss=2):
    """things: (places, normals per corner, uv, tint, triangles)."""
    tex = picture() if tex is None else tex
    P, N, U, T, F, n = [], [], [], [], [], 0
    for p, nn, uv, tint, f in things:
        P.append(p[f].reshape(-1, 3)), N.append(nn.reshape(-1, 3)), U.append(uv[f].reshape(-1, 2)), T.append(tint[f].reshape(-1, 3))
        F.append(np.arange(n, n + 3 * len(f)).reshape(-1, 3))
        n += 3 * len(f)
    P, N, U, T, F = (np.concatenate(k) for k in (P, N, U, T, F))
    W, H = w * ss, h * ss
    R, s = view(yaw, tilt), W / wide
    q = (P - at) @ R.T
    scr = np.stack([W / 2 + q[:, 0] * s, H / 2 - q[:, 1] * s, q[:, 2]], 1)
    z, who, a, b = raster(scr * V(1, -1, 1) + V(0, H, 0), F, W, H)              # y up, so that what faces us runs left round
    # the light
    L = view(*sun)
    ql = (P - at) @ L.T
    m, size = np.abs(ql[:, :2]).max() * 1.02, 2200
    sh = raster(np.stack([(ql[:, 0] / m + 1) * size / 2, (ql[:, 1] / m + 1) * size / 2, ql[:, 2]], 1), F, size, size, False)[0]
    # what each pixel sees: a figure or the ground
    yy, xx = np.mgrid[0:H, 0:W] + 0.5
    ray0 = np.stack([(xx - W / 2) / s, (yy - H / 2) / s, 0 * xx], -1) @ R + at
    t = -(ray0[..., 2]) / R[2][2]
    g = ray0 + t[..., None] * R[2]
    hit = (who >= 0) & (z > (g - at) @ R[2] - 1e-3) if tilt > 3 else who >= 0
    pos, nor = g.copy(), np.broadcast_to(V(0, 0, 1), g.shape).copy()
    col = np.broadcast_to(np.array(ground), g.shape).copy()
    f = F[who[hit]]
    wt = np.stack([a[hit], b[hit], 1 - a[hit] - b[hit]], 1)[..., None]
    pos[hit], nor[hit] = (P[f] * wt).sum(1), unit((N[f] * wt).sum(1))
    uv, tint = (U[f] * wt).sum(1), (T[f] * wt).sum(1)
    c = tex[np.clip(((1 - uv[:, 1]) * 2048).astype(int), 0, 2047), np.clip((uv[:, 0] * 2048).astype(int), 0, 2047)]
    col[hit] = c[:, :3] * (1 - c[:, 3:] + tint * c[:, 3:])
    p = (pos + nor * 0.008 - at) @ L.T
    ix, iy = np.clip(((p[..., 0] / m + 1) * size / 2), 0, size - 1.01), np.clip(((p[..., 1] / m + 1) * size / 2), 0, size - 1.01)
    lit = np.zeros(col.shape[:2])
    for dx, dy in ((-0.7, -0.4), (0.7, 0.4), (-0.4, 0.7), (0.4, -0.7)):
        lit += p[..., 2] + 0.010 > sh[np.clip((iy + dy).astype(int), 0, size - 1), np.clip((ix + dx).astype(int), 0, size - 1)]
    lit = lit / 4 * np.clip(nor @ L[2], 0, 1)
    if tilt <= 3:
        col[~hit] = (0.35, 0.42, 0.55)
    sky = 0.55 + 0.45 * nor[..., 2]
    out = col * (lit[..., None] * np.array([2.05, 1.95, 1.75]) + sky[..., None] * np.array([0.50, 0.58, 0.70]))
    # hollows: what lies nearer all round takes light away
    out = np.where(np.isfinite(out), out, 0)
    out = out.reshape(h, ss, w, ss, 3).mean((1, 3))
    out = np.where(out <= 0.0031308, out * 12.92, 1.055 * np.maximum(out, 1e-9) ** (1 / 2.4) - 0.055)
    return (np.clip(out, 0, 1)[::-1] * 255 + 0.5).astype(np.uint8)


CACHE = {}


def figure(what, q, clip, t, at, yaw, size=None):
    """A posed figure; what: 'GermanRifle.1'."""
    name, _, v = what.partition('.')
    man = name in dress.LOOKS
    fowl = name in horse.yard.BIRDS
    if (what, q) not in CACHE:
        a = (horse.yard.BIRDS if fowl else (dress if man else horse).LOOKS)[name][int(v or 0)](q).arrays()
        CACHE[what, q] = a, kit.corner_normals(a)
    a, n = CACHE[what, q]
    c, _, v = clip.partition('.')
    mv = (horse.yard.FLOCK if fowl else (moves if man else horse).MOVES)[c][int(v or 0)]
    s = mv.solve()
    r, o = s[int(t * (len(s) - (not mv.loop)) + 0.5) % len(s)]
    J = horse.yard.JOINT if fowl else skel.JOINT if man else horse.JOINT
    off = o - np.einsum('bij,bj->bi', r, J)
    w = a['w'][:, None]
    p = (np.einsum('vij,vj->vi', r[a['b0']], a['p']) + off[a['b0']]) * w + (np.einsum('vij,vj->vi', r[a['b1']], a['p']) + off[a['b1']]) * (1 - w)
    f = a['f']
    M = r[a['b0'][f]] * a['w'][f][..., None, None] + r[a['b1'][f]] * (1 - a['w'][f])[..., None, None]
    nn = unit(np.einsum('tcij,tcj->tci', M, n))
    p = p * ({**dress.SIZE, **horse.SIZE}.get(name, 1.0) if size is None else size)           # children and women are drawn smaller, as the game does
    y = math.radians(yaw)
    Z = np.array([[math.cos(y), -math.sin(y), 0], [math.sin(y), math.cos(y), 0], [0, 0, 1]])
    return p @ Z.T + np.asarray(at, float), nn @ Z.T, a['uv'], a['tint'], f


def default(name):
    if name in horse.yard.BIRDS:
        return 'BirdStand'
    if name == 'Dog':
        return 'DogStand'
    if name in horse.cattle.LOOKS:
        return 'CowStand'
    if name.startswith(('Horse', 'Mule')):
        return 'HorseStand'
    if name in dress.civil.PEOPLE:
        return 'Talk.1'
    return 'Stand' if any(k in name for k in ('Rifle', 'Lmg', 'Nco', 'Winter')) else 'Talk.1'


if __name__ == '__main__':
    from PIL import Image
    args = sys.argv[2:]
    opt = dict(yaw=25, tilt=20, w=1800, gap=1.05, high=2.0, q=0, ss=2, low=-0.12, names=0)
    opt.update({k: float(v) for k, v in (x.split('=') for x in args if '=' in x)})
    out = []
    tex = picture()
    for row in (x for x in args if '=' not in x):
        cells = []
        for x in row.split(','):
            x, _, yaw = x.partition('/')
            x, _, many = x.partition('*')
            x, _, t = x.partition('@')
            what, _, clip = x.partition(':')
            clip = clip or default(what)
            k = int(many or 1)
            for i in range(k):
                cells.append((what, clip, float(t or 0.1) if k == 1 else i / k, float(yaw or opt['yaw'])))
        wide, gap = opt['gap'] * len(cells), opt['gap']
        things = []
        for i, (what, clip, t, yaw) in enumerate(cells):
            size = dress.SIZE.get(what.split('+')[0].partition('.')[0], 1.0)
            for one, c in zip(what.split('+'), clip.split('+')):        # a rider and his horse: Horse+UhlanRifle:HorseWalk+Ride; what is held has the size of its holder
                things.append(figure(one, int(opt['q']), c, t, (0, (i - (len(cells) - 1) / 2) * gap, 0), yaw, size if one.startswith('Prop_') else None))
        h = int(opt['w'] * opt['high'] / wide)
        out.append(render(things, int(opt['w']), h, wide, V(0, 0, opt['high'] / 2 + opt['low']), 0, opt['tilt'], tex=tex, ss=int(opt['ss'])))
        if opt['names']:
            from PIL import ImageDraw
            im = Image.fromarray(out[-1])
            pen = ImageDraw.Draw(im)
            last = None
            for i, (what, clip, *_) in enumerate(cells):
                t = what if opt['names'] == 1 else clip.split('+')[0]
                if t != last:
                    pen.text(((i + 0.06) * opt['w'] / len(cells), h - 13), t, fill=(20, 22, 18))
                last = t
            out[-1] = np.array(im)
    Image.fromarray(np.concatenate(out)).save(sys.argv[1])

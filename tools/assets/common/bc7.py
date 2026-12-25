# Block compression BC7 in numpy. compress(): mode 6 only, one colour line through RGBA per 4 x 4 block, 16 steps on it. Good enough for painted
# steel, cloth and plaster, and an eighth of the memory. Also the mip levels.
import numpy as np

WEIGHTS = np.array([0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64], np.float32) / 64

def _ends(e):
    """Endpoints 0..255 (n, 4) to seven bits and one shared low bit each; returns bits, low bit, value."""
    best = None
    for p in (0, 1):
        q = np.clip(np.floor((e - p) / 2 + 0.5), 0, 127)
        v = q * 2 + p
        err = ((v - e) ** 2).sum(1)
        if best is None: best = (q, np.full(len(e), p), v, err)
        else:
            t = err < best[3]
            best = (np.where(t[:, None], q, best[0]), np.where(t, p, best[1]), np.where(t[:, None], v, best[2]), np.minimum(err, best[3]))
    return best[:3]

def _fit(px, a, b):
    qa, pa, va = _ends(a)
    qb, pb, vb = _ends(b)
    d = vb - va
    t = ((px - va[:, None]) * d[:, None]).sum(2) / np.maximum((d * d).sum(1), 1e-6)[:, None]
    i = np.abs(np.clip(t, 0, 1)[..., None] - WEIGHTS).argmin(2)
    out = va[:, None] + d[:, None] * WEIGHTS[i][..., None]
    return qa, pa, qb, pb, i, ((out - px) ** 2).sum((1, 2))

def _blocks(px):
    """px: (n, 16, 4) floats 0..255. Returns (n, 16) bytes."""
    m = px.mean(1)
    c = px - m[:, None]
    cov = np.einsum('nki,nkj->nij', c, c)
    v = c[np.arange(len(c)), (c * c).sum(2).argmax(1)] + 1e-3
    for _ in range(6): v = np.einsum('nij,nj->ni', cov, v); v /= np.maximum(np.linalg.norm(v, axis=1, keepdims=True), 1e-9)
    t = np.einsum('nki,ni->nk', c, v)
    best = _fit(px, np.clip(m + v * t.min(1)[:, None], 0, 255), np.clip(m + v * t.max(1)[:, None], 0, 255))
    for _ in range(2):                                          # better ends for the steps chosen: least squares
        w = WEIGHTS[best[4]]
        aa, ab, bb = ((1 - w) ** 2).sum(1), ((1 - w) * w).sum(1), (w * w).sum(1)
        x, y = np.einsum('nk,nki->ni', 1 - w, px), np.einsum('nk,nki->ni', w, px)
        det = aa * bb - ab * ab
        ok = np.abs(det) > 1e-4
        det = np.where(ok, det, 1)[:, None]
        a, b = (x * bb[:, None] - y * ab[:, None]) / det, (y * aa[:, None] - x * ab[:, None]) / det
        a, b = np.where(ok[:, None], a, m), np.where(ok[:, None], b, m)
        new = _fit(px, np.clip(a, 0, 255), np.clip(b, 0, 255))
        better = new[5] < best[5]
        best = tuple(np.where(better.reshape((-1,) + (1,) * (n.ndim - 1)), n, o) for n, o in zip(new, best))
    qa, pa, qb, pb, i, _ = best
    flip = i[:, 0] >= 8                                         # the first step has three bits only
    f = flip[:, None]
    qa, qb, pa, pb, i = np.where(f, qb, qa), np.where(f, qa, qb), np.where(flip, pb, pa), np.where(flip, pa, pb), np.where(f, 15 - i, i)
    lo = np.full(len(px), 1 << 6, np.uint64)
    at = 7
    for k in range(4):
        for q in (qa, qb): lo |= q[:, k].astype(np.uint64) << np.uint64(at); at += 7
    lo |= pa.astype(np.uint64) << np.uint64(63)
    hi = pb.astype(np.uint64) | i[:, 0].astype(np.uint64) << np.uint64(1)
    for k in range(1, 16): hi |= i[:, k].astype(np.uint64) << np.uint64(k * 4)
    return np.stack([lo, hi], 1).astype('<u8').view(np.uint8).reshape(-1, 16)

def compress(img):
    """(h, w, 4) bytes to (h/4, w/4, 16)."""
    h, w = img.shape[:2]
    b = img.reshape(h // 4, 4, w // 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 4).astype(np.float32)
    return np.concatenate([_blocks(b[i:i + 32768]) for i in range(0, len(b), 32768)]).reshape(h // 4, w // 4, 16)

def _pairs(px):
    """Mode 5 for blocks of two numbers that have nothing to do with each other: (n, 16, 2) floats 0..255, the first for red, green and blue, the second for
    opacity, each with four steps of its own. Returns (n, 16) bytes and the squared errors."""
    w = np.array([0, 21, 43, 64], np.float32) / 64
    steps, bits, err = [], [], 0
    for k, most in ((0, 127), (1, 255)):
        v = px[..., k]
        a, b = v.min(1), v.max(1)
        best = None
        for shrink in (0.0, 0.06, 0.12):
            e0, e1 = [np.round((x) / 255 * most) for x in (a + (b - a) * shrink, b - (b - a) * shrink)]
            r0, r1 = [np.floor(e * 2 + np.floor(e / 64)) if most == 127 else e for e in (e0, e1)]
            i = np.abs(v[..., None] - (r0[:, None] + (r1 - r0)[:, None] * w)[:, None]).argmin(2)
            d = ((r0[:, None] + (r1 - r0)[:, None] * w[i] - v) ** 2).sum(1)
            if best is None: best = [e0, e1, i, d]
            else:
                t = d < best[3]
                best = [np.where(t.reshape((-1,) + (1,) * (n.ndim - 1)), n, o) for n, o in zip((e0, e1, i, d), best)]
        e0, e1, i, d = best
        f = i[:, 0] >= 2                                        # the first step has one bit only
        e0, e1, i = np.where(f, e1, e0), np.where(f, e0, e1), np.where(f[:, None], 3 - i, i)
        steps.append(i.astype(np.uint64)), bits.append((e0.astype(np.uint64), e1.astype(np.uint64)))
        err = err + d * (3 if k == 0 else 1)
    out = np.zeros((len(px), 128), np.uint8)
    out[:, 5] = 1                                               # mode 5, the opacity stays where it is
    at = 8
    def put(v, n):
        nonlocal at
        for k in range(n): out[:, at + k] = (v >> np.uint64(k)) & np.uint64(1)
        at += n
    for _ in range(3): put(bits[0][0], 7), put(bits[0][1], 7)
    put(bits[1][0], 8), put(bits[1][1], 8)
    for i in steps:
        put(i[:, 0], 1)
        for k in range(1, 16): put(i[:, k], 2)
    return np.packbits(out, axis=1, bitorder='little'), err

def compress_pairs(img):
    """As compress(), for a picture whose red, green and blue are one number and opacity another: mode 5 or 6, whichever is nearer for a block."""
    h, w = img.shape[:2]
    b = img.reshape(h // 4, 4, w // 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 4).astype(np.float32)
    out = []
    for i in range(0, len(b), 32768):
        q = b[i:i + 32768]
        one = _blocks(q)
        near = decode(one.reshape(1, -1, 16)).reshape(4, -1, 4, 4).transpose(1, 0, 2, 3).reshape(-1, 16, 4)
        two, err = _pairs(q[..., [0, 3]])
        out.append(np.where((((near - q) ** 2).sum((1, 2)) < err)[:, None], one, two))
    return np.concatenate(out).reshape(h // 4, w // 4, 16)

def to_linear(c): return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
def to_srgb(c): c = np.clip(c, 0, 1); return np.where(c <= 0.0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - 0.055)

def mips(img, colour, cut=False, least=4):
    """All smaller levels of (h, w, 4) bytes down to `least` texels, the largest first. colour: average light, not numbers.
    cut: alpha is a hole or none; what is open stays as open in the distance, or woods would thin out."""
    f = img.astype(np.float32) / 255
    if colour: f[..., :3] = to_linear(f[..., :3])
    out = [img]
    cover = (f[..., 3] > 0.5).mean()
    while min(f.shape[:2]) > least:
        g = f.reshape(f.shape[0] // 2, 2, f.shape[1] // 2, 2, 4)
        if cut:
            w = g[..., 3:] + 1e-4
            rgb, a = (g[..., :3] * w).sum((1, 3)) / w.sum((1, 3)), g[..., 3:].mean((1, 3))
            f = np.concatenate([rgb, a], 2)
        else: f = g.mean((1, 3))
        q = f.copy()
        if cut and 0 < cover < 1:
            s = np.quantile(q[..., 3], 1 - cover)
            q[..., 3] = np.clip(q[..., 3] * 0.5 / max(s, 0.05), 0, 1)
        if colour: q[..., :3] = to_srgb(q[..., :3])
        out.append((np.clip(q, 0, 1) * 255 + 0.5).astype(np.uint8))
    return out

def decode(blocks):
    """Back to bytes, to check the above."""
    h, w = blocks.shape[:2]
    q = blocks.reshape(-1, 16).copy().view('<u8')
    lo, hi = q[:, 0], q[:, 1]
    g = lambda s, n: ((lo >> np.uint64(s)) & np.uint64((1 << n) - 1)).astype(np.float32)
    a, b = np.stack([g(7 + 14 * k, 7) for k in range(4)], 1) * 2, np.stack([g(14 + 14 * k, 7) for k in range(4)], 1) * 2
    a += ((lo >> np.uint64(63)) & np.uint64(1)).astype(np.float32)[:, None]; b += (hi & np.uint64(1)).astype(np.float32)[:, None]
    i = np.stack([((hi >> np.uint64(1)) & np.uint64(7))] + [(hi >> np.uint64(4 * k)) & np.uint64(15) for k in range(1, 16)], 1).astype(int)
    px = a[:, None] + (b - a)[:, None] * WEIGHTS[i][..., None]
    return np.clip(px + 0.5, 0, 255).astype(np.uint8).reshape(h, w, 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(h * 4, w * 4, 4)

if __name__ == '__main__':
    import time
    rng = np.random.default_rng(1)
    y, x = np.mgrid[0:512, 0:512] / 512
    img = np.stack([x, y, 0.5 + 0.4 * np.sin(x * 40), np.ones_like(x)], 2) + rng.normal(0, 0.03, (512, 512, 1))
    img = (np.clip(img, 0, 1) * 255).astype(np.uint8); img[..., 3] = 255
    t = time.time(); b = compress(img); t = time.time() - t
    e = (decode(b).astype(float) - img)
    print('bc7: %.2f s, %.1f dB, alpha off by at most %d' % (t, 10 * np.log10(255 ** 2 / (e[..., :3] ** 2).mean()), abs(e[..., 3]).max()))

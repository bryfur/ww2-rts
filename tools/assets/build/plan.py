#!/usr/bin/env python3
# A plan of a place as the map has it (streets, water, railways out of europe.net) with the landmarks of data/map/landmarks.tsv on it, north up: to see whether each stands where it belongs.
#   uv run --with numpy,pillow,zstandard tools/assets/build/plan.py LON LAT METRES OUT.png [PIXELS]
import math, struct, sys, os
LAT0, LON0, X0, Y0, ROOT = 52, 20, -4096000.0, -3686400.0, None
A, F = 6378137.0, 1 / 298.257223563; E2 = F * (2 - F); E1 = math.sqrt(E2); D = math.pi / 180
q = lambda s: (1 - E2) * (s / (1 - E2 * s * s) - math.log((1 - E1 * s) / (1 + E1 * s)) / (2 * E1))
QP = q(1); S0 = math.sin(LAT0 * D); B0 = math.asin(q(S0) / QP); RQ = A * math.sqrt(QP / 2); DD = A * math.cos(LAT0 * D) / math.sqrt(1 - E2 * S0 * S0) / (RQ * math.cos(B0))
def project(lon, lat):                                                  # as src/map/world.cpp, Europe's chart
    b, l = math.asin(q(math.sin(lat * D)) / QP), (lon - LON0) * D; B = RQ * math.sqrt(2 / (1 + math.sin(B0) * math.sin(b) + math.cos(B0) * math.cos(b) * math.cos(l)))
    return B * DD * math.cos(b) * math.sin(l), B / DD * (math.cos(B0) * math.sin(b) - math.sin(B0) * math.cos(b) * math.cos(l))
def north(lon, lat):
    """How far the map's grid is turned here: degrees to add to a direction measured counter-clockwise from true east."""
    a, b = project(lon, lat), project(lon, lat + .001); return math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])) - 90
def chunks(path, x0, y0, x1, y1, level=10):
    import numpy as np, zstandard
    size = 8192000.0 / (1 << level)
    with open(path, 'rb') as f:
        f.seek(8); n, _, at = struct.unpack('<IIQ', f.read(16)); f.seek(at); I = np.frombuffer(f.read(n * 24), np.dtype([('key', '<u8'), ('at', '<u8'), ('size', '<u4'), ('raw', '<u4')]))
        for j in range(int((y0 - Y0) // size), int((y1 - Y0) // size) + 1):
            for i in range(int((x0 - X0) // size), int((x1 - X0) // size) + 1):
                k = KEY(level, i, j); r = int(np.searchsorted(I['key'], np.uint64(k)))
                if r < n and int(I['key'][r]) == k: f.seek(int(I['at'][r])); yield X0 + i * size, Y0 + j * size, zstandard.ZstdDecompressor().decompress(f.read(int(I['size'][r])), max_output_size=int(I['raw'][r]))
def KEY(l, x, y): return l << 48 | y << 24 | x
def lines(b, x0, y0):
    p = 0
    def var():
        nonlocal p; v = s = 0
        while True:
            c = b[p]; p += 1; v |= (c & 127) << s; s += 7
            if c < 128: return v
    sig = lambda: (lambda v: (v >> 1) ^ -(v & 1))(var())
    for _ in range(var()):
        kind, cls, sf, flags, town = b[p:p + 5]; p += 5; w = var() / 10; var(); var(); n = var(); high = n & 1; x = y = 0; P = []
        for _ in range(n >> 1):
            x += sig(); y += sig(); P.append((x0 + x / 10, y0 + y / 10))
            if high: sig()
        yield kind, cls, flags, w, P
def rows(path='data/map/landmarks.tsv'): return [l.rstrip('\n').split('\t') for l in open(path) if l[0] != '#' and not l.startswith('kind')]
if __name__ == '__main__':
    from PIL import Image, ImageDraw
    lon, lat, r = map(float, sys.argv[1:4]); N = int(sys.argv[5]) if len(sys.argv) > 5 else 1400; cx, cy = project(lon, lat); k = N / 2 / r; g = lambda p: ((p[0] - cx + r) * k, (r - p[1] + cy) * k)
    im = Image.new('RGB', (N, N), (235, 232, 222)); d = ImageDraw.Draw(im); net = os.path.expanduser('~/ww2-map46/europe.net'); L = [l for x, y, b in chunks(net, cx - r, cy - r, cx + r, cy + r) for l in lines(b, x, y)]
    for kind in (1, 2, 3):
        for kd, cls, fl, w, P in L:
            if kd == kind and len(P) > 1: d.line([g(p) for p in P], {1: (120, 170, 205), 2: (60, 60, 60)}.get(kd, (190, 150, 90) if cls < 3 else (200, 195, 185)), max(1, round(max(w, 3) * k)), joint='curve')
    for c in rows():
        x, y = project(float(c[3]), float(c[4]))
        if abs(x - cx) > r or abs(y - cy) > r: continue
        X, Y = g((x, y))
        if c[0] == 'ground': c[1] = '[' + c[1] + ']'
        if c[0] == 'bridge': d.ellipse([X - 4, Y - 4, X + 4, Y + 4], outline=(0, 0, 200)); d.text((X + 6, Y), c[1], (0, 0, 200)); continue
        t, a, b = math.radians(float(c[5])), float(c[7]) / 2, float(c[8]) / 2; q_ = lambda u, v: g((x + u * math.cos(t) - v * math.sin(t), y + u * math.sin(t) + v * math.cos(t))); d.polygon([q_(-a, -b), q_(a, -b), q_(a, b), q_(-a, b)], outline=(200, 0, 0)); d.line([q_(-a, -b), q_(a, -b)], (200, 0, 0), 3); d.text((X, Y), c[1].split(',')[0], (150, 0, 0))
    s = 100 if r < 1500 else 1000; d.line([(20, N - 20), (20 + s * k, N - 20)], (0, 0, 0), 3); d.text((22, N - 36), f'{s} m', (0, 0, 0)); im.save(sys.argv[4]); print(len(L), 'lines, grid turned by %.2f' % north(lon, lat))

#!/usr/bin/env python3
"""Draw europe.vec as a picture, to check it by eye: preview.py FILE OUT.png [centre x km, y km, width km]"""
import struct, sys
import numpy as np, zstandard
from PIL import Image, ImageDraw, ImageFont
b = open(sys.argv[1], "rb").read()
at = 8
def u(f):
    global at
    v = struct.unpack_from("<" + f, b, at); at += struct.calcsize("<" + f); return v
def s():
    global at
    n, = u("H"); at += n; return b[at - n:at].decode()
cs = [(*u("BBBBfff"), s()) for _ in range(u("I")[0])]
ps = [(*u("ffIBBB"), s()) for _ in range(u("I")[0])]
ls = []
for _ in range(u("I")[0]):
    k, r, n = u("BBI"); ls.append((k, r, np.frombuffer(b, "<i4", 2 * n, at).reshape(-1, 2) / 10)); at += 8 * n
side, z = u("II")
own = np.frombuffer(zstandard.decompress(b[at:at + z]), np.uint8).reshape(side, side)
cx, cy, w = [float(v) * 1000 for v in sys.argv[3:6]] if len(sys.argv) > 3 else (-190e3, 360e3, 7600e3)
W, H = 1800, 1150
px = w / W
xs = ((cx + (np.arange(W) - W / 2) * px + 4096000) / 1000).astype(int).clip(0, side - 1)
ys = ((cy - (np.arange(H) - H / 2) * px + 3686400) / 1000).astype(int).clip(0, side - 1)
pal = np.full((256, 3), 60, np.uint8); pal[0] = (170, 190, 205)
for c in cs: pal[c[0]] = [(v + 255) // 2 for v in c[1:4]]
im = Image.fromarray(pal[own[ys][:, xs]]); d = ImageDraw.Draw(im)
f = ImageFont.truetype("/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf", 13)
col = {0: (150, 0, 0), 1: (60, 100, 180), 2: (50, 50, 50)}
for k in (1, 2, 0):
    for kk, r, q in ls:
        if kk == k: d.line([((x - cx) / px + W / 2, (cy - y) / px + H / 2) for x, y in q], fill=col[k], width=2 if k == 0 else 1)
for x, y, pop, r, cap, o, n in ps:
    X, Y = (x - cx) / px + W / 2, (cy - y) / px + H / 2
    if 0 < X < W and 0 < Y < H and r <= (3 if px > 2000 else 13 if px < 200 else 8): d.ellipse((X - 2, Y - 2, X + 2, Y + 2), fill=0); d.text((X + 4, Y - 8), n, fill=0, font=f)
im.save(sys.argv[2])

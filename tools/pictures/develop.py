#!/usr/bin/env python3
"""Develop a picture taken in the game as a press photograph of 1939: develop.py IN.png OUT.jpg [key=value ...]
crop=X,Y,W (parts of the picture's width and height; 3:2 is kept), turn=DEGREES, light=1.0 (exposure), hard=1.0 (contrast), blue=0.4 (how much the film sees blue), soft=0.6 (lens, points),
haze=0 (0..1, more towards the top), scratch=1 (dust and hairs), dark=0.35 (corners). Grain is not in the file: shaders/text.frag lays it over what is shown, which keeps the files small."""
import sys, zlib
import numpy as np
from PIL import Image
from scipy import ndimage as nd
W, H = 1152, 768                                                       # Text::kPhotoWide, kPhotoHigh
src, out = sys.argv[1:3]
o = dict(crop="0,0,1", turn="0", light="1", hard="1", blue="0.4", soft="0.6", haze="0", scratch="1", dark="0.35")
for a in sys.argv[3:]:
    k, v = a.split("=", 1)
    if k not in o: sys.exit(f"what is {k}?")
    o[k] = v
f = {k: float(v) for k, v in o.items() if k != "crop"}
im = Image.open(src).convert("RGB")
if f["turn"]: im = im.rotate(f["turn"], Image.BICUBIC, center=(im.width / 2, im.height / 2))
x, y, w = (float(v) for v in o["crop"].split(","))
if f["turn"]:                                                          # inside the turned picture
    m = abs(np.sin(np.radians(f["turn"]))) * 0.75
    x, y, w = x + m * w / 2, y + m * w / 2, w * (1 - m)
x0, y0, cw = x * im.width, y * im.height, w * im.width
ch = cw * H / W
if y0 + ch > im.height: y0 = max(0, im.height - ch)
im = im.resize((W, H), Image.LANCZOS, box=(x0, y0, x0 + cw, min(im.height, y0 + ch)))
a = np.asarray(im, np.float32) / 255
lin = a ** 2.2
b = f["blue"]
v = lin @ np.array([0.45 * (1 - b), 0.55 * (1 - b), b], np.float32)
rng = np.random.default_rng(zlib.crc32(out.split("/")[-1].encode()))
v = nd.gaussian_filter(v, max(0.05, f["soft"]))
v = v + 0.10 * nd.gaussian_filter(np.clip(v - np.percentile(v, 88), 0, None), 14)      # light that spreads in the film
yy, xx = np.mgrid[0:H, 0:W]
r2 = ((xx / W - 0.5) ** 2 + ((yy / H - 0.5) * H / W) ** 2) * 4
if f["haze"]: v = v * (1 - f["haze"] * (1 - yy / H) ** 1.5) + f["haze"] * (1 - yy / H) ** 1.5 * np.percentile(v, 92)
v = v * f["light"] / max(1e-4, np.percentile(v, 96)) * 0.86
v = v * (1 - f["dark"] * np.clip(r2 - 0.15, 0, None))
def cloud(size): return nd.zoom(rng.random((H // size + 3, W // size + 3)).astype(np.float32), size, order=3)[:H, :W] - 0.5
v = v * (1 + 0.07 * cloud(180) + 0.03 * cloud(40))                     # unevenly developed
v = np.clip(v, 0, None)
v = v ** (1 / 2.2)
v = 1 - np.exp(-1.9 * v ** (1.25 * f["hard"]))                         # the film's toe and shoulder
lo, hi = np.percentile(v, 0.7), np.percentile(v, 99.6)
v = 0.045 + 0.915 * np.clip((v - lo) / (hi - lo), 0, 1.04)
if f["scratch"]:
    d = Image.new("L", (W * 2, H * 2), 0)
    from PIL import ImageDraw
    D = ImageDraw.Draw(d)
    for _ in range(int(9 * f["scratch"])):                             # dust
        X, Y, R = rng.random() * W * 2, rng.random() * H * 2, 0.8 + rng.random() ** 3 * 2.4
        D.ellipse((X - R, Y - R, X + R, Y + R), fill=int(90 + 120 * rng.random()))
    for _ in range(int(rng.integers(0, 3) * f["scratch"])):            # a hair
        X, Y, A = rng.random() * W * 2, rng.random() * H * 2, rng.random() * 6.3
        P = [(X, Y)]
        for _k in range(18): A += rng.normal(0, 0.22); X += np.cos(A) * 5; Y += np.sin(A) * 5; P.append((X, Y))
        D.line(P, fill=95, width=1)
    if rng.random() < 0.5 * f["scratch"]: X = rng.random() * W * 2; D.line([(X, 0), (X + rng.normal(0, 6), H * 2)], fill=45, width=1)      # the camera's own
    s = np.asarray(d.resize((W, H), Image.BOX), np.float32) / 255
    v = v + (0.97 - v) * s * 0.8
Image.fromarray(np.uint8(np.clip(v, 0, 1) * 255 + 0.5), "L").save(out, quality=80, optimize=True, progressive=False)

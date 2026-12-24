#!/usr/bin/env python3
"""Make the distance-field font: every character used in the place names, plus Latin.   font.py VECTORS OUT [TTF [WEIGHT [AXIS]]]   (VECTORS "-": Latin only; WEIGHT thickens the letters, in 40ths of an em;
AXIS: the weight of a variable font, 700 is bold; EM=64 in the environment: finer, for headlines)"""
import os, struct, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage as nd
FONT = sys.argv[3] if len(sys.argv) > 3 else "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf"          # SIL Open Font License
WEIGHT = float(sys.argv[4]) if len(sys.argv) > 4 else 0
EM, UP, PAD = int(os.environ.get('EM', 40)), 6, 6                                                # cell size of an em, oversampling, margin
f = ImageFont.truetype(FONT, EM * UP)
if len(sys.argv) > 5: f.set_variation_by_axes([float(sys.argv[5])])
chars = set(range(32, 127)) | set(range(0xA0, 0x180)) | {0x2013, 0x2014, 0x2019, 0x2026, 0x00B0}
b = open(sys.argv[1], "rb").read() if sys.argv[1] != "-" else bytes(16)
at = 8
def u(fmt):
    global at
    v = struct.unpack_from("<" + fmt, b, at); at += struct.calcsize("<" + fmt); return v
for head in ("BBBBfff", "ffIBBB"):
    for _ in range(u("I")[0]):
        u(head); n, = u("H"); chars |= {ord(c) for c in b[at:at + n].decode()}; at += n
cmap = __import__("fontTools.ttLib", fromlist=["TTFont"]).TTFont(FONT).getBestCmap()
missing = [chr(c) for c in chars if c not in cmap]
W, x, y, row, cells = 1024, 0, 0, 0, []
for c in sorted(c for c in chars if c in cmap):
    s = chr(c)
    l, t, r, bt = f.getbbox(s, anchor="ls")
    adv = f.getlength(s) / (EM * UP)
    if r <= l or c in (32, 0xA0):
        cells.append((c, adv, None, None)); continue
    l, t = (l // UP - PAD) * UP, (t // UP - PAD) * UP
    w, h = -(-(r - l) // UP) + PAD, -(-(bt - t) // UP) + PAD
    im = Image.new("L", (w * UP, h * UP), 0)
    ImageDraw.Draw(im).text((-l, -t), s, 255, font=f, anchor="ls")
    a = np.asarray(im) > 127
    d = (nd.distance_transform_edt(a) - nd.distance_transform_edt(~a)) / UP      # atlas pixels, positive inside
    d = d.reshape(h, UP, w, UP).mean((1, 3))
    v = np.clip(0.5 + (d + WEIGHT) / (2 * PAD), 0, 1)
    if x + w > W: x, y, row = 0, y + row, 0
    cells.append((c, adv, (l / UP / EM, t / UP / EM, (l / UP + w) / EM, (t / UP + h) / EM), (x, y, v)))
    x, row = x + w, max(row, h)
H = y + row
atlas = np.zeros((H, W), np.uint8)
out = [None]
rng = 1 / (2 * PAD) * EM                                              # field change per em
out[0] = struct.pack("<8sIIIf", b"WW2FNT1\0", len(cells), W, H, rng)
for c, adv, box, cell in cells:
    if box is None: out.append(struct.pack("<I9f", c, adv, *([0] * 8))); continue
    X, Y, v = cell
    h, w = v.shape
    atlas[Y:Y + h, X:X + w] = np.rint(v * 255)
    out.append(struct.pack("<I9f", c, adv, *box, X / W, Y / H, (X + w) / W, (Y + h) / H))
open(sys.argv[2], "wb").write(b"".join(out) + atlas.tobytes())
print(f"{len(cells)} characters, atlas {W} x {H}; not in the font: {''.join(missing)}")

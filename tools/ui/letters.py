#!/usr/bin/env python3
"""Our own lettering for titles, and the devices of the countries' emblems, drawn here from nothing but numbers: a tall narrow
grotesque as newspapers and posters of the time had it in wood type. Capitals, digits, a few points.
    uv run --with numpy --with scipy --with pillow tools/ui/letters.py data/ui/title.fnt [PICTURE.png]
Units: 1000 to the em, y up from the line the letters stand on; capitals are 700 high."""
import struct, sys
import numpy as np
from scipy import ndimage as nd

EM, UP, PAD, WIDE = 88, 8, 8, 1024                              # atlas pixels to the em, oversampling, margin, width of the atlas (text.cpp: the same for all faces)
K = EM * UP / 1000                                              # fine pixels to the unit
H, S, B = 700, 134, 112                                         # height of capitals, stem, bar

class Pad:
    """A letter being cut: a field of fine pixels with shapes put in (v=1) and taken out (v=0)."""
    def __init__(self, width, left=24, right=24, low=-60, high=780):
        self.x0, self.y0 = -80, low - 20
        self.w, self.h = int((width + 260) * K) // UP * UP + UP, int((high - low + 40) * K) // UP * UP + UP
        self.a = np.zeros((self.h, self.w), bool)
        self.y, self.x = np.mgrid[0:self.h, 0:self.w].astype(np.float32)
        self.x, self.y = (self.x + 0.5) / K + self.x0, (self.h - self.y - 0.5) / K + self.y0
        self.width, self.left, self.right = width, left, right
    def put(self, m, v=1): self.a = self.a | m if v else self.a & ~m; return self
    def rect(self, x0, y0, x1, y1, v=1): return self.put((self.x >= x0) & (self.x <= x1) & (self.y >= y0) & (self.y <= y1), v)
    def round(self, x0, y0, x1, y1, rx, ry, corners="abcd", v=1, n=2.35):
        """A box with rounded corners, a: top left, b: top right, c: bottom right, d: bottom left. n: 2 a circle, more is squarer."""
        x, y = self.x, self.y
        m = (x >= x0) & (x <= x1) & (y >= y0) & (y <= y1)
        for c, sx, sy in (("a", -1, 1), ("b", 1, 1), ("c", 1, -1), ("d", -1, -1)):
            if c not in corners: continue
            cx, cy = (x0 + rx if sx < 0 else x1 - rx), (y1 - ry if sy > 0 else y0 + ry)
            m &= ~(((x - cx) * sx > 0) & ((y - cy) * sy > 0) & (np.abs((x - cx) / rx) ** n + np.abs((y - cy) / ry) ** n > 1))
        return self.put(m, v)
    def poly(self, pts, v=1):
        x, y, m = self.x, self.y, np.zeros_like(self.a)
        for (ax, ay), (bx, by) in zip(pts, pts[1:] + pts[:1]):
            if ay != by: m ^= ((ay > y) != (by > y)) & (x < (bx - ax) * (y - ay) / (by - ay) + ax)
        return self.put(m, v)
    def disc(self, cx, cy, r, v=1, ry=None): return self.put(((self.x - cx) / r) ** 2 + ((self.y - cy) / (ry or r)) ** 2 <= 1, v)
    def limb(self, x0, y0, r0, x1, y1, r1, v=1):
        """A stroke with round ends that grows or thins from one end to the other."""
        dx, dy = x1 - x0, y1 - y0
        t = np.clip(((self.x - x0) * dx + (self.y - y0) * dy) / max(dx * dx + dy * dy, 1e-6), 0, 1)
        return self.put(np.hypot(self.x - x0 - t * dx, self.y - y0 - t * dy) <= r0 + (r1 - r0) * t, v)
    def turn(self, sideways=True, over=True):
        """What was cut so far, turned about the middle of the letter."""
        cx, cy = self.width / 2, H / 2
        X, Y = (2 * cx - self.x if sideways else self.x), (2 * cy - self.y if over else self.y)
        i, j = np.rint(self.h - 0.5 - (Y - self.y0) * K).astype(int), np.rint((X - self.x0) * K - 0.5).astype(int)
        ok = (i >= 0) & (i < self.h) & (j >= 0) & (j < self.w)
        m = np.zeros_like(self.a); m[ok] = self.a[i[ok], j[ok]]; self.a = m
        return self

R, RI = (150, 165), (46, 66)                                    # the corner of a bowl, outside and inside
def ring(p, x0, y0, x1, y1, corners="abcd", s=S, b=B):
    p.round(x0, y0, x1, y1, min(R[0], (x1 - x0) / 2), min(R[1], (y1 - y0) / 2), corners)
    return p.round(x0 + s, y0 + b, x1 - s, y1 - b, min(RI[0], (x1 - x0 - 2 * s) / 2), min(RI[1], (y1 - y0 - 2 * b) / 2), corners, 0)

G = {}
def letter(c, width, **k): G[c] = Pad(width, **k); return G[c]

p = letter("A", 408, left=4, right=4)
p.poly([(0, 0), (124, H), (284, H), (408, 0), (270, 0), (248, 140), (160, 140), (138, 0)]).poly([(176, 240), (232, 240), (204, 470)], 0)
p = letter("B", 366)
p.round(0, 330, 356, H, *R, "b").round(0, 0, 366, 372, *R, "c").rect(0, 0, S, H)
p.round(S, 330 + 80, 356 - S + 8, H - B, *RI, "bc", 0).round(S, B, 366 - S + 4, 372 - 66, *RI, "bc", 0)
p = letter("C", 358, right=14); ring(p, 0, 0, 358, H).rect(358 - S - 4, 262, 380, 436, 0)
p = letter("D", 366); p.round(0, 0, 366, H, *R, "bc").round(S, B, 366 - S, H - B, *RI, "bc", 0)
p = letter("E", 304, right=14); p.rect(0, 0, S, H).rect(0, 0, 304, B).rect(0, H - B, 304, H).rect(0, 298, 276, 298 + B)
p = letter("F", 296, right=4); p.rect(0, 0, S, H).rect(0, H - B, 296, H).rect(0, 284, 266, 284 + B)
p = letter("G", 366); ring(p, 0, 0, 366, H).rect(366 - S - 4, 372, 380, 446, 0).rect(196, 372 - B + 8, 366, 372).rect(366 - S, 90, 366, 372)
p = letter("H", 368); p.rect(0, 0, S, H).rect(368 - S, 0, 368, H).rect(0, 296, 368, 296 + B)
p = letter("I", S); p.rect(0, 0, S, H)
p = letter("J", 262, left=8); p.round(0, 0, 262, 400, *R, "cd").rect(262 - S, 180, 262, H).round(118, B, 262 - S, 420, 10, 40, "cd", 0).rect(-10, 226, 118, 420, 0)
p = letter("K", 380, right=4); p.rect(0, 0, S, H).poly([(S, 236), (240, H), (380, H), (S, 60)]).poly([(168, 366), (268, 470), (384, 0), (242, 0)])
p = letter("L", 292, right=4); p.rect(0, 0, S, H).rect(0, 0, 292, B)
p = letter("M", 476); p.poly([(0, H), (142, H), (238, 330), (334, H), (476, H), (292, 60), (184, 60)]).poly([(124, 0), (124, 420), (196, 0)], 0).poly([(352, 0), (352, 420), (280, 0)], 0).rect(0, 0, 124, H).rect(352, 0, 476, H)
p = letter("N", 382); p.rect(0, 0, 126, H).rect(256, 0, 382, H).poly([(0, H), (138, H), (382, 0), (244, 0)])
p = letter("O", 370); ring(p, 0, 0, 370, H)
p = letter("P", 352, right=8); p.round(0, 262, 352, H, *R, "bc").rect(0, 0, S, H).round(S, 262 + B - 6, 352 - S, H - B, *RI, "bc", 0)
p = letter("Q", 370); ring(p, 0, 0, 370, H).poly([(196, 190), (306, 190), (404, -56), (288, -56)])
p = letter("R", 370, right=8); p.round(0, 284, 358, H, *R, "bc").rect(0, 0, S, H).round(S, 284 + B - 8, 358 - S, H - B, *RI, "bc", 0).poly([(150, 330), (284, 330), (376, 0), (234, 0)])
p = letter("S", 350)                                            # the upper bowl open below at the right, the lower one above at the left, a slanting spine
p.round(0, 296, 350, H, *R).round(S, 296 + B, 350 - S, H - B, 42, 60, "abcd", 0).rect(350 - S - 2, 290, 380, 486, 0).rect(170, 290, 350, 410, 0)
q = Pad(350); q.round(0, 0, 350, 404, *R).round(S, B, 350 - S, 404 - B, 42, 60, "abcd", 0).rect(-20, 214, S + 2, 410, 0).rect(-20, 290, 180, 410, 0)
p.a |= q.a; p.poly([(70, 366), (150, 440), (290, 344), (206, 262)])
p = letter("T", 340, left=6, right=6); p.rect(0, H - B, 340, H).rect(170 - S / 2, 0, 170 + S / 2, H)
p = letter("U", 366); p.round(0, 0, 366, 400, *R, "cd").rect(0, 200, 366, H).round(S, B, 366 - S, 800, *RI, "cd", 0)
p = letter("V", 400, left=2, right=2); p.poly([(0, H), (142, H), (200, 210), (258, H), (400, H), (276, 0), (124, 0)])
p = letter("W", 580, left=2, right=2); p.poly([(0, H), (134, H), (176, 250), (224, H), (356, H), (404, 250), (446, H), (580, H), (478, 0), (344, 0), (290, 380), (236, 0), (102, 0)])
p = letter("X", 400, left=2, right=2); p.poly([(6, H), (152, H), (400, 0), (250, 0)]).poly([(394, H), (248, H), (0, 0), (150, 0)])
p = letter("Y", 392, left=0, right=0); p.poly([(0, H), (144, H), (196, 442), (248, H), (392, H), (263, 270), (129, 270)]).rect(129, 0, 263, 280)
p = letter("Z", 324, left=12, right=12); p.rect(0, H - B, 324, H).rect(0, 0, 324, B).poly([(178, H - B), (324, H - B), (146, B), (0, B)])

p = letter("0", 350); ring(p, 0, 0, 350, H)
p = letter("1", 236, left=20, right=36); p.rect(102, 0, 236, H).poly([(0, 470), (0, 586), (102, H), (160, H), (160, 520), (102, 520)])
p = letter("2", 346); ring(p, 0, 250, 346, H).rect(-20, 200, S - 2, 474, 0).rect(-20, 200, 380, 430, 0).poly([(346 - S - 2, 470), (346, 470), (346, 430), (152, B), (0, B), (0, 90)]).rect(0, 0, 346, B)
p = letter("3", 350); p.round(0, 318, 344, H, *R).round(S, 318 + 84, 344 - S, H - B, *RI, "abcd", 0).round(0, 0, 350, 382, *R).round(S, B, 350 - S, 382 - 78, *RI, "abcd", 0).rect(-20, 214, 122, 486, 0).rect(120, 304, 190, 402).rect(100, 304, 124, 402, 0)
p = letter("4", 372, left=12, right=14); p.rect(200, 0, 330, H).poly([(200, H), (330, H), (128, 250), (0, 250)]).rect(0, 140, 372, 250).poly([(200, 250), (200, 500), (112, 250)], 0)
p = letter("5", 348); p.round(0, 0, 348, 446, *R).round(S, B, 348 - S, 446 - 96, *RI, "abcd", 0).rect(-20, 212, S - 6, 300, 0).rect(0, 300, S - 6, H).rect(0, H - B, 326, H)
p = letter("6", 352); ring(p, 0, 0, 352, H).rect(352 - S - 2, 440, 380, 512, 0).rect(352 - S, 300, 380, 440, 0).round(S - 10, 0, 352, 420, *R).round(S, B, 352 - S, 420 - 92, *RI, "abcd", 0).rect(0, 200, S, 500)
p = letter("7", 316, left=8, right=6); p.rect(0, H - B, 316, H).poly([(180, H - B), (316, H - B), (206, 0), (64, 0)])
p = letter("8", 356); p.round(6, 330, 350, H, *R).round(0, 0, 356, 372, *R).round(S, 330 + 78, 356 - S, H - B, *RI, "abcd", 0).round(S, B, 356 - S, 372 - 70, *RI, "abcd", 0)
p = letter("9", 352); p.a = G["6"].a.copy(); p.turn()
p = letter(".", 126); p.rect(0, 0, 126, 122)
p = letter(",", 126); p.rect(0, 0, 126, 122).poly([(48, 10), (126, 10), (70, -96), (6, -96)])
p = letter(":", 126); p.rect(0, 0, 126, 122).rect(0, 350, 126, 472)
p = letter("-", 200); p.rect(0, 262, 200, 262 + 100)
p = letter("–", 320); p.rect(0, 268, 320, 268 + 88)
p = letter("'", 112); p.poly([(0, H), (112, H), (88, 470), (24, 470)])
p = letter("’", 112); p.poly([(0, H), (112, H), (72, 450), (12, 450)])
p = letter("!", 134); p.rect(4, 0, 130, 122).poly([(0, H), (134, H), (108, 190), (26, 190)])
p = letter("?", 334, left=12); ring(p, 0, 250, 334, H).rect(-20, 200, S - 2, 474, 0).rect(-20, 200, 380, 430, 0).poly([(334 - S - 2, 470), (334, 470), (334, 420), (230, 290), (230, 190), (104, 190), (104, 330)]).rect(104, 0, 230, 122)
p = letter("/", 250, left=0, right=0); p.poly([(150, H + 30), (250, H + 30), (100, -30), (0, -30)])

p = letter("“", 250); p.poly([(100, H), (112, 470), (0, 470), (28, H)]).poly([(238, H), (250, 470), (138, 470), (166, H)])
p = letter("”", 250); p.poly([(0, H), (112, H), (72, 450), (12, 450)]).poly([(138, H), (250, H), (210, 450), (150, 450)])
p = letter("(", 190, right=10); p.round(0, -60, 330, 760, 190, 300, "ad").round(118, 30, 330, 670, 110, 230, "ad", 0).rect(190, -80, 400, 800, 0)
p = letter(")", 190, left=10); p.a = G["("].a.copy(); p.turn(True, False)
p = letter("&", 420, right=6); p.round(52, 380, 330, H, 120, 130).round(166, 470, 226, 610, 30, 50, "abcd", 0).round(0, 0, 340, 400, *R).round(S - 8, B - 6, 230, 300, 46, 60, "abcd", 0).poly([(96, 520), (222, 520), (420, 0), (276, 0)]).poly([(300, 330), (408, 330), (330, 60), (236, 60)])
p = letter("+", 330); p.rect(0, 200, 330, 300).rect(115, 85, 215, 415)

# ---- Letters with marks, for the names of Europe: a capital and what stands over, under or through it. A mark over a letter lies between 745 and 900.
TOP = 752
def marked(c, base, *marks):
    b = G[base]
    G[c] = p = Pad(b.width, b.left, b.right, -240, 940)
    i, j = round((p.y0 + p.h / K - b.y0 - b.h / K) * K), 0                                     # both begin at x0; rows run from above
    p.a[i:i + b.h, :b.w] = b.a
    m = b.width / 2
    for k in marks:
        if k == "umlaut": p.rect(m - 122, TOP, m - 24, TOP + 98).rect(m + 24, TOP, m + 122, TOP + 98)
        elif k == "acute": p.poly([(m - 50, TOP), (m + 40, TOP), (m + 128, TOP + 140), (m - 2, TOP + 140)])
        elif k == "grave": p.poly([(m + 50, TOP), (m - 40, TOP), (m - 128, TOP + 140), (m + 2, TOP + 140)])
        elif k == "hat": p.poly([(m - 150, TOP), (m - 40, TOP), (m, TOP + 60), (m + 40, TOP), (m + 150, TOP), (m + 50, TOP + 138), (m - 50, TOP + 138)])
        elif k == "caron": p.poly([(m - 150, TOP + 138), (m - 40, TOP + 138), (m, TOP + 78), (m + 40, TOP + 138), (m + 150, TOP + 138), (m + 50, TOP), (m - 50, TOP)])
        elif k == "dot": p.rect(m - 52, TOP, m + 52, TOP + 104)
        elif k == "macron": p.rect(m - 130, TOP + 14, m + 130, TOP + 92)
        elif k == "ring": p.disc(m, TOP + 62, 90).disc(m, TOP + 62, 42, 0)
        elif k == "breve": p.round(m - 136, TOP, m + 136, TOP + 220, 110, 110, "cd").round(m - 62, TOP + 74, m + 62, TOP + 260, 50, 50, "cd", 0).rect(m - 200, TOP + 130, m + 200, TOP + 300, 0)
        elif k == "tilde": p.poly([(m - 150, TOP + 6), (m - 150, TOP + 74), (m - 92, TOP + 116), (m - 30, TOP + 116), (m + 40, TOP + 78), (m + 84, TOP + 78), (m + 150, TOP + 124), (m + 150, TOP + 56), (m + 92, TOP + 10), (m + 30, TOP + 10), (m - 40, TOP + 48), (m - 84, TOP + 48)])
        elif k == "double": p.poly([(m - 112, TOP), (m - 30, TOP), (m + 26, TOP + 140), (m - 88, TOP + 140)]).poly([(m + 24, TOP), (m + 106, TOP), (m + 162, TOP + 140), (m + 48, TOP + 140)])
        elif k == "ogonek": q = b.width - S / 2; p.poly([(q - 34, 20), (q + 56, 20), (q + 6, -84), (q + 84, -96), (q + 72, -176), (q - 40, -176), (q - 84, -130)])
        elif k == "cedilla": p.poly([(m - 26, 20), (m + 54, 20), (m + 40, -46), (m + 98, -80), (m + 98, -140), (m + 50, -186), (m - 96, -186), (m - 96, -120), (m + 2, -120), (m + 8, -96), (m - 44, -84)])
        elif k == "comma": p.poly([(m - 40, -60), (m + 58, -60), (m + 10, -210), (m - 66, -210)])
        elif k == "stroke": p.poly([(-52, 206), (212, 356), (212, 262), (-52, 112)])          # through a stem: L
        elif k == "slash": p.poly([(20, -52), (110, -52), (b.width - 20, H + 52), (b.width - 110, H + 52)])
        elif k == "bar": p.rect(-46, 304, 176, 400)                                             # through the stem of a D
    return p
for c, base, *m in (l.split() for l in """Ä A umlaut|Ö O umlaut|Ü U umlaut|Ë E umlaut|Ï I umlaut|Ÿ Y umlaut|Á A acute|É E acute|Í I acute|Ó O acute|Ú U acute|Ý Y acute|Ć C acute|Ń N acute|Ś S acute|Ź Z acute|Ŕ R acute|Ĺ L acute
À A grave|È E grave|Ì I grave|Ò O grave|Ù U grave|Â A hat|Ê E hat|Î I hat|Ô O hat|Û U hat|Č C caron|Ď D caron|Ě E caron|Ľ L caron|Ň N caron|Ř R caron|Š S caron|Ť T caron|Ž Z caron|Å A ring|Ů U ring|Ż Z dot|Ė E dot|İ I dot|Ġ G dot
Ã A tilde|Ñ N tilde|Õ O tilde|Ā A macron|Ē E macron|Ī I macron|Ō O macron|Ū U macron|Ő O double|Ű U double|Ă A breve|Ğ G breve|Ŭ U breve|Ą A ogonek|Ę E ogonek|Į I ogonek|Ų U ogonek|Ç C cedilla|Ş S cedilla|Ţ T comma|Ș S comma|Ț T comma
Ģ G comma|Ķ K comma|Ļ L comma|Ņ N comma|Ŗ R comma|Ł L stroke|Ø O slash|Đ D bar""".replace("\n", "|").split("|")): marked(c, base, *m)
p = letter("Æ", 520, left=4, right=14); p.poly([(0, 0), (190, H), (330, H), (330, 0), (212, 0), (212, 150), (170, 150), (134, 0)]).poly([(196, 250), (212, 250), (212, 470)], 0).rect(212, 0, 212 + S, H).rect(212, 0, 520, B).rect(212, H - B, 520, H).rect(212, 298, 490, 298 + B)
p = letter("Œ", 560, right=14); ring(p, 0, 0, 370, H, "ad").rect(260, 0, 260 + S, H).rect(260, 0, 560, B).rect(260, H - B, 560, H).rect(260, 298, 530, 298 + B)
p = letter("Þ", 352, right=8); p.rect(0, 0, S, H).round(0, 130, 352, 570, *R, "bc").round(S, 130 + B, 352 - S, 570 - B, *RI, "bc", 0)

# ---- Devices of the emblems, from U+E000. Each lies in a square of 1000 x 1000 about (500, 350); its advance is an em.
def device(code): G[chr(code)] = q = Pad(1000, 0, 0, -160, 860); return q
def star(q, cx, cy, r, inner=0.382, v=1, turn=0.0):
    pts = [(cx + (r if i % 2 == 0 else r * inner) * np.sin(i * np.pi / 5 + turn), cy + (r if i % 2 == 0 else r * inner) * np.cos(i * np.pi / 5 + turn)) for i in range(10)]
    return q.poly([(float(a), float(b)) for a, b in pts], v)

# E000: an eagle as heralds drew it for seven hundred years, wings raised and feathers parted; ours, after no state's and no party's.
q = device(0xE000)
half = Pad(1000, 0, 0, -160, 860)
half.limb(520, 470, 60, 640, 590, 62).limb(640, 590, 62, 760, 640, 40).limb(760, 640, 40, 800, 730, 16)            # the arm of the wing, and its tip turned in
for x0, y0, x1, y1, r in ((735, 640, 905, 560, 27), (715, 612, 900, 440, 28), (690, 585, 860, 320, 29), (655, 560, 790, 220, 29), (615, 530, 705, 165, 28), (580, 500, 625, 170, 26)):
    half.limb(x0, y0, r + 5, x1, y1, r).limb(x1, y1, r, x1 + (x1 - x0) * 0.10, y1 + (y1 - y0) * 0.10 + 4, r * 0.55)
half.limb(545, 200, 36, 620, 120, 24).limb(620, 120, 24, 655, 40, 15)                                                    # a leg
for dx, dy in ((58, 8), (30, -52), (-22, -52)): half.limb(655, 40, 13, 655 + dx, 40 + dy, 7)
half.limb(520, 130, 30, 585, -60, 27).limb(585, -60, 27, 612, -96, 12)                                                    # the tail
q.a = half.a.copy(); half.turn(True, False); q.a |= half.a
q.disc(500, 330, 92, 1, 190).limb(500, 150, 44, 500, -84, 32).limb(500, -84, 32, 500, -128, 12)                           # body, middle feather of the tail
q.limb(500, 480, 62, 492, 640, 50).disc(486, 678, 60).poly([(446, 712), (352, 676), (338, 628), (372, 648), (446, 636)])  # neck and head, looking to its right
q.poly([(440, 650), (392, 612), (452, 624)]).disc(474, 690, 11, 0)
for k in (-1, 1): q.limb(500 + k * 104, 250, 9, 500 + k * 62, 470, 7, 0)                                                   # the wing stands off from the body
star(device(0xE001), 500, 336, 440)                                                                                        # E001: a star
q = device(0xE002); q.disc(420, 350, 300).disc(494, 350, 240, 0); star(q, 742, 350, 150, turn=-np.pi / 2)                  # E002: crescent and star
q = device(0xE003)                                                                                                         # E003: a harp
for a in ((330, 20, 30, 300, 560, 26), (300, 560, 26, 420, 640, 30), (420, 640, 30, 560, 560, 26), (560, 560, 26, 700, 600, 30), (700, 600, 30, 690, 440, 26), (690, 440, 26, 600, 200, 28), (600, 200, 28, 330, 20, 34)): q.limb(*a)
for i in range(6): q.limb(372 + i * 50, 112 + i * 44, 8, 372 + i * 50, 580 - (i % 5) * 6, 8)
q = device(0xE004); q.rect(250, 90, 750, 180).poly([(250, 210), (750, 210), (820, 560), (650, 400), (500, 640), (350, 400), (180, 560)]).disc(180, 580, 42).disc(820, 580, 42).disc(500, 670, 46)      # E004: a crown
def leaf(q, x, y, r, turn):                                                                                                # a maple's leaf: x, y where its stem begins
    half = [(0.045, -0.02), (0.05, 0.34), (0.46, 0.27), (0.42, 0.39), (0.78, 0.66), (0.67, 0.73), (0.74, 0.95), (0.50, 0.90), (0.44, 1.00), (0.27, 0.80), (0.34, 1.20), (0.15, 1.12), (0, 1.40)]
    c, s = np.cos(turn), np.sin(turn)
    q.poly([(x + r * (a * c + b * s), y + r * (b * c - a * s)) for a, b in half + [(-a, b) for a, b in half[-2::-1]]])
q = device(0xE005); leaf(q, 500, 250, 395, 0); leaf(q, 478, 236, 310, -1.32); leaf(q, 522, 236, 310, 1.32); q.limb(500, 300, 16, 508, -60, 13)      # E005: three leaves on one stem, of Canada's arms of 1921
def rays(q, x, y, n, out, into): q.poly([(x + (into if k & 1 else out) * np.sin(np.pi * k / n), y + (into if k & 1 else out) * np.cos(np.pi * k / n)) for k in range(2 * n)])
rays(device(0xE006), 500, 350, 7, 430, 190)                                                                                # E006: the star of seven points of Australia's flag, one for each state and one for the lands beside
q = device(0xE007); rays(q, 500, 350, 16, 460, 270); q.disc(500, 350, 215, 0); star(q, 500, 350, 190)                      # E007: the Star of India: a sun with a star of five points in it

cells = [(32, 0.215, None, None)]
W, x, y, row = WIDE, 0, 0, 0
for c in sorted(G):
    p, sign = G[c], ord(c) >= 0xE000
    a = nd.binary_opening(p.a, nd.generate_binary_structure(2, 1), iterations=2)
    d = nd.gaussian_filter(nd.distance_transform_edt(a) - nd.distance_transform_edt(~a), 1.6 if sign else 2.6)            # wood and ink: corners a little soft
    d = d.reshape(p.h // UP, UP, p.w // UP, UP).mean((1, 3)) / UP
    v = np.clip(0.5 + d / (2 * PAD), 0, 1)
    ys, xs = np.nonzero(v > 0.02)
    i0, i1, j0, j1 = max(ys.min() - 1, 0), ys.max() + 2, max(xs.min() - 1, 0), xs.max() + 2
    v = v[i0:i1, j0:j1]; h, w = v.shape
    if x + w > W: x, y, row = 0, y + row, 0
    fx, fy = (lambda j: (j * UP / K + p.x0 + p.left) / 1000), (lambda i: -((p.h - i * UP) / K + p.y0) / 1000)
    cells.append((ord(c), (p.width + p.left + p.right) / 1000, (fx(j0), fy(i0), fx(j0 + w), fy(i0 + h)), (x, y, v)))
    x, row = x + w, max(row, h)
AH = y + row
atlas = np.zeros((AH, W), np.uint8)
out = [struct.pack("<8sIIIf", b"WW2FNT1\0", len(cells), W, AH, EM / (2 * PAD))]
for c, adv, box, cell in cells:
    if box is None: out.append(struct.pack("<I9f", c, adv, *([0] * 8))); continue
    X, Y, v = cell; h, w = v.shape
    atlas[Y:Y + h, X:X + w] = np.rint(v * 255)
    out.append(struct.pack("<I9f", c, adv, *box, X / W, Y / AH, (X + w) / W, (Y + h) / AH))
open(sys.argv[1], "wb").write(b"".join(out) + atlas.tobytes())
print(f"{len(cells)} characters, atlas {W} x {AH}")
if len(sys.argv) > 2:                                           # to be looked at
    from PIL import Image
    table = {c: (adv, box, cell) for c, adv, box, cell in cells}
    def write(lines, size):
        im = np.ones((int(len(lines) * size) + 40, 1900), np.float32)
        for n, line in enumerate(lines):
            px, py = 20.0, 20 + size * (0.78 + n)
            for c in line:
                adv, box, cell = table[ord(c)]
                if box:
                    v = cell[2]; k = size / EM
                    ww, hh = max(1, round(v.shape[1] * k)), max(1, round(v.shape[0] * k))
                    g = np.asarray(Image.fromarray((v * 255).astype(np.uint8)).resize((ww, hh), Image.BICUBIC), np.float32) / 255
                    ink = np.clip((g - 0.5) * size * 2 * PAD / EM + 0.5, 0, 1)
                    X, Y = round(px + box[0] * size), round(py + box[1] * size)
                    if X >= 0 and X + ww < im.shape[1] and Y >= 0 and Y + hh < im.shape[0]: im[Y:Y + hh, X:X + ww] = np.minimum(im[Y:Y + hh, X:X + ww], 1 - ink)
                px += adv * size
        return im
    im = np.concatenate([write(["THE WAR IN EUROPE"], 230), write(["ABCDEFGHIJKLMNOPQRSTUVWXYZ", "0123456789 1939 .,:-–'’!?/", "SOVIET UNION  FRANCE  UNITED KINGDOM", "GERMANY  SPAIN  ITALY  POLAND  JUGOSLAVIA", "TAKE SAARBRÜCKEN  POZNAŃ  ŁÓDŹ  LWÓW  BIAŁYSTOK", "ÄÖÜËÏÁÉÍÓÚĆŚŹÀÈÌÒÂÊÎÔÛČĎĚŇŘŠŤŽÅŮŻĖ", "ÃÑÕĀĒĪŌŪŐŰĂĞĄĘĮŲÇŞȚȘĢĶĻŁØĐÆŒÞ “A” (B) & +"], 120), write(["\ue000 \ue001 \ue002 \ue003 \ue004"], 300), write(["\ue005 \ue006 \ue007"], 300), write(["\ue000 \ue001 \ue002 \ue003 \ue004 \ue005 \ue006 \ue007"], 40)])
    Image.fromarray((im * 255).astype(np.uint8)).save(sys.argv[2])

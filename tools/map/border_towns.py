#!/usr/bin/env python3
"""Towns that stand on the wrong side of a border on our map: the border of 1939 is drawn to a kilometre or so, and a town whose middle lies nearer to it than that can come out in the other country.

    border_towns.py --src DIR --map DIR      (DIR: cities1000.zip; europe.vec)

Lists every place of 20,000 people and more today whose country today is one that has land within 12 km of it on the map of 1939, and is not the one it is given to. Borders that have moved since 1939
(Silesia, Istria, the Soviet west) make most of the list right as it is: each line is looked at by hand, and what is wrong goes into data/map/border_towns.tsv, which World::open() applies."""
import argparse, math, struct, zipfile
import numpy as np, zstandard
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pyproj import Transformer
from build import PROJ, X0, Y0, ROOT
FWD = Transformer.from_crs(4326, PROJ, always_xy=True)
p = argparse.ArgumentParser(); p.add_argument("--src", required=True); p.add_argument("--map", required=True); a = p.parse_args()
b = open(a.map + "/europe.vec", "rb").read(); at = 8
def take(f):
    global at
    v = struct.unpack_from("<" + f, b, at); at += struct.calcsize("<" + f); return v
def text():
    global at
    n, = take("H"); s = b[at:at + n].decode(); at += n; return s
name = {}
for _ in range(take("I")[0]):
    i, *_ = take("BBBB"); take("fff"); name[i] = text()
places = []
for _ in range(take("I")[0]):
    x, y, n = take("ffI"); r, c, o = take("BBB"); places.append((x, y, n, o, text()))
for _ in range(take("I")[0]):
    take("BB"); n, = take("I"); at += 8 * n
side, size = take("II"); own = np.frombuffer(zstandard.decompress(b[at:at + size]), np.uint8).reshape(side, side)
now = {"CH": "Switzerland", "FR": "France", "DE": "Germany", "AT": "Germany", "BE": "Belgium", "NL": "Netherlands", "LU": "Luxembourg", "IT": "Italy", "PL": "Poland", "DK": "Denmark", "ES": "Spain", "PT": "Portugal", "GB": "United Kingdom", "IE": "Ireland", "SE": "Sweden", "NO": "Norway",
       "FI": "Finland", "HU": "Hungary", "RO": "Romania", "BG": "Bulgaria", "GR": "Greece", "TR": "Turkey", "AL": "Albania", "SK": "Slovakia", "RS": "Yugoslavia", "HR": "Yugoslavia", "SI": "Yugoslavia", "BA": "Yugoslavia", "ME": "Yugoslavia", "MK": "Yugoslavia", "LT": "Lithuania", "LV": "Latvia", "EE": "Estonia", "RU": "Soviet Union", "UA": "Soviet Union", "BY": "Soviet Union"}
r = ROOT / side
number = {v: k for k, v in name.items()}
grid = {}
for l in zipfile.ZipFile(a.src + "/cities1000.zip").read("cities1000.txt").decode().split("\n"):
    c = l.split("\t")
    if len(c) < 15 or int(c[14] or 0) < 20000 or c[8] not in now: continue
    lo, la = float(c[5]), float(c[4])
    if -25 < lo < 60 and 34 < la < 72: x, y = FWD.transform(lo, la); grid.setdefault((int(x // 8000), int(y // 8000)), []).append((x, y, c[1], c[8], int(c[14]), lo, la))
print("name\ttoday\tpeople\tlon\tlat\tgiven to\ttoday's country\tkm to its land")
for x, y, n, o, t in places:
    best = [q for i in (-1, 0, 1) for j in (-1, 0, 1) for q in grid.get((int(x // 8000) + i, int(y // 8000) + j), []) if math.hypot(q[0] - x, q[1] - y) < 4000]
    if not best: continue
    q = max(best, key=lambda q: q[4] / (500 + math.hypot(q[0] - x, q[1] - y)))
    e = number.get(now[q[3]])
    if e is None or e == o: continue
    cx, cy, k = int((q[0] - X0) / r), int((q[1] - Y0) / r), int(12000 / r)
    w = own[max(0, cy - k):cy + k + 1, max(0, cx - k):cx + k + 1]; hit = np.argwhere(w == e)
    if len(hit): print(t, q[2], q[4], "%.3f" % q[5], "%.3f" % q[6], name.get(o, o), name[e], "%.1f" % (np.hypot(hit[:, 0] - min(k, cy), hit[:, 1] - min(k, cx)).min() * r / 1000), sep="\t")

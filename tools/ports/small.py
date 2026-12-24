#!/usr/bin/env python3
"""A map of Europe for a machine that has none: the land as one sees it from far above, the countries, the larger towns, and letters. 1.5 MB, in git, for a first
   picture on somebody else's computer (tools/ports/look). Made in the build container: tools/dev/run python3 tools/ports/small.py ~/ww2-data/MAP tools/ports/small"""
import os, struct, subprocess, sys
LEVEL, TOWNS = 2, 400                           # the finest tiles that go along; how many places
src, out = sys.argv[1:3]
with open(f"{src}/europe.map", "rb") as f:
    head = f.read(24)
    magic, leaf, count, index = struct.unpack("<8sIIQ", head)
    f.seek(index)
    rows = [struct.unpack("<QQIIHHHH", f.read(32)) for _ in range(500)]                 # sorted by level first
    rows = [r for r in rows if r[0] >> 48 <= LEVEL]
    body, table = b"", []
    for k, at, h, c, *rest in rows:
        f.seek(at)
        table.append(struct.pack("<QQIIHHHH", k, 24 + len(body), h, c, *rest)); body += f.read(h + c)
    body += bytes(-len(body) % 8)
with open(f"{out}/europe.map", "wb") as f: f.write(struct.pack("<8sIIQ", magic, leaf, len(table), 24 + len(body)) + body + b"".join(table))
b = open(f"{src}/europe.vec", "rb").read()
at = 8
def u(fmt):
    global at
    v = struct.unpack_from("<" + fmt, b, at); at += struct.calcsize("<" + fmt); return v
def named(fmt):
    global at
    rows = []
    for _ in range(u("I")[0]):
        a, v = at, u(fmt); n, = u("H"); at += n
        rows.append((v, b[a:at]))
    return rows
lands, towns = named("BBBBfff"), named("ffIBBB")
for _ in range(u("I")[0]):                      # roads and rivers stay behind
    n = u("BBI")[2]; at += n * 8
towns = sorted(towns, key=lambda t: (-t[0][4], -t[0][2]))[:TOWNS]                      # capitals, then by people
with open(f"{out}/europe.vec", "wb") as f:
    f.write(b[:8] + struct.pack("<I", len(lands)) + b"".join(r for _, r in lands) + struct.pack("<I", len(towns)) + b"".join(r for _, r in towns) + struct.pack("<I", 0) + b[at:])
subprocess.run([sys.executable, os.path.dirname(os.path.abspath(__file__)) + "/../map/font.py", f"{out}/europe.vec", f"{out}/font.bin"], check=True)
for n in sorted(os.listdir(out)): print(n, os.path.getsize(f"{out}/{n}"))

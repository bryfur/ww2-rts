#!/usr/bin/env python3
"""The sea south of 34 N in europe.depth: depth_south.py OLD ETOPO60.nc NEW

Squares of 1 km between 17 W and 60 E, 20 and 34 N that have no depth yet take it from ETOPO 2022, 60 arc-seconds (NOAA, public domain); the form is that of depth.py.
Nothing north of 34 N changes."""
import struct, sys
import numpy as np, zstandard
from osgeo import gdal
from pyproj import Transformer
SIDE = 8192

old, etopo, new = sys.argv[1:]
b = open(old, "rb").read()
magic, side, size = struct.unpack("<8sII", b[:16])
assert magic == b"WW2DEEP1" and side == SIDE
v = np.frombuffer(zstandard.ZstdDecompressor().decompress(b[16:16 + size], SIDE * SIDE), np.uint8).reshape(SIDE, SIDE).copy()
z = gdal.Open(f'NETCDF:"{etopo}":z').ReadAsArray()[::-1]
back = Transformer.from_crs("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m", 4326, always_xy=True)
n = 0
for j in range(0, 2816, 128):
    x, y = np.meshgrid(-4096000.0 + (np.arange(SIDE) + 0.5) * 1000, -3686400.0 + (np.arange(j, j + 128) + 0.5) * 1000)
    lon, lat = back.transform(x, y)
    ok = np.isfinite(lon) & (lon > -17) & (lon < 60) & (lat > 20) & (lat < 34)
    h = z[np.clip(((np.where(ok, lat, 0) + 90) * 60).astype(int), 0, 10799), np.clip(((np.where(ok, lon, 0) + 180) * 60).astype(int), 0, 21599)]
    d = np.clip(np.rint(np.sqrt(np.maximum(-h, 0) * 16.0)), 1, 255).astype(np.uint8)
    put = ok & (h < -0.5) & (v[j:j + 128] == 0)
    v[j:j + 128][put] = d[put]
    n += int(put.sum())
c = zstandard.compress(v.tobytes(), 19)
open(new, "wb").write(struct.pack("<8sII", b"WW2DEEP1", SIDE, len(c)) + c)
print(n, "km2 of sea added,", len(c), "bytes")

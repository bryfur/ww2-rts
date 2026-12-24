#!/usr/bin/env python3
"""The sea south of 34 N in europe.depth: depth_south.py OLD ETOPO60.nc STEPS/land.npy NEW

Squares of 1 km between 17 W and 60 E, 20 and 34 N that have no depth yet take it from ETOPO 2022, 60 arc-seconds (NOAA, public domain); the form is that of depth.py.
Sea is what hangs together with the great water by globe.py's shores: land below sea level (Qattara, the lakes of the Delta) is none.
Nothing north of 34 N changes."""
import struct, sys
import numpy as np, zstandard
from osgeo import gdal
from pyproj import Transformer
from scipy import ndimage as nd
SIDE = 8192

old, etopo, shores, new = sys.argv[1:]
b = open(old, "rb").read()
magic, side, size = struct.unpack("<8sII", b[:16])
assert magic == b"WW2DEEP1" and side == SIDE
v = np.frombuffer(zstandard.ZstdDecompressor().decompress(b[16:16 + size], SIDE * SIDE), np.uint8).reshape(SIDE, SIDE).copy()
z = gdal.Open(f'NETCDF:"{etopo}":z').ReadAsArray()[::-1]
shore = np.load(shores, mmap_mode='r')
back = Transformer.from_crs("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m", 4326, always_xy=True)
depth, sea = np.zeros((2816, SIDE), np.uint8), np.zeros((2816, SIDE), bool)
for j in range(0, 2816, 128):
    x, y = np.meshgrid(-4096000.0 + (np.arange(SIDE) + 0.5) * 1000, -3686400.0 + (np.arange(j, j + 128) + 0.5) * 1000)
    lon, lat = back.transform(x, y)
    ok = np.isfinite(lon) & (lon > -17) & (lon < 60) & (lat > 20) & (lat < 34)
    at = np.clip(((np.where(ok, lat, 0) + 90) * 60).astype(int), 0, 10799), np.clip(((np.where(ok, lon, 0) + 180) * 60).astype(int), 0, 21599)
    sea[j:j + 128] = ok & (shore[at] < 0.3)
    depth[j:j + 128] = np.clip(np.rint(np.sqrt(np.maximum(-z[at], 1.0) * 16.0)), 1, 255)
lab, _ = nd.label(sea, np.ones((3, 3), int))
size = np.bincount(lab.ravel())
size[0] = 0
great = size[lab] > 50000                                   # the Mediterranean, the Red Sea, the Gulf, the ocean
put = sea & great & (v[:2816] == 0)
v[:2816][put] = depth[put]
n = int(put.sum())
c = zstandard.compress(v.tobytes(), 19)
open(new, "wb").write(struct.pack("<8sII", b"WW2DEEP1", SIDE, len(c)) + c)
print(n, "km2 of sea added,", len(c), "bytes")

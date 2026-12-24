#!/usr/bin/env python3
"""Where net.cpp must not look for a river's width: drained.py N/res N/drained.bin [CHART]

Every 250 m square of the map that lies under a reservoir drained by reservoirs.py, as sorted u32: row from the south * 32768 + column."""
import json, sys
import numpy as np
from osgeo import gdal
import build
gdal.UseExceptions()
if len(sys.argv) > 3:                             # a further chart: its name
    import chart
    chart.use(sys.argv[3])
SIDE, CELL = 32768, 250.0
found = []
for q in json.load(open(sys.argv[1] + "/list.json")):
    d = gdal.Open(f"{sys.argv[1]}/{q['id']}.tif")
    row, col = np.nonzero(d.GetRasterBand(2).ReadAsArray() > 0)
    g = d.GetGeoTransform()
    x, y = g[0] + (col + 0.5) * g[1], g[3] + (row + 0.5) * g[5]
    found.append(np.unique(np.floor((y - build.Y0) / CELL).astype(np.int64) * SIDE + np.floor((x - build.X0) / CELL).astype(np.int64)))
all_ = np.unique(np.concatenate(found))
all_.astype("<u4").tofile(sys.argv[2])
print(len(all_), "squares,", round(len(all_) * CELL * CELL / 1e6), "km2")

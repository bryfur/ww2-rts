#!/usr/bin/env python3
"""Peatland as one raster of 250 m cells on the map's projection: peat.py --src SRC --out peat.tif
From PEATMAP (Xu et al. 2018, University of Leeds, CC BY 4.0)."""
import argparse, zipfile
from osgeo import gdal, ogr, osr
import build
p = argparse.ArgumentParser()
p.add_argument("--src", required=True)
p.add_argument("--out", required=True)
a = p.parse_args()
z = a.src + "/history/peat_europe.zip"
N = 32768
ds = gdal.GetDriverByName("GTiff").Create(a.out, N, N, 1, gdal.GDT_Byte, ["COMPRESS=DEFLATE", "TILED=YES"])
r = build.ROOT / N
ds.SetGeoTransform((build.X0, r, 0, build.Y0 + build.ROOT, 0, -r))
ds.SetProjection(build.WKT)
srs = ds.GetSpatialRef()
srs.SetAxisMappingStrategy(osr.OAMS_TRADITIONAL_GIS_ORDER)
for name in zipfile.ZipFile(z).namelist():
    if not name.endswith(".shp"):
        continue
    v = ogr.Open(f"/vsizip/{z}/{name}")
    lay = v.GetLayer()
    s = lay.GetSpatialRef()
    s.SetAxisMappingStrategy(osr.OAMS_TRADITIONAL_GIS_ORDER)
    tr = osr.CoordinateTransformation(s, srs)
    mem = ogr.GetDriverByName("MEM").CreateDataSource("m")
    ml = mem.CreateLayer("m", srs, ogr.wkbUnknown)
    n = 0
    for f in lay:
        g = f.GetGeometryRef()
        for part in ([g.GetGeometryRef(i) for i in range(g.GetGeometryCount())] if g.GetGeometryType() in (ogr.wkbMultiPolygon, ogr.wkbMultiPolygon25D) else [g]):
            q = part.Clone()
            x0, x1, y0, y1 = q.GetEnvelope()
            if x1 - x0 > 3e6:
                continue
            try:
                q.Transform(tr)
            except RuntimeError:                    # beyond the map
                continue
            o = ogr.Feature(ml.GetLayerDefn())
            o.SetGeometry(q)
            ml.CreateFeature(o)
            n += 1
    gdal.RasterizeLayer(ds, [1], ml, burn_values=[1])
    print(name, n, "areas", flush=True)
print("peat: %.0f km2" % (ds.ReadAsArray().sum() * r * r / 1e6))

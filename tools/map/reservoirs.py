#!/usr/bin/env python3
"""Reservoirs filled after 1 September 1939, turned back into valleys: reservoirs.py --src SRC --out DIR [--only NAME]

From the Global Dam Watch database 1.0 (Lehner et al. 2024, CC BY 4.0): every reservoir made by a dam finished after 1939,
leaving out natural lakes that a dam only raised. For each one a small GeoTIFF: band 1 the height of the ground as it may
have been, band 2 what grew there (cover class + 1; 0 = leave alone). build.py lays them over the modern data.

The shape of the drowned valley is an estimate: a floor falling from the head of the lake to the river below the dam, and
sides rising from it to the present shore."""
import argparse, json, math, os, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from osgeo import gdal, ogr
from scipy import ndimage as nd
from shapely import wkb
from shapely.ops import transform
from pyproj import Transformer
import build
from build import WATER, TREE, SHRUB, GRASS, CROP, BUILT, BARE, WETLAND
FWD = Transformer.from_crs(4326, build.PROJ, always_xy=True)
NODATA = -9999.0
# Years the database lacks or has wrong. Filling dates: general knowledge, one source each in docs/map.md.
YEARS = {"Rybinsk": 1941, "Uglich": 1940, "Cheboksary": 1981, "Nizhne-Kamskaya": 1979, "Kanev": 1976, "Ivankovo": 1937, "Dniepr": 1932}


def wanted(src):
    v = ogr.Open(f"/vsizip/{src}/history/gdw.zip/GDW_v1_0_shp/GDW_reservoirs_v1_0.shp")
    lay = v.GetLayer()
    lay.SetSpatialFilterRect(-25, 34, 60, 72)
    out, unknown = [], 0
    for f in lay:
        year, before, dam = f["YEAR_DAM"] or -99, f["PRE_YEAR"] or -99, f["DAM_NAME"] or ""
        year = YEARS.get(dam, year)
        if f["LAKE_CTRL"] in ("Yes", "Maybe") or f["AREA_POLY"] < 0.15 or 0 < before <= 1939 or 0 < year <= 1939:
            continue
        if year <= 0:
            # No year: of the dated reservoirs in this part of the world 93 % are later than 1939. In Britain and
            # Germany, where many are older, they stay.
            if f["COUNTRY"] in ("United Kingdom", "Germany", "Ireland") or f["REM_YEAR"] and f["REM_YEAR"] > 0:
                continue
            unknown += 1
        out.append(dict(id=f["GDW_ID"], name=f["RES_NAME"] or dam or "?", dam=dam, year=year, country=f["COUNTRY"], area=f["AREA_POLY"], height=f["DAM_HGT_M"],
                        length=f["DAM_LEN_M"], lon=f["LONG_DAM"], lat=f["LAT_DAM"], geom=bytes(f.GetGeometryRef().ExportToWkb())))
    print(f"{len(out)} reservoirs to drain, {sum(r['area'] for r in out):.0f} km2; {unknown} of them without a year")
    return out


def burn(geoms, box, n, touched=False):
    ds = gdal.GetDriverByName("MEM").Create("", n, n, 1, gdal.GDT_Byte)
    r = (box[2] - box[0]) / n
    ds.SetGeoTransform((box[0], r, 0, box[3], 0, -r))
    ds.SetProjection(build.WKT)
    mem = ogr.GetDriverByName("MEM").CreateDataSource("m")
    ml = mem.CreateLayer("m", ds.GetSpatialRef(), ogr.wkbUnknown)
    for g in geoms:
        o = ogr.Feature(ml.GetLayerDefn())
        o.SetGeometry(ogr.CreateGeometryFromWkb(g.wkb))
        ml.CreateFeature(o)
    gdal.RasterizeLayer(ds, [1], ml, burn_values=[1], options=["ALL_TOUCHED=TRUE"] if touched else [])
    return ds.ReadAsArray()[::-1] > 0


def noise(x, y, cell, seed):
    """Smooth noise 0..1 that depends on the place only."""
    def knot(i, j):
        h = (i.astype(np.int64) * 0x8da6b343 ^ j.astype(np.int64) * 0xd8163841 ^ seed * 0xcb1ab31f) & 0xffffffff
        h ^= h >> 15; h = h * 0x2c1b3c6d & 0xffffffff; h ^= h >> 12; h = h * 0x297a2d39 & 0xffffffff
        return (h ^ h >> 15) / 4294967296.0
    u, v = x / cell, y / cell
    i, j = np.floor(u), np.floor(v)
    u, v = u - i, v - j
    u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    return (knot(i, j) * (1 - u) + knot(i + 1, j) * u) * (1 - v) + (knot(i, j + 1) * (1 - u) + knot(i + 1, j + 1) * u) * v


def geodesic(start, mask):
    """Steps through the mask from the start cells (breadth first, 8 ways), -1 where unreachable."""
    d = np.full(mask.shape, -1, np.int32)
    front, k = start & mask, 0
    eight = np.ones((3, 3), bool)
    d[front] = 0
    while front.any():
        k += 1
        ys, xs = np.nonzero(front)
        a, b, c, e = max(ys.min() - 1, 0), ys.max() + 2, max(xs.min() - 1, 0), xs.max() + 2
        win = np.s_[a:b, c:e]
        grown = nd.binary_dilation(front[win], eight) & mask[win] & (d[win] < 0)
        front = np.zeros_like(front)
        front[win] = grown
        d[front] = k
    return d


def drain(job):
    a, q = job
    path = f"{a.out}/{q['id']}.tif"
    g = transform(FWD.transform, wkb.loads(q["geom"])).buffer(0)
    if g.is_empty:
        return None
    pad = 1200 + 0.1 * math.sqrt(q["area"]) * 1000
    x0, y0, x1, y1 = g.bounds
    side = max(x1 - x0, y1 - y0) + 2 * pad
    r = float(np.clip(side / 2400, 16, 128))
    r = 2.0 ** math.ceil(math.log2(r))
    n = int(side / r) // 2 * 2 + 2
    cx, cy = round((x0 + x1) / 2 / r) * r, round((y0 + y1) / 2 / r) * r
    box = (cx - n / 2 * r, cy - n / 2 * r, cx + n / 2 * r, cy + n / 2 * r)
    deg = build.lonlat_box(*box)
    h = build.warp(build.sources(a.src, "dem90", 1, deg) + (build.sources(a.src, "dem30", 1, deg) if r < 64 else []), box, n, "bilinear", gdal.GDT_Float32, NODATA)
    c = build.warp(build.sources(a.src, "cover", 3, deg), box, n, "mode" if r > 16 else "near", gdal.GDT_Byte, 0)
    if h is None or c is None:
        return None
    c = build.CLASS[c]
    h = np.where(h < -900, 0, h)
    core = burn([g], box, n)
    # The water that belongs to it: what the land cover sees in or close to the outline, joined to it.
    water = (c == WATER) & (nd.distance_transform_edt(~core) * r < np.clip(70 * math.sqrt(q["area"]), 700, 3000))
    lab, k = nd.label(water | core, np.ones((3, 3)))
    lake = np.isin(lab, np.unique(lab[core])) & (lab > 0) & (water | core) if core.any() else core
    lake = nd.binary_closing(lake, iterations=1) | lake
    if lake.sum() < 6:
        return None
    top = float(np.median(h[lake]))
    lake &= h < top + 6                                    # islands and shores inside the outline stay
    dx, dy = FWD.transform(q["lon"], q["lat"])
    Y, X = np.mgrid[0:n, 0:n]
    X, Y = box[0] + (X + 0.5) * r, box[1] + (Y + 0.5) * r
    away = np.hypot(X - dx, Y - dy)
    near = lake & (away < max(400, away[lake].min() + 3 * r))
    # The river below the dam: the lowest ground close by, outside the lake.
    ring = ~lake & (away < max(900, 6 * r, 16 * (q["height"] or 0)) + 0.3 * max(0, q["length"] or 0))
    low = float(np.percentile(h[ring], 1)) if ring.any() else top
    drop = top - low
    if q["height"] and q["height"] > 0:
        drop = min(max(drop, q["height"] * 0.6), q["height"] * 0.95)
    drop = max(drop, 1.5)
    g1 = geodesic(near, lake)
    far = max(1, g1.max())
    along = np.where(g1 >= 0, g1 / far, 0.6)
    shore = nd.distance_transform_edt(lake)
    ridge = lake & (shore >= nd.maximum_filter(shore, 5) - 0.5) & (shore > 1.2)
    if not ridge.any():
        ridge = lake & (shore >= shore.max() - 0.5)
    mid = nd.distance_transform_edt(~ridge)
    across = shore / (shore + mid + 1e-6)
    width = nd.maximum_filter(shore, 9) * r
    flat = np.clip(width / 900, 0, 1)                       # broad valleys have broad floors
    f = np.clip(across * (1.15 + 1.1 * flat), 0, 1)
    f = f * f * (3 - 2 * f)
    floor = drop * (1 - along) ** 0.9 + np.minimum(1.0, drop * 0.05)
    bed = top - floor * f
    bed += (noise(X, Y, 900, 5) - 0.5) * np.minimum(1.6, floor * 0.12) * f + (noise(X, Y, 260, 6) - 0.5) * np.minimum(0.8, floor * 0.08) * f
    out = np.full((n, n), NODATA, np.float32)
    out[lake] = nd.gaussian_filter(np.where(lake, bed, h), 1.0)[lake]
    # The dam itself: ground close to it, higher than a valley side would be, comes down.
    half = max(150.0, (q["length"] or 0) * 0.55 if (q["length"] or 0) > 0 else 250.0)
    dam = ~lake & (away < half * 1.15) & (nd.distance_transform_edt(~lake) * r < max(260, 2.5 * r)) & (h < top + 25)
    most = top - drop + drop * np.clip(away / half, 0, 1) ** 2
    dam &= h > most
    out[dam] = most[dam]
    # What grew there: meadow on the floor, with alders and marsh in patches, and up the sides what grows on the shore now.
    look = c.copy()
    look[(c == WATER) | (c == BUILT) | (c == WETLAND) | lake] = 255
    idx = nd.distance_transform_edt(look == 255, return_distances=False, return_indices=True)
    shoreside = look[tuple(idx)]
    k = np.clip(width / 1500, 0.5, 4)                       # patches as large as the valley allows
    n1 = np.where(k > 1.4, noise(X, Y, 1300, 7), noise(X, Y, 420, 7))
    n2 = np.where(k > 1.4, noise(X, Y, 480, 8), noise(X, Y, 150, 8))
    grow = np.where(f > 0.55 - 0.3 * (n1 - 0.5), GRASS, shoreside)
    grow = np.where((f > 0.5) & (n1 * 0.6 + n2 * 0.4 > 0.63), TREE, grow)
    grow = np.where((f > 0.7) & (flat > 0.6) & (noise(X, Y, 700, 9) > 0.72), WETLAND, grow)
    grow = np.where(grow == 255, GRASS, grow)
    cover = np.where(lake | dam, grow + 1, 0).astype(np.float32)
    d = gdal.GetDriverByName("GTiff").Create(path + ".part", n, n, 2, gdal.GDT_Float32, ["COMPRESS=DEFLATE", "TILED=YES", "PREDICTOR=1"])
    d.SetGeoTransform((box[0], r, 0, box[3], 0, -r))
    d.SetProjection(build.WKT)
    d.GetRasterBand(1).SetNoDataValue(NODATA)
    d.GetRasterBand(1).WriteArray(out[::-1])
    d.GetRasterBand(2).WriteArray(cover[::-1])
    d = None
    os.replace(path + ".part", path)
    return dict(id=q["id"], name=q["name"], dam=q["dam"], year=q["year"], country=q["country"], km2=round(float(lake.sum() * r * r / 1e6), 2), surface=round(top, 1), drop=round(drop, 1), box=box, cell=r)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--jobs", type=int, default=5)
    p.add_argument("--only")
    a = p.parse_args()
    os.makedirs(a.out, exist_ok=True)
    todo = sorted(wanted(a.src), key=lambda q: -q["area"])
    if a.only:
        todo = [q for q in todo if a.only.lower() in (q["name"] + " " + q["dam"]).lower()]
    done = []
    with ProcessPoolExecutor(a.jobs) as ex:
        for i, r in enumerate(ex.map(drain, [(a, q) for q in todo])):
            if r:
                done.append(r)
            if i % 200 == 0:
                print(i, "of", len(todo), flush=True)
    if a.only:
        print(*done, sep="\n")
        return
    json.dump(done, open(a.out + "/list.json", "w"), indent=0)
    print(f"{len(done)} drained, {sum(r['km2'] for r in done):.0f} km2")


if __name__ == "__main__":
    main()

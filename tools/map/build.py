#!/usr/bin/env python3
"""Build the terrain file: heights and land cover for all of Europe as one quadtree (format: src/map/codec.hpp).

    build.py --src DIR --work DIR --out FILE [--leaf 10] [--dem 30] [--jobs 16] [--only x0,y0,x1,y1]

--leaf 8 --dem 90 gives a complete map at 128 m in a few minutes; --leaf 10 --dem 30 is the real one.
Work is done in blocks of 16 x 16 leaf tiles. A finished block is kept, so an interrupted build continues.
"""
import argparse, ctypes, json, math, os, shutil, struct, subprocess, sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed
import numpy as np
from osgeo import gdal, ogr
from pyproj import CRS, Transformer
from scipy import ndimage as nd

gdal.UseExceptions()
ogr.UseExceptions()
gdal.SetConfigOption("GDAL_CACHEMAX", "256")

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT, X0, Y0, CELLS = 8192000.0, -4096000.0, -3686400.0, 256
PROJ = CRS.from_proj4("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m +no_defs")
WKT = PROJ.to_wkt()
SEA = 5000
BLOCK, PAD, MARGIN = 16, 96, 32          # leaf tiles along a block; height samples read and kept around it
WATER, TREE, SHRUB, GRASS, CROP, BUILT, BARE, SNOW, WETLAND, MOSS = range(10)
CLASS = np.zeros(256, np.uint8)
for v, c in {10: TREE, 20: SHRUB, 30: GRASS, 40: CROP, 50: BUILT, 60: BARE, 70: SNOW, 80: WATER, 90: WETLAND,
             95: WETLAND, 100: MOSS}.items():
    CLASS[v] = c

K = None


def kernels():
    global K
    if K is None:
        K = ctypes.CDLL(os.environ["WW2_KERNELS"])
    return K


def ptr(a):
    assert a.flags.c_contiguous
    return ctypes.c_void_p(a.ctypes.data)


def reduce_cover(p, f):
    m = p.shape[0] // 2
    op, of = np.empty((m, m), np.uint8), np.empty((m, m), np.uint8)
    kernels().reduce_cover(ptr(p), ptr(f), p.shape[0], ptr(op), ptr(of))
    return op, of


def reduce_height(h, off, m):
    o = np.empty((m, m), np.uint16)
    kernels().reduce_height(ptr(h), h.shape[0], off, ptr(o), m)
    return o


def lonlat_box(x0, y0, x1, y1):
    """Degrees covered by a square on the map, from points along its edge."""
    t = np.linspace(0, 1, 33)
    xs = np.concatenate([x0 + (x1 - x0) * t, x0 + (x1 - x0) * t, np.full(33, x0), np.full(33, x1)])
    ys = np.concatenate([np.full(33, y0), np.full(33, y1), y0 + (y1 - y0) * t, y0 + (y1 - y0) * t])
    lon, lat = Transformer.from_crs(PROJ, 4326, always_xy=True).transform(xs, ys)
    return lon.min(), lat.min(), lon.max(), lat.max()


def sources(src, kind, step, box):
    w, s, e, n = box
    out = []
    for la in range(math.floor(s / step) * step, math.ceil(n), step):
        for lo in range(math.floor(w / step) * step, math.ceil(e), step):
            ew = f"{'E' if lo >= 0 else 'W'}{abs(lo):03d}"
            f = f"{src}/{kind}/{ew}N{la:02d}.tif" if kind != "cover" else f"{src}/cover/N{la:02d}{ew}.tif"
            if os.path.exists(f):
                out.append(f)
    return out


def warp(files, box, n, how, typ, nodata):
    if not files:
        return None
    ds = gdal.Warp("", files, format="MEM", dstSRS=WKT, outputBounds=box, width=n, height=n, resampleAlg=how,
                   outputType=typ, dstNodata=nodata, multithread=False, errorThreshold=0,
                   # GDAL otherwise picks the filter's width from each block's own window, and neighbours disagree.
                   warpOptions=["XSCALE=1", "YSCALE=1"])
    return ds.ReadAsArray()[::-1].copy()          # row 0 is the south edge


def flood_1939(src, box, n):
    """Land that was still water in 1939 (the Flevoland polders), as a mask."""
    f = src + "/corrections.geojson"
    if not os.path.exists(f):
        return None
    v = ogr.Open(f)
    lay = v.GetLayer()
    w, s, e, no = lonlat_box(*box)
    lay.SetSpatialFilterRect(w, s, e, no)
    if not lay.GetFeatureCount():
        return None
    tr = Transformer.from_crs(4326, PROJ, always_xy=True)
    ds = gdal.GetDriverByName("MEM").Create("", n, n, 1, gdal.GDT_Byte)
    r = (box[2] - box[0]) / n
    ds.SetGeoTransform((box[0], r, 0, box[3], 0, -r))
    ds.SetProjection(WKT)
    mem = ogr.GetDriverByName("MEM").CreateDataSource("m")
    ml = mem.CreateLayer("m", ds.GetSpatialRef(), ogr.wkbUnknown)
    from shapely import wkb
    from shapely.ops import transform
    for ft in lay:
        g = transform(tr.transform, wkb.loads(bytes(ft.GetGeometryRef().ExportToWkb())))
        o = ogr.Feature(ml.GetLayerDefn())
        o.SetGeometry(ogr.CreateGeometryFromWkb(g.wkb))
        ml.CreateFeature(o)
    gdal.RasterizeLayer(ds, [1], ml, burn_values=[1])
    return ds.ReadAsArray()[::-1] > 0


def box_mean(a, n):
    return nd.uniform_filter(a, n, mode="nearest")


def bare_ground(h, tree, built):
    """The elevation data shows treetops and roofs. Estimate how high they stand, locally, and take it off.

    Within about 1 km, height is regressed on tree (or building) fraction after removing the broad relief: at a
    forest edge the step in height is the canopy. Where there is no edge to measure, a typical value is used."""
    for frac, typical, top in ((tree, 11.0, 26.0), (built, 3.0, 12.0)):
        if frac.max() <= 0:
            continue
        hh, ff = h - box_mean(h, 15), frac - box_mean(frac, 15)
        cov, var, rough = box_mean(hh * ff, 41), box_mean(ff * ff, 41), box_mean(hh * hh, 41)
        lam = 0.004 + 0.0008 * rough
        k = np.clip((cov + lam * typical) / (var + lam), 0, top)
        h = h - box_mean(k, 21) * frac
    # Smooth away sensor noise on flat ground; leave hills alone.
    s = nd.gaussian_filter(h, 1.3, mode="nearest")
    relief = np.sqrt(np.maximum(box_mean((h - box_mean(h, 7)) ** 2, 7), 0))
    w = np.exp(-(relief / 5.0) ** 2)
    return h + (s - h) * w


def corner_mean(m):
    """Mean of a cell-centred mask (two cells per height sample) at the height samples."""
    c = m.reshape(m.shape[0] // 2, 2, -1, 2).mean((1, 3), dtype=np.float32)
    c = np.pad(c, ((1, 1), (1, 1)), mode="edge")
    return (c[:-1, :-1] + c[1:, :-1] + c[:-1, 1:] + c[1:, 1:]) * 0.25


def block(a, bx, by):
    done = f"{a.work}/{bx}_{by}.done"
    if os.path.exists(done):
        return json.load(open(done))
    data, index = f"{a.work}/{bx}_{by}.data", f"{a.work}/{bx}_{by}.index"
    for f in (data, index):
        open(f, "wb").close()
    size = ROOT / (1 << a.leaf)
    r = size / CELLS
    x0, y0 = X0 + bx * BLOCK * size, Y0 + by * BLOCK * size
    n = BLOCK * CELLS
    lo, hi = -(PAD + 0.5) * r, (n + PAD + 0.5) * r
    hbox = (x0 + lo, y0 + lo, x0 + hi, y0 + hi)
    cbox = (x0 - PAD * r, y0 - PAD * r, x0 + (n + PAD) * r, y0 + (n + PAD) * r)
    deg = lonlat_box(*hbox)
    result = {"tiles": 0, "bytes": 0, "top": False}
    files = sources(a.src, "dem90", 1, deg) + (sources(a.src, "dem30", 1, deg) if a.dem == 30 else [])
    hn, cn = n + 1 + 2 * PAD, 2 * (n + 2 * PAD)
    h = warp(files, hbox, hn, "bilinear", gdal.GDT_Float32, -9999)
    if h is not None:
        c = warp(sources(a.src, "cover", 3, deg), cbox, cn, "near", gdal.GDT_Byte, 0)
        c = CLASS[c] if c is not None else np.zeros((cn, cn), np.uint8)
        h = np.where(h < -900, 0, h).astype(np.float32)
        wet = flood_1939(a.src, cbox, cn)
        if wet is not None:
            c[wet] = WATER
            h[corner_mean(wet) > 0.4] = 0
        water = corner_mean(c == WATER)
        h = bare_ground(h, corner_mean(c == TREE), corner_mean(c == BUILT))
        h[(water > 0.5) & (np.abs(h) < 1.5)] = 0                       # the sea is flat and at zero
        h[(water < 0.5) & (np.abs(h) < 0.3)] = 0.3                     # and the shore stands above it
        k = PAD - MARGIN
        h = np.ascontiguousarray(np.clip(np.rint((h[k:-k, k:-k] + 500) * 10), 0, 65535).astype(np.uint16))
        c = np.ascontiguousarray(c[2 * k:-2 * k, 2 * k:-2 * k])
        c, f = c | c << 4, np.zeros_like(c)
        hm, cm, tiles = MARGIN, 2 * MARGIN, BLOCK
        for level in range(a.leaf, a.leaf - 5, -1):
            if level < a.leaf:
                keep = (hm - 1) // 2
                h = reduce_height(h, hm - 2 * keep, tiles * CELLS + 1 + 2 * keep)
                hm = keep
                if level == a.leaf - 1:                                 # leaf cover is twice as fine as heights
                    c, f = reduce_cover(c, f)
                    cm //= 2
                c, f = reduce_cover(c, f)
                cm //= 2
            w = kernels().write_tiles(data.encode(), index.encode(), level, bx * tiles, by * tiles, tiles,
                                      ptr(h), h.shape[0], hm, ptr(c), ptr(f), c.shape[0], cm, a.zstd)
            if w < 0:
                raise IOError("write failed: " + data)
            result["tiles"] += w
            tiles //= 2
        np.savez(f"{a.work}/{bx}_{by}.npz", h=h[hm:hm + CELLS + 1, hm:hm + CELLS + 1],
                 c=c[cm:-cm, cm:-cm], f=f[cm:-cm, cm:-cm])
        result["top"] = True
        result["bytes"] = os.path.getsize(data)
    with open(done + ".part", "w") as o:
        json.dump(result, o)
    os.replace(done + ".part", done)
    return result


def top_levels(a, blocks):
    """Everything above the blocks, from their coarsest level laid side by side."""
    level = a.leaf - 4
    n = CELLS << level
    m = 4
    h = np.full((n + 1 + 2 * m, n + 1 + 2 * m), SEA, np.uint16)
    c, f = np.zeros((n + 2 * m,) * 2, np.uint8), np.zeros((n + 2 * m,) * 2, np.uint8)
    for bx, by in blocks:
        z = np.load(f"{a.work}/{bx}_{by}.npz")
        y, x = m + by * CELLS, m + bx * CELLS
        h[y:y + CELLS + 1, x:x + CELLS + 1] = z["h"]
        c[y:y + CELLS, x:x + CELLS], f[y:y + CELLS, x:x + CELLS] = z["c"], z["f"]
    data, index = f"{a.work}/top.data", f"{a.work}/top.index"
    for p in (data, index):
        open(p, "wb").close()
    while level > 0:
        level -= 1
        n //= 2
        # Padding by m puts the old margin at 2 m, so the halved grid has a margin of m again.
        h = reduce_height(np.pad(h, m + 1, constant_values=SEA), 1, n + 1 + 2 * m)
        c, f = reduce_cover(np.pad(c, m), np.pad(f, m))
        w = kernels().write_tiles(data.encode(), index.encode(), level, 0, 0, 1 << level, ptr(h), h.shape[0], m,
                                  ptr(c), ptr(f), c.shape[0], m, a.zstd)
        assert w >= 0


def assemble(a, names):
    entry = np.dtype([("key", "<u8"), ("offset", "<u8"), ("rest", "V16")])
    parts, at = [], 32
    with open(a.out + ".part", "wb") as o:
        o.write(b"\0" * 32)
        for n in names:
            e = np.fromfile(f"{a.work}/{n}.index", entry)
            e["offset"] += at
            parts.append(e)
            with open(f"{a.work}/{n}.data", "rb") as d:
                shutil.copyfileobj(d, o, 1 << 24)
            at = o.tell()
        e = np.sort(np.concatenate(parts), order="key")
        assert len(np.unique(e["key"])) == len(e)
        e.tofile(o)
        o.seek(0)
        o.write(struct.pack("<8sIIQQ", b"WW2MAP1\0", a.leaf, len(e), at, 0))
    os.replace(a.out + ".part", a.out)
    print(f"{a.out}: {len(e)} tiles, {os.path.getsize(a.out)/1e9:.2f} GB")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True)
    p.add_argument("--work", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--leaf", type=int, default=10)
    p.add_argument("--dem", type=int, default=30)
    p.add_argument("--jobs", type=int, default=16)
    p.add_argument("--zstd", type=int, default=12)
    p.add_argument("--only", help="blocks x0,y0,x1,y1 (inclusive), for a test")
    a = p.parse_args()
    os.makedirs(a.work, exist_ok=True)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    lib = a.work + "/kernels.so"
    subprocess.check_call(["g++", "-std=c++20", "-O3", "-march=native", "-shared", "-fPIC", "-o", lib,
                           HERE + "/kernels.cpp", "-lzstd"])
    os.environ["WW2_KERNELS"] = lib
    # Blocks that touch the map's extent (25 W - 60 E, 34 - 72 N).
    side = ROOT / (1 << a.leaf) * BLOCK
    back = Transformer.from_crs(PROJ, 4326, always_xy=True)
    todo = []
    for by in range(1 << (a.leaf - 4)):
        for bx in range(1 << (a.leaf - 4)):
            t = np.linspace(0, 1, 9)
            gx, gy = np.meshgrid(X0 + (bx + t) * side, Y0 + (by + t) * side)
            lon, lat = back.transform(gx, gy)
            if ((lon > -25) & (lon < 60) & (lat > 34) & (lat < 72)).any():
                todo.append((bx, by))
    if a.only:
        x0, y0, x1, y1 = map(int, a.only.split(","))
        todo = [b for b in todo if x0 <= b[0] <= x1 and y0 <= b[1] <= y1]
    t0, tiles, size, tops, n = time.time(), 0, 0, [], 0
    with ProcessPoolExecutor(a.jobs) as ex:
        jobs = {ex.submit(block, a, *b): b for b in todo}
        for j in as_completed(jobs):
            r = j.result()
            n += 1
            tiles, size = tiles + r["tiles"], size + r["bytes"]
            if r["top"]:
                tops.append(jobs[j])
            if n % 20 == 0 or n == len(todo):
                print(f"{n}/{len(todo)} blocks, {tiles} tiles, {size/1e9:.2f} GB, {time.time()-t0:.0f} s", flush=True)
    top_levels(a, tops)
    assemble(a, ["top"] + [f"{x}_{y}" for x, y in sorted(tops, key=lambda b: (b[1], b[0]))])


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Build the terrain file: heights and land cover for all of Europe as one quadtree (format: src/map/codec.hpp).

    build.py --src DIR --work DIR --out FILE [--leaf 10] [--dem 30] [--jobs 16] [--only x0,y0,x1,y1]

--leaf 8 --dem 90 gives a complete map at 128 m in a few minutes; --leaf 10 --dem 30 is the real one.
Work is done in blocks of 128 km, 16 x 16 leaf tiles of level 10. A finished block is kept, so an interrupted build continues.

Another part of the same plane, in a file of its own: --window W,S,E,N --leaf 9 --dem 90 --beside europe.map. Blocks that file has are left out, and the
levels above the blocks are made of both, so the new file's go before the old one's (World::find).
Then, since the blocks of europe.map that reach over its southern edge had no sources there: --leaf 10 --dem 30 --hist N --edge --beside europe.map --join south.map
builds just those anew, with a --src that holds both parts, and puts them into the file.
"""
import argparse, ctypes, json, math, os, shutil, struct, subprocess, sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed
import numpy as np
from osgeo import gdal, ogr, osr
from pyproj import CRS, Transformer
from scipy import ndimage as nd

gdal.UseExceptions()
ogr.UseExceptions()
osr.UseExceptions()
gdal.SetConfigOption("GDAL_CACHEMAX", "256")

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT, X0, Y0, CELLS = 8192000.0, -4096000.0, -3686400.0, 256
PROJ = CRS.from_proj4("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m +no_defs")
WKT = PROJ.to_wkt()
SEA = 5000
PAD, MARGIN = 96, 32                     # leaf tiles along a block; height samples read and kept around it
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


SAME = ["XSCALE=1", "YSCALE=1"]
COVER_ERROR = 0                          # cells: chart.py allows a twentieth, which makes the projection of cover ten times faster


def warp(files, box, n, how, typ, nodata, overview="AUTO"):
    if not files:
        return None
    # The projection exact, and the filter's width fixed: GDAL would choose both from each block's own window, and
    # neighbouring blocks would disagree along their edge.
    ds = gdal.Warp("", files, format="MEM", dstSRS=WKT, outputBounds=box, width=n, height=n, resampleAlg=how, outputType=typ,
                   dstNodata=nodata, multithread=False, errorThreshold=0 if typ == gdal.GDT_Float32 else COVER_ERROR, warpOptions=SAME, overviewLevel=overview)
    return ds.ReadAsArray()[::-1].copy()          # row 0 is the south edge


THEN = 1939                              # the year of the land use the map is taken back to; chart.py has another
CLEARED = ([8, 14], [30, 85])            # by longitude: how much of the loose trees on ploughland is later growth, per cent
BACK_GRASS, BACK_WOODS = 1.0, 0.35       # how much meadow and wood count for what comes where houses go
HIST = 8                                 # the grids of land-use history are this many times coarser than the cover


def town_radius(people, per_hectare_least, per_hectare_most):
    """How far a town of so many people reached, as a circle. Densities are our estimate (people to the hectare)."""
    d = np.clip(per_hectare_least + 25 * np.log10(np.maximum(people, 1000) / 1000), per_hectare_least, per_hectare_most)
    return np.maximum(330.0, np.sqrt(people / d * 1e4 / np.pi) * 1.08)


def places(hist):
    """Towns (x, y, reach in 1939) and the middles of all smaller places, in map metres."""
    global PLACES
    if PLACES is None:
        rows = [l.split("\t") for l in open(hist + "/towns39.tsv")][1:]
        t = np.array([[float(v) for v in l[:3]] for l in rows])
        t = t[t[:, 2] > 0]                                                          # 0: founded after the war
        v = np.load(hist + "/villages.npy").astype(float)
        fwd = Transformer.from_crs(4326, PROJ, always_xy=True)
        tx, ty = fwd.transform(t[:, 0], t[:, 1])
        vx, vy = fwd.transform(v[:, 0], v[:, 1])
        PLACES = np.stack([tx, ty, town_radius(t[:, 2], 20.0, 110.0)], 1), np.stack([vx, vy], 1)
    return PLACES


PLACES = None


def history(a, c, box, tally):
    """Take the modern cover back towards 1939: smaller towns, less forest or more by region, undrained peat."""
    n = c.shape[0]
    m = n // HIST
    assert m * HIST == n
    r = (box[2] - box[0]) / n
    R = r * HIST
    h = a.src + "/history/"
    then, now = (warp([h + f"hilda{y}.tif"], box, m, "near", gdal.GDT_Byte, 99) // 10 if os.path.exists(h + f"hilda{y}.tif") else np.zeros((m, m), np.uint8) for y in (THEN, 2019))
    for g in (then, now):
        g[(g == 7) | (g == 9)] = 0
    built = warp([h + "GHS_BUILT_S_E1975_GLOBE_R2023A_54009_100_V1_0.tif"], box, m, "bilinear", gdal.GDT_Float32, -1)
    built = np.clip(np.nan_to_num(built) / 100, 0, 100).astype(np.uint8)            # m2 built in 100 x 100 m
    towns, villages = places(a.hist)
    X, Y = box[0] + (np.arange(m) + 0.5) * R, box[1] + (np.arange(m) + 0.5) * R
    ratio, core = np.full((m, m), 3.98, np.float32), np.zeros((m, m), np.uint8)
    sel = towns[(towns[:, 0] > box[0] - 60e3) & (towns[:, 0] < box[2] + 60e3) & (towns[:, 1] > box[1] - 60e3) & (towns[:, 1] < box[3] + 60e3)]

    def window(x, y, reach):
        i0, i1 = np.searchsorted(X, [x - reach, x + reach])
        j0, j1 = np.searchsorted(Y, [y - reach, y + reach])
        return np.s_[j0:j1, i0:i1], np.hypot(X[None, i0:i1] - x, Y[j0:j1, None] - y)
    for x, y, reach in sel:
        w, d = window(x, y, 4 * reach)
        if d.size:
            np.minimum(ratio[w], d / reach, out=ratio[w])
            w, d = window(x, y, 380)
            core[w] |= d < 380
    for x, y in villages[(villages[:, 0] > box[0]) & (villages[:, 0] < box[2]) & (villages[:, 1] > box[1]) & (villages[:, 1] < box[3])]:
        w, d = window(x, y, 260)
        core[w] |= d < 260
    peat = warp([a.hist + "/peat.tif"], box, m, "near", gdal.GDT_Byte, 255) == 1 if os.path.exists(a.hist + "/peat.tif") else np.zeros((m, m), bool)
    east = Transformer.from_crs(PROJ, 4326, always_xy=True).transform(*np.meshgrid(X[::8], Y[::8]))
    east = np.repeat(np.repeat((east[0] > 21) & (east[1] > 49.5) & (east[1] < 61), 8, 0), 8, 1)[:m, :m]
    peat = np.where(peat, np.where(east, 2, 1), 0).astype(np.uint8)
    # Loose trees and rough grass on what was ploughland: mostly later growth in the east, where strips were given up after
    # the war; in the west, copses and hedges are old. Our estimate: 85 % east of 14 E, 30 % west of 8 E.
    lon = Transformer.from_crs(PROJ, 4326, always_xy=True).transform(*np.meshgrid(X[::8], Y[::8]))[0]
    cleared = np.repeat(np.repeat(np.interp(lon, *CLEARED), 8, 0), 8, 1)[:m, :m].astype(np.uint8)
    keep = np.zeros((m, m), np.uint8)
    for l in open(HERE + "/../../data/map/keep_woods.tsv"):
        if l[0] in "#l":
            continue
        lo, la, km = map(float, l.split("\t")[:3])
        x, y = Transformer.from_crs(4326, PROJ, always_xy=True).transform(lo, la)
        w, d = window(x, y, km * 1000)
        keep[w] |= d < km * 1000
    # What to put where houses go: whatever of crop, grass and wood is most common within a few kilometres, by patches.
    small = c[HIST // 2::HIST, HIST // 2::HIST]
    share = np.stack([box_mean((small == k).astype(np.float32), 21) for k in (CROP, GRASS, TREE)])
    share[1] *= BACK_GRASS
    share[2] *= BACK_WOODS
    back = np.array([CROP, GRASS, TREE], np.uint8)[share.argmax(0)]
    c = np.ascontiguousarray(c)
    f = kernels().history
    f.argtypes = [ctypes.c_void_p, ctypes.c_int] + [ctypes.c_double] * 3 + [ctypes.c_int] + [ctypes.c_void_p] * 10
    grids = [np.ascontiguousarray(g) for g in (then.astype(np.uint8), now.astype(np.uint8), np.minimum(ratio * 64, 255).astype(np.uint8), core, built, peat, back, cleared, keep)]
    f(ptr(c), n, box[0], box[1], r, HIST, *(ptr(g) for g in grids), ptr(tally))
    return c


def smooth(x, y, cell, seed):
    """Smooth noise 0..1 that depends on the place only."""
    def knot(i, j):
        h = (i * 0x8da6b343 ^ j * 0xd8163841 ^ seed * 0xcb1ab31f) & 0xffffffff
        h ^= h >> 15; h = h * 0x2c1b3c6d & 0xffffffff; h ^= h >> 12; h = h * 0x297a2d39 & 0xffffffff
        return ((h ^ h >> 15) / 4294967296.0).astype(np.float32)
    u, v = x / cell, y / cell
    i, j = np.floor(u).astype(np.int64), np.floor(v).astype(np.int64)
    u, v = (u - i).astype(np.float32), (v - j).astype(np.float32)
    u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    return (knot(i, j) * (1 - u) + knot(i + 1, j) * u) * (1 - v) + (knot(i, j + 1) * (1 - u) + knot(i + 1, j + 1) * u) * v


def drained(a, hbox, hn, cbox, cn):
    """Valleys under later reservoirs (reservoirs.py): heights at the samples and cover + 1 at the cells, where there are any."""
    global DRAINED
    if DRAINED is None:
        DRAINED = json.load(open(a.hist + "/res/list.json")) + json.load(open(a.hist + "/res/mines.json"))
    near = [q for q in DRAINED if q["box"][0] < hbox[2] and q["box"][2] > hbox[0] and q["box"][1] < hbox[3] and q["box"][3] > hbox[1]]
    if not near:
        return None, None
    h, c = np.full((hn, hn), -9999, np.float32), np.zeros((cn, cn), np.uint8)
    for q in near:                                          # one by one: they have cells of different sizes and may overlap
        f = f"{a.hist}/res/{q['id']}.tif"

        def band(k, box, n, how, typ, nodata):
            """The part of the grid this one covers: (rows and columns, values)."""
            r = (box[2] - box[0]) / n
            i0, i1 = (int(np.clip(math.floor((q["box"][k] - box[0]) / r) + d, 0, n)) for k, d in ((0, -2), (2, 3)))
            j0, j1 = (int(np.clip(math.floor((q["box"][k] - box[1]) / r) + d, 0, n)) for k, d in ((1, -2), (3, 3)))
            if i1 <= i0 or j1 <= j0:
                return np.s_[0:0, 0:0], np.zeros((0, 0))
            v = gdal.Translate("", f, format="VRT", bandList=[k])
            part = (box[0] + i0 * r, box[1] + j0 * r, box[0] + i1 * r, box[1] + j1 * r)
            return np.s_[j0:j1, i0:i1], gdal.Warp("", v, format="MEM", dstSRS=WKT, outputBounds=part, width=i1 - i0, height=j1 - j0, resampleAlg=how, outputType=typ, dstNodata=nodata,
                                                  multithread=False, errorThreshold=0, warpOptions=SAME).ReadAsArray()[::-1]
        w, g = band(1, hbox, hn, "bilinear", gdal.GDT_Float32, -9999)
        h[w] = np.where(g > -9000, g, h[w])
        w, g = band(2, cbox, cn, "near", gdal.GDT_Byte, 255)
        c[w] = np.where((g > 0) & (g < 255), g, c[w])
    f = kernels().jitter
    f.argtypes = [ctypes.c_void_p, ctypes.c_int] + [ctypes.c_double] * 3
    f(ptr(c), cn, cbox[0], cbox[1], (cbox[2] - cbox[0]) / cn)
    return h, c


DRAINED = None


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
    BLOCK, LEVELS = 1 << (a.leaf - 6), a.leaf - 5           # leaf tiles along a block, and levels from them to the block itself, which is a tile of level 6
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
        h = bare_ground(h, corner_mean(c == TREE), corner_mean(c == BUILT))
        if a.hist:
            tally = np.zeros(256, np.int64)
            c = history(a, c, cbox, tally)
            result["changed_km2"] = {f"{i // 16}>{i % 16}": round(float(tally[i]) * (r / 2) ** 2 / 1e6, 1) for i in np.nonzero(tally)[0]}
            bed, grow = drained(a, hbox, hn, cbox, cn)
            if bed is not None:
                h = np.where(bed > -9000, bed, h)
                left = (c == WATER) & (grow == 0) & nd.binary_dilation(grow > 0, iterations=3)       # a rim of water where the outlines differ
                c = np.where(grow > 0, grow - 1, np.where(left, GRASS, c)).astype(np.uint8)
        water = corner_mean(c == WATER)
        h[(water > 0.5) & (np.abs(h) < 1.5)] = 0                       # the sea is flat and at zero
        h[(water < 0.5) & (np.abs(h) < 0.3)] = 0.3                     # and the shore stands above it
        k = PAD - MARGIN
        h = np.ascontiguousarray(np.clip(np.rint((h[k:-k, k:-k] + 500) * 10), 0, 65535).astype(np.uint16))
        c = np.ascontiguousarray(c[2 * k:-2 * k, 2 * k:-2 * k])
        c, f = c | c << 4, np.zeros_like(c)
        hm, cm, tiles = MARGIN, 2 * MARGIN, BLOCK
        for level in range(a.leaf, a.leaf - LEVELS, -1):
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
    level = 6
    n = CELLS << level
    m = 4
    h = np.full((n + 1 + 2 * m, n + 1 + 2 * m), SEA, np.uint16)
    c, f = np.zeros((n + 2 * m,) * 2, np.uint8), np.zeros((n + 2 * m,) * 2, np.uint8)
    for bx, by in blocks:
        z = np.load(f"{a.work}/{bx}_{by}.npz")
        y, x = m + by * CELLS, m + bx * CELLS
        h[y:y + CELLS + 1, x:x + CELLS + 1] = z["h"]
        c[y:y + CELLS, x:x + CELLS], f[y:y + CELLS, x:x + CELLS] = z["c"], z["f"]
    for path in filter(None, (a.beside, a.join)):
        e, d = entries(path), open(path, "rb")
        for t in e[e["key"] >> 48 == level]:
            bx, by = int(t["key"] & 0xffffff), int(t["key"] >> 24 & 0xffffff)
            if (bx, by) in blocks:
                continue
            d.seek(int(t["offset"]))
            raw = d.read(int(t["hsize"]) + int(t["csize"]))
            H, C = np.empty((CELLS + 3, CELLS + 3), np.uint16), np.empty((2, CELLS + 2, CELLS + 2), np.uint8)
            assert int(t["n"]) == CELLS + 2 and kernels().read_tile(raw, int(t["hsize"]), int(t["csize"]), ptr(H), ptr(C)) == 0
            y, x = m + by * CELLS, m + bx * CELLS
            h[y:y + CELLS + 1, x:x + CELLS + 1] = H[1:-1, 1:-1]
            c[y:y + CELLS, x:x + CELLS], f[y:y + CELLS, x:x + CELLS] = C[0, 1:-1, 1:-1], C[1, 1:-1, 1:-1]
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


def entries(path):
    """The index of a map file."""
    with open(path, "rb") as f:
        _, _, n, at, _ = struct.unpack("<8sIIQQ", f.read(32))
        f.seek(at)
        return np.frombuffer(f.read(n * 32), np.dtype([("key", "<u8"), ("offset", "<u8"), ("hsize", "<u4"), ("csize", "<u4"), ("lo", "<u2"), ("hi", "<u2"), ("n", "<u2"), ("pad", "<u2")]))


def assemble(a, names):
    entry = np.dtype([("key", "<u8"), ("offset", "<u8"), ("rest", "V16")])
    parts, at, leaf = [], 32, a.leaf
    with open(a.out + ".part", "wb") as o:
        o.write(b"\0" * 32)
        if a.join:                                          # what stands in that file, but for the levels above the blocks, which are made anew
            old = entries(a.join)
            leaf = struct.unpack("<8sI", open(a.join, "rb").read(12))[1]
            o.seek(0)                                       # its head too: the offsets are those of the whole file
            with open(a.join, "rb") as d:
                shutil.copyfileobj(d, o, 1 << 24)           # the offsets stay; its old index lies unused in the middle
            made = {(int(n.split("_")[0]), int(n.split("_")[1])) for n in names if n != "top"}
            up = (old["key"] >> 48).astype(int)
            bx, by = (old["key"] & 0xffffff).astype(int) >> np.maximum(up - 6, 0), (old["key"] >> 24 & 0xffffff).astype(int) >> np.maximum(up - 6, 0)
            keep = (up >= 6) & np.array([(x, y) not in made for x, y in zip(bx, by)])
            parts.append(np.frombuffer(old[keep].tobytes(), entry))
            o.seek(0)
            o.write(b"\0" * 32)
            o.seek(0, 2)
            at = o.tell()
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
        o.write(struct.pack("<8sIIQQ", b"WW2MAP1\0", leaf, len(e), at, 0))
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
    p.add_argument("--hist", help="folder made by towns.py and reservoirs.py; without it the map stays modern")
    p.add_argument("--only", help="blocks x0,y0,x1,y1 (inclusive), for a test")
    p.add_argument("--window", default="-25,34,60,72", help="west,south,east,north")
    p.add_argument("--beside", help="a map file whose blocks are left out")
    p.add_argument("--edge", action="store_true", help="only the blocks of --beside that reach over 34 N")
    p.add_argument("--join", help="a file made with --beside, to put these blocks into")
    a = p.parse_args()
    west, south, east, north = map(float, a.window.split(","))
    there = {(int(k & 0xffffff), int(k >> 24 & 0xffffff)) for k in entries(a.beside)["key"] if k >> 48 == 6} if a.beside else set()
    os.makedirs(a.work, exist_ok=True)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    lib = a.work + "/kernels.so"
    subprocess.check_call(["g++", "-std=c++20", "-O3", "-march=native", "-shared", "-fPIC", "-o", lib,
                           HERE + "/kernels.cpp", "-lzstd"])
    os.environ["WW2_KERNELS"] = lib
    # Blocks that touch the map's extent.
    side = ROOT / 64
    back = Transformer.from_crs(PROJ, 4326, always_xy=True)
    todo = []
    for by in range(64):
        for bx in range(64):
            t = np.linspace(0, 1, 9)
            gx, gy = np.meshgrid(X0 + (bx + t) * side, Y0 + (by + t) * side)
            lon, lat = back.transform(gx, gy)
            if a.edge:
                if (bx, by) in there and ((lon > -17.5) & (lon < 60.5) & (lat < 34.05)).any():
                    todo.append((bx, by))
            elif (bx, by) not in there and ((lon > west) & (lon < east) & (lat > south) & (lat < north)).any():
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

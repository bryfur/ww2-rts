#!/usr/bin/env python3
"""Where a river ran that had left its bed: chart_flood.py asia --map asia.map --out SET --work W [--picture FILE.png]

For each group of rows `flows` in data/world/rivers_dated.tsv with the same first day: the water is let out where the lines begin and finds its bed down the ground of asia.map (kernels.cpp, `sheet`),
drawn towards the lines, which say where it went; then it stands as a shallow sheet over whatever lies low on both sides of the bed. Writes
  asia.wet     "WW2WET1\\0", u32 n, n x {i32 first day, i32 the day after the last, f64 west, f64 south, f64 metres of a cell, u32 columns, u32 rows, u32 bytes, zstd of a byte for each cell, row 0 south, each less its left neighbour}:
               0 dry; from 96 on marsh and wet fields, from 128 on water, 16 more for twice as much of it. The game adds its own noise and takes off 14 in the dry months
  W/beds.json  the way of the most water, for chart_vectors.py: the line on the map"""
import argparse, ctypes, heapq, json, math, os, struct
import numpy as np, zstandard
from pyproj import Transformer
from scipy import ndimage as nd
import build as B, chart, chart_read
from chart_vectors import day, table

LEVEL = 7                                                      # cells of 250 m
WATER, MARSH = 8500, 16500                                     # km2 of open water and of marsh in the summer of 1938; ours, within what is told of the flood (30,000 to 54,000 km2 touched in nine years)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("chart", choices=chart.CHARTS)
    for n in ("map", "out", "work"):
        p.add_argument("--" + n, required=True)
    p.add_argument("--picture")
    a = p.parse_args()
    chart.use(a.chart)
    os.environ.setdefault("WW2_KERNELS", a.work + "/kernels.so")
    fwd = Transformer.from_crs(4326, B.PROJ, always_xy=True)
    groups = {}
    for r in table("rivers_dated.tsv"):
        if r["what"] == "flows":
            groups.setdefault((r["from"], r["to"]), []).append(r)
    blob, beds = [], []
    for (first, last), rows in groups.items():
        lines = [np.array([fwd.transform(*map(float, v.split())) for v in r["points"].split(";")]) for r in rows]
        all_ = np.concatenate(lines)
        x0, y0, cell, h, c = chart_read.piece(a.map, LEVEL, all_[:, 0].min() - 45000, all_[:, 1].min() - 45000, all_[:, 0].max() + 30000, all_[:, 1].max() + 25000)
        n, w = h.shape
        ground = nd.gaussian_filter(h, 3)
        at = lambda q: (int((q[1] - y0) / cell), int((q[0] - x0) / cell))
        # The lines pull: ground within some kilometres counts as lower, by up to 3 m.
        far = np.ones((n, w), bool)
        for l in lines:
            for u, v in zip(l, l[1:]):
                for t in np.linspace(0, 1, int(math.dist(u, v) / cell) + 2):
                    far[at(u + (v - u) * t)] = False
        far = nd.distance_transform_edt(far) * cell
        low = np.ascontiguousarray((ground - 1.5 * np.exp(-(far / 7000) ** 2)).astype(np.float32))
        q = np.zeros((n, w), np.float64)
        begin = {}
        for r, l in zip(rows, lines):                           # what enters where a line begins; where one begins on another it takes its share there by the ground
            j, i = at(l[0])
            q[j - 4:j + 5, i - 4:i + 5] += float(r["width_m"]) / 81
        q0 = q.copy()
        k = B.kernels().sheet
        k.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_double]
        k(B.ptr(low), B.ptr(q), w, n, 1.5)
        ways = []
        # The bed: from each beginning always on to where the most water goes.
        for r, l in zip(rows, lines):
            j, i = at(l[0])
            goal, way = at(l[-1]), []
            own = np.ones((n, w), bool)                         # each by its own line
            for u, v in zip(l, l[1:]):
                for t in np.linspace(0, 1, int(math.dist(u, v) / cell) + 2):
                    own[at(u + (v - u) * t)] = False
            own = nd.distance_transform_edt(own) * cell
            cost = np.where(q > 0, 1 + 6 / (1 + np.exp(np.clip(np.log2(q + 1e-9) + 2, -30, 30))), 30.0) + np.minimum(own / 3000, 12)
            best, frm, heap = {(j, i): 0.0}, {}, [(0.0, (j, i))]
            while heap:
                d, u = heapq.heappop(heap)
                if u == goal:
                    break
                if d > best[u]:
                    continue
                for a_, b_ in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)):
                    t = u[0] + a_, u[1] + b_
                    if 0 <= t[0] < n and 0 <= t[1] < w:
                        e = d + cost[t] * (1.4142 if a_ and b_ else 1)
                        if e < best.get(t, 1e18):
                            best[t], frm[t] = e, u
                            heapq.heappush(heap, (e, t))
            u = goal
            while u != (j, i):
                way.append(u)
                u = frm[u]
            way = np.array(way[::-1] or [(j, i)], float)
            ways.append(way.astype(int))
            xy = np.stack([x0 + (nd.gaussian_filter1d(way[:, 1], 3) + 0.5) * cell, y0 + (nd.gaussian_filter1d(way[:, 0], 3) + 0.5) * cell], 1)
            back = Transformer.from_crs(B.PROJ, 4326, always_xy=True)
            beds.append(dict(name=r["name"], first=first, begins=r["points"].split(";")[0], points=[[round(float(s), 5) for s in back.transform(*p_)] for p_ in xy[::3]]))
        # The sheet: along each bed the water stands as high as the ground there in the mean, and never higher than above; whatever lies lower than the water of the nearest bed is under it,
        # the less so the further off. How much higher than the bed it stands is set by the area it is to cover.
        level = np.full((n, w), np.nan, np.float32)
        for way in ways:
            z = nd.gaussian_filter1d(ground[way[:, 0], way[:, 1]], 50, mode="nearest")
            level[way[:, 0], way[:, 1]] = np.fmin(level[way[:, 0], way[:, 1]], np.minimum.accumulate(z))
        d, ij = nd.distance_transform_edt(np.isnan(level), return_indices=True)
        d = d * cell / 1000
        over = nd.gaussian_filter(level[ij[0], ij[1]], 14) - nd.gaussian_filter(h, 2) - 0.07 * d - 0.0022 * d * d
        near = d < 34
        for r in table("rivers_dated.tsv"):
            if r["what"] == "dyke" and r["from"] == first:
                l = np.array([fwd.transform(*map(float, v.split())) for v in r["points"].split(";")])
                for u, v in zip(l, l[1:]):
                    for t in np.linspace(0, 1, int(math.dist(u, v) / cell) * 2 + 2):
                        j, i = at(u + (v - u) * t)
                        near[max(0, j - 1):j + 2, max(0, i - 1):i + 2] = False
        rank = np.sort(over[near & (c != B.WATER)])[::-1]
        km2 = cell * cell / 1e6
        wet, marsh = rank[int(WATER / km2)], rank[int((WATER + MARSH) / km2)]
        lab, _ = nd.label((over >= marsh) & near)               # only what hangs together with a bed
        keep = np.isin(lab, np.unique(lab[~np.isnan(level)])) & (lab > 0)
        v = np.where(over >= wet, 128 + 24 * (over - wet), 96 + 32 * (over - marsh) / max(0.1, wet - marsh))
        v = np.where(keep, v, np.where(nd.distance_transform_edt(~keep) < 5, np.minimum(v, 95), 0))
        v = np.maximum(v, 200 - 70 * d / (float(rows[0]["width_m"]) / 2000))      # and the bed itself
        v = np.clip(np.rint(v), 0, 255).astype(np.uint8)
        print(f"{first} to {last}: the water {-wet:.1f} m, the marsh {-marsh:.1f} m over the ground by the bed at most; water {(v >= 128).sum() * km2:.0f} km2, marsh {((v >= 96) & (v < 128)).sum() * km2:.0f} km2, {w} x {n} cells")
        d = v.copy()
        d[:, 1:] = v[:, 1:] - v[:, :-1]
        z = zstandard.compress(d.tobytes(), 19)
        blob.append(struct.pack("<iidddIII", day(first), day(last), x0, y0, cell, w, n, len(z)) + z)
        if a.picture:
            from osgeo import gdal
            s = np.clip((ground - 25) * 2.2, 0, 255)
            rgb = np.stack([s, s, s], 0)
            for t, col in ((96, (110, 140, 70)), (128, (60, 110, 170)), (176, (20, 60, 130))):
                for z_ in range(3):
                    rgb[z_][v >= t] = col[z_]
            m = gdal.GetDriverByName("MEM").Create("", w // 2, n // 2, 3, gdal.GDT_Byte)
            for z_ in range(3):
                m.GetRasterBand(z_ + 1).WriteArray(rgb[z_][::-1][:n // 2 * 2:2, :w // 2 * 2:2].astype(np.uint8))
            gdal.GetDriverByName("PNG").CreateCopy(a.picture, m)
    f = f"{a.out}/{a.chart}.wet"
    open(f, "wb").write(b"WW2WET1\0" + struct.pack("<I", len(blob)) + b"".join(blob))
    json.dump(beds, open(a.work + "/beds.json", "w"))
    print(f, os.path.getsize(f), "bytes")


if __name__ == "__main__":
    main()

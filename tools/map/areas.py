#!/usr/bin/env python3
"""The areas that changed hands before the war: areas.py --src SRC --vec europe.vec --out europe.areas [--table data/map/areas.tsv]

An area is land that always had the same owner as all of its cells at each of DATES. The file: "WW2AREA1", u32 side, u32 size, zstd bytes:
an area's number for each kilometre, row 0 south; 0 sea or nobody's, 255 off the map; then the lines between areas: u32 n, n x {u8 area,
u8 the other, u32 m, m x {i32 x, i32 y in decimetres}}, each to be drawn while the two have different owners. Who owns an area when stands in data/map/areas.tsv,
with names given by hand; --table writes a new one (names are kept by number of cells and place: look at it before using it).

From OpenHistoricalMap (CC0; some lines CC BY 4.0): every version of every state between 1936 and 1939. On 1 September 1939 the areas agree
with the owners in europe.vec, which wins where they differ: slivers between two versions of the same border go to the greater neighbour."""
import argparse, json, struct
from concurrent.futures import ProcessPoolExecutor
import numpy as np, zstandard
from scipy import ndimage as nd
from shapely.geometry import LineString, Point
from vectors import SIDE, ROOT, X0, Y0, WINDOW, COUNTRIES, outline, rasterize, to_map, mend_borders
from land import read_vec
DATES = ["1936-01-01", "1938-03-13", "1938-10-01", "1938-11-02", "1939-03-16", "1939-03-23", "1939-04-12", "1939-09-01"]
MORE = {"Czechoslovakia": "Czechoslovakia", "Austria": "Austria", "Slovak State": "Slovakia", "Hatay State": "Hatay", "Alawite State": "Syria", "Irish Free State": "Ireland",
        "Albanian Kingdom": "Albania", "Revolutionary Catalonia": None}


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True), p.add_argument("--vec", required=True), p.add_argument("--out", required=True), p.add_argument("--table")
    a = p.parse_args()
    names, last = read_vec(a.vec)
    number = {v: k for k, v in names.items()}
    els = json.load(open(a.src + "/vectors/ohm_states.json"))["elements"]
    mend_borders(els)
    states = []
    for e in els:
        n = e["tags"].get("name:en", e["tags"].get("name"))
        n = MORE[n] if n in MORE else COUNTRIES[n][0] if n in COUNTRIES else None
        if n:
            number.setdefault(n, 100 + len([k for k in number.values() if k >= 100]))
            states.append((e["tags"].get("start_date", "0000"), e["tags"].get("end_date", "9999"), n, e))
        else:
            print("  not used:", e["id"], e["tags"].get("name"))
    with ProcessPoolExecutor(4) as ex:
        shapes = list(ex.map(outline, [s[3] for s in states]))
    grids = []
    for d in DATES[:-1]:
        # A state's version counts from its first day to the day before its last.
        now = [(g, number[s[2]]) for s, g in zip(states, shapes) if s[0] <= d < s[1].ljust(10, "9") and not g.is_empty]
        now.sort(key=lambda q: -q[0].area)
        print(d, len(now), "states")
        g = rasterize([(to_map(o), n) for o, n in now])
        grids.append(np.where((last == 0) | (last == 255), 0, np.where(g == 0, last, g)).astype(np.uint8))
    grids.append(np.where(last == 255, 0, last))
    # Slivers: what differs from the later owner over less than 40 km2 in one piece, or is nowhere 3 km wide, is a line drawn twice.
    for k in range(len(grids) - 2, -1, -1):
        diff = grids[k] != grids[k + 1]
        solid = nd.binary_opening(diff, np.ones((4, 4), bool))
        lab, n = nd.label(diff, np.ones((3, 3), int))
        size, core = np.bincount(lab.ravel(), minlength=n + 1), np.bincount(lab.ravel(), solid.ravel(), minlength=n + 1)
        real = (size >= 40) & (core >= 16)
        real[0] = False
        grids[k] = np.where(real[lab], grids[k], grids[k + 1])
        print(DATES[k], "->", DATES[k + 1], ":", int(real.sum()), "pieces,", int(size[real].sum()), "km2")
    code = np.zeros((SIDE, SIDE), np.uint64)
    for g in grids:
        code = code * 256 + g
    kinds, where, count = np.unique(code, return_inverse=True, return_counts=True)
    where = where.reshape(SIDE, SIDE)
    order = np.argsort(-count)
    order = [i for i in order if kinds[i] != 0]
    assert len(order) < 250, len(order)
    rank = np.zeros(len(kinds), np.uint8)
    for i, k in enumerate(order):
        rank[k] = i + 1
    grid = np.where(last == 255, 255, rank[where]).astype(np.uint8)
    who = {v: k for k, v in number.items()}
    rows = []
    for i, k in enumerate(order):
        owners = [who[int(kinds[k] >> np.uint64(8 * (len(grids) - 1 - j))) & 255] for j in range(len(grids))]
        rows.append((i + 1, count[k], owners))
        if len(set(owners)) > 1:
            y, x = np.nonzero(grid == i + 1)
            print(i + 1, count[k], "km2", owners, "middle", int(x.mean()), int(y.mean()))
    if a.table:
        with open(a.table, "w", encoding="utf-8") as f:
            f.write("area\tname\t" + "\t".join(DATES) + "\n")
            for i, n, o in rows:
                f.write(f"{i}\t{o[-1]}\t" + "\t".join(o) + "\n")
    # The lines. The newest version of a border first; an older one only where no line between the same two areas runs yet.
    r = ROOT / SIDE
    cell = lambda x, y: int(grid[min(max(int((y - Y0) / r), 0), SIDE - 1), min(max(int((x - X0) / r), 0), SIDE - 1)])
    lines, seen, drawn = [], set(), {}
    cells = lambda p: [(int(p[0] // 5000) + i, int(p[1] // 5000) + j) for i in (0, 1) for j in (0, 1)]
    for st in sorted(states, key=lambda s: s[1], reverse=True):
        for m in st[3]["members"]:
            if m["type"] != "way" or m["ref"] in seen or m.get("role") in ("label", "admin_centre"):
                continue
            seen.add(m["ref"])
            pts = [(q["lon"], q["lat"]) for q in m["geometry"] if q]
            if len(pts) < 2 or not LineString(pts).intersects(WINDOW):
                continue
            q = np.asarray(to_map(LineString(pts).segmentize(0.02)).coords)
            run, pair, mine = [q[0]], None, []

            def end():
                if len(run) > 1 and pair:
                    mine.append((pair, LineString(run)))
                    lines.append((pair, np.rint(np.asarray(LineString(run).simplify(15).coords)[:, :2] * 10).astype("<i4")))
            for s, e in zip(q[:-1], q[1:]):
                d, n = e - s, float(np.hypot(*(e - s)))
                if n == 0:
                    continue
                nx, ny, mid, now = -d[1] / n, d[0] / n, (s + e) / 2, None
                for off in (600, 1500, 3500):           # the near one for salients narrower than the others
                    A, B = cell(mid[0] + nx * off, mid[1] + ny * off), cell(mid[0] - nx * off, mid[1] - ny * off)
                    if A != B and A not in (0, 255) and B not in (0, 255):
                        now = (min(A, B), max(A, B))
                        break
                if now and any(l.distance(Point(mid)) < 900 and 1 < l.project(Point(mid)) < l.length - 1 for k in cells(mid) for l in drawn.get((now, k), ())):
                    now = None                              # beside a line drawn already, not at its end
                if now != pair:
                    end()
                    run, pair = [s], now
                run.append(e)
            end()
            for now, l in mine:
                for k in {c for p in l.segmentize(1000).coords for c in cells(p)}:
                    drawn.setdefault((now, k), []).append(l)
    print(len(lines), "lines,", round(sum(np.hypot(*(np.diff(q, axis=0).T)).sum() for _, q in lines) / 1e4), "km")
    z = zstandard.compress(grid.tobytes(), 19)
    with open(a.out, "wb") as f:
        f.write(struct.pack("<8sII", b"WW2AREA1", SIDE, len(z)) + z + struct.pack("<I", len(lines)))
        for (x, y), q in lines:
            f.write(struct.pack("<BBI", x, y, len(q)) + q.tobytes())
    print(a.out, len(z), "bytes,", len(rows), "areas")


if __name__ == "__main__":
    main()

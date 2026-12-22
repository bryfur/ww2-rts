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
from shapely.ops import linemerge, unary_union
from vectors import lines_of, shapes, SIDE, ROOT, X0, Y0, WINDOW, COUNTRIES, outline, rasterize, to_map, mend_borders
from land import read_vec
DATES = ["1936-01-01", "1938-03-13", "1938-10-01", "1938-11-02", "1939-03-16", "1939-03-23", "1939-04-12", "1939-09-01"]
MORE = {"Czechoslovakia": "Czechoslovakia", "Austria": "Austria", "Slovak State": "Slovakia", "Hatay State": "Hatay", "Alawite State": "Syria", "Irish Free State": "Ireland",
        "Albanian Kingdom": "Albania", "Revolutionary Catalonia": None,
        # Only for the cuts, after 1 September 1939.
        "Estonia SSR": "Estonia", "Latvian Soviet Socialist Republic": "Latvia", "Lithuanian SSR": "Lithuania", "French State": "France"}


def tidy(earlier, later):
    """`earlier` where it differs from `later` over 40 km2 in one piece that is somewhere 4 km wide; the rest is a line drawn twice."""
    diff = earlier != later
    solid = nd.binary_opening(diff, np.ones((4, 4), bool))
    lab, n = nd.label(diff, np.ones((3, 3), int))
    size, core = np.bincount(lab.ravel(), minlength=n + 1), np.bincount(lab.ravel(), solid.ravel(), minlength=n + 1)
    real = (size >= 40) & (core >= 16)
    real[0] = False
    return np.where(real[lab], earlier, later), int(real.sum()), int(size[real].sum())


def rhine(src, km):
    """Everything left of the Rhine and so many kilometres beyond, as a mask. The river from Natural Earth."""
    line = unary_union([to_map(g) for g, f in shapes(src, "ne_10m_rivers_lake_centerlines", ("name_en",)) if f["name_en"] == "Rhine"])
    r = ROOT / SIDE
    river = rasterize([(line, 1)], touched=True) > 0
    near = nd.distance_transform_edt(~river) * r < km * 1000
    # Left of it: west of the river's easternmost point in each row, between the Alps and the sea.
    rows = np.nonzero(river.any(axis=1))[0]
    left = np.zeros_like(near)
    for j in rows:
        left[j, :np.nonzero(river[j])[0].min()] = True
    return near | left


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
    for k in range(len(grids) - 2, -1, -1):
        grids[k], n, km2 = tidy(grids[k], grids[k + 1])
        print(DATES[k], "->", DATES[k + 1], ":", n, "pieces,", km2, "km2")
    # Cuts through land that did not change hands yet: a layer each, in which only the cut differs.
    more = {e["id"]: e for e in json.load(open(a.src + "/vectors/ohm_cuts.json"))["elements"]}
    mend_borders(more.values())
    cuts, final = [], grids[-1]
    both = {**{e["id"]: e for e in els}, **more}
    drawn_out = {}

    def outlines(want):
        want = [i for i in want if i not in drawn_out]
        with ProcessPoolExecutor(4) as ex:
            drawn_out.update(zip(want, ex.map(outline, [both[i] for i in want])))
    for l in open("data/map/cuts.tsv", encoding="utf-8"):
        name, of, how = (l.rstrip("\n").split("\t") + ["", ""])[:3]
        if l[0] == "#" or name == "name":
            continue
        if how.startswith("states "):
            day = how[7:]
            now = []
            for e in both.values():
                n = e["tags"].get("name:en", e["tags"].get("name"))
                n = MORE[n] if n in MORE else COUNTRIES[n][0] if n in COUNTRIES else None
                if n in number and e["tags"].get("start_date", "0000") <= day < e["tags"].get("end_date", "9999").ljust(10, "9"):
                    now.append((e["id"], number[n]))
                    states.append(("9998", "0000", n, e))   # for its lines
            outlines([i for i, _ in now])
            now = sorted(((drawn_out[i], n) for i, n in now), key=lambda q: -q[0].area)
            g = rasterize([(to_map(o), n) for o, n in now if not o.is_empty])
            g = np.where((final == 0) | (g == 0), final, g).astype(np.uint8)
            g, n, km2 = tidy(g, final)
            # A state that went whole, to one other, is no cut.
            for c in np.unique(final[g != final]):
                if np.bincount(np.where(g[final == c] == c, 0, g[final == c])).max() > 0.97 * (final == c).sum() and c != np.bincount(g[final == c]).argmax():
                    g[final == c] = c
        else:
            mask = rhine(a.src, float(how.split()[1])) if how.startswith("rhine") else rasterize([(to_map(outline(more[int(how)])), 1)]) > 0
            if not how.startswith("rhine"):
                states.append(("9998", "0000", name, more[int(how)]))
            g, n, km2 = tidy(np.where(mask & (final == number[of]) & (grids[0] == final), 251, final).astype(np.uint8), final)
        cuts.append((name, how, g))
        print("cut", name, how, ":", int((g != final).sum()), "km2")
    # Every combination of owners and cuts is an area. Combinations too small to matter go to the greater one with the same owners beside them.
    layers = grids + [c[2] for c in cuts]
    code = np.zeros((SIDE, SIDE), np.int64)
    for g in layers:
        code = np.unique(code * 256 + g, return_inverse=True)[1].reshape(SIDE, SIDE)
    count = np.bincount(code.ravel())
    first = np.zeros(len(count), np.int64)
    first[code.ravel()[::-1]] = np.arange(code.size)[::-1]
    kinds = np.stack([g.ravel()[first] for g in layers], 1)
    owned = [tuple(k[:len(grids)]) for k in kinds]
    small = [i for i in range(len(count)) if count[i] < 400 and kinds[i][0] and sum(o == owned[i] for o in owned) > 1]
    boxes = nd.find_objects(code + 1)
    print(len(count), "combinations,", len(small), "small")
    for i in sorted(small, key=lambda i: count[i]):
        w = tuple(slice(max(q.start - 3, 0), q.stop + 3) for q in boxes[i])
        part = code[w]
        m = part == i
        ring = part[nd.binary_dilation(m, iterations=2) & ~m]
        ring = [j for j in ring if owned[j] == owned[i]]
        if ring:
            j = np.bincount(ring).argmax()
            part[m] = j
            boxes[j] = tuple(slice(min(a.start, b.start), max(a.stop, b.stop)) for a, b in zip(boxes[i], boxes[j]))
            count[j] += count[i]
            count[i] = 0
    where = code
    order = np.argsort(-count)
    order = [i for i in order if count[i] and kinds[i][0] != 0]
    assert len(order) < 250, len(order)
    rank = np.zeros(len(kinds), np.uint8)
    for i, k in enumerate(order):
        rank[k] = i + 1
    grid = np.where(last == 255, 255, rank[where]).astype(np.uint8)
    who = {v: k for k, v in number.items()}
    rows = []
    for i, k in enumerate(order):
        owners = [who[int(v)] for v in kinds[k][:len(grids)]]
        cut = [(c[0] if c[0] != "*" else "to " + who[int(v)]) for c, v in zip(cuts, kinds[k][len(grids):]) if v != kinds[k][len(grids) - 1]]
        rows.append((i + 1, count[k], owners, cut))
        if cut:
            y, x = np.nonzero(grid == i + 1)
            print(i + 1, count[k], "km2 of", owners[-1], cut, "middle", int(x.mean()), int(y.mean()))
        if len(set(owners)) > 1:
            y, x = np.nonzero(grid == i + 1)
            print(i + 1, count[k], "km2", owners, "middle", int(x.mean()), int(y.mean()))
    if a.table:
        with open(a.table, "w", encoding="utf-8") as f:
            f.write("area\tname\t" + "\t".join(DATES) + "\n")
            for i, n, o, c in rows:
                f.write(f"{i}\t{' / '.join([o[-1]] + list(dict.fromkeys(c)))}\t" + "\t".join(o) + "\n")
    # The lines. The newest version of a border first; an older one only where no line between the same two areas runs yet.
    r = ROOT / SIDE
    cell = lambda x, y: int(grid[min(max(int((y - Y0) / r), 0), SIDE - 1), min(max(int((x - X0) / r), 0), SIDE - 1)])
    lines, seen, drawn = [], set(), {}
    cells = lambda p: [(int(p[0] // 5000) + i, int(p[1] // 5000) + j) for i in (0, 1) for j in (0, 1)]
    # Those of the cuts come last. Where a cut has no line of anybody's (the zone along the Rhine), its edge is drawn along the squares.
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
    have = np.zeros((SIDE, SIDE), bool)
    for (x, y), q in lines:
        for u, v in np.asarray(LineString(q / 10.0).segmentize(500).coords)[:, :2]:
            have[min(max(int((v - Y0) / r), 0), SIDE - 1), min(max(int((u - X0) / r), 0), SIDE - 1)] = True
    have = nd.binary_dilation(have, iterations=4)
    bare = {}
    for dy, dx in ((0, 1), (1, 0)):                         # edges between two squares of different areas with no line near
        A, B = grid[:SIDE - dy, :SIDE - dx], grid[dy:, dx:]
        jj, ii = np.nonzero((A != B) & (A != 0) & (B != 0) & (A != 255) & (B != 255) & ~have[:SIDE - dy, :SIDE - dx])
        for j, i in zip(jj, ii):
            one, two = (i + 1, j), (i + 1, j + 1)
            if dy:
                one, two = (i, j + 1), (i + 1, j + 1)
            pair = tuple(sorted((int(A[j, i]), int(B[j, i]))))
            bare.setdefault(pair, []).append(LineString([(X0 + one[0] * r, Y0 + one[1] * r), (X0 + two[0] * r, Y0 + two[1] * r)]))
    for pair, ls in bare.items():
        for l in lines_of(linemerge(unary_union(ls))):
            if l.length > 8000:
                q = np.asarray(l.simplify(1500).coords)
                lines.append((pair, np.rint(q[:, :2] * 10).astype("<i4")))
    print(len(lines), "lines,", round(sum(np.hypot(*(np.diff(q, axis=0).T)).sum() for _, q in lines) / 1e4), "km")
    z = zstandard.compress(grid.tobytes(), 19)
    with open(a.out, "wb") as f:
        f.write(struct.pack("<8sII", b"WW2AREA1", SIDE, len(z)) + z + struct.pack("<I", len(lines)))
        for (x, y), q in lines:
            f.write(struct.pack("<BBI", x, y, len(q)) + q.tobytes())
    print(a.out, len(z), "bytes,", len(rows), "areas")


if __name__ == "__main__":
    main()

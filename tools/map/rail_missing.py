#!/usr/bin/env python3
"""Trunk railways of 1936 that OpenHistoricalMap lacks, out of Natural Earth: rail_missing.py --src SRC --out MAPFOLDER [--talk]

Reads data/map/rail_missing.tsv and, in MAPFOLDER, europe.vec, rail-odbl.lin, rail-bysa.lin and rail-gaps.lin if it is there; writes rail-missing.lin there, in the form of rail-odbl.lin.
Each line of the table is followed from place to place on the railways of Natural Earth 10m (public domain; drawn for 1:10 million, good to half a kilometre or one). What is kept
are the stretches where no dated line runs within 3 km, and at each end so much more as leads to the dated line. So the file must be made again after vectors.py.
Nothing of the share-alike files is copied: they only say where nothing is needed, and where a stretch ends."""
import argparse, heapq, math, os, struct, unicodedata
from collections import defaultdict
import numpy as np
from osgeo import ogr
from shapely import wkb
from shapely.geometry import LineString, Point
from shapely.ops import substring
from shapely.strtree import STRtree
from vectors import FWD, PROJ, RAIL, WINDOW, pack, same, to_map

FAR, STEP = 3000.0, 250.0


def read_lines(b, p):
    n, = struct.unpack_from("<I", b, p)
    p, out = p + 4, []
    for _ in range(n):
        kind, _, m = struct.unpack_from("<BBI", b, p)
        if kind == RAIL:
            out.append(LineString(np.frombuffer(b, "<i4", 2 * m, p + 6).reshape(-1, 2) / 10))
        p += 6 + 8 * m
    return out


def read_vec(path):
    """Places {name: [(people, x, y)]} and railways of europe.vec."""
    b = open(path, "rb").read()
    p, places = 8, defaultdict(list)

    def text(p):
        n, = struct.unpack_from("<H", b, p)
        return b[p + 2:p + 2 + n].decode(), p + 2 + n
    n, = struct.unpack_from("<I", b, p)
    p += 4
    for _ in range(n):
        _, p = text(p + 16)
    n, = struct.unpack_from("<I", b, p)
    p += 4
    for _ in range(n):
        x, y, people = struct.unpack_from("<ffI", b, p)
        name, p = text(p + 15)
        places[same(name)].append((people, x, y))
    return places, read_lines(b, p)


class Net:
    """The railways of Natural Earth as a graph; a point every 400 m; a loose end is joined to whatever runs within 500 m of it."""
    def __init__(self, src):
        d = ogr.Open(f"/vsizip/{src}/vectors/ne_10m_railroads.zip/ne_10m_railroads.shp")
        l = d.GetLayer()
        l.SetSpatialFilterRect(-11, 33.5, 60.5, 72)
        self.at, self.next, self.cell = [], defaultdict(dict), defaultdict(list)
        for f in l:
            if f["featurecla"] != "Railroad":                   # ferries
                continue
            g = to_map(wkb.loads(bytes(f.GetGeometryRef().ExportToWkb())).intersection(WINDOW))
            for q in getattr(g, "geoms", [g]):
                c = list(q.segmentize(400).coords)
                ids = [self.node(*v[:2], 1) for v in c]
                for a, b in zip(ids, ids[1:]):
                    if a != b:
                        self.next[a][b] = self.next[b][a] = math.dist(self.at[a], self.at[b])
        for k in [k for k in range(len(self.at)) if len(self.next[k]) == 1]:
            x, y = self.at[k]
            i, j = int(x // 1000), int(y // 1000)
            own = {k, *self.next[k]}
            for _ in range(2):                                  # not its own line again
                own |= {w for v in own for w in self.next[v]}
            for m in [m for a in (-1, 0, 1) for b in (-1, 0, 1) for m in self.cell.get((i + a, j + b), ()) if m not in own]:
                if (d := math.dist(self.at[m], (x, y))) < 500:
                    self.next[k][m] = self.next[m][k] = d + 100

    def node(self, x, y, reach):
        i, j = int(x // 1000), int(y // 1000)
        near = [(math.dist(self.at[k], (x, y)), k) for a in (-1, 0, 1) for b in (-1, 0, 1) for k in self.cell[i + a, j + b]]
        if near and min(near)[0] <= reach:
            return min(near)[1]
        self.at.append((x, y)), self.cell[i, j].append(len(self.at) - 1)
        return len(self.at) - 1

    def nearest(self, x, y):
        i, j = int(x // 1000), int(y // 1000)
        near = [(math.dist(self.at[k], (x, y)), k) for a in range(-12, 13) for b in range(-12, 13) for k in self.cell.get((i + a, j + b), ())]
        return min(near) if near else (1e9, -1)

    def way(self, a, b):
        ahead = lambda v: math.dist(self.at[v], self.at[b])
        best, frm, heap, done = {a: 0.0}, {}, [(ahead(a), a)], set()
        while heap:
            _, v = heapq.heappop(heap)
            if v == b:
                out = [v]
                while v != a:
                    v = frm[v]
                    out.append(v)
                return out[::-1]
            if v in done:
                continue
            done.add(v)
            d = best[v]
            for w, m in self.next[v].items():
                if d + m < best.get(w, 1e18):
                    best[w], frm[w] = d + m, v
                    heapq.heappush(heap, (d + m + ahead(w), w))
        return None


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--talk", action="store_true")
    a = p.parse_args()
    ogr.UseExceptions()
    here = os.path.dirname(os.path.abspath(__file__))
    places, dated = read_vec(f"{a.out}/europe.vec")
    for f in ("rail-odbl.lin", "rail-bysa.lin", "rail-gaps.lin"):
        if os.path.exists(f"{a.out}/{f}"):                      # rail-gaps.lin comes with net, and net wants our lines: the first time without it
            dated += read_lines(open(f"{a.out}/{f}", "rb").read(), 8)
    tree, added, net = STRtree(dated), [], Net(a.src)

    def dist(q):
        """To the nearest line there is, and the point on it."""
        l = dated[tree.nearest(q)]
        best = (l.distance(q), l)
        for m in added:
            best = min(best, (m.distance(q), m), key=lambda t: t[0])
        return best

    rows = [l.rstrip("\n").split("\t") for l in open(here + "/../../data/map/rail_missing.tsv", encoding="utf-8") if l[0] != "#"]
    out, bad, all_km, narrow_km = [], 0, 0.0, 0.0
    for r in rows[1:]:
        r = dict(zip(rows[0], r))
        spots, last = [], None
        for w in r["places"].split("; "):
            name, _, where = w.partition("@")
            if where:
                x, y = FWD.transform(*map(float, where.split(",")))
            else:
                found = places.get(same(name))
                if not found:
                    print(f"  {r['line']}: no place {name}")
                    bad += 1
                    continue
                _, x, y = min(found, key=lambda t: math.dist(t[1:], last)) if last else max(found)
            d, k = net.nearest(x, y)
            if d > 9000:
                print(f"  {r['line']}: no railway at {name}, {d / 1000:.0f} km")
                bad += 1
                continue
            last = (x, y)
            spots.append((k, name))
        way = []
        for (u, n1), (v, n2) in zip(spots, spots[1:]):
            q = net.way(u, v)
            km = sum(math.dist(net.at[i], net.at[j]) for i, j in zip(q, q[1:])) / 1000 if q else 0
            straight = math.dist(net.at[u], net.at[v]) / 1000
            if not q or km > 1.6 * straight + 25:
                print(f"  {r['line']}: {n1} - {n2} {'is not joined' if not q else f'goes round: {km:.0f} km for {straight:.0f}'}")
                bad += 1
                if not q:
                    continue
            way += q if not way else q[1:]
        # A way in and out of a town beside the line is no line of its own.
        i = 1
        while i + 1 < len(way):
            if way[i - 1] == way[i + 1]:
                del way[i:i + 2]
                i = max(1, i - 1)
            else:
                i += 1
        if len(way) < 2:
            continue
        line = LineString([net.at[k] for k in way])
        n = int(line.length // STEP) + 1
        away = [dist(line.interpolate(i * STEP))[0] for i in range(n)]
        i, km, names = 0, 0.0, []
        while i < n:
            if away[i] <= FAR:
                i += 1
                continue
            j = i
            while j + 1 < n and max(away[j + 1:j + 13]) > FAR:   # near for less than 3 km: only a crossing
                j += 1
            lo, hi = i, j
            while lo > 0 and away[lo] > 400 and i - lo < 40 and away[lo - 1] < away[lo] + 100:
                lo -= 1
            while hi + 1 < n and away[hi] > 400 and hi - j < 40 and away[hi + 1] < away[hi] + 100:
                hi += 1
            i = j + 1
            if (j - i + 1 + hi - lo) * STEP < 4000:
                continue
            c = list(substring(line, lo * STEP, min(line.length, hi * STEP)).coords)
            for end in (0, -1):
                q = Point(c[end])
                d, l = dist(q)
                if 1 < d < 3500:
                    m = l.interpolate(l.project(q))
                    c.insert(0, (m.x, m.y)) if end == 0 else c.append((m.x, m.y))
            g = LineString(c)
            added.append(g)
            out += pack(RAIL, int(r["narrow"]), g, 3)
            km += g.length / 1000
            names.append(g)
        all_km, narrow_km = all_km + km, narrow_km + km * int(r["narrow"])
        if a.talk:
            print(f"{r['country']:12s} {r['line']:44s} {r['opened']}  {km:5.0f} of {line.length / 1000:4.0f} km in {len(names)}")
    if bad:
        raise SystemExit(f"{bad} faults: nothing written")
    with open(os.path.join(a.out, "rail-missing.lin"), "wb") as o:
        o.write(struct.pack("<8sI", b"WW2LIN1\0", len(out)))
        for kind, rank, q in out:
            o.write(struct.pack("<BBI", kind, min(rank, 255), len(q)) + q.tobytes())
    print(f"{len(out)} stretches on {len(rows) - 1} lines, {all_km:.0f} km, {narrow_km:.0f} of them narrow")

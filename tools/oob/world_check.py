#!/usr/bin/env python3
"""Check data/world: ids, days, coordinates, sums. Returns 0 when all is well. A second or two.

    world_check.py [--png FILE [--year 1939] [--box W S E N] [--wide 1600] --ne NE_DIR]

--png draws the owners with the cuts over them (hatched: another's army). That needs pyshp, shapely and pillow, and the folder of
ne_10m_admin_1_states_provinces; the check itself needs only Python.
"""
import argparse, os, re, sys

HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../data/world/")
KINDS = "state dominion colony protectorate mandate condominium territory department puppet occupied warlord rebel leased city company province none".split()
WORLD = {"1936": 2180e6, "1939": 2250e6}          # people on earth: worldpop in sources.tsv
bad = 0


def wrong(*what):
    global bad
    bad += 1
    print("wrong:", *what)


def table(name):
    if not os.path.exists(HERE + name):
        return []
    head, out = None, []
    for n, line in enumerate(open(HERE + name, encoding="utf-8"), 1):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        cells = line.split("\t")
        if head is None:
            head = cells
            continue
        if len(cells) != len(head):
            wrong(f"{name}:{n}: {len(cells)} columns, not {len(head)}: {line[:60]}")
        out.append(dict(zip(head, cells + [""] * len(head)), line=n))
    return out


def ring(text):
    return [tuple(float(v) for v in p.split()) for p in text.split(";")]


def place(name, row, lon="lon", lat="lat"):
    try:
        x, y = float(row[lon]), float(row[lat])
        if not (-180 <= x <= 180 and -90 <= y <= 90):
            raise ValueError
    except ValueError:
        wrong(name, row["line"], "no such place:", row[lon], row[lat])


def check():
    lands = {r["id"]: r for r in table("countries.tsv")}
    groups = {r["id"] for r in table("groups.tsv")}
    people = {"1936": {}, "1939": {}}
    for i, r in lands.items():
        place("countries", r)
        if not re.fullmatch("[A-Z]{2,3}", i):
            wrong("countries: id", i)
        for y in ("1936", "1939"):
            if r["kind_" + y] not in KINDS:
                wrong("countries:", i, "kind", r["kind_" + y])
            for f in ("under_" + y, "group")[:1 + (y == "1936")]:
                if r[f] and r[f] not in lands and not (f == "group" and r[f] in groups):
                    wrong("countries:", i, f, r[f])
            if (r["kind_" + y] == "none") != (not r["people_" + y]):
                wrong("countries:", i, "people without the land, or the other way round, in", y)
            if r["people_" + y]:
                top = i
                while lands[top]["under_" + y]:
                    top = lands[top]["under_" + y]
                people[y][top] = people[y].get(top, 0) + int(r["people_" + y])
        if not re.fullmatch("[0-9a-f]{6}", r["colour"]):
            wrong("countries:", i, "colour", r["colour"])
    if len(lands) != len(table("countries.tsv")):
        wrong("countries: an id twice")
    cut = {r["id"]: r for r in table("cuts.tsv")}
    units = table("owners.tsv")
    codes = {r["adm1"] for r in units}
    used = set()
    for r in units + list(cut.values()):
        for y in ("1936", "1939"):
            for f in ("owner_", "holder_"):
                v = r[f + y]
                if not v:
                    continue
                used.add(v)
                if v not in lands:
                    wrong("no such country:", v, "in", r.get("adm1"), r.get("id", ""))
                elif lands[v]["kind_" + y] == "none":
                    wrong(v, "owns land in", y, "and did not exist:", r.get("id") or r["adm1"])
    for r in cut.values():
        for p in ring(r["points"]):
            place("cuts", dict(lon=p[0], lat=p[1], line=r["line"]))
        for u in r["adm1"].split(";"):
            if not any(c == u or u[-1] == "*" and c.startswith(u[:-1]) for c in codes):
                wrong("cuts:", r["id"], "no such unit", u)
        if (r["form"] == "line") != bool(r["width_km"]):
            wrong("cuts:", r["id"], "width")
    for r in table("places.tsv"):
        place("places", r)
        for f in ("owner_1936", "holder_1936", "owner_1939", "holder_1939"):
            for v in filter(None, r[f].split(";")):
                used.add(v)
                if v not in lands or lands[v]["kind_" + f[-4:]] == "none":
                    wrong("places:", r["id"], f, v)
    towns = table("names.tsv")
    for r in towns:
        place("names", r)
    held = {c["id"] for c in cut.values()} | codes | set(lands)
    for r in table("occupied.tsv"):
        for f in ("owner", "occupier", "government"):
            if r[f] and (r[f] not in lands or lands[r[f]]["kind_" + r["year"]] == "none"):
                wrong("occupied:", r["where"], f, r[f])
            used.add(r[f])
        if r["where"] not in held:
            wrong("occupied: no such cut, unit or land:", r["where"])
    told = {(r["where"], r["year"]) for r in table("occupied.tsv")}
    for r in units + list(cut.values()):
        for y in ("1936", "1939"):
            if r["holder_" + y] and not {(r.get("id"), y), (r.get("adm1"), y), (r["owner_" + y], y)} & told:
                wrong("held by another, and occupied.tsv says nothing:", r.get("id") or r["adm1"], y)
    if lands:
        print("no land in any table:", *sorted(set(lands) - used))
    for y in people:
        total = sum(people[y].values())
        if abs(total / WORLD[y] - 1) > 0.03:
            wrong(f"people of {y}: {total / 1e6:.0f} million, not about {WORLD[y] / 1e6:.0f}")
        print(y, f"{len([1 for r in lands.values() if r['kind_' + y] != 'none'])} lands, {total / 1e6:.0f} million people:",
              ", ".join(f"{i} {n / 1e6:.0f}" for i, n in sorted(people[y].items(), key=lambda v: -v[1])[:12]))
    print(len(units), "units,", len(cut), "cuts,", len(table("places.tsv")), "places,", len(towns), "towns' names")
    for name in sorted(os.listdir(HERE)):
        for r in table(name):
            if r.get("confidence") not in (None, "high", "medium", "low"):
                wrong(name, r["line"], "confidence", r["confidence"])
            if r.get("confidence") == "high" and re.fullmatch("(memory|ours|,|;| )*", r["source"]):
                wrong(name, r["line"], "from memory alone, and high")


def draw(args):
    import shapefile
    from PIL import Image, ImageDraw
    from shapely.geometry import shape, Polygon, LineString, box
    lands = {r["id"]: r["colour"] for r in table("countries.tsv")}
    cut = table("cuts.tsv")
    owner = {r["adm1"]: r for r in table("owners.tsv")}
    w, s, e, n = args.box
    wide, high = args.wide, int(args.wide * (n - s) / (e - w))
    img = Image.new("RGB", (wide, high), (200, 214, 222))
    d = ImageDraw.Draw(img)
    at = lambda p: ((p[0] - w) / (e - w) * wide, (n - p[1]) / (n - s) * high)

    def fill(g, who, holder):
        for part in getattr(g, "geoms", [g]):
            if part.geom_type != "Polygon" or part.area < 1e-5:
                continue
            hexed = lands.get(who) or "%06x" % (hash(who) & 0x7f7f7f | 0x606060)
            pts = [at(p) for p in part.exterior.coords]
            d.polygon(pts, fill="#" + hexed if who else "#ffffff", outline="#70706c")
            if holder:
                mask = Image.new("1", (wide, high))
                ImageDraw.Draw(mask).polygon(pts, fill=1)
                for x in range(-high, wide, 6):
                    lines.line((x, high, x + high, 0), fill=0)
                stripes = Image.new("RGB", (wide, high), "#" + (lands.get(holder) or "a02020"))
                pattern = Image.new("1", (wide, high))
                pd = ImageDraw.Draw(pattern)
                for x in range(-high, wide, 6):
                    pd.line((x, high, x + high, 0), fill=1, width=2)
                from PIL import ImageChops
                img.paste(stripes, (0, 0), ImageChops.logical_and(mask, pattern))
    lines = ImageDraw.Draw(Image.new("1", (1, 1)))
    view = box(w, s, e, n)
    for sr in shapefile.Reader(os.path.join(args.ne, "ne_10m_admin_1_states_provinces.shp"), encoding="utf-8").iterShapeRecords():
        b = sr.shape.bbox
        if b[0] > e or b[2] < w or b[1] > n or b[3] < s:
            continue
        g, r = shape(sr.shape.__geo_interface__).buffer(0).intersection(view), owner[sr.record["adm1_code"]]
        pieces = [(g, r["owner_" + args.year], r["holder_" + args.year])]
        for c in cut:
            if not any(c2 == r["adm1"] or c2[-1] == "*" and r["adm1"].startswith(c2[:-1]) for c2 in c["adm1"].split(";")):
                continue
            if not (c["owner_" + args.year] or c["holder_" + args.year]):
                continue
            pts = ring(c["points"])
            area = Polygon(pts).buffer(0) if c["form"] == "area" else LineString(pts).buffer(float(c["width_km"]) / 111)
            new = []
            for q, o, h in pieces:
                inside = q.intersection(area)
                if inside.is_empty:
                    new.append((q, o, h))
                    continue
                new += [(q.difference(area), o, h), (inside, c["owner_" + args.year] or o, c["holder_" + args.year] or ("" if c["owner_" + args.year] else h))]
            pieces = new
        for p in pieces:
            fill(*p)
    for r in table("places.tsv") + table("countries.tsv"):
        x, y = at((float(r["lon"]), float(r["lat"])))
        if 0 < x < wide and 0 < y < high:
            d.ellipse((x - 2, y - 2, x + 2, y + 2), fill="#202020")
            d.text((x + 4, y - 5), r["id"], fill="#202020")
    img.save(args.png)


if __name__ == "__main__":
    a = argparse.ArgumentParser()
    a.add_argument("--png"), a.add_argument("--ne"), a.add_argument("--year", default="1939")
    a.add_argument("--box", nargs=4, type=float, default=(-180, -60, 180, 84)), a.add_argument("--wide", type=int, default=1600)
    a = a.parse_args()
    check()
    if a.png:
        draw(a)
    print("all is well" if not bad else f"{bad} faults")
    sys.exit(bad > 0)

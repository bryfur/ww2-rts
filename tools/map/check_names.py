#!/usr/bin/env python3
"""List the places of a vector file that still show a modern name, largest first.

usage: check_names.py --vec europe.vec --src DIR (with vectors/cities1000.zip) [--min PEOPLE] [--all]
A place is suspect where the state of 1939 is not today's: "untouched" = no row in names_1939.tsv or the json and the name of
today is shown; "letters" = letters the owner's language does not have; "same" = the table says the name was the same then
(only with --all). It cannot judge towns that were Soviet then and now, or in a state that still holds them: the Russian spelling
or an unchanged border hides whether anybody looked. For those it only tells if a town the table drops is on the map. Exit code 1 if anything is untouched
or has wrong letters above --min people."""
import argparse, collections, io, json, math, os, re, struct, sys, unicodedata, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
HOME = {"Germany": "DE AT", "Danzig": "", "Poland": "PL", "Hungary": "HU", "Romania": "RO", "Italy": "IT VA SM", "Finland": "FI AX",
        "Estonia": "EE", "Latvia": "LV", "Lithuania": "LT", "Slovakia": "SK", "Yugoslavia": "RS HR BA MK ME SI XK", "Bulgaria": "BG"}
FOREIGN = {"Germany": "ąćęłńóśźżčďěňřšťůžýáéíúøåëő", "Danzig": "ąćęłńóśźż", "Poland": "ščžůěřäöüßýáéí", "Hungary": "čšžťľĺŕäôăâîșțşţ",
           "Romania": "čšžőűłó", "Italy": "čćšžđ", "Finland": "šžý"}


def same(s):
    return "".join(c for c in unicodedata.normalize("NFD", s.lower().replace("ł", "l").replace("đ", "d")) if c.isalnum())


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--vec", required=True), p.add_argument("--src", required=True)
    p.add_argument("--min", type=int, default=0), p.add_argument("--all", action="store_true")
    a = p.parse_args()
    from pyproj import CRS, Transformer
    back = Transformer.from_crs(CRS.from_proj4("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m +no_defs"), 4326, always_xy=True)
    d, at = open(a.vec, "rb").read(), 12

    def text():
        nonlocal at
        n = struct.unpack_from("<H", d, at)[0]
        at += 2 + n
        return d[at - n:at].decode()
    owner = {0: "?"}
    for _ in range(struct.unpack_from("<I", d, 8)[0]):
        i = d[at]
        at += 16
        owner[i] = text()
    n = struct.unpack_from("<I", d, at)[0]
    at += 4
    places = []
    for _ in range(n):
        x, y, people, rank, cap, own = struct.unpack_from("<ffIBBB", d, at)
        at += 15
        places.append((x, y, people, owner.get(own, "?"), text()))
    lon, lat = back.transform([q[0] for q in places], [q[1] for q in places])

    grid = collections.defaultdict(list)
    with zipfile.ZipFile(f"{a.src}/vectors/cities1000.zip") as z:
        for l in io.TextIOWrapper(z.open("cities1000.txt"), "utf-8"):
            c = l.rstrip("\n").split("\t")
            la, lo = float(c[4]), float(c[5])
            if 34 < la < 72 and -25 < lo < 60 and c[7] not in ("PPLX", "PPLH", "PPLQ", "PPLW"):
                grid[round(lo, 1), round(la, 1)].append((lo, la, c[0], c[1], c[8], int(c[14] or 0)))
    rows = [l.rstrip("\n").split("\t") for l in open(HERE + "/names_1939.tsv", encoding="utf-8") if l[0] != "#"][1:]
    table = {r[0]: r for r in rows}
    fix = json.load(open(HERE + "/names_1939.json"))["names"]
    bad = [r for r in rows if len(r) != 7 or not r[0].isdigit() or r[3] not in owner.values() or r[5] not in ("high", "medium", "low")]
    for r in bad:
        print("bad row", r)
    twice = [k for k, v in collections.Counter(r[0] for r in rows).items() if v > 1]
    if twice:
        print("two rows for", twice)

    found, seen, count = collections.defaultdict(list), set(), collections.Counter()
    for (x, y, people, own, name), lo, la in zip(places, lon, lat):
        near = [g for i in (-.1, 0, .1) for j in (-.1, 0, .1) for g in grid.get((round(lo + i, 1), round(la + j, 1)), [])]
        far = lambda g: math.hypot((g[0] - lo) * math.cos(math.radians(la)), g[1] - la) * 111
        near = [g for g in near if far(g) < 9]
        if not near:
            continue
        g = min(near, key=lambda g: far(g) - 1.5 * math.log10(g[5] + 1) * (far(g) > 0.3) - 100 * (far(g) <= 0.3))
        seen.add(g[2])
        if g[2] in table and not table[g[2]][2] and far(g) < 0.3:
            found["dropped by the table but on the map"].append((people, name, own, g[3]))
        if own not in HOME:
            continue
        abroad = g[4] not in HOME[own].split()
        if abroad:
            count[own] += 1
        if set(name.lower()) & set(FOREIGN.get(own, "")) and abroad:
            found["letters"].append((people, name, own, g[3]))
        elif abroad and same(name) == same(g[3]):
            k = "same" if g[2] in table or g[3] in fix else "untouched"
            found[k].append((people, name, own, g[3]))
    print(len(places), "places;", sum(count.values()), "where the state has changed since:",
          ", ".join(f"{k} {v}" for k, v in count.most_common()))
    fail = len(bad) + len(twice)
    for k in ("dropped by the table but on the map", "untouched", "letters") + (("same",) if a.all else ()):
        r = sorted(found[k], reverse=True)
        big = [q for q in r if q[0] >= a.min]
        print(f"\n{k}: {len(r)}" + (f", {len(big)} of at least {a.min} people" if a.min else ""))
        for people, name, own, now in big:
            print(f"  {people:8d}  {name}  ({own}; today {now})")
        fail += len(big) if k != "same" else 0
    sys.exit(1 if fail else 0)


if __name__ == "__main__":
    main()

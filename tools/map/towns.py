#!/usr/bin/env python3
"""How many people lived in each town about 1939: towns.py --src SRC --out DIR

Writes towns39.tsv (longitude, latitude, people then, people now, name, country, where the figure is from: table, a Wikidata item and its year, or ratio) and villages.npy (longitude, latitude of every
smaller place). From GeoNames (CC BY 4.0) for places, Wikidata (CC0) for people 1925-1950 and data/map/people_1939.tsv.
Towns without a figure get the usual ratio of towns of their size in the same country, or the guess below."""
import argparse, collections, io, math, os, re, statistics, zipfile
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
# Towns then to towns now, where too few are known. Rough values of ours from national urban growth.
GUESS = dict(PL=0.45, DE=0.75, FR=0.55, GB=0.75, IT=0.55, ES=0.35, PT=0.45, NL=0.45, BE=0.8, AT=0.7, CZ=0.65, SK=0.3, HU=0.6, RO=0.35, BG=0.3, UA=0.4, BY=0.3, RU=0.4, LT=0.4,
             LV=0.65, EE=0.55, FI=0.25, SE=0.45, NO=0.4, DK=0.6, GR=0.35, TR=0.12, RS=0.35, HR=0.4, BA=0.25, SI=0.4, AL=0.25, MK=0.25, CH=0.55, IE=0.5)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True)
    p.add_argument("--out", required=True)
    a = p.parse_args()
    known = collections.defaultdict(list)                       # rough square -> (lon, lat, people)
    cell = lambda lo, la: (math.floor(lo * 20), math.floor(la * 20))
    items = {}
    for l in open(a.src + "/history/wikidata_people.tsv"):
        f = l.rstrip("\n").split("\t")
        if len(f) != 5:                                         # an error message in the middle of an answer
            continue
        c, i, n, y, pt = f
        m = re.search(r"Point\(([-\d.eE]+) ([-\d.eE]+)\)", pt)
        n = re.match(r"\"?\+?([\d.]+)", n)
        y = int(re.search(r"\d{4}", y).group())
        if not m or not n:
            continue
        away = abs(y - 1939) + (0 if y <= 1941 else 1.5)         # after the war many towns had changed
        if i not in items or away < items[i][0]:
            items[i] = (away, float(m[1]), float(m[2]), float(n[1]), y)
    for i, (_, lo, la, n, y) in items.items():
        known[cell(lo, la)].append((lo, la, n, f"{i.strip('<>').rsplit('/', 1)[-1]} {y}"))
    exact = {}                                                  # by the place's number at GeoNames
    for l in open(a.src + "/history/wikidata_ids.tsv"):
        g, i, n, y = l.rstrip("\n").split("\t")
        n, y = float(re.match(r'"?\+?([\d.]+)', n)[1]), int(re.search(r"\d{4}", y).group())
        away = abs(y - 1939) + (0 if y <= 1941 else 1.5)
        if g not in exact or away < exact[g][0]:
            exact[g] = (away, n, f"{i} {y}")
    towns, villages = [], []
    with zipfile.ZipFile(a.src + "/history/allCountries.zip") as z:
        for row in z.open("allCountries.txt"):
            c = row.split(b"\t")
            if c[6] != b"P" or c[7] in (b"PPLX", b"PPLH", b"PPLQ", b"PPLW", b"PPLCH"):
                continue
            la, lo = float(c[4]), float(c[5])
            if not (34 < la < 72 and -25 < lo < 60):
                continue
            n = int(c[14] or 0)
            if n >= 1000:
                towns.append([lo, la, n, c[8].decode(), c[1].decode(), c[0].decode()])
            else:
                villages.append((lo, la))
    hand = []
    for file in ("people_1939.tsv", "census_1939.tsv", "census_1939_su.tsv"):         # ours first
        for l in open(HERE + "/../../data/map/" + file):
            if not l.startswith(("#", "name\t")):
                h = l.rstrip("\n").split("\t")
                hand.append((float(h[1]), float(h[2]), int(h[3]), "table: " + h[4], h[0], 0.05 if file.startswith("people") else 0.004))
    towns.sort(key=lambda t: -t[2])
    is_town = {(t[4], round(t[0], 3), round(t[1], 3)) for t in towns}
    used = set()
    ratios = collections.defaultdict(list)
    for t in towns:
        lo, la, n, _, name, number = t
        del t[5:]
        k = math.cos(math.radians(la))
        got = [h for h in hand if h not in used and math.hypot((h[0] - lo) * k, h[1] - la) < h[5] and (h[5] < 0.01 or n > h[2] * 0.2 or h[4] == name) and (h[4] == name or (h[4], round(h[0], 3), round(h[1], 3)) not in is_town)]
        if got:
            h = min(got, key=lambda h: (h[4] != name, math.hypot((h[0] - lo) * k, h[1] - la)))
            used.add(h)
            t += [h[2], h[3]]
            if h[4] == name and h[5] > 0.01:
                t[0], t[1] = h[0], h[1]                         # our table may know the place better too
            continue
        if number in exact and n * 0.02 < exact[number][1] < n * 4:
            t += [exact[number][1], "by number " + exact[number][2]]
            if exact[number][1] > 400:
                ratios[t[3], min(4, int(math.log10(n)))].append(exact[number][1] / n)
            continue
        best, reach, of = None, 0.035, ""
        x, y = cell(lo, la)
        for i in (-1, 0, 1):
            for j in (-1, 0, 1):
                for u, v, m, w in known.get((x + i, y + j), ()):
                    d = math.hypot((u - lo) * k, v - la)
                    if d < reach and n * 0.04 < m < (n * 1.3 if n > 8000 else n * 4 + 500):
                        best, reach, of = m, d, w
        t += [best, of]
        if best:
            ratios[t[3], min(4, int(math.log10(n)))].append(best / n)
    mid = {k: statistics.median(v) for k, v in ratios.items() if len(v) >= 12}
    figures = sum(t[5] is not None for t in towns)
    with open(a.out + "/towns39.tsv", "w") as f:
        f.write("lon\tlat\tpeople\tnow\tname\tcountry\tfrom\n")
        for lo, la, n, cc, name, m, of in towns:
            if m is None:
                g = GUESS.get(cc, 0.4) * (1.0 if n >= 10000 else 1.35)
                of = "ratio"
                m = n * min(1.1, min(max(mid.get((cc, min(4, int(math.log10(n)))), g), g * 0.6), g * 1.5))      # (samples are small)
            f.write(f"{lo}\t{la}\t{round(m)}\t{n}\t{name}\t{cc}\t{of}\n")
    np.save(a.out + "/villages.npy", np.array(villages, np.float32))
    print(f"{len(towns)} towns, {figures} with a figure of their own, {len(villages)} smaller places; ratios by country known:", len(mid))
    print({k[0] + "e" + str(k[1]): round(v, 2) for k, v in sorted(mid.items())})


if __name__ == "__main__":
    main()

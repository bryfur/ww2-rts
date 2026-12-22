#!/usr/bin/env python3
"""People of Soviet towns by the census of 17 January 1939: census_su.py --rsfsr ru39.html --book nh70.col --places allCountries.zip --out data/map/census_1939_su.tsv

rsfsr: www.demoscope.ru/weekly/ssp/rus_pop_39_3.php, every town of the Russian republic (Russian State Archive of the Economy, final result).
book: Narodnoe khozyaistvo SSSR v 1970 g. (istmat.org), pages turned to text by columns.py: towns of over 50,000 in 1970, thousands of people in 1939, for the west in its later
borders. Figures are facts and free. Names are matched with the Russian ones of GeoNames."""
import argparse, collections, html, io, re, zipfile

p = argparse.ArgumentParser()
for a in ("rsfsr", "book", "places", "out"): p.add_argument("--" + a, required=True)
a = p.parse_args()
key = lambda s: re.sub(r"[^а-я]", "", s.lower().replace("ё", "е"))
towns = collections.defaultdict(set)                            # key -> {(people, source)}
t = html.unescape(re.sub(r"<[^>]*>", " ", open(a.rsfsr, encoding="cp1251", errors="replace").read()))
text = re.sub(r"\s+", " ", t)
for m in re.finditer(r"\b(?:г|рп|пгт|дп|кп)\s?\.?\s?([А-ЯЁ][А-Яа-яЁё\- ]{2,30}?)\s*(?:\([^)]*\))? (\d{4,7}) (\d{3,7}) (\d{3,7})\b", text):
    n, x, y = int(m[2]), int(m[3]), int(m[4])
    if n == x + y and n >= 5000: towns[key(m[1])].add((n, "Soviet census of 17 January 1939 (demoscope.ru)"))
book = {}
for l in open(a.book, encoding="utf-8"):
    m = re.match(r"\s*([А-ЯЁ][А-Яа-яЁё\s\-*]+?)(?:\s*\([^)]*\))?[\s.,_]*?\s(\d{1,3}(?: \d{3})?)\s{2,}(\d{1,3}(?: \d{3})?)\s{2,}(\d{1,3}(?: \d{3})?)(?:\s{2,}\d.*)?$", l.rstrip())
    if m:
        v = [int(x.replace(" ", "")) * 1000 for x in m.groups()[1:]]
        if 50000 <= v[2] and v[0] < v[2] * 1.6 and key(m[1]) not in book: book[key(m[1])] = v[0]
print(len(towns), "names in the Russian table,", len(book), "in the book")
places = []
with zipfile.ZipFile(a.places) as z:
    for row in io.TextIOWrapper(z.open("allCountries.txt"), encoding="utf-8"):
        c = row.split("\t")
        if c[6] != "P" or c[7] in ("PPLX", "PPLH", "PPLQ", "PPLW", "PPLCH") or c[8] not in ("RU", "UA", "BY", "LT", "LV", "EE", "MD", "GE", "AM", "AZ", "KZ") or int(c[14] or 0) < 5000: continue
        if not (34 < float(c[4]) < 72 and 19 < float(c[5]) < 60): continue
        places.append((int(c[14]), c[1], float(c[5]), float(c[4]), c[8], [key(x) for x in c[3].split(",") if re.search("[А-Яа-я]", x)]))
places.sort(reverse=True)
used, out = set(), []
for n, name, lo, la, cc, keys in places:
    got = None
    if cc == "RU":
        for k in keys:
            for v, s in sorted(towns.get(k, ()), reverse=True):
                if (k, v) not in used and 0.03 * n < v < 3 * n: got = (v, s); used.add((k, v)); break
            if got: break
    if not got:
        for k in keys:
            if k in book and k not in used and n > 25000: got = (book[k], "Narodnoe khozyaistvo SSSR 1970, thousands of 1939"); used.add(k); break
    if got: out.append((name, lo, la, *got, n))
with open(a.out, "w", encoding="utf-8") as f:
    f.write("# People of Soviet towns in 1939, by tools/map/census_su.py; names and places from GeoNames (CC BY 4.0). The towns west of the border of 1939 are estimates of the Soviet office.\nname\tlon\tlat\tpeople\tsource\n")
    for r in out: f.write("\t".join(map(str, r[:5])) + "\n")
print(len(out), "towns;", "odd:", ", ".join(f"{r[0]} {r[3]}/{r[5]}" for r in out if r[3] > 1.3 * r[5]))
have = {r[0] for r in out}
print("missing:", ", ".join(f"{q[1]} {q[4]} {q[0]}" for q in places if q[0] > 80000 and q[1] not in have))

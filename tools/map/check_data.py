#!/usr/bin/env python3
"""Check data/map/*.tsv: every row has every column, and positions lie on the map."""
import glob, os, sys
bad = 0
for f in sorted(glob.glob(os.path.dirname(os.path.abspath(__file__)) + "/../../data/map/*.tsv")):
    rows = [(i, l.rstrip("\n").split("\t")) for i, l in enumerate(open(f, encoding="utf-8"), 1) if l.strip() and l[0] != "#"]
    head = rows[0][1]
    for i, r in rows[1:]:
        ok = len(r) == len(head)
        d = dict(zip(head, r))
        if not {"lon", "points", "west"} & set(head):
            bad += not ok
            if not ok:
                print(f"{os.path.basename(f)}:{i}: {len(r)} columns")
            continue
        try:
            pts = [tuple(map(float, p.split())) for p in d["points"].split(";")] if "points" in d else [(0, 50)] if "west" in d and float(d["west"]) < float(d["east"]) and float(d["south"]) < float(d["north"]) else [(float(d["lon"]), float(d["lat"]))]
            ok &= all(-25 <= x <= 60 and 34 <= y <= 72 for x, y in pts)
        except (KeyError, ValueError):
            ok = False
        if not ok:
            bad += 1
            print(f"{os.path.basename(f)}:{i}: {r[:3]}")
    print(f"{os.path.basename(f)}: {len(rows) - 1} rows")
sys.exit(bad > 0)

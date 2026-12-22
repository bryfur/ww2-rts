#!/usr/bin/env python3
"""The dockyards of the countries beside Germany: harbours_west.py out/water-new.txt [check]

Writes data/map/harbours_west.tsv (columns of harbours.tsv), the rows of data/map/cores_docks.tsv and prints rows for shores_1939.tsv.
Drawn by hand along the water of the game's own map (ESA WorldCover 2021) in cells of 5 m from the south-west corner of each box, as in
tools/assets/build/harbour_table.py, whose functions do the rest; land lies on the left hand of a line. What stood where is general knowledge, no plan was measured.
The boxes: tools/dev/run out/water DATA 5 Portsmouth -1.1310 50.7880 -1.0830 50.8260 Toulon 5.8750 43.0880 5.9550 43.1260 > out/water-new.txt"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../assets/build"))
import harbour_table as T, shoreline
W, G, K = T.W, T.G, T.K
H = {}
H["Portsmouth"] = ("Portsmouth", [
    ("Quay_1", [(353, 432), (346, 402), (344, 394)], "", W + ": west wall of the dockyard"),
    ("Quay_1", [(341, 379), (336, 363), (334, 346)], "", W + ": South Railway Jetty"),
    ("Quay_1", [(377, 508), (366, 470), (356, 437)], "", W + ": west wall, to the north corner"),
    ("Quay_1", [(441, 500), (430, 506), (404, 512), (383, 518)], "", W + ": north corner"),
    ("Quay_1", [(482, 466), (453, 473)], "", W + ": tidal basin, south side"),
    ("Quay_2", [(522, 549), (552, 530), (601, 497)], "", W + ": the great basins of 1876, north side; their inner walls of 1939 are not drawn"),
    ("Quay_2", [(592, 461), (585, 421)], "", W + ": the great basins, east side"),
    ("Quay_2", [(582, 420), (560, 432), (515, 446)], "", W + ": the great basins, south side"),
    ("Quay_2", [(513, 451), (518, 490), (524, 513)], "", W + ": the great basins, west side"),
    ("Quay_1", [(417, 442), (419, 468), (428, 489)], "", W + ": Steam Basin, west side"),
    ("Quay_1", [(443, 488), (440, 462), (437, 445)], "", W + ": Steam Basin, east side"),
    ("Quay_1", [(364, 412), (365, 430)], "", W + ": first basin, west side"),
    ("Quay_1", [(379, 431), (378, 412)], "", W + ": first basin, east side"),
    ("Jetty_1", [(384, 334), (350, 331)], "", W + ": pier of the harbour station")],
 dict(cranes=[(1, 0, 60, 2), (5, 0, 110, 4), (6, 0, 90, 1), (7, 1, 100, 2), (8, 0, 100, 3), (9, 0, 80, 2)], sheds=[(2, 0, 90, 3), (3, 1, 90, 1), (5, 1, 85, 3), (7, 1, 90, 2)],
  single=[("Lock_1", 493, 526, -11, "", G + ": C lock, from the tidal basin to the great basins"), ("Lock_1", 493, 508, -11, "", G + ": D lock"),
          ("DryDock_1", 497, 493, -11, "", G + ": dock 14 or 15"), ("DryDock_1", 497, 480, -11, "", G + ": dock 14 or 15"),
          ("DryDock_1", 474, 447, 172, "", G + ": docks between the Steam Basin and the great basins"), ("DryDock_1", 402, 422, 180, "", G + ": the old docks at the first basin; ours is much too long"),
          ("Slip_1", 359, 386, 10, "", G + ": slip 5"), ("CraneHammer_1", 590, 445, -100, "1912", G + ": the great crane at the fitting-out basin")],
  berths=[(336, 363, 253, "quay left", 230, 10, "South Railway Jetty"), (570, 517, -34, "quay left", 230, 10, "great basins"), (541, 438, 162, "quay left", 180, 10, "great basins"), (516, 475, 80, "quay left", 150, 9, "great basins"),
          (406, 511, 166, "quay left", 110, 8, "north corner"), (418, 465, 85, "quay left", 90, 7, "Steam Basin"), (290, 470, 95, "buoy", 230, 11, "in the harbour"), (305, 590, 95, "buoy", 230, 11, "in the harbour"),
          (330, 700, 100, "buoy", 190, 9, "in the harbour"), (430, 610, 160, "buoy", 120, 7, "Fountain Lake")]))
H["Toulon"] = ("Toulon", [
    ("Quay_1", [(502, 717), (521, 732), (532, 731)], "", W + ": Milhaud"), ("Quay_1", [(672, 729), (697, 747)], "", W + ": Milhaud, east end"),
    ("Jetty_1", [(541, 733), (541, 683)], "", W + ": Milhaud, first pier"), ("Jetty_1", [(566, 733), (566, 689)], "", W + ": Milhaud, second pier"), ("Jetty_1", [(589, 733), (589, 689)], "", W + ": Milhaud, third pier"),
    ("Jetty_1", [(614, 731), (614, 700)], "", W + ": Milhaud, fourth pier"), ("Jetty_1", [(640, 731), (640, 701)], "", W + ": Milhaud, fifth pier"),
    ("Quay_1", [(814, 764), (846, 765)], "", W + ": Castigneau, south front"), ("Quay_1", [(846, 806), (846, 831)], "", W + ": Castigneau basin, west side"),
    ("Quay_1", [(944, 781), (910, 781), (874, 783)], "", W + ": Castigneau basin, south side"), ("Quay_1", [(869, 776), (868, 735), (869, 692)], "", W + ": west face of the point between the basins"),
    ("Quay_1", [(872, 687), (929, 687)], "", W + ": south face of the point"), ("Quay_1", [(934, 692), (944, 707), (950, 724)], "", W + ": east face of the point"),
    ("Quay_1", [(1003, 797), (1014, 778), (1028, 768), (1030, 750)], "", W + ": Darse Vieille, the town's quay"), ("Quay_1", [(983, 742), (996, 752), (1003, 768)], "", W + ": Darse Vieille, west side"),
    ("Quay_1", [(735, 850), (742, 880)], "", W + ": Missiessy, west side"), ("Quay_1", [(759, 868), (751, 835), (742, 808)], "", W + ": Missiessy, east side"),
    ("Quay_1", [(250, 543), (215, 541), (190, 541)], "", W + ": La Seyne, yard of the Forges et Chantiers"),
    ("Breakwater_1", [(873, 377), (856, 296), (836, 230), (819, 163)], "", K + ": the great mole of 1882; two of its rocks show on the map")],
 dict(cranes=[(7, 0, 70, 2), (8, 0, 60, 2), (9, 0, 100, 3), (10, 0, 110, 4), (11, 0, 100, 2), (17, 0, 90, 3)], sheds=[(9, 0, 90, 3), (10, 0, 90, 4), (15, 0, 90, 1)],
  single=[("DryDock_1", 827, 801, 180, "1927", W + ": the great Vauban docks, 420 m long"), ("DryDock_1", 791, 801, 180, "1927", W + ": the great Vauban docks, inner half"),
          ("DryDock_1", 827, 789, 180, "1927", G + ": the second of them"), ("DryDock_1", 791, 789, 180, "1927", G + ": the second of them, inner half"),
          ("Slip_1", 262, 523, -90, "", W + ": La Seyne"), ("Slip_1", 275, 523, -90, "", G + ": La Seyne"), ("Slip_1", 288, 523, -90, "", W + ": La Seyne"), ("CraneHammer_1", 205, 539, 180, "", G + ": La Seyne"),
          ("CraneHammer_1", 868, 750, -90, "", G + ": Castigneau"), ("MoleLight_1", 873, 377, 0, "", K), ("MoleLight_2", 819, 163, 0, "", K)],
  berths=[(868, 735, 270, "quay left", 220, 11, "arsenal"), (900, 687, 0, "quay left", 210, 11, "arsenal"), (908, 781, 180, "quay left", 180, 9, "Castigneau basin"), (846, 819, 90, "quay left", 110, 8, "Castigneau basin"),
          (747, 822, 252, "quay left", 110, 7, "Missiessy"), (226, 541, 180, "quay left", 110, 7, "La Seyne, fitting out"),
          (553, 707, 270, "buoy", 200, 10, "Milhaud, between the piers"), (577, 707, 270, "buoy", 200, 10, "Milhaud, between the piers"), (700, 620, 80, "buoy", 240, 12, "inner roads"), (720, 500, 80, "buoy", 240, 12, "inner roads"), (600, 560, 60, "buoy", 190, 11, "inner roads")]))
SHORES = [("yard", "Portsmouth", "Portsmouth, between the basins", [(459, 534), (459, 503), (484, 499), (483, 466), (511, 461), (514, 490), (524, 512), (530, 529), (496, 542), (468, 539)], "locks and docks are models; today's docks lay under water in the picture"),
          ("land", "Toulon", "Toulon, Bregaillon", [(318, 818), (330, 866), (360, 866), (388, 836), (420, 840), (472, 808), (500, 780), (468, 742), (452, 716), (452, 742), (432, 762), (400, 782), (372, 806)], "basins dug after the war; the shore of 1939 is a guess"),
          ("yard", "Toulon", "Toulon, Vauban docks", [(772, 808), (845, 808), (845, 772), (772, 772)], "the docks are models"),
          ("yard", "Toulon", "Toulon, arsenal", [(871, 690), (929, 690), (950, 728), (950, 766), (940, 778), (873, 780)], "ground of the arsenal"),
          ("water", "Toulon", "Toulon, before Milhaud", [(530, 668), (672, 668), (672, 727), (530, 727)], "the piers are models"),
          ("water", "Toulon", "Toulon, before Castigneau", [(780, 730), (815, 730), (815, 762), (780, 762)], "ships that lay there in 2021"),
          ("water", "Toulon", "Toulon, roads", [(752, 668), (778, 668), (778, 714), (752, 714)], "ships that lay there in 2021"),
          ("water", "Toulon", "Toulon, roads before Milhaud", [(422, 680), (444, 680), (444, 700), (422, 700)], "ships that lay there in 2021"),
          ("yard", "Portsmouth", "Portsmouth, yard by the west wall", [(357, 438), (379, 512), (426, 502), (415, 470), (413, 441)], "ground of the dockyard"),
          ("yard", "Portsmouth", "Portsmouth, yard by the railway jetty", [(337, 348), (340, 378), (347, 400), (352, 406), (420, 406), (400, 350)], "ground of the dockyard")]
CORES = [("inner", "Portsmouth", 560, 330, 950, 700, 80, "general knowledge: Landport and Portsea, rough"), ("old", "Portsmouth", 400, 165, 330, 230, 60, "general knowledge: Old Portsmouth, rough"),
         ("works", "Portsmouth", 445, 440, 740, 430, 60, "general knowledge: the dockyard within its wall, rough"),
         ("inner", "Toulon", 1010, 905, 1150, 520, 0, "general knowledge: the town of the 19th century north of the old one, rough"), ("old", "Toulon", 1050, 830, 330, 200, 0, "general knowledge: the old town behind the Darse Vieille, rough"),
         ("works", "Toulon", 865, 775, 700, 480, 0, "general knowledge: arsenal, rough"), ("works", "Toulon", 230, 505, 420, 190, 0, "general knowledge: yard of La Seyne, rough")]
if __name__ == "__main__":
    F = shoreline.boxes(sys.argv[1])
    F = {k: v for k, v in F.items() if k in H}
    T.H = H
    R = list(T.rows(F))
    at = lambda box, x, y: "%.6f %.6f" % T.unproject(F[box][2] + 5 * x, F[box][3] + 5 * y)
    with open("data/map/harbours_west.tsv", "w") as f:
        f.write("# Dockyards beside Germany's, in the columns of harbours.tsv. Written by tools/map/harbours_west.py: along the water of today's land cover, the rest from general knowledge; no plan was measured.\nkind\tharbour\tmodel\tpoints\tturn\tlength\tdepth\tyear\tsource\n")
        for r, *_ in R: f.write("\t".join(map(str, r)) + "\n")
    with open("data/map/cores_docks.tsv", "w") as f:
        f.write("# Quarters of the towns by those dockyards, in the columns of cores.tsv; a town that has a row here has no other heart. Written by tools/map/harbours_west.py.\nkind\tcity\tlon\tlat\thalf_length\thalf_width\tbearing\tgrid\tpeople\tsource\tstem\n")
        for k, c, x, y, a, b, t, s in CORES: f.write("\t".join([k, c, *at(c, x, y).split(), str(a), str(b), str(t), "", "", s, ""]) + "\n")
    p = "data/map/shores_1939.tsv"
    names = {s[2] for s in SHORES}
    old = [l for l in open(p) if l.split("\t")[1:2] == [] or l.split("\t")[1] not in names]
    with open(p, "w") as f:
        f.writelines(old)
        for kind, box, name, pts, note in SHORES: f.write("\t".join([kind, name, ";".join(at(box, *q) for q in pts), note]) + "\n")
    print(len(R), "rows")
    if "check" in sys.argv:
        from PIL import Image, ImageDraw
        import math
        SIZE = {"CraneQuay_1": (10, 11), "HarbourShed_1": (60, 26), "Slip_1": (150, 26), "DryDock_1": (180, 34), "Lock_1": (110, 24), "CraneHammer_1": (14, 14), "berth": (0, 18)}
        for box, (w, h, _, _, _, g) in F.items():
            k = 3
            im = Image.new("RGB", (w, h)); im.putdata([(60, 90, 170) if c else (190, 190, 170) for r in g[::-1] for c in r]); im = im.resize((w * k, h * k), 0); d = ImageDraw.Draw(im); P = lambda x, y: (x * k, (h - y) * k)
            for kind, b, _, pts, _ in SHORES:
                if b == box: d.polygon([P(*q) for q in pts], outline=(255, 160, 0))
            for r, b, q in R:
                if b != box: continue
                if isinstance(q, list): d.line([P(*c) for c in q], fill=(255, 40, 40), width=4); continue
                m, x, y, t = q; a, c = SIZE.get(m, (12, 12)); a = r[5] if m == "berth" else a; co, si = math.cos(math.radians(t)), math.sin(math.radians(t)); o = 0 if r[2] == "buoy" else -9 if m == "berth" else 0
                d.polygon([P(x + (u * co - (v + o) * si) / 5, y + (u * si + (v + o) * co) / 5) for u, v in ((-a / 2, -c / 2), (a / 2, -c / 2), (a / 2, c / 2), (-a / 2, c / 2))], outline=(255, 255, 0) if m == "berth" else (20, 120, 20), width=2)
            im.save(f"shots/west_{box}.png"); print(box, im.size)

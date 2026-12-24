#!/usr/bin/env python3
# Writes data/map/landmarks.tsv (plain python, from the root of the tree). Positions are Wikidata's (CC0) or say what they are; the sources of sizes stand in landmarks.py.
import math
rows = []
# ---- the ring of barracks at Modlin, traced on the plan 1:7500 of the municipal register of monuments, scanned at 130 dots an inch; y runs down
PX = 25.4 / 130 / 1000 * 7500; MID = (565, 440); LON, LAT = 20.6808, 52.43735                      # Wikidata Q33385251, taken as the middle of the ring
RING = [(285, 628), (272, 572), (300, 535), (575, 275), (750, 240), (778, 262), (850, 412), (855, 440), (665, 520), (355, 605)]
kx, ky = 111320 * math.cos(math.radians(LAT)), 111200
geo = lambda x, y: (f'{LON + (x - MID[0]) * PX / kx:.6f}', f'{LAT - (y - MID[1]) * PX / ky:.6f}'); SRC = 'traced on the plan of the municipal register of monuments, set on Wikidata Q33385251; about 100 m uncertain'; whole = 0
for i, (a, b) in enumerate(zip(RING, RING[1:])):                        # clockwise from the south-west corner; the court lies on the right, where the front (-y) looks
    L = math.dist(a, b) * PX; whole += L; n = max(1, round(L / 50)); t = math.degrees(math.atan2(-(b[1] - a[1]), b[0] - a[0])) % 360
    if L < 45: continue
    for k in range(n):
        f = (k + .5) / n; m, h = ('ModlinBarracks_2', 14) if i == 7 and k < 4 else ('ModlinGate_1', 11) if (i, k) in ((8, n - 2), (3, n // 2), (5, n // 2)) else ('ModlinBarracks_1', 10)
        rows.append(('building', f'Modlin, barracks {len(rows) + 1}', 'Landmark_' + m, *geo(a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f), f'{t:.1f}', 30, 50, 20, h, '', SRC))
print(f'the ring measures {whole:.0f} m, {len(rows)} pieces')
for n, x, y in (('Tartar', 276, 590), ('Red', 764, 250), ('White', 853, 428)): rows.append(('building', f'Modlin, {n} Tower', 'Landmark_ModlinTower_1', *geo(x, y), '20.0', 15, 18, 18, 27, '', SRC))
# ---- the others: name, model, lon, lat, turn, clear, length, depth, height, source
W = 'Wikidata '
T = [('Jasna Góra', 'JasnaGora_1', 19.097222, 50.8125, 0, 110, 163, 155, 106, W + 'Q573920; fortress 130 x 104 m, tower 106 m: pl.wikipedia; turn: estimate'),
     ('Royal Castle, Warsaw', 'RoyalCastle_1', 21.014167, 52.247778, 285, 75, 108, 108, 60, W + 'Q756098; front 90 m, tower 60 m: en.wikipedia; turn: estimate'),
     ('Prudential, Warsaw', 'Prudential_1', 21.01278, 52.23556, 70, 32, 34, 55, 67, 'en.wikipedia; size: S. Bryła 1934; turn: estimate'),
     ('Great Synagogue, Warsaw', 'SynagogueWarsaw_1', 21.002398, 52.244585, 0, 38, 30, 64, 37, W + 'Q1548454; size: pl.wikipedia; turn: estimate'),
     ('Polish post office, Danzig', 'DanzigPost_1', 18.656861, 54.355083, 20, 38, 62, 16, 22, W + 'Q30609098; size and turn: estimate from photographs of 1939'),
     ('Westerplatte, new barracks', 'WesterplatteBarracks_1', 18.671389, 54.4070, 90, 28, 42, 26, 10, 'size: measured drawings of Kowalski and Samól 2024; place: estimate, near Wikidata Q517081'),
     ('Westerplatte, guardhouse 1', 'WesterplatteGuardhouse_1', 18.675985, 54.406035, 30, 10, 9, 8, 7, W + 'Q9371286, where it stands since it was moved in 1967; size and turn: estimate'),
     ('Wawel, castle', 'WawelCastle_1', 19.9372, 50.0541, 0, 52, 90, 80, 46, 'from ' + W + 'Q18820; size and turn: estimate'), ('Wawel, cathedral', 'WawelCathedral_1', 19.935417, 50.054639, 0, 34, 63, 45, 67, W + 'Q638519; size and turn: estimate'),
     ('Modlin, granary', 'ModlinGranary_1', 20.6895, 52.4335, 30, 80, 150, 34, 28, 'estimate: on the point between Narew and Vistula'),
     ('New Synagogue, Częstochowa', 'SynagogueCzestochowa_1', 19.122238, 50.814062, 0, 22, 21, 36, 28, W + 'Q1446599; size and turn: estimate'),
     ('Great Synagogue, Łódź', 'SynagogueLodz_1', 19.454, 51.77, 270, 26, 28, 38, 42, W + 'Q1548447; west front: pl.wikipedia; size: estimate'),
     ('Synagogue, Zabłudów', 'SynagogueZabludow_1', 23.3345, 53.0159, 0, 14, 21, 19, 18, W + 'Q9350212; height 18 m: pl.wikipedia; turn: estimate'), ('Synagogue, Wołpa', 'SynagogueWolpa_1', 24.367, 53.366, 0, 16, 25, 20, 17, 'size: pl.wikipedia; place: the town, estimate'),
     ('St Michael, Wieluń', 'WielunChurch_1', 18.570981, 51.2199, 0, 26, 42, 20, 41, W + 'Q11747240; size: estimate')]
a = math.atan2((52.23601 - 52.23492) * 111.2, (21.04141 - 21.03624) * 68.2)                         # the bridge runs from its viaduct (Q106768049) to its middle (Q2340139)
for s, n in ((1, 'north'), (-1, 'south')): x, y = -253 * math.cos(a) - math.sin(a) * s * 15.5, -253 * math.sin(a) + math.cos(a) * s * 15.5; T.append((f'Poniatowski bridge, {n} turret', 'PoniatowskiTurret_1', round(21.04141 + x / 68200, 6), round(52.23601 + y / 111200, 6), round(math.degrees(a) + (180 if s > 0 else 0), 1), 8, 14, 8, 18, 'computed from two Wikidata points of the bridge and its length'))
rows += [('building', n, 'Landmark_' + m, *q[:7], '', q[7]) for n, m, *q in T]
rows += [('bridge', 'Poniatowski bridge, Warsaw', 'SpanPoniatowski', 21.04141, 52.23601, '', '', 506, '', '', 8, W + 'Q2340139; piers PierPoniatowski; in truth 32, 55, 68, 80, 68, 58, 58 and 38 m'), ('bridge', 'Kierbedź bridge, Warsaw', 'SpanKierbedz', 21.022, 52.24925, '', '', 474, '', '', 6, W + 'Q317211; piers PierKierbedz; spans 3 and 4 are SpanKierbedzMid, rebuilt taller in 1916')]
# ---- great cities, always behind the rows above (a Thing on the map knows its landmark by number, and wars are saved): cities_table.py
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cities_table import rows as cities; rows += cities()
with open('data/map/landmarks.tsv', 'w') as f:
    f.write("# Single buildings known by name, and bridges with parts of their own. Written by tools/assets/build/landmarks_table.py; models: tools/assets/build/landmarks.py.\n# turn: degrees counter-clockwise from east to the model's x axis. clear: metres kept free round it. length, depth, height: metres. spans: of a bridge its arches; of a building FROM..TO, if it did not always stand there: the first day it does and the first it does not, counted from 1 January 1936.\nkind\tname\tmodel\tlon\tlat\tturn\tclear\tlength\tdepth\theight\tspans\tsource\n")
    f.writelines('\t'.join(map(str, r)) + '\n' for r in rows)
print(len(rows), 'rows')

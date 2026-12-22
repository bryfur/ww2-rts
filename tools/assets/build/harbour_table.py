#!/usr/bin/env python3
# Writes data/map/harbours.tsv: python3 tools/assets/build/harbour_table.py, from out/water.txt (see water.cpp), which gives each harbour its frame; `check` as argument draws the lines into shots/harb_NAME.png.
# The lines below are drawn by hand along the edge of the water of the game's own map (ESA WorldCover 2021), in cells of 5 m from the south-west corner of each box, then fitted to it (snapped), land on the left hand.
# What was not there in 1939 is left out as far as we know it. YEAR: when it was built, if known; empty: there on 1 January 1936.
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import shoreline
W = 'drawn along the water of ESA WorldCover'; G = 'place guessed'; K = 'general knowledge, not measured'
H = {}
H['Danzig'] = ('Neufahrwasser', [
  ('Quay_1', [(1008, 1170), (1035, 1182), (1050, 1215), (1056, 1240), (1049, 1282), (1027, 1301), (978, 1308), (870, 1338), (853, 1346), (836, 1385), (815, 1412)], '', W + ': harbour canal, left bank'),
  ('Quay_1', [(800, 1408), (760, 1386), (727, 1366), (707, 1370)], '', W + ': harbour basin, south side'), ('Quay_1', [(706, 1376), (740, 1391), (785, 1412), (802, 1440)], '', W + ': harbour basin, north side'),
  ('Quay_2', [(836, 1458), (852, 1451), (905, 1437)], '', W + ': ammunition basin of the Westerplatte'), ('Quay_2', [(906, 1424), (858, 1427)], '', W + ': ammunition basin of the Westerplatte'),
  ('QuayTimber_1', [(856, 1396), (884, 1365), (930, 1356), (1000, 1338), (1050, 1328), (1074, 1306), (1090, 1278)], '', W + ': canal, bank of the Westerplatte'),
  ('Mole_1', [(800, 1604), (812, 1570), (828, 1514)], '', W + ': east mole'), ('Mole_1', [(812, 1440), (795, 1476)], '', G + ': west mole'),
  ('Quay_1', [(612, 494), (590, 524), (577, 542), (580, 610), (572, 660), (562, 690)], '', W + ': shipyards at the Dead Vistula'), ('Quay_1', [(973, 853), (962, 880), (946, 960), (936, 990)], '', W + ': Kaiserhafen, west side')],
 dict(cranes=[(0, 5, 150, 11), (2, 1, 100, 4)], sheds=[(0, 6, 90, 5), (1, 0, 90, 2), (2, 1, 90, 2)], single=[('Lighthouse_1', 806, 1399, 0, '1894', G + ': by the harbour canal'), ('MoleHead_1', 798, 1610, 90, '', W), ('MoleLight_2', 798, 1610, 0, '', W), ('MoleHead_1', 794, 1481, 90, '', G), ('MoleLight_1', 794, 1481, 0, '', G),
   ('CraneHammer_1', 570, 575, -90, '', G + ': Schichau yard'), ('Slip_1', 563, 640, 180, '', G + ': Schichau yard'), ('Slip_1', 563, 631, 180, '', G + ': Schichau yard'), ('FloatingDock_1', 598, 570, 92, '', G + ': Danziger Werft'), ('Buoy_1', 770, 1640, 0, '', G), ('Buoy_2', 818, 1650, 0, '', G)],
  berths=[(962, 1310.7, 164, 'quay left', 170, 9, 'opposite the Westerplatte, where Schleswig-Holstein lay from 25 August 1939; the exact place on the quay is a guess'), (900, 1329.7, 164, 'quay left', 150, 8, ''), (757, 1384.5, 209, 'quay left', 110, 7, ''), (745, 1393.3, 26, 'quay left', 110, 7, '')]))
H['Gdynia'] = ('Gdynia', [
  ('Quay_2', [(925, 180), (1038, 187), (1038, 209), (915, 220)], '', W + ': south mole'), ('Quay_2', [(915, 220), (913, 271), (958, 274)], '', W), ('Quay_2', [(960, 275), (1040, 285), (1040, 322), (911, 315), (911, 342), (893, 343), (893, 375)], '', W + ': second mole and the basin behind it'),
  ('Quay_2', [(893, 377), (1040, 390), (1040, 438), (900, 431), (896, 455), (895, 503)], '', W + ': fishing harbour and coal basin'), ('Quay_2', [(895, 505), (993, 513), (995, 535), (894, 534)], '', W + ': coal mole and the marine station'),
  ('Quay_2', [(892, 546), (840, 536), (790, 514), (760, 491), (690, 445), (655, 426), (606, 433)], '', W + ': inner harbour, first basin, south side'), ('Quay_2', [(604, 446), (690, 503), (762, 538), (762, 553), (735, 573), (712, 576), (650, 533), (597, 498), (545, 500)], '', W + ': first and second basin, the mole between them'),
  ('Quay_2', [(544, 512), (610, 550), (685, 600), (660, 614), (650, 614), (600, 588), (532, 548)], '', W + ': second and third basin, the mole between them; the state of the third in 1936 is not known to us'),
  ('Quay_2', [(606, 700), (612, 688), (645, 664), (700, 648)], '', W + ': harbour canal, north side'), ('Quay_2', [(726, 687), (790, 676), (840, 609), (896, 603)], '', W + ': shipyard, north side'), ('Quay_2', [(898, 606), (906, 634), (925, 673), (940, 697), (950, 736), (962, 751), (1000, 740), (1052, 714)], '', W + ': naval harbour of Oksywie'),
  ('Breakwater_1', [(1056, 706), (1060, 625)], '', K + ': breakwater, north part'), ('Breakwater_1', [(1078, 510), (1070, 470), (1061, 255), (1059, 165)], '', K + ': breakwater, south part; two ends are on the map')],
 dict(cranes=[(5, 2, 110, 6), (6, 0, 100, 7), (6, 4, 110, 5), (7, 0, 110, 6)], sheds=[(5, 3, 85, 4), (6, 0, 85, 5), (6, 5, 85, 3), (7, 0, 85, 4)], single=[('GrainSilo_1', 616, 573, 31, '1937', 'size: zabytek.pl; ' + G + ' on the mole between the second and third basin'), ('CraneCoal_1', 918, 507.8, 4.7, '', G + ': coal mole'), ('CraneCoal_1', 940, 509.6, 4.7, '', G + ': coal mole'), ('CraneCoal_1', 962, 511.4, 4.7, '', G + ': coal mole'),
   ('Heap_1', 928, 521, 0, '', G), ('Heap_1', 951, 522, 0, '', G), ('MoleLight_1', 1060, 622, 0, '', K), ('MoleLight_2', 1078, 513, 0, '', K), ('MoleHead_1', 1060, 621, 0, '', K), ('MoleHead_1', 1078, 514, 0, '', K), ('CraneFloat_1', 815, 590, 20, '', G), ('Slip_1', 800, 690, 60, '1938', G + ': Gdynia shipyard, first keel laid in 1937-38'), ('Buoy_1', 1110, 600, 0, '', G), ('Buoy_2', 1110, 540, 0, '', G)],
  berths=[(945, 534.5, 180, 'quay left', 160, 10, 'marine station'), (725, 468.5, 214, 'quay left', 150, 9, ''), (647, 474.5, 34, 'quay left', 130, 9, ''), (681, 554.5, 215, 'quay left', 140, 9, ''), (577, 531, 30, 'quay left', 130, 9, ''), (915.5, 653.5, 64, 'quay left', 130, 8, 'naval harbour of Oksywie'), (981, 745.5, -16, 'quay left', 120, 8, 'naval harbour of Oksywie'), (1000, 670, 90, 'buoy', 150, 9, 'naval harbour of Oksywie, roads')]))
H['Hel'] = ('Hel', [
  ('Jetty_1', [(409, 312), (394, 312)], '', K + ': fishing harbour, north mole'), ('Breakwater_1', [(394, 312), (394, 290), (400, 285), (402, 268)], '', W + ': fishing harbour, outer mole'), ('Breakwater_1', [(432, 244), (400, 241)], '', K + ': fishing harbour, south mole')],
 dict(cranes=[], sheds=[], single=[('Lighthouse_2', 548, 158, 0, '', G + '; the old tower of 1826 was blown up in September 1939'), ('MoleLight_1', 402, 265, 0, '', K), ('MoleLight_2', 399, 241, 0, '', K)],
  berths=[(420, 285, 100, 'buoy', 60, 5, 'fishing harbour'), (330, 330, 120, 'buoy', 130, 9, 'roads before Hel; the naval harbour of 1931 to 1936 north-west of it is not on our map')]))
H['Kiel'] = ('Kiel', [
  ('Quay_1', [(405, 726), (440, 770), (500, 808), (540, 852), (590, 938), (605, 975)], '', W + ': inner harbour, west side'), ('Quay_1', [(598, 800), (560, 783), (507, 755)], '', W + ': Hoern, east side'), ('Quay_1', [(634, 868), (637, 797)], '', W + ': building basin'), ('Quay_1', [(880, 934), (835, 896), (790, 880)], '', W + ': naval yard'),
  ('Quay_1', [(745, 855), (690, 838)], '', W + ': naval yard'), ('Quay_1', [(606, 1546), (613, 1582), (622, 1612), (650, 1655), (680, 1697)], '', W + ': naval harbour in the Wik'), ('Jetty_1', [(612, 1542), (694, 1532)], '', W + ': naval harbour, south mole'), ('Mole_1', [(729, 1560), (729, 1624)], '', W + ': naval harbour, outer mole'),
  ('Quay_1', [(675, 1872), (677, 1845), (730, 1834)], '', W + ': Holtenau, by the old locks')],
 dict(cranes=[(0, 1, 160, 5), (3, 0, 90, 3)], sheds=[(0, 3, 90, 3)], single=[('Slip_1', x, 857.5, -90, '', G + ': Germania yard') for x in (643, 651, 659, 667)] + [('CraneHammer_1', 693, 831, 0, '', G + ': naval yard'), ('CraneHammer_1', 628, 794, 0, '', G + ': Germania yard'), ('FloatingDock_1', 716, 868, 0, '', G + ': naval yard'), ('FloatingDock_1', 830, 935, 40, '', G + ': naval yard'), ('CraneFloat_1', 700, 910, 30, '', G), ('Buoy_1', 760, 1000, 0, '', G)],
  berths=[(637, 1633.5, 57, 'quay left', 110, 9, 'naval harbour'), (729, 1592, 90, 'quay left', 230, 10, 'outer mole, its harbour side; big ships'), (470, 789, 32, 'quay left', 180, 9, 'inner harbour'), (850, 1250, 95, 'buoy', 250, 11, 'fjord'), (850, 1320, 95, 'buoy', 250, 11, 'fjord'), (850, 1390, 95, 'buoy', 230, 11, 'fjord'), (857, 914.5, 220, 'quay left', 130, 9, 'naval yard')]))
H['Wilhelmshaven'] = ('Wilhelmshaven', [
  ('Quay_1', [(935, 717), (931, 660)], '', W + ': building basin, east side'), ('Quay_1', [(922, 652), (893, 655), (853, 668)], '', W + ': building basin, south side'), ('Quay_1', [(854, 672), (862, 712), (868, 742)], '', W + ': building basin, west side'), ('Quay_1', [(1158, 700), (1156, 760), (1158, 826)], '', W + ': north harbour, west side'),
  ('Quay_1', [(1190, 832), (1193, 866), (1206, 882), (1246, 875), (1241, 803)], '', W + ': north harbour'), ('Quay_1', [(1282, 712), (1262, 690), (1250, 650), (1235, 640), (1165, 637)], '', W + ': great harbour, south side')],
 dict(cranes=[(4, 0, 120, 3), (0, 0, 120, 2)], sheds=[(5, 2, 90, 1)], single=[('DryDock_1', 913, 743.5, 90, '', G + ': naval yard, on the docks at the north side of the building basin'), ('DryDock_1', 924, 739, 90, '', G + ': naval yard'), ('CraneHammer_1', 944, 690, -90, '', G + ': naval yard'), ('Slip_1', 838, 700, 180, '', G + ': naval yard'), ('Slip_1', 838, 709, 180, '', G + ': naval yard'), ('FloatingDock_1', 1210, 720, 90, '', G), ('CraneFloat_1', 890, 690, 0, '', G)],
  berths=[(1226, 878.5, -10, 'quay left', 180, 10, 'north harbour'), (1243.5, 839, 266, 'quay left', 240, 10, 'north harbour'), (1157, 793, 89, 'quay left', 230, 10, ''), (933, 688, 266, 'quay left', 230, 10, 'fitting-out quay'), (1256, 670, 253, 'quay left', 180, 10, '')]))
H['Hamburg'] = ('Hamburg', [
  ('Quay_1', [(1305, 1172), (1380, 1187), (1470, 1188), (1545, 1165)], '', W + ': St. Pauli'), ('Quay_1', [(1388, 988), (1450, 946), (1524, 894), (1510, 857)], '', W + ': Kaiser-Wilhelm-Hafen, north-east side'), ('Quay_1', [(1503, 857), (1440, 897), (1374, 950)], '', W + ': Kaiser-Wilhelm-Hafen, south-west side'),
  ('Quay_1', [(1382, 930), (1430, 872), (1497, 788)], '', W + ': Ellerholzhafen, north-east side'), ('Quay_1', [(1482, 768), (1405, 846), (1352, 904)], '', W + ': Ellerholzhafen, south-west side'), ('Quay_1', [(2016, 938), (2130, 890), (2240, 826), (2216, 782), (2100, 830), (1990, 892)], '', W + ': Hansahafen'),
  ('Quay_1', [(2066, 964), (2150, 932), (2216, 888)], '', W + ': Baakenhafen, north side'), ('Quay_1', [(2208, 884), (2140, 914), (2066, 944)], '', W + ': Baakenhafen, south side'), ('Quay_1', [(1786, 1062), (1864, 1058)], '', W + ': Sandtorhafen, north side'), ('Quay_1', [(1864, 1046), (1786, 1049)], '', W + ': Sandtorhafen, south side'),
  ('Warehouse_1', [(1900, 1097.5), (1770, 1101.5)], '', G + ': Speicherstadt, along the customs canal')],
 dict(cranes=[(1, 0, 90, 7), (2, 0, 90, 7), (3, 0, 90, 7), (4, 0, 90, 7), (5, 0, 90, 12), (5, 3, 90, 12), (6, 0, 90, 7), (8, 0, 90, 4)], sheds=[(1, 0, 75, 9), (2, 0, 75, 9), (3, 0, 75, 8), (4, 0, 75, 8), (5, 0, 75, 14), (5, 3, 75, 14), (6, 0, 75, 9), (7, 0, 75, 9)],
  single=[('LandingStage_1', x, 1187 - 2.4, 0, '', G + ': St. Pauli landing stages') for x in (1398, 1406, 1414, 1422, 1430)] + [('FloatingDock_1', 1390, 1146, 0, '', G + ': Blohm & Voss'), ('FloatingDock_1', 1428, 1146, 0, '', G + ': Blohm & Voss'), ('CraneHammer_1', 1330, 1098, 180, '', G + ': Blohm & Voss')] + [('Slip_1', x, 1117, -90, '', G + ': Blohm & Voss') for x in (1458, 1466, 1474, 1482)] + [('CraneFloat_1', 1340, 940, 90, '', G)],
  berths=[(1419, 967, -34, 'quay left', 170, 9, 'Kaiser-Wilhelm-Hafen'), (1471.5, 877, 148, 'quay left', 160, 9, 'Kaiser-Wilhelm-Hafen'), (1463, 830.5, -51, 'quay left', 160, 9, 'Ellerholzhafen'), (1443, 807, 135, 'quay left', 160, 9, 'Ellerholzhafen'), (2073, 914, -23, 'quay left', 170, 9, 'Hansahafen'), (2185, 858, -30, 'quay left', 170, 9, 'Hansahafen'), (2158, 806, 158, 'quay left', 170, 9, 'Hansahafen'), (2108, 948, -21, 'quay left', 130, 8, 'Baakenhafen')]))

# ---- the map's projection: Lambert's equal-area one round 52 N 20 E, as in src/map/world.cpp
E2 = 0.00669438002290; SMA = 6378137.0; E = math.sqrt(E2); DEG = math.pi / 180
def q(s): return (1 - E2) * (s / (1 - E2 * s * s) - math.log((1 - E * s) / (1 + E * s)) / (2 * E))
QP = q(1); B0 = math.asin(q(math.sin(52 * DEG)) / QP); RQ = SMA * math.sqrt(QP / 2); D = SMA * math.cos(52 * DEG) / math.sqrt(1 - E2 * math.sin(52 * DEG) ** 2) / (RQ * math.cos(B0))
def project(lon, lat): b = math.asin(q(math.sin(lat * DEG)) / QP); l = (lon - 20) * DEG; k = RQ * math.sqrt(2 / (1 + math.sin(B0) * math.sin(b) + math.cos(B0) * math.cos(b) * math.cos(l))); return k * D * math.cos(b) * math.sin(l), k / D * (math.cos(B0) * math.sin(b) - math.sin(B0) * math.cos(b) * math.cos(l))
def unproject(x, y):
    lon, lat = 20 + x / 68000, 52 + y / 111200
    for _ in range(12): a, b = project(lon, lat); c, d = project(lon + 1e-5, lat); e, f = project(lon, lat + 1e-5); j = ((c - a) * (f - b) - (e - a) * (d - b)) / 1e-5; u, v = x - a, y - b; lon += (u * (f - b) - v * (e - a)) / j; lat += (v * (c - a) - u * (d - b)) / j
    return lon, lat
def along(p, i, gap, n, off):
    """n places `gap` metres apart along the line from its corner i on, `off` metres inland; keeps clear of the bends."""
    out = []; s = 0.0; next_ = gap / 2
    for (ax, ay), (bx, by) in zip(p[i:], p[i + 1:]):
        L = math.hypot(bx - ax, by - ay) * 5; ux, uy = (bx - ax) * 5 / L, (by - ay) * 5 / L
        while next_ <= s + L and len(out) < n:
            t = next_ - s
            if min(t, L - t) > 14: out.append((ax + (ux * t - uy * off) / 5, ay + (uy * t + ux * off) / 5, math.degrees(math.atan2(uy, ux))))
            next_ += gap
        s += L
    return out
def snapped(g, w, h, p, reach=13):
    """The line moved onto the edge of the water: each piece fitted to where land on its left meets water on its right, the corners where the pieces cross."""
    wet = lambda x, y: 0 <= int(x) < w and 0 <= int(y) < h and g[int(y)][int(x)]; fit = []
    for (ax, ay), (bx, by) in zip(p, p[1:]):
        L = math.hypot(bx - ax, by - ay); ux, uy = (bx - ax) / L, (by - ay) / L; n = max(3, int(L)); S = []
        for i in range(n):
            t = L * (i + .5) / n; best = None
            for k in range(-2 * reach, 2 * reach + 1):                  # k / 2 cells to the left
                f = lambda d: wet(ax + ux * t - uy * d, ay + uy * t + ux * d)
                if not f(k / 2 + .25) and f(k / 2 - .25) and not f(k / 2 + 2.5) and f(k / 2 - 2.5) and (best is None or abs(k) < abs(best)): best = k
            if best is not None: S.append((t, best / 2))
        a, b = 0.0, 0.0
        for _ in range(4):                                             # a straight line through them, twice without those that lie off it
            if len(S) < 3: break
            mt, md = sum(t for t, _ in S) / len(S), sum(d for _, d in S) / len(S); v = sum((t - mt) ** 2 for t, _ in S); b = sum((t - mt) * (d - md) for t, d in S) / v if v > 1 and L > 12 else 0.0; b = max(-.35, min(.35, b)); a = md - b * mt; S = [q for q in S if abs(q[1] - a - b * q[0]) < 2.5] if _ > 0 else [q for q in S if abs(q[1] - a - b * q[0]) < 6]
        fit.append(((ax - uy * a, ay + ux * a), (bx - uy * (a + b * L), by + ux * (a + b * L))))
    out = [fit[0][0]]
    for (a, b), (c, d) in zip(fit, fit[1:]):
        r, q = (b[0] - a[0], b[1] - a[1]), (d[0] - c[0], d[1] - c[1]); k = r[0] * q[1] - r[1] * q[0]; m = ((b[0] + c[0]) / 2, (b[1] + c[1]) / 2)
        if abs(k) > .17 * math.hypot(*r) * math.hypot(*q): t = ((c[0] - a[0]) * q[1] - (c[1] - a[1]) * q[0]) / k; x = (a[0] + r[0] * t, a[1] + r[1] * t); m = x if math.dist(x, m) < 14 else m
        out.append(m)
    return out + [fit[-1][1]]
def nearest(L, x, y, turn):
    """The point on the quay lines nearest to x, y, and the way the line runs there: along `turn` or against it."""
    b = None
    for m, p, *_ in L:
        if m[:4] != 'Quay': continue
        for (ax, ay), (bx, by) in zip(p, p[1:]):
            l2 = (bx - ax) ** 2 + (by - ay) ** 2; t = max(0, min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / l2)); q = (ax + (bx - ax) * t, ay + (by - ay) * t); d = math.dist(q, (x, y)); a = math.degrees(math.atan2(by - ay, bx - ax))
            if abs((a - turn + 180) % 360 - 180) < 25 and (b is None or d < b[0]): b = (d, *q, a)
    return b[1:] if b and b[0] < 14 else (x, y, turn)
def rows(F):
    for box, (name, L, X) in H.items():
        w, h, *_, g = F[box]; L = [(m, snapped(g, w, h, p) if m[:4] == 'Quay' else p, *q) for m, p, *q in L]
        x0, y0 = F[box][2:4]; P = lambda x, y: '%.6f %.6f' % unproject(x0 + 5 * x, y0 + 5 * y)
        for m, p, year, src in L: yield ('line', name, m, ';'.join(P(*c) for c in p), '', '', '', year, src), box, p
        S = list(X['single']) + [('CraneQuay_1', *c, L[i][2], 'number and place ours') for i, k, g, n in X['cranes'] for c in along(L[i][1], k, g, n, 5)] + [('HarbourShed_1', *c, L[i][2], 'number and place ours') for i, k, g, n in X['sheds'] for c in along(L[i][1], k, g, n, 26)]
        for m, x, y, t, year, src in S: yield ('single', name, m, P(x, y), '%.1f' % t, '', '', year, src), box, (m, x, y, t)
        for x, y, t, how, length, deep, note in X['berths']:
            if how != 'buoy': x, y, t = nearest(L, x, y, t)
            yield ('berth', name, how, P(x, y), '%.1f' % t, length, deep, '', (note + '; ' if note else '') + W + ', length and depth ours'), box, ('berth', x, y, t)
if __name__ == '__main__':
    F = shoreline.boxes('out/water.txt'); R = list(rows(F))
    with open('data/map/harbours.tsv', 'w') as f:
        f.write("""# Harbours: what stands along the water. Written by tools/assets/build/harbour_table.py; models: tools/assets/build/harbour.py, laid along x with the water towards -y.
# kind line: pieces of `model` one after another along `points`, the land on the left hand; the points are the water's edge for Quay and QuayTimber, the middle for Jetty, Mole, Breakwater and Warehouse.
# kind single: one `model`, its middle at the point. kind berth: for a ship alongside, the point on the quay's edge at her middle, `model` says on which side of her the quay is; `quay left` with the bow along `turn`; at a buoy the ship's middle.
# turn: degrees counter-clockwise from the x axis of the map's own projection (not from true east: at Hamburg they differ by 8 degrees), of the model's x axis or the ship's bow. length: longest ship; depth: water, metres. year: when it was built; empty: there on 1 January 1936.
kind	harbour	model	points	turn	length	depth	year	source
""")
        for r, *_ in R: f.write('\t'.join(map(str, r)) + '\n')
    print(len(R), 'rows')
    if 'check' in sys.argv:
        from PIL import Image, ImageDraw
        SIZE = {'CraneQuay_1': (10, 11), 'HarbourShed_1': (60, 26), 'Slip_1': (150, 26), 'FloatingDock_1': (150, 34), 'DryDock_1': (180, 34), 'CraneHammer_1': (14, 14), 'GrainSilo_1': (66, 21), 'CraneCoal_1': (14, 70), 'berth': (120, 6)}
        for box, (w, h, _, _, _, g) in F.items():
            C = [c for _, b, p in R if b == box for c in (p if isinstance(p, list) else [p[1:3]])]; X0, X1, Y0, Y1 = min(c[0] for c in C) - 30, max(c[0] for c in C) + 30, min(c[1] for c in C) - 30, max(c[1] for c in C) + 30; k = min(1800 / (X1 - X0), 1700 / (Y1 - Y0))
            im = Image.new('L', (w, h)); im.putdata([190 if c else 80 for r in g[::-1] for c in r]); im = im.crop((int(X0), int(h - Y1), int(X1), int(h - Y0))).resize((int((X1 - X0) * k), int((Y1 - Y0) * k)), 0).convert('RGB'); d = ImageDraw.Draw(im); T = lambda x, y: ((x - int(X0)) * k, (int(Y1) - y) * k)
            for r, b, p in R:
                if b != box: continue
                if isinstance(p, list): [d.line((*T(*a), *T(*c)), fill=(255, 40, 40), width=3) for a, c in zip(p, p[1:])]; d.text(T(*p[0]), r[2][:6], fill=(255, 255, 0)); continue
                m, x, y, t = p; a, c = SIZE.get(m, (12, 12)); co, si = math.cos(t * DEG), math.sin(t * DEG); y_ = 27 if m == 'CraneCoal_1' else -3 if m == 'berth' else 0; q_ = [T(x + (u * co - v * si) / 5, y + (u * si + v * co) / 5) for u, v in ((-a / 2, y_ - c / 2), (a / 2, y_ - c / 2), (a / 2, y_ + c / 2), (-a / 2, y_ + c / 2))]
                d.polygon(q_, outline=(60, 255, 90) if m != 'berth' else (80, 120, 255)); d.line((*T(x, y), *T(x + 6 * co, y + 6 * si)), fill=(60, 255, 90) if m != 'berth' else (80, 120, 255), width=2)
            im.save(f'shots/harb_{box}.png'); print(box, im.size)

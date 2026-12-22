#!/usr/bin/env python3
"""The dockyards of the countries beside Germany: harbours_west.py out/water-new.txt [check]

Writes data/map/harbours_west.tsv (columns of harbours.tsv), the rows of data/map/cores_docks.tsv and prints rows for shores_1939.tsv.
Drawn by hand along the water of the game's own map (ESA WorldCover 2021) in cells of 5 m from the south-west corner of each box, as in
tools/assets/build/harbour_table.py, whose functions do the rest; land lies on the left hand of a line. What stood where is general knowledge, no plan was measured.
The boxes: tools/dev/run out/water DATA 5 Portsmouth -1.1310 50.7880 -1.0830 50.8260 Toulon 5.8750 43.0880 5.9550 43.1260
Brest -4.545 48.362 -4.450 48.398 Taranto 17.195 40.435 17.265 40.490 Spezia 9.800 44.065 9.880 44.115 Kronstadt 29.725 59.975 29.810 60.015 Sevastopol 33.475 44.585 33.605 44.635 > out/water-new.txt"""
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
H["Brest"] = ("Brest", [
    ("Quay_1", [(799, 550), (791, 598), (773, 628)], "", W + ": Penfeld, west bank by its mouth"), ("Quay_1", [(837, 702), (838, 764)], "", W + ": Penfeld, west bank"),
    ("Quay_1", [(897, 832), (891, 786), (864, 757)], "", W + ": Penfeld, east bank"), ("Quay_1", [(806, 612), (828, 582), (848, 560)], "", W + ": Penfeld, east bank by its mouth"),
    ("Quay_1", [(957, 516), (948, 578)], "", W + ": commercial harbour, second mole"), ("Quay_1", [(1032, 588), (1084, 588)], "", W + ": commercial harbour"), ("Quay_1", [(1087, 586), (1086, 497)], "", W + ": commercial harbour, great mole"),
    ("Breakwater_1", [(340, 418), (344, 388), (373, 346)], "", K + ": west mole of the roads; a few of its stones show on the map"), ("Breakwater_1", [(380, 344), (560, 350), (700, 366), (860, 396)], "", K + ": south mole of the roads, rough"),
    ("Breakwater_1", [(938, 478), (1010, 471), (1086, 465), (1180, 458)], "", W + ": south mole of the commercial harbour; three of its pieces show on the map")],
 dict(cranes=[(1, 0, 90, 3), (4, 0, 80, 3), (5, 0, 80, 3), (6, 0, 90, 4)], sheds=[(4, 0, 90, 3), (6, 0, 90, 4)],
  single=[("DryDock_1", 676, 590, 122.5, "1918", W + ": Laninon, dock 8 or 9"), ("DryDock_1", 660, 580, 122.5, "1918", G + ": Laninon, dock 8 or 9"), ("CraneHammer_1", 768, 632, 120, "", G + ": the great crane at the Penfeld"), ("Slip_1", 757, 560, 110, "", G + ": yard at the mouth of the Penfeld")],
  berths=[(1087, 540, 270, "quay left", 200, 10, "commercial harbour"), (1057, 588, 0, "quay left", 170, 9, "commercial harbour"), (838, 732, 90, "quay left", 110, 7, "Penfeld"), (795, 574, 100, "quay left", 130, 8, "Penfeld"), (817, 597, 306, "quay left", 110, 7, "Penfeld"),
          (620, 440, 0, "buoy", 250, 12, "roads"), (760, 440, 0, "buoy", 220, 12, "roads"), (500, 410, 0, "buoy", 190, 11, "roads"), (690, 500, 0, "buoy", 130, 9, "roads")]))
H["Taranto"] = ("Taranto", [
    ("Quay_1", [(1012, 911), (880, 912), (748, 909)], "", W + ": arsenal, on the Mar Piccolo"), ("Quay_1", [(712, 852), (716, 903)], "", W + ": canal, side of the old town"), ("Quay_1", [(738, 903), (723, 860), (720, 818)], "", W + ": canal, side of the new town")],
 dict(cranes=[(0, 0, 110, 9)], sheds=[(0, 0, 110, 5)],
  single=[("DryDock_1", 985, 891, -90, "", G + ": arsenal"), ("DryDock_1", 968, 891, -90, "", G + ": arsenal"), ("DryDock_1", 940, 891, -90, "", G + ": arsenal"), ("Slip_1", 606, 1074, 180, "", G + ": Tosi yard"), ("Slip_1", 606, 1088, 180, "", G + ": Tosi yard"), ("CraneHammer_1", 900, 909, 180, "", G + ": arsenal")],
  berths=[(850, 912, 180, "quay left", 185, 10, "arsenal"), (795, 911, 180, "quay left", 110, 8, "arsenal"), (912, 912, 180, "quay left", 185, 10, "arsenal")]
      + [(x, y, 70, "buoy", 237, 13, "Mar Grande") for x, y in ((600, 500), (700, 620), (500, 660), (650, 360), (800, 500), (400, 520))] + [(x, y, 20, "buoy", 185, 10, "Mar Piccolo") for x, y in ((800, 1020), (900, 1080), (1030, 1030), (1100, 1120))]))
H["Spezia"] = ("La Spezia", [
    ("Quay_1", [(411, 702), (409, 740), (410, 774)], "", W + ": arsenal, sea front"), ("Quay_1", [(406, 779), (379, 779), (343, 811)], "", W + ": arsenal, first basin, south side"), ("Quay_1", [(363, 838), (386, 811), (411, 811)], "", W + ": arsenal, first basin, north side"),
    ("Quay_1", [(351, 872), (318, 918), (284, 956)], "", W + ": arsenal, second basin, south-west side"), ("Quay_1", [(286, 968), (303, 990), (322, 1002)], "", W + ": arsenal, second basin, north-west side"), ("Quay_1", [(334, 958), (352, 932), (382, 900), (363, 872)], "", W + ": arsenal, second basin, east side"),
    ("Quay_1", [(722, 1050), (721, 956)], "", W + ": Garibaldi mole, west side"), ("Quay_1", [(751, 956), (754, 1050)], "", W + ": Garibaldi mole, east side"),
    ("Breakwater_1", [(760, 300), (1000, 312), (1225, 322)], "", K + ": the great mole of 1870 across the gulf; its east end shows on the map")],
 dict(cranes=[(1, 0, 90, 2), (3, 0, 110, 4), (6, 0, 90, 4), (7, 0, 90, 4)], sheds=[(6, 0, 95, 4)],
  single=[("DryDock_1", 316, 889, -140.7, "", G + ": arsenal"), ("DryDock_1", 303, 909, -140.7, "", G + ": arsenal"), ("DryDock_1", 288, 929, -140.7, "", G + ": arsenal"), ("CraneHammer_1", 409, 760, 90, "", G + ": arsenal")] + [("Slip_1", x, 731, 90, "", W + ": Muggiano yard") for x in (1044, 1058, 1072)],
  berths=[(722, 1003, 270, "quay left", 185, 10, "Garibaldi mole"), (752, 1003, 90, "quay left", 185, 10, "Garibaldi mole"), (409, 740, 90, "quay left", 120, 8, "arsenal"), (317, 919, 128, "quay left", 110, 8, "arsenal")]
      + [(x, y, 100, "buoy", 200, 12, "in the gulf") for x, y in ((600, 700), (720, 600), (830, 720), (650, 480), (880, 560), (720, 800))]))
H["Kronstadt"] = ("Kronstadt", [
    ("Quay_1", [(395, 335), (425, 321), (452, 320)], "", W + ": merchant harbour"), ("Quay_1", [(548, 311), (590, 301), (634, 281)], "", W + ": middle harbour"), ("Quay_1", [(694, 258), (740, 245), (753, 241)], "", W + ": naval harbour"),
    ("Mole_1", [(405, 248), (468, 203), (533, 182), (602, 168), (672, 147), (702, 125), (742, 76)], "", W + ": the outer wall of the harbours; ten of its pieces show on the map"),
    ("Mole_1", [(397, 308), (404, 250)], "", W + ": west wall"), ("Mole_1", [(534, 312), (514, 228), (530, 186)], "", W + ": between the harbours"), ("Mole_1", [(676, 250), (670, 216), (670, 150)], "", W + ": between the harbours")],
 dict(cranes=[(1, 0, 90, 4), (2, 0, 90, 2)], sheds=[(0, 0, 90, 2), (1, 0, 95, 3)],
  single=[("DryDock_1", 761, 260, 90, "", W + ": one of the great docks"), ("DryDock_1", 655, 288, 90, "", G + ": one of the great docks"), ("DryDock_1", 700, 407, 0, "", G + ": Peter's dock, whose pool shows on the map; ours is only a sign for it"), ("CraneHammer_1", 610, 293, -24, "", G)],
  berths=[(612, 292, -24, "quay left", 185, 10, "middle harbour"), (716, 252, -16, "quay left", 185, 10, "naval harbour"), (425, 321, -10, "quay left", 110, 7, "merchant harbour"),
          (600, 215, -12, "buoy", 185, 10, "middle harbour"), (575, 250, -12, "buoy", 130, 8, "middle harbour"), (730, 190, -20, "buoy", 185, 10, "naval harbour"), (450, 265, -30, "buoy", 110, 7, "merchant harbour"), (300, 250, 0, "buoy", 185, 9, "roads")]))
H["Sevastopol"] = ("Sevastopol", [
    ("Quay_1", [(972, 604), (948, 652), (939, 700), (941, 754)], "", W + ": South Bay, west side"), ("Quay_1", [(906, 788), (886, 838), (881, 878)], "", W + ": the town's quay, with Count's Landing"), ("Quay_1", [(990, 772), (992, 722), (997, 680)], "", W + ": South Bay, east side"),
    ("Quay_1", [(1028, 638), (1030, 592), (1024, 546)], "", W + ": South Bay, inner part, east side"), ("Quay_1", [(970, 846), (1010, 840), (1046, 829)], "", W + ": Ship Bay, north side"), ("Quay_1", [(1030, 797), (990, 796)], "", W + ": Ship Bay, south side")],
 dict(cranes=[(0, 1, 90, 3), (2, 0, 80, 3), (3, 0, 90, 3), (4, 0, 90, 3)], sheds=[(0, 1, 100, 3), (3, 0, 95, 3)],
  single=[("DryDock_1", 1051, 768, -66, "", W + ": Ship Bay, north docks"), ("DryDock_1", 1066, 774, -66, "", G + ": Ship Bay, north docks"), ("Slip_1", 1012, 781, -90, "", G + ": naval yard"), ("CraneHammer_1", 1000, 795, 180, "", G + ": naval yard")],
  berths=[(940, 720, 88, "quay left", 185, 10, "South Bay"), (1029, 606, 270, "quay left", 110, 8, "South Bay"), (991, 745, 270, "quay left", 110, 7, "South Bay"), (1010, 840, -10, "quay left", 180, 10, "Ship Bay")]
      + [(x, y, 5, "buoy", 185, 11, "Great Bay") for x, y in ((800, 960), (950, 960), (1120, 980), (1300, 1010), (1450, 980))]))
SHORES = [("yard", "Portsmouth", "Portsmouth, between the basins", [(459, 534), (459, 503), (484, 499), (483, 466), (511, 461), (514, 490), (524, 512), (530, 529), (496, 542), (468, 539)], "locks and docks are models; today's docks lay under water in the picture"),
          ("land", "Toulon", "Toulon, Bregaillon", [(318, 818), (330, 866), (360, 866), (388, 836), (420, 840), (472, 808), (500, 780), (468, 742), (452, 716), (452, 742), (432, 762), (400, 782), (372, 806)], "basins dug after the war; the shore of 1939 is a guess"),
          ("yard", "Toulon", "Toulon, Vauban docks", [(772, 808), (845, 808), (845, 772), (772, 772)], "the docks are models"),
          ("yard", "Toulon", "Toulon, arsenal", [(871, 690), (929, 690), (950, 728), (950, 766), (940, 778), (873, 780)], "ground of the arsenal"),
          ("water", "Toulon", "Toulon, before Milhaud", [(530, 668), (672, 668), (672, 727), (530, 727)], "the piers are models"),
          ("water", "Toulon", "Toulon, before Castigneau", [(780, 730), (815, 730), (815, 762), (780, 762)], "ships that lay there in 2021"),
          ("water", "Toulon", "Toulon, roads", [(752, 668), (778, 668), (778, 714), (752, 714)], "ships that lay there in 2021"),
          ("water", "Toulon", "Toulon, roads before Milhaud", [(422, 680), (444, 680), (444, 700), (422, 700)], "ships that lay there in 2021"),
          ("yard", "Portsmouth", "Portsmouth, yard by the west wall", [(357, 438), (379, 512), (426, 502), (415, 470), (413, 441)], "ground of the dockyard"),
          ("yard", "Portsmouth", "Portsmouth, yard by the railway jetty", [(337, 348), (340, 378), (347, 400), (352, 406), (420, 406), (400, 350)], "ground of the dockyard"),
          ("yard", "Brest", "Brest, Laninon docks", [(690, 566), (696, 574), (668, 618), (656, 612)], "the docks are models"),
          ("water", "Kronstadt", "Kronstadt, wall in the middle", [(503, 220), (545, 220), (543, 300), (522, 302), (503, 290)], "what is left of the walls; they are models"),
          ("water", "Kronstadt", "Kronstadt, west wall", [(388, 242), (412, 242), (410, 306), (394, 311)], "what is left of the walls; they are models"),
          ("water", "Kronstadt", "Kronstadt, east wall", [(660, 206), (694, 206), (690, 246), (668, 254)], "what is left of the walls; they are models"),
          ("water", "Kronstadt", "Kronstadt, outer wall", [(442, 218), (484, 208), (548, 190), (610, 180), (680, 158), (712, 132), (760, 74), (752, 50), (690, 116), (640, 148), (585, 156), (520, 172), (440, 198)], "what is left of the walls; they are models"),
          ("yard", "Kronstadt", "Kronstadt, dock", [(752, 243), (770, 243), (770, 282), (752, 282)], "the dock is a model"),
          ("yard", "Kronstadt", "Kronstadt, Peter's dock", [(676, 392), (726, 388), (726, 424), (676, 424)], "the dock is a model"),
          ("yard", "Sevastopol", "Sevastopol, north docks", [(1037, 788), (1050, 796), (1072, 746), (1054, 738)], "the docks are models"),
          ("water", "Brest", "Brest, east of the commercial harbour", [(1345, 520), (1352, 545), (1400, 580), (1440, 556), (1476, 495), (1528, 432), (1574, 398), (1574, 330), (1345, 330)], "moles and docks built after the war; the shore of 1939 is a guess"),
          ("water", "Taranto", "Taranto, before the merchant harbour", [(0, 905), (130, 884), (406, 884), (404, 994), (345, 1003), (250, 1016), (190, 1018), (95, 1004), (52, 966), (0, 962)], "moles of the ore and container harbour, built after the war"),
          ("land", "Taranto", "Taranto, Chiapparo", [(956, 214), (1000, 203), (1042, 180), (1024, 140), (990, 152), (930, 186)], "naval base of the years after 1990"),
          ("water", "Spezia", "La Spezia, before the town", [(498, 946), (498, 900), (482, 882), (500, 852), (560, 820), (600, 796), (632, 826), (604, 890), (556, 922), (536, 958)], "yacht harbour of 2010"),
          ("water", "Spezia", "La Spezia, Fornelli", [(808, 1040), (808, 938), (850, 938), (864, 1000), (840, 1046)], "container mole, built after the war"),
          ("water", "Sevastopol", "Sevastopol, moles", [(548, 790), (556, 890), (572, 890), (560, 790)], "built after the war"), ("water", "Sevastopol", "Sevastopol, north mole", [(578, 952), (596, 1002), (604, 996), (588, 950)], "built after the war")]
CORES = [("inner", "Portsmouth", 560, 330, 950, 700, 80, "general knowledge: Landport and Portsea, rough"), ("old", "Portsmouth", 400, 165, 330, 230, 60, "general knowledge: Old Portsmouth, rough"),
         ("works", "Portsmouth", 445, 440, 740, 430, 60, "general knowledge: the dockyard within its wall, rough"),
         ("inner", "Toulon", 1010, 905, 1150, 520, 0, "general knowledge: the town of the 19th century north of the old one, rough"), ("old", "Toulon", 1050, 830, 330, 200, 0, "general knowledge: the old town behind the Darse Vieille, rough"),
         ("works", "Toulon", 865, 775, 700, 480, 0, "general knowledge: arsenal, rough"), ("works", "Toulon", 230, 505, 420, 190, 0, "general knowledge: yard of La Seyne, rough"),
         ("inner", "Brest", 965, 690, 620, 420, 0, "general knowledge: the walled town between Penfeld and commercial harbour, rough"), ("works", "Brest", 700, 610, 480, 260, 15, "general knowledge: naval yard at Laninon, rough"), ("works", "Brest", 860, 800, 900, 230, 95, "general knowledge: naval yard along the Penfeld, rough"),
         ("inner", "Taranto", 850, 790, 800, 420, -20, "general knowledge: the new town, rough"), ("old", "Taranto", 635, 925, 520, 200, -38, "general knowledge: the old town on its island"), ("works", "Taranto", 900, 880, 800, 170, 0, "general knowledge: arsenal, rough"),
         ("inner", "Spezia", 550, 1090, 720, 430, 15, "general knowledge: the town of the 19th century, rough"), ("works", "Spezia", 330, 880, 700, 420, 115, "general knowledge: arsenal within its wall, rough"), ("works", "Spezia", 1075, 755, 320, 230, 0, "general knowledge: Muggiano yard, rough"),
         ("inner", "Kronstadt", 470, 440, 850, 480, 10, "general knowledge: the town, rough"), ("works", "Kronstadt", 700, 330, 900, 400, -15, "general knowledge: naval works, rough"),
         ("inner", "Sevastopol", 870, 680, 850, 330, 90, "general knowledge: the hill between Artillery Bay and South Bay, rough"), ("works", "Sevastopol", 1070, 770, 480, 330, -20, "general knowledge: naval yard, rough")]
if __name__ == "__main__":
    F = {}
    for f in sys.argv[1:]:
        if f != "check": F |= shoreline.boxes(f)
    F = {k: v for k, v in F.items() if k in H}
    T.H = H
    R = list(T.rows(F))
    at = lambda box, x, y: "%.6f %.6f" % T.unproject(F[box][2] + 5 * x, F[box][3] + 5 * y)
    with open("data/map/harbours_west.tsv", "w") as f:
        f.write("# Dockyards beside Germany's, in the columns of harbours.tsv. Written by tools/map/harbours_west.py: along the water of today's land cover, the rest from general knowledge; no plan was measured.\nkind\tharbour\tmodel\tpoints\tturn\tlength\tdepth\tyear\tsource\n")
        for r, *_ in R: f.write("\t".join(map(str, r)) + "\n")
    with open("data/map/cores_docks.tsv", "w") as f:
        f.write("# Quarters of the towns by those dockyards, in the columns of cores.tsv; a town that has a row here has no other heart. Written by tools/map/harbours_west.py.\nkind\tcity\tlon\tlat\thalf_length\thalf_width\tbearing\tgrid\tpeople\tsource\tstem\n")
        for k, c, x, y, a, b, t, s in CORES: f.write("\t".join([k, H[c][0], *at(c, x, y).split(), str(a), str(b), str(t), "", "", s, ""]) + "\n")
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

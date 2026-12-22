#!/usr/bin/env python3
# Writes data/map/barracks.tsv, how the houses of a garrison stand: python3 tools/assets/build/barracks_table.py. Metres from the middle of the drill square: `forward` to the gate, `left` of that way; `turn` in degrees, anticlockwise.
# x of a model runs along its front and the front looks towards its -y: turn 0 looks to the right of the way to the gate, 90 to the gate, 180 to the left, 270 away from it. The layouts are ours, after what is generally known of such places.
# HOUSE_1 is a company's house, HOUSE_2 the staff's, HOUSE_3 the canteen: Barracks_German_1 and so on. Where a country has no HOUSE_3, HOUSE_2 stands there.
import math, os
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../data/map/barracks.tsv')
FOOT = {'HOUSE_1': (74, 19), 'HOUSE_2': (54, 16), 'HOUSE_3': (54, 16), 'BarracksGate_1': (22, 7), 'DrillSquare_1': (10, 10), 'BarracksKitchen_1': (27, 16), 'BarracksStable_1': (62, 13), 'BarracksHall_1': (44, 20), 'BarracksGarage_1': (60, 16), 'BicycleStand_1': (12, 3), 'Obstacles_1': (24, 6),
        'HorseRail_1': (21, 5), 'DungHeap_1': (8, 6), 'CoalHeap_1': (9, 7), 'AmmoShed_1': (32, 22), 'TankWash_1': (28, 11), 'RailRamp_1': (64, 6), 'Flagpole_1': (1, 1), 'WatchTower_1': (4, 4), 'RangeButt_1': (30, 14), 'RangeStand_1': (27, 11), 'RangeBank_1': (25, 8.4),
        'BarracksWall_1': (25, .6), 'BarracksWall_2': (10, .6), 'BarracksCorner_1': (4, 4), 'BarracksFence_1': (25, .6)}
def run(a, b):                                                          # pieces of 25 and 10 m that fill a length, evenly
    n25 = int((b - a) // 25); rest = (b - a) - 25 * n25; k = [25] * n25 + [10] * int(rest // 10); gap = ((b - a) - sum(k)) / len(k); out, at = [], a
    for w in k: out.append((at + gap / 2 + w / 2, w)); at += w + gap
    return out
def fence(F, L, gate, back=6.0, front='BarracksFence_1'):               # round a rectangle of 2 F by 2 L, open at the gate and a little behind
    q = []
    for f, l, t in ((-F, -L, 0), (F, -L, 90), (F, L, 180), (-F, L, 270)): q.append(('BarracksCorner_1', f, l, t))
    for s in (-1, 1):
        for at, w in run(-F + 4, F - 4): q.append((f'BarracksWall_{1 if w == 25 else 2}', at, s * L, 0))
        for at, w in run(gate, L - 4): q.append((front if w == 25 else 'BarracksWall_2', F, s * at, 90))
        for at, w in run(back, L - 4): q.append((f'BarracksWall_{1 if w == 25 else 2}', -F, s * at, 90))
    return q
GATE = lambda F: [('BarracksGate_1', F - 3, 0, 90)]
FOOT_ = [('HOUSE_1', 38, 74, 0), ('HOUSE_1', -42, 74, 0), ('HOUSE_1', 38, -74, 180), ('HOUSE_1', -42, -74, 180), ('HOUSE_2', 104, 46, 90), ('HOUSE_3', -98, 0, 90), ('DrillSquare_1', 40, 0, 0), ('DrillSquare_1', 0, 0, 0), ('DrillSquare_1', -40, 0, 0), ('Flagpole_1', 68, 14, 0),
         ('BarracksKitchen_1', -120, 8, 90), ('CoalHeap_1', -122, 30, 90), ('BicycleStand_1', 96, -34, 90), ('BicycleStand_1', 96, -50, 90), ('BarracksStable_1', -110, -68, 90), ('HorseRail_1', -98, -68, 90), ('DungHeap_1', -124, -94, 90), ('Obstacles_1', -108, 62, 0), ('Obstacles_1', -108, 74, 0)]
HORSE = [('HOUSE_1', 58, 72, 0), ('HOUSE_1', 58, -72, 180), ('HOUSE_1', -22, 72, 0), ('HOUSE_2', 124, 46, 90), ('HOUSE_3', -22, -72, 180), ('BarracksKitchen_1', -22, -92, 180), ('CoalHeap_1', 2, -92, 0), ('DrillSquare_1', 60, 0, 0), ('DrillSquare_1', 20, 0, 0), ('DrillSquare_1', -20, 0, 0), ('Flagpole_1', 88, 14, 0),
         ('BarracksStable_1', -78, 62, 90), ('BarracksStable_1', -78, -62, 90), ('BarracksStable_1', -112, 62, 90), ('BarracksStable_1', -112, -62, 90), ('HorseRail_1', -66, 62, 90), ('HorseRail_1', -66, -62, 90), ('HorseRail_1', -100, 62, 90), ('HorseRail_1', -100, -62, 90), ('BarracksHall_1', -92, 0, 0),
         ('DungHeap_1', -136, 90, 90), ('DungHeap_1', -136, -90, 90), ('BarracksGarage_1', -136, 40, 90), ('BicycleStand_1', 116, -34, 90)]
MOTOR = [('HOUSE_1', 58, 74, 0), ('HOUSE_1', 58, -74, 180), ('HOUSE_1', -22, 74, 0), ('HOUSE_3', -22, -74, 180), ('HOUSE_2', 124, 46, 90), ('BarracksKitchen_1', -22, -94, 180), ('CoalHeap_1', 2, -94, 0), ('DrillSquare_1', 60, 0, 0), ('DrillSquare_1', 20, 0, 0), ('DrillSquare_1', -20, 0, 0), ('Flagpole_1', 88, 14, 0),
         ('BarracksGarage_1', -80, 42, 270), ('BarracksGarage_1', -80, -42, 270), ('BarracksGarage_1', -128, 42, 90), ('BarracksGarage_1', -128, -42, 90), ('TankWash_1', -104, 90, 0), ('BicycleStand_1', 116, -34, 90), ('BarracksHall_1', -76, -94, 180)]
RANGE = [('RangeStand_1', 0, 0, 90), ('RangeButt_1', 303, 0, 270), ('WatchTower_1', -14, 22, 0)] + [('RangeBank_1', 33 + 25 * i, s * 19.5, 0 if s < 0 else 180) for i in range(11) for s in (-1, 1)]
AMMO = [('AmmoShed_1', 0, 36, 90), ('AmmoShed_1', 0, -36, 90), ('AmmoShed_1', -38, 36, 90), ('AmmoShed_1', -38, -36, 90), ('WatchTower_1', 30, 8, 0)] + fence(56, 62, 4, front='BarracksWall_1')
RAMP = [('RailRamp_1', 0, 0, 0)]
LAY = {'foot': FOOT_ + GATE(134) + fence(134, 104, 12.5), 'horse': HORSE + GATE(150) + fence(150, 106, 12.5), 'motor': MOTOR + GATE(150) + fence(150, 108, 12.5), 'range': RANGE, 'ammunition': AMMO, 'ramp': RAMP}
LAY = {k: [r for q in L for r in ([('DrillSquare_1', q[1] + x, q[2] + y, 0) for x in (-15, -5, 5, 15) for y in (-15, -5, 5, 15)] if q[0] == 'DrillSquare_1' else [q])] for k, L in LAY.items()}      # a square of 40 m in pieces of 10, so that it lies on uneven ground
KEEP = {'foot': [(x, s * 58, 26, 6) for x in (38, -42) for s in (-1, 1)], 'horse': [(58, s * 56, 26, 6) for s in (-1, 1)], 'motor': [(58, s * 58, 26, 6) for s in (-1, 1)]}                      # where a company falls in: 120 men in three ranks
def box(m, f, l, t): w, d = FOOT[m]; c, s = abs(math.cos(math.radians(t))), abs(math.sin(math.radians(t))); return f, l, (w * c + d * s) / 2, (w * s + d * c) / 2
bad = 0
for name, L in LAY.items():
    B = [(m, *box(m, f, l, t)) for m, f, l, t in L if m != 'DrillSquare_1'] + [('place to fall in', f, l, w / 2 + 0.0, d / 2) for f, l, w, d in KEEP.get(name, [])]
    for i, a in enumerate(B):
        for b in B[:i]:
            if abs(a[1] - b[1]) < a[3] + b[3] - .4 and abs(a[2] - b[2]) < a[4] + b[4] - .4 and not (a[0].startswith('Barracks') and b[0].startswith('Barracks') and ('Corner' in a[0] + b[0])) and {a[0], b[0]} != {'RangeButt_1', 'RangeBank_1'}: print('OVERLAP', name, a[0], a[1:3], b[0], b[1:3]); bad += 1
rows = ["# How the houses of a garrison stand. Written by tools/assets/build/barracks_table.py, all of it ours. Metres from the middle of the drill square (of `range`: from the firing point; of `ramp`: the track runs along its right side): forward to the gate, left of that way; turn in degrees, anticlockwise.",
        "# foot: a battalion on foot; horse: artillery or cavalry; motor: lorries or tanks. HOUSE_1 a company's house, HOUSE_2 the staff's, HOUSE_3 the canteen, of the country's own kind (Barracks_French_1 ...); if there is no HOUSE_3, HOUSE_2.", 'layout\tmodel\tforward\tleft\tturn']
for name, L in LAY.items(): rows += [f'{name}\t{m}\t{round(f, 1):g}\t{round(l, 1):g}\t{t}' for m, f, l, t in L]
open(OUT, 'w').write('\n'.join(rows) + '\n'); print({k: len(v) for k, v in LAY.items()}, 'overlaps', bad)

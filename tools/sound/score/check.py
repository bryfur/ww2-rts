"""Looks a score over before anybody plays it: check.py SCORE [--chords]. Bars that do not add up are found by reading alone; this finds
what grates: a minor second or ninth between two parts that both hold it, and prints the harmony of every bar if asked."""
import sys
from play import Score, STEP
N = ['C', 'C#', 'D', 'Eb', 'E', 'F', 'F#', 'G', 'G#', 'A', 'Bb', 'B']
for f in [a for a in sys.argv[1:] if a[0] != '-']:
    s = Score(f)
    print(f'{s.title}: {s.beats:g} beats, {s.time(s.beats):.0f} s')
    all_ = [(n.at, n.at + n.long, k, p.name) for p in s.parts.values() for n in p.notes for k in n.keys]
    seen = set()
    for a in all_:
        for b in all_:
            if b[3] <= a[3]: continue
            d = abs(a[2] - b[2])
            both = min(a[1], b[1]) - max(a[0], b[0])
            if d in (1, 13) and both >= 0.9:
                at = max(a[0], b[0]); m, bar = s.beats_in(at)
                key = (bar, a[2], b[2])
                if key not in seen: seen.add(key); print(f'   bar {bar}: {a[3]} {N[a[2] % 12]}{a[2] // 12 - 1} against {b[3]} {N[b[2] % 12]}{b[2] // 12 - 1}, {both:g} beats')
    if '--chords' in sys.argv:
        bar = 1
        while s.bar(bar) < s.beats:
            b, m = s.bar(bar), s.beats_in(s.bar(bar))[0]
            row = []
            for q in range(int(m)):
                keys = sorted({k for x, y, k, _ in all_ if x <= b + q + 0.01 < y})
                row.append(' '.join(N[k % 12] + str(k // 12 - 1) for k in keys))
            print(f'{bar:3d} ' + ' | '.join(row)); bar += 1

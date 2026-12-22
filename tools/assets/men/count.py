"""Triangles by model and level, without Blender: tools/dev/run python3 tools/assets/men/count.py [names...]"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import body, gear, arms, dress, horse, kit, paint, moves, skel
LIMIT = {'man': (2800, 730, 160, 40), 'horse': (3000, 900, 200, 50)}
names = sys.argv[1:]
for kind, table in (('man', dress.LOOKS), ('horse', horse.LOOKS), ('horse', horse.yard.BIRDS)):
    for name, looks in table.items():
        if names and not any(name.startswith(n) for n in names):
            continue
        for i, f in enumerate(looks):
            ms = [f(q) for q in range(4)]
            n = [m.triangles() for m in ms]
            for q, m in enumerate(ms):
                p = np.concatenate(m.p)
                assert np.isfinite(p).all() and (p[:, 2].min() > -0.06 or name.startswith('Prop_')), (name, q, p[:, 2].min())
            print(f'{name}.{i}', *n, '' if all(a <= b for a, b in zip(n, LIMIT[kind])) else ' OVER')
print('picture used down to', paint.fits())
for book in (moves.MOVES, horse.MOVES):
    for name, v in book.items():
        for i, m in enumerate(v):
            m.solve()
            worst = {}
            for w in m.warn:
                k, d = w.split(' short by ')
                worst[k] = max(worst.get(k, 0), float(d[:-3]))
            if worst:
                print('short', f'{name}.{i}', worst)
print(sum(len(v) for v in moves.MOVES.values()), 'movements of men,', sum(len(v) for v in horse.MOVES.values()), 'of horses')

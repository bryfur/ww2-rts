"""Do feet slide, does anything sink into the ground? tools/dev/run python3 tools/assets/men/feet.py"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import skel, moves, horse, dress
from kit import V


def slide(book, solve_, joint, feet, marks):
    for name, v in book.items():
        for i, m in enumerate(v):
            if not m.metres or not m.loop or name in ('Crawl', 'DragWounded', 'Dragged', 'Pedal', 'Ride', 'RideTrot', 'RideGallop', 'Carried', 'OnStretcher'):
                continue
            s = m.solve() if m.solved is None else m.solved
            n, worst, low = len(s), 0.0, 0.0
            for b in feet:
                for q in marks(b):              # points of the sole
                    p = np.array([at[b] + r[b] @ (q - joint[b]) for r, at in s])
                    low = min(low, p[:, 2].min())
                    for k in range(n):
                        a, c, d = p[k], p[(k + 1) % n], p[k - 1]
                        if a[2] < 0.003 and c[2] < 0.003 and d[2] < 0.003:      # firmly on the ground: it should go back by metres / n
                            worst = max(worst, abs(c[0] - a[0] + m.metres / n))
            print(f'{name}.{i}: slides at most {worst * 100:.1f} cm in a step of {m.metres / n * 100:.1f} cm; lowest point {low * 100:.1f} cm')


man = lambda b: [V(x, skel.JOINT[b][1], 0) for x in (skel.HEEL, 0.0, skel.BALL)]
slide(moves.MOVES, None, skel.JOINT, (skel.FOOT, skel.FOOT + 3), man)
slide(horse.MOVES, None, horse.JOINT, [horse.FRONT + 3, horse.FRONT + 7, horse.HIND + 3, horse.HIND + 7], lambda b: [horse.JOINT[b] + horse.HOOF])
body = dress.LOOKS['GermanBare'][0](1).arrays()
for name, v in moves.MOVES.items():
    for i, m in enumerate(v):
        low = 0
        for r, at in m.solve():
            off = at - np.einsum('bij,bj->bi', r, skel.JOINT)
            w = body['w'][:, None]
            p = (np.einsum('vij,vj->vi', r[body['b0']], body['p']) + off[body['b0']]) * w + (np.einsum('vij,vj->vi', r[body['b1']], body['p']) + off[body['b1']]) * (1 - w)
            low = min(low, p[:, 2].min())
        if low < -0.04:
            print(f'{name}.{i} sinks {-low * 100:.0f} cm into the ground')

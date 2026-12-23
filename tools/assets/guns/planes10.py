"""Spain's Dornier Wal of 1936, by a-axis: the boat of planes6.py in aluminium paint and the Republic's marks (planes9.py). The military Wals of the CASA works; that they looked like the German one is assumed."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
import planes6, planes9, kit
import check


def wal():
    old = planes6.german_marks, planes6.grey; Z = 1.35
    def marks(x, y, r, bx, bz, br):
        return lambda h, w, hw: planes9.republic(h, hw, [(w, 1, x, y, r), (w, -1, x, y, r)], [(-9.05, Z + .62), (-9.05, Z + 2.48), (-9.46, Z + 2.48), (-10.05, Z + 1.88), (-10.14, Z + .78), (-9.7, Z + .52)], .075, (bx, bz, br))
    planes6.german_marks, planes6.grey, kit.SUFFIX[0] = marks, lambda size=3: planes9.silver(size=size), 'Spanish'
    try: return planes6.wal()
    finally: (planes6.german_marks, planes6.grey), kit.SUFFIX[0] = old, ''


ALL = dict(wal=wal)
if __name__ == '__main__': check.run(wal, kind='aircraft')

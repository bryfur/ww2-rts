# Vienna's houses: five storeys of grey and yellow stucco richly dressed, windows under gables and ledges, a strong cornice, tiled roofs with chimneys in rows.
# Sources: the German Wikipedia (Gründerzeit, Wiener Zinshaus) and the general look of photographs of the thirties. Guessed: every measure; the eaves of all stand at 20 m.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from plaster import *
K = family('Vienna', 20.0, [(.72, .66, .52), (.58, .56, .50), (.80, .74, .58), (.64, .58, .46), (.50, .48, .44), (.74, .72, .66), (.82, .70, .46), (.60, .60, .56)], trim=(.76, .73, .66), storeys=4, ground=4.6, heads=('gable', 'gable', 'ledge', 'plain'), roof=('steep', 4.4, 'beaver'), cover=(.88, .86, .86), balcony='some', yard=16.5, corner_top='dome', turret_mat='sheet')
MODELS, PAGE = K['MODELS'], K['PAGE']; PAGE_NAME = 'vienna'
if __name__ == '__main__': run(K, 'vienna')

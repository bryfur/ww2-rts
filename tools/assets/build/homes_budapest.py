# Budapest's houses: four and five storeys of ochre and grey stucco, heavy frames, balconies on the noble floor, courts with open galleries, low roofs of tile.
# Sources: the English and Hungarian Wikipedia (Andrássy Avenue and others) and the general look of photographs of the thirties. Guessed: every measure; the eaves of all stand at 19 m.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from plaster import *
K = family('Budapest', 19.0, [(.80, .64, .38), (.62, .56, .46), (.74, .60, .44), (.86, .74, .50), (.54, .50, .44), (.70, .68, .60), (.78, .56, .38), (.66, .62, .50)], trim=(.78, .74, .64), storeys=4, ground=4.4, heads=('gable', 'ledge', 'gable', 'plain'), roof=('gable', 3.6, 'beaver'), cover=(.95, .86, .82), balcony='some', yard=15.6, corner_top='dome', turret_mat='sheet', dorm=False)
MODELS, PAGE = K['MODELS'], K['PAGE']; PAGE_NAME = 'budapest'
if __name__ == '__main__': run(K, 'budapest')

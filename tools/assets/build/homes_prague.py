# Prague's houses: narrow fronts of four storeys in many colours, baroque frames, arcades and shops below, steep red roofs with dormers.
# Sources: the Czech and German Wikipedia (Altstadt, Kleinseite) and the general look of photographs of the thirties. Guessed: every measure; the eaves of all stand at 16.8 m.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from plaster import *
K = family('Prague', 16.8, [(.84, .74, .48), (.78, .80, .72), (.80, .58, .46), (.66, .70, .54), (.90, .84, .68), (.70, .66, .58), (.86, .70, .58), (.60, .58, .52)], trim=(.84, .82, .76), storeys=4, ground=3.9, heads=('gable', 'hood', 'ledge', 'plain'), roof=('steep', 6.2, 'beaver'), cover=(1.12, 1.0, .95), balcony='none', yard=13.0, corner_top='spire', turret_mat='sheet')
MODELS, PAGE = K['MODELS'], K['PAGE']; PAGE_NAME = 'prague'
if __name__ == '__main__': run(K, 'prague')

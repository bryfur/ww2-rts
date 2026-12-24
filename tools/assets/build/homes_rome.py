# Rome's houses: five storeys of ochre, sienna and faded red plaster, shutters of green and brown, pale frames, wide eaves under low roofs of hollow tiles, terraces between them; workshops and shops under round arches.
# Sources: the Italian Wikipedia (Insula, Architettura umbertina) and the general look of photographs of the thirties. Guessed: every measure; the eaves of all stand at 18.4 m.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from plaster import *
K = family('Rome', 18.4, [(.84, .56, .30), (.76, .42, .26), (.88, .68, .42), (.80, .62, .44), (.70, .36, .24), (.86, .78, .62), (.82, .50, .30), (.78, .66, .50)], trim=(.80, .76, .67), storeys=4, ground=4.4, shut=(.17, .24, .17), heads=('gable', 'hood', 'ledge', 'plain'), styles=('noble', 'plain', 'noble', 'long', 'plain', 'plain', 'noble', 'plain'), roof=('gable', 2.3, 'hollow'), cover=(1, 1, 1), balcony='some', yard=14.6, eaves=.9, corner_top=None, dorm=False)
MODELS, PAGE = K['MODELS'], K['PAGE']; PAGE_NAME = 'rome'
if __name__ == '__main__': run(K, 'rome')

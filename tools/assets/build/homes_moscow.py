# Moscow's houses: four storeys of ochre, pink, pale green and white plaster with white frames, painted sheet iron on low roofs, chimneys, yards behind a gateway; between them some of brick and some of the twenties without any ornament.
# Sources: the Russian Wikipedia (Доходный дом) and the general look of photographs of the thirties. Guessed: every measure; the eaves of all stand at 16.2 m.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from plaster import *
K = family('Moscow', 16.2, [(.86, .62, .33), (.80, .78, .72), (.72, .47, .36), (.60, .66, .50), (.84, .70, .46), (.62, .60, .56), (.88, .66, .52), (.52, .30, .24)], trim=(.83, .82, .79), storeys=4, ground=3.7, heads=('gable', 'ledge', 'hood', 'plain'), roof=('gable', 2.7, 'sheet'), cover=(.46, .60, .50), balcony='some', yard=12.6)
MODELS, PAGE = K['MODELS'], K['PAGE']; PAGE_NAME = 'moscow'
if __name__ == '__main__': run(K, 'moscow')

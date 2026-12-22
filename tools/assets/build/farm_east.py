# Farms of eastern Poland, Lithuania and White Russia (stem Log), of East Prussia and Pomerelia (Prussian), Upper Silesia and Silesia (Silesian),
# the Carpathians (Carpathian) and of Volhynia, Podolia and the Dnieper (Ukrainian).
# Sources
#  Log: A. Godlewska, M. Ignatowicz, H. Lapinska, Inventory materials of wooden country houses in Soce (Architecturae et Artibus 2022): narrow end to the street, two
#    windows with shutters in it, ceiling 2.52 m, wall to 2.82 m, ridge 5.81 m, eaves 3.0 m, boarded gable with a small window or hatch, entrance from the yard; one roof
#    over dwelling and store. Straw roofs were the rule before the war (P. Czepas for central Poland: 99 %); shingles and tin the exception.
#  Prussian: a dissertation on the farmhouses of Masuria, with photographs of the 1930s (Elblag digital library 14193): log box 13 x 7 m and 2.60 m high, logs 20 x 30 cm, gables
#    boarded over their whole height, carved finials and barge boards, ladder on the straw roof, white shutters; from 1850 pantiles; brick (38 cm) with grey plaster
#    taking over on the good soils; clay houses look the same.
#  Silesian: H. J. Helmigk, Oberschlesische Landbaukunst um 1800 (Berlin 1937, Silesian Digital Library 7407), text and photographs of the 1930s: house and stable under one roof, gable to
#    the street, door on the long side to the yard; log and thatch or shingle right of the Oder, with a strip of roof round the foot of the gable and a small cone at its top, gable boards
#    slanting or upright, eaves about 50 cm out; limed or grey plaster under thatch (Rosenberg); barns far behind the farms, of logs, or of limestone and bog iron stone; granaries (Leimes)
#    of two floors in a coat of clay with a loose roof; solid brick and tiles since about 1850. Guessed: sizes, taken from the photographs, and how many of each.
#  Ukrainian: en.wikipedia Ukrainian khata; osvita.ua: clay on wattle or oak frame, limed, hipped straw or reed roof, foot, frames and posts tinted with red clay in Volhynia, twig
#    band round the foot in Poltava, walls 50 to 70 cm.
#  Carpathian: general knowledge of Lemko, Boyko and Podhale houses: spruce logs, roofs two or three times as high as the wall, straw or shingles. Guessed: all sizes there.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from folk import *
G2 = ('gable', 'gable'); RED, GREY = (1, .97, .95), (.80, .80, .78)
def half(f, a): return (('half', f, a),) * 2
def hip(a): return (('hip', a),) * 2
T = {
 # ---- Log
 'Cottage_Log_1': dict(size=(12.6, 6.6, 2.9), pitch=41, over=(.5, .45), wall=('logs', 1.0, 0), gable=('boards', .95), roof=('thatch', .92), front='s . d s', back='v . v', left='s s', right='', chimneys=((-.6, 0, .8),), extra=('corners', 'bench', ('step', .14)), joists=.34, seed=11),
 'Cottage_Log_2': dict(size=(10.6, 5.8, 2.6), pitch=46, ends=hip(52), over=(.55, .5), wall=('logs', .88, 0), roof=('thatch', .82), front='w d . w', back='v', left='w', chimneys=((.4, 0, .8),), extra=('corners', ('step', -.12), ('nest', -1.8)), joists=.40, seed=12),
 'Cottage_Log_3': dict(size=(12.4, 7.0, 3.0), pitch=40, over=(.55, .5), wall=('logs', (1.15, 1.02, .80), 0), gable=('boards', (1.2, 1.05, .82)), roof=('shingle', 1.0), front='s s D s', back='w . w', left='s s', right='v', chimneys=((-.8, .02, .9),), extra=('corners', ('finials', .3), ('porch', .125, 2.4, 1.5)), joists=.36, seed=13),
 'Cottage_Log_4': dict(size=(13.0, 6.2, 2.7), pitch=45, ends=half(.45, 58), over=(.55, .45), wall=('logs', .95, 0), gable=('boards', .85), roof=('thatch', .86), front='w w d . h', back='v . .', left='w w', chimneys=((-1.2, 0, .8),), extra=('corners', ('ladder', -1.2), 'bench'), joists=.38, seed=14),
 'Barn_Log_1': dict(size=(15.4, 8.2, 2.9), pitch=46, ends=hip(52), over=(.6, .5), wall=('logs', .85, 0), roof=('thatch', .80), front='.2 H2 .2', back='.2 H2 .2', chimneys=(), extra=('corners',), joists=.42, seed=15, sag=.12),
 'Barn_Log_2': dict(size=(16.8, 8.0, 3.0), pitch=44, ends=half(.35, 58), over=(.55, .45), wall=('logs', .92, 0), gable=('boards', .8), roof=('thatch', .88), front='.3 K2 .1', back='.1 K2 .3', chimneys=(), extra=('corners', ('nest', 4)), seed=16, sag=.12),
 'Stable_Log_1': dict(size=(10.4, 5.4, 2.6), pitch=45, ends=half(.5, 58), over=(.55, .4), wall=('logs', .86, 0), gable=('boards', .8), roof=('thatch', .84), front='h . d', back='i . i', chimneys=(), extra=('corners',), seed=17),
 # ---- Prussian
 'Cottage_Prussian_1': dict(size=(13.0, 7.0, 2.75), pitch=45, over=(.55, .5), wall=('logs', 1.0, 0), gable=('boards', .9), roof=('thatch', .92), front='w . d s s', back='v . w', left='s s', right='h', chimneys=((-.5, .02, .9),), extra=('corners', ('finials', .7), ('ladder', -.5), ('step', -.0)), seed=21),
 'Cottage_Prussian_2': dict(size=(12.8, 7.2, 2.8), pitch=42, over=(.5, .55), wall=('logs', .95, 0), gable=('boards', 1.0), roof=('pan', 1.0), front='s s D s', back='w . w', left='s s', right='w w', chimneys=((-.3, .02, 1.0),), extra=('corners', ('finials', .5), ('porch', .125, 3.0, 2.2, 'pan', -1, False)), seed=22),
 'Cottage_Prussian_3': dict(size=(12.6, 8.0, 3.7), pitch=40, over=(.3, .25), wall=('brick', 1.0, 0), roof=('pan', .98), front='w w D w w', back='w w d w', left='w w', right='w w', chimneys=((-2.2, .02, 1.0), (2.4, .02, 1.0)), extra=(('step', 0),), seed=23, sill=1.0, plinth=('fieldstone', .5)),
 'Cottage_Prussian_4': dict(size=(12.4, 7.6, 3.4), pitch=43, ends=half(.6, 55), over=(.35, .3), wall=('plaster', GREY, 1), roof=('pan', .92), front='w w D w', back='w d . w', left='w w', right='w w', chimneys=((.3, .02, 1.0),), extra=(('step', .125),), seed=24, plinth=('fieldstone', .45)),
 'Barn_Prussian_1': dict(size=(17.4, 9.2, 4.0), pitch=41, over=(.45, .4), wall=('boards', .82, 0), gable=('boards', .82), roof=('pan', .92), front='.2 K2 .2 K2 .1', back='.2 K2 .2 K2 .1', chimneys=(), extra=(('posts', 2.9),), seed=25, plinth=('fieldstone', .8)),
 'Barn_Prussian_2': dict(size=(16.0, 9.0, 3.8), pitch=46, ends=half(.55, 55), over=(.6, .5), wall=('boards', .78, 0), gable=('boards', .78), roof=('thatch', .85), front='.2 K2 .2', back='.2 K2 .2', chimneys=(), extra=(('posts', 2.7), ('nest', -5)), seed=26, plinth=('fieldstone', .7), sag=.12),
 'Stable_Prussian_1': dict(size=(15.0, 7.6, 4.1), pitch=38, over=(.35, .3), wall=('brick', .95, 0), roof=('pan', .95), front='i h i i h i d', back='i i . i i i', left='h', right='o', chimneys=(), seed=27, plinth=('fieldstone', .6)),
 # ---- Silesian
 'Cottage_Silesian_1': dict(page=1, size=(12.2, 7.4, 3.5), pitch=47, ends=half(.62, 58), over=(.35, .3), wall=('plaster', 1.0, 1), roof=('plain', .95), front='w w D w', back='w . d w', left='w w/.1 v .1', right='w w/.1 v .1', chimneys=((-.4, .02, 1.0),), extra=(('step', .125), ('dormer', 2.6)), seed=31, storey=3.3, sill=1.0),
 'Cottage_Silesian_2': dict(page=1, size=(12.8, 7.8, 4.1), pitch=43, over=(.35, .3), wall=('brick', .98, 0), roof=('plain', .90), front='w w G w w', back='w d w w', left='w w/w w', right='w w/w w', chimneys=((-2, .02, 1.0), (2.5, .02, 1.0)), extra=(('step', 0), ('cornice', (.0,), 'brick', .9, .08, .22)), seed=32, storey=3.4, sill=1.05),
 'Cottage_Silesian_3': dict(size=(11.6, 6.6, 2.8), pitch=48, ends=(('half', .55, 60), 'gable'), over=(.6, .45), wall=('limed', .95, 1), gable=('boards', .9), roof=('shingle', .92), front='s s d w', back='w . v', left='s s', chimneys=((-.2, .02, .9),), extra=('corners', ('step', .125)), joists=.4, seed=33),
 'Cottage_Silesian_4': dict(page=1, size=(11.4, 8.0, 5.9), pitch=36, over=(.4, .35), wall=('brick', (1.02, .96, .94), 0), roof=('plain', .92), front='w w G w/w w w w', back='w d w/w w w', left='w w/w w', right='w w/w w', chimneys=((-2, .02, 1.0), (2, .02, 1.0)), seed=34, storey=2.9, sill=1.0),
 'Barn_Silesian_1': dict(page=1, size=(17.2, 9.0, 4.4), pitch=43, over=(.4, .3), wall=('boards', .80, 0), gable=('brick', .95), roof=('plain', .92), front='.1 K1 .1 K1 .1', back='.1 K1 .1 K1 .1', chimneys=(), extra=(('posts', 3.5, .95, .62, 'brick'),), seed=35),
 'Barn_Silesian_2': dict(page=1, size=(15.6, 8.6, 4.2), pitch=45, over=(.35, .3), wall=('brick', .92, 0), roof=('plain', .88), front='o K2 o o', back='o o K2 o', left='o', right='o', chimneys=(), seed=36),
 'Cottage_Silesian_5': dict(size=(13.4, 7.2, 2.6), pitch=46, ends=half(.78, 60), over=(.65, .5), wall=('logs', .90, 0), gable=('boards', .86), roof=('thatch', .84), front='s s d . h', back='v . w', left='w w', chimneys=((-.6, .02, .9),), extra=('corners', ('skirt', 'l'), ('step', .0)), joists=.40, seed=231),
 'Cottage_Silesian_6': dict(size=(12.8, 8.6, 2.7), pitch=46, over=(.6, .25), wall=('plaster', (.80, .77, .70), 1), roof=('thatch', .88), front='w w d . h', back='w . v', left='w w/.1 v .1', right='v/.1 v .1', chimneys=((-1.0, .02, 1.0),), extra=(('step', .0),), seed=232),
 'Cottage_Silesian_7': dict(size=(13.6, 7.4, 2.7), pitch=47, ends=half(.80, 60), over=(.6, .45), wall=('logs', .74, 0), gable=('boards', .72), roof=('shingle', .90), front='w w d . w', back='w . v', left='w w', right='w w', chimneys=((-.4, .02, .9),), extra=('corners', 'skirt', ('step', .0)), joists=.36, seed=233),
 'Barn_Silesian_3': dict(size=(17.4, 8.4, 2.9), pitch=45, over=(.6, .5), wall=('logs', .84, 0), gable=('boards', .86), roof=('thatch', .82), front='.3 K2 .1', back='.1 K2 .3', chimneys=(), extra=('corners',), seed=234, sag=.12),
 'Barn_Silesian_4': dict(size=(16.4, 8.8, 3.1), pitch=46, over=(.4, .25), wall=('fieldstone', 1.05, 0), gable=('boards', .82), roof=('thatch', .90), front='.2 K2 .2', back='.2 K2 .2', chimneys=(), seed=235, sag=.10),
 'Shed_Silesian_1': dict(size=(4.7, 4.3, 4.1), pitch=50, ends=half(.78, 60), over=(.7, .55), wall=('plaster', (.66, .57, .44), 1), gable=('boards', .86), roof=('shingle', .88), front='d/v', left='v', chimneys=(), storey=2.3, seed=236),
 'Shed_Silesian_2': dict(size=(4.6, 4.2, 3.7), pitch=50, over=(.5, .4), wall=('logs', .82, 0), gable=('boards', .80), roof=('shingle', .92), front='d', left='v', chimneys=(), extra=('corners', 'skirt'), seed=237),
 'Stable_Silesian_1': dict(page=1, size=(13.6, 7.0, 4.6), pitch=40, over=(.35, .3), wall=('brick', .95, 0), roof=('plain', .90), front='h i h i i d/.1 o .1 o .1 .1', back='i i i i', chimneys=(), seed=37),
 # ---- Carpathian
 'Cottage_Carpathian_1': dict(size=(12.4, 7.2, 2.7), pitch=52, ends=half(.55, 62), over=(.9, .6), wall=('logs', .95, 0), gable=('boards', .85), roof=('shingle', .92), front='w w d w', back='v . v', left='w w', chimneys=((-.3, .02, .8),), extra=('corners', ('finials', .5), ('step', .125)), joists=.6, seed=41, plinth=('fieldstone', .55)),
 'Cottage_Carpathian_2': dict(size=(13.0, 6.4, 2.6), pitch=54, ends=hip(60), over=(1.1, .6), wall=('logs', .80, 0), roof=('thatch', .80), front='w d . H1', back='v .', left='w', chimneys=(), extra=('corners', ('gallery', .85)), seed=42, plinth=('fieldstone', .4)),
 'Cottage_Carpathian_3': dict(size=(11.6, 7.0, 2.9), pitch=50, over=(.8, .7), wall=('logs', (1.2, 1.08, .88), 0), gable=('boards', 1.05), roof=('shingle', 1.0), front='w w D w', back='w . w', left='w w/.1 w .1', right='w w/.1 v .1', storey=2.75, chimneys=((-.2, .02, .9),), extra=('corners', ('finials', .45), ('porch', .125, 2.6, 1.6)), joists=.55, seed=43, plinth=('fieldstone', .7)),
 'Barn_Carpathian_1': dict(size=(15.4, 7.8, 2.9), pitch=50, ends=half(.5, 62), over=(.8, .5), wall=('logs', .85, 0), gable=('boards', .8), roof=('shingle', .86), front='.2 H2 .1', back='.1 H2 .2', chimneys=(), extra=('corners',), seed=44, plinth=('fieldstone', .5)),
 # ---- Ukrainian
 'Cottage_Ukrainian_1': dict(size=(11.6, 6.0, 2.6), pitch=44, ends=hip(48), over=(.75, .7), wall=('plaster', (1.06, 1.06, 1.05), 1), roof=('thatch', (1.0, .98, .86)), front='s d s s', back='v . v', left='w', right='', chimneys=((.6, 0, .8),), extra=(('band', .42), 'bench', 'riders'), swap={'window6': 'window6b'}, seed=51, plinth=None, flue=('plaster', 1.0)),
 'Cottage_Ukrainian_2': dict(size=(10.0, 5.4, 2.4), pitch=46, ends=hip(50), over=(.7, .7), wall=('plaster', (1.05, 1.03, .98), 1), roof=('thatch', (.86, .84, .76)), front='w d w', back='v', left='w', chimneys=((-.3, 0, .7),), extra=(('band', .5, 'wattle', .9), 'riders'), seed=52, plinth=None, flue=('plaster', .95)),
 'Cottage_Ukrainian_3': dict(size=(12.8, 6.6, 2.75), pitch=42, ends=hip(46), over=(.95, .8), wall=('plaster', (1.04, 1.05, 1.08), 1), roof=('thatch', (.94, .92, .82)), front='s s d s', back='w . v', left='w w', chimneys=((-.6, 0, .8),), extra=(('band', .45, 'flat', (.10, .075, .06)), ('gallery', .8), 'riders'), seed=53, plinth=None, flue=('plaster', 1.0)),
 'Barn_Ukrainian_1': dict(size=(15.0, 8.8, 2.6), pitch=44, ends=hip(50), over=(.8, .8), wall=('wattle', .95, 0), roof=('thatch', (.86, .84, .74)), front='.2 A2 .2', back='.2 A2 .2', chimneys=(), extra=('riders',), seed=54, plinth=None, sag=.14),
 'Stable_Ukrainian_1': dict(size=(9.6, 5.2, 2.3), pitch=45, ends=hip(50), over=(.6, .6), wall=('wattle', (1.1, 1.08, 1.0), 0), roof=('thatch', (.84, .82, .74)), front='h . h', back='i', chimneys=(), extra=('riders',), seed=55, plinth=None),
}
build = register(T)
if __name__ == '__main__': start(); export('farm_east', build().values(), 'house')

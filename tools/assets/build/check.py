# Exports everything of this family in one run, for a check of the whole: tools/assets/blender tools/assets/build/check.py [MODULE ...]; prints what the exporter finds bad.
import sys, os, importlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import kit
ALL = dict(trees='tree', farm_pl='house', yard='small', farm_east='house', farm_west='house', farm_rest='house', towns='house', sacred='big', public='house', parts='big', works='big', ruins='big', field='big', landmarks='landmark', harbour='big', barracks='big', garrison='big', sites='big', broken='broken', west='house', stooks='house', city='house', mill='big', city_broken='big')
f = importlib.import_module('common.finish'); a = [q for q in sys.argv[sys.argv.index('--') + 1:] if q in ALL] or list(ALL)
f.remember = lambda *_: None                                            # not a proper make: that is tools/assets/make
for n in a: kit.start(); f.problems.clear(); f.finish(list(importlib.import_module(n).build().values()), family='build', name=n, kind=ALL[n], atlas='trees' if n == 'trees' else 'build', sheet=False)

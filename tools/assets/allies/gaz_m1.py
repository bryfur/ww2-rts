"""GAZ-M1 ('Emka'), the staff car of the Red Army from the middle of 1936; built with the saloon of cars.py.
Run: tools/assets/blender tools/assets/allies/gaz_m1.py [--look]

4.62 x 1.77 x 1.78 m, wheelbase 2.845: from memory, not looked up; the shape of the Ford of 1934 with a leaning radiator, its spare wheel on the stern. Without the maker's sign."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cars import *

GAZM1 = dict(r=.36, tyre=.175, xf=1.50, xr=-1.345, track=.72, drive=1, plate='black', nose=2.28, tail=-2.28, wing=.42,
    body=[(-2.04, (.46, .54, .46, .72, .86, .80)), (-1.84, (.58, .66, .42, 1.04, 1.12, .94)), (-1.20, (.66, .74, .40, 1.08, 1.13, .94)), (.44, (.66, .74, .40, 1.08, 1.13, .94)), (.64, (.50, .57, .44, 1.04, 1.15, .68)), (1.40, (.34, .37, .50, .97, 1.12, .62)), (1.80, (.25, .28, .54, .92, 1.08, .62))],
    roof=[(.60, -1.80, .70, 1.10, .15), (.40, -1.66, .62, 1.56, .16), (.26, -1.52, .53, 1.71, .17), (-.05, -1.15, .30, 1.78, .15)],
    windows=[(.46, -.12, .32, -.12), (-.20, -.82, -.20, -.82), (-.92, -1.46, -.92, -1.40)], doors=(.46, -.16, -.88), handles=(-.04, -.32), grille=(1.83, .22, .50, 1.10), lamp=(1.76, .46, .86), spare=(-2.02, .86), leans=12, seats=(-.10, -.96))


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    M = Model('GAZ-M1', mats.common({'paint': mats.paint((.235, .275, .185), wear=.25, dust=.55, mud_top=.6)})); saloon(M, GAZM1); sheet.done(M, 5.0)
